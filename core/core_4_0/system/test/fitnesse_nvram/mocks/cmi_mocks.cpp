#include "stdafx.h"
#include <assert.h>

#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"

static MEMORY_TAG f_memory_ptr = NULL;

STATUS CMIMemoryRequest(MEMORY_TAG *memory_tag, UBYTE discard, size_t size)
{
    f_memory_ptr = malloc(size);
    *memory_tag  = f_memory_ptr;
    return (OK);
}

STATUS CMIMemoryLock(MEMORY_TAG memory_tag_in, void** mem_ptr)
{
    *mem_ptr = f_memory_ptr;
    return (OK);
}

STATUS CMIMemoryUnlock(MEMORY_TAG memory_tag_in)
{
    return (OK);
}

STATUS CMIMemoryRelease(MEMORY_TAG *tag)
{
    free(*tag);
    return (OK);
}