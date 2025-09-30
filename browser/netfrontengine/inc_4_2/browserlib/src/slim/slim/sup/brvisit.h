/*
	brvisit.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SUP_BRVISIT_H
#define SUP_BRVISIT_H

SLIM_BEGIN_C_LINKAGE

slim_bool
TBrowser_Sup_VisitEntryByIndex(TBrowser *self, slim_int in_index, TString *out_title, slim_int *out_charset, TURLString *out_url, slim_date *out_date, slim_bool *out_root_doc);

slim_int TBrowser_Sup_VisitEntries(TBrowser *self);

slim_bool TBrowser_Sup_RemoveVisitEntryByURL(TBrowser *self, TURLString in_url);

SLIM_END_C_LINKAGE

#endif
