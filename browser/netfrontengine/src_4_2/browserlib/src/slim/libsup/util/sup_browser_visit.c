/*
	sup_browser_visit.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/brvisit.h>

slim_bool
TBrowser_Sup_VisitEntryByIndex(TBrowser *self, slim_int in_index, TString *out_title, slim_int *out_charset,
							   TURLString *out_url, slim_date *out_date, slim_bool *out_root_doc)
{
	TBrowserVisitEntry *entry;
	
	if (in_index < 0 || in_index >= TBrowser_Sup_VisitEntries(self))
		return slim_false;

	entry = TBrowserVisit_LocateEntry(&self->fBrowserWindowClass.fBrowserVisit, in_index);
	if (out_title)
		*out_title = entry->fTitle;
	if (out_charset)
		*out_charset = entry->fCharSet;
	if (out_url)
		*out_url = entry->fURL;
	if (out_date)
		slim_time_regiondate(&entry->fLastVisitTime, out_date);
	if (out_root_doc)
		*out_root_doc = entry->fRootDoc;
	TBrowserVisit_UnlocateEntry(&self->fBrowserWindowClass.fBrowserVisit, in_index);
	return slim_true;
}

slim_int
TBrowser_Sup_VisitEntries(TBrowser *self)
{
	return TBrowserVisit_Items(&self->fBrowserWindowClass.fBrowserVisit);
}

slim_bool
TBrowser_Sup_RemoveVisitEntryByURL(TBrowser *self, TURLString in_url)
{
	TBrowserVisit *visit;
	slim_pix pix;
  
	if (in_url) {
		visit = &self->fBrowserWindowClass.fBrowserVisit;
		pix = TBrowserVisit_Find(visit, in_url);
		if (pix) {
			TBrowserVisit_RemovePix(visit, pix);
			return slim_true;
		}
	}
	return slim_false;
}

TBrowserPane *
TBrowser_Sup_GetPaneFromJSCommand(TBrowser *self, TBrowserCommand *in_command)
{
#ifdef SLIM_CONFIG_DOM
	if (!in_command)
		return slim_nil;

	switch (in_command->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
		return in_command->u.JSAlertDialog.fBind->fSelfPane;
	case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
		return in_command->u.JSConfirmDialog.fBind->fSelfPane;
	case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
		return in_command->u.JSPromptDialog.fBind->fSelfPane;
	default:
		return slim_nil;
	}
#else
	return slim_nil;
#endif
}
