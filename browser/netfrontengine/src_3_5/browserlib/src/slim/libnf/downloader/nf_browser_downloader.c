/*
	nf_browser_downloader.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

/* private */
#define TDownloader_Browser(self)			((TBrowser *)(self)->fUserData)
#define TDownloader_ContentHandler(self)	(&(TDownloader_Browser(self)->fContentHandlerClass))

static slim_pix
TDownloader_FindEntryByContent(TDownloader *self, TContent in_content)
{
	TURLString url;
	slim_char *s;
	slim_int mimetype;
	slim_pix entry_pix;

	SLIM_ENTER(TDownloader_FindEntryByContent);

	mimetype = TContent_ContentType(in_content);
	url = TContent_URL(in_content);
	s = TURLString_Lock(url);
	entry_pix = TDownloader_FindEntry(self, SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, mimetype, s);
	TURLString_Unlock(url);
	return entry_pix;
}

static slim_int
Downloader_HandleContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane)
{
	TDownloader *downloader;
	slim_int err;
	slim_pix item_pix, entry_pix;

	downloader = (TDownloader *)self->fUserData;
	entry_pix = TDownloader_FindEntryByContent(downloader, in_content);
	item_pix = TDownloader_AppendItemByContent(downloader, in_content);
	if (item_pix) {
		TDownloader_BindItemAndEntry(downloader, item_pix, entry_pix);
		err = SLIM_E_OK;
	} else {
		err = SLIM_E_NOMEM;	/* TODO: need call mem error callback */
	}

	if (in_pane && in_content == in_pane->fNextContent)
		TBrowserPane_RobNextContent(in_pane);
	else
		TContent_Close(in_content);
	return err;
}

/* commands */

static slim_bool
TBrowserCommand_Dwnldr_RequestContent_IsMatched(TBrowserCommand *in_cmd, TBRCmdMatchParam *in_param)
{
	TBrowserCommand_Dwnldr_ContentRequest *cmd;
	slim_bool match;
	
	match = slim_false;
	cmd = (TBrowserCommand_Dwnldr_ContentRequest *)in_cmd->u.User.fUserData;
	switch(TBRCmdMatchParam_Type(in_param)){
/*	case SLIM_BRCMD_MATCH_ZAP_CALLBACK: */
		/* TODO */
		/* break; */
	default:
		break;
	}
	return match;
}

static void
TBrowserCommand_Dwnldr_RequestContent_Tidy(TBrowserCommand_Dwnldr_ContentRequest *self)
{
	TContentRequest_Finalize(&self->fContentRequest);
}

static slim_bool
Downloader_ReplyToRequestContent(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_Dwnldr_ContentRequest *cmd;
	TBrowserReply_Dwnldr_ContentRequest *reply;
	TDownloader *downloader;
	TDownloadItem *item;
	slim_bool result = slim_true;

	cmd = (TBrowserCommand_Dwnldr_ContentRequest *)(in_cmd->u.User.fUserData);
	reply = (TBrowserReply_Dwnldr_ContentRequest *)in_reply;

	downloader = cmd->fDownloader;
	if (reply->fDoRequest) {
		item = TDownloader_LockItem(downloader, cmd->fDownloadItemPix);
		result = (TDownloader_RequestStreamDownload(downloader, item, &cmd->fContentRequest) == SLIM_E_OK)
			? slim_true : slim_false;
		TDownloader_UnlockItem(downloader, cmd->fDownloadItemPix);
	} else {
		TDownloader_StopItem(downloader, cmd->fDownloadItemPix);
	}

	return result;
}

static void
Downloader_TidyQueryRequest(TBrowserCommand *self)
{
	if (self->u.User.fUserData) {
		TBrowserCommand_Dwnldr_RequestContent_Tidy((TBrowserCommand_Dwnldr_ContentRequest *)self->u.User.fUserData);
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}

static slim_int
TDownloader_QueryRequest(TDownloader *self, slim_pix in_item_pix, TContentRequest *in_req)
{
	TBrowserCommand_Dwnldr_ContentRequest *cmd;

	cmd = slim_memory_alloc(sizeof(TBrowserCommand_Dwnldr_ContentRequest));
	cmd->fDownloader = self;
	cmd->fDownloadItemPix = in_item_pix;
	TContentRequest_Move(&cmd->fContentRequest, in_req);

	if (TBrowser_PostUserCommand(TDownloader_Browser(self),
			SLIM_DWNLDR_QUERY_CONTENT_REQUEST, 0, slim_nil,
			Downloader_ReplyToRequestContent, Downloader_TidyQueryRequest,
			TBrowserCommand_Dwnldr_RequestContent_IsMatched, (slim_opaque)cmd))
		return SLIM_E_WOULDBLOCK;
	else
		return SLIM_E_GENERIC;
}

static void
Downloader_TidyNotifyItem(TBrowserCommand *self)
{
	if (self->u.User.fUserData) {
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}

static slim_int
TDownloader_NotifyItem(TDownloader *self, slim_pix in_item_pix, slim_int in_command_id)
{
	TBrowserCommand_Dwnldr_NotifyItem *cmd;

	cmd = slim_memory_alloc(sizeof(TBrowserCommand_Dwnldr_NotifyItem));
	if(cmd == slim_nil)
		return SLIM_E_NOMEM;
	cmd->fDownloader = self;
	cmd->fDownloadItemPix = in_item_pix;

	if (TBrowser_PostUserCommand(TDownloader_Browser(self), in_command_id, 0,
			slim_nil, slim_nil, Downloader_TidyNotifyItem, slim_nil, (slim_opaque)cmd))
		return SLIM_E_OK;
	else
		return SLIM_E_GENERIC;
}

static slim_int
TDownloader_NotifyContentAvail(TDownloader *self, slim_pix in_item_pix)
{
	return TDownloader_NotifyItem(self, in_item_pix, SLIM_DWNLDR_NOTIFY_CONTENT_AVAIL);
}

static slim_int
TDownloader_NotifyTypeAvail(TDownloader *self, slim_pix in_item_pix)
{
	return TDownloader_NotifyItem(self, in_item_pix, SLIM_DWNLDR_NOTIFY_CONTENT_TYPEAVAIL);
}

static slim_int
TDownloader_NotifyProgress(TDownloader *self, slim_pix in_item_pix)
{
	return TDownloader_NotifyItem(self, in_item_pix, SLIM_DWNLDR_NOTIFY_CONTENT_PROGRESS);
}

static slim_int
TDownloader_NotifyDone(TDownloader *self, slim_pix in_item_pix)
{
	return TDownloader_NotifyItem(self, in_item_pix, SLIM_DWNLDR_NOTIFY_CONTENT_DONE);
}

static void
TDownloader_WakeUpBrowser(TDownloader *self)
{
	TBrowser_WakeUpApplication(TDownloader_Browser(self));
}

/* API */

SLIM_API slim_bool
TDownloader_InitializeByBrowser(TDownloader *self, TBrowser *in_browser)
{
	SLIM_ENTER(TDownloader_InitializeByBrowser);

	if (!TDownloader_Initialize(self, &in_browser->fDataArena, &in_browser->fContentClass,
								(slim_opaque)in_browser))
		return slim_false;

	self->fQueryRequestContentProc = TDownloader_QueryRequest;
	self->fWakeUpProc = TDownloader_WakeUpBrowser;
	return slim_true;
}

SLIM_API void
TDownloadEntry_Initialize(TDownloadEntry *in_entry, slim_int in_entry_type,
						  slim_int in_mime_type, slim_char *in_suffix)
{
	in_entry->fSize = sizeof(TDownloadEntry);
	in_entry->fEntryType = in_entry_type;
	in_entry->fMIMEType = in_mime_type;
	in_entry->fSuffix = in_suffix;
	in_entry->fNotifyContentAvailProc = TDownloader_NotifyContentAvail;
	in_entry->fNotifyContentTypeAvailProc = TDownloader_NotifyTypeAvail;
	in_entry->fNotifyContentProgressProc = TDownloader_NotifyProgress;
	in_entry->fNotifyContentDoneProc = TDownloader_NotifyDone;
	in_entry->fTidyEntryProc = slim_nil;
}

SLIM_API void
TDownloadEntry_Finalize(TDownloadEntry *in_entry)
{
	;
}

SLIM_API slim_bool
TDownloader_RegisterDownloadHandler(TDownloader *self, slim_pix in_entry_pix)
{
	TDownloadEntry *entry;
	slim_int mimetype;
	slim_pix handler_pix;

	SLIM_ENTER(TDownloader_RegisterDownloadHandler);

	handler_pix = ContentHandler_FindOrNewCallbackHandler(TDownloader_ContentHandler(self),
					Downloader_HandleContent, slim_nil, (slim_opaque)self);
	if (handler_pix == slim_pix_nil)
		return slim_false;

	entry = TDownloader_LocateItem(self, in_entry_pix);
	mimetype = entry->fMIMEType;
	TDownloader_UnlocateItem(self, in_entry_pix);

	if (!ContentHandler_SetHandler(TDownloader_ContentHandler(self),
		mimetype, handler_pix, slim_nil))
		return slim_false;
	return slim_true;
}
