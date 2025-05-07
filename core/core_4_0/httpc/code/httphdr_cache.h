#ifndef HTTP_HDR_CACHE_H
#define HTTP_HDR_CACHE_H

typedef struct 
{
   const char      *p_start;
   ULONG            size;
   HTTP_HDR_STREAM *p_stream;
} HTTP_HDR_CACHE;
void HttpHdrCache_Display(HTTP_HDR_CACHE *self);
extern void    HttpHdrCache_Init(HTTP_HDR_CACHE *self,const char *p_start, ULONG size,HTTP_HDR_STREAM *p_stream);
extern STATUS HttpHdrCache_WriteField(const HTTP_HDR_CACHE *self,const char *field_name);

#endif
