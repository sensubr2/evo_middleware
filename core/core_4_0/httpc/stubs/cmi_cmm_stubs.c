
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"

BOOLEAN allocate_memory_from_OS = TRUE;

#define OK 0
#define NOT_OK 1

void ForceMemoryAllocationFailure()
{
	allocate_memory_from_OS = FALSE;
}

/*see "release.c"*/
STATUS CMIMemoryRelease(MEMORY_TAG *tag)
{
	STATUS ret_status = NOT_OK;

	if (NULL != *tag)
	{
		free((void *) (*tag));
		*tag = NULL;
		ret_status = OK;
	}
	return ret_status;
}
/*see "lock.c"*/
STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr)
{
	STATUS ret_status = NOT_OK;
	if(tag != NULL)
	{
		*ptr = (void *)tag;
		ret_status = OK;
	}
	return ret_status;
}
/*see "lock.c"*/
STATUS CMIMemoryUnlock(MEMORY_TAG tag)
{
	STATUS ret_status = OK;

	return ret_status;
}
int recent_alloc_size = 0;

STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
	STATUS ret_status = NOT_OK;

	recent_alloc_size = 0;
	if(allocate_memory_from_OS == TRUE)
	{
	if (NULL != (*p_tag = (MEMORY_TAG) malloc(size)))
	{
			recent_alloc_size = size;
		ret_status = OK;
	}
	}

	return ret_status;
}

int getRecentlyAllocatedMemorySize(void)
{
	return recent_alloc_size;
}
void *APIPseudoRealloc(void *oldptr, size_t size)
{
    return (realloc(oldptr, size));
}