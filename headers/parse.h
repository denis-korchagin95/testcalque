#ifndef JCUNIT_PARSE_H
#define JCUNIT_PARSE_H 1

#include "token.h"
#include "array.h"

struct array * parse_test_suite(struct tokenizer_context * context);

#endif /* JCUNIT_PARSE_H */
