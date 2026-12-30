#ifndef TESTCALQUE_SOURCE_H
#define TESTCALQUE_SOURCE_H 1

#include <stdbool.h>

struct source {
    const char * filename;
};

struct source * make_source(const char * filename, bool without_copying);

#endif /* TESTCALQUE_SOURCE_H */
