/** @file uqsynonym.c
 * @author Dzaky Razzansyah
 * @brief Main entry point and top-level control flow for the uqsynonym
 *        program.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 */

#include "thesaurus.h"
#include "queryProcessing.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The Makefile sets this to the sample list in the data directory.
#ifndef DEFAULT_THESAURUS
#define DEFAULT_THESAURUS "data/synonyms.txt"
#endif

/// Thesaurus path used when --thesaurus is not given.
static const char* const defaultThesaurus = DEFAULT_THESAURUS;
/// Welcome message printed in interactive mode.
static const char* const welcomeMessage = "Welcome to uqsynonym\n";
/// Prompt printed before each stdin expression.
static const char* const prompt = "Enter query or clue: ";

/**
 * @brief Stores all command-line configuration settings for the program.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped structure the parsing logic and comments.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, command-line argument rules.
 * @ref CSSE2310 Style Guide v4.03, Section 7.4.
 */
typedef struct {
    const char* thesaurusFile; ///< Chosen thesaurus filename (path).
    bool sortEnabled; ///< True if --sort was provided.
    int firstExpressionIndex; ///< argv index of the first expression.
} ProgramOptions;

/**
 * @brief Print the required usage message and terminate the program.
 * @param None.
 * @return never.
 * @global None.
 * @error Always exits the program with status 2 after printing the usage line
 *        to stderr.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write and refine this helper.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, command-line usage error behaviour.
 */
static void usage_error(void)
{
    fprintf(stderr,
            "Usage: uqsynonym [--thesaurus filename] [--sort] "
            "[clue|query ...]\n");
    exit(EXIT_USAGE);
}

/**
 * @brief Check whether an argument string is empty.
 * @param argument Command-line argument to inspect.
 * @return true if the argument has zero length, otherwise false.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT suggested this helper.
 * @aitool ChatGPT
 */
static bool is_empty_argument(const char* argument)
{
    return argument[0] == '\0';
}

/**
 * @brief Check whether any command-line argument is an empty string.
 * @param argc Number of command-line arguments provided to the program.
 * @param argv Array of argument strings supplied on program startup.
 * @return None.
 * @global None.
 * @error Exits the program with status 2 after printing the usage message if
 *        any argument is an empty string.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped split command-line validation into helpers.
 * @aitool ChatGPT
 */
static void validate_non_empty_arguments(int argc, char** argv)
{
    int index;

    for (index = 1; index < argc; index++) {
        if (is_empty_argument(argv[index])) {
            usage_error();
        }
    }
}

/**
 * @brief Apply the `--sort` option to the parsed program options.
 * @param options Program options structure being updated.
 * @param sortSeen Pointer to flag tracking whether `--sort` was already seen.
 * @return None.
 * @global None.
 * @error Exits the program with status 2 after printing the usage message if
 *        `--sort` appears more than once.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped split command-line parsing into smaller helpers.
 * @aitool ChatGPT
 */
static void handle_sort_option(ProgramOptions* options, bool* sortSeen)
{
    if (*sortSeen) {
        usage_error();
    }

    options->sortEnabled = true;
    *sortSeen = true;
}

/**
 * @brief Apply the `--thesaurus` option to the parsed program options.
 * @param options Program options structure being updated.
 * @param thesaurusSeen Pointer to flag tracking whether `--thesaurus` was
 *        already seen.
 * @param argc Number of command-line arguments provided to the program.
 * @param argv Array of argument strings supplied on program startup.
 * @param index Pointer to the current argument index.
 * @return None.
 * @global None.
 * @error Exits the program with status 2 after printing the usage message if
 *        `--thesaurus` is repeated, missing its filename, or followed by an
 *        empty filename.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped split command-line parsing into smaller helpers.
 * @aitool ChatGPT
 */
static void handle_thesaurus_option(ProgramOptions* options,
        bool* thesaurusSeen, int argc, char** argv, int* index)
{
    if (*thesaurusSeen || *index + 1 >= argc
            || is_empty_argument(argv[*index + 1])) {
        usage_error();
    }

    options->thesaurusFile = argv[*index + 1];
    *thesaurusSeen = true;
    *index += 2;
}

/**
 * @brief Parse command-line options until the first expression is found.
 * @param argc Number of command-line arguments provided to the program.
 * @param argv Array of argument strings supplied on program startup.
 * @param options Program options structure being filled in.
 * @return None.
 * @global None.
 * @error Exits the program with status 2 after printing the usage message if
 *        an invalid option is encountered.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped split command-line parsing into smaller helpers.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, command-line argument rules.
 */
static void parse_option_arguments(
        int argc, char** argv, ProgramOptions* options)
{
    bool sortSeen = false;
    bool thesaurusSeen = false;
    int index = 1;

    while (index < argc) {
        if (strcmp(argv[index], "--sort") == 0) {
            handle_sort_option(options, &sortSeen);
            index++;
        } else if (strcmp(argv[index], "--thesaurus") == 0) {
            handle_thesaurus_option(
                    options, &thesaurusSeen, argc, argv, &index);
        } else if (strncmp(argv[index], "--", 2) == 0) {
            usage_error();
        } else {
            options->firstExpressionIndex = index;
            return;
        }
    }
}

/**
 * @brief Parse command-line arguments and record option settings.
 * @param argc Number of command-line arguments provided to the program.
 * @param argv Array of argument strings supplied on program startup.
 * @return A ProgramOptions structure containing the selected thesaurus file,
 *         whether sorting is enabled, and the index of the first expression.
 * @global None.
 * @error Exits the program with status 2 after printing the usage message if
 *        the command line is invalid.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped structure the parsing logic and split it into
 *     smaller helper functions.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, command-line argument rules.
 * @ref CSSE2310 Style Guide v4.03, Section 7.4.
 */
static ProgramOptions parse_command_line(int argc, char** argv)
{
    ProgramOptions options = {defaultThesaurus, false, argc};

    validate_non_empty_arguments(argc, argv);
    parse_option_arguments(argc, argv, &options);

    return options;
}

/**
 * @brief Handle all command-line expressions and accumulate the exit status.
 * @param options Parsed program options from the command line.
 * @param thesaurus Loaded thesaurus to search.
 * @param argc Number of command-line arguments supplied.
 * @param argv Array of command-line argument strings.
 * @return The maximum expression exit status seen while processing all
 *         command-line expressions.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this top-level mode handler.
 * @aitool ChatGPT
 */
static int process_command_line_mode(const ProgramOptions* options,
        const Thesaurus* thesaurus, int argc, char** argv)
{
    int exitStatus = EXIT_OK;
    int index;

    // Iterate over every expression supplied on the command line
    for (index = options->firstExpressionIndex; index < argc; index++) {
        // Process the expression and keep the worst-case exit status seen
        exitStatus = merge_exit_status(exitStatus,
                process_expression(
                        argv[index], options->sortEnabled, thesaurus));
    }

    return exitStatus;
}

/**
 * @brief Read expressions from stdin until EOF and process them.
 * @param options Parsed program options from the command line.
 * @param thesaurus Loaded thesaurus to search.
 * @return The maximum expression exit status seen while processing stdin
 *         expressions, or 0 if EOF occurs before any expression is read.
 * @global None.
 * @error None.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write this top-level mode handler.
 * @aitool ChatGPT
 * @ref CSSE2310 A1 specification, interactive program behaviour.
 */
static int process_stdin_mode(
        const ProgramOptions* options, const Thesaurus* thesaurus)
{
    char* line;
    int exitStatus = EXIT_OK; // Start with a clean exit status

    printf("%s", welcomeMessage);

    while (true) {
        printf("%s", prompt);
        fflush(stdout);

        line = read_line(stdin);
        if (line == NULL) {
            break;
        }

        exitStatus = merge_exit_status(exitStatus,
                process_expression(line, options->sortEnabled, thesaurus));
        free(line);
    }

    return exitStatus;
}

/**
 * @brief Run the uqsynonym program.
 * @param argc Number of command-line arguments supplied on startup.
 * @param argv Array of command-line argument strings.
 * @return Process exit status as defined by the assignment specification.
 * @global None.
 * @error May terminate the program early via helper functions if the command
 *        line or thesaurus file is invalid.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aidetails ChatGPT helped write the overall control flow and comments.
 * @aitool ChatGPT
 */
int main(int argc, char** argv)
{
    ProgramOptions options = parse_command_line(argc, argv);
    FILE* thesaurusFile = open_thesaurus_or_exit(options.thesaurusFile);
    Thesaurus thesaurus = load_thesaurus(thesaurusFile, options.thesaurusFile);
    int exitStatus;

    fclose(thesaurusFile);

    if (options.firstExpressionIndex < argc) {
        // One or more expressions were supplied on the command line
        exitStatus
                = process_command_line_mode(&options, &thesaurus, argc, argv);
    } else {
        // No expressions on the command line, fall back to interactive stdin
        // mode
        exitStatus = process_stdin_mode(&options, &thesaurus);
    }

    free_thesaurus(&thesaurus);
    return exitStatus;
}
