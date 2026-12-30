#include <string.h>

#include "headers/array.h"
#include "headers/allocator.h"

#define ARRAY_INITIAL_CAPACITY (4)

void array_append(struct array * array, void * item)
{
    if (array->count == array->capacity) {
        unsigned int capacity = array->capacity == 0 ? ARRAY_INITIAL_CAPACITY : array->capacity * 2;
        void ** items = memory_blob_pool_alloc(&memory_pool, capacity * sizeof(void *));

        if (array->count > 0) {
            memcpy(items, array->items, array->count * sizeof(void *));
        }
        array->items = items;
        array->capacity = capacity;
    }
    array->items[array->count++] = item;
}
