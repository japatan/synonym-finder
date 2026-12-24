/** @file queryProcessing.h
 * @author Dzaky Razzansyah
 * @brief Query parsing, matching and result printing helpers for uqsynonym.
 * @ai Wrote Code
 * @ai Wrote Comments
 * @aitool ChatGPT
 */

#ifndef QUERYPROCESSING_H
#define QUERYPROCESSING_H

#include <stdbool.h>

#include "thesaurus.h"

int merge_exit_status(int currentStatus, int newStatus);
int process_expression(
        const char* text, bool sortEnabled, const Thesaurus* thesaurus);

#endif // QUERYPROCESSING_H
