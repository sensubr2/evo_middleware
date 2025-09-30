/*
	slim_push_httpd.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>
#include <slim/private/package/push/libpush.h>

#ifndef SLIM_CONFIG_DISABLE_HTTPD
/* Customize */

static slim_int
WAPContentTypeToID(slim_char *in_char, slim_int in_len)
{
	TWAPContentTypeInfo *info;
	info = WAPContentTypeInfo_FindSS(in_char, in_len);
	if(info != slim_nil){
		return info->fId;
	}
	else {
		return -1;
	}
}

/* len < 0 : not found */
/* len >=0 : found     */
static slim_int
slim_find_crlf(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if(!slim_splafter_str(ss, SLIM_HTTP_STREAM_TEXT_CRLF))
		return -1;
	return ss[1].len;
}


/* ugh! we need this function because of HTTPDEntityHandler. */
#ifdef SLIM_CONFIG_USE_HTTPD

/* request related */
/* similar to HTTPStreamUtil_FindEndOfResponse */
static slim_int
HTTPDHeaderUtil_FindEndOfHeaders(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	if (slim_splafter_str(ss, SLIM_HTTP_STREAM_TEXT_CRLFCRLF))
		return ss[0].s - in_s;
	return -1;
}


/* len < 0 : not found */
/* len >=0 : found     */
static slim_int
slim_httpd_find_EORequestLine(slim_char *in_s, slim_int in_len)
{
	return slim_find_crlf(in_s, in_len);
}

void THTTPDRequestLine_Initialize(THTTPDRequestLine *self);
void THTTPDRequestHeader_Initialize(THTTPDRequestHeader *self);

#define THTTPDRequestLine_Finalize(self) ((void*)0)
static void THTTPDRequestLine_SetOfflen(THTTPDRequestLine *self, slim_int in_off, slim_int in_len);

#define THTTPDRequest_RequestLine(self) ((self)->fRequestLine)
static void THTTPDRequestHeader_Finalize(THTTPDRequestHeader *self);
static void THTTPDRequestHeader_StartHeader(THTTPDRequestHeader *self, slim_int in_off);
static slim_int THTTPDRequestHeader_Receiving(THTTPDRequestHeader *self, slim_char *in_cont_str, slim_int in_len);
#define THTTPDRequestHeader_ContentLength(self) ((self)->fContentLength)

typedef struct TMyHTTPDRequest_ TMyHTTPDRequest;
struct TMyHTTPDRequest_{
	THTTPDRequest fBase;
	THTTPDRequestLine fLineEns;
	THTTPDRequestHeader fHeaderEns;
};

THTTPDRequest *
HTTPDRequest_New(void)
{
	TMyHTTPDRequest *myself;

	myself = slim_memory_alloc(sizeof(TMyHTTPDRequest));
	if(!myself)
		return slim_nil;

	THTTPDRequestLine_Initialize(&myself->fLineEns);
	THTTPDRequestHeader_Initialize(&myself->fHeaderEns);
	THTTPDRequest_Initialize(&myself->fBase, &myself->fLineEns, &myself->fHeaderEns);
	return &myself->fBase;
}
void
THTTPDRequest_Delete(THTTPDRequest *self)
{
	THTTPDRequest_Finalize(self);
	slim_memory_free(self);
}

/* ugh! bad symmetry for (line|header) finalize and initialize */
void
THTTPDRequest_Initialize(THTTPDRequest *self, THTTPDRequestLine *in_line, THTTPDRequestHeader *in_header)
{
	self->fRequestLine = in_line;
	self->fHeader = in_header;
	self->fStatusCode = SLIM_E_REQ_GENERAL; /* ugh! dirty! */
	self->fEntity.off = self->fEntity.len = 0;
}

void
THTTPDRequest_Finalize(THTTPDRequest *self)
{
	THTTPDRequestLine_Finalize(self->fRequestLine);
	THTTPDRequestHeader_Finalize(self->fHeader);
}

slim_bool
THTTPDRequest_Reset(THTTPDRequest *self)
{
	THTTPDRequestLine_Initialize(self->fRequestLine);
	THTTPDRequestHeader_Initialize(self->fHeader);
	return slim_true;
}


void
THTTPDRequest_StartHeader(THTTPDRequest *self, slim_int in_off)
{
	THTTPDRequestHeader_StartHeader(self->fHeader, in_off);
}

slim_int
THTTPDRequest_Type(THTTPDRequest *self)
{
	if(self->fRequestLine->fInfo)
		return self->fRequestLine->fInfo->fBase.fID;

	return SLIM_TKID_HPDRQST_NOTFOUND;
}

static void
THTTPDRequest_Success(THTTPDRequest *self)
{
	self->fStatusCode = SLIM_E_REQ_SUCCESS;
}

static void
THTTPDRequest_SetErrorCPITagInvalid(THTTPDRequest *self)
{
	self->fStatusCode = SLIM_E_REQ_CPI_INVALID;
}


#define THTTPDRequest_CPITagIsOK(self) slim_true

slim_int
THTTPDRequest_HeaderReceiving(THTTPDRequest *self, slim_char *in_s, slim_int in_len)
{
	slim_int res;
	res = THTTPDRequestHeader_Receiving(self->fHeader, in_s, in_len);
	if(res == SLIM_E_OK){
		if(THTTPDRequest_CPITagIsOK(self))
			return SLIM_E_OK;
		THTTPDRequest_SetErrorCPITagInvalid(self);
		return SLIM_E_GENERIC;
	}
	return res;
}

slim_int
THTTPDRequest_HeaderReceived(THTTPDRequest *self)
{
	THTTPDRequest_Success(self);
	return SLIM_E_OK;
}

void
THTTPDRequest_StartEntity(THTTPDRequest *self, slim_int in_off)
{
	self->fEntity.off = in_off;
	self->fEntitySize = THTTPDRequestHeader_ContentLength(self->fHeader);
}

slim_int
THTTPDRequest_EntityReceiving(THTTPDRequest *self, slim_char *in_cont_str, slim_int in_len)
{
	if(in_len >= self->fEntitySize){
		self->fEntity.len = self->fEntitySize;
		SLIM_DP(("[deb] entity: %d %.*s", self->fEntity.len, self->fEntity.len, in_cont_str+self->fEntity.off));
		return SLIM_E_OK;
	}
	return SLIM_E_WOULDBLOCK;
}

slim_int
THTTPDRequest_EntityReceived(THTTPDRequest *self)
{
	return SLIM_E_OK;
}

/* request line related*/

slim_int
THTTPDRequestLine_Receiving(THTTPDRequestLine *self, slim_char *in_s, slim_int in_len)
{
	slim_int result;
	slim_split_ss ss;
	result = slim_httpd_find_EORequestLine(in_s, in_len);
	if(result > 0){
		SLIM_SPLIT_SS_SET(ss, in_s, in_len);
		slim_ss_skipwhite(&ss.s, &ss.len);
		THTTPDRequestLine_SetOfflen(self, ss.s - in_s, result);
		return SLIM_E_OK;
	}
	return SLIM_E_WOULDBLOCK;
}

slim_int
THTTPDRequestLine_Received(THTTPDRequestLine *self, slim_char *in_cont_str)
{
	slim_split_ss ss[2];
	slim_char *s = in_cont_str + self->fOfflen.off;
	slim_bool ok;

	SLIM_SPLIT_SS_SET(ss[0], s, self->fOfflen.len);
	ok = slim_spltoken_delim_ctype(&ss[0], SLIM_CLIB_CTYPE_WHITE);
	if (ok) {
		self->fInfo = HTTPDRequestInfo_FindSS(ss[1].s, ss[1].len);
	}
	/* self->fInfo == slim_nil meanse unsupporte, not SLIM_E_GENERIC */
	return SLIM_E_OK;
}

void
THTTPDRequestLine_Initialize(THTTPDRequestLine *self)
{
	self->fOfflen.off = self->fOfflen.len = 0;
	self->fInfo = slim_nil;
}


static void
THTTPDRequestLine_SetOfflen(THTTPDRequestLine *self, slim_int in_off, slim_int in_len)
{
	self->fOfflen.off = in_off;
	self->fOfflen.len = in_len;
}


void
THTTPDRequestHeader_Initialize(THTTPDRequestHeader *self)
{
	self->fWhole.off = 0;
	self->fWhole.len = 0;
	self->fBOL = 0;
	self->fContentLength = -1;
	self->fCPITag[0] = SLIM_C('\0');
	self->fAppId.off = -1;
	self->fAppId.len = 0;
	self->fInitiator.off = -1;
	self->fInitiator.len = 0;
}

static void
THTTPDRequestHeader_Finalize(THTTPDRequestHeader *self)
{
}
static void
THTTPDRequestHeader_StartHeader(THTTPDRequestHeader *self, slim_int in_off)
{
	self->fBOL = in_off;
	self->fWhole.off = in_off;
}

static slim_bool
THTTPDRequestHeader_ParseOneHeader(THTTPDRequestHeader *self, slim_char *in_cont_str, slim_int in_off, slim_int in_len)
{
	slim_split_ss ss[2];
	THTTPDHeaderInfo *info;
	slim_int remain_len;
	slim_char *s = in_cont_str + in_off;

	SLIM_SPLIT_SS_SET(ss[0], s, in_len);
	if(!slim_splbefore_char(ss, SLIM_C(':'))){
		SLIM_DP(("header error %.*s", in_len, s));
		return slim_false;
	}

	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	info = HTTPDHeaderInfo_FindSS(ss[1].s, ss[1].len);
	if(!info){
		SLIM_DP(("unsupported header %.*s", ss[1].len, ss[1].s));
		return slim_true; /* ignore */
	}
	if(!slim_splafter_char(ss, SLIM_C(':'))){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	switch(info->fBase.fID){
	case SLIM_TKID_HPDHEAD_Content_Length:
		self->fContentLength = slim_ss_atoi(ss[0].s, ss[0].len, slim_nil, &remain_len);
		if(remain_len != 0){
			/* bad format. treat as "no Content-Length header" */
			SLIM_DP(("but content len"));
			self->fContentLength = -1;
			return slim_false;
		}
		return slim_true;
		break;
	case SLIM_TKID_HPDHEAD_Host:
		if(ss[0].len != 0){
			SLIM_DP(("host exist. bad request"));
			return slim_false;
		}
		return slim_true;
		break;
	case SLIM_TKID_HPDHEAD_X_Wap_Initiator_URI:
		self->fInitiator.off = ss[0].s - in_cont_str;
		self->fInitiator.len = ss[0].len;
		return slim_true;
		break;
	case SLIM_TKID_HPDHEAD_X_Wap_CPITag:
		if(ss[0].len != 4){
			SLIM_DP(("cpitag format error "));
			return slim_false;
		}
		slim_memcpy(self->fCPITag, ss[0].s, ss[0].len);
		return slim_true;
		break;
	case SLIM_TKID_HPDHEAD_X_Wap_Application_Id:
		self->fAppId.off = ss[0].s - in_cont_str;
		self->fAppId.len = ss[0].len;
		return slim_true;
		break;
	default:
		SLIM_DP(("tkid %d", (info->fBase.fID)));
		return slim_true;
	}
	return slim_true;
}

static slim_bool
THTTPDRequestHeader_ParseHeader(THTTPDRequestHeader *self, slim_char *in_cont_str, slim_int in_off, slim_int in_len)
{
	slim_int found_eol;
	slim_bool res;

	while(self->fBOL < in_len+in_off){
		found_eol = slim_find_crlf(in_cont_str+self->fBOL, in_len);
		if(found_eol == 2){/* CRLF only*/
			SLIM_ASSERT(self->fBOL + 2 == in_len + in_off);
			return slim_true;
		}
		if(found_eol > 1){
			res = THTTPDRequestHeader_ParseOneHeader(self, in_cont_str, self->fBOL, found_eol);
			if(!res)
				return slim_false;
			self->fBOL += found_eol;
		}else {
			SLIM_ASSERT(slim_false);
			return slim_false;
		}
	}
	return slim_true;

}



static slim_int
THTTPDRequestHeader_Receiving(THTTPDRequestHeader *self, slim_char *in_cont_str, slim_int in_len)
{
	slim_int found_pos;
	slim_char *s;
	slim_bool res;

	s = in_cont_str + self->fWhole.off;
	found_pos = HTTPDHeaderUtil_FindEndOfHeaders(s, in_len);
	if(found_pos < 0)
		return SLIM_E_WOULDBLOCK;

	res = THTTPDRequestHeader_ParseHeader(self, in_cont_str, self->fWhole.off, found_pos);

	if(!res)
		return SLIM_E_GENERIC;

	self->fWhole.len = found_pos;
	return SLIM_E_OK;
}


/* response related */

/* creator */
static slim_int THTTPDResponseCreator_CreateResponse(THTTPDResponseCreator *self, THTTPDRequest *in_request);
#define THTTPDResponseCreator_Length(self) ((self)->fLen)

#define THTTPD_RESPONSE_CREATOR_HINT_LEN 20

static slim_bool
THTTPDResponseCreator_Initialize(THTTPDResponseCreator *self)
{
	self->fTerminalId = slim_nil;
	self->fResponse = String_NewSS(slim_nil, THTTPD_RESPONSE_CREATOR_HINT_LEN);
	return (self->fResponse != slim_nil);
}

static slim_bool
TString_AddLineSS(TString self, TStringFormatCookie *in_cookie, slim_char *in_s, slim_int in_len)
{
	if(!TString_FormatSS(self, in_cookie, in_s, in_len))
		return slim_false;
	if(!TString_FormatCS(self, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
		return slim_false;
	return slim_true;
}

static slim_bool
TString_AddResponseEnd(TString self, TStringFormatCookie *in_cookie)
{
	return TString_FormatCS(self, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF);
}


static slim_int
TString_CreateGETResponse(TString self, TStringFormatCookie *in_cookie, THTTPDRequest *in_request)
{
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("HTTP/1.1 204 No Content"), sizeof("HTTP/1.1 204 No Content")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("X-Wap-Push-Status: 400 Accepted"), sizeof("X-Wap-Push-Status: 400 Accepted")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddResponseEnd(self, in_cookie))
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static slim_int
TString_CreateHEADResponse(TString self, TStringFormatCookie *in_cookie, THTTPDRequest *in_request)
{
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("HTTP/1.1 204 No Content"), sizeof("HTTP/1.1 204 No Content")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("X-Wap-Push-Status: 400 Accepted"), sizeof("X-Wap-Push-Status: 400 Accepted")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddResponseEnd(self, in_cookie))
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static slim_int
TString_CreatePOSTResponse(TString self, TStringFormatCookie *in_cookie, THTTPDRequest *in_request)
{
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("HTTP/1.1 204 No Content"), sizeof("HTTP/1.1 204 No Content")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("X-Wap-Push-Status: 400 Accepted"), sizeof("X-Wap-Push-Status: 400 Accepted")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddResponseEnd(self, in_cookie))
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static slim_int
TString_CreateOPTIONSResponse(TString self, TStringFormatCookie *in_cookie, THTTPDRequest *in_request, TFixedString in_app_id)
{
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("HTTP/1.1 204 No Content"), sizeof("HTTP/1.1 204 No Content")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("X-Wap-Push-Status: 500"), sizeof("X-Wap-Push-Status: 500")-1))
		return SLIM_E_NOMEM;
	if(in_app_id){
		if(!TString_FormatSS(self, in_cookie, SLIM_T("X-Wap-Terminal-Id: "), sizeof("X-Wap-Terminal-Id: ")-1))
			return SLIM_E_NOMEM;
		if(!TString_FormatSS(self, in_cookie, TFixedString_Lock(in_app_id), TFixedString_Length(in_app_id))){
			TFixedString_Unlock(in_app_id);
			return SLIM_E_NOMEM;
		}
		TFixedString_Unlock(in_app_id);
		if(!TString_FormatCS(self, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
			return SLIM_E_NOMEM;
	}
	if(!TString_AddResponseEnd(self, in_cookie))
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

static slim_int
TString_CreateErrorGeneral(TString self, TStringFormatCookie *in_cookie)
{
	if(!TString_AddLineSS(self, in_cookie, SLIM_T("HTTP/1.1 400 Bad Request"), sizeof("HTTP/1.1 400 Bad Request")-1))
		return SLIM_E_NOMEM;
	if(!TString_AddResponseEnd(self, in_cookie))
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}


static slim_int
THTTPDResponseCreator_CreateResponse(THTTPDResponseCreator *self, THTTPDRequest *in_request)
{
	TStringFormatCookie cookie;
	slim_int res, len;
	TString_StartFormat(self->fResponse, &cookie);
	switch(THTTPDRequest_Type(in_request)){
	case SLIM_TKID_HPDRQST_GET:
		res = TString_CreateGETResponse(self->fResponse, &cookie, in_request);
		break;
	case SLIM_TKID_HPDRQST_HEAD:
		res = TString_CreateHEADResponse(self->fResponse, &cookie, in_request);
		break;
	case SLIM_TKID_HPDRQST_POST:
		res = TString_CreatePOSTResponse(self->fResponse, &cookie, in_request);
		break;
	case SLIM_TKID_HPDRQST_OPTIONS:
		res = TString_CreateOPTIONSResponse(self->fResponse, &cookie, in_request, self->fTerminalId);
		break;
	default:
		res = TString_CreateErrorGeneral(self->fResponse, &cookie);
		break;
	}
	len = TString_EndFormat(self->fResponse, &cookie);

	if(res != SLIM_E_OK)
		return res;

        self->fLen = len;
	return SLIM_E_OK;
}

static slim_char*
THTTPDResponseCreator_LockResponse(THTTPDResponseCreator *self)
{
	return TString_Lock(self->fResponse);
}

static void
THTTPDResponseCreator_UnlockResponse(THTTPDResponseCreator *self)
{
	TString_Unlock(self->fResponse);
}


static void
THTTPDResponseCreator_Finalize(THTTPDResponseCreator *self)
{
	TString_Delete(self->fResponse);
}

static slim_bool
THTTPDResponseCreator_Reset(THTTPDResponseCreator *self)
{
	
	TString_Delete(self->fResponse);
	self->fResponse = String_NewSS(slim_nil, THTTPD_RESPONSE_CREATOR_HINT_LEN);
	return (self->fResponse != slim_nil);
}


/* end of response creator */

void
THTTPDResponse_SetRequest(THTTPDResponse *self,THTTPDRequest *in_request)
{
	self->fRequest = in_request;
}


THTTPDResponse *
HTTPDResponse_New(void)
{
	THTTPDResponse *self;
	slim_bool res;
	self = slim_memory_alloc(sizeof(THTTPDResponse));
	if(!self)
		return slim_nil;
	res = THTTPDResponse_Initialize(self);
	if(!res){
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}
void
THTTPDResponse_Delete(THTTPDResponse *self)
{
	THTTPDResponse_Finalize(self);
	slim_memory_free(self);
}

slim_bool
THTTPDResponse_Initialize(THTTPDResponse *self)
{
	if(!THTTPDResponseCreator_Initialize(&self->fCreator))
		return slim_false;
	return slim_true;
}

void
THTTPDResponse_Finalize(THTTPDResponse *self)
{
	THTTPDResponseCreator_Finalize(&self->fCreator);
}

slim_bool
THTTPDResponse_Reset(THTTPDResponse *self)
{
	return THTTPDResponseCreator_Reset(&self->fCreator);
}


void
THTTPDResponse_SetTerminalIdFS(THTTPDResponse *self, TFixedString in_fs)
{
	self->fCreator.fTerminalId = in_fs;
}


slim_int
THTTPDResponse_CreateResponse(THTTPDResponse *self)
{
	return THTTPDResponseCreator_CreateResponse(&self->fCreator, self->fRequest);
}

slim_int
THTTPDResponse_Length(THTTPDResponse *self)
{
	return THTTPDResponseCreator_Length(&self->fCreator);
}

slim_char*
THTTPDResponse_Lock(THTTPDResponse *self)
{
	return THTTPDResponseCreator_LockResponse(&self->fCreator);
}
void
THTTPDResponse_Unlock(THTTPDResponse *self)
{
	THTTPDResponseCreator_UnlockResponse(&self->fCreator);
}
#endif

/* entity related */
slim_bool
THTTPDEntityHandler_Initialize(THTTPDEntityHandler *self, TPushHandler *in_handler)
{
	slim_int i;
	self->fState = SLIM_E_HTTPDENTITY_DORMANT; 
	self->fPush = in_handler;
	self->fCurEntity = slim_nil;
	self->fCurEntityParam = slim_nil;
	self->fData = slim_nil;

	if(!MIMEData_Initialize(&self->fDataClass))
		return slim_false;
	self->fParser = NormalMIMEParser_New(&self->fDataClass, SLIM_MIMEParser_MODE_REFSRC);
	if(!self->fParser){
		MIMEData_Finalize(&self->fDataClass);
		return slim_false;
	}
	VHandleStream_Initialize(&self->fVHandleStreamClass); /* Ugh! */

	self->fQueuePos = 0;
	for(i = 0; i < SLIM_ENTITY_LIST_SIZE; i++){
		self->fEntities[i] = slim_nil;
		self->fEntityParams[i] = slim_nil;
	}
	return slim_true;
}

void
THTTPDEntityHandler_Finalize(THTTPDEntityHandler *self)
{
	slim_int i;

	VHandleStream_Finalize(&self->fVHandleStreamClass);
	if(self->fParser)
		TMIMEParser_Delete(self->fParser);
	MIMEData_Finalize(&self->fDataClass);
	if(self->fCurEntity)
		slim_handle_free(self->fCurEntity);
	self->fCurEntity = slim_nil;
	if(self->fCurEntityParam)
		TFixedString_Delete(self->fCurEntityParam);
	self->fCurEntityParam = slim_nil;
	if(self->fData)
		TMIMEData_Delete(self->fData);
	self->fData = slim_nil;
	for(i=0; i < self->fQueuePos; i++){
		slim_handle_free(self->fEntities[i]);
		self->fEntities[i] = slim_nil;
		if(self->fEntityParams[i] != slim_nil){
			TFixedString_Delete(self->fEntityParams[i]);
		}
		self->fEntityParams[i] = slim_nil;
	}
	self->fState = SLIM_E_HTTPDENTITY_DORMANT; 
}

void
THTTPDEntityHandler_Abort(THTTPDEntityHandler *self)
{
	/* Ugh! */
	TPushHandler *handler = self->fPush;
	THTTPDEntityHandler_Finalize(self);
	THTTPDEntityHandler_Initialize(self, handler);
}

/* you must free out_handle and out_param */
static slim_bool
THTTPDEntityHandler_DequeueEntity(THTTPDEntityHandler *self, slim_handle *out_handle, slim_int *out_len, TFixedString *out_param)
{
	if(self->fQueuePos == 0)
		return slim_false;
	self->fQueuePos--;
	*out_handle = self->fEntities[0];
	*out_len = self->fEntityLens[0];
	*out_param = self->fEntityParams[0];
	if(self->fQueuePos > 0){
		slim_memcpy(&self->fEntities[0], &self->fEntities[1], sizeof(slim_handle) * self->fQueuePos);
		slim_memcpy(&self->fEntityLens[0], &self->fEntityLens[1], sizeof(slim_int) * self->fQueuePos);
		slim_memcpy(&self->fEntityParams[0], &self->fEntityParams[1], sizeof(TFixedString) * self->fQueuePos);
	}
	return slim_true;
}

slim_int
THTTPDEntityHandler_PostEntity(THTTPDEntityHandler *self, slim_byte *in_byte, slim_int in_len, TFixedString in_param)
{
	slim_byte *s; 
	if(self->fQueuePos == SLIM_ENTITY_LIST_SIZE)
		return SLIM_E_WOULDBLOCK;

	if(in_param != slim_nil){
		self->fEntityParams[self->fQueuePos] = FixedString_NewFS(in_param);
		if(self->fEntityParams[self->fQueuePos] == slim_nil)
			return SLIM_E_NOMEM;
	}else{
		self->fEntityParams[self->fQueuePos] = slim_nil;
	}
	self->fEntities[self->fQueuePos] = slim_handle_alloc(in_len);
	if(!self->fEntities[self->fQueuePos]){
		if(self->fEntityParams[self->fQueuePos])
			TFixedString_Delete(self->fEntityParams[self->fQueuePos]);
		return SLIM_E_NOMEM;
	}
	s = slim_handle_lock(self->fEntities[self->fQueuePos]);
	slim_memcpy(s, in_byte, in_len);
	slim_handle_unlock(self->fEntities[self->fQueuePos]);
	self->fEntityLens[self->fQueuePos] = in_len;
	self->fQueuePos++;
	if(self->fState == SLIM_E_HTTPDENTITY_DORMANT)
		self->fState = SLIM_E_HTTPDENTITY_START;

	return SLIM_E_OK;
}

#define SLIM_E_HTTPDENTITY_SKIP (-100)
#define SLIM_E_HTTPDENTITY_DONE (-101)

static slim_int
THTTPDEntityHandler_ParseStart(THTTPDEntityHandler *self)
{
	slim_byte *s;
	if(self->fCurEntity == slim_nil){
		if(!THTTPDEntityHandler_DequeueEntity(self, &self->fCurEntity, &self->fCurEntityLen, &self->fCurEntityParam))
			return SLIM_E_HTTPDENTITY_DONE;
	}
	SLIM_ASSERT(self->fCurEntity != slim_nil);

	s = slim_handle_locate(self->fCurEntity);
	self->fCurEntityOff = slim_find_crlf(s, self->fCurEntityLen);
	if(self->fCurEntityOff < 0){
		slim_handle_unlocate(self->fCurEntity);
		return SLIM_E_GENERIC;
	}
	slim_handle_unlocate(self->fCurEntity);
	return SLIM_E_OK;
}


static slim_int
THTTPDEntityHandler_ParseProgress(THTTPDEntityHandler *self)
{
	slim_byte *s;
	slim_int res;

	SLIM_ASSERT(self->fCurEntity != slim_nil);

	s = slim_handle_lock(self->fCurEntity);
	TNormalMIMEParser_Expand(self->fParser, s+self->fCurEntityOff, self->fCurEntityLen-self->fCurEntityOff, slim_true);
	res = TMIMEParser_Progress(self->fParser);
	slim_handle_unlock(self->fCurEntity);
	return res;
}

static slim_int
THTTPDEntityHandler_ParseDone(THTTPDEntityHandler *self)
{
	slim_bool ans;

	self->fData = TMIMEParser_GetResult(self->fParser);
	if(!self->fData)
		return SLIM_E_GENERIC;
	if(!TMIMEIterator_Initialize(&self->fIterator, self->fData)){
		TMIMEData_Delete(self->fData);
		self->fData = slim_nil;
		return SLIM_E_GENERIC;
	}
	ans = TMIMEIterator_VisitFirstChild(&self->fIterator);
	SLIM_ASSERT(ans);
	return SLIM_E_OK;
}

static slim_bool
TMIMEIterator_VisitBrotherOrParentNext(TMIMEIterator *self)
{
	if(TMIMEIterator_VisitNext(self)){
		return slim_true;
	}else if(TMIMEIterator_VisitParent(self)
		 && TMIMEIterator_VisitNext(self)){
		return slim_true;
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_USE_PUSH_CUSTOM
/* Ugh! */
slim_int Any_GetMIMEOpaque(TMIMETree *in_tree, slim_pix in_root, TMIMEOpaque *out_opaque);

slim_int
TMIMEIterator_GetMIMEParts(TMIMEIterator *self, TMIMEParts *out_parts)
{
	TMIMETree *tree;
	slim_pix root;

	tree = TMIMEIterator_MIMETree(self);
	root = TMIMEIterator_CurrentPart(self);
	return Any_GetMIMEOpaque(tree, root, out_parts);
}

static void
TTHTTPDEntityHandler_SetPart(THTTPDEntityHandler *self, TMIMEIterator *in_toiter, TMIMEIterator *in_fromiter)
{
	TMIMEHeaders new_headers, org_headers;
	TMIMEParams new_params, org_params;
	TMIMEParts /* root_part ,*/ new_parts;
	slim_int i,j,n,m;
	slim_char *name,*value;
	slim_int name_len, value_len;
	slim_int charset;
	slim_char *body;
	slim_int body_len, codec;
	slim_pix root /* ,dummy */;
	slim_int p, h;

	root = TMIMEIterator_CurrentPart(in_fromiter);
	SLIM_ASSERT(root != slim_pix_nil);
	TMIMEIterator_GetMIMEParts(in_toiter, &new_parts);
	p = 0;
	while(1) {
		/* dummy = TMIMEIterator_CurrentPart(in_fromiter); */
		TMIMEParts_GetMIMEHeaders(&new_parts, p, &new_headers);
		TMIMEIterator_GetMIMEHeaders(in_fromiter, &org_headers);
		h = 0;
		n = TMIMEHeaders_Length(&org_headers);
		for(i = 0; i < n; i++){
			name  = TMIMEHeaders_LockName(&org_headers, i, &name_len);
			value = TMIMEHeaders_LockValue(&org_headers, i, &value_len, &charset);
			TMIMEHeaders_AddHeaderSS(&new_headers,name, name_len, value, value_len, charset);
			TMIMEHeaders_UnlockName(&org_headers, i);
			TMIMEHeaders_UnlockValue(&org_headers, i);
			
			TMIMEHeaders_GetMIMEParams(&new_headers, h, &new_params);
			TMIMEHeaders_GetMIMEParams(&org_headers, i, &org_params);
			m = TMIMEParams_Length(&org_params);
			for(j = 0; j < m; j++){
				name  = TMIMEParams_LockName(&org_params, j, &name_len);
				value = TMIMEParams_LockValue(&org_params, j, &value_len, &charset);
				TMIMEParams_AddParamSS(&new_params, name, name_len, value, value_len, charset);
				TMIMEParams_UnlockName(&org_params, j);
				TMIMEParams_UnlockValue(&org_params, j);
			}
			h ++;
		}
		body = TMIMEIterator_LockBody(in_fromiter, &body_len, &charset, &codec);
		if(body == slim_nil){
			body = SLIM_T("dummy");
			body_len = 5;
		}
		TMIMEParts_NewBodySS(&new_parts, p, body, body_len, codec, slim_true);
		TMIMEIterator_UnlockBody(in_fromiter);

		if(TMIMEIterator_VisitFirstChild(in_fromiter)){
			TMIMEParts_GetMIMEParts(&new_parts, p, &new_parts);
			p = TMIMEParts_AddPart(&new_parts);
			TMIMEIterator_VisitFirstChild(in_toiter);
			continue;
		}
		if(TMIMEIterator_CurrentPart(in_fromiter) == root){
			break;
		}
		if(TMIMEIterator_VisitNext(in_fromiter)){
			p = TMIMEParts_AddPart(&new_parts);
			TMIMEIterator_VisitNext(in_toiter);
			continue;
		}
		while(TMIMEIterator_VisitParent(in_fromiter)){
			if(TMIMEIterator_CurrentPart(in_fromiter) == root){
				break; /**/
			}
			TMIMEIterator_VisitParent(in_toiter);
			if(TMIMEIterator_VisitNext(in_fromiter)){
				TMIMEIterator_GetMIMEParts(in_toiter, &new_parts);
				p = TMIMEParts_AddPart(&new_parts);
				TMIMEIterator_VisitNext(in_toiter);
				break;
			}
		}
		break;
	}
}

static slim_vhandle
THTTPDEntityHandler_MakeCustomContent(THTTPDEntityHandler *self, slim_int *out_len)
{
	TMIMEGenerator generator;
    TMIMEData data = slim_nil;
	TMIMEIterator to_iter;
	THStream stream;
	slim_int ret;
	slim_vhandle vh;

	data = MIMEData_New(&self->fDataClass);
	TMIMEData_AddRoot(data);

	if(!TMIMEIterator_Initialize(&to_iter, data)){
		return slim_nil;
	}
	/* Ugh! */
	TMIMEIterator_SetCurrentPart(&to_iter, TMIMEIterator_Root(&to_iter));
	TTHTTPDEntityHandler_SetPart(self, &to_iter, &self->fIterator);

	generator = NormalMIMEGenerator_New();
	stream = HVHandleStream_New(&self->fVHandleStreamClass);
	vh = slim_vhandle_alloc(1024); /* Initial size */
	THVHandleStream_SetVHandle(stream, vh, 0, 0, slim_false);
	
	TMIMEGenerator_SetMIMEData(generator, data);
	TMIMEGenerator_SetStream(generator, stream);
	while ((ret = TMIMEGenerator_Progress(generator)) == SLIM_E_WOULDBLOCK) {
		/* nop */;
	}
	TMIMEGenerator_Delete(generator);
	TMIMEData_Delete(data);
	if(out_len)
		*out_len = THStream_Length(stream);
	THStream_Delete(stream);

	return vh;
}
#endif

static slim_int
THTTPDEntityHandler_PostContentToPushHandler(THTTPDEntityHandler *self, slim_int in_id)
{
	slim_byte *data;
	slim_int body_len, charset, codec, res;
#ifdef SLIM_CONFIG_USE_PUSH_CUSTOM
	slim_vhandle vh;
	slim_int len;

	if(in_id == SLIM_E_WAP_CONTENT_TYPE_CUSTOM){
		vh = THTTPDEntityHandler_MakeCustomContent(self, &len);
		data = slim_vhandle_lock(vh);
		res = TPushHandler_PostContent(self->fPush, data, len, SLIM_CHARSET_US_ASCII, in_id, self->fCurEntityParam);
		slim_vhandle_unlock(vh);
		slim_vhandle_free(vh);
	}else {
		data = TMIMEIterator_LockBody(&self->fIterator, &body_len, &charset, &codec);
		res = TPushHandler_PostContent(self->fPush, data, body_len, charset, in_id, self->fCurEntityParam);
		TMIMEIterator_UnlockBody(&self->fIterator);
	}
#else
	data = TMIMEIterator_LockBody(&self->fIterator, &body_len, &charset, &codec);
	res = TPushHandler_PostContent(self->fPush, data, body_len, charset, in_id, self->fCurEntityParam);
	TMIMEIterator_UnlockBody(&self->fIterator);
#endif
	return res;
}

static slim_int
THTTPDEntityHandler_PostProgress(THTTPDEntityHandler *self)
{
	slim_int i, len, res, id, charset;
	slim_char *value;
	TMIMEHeaders headers;

	id = SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
	res = TMIMEIterator_GetMIMEHeaders(&self->fIterator, &headers);
	if(res >= 0){
		i = TMIMEHeaders_FindHeaderName(&headers, SLIM_T("Content-Type"), sizeof("Content-Type")-1);
		if(i >= 0){
			value = TMIMEHeaders_LockValue(&headers, i, &len, &charset);
#if 1
			if(slim_ss_streq_ss(value, SLIM_MIN(15, len), SLIM_T("multipart/mixed"), 15)){
				TMIMEHeaders_UnlockValue(&headers, i);
				if(TMIMEIterator_VisitFirstChild(&self->fIterator)){
					return SLIM_E_WOULDBLOCK;
				}
				SLIM_DP(("multipart and no child"));
				if(TMIMEIterator_VisitBrotherOrParentNext(&self->fIterator))
					return SLIM_E_WOULDBLOCK;
				return SLIM_E_OK;
			}
#endif
			id = WAPContentTypeToID(value, len);
			TMIMEHeaders_UnlockValue(&headers, i);
			if(id < 0){
				SLIM_DP(("just skip"));
				goto visit_next;
			}
		}
	}
	if(id > 0){
		res = THTTPDEntityHandler_PostContentToPushHandler(self,id);
		if(res != SLIM_E_OK)
			return res;
	}

 visit_next:
#if 0
	if(TMIMEIterator_VisitNext(&self->fIterator))
		return SLIM_E_WOULDBLOCK;
#else
	if(TMIMEIterator_VisitBrotherOrParentNext(&self->fIterator))
		return SLIM_E_WOULDBLOCK;
#endif

	return SLIM_E_OK;
}

static slim_int
THTTPDEntityHandler_PostDone(THTTPDEntityHandler *self)
{
	SLIM_ASSERT(self->fData != slim_nil && self->fParser != slim_nil);
	TMIMEIterator_Finalize(&self->fIterator);
	TMIMEParser_Delete(self->fParser);
	if(self->fData)
		TMIMEData_Delete(self->fData);
	if(self->fCurEntity)
		slim_handle_free(self->fCurEntity);
	self->fCurEntity = slim_nil;
	self->fCurEntityLen = 0;
	if(self->fCurEntityParam)
		TFixedString_Delete(self->fCurEntityParam);
	self->fCurEntityParam = slim_nil;
	self->fData = slim_nil;
	self->fParser = NormalMIMEParser_New(&self->fDataClass, SLIM_MIMEParser_MODE_REFSRC);
	if(!self->fParser)
		return SLIM_E_NOMEM;

	return SLIM_E_OK;
}

slim_int
THTTPDEntityHandler_Progress(THTTPDEntityHandler *self)
{
	slim_int res;
	switch(self->fState){
	case SLIM_E_HTTPDENTITY_DORMANT:
		return SLIM_INT_MAX;
		break;
	case SLIM_E_HTTPDENTITY_START:
		res = THTTPDEntityHandler_ParseStart(self);
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPDENTITY_PARSING;
			return 0;
		}
		if(res == SLIM_E_GENERIC){
			self->fState = SLIM_E_HTTPDENTITY_ERROR;
			return SLIM_INT_MAX;
		}
		if(res == SLIM_E_HTTPDENTITY_DONE){
			self->fState = SLIM_E_HTTPDENTITY_DORMANT;
			return SLIM_INT_MAX;
		}
		SLIM_ASSERT(slim_false);
		return SLIM_INT_MAX;
		break;
	case SLIM_E_HTTPDENTITY_PARSING:
		res = THTTPDEntityHandler_ParseProgress(self);
		if(res == SLIM_E_OK && self->fCurEntity){
			self->fState = SLIM_E_HTTPDENTITY_PARSED;
			return 0;
		}
		if(res == SLIM_E_OK || res == SLIM_E_IOSLEEP || res == SLIM_E_NOMEM)
			return SLIM_INT_MAX;
		if(res == SLIM_E_WOULDBLOCK)
			return 0;
		if(res == SLIM_E_GENERIC){
			self->fState = SLIM_E_HTTPDENTITY_ERROR;
			return 0;
		}

		SLIM_ASSERT(slim_false);
		return SLIM_INT_MAX;
		break;
	case SLIM_E_HTTPDENTITY_PARSED:
		res = THTTPDEntityHandler_ParseDone(self);
		if(res != SLIM_E_OK)
			return SLIM_INT_MAX;
		self->fState = SLIM_E_HTTPDENTITY_POSTING;
		return 0;
		break;
	case SLIM_E_HTTPDENTITY_POSTING:
		res = THTTPDEntityHandler_PostProgress(self);
		if(res == SLIM_E_HTTPDENTITY_SKIP){
			self->fState = SLIM_E_HTTPDENTITY_POSTED;
			return 0;
		}
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPDENTITY_POSTED;
			return 0;
		}
		if(res == SLIM_E_WOULDBLOCK)
			return 0;
		if(res == SLIM_E_IOSLEEP)
			return SLIM_INT_MAX;
		SLIM_ASSERT(res == SLIM_E_NOMEM || res == SLIM_E_GENERIC);
		self->fState = SLIM_E_HTTPDENTITY_ERROR;
		return SLIM_INT_MAX;
		break;
	case SLIM_E_HTTPDENTITY_POSTED:
		res = THTTPDEntityHandler_PostDone(self);
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPDENTITY_START;
			return 0;
		}
		SLIM_ASSERT(res == SLIM_E_NOMEM);
		self->fState = SLIM_E_HTTPDENTITY_ERROR;
		return SLIM_INT_MAX;
		break;
	case SLIM_E_HTTPDENTITY_ERROR:
		SLIM_DP(("HTTPDEntityHandler: Bad Entity!"));
		THTTPDEntityHandler_Abort(self);
		/* ugh! you must tidy and run again or you should ask to parent's progress */
		return SLIM_INT_MAX;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
		break;
	}
}

#endif
