/*
	slim_channel_about.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/version.h>

#define AboutChannel_New0() ((TAboutChannel)slim_handle_zeroalloc(sizeof(iTAboutChannel)))
#define TAboutChannel_Delete0(self) (slim_handle_free((slim_handle)(self)))

#define TAboutChannel_Lock(self) ((iTAboutChannel *)slim_handle_lock((slim_handle)(self)))
#define TAboutChannel_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TAboutChannel_Locate(self) ((iTAboutChannel *)slim_handle_locate((slim_handle)(self)))
#define TAboutChannel_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

enum {
	SLIM_ABOUTCHANNEL_STATE_START = 0,
	SLIM_ABOUTCHANNEL_STATE_WRITE,
	SLIM_ABOUTCHANNEL_STATE_DONE,
	SLIM_ABOUTCHANNEL_STATEs
};

static TContentChannel
AboutChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TAboutChannel self;
	iTAboutChannel *iself;

	self = AboutChannel_New0();
	if(!self)
		return slim_nil;
	iself = TAboutChannel_Locate(self);
	iself->fBase.fClass = in_class;
	iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_START;
	TAboutChannel_Unlocate(self);

	return (TContentChannel)self;	/* cast to base class */
}

static slim_int
iTAboutChannel_WriteContent(iTAboutChannel *self, TContentSpec in_spec)
{
	TURLString url;
	slim_int mimetype, err;
	slim_split_ss ss[2];
	TAboutChannelClass *myclass = (TAboutChannelClass *)self->fBase.fClass;

	url = TContentSpec_URL(in_spec);
	SLIM_SPLIT_SS_SET(ss[0], TURLString_Lock(url), TURLString_Length(url));
	SLIM_ASSERT(slim_ss_iprefix_ss(ss[0].s, ss[0].len, SLIM_T("about:"), 6));

	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 6);
	
	if(myclass->fWriteContent)
		err = (*myclass->fWriteContent)(self, in_spec, &ss[0], myclass->fBase.fUserData, &mimetype);
	else
		err = iTAboutChannel_DefaultWriteContent(self, in_spec, &ss[0], myclass->fBase.fUserData, &mimetype);

	TContentSpec_WriteClose(in_spec);
	TURLString_Unlock(url);

	if(err == SLIM_E_OK) {
		TContentSpec_SetContentType(in_spec, mimetype);
		TContentSpec_SetFlag(in_spec, SLIM_CONTENT_TYPEAVAIL, slim_true);
	}

	return err;
}

static slim_int
TAboutChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	TAboutChannel self = (TAboutChannel)base;
	iTAboutChannel *iself;
	slim_int poll, err;

	*out_sleep = 0;
	iself = TAboutChannel_Lock(self);
	switch (iself->fBase.fState){
	case SLIM_ABOUTCHANNEL_STATE_START:
		TContentSpec_WriteOpen(in_spec, -1);
		iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_WRITE;
		/* fall through */
	case SLIM_ABOUTCHANNEL_STATE_WRITE:
		err = iTAboutChannel_WriteContent(iself, in_spec);
		if(err != SLIM_E_OK){
			TContentSpec_SetErrorCode(in_spec, err);
			poll = SLIM_POLL_ERROR;
			break;
		}
		iself->fBase.fState = SLIM_ABOUTCHANNEL_STATE_DONE;
		/* fall through */
	case SLIM_ABOUTCHANNEL_STATE_DONE:
		poll = SLIM_POLL_DONE;
		break;
	default:
		poll = SLIM_POLL_ERROR;
		break;
	}
	TAboutChannel_Unlock(self);
	return poll;
}

static void
TAboutChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	TAboutChannel self = (TAboutChannel)base;
	TAboutChannel_Delete0(self);
}

static void
TAboutChannel_Abort(TContentChannel base, TContentSpec in_spec)
{
}

/* protected */
slim_int
iTAboutChannel_DefaultWriteContent(iTAboutChannel *in_channel, TContentSpec in_spec, slim_split_ss *in_ss, slim_opaque in_userdata, slim_int *out_mimetype)
{
	slim_char *buf;
	slim_int buf_len, written_len, err;

	written_len = 13;
	*out_mimetype = SLIM_MIME_TEXT_HTML;
	buf = TContentSpec_WriteStart(in_spec, written_len, &buf_len);
	if(!buf || buf_len < written_len){
		written_len = 0;
		err = SLIM_E_NOMEM;
	}else{
		slim_memcpy(buf, SLIM_T("<HTML></HTML>"), written_len);
		err = SLIM_E_OK;
	}
	TContentSpec_WriteEnd(in_spec, written_len);
	return err;
}

/* API */

slim_bool
AboutChannel_SetWriteContentProc(TAboutChannelClass *in_class, AboutChannel_WriteContentProc in_proc, slim_opaque in_userdata)
{
	if(!in_proc)
		return slim_false;
	in_class->fBase.fUserData = in_userdata;
	in_class->fWriteContent = in_proc;
	return slim_true;
}

slim_bool
AboutChannel_Initialize(TAboutChannelClass *in_class, TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = AboutChannel_New;
	in_class->fBase.fDeleteProc = TAboutChannel_Delete;
	in_class->fBase.fProgressProc = TAboutChannel_Progress;
	in_class->fBase.fAbortProc = TAboutChannel_Abort;

	in_class->fWriteContent = slim_nil;
	return slim_true;
}

void
AboutChannel_Finalize(TAboutChannelClass *in_class)
{
	ContentChannel_Finalize(&in_class->fBase);
}

/* util */
slim_bool
TURLString_IsAboutBlank(TURLString in_url)
{
	slim_char *s;
	slim_bool match = slim_false;

	if (TURLString_IsSameScheme(in_url, SLIM_TKNAM_SCHEME_about_, SLIM_TKLEN_SCHEME_about_)) {
		s = TURLString_Locate(in_url);
		match = slim_ss_streq_ss(s + SLIM_TKLEN_SCHEME_about_,
			TURLString_Length(in_url) - SLIM_TKLEN_SCHEME_about_,
			SLIM_T("blank"), 5);
		TURLString_Unlocate(in_url);
	}
	return match;
}
