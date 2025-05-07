/* ANSI includes */
//#include "Internal.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "coredbg.h"
/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */
#include "httpcevt.h"   /* HTTPC events & payloads */
#include "httpc.h"
#include "coredbg.h"
#include "httphdr_stream.h"
#include "httphdr_cache.h"
#include "http_url.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_header.h"


/****************************************************************************
*
*  Function Name:  HttpHdrStream_Init
*  Description   :    initialises the header stream object to form Http request.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HttpHdrStream_Init(HTTP_HDR_STREAM *self)
{
      STATUS status = NOT_OK ;

      self->p_start   = (char *)APIPseudoMalloc(HTTP_HDR_STREAM_BLOCK_SIZE);
      if(NULL != self->p_start)
      {
       *self->p_start  = '\0';
       self->p_current = self->p_start;
       self->available = HTTP_HDR_STREAM_BLOCK_SIZE;
       status = OK;
      }

      return status;

}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_NoOfBlocks
*  Description   :    calculates no of blocks based on size
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static ULONG HttpHdrStream_NoOfBlocks(ULONG size)
{
    ULONG blocks = (size / HTTP_HDR_STREAM_BLOCK_SIZE);
    if(0 != (size % HTTP_HDR_STREAM_BLOCK_SIZE))
        ++blocks;
    return blocks;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_MoveCurrent
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HttpHdrStream_MoveCurrent(HTTP_HDR_STREAM *self,ULONG length)
{
    self->p_current += length;
    self->available -= length;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Realloc
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HttpHdrStream_Realloc(HTTP_HDR_STREAM *self,ULONG required)
{
    ULONG offset = (self->p_current - self->p_start);

    self->available = HTTP_HDR_STREAM_BLOCK_SIZE * HttpHdrStream_NoOfBlocks(offset + required);
    self->p_start   = (char *)APIPseudoRealloc(self->p_start, self->available);
    self->p_current = self->p_start + offset;
    self->available -= offset;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Print
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HttpHdrStream_Print(HTTP_HDR_STREAM *self,const char *format,...)
{
    va_list ap;
    ULONG   actual;

    va_start(ap, format);
    actual = vsnprintf(self->p_current,self->available,format,ap);
    if(actual >= self->available)
    {
        HttpHdrStream_Realloc(self,actual+2); /* since we are doing vsnprintf we need 1 more byte for \0 , 2 byte we have added here for safety*/
        actual  = vsnprintf(self->p_current,self->available,format,ap);
        /*TODO: error handling*/
    }
    HttpHdrStream_MoveCurrent(self,actual);
    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Put
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HttpHdrStream_Put(HTTP_HDR_STREAM *self,const char *ptr,ULONG length)
{
    if(length >= self->available)
    {
        HttpHdrStream_Realloc(self,length+2);
    }
    memcpy(self->p_current,ptr,length);
    self->p_current[length] = '\0';
    HttpHdrStream_MoveCurrent(self,length);
    return OK;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Puts
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HttpHdrStream_Puts(HTTP_HDR_STREAM *self,const char *str)
{
    return HttpHdrStream_Put(self,str,strlen(str));
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Reset
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpHdrStream_Reset(HTTP_HDR_STREAM *self)
{
    self->available = HTTP_HDR_STREAM_BLOCK_SIZE * HttpHdrStream_NoOfBlocks(self->p_current - self->p_start);
    self->p_current = self->p_start;
}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Display
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpHdrStream_Display(HTTP_HDR_STREAM *self)
{
    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HttpHdrStream_Display",
                "Header = [%s]",self->p_start));

}

/****************************************************************************
*
*  Function Name:  HttpHdrStream_Free
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HttpHdrStream_Free(HTTP_HDR_STREAM *self)
{
    if(self->p_start_replica_for_free != NULL)
    {
        APIPseudoFree(self->p_start_replica_for_free);
        self->p_start_replica_for_free = NULL;
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HttpHdrStream_Free",
                    "Freed self->p_start = [%p]",self->p_start_replica_for_free));
    }
}

