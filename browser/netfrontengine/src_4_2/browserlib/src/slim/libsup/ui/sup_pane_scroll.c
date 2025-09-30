/* 
	sup_pane_scroll.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header$ */

#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/panescrl.h>

slim_int
TBrowser_Sup_PaneIsScrollable(TBrowser *self, TBrowserPane *in_pane)
{
	TPageLayout *layout;
	TRect viewport;
	slim_int r = 0;

	layout = &in_pane->fPageLayout;

	TRect_SetXYWH(&viewport, 
				  layout->fDisplayLeft, layout->fDisplayTop,
				  TPageLayout_ContentWidth(layout),
				  TPageLayout_ContentHeight(layout));
	if (viewport.fX > 0) {
		r |= (1 << SLIM_LEFT);
	}
	if (viewport.fY > 0) {
		r |= (1 << SLIM_UP);
	}
	if (viewport.fX + viewport.fWidth < layout->fDocumentWidth) {
		r |= (1 << SLIM_RIGHT);
	}
	if (viewport.fY + viewport.fHeight < layout->fDocumentHeight) {
		r |= (1 << SLIM_DOWN);
	}
	return r;
}

slim_int
TBrowser_Sup_PaneIsScrollableByKey(TBrowser *self, TBrowserPane *in_pane, slim_int in_dir)
{
	TPageLayout *layout;
	TRect viewport;
	slim_int ch_ret;

	ch_ret = slim_false;

	layout = &in_pane->fPageLayout;

	TRect_SetXYWH(&viewport, 
				  layout->fDisplayLeft, layout->fDisplayTop,
				  TPageLayout_ContentWidth(layout),
				  TPageLayout_ContentHeight(layout));

	switch(in_dir){
		case SLIM_UP:
			if (viewport.fY > 0) {
				ch_ret = slim_true;
			}
			break;
		case SLIM_LEFT:
			if (viewport.fX > 0) {
				ch_ret = slim_true;
			}
			break;
		case SLIM_RIGHT:
			if(viewport.fX + viewport.fWidth < layout->fDocumentWidth){
				ch_ret = slim_true;
			}
			break;
		case SLIM_DOWN:
			if(viewport.fY + viewport.fHeight < layout->fDocumentHeight){
				ch_ret = slim_true;
			}
			break;
		default:
			break;
	}
	return ch_ret;
}
