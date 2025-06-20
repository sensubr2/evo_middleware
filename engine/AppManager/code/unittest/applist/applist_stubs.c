#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "cmcf_utility.h"
#include "systemutil_ctx.h"

extern uint8_t is_first;

struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];

SYSTEM_STATUS CMCF_UTILITY_CheckForNULLPointers(uint8_t parameter_count, ...)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void         *ptr = NULL;
    uint8_t       parameter_index;

    va_list arguments;
    va_start (arguments, parameter_count);

    for(parameter_index = 0U; parameter_index < parameter_count; parameter_index++)
    {
        ptr = va_arg(arguments, void *);
        if(ptr == NULL)
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }
    }

    va_end(arguments);

    return status;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock ( void* pmutex )
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        void* pmutex,
                        void* attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
    return SYSTEMUTIL_STATUS_OK;
}

/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
    if( is_first == 118)
        return NULL;
	ptr = malloc(size);
	return ptr;
}

void APIFree(void *ptr)
{
	free(ptr);
}
