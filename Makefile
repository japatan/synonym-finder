CC ?= gcc
CFLAGS ?= -g -O1
ALL_CFLAGS = -std=gnu99 -Wall -Wextra -pedantic $(CFLAGS)

# Word list that is used without --thesaurus. To use another one:
#   make clean && make THESAURUS=/path/to/list.txt
THESAURUS = $(CURDIR)/data/synonyms.txt

PROG = uqsynonym
OBJECTS = uqsynonym.o thesaurus.o queryProcessing.o splitFields.o

.PHONY: all test clean
.DEFAULT_GOAL := all

all: $(PROG)

$(PROG): $(OBJECTS)
	$(CC) $(ALL_CFLAGS) -o $@ $(OBJECTS) $(LDFLAGS)

uqsynonym.o: CPPFLAGS += '-DDEFAULT_THESAURUS="$(THESAURUS)"'
uqsynonym.o: uqsynonym.c queryProcessing.h thesaurus.h Makefile
thesaurus.o: thesaurus.c thesaurus.h splitFields.h
queryProcessing.o: queryProcessing.c queryProcessing.h thesaurus.h
splitFields.o: splitFields.c splitFields.h

%.o: %.c
	$(CC) $(ALL_CFLAGS) $(CPPFLAGS) -c -o $@ $<

test: $(PROG)
	bash tests/run_tests.sh

clean:
	rm -f $(OBJECTS) $(PROG)
