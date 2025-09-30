/*
	slim_channel_dvb.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/hbbtv/oipfpeer.h>

#ifdef SLIM_CONFIG_USE_DVB_SCHEME

/* function */

#define DVBChannel_New0(cls) ((TDVBChannel)slim_handle_zeroalloc((cls)->fObjectSize))
#define TDVBChannel_Delete0(self) (slim_handle_free((slim_handle)self))

/* iTDVBChannel method */
slim_bool
iTDVBChannel_Init(iTDVBChannel *iself, TDVBChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	iself->fBase.fClass = (TContentChannelClass *)in_class;
	iself->fBase.fState = SLIM_DVB_STATE_NEEDSTREAM;
	iself->fStream = -1;
	return slim_true;
}

slim_int
iTDVBChannel_PrepareDoOpen(iTDVBChannel *iself, TContentSpec in_spec, TURLString in_url, TString *out_path)
{
	slim_bool ok;
	TString path;
	TStringFormatCookie cookie;
	TDVBChannelClass *classe;

	classe = (TDVBChannelClass *)iself->fBase.fClass;
	if (classe->fOpens >= SLIM_DVB_MAX_OPENS) {
		return SLIM_POLL_CONTINUE;
	}

	path = String_NewSS(slim_nil, 0);
	if (path) {
		slim_char* s;
		slim_int len = TURLString_Length(in_url);
		TString_ContinueFormat(path, &cookie, 0);
		s = TURLString_Lock(in_url);
		ok = TString_FormatUnescapeSS(path, &cookie, s, len);
		TURLString_Unlock(in_url);
		TString_EndFormat(path, &cookie);
		if (!ok) {
			TString_Delete(path);
			TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
			return SLIM_POLL_ERROR;
		}
	}

	*out_path = path;
	return SLIM_POLL_DONE;
}



slim_int
iTDVBChannel_FinishDoOpen(iTDVBChannel *iself, TContentSpec in_spec, slim_int in_stream)
{
	TDVBChannelClass *classe = (TDVBChannelClass *)iself->fBase.fClass;

	iself->fStream = in_stream;
	classe->fOpens++;
	TContentSpec_WriteOpen(in_spec, -1);
	TContentSpec_SetChannelState(in_spec, SLIM_CONTENTSTATE_READINGFILE);
	return SLIM_POLL_DONE;
}

TString
DVBChannel_NewHeader(TMIMEInfoClass *in_mime_class, slim_int in_mimetype)
{
	TString header;
	TStringFormatCookie fmt;
	slim_char *cs;
	slim_bool ret = slim_true;
	
	SLIM_ASSERT(in_mime_class != slim_nil);
	SLIM_ASSERT(in_mimetype >= 0);
	header = String_NewSS(SLIM_T("Content-Type:"), 13);
	if (header == slim_nil) {
		return slim_nil;
	}
	TString_ContinueFormat(header, &fmt, 13);
	cs = MIMEInfo_IDToCS(in_mime_class, in_mimetype);
	ret = ret && TString_FormatCS(header, &fmt, cs);
	ret = ret && TString_FormatSS(header, &fmt, SLIM_T("\r\n\r\n"), 4);
	TString_EndFormat(header, &fmt);
	if (!ret) {
		TString_Delete(header);
		return slim_nil;
	}
	return header;
}

slim_int
iTDVBChannel_DoOpen(iTDVBChannel *iself, TContentSpec in_spec, TURLString in_url)
{
	TDVBChannelClass *classe = (TDVBChannelClass *)iself->fBase.fClass;
	slim_char *s;
	TString file, header;
	slim_int stream, poll, mimetype;

	poll = iTDVBChannel_PrepareDoOpen(iself, in_spec, in_url, &file);
	if(poll != SLIM_POLL_DONE){
		return poll;
	}

	mimetype = TContentSpec_SuffixMIMEType(in_spec);
	if (mimetype != SLIM_MIME_UNKNOWN) {
		header = DVBChannel_NewHeader(classe->fBase.fMIMEInfoClass, mimetype);
		if (header == slim_nil) {
			TString_Delete(file);
			TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
			return SLIM_POLL_ERROR;
		}
		TContentSpec_SetHeader(in_spec, header);
	}

	s = TString_Lock(file);
	SLIM_LOG_FUNCENTER(DVBChannel, Open, 0, ("readopen %s", s));
	stream = (*classe->fDVBContentOpenPeer)(s, SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", stream));
	TString_Unlock(file);
	TString_Delete(file);
	if (stream == -1) {
		TContentSpec_SetErrorCode(in_spec, SLIM_DVB_E_OPEN);
		return SLIM_POLL_ERROR;
	}

	return iTDVBChannel_FinishDoOpen(iself, in_spec, stream);
}


slim_int
iTDVBChannel_PrepareDoRead(iTDVBChannel *iself, TContentSpec in_spec, void **out_buf, slim_int *out_buflen)
{
	TDVBChannelClass *classe;

	classe = (TDVBChannelClass *)iself->fBase.fClass;
	*out_buf = TContentSpec_WriteStart(in_spec, classe->fReadChunk, out_buflen);
	if (*out_buf == slim_nil){
		TContentSpec_WriteEnd(in_spec, 0);
		TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
		return SLIM_POLL_ERROR;
	}
	if (*out_buflen == 0) {
		TContentSpec_WriteEnd(in_spec, 0);
		return SLIM_POLL_CONTINUE;
	}
	return SLIM_POLL_DONE;
}

slim_int
iTDVBChannel_FinishDoRead(iTDVBChannel *iself, TContentSpec in_spec, slim_int in_nread)
{
	if (in_nread >= 0) {
		TContentSpec_WriteEnd(in_spec, in_nread);
	}
	if (in_nread <= 0) {
		switch (in_nread) {
		case SLIM_E_WOULDBLOCK:
			/* just continue polling */
			break;
		case SLIM_E_IOSLEEP:
			return SLIM_POLL_SLEEP;
			break;
		case SLIM_E_OK:
			/* just continue polling */
			break;
		case SLIM_E_EOF:
			TContentSpec_WriteClose(in_spec);
			/*  set the status code HTTP OK although we don't read this over http
				but webpage code performing XHR might check if(request.status == 200) */
			TContentSpec_SetStatusCode(in_spec, SLIM_HTTP_CODE_OK);
			return SLIM_POLL_DONE;
		default:
			TContentSpec_WriteEnd(in_spec, 0);
			TContentSpec_SetErrorCode(in_spec, SLIM_DVB_E_READ);
			/*  set the status code to some HTTP internal server error although we don't read this over http
				but webpage code performing XHR might check if(request.status != 200) */
			SLIM_RP(("[DVB] iTDVBChannel_FinishDoRead default: SLIM_DVB_E_READ"));
			TContentSpec_SetStatusCode(in_spec, SLIM_HTTP_CODE_Internal_Server_Error);
			TContentSpec_WriteClose(in_spec);
			return SLIM_POLL_ERROR;
		}
	}
	return SLIM_POLL_CONTINUE;
}


slim_int
iTDVBChannel_DoRead(iTDVBChannel *iself, TContentSpec in_spec)
{
	TDVBChannelClass *classe = (TDVBChannelClass *)iself->fBase.fClass;
	slim_int size, nread, poll;
	void *p;

	poll = iTDVBChannel_PrepareDoRead(iself, in_spec, &p, &size);
	if(poll != SLIM_POLL_DONE) {
		return poll;
	}

	SLIM_LOG_FUNCENTER(DVBChannel, Read, iself->fStream, ("size=%d", size));
	nread = (*classe->fDVBContentReadPeer)(iself->fStream, p, size);
	SLIM_LOG_FUNCEXIT(("ret=%d", nread));
	return iTDVBChannel_FinishDoRead(iself, in_spec, nread);
}

void
iTDVBChannel_DoClose(iTDVBChannel *iself)
{
	TDVBChannelClass *classe;

	classe = (TDVBChannelClass *)iself->fBase.fClass;
	if (iself->fStream != -1) {
		SLIM_LOG_FUNCENTER(DVBChannel, Close, iself->fStream, (""));
		(*classe->fDVBContentClosePeer)(iself->fStream);
		SLIM_LOG_FUNCEXIT((""));
		iself->fStream = -1;
		classe->fOpens--;
		SLIM_ASSERT(classe->fOpens >= 0);
	}

}

/* TDVBChannel method */

static TContentChannel
DVBChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TDVBChannel obj;
	iTDVBChannel *iobj;

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TDVBCHANNEL);
	obj = DVBChannel_New0((TDVBChannelClass *)in_class);
	SLIM_FROM_POP();
	if (obj == slim_nil) {
		return slim_nil;
	}
	iobj = TDVBChannel_Locate(obj);
	iTDVBChannel_Init(iobj, (TDVBChannelClass *)in_class, in_spec, in_flag);
	TDVBChannel_Unlocate(obj);
	return (TContentChannel)obj;	/* cast to base class */
}

static void
TDVBChannel_DoClose(TDVBChannel self)
{
	TDVBChannel channel;
	iTDVBChannel *ichannel;
	TDVBChannelClass *myclass;
	channel = (TDVBChannel)self;
	ichannel = TDVBChannel_Lock(channel);
	myclass = (TDVBChannelClass *)ichannel->fBase.fClass;
	if(myclass->fDoClose) {
		(*myclass->fDoClose)(ichannel);
	} else {
		iTDVBChannel_DoClose(ichannel);
	}
	TDVBChannel_Unlock(channel);
}

static slim_int
TDVBChannel_Progress(TContentChannel self, TContentSpec in_spec, slim_int *out_sleep)
{
	TDVBChannel channel;
	iTDVBChannel *ichannel;
	TDVBChannelClass *myclass;
	slim_int err;

	*out_sleep = 0;
	channel = (TDVBChannel)self;
	ichannel = TDVBChannel_Lock(channel);
	myclass = (TDVBChannelClass *)ichannel->fBase.fClass;

	switch (ichannel->fBase.fState){
	case SLIM_DVB_STATE_NEEDSTREAM:
		if (myclass->fDoOpen) {
			err = (*myclass->fDoOpen)(ichannel, in_spec, TContentSpec_URL(in_spec));
		} else {
			err = iTDVBChannel_DoOpen(ichannel, in_spec, TContentSpec_URL(in_spec));
		}
		if (err == SLIM_POLL_DONE) {
			ichannel->fBase.fState = SLIM_DVB_STATE_NEEDCONTENT;
			err = SLIM_POLL_CONTINUE;
		} else if (SLIM_POLL_CONTINUE == err) {
			/* do nothing, retry */
		} else {
			ichannel->fBase.fState = SLIM_DVB_STATE_DONE;
		}
		break;
	case SLIM_DVB_STATE_NEEDCONTENT:
		if (myclass->fDoRead) {
			err = (*myclass->fDoRead)(ichannel, in_spec);
		} else {
			err = iTDVBChannel_DoRead(ichannel, in_spec);
		}
		if (SLIM_POLL_SLEEP == err)	{
			/* retry later */
			*out_sleep = SLIM_DVB_SLEEP_TIME;
		} else if (SLIM_POLL_CONTINUE == err) {
			/* do nothing, retry */
		} else {
			/* if DONE or ERROR close the stream */
			ichannel->fBase.fState = SLIM_DVB_STATE_NEEDCLOSE;
			err = SLIM_POLL_CONTINUE;
		}
		break;
	case SLIM_DVB_STATE_NEEDCLOSE:
		if(myclass->fDoClose){
			(*myclass->fDoClose)(ichannel);
		} else {
			iTDVBChannel_DoClose(ichannel);
		}
		ichannel->fBase.fState = SLIM_DVB_STATE_DONE;
		err = SLIM_POLL_DONE;
		break;
	default:
		err = SLIM_POLL_CONTINUE;
		SLIM_ASSERT(slim_false);
	}
	TDVBChannel_Unlock(channel);
	return err;
}

static void
TDVBChannel_Delete(TContentChannel self, TContentSpec in_spec)
{
	TDVBChannel channel;

	channel = (TDVBChannel)self;
	TDVBChannel_DoClose(channel);
	TDVBChannel_Delete0(self);
}

static void
TDVBChannel_Abort(TContentChannel self, TContentSpec in_spec)
{
	TDVBChannel channel;

	channel = (TDVBChannel)self;

	/* content maintenance */
	if (TContentSpec_IsWriteOpen(in_spec)) {
		TContentSpec_WriteClose(in_spec);
	}

	TDVBChannel_DoClose(channel);
}


/* API */

slim_bool
DVBChannel_Common_Initialize(TDVBChannelClass *in_class, TMIMEInfoClass *in_mime_class,
	TURLSchemeInfoClass *in_scheme_class, slim_int in_objsize)
{
	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = DVBChannel_New;
	in_class->fBase.fDeleteProc = TDVBChannel_Delete;
	in_class->fBase.fProgressProc = TDVBChannel_Progress;
	in_class->fBase.fAbortProc = TDVBChannel_Abort;

	in_class->fObjectSize = in_objsize;
	in_class->fDVBContentOpenPeer = slimDVBOpenPeer;
	in_class->fDVBContentClosePeer = slimDVBClosePeer;
	in_class->fDVBContentReadPeer = slimDVBReadPeer;
	in_class->fInit = slim_nil;
	in_class->fDoOpen = slim_nil;
	in_class->fDoRead = slim_nil;
	in_class->fDoClose = slim_nil;
	in_class->fReadChunk = SLIM_DVB_DEFREADCHUNK;
	in_class->fOpens = 0;
	return slim_true;
}

slim_bool
DVBChannel_Initialize(TDVBChannelClass *in_class, TMIMEInfoClass *in_mime_class,
	TURLSchemeInfoClass *in_scheme_class)
{
	return DVBChannel_Common_Initialize(in_class, in_mime_class, in_scheme_class, sizeof(iTDVBChannel));
}

void
DVBChannel_Finalize(TDVBChannelClass *in_class)
{
	ContentChannel_Finalize(&in_class->fBase);
}

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/
