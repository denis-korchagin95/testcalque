#ifndef TESTCALQUE_AST_H
#define TESTCALQUE_AST_H 1

#include "array.h"
#include "string.h"
#include "errors.h"

struct ast_test
{
    struct array arguments;
    struct array requirements;
    struct source_position position;
};

struct ast_requirement_argument
{
    struct string * name;
    struct string * value;
};

struct ast_requirement
{
    struct array arguments;
    struct string * name;
    struct string * content;
    struct source_position position;
};


struct ast_test * make_ast_test(void);
struct ast_requirement * make_ast_requirement(void);

#endif /* TESTCALQUE_AST_H */
