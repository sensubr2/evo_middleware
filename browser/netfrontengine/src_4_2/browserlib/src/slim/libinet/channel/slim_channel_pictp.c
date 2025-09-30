/*
	slim_channel_pictp.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>


#define PictpChannel_New0() ((TPictpChannel)slim_handle_zeroalloc(sizeof(iTPictpChannel)))
#define TPictpChannel_Delete0(self) (slim_handle_free((slim_handle)self))


void
TPictgramInfo_Init(TPictgramInfo *self)
{
	self->fID = slim_nil;
	self->fSize = 0;
	self->fMIMEType = SLIM_MIME_UNKNOWN;
}

static TContentChannel
PictpChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TPictpChannel self;
	iTPictpChannel *iself;

	self = PictpChannel_New0();
	if(!self)
		return slim_nil;
	iself = TPictpChannel_Locate(self);
	iself->fBase.fClass = in_class;
	iself->fBase.fState = SLIM_PICTP_STATE_NEEDOPEN;
	TPictgramInfo_Init(&iself->fInfo);
	TPictpChannel_Unlocate(self);

	return (TContentChannel)self;	/* cast to base class */
}

static slim_int
iTPictpChannel_DoOpen(iTPictpChannel *iself, TContentSpec in_spec, TURLString in_url)
{
	if(!iTPictpChannel_GetPictgramInfo(iself, in_url)){
		TContentSpec_SetErrorCode(in_spec, SLIM_PICTP_E_NOENT);
		return SLIM_POLL_ERROR;
	}
	TContentSpec_WriteOpen(in_spec, iself->fInfo.fSize);
	iself->fBase.fState = SLIM_PICTP_STATE_NEEDREAD;
	return SLIM_POLL_CONTINUE;
}

static slim_int
iTPictpChannel_DoRead(iTPictpChannel *iself, TContentSpec in_spec)
{
	slim_int writable_size, read_size;
	void *buf;

	buf = TContentSpec_WriteStart(in_spec, iself->fInfo.fSize, &writable_size);
	if (!buf) {
		TContentSpec_WriteEnd(in_spec, 0);
		TContentSpec_SetErrorCode(in_spec, SLIM_PICTP_E_NOMEM);
		return SLIM_POLL_ERROR;
	}
	if (writable_size == 0) {
		TContentSpec_WriteEnd(in_spec, 0);
		return SLIM_POLL_CONTINUE;
	}

	if (!TContentSpec_IsTypeAvail(in_spec)) {
		TContentSpec_SetContentType(in_spec, iself->fInfo.fMIMEType);
		TContentSpec_SetFlag(in_spec, SLIM_CONTENT_TYPEAVAIL, slim_true);
	}

	read_size = iTPictpChannel_ReadPictgram(iself, TContentSpec_CurrentLength(in_spec), buf, writable_size);
	if (read_size < 0) {
		TContentSpec_WriteEnd(in_spec, 0);
		TContentSpec_SetErrorCode(in_spec, SLIM_PICTP_E_READ);
		return SLIM_POLL_ERROR;
	}
	TContentSpec_WriteEnd(in_spec, read_size);
	if (TContentSpec_CurrentLength(in_spec) >= TContentSpec_ContentLength(in_spec)) {
		TContentSpec_WriteClose(in_spec);
		iself->fBase.fState = SLIM_PICTP_STATE_DONE;
		return SLIM_POLL_DONE;
	}
	return SLIM_POLL_CONTINUE;
}

static void
TPictpChannel_DoClose(TPictpChannel self)
{
}

static slim_int
TPictpChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	TPictpChannel self = (TPictpChannel)base;
	iTPictpChannel *iself;
	slim_int err;

	*out_sleep = 0;
	iself = TPictpChannel_Lock(self);
	switch (iself->fBase.fState){
	case SLIM_PICTP_STATE_NEEDOPEN:
		err = iTPictpChannel_DoOpen(iself, in_spec, TContentSpec_URL(in_spec));
		break;
	case SLIM_PICTP_STATE_NEEDREAD:
		err = iTPictpChannel_DoRead(iself, in_spec);
		break;
	case SLIM_PICTP_STATE_DONE:
		err = SLIM_POLL_DONE;
		break;
	default:
		err = SLIM_POLL_ERROR;
		break;
	}
	TPictpChannel_Unlock(self);
	return err;
}

static void
TPictpChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	TPictpChannel self = (TPictpChannel)base;
	TPictpChannel_DoClose(self);
	TPictpChannel_Delete0(self);
}

static void
TPictpChannel_Abort(TContentChannel base, TContentSpec in_spec)
{
	TPictpChannel self = (TPictpChannel)base;
	TPictpChannel_DoClose(self);
}

/* API */

slim_bool
PictpChannel_Initialize(TPictpChannelClass *in_class,
	PictpChannel_GetInfoProc in_getinfo, PictpChannel_ReadProc in_read,
	TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = PictpChannel_New;
	in_class->fBase.fDeleteProc = TPictpChannel_Delete;
	in_class->fBase.fProgressProc = TPictpChannel_Progress;
	in_class->fBase.fAbortProc = TPictpChannel_Abort;

	in_class->fGetInfoProc = in_getinfo;
	in_class->fReadProc = in_read;
	return slim_true;
}

void
PictpChannel_Finalize(TPictpChannelClass *in_class)
{
	ContentChannel_Finalize(&in_class->fBase);
}
