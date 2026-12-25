#ifndef HAKLANG_ALLOC_H
#define HAKLANG_ALLOC_H

#include <stddef.h>

void *hk_malloc(size_t size);
void *hk_calloc(size_t count, size_t size);
void *hk_realloc(void *pointer, size_t size);

#ifdef HAKLANG_TEST_ALLOC
void hk_alloc_test_fail_after(size_t successful_allocations);
void hk_alloc_test_disable(void);
size_t hk_alloc_test_attempts(void);
#endif

#endif
