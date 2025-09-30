/*
	sup_focus_color.c
	Copyright(c) 2004-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
/* Use Sup Handler */
#include <slim/sup/focuscol.h>

static TColor gTextColor = SLIM_COLOR_WHITE; /* default */
static TColor gBackgroundColor = SLIM_COLOR_BLUE; /* default */

static void
TPageEditor_Sup_GetFocusColorForNoEffect(TPageEditor *self, slim_pix in_inline_pix, TColor *out_text_color,  TColor *out_bg_color)
{
	TEditorItem_Inline *inline_item;

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);

	*out_text_color = inline_item->fDisplayStyle.fColor;
	*out_bg_color = SLIM_COLOR_TRANSPARENT;

	TPageEditor_UnlocateItem(self, in_inline_pix);
}

static void
TPageEditor_Sup_GetFocusColor(TPageEditor *self,  slim_pix in_inline_pix, TColor *out_text_color,  TColor *out_bg_color)
{
	TEditorItem_Inline *inline_item;

	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);

	*out_text_color = gTextColor;
	*out_bg_color = gBackgroundColor;

	TPageEditor_UnlocateItem(self, in_inline_pix);
}

void
TBrowser_Sup_EnableFocusHighlight(TBrowser *self, slim_bool in_highlight)
{
	if (in_highlight) {
		self->fPageEditorClass.fGetFocusColor = &TPageEditor_Sup_GetFocusColor;
	} else {
		self->fPageEditorClass.fGetFocusColor = &TPageEditor_Sup_GetFocusColorForNoEffect;
	}
}

void
TBrowser_Sup_SetFocusColor(TBrowser *self, TColor in_text_color, TColor in_bg_color)
{
	gTextColor = in_text_color;
	gBackgroundColor = in_bg_color;
}
