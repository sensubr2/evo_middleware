/*
	slim_helper_cmd.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

struct TCmdHelperEntry_ {
	THelperEntry fBase;	/* first member */
	TBrowser *fBrowser;
};
typedef struct TCmdHelperEntry_ TCmdHelperEntry;

static slim_int
TCmdHelperEntry_TypeAvail(THelperEntry *self, THelperApp *in_app, slim_pix in_stream_pix)
{
	TCmdHelperEntry *entry = (TCmdHelperEntry*)self;
	if (TBrowser_PostHelperTypeAvail(entry->fBrowser, in_stream_pix))
		return SLIM_E_OK;
	else
		return SLIM_E_NOMEM;
}

static slim_int
TCmdHelperEntry_Execute(THelperEntry *self, THelperApp *in_app, slim_pix in_stream_pix)
{
	TCmdHelperEntry *entry = (TCmdHelperEntry*)self;
	if (TBrowser_PostHelperDone(entry->fBrowser, in_stream_pix))
		return SLIM_E_OK;
	else
		return SLIM_E_NOMEM;
}

static void
TCmdHelperEntry_Finalize(THelperEntry *self, THelperApp *in_app)
{
#if 0
	TCmdHelperEntry *entry = (TCmdHelperEntry*)self;
#endif
}

slim_bool
THelperApp_RegisterCommand(THelperApp *self, slim_int in_mimetype, slim_char *in_suffix, 
						   slim_bool in_type_avail, TBrowser *in_browser)
{
	TCmdHelperEntry entry;
	slim_pix handler_pix;

	SLIM_ASSERT(in_mimetype >= 0 || in_mimetype == SLIM_MIME_UNKNOWN ||
		in_mimetype == SLIM_MIME_UNCERTAIN);

	slim_memset(&entry, 0, sizeof(TCmdHelperEntry));
	entry.fBase.fSize = sizeof(TCmdHelperEntry);
	entry.fBase.fMIMEType = in_mimetype;
	entry.fBase.fExtension = in_suffix;
	if (in_type_avail) {
		entry.fBase.fTypeAvailProc = TCmdHelperEntry_TypeAvail;
		entry.fBase.fExecuteProc = TCmdHelperEntry_Execute;
	} else {
		entry.fBase.fExecuteProc = TCmdHelperEntry_Execute;
	}
	entry.fBase.fFinalizeProc = TCmdHelperEntry_Finalize;
	entry.fBrowser = in_browser;
	if(!THelperApp_Register(self, &entry.fBase))
		return slim_false;

	handler_pix = ContentHandler_FindExternalHandler(&in_browser->fContentHandlerClass);
	if(!handler_pix){
		handler_pix = ContentHandler_NewExternalHandler(&in_browser->fContentHandlerClass);
		if(!handler_pix)
			return slim_false;
	}
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, in_mimetype, handler_pix, slim_nil))
		return slim_false;
	return slim_true;
}
