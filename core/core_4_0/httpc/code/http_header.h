
#ifndef HTTP_HEADER_H
#define HTTP_HEADER_H
/* ANSI includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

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
#include <string.h>
#include "api_cmm.h"
#include "mem_obj.h"


typedef struct
{
   const HTTP_URL *p_url;
   HTTP_HDR_STREAM stream;
   HTTP_HDR_CACHE  cache;
} HTTP_HEADER;


typedef struct http_header_inputs_
{
    char                Date[64];    
    char                UserAgent[256];    
    char                cookie[1024];
    ULONG               ContentLength;   
    HTTP_HEADER_TYPE    http_header_type_bitmask;
    BOOLEAN             ReadHeaderFromCache;
    HTTP_AUTH_ATTR      attr;

    char                *p_prop_hdr;
    ULONG               prop_hdr_size;
    MEMORY_TAG          prop_hdr_tag ;   
    
    char                *p_cache_hdr;    
    ULONG               cache_hdr_size;
    MEMORY_TAG          cache_hdr_tag ;   

}HTTP_HEADER_INPUTS;


extern STATUS HttpHeader_Init(HTTP_HEADER *self,const HTTP_URL *p_url,const char *p_cache,ULONG size);
extern STATUS HttpHeader_FormatGet(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs);
extern STATUS HttpHeader_FormatHead(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs);
extern STATUS HttpHeader_FormatPost(HTTP_HEADER *self,HTTP_HEADER_INPUTS *Inputs);
extern BOOLEAN IsFieldValid(char *field);
void HttpHeader_Free(HTTP_HEADER *self);

#endif


