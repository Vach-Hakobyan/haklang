#include "alloc.h"

#include <stdint.h>
#include <stdlib.h>

#ifdef HAKLANG_TEST_ALLOC
static size_t failure_index = SIZE_MAX;
static size_t allocation_attempts;

static int should_fail(void) {
    size_t current = allocation_attempts++;
    return current == failure_index;
}

void hk_alloc_test_fail_after(size_t successful_allocations) {
    allocation_attempts = 0;
    failure_index = successful_allocations;
}

void hk_alloc_test_disable(void) {
    allocation_attempts = 0;
    failure_index = SIZE_MAX;
}

size_t hk_alloc_test_attempts(void) {
    return allocation_attempts;
}
#else
static int should_fail(void) { return 0; }
#endif

void *hk_malloc(size_t size) {
    return should_fail() ? NULL : malloc(size);
}

void *hk_calloc(size_t count, size_t size) {
    if (size && count > SIZE_MAX / size) return NULL;
    return should_fail() ? NULL : calloc(count, size);
}

void *hk_realloc(void *pointer, size_t size) {
    return should_fail() ? NULL : realloc(pointer, size);
}
