#include <memory.h>


#include "headers/ast.h"
#include "headers/allocator.h"


struct ast_test * make_ast_test(void)
{
    return memory_blob_pool_alloc_zeroed(&memory_pool, sizeof(struct ast_test));
}

struct ast_requirement * make_ast_requirement(void)
{
    return memory_blob_pool_alloc_zeroed(&memory_pool, sizeof(struct ast_requirement));
}
