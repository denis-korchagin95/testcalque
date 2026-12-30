#ifndef TESTCALQUE_PRINT_H
#define TESTCALQUE_PRINT_H 1

#include <stdio.h>

#include "token.h"
#include "ast.h"

void print_token(struct token * token, FILE * output);
void print_ast_test(struct ast_test * test, FILE * output);
void print_ast_requirement(struct ast_requirement * requirement, FILE * output);

#endif /* TESTCALQUE_PRINT_H */
