#ifndef JCUNIT_SOURCE_H
#define JCUNIT_SOURCE_H 1

#include <stdbool.h>

struct source {
    const char * filename;
};

struct source * make_source(const char * filename, bool without_copying);

#endif /* JCUNIT_SOURCE_H */
