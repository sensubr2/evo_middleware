#ifndef HTTP_HDR_STREAM_H
#define HTTP_HDR_STREAM_H

#ifndef HTTP_HDR_STREAM_BLOCK_SIZE
#define HTTP_HDR_STREAM_BLOCK_SIZE 512
#endif



typedef struct _http_hdr_stream
{
   char  *p_start;
   char  *p_current;
   ULONG  available;
   char  *p_start_replica_for_free;
}HTTP_HDR_STREAM;

void HttpHdrStream_Free(HTTP_HDR_STREAM *self);
void HttpHdrStream_Display(HTTP_HDR_STREAM *self);

extern STATUS HttpHdrStream_Init(HTTP_HDR_STREAM *self);
extern STATUS HttpHdrStream_Print(HTTP_HDR_STREAM *self,const char *format,...);
extern STATUS HttpHdrStream_Put(HTTP_HDR_STREAM *self,const char *ptr,ULONG length);
extern STATUS HttpHdrStream_Puts(HTTP_HDR_STREAM *self,const char *str);
extern void   HttpHdrStream_Reset(HTTP_HDR_STREAM *self);

#endif
