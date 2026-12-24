/** @file queryProcessing.c
 * @author Dzaky Razzansyah
 * @brief Query parsing, searching and output helpers for uqsynonym.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 */

#include "queryProcessing.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Initial capacity for collected synonym lists.
static const int initialWordCapacity = 16;

/// Base used when parsing decimal integers with strtol().
static const int decimalBase = 10;

/// Minimum valid length for # queries and patterns.
static const int minQueryLength = 3;

/// Maximum valid length for # queries and patterns.
static const int maxQueryLength = 13;

/// Classification of an expression after parsing.
/// @ai Wrote Code
/// @aidetails ChatGPT helped define and document this enum.
typedef enum {
    QUERY_CLUE, ///< Plain clue expression.
    QUERY_LENGTH, ///< Query with # length restriction.
    QUERY_PATTERN, ///< Query with / pattern restriction.
    QUERY_INVALID_CLUE, ///< Invalid clue syntax.
    QUERY_INVALID_LENGTH, ///< Invalid length query syntax.
    QUERY_INVALID_PATTERN ///< Invalid pattern query syntax.
} QueryType;

/// Represents a fully parsed query.
/// @ai Wrote Code
/// @aidetails ChatGPT helped define and document this type.
typedef struct {
    QueryType type; ///< Detected expression type.
    char* originalText; ///< Owned copy of the original input string.
    char* clue; ///< Owned clue substring if present.
    int length; ///< Parsed length restriction for # queries.
    char* pattern; ///< Owned pattern substring for / queries.
} ParsedExpression;

/// Dynamic list of collected synonym strings.
/// @ai Wrote Code
/// @aidetails ChatGPT helped define and document this type.
typedef struct {
    char** words; ///< Owned copies of matched synonym words.
    int count; ///< Number of populated words.
    int capacity; ///< Allocated capacity of the array.
} WordList;

/**
 * @brief Merge two exit statuses by taking the larger one.
 * @param currentStatus Exit status accumulated so far.
 * @param newStatus Exit status from the most recent expression.
 * @return The larger of currentStatus and newStatus.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
int merge_exit_status(int currentStatus, int newStatus)
{
    return newStatus > currentStatus ? newStatus : currentStatus;
}

/**
 * @brief Duplicate a string or terminate on allocation failure.
 * @param source NUL-terminated string to duplicate.
 * @return Newly allocated copy of source.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static char* duplicate_string_or_exit(const char* source)
{
    char* copy = strdup(source);

    if (copy == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }
    return copy;
}

/**
 * @brief Duplicate a fixed number of characters or terminate on allocation
 *        failure.
 * @param source Start of the text to duplicate.
 * @param length Number of characters to copy.
 * @return Newly allocated NUL-terminated copy of the requested substring.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static char* duplicate_n_string_or_exit(const char* source, size_t length)
{
    char* copy = malloc(length + 1);

    if (copy == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }
    memcpy(copy, source, length);
    copy[length] = '\0';
    return copy;
}

/**
 * @brief Check whether text contains letters only and is non-empty.
 * @param text Expression text to validate.
 * @return true if text contains at least one letter and no other characters,
 *         otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this validator.
 * @aitool ChatGPT
 */
static bool is_letters_only(const char* text)
{
    int index = 0;

    if (text[0] == '\0') {
        return false;
    }
    while (text[index] != '\0') {
        if (!isalpha((unsigned char)text[index])) {
            return false;
        }
        index++;
    }
    return true;
}

/**
 * @brief Parse a length restriction and enforce the assignment rules.
 * @param value Text after the # in a length query.
 * @param lengthOut Destination for the parsed integer length.
 * @return true if value is a decimal integer from 3 to 13 inclusive with no
 *         leading zeroes, otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this parser.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, length-query formatting rules.
 */
static bool parse_length_value(const char* value, int* lengthOut)
{
    long parsedValue;
    int index;

    if (value[0] == '\0' || value[0] == '0') {
        return false;
    }

    // strtol() also accepts leading spaces and a sign, so check for digits
    // before converting. Very large values become LONG_MAX and are too long.
    for (index = 0; value[index] != '\0'; index++) {
        if (!isdigit((unsigned char)value[index])) {
            return false;
        }
    }

    parsedValue = strtol(value, NULL, decimalBase);
    if (parsedValue < minQueryLength || parsedValue > maxQueryLength) {
        return false;
    }

    *lengthOut = (int)parsedValue;
    return true;
}

/**
 * @brief Check whether a query satisfies the assignment rules.
 * @param pattern Pattern text to validate.
 * @return true if pattern contains only letters and '.' characters, has a
 *         length from 3 to 13 inclusive, and contains at least one '.',
 *         otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this validator.
 * @aitool ChatGPT
 */
static bool is_valid_pattern(const char* pattern)
{
    bool hasWildcard = false;
    int index = 0;

    while (pattern[index] != '\0') {
        if (pattern[index] == '.') {
            hasWildcard = true;
        } else if (!isalpha((unsigned char)pattern[index])) {
            return false;
        }
        index++;
    }

    return hasWildcard && index >= minQueryLength && index <= maxQueryLength;
}

/**
 * @brief Initialise a ParsedExpression with safe default values.
 * @param text Original expression text; stored as a duplicate.
 * @return Expression with type QUERY_INVALID_CLUE and all other fields NULL/0.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails Claude helped write this helper.
 * @aitool Claude
 */
static ParsedExpression make_default_expression(const char* text)
{
    ParsedExpression expression;

    expression.type = QUERY_INVALID_CLUE;
    expression.originalText = duplicate_string_or_exit(text);
    expression.clue = NULL;
    expression.length = 0;
    expression.pattern = NULL;

    return expression;
}

/**
 * @brief Parse a plain (no '#' or '/') expression as a bare clue.
 * @param text Original expression text containing no query markers.
 * @return Expression typed QUERY_CLUE if text is all letters, otherwise
 *         QUERY_INVALID_CLUE.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails Claude helped write this helper.
 * @aitool Claude
 */
static ParsedExpression parse_plain_clue(const char* text)
{
    ParsedExpression expression = make_default_expression(text);

    expression.clue = duplicate_string_or_exit(text);
    expression.type = is_letters_only(text) ? QUERY_CLUE : QUERY_INVALID_CLUE;

    return expression;
}

/**
 * @brief Parse a length-restricted query of the form "<clue>#<length>".
 * @param text        Original expression text.
 * @param hashPointer Pointer to the '#' character within @p text.
 * @return Expression typed QUERY_LENGTH on success, QUERY_INVALID_CLUE if the
 *         clue portion contains non-letters, or QUERY_INVALID_LENGTH if the
 *         length portion is malformed or contains extra markers.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails Claude helped write this helper.
 * @aitool Claude
 */
static ParsedExpression parse_length_expression(
        const char* text, const char* hashPointer)
{
    ParsedExpression expression = make_default_expression(text);
    size_t clueLength = (size_t)(hashPointer - text);

    expression.clue = duplicate_n_string_or_exit(text, clueLength);

    if (!is_letters_only(expression.clue)) {
        expression.type = QUERY_INVALID_CLUE;
    } else if (strchr(hashPointer + 1, '#') != NULL
            || strchr(hashPointer + 1, '/') != NULL
            || !parse_length_value(hashPointer + 1, &expression.length)) {
        expression.type = QUERY_INVALID_LENGTH;
    } else {
        expression.type = QUERY_LENGTH;
    }

    return expression;
}

/**
 * @brief Parse a pattern query of the form "<clue>/<pattern>".
 * @param text         Original expression text.
 * @param slashPointer Pointer to the '/' character within @p text.
 * @return Expression typed QUERY_PATTERN on success, QUERY_INVALID_CLUE if
 *         the clue portion contains non-letters, or QUERY_INVALID_PATTERN if
 *         the pattern portion is malformed or contains extra markers.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails Claude helped write this helper.
 * @aitool Claude
 */
static ParsedExpression parse_pattern_expression(
        const char* text, const char* slashPointer)
{
    ParsedExpression expression = make_default_expression(text);
    size_t clueLength = (size_t)(slashPointer - text);

    expression.clue = duplicate_n_string_or_exit(text, clueLength);
    expression.pattern = duplicate_string_or_exit(slashPointer + 1);

    if (!is_letters_only(expression.clue)) {
        expression.type = QUERY_INVALID_CLUE;
    } else if (strchr(slashPointer + 1, '#') != NULL
            || strchr(slashPointer + 1, '/') != NULL
            || !is_valid_pattern(expression.pattern)) {
        expression.type = QUERY_INVALID_PATTERN;
    } else {
        expression.type = QUERY_PATTERN;
    }

    return expression;
}

/**
 * @brief Parse one expression into its clue/query components.
 * @param text Original expression text.
 * @return Parsed expression describing the detected type and any extracted
 *         components.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails Claude helped write this helper.
 * @aitool Claude
 */
static ParsedExpression parse_expression(const char* text)
{
    const char* hashPointer = strchr(text, '#');
    const char* slashPointer = strchr(text, '/');

    if (hashPointer == NULL && slashPointer == NULL) {
        return parse_plain_clue(text);
    }

    if (hashPointer != NULL
            && (slashPointer == NULL || hashPointer < slashPointer)) {
        return parse_length_expression(text, hashPointer);
    }

    return parse_pattern_expression(text, slashPointer);
}

/**
 * @brief Free the owned strings inside a parsed expression.
 * @param expression Parsed expression whose contents are to be released.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this cleanup helper.
 * @aitool ChatGPT
 */
static void free_parsed_expression(ParsedExpression* expression)
{
    free(expression->originalText);
    free(expression->clue);
    free(expression->pattern);
    expression->originalText = NULL;
    expression->clue = NULL;
    expression->pattern = NULL;
}

/**
 * @brief Initialise an empty dynamic word list.
 * @param list Word list to initialise.
 * @return None.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static void initialise_word_list(WordList* list)
{
    list->words = malloc(sizeof(char*) * (size_t)initialWordCapacity);
    if (list->words == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }
    list->count = 0;
    list->capacity = initialWordCapacity;
}

/**
 * @brief Append a copied word to a dynamic word list.
 * @param list Word list to append to.
 * @param word Word to copy into the list.
 * @return None.
 * @global None.
 * @error Exits with status 3 if allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static void add_word_to_list(WordList* list, const char* word)
{
    if (list->count == list->capacity) {
        list->capacity *= 2;
        list->words
                = realloc(list->words, sizeof(char*) * (size_t)list->capacity);
        if (list->words == NULL) {
            fprintf(stderr, "Out of memory\n");
            exit(EXIT_OUT_OF_MEMORY);
        }
    }
    list->words[list->count] = duplicate_string_or_exit(word);
    list->count++;
}

/**
 * @brief Free a dynamic word list and all copied strings it contains.
 * @param list Word list to free.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this cleanup helper.
 * @aitool ChatGPT
 */
static void free_word_list(WordList* list)
{
    if (list == NULL || list->words == NULL) {
        return;
    }

    for (int i = 0; i < list->count; i++) {
        if (list->words[i] != NULL) {
            free(list->words[i]);
            list->words[i] = NULL; // NULL out to prevent double-free
        }
    }

    free(list->words);
    list->words = NULL;
    list->count = 0;
    list->capacity = 0;
}

/**
 * @brief Check whether a candidate synonym matches a query pattern.
 * @param word Candidate synonym.
 * @param pattern Pattern restriction from the user.
 * @return true if word matches pattern according to the assignment rules,
 *         otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static bool matches_pattern(const char* word, const char* pattern)
{
    int index = 0;

    if (strlen(word) != strlen(pattern)) {
        return false;
    }
    while (word[index] != '\0') {
        if (pattern[index] != '.'
                && tolower((unsigned char)pattern[index])
                        != tolower((unsigned char)word[index])) {
            return false;
        }
        index++;
    }
    return true;
}

/**
 * @brief Check whether a synonym satisfies the active expression filter.
 * @param word Candidate synonym.
 * @param expression Parsed expression describing the active filter.
 * @return true if word should be included in the results, otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this helper.
 * @aitool ChatGPT
 */
static bool synonym_matches_query(
        const char* word, const ParsedExpression* expression)
{
    if (expression->type == QUERY_LENGTH) {
        return (int)strlen(word) == expression->length;
    }
    if (expression->type == QUERY_PATTERN) {
        return matches_pattern(word, expression->pattern);
    }
    return true;
}

/**
 * @brief Collect matching synonyms for one parsed expression.
 * @param thesaurus Loaded thesaurus to search.
 * @param expression Parsed expression containing the clue and any filter.
 * @param results Destination list for copied synonyms.
 * @return None.
 * @global None.
 * @error Exits with status 20 if result-list allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped structure this search helper.
 * @aitool ChatGPT
 */
static void collect_synonyms(const Thesaurus* thesaurus,
        const ParsedExpression* expression, WordList* results)
{
    int entryIndex;
    size_t wordIndex;
    bool containsClue;

    for (entryIndex = 0; entryIndex < thesaurus->entryCount; entryIndex++) {
        containsClue = false;

        /* First decide whether this line contains the clue at all. */
        for (wordIndex = 0;
                wordIndex < thesaurus->entries[entryIndex].wordCount;
                wordIndex++) {
            if (strcasecmp(thesaurus->entries[entryIndex].words[wordIndex],
                        expression->clue)
                    == 0) {
                containsClue = true;
                break;
            }
        }
        if (!containsClue) {
            continue;
        }

        /* Then append every other matching word from the same line. */
        for (wordIndex = 0;
                wordIndex < thesaurus->entries[entryIndex].wordCount;
                wordIndex++) {
            if (strcasecmp(thesaurus->entries[entryIndex].words[wordIndex],
                        expression->clue)
                            != 0
                    && synonym_matches_query(
                            thesaurus->entries[entryIndex].words[wordIndex],
                            expression)) {
                add_word_to_list(results,
                        thesaurus->entries[entryIndex].words[wordIndex]);
            }
        }
    }
}

/**
 * @brief Compare two words using case-insensitive alphabetical order.
 * @param firstPointer Pointer to the first word pointer.
 * @param secondPointer Pointer to the second word pointer.
 * @return Negative, zero or positive according to qsort comparator rules.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this comparator.
 * @aitool ChatGPT
 */
static int compare_words_ignore_case(
        const void* firstPointer, const void* secondPointer)
{
    const char* firstWord = *(const char* const*)firstPointer;
    const char* secondWord = *(const char* const*)secondPointer;
    int result = strcasecmp(firstWord, secondWord);

    if (result != 0) {
        return result;
    }
    return strcmp(firstWord, secondWord);
}

/**
 * @brief Sort a word list case-insensitively and remove duplicate spellings.
 * @param list Word list to modify in place.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this sorting helper.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, advanced sorting behaviour.
 */
static void sort_and_deduplicate(WordList* list)
{
    if (list->count <= 1) {
        return;
    }

    qsort(list->words, (size_t)list->count, sizeof(char*),
            compare_words_ignore_case);

    int writeIndex = 1;
    for (int readIndex = 1; readIndex < list->count; readIndex++) {
        if (strcasecmp(list->words[writeIndex - 1], list->words[readIndex])
                != 0) {
            list->words[writeIndex] = list->words[readIndex];
            writeIndex++;
        } else {
            free(list->words[readIndex]);
            list->words[readIndex] = NULL; // NULL out freed pointer
        }
    }

    list->count = writeIndex;
}

/**
 * @brief Print the heading line for one valid expression.
 * @param expression Parsed expression describing the heading to print.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this output helper.
 * @aitool ChatGPT
 */
static void print_heading(const ParsedExpression* expression)
{
    if (expression->type == QUERY_LENGTH) {
        printf("##### Synonyms of word \"%s\" (length %d):", expression->clue,
                expression->length);
    } else if (expression->type == QUERY_PATTERN) {
        printf("##### Synonyms of word \"%s\" (matching pattern \"%s\"):",
                expression->clue, expression->pattern);
    } else {
        printf("##### Synonyms of word \"%s\":", expression->clue);
    }
}

/**
 * @brief Print the collected results for one valid expression.
 * @param expression Parsed expression describing the heading to print.
 * @param results Synonym results to print.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this output helper.
 * @aitool ChatGPT
 */
static void print_results(
        const ParsedExpression* expression, const WordList* results)
{
    int index;

    print_heading(expression);
    if (results->count == 0) {
        printf(" None found\n");
        return;
    }

    printf("\n");
    for (index = 0; index < results->count; index++) {
        printf("%s\n", results->words[index]);
    }
}

/**
 * @brief Print the required error message for an invalid expression.
 * @param expression Parsed expression describing the failure category.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this output helper.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, invalid expression messages.
 */
static void print_invalid_expression_error(const ParsedExpression* expression)
{
    if (expression->type == QUERY_INVALID_LENGTH) {
        fprintf(stderr,
                "Query \"%s\" is invalid. Lengths must be integers between "
                "3 and 13.\n",
                expression->originalText);
    } else if (expression->type == QUERY_INVALID_PATTERN) {
        fprintf(stderr,
                "Query \"%s\" is not valid. Patterns must contain at least "
                "one wildcard and between 3 and 13 letters/wildcards\n",
                expression->originalText);
    } else {
        fprintf(stderr,
                "Clue \"%s\" not valid. Clues must contain only letters "
                "(and at least one letter).\n",
                expression->clue == NULL ? expression->originalText
                                         : expression->clue);
    }
}

/**
 * @brief Parse, validate, search and print the result for one expression.
 * @param text One command-line or stdin expression to handle.
 * @param sortEnabled True if the --sort option is active.
 * @param thesaurus Loaded thesaurus to search.
 * @return 0 if synonyms were found, 16 if the expression was valid but had no
 *         matches, or 20 if the expression was invalid.
 * @global None.
 * @error Exits with status 3 if allocation fails while handling the
 *        expression.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped structure the processing logic.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, expression handling behaviour.
 */
int process_expression(
        const char* text, bool sortEnabled, const Thesaurus* thesaurus)
{
    ParsedExpression expression = parse_expression(
            text); // Parse input text into structured expression
    WordList results; // List to store matching synonyms
    int exitStatus; // Status code to return

    // Check for any invalid expression types
    if (expression.type == QUERY_INVALID_CLUE
            || expression.type == QUERY_INVALID_LENGTH
            || expression.type == QUERY_INVALID_PATTERN) {
        print_invalid_expression_error(
                &expression); // Print error message for invalid expression
        free_parsed_expression(&expression); // Free memory used by expression
        return EXIT_INVALID_EXPRESSION; // Return error code 20
    }

    initialise_word_list(&results); // Initialize results list
    collect_synonyms(thesaurus, &expression,
            &results); // Populate results with matching synonyms

    if (sortEnabled) { // If sorting is requested
        sort_and_deduplicate(&results); // Sort results and remove duplicates
    }

    print_results(&expression, &results); // Output results for the expression

    exitStatus = results.count > 0 ? EXIT_OK
                                   : EXIT_NONE_FOUND; // Determine exit status
    free_word_list(&results); // Free memory used by results
    free_parsed_expression(&expression); // Free memory used by expression
    return exitStatus; // Return final exit status
}
