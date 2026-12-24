/** @file splitFields.h
 * @author Dzaky Razzansyah
 * @brief Splits one line of text into fields.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool Claude
 * @aidetails Claude wrote this file to replace a university library.
 */

#ifndef SPLITFIELDS_H
#define SPLITFIELDS_H

#include <stddef.h>

/* Split line in place at every separator and return the list of fields */
char** split_fields(char* line, char separator, size_t* fieldCount);

#endif // SPLITFIELDS_H
