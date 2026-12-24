/** @file splitFields.c
 * @author Dzaky Razzansyah
 * @brief Splits one line of text into fields.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool Claude
 * @aidetails Claude wrote this file to replace a university library.
 */

#include "splitFields.h"

#include <stdlib.h>
#include <string.h>

/**
 * @brief Split a line into fields without copying the text.
 * @param line Writable text. Every separator in it is replaced with '\0'.
 * @param separator Character between two fields.
 * @param fieldCount Destination for the number of fields. It is always at
 *        least 1, because an empty line holds one empty field.
 * @return Newly allocated, NULL-terminated array of pointers into line. The
 *         caller frees the array, but not the single fields.
 * @global None.
 * @error Returns NULL if memory allocation fails.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool Claude
 * @aidetails Claude wrote this function.
 */
char** split_fields(char* line, char separator, size_t* fieldCount)
{
    size_t count = 1;
    char* position;
    char** fields;

    for (position = strchr(line, separator); position != NULL;
            position = strchr(position + 1, separator)) {
        count++;
    }

    fields = malloc(sizeof(char*) * (count + 1));
    if (fields == NULL) {
        return NULL;
    }

    fields[0] = line;
    for (size_t index = 1; index < count; index++) {
        position = strchr(fields[index - 1], separator);
        *position = '\0';
        fields[index] = position + 1;
    }
    fields[count] = NULL;
    *fieldCount = count;
    return fields;
}
