/*
	panescrl.h
	Copyright(c) 2004-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header$ */

#ifndef SUP_PANESCRL_H
#define SUP_PANESCRL_H

SLIM_BEGIN_C_LINKAGE

slim_int 
TBrowser_Sup_PaneIsScrollable(TBrowser *self, TBrowserPane *in_pane); 

slim_int
TBrowser_Sup_PaneIsScrollableByKey(TBrowser *self, TBrowserPane *in_pane, slim_int in_dir);

SLIM_END_C_LINKAGE

#endif

