/** @file thesaurus.h
 * @author Dzaky Razzansyah
 * @brief Thesaurus data structures and loading helpers for uqsynonym.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 */

#ifndef THESAURUS_H
#define THESAURUS_H

#include <stddef.h>
#include <stdio.h>

/**
 * @brief Constants to hold exit values.
 * @ai Inspiration
 * @aitool ChatGPT
 * @aidetails Summarized and suggested to use constants for exit status
 */
typedef enum {
    EXIT_OK = 0,
    EXIT_USAGE = 2,
    EXIT_OUT_OF_MEMORY = 3,
    EXIT_FILE_ERROR = 10,
    EXIT_INVALID_THESAURUS = 12,
    EXIT_NONE_FOUND = 16,
    EXIT_INVALID_EXPRESSION = 20
} ExitStatus;

/**
 * @brief One comma-separated line from the thesaurus file.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails Created the typedef from struct
 */
typedef struct {
    char* originalLine; ///< Full line stored as a writable string
    char** words; ///< Array of pointers to each word
    size_t wordCount; ///< Number of words in this line
} ThesaurusEntry;

/**
 * @brief Represents the entire thesaurus file loaded into memory.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 * @aidetails Created the typedef from struct
 */
typedef struct {
    ThesaurusEntry* entries; ///< Dynamic array of thesaurus entries (lines).
    int entryCount; ///< Number of populated entries.
    char* sourceName; ///< Filename used to load this thesaurus, for error
                      ///< messages.
} Thesaurus;

/* Read and return one line from stream, heap-allocated, excluding newline */
char* read_line(FILE* stream);

/* Open the thesaurus file by name, or print an error and exit on failure */
FILE* open_thesaurus_or_exit(const char* filename);

/* Parse all lines from file into a Thesaurus struct, tagged with sourceName */
Thesaurus load_thesaurus(FILE* file, const char* sourceName);

/* Free all memory owned by the thesaurus, including entries and words */
void free_thesaurus(Thesaurus* thesaurus);

#endif // THESAURUS_H
