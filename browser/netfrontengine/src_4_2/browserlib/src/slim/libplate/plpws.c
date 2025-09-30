/*
	plpws.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PWS_ISNATIVE(p) (TPLPlate_IsNative(((TPLPlate)(p))))
#define PWS_GETNATIVEPANE(p) ((TAWSPane)TPLPlate_GetNative(((TPLPlate)(p))))
#define PWS_GETNATIVEROOT(p) (PWS_GETNATIVEPANE(PWS_GETROOTPANE((p))))
#define PWS_GETROOTPANE(p) ((TAWSPane)TPLPane_GetRoot(((TPLPlate)(p))))
#define PWS_GETNATIVECONTROL(p) ((TAWSControl)TPLPlate_GetNative(((TPLPlate)(p))))
#define PWS_GETNATIVESPLITTER(p) ((TAWSSplitter)TPLPlate_GetNative(((TPLPlate)(p))))
#define PWS_GETNATIVEEMBED(p) ((TAWSEmbedWindow)TPLPlate_GetNative(((TPLPlate)(p))))
#define PWS_GETPL(p) (TPLPlate_GetPL((TPLPlate)(p)))
#define PWS_GETGLOBAL(p) ((TPLGlobal *)TPLPlate_GetPL((TPLPlate)(p))->fGlobal->fImplementation)
#define PWS_GETIF(p) (PWS_GETGLOBAL((p))->fPWSInterface[TPLPane_GetDevice((p))])
#define PWS_GETEMBEDIF(p) (PWS_GETPL((p))->fGlobal->fPWSEmbedInterface[TPLPane_GetDevice((p))])
#define PWS_ISOFFSCREENMODE(p) (PWS_GETPL((p))->fOffScreenMode)
#define PWS_GETOFFSCREENIF(p) (PWS_GETGLOBAL((p))->fPWSOffScreenInterface[TPLPane_GetDevice((p))])

#define PWS_DRAWROOT(x) ((!(TPLPlate_GetPL(in_pane))->fExclusiveMode)?(x):(void)0)
#define PWS_SELECTPANE(x) (TPL_GetSelectedPane(TPLPlate_GetPL((x))))

#ifdef SLIM_CONFIG_USE_OFFSCREEN
#define PWS_OFF(x) ((!TPLPane_IsDrawingHover(in_pane))?(x):(void)0)
#else
#define PWS_OFF(x)
#endif

typedef slim_object TPWSOffScreenContext;

struct iTPWSOffScreenContext_ {
	TPWSOffScreen fOffScreen;
	TAWSDrawContext fParentDC;
	slim_bool fParentOffScreenMode;
	TRect fRect;
	slim_int fOffsetX;
	slim_int fOffsetY;
};
typedef struct iTPWSOffScreenContext_ iTPWSOffScreenContext;

static TPWSOffScreen PWSOffScreen_GetOffScreen(TAWSPane in_pane, slim_int in_width, slim_int in_height);
static void TPWSOffScreen_ReleaseOffScreen(TPWSOffScreen self);
/*static void TPWSOffScreen_DrawText(TPWSOffScreen self, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info);*/
static void TPWSOffScreen_DrawText(TPWSOffScreen self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode);
static void TPWSOffScreen_FillRect(TPWSOffScreen self, TRect *in_r, TColor in_color);
static void TPWSOffScreen_BitBlt(TPWSOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y);
static void TPWSOffScreen_AlphaBlendOffScreen(TPWSOffScreen self, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);
static void TPWSOffScreen_TilePixelMap(TPWSOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);
static void TPWSOffScreen_DrawBorder(TPWSOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type);
static void TPWSOffScreen_GetClipRect(TPWSOffScreen self, TRect *out_r);
static void TPWSOffScreen_SetClipRect(TPWSOffScreen self, TRect *in_r);
static void TPWSOffScreen_DrawFocusOutline(TPWSOffScreen self, TRect *in_r, slim_int in_size);
static void TPWSOffScreen_DrawSymbolMarker(TPWSOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color);
static void PWSAlphaBlendOffScreen(TAWSPane in_pane, TAWSDrawContext in_dc, slim_object in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha);

SLIM_PRIVATE SLIM_ROM TPWSOffScreenInterface cSlim_PWSOffScreenInterface = {
	PWSOffScreen_GetOffScreen,
	TPWSOffScreen_ReleaseOffScreen,
	TPWSOffScreen_DrawText,
	TPWSOffScreen_FillRect,
	TPWSOffScreen_BitBlt,
	TPWSOffScreen_AlphaBlendOffScreen,
	TPWSOffScreen_TilePixelMap,
	TPWSOffScreen_DrawBorder,
	TPWSOffScreen_GetClipRect,
	TPWSOffScreen_SetClipRect,
	TPWSOffScreen_DrawFocusOutline,
	TPWSOffScreen_DrawSymbolMarker
};

/* -- PWS API */

/* - browser global context */
#ifdef ENABLE_DISPLAY_DRAWING_RECT
static void
nf3_pws_InvalRect(TAWSPane in_pane, TRect *in_r)
{
	TAWSPane pane;
	TRect rect;
	
	if (TPLPlate_IsNative(in_pane)) {
		pane = (TAWSPane)TPLPlate_GetNative(in_pane);
		TRect_SetRect(&rect, in_r);
	} else {
		pane = (TAWSPane)TPLPlate_GetNative(TPLPane_GetRoot(in_pane));
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
	}
	(PWS_GETIF(in_pane)->fInvalRectProc)(pane, &rect);

	PWSInvalRect(in_pane, in_r);
}
#endif

SLIM_API slim_bool
TPWSGlobalContext_Initialize(TPWSGlobalContext *self, TBrowser *inout_browser)
{
	TPLGlobal *global;

	global = slim_memory_alloc(sizeof(TPLGlobal));
	if (!global){
		return slim_false;
	}

	self->fImplementation = (slim_opaque)global;
	if (!TPLGlobal_Initialize((TPLGlobal *)self->fImplementation, inout_browser, self)) {
		slim_memory_free(global);
		self->fImplementation = slim_nil;
		return slim_false;
	}
	return slim_true;
}

SLIM_API void
TPWSGlobalContext_Finalize(TPWSGlobalContext *self)
{
	TPLGlobal_Finalize((TPLGlobal *)self->fImplementation);
	slim_memory_free(self->fImplementation);
}

SLIM_API void
TPWSGlobalContext_SetPWSInterfaceX(TPWSGlobalContext *self, slim_int in_dev, TPWSInterface *in_pws, TPWSEmbedInterface *in_pwsembed, TPWSOffScreenInterface *in_pwsoffscreen)
{
	TPLGlobal_SetPWSInterfaceX((TPLGlobal *)self->fImplementation, in_dev, in_pws, in_pwsembed, in_pwsoffscreen ? in_pwsoffscreen : (TPWSOffScreenInterface *)&cSlim_PWSOffScreenInterface);
}

SLIM_API void
TPWSGlobalContext_SetPWSInterface(TPWSGlobalContext *self, TPWSInterface *in_pws, TPWSEmbedInterface *in_pwsembed, TPWSOffScreenInterface *in_pwsoffscreen)
{
	TPLGlobal_SetPWSInterface((TPLGlobal *)self->fImplementation, in_pws, in_pwsembed, in_pwsoffscreen ? in_pwsoffscreen : (TPWSOffScreenInterface *)&cSlim_PWSOffScreenInterface);
}

SLIM_API void
TPWSGlobalContext_BindInterfaceX(TPWSGlobalContext *self, slim_int in_dev)
{
	TPLGlobal_BindInterfaceX((TPLGlobal *)self->fImplementation, in_dev);
}

SLIM_API void
TPWSGlobalContext_BindInterface(TPWSGlobalContext *self)
{
	TPLGlobal_BindInterface((TPLGlobal *)self->fImplementation);
}

SLIM_API void
TPWSGlobalContext_SetUserData(TPWSGlobalContext *self, slim_opaque in_userdata)
{
	TPLGlobal_SetUserData((TPLGlobal *)self->fImplementation, in_userdata);
}

SLIM_API slim_opaque
TPWSGlobalContext_GetUserData(TPWSGlobalContext *self)
{
	return TPLGlobal_GetUserData((TPLGlobal *)self->fImplementation);
}

/* - browser window local context */

SLIM_API slim_bool
TPWSContext_Initialize(TPWSContext *self, TBrowser *in_browser, TBrowserWindow *inout_browser_window)
{
	TPL *pl;

	pl = slim_memory_alloc(sizeof(TPL));
	if (!pl){
		return slim_false;
	}

	self->fImplementation = (slim_opaque)pl;
	if (!TPL_Initialize((TPL *)self->fImplementation, in_browser, inout_browser_window)) {
		slim_memory_free(pl);
		self->fImplementation = slim_nil;
		return slim_false;
	}
	return slim_true;
}

SLIM_API void
TPWSContext_Finalize(TPWSContext *self)
{
	TPL_Finalize((TPL *)self->fImplementation);
	slim_memory_free(self->fImplementation);
}

SLIM_API void
TPWSContext_SetUserData(TPWSContext *self, slim_opaque in_userdata)
{
	TPL_SetUserData((TPL *)self->fImplementation, in_userdata);
}

SLIM_API slim_opaque
TPWSContext_GetUserData(TPWSContext *self)
{
	return TPL_GetUserData((TPL *)self->fImplementation);
}

SLIM_API TAWSPane
TPWSContext_GetPWSPaneByXY(TPWSContext *self, slim_int in_x, slim_int in_y)
{
	TPL *pl;
	TPLPlate pane, target, selected_pane;

	pl = (TPL *)self->fImplementation;

	selected_pane = TPL_GetSelectedPane(pl);
	if (selected_pane){
		pane = selected_pane;
	}else{
		pane = TPL_GetRootPane(pl);
	}

	TPL_CalcDrawDemagPoint(pl, &in_x, &in_y);
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	target = TPLPane_GetNestedTargetByXY(pane, in_x, in_y, slim_false);
#else
	target = TPLPane_GetNestedTargetByXY(pane, in_x, in_y);
#endif
	if (target) {
		if (!TPLPlate_IsPane(target)) {
			pane = TPLPlate_GetParent(target);
		} else {
			if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN){
				pane = TPLPlate_GetParent(target);
			} else {
				pane = target;
			}
		}
	}
	return (TAWSPane)pane;
}

void
TPWSContext_NotifyPaneResize(TPWSContext *self, TBrowserWindow *in_browser_window, TBrowserPane *in_browser_pane)
{
	TPL_NotifyPaneResize((TPL *)self->fImplementation, in_browser_window, in_browser_pane);
}

void
TPWSContext_NotifyPaneRevalidate(TPWSContext *self, TBrowserWindow *in_browser_window, TBrowserPane *in_browser_pane)
{
	TPL_NotifyPaneRevalidate((TPL *)self->fImplementation, in_browser_window, in_browser_pane);
}

void
TPWSContext_NotifyPaneInvalRect(TPWSContext *self, TBrowserPane *in_browser_pane, TRect *in_r)
{
	TPL_NotifyPaneInvalRect((TPL *)self->fImplementation, in_browser_pane, in_r);
}

SLIM_API void
TPWSContext_NotifyUpdate(TPWSContext *self)
{
	TPL_NotifyUpdate((TPL *)self->fImplementation);
}

/* - preference set */

SLIM_API void
TPWSPrefSet_Initialize(TPWSPrefSet *self)
{
	TPLPrefSet_Initialize(self);
}

SLIM_API void
TPWSPrefSet_Finalize(TPWSPrefSet *self)
{
	TPLPrefSet_Finalize(self);
}

SLIM_API void
TPWSGlobalContext_SetPref(TPWSGlobalContext *self, TPWSPrefSet *in_set)
{
	TPLGlobal_SetPref((TPLGlobal *)self->fImplementation, in_set);
}

SLIM_API void
TPWSPrefSet_SetFocusPaneOutline(TPWSPrefSet *self, slim_int in_width, TColor in_color, slim_int in_style)
{
	TPLPrefSet_SetFocusPaneOutline(self, in_width, in_color, in_style);
}

SLIM_API void
TPWSPrefSet_SetPaneScrollBarWidth(TPWSPrefSet *self, slim_int in_width)
{
	TPLPrefSet_SetPaneScrollBarWidth(self, in_width);
}

SLIM_API void
TPWSPrefSet_SetInsidePaneScrollBarWidth(TPWSPrefSet *self, slim_int in_width)
{
	TPLPrefSet_SetInsidePaneScrollBarWidth(self, in_width);
}

SLIM_API void
TPWSPrefSet_TextControl_SetLengthLimit(TPWSPrefSet *self, slim_int in_limit)
{
	TPLPrefSet_TextControl_SetLengthLimit(self, in_limit);
}

SLIM_API void
TPWSPrefSet_TextControl_SetCharsLimit(TPWSPrefSet *self, slim_int in_limit)
{
	TPLPrefSet_TextControl_SetCharsLimit(self, in_limit);
}

SLIM_API void
TPWSPrefSet_ListControl_SetSkipOptGroupLabel(TPWSPrefSet *self, slim_bool in_skip_optlabel)
{
	TPLPrefSet_ListControl_SetSkipOptGroupLabel(self, in_skip_optlabel);
}

SLIM_API void
TPWSPrefSet_ListControl_SetTextFoldingLimit(TPWSPrefSet *self, slim_int in_limit)
{
	TPLPrefSet_ListControl_SetTextFoldingLimit(self, in_limit);
}

SLIM_API void
TPWSPrefSet_ListControl_SetSkipDisabled(TPWSPrefSet *self, slim_bool in_skip_disabled)
{
	TPLPrefSet_ListControl_SetSkipDisabled(self, in_skip_disabled);
}

SLIM_API void
TPWSPrefSet_FileSelectControl_SetButtonLabel(TPWSPrefSet *self, TString in_text)
{
	TPLPrefSet_FileSelectControl_SetButtonLabel(self, in_text);
}

SLIM_API void
TPWSPrefSet_SetOffScreenFontMinSizeThreshold(TPWSPrefSet *self, slim_int in_limit)
{
	TPLPrefSet_SetOffScreenFontMinSizeThreshold(self, in_limit);
}

/* - pane */

SLIM_API slim_bool
TPWSPane_IsFocusedPane(TAWSPane self)
{
	TBrowserPane *bp;
	TBrowserPane *focused;
	TBrowserWindow *bw;

	bp = TPLPane_GetBrowserPane((TPLPlate)self);
	bw = TBrowserPane_BrowserWindow(bp);
	focused = TBrowserWindow_FocusedPane(bw);

#ifdef ASE_SLIM_CONFIG_USE_PATCH_1
	if (focused != 0)
		return ((self == TBrowserPane_AWSPane(focused)) ? (slim_true) : (slim_false));
	else
		return slim_false;
#else
		return ((self == TBrowserPane_AWSPane(focused)) ? (slim_true) : (slim_false));
#endif
	
}

SLIM_API TAWSPane
TPWSPane_GetNative(TAWSPane self)
{
	if (PWS_ISNATIVE(self)){
		return PWS_GETNATIVEPANE(self);
	}else{
		return slim_nil;
	}
}

SLIM_API TBrowserPane *
TPWSPane_GetBrowserPane(TAWSPane self)
{
	TBrowserPane *bp;

	bp = TPLPane_GetBrowserPane((TPLPlate)self);
	return bp;
}

SLIM_API TAWSSplitter
TPWSSplitter_GetNative(TAWSSplitter in_splitter)
{
	if (PWS_ISNATIVE(in_splitter)){
		return PWS_GETNATIVESPLITTER(in_splitter);
	}else{
		return slim_nil;
	}
}

SLIM_API TAWSPane
TPWSPane_GetRootPane(TAWSPane self)
{
	return (TAWSPane)TPLPane_GetRoot((TPLPlate)self);
}

SLIM_API void
TPWSPane_GetPosition(TAWSPane self, slim_int *out_x, slim_int *out_y)
{
	TRect rect;
	TPLPlate_GetBoundRect((TPLPlate)self, &rect);
	*out_x = rect.fX;
	*out_y = rect.fY;
}

SLIM_API void
TPWSPane_GetGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height)
{
	TRect rect;
	TPLPlate_GetBoundRect((TPLPlate)self, &rect);
	*out_width = rect.fWidth;
	*out_height = rect.fHeight;
}

SLIM_API void
TPWSPane_GetRect(TAWSPane self, TRect *out_r)
{
	TPLPlate_GetBoundRect((TPLPlate)self, out_r);
}

SLIM_API void
TPWSPane_GetContentPosition(TAWSPane self, slim_int *out_x, slim_int *out_y)
{
	TRect rect;

	TPLPlate_GetContentRect((TPLPlate)self, &rect);
	*out_x = rect.fX;
	*out_y = rect.fY;
}

SLIM_API void
TPWSPane_GetContentGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height)
{
	TRect rect;
	TPLPlate_GetContentRect((TPLPlate)self, &rect);
	*out_width = rect.fWidth;
	*out_height = rect.fHeight;
}

SLIM_API void
TPWSPane_GetContentRect(TAWSPane self, TRect *out_r)
{
	TPLPlate_GetContentRect((TPLPlate)self, out_r);
}

SLIM_API void
TPWSPane_GetViewPosition(TAWSPane self, slim_int *out_x, slim_int *out_y)
{
	TRect rect;
	TPLPane_GetViewRect((TPLPlate)self, &rect);
	*out_x = rect.fX;
	*out_y = rect.fY;
}

SLIM_API void
TPWSPane_GetViewGeometry(TAWSPane self, slim_int *out_width, slim_int *out_height)
{
	TRect rect;
	TPLPane_GetViewRect((TPLPlate)self, &rect);
	*out_width = rect.fWidth;
	*out_height = rect.fHeight;
}

SLIM_API void
TPWSPane_GetViewRect(TAWSPane self, TRect *out_r)
{
	TPLPane_GetViewRect((TPLPlate)self, out_r);
}

/* - control */

SLIM_API void
TPWSControl_GetControlInfo(TAWSControl self, TAWSControlInfo *out_info)
{
	TPLPlate_GetControlInfo(self, out_info);
}

SLIM_API slim_bool
TPWSControl_IsEditing(TAWSControl self)
{
	TPLClassId cls_id;

	cls_id = TPLPlate_GetClassId(self);
	switch (cls_id){
	case PLATE_CLASSID_TEXT:
		return TPLText_IsEditing(self);
		break;
	case PLATE_CLASSID_LIST:
		return TPLList_IsEditing(self);
		break;
	case PLATE_CLASSID_CHOICE:
		return TPLChoice_IsEditing(self);
		break;
	case PLATE_CLASSID_FILESELECT:
		return TPLFileSelect_IsEditing(self);
		break;
	}

	return slim_false;
}

SLIM_API void
TPWSControl_SetEditing(TAWSControl self, slim_bool in_editing)
{
	TPLClassId cls_id;

	cls_id = TPLPlate_GetClassId(self);
	switch (cls_id){
	case PLATE_CLASSID_TEXT:
		TPLText_SetEditing(self, in_editing);
		break;
	case PLATE_CLASSID_LIST:
		TPLList_SetEditing(self, in_editing);
		break;
	case PLATE_CLASSID_CHOICE:
		TPLChoice_SetEditing(self, in_editing);
		break;
	case PLATE_CLASSID_FILESELECT:
		TPLFileSelect_SetEditing(self, in_editing);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

SLIM_API slim_pix
TPWSControl_GetPix(TAWSControl self)
{
	return TPLPlate_GetPix(self);
}

SLIM_API void
TPWSControl_GetPosition(TAWSControl self, slim_int *out_x, slim_int *out_y)
{
	TRect rect, out_rect;
	TPLPlate pane;

	TPLPlate_GetBoundRect(self, &rect);

	pane = TPLPlate_GetParent(self);
	if (!PWS_ISNATIVE(pane)){
		TPLPane_ConvertRectToGlobal(pane, &rect, &out_rect);
		*out_x = out_rect.fX;
		*out_y = out_rect.fY;
	}
	else{
		*out_x = rect.fX;
		*out_y = rect.fY;
	}
}

SLIM_API void
TPWSControl_GetGeometry(TAWSControl self, slim_int *out_width, slim_int *out_height)
{
	TRect rect;
	TPLPlate_GetBoundRect(self, &rect);
	*out_width = rect.fWidth;
	*out_height = rect.fHeight;
}

SLIM_API void
TPWSControl_GetRect(TAWSControl self, TRect *out_r)
{
	TRect rect;
	TPLPlate pane;

	TPLPlate_GetBoundRect((TPLPlate)self, &rect);

	pane = TPLPlate_GetParent((TPLPlate)self);
	if (!PWS_ISNATIVE(pane)){
		TPLPane_ConvertRectToGlobal(pane, &rect, out_r);
	}
	else{
		TRect_SetRect(out_r, &rect);
	}
}

SLIM_API TAWSPane
TPWSControl_GetParent(TAWSControl self)
{
	return (TAWSPane)TPLPlate_GetParent(self);
}

SLIM_API TBrowserPane *
TPWSControl_GetBrowserPane(TAWSControl self)
{
	TPLPlate pane;

	SLIM_ASSERT(TPLPlate_IsCompo(self));

	pane = TPLPlate_GetParent(self);
	if (pane){
		return TPLPane_GetBrowserPane(pane);
	}else{
		return slim_nil;
	}
}

SLIM_API void
TPWSControl_CalcDrawColorsDefaultProc(TAWSControl self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TPLClassId cls_id;

	cls_id = TPLPlate_GetClassId(self);
	switch (cls_id){
	case PLATE_CLASSID_BUTTON:
		TPLButton_CalcDrawColorsDefaultProc(self, out_colors, in_status);
		break;
	case PLATE_CLASSID_CHECK:
		TPLCheck_CalcDrawColorsDefaultProc(self, out_colors, in_status);
		break;
	case PLATE_CLASSID_CHOICE:
		TPLChoice_CalcDrawColorsDefaultProc(self, out_colors, in_status);
		break;
	case PLATE_CLASSID_LIST:
		TPLList_Common_CalcDrawColorsDefaultProc(self, out_colors, in_status);
		break;
	case PLATE_CLASSID_TEXT:
		TPLText_CalcDrawColorsDefaultProc(self, out_colors, in_status);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

SLIM_API void
TPWSGlobalContext_TextControl_SetEnterProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	TPLGlobal_SetTextCompoEnterProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void
TPWSGlobalContext_TextControl_SetLeaveProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	TPLGlobal_SetTextCompoLeaveProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API slim_bool
TPWSTextControl_SetText(TAWSControl self, TString in_str)
{
	return TPLText_SetText(self, in_str);
}

SLIM_API TString
TPWSTextControl_GetText(TAWSControl self)
{
	return TPLText_GetText(self);
}

SLIM_API void
TPWSTextControl_SetCaretPos(TAWSControl self, slim_int in_pos)
{
	TPLText_SetCaretPos(self, in_pos);
}

SLIM_API void
TPWSTextControl_SetSelect(TAWSControl self, slim_int in_pos, slim_int in_len)
{
	TPLText_SetSelect(self, in_pos, in_len);
}

SLIM_API void
TPWSTextControl_GetSelect(TAWSControl self, slim_int *out_pos, slim_int *out_len)
{
	TPLText_GetSelect(self, out_pos, out_len);
}

SLIM_API slim_bool
TPWSTextControl_InsertText(TAWSControl self, TString in_str)
{
	return TPLText_InsertText(self, in_str);
}

SLIM_API void
TPWSTextControl_SetLimit(TAWSControl self, slim_int in_limit)
{
	TPLText_SetBytesLimit(self, in_limit);
}

SLIM_API slim_int
TPWSTextControl_GetLimit(TAWSControl self)
{
	return TPLText_GetBytesLimit(self);
}

SLIM_API void
TPWSGlobalContext_FileSelectControl_SetEnterProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	TPLGlobal_SetFileSelectCompoEnterProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void
TPWSGlobalContext_FileSelectControl_SetLeaveProc(TPWSGlobalContext *self, slim_bool (*in_callback)(TAWSControl in_control, slim_opaque in_arg), slim_opaque in_setarg)
{
	TPLGlobal_SetFileSelectCompoLeaveProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void
TPWSGlobalContext_FileSelectControl_SetQueryNameProc(TPWSGlobalContext *self, TString (*in_callback)(TAWSControl in_control, TString in_fullpath, slim_opaque in_arg), slim_opaque in_setarg)
{
	TPLGlobal_SetFileSelectCompoQueryNameProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void
TPWSGlobalContext_SetNotifyControlProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyEnterControlProc in_callback, slim_opaque in_setarg)
{
	TPLGlobal_SetNotifyEnterControlProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void
TPWSGlobalContext_GetNotifyControlProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyEnterControlProc *out_callback, slim_opaque *out_arg)
{
	TPLGlobal_GetNotifyEnterControlProc((TPLGlobal *)self->fImplementation, out_callback, out_arg);
}

SLIM_API void 
TPWSGlobalContext_SetNotifyControlUpdateFocusProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyControlUpdateFocusProc in_callback, slim_opaque in_setarg)
{
	TPLGlobal_SetNotifyControlUpdateFocusProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void 
TPWSGlobalContext_GetNotifyControlUpdateFocusProc(TPWSGlobalContext *self, TPLGlobalContext_NotifyControlUpdateFocusProc *out_callback, slim_opaque *out_arg)
{
	TPLGlobal_GetNotifyControlUpdateFocusProc((TPLGlobal *)self->fImplementation, out_callback, out_arg);
}

SLIM_API void
TPWSGlobalContext_SetDrawTextToOffScreenProc(TPWSGlobalContext *self, TPWSGlobalContext_DrawTextToOffScreenProc in_callback)
{
	TPLGlobal_SetDrawTextToOffScreenProc((TPLGlobal *)self->fImplementation, in_callback);
}

SLIM_API void
TPWSGlobalContext_SetCalcDrawColorsProc(TPWSGlobalContext *self, TPWSGlobalContext_CalcDrawColorsProc in_callback, slim_opaque in_setarg)
{
	TPLGlobal_SetCalcDrawColorsProc((TPLGlobal *)self->fImplementation, in_callback, in_setarg);
}

SLIM_API void 
TPWSGlobalContext_GetCalcDrawColorsProc(TPWSGlobalContext *self, TPWSGlobalContext_CalcDrawColorsProc *out_callback, slim_opaque *out_arg)
{
	TPLGlobal_GetCalcDrawColorsProc((TPLGlobal *)self->fImplementation, out_callback, out_arg);
}

SLIM_API slim_bool
TPWSFileSelectControl_SetFullPath(TAWSControl self, TString in_fullpath)
{
	return TPLFileSelect_SetFilePath(self, in_fullpath);
}

SLIM_API TString
TPWSFileSelectControl_GetFullPath(TAWSControl self)
{
	return TPLFileSelect_GetFilePath(self);
}

SLIM_API slim_bool
TPWSFileSelectControl_SetMIMEType(TAWSControl self, TString in_mimetype)
{
	return TPLFileSelect_SetMIMEType(self, in_mimetype);
}

SLIM_API TString
TPWSFileSelectControl_GetMIMEType(TAWSControl self)
{
	return TPLFileSelect_GetMIMEType(self);
}

SLIM_API slim_bool
TPWSFileSelectControl_SetDisplayName(TAWSControl self, TString in_dispname)
{
	return TPLFileSelect_SetDisplayName(self, in_dispname);
}

SLIM_API TString
TPWSFileSelectControl_GetDisplayName(TAWSControl self)
{
	return TPLFileSelect_GetDisplayName(self);
}

SLIM_API slim_bool
TPWSListControl_IsDropDownList(TAWSControl self)
{
	return TPLList_Common_IsDropDownList(self);
}

/* -- skin */

static slim_int
TPWSGlobalContext_CompoTypeToClassID(TPWSGlobalContext *self, slim_int in_compo_type)
{
	slim_int id;

	switch (in_compo_type){
	case PWS_CONTROLTYPE_RADIO:
		SLIM_ASSERT(PWS_CONTROLTYPE_RADIO == PWS_CONTROLTYPE_CHECK);
		id = PLATE_CLASSID_CHECK;
		break;
	case PWS_CONTROLTYPE_TEXT:
		id = PLATE_CLASSID_TEXT;
		break;
	case PWS_CONTROLTYPE_BUTTON:
		id = PLATE_CLASSID_BUTTON;
		break;
	case PWS_CONTROLTYPE_SCROLLBAR:
		id = PLATE_CLASSID_SCROLLBAR;
		break;
	case PWS_CONTROLTYPE_LIST:
		id = PLATE_CLASSID_LIST;
		break;
	case PWS_CONTROLTYPE_CHOICE:
		id = PLATE_CLASSID_CHOICE;
		break;
	case PWS_CONTROLTYPE_CURSOR:
		id = PLATE_CLASSID_CURSOR;
		break;
	case PWS_CONTROLTYPE_PROG:
		id = PLATE_CLASSID_PROG;
		break;
	case PWS_CONTROLTYPE_NONE:
	default:					/* FALL THROUGH */
		SLIM_ASSERT(slim_false);
		id = PLATE_CLASSIDS;
	}
	return id;
}

static TPLClass *
TPWSGlobalContext_GetClassByCompoType(TPWSGlobalContext *self, slim_int in_compo_type)
{
	slim_int clsid;
	
	clsid = TPWSGlobalContext_CompoTypeToClassID(self, in_compo_type);
	if (clsid < 0 || clsid >= PLATE_CLASSIDS){
		return slim_nil;
	}	
	return TPLGlobal_Class_GetById((TPLGlobal *)self->fImplementation, TPWSGlobalContext_CompoTypeToClassID(self, in_compo_type));
}

SLIM_API TPWSSkin
TPWSGlobalContext_SetSkinPixelMap(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_state, slim_int in_id,
								  slim_int in_size_from, slim_int in_size_to, TWWWPixelMap *in_pixmap)
{
	TPLClass *cls;
	cls = TPWSGlobalContext_GetClassByCompoType(self, in_compo_type);
	if (!cls){
		return slim_nil;
	}
	return (TPWSSkin)TPLGlobal_Class_SetSkinPixelMap((TPLGlobal *)self->fImplementation, cls, in_state, in_id, in_size_from, in_size_to, in_pixmap);
}

SLIM_API slim_bool
TPWSGlobalContext_SetSkinSeparate(TPWSGlobalContext *self, TPWSSkin in_skin,
								  slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2,
								  slim_bool in_center_fill, TColor in_center_color)
{
	SLIM_ASSERT(in_skin);
	return TPLGlobal_Class_SetSkinSeparate((TPLGlobal *)self->fImplementation, slim_nil, in_skin, in_x1, in_x2, in_y1, in_y2, in_center_fill, in_center_color);
}

SLIM_API TPWSSkin
TPWSGlobalContext_GetSkin(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_state, slim_int in_id, slim_int in_size)
{
	TPLClass *cls;
	cls = TPWSGlobalContext_GetClassByCompoType(self, in_compo_type);
	if (!cls){
		return slim_nil;
	}
	return (TPWSSkin)TPLGlobal_Class_GetSkin((TPLGlobal *)self->fImplementation, cls, in_state, in_id, in_size);
}

SLIM_API slim_bool
TPWSGlobalContext_DeleteSkin(TPWSGlobalContext *self, TPWSSkin in_skin)
{
	return TPLGlobal_Class_DeleteSkin((TPLGlobal *)self->fImplementation, in_skin);
}

/* obsoluted */
SLIM_API slim_bool
TPWSGlobalContext_SetDefaultSkin(TPWSGlobalContext *self)
{
	return TPWSGlobalContext_SetDefaultStyle(self);
}

SLIM_API slim_bool
TPWSGlobalContext_SetDefaultStyle(TPWSGlobalContext *self)
{
	slim_byte *data;
	slim_int size;
	slim_bool ret;

	PLDefaultStyle_GetDefaultStyle(&data, &size);

	if (!data) {
		SLIM_ASSERT_MSG(slim_false, "TPWSGlobalContext_SetDefaultStyle: need define SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE!");
		return slim_false;
	}

	ret = TPWSGlobalContext_SetPWSStyle(self, data, size);
	if (ret) {
		TPLGlobal_Class_SetDefaultStyleApplied((TPLGlobal *)self->fImplementation, slim_true);
	}
	return ret;
}

SLIM_API void
TPWSGlobalContext_SetDrawType(TPWSGlobalContext *self, slim_int in_compo_type, slim_int in_drawtype)
{
	TPLClass *cls;

	cls = TPWSGlobalContext_GetClassByCompoType(self, in_compo_type);
	if (!cls){
		return;
	}
	TPLGlobal_Class_SetDrawType((TPLGlobal *)self->fImplementation, cls, in_drawtype);
}

SLIM_API void
PWSGlobalContext_SetSkinPixelMapFinalizeProc(TPWSSkin in_skin, void (*in_pixmap_finalize_proc)(TWWWPixelMap *in_pixmap))
{
	TPLSkin_SetPixelMapFinalizeProc(in_skin, in_pixmap_finalize_proc);
}

/* - styles */
SLIM_API slim_bool
TPWSGlobalContext_SetPWSStyle(TPWSGlobalContext *self, slim_byte *in_style_binary, slim_int in_binary_size)
{
	TPLGlobal *global;

	global = (TPLGlobal *)self->fImplementation;

	if (TPLGlobal_Class_IsDefaultStyleApplied(global)){
		return slim_false;
	}

	return TPLGlobal_Class_SetPWSStyle(global, in_style_binary, in_binary_size);
}

SLIM_API slim_byte *
TPWSGlobalContext_UnsetPWSStyle(TPWSGlobalContext *self)
{
	TPLGlobal *global;

	global = (TPLGlobal *)self->fImplementation;

	if (TPLGlobal_Class_IsDefaultStyleApplied(global)){
		/* default style */
		TPLGlobal_Class_UnsetPWSStyle(global);
		TPLGlobal_Class_SetDefaultStyleApplied(global, slim_false);
		return slim_nil;
	}else{
		/* user-customized style */
		return TPLGlobal_Class_UnsetPWSStyle(global);
	}
}


/* - UI guidance */

SLIM_API void
TPWSContext_GetUIGuidanceInfo(TPWSContext *self, TPWSUIGuidanceInfo *out_info)
{
	out_info->fFocusedPane = TPL_GetFocusedPane((TPL *)self->fImplementation);
 	out_info->fFocusedControl = TPL_GetFocusedTarget((TPL *)self->fImplementation);
	if (out_info->fFocusedControl){
		out_info->fOperable = TPLPlate_QueryUIGuidance(out_info->fFocusedControl);
	}else{
		out_info->fOperable = PWS_UIGUIDANCE_FLAG_NONE;
	}
}

void
PWS_NotifyControlUpdateFocusProc(TAWSControl in_control)
{
	TBrowserWindow *browser_window;
	TBrowserPane *browser_pane;
	TPLGlobal *global;

	browser_window = TPL_GetBrowserWindow(TPLPlate_GetPL(in_control));
	browser_pane = TPLPane_GetBrowserPane(TPLPlate_GetParent(in_control));

	global = TPLPlate_GetGlobal(in_control);
	if (global->fNotifyControlUpdateFocusProc && PWS_ISNATIVE(browser_pane->fAWSPane))
		(global->fNotifyControlUpdateFocusProc)(browser_window->fAWSWindow, PWS_GETNATIVEPANE(browser_pane->fAWSPane), in_control, global->fNotifyControlUpdateFocusArg);

}

/* - virtual cursor */

SLIM_API slim_bool
TPWSGlobalContext_RegisterCursorImage(TPWSGlobalContext *self, slim_int in_type, TWWWImage in_image)
{
	/* TODO */
	return slim_true;
}

SLIM_API slim_bool
TPWSGlobalContext_UnregisterCursorImage(TPWSGlobalContext *self, slim_int in_type)
{
	/* TODO */
	return slim_true;
}

SLIM_API void
TPWSContext_ShowCursor(TPWSContext *self, slim_bool in_show)
{
	TPL_ShowCursor((TPL *)self->fImplementation, in_show);
}

SLIM_API void
TPWSContext_MoveCursorTo(TPWSContext *self, slim_int in_x, slim_int in_y)
{
	TPL_MoveCursorTo((TPL *)self->fImplementation, in_x, in_y);
}

SLIM_API void
TPWSContext_SwitchCursor(TPWSContext *self, slim_int in_type)
{
	TPL_SwitchCursor((TPL *)self->fImplementation, in_type);
}

/* - peephole */

SLIM_API TPWSPeepHole
TPWSPane_NewPeepHole(TAWSPane in_pane, TRect *in_r)
{
	/* TODO : implementation */
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

SLIM_API void
TPWSPane_DeletePeepHole(TAWSPane in_pane, TPWSPeepHole in_peephole)
{
	/* TODO : implementation */
	SLIM_ASSERT(slim_false);
}

SLIM_API void
TPWSPane_MovePeepHoleTo(TAWSPane in_pane, TPWSPeepHole in_peephole, slim_int in_x, slim_int in_y)
{
	/* TODO : implementation */
	SLIM_ASSERT(slim_false);
}

/* - thumbnail */

#ifdef SLIM_CONFIG_USE_OFFSCREEN

SLIM_API TPWSOffScreen
TPWSContext_NewOffScreen(TPWSContext *self, slim_int in_width, slim_int in_height)
{
	TPLOffScreen offscreen;
	TPL *pl;

	pl = (TPL *)self->fImplementation;
	offscreen = PLOffScreen_New(pl, in_width, in_height);
	if (offscreen){
		TPL_OffScreen_Register(pl, offscreen);
	}
	return offscreen;
}

SLIM_API void
TPWSOffScreen_Delete(TPWSOffScreen self)
{
	iTPLOffScreen *iself;
	if (self){
		iself = TPLOffScreen_Lock(self);
		TPL_OffScreen_Unregister(iself->fPL, self);
		TPLOffScreen_Unlock(self);

		TPLOffScreen_Delete(self);
	}
}

SLIM_API void
TPWSOffScreen_SetFlag(TPWSOffScreen self, slim_int in_flag)
{
	/* TODO */
}

SLIM_API void
TPWSOffScreen_SetExclusive(TPWSOffScreen self, slim_bool in_exclusive)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *ioffscreen;
	TOpaqueList *list;
	TPL *pl;
	slim_pix pix;

	if (self) {
		ioffscreen = TPLOffScreen_Locate(self);
		pl = ioffscreen->fPL;
		TPLOffScreen_Unlocate(self);
		pl->fExclusiveMode = in_exclusive;
		list = &pl->fOffScreens;
		pix = TOpaqueList_First(list);
		while (pix){
			offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
			ioffscreen = TPLOffScreen_Locate(offscreen);
			if (!in_exclusive || offscreen == self) {
				ioffscreen->fEnabled = slim_true;
			} else {
				ioffscreen->fEnabled = slim_false;
			}
			TPLOffScreen_Unlocate(offscreen);
			pix = TOpaqueList_Next(list, pix);
		}
	}
}

SLIM_API void
TPWSOffScreen_SetVirtualSize(TPWSOffScreen self, slim_int in_width, slim_int in_height)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Locate(self);
	TPL_CalcDrawMagPoint(iself->fPL, &in_width, &in_height);
	TPLOffScreen_Unlocate(self);

	TPLOffScreen_SetVirtualSize(self, in_width, in_height);
}

SLIM_API void
TPWSOffScreen_Clear(TPWSOffScreen self, TColor in_color)
{
	TPLOffScreen_Clear(self, in_color);
}

SLIM_API void
TPWSOffScreen_Start(TPWSOffScreen self)
{
	TPLOffScreen_SetEnable(self, slim_true);
}

SLIM_API void
TPWSOffScreen_Stop(TPWSOffScreen self)
{
	TPLOffScreen_SetEnable(self, slim_false);
}

SLIM_API void
TPWSOffScreen_LockAll(TPWSOffScreen self, TPWSOffScreenCookie *out_cookie)
{
	iTPLOffScreen *iself;
	iself = TPLOffScreen_Lock(self);
	TOffScreen_LockAll(iself->fData, out_cookie);
}

SLIM_API void
TPWSOffScreen_UnlockAll(TPWSOffScreen self, TPWSOffScreenCookie *in_cookie)
{
	iTPLOffScreen *iself;
	iself = TPLOffScreen_Locate(self);
	TOffScreen_UnlockAll(iself->fData, in_cookie);
	TPLOffScreen_Unlocate(self);
	TPLOffScreen_Unlock(self);
}

SLIM_API void
TPWSOffScreen_LockRect(TPWSOffScreen self, TRect *in_r, TPWSOffScreenCookie *out_cookie)
{
	iTPLOffScreen *iself;
	iself = TPLOffScreen_Lock(self);
	TOffScreen_LockRect(iself->fData, in_r, out_cookie);
}

SLIM_API void
TPWSOffScreen_UnlockRect(TPWSOffScreen self, TPWSOffScreenCookie *in_cookie)
{
	iTPLOffScreen *iself;
	iself = TPLOffScreen_Locate(self);
	TOffScreen_UnlockRect(iself->fData, in_cookie);
	TPLOffScreen_Unlocate(self);
	TPLOffScreen_Unlock(self);
}

void
TPWSContext_SetVirtualVisibleRect(TPWSContext *self, TRect *in_r)
{
	TPL *pl;

	pl = (TPL *)self->fImplementation;
	pl->fUseVirtualVisibleRect = slim_true;
	TRect_SetRect(&pl->fVirtualVisibleRect, in_r);

	TPLPane_SetBoundRect(pl->fRootPane, in_r);
}

void
TPWSContext_UnsetVirtualVisibleRect(TPWSContext *self)
{
	TPL *pl;
	slim_int width, height;
	TRect rect;

	pl = (TPL *)self->fImplementation;
	pl->fUseVirtualVisibleRect = slim_false;
	TRect_SetXYWH(&pl->fVirtualVisibleRect, 0, 0, 0, 0);

	PWSGetPaneGeometryIncludeScrollbar(pl->fRootPane, &width, &height);
	TRect_SetXYWH(&rect, 0, 0, width, height);
	TPLPane_SetBoundRect(pl->fRootPane, &rect);
}

#endif

/* - offscreen */

#define TPWSOffScreenContext_Lock(self) ((iTPWSOffScreenContext *)slim_handle_lock(self))
#define TPWSOffScreenContext_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TPWSOffScreenContext_Locate(self) ((iTPWSOffScreenContext *)slim_handle_locate(self))
#define TPWSOffScreenContext_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

static TPWSOffScreenContext
PWSOffScreenContext_New(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TPWSOffScreenContext self;
	iTPWSOffScreenContext *iself;
	TPWSOffScreen offscreen;
	TPWSOffScreenInterface *offscreenif;
	TAWSPane pane;
	TPL *pl;
	TRect rect;

	self = (TPWSOffScreenContext)slim_handle_alloc(sizeof(iTPWSOffScreenContext));
	if (self == slim_nil) {
		return slim_nil;
	}
	offscreenif = PWS_GETOFFSCREENIF(in_pane);
	if (offscreenif == &cSlim_PWSOffScreenInterface) {
		pane = in_pane;
	} else {
		if (PWS_ISNATIVE(in_pane)) {
			pane = PWS_GETNATIVEPANE(in_pane);
		} else {
			pane = PWS_GETNATIVEROOT(in_pane);
		}
	}

	pl = TPLPlate_GetPL(in_pane);
	TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
	TPL_CalcDrawMagRect(pl, &rect, &rect);

	offscreen = (TPWSOffScreen)(offscreenif->fGetOffScreenProc)(pane, rect.fWidth, rect.fHeight);
	if (offscreen == slim_nil){
		slim_handle_free((slim_handle)self);
		return slim_nil;
	}
	iself = TPWSOffScreenContext_Locate(self);
	iself->fOffScreen = offscreen;
	iself->fParentDC = in_dc;
	iself->fParentOffScreenMode = PWS_ISOFFSCREENMODE(in_pane);
	TRect_SetRect(&iself->fRect, in_r);
	if (PWS_ISNATIVE(in_pane)) {
		iself->fOffsetX = in_r->fX;
		iself->fOffsetY = in_r->fY;
	} else {
		TPLPane_ConvertPositionToGlobal(in_pane, in_r->fX, in_r->fY, &iself->fOffsetX, &iself->fOffsetY);
	}
	TPL_CalcDrawMagPoint(pl, &iself->fOffsetX, &iself->fOffsetY);
	TPWSOffScreenContext_Unlocate(self);
	return self;
}

static void
TPWSOffScreenContext_Delete(TPWSOffScreenContext self, TAWSPane in_pane)
{
	iTPWSOffScreenContext *iself;

	iself = TPWSOffScreenContext_Lock(self);
	(PWS_GETOFFSCREENIF(in_pane)->fReleaseOffScreenProc)(iself->fOffScreen);
	TPWSOffScreenContext_Unlock(self);
	slim_handle_free((slim_handle)self);
}

static void
TPWSOffScreenContext_DrawText(TPWSOffScreenContext self, TAWSPane in_pane, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	iTPWSOffScreenContext *iself;
	TDrawTextInfo text_info;

	iself = TPWSOffScreenContext_Lock(self);
	slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
	text_info.fX = in_info->fX - iself->fOffsetX;
	text_info.fY = in_info->fY - iself->fOffsetY;
	/* (PWS_GETOFFSCREENIF(in_pane)->fDrawTextProc)(iself->fOffScreen, in_s, in_len, &text_info); */
	(PWS_GETOFFSCREENIF(in_pane)->fDrawTextProc)(iself->fOffScreen, text_info.fFont, in_s, in_len, text_info.fCharSet,
		text_info.fX, text_info.fY, text_info.fWidth, text_info.fHeight, text_info.fColor, text_info.fMode);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_FillRect(TPWSOffScreenContext self, TAWSPane in_pane, TRect *in_r, TColor in_color)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fFillRectProc)(iself->fOffScreen, &r, in_color);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_BitBlt(TPWSOffScreenContext self, TAWSPane in_pane, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fBitBltProc)(iself->fOffScreen, in_pixmap, &r, in_src_x, in_src_y);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_AlphaBlendOffScreen(TPWSOffScreenContext self, TAWSPane in_pane, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fAlphaBlendOffScreenProc)(iself->fOffScreen, in_offscreen, &r, in_src_x, in_src_y, in_alpha);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_TilePixelMap(TPWSOffScreenContext self, TAWSPane in_pane, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fTilePixelMapProc)(iself->fOffScreen, in_pixmap, &r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_DrawBorder(TPWSOffScreenContext self, TAWSPane in_pane, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type)
{
	iTPWSOffScreenContext *iself;
	TRect outer_r, inner_r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&outer_r, in_outer_r->fX - iself->fOffsetX, in_outer_r->fY - iself->fOffsetY, in_outer_r->fWidth, in_outer_r->fHeight);
	TRect_SetXYWH(&inner_r, in_inner_r->fX - iself->fOffsetX, in_inner_r->fY - iself->fOffsetY, in_inner_r->fWidth, in_inner_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fDrawBorderProc)(iself->fOffScreen, &outer_r, &inner_r, in_color, in_type);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_GetClipRect(TPWSOffScreenContext self, TAWSPane in_pane, TRect *out_r)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	(PWS_GETOFFSCREENIF(in_pane)->fGetClipRectProc)(iself->fOffScreen, &r);
	TRect_SetXYWH(out_r, r.fX + iself->fOffsetX, r.fY + iself->fOffsetY, r.fWidth, r.fHeight);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_SetClipRect(TPWSOffScreenContext self, TAWSPane in_pane, TRect *in_r)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fSetClipRectProc)(iself->fOffScreen, &r);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_DrawFocusOutline(TPWSOffScreenContext self, TAWSPane in_pane, TRect *in_r, slim_int in_size)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fDrawFocusOutlineProc)(iself->fOffScreen, &r, in_size);
	TPWSOffScreenContext_Unlock(self);
}

static void
TPWSOffScreenContext_DrawSymbolMarker(TPWSOffScreen self, TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	iTPWSOffScreenContext *iself;
	TRect r;

	iself = TPWSOffScreenContext_Lock(self);
	TRect_SetXYWH(&r, in_r->fX - iself->fOffsetX, in_r->fY - iself->fOffsetY, in_r->fWidth, in_r->fHeight);
	(PWS_GETOFFSCREENIF(in_pane)->fDrawSymbolMarkerProc)(iself->fOffScreen, in_font, in_symbol, &r, in_color);
	TPWSOffScreenContext_Unlock(self);
}

slim_bool
TPWSContext_PrepareTranslucentDrawContext(TPWSContext *self, TAWSPane in_pane, TRect *in_r, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc)
{
	TPWSOffScreenContext offscreen_ctx;
	TPL *pl;

	pl = (TPL *)self->fImplementation;
	if (in_opacity == SLIM_STYLE_OPACITY_OPAQUE || pl->fExclusiveMode) {
		return slim_false;
	}
	offscreen_ctx = PWSOffScreenContext_New(in_pane, *inout_dc, in_r);
	if (offscreen_ctx == slim_nil) {
		return slim_false;
	}
	*inout_dc = offscreen_ctx;
	TPL_SetOffScreenMode(pl, slim_true);
	return slim_true;
}

void
TPWSContext_TidyTranslucentDrawContext(TPWSContext *self, TAWSPane in_pane, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc)
{
	TPWSOffScreenContext offscreen_ctx;
	iTPWSOffScreenContext *ioffscreen_ctx;
	TPL *pl;
	slim_int alpha;
	slim_decimal_fixed_point opacity_fp;

	pl = (TPL *)self->fImplementation;
	if (in_opacity == SLIM_STYLE_OPACITY_OPAQUE || pl->fExclusiveMode || !TPL_IsOffScreenMode(pl)) {
		return;
	}
	opacity_fp = SLIM_DECIMAL_FIXED_POINT_IMUL(in_opacity, 255);
	alpha = SLIM_DECIMAL_FIXED_POINT_INT(opacity_fp);
	alpha = SLIM_COLOR_OPAQUE_TO_ALPHA(alpha);
	offscreen_ctx = (TPWSOffScreenContext)*inout_dc;
	ioffscreen_ctx = TPWSOffScreenContext_Lock(offscreen_ctx);
	*inout_dc = ioffscreen_ctx->fParentDC;
	TPL_SetOffScreenMode(pl, ioffscreen_ctx->fParentOffScreenMode);
	PWSAlphaBlendOffScreen(in_pane, *inout_dc, ioffscreen_ctx->fOffScreen, &ioffscreen_ctx->fRect, 0, 0, alpha);
	TPWSOffScreenContext_Unlock(offscreen_ctx);
	TPWSOffScreenContext_Delete(offscreen_ctx, in_pane);
}

static TPWSOffScreen
PWSOffScreen_GetOffScreen(TAWSPane in_pane, slim_int in_width, slim_int in_height)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen offscreen;

	offscreen = PLOffScreen_New(PWS_GETPL(in_pane), in_width, in_height);
	if (offscreen == slim_nil){
		return slim_nil;
	}
	TPLOffScreen_Clear(offscreen, SLIM_COLOR_TRANSPARENT);
	return (TPWSOffScreen)offscreen;
#else
	return slim_nil;
#endif
}

static void
TPWSOffScreen_ReleaseOffScreen(TPWSOffScreen self)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_Delete((TPLOffScreen)self);
#endif
}

static void
/*TPWSOffScreen_DrawText(TPWSOffScreen self, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)*/
TPWSOffScreen_DrawText(TPWSOffScreen self, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color, slim_int in_mode)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TDrawTextInfo textInfo;
	textInfo.fCharSet = in_charset;
	textInfo.fX = in_x;
	textInfo.fY = in_y;
	textInfo.fWidth = in_width;
	textInfo.fHeight = in_height;
	textInfo.fMode = in_mode;
	textInfo.fLetterSpacing = 0;
	textInfo.fWordSpacing = 0;
	textInfo.fFont = in_font;
	textInfo.fColor = in_color;

	TPLOffScreen_DrawText((TPLOffScreen)self, in_s, in_len, &textInfo);	
#endif
}

static void
TPWSOffScreen_FillRect(TPWSOffScreen self, TRect *in_r, TColor in_color)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_FillRect((TPLOffScreen)self, in_r, in_color);
#endif
}

static void
TPWSOffScreen_BitBlt(TPWSOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TRect src_r;

	TRect_SetXYWH(&src_r, in_src_x, in_src_y, in_r->fWidth, in_r->fHeight);
	TPLOffScreen_BitBltFromPixelMap((TPLOffScreen)self, in_r->fX, in_r->fY, in_pixmap, &src_r);
#endif
}

static void
TPWSOffScreen_AlphaBlendOffScreen(TPWSOffScreen self, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_AlphaBlend((TPLOffScreen)in_offscreen, in_src_x, in_src_y, (TPLOffScreen)self, in_r, in_alpha);
#endif
}

static void
TPWSOffScreen_TilePixelMap(TPWSOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_TilePixelMap((TPLOffScreen)self, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
#endif
}

static void
TPWSOffScreen_DrawBorder(TPWSOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_DrawBorder((TPLOffScreen)self, in_outer_r, in_inner_r, in_color, in_type);
#endif
}

static void
TPWSOffScreen_GetClipRect(TPWSOffScreen self, TRect *out_r)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_GetClipRect((TPLOffScreen)self, out_r);
#endif
}

static void
TPWSOffScreen_SetClipRect(TPWSOffScreen self, TRect *in_r)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_SetClipRect((TPLOffScreen)self, in_r);
#endif
}

static void
TPWSOffScreen_DrawFocusOutline(TPWSOffScreen self, TRect *in_r, slim_int in_size)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_DrawFocusOutline((TPLOffScreen)self, in_r, SLIM_COLOR_BLACK, in_size);
#endif
}

static void
TPWSOffScreen_DrawSymbolMarker(TPWSOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
#ifdef SLIM_CONFIG_USE_OFFSCREEN
	TPLOffScreen_DrawSymbolMarker((TPLOffScreen)self, in_font, in_symbol, in_r, in_color);
#endif
}

/* -- PWS internal API */

TAWSSplitter
PWS_NewSplitter(TAWSSplitter in_native_splitter, TAWSPane in_rootpane)
{
	TPLPlate splitter;

	splitter = PLPlate_New(PWS_GETPL(in_rootpane), PLATE_CLASSID_SPLITTER);
	if (!splitter){
		return slim_nil;
	}
	TPLPlate_SetNative(splitter, in_native_splitter);
	TPLPlate_SetParent(in_rootpane, splitter);
	TPLSplitter_SetRoot(splitter, in_rootpane);

	return (TAWSSplitter)splitter;
}

void
PWS_DeleteSplitter(TAWSSplitter in_splitter)
{
	TPLPlate_Delete((TPLPlate)in_splitter);
}

TAWSPane
PWS_NewRootPaneX(TAWSPane in_native_rootpane, TBrowserWindow *in_browser_window, slim_int in_dev)
{
	TPLPlate root_pane;
	slim_int width, height;
	TRect rect;

	root_pane = PLPlate_New((TPL *)in_browser_window->fPlateWindowContext->fImplementation, PLATE_CLASSID_PANE);
	if (!root_pane){
		return slim_nil;
	}
	TPLPlate_SetNative(root_pane, in_native_rootpane);
	TPLPane_SetRoot(root_pane, root_pane);
	TPLPane_SetType(root_pane, PLATE_PANETYPE_ROOT);
	TPLPane_SetDevice(root_pane, in_dev);
	TPL_SetRootPane((TPL *)in_browser_window->fPlateWindowContext->fImplementation, root_pane);

	PWSGetPaneGeometryIncludeScrollbar(root_pane, &width, &height);
	TRect_SetXYWH(&rect, 0, 0, width, height);
	/*SLIM_DP(("NewRootPane: %08x (%d,%d)-(%d,%d)", root_pane, rect.fX, rect.fY, rect.fWidth, rect.fHeight));*/
	TPLPane_SetBoundRect(root_pane, &rect);
	TPLPlate_Show(root_pane, slim_true);
	TPLPlate_SetParent(((TPL *)in_browser_window->fPlateWindowContext->fImplementation)->fCursor, root_pane);
	return (TAWSPane)root_pane;
}

TAWSPane
PWS_NewRootPane(TAWSPane in_native_rootpane, TBrowserWindow *in_browser_window)
{
	return PWS_NewRootPaneX(in_native_rootpane, in_browser_window, SLIM_AWS_DEVICE_DISPLAY);
}

void
PWS_DeleteRootPane(TAWSPane in_rootpane)
{
	TPLPlate_Delete((TPLPlate)in_rootpane);
}

/* -- PWS Impl */

SLIM_API void
PWSGetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r)
{
	TPL *pl;

	pl = TPLPlate_GetPL(in_pane);
	if (TPL_IsEnableDrawMag(pl) && !TRect_IsEmpty(&pl->fRootPaneClipRect)) {
		TRect_SetRect(out_r, &pl->fRootPaneClipRect);
		if (!TPLPane_IsRoot(in_pane)) {
			TPLPane_ConvertRectToLocal(in_pane, out_r, out_r);
		}
		return;
	}
	
	/*SLIM_DP(("PWSGetClipRect(): pane: %08x (%d,%d)-(%d,%d)", in_pane, out_r->fX, out_r->fY, out_r->fWidth, out_r->fHeight));*/
	if (PWS_ISNATIVE(in_pane)){
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_GetClipRect((TPWSOffScreenContext)in_dc, in_pane, out_r);
		} else {
			(PWS_GETIF(in_pane)->fGetClipRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, out_r);
		}
		PWS_OFF(TPL_OffScreen_GetClipRect(PWS_GETPL(in_pane), out_r));
	} else {
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_GetClipRect((TPWSOffScreenContext)in_dc, in_pane, out_r);
		} else {
			(PWS_GETIF(in_pane)->fGetClipRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, out_r);
		}
		PWS_OFF(TPL_OffScreen_GetClipRect(PWS_GETPL(in_pane), out_r));
		TPLPane_ConvertRectToLocal(in_pane, out_r, out_r);
	}
}

SLIM_API void
PWSSetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TPL *pl;
	TRect rect, global;

	pl = TPLPlate_GetPL(in_pane);

	/*SLIM_DP(("PWSSetClipRect(): pane: %08x (%d,%d)-(%d,%d)", in_pane, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));*/
	if (PWS_ISNATIVE(in_pane)){
		TPL_CalcDrawMagRect(pl, in_r, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_SetClipRect((TPWSOffScreenContext)in_dc, in_pane, &rect);
		} else {
			(PWS_GETIF(in_pane)->fSetClipRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, &rect);
		}
		PWS_OFF(TPL_OffScreen_SetClipRect(PWS_GETPL(in_pane), &rect));
	}else{
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &global);
		TPL_CalcDrawMagRect(pl, &global, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_SetClipRect((TPWSOffScreenContext)in_dc, in_pane, &rect);
		} else {
			(PWS_GETIF(in_pane)->fSetClipRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect);
		}
		PWS_OFF(TPL_OffScreen_SetClipRect(PWS_GETPL(in_pane), &rect));
	}

	if (TPLPane_IsRoot(in_pane)) {
		TRect_SetRect(&(pl->fRootPaneClipRect), in_r);
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		TRect_SetRect(&(pl->fRootPaneClipRect), &rect);
	}
}

void 
PWSCheckHoversOverWrite(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TRect clip, intersect;

	PWSGetRootPaneClipRect(in_pane, in_dc, &clip);
	if (!TRect_IntersectRect(in_r, &clip, &intersect)) {
		return;
	}

	TPL_CheckGlobalHoverOverwrite(TPLPlate_GetPL(in_pane), in_pane, &intersect);
}

void
PWSGetRootPaneClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r)
{
	TPL *pl;

	pl = TPLPlate_GetPL(in_pane);
	if (TPL_IsEnableDrawMag(pl) && !TRect_IsEmpty(&pl->fRootPaneClipRect)) {
		TRect_SetRect(out_r, &pl->fRootPaneClipRect);
		return;
	}
	
	if (PWS_ISNATIVE(in_pane)){
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_GetClipRect((TPWSOffScreenContext)in_dc, in_pane, out_r);
		} else {
			(PWS_GETIF(in_pane)->fGetClipRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, out_r);
		}
		PWS_OFF(TPL_OffScreen_GetClipRect(PWS_GETPL(in_pane), out_r));
	} else {
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_GetClipRect((TPWSOffScreenContext)in_dc, in_pane, out_r);
		} else {
			(PWS_GETIF(in_pane)->fGetClipRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, out_r);
		}
		PWS_OFF(TPL_OffScreen_GetClipRect(PWS_GETPL(in_pane), out_r));
	}
}

void
PWSSetRootPaneClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
	TPL *pl;
	TRect rect;

	pl = TPLPlate_GetPL(in_pane);
	TPL_CalcDrawMagRect(pl, in_r, &rect);

	if (PWS_ISNATIVE(in_pane)){
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_SetClipRect((TPWSOffScreenContext)in_dc, in_pane, &rect);
		} else {
			(PWS_GETIF(in_pane)->fSetClipRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, &rect);
		}
		PWS_OFF(TPL_OffScreen_SetClipRect(PWS_GETPL(in_pane), &rect));
	}else{
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			TPWSOffScreenContext_SetClipRect((TPWSOffScreenContext)in_dc, in_pane, &rect);
		} else {
			(PWS_GETIF(in_pane)->fSetClipRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect);
		}
		PWS_OFF(TPL_OffScreen_SetClipRect(PWS_GETPL(in_pane), &rect));
	}

	TRect_SetRect(&(pl->fRootPaneClipRect), in_r);
}

SLIM_API TAWSFont
PWSFindFont(TAWSPane in_pane, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	if (PWS_ISNATIVE(in_pane)){
		return (PWS_GETIF(in_pane)->fFindFontProc)(PWS_GETNATIVEPANE(in_pane), in_db_font, in_actual_size, in_font_family, in_font_style, in_charset);
	}else{
		return (PWS_GETIF(in_pane)->fFindFontProc)(PWS_GETNATIVEROOT(in_pane), in_db_font, in_actual_size, in_font_family, in_font_style, in_charset);
	}
}

SLIM_API void
PWSGetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met)
{
	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fGetFontMetricsInfoProc)(PWS_GETNATIVEPANE(in_pane), in_font, out_met);
	}else{
		(PWS_GETIF(in_pane)->fGetFontMetricsInfoProc)(PWS_GETNATIVEROOT(in_pane), in_font, out_met);
	}
}

SLIM_API slim_bool
PWSGetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
	if (PWS_ISNATIVE(in_pane)) {
		return (PWS_GETIF(in_pane)->fGetFontCharWidthInfoProc)(PWS_GETNATIVEPANE(in_pane), in_font, in_charset, out_info);
	} else {
		return (PWS_GETIF(in_pane)->fGetFontCharWidthInfoProc)(PWS_GETNATIVEROOT(in_pane), in_font, in_charset, out_info);
	}
}

SLIM_API slim_int
PWSGetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	if (PWS_ISNATIVE(in_pane)){
		return (PWS_GETIF(in_pane)->fGetCharsWidthProc)(PWS_GETNATIVEPANE(in_pane), in_font, in_s, in_len, in_charset);
	}else{
		return (PWS_GETIF(in_pane)->fGetCharsWidthProc)(PWS_GETNATIVEROOT(in_pane), in_font, in_s, in_len, in_charset);
	}
}

SLIM_API TAWSDrawContext
PWSGetDrawContext(TAWSPane in_pane, TRect *in_r)
{
	TPL *pl;
	TRect rect, bound, intersect, rect2, intersect2;
	TAWSDrawContext dc;

	pl = TPLPlate_GetPL(in_pane);
	dc = slim_nil;
	if (PWS_ISNATIVE(in_pane)){
		TPLPlate_GetBoundRect(in_pane, &bound);
		if (TRect_IntersectRect(in_r, &bound, &intersect)) {
			TPL_CalcDrawMagRect(pl, in_r, &rect);
			TRect_IntersectRect(&rect, &bound, &intersect2);
			/*
			 * When the call from the core, this check is not needed.  
			 * When the call from the plate, this check is needed.
			 * It is necessary to divide the API.
			 */
			SLIM_ASSERT((intersect2.fX >= 0)&&(intersect2.fY >= 0));
			dc = (PWS_GETIF(in_pane)->fGetDrawContextProc)(PWS_GETNATIVEPANE(in_pane), &intersect2);
		}
	}else{
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		TPLPlate_GetBoundRect(TPLPane_GetRoot(in_pane), &bound);
		if (TRect_IntersectRect(&rect, &bound, &intersect)) {
			TPL_CalcDrawMagRect(pl, &rect, &rect2);
			TRect_IntersectRect(&rect2, &bound, &intersect2);
			SLIM_ASSERT((intersect2.fX >= 0)&&(intersect2.fY >= 0 ));
			dc = (PWS_GETIF(in_pane)->fGetDrawContextProc)(PWS_GETNATIVEROOT(in_pane), &intersect2);
		}
	}

	return dc;
}

SLIM_API void
PWSReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc)
{
	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fReleaseDrawContextProc)(PWS_GETNATIVEPANE(in_pane), in_dc);
	}else{
		(PWS_GETIF(in_pane)->fReleaseDrawContextProc)(PWS_GETNATIVEROOT(in_pane), in_dc);
	}

	TRect_SetXYWH(&(TPLPlate_GetPL(in_pane)->fRootPaneClipRect), 0, 0, 0, 0);
}

SLIM_API void
PWSDrawText(TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	TPL *pl;
	TRect r, rect, global;
	TAWSFont maged_font;
	TDrawTextInfo text_info;

	if (in_len <= 0){
		return;
	}

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	TRect_SetXYWH(&r, in_info->fX, in_info->fY, in_info->fWidth, in_info->fHeight);

	pl = TPLPlate_GetPL(in_pane);
	maged_font = TPL_GetDrawMagFont(pl, in_info->fFont, slim_nil);

	if (PWS_ISNATIVE(in_pane)) {
		PWSCheckHoversOverWrite(in_pane, in_dc, &r);
		TPL_CalcDrawMagRect(pl, &r, &rect);
		slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
		text_info.fFont = maged_font;
		text_info.fX = rect.fX;
		text_info.fY = rect.fY;
		text_info.fWidth = rect.fWidth;
		text_info.fHeight = rect.fHeight;
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawText((TPWSOffScreenContext)in_dc, in_pane, in_s, in_len, &text_info));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawTextProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_s, in_len, &text_info));
		}
		PWS_OFF(TPL_OffScreen_DrawText(PWS_GETPL(in_pane), in_s, in_len, in_info));
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, &r, &global);
		PWSCheckHoversOverWrite(in_pane, in_dc, &global);
		TPL_CalcDrawMagRect(pl, &global, &rect);
		slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
		text_info.fFont = maged_font;
		text_info.fX = rect.fX;
		text_info.fY = rect.fY;
		text_info.fWidth = rect.fWidth;
		text_info.fHeight = rect.fHeight;
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawText((TPWSOffScreenContext)in_dc, in_pane, in_s, in_len, &text_info));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawTextProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_s, in_len, &text_info));
		}
		PWS_OFF(TPL_OffScreen_DrawText(PWS_GETPL(in_pane), in_s, in_len, in_info));
	}
}

SLIM_API void
PWSSetBrowserPane(TAWSPane in_pane, TBrowserPane *in_browser_pane)
{
	iTPLPlate *iplate;

	TPLPane_SetBrowserPane(in_pane, in_browser_pane);

	if (PWS_ISNATIVE(in_pane)){
		if (PWS_GETIF(in_pane)->fSetBrowserPaneProc) {
			(PWS_GETIF(in_pane)->fSetBrowserPaneProc)(PWS_GETNATIVEPANE(in_pane), in_browser_pane);
		}
	}else{
		iplate = TPLPlate_Lock((TPLPlate)in_pane);
		if (!TPWSPaneEventListener_Initialize(&iplate->fEventListener, in_browser_pane)){
			/* Ugh!: cannot notify error */
		}
		TPLPlate_Unlock((TPLPlate)in_pane);
	}
}

void
PWSGetPaneGeometryIncludeScrollbar(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TRect rect;

	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fGetPaneGeometryProc)(PWS_GETNATIVEPANE(in_pane), out_width, out_height);
		*out_width = TPL_CalcDrawDemagValue(TPLPlate_GetPL(in_pane), *out_width, slim_true);
		*out_height = TPL_CalcDrawDemagValue(TPLPlate_GetPL(in_pane), *out_height, slim_true);
	}else{
		TPLPlate_GetBoundRect(in_pane, &rect);
		*out_width = rect.fWidth;
		*out_height = rect.fHeight;
	}
}

SLIM_API void
PWSGetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TRect rect;

	TPLPlate_GetContentRect(in_pane, &rect);
	*out_width = rect.fWidth;
	*out_height = rect.fHeight;
}

void
PWSGetPaneVirtualGeometryIncludeScrollbar(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	TRect bound_rect;

	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fGetPaneVirtualGeometryProc)(PWS_GETNATIVEPANE(in_pane), out_width, out_height);
	}else{
		TPLPane_GetVirtualSize(in_pane, out_width, out_height);
		TPLPlate_GetBoundRect(in_pane, &bound_rect);
		if (*out_width < 0) {
			*out_width = bound_rect.fWidth;
		}
		if (*out_height < 0) {
			*out_height = bound_rect.fHeight;
		}
	}
}

SLIM_API void
PWSGetPaneVirtualGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	slim_int vscroll_width, hscroll_width;
	TPLPlate vscroll, hscroll;

	PWSGetPaneVirtualGeometryIncludeScrollbar(in_pane, out_width, out_height);

	PWSGetPaneScrollBarSize(in_pane, &vscroll_width, &hscroll_width);
	vscroll = TPLPane_GetScrollBar(in_pane, slim_true);
	hscroll = TPLPane_GetScrollBar(in_pane, slim_false);
	SLIM_ASSERT(vscroll);
	SLIM_ASSERT(hscroll);
	if (TPLPlate_IsVisible(vscroll)) {
		*out_width -= vscroll_width;
	}
	if (TPLPlate_IsVisible(hscroll)) {
		*out_height -= hscroll_width;
	}
}

SLIM_API void
PWSGetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height)
{
	TPLPlate scrollbar;

	scrollbar = TPLPane_GetScrollBar(in_pane, slim_true);
	if (scrollbar){
		*out_vscrollbar_width = TPLScrollBar_GetWidth(scrollbar);
	}else{
		*out_vscrollbar_width = 0;
	}
	scrollbar = TPLPane_GetScrollBar(in_pane, slim_false);
	if (scrollbar){
		*out_hscrollbar_height = TPLScrollBar_GetWidth(scrollbar);
	}else{
		*out_hscrollbar_height = 0;
	}
}

SLIM_API slim_bool
PWSGetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag, slim_int *out_x, slim_int *out_y)
{
	if (PWS_ISNATIVE(in_pane)){
		if (in_base_pane){
			return (PWS_GETIF(in_pane)->fGetPanePositionProc)(PWS_GETNATIVEPANE(in_pane), PWS_GETNATIVEPANE(in_base_pane), in_flag, out_x, out_y);
		}else{
			return (PWS_GETIF(in_pane)->fGetPanePositionProc)(PWS_GETNATIVEPANE(in_pane), in_base_pane, in_flag, out_x, out_y);
		}
	}else{
		TRect rect;

		if (in_flag & SLIM_AWS_PANEPOS_TARGET_FRAMERECT){
			TPLPlate_GetBoundRect(in_pane, &rect);
		}else{
			TPLPlate_GetContentRect(in_pane, &rect);
		}
		if (in_flag & SLIM_AWS_PANEPOS_TARGET_RIGHT){
			*out_x = rect.fX + rect.fWidth;
		}else{
			*out_x = rect.fX;
		}
		if (in_flag & SLIM_AWS_PANEPOS_TARGET_BOTTOM){
			*out_y = rect.fY + rect.fHeight;
		}else{
			*out_y = rect.fY;
		}
		if (in_base_pane){
			if (in_flag & SLIM_AWS_PANEPOS_BASE_FRAMERECT){
				TPLPlate_GetBoundRect(in_base_pane, &rect);
			}else{
				TPLPlate_GetContentRect(in_base_pane, &rect);
			}
			if (in_flag & SLIM_AWS_PANEPOS_BASE_RIGHT){
				*out_x -= rect.fX + rect.fWidth;
			}else{
				*out_x -= rect.fX;
			}
			if (in_flag & SLIM_AWS_PANEPOS_BASE_BOTTOM){
				*out_y -= rect.fY + rect.fHeight;
			}else{
				*out_y -= rect.fY;
			}
		}else{
			slim_int dx, dy, flag;

			/* Now *out_x and *out_y are relative to framerect top-left corner of root pane. */

			flag = in_flag | SLIM_AWS_PANEPOS_TARGET_FRAMERECT;
			flag &= ~(SLIM_AWS_PANEPOS_TARGET_RIGHT|SLIM_AWS_PANEPOS_TARGET_BOTTOM);
			if (!(PWS_GETIF(in_pane)->fGetPanePositionProc)(PWS_GETNATIVEROOT(in_pane), slim_nil, flag, &dx, &dy))
				return slim_false;
			*out_x += dx;
			*out_y += dy;
		}
		return slim_true;
	}
}

SLIM_API void
PWSFillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TPL *pl;
	TRect rect, global;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);

	if (PWS_ISNATIVE(in_pane)){
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		TPL_CalcDrawMagRect(pl, in_r, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_FillRect((TPWSOffScreenContext)in_dc, in_pane, &rect, in_color));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fFillRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, &rect, in_color));
		}
		PWS_OFF(TPL_OffScreen_FillRect(PWS_GETPL(in_pane), &rect, in_color));
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &global);
		PWSCheckHoversOverWrite(in_pane, in_dc, &global);
		TPL_CalcDrawMagRect(pl, &global, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_FillRect((TPWSOffScreenContext)in_dc, in_pane, &rect, in_color));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fFillRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect, in_color));
		}
		PWS_OFF(TPL_OffScreen_FillRect(PWS_GETPL(in_pane), &rect, in_color));
	}
}

SLIM_API void
PWSBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	TRect rect;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	if (PWS_ISNATIVE(in_pane)){
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_BitBlt((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, in_r, in_src_x, in_src_y));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fBitBltProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_pixmap, in_r, in_src_x, in_src_y));
		}
		PWS_OFF(TPL_OffScreen_BitBlt(PWS_GETPL(in_pane), in_pixmap, in_r, in_src_x, in_src_y));
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		PWSCheckHoversOverWrite(in_pane, in_dc, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_BitBlt((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, &rect, in_src_x, in_src_y));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fBitBltProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_pixmap, &rect, in_src_x, in_src_y));
		}
		PWS_OFF(TPL_OffScreen_BitBlt(PWS_GETPL(in_pane), in_pixmap, &rect, in_src_x, in_src_y));
	}
}

#ifdef USE_EXT_RESIZE
SLIM_API void
PWSStretchBitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src_rect, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
    TRect rect;

    if (!TPLPane_HasView(in_pane)){
        return;
    }

    if (PWS_ISNATIVE(in_pane)){
        PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
        if (PWS_ISOFFSCREENMODE(in_pane)) {
            PWS_DRAWROOT(TPWSOffScreenContext_BitBlt((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, in_r, in_src_x, in_src_y));
        } else {
            PWS_DRAWROOT((PWS_GETIF(in_pane)->fStretchBitBltProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_pixmap,in_src_rect, in_r, in_src_x, in_src_y));
        }
        PWS_OFF(TPL_OffScreen_BitBlt(PWS_GETPL(in_pane), in_pixmap, in_r, in_src_x, in_src_y));
    } else {
        TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
        PWSCheckHoversOverWrite(in_pane, in_dc, &rect);
        if (PWS_ISOFFSCREENMODE(in_pane)) {
            PWS_DRAWROOT(TPWSOffScreenContext_BitBlt((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, &rect, in_src_x, in_src_y));
        } else {
            PWS_DRAWROOT((PWS_GETIF(in_pane)->fStretchBitBltProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_pixmap,in_src_rect, &rect, in_src_x, in_src_y));
        }
        PWS_OFF(TPL_OffScreen_BitBlt(PWS_GETPL(in_pane), in_pixmap, &rect, in_src_x, in_src_y));
    }
}
#endif  /*USE_EXT_RESIZE*/

static void
PWSAlphaBlendOffScreen(TAWSPane in_pane, TAWSDrawContext in_dc, TPWSOffScreen in_offscreen, TRect *in_r, slim_int in_src_x, slim_int in_src_y, slim_int in_alpha)
{
	TPL *pl;
	TRect rect;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);

	if (PWS_ISNATIVE(in_pane)){
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		TPL_CalcDrawMagRect(pl, in_r, in_r);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_AlphaBlendOffScreen((TPWSOffScreenContext)in_dc, in_pane, in_offscreen, in_r, in_src_x, in_src_y, in_alpha));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fAlphaBlendOffScreenProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_offscreen, in_r, in_src_x, in_src_y, in_alpha));
		}
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		TPL_CalcDrawMagRect(pl, &rect, &rect);
		PWSCheckHoversOverWrite(in_pane, in_dc, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_AlphaBlendOffScreen((TPWSOffScreenContext)in_dc, in_pane, in_offscreen, &rect, in_src_x, in_src_y, in_alpha));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fAlphaBlendOffScreenProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_offscreen, &rect, in_src_x, in_src_y, in_alpha));
		}
	}
}

SLIM_API void
PWSTilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, 
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect rect;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	/* TODO: peephole */

	if (PWS_ISNATIVE(in_pane)){
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_TilePixelMap((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fTilePixelMapProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
		}
		PWS_OFF(TPL_OffScreen_TilePixelMap(PWS_GETPL(in_pane), in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		PWSCheckHoversOverWrite(in_pane, in_dc, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_TilePixelMap((TPWSOffScreenContext)in_dc, in_pane, in_pixmap, &rect, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fTilePixelMapProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_pixmap, &rect, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
		}
		PWS_OFF(TPL_OffScreen_TilePixelMap(PWS_GETPL(in_pane), in_pixmap, &rect, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y));
	}
}

SLIM_API void
PWSInvalRect(TAWSPane in_pane, TRect *in_r)
{
	TPL *pl;
	TRect rect;
	TBrowserPane *brpane;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);

	brpane = TPLPane_GetBrowserPane(in_pane);
	if (brpane) {
		brpane->fPaneFlag |= SLIM_PANE_HAS_INVALIDATED_RECT;
	} else {
		/* NullBrowser case */
	}
	TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE	
	if (TBrowserPane_Browser(brpane)->fEnableDrawAtOnce)
	{
		if (brpane->fPageLayout.fPageEditor.fImageDocodeDone) /* beirong_nds */
			TPL_AddInvalRect(pl, &rect);
	}
	else{
		TPL_AddInvalRect(pl, &rect);
	}
#else
	TPL_AddInvalRect(pl, &rect);
#endif
}

SLIM_API void
PWSUpdatePane(TAWSPane in_pane)
{
	TPL *pl;
	TBrowserPane *brpane;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	TBrowserWindow *brwin;
#endif
#endif

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);
	brpane = TPLPane_GetBrowserPane(in_pane);

/* for to update scrollbar without TBrowser_PanePaint */
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	brwin = TBrowserPane_BrowserWindow(brpane);
	if (!brwin->fApp->fEnableDrawAtOnce){
		TPLPane_Update(in_pane);
	}
#else
	TPLPane_Update(in_pane);
#endif
#else
	TPLPane_Update(in_pane);
#endif

	if (!TBrowserWindow_IsProgressActive(TBrowserPane_BrowserWindow(brpane))
		&& TPL_HasInvalRects(pl)) {
		/*
		 * When this function is called from the application by the Browser API,
		 * there is a possibility that the TBrowser_WakeUpApplication is not called. 
		 * The function is called here for safety. 
		 */
		TBrowser_WakeUpApplication(TBrowserPane_Browser(brpane));
	}
}

SLIM_API void
PWSSetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fSetPaneTitleProc)(PWS_GETNATIVEPANE(in_pane), in_title, in_charset);
	}else{
		/* Ugh!: What to do? */
	}
}

SLIM_API void
PWSShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show)
{
	TBrowserPane *brpane;
	TPageOutline *page_outline;

	brpane = TPLPane_GetBrowserPane(in_pane);
	if (!brpane) {
		/* NullBrowser case */
		return;
	}

	page_outline = TBrowserPane_PageOutline(brpane);
	if (!page_outline) {
		/* Maybe memory crisis case */
		return;
	}

	if (TPLPane_IsFrameSet(in_pane) || page_outline->fFlag & SLIM_OUTLINE_FRAMING) {
		/*
		 * The scrollbar of FrameSetPane need not be displayed.
		 * When it is necessary, it is displayed by the FramePane.
		 *
		 * Comparing TPageOutline::fFlag with SLIM_OUTLINE_FRAMING is for <todo:2598>.
		 * When TPLPane_ShowScrollBar() is called before TPLPane_SetFrameSetSchema(),
		 * TPLPane_IsFrameSet() returns false even if it was FrameSetPane.
		 */
		return;
	}

	if (in_which & SLIM_AWS_PANE_VSCROLL){
		TPLPane_ShowScrollBar(in_pane, slim_true, in_show);
	}
	if (in_which & SLIM_AWS_PANE_HSCROLL){
		TPLPane_ShowScrollBar(in_pane, slim_false, in_show);
	}
}

SLIM_API void
PWSSetPaneScrollPos(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom)
{
	if (in_which & SLIM_AWS_PANE_VSCROLL){
		TPLPane_SetScrollBarPos(in_pane, slim_true, in_start, in_len, in_denom);
	}
	if (in_which & SLIM_AWS_PANE_HSCROLL){
		TPLPane_SetScrollBarPos(in_pane, slim_false, in_start, in_len, in_denom);
	}
}

SLIM_API slim_bool
PWSNewSplitPane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	TPLPlate pane;

	pane = PLPlate_New(PWS_GETPL(in_base_pane), PLATE_CLASSID_PANE);
	if (!pane){
		*out_splitter = *out_pane = slim_nil;
		return slim_false;
	}
	*out_pane = pane;

	if (TPLPlate_IsFocused(in_base_pane)) {
		/* This case is not necessary to update frameselectborder. */
		TPL_SetFocusedPane(PWS_GETPL(in_base_pane), slim_nil);
	}

	if (out_splitter){
		*out_splitter = slim_nil;
		TPLPlate_SetParent(pane, in_base_pane);

		TPLSplitter_AddPane((TPLPlate)in_base_splitter, pane);

		TPLPane_SetType(pane, PLATE_PANETYPE_FRAME);
		TPLPane_SetDevice(pane, TPLPane_GetDevice(in_base_pane));
		TPLPane_SetRoot(pane, TPLPane_GetRoot(in_base_pane));
	}else{
		TPLPlate_SetParent(pane, in_base_pane);

		TPLSplitter_AddPane((TPLPlate)in_base_splitter, pane);

		TPLPane_SetType(pane, PLATE_PANETYPE_FRAMESET);
		TPLPane_SetDevice(pane, TPLPane_GetDevice(in_base_pane));
		TPLPane_SetRoot(pane, TPLPane_GetRoot(in_base_pane));
	}

	/*SLIM_DP(("NewSplitPane(): base_splitter:%08x, base_pane:%08x, pane:%08x", in_base_splitter, in_base_pane, pane));*/
	return slim_true;
}

SLIM_API slim_bool
PWSApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane)
{
	slim_bool ret;
	TRect rect;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	TBrowserWindow *brwin;
	TBrowserPane *brpane;
#endif
#endif

	/*SLIM_DP(("ApplyFrameSetSchema(): base_splitter:%08x, base_pane:%08x", in_base_splitter, in_base_pane));*/
	ret = TPLPane_SetFrameSetSchema((TPLPlate)in_base_pane, in_schema, in_pane);
	if (!ret){
		return ret;
	}

	TPLPlate_GetBoundRect(in_base_pane, &rect);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	brpane = TPLPane_GetBrowserPane((TPLPlate)in_base_pane);
	if (!brpane) {
		return slim_false;
	}
	brwin = TBrowserPane_BrowserWindow(brpane);
	if(!brwin->fApp->fEnableDrawAtOnce) {
		TPLPane_ForceFillWhite(in_base_pane);
	}
#else
	TPLPane_ForceFillWhite(in_base_pane);
#endif
#else
	TPLPane_ForceFillWhite(in_base_pane);
#endif
	TPLPane_Revalidate((TPLPlate)in_base_pane, rect.fWidth, rect.fHeight);

	return ret;
}

SLIM_API void
PWSCancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane)
{
	TPLPane_UnsetFrameSetSchema((TPLPlate)in_base_pane);
}

SLIM_API void
PWSDeleteSplitPane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
	SLIM_DP(("DeleteSplitPane(): pane:%08x  splitter:%08x", in_pane, in_splitter));

	SLIM_ASSERT(!PWS_ISNATIVE(in_pane));

	if (in_splitter){
		TPLPlate_Delete(in_splitter);
	}
	TPLPlate_Delete(in_pane);
}

SLIM_API slim_bool
PWSSelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select)
{
	TRect rect;
	TPL *pl;
	slim_int virtual_width, virtual_height;

	pl = TPLPlate_GetPL(in_pane);

	TPL_CloseDropDownList(pl);

	if (in_select){
		TPL_SetSelectedPane(pl, in_pane);

		TPLPlate_Show(in_root_pane, slim_false);
		TPLPlate_Show(in_pane, slim_true);
		TPLPlate_SetParent(in_pane, in_root_pane);

		TPLPlate_GetBoundRect(in_root_pane, &rect);
		TPLPane_SetBoundRect(in_pane, &rect);

		PWSGetPaneVirtualGeometryIncludeScrollbar(in_root_pane, &virtual_width, &virtual_height);
		TPLPane_SetVirtualSize(in_pane, virtual_width, virtual_height);
		TPLPane_Revalidate(in_pane, rect.fWidth, rect.fHeight);
	}else{
		TPL_SetSelectedPane(pl, slim_nil);

		if (PLATE_PANETYPE_IFRAME == TPLPane_GetType(in_pane)){
			TPLPlate_Show(in_pane, slim_false);
		}
		
		TPLPlate_SetParent(in_pane, in_parent_pane);
		TPLPane_ForceFillWhite(in_root_pane);

		TPLPlate_Show(in_parent_pane, slim_true);
		TPLPlate_GetBoundRect(in_parent_pane, &rect);
		TPLPane_Revalidate(in_parent_pane, rect.fWidth, rect.fHeight);

		TPLPlate_Show(in_root_pane, slim_true);
		TPLPane_CalcViewRect(in_root_pane);
		TBrowser_PaneResize(TPLPlate_GetBrowser(in_root_pane), TPLPane_GetBrowserPane(in_root_pane));
	}
	return slim_true;
}

SLIM_API slim_bool
PWSNewInsidePane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	TPLPlate pane, splitter;
	TPLGlobal *global;

	*out_splitter = *out_pane = slim_nil;

	splitter = PLPlate_New(PWS_GETPL(in_base_pane), PLATE_CLASSID_SPLITTER);
	if (!splitter){
		return slim_false;
	}
	TPLSplitter_SetRoot(splitter, TPLPane_GetRoot(in_base_pane));

	pane = PLPlate_New(PWS_GETPL(in_base_pane), PLATE_CLASSID_PANE);
	if (!pane){
		TPLPlate_Delete(splitter);
		return slim_false;
	}
	TPLPlate_SetParent(pane, in_base_pane);
	TPLPane_AppendChild(in_base_pane, pane);
	/*SLIM_DP(("NewInsidePane: %08x (parent:%08x)", pane, in_base_pane));*/
	TPLPane_SetRoot(pane, TPLPane_GetRoot(in_base_pane));
	TPLPane_SetType(pane, PLATE_PANETYPE_IFRAME);
	TPLPane_SetDevice(pane, TPLPane_GetDevice(in_base_pane));
	global = TPLPlate_GetGlobal(pane);
	TPLPane_SetScrollBarWidth(pane, global->fPref.fInsidePaneScrollBarWidth);
	
	*out_splitter = splitter;
	*out_pane = pane;

	TPLSplitter_AddPane(splitter, pane);

	return slim_true;
}

SLIM_API void
PWSDeleteInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
	TPLPlate parent;

	SLIM_ASSERT(!PWS_ISNATIVE(in_pane));

	/*SLIM_DP(("DeleteInsidePane: %08x", in_pane));*/

	parent = TPLPlate_GetParent(in_pane);
	TPLPane_RemoveChild(parent, in_pane);

	TPLPlate_Delete((TPLPlate)in_splitter);
	TPLPlate_Delete((TPLPlate)in_pane);
}

SLIM_API void
PWSShowInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show)
{
	TRect clip, view, intersect;
	/*SLIM_DP(("ShowInsidePane: %08x", in_pane));*/

	SLIM_ASSERT(!PWS_ISNATIVE(in_pane));

	TPLPlate_Show(in_pane, in_show);
	if (!in_show) {
		return;
	}

	TPLPane_GetViewRect(in_pane, &view);
	PWSGetRootPaneClipRect(in_pane, in_dc, &clip);
	if (TRect_IntersectRect(&view, &clip, &intersect)) {
		TPLPane_ConvertRectToLocal(in_pane, &intersect, &intersect);
		PWSSetClipRect(in_pane, in_dc, &intersect);
		TBrowser_PanePaint(TPLPlate_GetBrowser(in_pane), TPLPane_GetBrowserPane(in_pane), in_dc, &intersect);
		PWSSetRootPaneClipRect(in_pane, in_dc, &clip);
	}
}

SLIM_API void
PWSMoveInsidePaneTo(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y)
{
	slim_int x, y;

	SLIM_ASSERT(!PWS_ISNATIVE(in_pane));
	/*SLIM_DP(("PWSMoveInsidePaneTo(): pane: %08x (%d,%d)", in_pane, in_x, in_y));*/
	
	x = in_x;
	y = in_y;
	if (!TPLPane_IsBottomPane(in_pane)) {
		TPLPane_ConvertPositionToGlobal(TPLPlate_GetParent(in_pane), in_x, in_y, &x, &y);
	}
	TPLPlate_MoveTo(in_pane, x, y);
}

SLIM_API void
PWSResizeInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height)
{
	TRect rect;
	slim_int w, h, virtual_width, virtual_height;
	slim_bool need_revalidate;
	TBrowserPane *brpane;

	SLIM_ASSERT(!PWS_ISNATIVE(in_pane));

	TPLPlate_GetBoundRect(in_pane, &rect);
	if (rect.fWidth != in_width || rect.fHeight != in_height) {
		TPLPlate_Resize(in_pane, in_width, in_height);
		need_revalidate = slim_true;
	} else {
		need_revalidate = slim_false;
	}

	brpane = TPLPane_GetBrowserPane(in_pane);
	PWSGetPaneVirtualGeometryIncludeScrollbar(in_pane, &w, &h);
	TBrowserPane_GetIFrameVirtualSize(brpane, &virtual_width, &virtual_height);
	if (virtual_width < 0)
		virtual_width = -1;
	if (virtual_height < 0)
		virtual_height = -1;
	TPLPane_SetVirtualSize(in_pane, virtual_width, virtual_height);
	if (w != virtual_width || h != virtual_height)
		need_revalidate = slim_true;

	if (TBrowserPane_CheckColumnRenderingRevalidation(brpane))
		need_revalidate = slim_true;
	
	if (need_revalidate) {
		TPLPane_Revalidate(in_pane, in_width, in_height);
	}
}

SLIM_API void
PWSDrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style)
{
	TPL *pl;
	TRect outer, inner, outer2, inner2;
	slim_int left, right, top, bottom;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);

	if (PWS_ISNATIVE(in_pane)) {
		PWSCheckHoversOverWrite(in_pane, in_dc, in_outer_r);
		TPL_CalcDrawMagRect(pl, in_inner_r, &inner);
		TPL_CalcDrawMagRect(pl, in_outer_r, &outer);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawBorder((TPWSOffScreenContext)in_dc, in_pane, &outer, &inner, in_color, in_style));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawBorderProc)(PWS_GETNATIVEPANE(in_pane), in_dc, &outer, &inner, in_color, in_style));
		}
		PWS_OFF(TPL_OffScreen_DrawBorder(PWS_GETPL(in_pane), &outer, &inner, in_color, in_style));
	} else {
		left = in_inner_r->fX - in_outer_r->fX;
		right = (in_outer_r->fX + in_outer_r->fWidth) - (in_inner_r->fX + in_inner_r->fWidth);
		top = in_inner_r->fY - in_outer_r->fY;
		bottom = (in_outer_r->fY + in_outer_r->fHeight) - (in_inner_r->fY + in_inner_r->fHeight);

		TPLPane_ConvertRectToGlobal(in_pane, in_outer_r, &outer);
		PWSCheckHoversOverWrite(in_pane, in_dc, &outer);
		TRect_SetRect(&inner, &outer);
		TRect_InsetEdges(&inner, top, right, bottom, left);
		TPL_CalcDrawMagRect(pl, &inner, &inner2);
		TPL_CalcDrawMagRect(pl, &outer, &outer2);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawBorder((TPWSOffScreenContext)in_dc, in_pane, &outer2, &inner2, in_color, in_style));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawBorderProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &outer2, &inner2, in_color, in_style));
		}
		PWS_OFF(TPL_OffScreen_DrawBorder(PWS_GETPL(in_pane), &outer2, &inner2, in_color, in_style));
	}
}

SLIM_API void
PWSDrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size)
{
	TPL *pl;
	TRect rect, global;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	pl = TPLPlate_GetPL(in_pane);

	if (PWS_ISNATIVE(in_pane)) {
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		TPL_CalcDrawMagFocusOutlineRect(pl, in_pane, in_r, &rect, in_size);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawFocusOutline((TPWSOffScreenContext)in_dc, in_pane, &rect, in_size));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawFocusOutlineProc)(PWS_GETNATIVEPANE(in_pane), in_dc, &rect, in_size));
		}
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &global);
		PWSCheckHoversOverWrite(in_pane, in_dc, &global);
		TPL_CalcDrawMagFocusOutlineRect(pl, in_pane, &global, &rect, in_size);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawFocusOutline((TPWSOffScreenContext)in_dc, in_pane, &rect, in_size));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawFocusOutlineProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect, in_size));
		}
	}
}

SLIM_API void
PWSSetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
	slim_int shape;

	/* set native cursor */
	if (PWS_ISNATIVE(in_pane)){
		if (PWS_GETIF(in_pane)->fSetCursorProc){
			(PWS_GETIF(in_pane)->fSetCursorProc)(in_window, PWS_GETNATIVEPANE(in_pane), in_info);
		}
	}else{
		if (PWS_GETIF(in_pane)->fSetCursorProc){
			(PWS_GETIF(in_pane)->fSetCursorProc)(in_window, PWS_GETNATIVEROOT(in_pane), in_info);
		}
	}

	/* set virtual cursor */
	if (TAWSCursorInfo_AWSEmbedWindow(in_info) != slim_nil) {
		shape = TAWSCursorInfo_ContextShape(in_info);
	} else {
		shape = TAWSCursorInfo_StyleShape(in_info);
		if (shape == SLIM_CURSOR_SHAPE_AUTO)
			shape = TAWSCursorInfo_ContextShape(in_info);
	}
	if (shape == SLIM_CURSOR_SHAPE_UNCERTAIN){
		/* TODO: When mouse cursor is on compo, this shape is set sometimes (very rarely).  */
		return;
	}
	TPL_SwitchCursor(TPLPlate_GetPL(in_pane), shape); /* in_pane ok? */
}

SLIM_API void
PWSGetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol, slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	if (PWS_ISNATIVE(in_pane)) {
		(PWS_GETIF(in_pane)->fGetSymbolMarkerMetricsProc)(PWS_GETNATIVEPANE(in_pane), in_font, in_symbol, out_width, out_ascent, out_descent);
	} else {
		(PWS_GETIF(in_pane)->fGetSymbolMarkerMetricsProc)(PWS_GETNATIVEROOT(in_pane), in_font, in_symbol, out_width, out_ascent, out_descent);
	}
}

SLIM_API void
PWSDrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TPL *pl;
	TRect rect, global;
	TAWSFont maged_font;

	if (!TPLPane_HasView(in_pane)){
		return;
	}

	/* TODO: peephole */

	pl = TPLPlate_GetPL(in_pane);
	maged_font = TPL_GetDrawMagFont(pl, in_font, slim_nil);

	if (PWS_ISNATIVE(in_pane)) {
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		TPL_CalcDrawMagRect(pl, in_r, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawSymbolMarker((TPWSOffScreenContext)in_dc, in_pane, maged_font, in_symbol, &rect, in_color));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawSymbolMarkerProc)(PWS_GETNATIVEPANE(in_pane), in_dc, maged_font, in_symbol, &rect, in_color));
		}
		PWS_OFF(TPL_OffScreen_DrawSymbolMarker(PWS_GETPL(in_pane), maged_font, in_symbol, &rect, in_color));
	} else {
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &global);
		PWSCheckHoversOverWrite(in_pane, in_dc, &global);
		TPL_CalcDrawMagRect(pl, &global, &rect);
		if (PWS_ISOFFSCREENMODE(in_pane)) {
			PWS_DRAWROOT(TPWSOffScreenContext_DrawSymbolMarker((TPWSOffScreenContext)in_dc, in_pane, maged_font, in_symbol, &rect, in_color));
		} else {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fDrawSymbolMarkerProc)(PWS_GETNATIVEROOT(in_pane), in_dc, maged_font, in_symbol, &rect, in_color));
		}
		PWS_OFF(TPL_OffScreen_DrawSymbolMarker(PWS_GETPL(in_pane), maged_font, in_symbol, &rect, in_color));
	}
}

SLIM_API void
PWSScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect scroll_rect, content, bound, visible, view, intersect, content_local, frame_select_border[4];
	slim_bool enable_check_overlap;
	slim_int  num, i;
	TPLPlate cursor;
	TPL *pl;

#ifdef SLIM_CONFIG_DEBUG
	if (!PWS_GETIF(in_pane)->fCopyAreaProc){
		SLIM_ASSERT(slim_false);		  /* CopyAreaProc is mandatory */
	}
#endif
		
	pl = TPLPlate_GetPL(in_pane);
	cursor = TPL_GetCursor(pl);

	if (PWS_ISNATIVE(in_pane)) {
		PWSCheckHoversOverWrite(in_pane, in_dc, in_r);
		if (!TPL_AppendScrollPane(pl, in_pane)) {
			PWSCopyArea(in_pane, in_dc, in_r, in_dx, in_dy);
		}
		TPLPane_Scroll(in_pane, in_dc, in_dx, in_dy);
		if (TPLPlate_IsShow(cursor)) {
			TPLPlate_GetBoundRect(cursor, &bound);
			if (TRect_IntersectRect(in_r, &bound, &intersect)) {
				PWSInvalRect(in_pane, &intersect);
			}
		}
		TPL_ScrollInvalRegion(TPLPlate_GetPL(in_pane), in_pane, in_r, in_dx, in_dy);
	} else {
		TPLPlate_GetContentRect(in_pane, &content);
		TPLPane_ConvertRectToLocal(in_pane, &content, &content_local);
#ifdef PLATE_CONFIG_SPEEDUP_IFRAMESCROLL
		enable_check_overlap = slim_true;
#else
		enable_check_overlap = slim_false;
#endif
		if (TPLPane_IsNeedParentUpdate(in_pane, enable_check_overlap)) {
			/* When the object overlaps mutually, the CopyAreaProc should not use. */
			TPLPane_GetViewRect(in_pane, &scroll_rect);
			TPLPane_ConvertRectToLocal(in_pane, &scroll_rect, &scroll_rect);
			PWSInvalRect(in_pane, &scroll_rect);
		} else if (TPLPane_GetVisibleContentRect(in_pane, in_r, &intersect)) {
			TPLPane_ConvertRectToGlobal(in_pane, &intersect, &scroll_rect);
			PWSCheckHoversOverWrite(in_pane, in_dc, &scroll_rect);
			if (!TPL_AppendScrollPane(pl, in_pane)) {
				PWSCopyArea(in_pane, in_dc, &scroll_rect, in_dx, in_dy);
			}
			if (TPLPlate_IsShow(cursor)) {
				TPLPlate_GetBoundRect(cursor, &bound);
				if (TRect_IntersectRect(&scroll_rect, &bound, &intersect)) {
					PWSInvalRect(TPL_GetBottomPane(pl), &intersect);
				}
			}
			TPL_ScrollInvalRegion(TPLPlate_GetPL(in_pane), in_pane, &scroll_rect, in_dx, in_dy);

			TPLPane_GetViewRect(in_pane, &view);
			TPLPane_ConvertRectToLocal(in_pane, &view, &view);
			TPLPane_GetVisibleRect(in_pane, slim_nil, &visible);
			num = TRect_SubRect(&content_local, &visible, frame_select_border);
			for (i = 0; i < num; i++) {
				TRect_Offset(&frame_select_border[i], in_dx, in_dy);
				if (TRect_IntersectRect(&frame_select_border[i], &view, &intersect)) {
					PWSInvalRect(in_pane, &intersect);
				}
			}
		}
		TPLPane_Scroll(in_pane, in_dc, in_dx, in_dy);
	}
}

SLIM_API void
PWSCopyArea(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect rect;

	if (PWS_ISNATIVE(in_pane)){
		if (in_dx != 0){
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fCopyAreaProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_r, in_dx, 0));
		}
		if (in_dy != 0){
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fCopyAreaProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_r, 0, in_dy));
		}
	}else{
		TPLPane_ConvertRectToGlobal(in_pane, in_r, &rect);
		if (in_dx != 0) {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fCopyAreaProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect, in_dx, 0));
		}
		if (in_dy != 0 ) {
			PWS_DRAWROOT((PWS_GETIF(in_pane)->fCopyAreaProc)(PWS_GETNATIVEROOT(in_pane), in_dc, &rect, 0, in_dy));
		}
	}
}

SLIM_API slim_bool
PWSWMLDoButtonAdd(TAWSPane in_pane, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_type, slim_bool in_option, slim_pix in_pix)
{
	if (PWS_ISNATIVE(in_pane)){
		return (PWS_GETIF(in_pane)->fWMLDoButtonAddProc)(PWS_GETNATIVEPANE(in_pane), in_s, in_l, in_charset, in_type, in_option, in_pix);
	}else{
		return (PWS_GETIF(in_pane)->fWMLDoButtonAddProc)(PWS_GETNATIVEROOT(in_pane), in_s, in_l, in_charset, in_type, in_option, in_pix);
	}
}

SLIM_API void
PWSWMLDoButtonRemoveAll(TAWSPane in_pane)
{
	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fWMLDoButtonRemoveAllProc)(PWS_GETNATIVEPANE(in_pane));
	}else{
		(PWS_GETIF(in_pane)->fWMLDoButtonRemoveAllProc)(PWS_GETNATIVEROOT(in_pane));
	}
}

#ifdef SLIM_CONFIG_DEBUG
SLIM_API void
PWSFrameRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color)
{
	if (!TPLPane_HasView(in_pane)){
		return;
	}

	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fFrameRectProc)(PWS_GETNATIVEPANE(in_pane), in_dc, in_r, in_thick, in_color);
	}else{
		(PWS_GETIF(in_pane)->fFrameRectProc)(PWS_GETNATIVEROOT(in_pane), in_dc, in_r, in_thick, in_color);
	}
}

SLIM_API void
PWSNotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
	if (PWS_ISNATIVE(in_pane)){
		(PWS_GETIF(in_pane)->fNotifyElementProc)(PWS_GETNATIVEPANE(in_pane), in_pix);
	}else{
		(PWS_GETIF(in_pane)->fNotifyElementProc)(PWS_GETNATIVEROOT(in_pane), in_pix);
	}
}
#endif

SLIM_API slim_bool
PWSChangeChildPaneType(TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane)
{
	return slim_false;
}

static TAWSControl
PWSNewPlateControl(TAWSControlInfo *in_info, slim_int in_class_id)
{
	TPLPlate control, pane;

	pane = (TPLPlate)(in_info->fAWSPane);
	control = PLPlate_New(TPLPlate_GetPL(pane), in_class_id);
	if (!control){
		return slim_nil;
	}
	if (!TPLPlate_SetControlInfo(control, in_info)){
		TPLPlate_Delete(control);
		return slim_nil;
	}

	return (TAWSControl)control;
}

static TAWSControl
PWSNewSelectControl(TAWSControlInfo *in_info)
{
	TPLPlate control, dropdown;
	iTPLPlate *idropdown;

	/*
	 * The default value of in_info->fSize is decided by the fSingleSelectDefaultSize of TBrowserPref.
	 * In the case of multiple, it dicides by the fMultipleSelectDefaultSize.
	 * The if-condition of the choice and the list is WAVE-AWS compatible.
	 */
	if (in_info->fSize != 1) {
		return PWSNewPlateControl(in_info, PLATE_CLASSID_LIST);
	}
	
	control = PWSNewPlateControl(in_info, PLATE_CLASSID_CHOICE);
	if (control) {
		dropdown = TPLChoice_GetDropDownList(control);
		SLIM_ASSERT(dropdown != slim_nil);

		TPLPlate_SetParent(dropdown, PWS_GETROOTPANE(in_info->fAWSPane));
		idropdown = TPLPlate_Lock(dropdown);
		if (!TPWSPageInputEventListener_Initialize(&idropdown->fEventListener, TPLPane_GetBrowserPane(in_info->fAWSPane), in_info->fPageInputPix)){
			TPLPlate_Unlock(dropdown);
			TPLPlate_Delete(control);
			return slim_nil;
		}
		TPLPlate_Unlock(dropdown);
	}
	
	return (TAWSControl)control;
}

SLIM_API void
PWSDeleteControl(TAWSPane in_pane, TAWSControl in_control, slim_int in_type)
{
	iTPLPlate *iplate;
	TPLPlate pre_target_compo;
	TPL *pl;

	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	TPLPane_RemoveChild(in_pane, in_control);
	iplate = TPLPlate_Lock((TPLPlate)in_control);
	TPWSEventListener_Finalize(&iplate->fEventListener);
	TPLPlate_Unlock((TPLPlate)in_control);

	switch (in_type){
	case SLIM_PAGEINPUT_HIDDEN:
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_IMAGE:
		break;

	default:
		pl = TPLPlate_GetPL((TPLPlate)in_pane);
		pre_target_compo = TPL_GetMouseTargettingCompo(pl);
		if (pre_target_compo){
			if ((pre_target_compo == (TPLPlate)in_control)||
				(TPLPlate_IsClassId(in_control, PLATE_CLASSID_CHOICE) && pre_target_compo == TPL_GetDropDownList(pl))){
				TPL_SetMouseTargettingCompo(pl, slim_nil);
			}
		}
		if (TPWSControl_IsEditing(in_control))
			TPLPlate_LeaveCompo(in_control);
		TPLPlate_Delete(in_control);
		break;
	}
}

SLIM_API TAWSControl
PWSNewControl(TAWSControlInfo *in_info)
{
	TPLPlate control;
	iTPLPlate *iplate;
	TBrowserPane *brpane;

	control = slim_nil;
	switch(in_info->fInputType){
	case SLIM_PAGEINPUT_HIDDEN:
		return slim_nil;
	case SLIM_PAGEINPUT_OPTION:
	case SLIM_PAGEINPUT_IMAGE:
		return slim_nil;

	case SLIM_PAGEINPUT_BUTTON:
	case SLIM_PAGEINPUT_SUBMIT:
	case SLIM_PAGEINPUT_RESET:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_BUTTON);
		break;

	case SLIM_PAGEINPUT_CHECKBOX:
	case SLIM_PAGEINPUT_RADIO:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_CHECK);
		break;

	case SLIM_PAGEINPUT_TEXT:
	case SLIM_PAGEINPUT_PASSWORD:
	case SLIM_PAGEINPUT_TEXTAREA:
	case SLIM_PAGEINPUT_NUMBER:
	case SLIM_PAGEINPUT_DATETIME:
	case SLIM_PAGEINPUT_DATE:
	case SLIM_PAGEINPUT_MONTH:
	case SLIM_PAGEINPUT_WEEK:
	case SLIM_PAGEINPUT_TIME:
	case SLIM_PAGEINPUT_DATETIME_LOCAL:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_TEXT);
		break;

	case SLIM_PAGEINPUT_SELECT:
		control = PWSNewSelectControl(in_info);
		break;

	case SLIM_PAGEINPUT_FILE:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_FILESELECT);
		break;

	case SLIM_PAGEINPUT_SCROLLBAR:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_SCROLLBAR);
		break;

	case SLIM_PAGEINPUT_DATALIST:
		control = PWSNewPlateControl(in_info, PLATE_CLASSID_LIST);
		if (control) {
			TPLPlate_SetParent(control, PWS_GETROOTPANE(in_info->fAWSPane));
			TPLPane_AppendChild(in_info->fAWSPane, control);
			TPLPlate_SetPix(control, in_info->fPageInputPix);
			TPLPlate_SetVisible(control, slim_false);
		}
		return control;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (control){
		brpane = TPLPane_GetBrowserPane(in_info->fAWSPane);
		iplate = TPLPlate_Lock(control);
		if (!TPWSPageInputEventListener_Initialize(&iplate->fEventListener, brpane, in_info->fPageInputPix)){
			TPLPlate_Unlock(control);
			PWSDeleteControl(in_info->fAWSPane, control, in_info->fInputType);
			return slim_nil;

		}
		TPLPlate_Unlock(control);

		TPLPlate_SetParent(control, in_info->fAWSPane);
		TPLPane_AppendChild(in_info->fAWSPane, control);

		TPLPlate_SetPix(control, in_info->fPageInputPix);
	}
	return control;
}

SLIM_API slim_bool
PWSSetControlValue(TAWSControl in_control, TPageInputValue *in_value)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_STYLE_READONLY:
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TPWSControl_IsEditing(in_control))
			TPLPlate_LeaveCompo(in_control);
		break;
#ifndef PLATE_CONFIG_USE_TEXTALIGN
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		return slim_false;
#endif
	}

	return TPLPlate_SetControlValue((TPLPlate)in_control, in_value);
}

SLIM_API slim_bool
PWSGetControlValue(TAWSControl in_control, TPageInputValue *out_value)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	return TPLPlate_GetControlValue((TPLPlate)in_control, out_value);
}

SLIM_API slim_bool 
PWSAddSelectItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	if (TPLPlate_IsClassId(in_control, PLATE_CLASSID_LIST)) {
		return TPLList_AddItem(in_control, in_info, in_next_info);
	} else {
		return TPLChoice_AddItem(in_control, in_info, in_next_info);
	}
}

SLIM_API slim_bool 
PWSRemoveSelectItem(TAWSControl in_control, slim_pix in_option_pix, slim_int in_index)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	if (TPLPlate_IsClassId(in_control, PLATE_CLASSID_LIST)) {
		return TPLList_RemoveItem(in_control, in_option_pix, in_index);
	} else {
		return TPLChoice_RemoveItem(in_control, in_option_pix, in_index);
	}
}

SLIM_API slim_bool
PWSAddOptGroup(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	if (TPLPlate_IsClassId(in_control, PLATE_CLASSID_LIST)) {
		return TPLList_AddOptGroup(in_control, in_info, in_next_info, out_awsoptgroup);
	} else {
		return TPLChoice_AddOptGroup(in_control, in_info, in_next_info, out_awsoptgroup);
	}
}

SLIM_API slim_bool
PWSRemoveOptGroup(TAWSControl in_control, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	if (TPLPlate_IsClassId(in_control, PLATE_CLASSID_LIST)) {
		return TPLList_RemoveOptGroup(in_control, in_optgroup_pix, in_awsoptgroup);
	} else {
		return TPLChoice_RemoveOptGroup(in_control, in_optgroup_pix, in_awsoptgroup);
	}
}

SLIM_API void
PWSShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	TPLPlate_Show((TPLPlate)in_control, in_show);
	if (in_show){
		TPLPlate_Draw((TPLPlate)in_pane, (TPLDrawContext)in_dc, (TPLPlate)in_control, in_show);
	}
}

SLIM_API void
PWSMoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y)
{
	SLIM_ASSERT(!PWS_ISNATIVE(in_control));

	TPLPlate_MoveTo(in_control, in_x, in_y);
}

SLIM_API void
PWSEnterControlEdit(TAWSPane in_pane, TAWSControl in_control)
{
	if (in_control){
		if (TPLPlate_IsShow((TPLPlate)in_control) && !TPWSControl_IsEditing(in_control)){
			TPLPlate_Focus(in_control);
			TPLPlate_EnterCompo(in_control);
		}
	}else{
		TPLPlate focus;
		focus = TPL_GetFocusedTarget(TPLPlate_GetPL(in_pane));
		if (focus){
			if (TPLPlate_Blur(focus)) {
				TPLPlate_Inval(focus);
			}
		}
	}
}

SLIM_API void 
PWSNotifyFocus(TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
	TAWSPane focused_pane, blur_pane, prev_focused_pane;

	if (in_blur_control){
		if (TPLPlate_Blur(in_blur_control)) {
			TPLPlate_Inval(in_blur_control);	
		}		
	}
	if (in_blur_pane && !PWS_ISNATIVE(in_blur_pane)){
		TPLPlate_Blur(in_blur_pane);
		if (!TPLPane_IsBottomPane(in_blur_pane)) {
			TPLPane_InvalFrameSelectBorder(in_blur_pane);
		}
	}

	SLIM_ASSERT(in_focused_pane != slim_nil);
	if (PWS_ISNATIVE(in_focused_pane)){
		focused_pane = PWS_GETNATIVEPANE(in_focused_pane);
	}else{
		focused_pane = PWS_GETNATIVEROOT(in_focused_pane);
	}
	if (in_blur_pane){
		if (PWS_ISNATIVE(in_blur_pane)){
			blur_pane = PWS_GETNATIVEPANE(in_blur_pane);
		}else{
			blur_pane = PWS_GETNATIVEROOT(in_blur_pane);
		}
	}else{
		blur_pane = in_blur_pane;
	}
	if (PWS_GETIF(in_focused_pane)->fNotifyFocusProc) {
		(PWS_GETIF(in_focused_pane)->fNotifyFocusProc)(in_focused_window, focused_pane, in_focused_control,
													   in_blur_window, blur_pane, in_blur_control);
	}

	if (in_focused_pane && !PWS_ISNATIVE(in_focused_pane)){
		TPLPlate_Focus(in_focused_pane);
		TPLPane_InvalFrameSelectBorder(in_focused_pane);
	}else{
		/* Ugh!: If iframe's pane is focused, It is not set to in_blur_pane. */
		prev_focused_pane = TPL_GetFocusedPane(PWS_GETPL(in_focused_pane));
		if (prev_focused_pane){
			TPLPane_InvalFrameSelectBorder(prev_focused_pane);
		}
		TPL_SetFocusedPane(PWS_GETPL(in_focused_pane), slim_nil);
	}

	if (in_focused_control){
		if (TPLPlate_Focus(in_focused_control)){
			TPLPlate_Inval(in_focused_control);
		}
	}
}

SLIM_API TAWSEmbedWindow
PWSEmbedNewWindow(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_browser_pane, slim_pix in_pix, TAWSEmbedInfo *inout_info)
{
	TPLPlate pane;
	iTPLPlate *iplate;

	pane = PLPlate_New(PWS_GETPL(in_pane), PLATE_CLASSID_PANE);
	if (!pane){
		return slim_nil;
	}
	TPLPlate_SetParent(pane, in_pane);

	iplate = TPLPlate_Lock(pane);
	if (!TPWSEmbedWindowEventListener_Initialize(&iplate->fEventListener, in_browser_pane, in_pix)){
		TPLPlate_Unlock(pane);
		TPLPlate_Delete(pane);
		return slim_nil;
	}
	TPLPlate_Unlock(pane);

	inout_info->fCompatWindow = (slim_opaque)pane;

	TPLPane_SetRoot(pane, TPLPane_GetRoot(in_pane));
	TPLPane_SetBrowserPane(pane, in_browser_pane);
	TPLPane_SetPix(pane, in_pix);
	TPLPlate_Resize(pane, in_width, in_height);

	TPLPane_AppendChild(in_pane, pane);
	TPLPane_SetType(pane, PLATE_PANETYPE_EMBEDWIN);

	return pane;
}

SLIM_API void
PWSEmbedDeleteWindow(TAWSEmbedWindow in_embed_window)
{
	iTPLPlate *iplate;
	TPLPlate parent;

	parent = TPLPlate_GetParent(in_embed_window);
	TPLPane_RemoveChild(parent, in_embed_window);

	iplate = TPLPlate_Lock((TPLPlate)in_embed_window);
	TPWSEventListener_Finalize(&iplate->fEventListener);
	TPLPlate_Unlock((TPLPlate)in_embed_window);
	TPLPlate_Delete(in_embed_window);
}

SLIM_API void
PWSEmbedMoveWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_x, slim_int in_y)
{
	slim_int x, y;

	SLIM_ASSERT(!PWS_ISNATIVE(in_embed_window));
	SLIM_ASSERT(in_pane == TPLPlate_GetParent(in_embed_window));

	TPLPane_ConvertPositionToGlobal(in_pane, in_x, in_y, &x, &y);
	TPLPlate_MoveTo(in_embed_window, x, y);
}

SLIM_API void
PWSEmbedResizeWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_width, slim_int in_height)
{
	TPL *pl;

	pl = TPLPlate_GetPL(in_pane);

	SLIM_ASSERT(!PWS_ISNATIVE(in_embed_window));
	if (TPL_IsEnableDrawMag(pl) && TPL_IgnoreDrawMag(pl)) {
		TPLPane_SetResizedEmbed(in_embed_window, slim_true);
	} else {
		TPLPane_SetResizedEmbed(in_embed_window, slim_false);	
		TPLPlate_Resize(in_embed_window, in_width, in_height);
	}
}

SLIM_API void
PWSEmbedShowWindow(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed_window, slim_bool in_show)
{
	TPL *pl;
	TRect clip, view, intersect;

	TPLPlate_Show((TPLPlate)in_embed_window, in_show);
	if (!in_show) {
		return;
	}

	pl = TPLPlate_GetPL(in_pane);
	TPL_DrawMagResizeEmbed(pl, in_pane, in_embed_window);

	TPLPane_GetViewRect(in_embed_window, &view);
	PWSGetRootPaneClipRect(in_embed_window, in_dc, &clip);
	if (TRect_IntersectRect(&view, &clip, &intersect)) {
		if (TPL_IsEnableDrawMag(pl)) {
			PWSSetRootPaneClipRect(in_embed_window, in_dc, &intersect);		
			TPL_CalcDrawMagRect(pl, &intersect, &intersect);
			TPLPane_ConvertDrawMagRectToEmbedRect(in_embed_window, &intersect, &intersect);
			TBrowser_EmbedNotifyPaint(TPLPlate_GetBrowser(in_embed_window), TPLPane_GetBrowserPane(in_embed_window), TPLPane_GetPix(in_embed_window), &intersect, in_dc);
			PWSSetRootPaneClipRect(in_embed_window, in_dc, &clip);
		} else {
			TPLPane_ConvertRectToLocal(in_embed_window, &intersect, &intersect);
			PWSSetClipRect(in_embed_window, in_dc, &intersect);
			TBrowser_EmbedNotifyPaint(TPLPlate_GetBrowser(in_embed_window), TPLPane_GetBrowserPane(in_embed_window), TPLPane_GetPix(in_embed_window), &intersect, in_dc);
			PWSSetRootPaneClipRect(in_embed_window, in_dc, &clip);
		}
	}
}

SLIM_API void
PWSEmbedRequestNativeFocus(TAWSPane in_pane, TAWSEmbedWindow in_embed_window)
{
	TPLPlate focused;

	if (in_embed_window) {
		TPLPlate_Focus(in_embed_window);
		return;
	}

	/* blur case */
	focused = TPL_GetFocusedTarget(TPLPlate_GetPL(in_pane));
	if (focused) {
		if (TPLPlate_IsPane(focused)) {
			if (TPLPane_GetType(focused) == PLATE_PANETYPE_EMBEDWIN) {
				TPLPlate_Blur(focused);
			}
		}
	}
	TPLPlate_Focus(in_pane);
}

SLIM_API TAWSFont
PWSEmbedFindFont(TAWSEmbedWindow in_embed_window, TFontDatabaseFont *in_db_font, slim_int in_actual_size, slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	return PWSFindFont((TAWSPane)in_embed_window, in_db_font, in_actual_size, in_font_family, in_font_style, in_charset);
}

SLIM_API void
PWSEmbedDrawText(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	TPL *pl;
	TRect local, rect;
	TDrawTextInfo text_info;

	pl = TPLPlate_GetPL(in_embed_window);
	if (!TPL_IsEnableDrawMag(pl)) {
		slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
		text_info.fMode = SLIM_AWS_TEXT_DIRECTION_LTR|SLIM_AWS_TEXT_BIDI_NORMAL;
		PWSDrawText((TAWSPane)in_embed_window, in_dc, in_s, in_len, &text_info);
		return;
	}

	TRect_SetXYWH(&local, in_info->fX, in_info->fY, in_info->fWidth, in_info->fHeight);
	TPLPane_ConvertEmbedRectToDrawMagRect(in_embed_window, &local, &rect);
	TPL_SetIgnoreDrawMag(pl, slim_true);
	slim_memcpy(&text_info, in_info, sizeof(TDrawTextInfo));
	text_info.fX = rect.fX;
	text_info.fY = rect.fY;
	text_info.fWidth = rect.fWidth;
	text_info.fHeight = rect.fHeight;
	text_info.fMode = SLIM_AWS_TEXT_DIRECTION_LTR|SLIM_AWS_TEXT_BIDI_NORMAL;
	PWSDrawText(TPL_GetBottomPane(pl), in_dc, in_s, in_len, &text_info);
	TPL_SetIgnoreDrawMag(pl, slim_false);
}

SLIM_API void
PWSEmbedFillRect(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TPL *pl;
	TRect rect;

	pl = TPLPlate_GetPL(in_embed_window);
	if (!TPL_IsEnableDrawMag(pl)) {
		PWSFillRect((TAWSPane)in_embed_window, in_dc, in_r, in_color);
		return;
	}

	TPLPane_ConvertEmbedRectToDrawMagRect(in_embed_window, in_r, &rect);
	TPL_SetIgnoreDrawMag(pl, slim_true);
	PWSFillRect(TPL_GetBottomPane(pl), in_dc, &rect, in_color);
	TPL_SetIgnoreDrawMag(pl, slim_false);
}

SLIM_API void
PWSEmbedBitBlt(TAWSEmbedWindow in_embed_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	TPL *pl;
	TRect rect;

	pl = TPLPlate_GetPL(in_embed_window);
	if (!TPL_IsEnableDrawMag(pl)) {
		PWSBitBlt((TAWSPane)in_embed_window, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
		return;
	}

	TPLPane_ConvertEmbedRectToDrawMagRect(in_embed_window, in_r, &rect);
	TPL_SetIgnoreDrawMag(pl, slim_true);
	PWSBitBlt(TPL_GetBottomPane(pl), in_dc, in_pixmap, &rect, in_src_x, in_src_y);
	TPL_SetIgnoreDrawMag(pl, slim_false);
}

SLIM_API void
PWSEmbedInvalRect(TAWSEmbedWindow in_embed_window, TRect *in_r)
{
	TPL *pl;
	TRect inval;

	if (!TPLPane_HasView(in_embed_window)){
		return;
	}

	pl = TPLPlate_GetPL(in_embed_window);
	if (!TPL_IsEnableDrawMag(pl)) {
		PWSInvalRect(in_embed_window, in_r);
		return;	
	}

	TPL_CalcDrawDemagRect(pl, in_r, &inval);
	TPLPane_ConvertRectToGlobal(in_embed_window, &inval, &inval);
	PWSInvalRect(TPL_GetBottomPane(pl), &inval);
}

SLIM_API void
PWSEmbedUpdateWindow(TAWSEmbedWindow in_embed_window)
{
	TPL *pl;

	if (!TPLPane_HasView(in_embed_window)) {
		return;
	}

	pl = TPLPlate_GetPL(in_embed_window);
	if (!TPL_IsEnableDrawMag(pl)) {
		PWSUpdatePane(in_embed_window);
		return;
	}

	PWSUpdatePane(TPL_GetBottomPane(pl));
}

/* -- PWS Interface */

SLIM_API void
TPWSInterface_Init(TPWSInterface *self)
{
	if (self){
		slim_memset(self, 0, sizeof(TPWSInterface));
	}
}

SLIM_API void
TPWSEmbedInterface_Init(TPWSEmbedInterface *self)
{
	if (self){
		slim_memset(self, 0, sizeof(TPWSEmbedInterface));
	}
}

void
PWS_SetInterface(TAWSInterface *out_awsif, TAWSEmbedInterface *out_awsembedif, TPWSInterface *in_pwsif, TPWSEmbedInterface *in_pwsembedif)
{
	TAWSInterface_Init(out_awsif);
	TAWSEmbedInterface_Init(out_awsembedif);

	out_awsif->fDeviceCaps = in_pwsif->fDeviceCaps;

	out_awsif->fFontDatabase = in_pwsif->fFontDatabase;

	out_awsif->fGetButtonLabelProc = in_pwsif->fGetButtonLabelProc;
	out_awsif->fFindFontProc = PWSFindFont;
	out_awsif->fForgetFontProc = in_pwsif->fForgetFontProc;
	out_awsif->fGetFontMetricsInfoProc = PWSGetFontMetricsInfo;
	out_awsif->fGetFontCharWidthInfoProc = PWSGetFontCharWidthInfo;
	out_awsif->fGetCharsWidthProc = PWSGetCharsWidth;
	out_awsif->fGetDrawContextProc = PWSGetDrawContext;
	out_awsif->fReleaseDrawContextProc = PWSReleaseDrawContext;
#ifndef ENABLE_DISPLAY_DRAWING_RECT
	out_awsif->fInvalRectProc = PWSInvalRect;
#else
	out_awsif->fInvalRectProc = nf3_pws_InvalRect;
#endif
	out_awsif->fBitBltProc = PWSBitBlt;
#ifdef USE_EXT_RESIZE
    out_awsif->fStretchBitBltProc = PWSStretchBitBlt;
#endif /*USE_EXT_RESIZE*/
	out_awsif->fDrawTextProc = PWSDrawText;
	out_awsif->fSetBrowserPaneProc = PWSSetBrowserPane;
	out_awsif->fGetPaneGeometryProc = PWSGetPaneGeometry;
	out_awsif->fGetPaneVirtualGeometryProc = PWSGetPaneVirtualGeometry;
	out_awsif->fGetPaneScrollBarSizeProc = PWSGetPaneScrollBarSize;
	out_awsif->fGetPanePositionProc = PWSGetPanePosition;
	out_awsif->fFillRectProc = PWSFillRect;
	out_awsif->fTilePixelMapProc = PWSTilePixelMap;
	out_awsif->fUpdatePaneProc = PWSUpdatePane;
	out_awsif->fNewWindowProc = in_pwsif->fNewWindowProc;
	out_awsif->fDeleteWindowProc = in_pwsif->fDeleteWindowProc;
	out_awsif->fSetPaneTitleProc = PWSSetPaneTitle;
	out_awsif->fShowPaneScrollProc = PWSShowPaneScroll;
	out_awsif->fSetPaneScrollPosProc = PWSSetPaneScrollPos;
	out_awsif->fNewSplitPaneProc = PWSNewSplitPane;
	out_awsif->fApplyFrameSetSchemaProc = PWSApplyFrameSetSchema;
	out_awsif->fCancelFrameSetSchemaProc = PWSCancelFrameSetSchema;
	out_awsif->fDeleteSplitPaneProc = PWSDeleteSplitPane;
	out_awsif->fSelectPaneProc = PWSSelectPane;
	out_awsif->fNewInsidePaneProc = PWSNewInsidePane;
	out_awsif->fShowInsidePaneProc = PWSShowInsidePane;
	out_awsif->fDeleteInsidePaneProc = PWSDeleteInsidePane;
	out_awsif->fMoveInsidePaneToProc = PWSMoveInsidePaneTo;
	out_awsif->fResizeInsidePaneProc = PWSResizeInsidePane;
	out_awsif->fChangeChildPaneTypeProc = PWSChangeChildPaneType;
	out_awsif->fNewControlProc = PWSNewControl;
	out_awsif->fSetControlValueProc = PWSSetControlValue;
	out_awsif->fGetControlValueProc = PWSGetControlValue;
	out_awsif->fAddSelectItemProc = PWSAddSelectItem;
	out_awsif->fRemoveSelectItemProc = PWSRemoveSelectItem;
	out_awsif->fAddOptGroupProc = PWSAddOptGroup;
	out_awsif->fRemoveOptGroupProc = PWSRemoveOptGroup;
	out_awsif->fShowControlProc = PWSShowControl;
	out_awsif->fMoveControlToProc = PWSMoveControlTo;
	out_awsif->fDeleteControlProc = PWSDeleteControl;
	out_awsif->fDrawBorderProc = PWSDrawBorder;
	out_awsif->fSetCursorProc = PWSSetCursor;
	out_awsif->fDrawFocusOutlineProc = PWSDrawFocusOutline;
	out_awsif->fEnterControlEditProc = PWSEnterControlEdit;
	out_awsif->fNotifyFocusProc = PWSNotifyFocus;
	out_awsif->fGetSymbolMarkerMetricsProc = PWSGetSymbolMarkerMetrics;
	out_awsif->fDrawSymbolMarkerProc = PWSDrawSymbolMarker;
	out_awsif->fGetClipRectProc = PWSGetClipRect;
	out_awsif->fSetClipRectProc = PWSSetClipRect;
	out_awsif->fScrollPaneProc = PWSScrollPane;
	out_awsif->fCopyAreaProc = slim_nil;
	out_awsif->fWMLDoButtonAddProc = PWSWMLDoButtonAdd;
	out_awsif->fWMLDoButtonRemoveAllProc = PWSWMLDoButtonRemoveAll;
#ifdef SLIM_CONFIG_DEBUG
	out_awsif->fFrameRectProc = PWSFrameRect;
	out_awsif->fNotifyElementProc = PWSNotifyElement;
#endif

	out_awsembedif->fAWSIF = out_awsif;
	out_awsembedif->fFontDatabase = in_pwsif->fFontDatabase;	/* Because the PWSEmbedFindFont internally uses in_pwsif->fFindFontProc. */
	out_awsembedif->fNewWindowProc = PWSEmbedNewWindow;
	out_awsembedif->fMoveWindowProc = PWSEmbedMoveWindow;
	out_awsembedif->fShowWindowProc = PWSEmbedShowWindow;
	out_awsembedif->fResizeWindowProc = PWSEmbedResizeWindow;
	out_awsembedif->fDeleteWindowProc = PWSEmbedDeleteWindow;
	out_awsembedif->fRequestNativeFocusProc = PWSEmbedRequestNativeFocus;
	out_awsembedif->fFindFontProc = PWSEmbedFindFont;
	out_awsembedif->fForgetFontProc = in_pwsif->fForgetFontProc;	/* Because the PWSEmbedFindFont internally uses in_pwsif->fFindFontProc. */
	out_awsembedif->fDrawTextProc = PWSEmbedDrawText;
	out_awsembedif->fFillRectProc = PWSEmbedFillRect;
	out_awsembedif->fBitBltProc = PWSEmbedBitBlt;
	out_awsembedif->fInvalRectProc = PWSEmbedInvalRect;
	out_awsembedif->fUpdateWindowProc = PWSEmbedUpdateWindow;
	out_awsembedif->fAllocTmpFilename = in_pwsembedif->fAllocTmpFilename;
	out_awsembedif->fFreeTmpFilename = in_pwsembedif->fFreeTmpFilename;
}

/* -- PWS Event */

SLIM_API slim_bool
TPWSWindowEventListener_Initialize(TAWSEventListener *self, TBrowserWindow *in_win)
{
	return TAWSWindowEventListener_Initialize((TAWSEventListener *)self, in_win);
}

SLIM_API slim_bool
TPWSPaneEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane)
{
	return TAWSPaneEventListener_Initialize((TAWSEventListener *)self, in_pane);
}

SLIM_API slim_bool
TPWSPageInputEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	return TAWSPageInputEventListener_Initialize((TAWSEventListener *)self, in_pane, in_pix);
}

SLIM_API void
TPWSPageInputEventListener_SetOptionIndex(TAWSEventListener *self, slim_int in_option_index)
{
	TAWSPageInputEventListener_SetOptionIndex((TAWSEventListener *)self, in_option_index);
}

SLIM_API void
TPWSPageInputEventListener_SetOptGroup(TAWSEventListener *self, slim_opaque in_pwsoptgroup)
{
	TAWSPageInputEventListener_SetOptGroup((TAWSEventListener *)self, in_pwsoptgroup);
}

SLIM_API slim_bool
TPWSEmbedWindowEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	return TAWSEmbedWindowEventListener_Initialize((TAWSEventListener *)self, in_pane, in_pix);
}

SLIM_API void
TPWSEventListener_Finalize(TAWSEventListener *self)
{
	TAWSEventListener_Finalize((TAWSEventListener *)self);
}

SLIM_API void
TPWSEventListener_OnKeyPressWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	TPLEvent event;
	TPLPlate target;
#ifndef SLIM_CONFIG_USE_HBBTV
	iTPLPlate *iplate;
#endif

	target = PLEvent_GetFocusedTarget(self);
	if (target){
		if (TPWSControl_IsEditing(target) && !(TPLPlate_GetClassId(target) == PLATE_CLASSID_TEXT && in_code == SLIM_VK_TAB)){
			TPLEvent_SetKeyPress(&event, target, in_code, in_char, in_modifier, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
		/*PLATE_PANETYPE_EMBEDWIN refers either to av control or video broadcast
		Those two should not consume key events*/
#ifndef SLIM_CONFIG_USE_HBBTV
		if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN){
			iplate = TPLPlate_Lock(target);
			TAWSEventListener_OnKeyPressWithParam(&iplate->fEventListener, in_code, in_char, in_modifier, in_param_holder_pix);
			TPLPlate_Unlock(target);
			return;
		}
#endif
	}
	TAWSEventListener_OnKeyPressWithParam(self, in_code, in_char, in_modifier, in_param_holder_pix);
}

SLIM_API void
TPWSEventListener_OnKeyReleaseWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	TPLEvent event;
	TPLPlate target;
#ifndef SLIM_CONFIG_USE_HBBTV
	iTPLPlate *iplate;
#endif

	target = PLEvent_GetFocusedTarget(self);
	if (target){
		if (TPWSControl_IsEditing(target) && !(TPLPlate_GetClassId(target) == PLATE_CLASSID_TEXT && in_code == SLIM_VK_TAB)){
			TPLEvent_SetKeyRelease(&event, target, in_code, in_char, in_modifier, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
		/*PLATE_PANETYPE_EMBEDWIN refers either to av control or video broadcast
		Those two should not consume key events*/
#ifndef SLIM_CONFIG_USE_HBBTV
		if (TPLPane_GetType(target) == PLATE_PANETYPE_EMBEDWIN){
			iplate = TPLPlate_Lock(target);
			TAWSEventListener_OnKeyReleaseWithParam(&iplate->fEventListener, in_code, in_char, in_modifier, in_param_holder_pix);
			TPLPlate_Unlock(target);
			return;
		}
#endif
	}
	TAWSEventListener_OnKeyReleaseWithParam(self, in_code, in_char, in_modifier, in_param_holder_pix);
}

static slim_bool
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
TPWSEventListener_GetTargetByXY(TAWSEventListener *self, slim_int in_x, slim_int in_y, TPLPlate *out_target, TPLPlate *out_child, slim_bool in_performance)
#else
TPWSEventListener_GetTargetByXY(TAWSEventListener *self, slim_int in_x, slim_int in_y, TPLPlate *out_target, TPLPlate *out_child)
#endif
{
	slim_bool is_child_pane;
	TPLPlate capturing, target;

	/* preempt if mouse events were captured */
	capturing = PLEvent_GetCapturing(self);
	if (capturing){
		if (TPLPlate_IsPane(capturing)){
			*out_target = capturing;
			*out_child = slim_nil;
		}else{
			*out_target = TPLPlate_GetParent(capturing);
			*out_child = capturing;
		}
		SLIM_ASSERT(TPLPlate_IsClassId(*out_target, PLATE_CLASSID_PANE));
		is_child_pane = (TPLPane_IsRoot(*out_target)) ? slim_false : slim_true;
		return is_child_pane;
	}

	*out_child = slim_nil;
	is_child_pane = slim_false;
#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	target = PLEvent_GetTargetByXY(self, in_x, in_y, in_performance);
#else
	target = PLEvent_GetTargetByXY(self, in_x, in_y);
#endif
	SLIM_ASSERT(target);
	if (TPLPlate_IsPane(target)) {
		*out_target = target;
		if (!TPLPane_IsRoot(target)) {
			is_child_pane = slim_true;
		}
	} else {
		SLIM_ASSERT(TPLPlate_IsCompo(target));
		*out_target = TPLPlate_GetParent(target);
		*out_child = target;
	}

	SLIM_ASSERT(*out_target == slim_nil || TPLPlate_IsClassId(*out_target, PLATE_CLASSID_PANE));
	SLIM_ASSERT(*out_child == slim_nil || !TPLPlate_IsClassId(*out_child, PLATE_CLASSID_PANE));
		
	/*SLIM_DP(("TPWSEventListener_GetTargetByXY(): target = %08x", *out_target));*/
	return is_child_pane;
}

SLIM_API void
TPWSEventListener_OnMouseMoveWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child, pre_target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	TPL *pl;
	slim_int x, y, shape, arg_x, arg_y;
	slim_bool is_child_pane;

	pl = PLEvent_GetPL(self);

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(pl, &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_true);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (TPLPlate_IsShow(pl->fCursor) && pl->fFollowOnMouseMove){
		if (target){
			TPL_ShowCursor(PWS_GETPL(target), slim_true);
			TPL_MoveCursorTo(PWS_GETPL(target), in_x, in_y);
		}
	}

	pre_target_child = TPL_GetMouseTargettingCompo(pl);
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);

			/* cursor shape */
			if (TPLPlate_IsCompo(target_child) && TPLPlate_IsShow(target_child)) {
				shape = TPLPlate_QueryCursor(target_child, x, y);
				iplate = TPLPlate_Lock(target_child);
				TBrowser_PageInputSetCursorContextShape(TPLPlate_GetBrowser(target_child),
														TPLPane_GetBrowserPane(TPLPlate_GetParent(target_child)),
														iplate->fEventListener.uPageInput.fPix, shape, slim_nil);
				TPLPlate_Unlock(target_child);
			}

			if (pre_target_child != target_child){
				if (pre_target_child){
					TPLEvent_SetMouseOut(&event, pre_target_child);
					TPLEvent_Dispatch(&event);
				}
				TPLEvent_SetMouseIn(&event, target_child);
				TPLEvent_Dispatch(&event);
				TPL_SetMouseTargettingCompo(pl, target_child);
			}

			TPLEvent_SetMouseMove(&event, target_child, x, y, in_modifier, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}else{
		if (pre_target_child){
			TPLEvent_SetMouseOut(&event, pre_target_child);
			TPLEvent_Dispatch(&event);
			TPL_SetMouseTargettingCompo(pl, slim_nil);
		}
	}
	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnMouseMoveWithParam(&iplate->fEventListener, x, y, in_modifier, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetMouseMove(&event, target, x, y, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnMouseMoveWithParam(self, in_x, in_y, in_modifier, in_param_holder_pix);
		
		TPLEvent_SetMouseMove(&event, target, in_x, in_y, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnMouseDragWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_true);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetMouseDrag(&event, target_child, x, y, in_modifier, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnMouseDragWithParam(&iplate->fEventListener, x, y, in_modifier, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetMouseDrag(&event, target, x, y, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnMouseDragWithParam(self, in_x, in_y, in_modifier, in_param_holder_pix);

		TPLEvent_SetMouseDrag(&event, target, in_x, in_y, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnMouseDownWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetMouseDown(&event, target_child, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnMouseDownWithParam(&iplate->fEventListener, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetMouseDown(&event, target, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnMouseDownWithParam(self, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_SetMouseDown(&event, target, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnMouseUpWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetMouseUp(&event, target_child, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnMouseUpWithParam(&iplate->fEventListener, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetMouseUp(&event, target, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnMouseUpWithParam(self, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);

		TPLEvent_SetMouseUp(&event, target, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnMouseWheelWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetMouseWheel(&event, target_child, x, y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnMouseWheelWithParam(&iplate->fEventListener, x, y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetMouseWheel(&event, target, x, y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnMouseWheelWithParam(self, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
		TPLEvent_SetMouseWheel(&event, target, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetClick(&event, target_child, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}
	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnClickWithParam(&iplate->fEventListener, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetClick(&event, target, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnClickWithParam(self, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);

		TPLEvent_SetClick(&event, target, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnDblClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetDblClick(&event, target_child, x, y, in_button, in_modifier, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnDblClickWithParam(&iplate->fEventListener, x, y, in_button, in_modifier, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetDblClick(&event, target, x, y, in_button, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		/* dispatch to root pane */
		TAWSEventListener_OnDblClickWithParam(self, in_x, in_y, in_button, in_modifier, in_param_holder_pix);

		TPLEvent_SetDblClick(&event, target, in_x, in_y, in_button, in_modifier, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnContextMenuWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	TPLPlate target, target_child;
	iTPLPlate *iplate;
	TPLEvent event;
	slim_int x, y, arg_x, arg_y;
	slim_bool is_child_pane;

	arg_x = in_x;
	arg_y = in_y;
	TPL_CalcDrawDemagPoint(PLEvent_GetPL(self), &in_x, &in_y);

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child, slim_false);
#else
	is_child_pane = TPWSEventListener_GetTargetByXY(self, in_x, in_y, &target, &target_child);
#endif
	if (target_child){
		if (!TPLPlate_GetDisabled(target_child)){
			TPLPlate_ConvertPositionToLocal(target_child, in_x, in_y, &x, &y);
			TPLEvent_SetContextMenu(&event, target_child, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
			TPLEvent_Dispatch(&event);
			return;
		}
	}

	if (is_child_pane){
		iplate = TPLPlate_Lock(target);
		TPLPane_ConvertDrawMagPositionToLocal(target, arg_x, arg_y, &x, &y);
		SLIM_ASSERT(iplate->fPix);
		TAWSEventListener_OnContextMenuWithParam(&iplate->fEventListener, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLPlate_Unlock(target);

		TPLEvent_SetContextMenu(&event, target, x, y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}else{
		TAWSEventListener_OnContextMenuWithParam(self, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);

		TPLEvent_SetContextMenu(&event, target, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		TPLEvent_Dispatch(&event);
	}
}

SLIM_API void
TPWSEventListener_OnPick(TAWSEventListener *self)
{
	TAWSEventListener_OnPick(self);
}

#ifdef SLIM_CONFIG_USE_WML
SLIM_API void
TPWSEventListener_OnWMLAction(TAWSEventListener *self)
{
	TAWSEventListener_OnWMLAction(self);
}
#endif /* SLIM_CONFIG_USE_WML */

SLIM_API void
TPWSEventListener_OnPaint(TAWSEventListener *self, TRect *in_rect, TPWSDrawContext in_dc)
{
	TPL *pl;

	TAWSEventListener_OnPaint(self, in_rect, (TAWSDrawContext)in_dc);

	pl = PLEvent_GetPL(self);
	if (TPL_IsEnableDrawMag(pl)) {
		/* If the "in_dc" is not release by the fReleaseDrawContexProc, the RootPaneClipRect is not cleared. */
		TRect_SetXYWH(&pl->fRootPaneClipRect, 0, 0, 0, 0);
	}
}

TAWSControl
PWS_NewProg(TAWSPane in_pane)
{
	TPLPlate control;

	control = PLPlate_New(TPLPlate_GetPL(in_pane), PLATE_CLASSID_PROG);
	if (!control){
		return slim_nil;
	}
	TPLPlate_SetParent(control, in_pane);
	TPLPane_AppendChild(in_pane, control);

	return control;
}

void
PWS_DeleteProg(TAWSPane in_pane, TAWSControl in_control)
{
	TPLPane_RemoveChild(in_pane, in_control);
	TPLPlate_Delete(in_control);
}

void
PWS_ShowProg(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_bool in_show)
{
	TPLPlate_Show((TPLPlate)in_control, in_show);
	if (in_show) {
		TPLPlate_Draw((TPLPlate)in_pane, (TPLDrawContext)in_dc, (TPLPlate)in_control, in_show);
	}
}

void
PWS_MoveProgTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_x, slim_int in_y)
{
	TPLPlate_MoveTo(in_control, in_x, in_y);
}

slim_bool
PWS_SetProgAttr(TAWSControl in_control, TPageInputValue *in_value)
{
	return TPLPlate_SetControlValue((TPLPlate)in_control, in_value);
}

#endif

