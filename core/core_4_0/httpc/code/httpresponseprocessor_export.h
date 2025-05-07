#ifndef HTTPRESPONSEPROCESSOR_EXPORT_H__
#define HTTPRESPONSEPROCESSOR_EXPORT_H__

#if defined(__cplusplus)
extern "C"
{
#endif
#include "http_defines.h"
extern void CloseCurrentSessionAndDispatchNext(HTTP_SESSION *HttpSession);
void SendResult(HTTP_SESSION *HttpSession, HTT_RESULT result_code);
void InitResponseHandlerToDefault(HEADER_RESPONSE_HANDLER * response_handlers);
void AddSgwProcessorToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void AddRedirectionHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void AddDefaultResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER* response_handler);
void AddErrorResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
HTT_RESULT ConvertHttpStatusCodeToHttResult(HTTP_SESSION *HttpSession, ULONG status_code);
void AddDownloadCompleteHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void AddDownloadStatusHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
void NotifyDownloadStatusToActualClientExecuteCallback(HTTP_SESSION *HttpSession, PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired);

#if defined(__cplusplus)
}
#endif
#endif
