/// UNIT TESTS 
/// file generated with @gemini :Neon
///
/// how to compile: 
///
/// (linux) 
/// cc -std=c11 -Wall -Wextra -ggdb -fsanitize=address,undefined test_mini_arena.c mini_arena.c -o test_mini_arena

#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__unix__) || defined(__APPLE__)
    #define MA_POSIX_DEATH_TESTS 1
    #include <fcntl.h>
    #include <signal.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#define MA_IMPLEMENTATION
#include "./../miniarena.h" 

/* ============================================================================
 * Minimal Test Harness
 * ========================================================================== */

static int g_tests_run    = 0;
static int g_tests_failed = 0;

#define EXPECT_TRUE(cond)                                                     \
    do {                                                                      \
        if(!(cond)) {                                                        \
            fprintf(stderr, "  [FAIL] %s:%d: expected true: %s\n",            \
                    __FILE__, __LINE__, #cond);                               \
            return false;                                                     \
        }                                                                     \
    } while (0)

#define EXPECT_FALSE(cond) EXPECT_TRUE(!(cond))

#define EXPECT_EQ_SIZE(actual, expected)                                      \
    do {                                                                      \
        size_t _a = (actual);                                                 \
        size_t _e = (expected);                                               \
        if(_a != _e) {                                                       \
            fprintf(stderr, "  [FAIL] %s:%d: %s == %zu, expected %zu\n",      \
                    __FILE__, __LINE__, #actual, _a, _e);                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

#define EXPECT_PTR_EQ(actual, expected)                                       \
    do {                                                                      \
        const void* _a = (actual);                                            \
        const void* _e = (expected);                                          \
        if(_a != _e) {                                                       \
            fprintf(stderr, "  [FAIL] %s:%d: %s == %p, expected %p\n",        \
                    __FILE__, __LINE__, #actual, _a, _e);                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

#define EXPECT_PTR_NE(actual, not_expected)                                   \
    do {                                                                      \
        const void* _a = (actual);                                            \
        const void* _n = (not_expected);                                      \
        if(_a == _n) {                                                       \
            fprintf(stderr, "  [FAIL] %s:%d: %s unexpectedly == %p\n",        \
                    __FILE__, __LINE__, #actual, _a);                         \
            return false;                                                     \
        }                                                                     \
    } while (0)

#define RUN_TEST(fn)                                                          \
    do {                                                                      \
        g_tests_run++;                                                        \
        printf("Running %-48s ", #fn);                                        \
        if(fn()) {                                                           \
            printf("[PASS]\n");                                               \
        } else {                                                              \
            g_tests_failed++;                                                 \
        }                                                                     \
    } while (0)

static bool is_aligned(const void* ptr, size_t alignment) {
    return ((uintptr_t)ptr % alignment) == 0;
}

static bool has_pattern(const void* ptr, size_t len, uint8_t byte) {
    const uint8_t* p = (const uint8_t*)ptr;
    for(size_t i = 0; i < len; i++) {
        if(p[i] != byte) return false;
    }
    return true;
}

/* ============================================================================
 * POSIX Death Test Helper (expects SIGABRT from assert())
 * ========================================================================== */

#if defined(MA_POSIX_DEATH_TESTS) && !defined(NDEBUG)

#define EXPECT_ABORTS(stmt)                                                   \
    do {                                                                      \
        fflush(stdout);                                                       \
        fflush(stderr);                                                       \
        pid_t _pid = fork();                                                  \
        if(_pid < 0) {                                                       \
            perror("fork");                                                   \
            return false;                                                     \
        }                                                                     \
        if(_pid == 0) {                                                      \
            int _devnull = open("/dev/null", O_WRONLY);                       \
            if(_devnull >= 0) {                                              \
                dup2(_devnull, STDERR_FILENO);                                \
                close(_devnull);                                              \
            }                                                                 \
            { stmt; }                                                         \
            _exit(0);                                                         \
        }                                                                     \
        int _status = 0;                                                      \
        if(waitpid(_pid, &_status, 0) < 0) {                                 \
            perror("waitpid");                                                \
            return false;                                                     \
        }                                                                     \
        if(!WIFSIGNALED(_status) || WTERMSIG(_status) != SIGABRT) {          \
            fprintf(stderr, "  [FAIL] %s:%d: expected SIGABRT for: %s\n",     \
                    __FILE__, __LINE__, #stmt);                               \
            return false;                                                     \
        }                                                                     \
    } while (0)

#endif

/* ============================================================================
 * 1. ma_new
 * ========================================================================== */

static bool test_ma_new_defaults(void) {
    mini_arena ma = ma_new();

    EXPECT_EQ_SIZE(ma.count, MA_DEFAULT_CHUNK_COUNT);
    EXPECT_PTR_NE(ma.chunks, NULL);

    for(size_t i = 0; i < ma.count; i++) {
        EXPECT_PTR_NE(ma.chunks[i], NULL);
        EXPECT_EQ_SIZE(ma.chunks[i]->size, MA_DEFAULT_CHUNK_SIZE);
        EXPECT_EQ_SIZE(ma.chunks[i]->len, 0);
    }

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 2. ma_new_with_size
 * ========================================================================== */

static bool test_ma_new_with_size_valid(void) {
    mini_arena ma = ma_new_with_size(3, 1024);

    EXPECT_EQ_SIZE(ma.count, 3);
    EXPECT_PTR_NE(ma.chunks, NULL);

    for(size_t i = 0; i < ma.count; i++) {
        EXPECT_PTR_NE(ma.chunks[i], NULL);
        EXPECT_EQ_SIZE(ma.chunks[i]->size, 1024);
        EXPECT_EQ_SIZE(ma.chunks[i]->len, 0);
    }

    ma_free(&ma);
    return true;
}

static bool test_ma_new_with_size_zero_returns_empty(void) {
    mini_arena a = ma_new_with_size(0, 1024);
    EXPECT_EQ_SIZE(a.count, 0);
    EXPECT_PTR_EQ(a.chunks, NULL);
    ma_free(&a);

    mini_arena b = ma_new_with_size(4, 0);
    EXPECT_EQ_SIZE(b.count, 0);
    EXPECT_PTR_EQ(b.chunks, NULL);
    ma_free(&b);

    mini_arena c = ma_new_with_size(0, 0);
    EXPECT_EQ_SIZE(c.count, 0);
    EXPECT_PTR_EQ(c.chunks, NULL);
    ma_free(&c);

    return true;
}

/* ============================================================================
 * 3. ma_expand
 * ========================================================================== */

static bool test_ma_expand_adds_default_chunk(void) {
    mini_arena ma = ma_new_with_size(1, 256);

    mini_arena* res = ma_expand(&ma);
    EXPECT_PTR_EQ(res, &ma);
    EXPECT_EQ_SIZE(ma.count, 2);
    EXPECT_EQ_SIZE(ma.chunks[0]->size, 256);
    EXPECT_EQ_SIZE(ma.chunks[1]->size, MA_DEFAULT_CHUNK_SIZE);
    EXPECT_EQ_SIZE(ma.chunks[1]->len, 0);

    ma_free(&ma);
    return true;
}

static bool test_ma_expand_from_empty(void) {
    mini_arena ma = ma_new_with_size(0, 0);

    mini_arena* res = ma_expand(&ma);
    EXPECT_PTR_EQ(res, &ma);
    EXPECT_EQ_SIZE(ma.count, 1);
    EXPECT_EQ_SIZE(ma.chunks[0]->size, MA_DEFAULT_CHUNK_SIZE);
    EXPECT_EQ_SIZE(ma.chunks[0]->len, 0);

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 4. ma_expand_with_size
 * ========================================================================== */

static bool test_ma_expand_with_size_valid(void) {
    mini_arena ma = ma_new_with_size(1, 128);

    mini_arena* res = ma_expand_with_size(&ma, 512);
    EXPECT_PTR_EQ(res, &ma);
    EXPECT_EQ_SIZE(ma.count, 2);
    EXPECT_EQ_SIZE(ma.chunks[1]->size, 512);
    EXPECT_EQ_SIZE(ma.chunks[1]->len, 0);

    ma_free(&ma);
    return true;
}

static bool test_ma_expand_with_size_zero_unchanged(void) {
    mini_arena ma = ma_new_with_size(2, 128);
    ma_chunk** orig_chunks = ma.chunks;

    ma_expand_with_size(&ma, 0);
    EXPECT_EQ_SIZE(ma.count, 2);
    EXPECT_PTR_EQ(ma.chunks, orig_chunks);

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 5. ma_expand_n_with_size
 * ========================================================================== */

static bool test_ma_expand_n_with_size_valid(void) {
    mini_arena ma = ma_new_with_size(1, 64);

    mini_arena* res = ma_expand_n_with_size(&ma, 3, 512);
    EXPECT_PTR_EQ(res, &ma);
    EXPECT_EQ_SIZE(ma.count, 4);
    EXPECT_EQ_SIZE(ma.chunks[0]->size, 64);
    for(size_t i = 1; i < 4; i++) {
        EXPECT_EQ_SIZE(ma.chunks[i]->size, 512);
        EXPECT_EQ_SIZE(ma.chunks[i]->len, 0);
    }

    ma_free(&ma);
    return true;
}

static bool test_ma_expand_n_with_size_zero_returns_null(void) {
    mini_arena ma = ma_new_with_size(1, 64);

    EXPECT_PTR_EQ(ma_expand_n_with_size(&ma, 0, 512), NULL);
    EXPECT_EQ_SIZE(ma.count, 1);

    EXPECT_PTR_EQ(ma_expand_n_with_size(&ma, 3, 0), NULL);
    EXPECT_EQ_SIZE(ma.count, 1);

    EXPECT_PTR_EQ(ma_expand_n_with_size(&ma, 0, 0), NULL);
    EXPECT_EQ_SIZE(ma.count, 1);

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 6. ma_alloc
 * ========================================================================== */

static bool test_ma_alloc_zero_returns_null(void) {
    mini_arena ma = ma_new_with_size(1, 256);

    EXPECT_PTR_EQ(ma_alloc(&ma, 0), NULL);
    EXPECT_EQ_SIZE(ma.chunks[0]->len, 0);

    ma_free(&ma);
    return true;
}

static bool test_ma_alloc_alignment_and_non_overlap(void) {
    mini_arena ma = ma_new_with_size(1, 1024);

    void* p1 = ma_alloc(&ma, 1);
    void* p2 = ma_alloc(&ma, 13);
    void* p3 = ma_alloc(&ma, 64);

    EXPECT_PTR_NE(p1, NULL);
    EXPECT_PTR_NE(p2, NULL);
    EXPECT_PTR_NE(p3, NULL);

    EXPECT_TRUE(is_aligned(p1, MA_ALIGNMENT));
    EXPECT_TRUE(is_aligned(p2, MA_ALIGNMENT));
    EXPECT_TRUE(is_aligned(p3, MA_ALIGNMENT));

    memset(p1, 0xAA, 1);
    memset(p2, 0xBB, 13);
    memset(p3, 0xCC, 64);

    EXPECT_TRUE(has_pattern(p1, 1, 0xAA));
    EXPECT_TRUE(has_pattern(p2, 13, 0xBB));
    EXPECT_TRUE(has_pattern(p3, 64, 0xCC));

    ma_free(&ma);
    return true;
}

static bool test_ma_alloc_spills_and_grows_across_chunks(void) {
    mini_arena ma = ma_new_with_size(1, 128);

    void* p1 = ma_alloc(&ma, 100);
    EXPECT_PTR_NE(p1, NULL);
    memset(p1, 0x11, 100);

    // Forces a second chunk
    void* p2 = ma_alloc(&ma, 100);
    EXPECT_PTR_NE(p2, NULL);
    EXPECT_TRUE(ma.count >= 2);
    memset(p2, 0x22, 100);

    // Allocation larger than initial chunk size
    void* p3 = ma_alloc(&ma, 512);
    EXPECT_PTR_NE(p3, NULL);
    EXPECT_TRUE(is_aligned(p3, MA_ALIGNMENT));
    memset(p3, 0x33, 512);

    // Existing chunks must not have been realloc'd or corrupted
    EXPECT_TRUE(has_pattern(p1, 100, 0x11));
    EXPECT_TRUE(has_pattern(p2, 100, 0x22));
    EXPECT_TRUE(has_pattern(p3, 512, 0x33));

    ma_free(&ma);
    return true;
}

static bool test_ma_alloc_on_empty_arena(void) {
    mini_arena ma = ma_new_with_size(0, 0);

    void* p = ma_alloc(&ma, 64);
    EXPECT_PTR_NE(p, NULL);
    EXPECT_TRUE(is_aligned(p, MA_ALIGNMENT));
    EXPECT_TRUE(ma.count >= 1);
    memset(p, 0x5A, 64);
    EXPECT_TRUE(has_pattern(p, 64, 0x5A));

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 7. ma_alloc_with_alignment
 * ========================================================================== */

static bool test_ma_alloc_with_alignment_zero_returns_null(void) {
    mini_arena ma = ma_new_with_size(1, 256);

    EXPECT_PTR_EQ(ma_alloc_with_alignment(&ma, 0, 16), NULL);
    EXPECT_EQ_SIZE(ma.chunks[0]->len, 0);

    ma_free(&ma);
    return true;
}

static bool test_ma_alloc_with_alignment_powers_of_two(void) {
    mini_arena ma = ma_new_with_size(1, 4096);
    const size_t alignments[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};
    const size_t n = sizeof(alignments) / sizeof(alignments[0]);

    for(size_t i = 0; i < n; i++) {
        // Offset the bump pointer with a 1-byte alloc before each aligned alloc
        void* pad = ma_alloc_with_alignment(&ma, 1, 1);
        EXPECT_PTR_NE(pad, NULL);
        *(uint8_t*)pad = 0xFE;

        void* p = ma_alloc_with_alignment(&ma, 37, alignments[i]);
        EXPECT_PTR_NE(p, NULL);
        EXPECT_TRUE(is_aligned(p, alignments[i]));
        memset(p, (int)(0x10 + i), 37);

        EXPECT_TRUE(*(uint8_t*)pad == 0xFE);
        EXPECT_TRUE(has_pattern(p, 37, (uint8_t)(0x10 + i)));
    }

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 8. ma_realloc
 * ========================================================================== */

static bool test_ma_realloc_null_or_zero_old_acts_like_alloc(void) {
    mini_arena ma = ma_new_with_size(1, 512);

    // old == NULL -> acts like ma_alloc
    void* p1 = ma_realloc(&ma, NULL, 100, 64);
    EXPECT_PTR_NE(p1, NULL);
    EXPECT_TRUE(is_aligned(p1, MA_ALIGNMENT));

    // old_size == 0 -> acts like ma_alloc
    void* p2 = ma_realloc(&ma, p1, 0, 64);
    EXPECT_PTR_NE(p2, NULL);
    EXPECT_PTR_NE(p2, p1);
    EXPECT_TRUE(is_aligned(p2, MA_ALIGNMENT));

    // old == NULL && new_nbytes == 0 -> ma_alloc(0) == NULL
    EXPECT_PTR_EQ(ma_realloc(&ma, NULL, 0, 0), NULL);

    ma_free(&ma);
    return true;
}

static bool test_ma_realloc_shrink_or_same_returns_old(void) {
    mini_arena ma = ma_new_with_size(1, 512);

    void* orig = ma_alloc(&ma, 64);
    EXPECT_PTR_NE(orig, NULL);
    memset(orig, 0x77, 64);

    void* same = ma_realloc(&ma, orig, 64, 64);
    EXPECT_PTR_EQ(same, orig);
    EXPECT_TRUE(has_pattern(same, 64, 0x77));

    void* smaller = ma_realloc(&ma, orig, 64, 16);
    EXPECT_PTR_EQ(smaller, orig);
    EXPECT_TRUE(has_pattern(smaller, 16, 0x77));

    ma_free(&ma);
    return true;
}

static bool test_ma_realloc_grow_preserves_data(void) {
    mini_arena ma = ma_new_with_size(1, 512);

    uint8_t* old = (uint8_t*)ma_alloc(&ma, 32);
    EXPECT_PTR_NE(old, NULL);
    for(size_t i = 0; i < 32; i++) old[i] = (uint8_t)(i + 1);

    uint8_t* grown = (uint8_t*)ma_realloc(&ma, old, 32, 128);
    EXPECT_PTR_NE(grown, NULL);
    EXPECT_TRUE(is_aligned(grown, MA_ALIGNMENT));

    for(size_t i = 0; i < 32; i++) {
        EXPECT_TRUE(grown[i] == (uint8_t)(i + 1));
    }

    memset(grown + 32, 0xEE, 96);
    EXPECT_TRUE(has_pattern(grown + 32, 96, 0xEE));

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 9. ma_realloc_with_alignment
 * ========================================================================== */

static bool test_ma_realloc_with_alignment_all_cases(void) {
    mini_arena ma = ma_new_with_size(1, 2048);

    // old == NULL -> acts like ma_alloc_with_alignment
    void* p1 = ma_realloc_with_alignment(&ma, NULL, 0, 48, 64);
    EXPECT_PTR_NE(p1, NULL);
    EXPECT_TRUE(is_aligned(p1, 64));
    memset(p1, 0x42, 48);

    // new_bytes <= old_size -> returns old
    void* same = ma_realloc_with_alignment(&ma, p1, 48, 32, 128);
    EXPECT_PTR_EQ(same, p1);
    EXPECT_TRUE(has_pattern(same, 32, 0x42));

    // Grow with stricter alignment -> preserves old_size bytes & aligns properly
    void* grown = ma_realloc_with_alignment(&ma, p1, 48, 160, 128);
    EXPECT_PTR_NE(grown, NULL);
    EXPECT_TRUE(is_aligned(grown, 128));
    EXPECT_TRUE(has_pattern(grown, 48, 0x42));

    // old_size == 0 -> acts like ma_alloc_with_alignment
    void* fresh = ma_realloc_with_alignment(&ma, grown, 0, 32, 256);
    EXPECT_PTR_NE(fresh, NULL);
    EXPECT_PTR_NE(fresh, grown);
    EXPECT_TRUE(is_aligned(fresh, 256));

    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 10. ma_was_allocated
 * ========================================================================== */

static bool test_ma_was_allocated(void) {
    mini_arena ma1 = ma_new_with_size(1, 128);
    mini_arena ma2 = ma_new_with_size(1, 128);

    EXPECT_FALSE(ma_was_allocated(&ma1, NULL));

    int stack_var = 42;
    void* heap_var = malloc(32);
    EXPECT_FALSE(ma_was_allocated(&ma1, &stack_var));
    EXPECT_FALSE(ma_was_allocated(&ma1, heap_var));

    void* p1 = ma_alloc(&ma1, 96);
    void* p2 = ma_alloc(&ma1, 96);
    EXPECT_TRUE(ma_was_allocated(&ma1, p1));
    EXPECT_TRUE(ma_was_allocated(&ma1, p2));

    void* other = ma_alloc(&ma2, 32);
    EXPECT_FALSE(ma_was_allocated(&ma1, other));
    EXPECT_TRUE(ma_was_allocated(&ma2, other));

    ma_clear(&ma1);
    EXPECT_FALSE(ma_was_allocated(&ma1, p1));
    EXPECT_FALSE(ma_was_allocated(&ma1, p2));

    free(heap_var);
    ma_free(&ma1);
    ma_free(&ma2);
    return true;
}

/* ============================================================================
 * 11. ma_clear
 * ========================================================================== */

static bool test_ma_clear_resets_len_and_reuses_memory(void) {
    mini_arena ma = ma_new_with_size(2, 256);

    void* p1 = ma_alloc(&ma, 200);
    void* p2 = ma_alloc(&ma, 200);
    EXPECT_PTR_NE(p1, NULL);
    EXPECT_PTR_NE(p2, NULL);
    EXPECT_TRUE(ma.chunks[0]->len > 0);
    EXPECT_TRUE(ma.chunks[1]->len > 0);

    size_t count_before = ma.count;
    ma_clear(&ma);

    EXPECT_EQ_SIZE(ma.count, count_before);
    for(size_t i = 0; i < ma.count; i++) {
        EXPECT_EQ_SIZE(ma.chunks[i]->size, 256);
        EXPECT_EQ_SIZE(ma.chunks[i]->len, 0);
    }

    void* p3 = ma_alloc(&ma, 200);
    EXPECT_PTR_NE(p3, NULL);
    EXPECT_EQ_SIZE(ma.count, count_before);

    ma_free(&ma);
    return true;
}

static bool test_ma_clear_empty_arena_is_safe(void) {
    mini_arena ma = ma_new_with_size(0, 0);
    ma_clear(&ma);
    EXPECT_EQ_SIZE(ma.count, 0);
    ma_free(&ma);
    return true;
}

/* ============================================================================
 * 12. ma_free
 * ========================================================================== */

static bool test_ma_free_populated_and_empty(void) {
    mini_arena ma = ma_new_with_size(2, 256);
    (void)ma_alloc(&ma, 128);

    ma_free(&ma);
    EXPECT_EQ_SIZE(ma.count, 0);

    // Calling ma_free again on an already-empty arena must be a safe no-op
    ma_free(&ma);
    EXPECT_EQ_SIZE(ma.count, 0);

    return true;
}

/* ============================================================================
 * 13. POSIX fork() Death Tests for@ASSERT Preconditions
 * ========================================================================== */

#if defined(MA_POSIX_DEATH_TESTS) && !defined(NDEBUG)

static bool test_death_null_arena_assertions(void) {
    EXPECT_ABORTS((void)ma_expand(NULL));
    EXPECT_ABORTS((void)ma_expand_with_size(NULL, 64));
    EXPECT_ABORTS((void)ma_expand_n_with_size(NULL, 2, 64));
    EXPECT_ABORTS((void)ma_alloc(NULL, 64));
    EXPECT_ABORTS((void)ma_alloc_with_alignment(NULL, 64, 16));
    EXPECT_ABORTS((void)ma_realloc(NULL, NULL, 0, 64));
    EXPECT_ABORTS((void)ma_realloc_with_alignment(NULL, NULL, 0, 64, 16));
    EXPECT_ABORTS((void)ma_was_allocated(NULL, NULL));
    EXPECT_ABORTS(ma_free(NULL));
    EXPECT_ABORTS(ma_clear(NULL));
    return true;
}

static bool test_death_invalid_alignment_assertions(void) {
    mini_arena ma = ma_new_with_size(1, 512);
    void* existing = ma_alloc(&ma, 32);
    EXPECT_PTR_NE(existing, NULL);

    const size_t bad_alignments[] = {0, 3, 5, 6, 7, 12, 15, 24, 100};
    const size_t n = sizeof(bad_alignments) / sizeof(bad_alignments[0]);

    for(size_t i = 0; i < n; i++) {
        size_t align = bad_alignments[i];
        EXPECT_ABORTS((void)ma_alloc_with_alignment(&ma, 32, align));
        EXPECT_ABORTS((void)ma_realloc_with_alignment(&ma, existing, 32, 64, align));
    }

    ma_free(&ma);
    return true;
}

#endif

/* ============================================================================
 * 14. Deterministic Randomized Stress Test
 * ========================================================================== */

typedef struct {
    uint8_t* ptr;
    size_t   size;
    size_t   align;
    uint8_t  seed;
} tracked_alloc;

static uint32_t xorshift32(uint32_t* state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void fill_deterministic(uint8_t* ptr, size_t len, uint8_t seed) {
    for(size_t i = 0; i < len; i++) {
        ptr[i] = (uint8_t)((seed + i * 31u) & 0xFFu);
    }
}

static bool verify_deterministic(const uint8_t* ptr, size_t len, uint8_t seed) {
    for(size_t i = 0; i < len; i++) {
        if(ptr[i] != (uint8_t)((seed + i * 31u) & 0xFFu)) {
            return false;
        }
    }
    return true;
}

static bool test_stress_randomized_lifecycle(void) {
    enum {
        ROUNDS         = 4,
        OPS_PER_ROUND  = 400,
        MAX_TRACKED    = 400
    };

    const size_t alignments[] = {1, 2, 4, 8, 16, 32, 64, 128};
    const size_t num_aligns   = sizeof(alignments) / sizeof(alignments[0]);

    uint32_t rng = 0xC0FFEE42u;
    tracked_alloc live[MAX_TRACKED];

    // Small initial chunks force frequent chunk spills and expansions
    mini_arena ma = ma_new_with_size(2, 256);

    for(size_t round = 0; round < ROUNDS; round++) {
        size_t live_count = 0;

        for(size_t op = 0; op < OPS_PER_ROUND; op++) {
            uint32_t action = xorshift32(&rng) % 100;

            if(action < 45 && live_count < MAX_TRACKED) {
                // ma_alloc with sizes ranging from 1 byte to >chunk size
                size_t sz = (xorshift32(&rng) % 10 == 0)
                                ? (256 + (xorshift32(&rng) % 1024))
                                : (1 + (xorshift32(&rng) % 192));
                uint8_t* p = (uint8_t*)ma_alloc(&ma, sz);
                EXPECT_PTR_NE(p, NULL);
                EXPECT_TRUE(is_aligned(p, MA_ALIGNMENT));
                EXPECT_TRUE(ma_was_allocated(&ma, p));

                uint8_t seed = (uint8_t)(xorshift32(&rng) & 0xFFu);
                fill_deterministic(p, sz, seed);
                live[live_count++] = (tracked_alloc){p, sz, MA_ALIGNMENT, seed};

            } else if(action < 75 && live_count < MAX_TRACKED) {
                // ma_alloc_with_alignment
                size_t sz    = 1 + (xorshift32(&rng) % 256);
                size_t align = alignments[xorshift32(&rng) % num_aligns];
                uint8_t* p   = (uint8_t*)ma_alloc_with_alignment(&ma, sz, align);
                EXPECT_PTR_NE(p, NULL);
                EXPECT_TRUE(is_aligned(p, align));
                EXPECT_TRUE(ma_was_allocated(&ma, p));
                // if(!(ma_was_allocated(&ma, p))) {
                //     fprintf(stderr, "  [FAIL] %s:%d: expected true: %s\n",
                //             __FILE__, __LINE__,  "ma_was_allocated(&ma, p)");
                //
                //     fprintf(stderr, "arena: {\n");
                //     fprintf(stderr, "   chunks: %p\n",  ma.chunks);
                //     fprintf(stderr, "   count:  %zu\n", ma.count);
                //     fprintf(stderr, "}\n");
                //     fprintf(stderr, "ptr: %p\n", p);
                //     return false;
                // }

                uint8_t seed = (uint8_t)(xorshift32(&rng) & 0xFFu);
                fill_deterministic(p, sz, seed);
                live[live_count++] = (tracked_alloc){p, sz, align, seed};

            } else if(action < 95 && live_count > 0) {
                // ma_realloc or ma_realloc_with_alignment on an existing block
                size_t idx       = xorshift32(&rng) % live_count;
                tracked_alloc* t = &live[idx];
                size_t new_sz    = 1 + (xorshift32(&rng) % 512);
                bool use_custom  = (xorshift32(&rng) & 1u) != 0;
                size_t align     = use_custom
                                       ? alignments[xorshift32(&rng) % num_aligns]
                                       : MA_ALIGNMENT;

                uint8_t* np = use_custom
                    ? (uint8_t*)ma_realloc_with_alignment(&ma, t->ptr, t->size, new_sz, align)
                    : (uint8_t*)ma_realloc(&ma, t->ptr, t->size, new_sz);

                EXPECT_PTR_NE(np, NULL);
                EXPECT_TRUE(ma_was_allocated(&ma, np));

                if(new_sz <= t->size) {
                    EXPECT_PTR_EQ(np, t->ptr);
                    EXPECT_TRUE(verify_deterministic(np, new_sz, t->seed));
                    t->size = new_sz;
                } else {
                    EXPECT_TRUE(is_aligned(np, align));
                    EXPECT_TRUE(verify_deterministic(np, t->size, t->seed));
                    uint8_t new_seed = (uint8_t)(xorshift32(&rng) & 0xFFu);
                    fill_deterministic(np, new_sz, new_seed);
                    t->ptr   = np;
                    t->size  = new_sz;
                    t->align = align;
                    t->seed  = new_seed;
                }

            } else {
                // Explicit mid-flight expansion
                size_t extra = 64 + (xorshift32(&rng) % 512);
                EXPECT_PTR_EQ(ma_expand_with_size(&ma, extra), &ma);
            }
        }

        // Verify every live block is intact (catches overlaps or chunk relocation)
        for(size_t i = 0; i < live_count; i++) {
            EXPECT_TRUE(is_aligned(live[i].ptr, live[i].align));
            EXPECT_TRUE(ma_was_allocated(&ma, live[i].ptr));
            EXPECT_TRUE(verify_deterministic(live[i].ptr, live[i].size, live[i].seed));
        }

        // Reset arena and verify previously live pointers are no longer active
        size_t chunks_before_clear = ma.count;
        ma_clear(&ma);
        EXPECT_EQ_SIZE(ma.count, chunks_before_clear);
        for(size_t i = 0; i < live_count; i++) {
            EXPECT_FALSE(ma_was_allocated(&ma, live[i].ptr));
        }
    }

    ma_free(&ma);
    EXPECT_EQ_SIZE(ma.count, 0);
    return true;
}

/* ============================================================================
 * Main
 * ========================================================================== */

int main(void) {
    RUN_TEST(test_ma_new_defaults);
    RUN_TEST(test_ma_new_with_size_valid);
    RUN_TEST(test_ma_new_with_size_zero_returns_empty);

    RUN_TEST(test_ma_expand_adds_default_chunk);
    RUN_TEST(test_ma_expand_from_empty);

    RUN_TEST(test_ma_expand_with_size_valid);
    RUN_TEST(test_ma_expand_with_size_zero_unchanged);

    RUN_TEST(test_ma_expand_n_with_size_valid);
    RUN_TEST(test_ma_expand_n_with_size_zero_returns_null);

    RUN_TEST(test_ma_alloc_zero_returns_null);
    RUN_TEST(test_ma_alloc_alignment_and_non_overlap);
    RUN_TEST(test_ma_alloc_spills_and_grows_across_chunks);
    RUN_TEST(test_ma_alloc_on_empty_arena);

    RUN_TEST(test_ma_alloc_with_alignment_zero_returns_null);
    RUN_TEST(test_ma_alloc_with_alignment_powers_of_two);

    RUN_TEST(test_ma_realloc_null_or_zero_old_acts_like_alloc);
    RUN_TEST(test_ma_realloc_shrink_or_same_returns_old);
    RUN_TEST(test_ma_realloc_grow_preserves_data);

    RUN_TEST(test_ma_realloc_with_alignment_all_cases);

    RUN_TEST(test_ma_was_allocated);

    RUN_TEST(test_ma_clear_resets_len_and_reuses_memory);
    RUN_TEST(test_ma_clear_empty_arena_is_safe);

    RUN_TEST(test_ma_free_populated_and_empty);

#if defined(MA_POSIX_DEATH_TESTS) && !defined(NDEBUG)
    RUN_TEST(test_death_null_arena_assertions);
    RUN_TEST(test_death_invalid_alignment_assertions);
#else
    printf("Skipping POSIX death tests (non-POSIX platform or NDEBUG defined).\n");
#endif

    RUN_TEST(test_stress_randomized_lifecycle);

    printf("\nSummary: %d/%d tests passed.\n",
           g_tests_run - g_tests_failed, g_tests_run);
    return g_tests_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}