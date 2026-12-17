/// TESTFILE: minitest_made_big.c
///
/// Testing for miniarena.h:
/// We check that the function 
///
/// COMMAND: cc -Wall -Wextra -std=c11 -g -DMA_IMPLEMENTATION -o minitest_was_allocated minitest_was_allocated.c
///
#include "../miniarena.h"

#include <stdio.h>

int main(void) {
    mini_arena arena = ma_new_with_size(1, MA_DEFAULT_CHUNK_SIZE);
    const size_t array_len =  1*1024; // 4KiB
    const size_t array_size = sizeof(int32_t) * array_len;

    {
        int* array = ma_alloc(&arena, array_size);

        fprintf(stderr, "&array1: %p\n", array);

        for(size_t i = 0; i < (array_len); ++i) {
            if(!ma_was_allocated(&arena, &array[i])) {
                return 1;
            }
        }
    }

    {
        int* array = malloc(array_size);
        assert(array != NULL);
        
        fprintf(stderr, "&array2: %p\n", array);
        
        for(size_t i = 0; i < (array_len); ++i) {
            if(ma_was_allocated(&arena, &array[i])) {
                return 1;
            }
        }
    }

    fprintf(stderr, "\n");

    { // printing Arena info
        fprintf(stderr, "ARENA INFO\n");
        fprintf(stderr, "|  \\_ count: %zu\n", arena.count);

        for(size_t i = 0; i < arena.count; ++i) {
            fprintf(stderr, "|  \\_ CHUNK[%zu]:\n", i);
            fprintf(stderr, "|  |   \\_ size: %zuKib\n", arena.chunks[i]->size/1024);
            fprintf(stderr, "|  |   \\_ len:  %zu\n", arena.chunks[i]->len);
            fprintf(stderr, "|  |   \\_ data: %p\n",  arena.chunks[i]->data);
        }
    }

    ma_free(&arena);

    return 0;
}