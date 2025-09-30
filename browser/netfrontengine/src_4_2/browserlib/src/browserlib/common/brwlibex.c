/*
	pgthmbnl.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/libbrow/brwlibex.h>
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
#include <slim/private/package/libbrow/pgthmbnl.h>
#endif

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX

/* BrowserLib Extensions */

static slim_int
PageThumbnailMaker_HandleWindowState(slim_opaque in_user_data, TBrowserCommand *in_cmd,
	TBrowserReply *out_reply)
{
	TPageThumbnailMaker maker;

	SLIM_ASSERT(in_cmd != slim_nil);
	SLIM_ASSERT(in_cmd->fCommandID == SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE);

	maker = (TPageThumbnailMaker)in_user_data;
	SLIM_ASSERT(maker != slim_nil);

	switch (in_cmd->u.WindowState.fState) {
	case SLIM_BROWSER_WINSTATE_DOCDONE:
		TPageThumbnailMaker_NotifyEvent(maker, SLIM_PGTHMBNLMAKER_AT_DOCDONE,
			in_cmd->u.WindowState.fWindow);
		break;
	default:
		break;
	}

	return BROWSERLIB_HOOKCMD_DEFAULT;
}

static void
TBrowserLib_Ex_UnhookBrowserCommand(TBrowserLib *self, slim_int in_id,
	TBrowserLib_HookBrCmdProc in_proc, slim_opaque in_user_data)
{
	/* Now TBrowserLib_HookBrowserCommand() registers only one callbacks. */
	TBrowserLib_HookBrowserCommand(self, in_id, slim_nil, in_user_data);
}

SLIM_API TWWWImageClass *
TBrowserLib_Ex_WWWImageClass(TBrowserLib *self)
{
	TBrowser *browser;

	SLIM_ASSERT(self != slim_nil);

	browser = TBrowserLib_Browser(self);
	SLIM_ASSERT(browser != slim_nil);

	return &browser->fPageDepotClass.fWWWImageClass;
}

SLIM_API slim_int
TBrowserLib_Ex_CreatePageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_width,
	slim_int in_height, slim_bool in_whole_image, TPageThumbnail *out_thumbnail)
{
	slim_int result;
	TWWWPixelMap *pixmap;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(in_width > 0);
	SLIM_ASSERT(in_height > 0);
	SLIM_ASSERT(out_thumbnail != slim_nil);

	result = TBrowserLib_CreatePageThumbnail(self, in_window, in_width, in_height, in_whole_image);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_NOMEM || result == SLIM_E_GENERIC);
		return result;
	}

	for (;;) {
		result = TBrowserLib_PageThumbnailProgress(self, in_window);
		if (result != SLIM_E_WOULDBLOCK) {
			break;
		}
	}
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_NOMEM || result == SLIM_E_GENERIC);
		goto error_exit;
	}

	result = TBrowserLib_GetPageThumbnail(self, in_window, &pixmap);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		goto error_exit;
	}

	result = TPageThumbnail_AppendFirstFrame(out_thumbnail, pixmap);

error_exit:
	TBrowserLib_TidyPageThumbnail(self, in_window);

	return result;
}

slim_int
TBrowserLib_Ex_AttachPageThumbnailMaker(TBrowserLib *self, TPageThumbnailMaker in_maker)
{
	slim_bool ok;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_maker != slim_nil);

	ok = TBrowserLib_HookBrowserCommand(self, SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE,
		PageThumbnailMaker_HandleWindowState, (slim_opaque)in_maker);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

void
TBrowserLib_Ex_DetachPageThumbnailMaker(TBrowserLib *self, TPageThumbnailMaker in_maker)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_maker != slim_nil);

	TBrowserLib_Ex_UnhookBrowserCommand(self, SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE,
		PageThumbnailMaker_HandleWindowState, (slim_opaque)in_maker);
}

#endif /* SLIM_CONFIG_USE_PAGE_THUMBNAIL_BLIBEX */

SLIM_END_C_LINKAGE
/* newline added for ST20 toolchain compatibility */

