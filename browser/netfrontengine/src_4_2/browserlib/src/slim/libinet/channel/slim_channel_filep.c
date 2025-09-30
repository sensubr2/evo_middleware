/*
	slim_channel_filep.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/* function */

#define FilepChannel_New0(cls) ((TFilepChannel)slim_handle_zeroalloc((cls)->fObjectSize))
#define TFilepChannel_Delete0(self) (slim_handle_free((slim_handle)self))

/* iTFilepChannel method */
slim_bool
iTFilepChannel_Init(iTFilepChannel *iself, TFilepChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	iself->fBase.fClass = (TContentChannelClass *)in_class;
	iself->fBase.fState = SLIM_FILEP_STATE_NEEDSTREAM;
	iself->fStream = -1;
	return slim_true;
}

slim_int
iTFilepChannel_PrepareDoOpen(iTFilepChannel *iself, TContentSpec in_spec, TURLString in_url, TString *out_path)
{
	slim_bool ok;
	TString path;
	TStringFormatCookie cookie;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TFilepChannelClass *classe;
	slim_char *s;

	classe = (TFilepChannelClass *)iself->fBase.fClass;
	if (classe->fOpens >= SLIM_FILEP_MAX_OPENS)
		return SLIM_POLL_CONTINUE;

	s = TURLString_Lock(in_url);
	slim_split_url_ss(s, TURLString_Length(in_url), ss);
	path = String_NewSS(slim_nil, ss[SLIM_SPLITURL_FILE].len);

	if (!path) {
		TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
		TURLString_Unlock(in_url);
		*out_path = slim_nil;
		return SLIM_POLL_ERROR;
	}

	TString_ContinueFormat(path, &cookie, 0);
	ok = TString_FormatUnescapeSS(path, &cookie, ss[SLIM_SPLITURL_FILE].s, ss[SLIM_SPLITURL_FILE].len);
	TString_EndFormat(path, &cookie);
	if (!ok) {
		TString_Delete(path);
		TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
		TURLString_Unlock(in_url);
		return SLIM_POLL_ERROR;
	}
	TURLString_Unlock(in_url);
	*out_path = path;
	return SLIM_POLL_DONE;
}

slim_int
iTFilepChannel_FinishDoOpen(iTFilepChannel *iself, TContentSpec in_spec, slim_int in_stream)
{
	TFilepChannelClass *classe = (TFilepChannelClass *)iself->fBase.fClass;

	iself->fStream = in_stream;
	classe->fOpens++;
	TContentSpec_WriteOpen(in_spec, -1);
	TContentSpec_SetChannelState(in_spec, SLIM_CONTENTSTATE_READINGFILE);
	return SLIM_POLL_DONE;
}

TString
FilepChannel_NewHeader(TMIMEInfoClass *in_mime_class, slim_int in_mimetype)
{
	TString header;
	TStringFormatCookie fmt;
	slim_char *cs;
	slim_bool ret = slim_true;

	SLIM_ASSERT(in_mime_class != slim_nil);
	SLIM_ASSERT(in_mimetype >= 0);
	header = String_NewSS(SLIM_T("Content-Type:"), 13);
	if (header == slim_nil)
		return slim_nil;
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
iTFilepChannel_DoOpen(iTFilepChannel *iself, TContentSpec in_spec, TURLString in_url)
{
	TFilepChannelClass *classe = (TFilepChannelClass *)iself->fBase.fClass;
	slim_char *s;
	TString file, header;
	slim_int stream, poll, mimetype;

	poll = iTFilepChannel_PrepareDoOpen(iself, in_spec, in_url, &file);
	if(poll != SLIM_POLL_DONE){
		return poll;
	}

	mimetype = TContentSpec_SuffixMIMEType(in_spec);
	if (mimetype != SLIM_MIME_UNKNOWN) {
		header = FilepChannel_NewHeader(classe->fBase.fMIMEInfoClass, mimetype);
		if (header == slim_nil) {
			TString_Delete(file);
			TContentSpec_SetErrorCode(in_spec, SLIM_E_NOMEM);
			return SLIM_POLL_ERROR;
		}
		TContentSpec_SetHeader(in_spec, header);
	}

	s = TString_Lock(file);
	SLIM_LOG_FUNCENTER(FilepChannel, Open, 0, ("readopen %s", s));
	stream = (*classe->fFileOpenPeer)(s, SLIM_STREAM_READ);
	SLIM_LOG_FUNCEXIT(("ret=%d", stream));
	TString_Unlock(file);
	TString_Delete(file);
	if (stream == -1) {
		TContentSpec_SetErrorCode(in_spec, SLIM_FILEP_E_OPEN);
		return SLIM_POLL_ERROR;
	}

	return iTFilepChannel_FinishDoOpen(iself, in_spec, stream);
}


slim_int
iTFilepChannel_PrepareDoRead(iTFilepChannel *iself, TContentSpec in_spec, void **out_buf, slim_int *out_buflen)
{
	TFilepChannelClass *classe;

	classe = (TFilepChannelClass *)iself->fBase.fClass;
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
iTFilepChannel_FinishDoRead(iTFilepChannel *iself, TContentSpec in_spec, slim_int in_nread)
{
	if (in_nread >= 0)
		TContentSpec_WriteEnd(in_spec, in_nread);
	if (in_nread <= 0){
		if (in_nread < 0) {
			TContentSpec_WriteEnd(in_spec, 0);
			TContentSpec_SetErrorCode(in_spec, SLIM_FILEP_E_READ);
		}
		TContentSpec_WriteClose(in_spec);
		return in_nread < 0 ? SLIM_POLL_ERROR : SLIM_POLL_DONE;
	}
	return SLIM_POLL_CONTINUE;
}


slim_int
iTFilepChannel_DoRead(iTFilepChannel *iself, TContentSpec in_spec)
{
	TFilepChannelClass *classe = (TFilepChannelClass *)iself->fBase.fClass;
	slim_int size, nread, poll;
	void *p;

	poll = iTFilepChannel_PrepareDoRead(iself, in_spec, &p, &size);
	if(poll != SLIM_POLL_DONE)
		return poll;

	SLIM_LOG_FUNCENTER(FilepChannel, Read, iself->fStream, ("size=%d", size));
	nread = (*classe->fFileReadPeer)(iself->fStream, p, size);
	SLIM_LOG_FUNCEXIT(("ret=%d", nread));
	return iTFilepChannel_FinishDoRead(iself, in_spec, nread);
}

void
iTFilepChannel_DoClose(iTFilepChannel *iself)
{
	TFilepChannelClass *classe;

	classe = (TFilepChannelClass *)iself->fBase.fClass;
	if (iself->fStream != -1) {
		SLIM_LOG_FUNCENTER(FilepChannel, Close, iself->fStream, (""));
		(*classe->fFileClosePeer)(iself->fStream);
		SLIM_LOG_FUNCEXIT((""));
		iself->fStream = -1;
		classe->fOpens--;
		SLIM_ASSERT(classe->fOpens >= 0);
	}

}

/* TFilepChannel method */

static TContentChannel
FilepChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TFilepChannel obj;
	iTFilepChannel *iobj;

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TFILEPCHANNEL);
	obj = FilepChannel_New0((TFilepChannelClass *)in_class);
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;
	iobj = TFilepChannel_Locate(obj);
	iTFilepChannel_Init(iobj, (TFilepChannelClass *)in_class, in_spec, in_flag);
	TFilepChannel_Unlocate(obj);
	return (TContentChannel)obj;	/* cast to base class */
}

static void
TFilepChannel_DoClose(TFilepChannel self)
{
	TFilepChannel channel;
	iTFilepChannel *ichannel;
	TFilepChannelClass *myclass;
	channel = (TFilepChannel)self;
	ichannel = TFilepChannel_Lock(channel);
	myclass = (TFilepChannelClass *)ichannel->fBase.fClass;
	if(myclass->fDoClose)
		(*myclass->fDoClose)(ichannel);
	else
		iTFilepChannel_DoClose(ichannel);
	TFilepChannel_Unlock(channel);
}

static slim_int
TFilepChannel_Progress(TContentChannel self, TContentSpec in_spec, slim_int *out_sleep)
{
	TFilepChannel channel;
	iTFilepChannel *ichannel;
	TFilepChannelClass *myclass;
	slim_int err;

	*out_sleep = 0;
	channel = (TFilepChannel)self;
	ichannel = TFilepChannel_Lock(channel);
	myclass = (TFilepChannelClass *)ichannel->fBase.fClass;

	switch (ichannel->fBase.fState){
	case SLIM_FILEP_STATE_NEEDSTREAM:
		if(myclass->fDoOpen){
			err = (*myclass->fDoOpen)(ichannel, in_spec, TContentSpec_URL(in_spec));
		}else{
			err = iTFilepChannel_DoOpen(ichannel, in_spec, TContentSpec_URL(in_spec));
		}
		if (err == SLIM_POLL_DONE) {
			ichannel->fBase.fState = SLIM_FILEP_STATE_NEEDCONTENT;
			err = SLIM_POLL_CONTINUE;
		} else if (err == SLIM_POLL_CONTINUE) {
			/* do nothing, retry */
		} else {
			ichannel->fBase.fState = SLIM_FILEP_STATE_DONE;
		}
		break;
	case SLIM_FILEP_STATE_NEEDCONTENT:
		if(myclass->fDoRead){
			err = (*myclass->fDoRead)(ichannel, in_spec);
		}else{
			err = iTFilepChannel_DoRead(ichannel, in_spec);
		}
		if (err != SLIM_POLL_CONTINUE) {
			ichannel->fBase.fState = SLIM_FILEP_STATE_NEEDCLOSE;
			err = SLIM_POLL_CONTINUE;
		}
		break;
	case SLIM_FILEP_STATE_NEEDCLOSE:
		if(myclass->fDoClose){
			(*myclass->fDoClose)(ichannel);
		}else{
			iTFilepChannel_DoClose(ichannel);
		}
		ichannel->fBase.fState = SLIM_FILEP_STATE_DONE;
		err = SLIM_POLL_DONE;
		break;
	default:
		err = SLIM_POLL_CONTINUE;
		SLIM_ASSERT(slim_false);
	}
	TFilepChannel_Unlock(channel);
	return err;
}

static void
TFilepChannel_Delete(TContentChannel self, TContentSpec in_spec)
{
	TFilepChannel channel;

	channel = (TFilepChannel)self;
	TFilepChannel_DoClose(channel);
	TFilepChannel_Delete0(self);
}

static void
TFilepChannel_Abort(TContentChannel self, TContentSpec in_spec)
{
	TFilepChannel channel;

	channel = (TFilepChannel)self;

	/* content maintenance */
	if (TContentSpec_IsWriteOpen(in_spec))
		TContentSpec_WriteClose(in_spec);

	TFilepChannel_DoClose(channel);
}


/* API */

slim_bool
FilepChannel_Common_Initialize(TFilepChannelClass *in_class, TMIMEInfoClass *in_mime_class,
	TURLSchemeInfoClass *in_scheme_class, slim_int in_objsize)
{
	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = FilepChannel_New;
	in_class->fBase.fDeleteProc = TFilepChannel_Delete;
	in_class->fBase.fProgressProc = TFilepChannel_Progress;
	in_class->fBase.fAbortProc = TFilepChannel_Abort;

	in_class->fObjectSize = in_objsize;
	in_class->fFileOpenPeer = slimFileOpenPeer;
	in_class->fFileClosePeer = slimFileClosePeer;
	in_class->fFileReadPeer = slimFileReadPeer;
	in_class->fInit = slim_nil;
	in_class->fDoOpen = slim_nil;
	in_class->fDoRead = slim_nil;
	in_class->fDoClose = slim_nil;
	in_class->fReadChunk = SLIM_FILEP_DEFREADCHUNK;
	in_class->fOpens = 0;
	return slim_true;
}

slim_bool
FilepChannel_Initialize(TFilepChannelClass *in_class, TMIMEInfoClass *in_mime_class,
	TURLSchemeInfoClass *in_scheme_class)
{
	return FilepChannel_Common_Initialize(in_class, in_mime_class, in_scheme_class, sizeof(iTFilepChannel));
}

void
FilepChannel_Finalize(TFilepChannelClass *in_class)
{
	ContentChannel_Finalize(&in_class->fBase);
}
