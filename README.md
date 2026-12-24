# Synonym finder

A command line word finder in C: it lists the synonyms of a word and filters them by length or by pattern. The program is called `uqsynonym`.

**Contents**

- [Quick start](#quick-start)
- [Queries](#queries)
- [Options](#options)
- [Word lists](#word-lists)
- [Exit codes](#exit-codes)
- [Code and tests](#code-and-tests)
- [Background and use of AI](#background-and-use-of-ai)

## Quick start

You need Linux (or WSL on Windows), `gcc` and `make`.

```console
$ make
$ ./uqsynonym --sort 'bright#7' 'quiet/s....t'
##### Synonyms of word "bright" (length 7):
radiant
shining
##### Synonyms of word "quiet" (matching pattern "s....t"):
silent
```

## Queries

| Query | Result |
| --- | --- |
| `quiet` | All synonyms of "quiet" |
| `bright#7` | Only synonyms with 7 letters |
| `quiet/s....t` | Only synonyms that fit the pattern; `.` is any letter |

You can give several queries at once. Without a query, the program asks for one until you press Ctrl+D. Put a query with `#` in quotes, so that the shell does not change it.

## Options

- `--sort` sorts the synonyms and removes duplicates.
- `--thesaurus file` uses your own word list.

## Word lists

A word list is a text file with one group of synonyms per line, separated by commas:

```text
big,large,huge,vast,giant,enormous
fast,quick,rapid,swift,speedy,brisk
```

The included [sample list](data/synonyms.txt) is small. To build the program with another default list:

```bash
make clean && make THESAURUS=/path/to/list.txt
```

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | At least one synonym found |
| 2 | Wrong command line |
| 3 | Out of memory |
| 10 | The word list cannot be read |
| 12 | The word list has an invalid line |
| 16 | No synonyms found |
| 20 | Invalid query |

## Code and tests

| File | Job |
| --- | --- |
| `uqsynonym.c` | Command line and typed queries |
| `queryProcessing.c` | Checks a query, filters, sorts and prints the results |
| `thesaurus.c` | Reads and checks the word list |
| `splitFields.c` | Splits a line at the commas |

`make test` runs 36 checks: valid and invalid queries, broken word lists, and exit codes. They pass on Ubuntu with `gcc`, also with AddressSanitizer and UndefinedBehaviorSanitizer, which look for memory errors.

## Background and use of AI

This project started as an assignment for CSSE2310 at The University of Queensland in Semester 1, 2026. This is not the submitted version: bugs found later are fixed, and the course library and word list are replaced.

The `@ai` tags in the code describe how AI was used in the original coursework. The later clean-up, bug fixes, tests and replacement code were made with Claude.

If you take this course, do your own work: copying from here is academic misconduct.

Related projects: [mini-build-tool](https://github.com/japatan/mini-build-tool) and [llm-chat-server](https://github.com/japatan/llm-chat-server).
