/*
	pldrawmag.c
	Copyright(c) 2007-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define TPL_GetDrawMagNumer(self) ((slim_int)(self)->fDrawMag)
#define TPL_GetDrawMagDenom(self) (SLIM_DECIMAL_FIXED_POINT_DENOM(1))

#define PWS_GETGLOBAL(p) ((TPLGlobal *)TPLPlate_GetPL((TPLPlate)(p))->fGlobal->fImplementation)
#define PWS_GETIF(p) (PWS_GETGLOBAL((p))->fPWSInterface[TPLPane_GetDevice((p))])
#define PWSForgetFont(in_pane, in_font) (PWS_GETIF((in_pane))->fForgetFontProc)((in_font))
#define PWSFontDatabase(in_pane) (PWS_GETIF((in_pane))->fFontDatabase)

struct TPLDrawMagFontBind_ {
	TAWSFont fOriginalFontID;
	TAWSFont fDrawMagFontID;
};
typedef struct TPLDrawMagFontBind_ TPLDrawMagFontBind;

static slim_int
slim_gcd(slim_int in_num1, slim_int in_num2)
{
	slim_int number1, number2, result;

	number1 = SLIM_MAX(in_num1, in_num2);
	number2 = SLIM_MIN(in_num1, in_num2);
	for (;;) {
		if (number2 == 0) {
			break;
		}
		result = number1 % number2;
		number1 = number2;
		number2 = result;
	}
	return number1;
}

static slim_int
TPL_CalcDrawMagValue(TPL *self, slim_int in_value)
{
	slim_decimal_fixed_point val_fp;
	slim_int val;

	val_fp = SLIM_DECIMAL_FIXED_POINT_IMUL(self->fDrawMag, in_value);
	val_fp = SLIM_ROUNDDOWN(val_fp, SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	val = SLIM_DECIMAL_FIXED_POINT_INT(val_fp);

	return val;
}

slim_bool
TPL_DrawMagInitialize(TPL *self)
{
	TRect_SetXYWH(&self->fRootPaneClipRect, 0, 0, 0, 0);
	self->fDrawMag = SLIM_DECIMAL_FIXED_POINT(1, 1);
	self->fMinScrollAmount = 1;
	self->fIgnoreDrawMag = slim_false;
	return TSpecList_Initialize(&self->fDrawMagFontList, sizeof(TPLDrawMagFontBind));
}

void
TPL_DrawMagFinalize(TPL *self)
{
	TSpecList_MakeEmpty(&self->fDrawMagFontList);
	TSpecList_Finalize(&self->fDrawMagFontList);
}

TAWSFont
TPL_GetDrawMagFont(TPL *self, TAWSFont in_font, slim_pix *out_font_pix)
{
	slim_pix pix;
	TPLDrawMagFontBind bind;

	if (out_font_pix) {
		*out_font_pix = slim_pix_nil;
	}

	if (!TPL_IsEnableDrawMag(self) || TPL_IgnoreDrawMag(self)) {
		return in_font;
	}

	pix = TSpecList_First(&self->fDrawMagFontList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&self->fDrawMagFontList, pix, &bind);
		if (bind.fOriginalFontID == in_font) {
			if (out_font_pix) {
				*out_font_pix = pix;
			}
			return bind.fDrawMagFontID;
		}
		pix = TSpecList_Next(&self->fDrawMagFontList, pix);
	}

	return in_font;
}

static slim_pix
TPL_AppendDrawMagFont(TPL *self, TBrowserPane *in_brpane, TPageFont *in_font)
{
	TPLDrawMagFontBind bind;
	TFontDatabaseFont *db_font;
	slim_int maged_size, font_height;
	slim_char *font_family;
	slim_pix pix;

	TPL_GetDrawMagFont(self, in_font->fAWSFont, &pix);
	if (pix) {
		return pix;
	}

	font_height = in_font->fFontMetricsInfo.fHeight;
	if (font_height <= 0) {
		font_height = in_font->fFontMetricsInfo.fAscent + in_font->fFontMetricsInfo.fDescent;
	}
	maged_size = TPL_CalcDrawMagValue(self, font_height);
	
	if (in_font->fFontFamily) {
		font_family = TFixedString_Lock(in_font->fFontFamily);
	} else {
		font_family = slim_nil;
	}
	db_font = TFontDatabase_FindFont(PWSFontDatabase(in_brpane->fAWSPane), font_family, &in_font->fFontStyle, (slim_int)in_font->fActualSize, in_font->fCharset);
	SLIM_ASSERT(db_font != slim_nil);

	bind.fDrawMagFontID = PWSFindFont(in_brpane->fAWSPane, db_font, maged_size, font_family, &in_font->fFontStyle, in_font->fCharset);
	if (in_font->fFontFamily) {
		TFixedString_Unlock(in_font->fFontFamily);
	}

	bind.fOriginalFontID = in_font->fAWSFont;
	pix = TSpecList_Append(&self->fDrawMagFontList, &bind);
	if (!pix) {
		PWSForgetFont(in_brpane->fAWSPane, bind.fDrawMagFontID);
	}
	return pix;
}

static void
TPL_DrawMagFontListFinalize(TPL *self)
{
	slim_pix pix;
	TPLDrawMagFontBind bind;

	if (TSpecList_IsEmpty(&self->fDrawMagFontList)) {
		return;
	}

	pix = TSpecList_First(&self->fDrawMagFontList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&self->fDrawMagFontList, pix, &bind);
		PWSForgetFont(TPL_GetBottomPane(self), bind.fDrawMagFontID);
		pix = TSpecList_Next(&self->fDrawMagFontList, pix);
	}
	TSpecList_MakeEmpty(&self->fDrawMagFontList);
}

static slim_bool
TPL_DrawMagFontListInitialize(TPL *self, TBrowserPane *in_brpane)
{
	TPageDepot *depot, *child_depot;
	TPageFont *font;
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TDepotTreeTraverse trav;
	TPageFrameBase *page_frame;
	TNSPlugin *plugin;
	TNSPlugin_Instance *plugin_instance;
	TPageEmbed *embed;
	slim_pix pix;
	slim_int dir;

	depot = &in_brpane->fPageDepot;
	tree = &depot->fTree;

	/* Create the DrawMagFont from the PageFontList. */
	if (!TDepotTree_BeginVisit(tree, depot->fPageFontList, &visit)) {
		return slim_false;
	}
	font = TDepotTree_VisitFirstChild(tree, &visit);
	while (font) { 			
		pix = TPL_AppendDrawMagFont(self, in_brpane, font);
		if (pix == slim_pix_nil) {
			TDepotTree_EndVisit(tree, &visit);
			goto error_exit;
		}
		font = TDepotTree_VisitNext(tree, &visit);
	}
	TDepotTree_EndVisit(tree, &visit);

	/* Create child-pane's DrawMagFont. */
	TDepotTreeTraverse_Initialize(&trav, depot->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, depot->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LockItem(depot, pix);
			if (page_frame->fBrowserPane) {
				if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMESET)) {
					child_depot = TBrowserPane_PageDepot(page_frame->fBrowserPane);
					if (child_depot->fPageFontList != slim_pix_nil) {
						if (!TPL_DrawMagFontListInitialize(self, page_frame->fBrowserPane)) {
							TPageDepot_UnlockItem(depot, pix);
							goto error_exit;
						}
					}
				}
			}
			TPageDepot_UnlockItem(depot, pix);
		}
	}

	/* reset the PLPANE_FLAG_RESIZED_EMBED */
	if (!TDepotTree_BeginVisit(tree, depot->fPageEmbedList, &visit)) {
		goto error_exit;
	}
	plugin = TPageEditor_NSPlugin(TPageDepot_PageEditor(depot));
	embed = TDepotTree_VisitFirstChild(tree, &visit);
	while (embed) {
		if (embed->fPluginPix != slim_pix_nil) {
			plugin_instance = TNSPlugin_LocateItem(plugin, embed->fPluginPix);
			if (plugin_instance->fAWSEmbedWindow) {
				TPLPane_SetResizedEmbed(plugin_instance->fAWSEmbedWindow, slim_false);
			}
			TNSPlugin_UnlocateItem(plugin, embed->fPluginPix);
		}
		embed = TDepotTree_VisitNext(tree, &visit);
	}
	TDepotTree_EndVisit(tree, &visit);
	return slim_true;

error_exit:
	TPL_DrawMagFontListFinalize(self);
	return slim_false;
}

void
TPL_SetDrawMag(TPL *self, slim_int in_numer, slim_int in_denom)
{
	slim_decimal_fixed_point mag_value;
	TPLPlate pane;

	SLIM_ASSERT(in_numer > 0);
	SLIM_ASSERT(in_denom > 0);
	SLIM_ASSERT((in_numer * in_denom) > 0);
	
	mag_value = SLIM_DECIMAL_FIXED_POINT(in_numer, in_denom);

	if (mag_value != self->fDrawMag) {
		self->fDrawMag = mag_value;
		self->fMinScrollAmount = in_denom / slim_gcd(in_numer, in_denom);
		TPL_DrawMagFontListFinalize(self);
		if (TPL_IsEnableDrawMag(self)) {
			pane = TPL_GetRootPane(self);
			if (!TPL_DrawMagFontListInitialize(self, TPLPane_GetBrowserPane(pane))) {
				self->fDrawMag = SLIM_DECIMAL_FIXED_POINT(1, 1);
				self->fMinScrollAmount = 1;
			}
		}
	}
}

void
TPL_SetIgnoreDrawMag(TPL *self, slim_bool in_ignore)
{
	if (!TPL_IsEnableDrawMag(self)) {
		return;
	}
	self->fIgnoreDrawMag = in_ignore;
}

void
TPL_CalcDrawMagRect(TPL *self, TRect *in_rect, TRect *out_rect)
{
	slim_int x1, y1, x2, y2;

	if (!TPL_IsEnableDrawMag(self) || TPL_IgnoreDrawMag(self)) {
		TRect_SetRect(out_rect, in_rect);
		return;
	}
	x1 = TPL_CalcDrawMagValue(self, in_rect->fX);
	y1 = TPL_CalcDrawMagValue(self, in_rect->fY);
	x2 = TPL_CalcDrawMagValue(self, in_rect->fX + in_rect->fWidth);
	y2 = TPL_CalcDrawMagValue(self, in_rect->fY + in_rect->fHeight);
	TRect_SetXYXY(out_rect, x1, y1, x2, y2);
}

void
TPL_CalcDrawMagPoint(TPL *self, slim_int *inout_x, slim_int *inout_y)
{
	if (!TPL_IsEnableDrawMag(self)) {
		return;
	}

	*inout_x = TPL_CalcDrawMagValue(self, *inout_x);
	*inout_y = TPL_CalcDrawMagValue(self, *inout_y);
}

void
TPL_CalcDrawMagFocusOutlineRect(TPL *self, TPLPlate in_pane, TRect *in_rect, TRect *out_rect, slim_int in_size)
{
	TBrowserPane *brpane;
	TFocusMoveInfo focus_info;
	TPageElementInfo elem_info;
	slim_bool image_target;
	TPageFocusTarget *target;
	slim_pix pix;

	if (!TPL_IsEnableDrawMag(self)) {
		TRect_SetRect(out_rect, in_rect);
		return;
	}

	image_target = slim_false;
	brpane = TPLPane_GetBrowserPane(in_pane);
	TBrowser_FocusMoveInfo(TBrowserPane_Browser(brpane), TBrowserPane_BrowserWindow(brpane), &focus_info, 0, 0);
	if (TBrowser_PanePageElementInfoByEventTarget(TBrowserPane_Browser(brpane), brpane, TFocusMoveInfo_FocusedTarget(&focus_info), &elem_info)) {
		if (TPageElementInfo_Type(&elem_info) == SLIM_PAGEELEMINFO_TYPE_IMAGE) {
			image_target = slim_true;		/* <input type='image'>  */
		} else {
			pix = TPageElementInfo_FocusTargetPix(&elem_info);
			target = TPageDepot_LocateItem(&brpane->fPageDepot, pix);
			switch (target->uCommon.fType) {
			case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:	/* for image select mode */
			case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
				image_target = slim_true;
				break;
			case SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET:
				TPageDepot_SyncEventTargetRectOne(&brpane->fPageDepot, pix);
				if (target->uEventTarget.fEventTargetFlag & SLIM_PAGEEVENT_TARGET_HASIMAGE) {
					image_target = slim_true;		/* <a><img></a> */
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
			TPageDepot_UnlocateItem(&brpane->fPageDepot, pix);
		}
		TPageElementInfo_Tidy(&elem_info);
	}

	if (self->fDrawMag < TPL_GetDrawMagDenom(self) || image_target) {
		TRect_SetRect(out_rect, in_rect);
		TRect_Inset(out_rect, -in_size, -in_size);
		TPL_CalcDrawMagRect(self, out_rect, out_rect);
		TRect_Inset(out_rect, in_size, in_size);
	} else {
		TPL_CalcDrawMagRect(self, in_rect, out_rect);
	}
}

slim_int
TPL_CalcDrawDemagValue(TPL *self, slim_int in_val, slim_bool in_ceil)
{
	slim_int val;

	val = in_val * TPL_GetDrawMagDenom(self);
	if (in_ceil && val > 0)
		val += TPL_GetDrawMagNumer(self) - 1;
	if (!in_ceil && val < 0)
		val -= TPL_GetDrawMagNumer(self) - 1;
	val = val / TPL_GetDrawMagNumer(self);
	return val;
}

void
TPL_CalcDrawDemagRect(TPL *self, TRect *in_rect, TRect *out_rect)
{
	slim_int x1, y1, x2, y2;

	if (!TPL_IsEnableDrawMag(self)) {
		TRect_SetRect(out_rect, in_rect);
		return;
	}

	x1 = TPL_CalcDrawDemagValue(self, in_rect->fX, slim_false);
	y1 = TPL_CalcDrawDemagValue(self, in_rect->fY, slim_false);
	x2 = TPL_CalcDrawDemagValue(self, in_rect->fX + in_rect->fWidth, slim_true);
	y2 = TPL_CalcDrawDemagValue(self, in_rect->fY + in_rect->fHeight, slim_true);
	TRect_SetXYXY(out_rect, x1, y1, x2, y2);
}

void
TPL_CalcDrawDemagPoint(TPL *self, slim_int *inout_x, slim_int *inout_y)
{
	if (!TPL_IsEnableDrawMag(self)) {
		return;
	}

	*inout_x = TPL_CalcDrawDemagValue(self, *inout_x, slim_false);
	*inout_y = TPL_CalcDrawDemagValue(self, *inout_y, slim_false);
}

void
TPLPane_ConvertEmbedRectToDrawMagRect(TPLPlate self, TRect *in_r, TRect *out_r)
{
	TPL *pl;
	TRect rect, bound;

	pl = TPLPlate_GetPL(self);
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	SLIM_ASSERT(TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN);
	SLIM_ASSERT(TPL_IsEnableDrawMag(pl));

	TRect_SetRect(&rect, in_r);
	TPLPlate_GetBoundRect(self, &bound);
	TPL_CalcDrawMagRect(pl, &bound, &bound);
	TRect_Offset(&rect, bound.fX, bound.fY);

	TRect_SetRect(out_r, &rect);
}

void
TPLPane_ConvertDrawMagRectToEmbedRect(TPLPlate self, TRect *in_r, TRect *out_r)
{
	TPL *pl;
	TRect rect, bound;

	pl = TPLPlate_GetPL(self);
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));
	SLIM_ASSERT(TPLPane_GetType(self) == PLATE_PANETYPE_EMBEDWIN);
	SLIM_ASSERT(TPL_IsEnableDrawMag(pl));

	TRect_SetRect(&rect, in_r);
	TPLPlate_GetBoundRect(self, &bound);
	TPL_CalcDrawMagRect(pl, &bound, &bound);
	TRect_Offset(&rect, -bound.fX, -bound.fY);

	TRect_SetRect(out_r, &rect);
}

void
TPLPane_ConvertDrawMagPositionToLocal(TPLPlate self, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y)
{
	TPL *pl;
	TRect bound;

	pl = TPLPlate_GetPL(self);
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PANE));

	if (!TPL_IsEnableDrawMag(pl) || (TPLPane_GetType(self) != PLATE_PANETYPE_EMBEDWIN) ||
		!TPLPane_IsResizedEmbed(self)) {
		TPL_CalcDrawDemagPoint(pl, &in_x, &in_y); 
		TPLPane_ConvertPositionToLocal(self, in_x, in_y, out_x, out_y);
		return;
	}
	
	TPLPlate_GetBoundRect(self, &bound);
	TPL_CalcDrawMagRect(pl, &bound, &bound);
	*out_x = in_x - bound.fX;
	*out_y = in_y - bound.fY;
}

slim_bool
TPL_DrawMagResizeEmbed(TPL *self, TPLPlate in_pane, TPLPlate in_embed)
{
	TRect resize_rect;
	TBrowserPane *brpane;
	TNSPlugin *plugin;
	slim_pix instance_pix;

	if ((!TPL_IsEnableDrawMag(self) && !TPLPane_IsResizedEmbed(in_embed))
		|| (TPL_IsEnableDrawMag(self) && TPLPane_IsResizedEmbed(in_embed))) {
		return slim_false;
	}

	brpane = TPLPane_GetBrowserPane(in_pane); 
	plugin = TPageEditor_NSPlugin(&(brpane->fPageLayout.fPageEditor));
	instance_pix = TPLPane_GetPix(in_embed);

	TPLPlate_GetBoundRect(in_embed, &resize_rect);
	TPL_CalcDrawMagRect(self, &resize_rect, &resize_rect);

	TPL_SetIgnoreDrawMag(self, slim_true);
	TNSPlugin_ResizeWindow(plugin, instance_pix, resize_rect.fWidth, resize_rect.fHeight);
	TPL_SetIgnoreDrawMag(self, slim_false);
	return slim_true;
}

slim_bool
TPLPane_DrawMagDisplayScroll(TPLPlate self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TPL *pl;
	TRect base, moved, rect;
	slim_int mod_x, mod_y, dx, dy;

	pl = TPLPlate_GetPL(self);

	if (!TPL_IsEnableDrawMag(pl)) {
		return slim_false;
	}
	
	mod_x = SLIM_ABS(in_dx) % pl->fMinScrollAmount;
	mod_y = SLIM_ABS(in_dy) % pl->fMinScrollAmount;

	if (mod_x == 0 && mod_y == 0 ){
		TPLPane_ConvertRectToGlobal(self, in_r, &rect);
		TPL_CalcDrawMagRect(pl, &rect, &base);
		TRect_SetRect(&moved, &rect);
		TRect_Offset(&moved, in_dx, in_dy);
		TPL_CalcDrawMagRect(pl, &moved, &moved);

		dx = (moved.fX + moved.fWidth) - (base.fX + base.fWidth);
		dy = (moved.fY + moved.fHeight) - (base.fY + base.fHeight);

		PWSCopyArea(TPL_GetBottomPane(pl), in_dc, &base, dx, dy);
		return slim_true;
	}

	PWSInvalRect(self, in_r);
	return slim_true;
}

void
TPWSContext_FindDrawMagFont(TPWSContext *self, TBrowserPane *in_pane, slim_pix in_page_font_pix)
{
	TPageFont *page_font;
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	
	if (!TPL_IsEnableDrawMag(pl)) {
		return;
	}

	page_font = TPageDepot_LockItem(&in_pane->fPageDepot, in_page_font_pix);
	TPL_AppendDrawMagFont(pl, in_pane, page_font);
	TPageDepot_UnlockItem(&in_pane->fPageDepot, in_page_font_pix);
}

void
TPWSContext_ForgetDrawMagFont(TPWSContext *self, TBrowserPane *in_pane, TAWSFont in_font)
{
	TPL *pl;
	TAWSFont font;
	slim_pix pix;
	
	pl = (TPL *)self->fImplementation;
	if (!TPL_IsEnableDrawMag(pl)) {
		return;
	}

	font = TPL_GetDrawMagFont(pl, in_font, &pix);
	if (pix != slim_pix_nil) {
		PWSForgetFont(in_pane->fAWSPane, font);
		TSpecList_Remove(&pl->fDrawMagFontList, pix);
	}
}

slim_bool
TPWSContext_IsEnableDrawMag(TPWSContext *self)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	return TPL_IsEnableDrawMag(pl);
}

void
TPWSContext_SetDrawMag(TPWSContext *self, slim_int in_numer, slim_int in_denom)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	TPL_SetDrawMag(pl, in_numer, in_denom);
}

slim_int
TPWSContext_GetDrawMagNumer(TPWSContext *self)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	return TPL_GetDrawMagNumer(pl);
}

slim_int
TPWSContext_GetDrawMagDenom(TPWSContext *self)
{
	TPL *pl;
	pl = (TPL *)self->fImplementation;
	return TPL_GetDrawMagDenom(pl);
}

void
TPWSContext_ClearRootPaneClipRect(TPWSContext *self)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	TRect_SetXYWH(&(pl->fRootPaneClipRect), 0, 0, 0, 0);
}

SLIM_API void
TPWSContext_CalcDrawMagPoint(TPWSContext *self, slim_int *inout_x, slim_int *inout_y)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	if (!TPL_IsEnableDrawMag(pl)) {
		return;
	}

	*inout_x = TPL_CalcDrawMagValue(pl, *inout_x);
	*inout_y = TPL_CalcDrawMagValue(pl, *inout_y);
}

SLIM_API void
TPWSContext_CalcDrawMagRect(TPWSContext *self, TRect *inout_rect)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	TPL_CalcDrawMagRect(pl, inout_rect, inout_rect);
}

SLIM_API void
TPWSContext_CalcDrawDemagPoint(TPWSContext *self, slim_int *inout_x, slim_int *inout_y)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	if (!TPL_IsEnableDrawMag(pl)) {
		return;
	}

	*inout_x = TPL_CalcDrawDemagValue(pl, *inout_x, slim_false);
	*inout_y = TPL_CalcDrawDemagValue(pl, *inout_y, slim_false);
}

SLIM_API void
TPWSContext_CalcDrawDemagRect(TPWSContext *self, TRect *inout_rect)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	TPL_CalcDrawDemagRect(pl, inout_rect, inout_rect);
}

SLIM_API void
TPWSContext_CalcDrawMagFont(TPWSContext *self, TAWSFont *inout_font)
{
	TPL *pl;
	
	pl = (TPL *)self->fImplementation;
	*inout_font = TPL_GetDrawMagFont(pl, *inout_font, slim_nil);
}

static void
PLPlate_DrawMagAdjustSkinRect(TRect *inout_src_r, TRect *in_dest_r, slim_int in_skin_type)
{
	if (in_dest_r->fHeight > inout_src_r->fHeight) {
		switch (in_skin_type) {
		case PLATE_SKIN_POSITION_NORTH:
		case PLATE_SKIN_POSITION_NORTH_WEST:
		case PLATE_SKIN_POSITION_NORTH_EAST:
			inout_src_r->fHeight = in_dest_r->fHeight;
			break;
		case PLATE_SKIN_POSITION_SOUTH:
		case PLATE_SKIN_POSITION_SOUTH_WEST:
		case PLATE_SKIN_POSITION_SOUTH_EAST:
			inout_src_r->fY -= in_dest_r->fHeight - inout_src_r->fHeight;
			inout_src_r->fHeight = in_dest_r->fHeight;
			break;
		}
	}
	if (in_dest_r->fWidth > inout_src_r->fWidth) {
		switch (in_skin_type) {
		case PLATE_SKIN_POSITION_WEST:
		case PLATE_SKIN_POSITION_NORTH_WEST:
		case PLATE_SKIN_POSITION_SOUTH_WEST:
			inout_src_r->fWidth = in_dest_r->fWidth;
			break;
		case PLATE_SKIN_POSITION_EAST:
		case PLATE_SKIN_POSITION_NORTH_EAST:
		case PLATE_SKIN_POSITION_SOUTH_EAST:
			inout_src_r->fX -= in_dest_r->fWidth - inout_src_r->fWidth;
			inout_src_r->fWidth = in_dest_r->fWidth;
			break;
		}
	}
	if (in_skin_type == PLATE_SKIN_POSITION_CENTER || in_skin_type == PLATE_SKIN_POSITION_SOUTH) {
		if (inout_src_r->fWidth >= 2) {
			inout_src_r->fX += 1;
			inout_src_r->fWidth -= 1;
		}
	}
	if (in_skin_type == PLATE_SKIN_POSITION_CENTER || in_skin_type == PLATE_SKIN_POSITION_EAST) {
		if (inout_src_r->fHeight >= 2) {
			inout_src_r->fY += 1;
			inout_src_r->fHeight -= 1;
		}
	}
}

void
TPLPlate_DrawMagSkinInjectionTilePixelMap(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_dest_r, TRect *in_src_r, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_int in_skin_type)
{
	TWWWPixelMap resized_map;
	TRect dest, src, pixmap_rect;
	slim_bool b;
	TPL *pl;

	pl = TPLPlate_GetPL(self);

	if (in_dest_r->fWidth <= 0 || in_dest_r->fHeight <= 0){
		return;
	}
	if (in_src_r->fWidth <= 0 || in_src_r->fHeight <= 0){
		return;
	}

	TPLPane_ConvertRectToGlobal(self, in_dest_r, &dest);
	TPL_CalcDrawMagRect(pl, &dest, &dest);

	/* The image of Skin is converted based on the origin of the display. */
	TRect_SetXYWH(&pixmap_rect, 0, 0, in_pixmap->fWidth, in_pixmap->fHeight);
	TPL_CalcDrawMagRect(pl, &pixmap_rect, &pixmap_rect);
	TPL_CalcDrawMagRect(pl, in_src_r, &src);

	PLPlate_DrawMagAdjustSkinRect(&src, &dest, in_skin_type);

	if (dest.fWidth <= 0 || dest.fHeight <= 0 || src.fWidth <= 0 || src.fHeight <= 0
		|| pixmap_rect.fWidth <= 0 || pixmap_rect.fHeight <= 0){
		return;
	}

	b = TWWWPixelMap_InitializePartialPixelMap(&resized_map, in_pixmap->fPixelMapType,
				pixmap_rect.fWidth, pixmap_rect.fHeight, &src, in_pixmap);
	if (b) {
		if (resized_map.fHeight > resized_map.fValidLines) {
			resized_map.fHeight = resized_map.fValidLines;
		}
		TRect_Offset0(&src);
		TPLPlate_InjectionTilePixelMapX(TPL_GetBottomPane(pl), in_dc, &resized_map, &dest, &src, in_repeat_x, in_repeat_y);
		TWWWPixelMap_Finalize(&resized_map);
	}
}

static void
TPLPlate_DrawMagBitBltX(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
		slim_int in_src_x, slim_int in_src_y)
{
	TRect r, clip;

	PWSGetRootPaneClipRect(self, in_dc, &clip);
	TPL_CalcDrawMagRect(TPLPlate_GetPL(self), &clip, &clip);

	if (TRect_IntersectRect(in_r, &clip, &r) && !TRect_IsEmpty(&r)) {
		PWSBitBlt(self, in_dc, in_pixmap, &r, in_src_x + r.fX - in_r->fX, in_src_y + r.fY - in_r->fY);
	}
}

slim_bool
TPLPlate_DrawMagBitBlt(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
		slim_int in_src_x, slim_int in_src_y)
{
	TPL *pl;
	TPLPlate hover, bottom_pane;
	TRect dest;

	pl = TPLPlate_GetPL(self);
	SLIM_ASSERT(TPL_IsEnableDrawMag(pl));
	
	bottom_pane = TPL_GetBottomPane(pl);
	hover = TPLPane_GetDrawingHover(bottom_pane);
	if (hover && TPLPlate_IsClassId(hover, PLATE_CLASSID_CURSOR)) {
		TPLPane_ConvertRectToGlobal(self, in_r, &dest);
		TPL_CalcDrawMagRect(pl, &dest, &dest);
		dest.fWidth = in_r->fWidth;
		dest.fHeight = in_r->fHeight;
		TPL_SetIgnoreDrawMag(pl, slim_true);
		PWSBitBlt(bottom_pane, in_dc, in_pixmap, &dest, in_src_x, in_src_y);
		TPL_SetIgnoreDrawMag(pl, slim_false);
		return slim_true;
	}

	return TBrowserPane_DrawMagBitBlt(TPLPane_GetBrowserPane(self), in_dc, in_pixmap, in_pixmap->fPixelMapType, in_r, in_src_x, in_src_y);
}

slim_bool
TBrowserPane_DrawMagBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, slim_int in_to_type, TRect *in_dest_r, slim_int in_src_x, slim_int in_src_y)
{
	TPL *pl;
	TPLPlate pane, bottom_pane;
	TRect pixmap_rect, src, dest;
	TWWWPixelMap resized_map;
	slim_bool b;

	pane = self->fAWSPane;
	pl = TPLPlate_GetPL(pane);
	bottom_pane = TPL_GetBottomPane(pl);
	 
	SLIM_ASSERT(TPL_IsEnableDrawMag(pl));

	if (in_src_x != 0 || in_src_y != 0) {
		TRect_SetXYWH(&src, in_src_x, in_src_y, in_dest_r->fWidth, in_dest_r->fHeight);
		TRect_SetXYWH(&dest, in_dest_r->fX - in_src_x, in_dest_r->fY - in_src_y, in_pixmap->fWidth, in_pixmap->fHeight);
		return TBrowserPane_DrawMagPartialBitBlt(TPLPane_GetBrowserPane(self), in_dc, in_pixmap, in_pixmap->fPixelMapType, &dest, &src);
	}

	TRect_SetRect(&pixmap_rect, in_dest_r);
	TPLPane_ConvertRectToGlobal(pane, &pixmap_rect, &pixmap_rect);

	TPL_CalcDrawMagRect(pl, &pixmap_rect, &pixmap_rect);
	if (pixmap_rect.fWidth <= 0 || pixmap_rect.fHeight <= 0) {
		return slim_true;
	}
	b = TWWWPixelMap_InitializePixelMap(&resized_map, in_to_type, pixmap_rect.fWidth, pixmap_rect.fHeight, in_pixmap);
	if (b) {
		if (resized_map.fHeight > resized_map.fValidLines) {
			resized_map.fHeight = resized_map.fValidLines;
		}
		TPLPlate_DrawMagBitBltX(bottom_pane, in_dc, &resized_map, &pixmap_rect, 0, 0);
		TWWWPixelMap_Finalize(&resized_map);
	}
	return b;
}

slim_bool
TBrowserPane_DrawMagPartialBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, slim_int in_to_type, TRect *in_dest_r, TRect *in_src_r)
{
	TPL *pl;
	TPLPlate pane, bottom_pane;
	TRect pixmap_rect, partial_dest;
	TWWWPixelMap resized_map;
	slim_bool b;

	pane = self->fAWSPane;
	pl = TPLPlate_GetPL(pane);
	bottom_pane = TPL_GetBottomPane(pl);
	 
	SLIM_ASSERT(TPL_IsEnableDrawMag(pl));
	
	TRect_SetRect(&pixmap_rect, in_dest_r);
	TPLPane_ConvertRectToGlobal(pane, &pixmap_rect, &pixmap_rect);

	TRect_SetXYWH(&partial_dest, pixmap_rect.fX + in_src_r->fX,
		pixmap_rect.fY + in_src_r->fY, in_src_r->fWidth, in_src_r->fHeight);
	TPL_CalcDrawMagRect(pl, &partial_dest, &partial_dest);
	TPL_CalcDrawMagRect(pl, &pixmap_rect, &pixmap_rect);

	/* Convert to the internal coordinate of the Image. */
	TRect_Offset(&partial_dest, -pixmap_rect.fX, -pixmap_rect.fY);
	if (pixmap_rect.fWidth <= 0 || pixmap_rect.fHeight <= 0 ||
		partial_dest.fWidth <= 0 || partial_dest.fHeight <= 0) {
		return slim_true;
	}
	b = TWWWPixelMap_InitializePartialPixelMap(&resized_map, in_to_type,
			pixmap_rect.fWidth, pixmap_rect.fHeight, &partial_dest, in_pixmap);
	if (b) {
		if (resized_map.fHeight > resized_map.fValidLines) {
			resized_map.fHeight = resized_map.fValidLines;
		}
		/* Convert to the display coordinate of the Bottom Pane. */
		TRect_Offset(&partial_dest, pixmap_rect.fX, pixmap_rect.fY);
		TPLPlate_DrawMagBitBltX(bottom_pane, in_dc, &resized_map, &partial_dest, 0, 0);
		TWWWPixelMap_Finalize(&resized_map);
	}	
	return b;
}

/*
 * This function is the TPageDepot_DrawTilePixelMap(slim_depot_image.c) for the DrawMag. 
 * - Copied from the TPageDepot_DrawTilePixelMap, and replaced the TBrowserPane_AWSBitBlt to the TPLPlate_DrawMagBitBltX.
 */
static void
TPLPlate_DrawMagTilePixelMap(TPLPlate self, TAWSDrawContext in_awsdc, TWWWPixelMap *in_pixmap,
							TRect *in_r, slim_int in_pos_x, slim_int in_pos_y,
							slim_int in_full_width, slim_int in_full_height,
							slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, rr;
	slim_int right, bottom;

	right = in_r->fX + in_r->fWidth;
	bottom = in_r->fY + in_r->fHeight;
	r.fWidth  = in_pixmap->fWidth;
	r.fHeight = in_pixmap->fHeight;
	if (r.fHeight > in_pixmap->fValidLines)
		r.fHeight = in_pixmap->fValidLines;
	for (r.fY = in_r->fY + in_pos_y; r.fY < bottom; r.fY += in_full_height) {
		for (r.fX = in_r->fX + in_pos_x; r.fX < right; r.fX += in_full_width) {
			if (TRect_IntersectRect(&r, in_r, &rr))
				TPLPlate_DrawMagBitBltX(self, in_awsdc, in_pixmap, &rr, rr.fX - r.fX, rr.fY - r.fY);
			if (!in_repeat_x)
				break;
		}
		if (!in_repeat_y)
			break;
	}
}

void
TPLPlate_DrawMagTilePixelMapX(TPLPlate self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
		slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, clip;

	PWSGetRootPaneClipRect(self, in_dc, &clip);
	TPL_CalcDrawMagRect(TPLPlate_GetPL(self), &clip, &clip);

	if (TRect_IntersectRect(in_r, &clip, &r) && !TRect_IsEmpty(&r)) {
		PWSTilePixelMap(self, in_dc, in_pixmap, &r,
			in_pos_x - r.fX + in_r->fX, in_pos_y - r.fY + in_r->fY, in_repeat_x, in_repeat_y);
	}
}

slim_bool
TBrowserPane_DrawMagTilePixelMap(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
		slim_int in_to_type, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y,
		slim_int in_image_width, slim_int in_image_height, TRect *in_src_r)
{
	TPL *pl;
	TPLPlate pane, bottom_pane;
	slim_int pos_x, pos_y, over;
	TRect pixmap_rect, rect, dest, src;
	TWWWPixelMap resized_map;
	slim_bool b;

	pane = self->fAWSPane;
	pl = TPLPlate_GetPL(pane);
	bottom_pane = TPL_GetBottomPane(pl);
	
	if (!TPL_IsEnableDrawMag(pl)) {
		return slim_false;
	}

	TPLPane_ConvertRectToGlobal(pane, in_r, &rect);
	if (in_image_width > 0 || in_image_height > 0) {
		TRect_SetXYWH(&pixmap_rect, rect.fX + in_pos_x, rect.fY + in_pos_y, in_image_width, in_image_height);
	} else {
		TRect_SetXYWH(&pixmap_rect, rect.fX + in_pos_x, rect.fY + in_pos_y, in_pixmap->fWidth, in_pixmap->fHeight);
	}
	
	TPL_CalcDrawMagRect(pl, &pixmap_rect, &pixmap_rect);
	if (pixmap_rect.fWidth <= 0 || pixmap_rect.fHeight <= 0 ) {
		return slim_true;
	}
	TPL_CalcDrawMagRect(pl, &rect, &dest);

	if (in_src_r) {
		TRect_SetXYWH(&src, rect.fX + in_src_r->fX + in_pos_x, 
			rect.fY + in_src_r->fY + in_pos_y, in_src_r->fWidth, in_src_r->fHeight);
		TPL_CalcDrawMagRect(pl, &src, &src);
		/* These variables are calculated according to the calling argument of TPageDepot_DrawTilePixelMap(slim_depot_image.c). */
		pos_x = src.fX - dest.fX;
		pos_y = src.fY - dest.fY;
		TRect_Offset(&src, -pixmap_rect.fX, -pixmap_rect.fY);
		if (src.fWidth <= 0 || src.fHeight <= 0) {
			return slim_true;
		}
		b = TWWWPixelMap_InitializePartialPixelMap(&resized_map, in_pixmap->fPixelMapType, pixmap_rect.fWidth, pixmap_rect.fHeight, &src, in_pixmap);
		if (b) {
			if (resized_map.fHeight > resized_map.fValidLines) {
				resized_map.fHeight = resized_map.fValidLines;
			}
			TPLPlate_DrawMagTilePixelMap(bottom_pane, in_dc, &resized_map, &dest, pos_x, pos_y,
				pixmap_rect.fWidth, pixmap_rect.fHeight, in_repeat_x, in_repeat_y);
			TWWWPixelMap_Finalize(&resized_map);
		}
		return b;
	}

	if ((pixmap_rect.fWidth > dest.fWidth || pixmap_rect.fHeight > dest.fHeight)
		&& !in_repeat_x && !in_repeat_y) {
		/* case of the partial use in the large pixelmap. */
		src.fWidth = SLIM_MIN(pixmap_rect.fWidth, dest.fWidth);
		src.fHeight = SLIM_MIN(pixmap_rect.fHeight, dest.fHeight);

		pos_x = dest.fX - pixmap_rect.fX;
		pos_y = dest.fY - pixmap_rect.fY;

		/* Adjust the starting position of draw and source. */
		if (pos_x >= 0) {
			src.fX = pos_x % pixmap_rect.fWidth;
			pos_x = 0;
		} else {
			src.fX = 0;
			pos_x = SLIM_ABS(pos_x) % pixmap_rect.fWidth;
		}
		if (pos_y >= 0 ) {
			src.fY = pos_y % pixmap_rect.fHeight;
			pos_y = 0;
		} else {
			src.fY = 0;
			pos_y = SLIM_ABS(pos_y) % pixmap_rect.fHeight;
		}
		
		/* Adjust the source size into the range of the pixelmap's size. */
		over = (src.fX + src.fWidth) - pixmap_rect.fWidth;
		if (over > 0) {
			src.fWidth -= over;
		}
		over = (src.fY + src.fHeight) - pixmap_rect.fHeight;
		if (over > 0) {
			src.fHeight -= over;
		}

		if (src.fWidth <= 0 || src.fHeight <= 0) {
			return slim_true;
		}
		b = TWWWPixelMap_InitializePartialPixelMap(&resized_map, in_pixmap->fPixelMapType, pixmap_rect.fWidth, pixmap_rect.fHeight, &src, in_pixmap);
		if (b) {
			if (resized_map.fHeight > resized_map.fValidLines) {
				resized_map.fHeight = resized_map.fValidLines;
			}
			TPLPlate_DrawMagTilePixelMapX(bottom_pane, in_dc, &resized_map, &dest, pos_x, pos_y, in_repeat_x, in_repeat_y); 
			TWWWPixelMap_Finalize(&resized_map);
		}
		return b;
	}	

	b = TWWWPixelMap_InitializePixelMap(&resized_map, in_to_type, pixmap_rect.fWidth, pixmap_rect.fHeight, in_pixmap);
	if (b) {
		if (resized_map.fHeight > resized_map.fValidLines) {
			resized_map.fHeight = resized_map.fValidLines;
		}
		pos_x = pixmap_rect.fX - dest.fX;
		pos_y = pixmap_rect.fY - dest.fY;

		TPLPlate_DrawMagTilePixelMapX(bottom_pane, in_dc, &resized_map, &dest, pos_x, pos_y, in_repeat_x, in_repeat_y);
		TWWWPixelMap_Finalize(&resized_map);
	}
	return b;
}

#endif
