#include "type.h"
#include "apitype.h"

#ifndef HTTPRESPONSEPROCESSOR_H
#define HTTPRESPONSEPROCESSOR_H

#define MAX_RECV_SIZE   1024 * 1024
#define INTERNAL_MEMORY_FOR_CHUNK_DATA_ACQUSITION   1024
#define INTERNAL_MEMORY_FOR_CHUNK_DATA_HEADER_ACQUSITION   128

#define HANDLE_CHUNK_STATE(x, y, z) ((*(gpf_chunk_handler_list + (int)x))(y,z))

typedef STATUS (*PF_CHUNK_STATE)(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);

STATUS HandleStateNoTransferEncoding(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkSize(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkData(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkCrLf(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkTrailor(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
void IfUrlIsStillInCacheDiscardIt(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsHeaderCopyRequiredAndPossible(HTTP_SESSION *HttpSession, HTT_RESULT result_code);
INLINE BOOLEAN ResourceIsNotRedirectedOrMoved(HTT_RESULT result_code);
INLINE HTTP_RESPONSE_HEADER* GetSession_parsed_response(HTTP_SESSION *HttpSession);
void PrintResponseHeader(HEADER_BUFFER_OBJECT *header_buff_obj);
STATUS HandleChunkedData(HTTP_SESSION *HttpSession, HTT_RESULT result);
HTTP_READ_STATUS GetReadCompletionStatus_default(HTTP_SESSION* psession);
HTTP_READ_STATUS GetReadStatusForReceiveZero_lastChunkRequired(HEADER_RESPONSE_HANDLER *this_response_handler);
INLINE void NotifyActualClientAboutDownloadCompleteExecute(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired);


INLINE BOOLEAN IsHttpSecureUsed(HTTP_SESSION *HttpSession);
void FreePostDataTag(HTTP_SESSION *HttpSession);

#endif

