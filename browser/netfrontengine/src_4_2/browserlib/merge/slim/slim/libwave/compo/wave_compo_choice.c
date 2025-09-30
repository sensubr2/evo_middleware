/*
	wave_compo_choice.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */
#define WAVE_CHOICECOMPO_MARGIN		2
#define WAVE_CHOICECOMPO_TEXTMARGIN		2

/* type */

struct TChoiceCompoAuxData_ {
	slim_int fStateFlag;
	slim_int fSelectedItemIndex;
	slim_bool fMultiple;
	TWnd fListCompo;
	TRect fDropDownBoundRect;
	TChoiceCompoStyle *fStyle;
	TChoiceCompoMode *fMode;
};
typedef struct TChoiceCompoAuxData_ TChoiceCompoAuxData;

struct TChoiceCompoContext_ {
	TWndClassHandle fChoiceCompoClassHandle;
	TWndClass fChoiceCompoClass;
	TChoiceCompoStyle fChoiceCompoClassStyle;
	TChoiceCompoMode fChoiceCompoClassMode;
};
typedef struct TChoiceCompoContext_ TChoiceCompoContext;

/* prototype */

static void TChoiceCompo_ExitDropdown(TWnd self, slim_int in_action);

/* variable */


/* function */
#define TChoiceCompo_LockAuxData(self, ctx)		((TChoiceCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fChoiceCompoClass)))
#define TChoiceCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TChoiceCompo_LocateAuxData(self, ctx)	((TChoiceCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fChoiceCompoClass)))
#define TChoiceCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static void TChoiceCompo_DrawButton(TWnd self, TGraphics *in_g, TRect *in_r, slim_int in_type, slim_bool in_dim, slim_bool in_on, TScrollBarStyle *in_style);

static void
ChoiceCompo_SendActionEvent(TWnd in_wnd, slim_opaque in_arg)
{
	TEvent e;

	SLIM_ENTER(ChoiceCompo_SendActionEvent);

	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = in_wnd;
	e.fKeyCode = (slim_int)in_arg;
	e.fKeyChar = WAVE_COMPO_TYPE_CHOICE;
	e.fArg = in_arg;
	TWnd_SendEvent(in_wnd, &e);
}

/* function for subclassed  ListCompo */

static slim_bool
ChoiceCompo_ListHandleFinalize(TWnd self, TEvent *in_event)
{
	TWnd choice;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(ChoiceCompo_ListHandleFinalize);

	/* TWave_Wnd_Finalize() may deletes list window preceding choice window,
	 * Update choice window's reference to me.
	 */
	choice = (TWnd)TWnd_UserData(self);
	TChoiceCompo_LocateAuxData(choice, ctx)->fListCompo = slim_nil;
	TChoiceCompo_UnlocateAuxData(choice, ctx);

	return WAVE_CLASS_WBP(self, in_event);
}

static slim_bool
ChoiceCompo_ListHandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(ChoiceCompo_ListHandleMouseDown);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	if (TListCompo_IsMultiple(self)){
		return WAVE_CLASS_WBP(self, in_event);
	}
	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	return slim_true;
}

static slim_bool
ChoiceCompo_ListHandleFMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(ChoiceCompo_ListHandleFrameMouseDown);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	TWave_ReleaseCapture(TWnd_Wave(self));
	if (WAVE_CLASS_WBP(self, in_event)) {
		/* self handled the one related to scroll bar. */
		if (TWave_FrameCaptureWnd(TWnd_Wave(self)) != self) {
			TWnd_SetCapture(self);
		}
	} else {
		TWnd_SetCapture(self);
		TListCompo_SetSelecting(self, slim_false);
		ChoiceCompo_SendActionEvent(self, (slim_opaque)WAVE_LISTCOMPO_ACTION_EXIT_CANCEL);
	}
	return slim_true;
}

static slim_bool
ChoiceCompo_ListHandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;

	SLIM_ENTER(ChoiceCompo_ListHandleMouseUp);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	if (TListCompo_IsMultiple(self)){
		return WAVE_CLASS_WBP(self, in_event);
	}

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;

	index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
	if (index >= 0 && TListCompo_IsItemEnabled(self, index)) {
		if (index != TListCompo_CurrentSelectedItemIndex(self)) {
			TListCompo_SetCurrentSelectedItem(self, index);
		}
		TListCompo_SetSelecting(self, slim_false);
		ChoiceCompo_SendActionEvent(self, (slim_opaque)WAVE_LISTCOMPO_ACTION_EXIT_OK);
	}
	return slim_true;
}

static slim_bool
ChoiceCompo_ListHandleFMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(ChoiceCompo_ListHandleFrameMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (WAVE_CLASS_WBP(self, in_event)) {
		/* self handled the one related to scroll bar. */
		SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == slim_nil);
		TWnd_SetCapture(self);
	} else {
		SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);
	}
	return slim_true;
}

static slim_bool
ChoiceCompo_ListHandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int index;

	SLIM_ENTER(ChoiceCompo_ListHandleMouseMove);

	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == self);

	if (TListCompo_IsMultiple(self)){
		return WAVE_CLASS_WBP(self, in_event);
	}

	index = TListCompo_ItemIndexByPosition(self, in_x, in_y);
	if (index >= 0) {
		if (index != TListCompo_CurrentSelectedItemIndex(self)) {
			TListCompo_SetCurrentSelectedItem(self, index);
		}
	}
	return slim_true;
}

static slim_bool
ChoiceCompo_ListHandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	TWnd choice;

	SLIM_ENTER(ChoiceCompo_ListHandleAction);
	SLIM_ASSERT(in_action != WAVE_LISTCOMPO_ACTION_ENTER);

	choice = (TWnd)TWnd_UserData(self);
	if (in_action != WAVE_LISTCOMPO_ACTION_SELCHANGED) {
		TChoiceCompo_ExitDropdown(choice, in_action);
		return slim_true;
	} else if (TChoiceCompo_IsMultiple(choice)){
		ChoiceCompo_SendActionEvent(choice, (slim_opaque)WAVE_CHOICECOMPO_ACTION_SELCHANGED);
		return slim_true;
	}
	return slim_false;
}

static slim_bool
ChoiceCompo_ListWndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(ChoiceCompo_ListWndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, ChoiceCompo_ListHandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, ChoiceCompo_ListHandleFMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, ChoiceCompo_ListHandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, ChoiceCompo_ListHandleFMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, ChoiceCompo_ListHandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, ChoiceCompo_ListHandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, ChoiceCompo_ListHandleFinalize);
	default:
		return WAVE_CLASS_WBP(self, in_event);
	}
}

/* function for ChoiceCompo */

static void
TChoiceCompo_InvalDropdownButton(TWnd self)
{
	TRect r0, r1, ra[4];
	slim_int n;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_InvalDropdownButton);

	/* area of dropdown button */
	if (TWnd_IsShowing(self)) {
		slim_int *margin;
		TWnd_FrameRectX(self, &r0, self);
		margin = TChoiceCompo_LocateAuxData(self, ctx)->fStyle->fMargin;
		TChoiceCompo_UnlocateAuxData(self, ctx);
		TRect_InsetEdgesA(&r0, margin);
		TWnd_ContentRect(self, &r1);
		n = TRect_SubRect(&r0, &r1, ra);
		while (n-- > 0) {
			TWnd_InvalRect(self, &ra[n]);
		}
	}
}

static void
TChoiceCompo_InvalContent(TWnd self)
{
	SLIM_ENTER(TChoiceCompo_InvalContent);

	/* area of content */
	if (TWnd_IsShowing(self)) {
		TWnd_InvalContentRect(self);
	}
}

static void
TChoiceCompo_SetHighlight(TWnd self, slim_bool in_highlight)
{
	TChoiceCompoAuxData *auxdata;
	slim_bool highlight;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetHighlight);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	highlight = ((auxdata->fStateFlag & WAVE_CHOICECOMPO_HIGHLIGHT) != 0) ? slim_true : slim_false;
	if (highlight != in_highlight) {
		auxdata->fStateFlag ^= WAVE_CHOICECOMPO_HIGHLIGHT;
		TChoiceCompo_InvalDropdownButton(self);
	}
	TChoiceCompo_UnlockAuxData(self, ctx);
}

static void
TChoiceCompo_SetFocused(TWnd self, slim_bool in_focused)
{
	TChoiceCompoAuxData *auxdata;
	slim_bool focused;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetFocused);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	focused = ((auxdata->fStateFlag & WAVE_CHOICECOMPO_FOCUSED) != 0) ? slim_true : slim_false;
	if (focused != in_focused) {
		auxdata->fStateFlag ^= WAVE_CHOICECOMPO_FOCUSED;
		TWnd_InvalFrameRect(self);
	}
	TChoiceCompo_UnlockAuxData(self, ctx);
}

void
TChoiceCompo_EnterDropDown(TWnd self)
{
	TChoiceCompoAuxData *auxdata;
	TGUIStyle *wndstyle;
	TChoiceCompoStyle *compostyle;
	TChoiceCompoMode *mode;
	TWnd list, desktop;
	slim_int index;
	TFont font;
	slim_int charset;
	TFontMetrics met;
	slim_int rightjutt, rows, minheight, itemheight, upspace, downspace;
	slim_bool multiple;
	TRect rself, rlimit, rlist;
	TGraphics dc;
	TWave *wave;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_EnterDropDown);

	if (TChoiceCompo_IsEnterDropDown(self)){
		return;
	}

	wave = TWnd_Wave(self);
	TChoiceCompo_SetHighlight(self, slim_true);
	ChoiceCompo_SendActionEvent(self, (slim_opaque)WAVE_CHOICECOMPO_ACTION_ENTER);

	TWnd_FrameRectX(self, &rself, TWnd_DesktopWnd(self));
	font = TWnd_Font(self);
	charset = TWnd_Charset(self);
	wndstyle = TWnd_Style(self);
	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	TRect_SetRect(&rlimit, &auxdata->fDropDownBoundRect);
	compostyle = auxdata->fStyle;
	mode = auxdata->fMode;
	list = auxdata->fListCompo;
	index = auxdata->fSelectedItemIndex;
	multiple = auxdata->fMultiple;
	auxdata->fStateFlag |= 	WAVE_CHOICECOMPO_ENTERDROP;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	TWnd_SetCharset(list, charset);
	TWnd_SetFont(list, font);
	TWnd_SetStyle(list, wndstyle);
	if (TWnd_Screen(self) != TWnd_Screen(list))
	{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		TWnd parentFrame = TWnd_ParentFrame(self);
		if (parentFrame)
			desktop = TWnd_Parent(parentFrame);
		else
			desktop = 0;
		if (desktop)
			TWnd_AddChild(desktop, list, -1);
#else		
		desktop = TWnd_Parent(TWnd_ParentFrame(self));
#endif
		TWnd_AddChild(desktop, list, -1);
		TWnd_SetScreen(list, TWnd_Screen(self));
	}
	TListCompo_SetStyle(list, &compostyle->fDropDownListStyle);
	TListCompo_SetMode(list, &mode->fDropDownListMode);

	/* width of list */
	rlist.fWidth = rself.fWidth;
	if (rlist.fWidth > rlimit.fWidth) {
		rlist.fWidth = rlimit.fWidth;
	}
	/* x(coordinate is based on desktop) of list */
	rlist.fX = rself.fX;
	rightjutt = rlist.fX + rlist.fWidth - (rlimit.fX + rlimit.fWidth);
	if (rightjutt > 0) {
		rlist.fX -= rightjutt;
	}
	/* height and y(coordinate is based on desktop) of list */
	rows = TListCompo_Rows(list);
	if (rows < 1) {
		rows = 1;
	} else if (rows > compostyle->fMaxDisplayedItems) {
		rows = compostyle->fMaxDisplayedItems;
	}
	TWave_ListCompo_MinSize(wave, wndstyle, &compostyle->fDropDownListStyle, &mode->fDropDownListMode, slim_nil, &minheight, &itemheight);
	TWnd_CreateTemporaryGraphics(self, &dc);
	TGraphics_FontMetrics(&dc, font, &met);
	itemheight += met.fHeight;
	rlist.fHeight = minheight + itemheight * rows;
	downspace = (rlimit.fY + rlimit.fHeight) - (rself.fY + rself.fHeight);
	upspace = rself.fY - rlimit.fY;
	if (downspace >= rlist.fHeight) {
		rlist.fY = rself.fY + rself.fHeight;
	} else if (upspace >= rlist.fHeight) {
		rlist.fY = rself.fY - rlist.fHeight;
	} else {
		if (mode->fDropDownMode == 0) {
			if (downspace >= upspace) {
				rlist.fHeight = minheight + itemheight * ((downspace - minheight) / itemheight);
				rlist.fY = rself.fY + rself.fHeight;
			} else {
				rlist.fHeight = minheight + itemheight * ((upspace - minheight) / itemheight);
				rlist.fY = rself.fY - rlist.fHeight;
			}
		} else {
			rlist.fHeight = minheight + itemheight * SLIM_MIN(rows, (rlimit.fHeight - minheight) / itemheight);
			if (downspace >= upspace) {
				rlist.fY = rlimit.fY + rlimit.fHeight - rlist.fHeight;
			} else {
				rlist.fY = rlimit.fY;
			}
		}
	}
	SLIM_ASSERT(rlist.fX >= 0 && rlist.fY >= 0 && rlist.fWidth >= 0 && rlist.fHeight >= 0);
	TWnd_Reshape(list, &rlist);

	if (multiple) {
		TListCompo_SetCaretIndex(list, index);
	} else {
		TListCompo_SetCurrentSelectedItem(list, index);
	}
	if (index < 0)
		index = 0;
	TListCompo_SetTopIndex(list, index);

	TWnd_Show(list);
	TListCompo_SetSelecting(list, slim_true);
	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == slim_nil);
	TWnd_SetCapture(list);
}

static void
TChoiceCompo_ExitDropdown(TWnd self, slim_int in_action)
{
	TChoiceCompoAuxData *auxdata;
	TWnd list;
	slim_int oldindex, newindex, action;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_ExitDropdown);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	list = auxdata->fListCompo;
	oldindex = auxdata->fSelectedItemIndex;
	auxdata->fStateFlag &= ~WAVE_CHOICECOMPO_ENTERDROP;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	/*TListCompo_SetSelecting(list, slim_false);*/
		/* this is unnecessary. because ListCompo handled this. */
	SLIM_ASSERT(TWave_CaptureWnd(TWnd_Wave(self)) == list);
	TWave_ReleaseCapture(TWnd_Wave(self));
	TWnd_Hide(list);

	switch (in_action) {
	case WAVE_LISTCOMPO_ACTION_EXIT_OK:
		SLIM_ASSERT(!TChoiceCompo_IsMultiple(self));
		newindex = TListCompo_CurrentSelectedItemIndex(list);
		if (oldindex != newindex) {
			TChoiceCompo_LocateAuxData(self, ctx)->fSelectedItemIndex = newindex;
			TChoiceCompo_UnlocateAuxData(self, ctx);
			ChoiceCompo_SendActionEvent(self, (slim_opaque)WAVE_CHOICECOMPO_ACTION_SELCHANGED);
			TChoiceCompo_InvalContent(self);
		}
		action = WAVE_CHOICECOMPO_ACTION_EXIT_OK;
		break;
	case WAVE_LISTCOMPO_ACTION_EXIT_CANCEL:
	case WAVE_LISTCOMPO_ACTION_EXIT_FOCUS:
	case WAVE_LISTCOMPO_ACTION_EXIT_DISABLE:
		if (TChoiceCompo_IsMultiple(self)) {
			slim_int max;
			max = TListCompo_Items(list);
			for (newindex = 0; newindex < max; newindex++) {
				if (TListCompo_IsSelectedItem(list, newindex))
					break;
			}
			if (newindex == max)
				newindex = -1;
			if (oldindex != newindex) {
				TChoiceCompo_LocateAuxData(self, ctx)->fSelectedItemIndex = newindex;
				TChoiceCompo_UnlocateAuxData(self, ctx);
				TChoiceCompo_InvalContent(self);
			}
		} else {
			auxdata = TChoiceCompo_LockAuxData(self, ctx);
			TListCompo_SetCurrentSelectedItem(auxdata->fListCompo, oldindex);
			TChoiceCompo_UnlockAuxData(self, ctx);
		}
		switch (in_action) {
		case WAVE_LISTCOMPO_ACTION_EXIT_CANCEL:
			action = WAVE_CHOICECOMPO_ACTION_EXIT_CANCEL;
			break;
		case WAVE_LISTCOMPO_ACTION_EXIT_FOCUS:
			action = WAVE_CHOICECOMPO_ACTION_EXIT_FOCUS;
			break;
		case WAVE_LISTCOMPO_ACTION_EXIT_DISABLE:
			action = WAVE_CHOICECOMPO_ACTION_EXIT_DISABLE;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case WAVE_LISTCOMPO_ACTION_ENTER:
	default:
		SLIM_ASSERT(slim_false);
	}
	ChoiceCompo_SendActionEvent(self, (slim_opaque)action);
	TChoiceCompo_SetHighlight(self, slim_false);
}

/* class's event handler function */
static slim_bool
TChoiceCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TChoiceCompoAuxData *auxdata;
	TWnd list;
	TRect r;
	slim_bool ret;
#ifdef WAVE_CONFIG_USE_RTL
	slim_int flag;
#endif
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleInitialize);

	TWnd_BoundRect(self, &r);
#ifdef WAVE_CONFIG_USE_RTL
	flag = TWnd_Flag(self) & (WAVE_WNDFLAG_DIR_RTL | WAVE_WNDFLAG_DIR_OVERRIDE | WAVE_WNDFLAG_DIR_REORDERED | WAVE_WNDFLAG_RTL_ALIGN_RIGHT |
							  WAVE_WNDFLAG_SCROLL_LEFTALIGN | WAVE_WNDFLAG_SCROLL_TOPALIGN);
	list = TWave_ListCompo_NewWithFlag(TWnd_Wave(self), slim_nil, &r, flag, flag);	/* list inherits rtl-related flags */
#else
	list = TWave_ListCompo_New(TWnd_Wave(self), slim_nil, &r);
#endif

	if (list == slim_nil) {
		return slim_false;
	}
	TWnd_SetSkinID(list, TWnd_SkinID(self));
	TWnd_SetUserBehaviorProc(list, ChoiceCompo_ListWndBehaviorProc);
	TWnd_AndFlag(list, ~(WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_VISIBLE)); /* Ugh!: dirty trick */
	TWnd_AddChild(TWnd_DesktopWnd(self), list, -1);
	TWnd_SetCharset(list, TWnd_Charset(self));
	TWnd_SetFont(list, TWnd_Font(self));
	TWnd_SetUserData(list, (slim_opaque)self);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	auxdata->fStateFlag = 0;
	auxdata->fSelectedItemIndex = -1;
	auxdata->fMultiple = slim_false;
	auxdata->fListCompo = list;
	TWnd_ContentRect(TWnd_DesktopWnd(self), &auxdata->fDropDownBoundRect);
	auxdata->fStyle = TWave_ChoiceCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_ChoiceCompo_ClassMode(TWnd_Wave(self));
	if (auxdata->fMode->fDisableScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
		TWnd_OrFlag(list, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	}
	TListCompo_SetMode(list, &auxdata->fMode->fDropDownListMode);
	TListCompo_SetStyle(list, &auxdata->fStyle->fDropDownListStyle);
	TChoiceCompo_UnlocateAuxData(self, ctx);
	TWnd_CalcContentRect(list);

	ret = WAVE_BASE_WBP(self, &ctx->fChoiceCompoClass, in_event);
	if (!ret) {
		TWnd_Delete(list);
	}
	return ret;
}

static slim_bool
TChoiceCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleFinalize);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	if (list) /* list may be deleted at TWave_Wnd_Finalize() */
		TWnd_Delete(list);
	return WAVE_BASE_WBP(self, &ctx->fChoiceCompoClass, in_event);
}

static slim_bool
TChoiceCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	slim_int *margin, button_width;
	slim_bool bDisableScrollBar;

	SLIM_ENTER(TChoiceCompo_HandleCalcContentRect);

	TRect_SetRect(out_content, in_frame);
	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	margin = auxdata->fStyle->fMargin;
	bDisableScrollBar = auxdata->fMode->fDisableScrollBar;
	button_width = auxdata->fStyle->fButtonWidth;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	if (button_width == 0)
		button_width = TWnd_Style(self)->fScroll.fScrollSize;
	TRect_InsetEdgesA(out_content, margin);
	if (!bDisableScrollBar) {
		out_content->fWidth -= button_width;
#ifdef WAVE_CONFIG_USE_RTL
		if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			out_content->fX += button_width;
		}
#endif
	}

	return slim_true;
}

static slim_bool
TChoiceCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoStyle *compostyle;
	TWnd list;
	slim_int index, cindex;
	TString text;
	slim_char *s;
	slim_int len;
	TRect r;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandlePaint);

	TWnd_ContentRect(self, &r);
	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	list = auxdata->fListCompo;
	index = auxdata->fSelectedItemIndex;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	/* content background (even items background) */
	if (TWnd_IsEnabled(self)) {
		if (TWave_FocusWnd(TWnd_Wave(self)) == self)
			cindex = 1;
		else
			cindex = 0;
	} else
		cindex = 2;
	TGraphics_SetColor(in_g, compostyle->fSurfaceColor[cindex]);
	TGraphics_FillRect(in_g, &r);
	/* selected item */
	if (index >= 0) {
		text = TListCompo_ItemText(list, index);
		if (text != slim_nil) {
#ifdef WAVE_CONFIG_USE_RTL
			TString bidi_text;
			slim_int bidi_flag;
#endif

			s = TString_Lock(text);
			len = slim_strlen(s);
#ifdef WAVE_CONFIG_USE_RTL
			bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
			if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
				bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
			}
			slim_bidi_make_display_text(s, len, TWnd_Charset(self), bidi_flag, &bidi_text);
			if (bidi_text) {
				s = TString_Lock(bidi_text);
				len = slim_strlen(s);
			}

#endif
			TGraphics_SetColor(in_g, compostyle->fTextColor[cindex]);
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				slim_int x;
				slim_int text_width;

				text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
				TRect_InsetEdgesA(&r, compostyle->fTextMargin);
				x = r.fX + r.fWidth - text_width;
				TGraphics_DrawChars(in_g, s, 0, len,
						x, compostyle->fTextMargin[SLIM_EDGE_TOP]);
			} else {
#endif
				TGraphics_DrawChars(in_g, s, 0, len,
						compostyle->fTextMargin[SLIM_EDGE_LEFT], compostyle->fTextMargin[SLIM_EDGE_TOP]);
#ifdef WAVE_CONFIG_USE_RTL
			}
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
			}
#endif
			TString_Unlock(text);
		}
	}
	return slim_true;
}

static void
TChoiceCompo_DrawButton(TWnd self, TGraphics *in_g, TRect *in_r, slim_int in_type, slim_bool in_dim, slim_bool in_on, TScrollBarStyle *in_style)
{
	TRect r;
	slim_int n, x, y, dx, dy, dw, dh;

	SLIM_ENTER(TChoiceCompo_ScrollDrawButton);

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	x = 0;
	y = 0;
	dx = 0;
	dy = 0;
	dw = 0;
	dh = 0;
#endif
	TRect_SetRect(&r, in_r);
	TGraphics_SetColor(in_g, in_style->fScrollButtonColor);
	TGraphics_Frame3DRect(in_g, &r, !in_on, 2);
	TRect_Inset(&r, 2, 2);
	TGraphics_FillRect(in_g, &r);
	n = SLIM_MIN(r.fWidth, r.fHeight) * 2 / 5;
	switch (in_type) {
	case WAVE_SCROLLBUTTON_UP:
		x = r.fWidth / 2;
		y = (r.fHeight - n) / 2;
		dx = -1;
		dy = 1;
		dw = 2;
		dh = 0;
		break;
	case WAVE_SCROLLBUTTON_DOWN:
		x = r.fWidth / 2;
		y = (r.fHeight - n) / 2 + n;
		dx = -1;
		dy = -1;
		dw = 2;
		dh = 0;
		break;
	case WAVE_SCROLLBUTTON_LEFT:
		x = (r.fWidth - n) / 2;
		y = r.fHeight / 2 ;
		dx = 1;
		dy = -1;
		dw = 0;
		dh = 2;
		break;
	case WAVE_SCROLLBUTTON_RIGHT:
		x = (r.fWidth - n) / 2 + n;
		y = r.fHeight / 2;
		dx = -1;
		dy = -1;
		dw = 0;
		dh = 2;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	x += r.fX;
	y += r.fY;
	if (in_on) {
		x++;
		y++;
	}
	TRect_SetXYWH(&r, x, y, 1, 1);
	TGraphics_SetColor(in_g, in_dim ? in_style->fScrollDimArrowColor : in_style->fScrollArrowColor);
	while (n-- > 0) {
		TGraphics_FillRect(in_g, &r);
		TRect_Offset(&r, dx, dy);
		TRect_Inflate(&r, dw, dh);
	}
}

static slim_bool
TChoiceCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoStyle *compostyle;
	TChoiceCompoMode *mode;
	TGUIStyle *wndstyle;
	slim_int stateflag, button_width;
	TRect r;
	TColor color;
	slim_int margin[SLIM_EDGES];
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleFramePaint);

	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	TRect_Offset0(&r);
	wndstyle = TWnd_Style(self);
	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	stateflag = auxdata->fStateFlag;
	compostyle = auxdata->fStyle;
	mode = auxdata->fMode;
	margin[SLIM_EDGE_TOP] = auxdata->fStyle->fMargin[SLIM_EDGE_TOP];
	margin[SLIM_EDGE_BOTTOM] = auxdata->fStyle->fMargin[SLIM_EDGE_BOTTOM];
	margin[SLIM_EDGE_LEFT] = auxdata->fStyle->fMargin[SLIM_EDGE_LEFT];
	margin[SLIM_EDGE_RIGHT] = auxdata->fStyle->fMargin[SLIM_EDGE_RIGHT];
	TChoiceCompo_UnlocateAuxData(self, ctx);
	/* margin (focused condition) */
	if ((stateflag & WAVE_CHOICECOMPO_FOCUSED) != 0) {
		color = wndstyle->fCompoFocusColor;
	} else {
		margin[SLIM_EDGE_TOP]--;
		margin[SLIM_EDGE_BOTTOM]--;
		margin[SLIM_EDGE_LEFT]--;
		margin[SLIM_EDGE_RIGHT]--;

		TRect_InsetEdgesA(&r, margin);
		TGraphics_SetColor(in_g, wndstyle->fCompoNonFocusColor);
		TGraphics_FrameRect(in_g, &r, 1);

		TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
		TRect_Offset0(&r);
		color = TWnd_BackgroundColor(self);
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRectEdges(in_g, &r, margin);

	TWnd_FrameRectX(self, &r, TWnd_DesktopWnd(self));
	TRect_Offset0(&r);
	TRect_InsetEdgesA(&r, auxdata->fStyle->fMargin);
	/* dropdown button (the style is the same as scrollbar.) */
	button_width = compostyle->fButtonWidth;
	if (button_width == 0)
		button_width = wndstyle->fScroll.fScrollSize;
	if (button_width > 0 && !mode->fDisableScrollBar) {
		/* draw separator */
		TGraphics_SetColor(in_g, wndstyle->fScroll.fScrollSeparatorColor);
#ifdef WAVE_CONFIG_USE_RTL
		if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			TRect_SetXYWH(&r, r.fX + button_width - 1, r.fY, 1, r.fHeight);
		} else
#endif
		TRect_SetXYWH(&r, r.fX + r.fWidth - button_width, r.fY, 1, r.fHeight);
		TGraphics_FillRect(in_g, &r);
		/* draw direction arrow button. */
#ifdef WAVE_CONFIG_USE_RTL
		if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			r.fX -= button_width - 1;
		} else
#endif
		r.fX += 1;
		r.fWidth = button_width - 1;
		TChoiceCompo_DrawButton(self, in_g, &r, WAVE_SCROLLBUTTON_DOWN, !TWnd_IsEnabled(self),
				((stateflag & WAVE_CHOICECOMPO_HIGHLIGHT) != 0) ? slim_true : slim_false, &wndstyle->fScroll);
	}
	return slim_true;
}

static slim_bool
TChoiceCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_HandleKeyPress);

	SLIM_ASSERT(TWnd_IsEnabled(self));

	if (in_keycode == SLIM_VK_ENTER) {
		TChoiceCompo_EnterDropDown(self);
		return slim_true;
	} else
		return slim_false;
}

static slim_bool
TChoiceCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_HandleKeyRelease);

	SLIM_ASSERT(TWnd_IsEnabled(self));

	if (in_keycode == SLIM_VK_ENTER)
		return slim_true;
	else
		return slim_false;
}

static slim_bool
TChoiceCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	/* This function handles FrameMouseDown, too. */

	SLIM_ENTER(TChoiceCompo_HandleMouseDown);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_IsEnabled(self)) {
		TChoiceCompo_EnterDropDown(self);
	}
	return slim_true;
}

static slim_bool
TChoiceCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_HandleGotFocus);

	TChoiceCompo_SetFocused(self, slim_true);
	return slim_false; /* do event bubbling. */
}

static slim_bool
TChoiceCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_HandleLostFocus);

	TChoiceCompo_SetFocused(self, slim_false);
	return slim_false; /* do event bubbling. */
}

static slim_bool
TChoiceCompo_HandleEnable(TWnd self, TEvent *in_event)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleEnable);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	TWnd_Enable(list);

	TChoiceCompo_InvalDropdownButton(self);
	return slim_true;
}

static slim_bool
TChoiceCompo_HandleDisable(TWnd self, TEvent *in_event)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleDisable);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	TWnd_Disable(list);

	TChoiceCompo_InvalDropdownButton(self);
	return slim_true;
}

static slim_bool
TChoiceCompo_HandleHide(TWnd self, TEvent *in_event)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleHide);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	TWnd_Hide(list);

	TChoiceCompo_InvalDropdownButton(self);
	return slim_true;
}

static slim_bool
TChoiceCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_HandleReshape);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	TWnd_Reshape(list, in_newframe);

	return WAVE_BASE_WBP(self, &ctx->fChoiceCompoClass, in_event);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TChoiceCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;
	slim_bool entered;

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	entered = ((auxdata->fStateFlag & WAVE_CHOICECOMPO_ENTERDROP) != 0) ? slim_true : slim_false;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	SLIM_ENTER(TChoiceCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TChoiceCompo_HandleUpdateGuidance : %08x", self)); */

	/* If someone already set guidance information, preserve this */
	inout_event->fKeyCode &= ~SLIM_GUIDANCE_ENTER;
	if (!entered)
		inout_event->fKeyCode |= SLIM_GUIDANCE_ENTER;
	inout_event->fKeyChar |= SLIM_GUIDANCE_ENTER;
	inout_event->fModifiers = WAVE_COMPO_TYPE_CHOICE;
	inout_event->fArg = self;

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TChoiceCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TChoiceCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TChoiceCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TChoiceCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TChoiceCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TChoiceCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TChoiceCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TChoiceCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TChoiceCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TChoiceCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TChoiceCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TChoiceCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ENABLE, in_event, TChoiceCompo_HandleEnable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DISABLE, in_event, TChoiceCompo_HandleDisable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_HIDE, in_event, TChoiceCompo_HandleHide);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TChoiceCompo_HandleReshape);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TChoiceCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
			return WAVE_BASE_WBP(self, &ctx->fChoiceCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_ChoiceCompo_RegisterClass(TWave *in_wave)
{
	TChoiceCompoStyle *compostyle;
	TChoiceCompoMode *mode;
	TChoiceCompoContext *ctx;
	TListCompoStyle *liststyle;
	TListCompoMode *listmode;

	SLIM_ENTER(TWave_ChoiceCompo_RegisterClass);

	ctx = (TChoiceCompoContext *)slim_memory_alloc(sizeof(TChoiceCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fChoiceCompoClassStyle;
	compostyle->fMargin[SLIM_EDGE_LEFT] = WAVE_CHOICECOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_TOP] = WAVE_CHOICECOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_CHOICECOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_CHOICECOMPO_MARGIN;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_CHOICECOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_CHOICECOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_CHOICECOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_CHOICECOMPO_TEXTMARGIN;
	compostyle->fSurfaceColor[0] = SLIM_COLOR_WHITE;
	compostyle->fSurfaceColor[1] = SLIM_COLOR_WHITE;
	compostyle->fSurfaceColor[2] = SLIM_COLOR_WHITE;
	compostyle->fTextColor[0] = SLIM_COLOR_BLACK;
	compostyle->fTextColor[1] = SLIM_COLOR_BLACK;
	compostyle->fTextColor[2] = SLIM_COLOR_BLACK;
	compostyle->fButtonWidth = 0;
	compostyle->fMaxDisplayedItems = 20;

	mode = &ctx->fChoiceCompoClassMode;
	mode->fDisableScrollBar = slim_false;
	mode->fDropDownMode = 0;


	/* Drop Down List style */
	liststyle = &compostyle->fDropDownListStyle;
	liststyle->fItemBackgroundColor[0] = SLIM_COLOR_WHITE;
	liststyle->fItemBackgroundColor[1] = SLIM_COLOR_BLACK;
	liststyle->fItemBackgroundColor[2] = SLIM_COLOR_WHITE;
	liststyle->fItemBackgroundColor[3] = SLIM_COLOR_BLACK;
	liststyle->fItemBackgroundColor[4] = SLIM_COLOR_WHITE;
	liststyle->fItemBackgroundColor[5] = SLIM_COLOR_BLACK;
	liststyle->fItemBackgroundColor[6] = SLIM_COLOR_WHITE;
	liststyle->fItemBackgroundColor[7] = SLIM_COLOR_BLACK;

	liststyle->fItemTextColor[0] = SLIM_COLOR_BLACK;
	liststyle->fItemTextColor[1] = SLIM_COLOR_WHITE;
	liststyle->fItemTextColor[2] = SLIM_COLOR_GRAY;
	liststyle->fItemTextColor[3] = SLIM_COLOR_GRAY;
	liststyle->fItemTextColor[4] = SLIM_COLOR_BLACK;
	liststyle->fItemTextColor[5] = SLIM_COLOR_WHITE;
	liststyle->fItemTextColor[6] = SLIM_COLOR_GRAY;
	liststyle->fItemTextColor[7] = SLIM_COLOR_GRAY;

	liststyle->fMargin[SLIM_EDGE_LEFT] = WAVE_CHOICECOMPO_MARGIN;
	liststyle->fMargin[SLIM_EDGE_TOP] = WAVE_CHOICECOMPO_MARGIN;
	liststyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_CHOICECOMPO_MARGIN;
	liststyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_CHOICECOMPO_MARGIN;
	liststyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_CHOICECOMPO_TEXTMARGIN;
	liststyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_CHOICECOMPO_TEXTMARGIN;
	liststyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_CHOICECOMPO_TEXTMARGIN;
	liststyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_CHOICECOMPO_TEXTMARGIN;

	listmode = &ctx->fChoiceCompoClassMode.fDropDownListMode;
	listmode->fPageScrollPolicy = WAVE_LISTCOMPO_PAGESCROLL_FULL0;
	listmode->fOnceExitInMultiple = slim_false;
	listmode->fCyclicScroll = slim_false;
	listmode->fDisableScrollBar = slim_false;
	listmode->fEnableTextFolding = slim_false;
#ifdef WAVE_CONFIG_USE_MARQUEE
	listmode->fEnableMarquee = slim_false;
	listmode->fMaxMarqueeCount = 0;
	listmode->fMarqueeFirstDelay = 1000;
	listmode->fMarqueeDelay = 500;
#endif
	listmode->fShortCutModifiers = -1;
	listmode->fFlag = WAVE_LISTCOMPO_MODE_NONE;
	listmode->fMinLines = 0;
	listmode->fMaxLines = 0;

	ctx->fChoiceCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fChoiceCompoClass, -1,
										sizeof(TChoiceCompoAuxData), TChoiceCompo_WndBehaviorProc);
	ctx->fChoiceCompoClass.fClassStyle = (slim_opaque)compostyle;
	ctx->fChoiceCompoClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, ctx->fChoiceCompoClassHandle, SLIM_T("Choice"));
	return &ctx->fChoiceCompoClass;
}

void
TWave_ChoiceCompo_UnregisterClass(TWave *in_wave)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE, slim_nil);
}

TChoiceCompoStyle *
TWave_ChoiceCompo_ClassStyle(TWave *in_wave)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	SLIM_ENTER(TWave_ChoiceCompo_ClassStyle);

	return (TChoiceCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fChoiceCompoClassHandle);
}

TChoiceCompoStyle *
TWave_ChoiceCompo_ClassDefaultStyle(TWave *in_wave)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	SLIM_ENTER(TWave_ChoiceCompo_ClassDefaultStyle);

	return (TChoiceCompoStyle *)&ctx->fChoiceCompoClassStyle;
}

TChoiceCompoMode *
TWave_ChoiceCompo_ClassMode(TWave *in_wave)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	SLIM_ENTER(TWave_ChoiceCompo_ClassMode);

	return (TChoiceCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fChoiceCompoClassHandle);
}

void
TWave_ChoiceCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TChoiceCompoStyle *in_compostyle, TChoiceCompoMode *in_compomode,
		slim_int *out_width, slim_int *out_height)
{
	/*
		The followings are the formula that window size is calculated from the result of this.
			window width = *out_width + [width of item's text]
			window height = *out_height + [height of item's text]
	*/

	SLIM_ENTER(TWave_ChoiceCompo_MinSize);

	if (in_wndstyle == slim_nil)
		in_wndstyle = TWave_GUIStyle_SystemStyle(in_wave);
	if (in_compostyle == slim_nil)
		in_compostyle = TWave_ChoiceCompo_ClassStyle(in_wave);
	if (in_compomode == slim_nil)
		in_compomode = TWave_ChoiceCompo_ClassMode(in_wave);
	if (out_width != slim_nil) {
		*out_width = WAVE_EDGE_WIDTH(in_compostyle->fMargin) + WAVE_EDGE_WIDTH(in_compostyle->fTextMargin);
		if (!in_compomode->fDisableScrollBar)
			*out_width += in_wndstyle->fScroll.fScrollSize;
	}
	if (out_height != slim_nil)
		*out_height = WAVE_EDGE_HEIGHT(in_compostyle->fMargin) + WAVE_EDGE_HEIGHT(in_compostyle->fTextMargin);
}

TWnd
TWave_ChoiceCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	SLIM_ENTER(TWave_ChoiceCompo_New);
	return TWave_ChoiceCompo_NewWithFlag(in_wave, in_parent, in_bounds, 0, 0);
}

TWnd
TWave_ChoiceCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd ret;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD;
	slim_int flag;

	SLIM_ENTER(TWave_ChoiceCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fChoiceCompoClass, slim_nil, 0,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_CHOICE);
	return ret;
}

TChoiceCompoStyle *
TChoiceCompo_Style(TWnd self)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoStyle *compostyle;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_Style);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TChoiceCompoStyle *
TChoiceCompo_SetStyle(TWnd self, TChoiceCompoStyle *in_style)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoStyle *compostyle;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetStyle);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TChoiceCompoMode *
TChoiceCompo_Mode(TWnd self)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoMode *compomode;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_Mode);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return compomode;
}

TChoiceCompoMode *
TChoiceCompo_SetMode(TWnd self, TChoiceCompoMode *in_mode)
{
	TWnd list;
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoMode *compomode;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetMode);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	auxdata->fMode = in_mode;
	list = auxdata->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
	if (!list)
		return slim_nil;
#endif
	TListCompo_SetMode(list, &in_mode->fDropDownListMode);
	if (in_mode->fDisableScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
		if (list)
			TWnd_OrFlag(list, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	} else {
		TWnd_AndFlag(self, ~(WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL));
		if (list)
			TWnd_AndFlag(list, ~(WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL));
	}
	return compomode;
}

slim_int
TChoiceCompo_Items(TWnd self)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_Items);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return TListCompo_Items(list);
}

slim_bool
TChoiceCompo_AddItem(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index)
{
	return TChoiceCompo_AddItemWithFlag(self, in_s, in_len, in_index, 0);
}

slim_bool
TChoiceCompo_AddItemWithFlag(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index, slim_int in_flag)
{
	TChoiceCompoAuxData *auxdata;
	slim_bool ret;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_AddItem);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	ret = TListCompo_AddItemWithFlag(auxdata->fListCompo, in_s, in_len, in_index, in_flag);
	if (ret) { /* addition succeeded. */
		if (in_index >= 0) { /* it isn't addition of appending. */
			if (auxdata->fSelectedItemIndex >= 0) { /* there is selected item. */
				if (auxdata->fSelectedItemIndex >= in_index) { /* it was added in before of selected item. */
					auxdata->fSelectedItemIndex++;
				}
			}
		}
	}
	TChoiceCompo_UnlockAuxData(self, ctx);
	return ret;
}

void
TChoiceCompo_DeleteItem(TWnd self, slim_int in_index)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	slim_int max, newindex;
	TWnd list;

	SLIM_ENTER(TChoiceCompo_DeleteItem);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	list = auxdata->fListCompo;
	TListCompo_DeleteItem(list, in_index);
	if (auxdata->fSelectedItemIndex >= 0 &&
		in_index <= auxdata->fSelectedItemIndex) {
		if (auxdata->fMultiple){
			max = TListCompo_Items(list);
			for (newindex = 0; newindex < max; newindex++) {
				if (TListCompo_IsSelectedItem(list, newindex))
					break;
			}
			if (max == newindex){
				auxdata->fSelectedItemIndex = -1;
			}else{
				auxdata->fSelectedItemIndex = newindex;
			}
		}else{
			auxdata->fSelectedItemIndex = TListCompo_CurrentSelectedItemIndex(list);
		}
		TChoiceCompo_InvalContent(self);
	}
	TChoiceCompo_UnlockAuxData(self, ctx);
}

slim_bool
TChoiceCompo_ReplaceItemText(TWnd self, slim_char *in_s, slim_int in_len, slim_int in_index)
{
	TChoiceCompoAuxData *auxdata;
	slim_bool ret;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_ReplaceItemText);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	ret = TListCompo_ReplaceItemText(auxdata->fListCompo, in_s, in_len, in_index);
	if (ret) { /* replaceing succeeded. */
		if (auxdata->fSelectedItemIndex >= 0) { /* there is selected item. */
			if (auxdata->fSelectedItemIndex == in_index) { /* text of selected item was replaced. */
				TChoiceCompo_InvalContent(self);
			}
		}
	}
	TChoiceCompo_UnlockAuxData(self, ctx);
	return ret;
}

TString
TChoiceCompo_ItemText(TWnd self, slim_int in_index)
{
	TWnd list;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_ItemText);

	list = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return TListCompo_ItemText(list, in_index); /* must not delete or change this. */
}

slim_int
TChoiceCompo_CurrentSelectedItemIndex(TWnd self)
{
	slim_int index;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_CurrentSelectedItemIndex);

	index = TChoiceCompo_LocateAuxData(self, ctx)->fSelectedItemIndex;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return index;
}

void
TChoiceCompo_SetCurrentSelectedItem(TWnd self, slim_int in_index)
{
	TChoiceCompoAuxData *auxdata;
	slim_int index;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetCurrentSelectedItem);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	index = auxdata->fSelectedItemIndex;
	auxdata->fSelectedItemIndex = in_index;
	TChoiceCompo_UnlocateAuxData(self, ctx);
	if (in_index != index) {
		ChoiceCompo_SendActionEvent(self, (slim_opaque)WAVE_CHOICECOMPO_ACTION_SELCHANGED);
		TChoiceCompo_InvalContent(self);
	}
}

TWndClassHandle
TWave_ChoiceCompo_ClassHandle(TWave *in_wave)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_CHOICE);
	return ctx->fChoiceCompoClassHandle;
}

slim_int
TChoiceCompo_State(TWnd self)
{
	slim_int ret;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_State);
	ret = TChoiceCompo_LocateAuxData(self, ctx)->fStateFlag;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	return ret;
}

void
TChoiceCompo_DropDownBoundRect(TWnd self, TRect *out_r)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_DropDownBoundRect);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	TRect_SetRect(out_r, &auxdata->fDropDownBoundRect);
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return;
}

slim_bool
TChoiceCompo_SetDropDownBoundRect(TWnd self, TRect *in_r)
{
	TChoiceCompoAuxData *auxdata;
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);

	SLIM_ENTER(TChoiceCompo_SetDropDownBoundRect);

	auxdata = TChoiceCompo_LocateAuxData(self, ctx);
	TRect_SetRect(&auxdata->fDropDownBoundRect, in_r);
	TChoiceCompo_UnlocateAuxData(self, ctx);
	return slim_true;
}

TWnd
TChoiceCompo_DropDownList(TWnd self)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TWnd ret;

	SLIM_ENTER(TChoiceCompo_DropDownList);

	ret = TChoiceCompo_LocateAuxData(self, ctx)->fListCompo;
	TChoiceCompo_UnlocateAuxData(self, ctx);

	return ret;
}

slim_bool
TChoiceCompo_IsSelectedItem(TWnd self, slim_int in_index)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;
	slim_bool ret;

	SLIM_ENTER(TChoiceCompo_IsSelectedItem);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);

	SLIM_ASSERT(auxdata->fMultiple);
	ret = TListCompo_IsSelectedItem(auxdata->fListCompo, in_index);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return ret;
}

void
TChoiceCompo_SetItemSelected(TWnd self, slim_bool in_selected, slim_int in_index)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;

	SLIM_ENTER(TChoiceCompo_SetItemSelected);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	SLIM_ASSERT(auxdata->fMultiple);
	TListCompo_SetItemSelected(auxdata->fListCompo, in_selected, in_index);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return;
}

void
TChoiceCompo_SetMultiple(TWnd self, slim_bool in_multiple)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;

	SLIM_ENTER(TChoiceCompo_SetMultiple);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	auxdata->fMultiple = in_multiple;
	TListCompo_SetMultiple(auxdata->fListCompo, in_multiple);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return;
}

slim_bool
TChoiceCompo_IsMultiple(TWnd self)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;
	slim_bool ret;

	SLIM_ENTER(TChoiceCompo_IsMultiple);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	ret = TListCompo_IsMultiple(auxdata->fListCompo);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return ret;
}

void
TChoiceCompo_EnableItem(TWnd self, slim_int in_index, slim_bool in_enable)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;

	SLIM_ENTER(TChoiceCompo_EnableItem);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	TListCompo_EnableItem(auxdata->fListCompo, in_index, in_enable);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return;
}

slim_bool
TChoiceCompo_IsItemEnabled(TWnd self, slim_int in_index)
{
	TChoiceCompoContext *ctx = (TChoiceCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_CHOICE);
	TChoiceCompoAuxData *auxdata;
	slim_bool ret;

	SLIM_ENTER(TChoiceCompo_IsItemEnabled);

	auxdata = TChoiceCompo_LockAuxData(self, ctx);
	ret = TListCompo_IsItemEnabled(auxdata->fListCompo, in_index);
	TChoiceCompo_UnlockAuxData(self, ctx);
	return ret;
}

