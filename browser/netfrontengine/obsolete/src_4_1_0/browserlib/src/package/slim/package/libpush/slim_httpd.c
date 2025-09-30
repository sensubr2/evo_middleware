/*
	slim_httpd.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>

#ifndef SLIM_CONFIG_DISABLE_HTTPD
/* timer events */

/* almost the same as THTTPStreamTimer */

/* the same as SLIM_HTTPSTREAM_TMEV* */
enum {
	SLIM_HTTPD_STREAM_TMEV_NONE = -1,
	SLIM_HTTPD_STREAM_TMEV_READ,
	SLIM_HTTPD_STREAM_TMEV_WRITE,
	SLIM_HTTPD_STREAM_TMEVS
};
static void
THTTPDStreamTimer_Tidy(THTTPDStreamTimer *self)
{
	self->fEventType = SLIM_HTTPD_STREAM_TMEV_NONE;
	self->fBaseTick = 0xdeadbeaf;
}

#define THTTPDStreamTimer_ValidEvent(event)  ((event) >= SLIM_HTTPD_STREAM_TMEV_NONE && (event) < SLIM_HTTPD_STREAM_TMEVS)

static void
THTTPDStreamTimer_Set(THTTPDStreamTimer *self, slim_int in_event)
{
	SLIM_ASSERT(THTTPDStreamTimer_ValidEvent(in_event));
	if(!THTTPDStreamTimer_ValidEvent(in_event))
		return ;
	self->fEventType = in_event;
	self->fBaseTick = slimGetTickCountPeer();
}

#if 0
static void
THTTPDSTreamTimer_Kill(THTTPDStreamTimer *self)
{
	THTTPDStreamTimer_Tidy(self);
}
#endif

#define THTTPDStreamTimer_HasStarted(self, event)	((self)->fEventType == (event))

static slim_int
THTTPDStreamTimer_Check(THTTPDStreamTimer *self, slim_int *out_event)
{
	slim_int interval;
	SLIM_ASSERT(out_event);
	SLIM_ASSERT(THTTPDStreamTimer_ValidEvent(self->fEventType));
	*out_event = SLIM_HTTP_STREAM_TMEV_NONE;

	if (self->fEventType < SLIM_HTTPD_STREAM_TMEV_READ || self->fEventType > SLIM_HTTPD_STREAM_TMEV_WRITE)
		return SLIM_INT_MAX; /* return -1; */

	*out_event = self->fEventType;
	interval = slimGetTickCountPeer() - self->fBaseTick;
	if(interval < 0)
		interval = SLIM_INT_MAX;
	return interval;
}

#define THTTPDStream_SetTimer(self, event) THTTPDStreamTimer_Set(&(self)->fTimer, (event))
#define THTTPDStream_TimerHasStarted(self, event) THTTPDStreamTimer_HasStarted(&(self)->fTimer, (event))



/* VHandleString related */

slim_bool
TVHandleString_Reset(TVHandleString *self)
{
	slim_bool res;
	res = slim_vhandle_realloc(self->fHandle, SLIM_MEMORY_BSIZE);
	if(!res)
		return slim_false;
	self->fLen = 0;
	return slim_true;
}

slim_bool
TVHandleString_Initialize(TVHandleString *self)
{
	self->fHandle = slim_vhandle_alloc(SLIM_MEMORY_BSIZE);
	if(!self->fHandle)
		return slim_false;

	self->fLen = 0;
	return slim_true;
}

void
TVHandleString_Finalize(TVHandleString *self)
{
	slim_vhandle_free(self->fHandle);
}

slim_bool
TVHandleString_WriteContentString(TVHandleString *self, slim_char *in_s, slim_int in_len)
{
	slim_int size, need_len;
	slim_char *p;
	
	if(in_len == 0)
		return slim_true;

	need_len = self->fLen + in_len;
	size = slim_vhandle_size(self->fHandle);
	if(size < need_len){
		if(!slim_vhandle_realloc(self->fHandle, SLIM_ROUNDUP_P2(need_len, SLIM_MEMORY_BSIZE)))
			return slim_false;
	}
	p = (slim_char *)slim_vhandle_locate(self->fHandle) + self->fLen;
	slim_memcpy(p, in_s, in_len);
	slim_vhandle_unlocate(self->fHandle);
	self->fLen += in_len;
	return slim_true;
}


static slim_int THTTPDStream_ReadToVHandle(THTTPDStream *self, slim_int in_len);
static void THTTPDStream_ForwardCursor(THTTPDStream *self, slim_int in_delta);

static slim_int slim_strem_err_to_general(slim_int in_err);

static slim_int THTTPDStream_NotifyStateEnd(THTTPDStream *self, slim_int in_type);

static void THTTPD_StopListening(THTTPD *self);


static slim_int
THTTPDRequest_HeaderReceivingWrapper(slim_opaque in_self, slim_char *in_s, slim_int in_len)
{
	THTTPDRequest *self = (THTTPDRequest*)in_self;
	slim_int res;

	res = THTTPDRequest_HeaderReceiving(self, in_s, in_len);
	if(res == SLIM_E_OK){
		return THTTPDRequest_HeaderLen(self);
	}
	return res;
}

static slim_int
THTTPDRequest_EntityReceivingWrapper(slim_opaque in_self, slim_char *in_s, slim_int in_len)
{
	THTTPDRequest *self = (THTTPDRequest*)in_self;
	slim_int res;

	res = THTTPDRequest_EntityReceiving(self, in_s, in_len);
	if(res == SLIM_E_OK){
		return THTTPDRequest_EntityLen(self);
	}
	return res;
}


typedef slim_int (*ReceivingProc)(slim_opaque in_self, slim_char *in_s, slim_int in_len);


static slim_int
THTTPDStream_ReceivingCommon(THTTPDStream *self, ReceivingProc in_proc, slim_opaque in_target, slim_int in_off, slim_int in_next)
{
	slim_int len, result, ret;
	slim_bool is_eof = slim_false;
	slim_char *s;

	ret = THTTPDStream_ReadToVHandle(self, SLIM_HTTPD_STREAM_READ_CHUNK);
	if(ret == SLIM_E_EOF){
		is_eof = slim_true;
		/* go through */
	}else if(ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_IOSLEEP){
		/* go through */
	} else if(ret < 0){
		SLIM_ASSERT(ret != 0);
		return ret;
	}

	SLIM_ASSERT(in_off == self->fCursor);

	s = THTTPDStream_LockVHandleString(self, 0);
	len = THTTPDStream_Length(self) - in_off;
	result = in_proc(in_target, s, len);
	THTTPDStream_UnlockVHandleString(self);
	if(result >= 0){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		THTTPDStream_ForwardCursor(self, result);
		self->fState = in_next;
		return SLIM_E_WOULDBLOCK;
	}
	SLIM_ASSERT(result < 0);
	if(is_eof)
		return SLIM_E_GENERIC;
	if(result != SLIM_E_WOULDBLOCK && result != SLIM_E_IOSLEEP){
		return SLIM_E_GENERIC;
	}

	return ret > 0 ? SLIM_E_WOULDBLOCK : ret;
}

static void
THTTPDStream_ClearBuf(THTTPDStream *self)
{
	self->fBufLen = 0;
}

static slim_int
THTTPDStream_CopyAndConsume(THTTPDStream *self, slim_byte *out_buf, slim_int in_len)
{
	SLIM_ASSERT(in_len > 0 && self->fBufLen >= in_len);
	if(in_len <= 0)
		return 0;

	slim_memcpy(out_buf, self->fBuf, in_len);
	slim_memmove(self->fBuf, self->fBuf + in_len, in_len);
	self->fBufLen -= in_len;

	SLIM_ASSERT(self->fBufLen >= 0);
	return in_len;
}

static slim_bool
THTTPDStream_ConsumeBuf(THTTPDStream *self, slim_int in_len)
{
	SLIM_ASSERT(in_len >= 0 && self->fBufLen >= in_len);

	if(in_len <= 0)
		return slim_false;

	
	slim_memmove(self->fBuf, self->fBuf + in_len, in_len);
	self->fBufLen -= in_len;
	SLIM_ASSERT(self->fBufLen >= 0);
	return slim_true;
}

static slim_int
THTTPDStream_Write(THTTPDStream *self, slim_byte *in_byte, slim_int in_len)
{
	slim_int res;
	slim_int written_len = 0;

	SLIM_ASSERT(in_len >=0 );
	if(in_len == 0)
		return 0;

	/* clear buf */
	self->fBufLen = 0;
	if(in_len > SLIM_HTTPD_STREAM_WRITE_CHUNK)
		in_len = SLIM_HTTPD_STREAM_WRITE_CHUNK;


	slim_memcpy(self->fBuf, in_byte, in_len);
	self->fBufLen =in_len;
	if(!TStream_CanWrite(self->fStream))
		return SLIM_E_GENERIC;

	if(!THTTPDStream_TimerHasStarted(self, SLIM_HTTPD_STREAM_TMEV_WRITE)){
		THTTPDStream_SetTimer(self, SLIM_HTTPD_STREAM_TMEV_WRITE);
	}

	res = TStream_Write(self->fStream, self->fBuf, in_len, slim_false, &written_len); 
	if(res == SLIM_STREAM_E_OK){
		THTTPDStream_SetTimer(self, SLIM_HTTPD_STREAM_TMEV_WRITE);
		SLIM_DP(("written %.*s", written_len, self->fBuf));
		THTTPDStream_ConsumeBuf(self, written_len);
		return written_len;
	}else {
		return slim_strem_err_to_general(res);
	}
}

/*
 may be we should use THTTPStreamPool_Read in future.
  This function is slower than THTTPStreamPool_Read (though simple).
 */
static slim_int
THTTPDStream_Read(THTTPDStream *self, slim_byte *out_buf, slim_int in_len)
{
	slim_int len, res, read_len;
	slim_byte *buf;

	if(in_len <= 0)
		return 0;

	
	if(in_len < self->fBufLen){
		return THTTPDStream_CopyAndConsume(self, out_buf, in_len);
	}

	if(self->fBufLen == SLIM_HTTPD_STREAM_READ_CHUNK){
		SLIM_ASSERT(slim_false);
		return THTTPDStream_CopyAndConsume(self, out_buf, self->fBufLen);
	}


	len = SLIM_HTTPD_STREAM_READ_CHUNK - (self->fBufLen);
	SLIM_ASSERT(len > 0);

	buf = self->fBuf + self->fBufLen;

	res = SLIM_STREAM_E_GENERIC;
	read_len = 0;
	if(TStream_CanRead(self->fStream)){
		res = TStream_Read(self->fStream, buf, len, &read_len);
	}

	if(res != SLIM_STREAM_E_OK){
		if(self->fBufLen > 0){
			return THTTPDStream_CopyAndConsume(self, out_buf, self->fBufLen);
		}else {
			return slim_strem_err_to_general(res);
		}
	}

	SLIM_ASSERT(res == SLIM_STREAM_E_OK);
	if(read_len >= 0){
		self->fBufLen += read_len;
		read_len =  SLIM_MIN(self->fBufLen, in_len);
		return THTTPDStream_CopyAndConsume(self, out_buf, read_len);
	}

	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
}

static slim_int
THTTPDStream_ReadToVHandle(THTTPDStream *self, slim_int in_len)
{
	slim_byte *buf;
	slim_int res;

	SLIM_ASSERT(in_len >= 0);

	if(in_len == 0)
		return 0;
	
	buf = slim_memory_alloc(in_len);
	if(!buf)
		return SLIM_E_NOMEM;
	res = THTTPDStream_Read(self, buf, in_len);

	if(res > 0){
		THTTPDStream_SetTimer(self, SLIM_HTTPD_STREAM_TMEV_READ);
		if(!THTTPDStream_WriteContentString(self, buf, res)){
			slim_memory_free(buf);
			return SLIM_E_NOMEM;
		}
		slim_memory_free(buf);
#if 0
		self->fBufLen = res;
#endif
		return res;
	}
	slim_memory_free(buf);
	return res;
}


slim_bool
THTTPDStream_Initialize(THTTPDStream *self)
{
	self->fStream = slim_nil;
	self->fCursor = self->fBufLen = 0;
	self->fState = SLIM_HTTPD_STREAM_ST_DORMANT;

	self->fRequest = HTTPDRequest_New();
	if(!self->fRequest)
		return slim_false;

	self->fResponse = HTTPDResponse_New();
	if(!self->fResponse){
		THTTPDRequest_Delete(self->fRequest);
		return slim_true;
	}
	
	if(!TVHandleString_Initialize(&self->fHandleString)){
		THTTPDResponse_Delete(self->fResponse);
		THTTPDRequest_Delete(self->fRequest);
		return slim_false;
	}
	self->fProc = slim_nil;

	return slim_true;
}

static void
THTTPDStream_SetNotifyStateProc(THTTPDStream *self, HTTPDStreamNotifyStateProc in_proc, slim_opaque in_userdata)
{
	self->fProc = in_proc;
	self->fUserData = in_userdata;
}

static slim_int
THTTPDStream_NotifyStateEnd(THTTPDStream *self, slim_int in_type)
{
	if(self->fProc)
		return self->fProc(self, in_type, self->fUserData);
	return SLIM_E_OK;
}

void
THTTPDStream_Start(THTTPDStream *self, TStream *in_stream)
{
	self->fStream = in_stream;
	self->fState = SLIM_HTTPD_STREAM_ST_REQ_WAITING;
	THTTPDStreamTimer_Tidy(&self->fTimer);
	THTTPDStream_SetTimer(self, SLIM_HTTPD_STREAM_TMEV_READ);
}

slim_bool
THTTPDStream_End(THTTPDStream *self)
{
	if(self->fStream){
		TStream_Tidy(self->fStream);
		THTTPDStream_NotifyStateEnd(self, SLIM_HTTPD_STREAM_ST_CLOSE);
	}

	self->fStream = slim_nil;
	self->fCursor = self->fBufLen = 0;
	self->fState = SLIM_HTTPD_STREAM_ST_DORMANT;
	if(!THTTPDRequest_Reset(self->fRequest))
		return slim_false;
	if(!THTTPDResponse_Reset(self->fResponse))
		return slim_false;
	if(!TVHandleString_Reset(&self->fHandleString))
		return slim_false;
	return slim_true;
}


void
THTTPDStream_Finalize(THTTPDStream *self)
{
	if(self->fStream){
		TStream_Tidy(self->fStream);
		THTTPDStream_NotifyStateEnd(self, SLIM_HTTPD_STREAM_ST_CLOSE);
	}
	THTTPDRequest_Delete(self->fRequest);
	THTTPDResponse_Delete(self->fResponse);
	TVHandleString_Finalize(&self->fHandleString);

	self->fStream = slim_nil;
	self->fRequest = slim_nil;
	self->fResponse = slim_nil;
	self->fState = SLIM_HTTPD_STREAM_ST_DORMANT;
}


/* ReceiveRequest related */
static slim_int
THTTPDStream_DoRequestWaiting(THTTPDStream *self)
{
	slim_int result;

	result = THTTPDStream_ReadToVHandle(self, SLIM_HTTPD_STREAM_READ_CHUNK);
	if(result > 0) {
		THTTPDStream_NotifyStateEnd(self, self->fState);
		self->fState = SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVING;
		return SLIM_E_WOULDBLOCK;
	} else {
		SLIM_ASSERT(result != 0);
		return result;
	}
}

static slim_int
slim_strem_err_to_general(slim_int in_err)
{
	if(in_err == SLIM_STREAM_E_WOULDBLOCK){
		return SLIM_E_WOULDBLOCK;
	}else if(in_err == SLIM_STREAM_E_GENERIC){
		return SLIM_E_GENERIC;
	}else if(in_err == SLIM_STREAM_E_EOF){
		return SLIM_E_EOF;
	}else if(in_err == SLIM_STREAM_E_IOSLEEP){
		return SLIM_E_IOSLEEP;
	}else {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static void
THTTPDStream_ForwardCursor(THTTPDStream *self, slim_int in_delta)
{
	if(in_delta == 0)
		return;

	if(THTTPDStream_RestLength(self) < in_delta){
		SLIM_ASSERT(slim_false);
		in_delta = THTTPDStream_RestLength(self);
	}
	self->fCursor += in_delta;
	SLIM_ASSERT(self->fCursor <= THTTPDStream_Length(self));
}

static slim_int
THTTPDStream_DoRequestLineReceiving(THTTPDStream *self)
{
	slim_int result, ret, len;
	slim_bool is_eof = slim_false;
	slim_char *s;

	ret = THTTPDStream_ReadToVHandle(self, SLIM_HTTPD_STREAM_READ_CHUNK);
	if(ret == SLIM_E_EOF){
		is_eof = slim_true;
		/* go through */
	}else if(ret == SLIM_E_WOULDBLOCK || ret == SLIM_E_IOSLEEP){
		/* go through */
	}else if(ret < 0){
		SLIM_ASSERT(ret != 0);
		return ret;
	}

	/* ugh! do we need skipwhite? */
	s = THTTPDStream_LockVHandleString(self, 0);

	len = THTTPDStream_Length(self);
	result = THTTPDRequest_RequestLineReceiving(self->fRequest, s, len);

	THTTPDStream_UnlockVHandleString(self);

	if(result == SLIM_E_OK){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		self->fState = SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVED;
		return SLIM_E_WOULDBLOCK;
	}
	SLIM_ASSERT(result == SLIM_E_WOULDBLOCK);
	if(is_eof)
		return SLIM_E_GENERIC;

	return ret;
}

static slim_int
THTTPDStream_DoRequestLineReceived(THTTPDStream *self)
{
	slim_int res;
	slim_char *s;

	s = THTTPDStream_LockVHandleString(self, 0);

	res = THTTPDRequest_RequestLineReceived(self->fRequest, s);
	SLIM_ASSERT(res == SLIM_E_OK);

	THTTPDStream_UnlockVHandleString(self);


	THTTPDStream_ForwardCursor(self, THTTPDRequest_LineOff(self->fRequest)+THTTPDRequest_LineLen(self->fRequest));
	THTTPDRequest_StartHeader(self->fRequest, self->fCursor);

	THTTPDStream_NotifyStateEnd(self, self->fState);
	self->fState = SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVING;
	return SLIM_E_WOULDBLOCK;
}


/* ugh! all the same! */
static slim_int
THTTPDStream_DoRequestHeaderReceiving(THTTPDStream *self)
{
	return THTTPDStream_ReceivingCommon(self, THTTPDRequest_HeaderReceivingWrapper, (slim_opaque)self->fRequest, 
				      THTTPDRequest_HeaderOff(self->fRequest), SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVED);
}

static slim_bool
THTTPDRequest_HasEntity(THTTPDRequest *self)
{
	if (!self->fRequestLine) return slim_false;
	if (!self->fRequestLine->fInfo) return slim_false;
	return self->fRequestLine->fInfo->fHaveEntity;
}

static slim_int
THTTPDStream_DoRequestHeaderReceived(THTTPDStream *self)
{
	slim_int res;
	res = THTTPDRequest_HeaderReceived(self->fRequest);
	if(res == SLIM_E_OK){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		if(THTTPDRequest_HasEntity(self->fRequest)){
			THTTPDRequest_StartEntity(self->fRequest, self->fCursor);
			self->fState = SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVING;
			return SLIM_E_WOULDBLOCK;
		}else {
			THTTPDResponse_SetRequest(self->fResponse, self->fRequest);
			self->fState = SLIM_HTTPD_STREAM_ST_RSP_CREATING;
			return SLIM_E_OK;
		}
	}
	return res;
}

static slim_int
THTTPDStream_DoRequestEntityReceiving(THTTPDStream *self)
{
	return THTTPDStream_ReceivingCommon(self, THTTPDRequest_EntityReceivingWrapper, (slim_opaque)self->fRequest, 
				      THTTPDRequest_EntityOff(self->fRequest), SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVED);
}

static slim_int
THTTPDStream_DoRequestEntityReceived(THTTPDStream *self)
{
	slim_int res;
	res = THTTPDRequest_EntityReceived(self->fRequest);
	if(res == SLIM_E_OK){
		res = THTTPDStream_NotifyStateEnd(self, self->fState);
		if(res == SLIM_E_OK){
			THTTPDResponse_SetRequest(self->fResponse, self->fRequest);
			self->fState = SLIM_HTTPD_STREAM_ST_RSP_CREATING;
			return SLIM_E_OK;
		}
		return res;
	}
	return res;
}


/* I use dummy value */
#define THTTPDStream_TimeLimit(self, event_type)  (1000)
#define SLIM_HTTPD_E_REQTIMEDOUT SLIM_E_TIMEDOUT
#define SLIM_HTTPD_E_RSPTIMEDOUT SLIM_E_TIMEDOUT

static slim_int
THTTPDStream_CheckTimer(THTTPDStream *self, slim_int *out_sleep)
{
	slim_int time;
	slim_int timer_event;

	slim_int result = SLIM_E_OK;
	slim_int sleep = SLIM_INT_MAX;

	SLIM_ENTER(iTHTTPStream_CheckTimer);

	time = THTTPDStreamTimer_Check(&self->fTimer, &timer_event);
	if (time >= 0 && THTTPDStream_TimeLimit(self, timer_event)){
		sleep = THTTPDStream_TimeLimit(self, timer_event) - time;
		if (sleep < 0) {
			SLIM_DP(("Time Out !!"));
			sleep = 0;
			switch (timer_event) {
			case SLIM_HTTPD_STREAM_TMEV_READ:
				result = SLIM_HTTPD_E_REQTIMEDOUT; /* = SLIM_E_TIMEDOUT */
				break;
			case SLIM_HTTPD_STREAM_TMEV_WRITE:
				result = SLIM_HTTPD_E_RSPTIMEDOUT; /* = SLIM_E_TIMEDOUT */
				break;
			default:
				SLIM_ASSERT(slim_false);
				result = SLIM_E_GENERIC;
			}
		}
	}

	if (out_sleep)
		*out_sleep = sleep;

	return result;
}


static slim_int
THTTPDStream_ReceiveRequestOne(THTTPDStream *self)
{
	switch(self->fState){
	case SLIM_HTTPD_STREAM_ST_REQ_WAITING:
		return THTTPDStream_DoRequestWaiting(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVING:
		return THTTPDStream_DoRequestLineReceiving(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQLINE_RECEIVED:
		return THTTPDStream_DoRequestLineReceived(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVING:
		return THTTPDStream_DoRequestHeaderReceiving(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQHEADER_RECEIVED:
		return THTTPDStream_DoRequestHeaderReceived(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVING:
		return THTTPDStream_DoRequestEntityReceiving(self);
		break;
	case SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVED:
		return THTTPDStream_DoRequestEntityReceived(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

slim_int
THTTPDStream_ReceiveRequest(THTTPDStream *self, slim_int *out_sleep)
{
	slim_int result, tm_result;

	result = THTTPDStream_ReceiveRequestOne(self);
	if(result == SLIM_E_OK || result == SLIM_E_IOSLEEP){
		*out_sleep = SLIM_INT_MAX;
		return result;
	}
	if(result == SLIM_E_WOULDBLOCK){
		tm_result = THTTPDStream_CheckTimer(self, out_sleep);
		return tm_result == SLIM_E_OK? SLIM_E_WOULDBLOCK : tm_result;
	}
	SLIM_ASSERT(result == SLIM_E_GENERIC);
	if(result == SLIM_E_GENERIC){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		self->fState = SLIM_HTTPD_STREAM_ST_RSP_CREATING;
	}
	return result;
}


static slim_int
THTTPDStream_DoRespCreate(THTTPDStream *self)
{
	slim_int res;

	self->fSent = 0;
	THTTPDStream_ClearBuf(self);
	res = THTTPDResponse_CreateResponse(self->fResponse);

	if(res == SLIM_E_OK){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		self->fState = SLIM_HTTPD_STREAM_ST_RSP_SENDING;
		return SLIM_E_WOULDBLOCK;
	}

	SLIM_ASSERT(res == SLIM_E_NOMEM);
	return res;
}

static slim_int
THTTPDStream_SendingResponse(THTTPDStream *self)
{
	slim_char *s;
	slim_int res, sent, resp_len;

	sent = self->fSent;
	resp_len = THTTPDResponse_Length(self->fResponse);
	s = THTTPDResponse_Lock(self->fResponse);
	res = THTTPDStream_Write(self, s + sent, resp_len - sent);
	THTTPDResponse_Unlock(self->fResponse);
	if(res >= 0){
		self->fSent += res;
		if(self->fSent == resp_len){
			return SLIM_E_OK;
		}
		return SLIM_E_WOULDBLOCK;
	}
	return res;
		
}

static slim_int
THTTPDStream_DoRespSending(THTTPDStream *self)
{
	slim_int res;

	res = THTTPDStream_SendingResponse(self);
	if(res == SLIM_E_OK){
		THTTPDStream_NotifyStateEnd(self, self->fState);
		self->fState = SLIM_HTTPD_STREAM_ST_RSP_SENT;
		return SLIM_E_WOULDBLOCK;
	}
	return res;
}

static slim_int
THTTPDStream_RestartReceiveReq(THTTPDStream *self)
{
	self->fState = SLIM_HTTPD_STREAM_ST_REQ_WAITING;
	THTTPDStream_SetTimer(self, SLIM_HTTPD_STREAM_TMEV_READ);
	self->fCursor = self->fBufLen = 0;
	if (THTTPDRequest_Reset(self->fRequest) &&
	    THTTPDResponse_Reset(self->fResponse) &&
	    TVHandleString_Reset(&self->fHandleString))
		return SLIM_E_WOULDBLOCK;
	else
		return SLIM_E_GENERIC;
}

static slim_int
THTTPDStream_DoRespSent(THTTPDStream *self)
{
	if (THTTPDRequest_Type(self->fResponse->fRequest) != SLIM_TKID_HPDRQST_OPTIONS) {
		if(self->fStream){
			TStream_Tidy(self->fStream);
			THTTPDStream_NotifyStateEnd(self, SLIM_HTTPD_STREAM_ST_CLOSE);
			self->fStream = slim_nil;
		}
	}
	
	THTTPDStream_NotifyStateEnd(self, self->fState);
	if (THTTPDRequest_Type(self->fResponse->fRequest) == SLIM_TKID_HPDRQST_OPTIONS) {
		return THTTPDStream_RestartReceiveReq(self);
	}else {
		self->fState = SLIM_HTTPD_STREAM_ST_DORMANT;
		return SLIM_E_OK;
	}

}


static slim_int
THTTPDStream_SendResponseOne(THTTPDStream *self)
{
	switch(self->fState){
	case SLIM_HTTPD_STREAM_ST_RSP_CREATING:
		return THTTPDStream_DoRespCreate(self);
		break;
	case SLIM_HTTPD_STREAM_ST_RSP_SENDING:
		return THTTPDStream_DoRespSending(self);
		break;
	case SLIM_HTTPD_STREAM_ST_RSP_SENT:
		return THTTPDStream_DoRespSent(self);
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_DP(("%d", self->fState));
		return SLIM_E_GENERIC;
	}
}

slim_int
THTTPDStream_SendResponse(THTTPDStream *self, slim_int *out_sleep)
{
	slim_int result, tm_result;

	result = THTTPDStream_SendResponseOne(self);
	if(result == SLIM_E_OK || result == SLIM_E_IOSLEEP){
		*out_sleep = SLIM_INT_MAX;
		return result;
	}
	if(result == SLIM_E_WOULDBLOCK){
		tm_result = THTTPDStream_CheckTimer(self, out_sleep);
		return tm_result == SLIM_E_OK? SLIM_E_WOULDBLOCK : tm_result;
	}
	SLIM_ASSERT(result == SLIM_E_GENERIC);
	return result;
}


#define THTTPDStream_IsRequestReceiving(self) ((self)->fState >= SLIM_HTTPD_STREAM_ST_REQ_WAITING && (self)->fState <= SLIM_HTTPD_STREAM_ST_REQ_ENTITY_RECEIVED)
#define THTTPDStream_IsResponseSending(self) ((self)->fState >= SLIM_HTTPD_STREAM_ST_RSP_CREATING && (self)->fState <= SLIM_HTTPD_STREAM_ST_RSP_SENT)

slim_int
THTTPDStream_Progress(THTTPDStream *self)
{
	slim_int res;
	slim_int dummy;
	if(self->fState == SLIM_HTTPD_STREAM_ST_DORMANT)
		return SLIM_POLL_DONE;

	if(THTTPDStream_IsRequestReceiving(self)){
		res = THTTPDStream_ReceiveRequest(self, &dummy);
		if(res == SLIM_E_OK || res == SLIM_E_WOULDBLOCK)
			return SLIM_POLL_CONTINUE;
		if(res == SLIM_E_IOSLEEP)
			return SLIM_POLL_SLEEP;
		SLIM_ASSERT(res == SLIM_E_GENERIC);
		return SLIM_POLL_ERROR;
	}else if(THTTPDStream_IsResponseSending(self)) {
		res = THTTPDStream_SendResponse(self, &dummy);
		if(res == SLIM_E_WOULDBLOCK)
			return SLIM_POLL_CONTINUE;
		if(res == SLIM_E_IOSLEEP)
			return SLIM_POLL_SLEEP;
		if(res == SLIM_E_OK)
			return SLIM_POLL_DONE;

		SLIM_ASSERT(res == SLIM_E_GENERIC || res == SLIM_HTTPD_E_RSPTIMEDOUT);
		return SLIM_POLL_ERROR;
	}
	SLIM_ASSERT(slim_false);
	return SLIM_POLL_ERROR;
}


static void
THTTPDStream_SetTerminalIdFS(THTTPDStream *self, TFixedString in_id)
{
	THTTPDResponse_SetTerminalIdFS(self->fResponse, in_id);
}


/* THTTPD related */
slim_bool
THTTPD_Initialize(THTTPD *self)
{
	slim_int i, j;
	slim_bool res = slim_false;

	/* ugh! */
	self->fAddr.fType = SLIM_IP_ADDR_TYPE_V4;
	self->fAddr.fAddr[0] = 127;
	self->fAddr.fAddr[1] = 0;
	self->fAddr.fAddr[2] = 0;
	self->fAddr.fAddr[3] = 1;
	self->fPort = SLIM_HTTPD_DEFAULT_PORT;

	TCPStream_Initialize(&self->fTCPStreamClass);

	for(i = 0; i < SLIM_HTTPD_MAX_STREAMS; i++){
		TTCPStream_Initialize(&self->fStreams[i], &self->fTCPStreamClass);
	}

	for(i=0; i < SLIM_HTTPD_MAX_STREAMS; i++){
		res = THTTPDStream_Initialize(&self->fHTTPDStreams[i]); 
		if(!res)
			break;
	}
	if(!res){
		for(j = 0; j < i; j++){
			THTTPDStream_Finalize(&self->fHTTPDStreams[j]);
		}
		return slim_false;
	}
	self->fState = SLIM_E_HTTPD_DORMANT;
	self->fListenDesc = -1;
	self->fActiveNum = 0;
	self->fNotifyStateProc = slim_nil;
	self->fUserData = (slim_opaque)slim_nil;
	self->fAcceptInterval = 500;

	self->fTODesc = -1;
	self->fTerminalId = slim_nil;

	return slim_true;
}
void
THTTPD_Finalize(THTTPD *self)
{
	slim_int i;

	THTTPD_StopListening(self);
	if(self->fTODesc != -1)
		slimTCPClosePeer(self->fTODesc);
	for(i=0; i < SLIM_HTTPD_MAX_STREAMS; i++){
		THTTPDStream_Finalize(&self->fHTTPDStreams[i]);
	}
	self->fState = SLIM_E_HTTPD_DORMANT;
	if(self->fTerminalId){
		TFixedString_Delete(self->fTerminalId);
	}
}

slim_bool
THTTPD_SetTerminalIdSS(THTTPD *self, slim_char *in_s, slim_int in_len)
{
	TFixedString id = FixedString_NewSS(in_s, in_len);
	slim_int i;
	if(!id)
		return slim_false;
	for(i=0;i < SLIM_HTTPD_MAX_STREAMS; i++){
		THTTPDStream_SetTerminalIdFS(&self->fHTTPDStreams[i], id);
	}
	if(self->fTerminalId){
		TFixedString_Delete(self->fTerminalId);
	}
	self->fTerminalId = id;
	return slim_true;
}

slim_int
THTTPD_StartListening(THTTPD *self)
{
	if(self->fListenDesc != -1)
		return SLIM_E_WOULDBLOCK;
	self->fListenDesc = slimTCPServerOpenPeer(self->fAddr.fType);
	if(-1 == self->fListenDesc)
		return SLIM_E_GENERIC;
	self->fState = SLIM_E_HTTPD_BINDING;
	return SLIM_E_OK;
}

static void
THTTPD_StopListening(THTTPD *self)
{
	if(self->fListenDesc != -1){
		slimTCPClosePeer(self->fListenDesc);
		self->fListenDesc = -1;
	}
	self->fState = SLIM_E_HTTPD_DORMANT;
}

/* ugh! push related! */
slim_bool
THTTPD_StartTOTCP(THTTPD *self, slim_int in_domain, slim_ip_addr *in_addr, slim_int in_port)
{
	slim_int res;

	if(self->fTODesc != -1)
		return slim_false; /* Busy! TOTCP is working now */
	/* THTTPD_StopListening(self); */
	self->fTOAddr = *in_addr;
	self->fTOPort = in_port;
	self->fTODesc = slimTCPOpenPeer(in_domain);
	self->fTODomain = in_domain;
	if(self->fTODesc == -1)
		return slim_false;
	res = slimTCPConnectPeer(self->fTODesc, &self->fTOAddr, self->fTOPort);
	if(res != SLIM_E_WOULDBLOCK && res != SLIM_E_OK)
		return slim_false;
	self->fStartTime = slimGetTickCount();
	return slim_true;
}

static void
THTTPD_StopTOTCP(THTTPD *self)
{
	if(self->fTODesc != -1){
		slimTCPClosePeer(self->fTODesc);
		self->fTODesc = -1;
	}
}

static slim_int
THTTPD_ConnectingTOTCP(THTTPD *self)
{
	slim_int res;
	SLIM_ASSERT(self->fTODesc != -1);
	res = slimTCPIsConnectedPeer(self->fTODesc);
	switch(res){
	case 0:
		if((slimGetTickCount() - self->fStartTime) > SLIM_THTTPD_TOTCP_CONNECT_TIMEOUT){
			return SLIM_E_TIMEDOUT;
		}
		return SLIM_E_WOULDBLOCK;
		break;
	case 1:
		return SLIM_E_OK;
		break;
	case SLIM_E_IOSLEEP:
	default:
		return res;
	}
}


static slim_int
THTTPD_Binding(THTTPD *self)
{
	return slimTCPBindPeer(self->fListenDesc, &self->fAddr, self->fPort);
}


static slim_int
THTTPD_Listening(THTTPD *self)
{
	slim_int res, wait_num;
	wait_num = SLIM_HTTPD_MAX_STREAMS - self->fActiveNum;
	if(wait_num == 0)
		return SLIM_E_IOSLEEP;

	SLIM_ASSERT(wait_num > 0);
	res = slimTCPListenPeer(self->fListenDesc, wait_num);
	if(res == SLIM_E_OK){
		self->fActiveNum++; /* ugh! a little dirty */
		return SLIM_E_OK;
	}
	return res;
}

static slim_int
THTTPD_SetStreamDesc(THTTPD *self, slim_int in_desc)
{
	slim_int i;
	for(i = 0; i < SLIM_HTTPD_MAX_STREAMS; i++){
		if(self->fHTTPDStreams[i].fState == SLIM_HTTPD_STREAM_ST_DORMANT){
			TTCPStream_Initialize(&self->fStreams[i], &self->fTCPStreamClass);
			TTCPStream_SetDesc(&self->fStreams[i], in_desc, slim_true);
			THTTPDStream_SetNotifyStateProc(&self->fHTTPDStreams[i], self->fNotifyStateProc, self->fUserData);
			THTTPDStream_Start(&self->fHTTPDStreams[i], (TStream*)&self->fStreams[i]);
			return SLIM_E_OK;
		}
	}
	return SLIM_E_WOULDBLOCK;
}

static slim_int
THTTPD_Accepting(THTTPD *self)
{
	slim_int desc;
	slim_int res;
	desc = slimTCPAcceptPeer(self->fListenDesc, slim_nil, slim_nil);
	if(desc == SLIM_E_GENERIC){
		return SLIM_E_GENERIC;
	}
	if(desc <= 0)
		return desc;
	res = THTTPD_SetStreamDesc(self, desc);

	if(res == SLIM_E_OK)
		return SLIM_E_OK;

	SLIM_ASSERT(slim_false);
	self->fActiveNum--;
	return SLIM_E_GENERIC;
}

static slim_int
slim_util_slime_to_poll(slim_int in_enum)
{
	switch(in_enum){
	case SLIM_E_WOULDBLOCK:
		return SLIM_POLL_CONTINUE;
	case SLIM_E_IOSLEEP:
		return SLIM_POLL_SLEEP;
	case SLIM_E_GENERIC:
	case SLIM_E_NOMEM:
		return SLIM_POLL_ERROR;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_ERROR;
	}
}

#define THTTPD_AcceptCheckInterval(self) ((self)->fAcceptInterval)

static slim_int
THTTPD_ListeningProgress(THTTPD *self, slim_int *out_sleep)
{
	slim_int res;
	*out_sleep = SLIM_INT_MAX;
	switch(self->fState){
	case SLIM_E_HTTPD_BINDING:
		res = THTTPD_Binding(self);
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPD_LISTENING;
			*out_sleep = 0;
			return SLIM_POLL_CONTINUE;
		}
		return slim_util_slime_to_poll(res);
		break;
	case SLIM_E_HTTPD_LISTENING:
		res = THTTPD_Listening(self);
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPD_ACCEPTING;
			*out_sleep = 0;
			return SLIM_POLL_CONTINUE;
		}else if(res == SLIM_E_WOULDBLOCK){
			*out_sleep = 0;
		}
		return slim_util_slime_to_poll(res);
		break;
	case SLIM_E_HTTPD_ACCEPTING:
		res = THTTPD_Accepting(self);
		if(res == SLIM_E_OK){
			self->fState = SLIM_E_HTTPD_LISTENING;
			*out_sleep = 0;
			return SLIM_POLL_CONTINUE;
		}else if(res == SLIM_E_WOULDBLOCK){
			*out_sleep = THTTPD_AcceptCheckInterval(self);
		}
		return slim_util_slime_to_poll(res);
		break;
	case SLIM_E_HTTPD_ERROR:
		return SLIM_POLL_ERROR;
		break;
	case SLIM_E_HTTPD_DORMANT:
		return SLIM_POLL_DONE;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_POLL_ERROR;
		break;
	}
}

static slim_int
THTTPD_TOTCPProgress(THTTPD *self, slim_int *out_sleep)
{
	slim_int res;
	*out_sleep = SLIM_INT_MAX;
	if(self->fTODesc != -1){
		res = THTTPD_ConnectingTOTCP(self);
		if(res == SLIM_E_OK){
			if(SLIM_E_OK != THTTPD_SetStreamDesc(self, self->fTODesc)){
				THTTPD_StopTOTCP(self);
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			}
			*out_sleep = SLIM_INT_MAX;
			self->fTODesc = -1;
			self->fActiveNum++;
			return SLIM_POLL_DONE;
		}else if(res == SLIM_E_WOULDBLOCK){
			*out_sleep = SLIM_THTTPD_TOTCP_POLL_INTERVAL;
			return SLIM_POLL_CONTINUE;
		}else if(res == SLIM_E_IOSLEEP){
			*out_sleep = SLIM_INT_MAX;
			return SLIM_POLL_SLEEP;
		}else{
			THTTPD_StopTOTCP(self);
			return SLIM_POLL_ERROR;
		}
	}else{
		return SLIM_POLL_DONE;
	}
}

static slim_int
THTTPD_ActiveStreamProgress(THTTPD *self)
{
	slim_int i, res;
	slim_bool has_pollcontinue;

	if(self->fActiveNum == 0)
		return SLIM_POLL_DONE;

	has_pollcontinue = slim_false;
	for(i=0; i < SLIM_HTTPD_MAX_STREAMS; i++){
		if(self->fHTTPDStreams[i].fState != SLIM_HTTPD_STREAM_ST_DORMANT){
			res = THTTPDStream_Progress(&self->fHTTPDStreams[i]);
			if(res == SLIM_POLL_DONE || res == SLIM_POLL_ERROR){
				self->fActiveNum--;
				if(!THTTPDStream_End(&self->fHTTPDStreams[i]))
					return SLIM_POLL_ERROR;
			}
			if(res == SLIM_POLL_CONTINUE)
				has_pollcontinue = slim_true;
		}
	}
	if(has_pollcontinue)
		return SLIM_POLL_CONTINUE;
	if(self->fActiveNum == 0)
		return SLIM_POLL_DONE;

	SLIM_ASSERT(!has_pollcontinue && self->fActiveNum > 0);
	return SLIM_POLL_SLEEP;
}


slim_int
THTTPD_Progress(THTTPD *self, slim_int *out_sleep)
{
	slim_int res, res2, res3;
	slim_int sleep, sleep2;
	res = THTTPD_ListeningProgress(self, &sleep);
	res2 = THTTPD_TOTCPProgress(self, &sleep2);
	*out_sleep = SLIM_MIN(sleep, sleep2);
	res3 = THTTPD_ActiveStreamProgress(self);

	if(res3 == SLIM_POLL_CONTINUE)
		*out_sleep = 0;

	if(res == SLIM_POLL_CONTINUE || res2 == SLIM_POLL_CONTINUE || res3 == SLIM_POLL_CONTINUE){
		return SLIM_POLL_CONTINUE;
	}
	if(res == SLIM_POLL_SLEEP || res2 == SLIM_POLL_SLEEP || res3 == SLIM_POLL_SLEEP){
		return SLIM_POLL_SLEEP;
	}
	if(res == SLIM_POLL_ERROR || res2 == SLIM_POLL_ERROR || res3 == SLIM_POLL_ERROR){
		SLIM_ASSERT(res == SLIM_POLL_ERROR || res2 == SLIM_POLL_ERROR);
		/* ugh! what should we do? */
		return SLIM_POLL_ERROR;
	}

	return SLIM_POLL_DONE;
}


void
THTTPD_SetNotifyStateProc(THTTPD *self, HTTPDStreamNotifyStateProc in_proc, slim_opaque in_userdata)
{
	self->fNotifyStateProc = in_proc;
	self->fUserData = in_userdata;
}

#endif
