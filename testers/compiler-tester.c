#include <stdlib.h>

#include "../headers/token.h"
#include "../headers/compiler.h"
#include "../headers/errors.h"
#include "../headers/application.h"
#include "../headers/source.h"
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

    struct array sources = {NULL, 0, 0};

    fetch_sources(argc, argv, &sources);

    return compile_test_suite(sources.items[0]) == NULL;
}
