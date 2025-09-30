/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_httpd.c */

#ifndef SLIM_CONFIG_DISABLE_HTTPD
slim_bool TVHandleString_Reset(TVHandleString *self);
slim_bool TVHandleString_Initialize(TVHandleString *self);
void TVHandleString_Finalize(TVHandleString *self);
slim_bool TVHandleString_WriteContentString(TVHandleString *self, slim_char *in_s, slim_int in_len);
slim_bool THTTPDStream_Initialize(THTTPDStream *self);
void THTTPDStream_Start(THTTPDStream *self, TStream *in_stream);
slim_bool THTTPDStream_End(THTTPDStream *self);
void THTTPDStream_Finalize(THTTPDStream *self);
slim_int THTTPDStream_ReceiveRequest(THTTPDStream *self, slim_int *out_sleep);
slim_int THTTPDStream_SendResponse(THTTPDStream *self, slim_int *out_sleep);
slim_int THTTPDStream_Progress(THTTPDStream *self);
slim_bool THTTPD_Initialize(THTTPD *self);
void THTTPD_Finalize(THTTPD *self);
slim_bool THTTPD_SetTerminalIdSS(THTTPD *self, slim_char *in_s, slim_int in_len);
slim_int THTTPD_StartListening(THTTPD *self);
slim_bool THTTPD_StartTOTCP(THTTPD *self, slim_int in_domain, slim_ip_addr *in_addr, slim_int in_port);
slim_int THTTPD_Progress(THTTPD *self, slim_int *out_sleep);
void THTTPD_SetNotifyStateProc(THTTPD *self, HTTPDStreamNotifyStateProc in_proc, slim_opaque in_userdata);
#endif

/* slim_push.c */


/* slim_push_cmd.c */

slim_bool TPushCmdQueue_Initialize(TPushCmdQueue *self);
void TPushCmdQueue_Finalize(TPushCmdQueue *self);
slim_int TPushCmdQueue_Length(TPushCmdQueue *self);
void TPushCmdQueue_PostCommandNoMemory(TPushCmdQueue *self, TPushCommand *in_cmd);
slim_bool TPushCmdQueue_PostCommand(TPushCmdQueue *self, TPushCommand *in_cmd);
slim_bool TPushCmdQueue_PeekCommand(TPushCmdQueue *self, TPushCommand *out_cmd);
slim_bool TPushCmdQueue_GetCommand(TPushCmdQueue *self, TPushCommand *out_cmd);
slim_bool TPushStandard_PostNotifyArrival(TPushStandard *self, slim_pix in_pix, slim_int in_type);
slim_bool TPushStandard_PostNotifyDeleted(TPushStandard *self, slim_pix in_pix);
slim_bool TPushStandard_PostNotifyConnectionState(TPushStandard *self, slim_int in_state);
slim_bool TPushStandard_PostNotifyError(TPushStandard *self, slim_int in_type, slim_int in_err_code);
slim_bool TPushStandard_PostNotifyArrivalExternal(TPushStandard *self, slim_byte *in_buf, slim_int in_len, slim_int in_type, slim_int in_charset);

/* slim_push_handler.c */

slim_bool WAPReader_Initialize(TWAPReaderClass *in_class);
void WAPReader_Finalize(TWAPReaderClass *in_class);
slim_pix WAPReader_NewItem(TWAPReaderClass *in_class, slim_int in_size);
slim_bool TWAPReader_IsDone(TWAPReader self);
void iTWAPReader_Initialize0(iTWAPReader *iself, TWAPReaderClass *in_class, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc);
TWAPReader WAPReader_New(TWAPReaderClass *in_class, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc);
void TWAPReader_Delete(TWAPReader self);
slim_bool TWAPReader_SetContent(TWAPReader self, slim_byte *in_content, slim_int in_len, slim_int in_charset, slim_int in_id, TFixedString in_param);
void TWAPReader_Abort(TWAPReader self);
slim_int TWAPReader_Progress(TWAPReader self, slim_int *out_sleep, slim_int in_max_stay);
slim_pix TWAPReader_RegisterHandlers(TWAPReader self, TXMLContentHandler *in_content_handler, TXMLErrorHandler *in_error_handler, TXMLLexicalHandler *in_lexical_handler, TWBXMLTokenResolver *in_resolver, slim_int in_type, slim_pix *out_prev_pix);
void TWAPReader_RemoveHandlers(TWAPReader self, slim_pix in_pix);
slim_int TGuessTextTokenHandler_HandleToken(TTokenHandler *self, TxxToken *in_token, slim_opaque in_user_data);
slim_bool TPushHandler_Initialize(TPushHandler*self, slim_opaque in_userdata, WAPReaderNotifyStateProc in_proc);
void TPushHandler_Finalize(TPushHandler*self);
void TPushHandler_SetWakeUpCallback(TPushHandler*self, WakeUpProc in_proc, slim_opaque in_aux);
void TPushHandler_WakeUpApplication(TPushHandler*self);
slim_bool TPushHandler_AllDone(TPushHandler *self);
slim_int TPushHandler_Progress(TPushHandler*self, slim_int *out_sleep, slim_int in_max_stay);
slim_pix TPushHandler_RegisterHandlers(TPushHandler*self, TXMLContentHandler *in_content_handler, TXMLErrorHandler *in_error_handler, TXMLLexicalHandler *in_lexical_handler, TWBXMLTokenResolver *in_resolver, slim_int in_type, slim_pix *out_prev_pix);
void TPushHandler_RemoveHandlers(TWAPReader self, slim_pix in_pix);

/* slim_push_httpd.c */

#ifndef SLIM_CONFIG_DISABLE_HTTPD
#ifdef SLIM_CONFIG_USE_HTTPD
THTTPDRequest * HTTPDRequest_New(void);
void THTTPDRequest_Delete(THTTPDRequest *self);
void THTTPDRequest_Initialize(THTTPDRequest *self, THTTPDRequestLine *in_line, THTTPDRequestHeader *in_header);
void THTTPDRequest_Finalize(THTTPDRequest *self);
slim_bool THTTPDRequest_Reset(THTTPDRequest *self);
void THTTPDRequest_StartHeader(THTTPDRequest *self, slim_int in_off);
slim_int THTTPDRequest_Type(THTTPDRequest *self);
slim_int THTTPDRequest_HeaderReceiving(THTTPDRequest *self, slim_char *in_s, slim_int in_len);
slim_int THTTPDRequest_HeaderReceived(THTTPDRequest *self);
void THTTPDRequest_StartEntity(THTTPDRequest *self, slim_int in_off);
slim_int THTTPDRequest_EntityReceiving(THTTPDRequest *self, slim_char *in_cont_str, slim_int in_len);
slim_int THTTPDRequest_EntityReceived(THTTPDRequest *self);
slim_int THTTPDRequestLine_Receiving(THTTPDRequestLine *self, slim_char *in_s, slim_int in_len);
slim_int THTTPDRequestLine_Received(THTTPDRequestLine *self, slim_char *in_cont_str);
void THTTPDRequestLine_Initialize(THTTPDRequestLine *self);
void THTTPDRequestHeader_Initialize(THTTPDRequestHeader *self);
void THTTPDResponse_SetRequest(THTTPDResponse *self,THTTPDRequest *in_request);
THTTPDResponse * HTTPDResponse_New(void);
void THTTPDResponse_Delete(THTTPDResponse *self);
slim_bool THTTPDResponse_Initialize(THTTPDResponse *self);
void THTTPDResponse_Finalize(THTTPDResponse *self);
slim_bool THTTPDResponse_Reset(THTTPDResponse *self);
void THTTPDResponse_SetTerminalIdFS(THTTPDResponse *self, TFixedString in_fs);
slim_int THTTPDResponse_CreateResponse(THTTPDResponse *self);
slim_int THTTPDResponse_Length(THTTPDResponse *self);
slim_char* THTTPDResponse_Lock(THTTPDResponse *self);
void THTTPDResponse_Unlock(THTTPDResponse *self);
#endif
slim_bool THTTPDEntityHandler_Initialize(THTTPDEntityHandler *self, TPushHandler *in_handler);
void THTTPDEntityHandler_Finalize(THTTPDEntityHandler *self);
void THTTPDEntityHandler_Abort(THTTPDEntityHandler *self);
slim_int THTTPDEntityHandler_PostEntity(THTTPDEntityHandler *self, slim_byte *in_byte, slim_int in_len, TFixedString in_param);
#ifdef SLIM_CONFIG_USE_PUSH_CUSTOM
slim_int TMIMEIterator_GetMIMEParts(TMIMEIterator *self, TMIMEParts *out_parts);
#endif
slim_int THTTPDEntityHandler_Progress(THTTPDEntityHandler *self);
#endif

/* slim_push_si.c */

slim_bool TSIItem_FindAttributeX(TSIItem *self, slim_pix in_pix, slim_int in_attr_id, slim_int *out_off, slim_int *out_len);
slim_bool TSIManager_Initialize(TSIManager *self, SIReadyNotifyProc in_proc, SIActivateProc in_activvate_proc, slim_opaque in_userdata);
void TSIManager_Activate(TSIManager *self, slim_pix in_pix);
void TSIManager_DeleteItem(TSIManager *self, slim_pix in_pix);
void TSIManager_Finalize(TSIManager *self);
void TSITokenResolver_Init(TSITokenResolver *self, TSITokenResolverClass *in_class, slim_opaque in_userdata);
void SITokenResolver_Initialize(TSITokenResolverClass *in_class);
void SITokenResolver_Finalize(TSITokenResolverClass *in_class);
#ifdef SLIM_CONFIG_DEBUG
void TSIItem_DebugDump(TSIItem *self);
void TSIManager_DebugDump(TSIManager *self);
#endif

/* slim_push_sl.c */

void TSLContentHandler_Init(TSLContentHandler *self, TSLContentHandlerClass *in_class, slim_opaque in_userdata);
void SLContentHandler_Initialize(TSLContentHandlerClass *in_class, SLCallbackProc in_proc);
void SLContentHandler_Finalize(TSLContentHandlerClass *in_class);
void TSLTokenResolver_Init(TSLTokenResolver *self, TSLTokenResolverClass *in_class, slim_opaque in_userdata);
void SLTokenResolver_Initialize(TSLTokenResolverClass *in_class);
void SLTokenResolver_Finalize(TSLTokenResolverClass *in_class);

/* slim_push_std.c */

void TPushStore_Initialize(TPushStore *self, slim_opaque in_userdata);
slim_int TPushStore_GetDesc(TPushStore *self, slim_int in_id);
slim_bool TPushStore_StartStore(TPushStore *self, slim_byte *in_data, slim_int in_len, slim_int in_mime_id, slim_int in_charset);
void TPushStore_Abort(TPushStore *self);
slim_int TPushStore_Progress(TPushStore *self);
void TPushStore_Finalize(TPushStore *self);
void TPushStandard_ItemsFinalize(TPushStandard *self);
#ifdef SLIM_CONFIG_DEBUG
void TPushStandard_DebugAllDump(TPushStandard *self);
#endif

/* slim_time_iso8601.c */

slim_bool slim_time_iso8601_parse(slim_char *in_s, slim_int in_len, slim_time *out_time);
slim_bool slim_time_period_parse(slim_char *in_s, slim_int in_len, slim_date *out_date);

/* slim_token_hpdhead0.c */

THTTPDHeaderInfo * HTTPDHeaderInfo_FindSS(slim_char *in_s, slim_int in_slen);

/* slim_token_hpdrqst0.c */

THTTPDRequestInfo * HTTPDRequestInfo_FindSS(slim_char *in_s, slim_int in_slen);

/* slim_token_wapctyp0.c */

TWAPContentTypeInfo * WAPContentTypeInfo_FindSS(slim_char *in_s, slim_int in_slen);
