/** @file thesaurus.c
 * @author Dzaky Razzansyah
 * @brief Thesaurus loading, validation and cleanup helpers for uqsynonym.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 */

#include "thesaurus.h"
#include "splitFields.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_BUFFER_SIZE 80
#define INITIAL_ENTRY_CAPACITY 16

/**
 * @param filename Name of the thesaurus file to open.
 * @return A readable file stream positioned at the start of filename.
 * @global None.
 * @error Prints the required file error message to stderr and exits with
 *        status 10 if the file cannot be opened for reading.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails AI replaced some of the variables to constants
 * @ref CSSE2310 A1 specification, file error handling.
 */
FILE* open_thesaurus_or_exit(const char* filename)
{
    FILE* file = fopen(filename, "r");

    if (file == NULL) {
        fprintf(stderr, "uqsynonym: can't read from file \"%s\"\n", filename);
        exit(EXIT_FILE_ERROR);
    }
    return file;
}

/**
 * @brief Grow a character buffer to double its current capacity.
 * @param buffer Existing allocated buffer.
 * @param bufferSize Pointer to the current buffer capacity.
 * @return Pointer to the resized buffer.
 * @global None.
 * @error Exits with status 3 if memory allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails ChatGPT suggested splitting resize logic into a helper to reduce
 *     function size and improve readability.
 */
static char* resize_buffer_or_exit(char* buffer, size_t* bufferSize)
{
    char* resized = realloc(buffer, (*bufferSize) * 2);

    if (resized == NULL) {
        free(buffer);
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }

    *bufferSize *= 2;
    return resized;
}

/**
 * @param stream Readable stream to consume a single line from.
 * @return A newly allocated string containing the next input line without the
 *         trailing newline, or NULL if EOF is encountered before any
 *         characters are read.
 * @global None.
 * @error Returns NULL on EOF before any characters are read. Exits with
 *        status 3 if memory allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails ChatGPT helped improve logic and suggested splitting the resize
 *     logic into a helper to reduce function size.
 * @ref Week 3.2 Ed practice read_line pattern.
 */
char* read_line(FILE* stream)
{
    // Initial buffer allocation size
    size_t bufferSize = INITIAL_BUFFER_SIZE;
    // Number of characters read into the buffer so far
    size_t numRead = 0;
    // Temporary variable to hold the next character from stream
    int nextChar;
    // Allocate memory for the line buffer
    char* buffer = malloc(bufferSize);

    // Check for allocation failure
    if (buffer == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }

    while (1) {
        // Read the next character from the stream
        nextChar = fgetc(stream);

        // If EOF is reached before reading any character, clean up and return
        // NULL
        if (nextChar == EOF && numRead == 0) {
            free(buffer);
            return NULL;
        }

        // If buffer is full, resize it to accommodate more characters
        if (numRead == bufferSize - 1) {
            buffer = resize_buffer_or_exit(buffer, &bufferSize);
        }

        // If newline or EOF is encountered, terminate the string and return it
        if (nextChar == '\n' || nextChar == EOF) {
            buffer[numRead] = '\0';
            return buffer;
        }

        // Store the read character into the buffer and increment the count
        buffer[numRead++] = (char)nextChar;
    }
}

/**
 * @param word Word from a thesaurus line.
 * @return true if word contains at least one letter and nothing except
 *         letters; otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails AI wrote code
 */
static bool is_valid_word(const char* word)
{
    int index = 0; // Index to iterate through characters

    if (word[0] == '\0') { // Empty string is invalid
        return false;
    }

    while (word[index] != '\0') { // Iterate through each character
        if (!isalpha((unsigned char)word[index])) { // Non-letter character
                                                    // if found, invalid
            return false;
        }
        index++;
    }
    return true; // All characters are letters
}

/**
 * @param entry One thesaurus entry to validate.
 * @return true if the entry contains at least two distinct words made only of
 *         letters; otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails AI wrote code
 */
static bool entry_is_valid(const ThesaurusEntry* entry)
{
    size_t firstIndex; // Index for first word
    size_t secondIndex; // Index for second word in comparison

    if (entry->wordCount < 2) { // Must contain at least two words
        return false;
    }

    // Check all words are valid (only letters)
    for (firstIndex = 0; firstIndex < entry->wordCount; firstIndex++) {
        if (!is_valid_word(entry->words[firstIndex])) {
            return false;
        }
    }

    // Check for duplicates among words (case-insensitive)
    for (firstIndex = 0; firstIndex < entry->wordCount; firstIndex++) {
        for (secondIndex = firstIndex + 1; secondIndex < entry->wordCount;
                secondIndex++) {
            if (strcasecmp(entry->words[firstIndex], entry->words[secondIndex])
                    == 0) { // If duplicate word found, return invalid
                return false;
            }
        }
    }

    return true; // If all checks passed, return valid entry
}

/**
 * @param sourceName Name of the thesaurus source file.
 * @param lineNumber One-based line number being validated.
 * @return never
 * @global None.
 * @error Prints the required thesaurus validation message and exits with
 *        status 12.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails ChatGPT helped structure the loading logic and suggested splitting
 * line parsing
 */
static void invalid_thesaurus_line(const char* sourceName, int lineNumber)
{
    fprintf(stderr, "%s:%d invalid line found in thesaurus file\n", sourceName,
            lineNumber);
    exit(EXIT_INVALID_THESAURUS);
}

/**
 * @param line Writable line buffer containing comma-separated words. The entry
 *        takes ownership of it.
 * @param entry Entry to fill in; its words point inside line. It
 *        must be freed also when the line is not valid.
 * @return true if the line satisfies the thesaurus file format rules,
 *         otherwise false.
 * @global None.
 * @error Returns false for an invalid line.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails ChatGPT helped structure the loading logic and suggested splitting
 * line parsing
 */
static bool parse_entry_line(char* line, ThesaurusEntry* entry)
{
    entry->originalLine = line;
    entry->words = split_fields(line, ',', &entry->wordCount);

    if (entry->words == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }
    return entry_is_valid(entry);
}

/**
 * @param file Readable thesaurus stream.
 * @param sourceName Name of the thesaurus file for storage and error output.
 * @return A Thesaurus containing every parsed line from file.
 * @global None.
 * @error Exits with status 12 if the file contains an invalid line, status 10
 *        if reading fails (for example, the name is a directory), or status 3
 *        if memory allocation fails. The loaded entries are freed and the file
 *        is closed first when the content of the file is the problem.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails ChatGPT helped structure the loading logic and suggested splitting
 * line parsing
 * @ref CSSE2310 A1 specification, thesaurus file format.
 */
Thesaurus load_thesaurus(FILE* file, const char* sourceName)
{
    int lineNumber = 0; // Track current line number for error reporting
    int capacity
            = INITIAL_ENTRY_CAPACITY; // Initial allocated capacity for entries
    char* line; // Buffer to hold each line read from the file
    Thesaurus thesaurus;

    // Allocate memory for the entries array and copy the source name
    thesaurus.entries = malloc(sizeof(ThesaurusEntry) * capacity);
    thesaurus.entryCount = 0;
    thesaurus.sourceName = strdup(sourceName);

    // Exit if memory allocation failed
    if (thesaurus.entries == NULL || thesaurus.sourceName == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_OUT_OF_MEMORY);
    }

    // Read each line from the file
    while ((line = read_line(file)) != NULL) {
        // Resize the entries array if capacity is reached
        if (thesaurus.entryCount == capacity) {
            ThesaurusEntry* resized = realloc(
                    thesaurus.entries, sizeof(ThesaurusEntry) * capacity * 2);
            if (resized == NULL) {
                fprintf(stderr, "Out of memory\n");
                exit(EXIT_OUT_OF_MEMORY);
            }
            thesaurus.entries = resized;
            capacity *= 2;
        }

        lineNumber++; // Increment line number after successfully reading a line

        // Parse the line into the next free entry. The entry is counted before
        // the result is checked, so free_thesaurus() also frees a bad line.
        bool lineIsValid = parse_entry_line(
                line, &thesaurus.entries[thesaurus.entryCount]);
        thesaurus.entryCount++;
        if (!lineIsValid) {
            free_thesaurus(&thesaurus);
            fclose(file);
            invalid_thesaurus_line(sourceName, lineNumber);
        }
    }

    // read_line() also stops on a read error, for example on a directory
    if (ferror(file)) {
        free_thesaurus(&thesaurus);
        fclose(file);
        fprintf(stderr, "uqsynonym: can't read from file \"%s\"\n",
                sourceName);
        exit(EXIT_FILE_ERROR);
    }

    return thesaurus; // Return fully loaded thesaurus
}

/**
 * @param thesaurus Thesaurus object whose dynamically allocated contents are
 *        to be released.
 * @return None.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool Claude
 * @aidetails Claude helped write this cleanup helper.
 */
void free_thesaurus(Thesaurus* thesaurus)
{
    int entryIndex;

    /* Nothing to free if the pointer itself is NULL. */
    if (thesaurus == NULL) {
        return;
    }

    /* Free memory owned by each thesaurus entry. */
    for (entryIndex = 0; entryIndex < thesaurus->entryCount; entryIndex++) {
        /*
         * words is the heap-allocated array returned by split_fields().
         */
        free(thesaurus->entries[entryIndex].words);

        /*
         * originalLine is the heap-allocated buffer that stores the actual
         * characters for all words in this entry.
         */
        free(thesaurus->entries[entryIndex].originalLine);
    }

    /* Free the dynamic array of entries. */
    free(thesaurus->entries);

    /* Free the copied source filename string. */
    free(thesaurus->sourceName);

    /* Reset fields so the structure is left in a safe empty state. */
    thesaurus->entries = NULL;
    thesaurus->sourceName = NULL;
    thesaurus->entryCount = 0;
}
