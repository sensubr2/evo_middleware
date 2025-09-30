/* LICENSE_CODE JGPL */
/* SYNC: rg/pkg/util/alloc.c <-> project/tools/util/alloc.c */

#define OS_INCLUDE_STD
#define OS_INCLUDE_IO
#include <os_includes.h>

#include "alloc.h"
#include "pan_common.h"
#include "rg_error.h"

void *malloc_log(rg_error_level_t level, size_t size)
{
	void *mem;

	/* uClibc crashes on malloc(0) */
	if (!size)
	size = 4;

	mem = PANOS_Alloc(size);
	if (!mem)
	rg_error(level, "malloc_e(%zd): failed", size);
	return mem;
}

void *zalloc_log(rg_error_level_t level, size_t size)
{
	void *mem;

	if (!(mem = PANOS_CAlloc(1u,size)))
	rg_error(level, "zalloc_e(%zd): failed", size);
	return mem;
}

void *realloc_log(rg_error_level_t level, void *p, size_t size)
{
	void *mem;

	/* uClibc crashes on realloc(p, 0) */
	if (!size)
	size = 4;

	if (!(mem = PANOS_Realloc(p, size)))
	rg_error(level, "realloc_e(%zd): failed", size);
	return mem;
}

