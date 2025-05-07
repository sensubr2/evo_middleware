
#include "type.h"
#include "apitype.h"
#include "httphdr_stream.h"
#include "httphdr_cache.h" 
#include <assert.h>
#include <string.h>
#include "apixdbg.h"
#include "coredbg.h"

/****************************************************************************
*
*  Function Name:  HttpHdrCache_Init   
*  Description   :    keeps the cached data in HTTP_HDR_CACHE.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void HttpHdrCache_Init(HTTP_HDR_CACHE *self,
        const char *p_start,
        ULONG size,
        HTTP_HDR_STREAM *p_stream)
{
    self->p_start  = p_start;
    self->size     = size;
    self->p_stream = p_stream;
}

/****************************************************************************
*
*  Function Name:  HttpHdrCache_GetFieldSize   
*  Description   :    get the size of the header Entry + header value.(ex "host:10.10.10.10")
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
static ULONG HttpHdrCache_GetFieldSize(const char*p_current,ULONG cache_size)
{
    const char *p_field_end = (const char *)memchr(p_current,'\n',cache_size);
    assert((0 == cache_size) || (NULL != p_field_end));
    return (p_field_end - p_current) + 1;
}

/****************************************************************************
*
*  Function Name:  HttpHdrCache_WriteField   
*  Description   :    searches for the "field_name" in the cached data and if found then copy 
*                         the entire entry to http request stream.      
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
STATUS HttpHdrCache_WriteField(const HTTP_HDR_CACHE *self,const char *field_name)
{
    STATUS status         = NOT_OK;
    ULONG name_size       = strlen(field_name);
    ULONG remaining       = self->size;
    const char *p_current = self->p_start;
    ULONG field_size      = HttpHdrCache_GetFieldSize(p_current,remaining);

    while ((0 != remaining) && (0 != memcmp(p_current,field_name,name_size)))
    {
        p_current += field_size;
        remaining -= field_size;
        field_size =HttpHdrCache_GetFieldSize(p_current,remaining);
    }
    if(0 != remaining)
    {    
        HttpHdrStream_Put(self->p_stream,p_current,field_size);
        status = OK;
    }
    return status;
}

/****************************************************************************
*
*  Function Name:  HttpHdrCache_Display   
*  Description   :
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
void HttpHdrCache_Display(HTTP_HDR_CACHE *self)
{
    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HttpHdrCache_Display",
                "Cached Header = [%s]",self->p_start));
}



