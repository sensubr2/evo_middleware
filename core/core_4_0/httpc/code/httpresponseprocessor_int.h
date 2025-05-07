#ifndef HTTPRESPONSEPROCESSOR_INT_H__
#define HTTPRESPONSEPROCESSOR_INT_H__

#if defined(__cplusplus)
extern "C"
{
#endif

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "cmi_cmm.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "type.h"
#include "api_cmm.h"
#include "mem_obj.h"
#include "SocketClass.h"
#include "http_socket.h"
#include "apiofs.h"
#include "ip_util.h"
#include "httpcevt.h"
#include "httpctsk.h"
#include "apievent.h"
#include "ofs_communicator.h"
#include "ofsevent.h"
#include "httpresponseprocessor_export.h"




BOOLEAN IsAuthenticationTypeDigest(HTTP_RESPONSE_HEADER *parsed_response);


void printdatainhex(char *data, ULONG size);
void InitializeChunkedDataHandler(HTTP_SESSION *HttpSession);
void InitializeNoChunkedDataHandler(HTTP_SESSION *HttpSession);
void AddLastChunkRequiredToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void InitializeOfsChunkAcqPayloadUsingSocketSession(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                                                 HTTP_SESSION *HttpSession);
void AddReceiveZeroResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void NotifyActualClientAboutDownloadComplete(HTTP_SESSION *HttpSession);
void NotifyActualClientAboutDownloadComplete(HTTP_SESSION *HttpSession);
void NotifyDownloadStatusToActualClient(HTTP_SESSION *HttpSession);
void SendResultAndDispatchNextRequest(HTTP_SESSION *HttpSession, HTT_RESULT result);

STATUS HttpAuthenticate(HTTP_RESPONSE_HEADER *parsed_response);
STATUS HandleReadResponseHeader(HTTP_SESSION *HttpSession);

char *GetCurrentHdrMemoryPosition(MEMORY_OBJECT *hdr_mem_obj, ULONG	current_index);
ULONG GetHdrMemoryRemBuffSize(MEMORY_OBJECT *hdr_mem_obj, ULONG	current_index);
STATUS ParseCRLF(char *curr_position, ULONG *buf_size);
STATUS GetChunkSize(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response);
STATUS CopyChunkDataFromParsingBuffer(HEADER_BUFFER_OBJECT *header_buff_obj, 
                                       RESPONSE_BUFFER_OBJECT *resp_buff_obj, ULONG *remaining_chunk_size);

STATUS ReceiveChunkDataFromSocketForNoTransferEncoding(HTTP_SESSION *HttpSession);                                       
STATUS ReceiveChunkDataFromSocket(RESPONSE_BUFFER_OBJECT *resp_buff_obj, 
		SOCKET_OBJECT *sock_obj,LONG *copy_size);
STATUS GetCrLF(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response);
STATUS ProcessHttpResponse(HTTP_SESSION *HttpSession);
STATUS HandleHttpUnAuthorizedAccess(HTTP_SESSION* HttpSession);
STATUS HTTP_UnAuthorized_Handler_withSGW(HTTP_SESSION *HttpSession, HTT_RESULT result);
STATUS HandleFullMemAllotedAquisition(HTTP_SESSION *HttpSession);
STATUS HandleChunkedMemoryAquisition(HTTP_SESSION *HttpSession);


/*Static  functions*/

STATUS HandleStateNoTransferEncoding(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkSize(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkData(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkCrLf(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);
STATUS HandleStateChunkTrailor(HTTP_SESSION *HttpSession,BOOLEAN *RecvDone);

STATUS HandleNoTransferEncodingData(HTTP_SESSION *HttpSession, HTT_RESULT result);
STATUS HandleLinearData(HTTP_SESSION *HttpSession, HTT_RESULT result);
STATUS ProcessHttpResult(HTTP_SESSION *HttpSession, HTT_RESULT result);
void PreparePayloadForSendingResult(HTTP_SESSION *HttpSession, HTT_RESULT result_code, OFS_PL_HTTP_RESULT *payload);
STATUS HTTP_UnAuthorized_Handler_default(HTTP_SESSION *HttpSession, HTT_RESULT result);
STATUS HTTP_Redirection_Handler_default(HTTP_SESSION *HttpSession, HTT_RESULT result);




HTTP_READ_STATUS GetReadCompletionStatus_ErrorResponse(HTTP_SESSION * psession);
STATUS HTTP400To600ResponseHandler_handleErrorResponseReceived(HTTP_SESSION  * psession, HTT_RESULT result);
STATUS HTTP400To600ResponseHandler_handlerDefault(HTTP_SESSION  * psession, HTT_RESULT result);

HTTP_READ_STATUS GetReadStatusForReceiveZero_default
                              (HEADER_RESPONSE_HANDLER *this_response_handler);

HTTP_READ_STATUS GetReadStatusForReceiveZero_default
                              (HEADER_RESPONSE_HANDLER *this_response_handler);
void NotifyCallbackForReceiveZero(HTTP_SESSION* HttpSession);
void NotifyCallbackForReceiveZero_default(HTTP_SESSION* HttpSession);

void InitPayloadToDefault(OFS_PL_HTTP_RESULT *payload_to_send);
STATUS AllocateMemoryAndCopyHeader(HTTP_SESSION *HttpSession, MEMORY_OBJECT *memory_to_copy_data);
void CopyHeaderToOfsPayload(HTTP_SESSION *HttpSession, OFS_PL_HTTP_RESULT *payload_to_send);

/*INLINE FUNCTIONS*/
INLINE ULONG GetPayloadHeaderSize(HEADER_BUFFER_OBJECT *header_buff_obj, HTTP_RESPONSE_HEADER *parsed_response);
INLINE void discardContinueHeaderLength(HTTP_SESSION *HttpSession);
INLINE void initpayloadHeaderSize(HTTP_SESSION *HttpSession, OFS_PL_HTTP_RESULT *payload_to_send);
INLINE ULONG GetContentSizeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response);
INLINE HTTP_TIME_STAMP GetLastModifiedFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response);
INLINE void* GetObjectTypeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response);
INLINE void* GetNewUrlFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response);
INLINE BOOLEAN IsRedirectedUrlNotNullInThisParsedResponse(HTTP_RESPONSE_HEADER *session_parsed_response);
INLINE BOOLEAN IsHttpErrorResponseHandlingPossible(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsItLinearData(HTTP_SESSION *HttpSession);
INLINE BOOLEAN IsItNoTransferEncodedData(HTTP_SESSION *HttpSession);
INLINE HTTPFNCLBK GetCallback(HTTP_SESSION *HttpSession);
INLINE void NotifyCallbackForReceiveZeroExecute(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired);

#if defined(__cplusplus)
}
#endif


#endif
//need to move this to httpresponseprocessor_export.h
