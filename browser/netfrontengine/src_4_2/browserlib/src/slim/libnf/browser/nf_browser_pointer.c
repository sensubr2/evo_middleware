/*
	nf_browser_pointer.c
	Copyright(c) 2006-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  nf_browser_pointer.c
 * @brief VirtualPointer support.
 */
#include <slim/libnf.h>

#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER

#define TBrowserWindow_LockLocalParam(self, pix) (TBrowser_LockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlockLocalParam(self, pix) (TBrowser_UnlockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_LocateLocalParam(self, pix) (TBrowser_LocateLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlocateLocalParam(self, pix) (TBrowser_UnlocateLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserPane_PointerHandler_PageLayout(self) ((self)->fPageLayout)
#define TPageLayout_PointerHandler_GetDisplayLeft(self) ((self)->fDisplayLeft)
#define TPageLayout_PointerHandler_GetDisplayTop(self) ((self)->fDisplayTop)

static slim_int TPageEditor_VirtualPointer_GetCursorContextShape(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix, TAWSEvent *in_aws_event, TPageEvent *in_page_event);

/*******************************************************************************************/

/*
 * TPointerHandler API
 */

#define SLIM_BRLCPRM_BROWSER_VIRTUAL_POINTER (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_PointerHandler_LCPRM_BROWSER))
#define SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_PointerHandler_LCPRM_WINDOW))

#define SLIM_VP_DBLCLICK_TIMEOUT (500) /* TODO parameter of TPointerHandler */
#define SLIM_VP_PRESS_AND_HOLD_TIME (800) 
#define SLIM_VP_CLICK_THRESHOLD (10)

#define SLIM_VP_DENOMINATOR_PAGE_SCROLL (5)
#define SLIM_VP_1ST_SPEED_UP_TIME (600)
#define SLIM_VP_2ND_SPEED_UP_TIME (1500)
#define SLIM_VP_3RD_SPEED_UP_TIME (2000)
#define SLIM_VP_PIXEL_PER_SEC_MAX (1500)
#define SLIM_VP_ONE_CLICK_SET_TIMER (50)
#define SLIM_VP_FIRST_SET_TIMER (80)
#define SLIM_VP_SECOND_SET_TIMER (60)

#define SLIM_VP_MAGNETIC_AREA_WIDTH (20)
#define SLIM_VP_MAGNETIC_AREA_HEIGHT (15)
#define SLIM_VP_MAGNETIC_AREA_SIDEMOVE_HEIGHT (2)
#define SLIM_VP_MAGNETIC_AREA_SIDEMOVE_WIDTH (20)
#define SLIM_VP_MAGNETIC_AREA_SKEWMOVE_HEIGHT (10)
#define SLIM_VP_MAGNETIC_AREA_SKEWMOVE_WIDTH (10)

#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_WIDTH (20)
#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_HEIGHT (25)
#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SIDEMOVE_HEIGHT (2)
#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SIDEMOVE_WIDTH (60)
#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SKEWMOVE_HEIGHT (15)
#define SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SKEWMOVE_WIDTH (15)

#define SLIM_VP_MAGNETIC_LONG_TARGET (60)
#define SLIM_VP_MAGNETIC_LONG_TARGET_MOVE (10)

#define SLIM_VP_FOCUSED_AREA_LENGTH (100)

#define SLIM_VP_IFRAME_NEST_BORDER (3)

/* Function Prototype Declaration */ 
void TPointerHandler_GetPaneGeometory(TPointerHandler *self, TBrowserPane *in_pane, TRect *out_rect);
void TPointerHandler_SetFocusPane(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_x, slim_int in_y);
slim_bool TPointerHandler_IsClickableTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix, slim_int in_x, slim_int in_y);
slim_bool TPointerHandler_SearchBottomPane(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_int *inout_x, slim_int *inout_y);
static slim_int TPointerHandler_GetPointerDirection(TPointerHandler *self, TBrowserWindow *in_window);
static void TPointerHandler_WindowDoActionAtKeyEvent(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_keyevent);

struct TWindowLocalParam_VirtualPointer_ {
	TBRLocalParam fBase;
	
	/* mouse pointer status */
	slim_int fX;
	slim_int fY;
	slim_int fDownX;
	slim_int fDownY;
	slim_int fLastClickTime;
	slim_int fButtonMask;

	/* key event status */
	slim_int fFirstKeyDownTime;
	slim_int fPreviousElapsedTime;
	slim_int f4WayKeyFlag;
	slim_bool fLongPressFlag;

	/* vp status */
	slim_int fPointerShape;
	slim_int fDragType;
	slim_bool (*fBackUpDefaultactionProc)(TPageEditor *self, TPageEvent *in_event, slim_pix in_input_pix, slim_pix in_plugin_pix);
	slim_int fPressAndHoldType;

	/* pointer previous state */
	slim_int fPrevX;
	slim_int fPrevY;
	slim_int fPrevModifire;
	slim_int fPrevShape;
	slim_int fPrevState;
};
typedef struct TWindowLocalParam_VirtualPointer_ TWindowLocalParam_VirtualPointer;

struct TBRLocalParam_VirtualPointer_ {
	TBRLocalParam fBase;
	TPointerHandler *fPointerHandler;
};
typedef struct TBRLocalParam_VirtualPointer_ TBRLocalParam_VirtualPointer;

enum {
	SLIM_VP_DIRECTION_NONE,
	SLIM_VP_DIRECTION_UP,
	SLIM_VP_DIRECTION_DOWN,
	SLIM_VP_DIRECTION_LEFT,
	SLIM_VP_DIRECTION_RIGHT,
	SLIM_VP_DIRECTION_UPPER_RIGHT,
	SLIM_VP_DIRECTION_UPPER_LEFT,
	SLIM_VP_DIRECTION_LOWER_RIGHT,
	SLIM_VP_DIRECTION_LOWER_LEFT,
	SLIM_VP_WAYS
};

enum {
	SLIM_VP_MAGNETIC_FLAG_TARGET = 0x01,
	SLIM_VP_MAGNETIC_FLAG_TARGET_IN_IFRAME = 0x02,
	SLIM_VP_MAGNETIC_FLAG_IFRAME = 0x04,
	SLIM_VP_MAGNETIC_FLAGS
};

enum {
	SLIM_VP_PANE_TYPE_ROOT = 1,
	SLIM_VP_PANE_TYPE_SELECTED_FRAME,
	SLIM_VP_PANE_TYPE_FRAME,
	SLIM_VP_PANE_TYPES
};

SLIM_ROM slim_int cSlim_PointerHandler_EnterKeyUp_Event[2][2][2] = {
	{{VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_OUT, VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_IN},
		{VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_OUT, VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_IN}},
   	{{VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_OUT_TEXT_SELECTED, VP_EVENT_ENTER_UP_DBLCLICKTIME_OUT_DIST_IN_TEXT_SELECTED},
	   	{VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_OUT_TEXT_SELECTED, VP_EVENT_ENTER_UP_DBLCLICKTIME_IN_DIST_IN_TEXT_SELECTED}}
};

SLIM_ROM slim_byte cSlim_PointerHandler_LCPRM_BROWSER = 0;
SLIM_ROM slim_byte cSlim_PointerHandler_LCPRM_WINDOW = 0;

#define slim_calc_centerpoint(point, length) ((point) + (length) / 2)

void
TPointerHandler_TransformPaneRelativeXY(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TRect rect;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	*inout_x -= rect.fX;
	*inout_y -= rect.fY;
}

void
TPointerHandler_TransformPaneAbsoluteXY(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TRect rect;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	*inout_x += rect.fX;
	*inout_y += rect.fY;
}

void
TPointerHandler_TransformAbsoluteXY(TPointerHandler *self, TBrowserPane *pane, slim_int *inout_x, slim_int *inout_y)
{
	slim_int left, top;
	TPageLayout pagelayout;

	pagelayout = TBrowserPane_PointerHandler_PageLayout(pane);
	left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
	top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
	*inout_x += left;
	*inout_y += top;
}

void
TPointerHandler_TransformRelativeXY(TPointerHandler *self, TBrowserPane *pane, slim_int *inout_x, slim_int *inout_y)
{
	slim_int left, top;
	TPageLayout pagelayout;

	pagelayout = TBrowserPane_PointerHandler_PageLayout(pane);
	left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
	top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
	*inout_x -= left;
	*inout_y -= top;
}

void
TPointerHandler_GetPaneAbsoluteXY(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TPointerHandler_TransformPaneRelativeXY(self, in_pane, inout_x, inout_y);
	TPointerHandler_TransformAbsoluteXY(self, in_pane, inout_x, inout_y);
}

void
TPointerHandler_GetPaneRelativeXY(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TPointerHandler_TransformRelativeXY(self, in_pane, inout_x, inout_y);
	TPointerHandler_TransformPaneAbsoluteXY(self, in_pane, inout_x, inout_y);
}

void
TPointerHandler_SetOverPaneXY(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TRect rect;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	if (*inout_x < 0) {
		*inout_x = 0;
	}
	if (*inout_x > rect.fWidth) {
		*inout_x = rect.fWidth;
	}
	if (*inout_y < 0) {
		*inout_y = 0;
	}
	if (*inout_y > rect.fHeight) {
		*inout_y = rect.fHeight;
	}
}

void
TPointerHandler_GetMovableWH(TPointerHandler *self, TBrowserPane *in_pane, slim_int *out_width, slim_int *out_height)
{
	TRect rect;
	TPageLayout *layout;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	layout = &in_pane->fPageLayout;
	if(rect.fWidth > layout->fDocumentWidth) {
		*out_width = rect.fWidth;
	} else {
		*out_width = layout->fDocumentWidth;
	}
	if(rect.fHeight > layout->fDocumentHeight) {
		*out_height = rect.fHeight;
	} else {
		*out_height = layout->fDocumentHeight;
	}
}

void
TPointerHandler_GetFirstKeyDownTime(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_time)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	*out_time = param->fFirstKeyDownTime;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_SetFirstKeyDownTime(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	param->fFirstKeyDownTime = slimGetTickCount();
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
}

void
TPointerHandler_UpdateElapsedTime(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int current_time;

	current_time = slimGetTickCount();
	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	param->fPreviousElapsedTime = current_time - param->fFirstKeyDownTime;
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
}

slim_bool
TPointerHandler_GetLongPressFlag(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_bool ret;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return slim_false;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	ret = param->fLongPressFlag;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	return ret;
}

void
TPointerHandler_SetLongPressFlag(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_set)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	param->fLongPressFlag = in_set;
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
}

void
TPointerHandler_GetWindowPointerShape(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_shape)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	*out_shape = param->fPointerShape;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_SetWindowPointerShape(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_shape)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fPointerShape = in_shape;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_SetPointerDragType(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_type)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fDragType = in_type;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}
void
TPointerHandler_GetPointerDragType(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_type)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	*out_type = param->fDragType;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

SLIM_API void
TPointerHandler_SetPointerPressAndHoldType(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_type)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fPressAndHoldType = in_type;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_GetPointerPressAndHoldType(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_type)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	*out_type = param->fPressAndHoldType;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

slim_int
TPointerHandler_Get4WayKeyflag(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int keyflag = SLIM_FLAG_NONE;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return keyflag;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	keyflag = param->f4WayKeyFlag;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	return keyflag;
}

void
TPointerHandler_Set4WayKeyflag(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_flag)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	param->f4WayKeyFlag = in_flag;
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
}

slim_bool
TPointerHandler_SetPointerXY(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return slim_false;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fX = in_x;
	param->fY = in_y;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	return slim_true;
}

void
TPointerHandler_GetOneMoveDistance(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TPointerHandlerPref *pref;
	slim_int dir;

	pref = TPointerHandler_Pref(self);
	dir = TPointerHandler_GetPointerDirection(self, in_window);

	switch (dir) {
	case SLIM_VP_DIRECTION_UP:
		*inout_y -= pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_DOWN:
		*inout_y += pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_LEFT:
		*inout_x -= pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_RIGHT:
		*inout_x += pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_UPPER_LEFT:
		*inout_x -= pref->fDistance;
		*inout_y -= pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_UPPER_RIGHT:
		*inout_x += pref->fDistance;
		*inout_y -= pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_LOWER_LEFT:
		*inout_x -= pref->fDistance;
		*inout_y += pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_LOWER_RIGHT:
		*inout_x += pref->fDistance;
		*inout_y += pref->fDistance;
		break;
	case SLIM_VP_DIRECTION_NONE:
		/* noting to do */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_int
TPointerHandler_CalcDistanceToTarget(TPointerHandler *self, TBrowserWindow *in_window,
									 slim_int in_base_x, slim_int in_base_y, slim_int in_x, slim_int in_y)
{
	slim_int dx, dy, distance_sq;

	if ((0 == in_x) && (0 == in_y)) {
		distance_sq = 0;
	} else {
		dx = SLIM_ABS(in_base_x - in_x);
		dy = SLIM_ABS(in_base_y - in_y);
		distance_sq = dx * dx + dy * dy;
	}

	return distance_sq;
}

static void
TPointerHandler_GetMagneticSize(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int *out_w, slim_int *out_h)
{
	TPointerHandlerPref *pref;
	slim_int dir;
	slim_bool on_target;
	slim_pix pix;

	pref = TPointerHandler_Pref(self);
	dir = TPointerHandler_GetPointerDirection(self, in_window);
	on_target = TPointerHandler_IsClickableTarget(self, in_window, slim_nil, &pix, in_x, in_y);

	switch (dir) {
	case SLIM_VP_DIRECTION_UP:
	case SLIM_VP_DIRECTION_DOWN:
		if (on_target) {
			*out_h = pref->fMagneticAreaOnAnchorHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaOnAnchorWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		} else {
			*out_h = pref->fMagneticAreaHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		}
		break;
	case SLIM_VP_DIRECTION_LEFT:
	case SLIM_VP_DIRECTION_RIGHT:
		if (on_target) {
			*out_h = pref->fMagneticAreaOnAnchorSideMoveHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaOnAnchorSideMoveWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		} else {
			*out_h = pref->fMagneticAreaSideMoveHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaSideMoveWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		}
		break;
	case SLIM_VP_DIRECTION_UPPER_RIGHT:
	case SLIM_VP_DIRECTION_UPPER_LEFT:
	case SLIM_VP_DIRECTION_LOWER_RIGHT:
	case SLIM_VP_DIRECTION_LOWER_LEFT:
		if (on_target) {
			*out_h = pref->fMagneticAreaOnAnchorSkewMoveHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaOnAnchorSkewMoveWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		} else {
			*out_h = pref->fMagneticAreaSkewMoveHeight * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
			*out_w = pref->fMagneticAreaSkewMoveWidth * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		}
		break;
	case SLIM_VP_DIRECTION_NONE:
		*out_h = pref->fFocusedAreaLength * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		*out_w = pref->fFocusedAreaLength * TBrowserWindow_MagNumer(in_window) / TBrowserWindow_MagDenom(in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static void
TPointerHandler_CalcMagneticArea(TPointerHandler *self, TBrowserWindow *in_window, TRect *out_rect, slim_int in_x, slim_int in_y)
{
	slim_int x = 0, y = 0, w = 0, h = 0, dir;

	TPointerHandler_GetMagneticSize(self, in_window, in_x, in_y, &w, &h);
	dir = TPointerHandler_GetPointerDirection(self, in_window);
	switch (dir) {
	case SLIM_VP_DIRECTION_UP:
		x = in_x - w;
		y = in_y - h * 2;
		break;
	case SLIM_VP_DIRECTION_DOWN:
		x = in_x - w;
		y = in_y;
		break;
	case SLIM_VP_DIRECTION_LEFT:
		x = in_x - w * 2;
		y = in_y - h;
		break;
	case SLIM_VP_DIRECTION_RIGHT:
		x = in_x;
		y = in_y - h;
		break;
	case SLIM_VP_DIRECTION_UPPER_RIGHT:
		x = in_x;
		y = in_y - h * 2;
		break;
	case SLIM_VP_DIRECTION_UPPER_LEFT:
		x = in_x - w * 2;
		y = in_y - h * 2;
		break;
	case SLIM_VP_DIRECTION_LOWER_RIGHT:
		x = in_x;
		y = in_y;
		break;
	case SLIM_VP_DIRECTION_LOWER_LEFT:
		x = in_x - w * 2;
		y = in_y ;
		break;
	case SLIM_VP_DIRECTION_NONE:
		x = in_x - w;
		y = in_y - h;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	w = w * 2;
	h = h * 2;
	TRect_SetXYWH(out_rect, x, y, w, h);
}

static void
TPointerHandler_GetMagneticArea(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, TRect *out_rect)
{
	TBrowserPane *pane;
	TRect pane_rect, magnetic_rect, intersect_r;
	slim_int dx, dy, left, top;
	TPageLayout pagelayout;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	TPointerHandler_GetPaneGeometory(self, pane, &pane_rect);
	pagelayout = TBrowserPane_PointerHandler_PageLayout(pane);
	left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
	top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
	dx = left - pane_rect.fX;
	dy = top - pane_rect.fY;
	TRect_Offset(&pane_rect, dx, dy);
	TPointerHandler_CalcMagneticArea(self, in_window, &magnetic_rect, in_x, in_y);

	TRect_IntersectRect(&pane_rect, &magnetic_rect, &intersect_r);
	*out_rect = intersect_r;
}

void
TPointerhandler_GetPriorityTarget(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int *inout_x, slim_int *inout_y)
{
	slim_int dir;

	dir = TPointerHandler_GetPointerDirection(self, in_window);

	switch (dir) {
		case SLIM_VP_DIRECTION_UP:
		case SLIM_VP_DIRECTION_UPPER_LEFT:
		case SLIM_VP_DIRECTION_LOWER_LEFT:
			if (in_x < *inout_x) {
				*inout_x = in_x;
				*inout_y = in_y;
			}
			break;
		case SLIM_VP_DIRECTION_DOWN:
		case SLIM_VP_DIRECTION_UPPER_RIGHT:
		case SLIM_VP_DIRECTION_LOWER_RIGHT:
			if (in_x > *inout_x) {
				*inout_x = in_x;
				*inout_y = in_y;
			}
			break;
		case SLIM_VP_DIRECTION_LEFT:
			if (in_y < *inout_y) {
				*inout_x = in_x;
				*inout_y = in_y;
			}
			break;
		case SLIM_VP_DIRECTION_RIGHT:
			if (in_y > *inout_y) {
				*inout_x = in_x;
				*inout_y = in_y;
			}
			break;
		case SLIM_VP_DIRECTION_NONE:
			/* noting to do */
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
	}
}

slim_bool
TPointerHandler_SetMagneticMoveCoordinates(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_base_x, slim_int in_base_y,
										   slim_int in_x, slim_int in_y, slim_int *inout_x, slim_int *inout_y)
{
	slim_int pre_distance, distance;
	slim_bool set = slim_true;

	distance = TPointerHandler_CalcDistanceToTarget(self, in_window, in_base_x, in_base_y, in_x, in_y);
	pre_distance = TPointerHandler_CalcDistanceToTarget(self, in_window, in_base_x, in_base_y, *inout_x, *inout_y);

	if (0 == pre_distance) {
		*inout_x = in_x;
		*inout_y = in_y;
	} else if (distance < pre_distance){
		*inout_x = in_x;
		*inout_y = in_y;
	} else if (distance == pre_distance){
		TPointerhandler_GetPriorityTarget(self, in_window, in_x, in_y, inout_x, inout_y);
	} else {
		set = slim_false;
	}
	return set;
}

slim_bool
TPointerHandler_NeglectedPreviousTarget(TPointerHandler *self, TBrowserWindow *in_window, TRect in_rect, slim_int in_x, slim_int in_y)
{
	slim_int dir;
	slim_bool pointin, remove = slim_true;

	pointin = TRect_IsPointIn(&in_rect, in_x, in_y);
	dir = TPointerHandler_GetPointerDirection(self, in_window);

	switch (dir) {
	case SLIM_VP_DIRECTION_UP:
	case SLIM_VP_DIRECTION_DOWN:
		if (pointin) {
			remove = slim_false;
		}
		break;
	default:
		break;
	}
	return remove;
}

void
TPointerHandler_SetPointerMoveToCenter(TPointerHandler *self, TBrowserPane *in_pane, TRect in_rect, slim_int *inout_y)
{
	TPointerHandlerPref *pref;

	pref = TPointerHandler_Pref(self);

	if (in_rect.fHeight > pref->fMagneticLongTarget) {
		*inout_y = in_rect.fY + pref->fMagneticLongTargetMove;
	} else {
		*inout_y = slim_calc_centerpoint(in_rect.fY, in_rect.fHeight);
	}
}

static void
TPageEditor_SearchSplitRect(TPageEditor *self, TRect in_attach_area_rect, TRect *out_target_rect, TRect *out_intersect_rect, slim_pix in_pix)
{
	TEditorItem_Element *element;
	slim_pix box_pix, text_frag_pix, elm_pix;
	TRect target_r, intersect_r;
	TEditorItem *text_frag;

	elm_pix = TPageEditor_FirstChild(self, in_pix);
	if (slim_pix_nil == elm_pix) {
		return;
	}
	element = TPageEditor_LocateItem(self, elm_pix);
	box_pix = element->fBox;
	TPageEditor_UnlocateItem(self, elm_pix);
	if (slim_pix_nil == box_pix) {
		return;
	}

	text_frag_pix = TPageEditor_FirstChild(self, box_pix);
	while (text_frag_pix != slim_pix_nil) {
		text_frag = TPageEditor_LockItem(self, text_frag_pix);
		switch (text_frag->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			if (text_frag->uTextFragmentBase.fText.len < 1) {
				/* empty fragment; skip */
				break;
			}
			if (text_frag->uTextFragmentBase.fY == SLIM_INT_MIN) {
				/* not yet formatted */
				break;
			}
			if (text_frag->uTextFragmentBase.fWidth <= 0 || text_frag->uTextFragmentBase.fHeight <= 0 ) {
				/* empty fragment; skip */
				break;
			}
			TRect_SetXYWH(&target_r, text_frag->uTextFragmentBase.fX, text_frag->uTextFragmentBase.fY,
				  text_frag->uTextFragmentBase.fWidth, text_frag->uTextFragmentBase.fHeight);
			TPageEditor_TransCoordToDoc(self, box_pix, &target_r.fX, &target_r.fY);
			if (TRect_IntersectRect(&in_attach_area_rect, &target_r, &intersect_r)) {
				*out_target_rect = target_r;
				*out_intersect_rect = intersect_r;
			}
		default:
			break;
		}
		TPageEditor_UnlockItem(self, text_frag_pix);
		text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
	}
}

void
TPageDepot_IsTurnOverRect(TPageDepot *self, TPageEventTarget *in_target, TRect in_magnetic_area_r, TRect *out_target_r, TRect *out_intersect_r)
{
	TRect rect;
	slim_int baseline;

	/* chick: turnover txt anchor */
	rect = in_target->fBoundRect;
	baseline = in_target->fBaseline;

	/* Ugh! :Is it the right distinction method? */
	/* Since X of the starting target point differ from X of the target rect, it is judged that rect is combined. */
	if (rect.fX != in_target->fLeft) {
		TPageEditor_SearchSplitRect(TPageDepot_PageEditor(self), in_magnetic_area_r, out_target_r, out_intersect_r, in_target->fEditorElement);
		return;
	}
	/* 	Since height of the target rect is more than 2 double of the target baseline, an object judges it as rect of two or more lines. */
	if (rect.fHeight > (baseline - rect.fY) * 2) {
		TPageEditor_SearchSplitRect(TPageDepot_PageEditor(self), in_magnetic_area_r, out_target_r, out_intersect_r, in_target->fEditorElement);
		return;
	}
}

slim_bool
TPageDepot_IsMagneticTarget(TPageDepot *self, TPageEventTarget *in_target)
{
	if (in_target->fEventTargetFlag & SLIM_EVT_MASK_ANCHOR) {
		return slim_true;
	}
	if (in_target->fEventTargetFlag & SLIM_EVT_MASK_CONTROL) {
		if (!(in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_DISABLED)) {
			return slim_true;
		}
	}
	if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
		return slim_true;
	}
	if (in_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_IFRAME) {
		return slim_true;
	}
	return slim_false;
}

slim_bool
TPageDepot_IsMagneticTargetRect(TPageDepot *self, slim_pix in_target_pix,
								TPageEventTarget *in_target, TRect *out_target_rect)
{
	slim_bool magneticable, viewable = slim_false;

	magneticable = TPageDepot_IsMagneticTarget(self, in_target);
	if (magneticable) {
		viewable = TPageDepot_IsFocusTargetViewable(self,
			in_target_pix, (TPageFocusTarget *)in_target, 0, 0, out_target_rect);
	}
	return viewable;
}

static slim_pix
TPageDepot_FindNamedMapByAreaElement(TPageDepot *self, slim_pix in_element_pix)
{
	slim_pix map_pix, area_pix;
	TPageMapArea *area_item;

	map_pix = TPageDepot_FirstChild(self, self->fNamedMapList);
	while (map_pix != slim_pix_nil) {
		area_pix = TPageDepot_FirstChild(self, map_pix);
		while (area_pix != slim_pix_nil) {
			area_item = TPageDepot_LocateItem(self, area_pix);
			if (area_item->fEditorElement == in_element_pix) {
				TPageDepot_UnlocateItem(self, area_pix);
				return map_pix;
			}
			TPageDepot_UnlocateItem(self, area_pix);
			area_pix = TPageDepot_NextItem(self, area_pix);
		}
		map_pix = TPageDepot_NextItem(self, map_pix);
	}
	return slim_pix_nil;
}

static slim_bool
TPageDepot_IsAreaIn(TPageDepot *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_x, slim_int in_y)
{
	TPageEventTarget *target;
	slim_pix element_pix;
	slim_pix named_map_pix, target_pix, area_pix;
	TPageEventListener *listener;
	TRect rect;

	target = TPageDepot_LocateItem(self, in_pix);
	element_pix = target->fEditorElement;
	TPageDepot_UnlocateItem(self, in_pix);

	named_map_pix = TPageDepot_FindNamedMapByAreaElement(self, element_pix);
	if (slim_pix_nil == named_map_pix) {
		return slim_false;
	}
	target_pix = in_pix;
	while (target_pix != slim_pix_nil) {
		listener = TPageDepot_LocateItem(self, target_pix);
		if (listener->uObject.fEventListenerType & SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP) {
			TPageDepot_UnlocateItem(self, target_pix);
			break;
		}
		TPageDepot_UnlocateItem(self, target_pix);
		target_pix = TPageDepot_NextItem(self, target_pix);
	}
	if (target_pix == slim_pix_nil)
		return slim_false;

	target = TPageDepot_LocateItem(self, target_pix);
	rect = target->fBoundRect;
	TPageDepot_UnlocateItem(self, target_pix);

	area_pix = TPageDepot_FindMapArea(self, named_map_pix, in_x - rect.fX, in_y - rect.fY, target_pix);
	if (slim_pix_nil != area_pix) {
		return slim_true;
	}
	return slim_false;
}

void
TPointerHandler_SearchMagneticTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TRect in_rect, slim_int *inout_x, slim_int *inout_y, slim_int *inout_target_flag)
{
	TPageDepot *depot;
	TPageEventTarget *target;
	slim_pix pix, original_pix;
	TRect anchor_rect, intersect_rect, record_rect;
	slim_bool on_target, is_target, intersect, neglect_target, change_coord, point_in;
	slim_int dir, intersect_x, intersect_y, x = 0, y = 0, original_x, original_y;
	slim_int event_target_flag ;

	depot = TBrowserPane_PageDepot(in_pane);
	dir = TPointerHandler_GetPointerDirection(self, in_window);
	TRect_SetXYWH(&record_rect, 0, 0, 0, 0);

	TPointerHandler_GetPointerStates(self, in_window, &original_x, &original_y, slim_nil, slim_nil);
	on_target = TPointerHandler_IsClickableTarget(self, in_window, slim_nil, &original_pix, original_x, original_y);

	/* search depot tree */
	pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	while (pix) {
		target = TPageDepot_LockItem(depot, pix);

		is_target = TPageDepot_IsMagneticTargetRect(depot, pix, target, &anchor_rect);
		if (!is_target) {
			TPageDepot_UnlockItem(depot, pix);
			goto next_item_check;
		}

		intersect = TRect_IntersectRect(&in_rect, &anchor_rect, &intersect_rect);
		if (!intersect) {
			TPageDepot_UnlockItem(depot, pix);
			goto next_item_check;
		}

		if (target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_IFRAME) {
			*inout_target_flag |= SLIM_VP_MAGNETIC_FLAG_IFRAME;
			TPageDepot_UnlockItem(depot, pix);
			goto next_item_check;
		}

		TPageDepot_IsTurnOverRect(depot, target, in_rect, &anchor_rect, &intersect_rect);
		event_target_flag = target->fEventTargetFlag;
		TPageDepot_UnlockItem(depot, pix);

		intersect_x = slim_calc_centerpoint(intersect_rect.fX, intersect_rect.fWidth);
		intersect_y = slim_calc_centerpoint(intersect_rect.fY, intersect_rect.fHeight);
		if (dir == SLIM_VP_DIRECTION_UP || dir == SLIM_VP_DIRECTION_DOWN) {
			point_in = TRect_IsPointIn(&anchor_rect, *inout_x, intersect_y);
			if (point_in) {
				intersect_x = *inout_x;
			}
		}
		/* magnetic link target is neglected previous target*/
		neglect_target = TPointerHandler_NeglectedPreviousTarget(self, in_window, anchor_rect, intersect_x, *inout_y);
		if (!neglect_target) {
			goto next_item_check;
		}

		if (event_target_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
			point_in = TPageDepot_IsAreaIn(depot, in_pane, pix, intersect_x, intersect_y);
			if (!point_in) {
				goto next_item_check;
			}
		}

		if (on_target) {
			if (original_pix == pix) {
				goto next_item_check;
			}
		}
		change_coord = TPointerHandler_SetMagneticMoveCoordinates(self, in_window, *inout_x, *inout_y, intersect_x, intersect_y, &x, &y);
		if (change_coord) {
			record_rect = anchor_rect;
			*inout_target_flag |= SLIM_VP_MAGNETIC_FLAG_TARGET;
		}
next_item_check:
		pix = TPageDepot_NextItem(depot, pix);
	}

	if (SLIM_VP_DIRECTION_DOWN == dir) {
		TPointerHandler_SetPointerMoveToCenter(self, in_pane, record_rect, &y);
	}

	*inout_x = x;
	*inout_y = y;

}

static void
TPointerHandler_GetScreenPane(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane)
{
	slim_int frameset_mode;

	frameset_mode = TPointerHandler_GetFrameSetOperationMode(self);

	switch (frameset_mode) {
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO:
		if (slim_nil == TBrowserWindow_SelectedPane(in_window)) {
			*out_pane = TBrowserWindow_RootPane(in_window);
		} else {
			*out_pane = TBrowserWindow_SelectedPane(in_window);
		}
		break;
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS:
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_AUTO_FOCUS:
		*out_pane = TBrowserWindow_RootPane(in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_bool
TPointerHandler_SearchIFramePaneMageticTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
											  TRect in_rect, slim_int *out_x, slim_int *out_y)
{
	TBrowserPane *root = slim_nil;
	TPageDepot *depot;
	TRect attach_area_rect, ipane_rect;
	slim_int x = 0, y = 0, target_flag = 0, dx, dy, base_x, base_y;

	TPointerHandler_GetScreenPane(self, in_window, &root);
	depot = TBrowserPane_PageDepot(in_pane);

	/* guard */
	if (depot->fEventTargetList == slim_pix_nil) {
		return slim_false;
	}

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	attach_area_rect = in_rect;
	TPointerHandler_GetPaneGeometory(self, in_pane, &ipane_rect);
	dx = in_pane->fPageLayout.fDisplayLeft - (root->fPageLayout.fDisplayLeft + ipane_rect.fX);
	dy = in_pane->fPageLayout.fDisplayTop - (root->fPageLayout.fDisplayTop + ipane_rect.fY);
	TRect_Offset(&attach_area_rect, dx, dy);
	base_x = x - ipane_rect.fX + in_pane->fPageLayout.fDisplayLeft;
	base_y = y - ipane_rect.fY + in_pane->fPageLayout.fDisplayTop;

	TPointerHandler_SearchMagneticTarget(self, in_window, in_pane, attach_area_rect, &base_x, &base_y, &target_flag);

	if (target_flag & SLIM_VP_MAGNETIC_FLAG_TARGET) {
		base_x -= dx;
		base_y -= dy;
		*out_x = base_x;
		*out_y = base_y;
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_bool
TPointerHandler_TraverseIFrameMagneticTarget(TPointerHandler *self, TBrowserWindow *in_window, TRect in_rect, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane, *ipane, *root = slim_nil;
	TPageLayout *root_layout, *layout;
	TRect irect, intersect_rect, rect;
	slim_int dir, x, y, dx, dy, idx, idy, base_x, base_y;
	slim_bool is_target = slim_false, change_coord, intersect, is_iframe_target;

	rect = in_rect;
	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	layout = &pane->fPageLayout;
	TPointerHandler_GetScreenPane(self, in_window, &root);
	root_layout = &root->fPageLayout;
	dx = root_layout->fDisplayLeft;
	dy = root_layout->fDisplayTop;

	TPointerHandler_GetPointerStates(self, in_window, &base_x, &base_y, slim_nil, slim_nil);
	base_x += dx;
	base_y += dy;

	if (root != pane) {
		TPointerHandler_GetPaneGeometory(self, pane, &irect);
		layout = &pane->fPageLayout;
		idx = irect.fX - layout->fDisplayLeft + dx;
		idy = irect.fY - layout->fDisplayTop + dy;
		TRect_Offset(&rect, idx, idy);
	}

	ipane = pane;
	TBrowserPaneTraverse_Initialize(&trav, pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &ipane, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, pane, SLIM_UP)) {
		if (pane == ipane) {
			goto next_pane_check;
		}
		if (dir == SLIM_DOWN) {
			TPointerHandler_GetPaneGeometory(self, ipane, &irect);
			TRect_Offset(&irect, dx, dy);
			intersect = TRect_IntersectRect(&rect, &irect, &intersect_rect);
			if (!intersect) {
				goto next_pane_check;
			}

			is_iframe_target = TPointerHandler_SearchIFramePaneMageticTarget(self, in_window, ipane, intersect_rect, &x, &y);
			if (!is_iframe_target) {
				goto next_pane_check;
			}

			change_coord = TPointerHandler_SetMagneticMoveCoordinates(self, in_window, base_x, base_y, x, y, inout_x, inout_y);
			if (change_coord) {
				*inout_x -= dx;
				*inout_y -= dy;
				is_target = slim_true;
			}
		}
next_pane_check:
		TBrowserPaneTraverse_Next(&trav, &ipane, &dir);
	}

	return is_target;
}

void
TPointerHandler_PointerMoveToMagneticTarget(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TRect rect;
	slim_int x, y, target_flag = 0;
	slim_bool iframe_target;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	depot = &pane->fPageDepot;
	/* guard */
	if (depot->fEventTargetList == slim_pix_nil) {
		return;
	}

	TPageDepot_SyncEventTargetRect(depot);

	TPointerHandler_GetPaneAbsoluteXY(self, pane, inout_x, inout_y);
	TPointerHandler_GetMagneticArea(self, in_window, *inout_x, *inout_y, &rect);
	x = *inout_x;
	y = *inout_y;

	TPointerHandler_SearchMagneticTarget(self, in_window, pane, rect, &x, &y, &target_flag);

	if (target_flag & SLIM_VP_MAGNETIC_FLAG_IFRAME) {
		iframe_target = TPointerHandler_TraverseIFrameMagneticTarget(self, in_window, rect, &x, &y);
		if (iframe_target) {
			target_flag |= SLIM_VP_MAGNETIC_FLAG_TARGET_IN_IFRAME;
		}
	}

	if (target_flag & SLIM_VP_MAGNETIC_FLAG_TARGET_IN_IFRAME) {
		*inout_x = x;
		*inout_y = y;
	} else if (target_flag & SLIM_VP_MAGNETIC_FLAG_TARGET) {
		TPointerHandler_GetPaneRelativeXY(self, pane, &x, &y);
		*inout_x = x;
		*inout_y = y;
	} else {
		TPointerHandler_GetOneMoveDistance(self, in_window, inout_x, inout_y);
		TPointerHandler_GetPaneRelativeXY(self, pane, inout_x, inout_y);
	}
}

SLIM_API slim_bool
TPointerHandler_WindowFindNearlyTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix)
{
	TBrowserPane *pane, *iframe_pane, *bottom_pane;
	TPageDepot *depot;
	TRect rect;
	slim_int x, y, target_flag = SLIM_FLAG_NONE;
	slim_bool iframe_target, clickable;
	slim_pix curent_pix, next_pix;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	depot = TBrowserPane_PageDepot(pane);

	/* guard */
	if (depot->fEventTargetList == slim_pix_nil) {
		return slim_false;
	}

	TPageDepot_SyncEventTargetRect(depot);

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	clickable = TPointerHandler_IsClickableTarget(self, in_window, &bottom_pane, &curent_pix, x, y);
	if (clickable) {
		*out_pane = bottom_pane;
		*out_pix = curent_pix;
		return slim_true;
	}

	TPointerHandler_GetPaneAbsoluteXY(self, pane, &x, &y);
	TPointerHandler_GetMagneticArea(self, in_window, x, y, &rect);

	TPointerHandler_SearchMagneticTarget(self, in_window, pane, rect, &x, &y, &target_flag);

	if (target_flag & SLIM_VP_MAGNETIC_FLAG_IFRAME) {
		iframe_target = TPointerHandler_TraverseIFrameMagneticTarget(self, in_window, rect, &x, &y);
		if (iframe_target) {
			target_flag |= SLIM_VP_MAGNETIC_FLAG_TARGET_IN_IFRAME;
		}
	}

	if (target_flag & SLIM_VP_MAGNETIC_FLAG_TARGET_IN_IFRAME) {
		clickable = TPointerHandler_IsClickableTarget(self, in_window, &iframe_pane, &next_pix, x, y);
		SLIM_ASSERT((clickable));
		if (!clickable) {
			return slim_false;
		}
		pane = iframe_pane;
	} else if (target_flag & SLIM_VP_MAGNETIC_FLAG_TARGET) {
		TPointerHandler_GetPaneRelativeXY(self, pane, &x, &y);
		clickable = TPointerHandler_IsClickableTarget(self, in_window, &bottom_pane, &next_pix, x, y);
		SLIM_ASSERT((clickable));
		if (!clickable) {
			return slim_false;
		}
		pane = bottom_pane;
	} else {
		return slim_false;
	}
	*out_pane = pane;
	*out_pix = next_pix;
	return slim_true;
}

SLIM_API slim_bool
TPointerHandler_WindowSetFocusToNearlyTarget(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowser *browser;
	TBrowserPane *pane, *focused_pane;
	slim_int x, y;
	slim_bool find;
	slim_pix pix, current_target_pix;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	focused_pane = TBrowserWindow_FocusedPane(in_window);
	if (focused_pane == slim_nil) {
		focused_pane = TBrowserWindow_RootPane(in_window);
	}
	current_target_pix = focused_pane->fFocusedEventTarget;
	find = TPointerHandler_WindowFindNearlyTarget(self, in_window, &pane, &pix);
	if (find && ((current_target_pix != pix) || (focused_pane != pane))) {
		browser = TBrowserPane_Browser(pane);
		TBrowser_SetFocus(browser, in_window, pane, pix, 0, 0);
		return slim_true;
	}
	return slim_false;
}

SLIM_API slim_bool
TPointerHandler_WindowMoveCursorToNearlyFocusedTarget(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	slim_int x, y, left, top;
	TPageEventTarget *target;
	TRect rect;
	TPageLayout pagelayout;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	if (slim_pix_nil == pane->fFocusedEventTarget) {
		return slim_false;
	}

	depot = &pane->fPageDepot;
	TPageDepot_SyncEventTargetRect(depot);
	target = TPageDepot_LocateItem(depot, pane->fFocusedEventTarget);
	rect = target->fBoundRect;
	TPageDepot_UnlocateItem(depot, pane->fFocusedEventTarget);
	pagelayout = TBrowserPane_PointerHandler_PageLayout(pane);
	left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
	top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
	TRect_Offset(&rect, left * (-1), top * (-1));
	x = slim_calc_centerpoint(rect.fX, rect.fWidth);
	y = slim_calc_centerpoint(rect.fY, rect.fHeight);
 	TPointerHandler_WindowMoveCursorTo(self, in_window, x, y);
	return slim_true;
}

slim_bool
TPointerHandler_PointerAccelerationBorder(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_disp)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	TPointerHandlerPref *pref;
	slim_int elapsed_time, diff_time, current_time, i, keydown_time, previous_elapsed_time;
	slim_int numer, denom;
	slim_bool long_press_flag;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return slim_false;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	keydown_time = param->fFirstKeyDownTime;
	previous_elapsed_time = param->fPreviousElapsedTime;
	long_press_flag = param->fLongPressFlag;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	pref = TPointerHandler_Pref(self);
	if (!long_press_flag) {
		*out_disp = pref->fDistance;
		return slim_false;
	}

	current_time = slimGetTickCount();
	elapsed_time = current_time - keydown_time;
	for (i = 0; i < SLIM_VP_CURSOR_SPEED_CHANGE_STEP; i++) {
		if (SLIM_INT_MAX == pref->fCursorSpeed[i]) {
			break;
		}
		if (elapsed_time < pref->fSpeedUpTime[i]) {
			break;
		}
	}
	SLIM_ASSERT(i < SLIM_VP_CURSOR_SPEED_CHANGE_STEP);
	numer = TBrowserWindow_PlateVP_GetDrawMagNumer(in_window);
	denom = TBrowserWindow_PlateVP_GetDrawMagDenom(in_window);

	diff_time = elapsed_time - previous_elapsed_time ;
	*out_disp = (pref->fCursorSpeed[i] * diff_time  * denom) / (numer * 1000);
	/* guard */
	if (*out_disp > pref->fMaxDisp) {
		*out_disp = pref->fMaxDisp;
	}

	return slim_true;
}

static void
TPointerHandler_DropFrame(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *parent_pane, *root = slim_nil;
	TRect irect, rect;
	slim_int x, y;

	TPointerHandler_GetPaneGeometory(self, in_pane, &irect);
	x = *inout_x + irect.fX;
	y = *inout_y + irect.fY;

	parent_pane = in_pane->fParent;
	TPointerHandler_SetFocusPane(self, in_window, parent_pane, x, y);
	TPointerHandler_GetScreenPane(self, in_window, &root);

	if (root == parent_pane) {
		TPointerHandler_GetPaneGeometory(self, parent_pane, &rect);
		if (y < rect.fY) {
			y = rect.fY;
		} else if (y > (rect.fY + rect.fHeight)) {
			y = rect.fY + rect.fHeight;
		}
		if (x < rect.fX) {
			x = rect.fX;
		} else if (x > (rect.fX + rect.fWidth)) {
			x = rect.fX + rect.fWidth;
		}
	}
	*inout_x = x - irect.fX;
	*inout_y = y - irect.fY;
}

static void
TPointerHandler_DropFrameset(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *root;
	TRect irect, rect;
	slim_int x, y;

	TPointerHandler_GetPaneGeometory(self, in_pane, &irect);
	x = *inout_x + irect.fX;
	y = *inout_y + irect.fY;

	root = TBrowserWindow_RootPane(in_window);
	TPointerHandler_SetFocusPane(self, in_window, root, x, y);

	TPointerHandler_GetPaneGeometory(self, root, &rect);
	if (y < rect.fY) {
		y = rect.fY;
	} else if (y > (rect.fY + rect.fHeight)) {
		y = rect.fY + rect.fHeight;
	}
	if (x < rect.fX) {
		x = rect.fX;
	} else if (x > (rect.fX + rect.fWidth)) {
		x = rect.fX + rect.fWidth;
	}
	*inout_x = x - irect.fX;
	*inout_y = y - irect.fY;
}

static void
TPointerHandler_MovePaneBorder(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TRect rect;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	if (*inout_x < 0) {
		*inout_x = rect.fX;
	} else if (rect.fWidth < *inout_x) {
		*inout_x = rect.fX + rect.fWidth - 1;
	}
	if (*inout_y < 0) {
		*inout_y = rect.fY;
	} else if (rect.fHeight < *inout_y) {
		*inout_y = rect.fY + rect.fHeight - 1;
	}
}

static slim_int
TBrowserWindow_PaneType(TBrowserWindow *self, TBrowserPane *in_pane)
{
	if (self->fRootPane == in_pane) {
		return SLIM_VP_PANE_TYPE_ROOT;
	}
	if (slim_nil == self->fSelectedPane) {
		return SLIM_VP_PANE_TYPE_FRAME;
	}
	if (in_pane == self->fSelectedPane) {
		return SLIM_VP_PANE_TYPE_SELECTED_FRAME;
	} else {
		return SLIM_VP_PANE_TYPE_FRAME;
	}
}

static void
TPointerHandler_IsBottomFrame(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane, *target_pane = slim_nil, *parent, *root;
	TRect rect;
	slim_int dir, x, y;
	slim_bool is_iframe, is_frameset, point_in;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	root = in_window->fRootPane;
	pane = root;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		if (dir == SLIM_DOWN) {
			/* It pass, if target is frame set */
			is_frameset = TBrowserPane_IsFrameSet(pane);
			if (is_frameset) {
				goto next_pane_check;
			}
			parent = pane->fParent;
			if (slim_nil != parent) {
				/* It pass, if target is iframe */
				is_iframe = TBrowserPane_IsIFrameParent(parent);
				if (is_iframe) {
					goto next_pane_check;
				}
			}
			/* In rect? */
			TPointerHandler_GetPaneGeometory(self, pane, &rect);
			point_in = TRect_IsPointIn(&rect, x, y);
			if (!point_in) {
				goto next_pane_check;
			}
			if (slim_nil == target_pane) {
				target_pane = pane;
			} else {
				if (pane->fPaneDepth > target_pane->fPaneDepth) {
					target_pane = pane;
				}
			}
		}
next_pane_check:
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	*out_pane = target_pane;
}

static void
TPointerHandler_WindowMoveCursorOverBorder(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *pane, *parent;
	slim_int pane_type;
	slim_bool is_frameset;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	pane_type = TBrowserWindow_PaneType(in_window, pane);
	switch (pane_type) {
	case SLIM_VP_PANE_TYPE_ROOT:
	case SLIM_VP_PANE_TYPE_SELECTED_FRAME:
		TPointerHandler_MovePaneBorder(self, pane, inout_x, inout_y);
		break;
	case SLIM_VP_PANE_TYPE_FRAME:
		parent = pane->fParent;
		SLIM_ASSERT(parent != slim_nil);
		is_frameset = TBrowserPane_IsFrameSet(parent);
		if (is_frameset) {
			TPointerHandler_DropFrameset(self, in_window, pane, inout_x, inout_y);
		} else {
			/* in iframe */
			TPointerHandler_DropFrame(self, in_window, pane, inout_x, inout_y);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_int
TPointerHandler_PaneScrollRange(TPointerHandler *self, TBrowserPane *in_pane, TRect in_rect, slim_int direction)
{
	TRect rect;
	TPointerHandlerPref *pref;
	slim_int range = 0;

	pref = TPointerHandler_Pref(self);
	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	if (!TRect_IsEqual(&rect, &in_rect)) {
		TRect_SetRect(&rect, &in_rect);
	}

	switch (direction) {
	case SLIM_VP_DIRECTION_UP:
		range = rect.fHeight / pref->fDenominatorPageScroll;
		break;
	case SLIM_VP_DIRECTION_DOWN:
		range = rect.fHeight - (rect.fHeight / pref->fDenominatorPageScroll);
		break;
	case SLIM_VP_DIRECTION_LEFT:
		range = rect.fWidth / pref->fDenominatorPageScroll;
		break;
	case SLIM_VP_DIRECTION_RIGHT:
		range = rect.fWidth - (rect.fWidth / pref->fDenominatorPageScroll);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return range;
}

slim_bool
TPointerHandler_SetParentPaneScrollRange(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
	   										slim_int in_x, slim_int in_y, slim_int *out_dx, slim_int *out_dy)
{
	TRect rect;
	slim_int keyflag, range;
	slim_bool over_range = slim_false;

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		return slim_false;
	}

	if (keyflag & SLIM_VP_VK_FLAG_LEFT) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_LEFT);
 		if (in_x < (rect.fX + range)) {
 			*out_dx = in_x - (rect.fX + range);
			over_range = slim_true;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_RIGHT);
 		if (in_x > (rect.fX + range)) {
 			*out_dx = in_x - (rect.fX + range);
			over_range = slim_true;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_UP) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_UP);
 		if (in_y < (rect.fY + range)) {
 			*out_dy = in_y - (rect.fY + range);
			over_range = slim_true;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_DOWN) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_DOWN);
 		if (in_y > (rect.fY + range)) { 
 			*out_dy = in_y - (rect.fY + range);
			over_range = slim_true;
		}
	}
	return over_range;
}

void
TPointerHandler_GetPaneEdgeRightBottom(TPointerHandler *self, TBrowserPane *in_pane, slim_int *out_right, slim_int *out_bottom)
{
	TPageLayout *layout;
	TRect rect;

	layout = &in_pane->fPageLayout;
	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);

	*out_right = layout->fDocumentWidth - rect.fWidth;
	if (*out_right < 0) {
		*out_right = 0;
	}
	*out_bottom = layout->fDocumentHeight - rect.fHeight;
	if (*out_bottom < 0) {
		*out_bottom = 0;
	}
}

slim_bool
TPointerHandler_SetPaneEdgeLeftTop(TPointerHandler *self, TBrowserPane *in_pane, slim_int *inout_left, slim_int *inout_top)
{
	slim_bool edge = slim_false;
	slim_int right, bottom;

	TPointerHandler_GetPaneEdgeRightBottom(self, in_pane, &right, &bottom);
	if (*inout_left < 0) {
		*inout_left = 0;
		edge = slim_true;
	}
	if (*inout_left > right) {
		*inout_left = right;
		edge = slim_true;
	}
	if (*inout_top > bottom) {
		*inout_top = bottom;
		edge = slim_true;
	}
	if (*inout_top < 0) {
		*inout_top = 0;
		edge = slim_true;
	}
	return edge;
}

static slim_bool
TPointerHandler_GetViewportRect(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_focused_pane, TRect *out_intersect_r, TRect *out_viewport_r)
{
	TBrowserPane *pane, *parent_pane, *root = slim_nil;
	TRect rect, focused_r, intersect_r;

	TPointerHandler_GetScreenPane(self, in_window, &root);
	TPointerHandler_GetPaneGeometory(self, in_focused_pane, &focused_r);
	pane = in_focused_pane;
	parent_pane = pane->fParent;
	if (parent_pane == root || pane == root || parent_pane == slim_nil) {
		return slim_false;
	}
	for (;;) {
		TPointerHandler_GetPaneGeometory(self, parent_pane, &rect);
		TRect_IntersectRect(&focused_r, &rect, &intersect_r);
		TRect_SetRect(&focused_r, &intersect_r);
		pane = parent_pane;
		parent_pane = pane->fParent;
		if (parent_pane == root) {
			if (slim_nil != out_viewport_r) {
				TRect_SetRect(out_viewport_r, &rect);
			}
			TRect_SetRect(out_intersect_r, &intersect_r);
			break;
		}
	}
	return slim_true;
}

/** 
 * The scrollings distance of pane and the movements distance of a pointer are calculated.
 * @param (a)in_scroll enable scrolling distance
 * @param (b)in_range range to a scroll start position
 * @param (c)in_dist Distance from a pane end to a pointer
 * @*out_scroll scrolling distance
 * @*out_dist movements distance of a pointer
 */
/**
 *   + :pointer
 *  (1):document edge
 *  (2):display edge
 *  (3):scroll start line in display
 *
 *    (1)    (2)          (3)
 *     |      |<---------->|
 *     |      |    (b)     |
 *     |<---->|<------>+   |
 *     |  (a) |   (c)      |
 *     |      |            |
 *  --> <----------> <----> <------
 *  (D)      (C)       (B)    (A)
 */
static void
slim_calc_scroll_dist(slim_int in_scroll, slim_int in_range, slim_int in_dist, slim_int *out_scroll, slim_int *out_dist)
{
	if (in_dist >= in_range) { /* (A)no scroll area. */
		*out_scroll = 0;
		*out_dist = 0;
	} else if (in_range - in_dist <= in_scroll) { /* (B)The width which scrolls is fully a certain area. */
		*out_scroll = in_range - in_dist;
		*out_dist = in_range - in_dist;
	} else if ((in_scroll + in_dist >= 0) && (in_range - in_dist > in_scroll)) { /* (C)Area where the width which scrolls was limited. */
		*out_scroll = in_scroll;
		*out_dist = in_scroll;
	} else if (in_scroll + in_dist < 0) { /* (D)Area beyond a pane end */
		*out_scroll = in_scroll;
		*out_dist = 0;
	} else {
		SLIM_ASSERT(slim_false);
	}
}

static void
TPointerHandler_ResetCoordinatePointerInPaneScroll(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *pane;
	TRect rect;
	slim_int keyflag;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		return;
	}
	TPointerHandler_GetPaneGeometory(self, pane, &rect);
	if (keyflag & SLIM_VP_VK_FLAG_LEFT) {
		if (*inout_x < rect.fX) {
			*inout_x = rect.fX + SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		if (*inout_x > (rect.fX + rect.fWidth)) {
			*inout_x = (rect.fX + rect.fWidth) - SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_UP) {
		if (*inout_y < rect.fY) {
			*inout_y = rect.fY + SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_DOWN) {
		if (*inout_y > (rect.fY + rect.fHeight)) {
			*inout_y = (rect.fY + rect.fHeight) - SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
}

static void
TPointerHandler_FocusedPaneScroll(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int *out_x, slim_int *out_y)
{
	TBrowser *browser;
	TRect rect;
	TPageLayout *layout;
	slim_int range, keyflag;
	slim_int original_left, original_top, next_left, next_top;
	slim_int dist, scroll, diff_scroll, diff_dist, x, y, movable_width, movable_height;
	slim_bool v_scroll, h_scroll;

	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		return;
	}
	browser = TBrowserPane_Browser(in_pane);
	layout = &in_pane->fPageLayout;
	next_left = original_left = layout->fDisplayLeft;
	next_top = original_top = layout->fDisplayTop;
	TPointerHandler_GetMovableWH(self, in_pane, &movable_width, &movable_height);

	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	*out_x = in_x;
	*out_y = in_y;

	v_scroll = h_scroll = slim_false;
	if (keyflag & SLIM_VP_VK_FLAG_LEFT) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_LEFT);
		dist = in_x;
		scroll = original_left;
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_left = original_left - diff_scroll;
		if ((next_left > original_left) || (rect.fWidth == movable_width)) {
			v_scroll = slim_false;
		} else {
			v_scroll = slim_true;
		}
		*out_x = in_x + diff_dist;
		if ((*out_x < 0) || (rect.fWidth < *out_x) || (*out_y < 0) || (rect.fHeight < *out_y)) {
			x = in_x;
			y = in_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*out_x = x;
			*out_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		range= rect.fWidth - TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_RIGHT);
		dist = rect.fWidth - in_x;
		scroll = movable_width - (original_left + rect.fWidth);
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_left = original_left + diff_scroll;
		if ((next_left < original_left) || (rect.fWidth == movable_width)) {
			v_scroll = slim_false;
		} else {
			v_scroll = slim_true;
		}
		*out_x = in_x - diff_dist;
		if ((*out_x < 0) || (rect.fWidth < *out_x) || (*out_y < 0) || (rect.fHeight < *out_y)) {
			x = in_x;
			y = in_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*out_x = x;
			*out_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_UP) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_UP);
		dist = in_y;
		scroll = original_top;
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_top = original_top - diff_scroll;
		if ((next_top > original_top) || (rect.fHeight == movable_height)) {
			h_scroll = slim_false;
		} else {
			h_scroll = slim_true;
		}
		*out_y = in_y + diff_dist;
		if ((*out_x < 0) || (rect.fWidth < *out_x) || (*out_y < 0) || (rect.fHeight < *out_y)) {
			x = in_x;
			y = in_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*out_x = x;
			*out_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_DOWN) {
		range= rect.fHeight - TPointerHandler_PaneScrollRange(self, in_pane, rect, SLIM_VP_DIRECTION_DOWN);
		dist = rect.fHeight - in_y;
		scroll = movable_height - (original_top + rect.fHeight);
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_top = original_top + diff_scroll;
		if ((next_top < original_top) || (rect.fHeight == movable_height)) {
			h_scroll = slim_false;
		} else {
			h_scroll = slim_true;
		}
		*out_y = in_y - diff_dist;
		if ((*out_x < 0) || (rect.fWidth < *out_x) || (*out_y < 0) || (rect.fHeight < *out_y)) {
			x = in_x;
			y = in_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*out_x = x;
			*out_y = y;
		}
	}

	if (((original_top == next_top) && (original_left == next_left)) || (!v_scroll && !h_scroll)) {
		return;
	}
	TBrowser_PaneScrollTo(browser, in_pane, next_left, next_top);
}

static void
TPointerHandler_ScreenScrollTo(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *screen = slim_nil;
	slim_int original_x, original_y, next_x, next_y;

	TPointerHandler_GetScreenPane(self, in_window, &screen);
	original_x = *inout_x;
	original_y = *inout_y;
	TPointerHandler_FocusedPaneScroll(self, in_window, screen, original_x, original_y, &next_x, &next_y);
	*inout_x = next_x;
	*inout_y = next_y;
}

static void
TPointerHandler_ParentPaneScrollTo(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y)
{
	TBrowser *browser;
	TPageLayout pagelayout;
	TBrowserPane *pane, *parent_pane, *root = slim_nil;
	TRect rect, local_r;
	slim_int dx = 0, dy = 0, x, y, local_x, local_y;
	slim_int left, top;

	TPointerHandler_GetPaneGeometory(self, in_pane, &local_r);
	local_x = *inout_x - local_r.fX;
	local_y = *inout_y - local_r.fY;
	TPointerHandler_GetScreenPane(self, in_window, &root);
	pane = in_pane;

	for (;;) {
		TPointerHandler_GetPaneGeometory(self, pane, &rect);
		x = rect.fX + local_x;
		y = rect.fY + local_y;
		parent_pane = pane->fParent;
		if (parent_pane == root) {
			goto root_pane_scroll;
		}
		browser = TBrowserPane_Browser(parent_pane);

		if (TPointerHandler_SetParentPaneScrollRange(self, in_window, parent_pane, x, y, &dx, &dy)) {
			pagelayout = TBrowserPane_PointerHandler_PageLayout(parent_pane);
			left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
			top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
			left += dx;
			top += dy;
			if (!TPointerHandler_SetPaneEdgeLeftTop(self, parent_pane, &left, &top)) {
				local_x -= dx;
				local_y -= dy;
			}
			TBrowser_PaneScrollTo(browser, parent_pane, left, top);
		}
		pane = parent_pane;
	}
root_pane_scroll:
	local_x += local_r.fX;
	local_y += local_r.fY;
	TPointerHandler_ScreenScrollTo(self, in_window, &local_x, &local_y);
	TPointerHandler_ResetCoordinatePointerInPaneScroll(self, in_window, &local_x, &local_y);
	*inout_x = local_x;
	*inout_y = local_y;
}

static void
TPointerHandler_ResetCoordinatePointerInIFrame(TPointerHandler *self, TBrowserWindow *in_window, TRect in_viewport_r, slim_int *inout_x, slim_int *inout_y)
{
	slim_int keyflag;
	
	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		return;
	}
	if (keyflag & SLIM_VP_VK_FLAG_LEFT) {
		if (*inout_x < in_viewport_r.fX) {
			*inout_x = in_viewport_r.fX + SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		if (*inout_x > (in_viewport_r.fX + in_viewport_r.fWidth)) {
			*inout_x = (in_viewport_r.fX + in_viewport_r.fWidth) - SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_UP) {
		if (*inout_y < in_viewport_r.fY) {
			*inout_y = in_viewport_r.fY + SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_DOWN) {
		if (*inout_y > (in_viewport_r.fY + in_viewport_r.fHeight)) {
			*inout_y = (in_viewport_r.fY + in_viewport_r.fHeight) - SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
}

static void
TPointerHandler_ParentPaneScrollInIFrame(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int *inout_x, slim_int *inout_y, slim_int in_keyflag)
{
	TBrowser *browser;
	TPageLayout pagelayout;
	slim_int left, top;

	browser = TBrowserPane_Browser(in_pane);
	pagelayout = TBrowserPane_PointerHandler_PageLayout(in_pane);
	left = TPageLayout_PointerHandler_GetDisplayLeft(&pagelayout);
	top = TPageLayout_PointerHandler_GetDisplayTop(&pagelayout);
	if (in_keyflag & SLIM_VP_VK_FLAG_LEFT) {
		left -= SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		if (!TPointerHandler_SetPaneEdgeLeftTop(self, in_pane, &left, &top)) {
			*inout_x += SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (in_keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		left += SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		if (!TPointerHandler_SetPaneEdgeLeftTop(self, in_pane, &left, &top)) {
			*inout_x -= SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (in_keyflag & SLIM_VP_VK_FLAG_UP) {
		top -= SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		if (!TPointerHandler_SetPaneEdgeLeftTop(self, in_pane, &left, &top)) {
			*inout_y += SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	if (in_keyflag & SLIM_VP_VK_FLAG_DOWN) {
		top += SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		if (!TPointerHandler_SetPaneEdgeLeftTop(self, in_pane, &left, &top)) {
			*inout_y -= SLIM_VP_DENOMINATOR_PAGE_SCROLL;
		}
	}
	TBrowser_PaneScrollTo(browser, in_pane, left, top);
}

static void
TPointerHandler_FocusedPaneScrollInIFrame(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int *inout_x, slim_int *inout_y)
{
	TBrowser *browser;
	TRect rect, intersect_r, viewport_r;
	TPageLayout *layout;
	slim_int range, keyflag;
	slim_int original_left, original_top, next_left, next_top;
	slim_int dist, scroll, diff_scroll, diff_dist, x, y, movable_width, movable_height;
	slim_int local_x, local_y;
	slim_bool v_scroll, h_scroll;

	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		return;
	}
	browser = TBrowserPane_Browser(in_pane);
	TPointerHandler_GetViewportRect(self, in_window, in_pane, &intersect_r, &viewport_r);
	TPointerHandler_GetPaneGeometory(self, in_pane, &rect);
	layout = &in_pane->fPageLayout;
	next_left = original_left = layout->fDisplayLeft;
	next_top = original_top = layout->fDisplayTop;
	TPointerHandler_GetMovableWH(self, in_pane, &movable_width, &movable_height);

	local_x = in_x - intersect_r.fX;
	local_y = in_y - intersect_r.fY;
	*inout_x = local_x;
	*inout_y = local_y;
	v_scroll = h_scroll = slim_false;

	if (keyflag & SLIM_VP_VK_FLAG_LEFT) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, intersect_r, SLIM_VP_DIRECTION_LEFT);
		dist = local_x;
		scroll = original_left;
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_left = original_left - diff_scroll;
		if ((next_left > original_left) || (rect.fWidth == movable_width)) {
			v_scroll = slim_false;
		} else {
			v_scroll = slim_true;
		}
		*inout_x = local_x + diff_dist;
		if ((original_left == 0) && (*inout_x >= 0)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			*inout_x = local_x;
		}
		if ((*inout_x < 0) || (intersect_r.fWidth < *inout_x) || (*inout_y < 0) || (intersect_r.fHeight < *inout_y)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			x = local_x;
			y = local_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*inout_x = x;
			*inout_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_RIGHT) {
		range= intersect_r.fWidth - TPointerHandler_PaneScrollRange(self, in_pane, intersect_r, SLIM_VP_DIRECTION_RIGHT);
		dist = intersect_r.fWidth - local_x;
		scroll = movable_width - (original_left + intersect_r.fWidth);
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_left = original_left + diff_scroll;
		if ((next_left < original_left) || (rect.fWidth == movable_width)) {
			v_scroll = slim_false;
		} else {
			v_scroll = slim_true;
		}
		*inout_x = local_x - diff_dist;
		if (((original_left + rect.fWidth) == movable_width) && (*inout_x <= intersect_r.fWidth)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			*inout_x = local_x;
		}
		if ((*inout_x < 0) || (intersect_r.fWidth < *inout_x) || (*inout_y < 0) || (intersect_r.fHeight < *inout_y)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			x = local_x;
			y = local_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*inout_x = x;
			*inout_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_UP) {
		range= TPointerHandler_PaneScrollRange(self, in_pane, intersect_r, SLIM_VP_DIRECTION_UP);
		dist = local_y;
		scroll = original_top;
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_top = original_top - diff_scroll;
		if ((next_top > original_top) || (rect.fHeight == movable_height)) {
			h_scroll = slim_false;
		} else {
			h_scroll = slim_true;
		}
		*inout_y = local_y + diff_dist;
		if ((original_top == 0) && (*inout_y >= 0)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			*inout_y = local_y;
		}
		if ((*inout_x < 0) || (intersect_r.fWidth < *inout_x) || (*inout_y < 0) || (intersect_r.fHeight < *inout_y)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			x = local_x;
			y = local_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*inout_x = x;
			*inout_y = y;
		}
	}
	if (keyflag & SLIM_VP_VK_FLAG_DOWN) {
		range= intersect_r.fHeight - TPointerHandler_PaneScrollRange(self, in_pane, intersect_r, SLIM_VP_DIRECTION_DOWN);
		dist = intersect_r.fHeight - local_y;
		scroll = movable_height - (original_top + intersect_r.fHeight);
		slim_calc_scroll_dist(scroll, range, dist, &diff_scroll, &diff_dist);
		next_top = original_top + diff_scroll;
		if ((next_top < original_top) || (rect.fHeight == movable_height)) {
			h_scroll = slim_false;
		} else {
			h_scroll = slim_true;
		}
		*inout_y = local_y - diff_dist;
		if (((original_top + rect.fHeight) == movable_height) && (*inout_y <= intersect_r.fHeight)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			*inout_y = local_y;
		}
		if ((*inout_x < 0) || (intersect_r.fWidth < *inout_x) || (*inout_y < 0) || (intersect_r.fHeight < *inout_y)) {
			TPointerHandler_ParentPaneScrollInIFrame(self, in_window, in_pane->fParent, &local_x, &local_y, keyflag);
			x = local_x;
			y = local_y;
			TPointerHandler_WindowMoveCursorOverBorder(self, in_window, &x, &y);
			*inout_x = x;
			*inout_y = y;
		}
	}
	if (((original_top == next_top) && (original_left == next_left)) || (!v_scroll && !h_scroll)) {
		/* no scroll */
	} else {
		TBrowser_PaneScrollTo(browser, in_pane, next_left, next_top);
		*inout_x += intersect_r.fX;
		*inout_y += intersect_r.fY;
		TPointerHandler_ScreenScrollTo(self, in_window, inout_x, inout_y);
	}
	TPointerHandler_ResetCoordinatePointerInIFrame(self, in_window, viewport_r, inout_x, inout_y);
}

static slim_int
TPointerHandler_CalcNestedPane(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane, *parent;
	slim_int i;

	pane = TBrowserWindow_FocusedPane(in_window);
	if ((pane == slim_nil) || (pane == TBrowserWindow_RootPane(in_window)) || (pane == TBrowserWindow_SelectedPane(in_window))){
		return 0;
	}

	parent = pane->fParent;
	if (slim_nil == parent)  {
		SLIM_ASSERT(slim_false);
		return 0;
	}
	i = 0;
	while (TBrowserPane_IsIFrameParent(parent)) {
		i++;
		parent = parent->fParent;
		if (slim_nil == parent) {
			break;
		}
	}
	return i;
}

static void
TPointerHandler_WindowScrollTo(TPointerHandler *self, TBrowserWindow *in_window, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPane *pane, *root = slim_nil;
	TRect rect;
	slim_int original_x, original_y, next_x, next_y, nest_count;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	TPointerHandler_GetScreenPane(self, in_window, &root);
	TPointerHandler_GetPaneGeometory(self, pane, &rect);

	original_x = *inout_x;
	original_y = *inout_y;
	nest_count = TPointerHandler_CalcNestedPane(self, in_window);
	if (nest_count <= SLIM_VP_IFRAME_NEST_BORDER) {
		if (root != pane) {
			original_x -= rect.fX;
			original_y -= rect.fY;
		}
		TPointerHandler_FocusedPaneScroll(self, in_window, pane, original_x, original_y, &next_x, &next_y);
		if (root != pane) {
			next_x += rect.fX;
			next_y += rect.fY;
			TPointerHandler_ParentPaneScrollTo(self, in_window, pane, &next_x, &next_y);
		}
	} else {
		TPointerHandler_FocusedPaneScrollInIFrame(self, in_window, pane, original_x, original_y, &next_x, &next_y);
	}
	*inout_x = next_x;
	*inout_y = next_y;
}

static void
TPointerHandler_SetFocusToBottomFrame(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y)
{
	TBrowserPane *pane;
	slim_bool is_frameset;

	is_frameset = TBrowserPane_IsFrameSet(in_window->fRootPane);
	if (!is_frameset) {
		return;
	}
	TPointerHandler_IsBottomFrame(self, in_window, &pane);
	if (slim_nil != pane) {
		TPointerHandler_SetFocusPane(self, in_window, pane, in_x, in_y);
	}
}

void
TPointerHandler_PointerMoveEvent(TPointerHandler *self,TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int disp, pmode, x, y, frameset_mode, dir;
	slim_bool atflag = slim_true, is_acceleration;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	/* If BrowserWindow have frame-set and frameset mode is AutoFocus Mode, it set focus to bottompane. */
	frameset_mode = TPointerHandler_GetFrameSetOperationMode(self);
	switch (frameset_mode) {
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_AUTO_FOCUS:
		TPointerHandler_SetFocusToBottomFrame(self, in_window, x, y);
		break;
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO:
	case SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS:
		/* nothing to do */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	/* Mouse acceleration Level*/
	is_acceleration = TPointerHandler_PointerAccelerationBorder(self, in_window, &disp);
	if (is_acceleration) {
		atflag = slim_false;
	}
	TPointerHandler_GetStatePointerMode(self, in_window, &pmode);
	if (pmode == SLIM_VP_MODE_DRAG || pmode == SLIM_VP_MODE_DRAGGING) {
		atflag = slim_false;
	}

	if (atflag) {
		TPointerHandler_PointerMoveToMagneticTarget(self, in_window, &x, &y);
	} else {
		dir = TPointerHandler_GetPointerDirection(self, in_window);
		switch (dir) {
		case SLIM_VP_DIRECTION_UP:
			y -= disp;
			break;
		case SLIM_VP_DIRECTION_DOWN:
			y += disp;
			break;
		case SLIM_VP_DIRECTION_LEFT:
			x -= disp;
			break;
		case SLIM_VP_DIRECTION_RIGHT:
			x +=disp;
			break;
		case SLIM_VP_DIRECTION_UPPER_RIGHT:
			x +=disp;
			y -= disp;
			break;
		case SLIM_VP_DIRECTION_UPPER_LEFT:
			x -=disp;
			y -= disp;
			break;
		case SLIM_VP_DIRECTION_LOWER_RIGHT:
			x +=disp;
			y += disp;
			break;
		case SLIM_VP_DIRECTION_LOWER_LEFT:
			x -=disp;
			y += disp;
			break;
		case SLIM_VP_DIRECTION_NONE:
			/* noting to do */
			break;
		default:
			SLIM_ASSERT(slim_false);
			return;
		}
	}
	TPointerHandler_WindowScrollTo(self, in_window, &x, &y);

	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fX = x;
	param->fY = y;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	return;
}

static slim_int
TPointerHandler_GetPointerDirection(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int keyflag, dir;

	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (slim_false == keyflag) {
		dir = SLIM_VP_DIRECTION_NONE;
	} else if ((keyflag & SLIM_VP_VK_FLAG_UP) && (keyflag & SLIM_VP_VK_FLAG_RIGHT)) {
		dir = SLIM_VP_DIRECTION_UPPER_RIGHT;
	} else if ((keyflag & SLIM_VP_VK_FLAG_UP) && (keyflag & SLIM_VP_VK_FLAG_LEFT)) {
		dir = SLIM_VP_DIRECTION_UPPER_LEFT;
	} else if ((keyflag & SLIM_VP_VK_FLAG_DOWN) && (keyflag & SLIM_VP_VK_FLAG_RIGHT)) {
		dir = SLIM_VP_DIRECTION_LOWER_RIGHT;
	} else if ((keyflag & SLIM_VP_VK_FLAG_DOWN) && (keyflag & SLIM_VP_VK_FLAG_LEFT)) {
		dir = SLIM_VP_DIRECTION_LOWER_LEFT;
	} else if (keyflag & SLIM_VP_VK_FLAG_UP) {
		dir = SLIM_VP_DIRECTION_UP;
	} else if (keyflag & SLIM_VP_VK_FLAG_RIGHT){
		dir = SLIM_VP_DIRECTION_RIGHT;
	} else if (keyflag & SLIM_VP_VK_FLAG_DOWN){
		dir = SLIM_VP_DIRECTION_DOWN;
	} else if (keyflag & SLIM_VP_VK_FLAG_LEFT){
		dir = SLIM_VP_DIRECTION_LEFT;
	} else {
		SLIM_ASSERT(slim_false);
		dir = SLIM_VP_DIRECTION_NONE;
	}
	return dir;
}

slim_bool
TPointerHandler_IsClickableTarget(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix, slim_int in_x, slim_int in_y)
{
	TPageDepot *depot;
	TPageEventTarget *target;
	TBrowserPane *pane;
	slim_pix pix;
	TRect rect;
	slim_bool clickable = slim_false, is_target, point_in;
	slim_int x, y;
	slim_int event_target_flag;

	x = in_x;
	y = in_y;
	*out_pix = slim_pix_nil;
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
	if (out_pane != slim_nil) {
		*out_pane = pane;
	}
	TPointerHandler_TransformAbsoluteXY(self, pane, &x, &y);

	/* search depot tree */
	depot = TBrowserPane_PageDepot(pane);
	if (slim_pix_nil == depot->fEventTargetList) {
		return slim_false;
	}
	TPageDepot_SyncEventTargetRect(depot);

	pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	while (slim_pix_nil != pix) {
		target = TPageDepot_LocateItem(depot, pix);
		is_target = TPageDepot_IsMagneticTargetRect(depot, pix, target, &rect);
		event_target_flag = target->fEventTargetFlag;
		TPageDepot_UnlocateItem(depot, pix);

		if (!is_target) {
			goto next_item_check;
		}

		point_in = TRect_IsPointIn(&rect, x, y);
		if (point_in && event_target_flag & SLIM_PAGEEVENT_TARGET_AREAINSTANCE) {
			point_in = TPageDepot_IsAreaIn(depot, pane, pix, x, y);
		}
		if (point_in) {
			*out_pix = pix;
			clickable = slim_true;
			break;
		}
next_item_check:
		pix = TPageDepot_NextItem(depot, pix);
	}
	return clickable;
}

SLIM_API slim_bool
TPointerHandler_CanSetContextmenuMode(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, pmode, key4wayflag;
	slim_bool is_click;
	slim_pix pix, param_pix;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return slim_false;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	key4wayflag = param->f4WayKeyFlag;
	x = param->fX;
	y = param->fY;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	if (SLIM_FLAG_NONE != key4wayflag) {
		return slim_false;
	}

	TPointerHandler_GetStatePointerMode(self, in_window, &pmode);
	if (SLIM_VP_MODE_DRAG == pmode ||  SLIM_VP_MODE_DRAGGING == pmode) {
		return slim_false;
	}
	if (SLIM_VP_MODE_CONTEXTMENU == pmode) {
		return slim_false;
	}

	is_click = TPointerHandler_IsClickableTarget(self, in_window, slim_nil, &pix, x, y);
	if (is_click){
		return slim_false;
	}
	pref = TPointerHandler_Pref(self);
	if (pref->fOpenContextmenuTime == SLIM_INT_MAX) {
		return slim_false;
	}
	return slim_true;
}

SLIM_API void
TPointerHandler_SetContextmenuTimer(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;

	pref = TPointerHandler_Pref(self);
	TPointerHandler_WindowSetTimer(self, in_window, pref->fOpenContextmenuTime);
}

void
TPointerHandler_KeyReleaseEvent(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->f4WayKeyFlag = SLIM_FLAG_NONE;
	param->fFirstKeyDownTime = 0;
	param->fLongPressFlag = slim_false;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	TPointerHandler_WindowMoveCursorTo(self, in_window, x, y);
}

void
TPointerHandler_SetFocusPane(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_int in_x, slim_int in_y)
{
	TBrowser *browser;
	TPageElementInfo info;
	slim_int x, y;

	browser = TBrowserPane_Browser(in_pane);
	x = in_x;
	y = in_y;
	TPointerHandler_TransformPaneRelativeXY(self, in_pane, &x, &y);
	if (!TBrowser_PanePageElementInfo(browser, in_pane, x, y, &info)) {
		return;
	}
	if (TPageElementInfo_IsFocused(&info)) {
		TPageElementInfo_Tidy(&info);
		return;
	}

	TBrowser_SetFocus(browser, in_window, in_pane, slim_pix_nil, 0, 0);
	TPageElementInfo_Tidy(&info);
}

slim_bool
TPointerHandler_SearchBottomPane(TPointerHandler *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_int *inout_x, slim_int *inout_y)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane, *focused_pane,*target_pane;
	TRect rect;
	slim_int dir;
	slim_bool point_in;

	focused_pane = TBrowserWindow_FocusedPane(in_window);
	if (slim_nil == focused_pane) {
		focused_pane = TBrowserWindow_RootPane(in_window);
	}
	target_pane = pane = focused_pane;
	TBrowserPaneTraverse_Initialize(&trav, focused_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, focused_pane, SLIM_UP)) {
		if (dir == SLIM_DOWN) {
			if (!TPointerHandler_IsPaneViewable(self, pane)) {
				goto next_pane_check;
			}

			/* In rect? */
			TPointerHandler_GetPaneGeometory(self, pane, &rect);
			point_in = TRect_IsPointIn(&rect, *inout_x, *inout_y);
			if (!point_in) {
				goto next_pane_check;
			}
			if (pane->fPaneDepth > target_pane->fPaneDepth) {
				target_pane = pane;
			}
		}
next_pane_check:
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	TPointerHandler_GetPaneGeometory(self, target_pane, &rect);
	*out_pane = target_pane;
	*inout_x -= rect.fX;
	*inout_y -= rect.fY;
	return slim_true;
}

static void
TWindowLocalParam_VirtualPointer_Tidy(TBRLocalParam *self)
{
}

static slim_bool
TWindowLocalParam_VirtualPointer_Init(TWindowLocalParam_VirtualPointer *self, TBrowser *in_browser)
{
	if (!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER, TWindowLocalParam_VirtualPointer_Tidy)) {
		goto error_init;
	}
	/* mouse pointer status */
	self->fX = 0;
	self->fY = 0;
	self->fDownX = 0;
	self->fDownY = 0;
	self->fLastClickTime = 0;
	self->fButtonMask = SLIM_FLAG_NONE;

	/* key event status */
	self->fFirstKeyDownTime = 0;
	self->fPreviousElapsedTime = 0;
	self->f4WayKeyFlag = 0;
	self->fLongPressFlag = slim_false;

	/* vp status */
	self->fPointerShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	self->fDragType = SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT;
	self->fBackUpDefaultactionProc = slim_nil;
	self->fPressAndHoldType = SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT;

	/* pointer previous state */
	self->fPrevX = 0;
	self->fPrevY = 0;
	self->fPrevModifire = SLIM_FLAG_NONE;
	self->fPrevShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	self->fPrevState = SLIM_POINTER_HANDLER_STATE_NORMAL;
	return slim_true;

 error_init:
	return slim_false;
}


static void
TBRLocalParam_VirtualPointer_Tidy(TBRLocalParam *self)
{
}

static slim_bool
TBRLocalParam_VirtualPointer_Init(TBRLocalParam_VirtualPointer *self, TBrowser *in_browser, TPointerHandler *in_pointer_handler)
{
	slim_memset(self, 0, sizeof(TBRLocalParam_VirtualPointer));
	if (!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_BROWSER_VIRTUAL_POINTER, TBRLocalParam_VirtualPointer_Tidy)) {
		return slim_false;
	}
	self->fPointerHandler = in_pointer_handler;

	return slim_true;
}

TPointerHandler *
TBrowser_PointerHandler(TBrowser *self)
{
	TPointerHandler *result;
	TBRLocalParam_VirtualPointer *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix) {
		return slim_nil;
	}
	param = (TBRLocalParam_VirtualPointer*)TBrowser_LocateLocalParam(self, pix);
	result = param->fPointerHandler;
	TBrowser_UnlocateLocalParam(self, pix);
	return result;
}

static void
TBrowserWindow_VirtualPointer_TidyProc(TBrowserWindow *self)
{
	TPointerHandler *pointer_handler;

	pointer_handler = TBrowser_PointerHandler(TBrowserWindow_Browser(self));
	TPointerHandler_WindowSetTimer(pointer_handler, self, SLIM_INT_MAX);
	if (pointer_handler->fBackUpWindowTidyProc) {
		(*pointer_handler->fBackUpWindowTidyProc)(self);
	}
}

static slim_bool
TBrowserWindow_VirtualPointer_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_VirtualPointer lcprm;
	TPointerHandler *pointer_handler;
	slim_pix lcprm_pix;

	if (!TWindowLocalParam_VirtualPointer_Init(&lcprm, in_browser)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	pointer_handler = TBrowser_PointerHandler(in_browser);
	if (pointer_handler->fBackUpWindowInitProc) {
		return (*pointer_handler->fBackUpWindowInitProc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;

 error_append_param:
	TWindowLocalParam_VirtualPointer_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

static void
ViewerWindow_VirtualPointer_TidyProc(TBrowserWindow *self)
{
	TPointerHandler *pointer_handler;

	pointer_handler = TBrowser_PointerHandler(TBrowserWindow_Browser(self));
	TPointerHandler_WindowSetTimer(pointer_handler, self, SLIM_INT_MAX);
	if (pointer_handler->fBackUpViewerWindowTidyProc) {
		(*pointer_handler->fBackUpViewerWindowTidyProc)(self);
	}
}

static slim_bool
ViewerWindow_VirtualPointer_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_VirtualPointer lcprm;
	TPointerHandler *pointer_handler;
	slim_pix lcprm_pix;

	if (!TWindowLocalParam_VirtualPointer_Init(&lcprm, in_browser)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	pointer_handler = TBrowser_PointerHandler(in_browser);
	if (pointer_handler->fBackUpViewerWindowInitProc) {
		return (*pointer_handler->fBackUpViewerWindowInitProc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;

 error_append_param:
	TWindowLocalParam_VirtualPointer_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

static slim_int
slim_calc_cursor_speed_1(slim_int in_dist)
{
	slim_int speed;

	if (in_dist <= 0) {
		SLIM_ASSERT(slim_false);
		speed = (25 * 1 + 175) / 2;
		return speed;
	}

	if (in_dist <= 5) {
		speed = (25 * in_dist + 175) / 2;
	} else if (in_dist <= 20) {
		speed = (10 * in_dist + 400) / 3;
	} else {
		speed = in_dist * 10;
	}
	return speed;
}

static slim_int
slim_calc_cursor_speed_2(slim_int in_speed)
{
	slim_int next_speed;

	next_speed = in_speed * 2; 
	return next_speed;
}

static slim_int
slim_calc_cursor_speed_3(slim_int in_speed, slim_int in_max_speed)
{
	slim_int next_speed, base;
	
	base = in_max_speed - in_speed;
	if (base <= 0) {
		next_speed = in_max_speed;
	} else {
		next_speed = base * 3 / 4;
	}
	return next_speed;
}

slim_int
slim_calc_cursor_speed_max(slim_int in_length, slim_int in_ratio)
{
	slim_int max_speed;

	max_speed = SLIM_VP_PIXEL_PER_SEC_MAX * in_ratio * in_length / (100 * SLIM_VP_BASE_LENGTH_FOR_MAX_SPEED );
	return max_speed;
}

void
TPointerHandlerPref_SetCursorAcceleration(TPointerHandlerPref *self, slim_int in_dist, slim_int in_length, slim_int in_ratio)
{
	slim_int max_speed, disp;

/* Virtual Pointer SPEED Graph
 * Main speed is PIXEL_PER_SEC1 and PIXEL_PER_SEC2, PIXEL_PER_SEC_MAX.
 * PIXEL_PER_SEC3 is a layer for acceleration smoothly.
 *                      _______________
 *                     |PIXEL_PER_SEC_MAX
 *                  ___|
 *                 |PIXEL_PER_SEC3
 *                 |
 *                 |
 *                 |
 *                 |
 *         ________|
 *        ||PIXEL_PER_SEC2
 *        |
 *   _____|
 *   PIXEL_PER_SEC1
 *   -----+--------+----+---------------
 *       1ST      2ND  3RD
 */
	max_speed = slim_calc_cursor_speed_max(in_length, in_ratio);
	/* Set pref : cursor speed */
	self->fDistance = in_dist;
	self->fCursorSpeed[0] = slim_calc_cursor_speed_1(in_dist);
	self->fCursorSpeed[1] = slim_calc_cursor_speed_2(self->fCursorSpeed[0]);
	self->fCursorSpeed[2] = slim_calc_cursor_speed_3(self->fCursorSpeed[1], max_speed);
	self->fCursorSpeed[3] = max_speed;

	/* Set pref : cursor speed up time*/
	self->fSpeedUpTime[0] = SLIM_VP_1ST_SPEED_UP_TIME;
	self->fSpeedUpTime[1] = SLIM_VP_2ND_SPEED_UP_TIME;
	self->fSpeedUpTime[2] = SLIM_VP_3RD_SPEED_UP_TIME;
	self->fSpeedUpTime[3] = SLIM_INT_MAX;

	/* Set pref : border displacement */
	disp = self->fCursorSpeed[3] * self->fSecondSetTimer / 1000 * 2;
	self->fMaxDisp = disp;
}

static void
TPointerHandlerPref_Initialize(TPointerHandlerPref *self)
{
	slim_memset(self, 0, sizeof(TPointerHandlerPref));
	self->fBehaviorVersion = SLIM_POINTER_HANDLER_BEHAVIOR_VER_1_1;

	self->fDblClickTimeout = SLIM_VP_DBLCLICK_TIMEOUT;
	self->fOpenContextmenuTime = SLIM_VP_OPEN_CONTEXTMENU_TIME;
	self->fPressAndHoldTime = SLIM_VP_PRESS_AND_HOLD_TIME;
	self->fClickThreshold = SLIM_VP_CLICK_THRESHOLD;
	self->fDenominatorPageScroll = SLIM_VP_DENOMINATOR_PAGE_SCROLL;
	self->fOneClickTimer = SLIM_VP_ONE_CLICK_SET_TIMER;
	self->fFirstSetTimer = SLIM_VP_FIRST_SET_TIMER;
	self->fSecondSetTimer = SLIM_VP_SECOND_SET_TIMER;
	self->fMagneticAreaWidth = SLIM_VP_MAGNETIC_AREA_WIDTH;
	self->fMagneticAreaHeight = SLIM_VP_MAGNETIC_AREA_HEIGHT;
	self->fMagneticAreaSideMoveHeight = SLIM_VP_MAGNETIC_AREA_SIDEMOVE_HEIGHT;
	self->fMagneticAreaSideMoveWidth = SLIM_VP_MAGNETIC_AREA_SIDEMOVE_WIDTH;
	self->fMagneticAreaSkewMoveHeight = SLIM_VP_MAGNETIC_AREA_SKEWMOVE_HEIGHT;
	self->fMagneticAreaSkewMoveWidth = SLIM_VP_MAGNETIC_AREA_SKEWMOVE_WIDTH;
	self->fMagneticAreaOnAnchorHeight = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_WIDTH;
	self->fMagneticAreaOnAnchorWidth = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_HEIGHT;
	self->fMagneticAreaOnAnchorSideMoveHeight = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SIDEMOVE_HEIGHT;
	self->fMagneticAreaOnAnchorSideMoveWidth = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SIDEMOVE_WIDTH;
	self->fMagneticAreaOnAnchorSkewMoveHeight = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SKEWMOVE_HEIGHT;
	self->fMagneticAreaOnAnchorSkewMoveWidth = SLIM_VP_MAGNETIC_AREA_ON_ANCHOR_SKEWMOVE_WIDTH;
	self->fMagneticLongTarget = SLIM_VP_MAGNETIC_LONG_TARGET;
	self->fMagneticLongTargetMove = SLIM_VP_MAGNETIC_LONG_TARGET_MOVE;
	self->fFocusedAreaLength = SLIM_VP_FOCUSED_AREA_LENGTH;
	self->fFrameSetMode = SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO;
}

SLIM_API slim_bool
TPointerHandler_Initialize(TPointerHandler *self, TBrowser *in_browser)
{
	TBRLocalParam_VirtualPointer lcprm;
	slim_pix lcprm_pix;

	slim_memset(self, 0, sizeof(TPointerHandler));
	self->fBrowser = in_browser;
	TPointerHandlerPref_Initialize(&self->fPref);
	TPointerHandlerPref_SetCursorAcceleration(&self->fPref, SLIM_VP_DISTANCE, SLIM_VP_BASE_LENGTH_FOR_MAX_SPEED, SLIM_VP_MAX_SPEED_RATIO);

	if (!TBRLocalParam_VirtualPointer_Init(&lcprm, in_browser, self)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowser_AppendLocalParam(in_browser, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	if (!TBrowser_VPState_Initialize(in_browser)) {
		goto error_vpstate;
	}

	self->fBackUpWindowInitProc = in_browser->fBrowserWindowClass.fInitProc;
	self->fBackUpWindowTidyProc = in_browser->fBrowserWindowClass.fTidyProc;
	in_browser->fBrowserWindowClass.fInitProc = TBrowserWindow_VirtualPointer_InitProc;
	in_browser->fBrowserWindowClass.fTidyProc = TBrowserWindow_VirtualPointer_TidyProc;

	self->fBackUpViewerWindowInitProc = in_browser->fViewerWindowClass.fBase.fInitProc;
	self->fBackUpViewerWindowTidyProc = in_browser->fViewerWindowClass.fBase.fTidyProc;
	in_browser->fViewerWindowClass.fBase.fInitProc = ViewerWindow_VirtualPointer_InitProc;
	in_browser->fViewerWindowClass.fBase.fTidyProc = ViewerWindow_VirtualPointer_TidyProc;

	self->fBackUpGetCursorContextShapeProc = in_browser->fPageEditorClass.fGetCursorContextShapeProc;
	in_browser->fPageEditorClass.fGetCursorContextShapeProc = TPageEditor_VirtualPointer_GetCursorContextShape;

	/* TODO set TidyProc for kill WindowTimer */
	return slim_true;

 error_vpstate:
 error_append_param:
	TBRLocalParam_VirtualPointer_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

SLIM_API void
TPointerHandler_Finalize(TPointerHandler *self)
{
	TBrowser *browser;
	slim_pix pix;

	browser = self->fBrowser;

	SLIM_ASSERT(TBrowserWindow_VirtualPointer_InitProc == browser->fBrowserWindowClass.fInitProc);
	browser->fBrowserWindowClass.fInitProc = self->fBackUpWindowInitProc;
	SLIM_ASSERT(TBrowserWindow_VirtualPointer_TidyProc == browser->fBrowserWindowClass.fTidyProc);
	browser->fBrowserWindowClass.fTidyProc = self->fBackUpWindowTidyProc;
	SLIM_ASSERT(ViewerWindow_VirtualPointer_InitProc == browser->fViewerWindowClass.fBase.fInitProc);
	browser->fViewerWindowClass.fBase.fInitProc = self->fBackUpViewerWindowInitProc;
	SLIM_ASSERT(ViewerWindow_VirtualPointer_TidyProc == browser->fViewerWindowClass.fBase.fTidyProc);
	browser->fViewerWindowClass.fBase.fTidyProc = self->fBackUpViewerWindowTidyProc;
	SLIM_ASSERT(TPageEditor_VirtualPointer_GetCursorContextShape == (browser->fPageEditorClass.fGetCursorContextShapeProc));
	browser->fPageEditorClass.fGetCursorContextShapeProc = self->fBackUpGetCursorContextShapeProc;
	TBrowser_VPState_Finalize(browser);

	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_VIRTUAL_POINTER);
	if (slim_pix_nil != pix) {
		TBrowser_DeleteLocalParam(browser, pix);
	}
}

#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
SLIM_API void
TPointerHandler_SetUIEventHandler(TPointerHandler *self, TUIEventHandler *in_uievent_handler)
{
	self->fUIEventHandler = in_uievent_handler;
}

TUIEventHandler *
TPointerHandler_UIEventHandler(TPointerHandler *self)
{
	return self->fUIEventHandler;
}
#endif

SLIM_API void
TPointerHandler_SetWindowNotifyPointerStatesProc(TPointerHandler *self, TPointerHandlerWindowNotifyPointerStatesProc in_proc)
{
	self->fWindowNotifyPointerStatesProc = in_proc;
}

void
TPointerHandler_WindowNotifyPointerStates(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_modifire, slim_int in_shape, slim_int in_state)
{
	TPointerHandlerWindowNotifyPointerStatesProc proc;
	proc = self->fWindowNotifyPointerStatesProc;
	if(proc){
		(*proc)(self, in_window, in_x, in_y, in_modifire, in_shape, in_state);
	}
}

void
TPointerHandler_WindowNotifyNewPointerStates(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, modifire, shape, state;
	slim_int prev_x, prev_y, prev_modifire, prev_shape, prev_state;

	if (!TPointerHandler_GetPointerStates(self, in_window, &x, &y, &modifire, &state)) {
		return;
	}

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	prev_x = param->fPrevX;
	prev_y = param->fPrevY;
	prev_modifire = param->fPrevModifire;
	prev_shape = param->fPrevShape;
	prev_state = param->fPrevState;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	if ((prev_x != x) || (prev_y != y) || (prev_modifire != modifire) || (prev_shape != shape) || (prev_state != state)) {
		TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, modifire, shape, state);
	}

	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fPrevX = x;
	param->fPrevY = y;
	param->fPrevModifire = modifire;
	param->fPrevShape = shape;
	param->fPrevState = state;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_GetPref(TPointerHandler *self, TPointerHandlerPref *out_pref)
{
	slim_memcpy(out_pref, &self->fPref, sizeof(*out_pref));
}

void
TPointerHandler_SetPref(TPointerHandler *self, TPointerHandlerPref *in_pref)
{
	slim_memcpy(&self->fPref, in_pref, sizeof(self->fPref));
} 

SLIM_API void
TPointerHandler_SetFocusAssistRange(TPointerHandler *self, slim_int in_type, slim_int in_w, slim_int in_h)
{
	TPointerHandlerPref pref;

	if ((in_w < 1) || (in_h < 1)) {
		SLIM_TRACE();
		return;
	}

	TPointerHandler_GetPref(self, &pref);
	switch (in_type) {
	case SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_UPDOWNMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaHeight, in_h);
		break;
	case SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_SIDEMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaSideMoveWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaSideMoveHeight, in_h);
		break;
	case SLIM_POINTER_HANDLER_FOCUSASSIST_RANGE_SKEWMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaSkewMoveWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaSkewMoveHeight, in_h);
		break;
	case SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_UPDOWNMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorHeight, in_h);
		break;
	case SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_SIDEMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorSideMoveWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorSideMoveHeight, in_h);
		break;
	case SLIM_POINTER_HANDLER_FOCUSASSIST_LARGE_RANGE_SKEWMOVE:
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorSkewMoveWidth, in_w);
		TPointerHandlerPref_Set(pref, fMagneticAreaOnAnchorSkewMoveHeight, in_h);
		break;
	default :
		SLIM_TRACE();
		return;
	}
	TPointerHandler_SetPref(self, &pref);
}

SLIM_API void
TPointerHandler_SetFindTargetRange(TPointerHandler *self, slim_int in_range)
{
	TPointerHandlerPref pref;

	TPointerHandler_GetPref(self, &pref);
	TPointerHandlerPref_Set(pref, fFocusedAreaLength, in_range);
	TPointerHandler_SetPref(self, &pref);
}

SLIM_API void
TPointerHandler_SetFramesetOperationMode(TPointerHandler *self, slim_int in_set)
{
	TPointerHandlerPref pref;

	TPointerHandler_GetPref(self, &pref);
	TPointerHandlerPref_Set(pref, fFrameSetMode, in_set);
	TPointerHandler_SetPref(self, &pref);
}

SLIM_API void
TPointerHandler_SetCursorAcceleration(TPointerHandler *self, slim_int in_dist, slim_int in_ratio)
{
	TPointerHandlerPref pref;
	slim_int dist, ratio;

	if (in_dist < 1) {
		dist = SLIM_VP_DISTANCE;
	} else {
		dist = in_dist;
	}
	if (in_ratio < 1) {
		ratio = SLIM_VP_MAX_SPEED_RATIO;
	} else {
		ratio = in_ratio;
	}

	TPointerHandler_GetPref(self, &pref);
	TPointerHandlerPref_SetCursorAcceleration(&pref, dist, SLIM_VP_BASE_LENGTH_FOR_MAX_SPEED, ratio);
	TPointerHandler_SetPref(self, &pref);
}

SLIM_API void
TPointerHandler_SetEnableContextMenuTimer(TPointerHandler *self, slim_int in_time)
{
	TPointerHandlerPref pref;

	TPointerHandler_GetPref(self, &pref);
	TPointerHandlerPref_Set(pref, fOpenContextmenuTime, in_time);
	TPointerHandler_SetPref(self, &pref);
}

slim_bool
TPointerHandler_IsEnableContextMenu(TPointerHandler *self)
{
	TPointerHandlerPref *pref;

	pref = TPointerHandler_Pref(self);
	if (pref->fOpenContextmenuTime != SLIM_INT_MAX) {
		return slim_true;
	}
	return slim_false;
}

SLIM_API void
TPointerHandler_SetWindowSetTimerProc(TPointerHandler *self, TPointerHandlerWindowSetTimerProc in_proc, slim_opaque in_timer_arg)
{
	self->fWindowSetTimerProc = in_proc;
	self->fSetTimerArg = in_timer_arg;
}

slim_bool
TPointerHandler_WindowSetTimer(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_timeout)
{
	TPointerHandlerWindowSetTimerProc proc;
	proc = self->fWindowSetTimerProc;
	if (proc) {
		return (*proc)(self, in_window, in_timeout, self->fSetTimerArg);
	}
	return slim_false;
}

SLIM_API void
TPointerHandler_WindowOnTimer(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowDoActionAtKeyEvent(self, in_window, VP_EVENT_SETTIMER);
}

SLIM_API void
TPointerHandler_SetGetPaneGeometoryProc(TPointerHandler *self, TPointerHandlerGetPaneGeometoryProc in_proc)
{
	self->fGetPaneGeometoryProc = in_proc;
}

void
TPointerHandler_GetPaneGeometory(TPointerHandler *self, TBrowserPane *in_pane, TRect *out_rect)
{
	TPointerHandlerGetPaneGeometoryProc proc;
	TPageLayout *layout;
	
	proc = self->fGetPaneGeometoryProc;
	SLIM_ASSERT(slim_nil != proc);
	if (proc) {
		(*proc)(self, in_pane, out_rect);
	} else {
		/* Ugh! */
		layout = TPageEditor_PageLayout(TBrowserPane_PageEditor(in_pane));
		TRect_SetXYWH(out_rect, 0, 0, TPageLayout_ViewPortWidth(layout), TPageLayout_ViewPortHeight(layout));
	}
}

void
TPointerHandler_SetIsPaneViewableProc(TPointerHandler *self, TPointerHandlerIsPaneViewableProc in_proc)
{
	self->fIsPaneViewableProc = in_proc;
}

slim_bool
TPointerHandler_IsPaneViewable(TPointerHandler *self, TBrowserPane *in_pane)
{
	TPointerHandlerIsPaneViewableProc proc;
	slim_bool ret;
	
	proc = self->fIsPaneViewableProc;
	SLIM_ASSERT(slim_nil != proc);
	if (proc) {
		ret = (*proc)(self, in_pane);
	} else {
		/* Ugh! */
		ret = slim_true;
	}
	return ret;
}

SLIM_API void
TPointerHandler_WindowMoveCursorTo(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, buttonmask;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	buttonmask = param->fButtonMask;
	param->fX = in_x;
	param->fY = in_y;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	x = in_x;
	y = in_y;

#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
 		TUIEventHandler_EmitMouseMoveEvent(uievent_handler, &listener, x, y, buttonmask);
	}
#else
 	TAWSEventListener_OnMouseMove(&listener, x, y, buttonmask);
#endif
	TAWSEventListener_Finalize(&listener);
}

/**
 * Drag Mode is changed from the outside. It is not used within this file.
 * @param *self Pointer Handler instance
 * @param *in_window  Target browser window
 * @param in_enter Drag Mode flag
 * 					slim_true / To Drag Mode
 * 					slim_false / To Normal Mode
 */
SLIM_API void
TPointerHandler_SetMouseDragMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, shape, state;

	TPointerHandler_WindowSetTimer(self, in_window, SLIM_INT_MAX);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_FLAG_NONE;
	param->fDragType = SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	if (in_enter) {
		TPointerHandler_WindowSetStateDragMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_DRAG_WAIT;
	} else {
		TPointerHandler_WindowSetStateNormalMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_NORMAL;
	}
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, state); /* Ugh! */
}

SLIM_API void
TPointerHandler_SetVPDragMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, shape, state;

	TPointerHandler_WindowSetTimer(self, in_window, SLIM_INT_MAX);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_FLAG_NONE;
	param->fDragType = SLIM_POINTER_HANDLER_DRAGTYPE_DRAG;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	if (in_enter) {
		TPointerHandler_BackUpWindowDefaultAction(self, in_window);
		TPointerHandler_WindowSetStateDragMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_DRAG_WAIT;
	} else {
		TPointerHandler_SetWindowDefaultAction(self, in_window);
		TPointerHandler_WindowSetStateNormalMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_NORMAL;
	}
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, state); /* Ugh! */
}

SLIM_API void
TPointerHandler_SetVPTextSelectMode(TPointerHandler *self, TBrowserWindow *in_window, slim_bool in_enter)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y, shape, state;

	TPointerHandler_WindowSetTimer(self, in_window, SLIM_INT_MAX);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_FLAG_NONE;
	param->fDragType = SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
	if (in_enter) {
		TPointerHandler_WindowSetStateDragMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_DRAG_WAIT;
	} else {
		TPointerHandler_WindowSetStateNormalMode(self, in_window);
		state = SLIM_POINTER_HANDLER_STATE_NORMAL;
	}
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, state); /* Ugh! */
}

static slim_bool
TPageEditor_PointerHandler_EventDefaultAction(TPageEditor *in_editor, TPageEvent *in_page_event, slim_pix in_input_pix, slim_pix in_plugin_pix)
{
	return slim_true;
}

void
TPointerHandler_BackUpWindowDefaultAction(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TPageEditor *editor;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	editor = TBrowserPane_PageEditor(pane);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fBackUpDefaultactionProc = editor->fClass->fEventDefaultActionProc;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	editor->fClass->fEventDefaultActionProc = TPageEditor_PointerHandler_EventDefaultAction;
}

void
TPointerHandler_SetWindowDefaultAction(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TPageEditor *editor;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	editor = TBrowserPane_PageEditor(pane);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	editor->fClass->fEventDefaultActionProc = param->fBackUpDefaultactionProc;
	param->fBackUpDefaultactionProc = slim_nil;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_WindowStartTextSelection(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;
	slim_int x, y;
	
	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_MOUSE_LEFT_MASK;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TPageEditor_StartTextSelection(TBrowserPane_PageEditor(pane), x, y);
}

void
TPointerHandler_WindowFinishTextSelection(TPointerHandler *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_VirtualPointer *param;
	slim_pix param_pix;
	
	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fButtonMask = SLIM_FLAG_NONE;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_WindowMouseDown(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_MOUSE_LEFT_MASK;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
 		TUIEventHandler_EmitMouseDownEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 1);
	}
#else
	TAWSEventListener_OnMouseDown(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 1);
#endif
	TAWSEventListener_Finalize(&listener);
}

void
TPointerHandler_WindowMouseUp(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	x = param->fX;
	y = param->fY;
	param->fButtonMask = SLIM_FLAG_NONE;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

#ifdef SLIM_CONFIG_USE_PLATE
 	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
 		TUIEventHandler_EmitMouseUpEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
	}
#else
 	TAWSEventListener_OnMouseUp(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
#endif
	TAWSEventListener_Finalize(&listener);
}

void
TPointerHandler_WindowMouseClick(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_int x, y;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
		TUIEventHandler_EmitMouseDownEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 1);
		TUIEventHandler_EmitMouseUpEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
		TUIEventHandler_EmitClickEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
	}
#else
	TAWSEventListener_OnMouseDown(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 1);
	TAWSEventListener_OnMouseUp(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
	TAWSEventListener_OnClick(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
#endif
	TAWSEventListener_Finalize(&listener);
#ifdef SLIM_CONFIG_USE_PLATE
	/* bugnats: nf-34 1569 */
	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
#endif
}

void
TPointerHandler_WindowMouseDblClick(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_int x, y;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
		TUIEventHandler_EmitMouseDownEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 2);
		TUIEventHandler_EmitMouseUpEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 2);
		TUIEventHandler_EmitClickEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 2);
		TUIEventHandler_EmitDblClickEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK);
	}
#else
	TAWSEventListener_OnMouseDown(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 2);
	TAWSEventListener_OnMouseUp(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 2);
	TAWSEventListener_OnClick(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 2);
	TAWSEventListener_OnDblClick(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK);
#endif
	TAWSEventListener_Finalize(&listener);
}

void
TPointerHandler_WindowMouseTriClick(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_int x, y;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (slim_nil != uievent_handler) {
		TUIEventHandler_EmitMouseDownEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 3);
		TUIEventHandler_EmitMouseUpEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 3);
		TUIEventHandler_EmitClickEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 3);
	}
#else
	TAWSEventListener_OnMouseDown(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_MOUSE_LEFT_MASK, 3);
	TAWSEventListener_OnMouseUp(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 3);
	TAWSEventListener_OnClick(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 3);
#endif
	TAWSEventListener_Finalize(&listener);
}

void
TPointerHandler_WindowOpenContextmenu(TPointerHandler *self, TBrowserWindow *in_window)
{
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TUIEventHandler *uievent_handler = self->fUIEventHandler;
#endif
	TBrowserPane *pane;
	TAWSEventListener listener;
	slim_int x, y;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
#ifdef SLIM_CONFIG_USE_PLATE
 	pane = TBrowserWindow_RootPane(in_window);
	TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
#else
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
#endif

	TPointerHandler_WindowNotifyNewPointerStates(self, in_window);
	TAWSPaneEventListener_Initialize(&listener, pane);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	if (uievent_handler) {
		TUIEventHandler_EmitContextMenuEvent(uievent_handler, &listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
	}
#else
	TAWSEventListener_OnContextMenu(&listener, x, y, SLIM_MOUSEBUTTON_LEFT, SLIM_FLAG_NONE, 1);
	/* TODO Notify to Application */
#endif
	TAWSEventListener_Finalize(&listener);
}

static void
TPointerHandler_WindowDoActionAtKeyEvent(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_keyevent)
{
	TPointerHandlerWindowDoActionProc do_proc;

	TPointerHandler_GetPointerActionProcAtKeyEvent(self, in_window, in_keyevent, &do_proc);
	if(slim_nil != do_proc){
		TPointerHandler_WindowSetTimer(self, in_window, SLIM_INT_MAX);
 		(*do_proc)(self, in_window);
	}
}

static slim_int
TPointerHandler_WindowHandleEnterKeyUpEvent(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowser *browser;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int last_time, current_time, x, y, down_x, down_y, dist, is_text_selected, in_dblclick_time, in_threshold;
	TPointerHandlerPref *pref;
	TBrowserPane *pane;

	current_time = slimGetTickCount();
	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return SLIM_FLAG_NONE;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	last_time = param->fLastClickTime;
	param->fLastClickTime = current_time;
	x = param->fX;
	y = param->fY;
	down_x = param->fDownX;
	down_y = param->fDownY;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	pref = TPointerHandler_Pref(self);
	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	browser = TBrowserPane_Browser(pane);

	dist = (x - down_x) * (x - down_x) + (y - down_y) * (y - down_y);

	if (TBrowser_WindowIsTextSelected(browser, in_window)) {
		is_text_selected = 1;
	} else {
		is_text_selected = 0;
	}
	if (current_time - last_time < pref->fDblClickTimeout) {
		in_dblclick_time = 1;
	} else {
		in_dblclick_time = 0;
	}
	if (dist < pref->fClickThreshold * pref->fClickThreshold) {
		in_threshold = 1;
	} else {
		in_threshold = 0;
	}

	return cSlim_PointerHandler_EnterKeyUp_Event[is_text_selected][in_dblclick_time ][in_threshold ];

}

SLIM_API slim_bool
TPointerHandler_WindowHandleKeyEvent(TPointerHandler *self, TBrowserWindow *brwin, TBrowserPane *pane, slim_int keyevent, slim_int keycode)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int now_keyevent = VP_EVENT_NONE;

	switch (keyevent) {
	case SLIM_EVENT_KEYRELEASE:
		switch (keycode) {
		case SLIM_VK_UP:
			now_keyevent = VP_EVENT_4WAY_RELEASE_UP;
			break;
		case SLIM_VK_DOWN:
			now_keyevent = VP_EVENT_4WAY_RELEASE_DOWN;
			break;
		case SLIM_VK_LEFT:
			now_keyevent = VP_EVENT_4WAY_RELEASE_LEFT;
			break;
		case SLIM_VK_RIGHT:
			now_keyevent = VP_EVENT_4WAY_RELEASE_RIGHT;
			break;
		case SLIM_VK_ENTER:
			now_keyevent = TPointerHandler_WindowHandleEnterKeyUpEvent(self, brwin);
			break;
		default:
			break;
		}
		break;
	case SLIM_EVENT_KEYPRESS:
		switch (keycode) {
		case SLIM_VK_UP:
			now_keyevent = VP_EVENT_4WAY_PRESS_UP;
			break;
		case SLIM_VK_DOWN:
			now_keyevent = VP_EVENT_4WAY_PRESS_DOWN;
			break;
		case SLIM_VK_LEFT:
			now_keyevent = VP_EVENT_4WAY_PRESS_LEFT;
			break;
		case SLIM_VK_RIGHT:
			now_keyevent = VP_EVENT_4WAY_PRESS_RIGHT;
			break;
		case SLIM_VK_ENTER:
			now_keyevent = VP_EVENT_ENTER_DOWN;
			param_pix = TBrowserWindow_FindLocalParam(brwin, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
			SLIM_ASSERT(slim_pix_nil != param_pix);
			if (slim_pix_nil == param_pix) {
				return slim_false;
			}
			param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(brwin, param_pix);
			param->fDownX = param->fX;
			param->fDownY = param->fY;
			TBrowserWindow_UnlocateLocalParam(brwin, param_pix);
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
	if (now_keyevent == VP_EVENT_NONE) {
		return slim_true;
	}
	TPointerHandler_WindowDoActionAtKeyEvent(self, brwin, now_keyevent);

	return slim_false;
}

#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
SLIM_API slim_bool
TPointerHandler_HandleUIEvent(TPointerHandler *self, TUIEvent *in_event)
{
	TBrowser *browser;
	TBrowserPane *pane;
	TBrowserWindow *brwin;
	slim_int keycode, keyevent;

	browser = TUIEvent_Browser(in_event);
	SLIM_ASSERT(browser == self->fBrowser);
	brwin = TUIEvent_BrowserWindow(in_event);
	pane = TUIEvent_BrowserPane(in_event);

	/* Emit Mouse Event to UIEVentHandler */
	keycode = TUIEvent_KeyCode(in_event);

	switch (in_event->fEventType) {
	case SLIM_NF_BRUIEV_KEYUP:
		keyevent = SLIM_EVENT_KEYRELEASE;
		break;
	case SLIM_NF_BRUIEV_KEYDOWN:
		keyevent = SLIM_EVENT_KEYPRESS;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
	return TPointerHandler_WindowHandleKeyEvent(self, brwin, pane, keyevent, keycode);
}
#endif

static slim_bool
TPointerHandler_IsClickableInput(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int *out_type)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageEventTarget *target;
	TFormControl_Common *form_control;
	TAWSControl control = slim_nil;
	TRect rect;
	slim_bool point_in, viewable;
	slim_int x, y;
	slim_pix target_pix, element_pix, input_pix;

	x = in_x;
	y = in_y;
	TPointerHandler_SearchBottomPane(self, in_window, &pane, &x, &y);
	TPointerHandler_TransformAbsoluteXY(self, pane, &x, &y);

	/* search depot tree */
	depot = TBrowserPane_PageDepot(pane);
	if (slim_pix_nil == depot->fEventTargetList) {
		return slim_false;
	}

	target_pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	while (slim_pix_nil != target_pix) {
		target = TPageDepot_LocateItem(depot, target_pix);
		if (!(target->fEventTargetFlag & SLIM_EVT_MASK_CONTROL)) {
			TPageDepot_UnlocateItem(depot, target_pix);
			goto next_item_check;
		}
		viewable = TPageDepot_IsFocusTargetViewable(depot, target_pix, (TPageFocusTarget *)target, 0, 0, &rect);
		if (!viewable) {
			TPageDepot_UnlocateItem(depot, target_pix);
			goto next_item_check;
		}
		element_pix = target->fEditorElement;
		TPageDepot_UnlocateItem(depot, target_pix);

		point_in = TRect_IsPointIn(&rect, x, y);
		if (point_in) {
			control = TPageEditor_ElementAWSControl(TBrowserPane_PageEditor(pane), element_pix, &input_pix);
			if (slim_pix_nil != input_pix && slim_nil != control) {
				form_control = TPageDepot_LocateItem(depot, input_pix);
				if ((form_control->fControlType == SLIM_PAGEOUTPUT) || (form_control->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED) || (form_control->fControlFlag & SLIM_PAGEINPUT_FLAG_READONLY)) {
					TPageDepot_UnlocateItem(depot, input_pix);
					return slim_false;
				}
				*out_type = form_control->fControlType;
				TPageDepot_UnlocateItem(depot, input_pix);
			}
			return slim_true;
		}
next_item_check:
		target_pix = TPageDepot_NextItem(depot, target_pix);
	}
	return slim_false;
}

slim_int
TPointerHandler_WindowQueryPointerShape(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int shape, state, input_type, x, y;

	if (!TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, &state)) {
		return SLIM_CURSOR_SHAPE_UNCERTAIN;
	}

	switch (state) {
	case SLIM_POINTER_HANDLER_STATE_NORMAL:
	case SLIM_POINTER_HANDLER_STATE_DRAG_WAIT:
	case SLIM_POINTER_HANDLER_STATE_DRAGGING:
		if (TPointerHandler_IsClickableInput(self, in_window, x, y, &input_type)) {
			switch (input_type) {
			case SLIM_PAGEINPUT_TEXT:
			case SLIM_PAGEINPUT_TEXTAREA:
			case SLIM_PAGEINPUT_PASSWORD:
				shape = SLIM_CURSOR_SHAPE_VP_TEXTBOX;
				break;
			case SLIM_PAGEINPUT_CHECKBOX:
			case SLIM_PAGEINPUT_RADIO:
			case SLIM_PAGEINPUT_SUBMIT:
			case SLIM_PAGEINPUT_RESET:
			case SLIM_PAGEINPUT_FILE:
			case SLIM_PAGEINPUT_IMAGE:
			case SLIM_PAGEINPUT_BUTTON:
			case SLIM_PAGEINPUT_SELECT:
			case SLIM_PAGEINPUT_DATALIST:
				shape = SLIM_CURSOR_SHAPE_POINTER;
				break;
			case SLIM_PAGEINPUT_HIDDEN:
			case SLIM_PAGEINPUT_OPTION:
			case SLIM_PAGEINPUT_OPTGROUP:
			case SLIM_PAGEINPUT_SCROLLBAR:
				shape = SLIM_CURSOR_SHAPE_DEFAULT;
				break;
			default:
				shape = SLIM_CURSOR_SHAPE_POINTER;
			}
		} else {
			TPointerHandler_GetWindowPointerShape(self, in_window, &shape);
		}
		break;
	case SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU:
		shape = SLIM_CURSOR_SHAPE_VP_CONTEXT_MENU;
		break;
	default:
		SLIM_ASSERT(slim_false);
		shape = SLIM_CURSOR_SHAPE_UNCERTAIN;
		break;
	}
	return shape;
}

SLIM_API slim_bool
TPointerHandler_GetPointerStates(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y, slim_int *out_mod, slim_int *out_state)
{
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int state, pointer_state;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return slim_false;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	if (slim_nil != out_x) {
		*out_x = param->fX;
	}
	if (slim_nil != out_y) {
		*out_y = param->fY;
	}
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);

	if (slim_nil != out_state) {
		TPointerHandler_GetStatePointerMode(self, in_window, &pointer_state);
		switch (pointer_state) {
		case SLIM_VP_MODE_NORMAL:
			state = SLIM_POINTER_HANDLER_STATE_NORMAL;
			break;
		case SLIM_VP_MODE_CONTEXTMENU:
			state = SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU;
			break;
		case SLIM_VP_MODE_DRAG:
			state = SLIM_POINTER_HANDLER_STATE_DRAG_WAIT;
			break;
		case SLIM_VP_MODE_DRAGGING:
			state = SLIM_POINTER_HANDLER_STATE_DRAGGING;
			break;
		case SLIM_VP_MODE_DRAGEND:
			state = SLIM_POINTER_HANDLER_STATE_NORMAL;
			break;
		default:
			SLIM_ASSERT(slim_false);
			state = SLIM_POINTER_HANDLER_STATE_NORMAL;
			break;
		}	
		*out_state = state;
	}
	/* TODO other status */

	return slim_true;
}

SLIM_API void
TPointerHandler_SetPointerMode(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_mode)
{
	/* TODO */
}

SLIM_API void
TPointerHandler_WindowGetUIGuidanceInfo(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_guidance)
{
	TBrowser *browser;
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageElementInfo info;
	slim_int x, y, abs_x, abs_y, movable_width, movable_height;
	slim_int event_target_flag;
	TPageEventTarget *target;

	*out_guidance = SLIM_GUIDANCE_NONE;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (slim_nil == pane) {
		return;
	}
	TPointerHandler_GetMovableWH(self, pane, &movable_width, &movable_height);

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	abs_x = x;
	abs_y = y;
	TPointerHandler_GetPaneAbsoluteXY(self, pane, &abs_x, &abs_y);

	/* 4waykey info */
	if (0 < abs_y) {
		*out_guidance |= SLIM_GUIDANCE_UP;
	}

	if (movable_height > abs_y + 1) {
		*out_guidance |= SLIM_GUIDANCE_DOWN;
	}

	if (0 < abs_x) {
		*out_guidance |= SLIM_GUIDANCE_LEFT;
	}

	if (movable_width > abs_x + 1) {
		*out_guidance |= SLIM_GUIDANCE_RIGHT;
	}

	/* enter info */
	browser = TBrowserPane_Browser(pane);
	TPointerHandler_TransformPaneRelativeXY(self, pane, &x, &y);
	if (TBrowser_PanePageElementInfo(browser, pane, x, y, &info)) {
		switch (TPageElementInfo_Type(&info)) {
		case SLIM_PAGEELEMINFO_TYPE_IFRAME:
		case SLIM_PAGEELEMINFO_TYPE_EMBED:
			*out_guidance |= SLIM_GUIDANCE_ENTER;
			break;
		case SLIM_PAGEELEMINFO_TYPE_INPUT:
			if (info.fFocusTargetPix != slim_pix_nil) {
				depot = TBrowserPane_PageDepot(pane);
				target = TPageDepot_LocateItem(depot, info.fFocusTargetPix);
				event_target_flag = target->fEventTargetFlag;
				TPageDepot_UnlocateItem(depot, info.fFocusTargetPix);
				if (!(event_target_flag & SLIM_PAGEEVENT_TARGET_DISABLED)) {
					*out_guidance |= SLIM_GUIDANCE_ENTER;
				}
			}
			break;
		case SLIM_PAGEELEMINFO_TYPE_ELEMENT:
			if (info.fFocusTargetPix != slim_pix_nil) {
				depot = TBrowserPane_PageDepot(pane);
				target = TPageDepot_LocateItem(depot, info.fFocusTargetPix);
				event_target_flag = target->fEventTargetFlag;
				TPageDepot_UnlocateItem(depot, info.fFocusTargetPix);
				if ((event_target_flag & (SLIM_PAGEEVENT_TARGET_BUTTON|SLIM_PAGEEVENT_TARGET_DISABLED)) == SLIM_PAGEEVENT_TARGET_BUTTON) {
					*out_guidance |= SLIM_GUIDANCE_ENTER;
				}
			}
			break;
		case SLIM_PAGEELEMINFO_TYPE_TEXT:
		case SLIM_PAGEELEMINFO_TYPE_IMAGE:
		default:
			break;
		}
		if (TPageElementInfo_IsAnchor(&info)) {
			*out_guidance |= SLIM_GUIDANCE_ENTER;
		} 
		TPageElementInfo_Tidy(&info);
	}
}

SLIM_API void
TPointerHandler_WindowClearState(TPointerHandler *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TPageEditor *editor;
	slim_pix param_pix;
	TWindowLocalParam_VirtualPointer *param;
	slim_int x, y;

	TPointerHandler_WindowSetTimer(self, in_window, SLIM_INT_MAX);

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VIRTUAL_POINTER);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	/* mouse pointer status */
	x = param->fX;
	y = param->fY;
	param->fDownX = param->fX;
	param->fDownY = param->fY;
	param->fLastClickTime = 0;
	param->fButtonMask = SLIM_FLAG_NONE;
	/* key event status */
	param->fFirstKeyDownTime = 0;
	param->fPreviousElapsedTime = 0;
	param->f4WayKeyFlag = 0;
	param->fLongPressFlag = slim_false;
	/* vp status */
	param->fPointerShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	param->fDragType = SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT;
	if (param->fBackUpDefaultactionProc != slim_nil) {
		pane = TBrowserWindow_FocusedPane(in_window);
		if (pane == slim_nil) {
			pane = TBrowserWindow_RootPane(in_window);
		}
		editor = TBrowserPane_PageEditor(pane);
		editor->fClass->fEventDefaultActionProc = param->fBackUpDefaultactionProc;
		param->fBackUpDefaultactionProc = slim_nil;
	}
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
	TPointerHandler_WindowClearVPState(self, in_window);
	
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, SLIM_CURSOR_SHAPE_UNCERTAIN, SLIM_POINTER_HANDLER_STATE_NORMAL);

	param = (TWindowLocalParam_VirtualPointer*)TBrowserWindow_LockLocalParam(in_window, param_pix);
	/* pointer previous state */
	param->fPrevX = x;
	param->fPrevY = y;
	param->fPrevModifire = SLIM_FLAG_NONE;
	param->fPrevShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	param->fPrevState = SLIM_POINTER_HANDLER_STATE_NORMAL;
	TBrowserWindow_UnlockLocalParam(in_window, param_pix);
}

static slim_int
TPageEditor_VirtualPointer_GetCursorContextShape(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix, TAWSEvent *in_aws_event, TPageEvent *in_page_event)
{
	TBrowser *browser;
	TBrowserWindow *window;
	TEditorItem *item;
	slim_pix page_input_pix;
	slim_int shape, state, id;

	browser = TBrowserPane_Browser(self->fPane);
	window = TBrowserPane_BrowserWindow(self->fPane);
	page_input_pix = in_aws_event->fPageInputPix;

	shape = TPageEditor_GetCursorContextShape(self, in_element_pix, in_box_pix, page_input_pix);
	if (!TPointerHandler_GetPointerStates(TBrowser_VirtualPointer_PointerHandler(browser), window, slim_nil, slim_nil, slim_nil, &state)) {
		goto exit;
	}

	switch (state) {
	case SLIM_POINTER_HANDLER_STATE_NORMAL:
	case SLIM_POINTER_HANDLER_STATE_DRAG_WAIT:
	case SLIM_POINTER_HANDLER_STATE_DRAGGING:
		if (in_box_pix != slim_pix_nil && page_input_pix == slim_pix_nil) {
			item = TPageEditor_LocateItem(self, in_box_pix);
			id = item->uObject.fType->fID;
			TPageEditor_UnlocateItem(self, in_box_pix);
			if ((id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT)
				|| (id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
				TPointerHandler_SetWindowPointerShape(TBrowser_VirtualPointer_PointerHandler(browser), window, SLIM_CURSOR_SHAPE_TEXT);
				break;
			}
		}
		TPointerHandler_SetWindowPointerShape(TBrowser_VirtualPointer_PointerHandler(browser), window, SLIM_CURSOR_SHAPE_UNCERTAIN);
		break;
	case SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU:
		TPointerHandler_SetWindowPointerShape(TBrowser_VirtualPointer_PointerHandler(browser), window, SLIM_CURSOR_SHAPE_UNCERTAIN);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
 exit:
	return shape;
}

/*
 * TBrowser_VirtualPointer API
 */

SLIM_API slim_bool
TBrowser_VirtualPointer_Initialize(TBrowser *self)
{
	TPointerHandler *pointer_handler;

	pointer_handler = slim_memory_alloc(sizeof(TPointerHandler));
	if(slim_nil == pointer_handler)
		goto error_alloc;
	if(!TPointerHandler_Initialize(pointer_handler, self))
		goto error_init;
	return slim_true;
	
 error_init:
	slim_memory_free(pointer_handler);
 error_alloc:
	return slim_false;
}

SLIM_API void
TBrowser_VirtualPointer_Finalize(TBrowser *self)
{
	TPointerHandler *pointer_handler;

	pointer_handler = TBrowser_PointerHandler(self);
	if (slim_nil != pointer_handler) {
		TPointerHandler_Finalize(pointer_handler);
		slim_memory_free(pointer_handler);
	}
}

SLIM_API TPointerHandler *
TBrowser_VirtualPointer_PointerHandler(TBrowser *self)
{
	return TBrowser_PointerHandler(self);
}

#endif /* SLIM_CONFIG_USE_VIRTUALPOINTER */

