/*
	slim_viewer_window.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/viewer.h>

/* ViewerWindow */

static slim_pix
TViewerWindow_GetViewerContentY_FindDummyPix(TViewerWindow *self, slim_int in_index)
{
	TPageOutline *outline;
	slim_pix pix;
	TOutlineItem *item;
	THTMLElementInfo *info;
	slim_int idx;

	outline = TBrowserPane_PageOutline(self->fBase.fRootPane);

	pix /* body */ = TPageOutline_FindHTMLBodyElement(outline);
	pix /* viewer dummy */ = TPageOutline_FirstChild(outline, pix);
	while(pix){
		item = TPageOutline_LocateItem(outline, pix);
		info = TOutlineItem_GetHTMLElementInfo(item);
		TPageOutline_UnlocateItem(outline, pix);
		if(info == SLIM_TOKEN_HTEL_dummy_viewer_system ||
		   info == SLIM_TOKEN_HTEL_dummy_viewer_user){
			if(TPageOutline_FindElementAttributeByTKID(outline, pix,
				SLIM_TKID_HTAT_dummy_vwrcontent_idx, SLIM_xxML_HTML,
				&idx, slim_nil) &&
			   idx == in_index){
				break;
			}
		}
		pix = TPageOutline_NextItem(outline, pix);
	}

	return pix;
}

static slim_bool
TViewerWindow_GetViewerContentY_GetY(TViewerWindow *self, slim_pix in_outline_pix, slim_int *out_y)
{
	TPageOutline *outline;
	THTMLBox *htmlbox;
	TPageEditor *editor;
	TEditorItem *item;
	slim_pix pix, box_pix;
	slim_bool ok;
	slim_int x, y;

	outline = TBrowserPane_PageOutline(self->fBase.fRootPane);
	if (outline == slim_nil)
		return slim_false;
	htmlbox = TPageOutline_LocateItem(outline, in_outline_pix);
	pix = htmlbox->uElement.fBase.fEditorElement;
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	if (pix == slim_pix_nil)
		return slim_false;

	editor = TBrowserPane_PageEditor(self->fBase.fRootPane);
	item = TPageEditor_LocateItem(editor, pix);
	box_pix = item->uElement.fBox;
	TPageEditor_UnlocateItem(editor, pix);
	
	item = TPageEditor_LocateItem(editor, box_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	ok = (item->uBlock.fRect.fWidth > 0 && item->uBlock.fRect.fHeight > 0);
	TPageEditor_UnlocateItem(editor, box_pix);
	x = y = 0;
	if (ok) {
		TPageEditor_TransCoordToDoc(editor, box_pix, &x, &y);
		*out_y = y;
	}
	return ok;
}

static slim_bool
TViewerWindow_Init(TBrowserWindow *base, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TViewerWindow *self = (TViewerWindow *)base;
	base->fWindowFlag |= SLIM_BRWIN_FLAG_VIEWERMODE;
	self->fTotalSizeLimit = -1;
	self->fFlag = SLIM_FLAG_NONE;

	return slim_true;
}

static void
TViewerWindow_Tidy(TBrowserWindow *base)
{
}

slim_bool
ViewerWindow_Initialize(TViewerWindowClass *in_class, TBrowserPaneClass *in_pane_class, TBrowserHistoryClass *in_history_class, TBrowserVisitClass *in_visit_class)
{
	if(!BrowserWindow_Initialize(&in_class->fBase, in_pane_class, in_history_class, in_visit_class))
		return slim_false;
	in_class->fBase.fObjectSize = sizeof(TViewerWindow);
	in_class->fBase.fInitProc = TViewerWindow_Init;
	in_class->fBase.fTidyProc = TViewerWindow_Tidy;
	return slim_true;
}

void
ViewerWindow_Finalize(TViewerWindowClass *in_class)
{
	BrowserWindow_Finalize(&in_class->fBase);
}

slim_bool
TViewerWindow_IsFragmentJump(TViewerWindow *self, TURLString in_url)
{
	TURLString nofragment;
	slim_int err;
	slim_bool ok;
	if(!self->fBase.fRootPane->fContent)
		return slim_false;
	err = TURLString_MakeURLWithoutFragment(in_url,
		TBrowser_URLSchemeInfoClass(self->fBase.fApp), &nofragment);
	if(err != SLIM_E_OK)
		return slim_false;
	ok = TURLString_EqualUS(TContent_URL(self->fBase.fRootPane->fContent), nofragment);
	TURLString_Delete(nofragment);
	return ok;
}

/*
 * TBrowser extension
 */
SLIM_API TViewerWindow *
TBrowser_NewViewerWindow(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane)
{
	if (!in_window || !in_splitter || !in_pane)
		return slim_nil;
	return (TViewerWindow *)BrowserWindow_New(&self->fViewerWindowClass.fBase, self, in_window, in_splitter, in_pane,
			slim_nil, SLIM_AWS_DEVICE_DISPLAY);
}

SLIM_API slim_bool
TViewerWindow_DoI18NFragmentJump(TViewerWindow *self, TURLString in_url, slim_int in_charset)
{
	TString fragment;
	slim_int err;
	TBrowserPane *pane = self->fBase.fRootPane;
	if(!TViewerWindow_IsFragmentJump(self, in_url))
		return slim_false;
	err = TURLString_MakeFragmentString(in_url,
		TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(pane)), &fragment);
	if(err != SLIM_E_OK)
		return slim_false;
	if (!TContent_SetFragmentTS(pane->fContent, fragment, in_charset)) {
		TString_Delete(fragment);
		return slim_false;
	}
	TString_Delete(fragment);
	TPageLayout_DoFragmentJump(&pane->fPageLayout, slim_false, slim_true);
	TBrowser_PostPaneState(TBrowserPane_Browser(pane), pane, SLIM_BROWSER_PANESTATE_DOCCHANGE);
	return slim_true;
}

SLIM_API slim_bool
TBrowser_ShowViewerWindow(TBrowser *self, TViewerWindow *in_win, TViewerContent in_content)
{
	slim_int cache_flag;

	if(!TBrowser_WindowReadViewerContent(self, &in_win->fBase, in_content))
		return slim_false;

	cache_flag = SLIM_CONTENT_CACHE_CACHEONLY;
	if(in_win->fFlag & SLIM_VIEWERWIN_FLAG_AUTO_INCLUDE){
		cache_flag = self->fPref.fCacheMode;
	}
	TContent_SetCacheMode(in_win->fBase.fRootPane->fNextContent, cache_flag);
	TContentSpec_SetCacheMode(TContent_ContentSpec(in_win->fBase.fRootPane->fNextContent), cache_flag);
	return slim_true;
}

SLIM_API slim_bool
TViewerWindow_GetViewerContentY(TViewerWindow *self, slim_int in_index, slim_int *out_y)
{
	slim_pix pix;

	*out_y = 0;
	if(!(self->fBase.fRootPane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE))
		return slim_false;
	pix = TViewerWindow_GetViewerContentY_FindDummyPix(self, in_index);
	if(!pix)
		return slim_false;

	return TViewerWindow_GetViewerContentY_GetY(self, pix, out_y);
}

