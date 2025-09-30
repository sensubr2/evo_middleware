/*
	slim_browser_printer.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* API */

static TBrowserWindow *
TBrowser_NewPrinterWindow(TBrowser *self, TAWSWindow in_aws_window, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane)
{
	TBrowserWindow *window;

	window = BrowserWindow_New(&self->fBrowserWindowClass, self,
			in_aws_window, in_aws_splitter, in_aws_pane, slim_nil, SLIM_AWS_DEVICE_PRINTER);
	return window;
}

SLIM_API slim_bool
TWWWPrinter_Initialize(TWWWPrinter *self, TBrowser *in_browser, TAWSWindow in_aws_window, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane)
{
	TBrowserWindow *printer_window;

	if (!TWWWAutoCrawler_Initialize(&self->fAutoCrawler, in_browser, SLIM_CONTENT_CACHE_CACHEONLY))
		return slim_false;
	self->fAutoCrawler.fCollectAnchors = slim_false;
	TBrowser_DeleteNullWindow(in_browser, self->fAutoCrawler.fNullWindow);
	printer_window = TBrowser_NewPrinterWindow(in_browser, in_aws_window, in_aws_splitter, in_aws_pane);
	self->fAutoCrawler.fNullWindow = printer_window;
	if (printer_window == slim_nil)
		return slim_false;
	printer_window->fWindowFlag |= SLIM_BRWIN_FLAG_BATCHMODE;
	self->fDocumentHeight = 0;
	self->fAWSPane = in_aws_pane;
	return slim_true;
}

SLIM_API void
TWWWPrinter_Finalize(TWWWPrinter *self)
{
	TWWWAutoCrawler_Finalize(&self->fAutoCrawler);
}

SLIM_API void
TWWWPrinter_SetMag(TWWWPrinter *self, slim_int in_numer, slim_int in_denom)
{
	TBrowserWindow_SetMag(self->fAutoCrawler.fNullWindow, in_numer, in_denom);
}

SLIM_API slim_int
TWWWPrinter_SetLocation(TWWWPrinter *self, slim_char *in_url, slim_int in_len)
{
	slim_int err;

	err = TWWWAutoCrawler_SetLocation(&self->fAutoCrawler, in_url, in_len);
	if (err != SLIM_E_OK)
		return err;
	return SLIM_E_OK;
}

/* Ugh!: remember form value should be implemented more sophisticated way */
SLIM_API slim_int
TWWWPrinter_PrintPane(TWWWPrinter *self, TBrowserPane *in_pane)
{
	slim_int err;
	TBrowserHistory *history;
	TContent content;
	TURLString url;
	TBrowserWindow *window;
	slim_pix pane_pix, content_pix;
	THistoryEntry *entry;

	if (!in_pane || !in_pane->fContent)
		return SLIM_E_GENERIC;
	content = in_pane->fContent;
	url = TContent_URL(content);
	history = &self->fAutoCrawler.fNullWindow->fHistory;
	window = history->fBrowserWindow;

	/* form value should be remembered */
	history->fBrowserWindow = in_pane->fBrowserWindow;
	TBrowserHistory_Add(history, in_pane);
	TBrowserHistory_RememberFormValue(history);
	history->fBrowserWindow = window;

	/* swap NodeContent for recall form value */
	if (!history->fCurrentEntry)
		return SLIM_E_GENERIC;
	entry = TBrowserHistory_LocateItem(history, history->fCurrentEntry);
	pane_pix = TBrowserHistory_FindByPane(history, entry->fPaneNode, in_pane);
	if (entry->fPaneNode && pane_pix && pane_pix != entry->fPaneNode) {
		THistoryNodePane *root_pane, *node_pane;
		root_pane = TBrowserHistory_LocateItem(history, entry->fPaneNode);
		node_pane = TBrowserHistory_LocateItem(history, pane_pix);
		content_pix = root_pane->fContent;
		root_pane->fContent = node_pane->fContent;
		node_pane->fContent = content_pix;
		TBrowserHistory_UnlocateItem(history, pane_pix);
		TBrowserHistory_UnlocateItem(history, entry->fPaneNode);
	}
	TBrowserHistory_UnlocateItem(history, history->fCurrentEntry);

	err = TWWWAutoCrawler_SetLocationWithPostData(&self->fAutoCrawler,
												  TContent_Method(content), TURLString_Lock(url),
												  TURLString_Length(url), TContent_PostData(content),
												  SLIM_CONTENT_BY_HISTORYBACK);
	TURLString_Unlock(url);

	if (err != SLIM_E_OK)
		return err;
	return SLIM_E_OK;
}

SLIM_API slim_int
TWWWPrinter_PrintWindow(TWWWPrinter *self, TBrowserWindow *in_window)
{
	if (!in_window)
		return SLIM_E_GENERIC;
	return TWWWPrinter_PrintPane(self, in_window->fRootPane);
}

SLIM_API slim_int
TWWWPrinter_Progress(TWWWPrinter *self)
{
	slim_int err;
	TEditorFormatState format_state;

	self->fAutoCrawler.fBrowser->fPref.fIncrementalReflow = slim_false;	/* Ugh!: save and restore */
	SLIM_LOG_FUNCENTER(TWWWAutoCrawler, Progress, &self->fAutoCrawler, (""));
	err = TWWWAutoCrawler_Progress(&self->fAutoCrawler);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err == SLIM_E_WOULDBLOCK) {
		if (self->fAutoCrawler.fContentChanged && TWWWAutoCrawler_SleepTime(&self->fAutoCrawler) > 0)
			return SLIM_E_OK;
		return SLIM_E_WOULDBLOCK;
	}
	if (err != SLIM_E_OK)
		return err;
	format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
	TPageEditor_FormatAll(&self->fAutoCrawler.fNullWindow->fRootPane->fPageLayout.fPageEditor, &format_state);
	self->fDocumentHeight = self->fAutoCrawler.fNullWindow->fRootPane->fPageLayout.fDocumentHeight;
	return SLIM_E_OK;
}

SLIM_API slim_int
TWWWPrinter_DocumentHeight(TWWWPrinter *self)
{
	return self->fDocumentHeight;
}

SLIM_API slim_int
TWWWPrinter_Print(TWWWPrinter *self, TAWSDrawContext in_aws_dc, TRect *in_r)
{
	TRect r;
	TPageDepot *depot;

	/* Hide Forms/IFrames/Embeds */
	depot = self->fAutoCrawler.fNullWindow->fRootPane->fPageLayout.fPageEditor.fPageDepot;
	TPageDepot_HideChildren(depot);

	self->fAutoCrawler.fNullWindow->fRootPane->fPageLayout.fDisplayLeft = in_r->fX;
	self->fAutoCrawler.fNullWindow->fRootPane->fPageLayout.fDisplayTop = in_r->fY;
	r = *in_r;
	r.fX = 0; r.fY = 0;
	TBrowserPane_OnPaint(self->fAutoCrawler.fNullWindow->fRootPane, in_aws_dc, &r);
	return SLIM_E_OK;
}
