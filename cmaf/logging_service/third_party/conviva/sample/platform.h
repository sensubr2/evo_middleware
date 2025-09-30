#ifndef __PLATFORM_H_
#define __PLATFORM_H_

#include <ccl.h>

/**
 * Initializes the platform.
 */
extern const ccl_platform_t * init_platform(void);

/**
 * Cleans up the platform.
 */
extern void cleanup_platform(void);

/**  Allocates Memory */
extern void* mem_alloc (size_t mem_size);

/** Frees Memory */
extern void mem_free (void *memory);

#endif
