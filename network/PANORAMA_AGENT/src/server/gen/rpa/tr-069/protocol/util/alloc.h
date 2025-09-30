/* LICENSE_CODE JGPL */
/* SYNC: rg/pkg/util/alloc.h <-> project/tools/util/alloc.h */

#ifndef _ALLOC_H_
#define _ALLOC_H_

#include "panos.h"
#include "rg_error.h"

#include <stdlib.h>

/** Return a pointer to an allocated memory block of 'size' bytes.
 * On failure, NULL is returned and an error message is logged at
 * level 'level'.
 */
void *malloc_log(rg_error_level_t level, size_t size);

/** Return a pointer to an allocated memory block of 'size' bytes and zero
 * them. On failure, NULL is returned and an error message is logged at
 * level 'level'.
 */
void *zalloc_log(rg_error_level_t level, size_t size);

/** Change the size of the memory block pointed by 'p' to 'size' bytes. Return
 * a pointer to the newly allocated memory. On failure, NULL is returned and an
 * error message is logged at level 'level'.
 */
void *realloc_log(rg_error_level_t level, void *p, size_t size);

#define malloc_l(size) malloc_log(LERR, size) /** As malloc_log() with 'level' set to LERR */
#define malloc_e(size) malloc_log(LEXIT, size) /** As malloc_log() with 'level' set to LEXIT (reboots the board or exits the host application). */
#define zalloc_l(size) zalloc_log(LERR, size) /** As zalloc_log() with 'level' set to LERR */
#define zalloc_e(size) zalloc_log(LEXIT, size) /** As zalloc_log() with 'level' set to LEXIT (reboots the board or exits the host application). */
#define realloc_l(p,size) realloc_log(LERR, p, size) /** As realloc_log() with 'level' set to LERR */
#define realloc_e(p,size) realloc_log(LEXIT, p, size) /** As realloc_log() with 'level' set to LEXIT (reboots the board or exits the host application). */

#endif /* _ALLOC_H_ */
