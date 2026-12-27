/*
    miniarena - v0.1.2 - MIT

    MINIARENA LIBRARY (STB-STYLE)

    Simple arena allocator in C

    # Macro Interface

        All these macros are `#define`d by the user before including miniarena.h

    ## Flags

        Enable or disable certain aspects of miniarena.h

        - MA_IMPLEMENTATION - Enable definitions of the functions. By default only declarations are included.

    ## Redefinable Macros

            Redefine default behaviors of miniarena.h

        - #define MA_ASSERT         (default to libc)
        - #define MA_MALLOC         (default to libc)
        - #define MA_REALLOC        (default to libc)
        - #define MA_FREE           (default to libc)

   --------------------------------------------------------------------------------
   LICENSE: MIT

   Copyright (c) 2026 @Nickys0 <https://github.com/Nickys0>

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in all
   copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
   SOFTWARE.
*/
#ifndef _MINI_ARENA_H
#define _MINI_ARENA_H

#include <stdalign.h>   // alignof
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>     // assert and static_assert
#include <stdbool.h>

#if !defined(MA_ASSERT)
    #define MA_ASSERT(expr) assert((expr))
#endif

#if !defined(MA_MALLOC) && !defined(MA_FREE) && !defined(MA_REALLOC)
    #define MA_MALLOC(bytes)        malloc((bytes))
    #define MA_FREE(ptr)            free((ptr))
    #define MA_REALLOC(old, nbytes) realloc((old), (nbytes))
#endif

#define MA_DEFAULT_CHUNK_COUNT 4
#define MA_DEFAULT_CHUNK_SIZE  (4*1024*1024) // 4MiB

#if defined(_MSC_VER)
    // MSVC doesn't defines max_align_t therefore we need to do it ourselves
    #define MA_ALIGNMENT           alignof(double)
#else
    #define MA_ALIGNMENT           alignof(max_align_t)
#endif

// Once allocated a chunk must not be realloc'd only free'd
typedef struct arena_chunk {
    size_t    size;     // Number of bytes that can hold
    size_t    len;      // Number of bytes allocated
    uint8_t   data[];
} ma_chunk;

typedef struct mini_arena {
    ma_chunk** chunks;
    size_t     count;   // Number of chunks allocated
} mini_arena;

/// Creates a new arena based on `MA_DEFAULT_CHUNK_COUNT` and `MA_DEFAULT_CHUNK_SIZE`
mini_arena ma_new(/* 4 chunks of 4MiB each */);

/// Creates a new arena with `count` chunk(s) each with size equal to `chunk_size`
///
/// if `count` == 0 || `chunk_size` == 0 then an empty arena is returned
mini_arena ma_new_with_size(size_t count, size_t chunk_size);

/// Creates a new chunk in the arena based on and `MA_DEFAULT_CHUNK_SIZE`
///
/// @ASSERT: mini_arena != NULL
mini_arena* ma_expand(mini_arena*);

/// Creates a new chunk in the arena with size equal to `nbytes`
///
/// @ASSERT: mini_arena != NULL
/// 
/// if `nbytes` == 0 the arena remains unchanged
mini_arena* ma_expand_with_size(mini_arena*, size_t nbytes); // Creates a new chunk with size <nbytes>

/// Creates `count` chunks each with size `nbytes`
///
/// @ASSERT: mini_arena != NULL
///
/// if `count` == 0 || `nbytes` == 0 then NULL is returned
mini_arena* ma_expand_n_with_size(mini_arena*, size_t count, size_t nbytes);

/// allocates `nbytes` in the arena and returns the resulting pointer
/// aligned based on MA_ALIGNMENT
///
/// @ASSERT: mini_arena != NULL
///
/// if `nbytes` == 0 then NULL is returned
void* ma_alloc(mini_arena*, size_t nbytes);

/// allocates `nbytes` in the arena and returns the resulting pointer aligned
/// based on `alignment`
///
/// @ASSERT: mini_arena != NULL
/// @ASSERT: alignment must be a power of 2
///
/// if `nbytes` == 0 then NULL is returned
void* ma_alloc_with_alignment(mini_arena*, size_t nbytes, size_t alignment);

/// reallocates an already allocated ptr `old` `old_size` with `new_nbytes`
/// bytes aligned on MA_ALIGNMENT
///
/// @ASSERT: mini_arena != NULL
///
/// If `new_bytes` <= `old_size` then `old` is returned.
/// if `old` == NULL || `old_size` == 0 this function acts like 'ma_alloc'
///  was called
void* ma_realloc(mini_arena*, void* old, size_t old_size, size_t new_nbytes);

/// reallocates an already allocated ptr `old` `old_size` with `new_nbytes`
/// bytes aligned on `alignment`
///
/// @ASSERT: mini_arena != NULL
/// @ASSERT: alignment must be a power of 2
///
/// If `new_bytes` <= `old_size` then `old` is returned.
/// if `old` == NULL || `old_size` == 0 this function acts like
///  'ma_alloc_with_allignment' was called
void* ma_realloc_with_alignment(mini_arena*, void* old, size_t old_size, size_t new_bytes, size_t alignment);

/// checks if `ptr` was allocated inside the arena.
///
/// @ASSERT: mini_arena != NULL
///
/// if mini_arena or `ptr` is NULL false is returned
bool ma_was_allocated(mini_arena*, void* ptr);

/// Free's the arena all at once
///
/// @ASSERT: mini_arena != NULL
///
/// If the arena is empty then nothing is cleared (ma->count == 0)
void ma_free(mini_arena*);

/// Sets all the chunk's len to zero
/// 
/// @ASSERT: mini_arena != NULL
///
/// If the arena is empty then nothing is cleared (ma->count == 0)
void ma_clear(mini_arena*); 

//////////////////////////////////////////////////////
// Basic example
#if 0
#define MA_IMPLEMENTATION
#include "miniarena.h"
#include <stdio.h>

int main(void) {
    mini_arena arena = ma_new();

    const size_t array_len = 10;
    int* array = ma_alloc(&arena, sizeof(int)*array_len);
    for(size_t i = 0; i < array_len; ++i) {
        array[i] = i * i;
    }

    for(size_t i = 0; i < array_len; ++i) {
        fprintf(stderr, "(0x%lx) [%02zu]: %d\n", (uintptr_t)&array[i], i, array[i]);
    }

    ma_free(&arena);
    return 0;
}
#endif // Basic example
#endif // !_MINI_ARENA_H

/**
 * @brief MINIARENA Implementation section
 */
#if defined(MA_IMPLEMENTATION)  && !defined(__MA_IMPLEMENTED)
#define __MA_IMPLEMENTED

#include <stddef.h>
#include <string.h>

static_assert((MA_ALIGNMENT & (MA_ALIGNMENT - 1)) == 0, "MA_ALIGNMENT must be a power of 2");

static ma_chunk* ma__new_chunk(size_t chunk_size) {
    ma_chunk* chunk = (ma_chunk*)MA_MALLOC(sizeof(ma_chunk) + chunk_size);

    // NOTE: Becouse we let the user decide which kind of allocator to use we may
    //       just return a NULL pointer if the allocation fails instead of crashing
    MA_ASSERT(chunk != NULL);

    chunk->size = chunk_size;
    chunk->len =  0;

    return chunk;
}

// Searches through the chunks to find a slot who has at least <req_size>
static uintptr_t ma__get_available_space(mini_arena* ma, size_t req_size, size_t alignment) {
    MA_ASSERT(ma && (alignment & (alignment - 1)) == 0);

    uintptr_t address = 0x0;

    // @NOTE: becouse we do not set an header (like malloc does) we can't actually
    //        set the req_size to a power of 2 becouse otherwise a lot of bytes will
    //        go wasted

    for(size_t i = 0; i < ma->count; ++i) {
        ma_chunk* chunk = ma->chunks[i];
        MA_ASSERT(chunk->size >= chunk->len); // if it fails is to be considered a bug

        if((chunk->size - chunk->len) < req_size) /* not enough space */ {
            continue;
        }

        const size_t    __lower_bits =          alignment-1;
        const uintptr_t __next_available_byte = (uintptr_t)&(chunk->data[chunk->len]);

        // A bit of weird pointer logic
        const uintptr_t aligned =   (__next_available_byte + __lower_bits) & ~__lower_bits;
        const uintptr_t last_byte = (uintptr_t)&(chunk->data[chunk->size]);

        if(aligned >= last_byte) /* not enough space */ {
            continue;
        }

        if((last_byte - aligned) > req_size) /* it has enough space */ {
            address = aligned;
            chunk->len += ((aligned - __next_available_byte) + req_size);
            break;
        }
    }

    return address;
}

mini_arena ma_new( ) {
    return ma_new_with_size(MA_DEFAULT_CHUNK_COUNT, MA_DEFAULT_CHUNK_SIZE);
}

mini_arena ma_new_with_size(size_t count, size_t chunk_size) {
    mini_arena ma = {0};

    if(count == 0 || chunk_size == 0) {
        return ma;
    }

    ma.count = count;
    ma.chunks = (ma_chunk**)MA_MALLOC(sizeof(ma.chunks)*count);
    MA_ASSERT(ma.chunks != NULL);

    for(size_t i = 0; i < count; ++i) {
        ma.chunks[i] = ma__new_chunk(chunk_size);
    }

    return ma;
}

mini_arena* ma_expand(mini_arena* a) {
    return ma_expand_n_with_size(a, 1, MA_DEFAULT_CHUNK_SIZE);
}

mini_arena* ma_expand_with_size(mini_arena* ma, size_t nbytes) {
    MA_ASSERT(ma != NULL);

    return ma_expand_n_with_size(ma, 1, nbytes);
}

mini_arena* ma_expand_n_with_size(mini_arena* ma, size_t count, size_t nbytes) {
    MA_ASSERT(ma != NULL);

    if(count == 0 || nbytes == 0) {
        return NULL;
    }

    ma->chunks = (ma_chunk**)MA_REALLOC(ma->chunks, sizeof(ma->chunks)*(count + ma->count));
    MA_ASSERT(ma->chunks != NULL);

    for(size_t i = ma->count; i < (ma->count + count); ++i) {
        ma->chunks[i] = ma__new_chunk(nbytes);
    }

    ma->count += count;

    return ma;
}

void* ma_alloc_with_alignment(mini_arena* ma, size_t nbytes, size_t alignment) {
    MA_ASSERT(ma != NULL);

    if(nbytes == 0) {
        return NULL;
    }

    // We search the first available slot with enough space
    // (address is already aligned)
    uintptr_t address = ma__get_available_space(ma, nbytes, alignment);
    if(address == 0x0) /* no available space was found */ {

        // @NOTE: maybe we should add the default chunk size inside the arena
        //        so that it is equal to every arena allocation

        // becouse no available slot was found we create a new chunk with enough
        // space to hold at least nbytes
        const size_t cs = nbytes > MA_DEFAULT_CHUNK_SIZE? nbytes: MA_DEFAULT_CHUNK_SIZE;

        void* d = ma_expand_with_size(ma, cs);

        // We can't directly use the function inside the assert becouse if it was
        // "disable" the function wouldn't be called anymore
        MA_ASSERT(d != NULL);

        address = ma__get_available_space(ma, nbytes, alignment);
    }

    return (void*)address;
}

void* ma_alloc(mini_arena* ma, size_t nbytes) {
    MA_ASSERT(ma != NULL);

    return ma_alloc_with_alignment(ma, nbytes, MA_ALIGNMENT);
}

void* ma_realloc(mini_arena* ma, void* old, size_t old_size, size_t req_size){
    MA_ASSERT(ma != NULL);

    return ma_realloc_with_alignment(ma, old, old_size, req_size, MA_ALIGNMENT);
}

void* ma_realloc_with_alignment(mini_arena* ma, void* old, size_t old_size, size_t req_size, size_t alignment) {
    MA_ASSERT(ma != NULL);    

    if(old == NULL || old_size == 0) {
        return ma_alloc_with_alignment(ma, req_size, alignment);
    }

    if(req_size <= old_size) {
        return old;
    }

    void* mem = ma_alloc_with_alignment(ma, req_size, alignment);
    if(mem == NULL) {
        return NULL;
    }

    memcpy(mem, old, old_size);

    return mem;
}

bool ma_was_allocated(mini_arena* ma, void* ptr) {
    MA_ASSERT(ma != NULL);

    if(ptr == NULL) {
        return false;
    }

    // const uintptr_t address = (uintptr_t)ptr;
    for(size_t i = 0; i < ma->count; ++i) {
        ma_chunk* chunk = ma->chunks[i];
        if(chunk->len == 0) {
            continue;
        }

        if( ptr >= ((void*)(chunk->data)) &&
            ptr <= ((void*)&(chunk->data[chunk->size]))) {
                return true;
        }
    }

    return false;
}

void ma_free(mini_arena* ma) {
    MA_ASSERT(ma != NULL);

    if(ma->count == 0){
        return;
    }

    for(size_t i = 0; i < ma->count; ++i) {
        MA_FREE(ma->chunks[i]);
    }

    MA_FREE(ma->chunks);

    memset(ma, 0, sizeof(*ma));
}

void ma_clear(mini_arena* ma) {
    MA_ASSERT(ma != NULL);

    if(ma->count == 0){
        return;
    }

    for(size_t i = 0; i < ma->count; ++i) {
        ma->chunks[i]->len = 0;
    }
}

#endif
/*
                        ---------- MINIARENA.H ----------

    Revision history:

    !  IMPORTANT: UNTIL RELEASE 1.0.0 WE DO NOT GARANTEE BACKWARD COMPATABILITY
    !             AS THIS IS STILL AN UNSTABLE API

    0.2.0   [2026-12-27] Bug fixes. Better alignment system
                         Better documentation for the functions
                         (+) ma_alloc_with_alignment
                         (+) ma_realloc_with_alignment

    0.1.2   [2026-12-17] changing data type from 'uintptr_t' to 'uint8_t'
                         (+) 'ma_was_allocated' function added

    0.1.1   [2026-11-18] Some internal fixes
                         including assert.h for static_assert

    0.1.0   [2026-10-26] First minor release

    We are following https://semver.org/ so the version has a format MAJOR.MINOR.PATCH:
      - Modifying comments does not update the version.
      - PATCH is incremented in case of a bug fix or refactoring without touching the API.
      - MINOR is incremented when new functions and/or types are added in a way that does
        not break any existing user code. We want to do this in the majority of the situation.
        If we want to delete a certain function or type in favor of another one we should
        just add the new function/type and deprecate the old one in a backward compatible way
        and let them co-exist for a while.
      - MAJOR update should be just a periodic cleanup of the DEPRECATED functions and types
        without really modifying any existing functionality.

      - Breaking backward compatibility in a MINOR release should be considered a bug and
        should be promptly fixed in the next PATCH release.
*/

//                      ---------- IDEAS ----------
//
// TODO: Better naming for 'ma_expand_n_with_size' & Co.
//
// ? Functions should return a value (like a bool) to indicate that the function
// ?  succeded or not instead of returning the arena itself
