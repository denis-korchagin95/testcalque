#include <stdio.h>
#include <stdlib.h>

#include "../headers/token.h"
#include "../headers/print.h"
#include "../headers/parse.h"
#include "../headers/errors.h"
#include "../headers/allocator.h"
#include "../headers/util.h"


int main(int argc, char * argv[])
{
    if (argc <= 1) {
        testcalque_fatal_error("No specified args!");
    }

    if (atexit(cleanup) != 0) {
        testcalque_fatal_error("Can't register atexit handler!");
    }

    memory_blob_pool_init_pools();

    struct tokenizer_context context;
    init_tokenizer_context(&context, argv[1]);

    struct array * tests = parse_test_suite(&context);

    struct ast_test * test = tests->items[0];

    print_ast_test(test, stdout);

    free_tokenizer_context(&context);

    return 0;
}
