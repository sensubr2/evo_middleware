/*
	plcompo_list.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

/* -- size */

#define PLLIST_DEFAULT_INTERNALMARGIN_V		0
#define PLLIST_DEFAULT_INTERNALMARGIN_H		0
#define PLLIST_DEFAULT_PADDING_V			0
#define PLLIST_DEFAULT_PADDING_H			0
#define PLLIST_DEFAULT_BORDER			2

/*#define PLLIST_DEBUG*/
#ifdef PLLIST_DEBUG
#define PLLIST_DP SLIM_DP
#else
#define PLLIST_DP(arg) ((void)0)
#endif

static void TPLClassList_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassList_SetDefaultStyle(TPLGlobal *self);

slim_bool
TPLGlobal_ClassList_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, PLList_Common_GetListContextSize());
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_LIST);

	TPLGlobal_Class_Register(self, cls);

	/* style*/
	TPLClassList_SetInterface(cls);
	TPLGlobal_ClassList_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassList_Finalize(TPLGlobal *self)
{
}

#ifdef STB_PATCHES_217
void TPLPlate_SetFocusedTextColor(TPLGlobal *self,TColor in_color)
{
	
	TPLClass *cls;
	TPLStyle *style;
	TPLTextStyle *text_style;
	
	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_TEXT);
	style = cls->fDefaultStyle;
	text_style = &style->u.fText;
	if(in_color!=0)
		text_style->fFocusedTextColor = in_color;
	else 
		text_style->fFocusedTextColor = PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT;
	
}
#endif /* STB_PATCHES_217 */

static void
TPLGlobal_ClassList_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_LIST);
	style = cls->fDefaultStyle;

	/* list style */
	PLList_Common_SetDefaultStyle(&style->u.fList);

	/* fgclor/bgcolor */
	style->fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	style->fBackgroundColor = SLIM_COLOR_WHITE;
	/* margin */
	style->fInternalMargin[SLIM_STYLE_LEFT] = PLLIST_DEFAULT_INTERNALMARGIN_H;
	style->fInternalMargin[SLIM_STYLE_RIGHT] = PLLIST_DEFAULT_INTERNALMARGIN_H;
	style->fInternalMargin[SLIM_STYLE_TOP] = PLLIST_DEFAULT_INTERNALMARGIN_V;
	style->fInternalMargin[SLIM_STYLE_BOTTOM] = PLLIST_DEFAULT_INTERNALMARGIN_V;
	/* padding */
	style->fPadding[SLIM_STYLE_LEFT] = PLLIST_DEFAULT_PADDING_H;
	style->fPadding[SLIM_STYLE_RIGHT] = PLLIST_DEFAULT_PADDING_H;
	style->fPadding[SLIM_STYLE_TOP] = PLLIST_DEFAULT_PADDING_V;
	style->fPadding[SLIM_STYLE_BOTTOM] = PLLIST_DEFAULT_PADDING_V;
	/* border */
	style->fBorder[SLIM_STYLE_LEFT] = PLLIST_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_RIGHT] = PLLIST_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_TOP] = PLLIST_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_BOTTOM] = PLLIST_DEFAULT_BORDER;
	/* border style */
	style->fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_INSET;
	/* border color */
	style->fBorderColor[SLIM_STYLE_LEFT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_RIGHT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_TOP] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_BOTTOM] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
}

static slim_bool
TPLList_Initialize(TPLPlate self)
{
	slim_bool ret;
	TPLStyle *style;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ret = TPLList_Common_Initialize(self);
	if (!ret){
		return slim_false;
	}
	style = TPLPlate_GetClassStyle(self);
	TPLList_Common_SetStyle(self, &style->u.fList);
	return slim_true;
}

static void
TPLList_Finalize(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_Finalize(self);
}

slim_bool
TPLList_IsEditing(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_IsEditing(self);
}

void
TPLList_SetEditing(TPLPlate self, slim_bool in_edit)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_SetEditing(self, in_edit);
	TPLPlate_Inval(self);
}

slim_bool
TPLList_AddItem(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	slim_bool needselect, ret;
	slim_int index;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	ret = TPLList_Common_AddItem(self, in_info, in_next_info, &needselect, &index);
	if (ret && needselect){
		TPLList_Common_SetItemSelected(self, index, slim_true, slim_false);
		TPLList_Common_SetCaretPos(self, index, SLIM_DOWN);
	}
	return ret;
}

slim_bool
TPLList_RemoveItem(TPLPlate self, slim_pix in_option_pix, slim_int in_index)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_RemoveItem(self, in_option_pix, in_index);
}

slim_bool
TPLList_AddOptGroup(TPLPlate self, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_AddOptGroup(self, in_info, in_next_info, out_awsoptgroup);
}

slim_bool
TPLList_RemoveOptGroup(TPLPlate self, slim_pix in_optgroup_pix, slim_opaque in_awsoptgroup)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_RemoveOptGroup(self, in_optgroup_pix, in_awsoptgroup);
}

void
TPLList_SetClose(TPLPlate self, slim_bool in_close)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_SetClose(self, in_close);
}

TPLPlate
TPLList_GetOwnerChoice(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_GetOwnerChoice(self);
}

static void
TPLList_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_GetControlInfo(self, out_info);
}

static slim_bool
TPLList_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	return TPLList_Common_SetControlInfo(self, in_info);
}

static slim_bool
TPLList_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
 
	done = slim_false;
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SELECTED:
		done = TPLList_Common_SetPageInputValueSelected(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		done = TPLList_Common_SetPageInputStyleSize(self, in_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		done = TPLList_Common_SetPageInputValueOptionText(self, in_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL:
		done = TPLList_Common_SetPageInputValueOptGroupLabel(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
			TPLList_Common_SetPageInputStyleDisabled(self, in_value);
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_OPTION_DISABLED:
		done = TPLList_Common_SetPageInputStyleOptionDisabled(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_OPTGROUP_DISABLED:
		done = TPLList_Common_SetPageInputStyleOptGroupDisabled(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		done = TPLList_Common_SetPageInputStyleAWSFont(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		done = TPLList_Common_SetPageInputStyleTextAlign(self, in_value);
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		TPLPlate_SetContentBackgroundColor(self, in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(self, in_value->u.fColor.fColor);
		done = slim_true;
		break;
	}
	if (done){
		TPLPlate_Inval(self);
	}
	return done;
}

static slim_bool
TPLList_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_SELECTED:
		done = TPLList_Common_GetPageInputValueSelected(self, out_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTION_TEXT:
		done = TPLList_Common_GetPageInputValueOptionText(self, out_value);
		break;
	case SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL:
		done = TPLList_Common_GetPageInputValueOptGroupLabel(self, out_value);
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for list compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		done = TPLList_Common_GetPageInputStyleNaturalSize(self, out_value);
		break;
	}
	return done;
}

static slim_bool
TPLList_Blur(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	if (TPLList_IsEditing(self)){
		TPLList_SetEditing(self, slim_false);
		TPLList_Common_SetClose(self, slim_false);
	}
	return slim_true;
}

static void
TPLList_EnterControl(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	if (!TPLList_IsEditing(self)){
		TPLList_SetEditing(self, slim_true);
	}
}

static void
TPLList_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_MoveTo(self, in_x, in_y);
}

static void
TPLList_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_Resize(self, in_width, in_height);
}

static void
TPLList_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_SetDisabled(self, in_disabled);
}

static slim_int
TPLList_QueryUIGuidance(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	return TPLList_Common_QueryUIGuidance(self);
}

static void
TPLList_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	TPLList_Common_Draw(self, in_dc, in_pane);
}

static void
TPLList_Show(TPLPlate self, slim_bool in_show)
{
	TPLList_Common_Show(self, in_show);
}

/* event */

static slim_bool
TPLList_OnKeyPress(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	PLLIST_DP(("TPLList_OnKeyPress(): code:%08x, char:%08x, modifier:%08x", in_event->u.Key.fCode, in_event->u.Key.fChar, in_event->u.Key.fModifier));

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));
	SLIM_ASSERT(SLIM_IF_THEN(TPLList_Common_IsDropDownList(self), (in_event->fTarget == TPLList_Common_GetOwnerChoice(self))));
	SLIM_ASSERT(SLIM_IF_THEN(TPLList_Common_IsDropDownList(self), (TPLPlate_IsFocused(TPLList_Common_GetOwnerChoice(self)))));

	TPLList_Common_NotifyKeyEvent(self, in_event);

	ret = slim_false;
	switch (in_event->u.Key.fCode){
	case SLIM_VK_ENTER:
		ret = TPLList_Common_DisposeEnterKeyEvent(self, in_event);
		break;
	case SLIM_VK_ESCAPE:
		ret = TPLList_Common_DisposeEscapeKeyEvent(self, in_event);
		break;
	case SLIM_VK_PAGE_UP:
		ret = TPLList_Common_DisposePageUpKeyEvent(self, in_event);
		break;
	case SLIM_VK_PAGE_DOWN:
		ret = TPLList_Common_DisposePageDownKeyEvent(self, in_event);
		break;
	case SLIM_VK_LEFT:
		ret = TPLList_Common_DisposeLeftKeyEvent(self, in_event);
		break;
	case SLIM_VK_UP:
		ret = TPLList_Common_DisposeUpKeyEvent(self, in_event);
		break;
	case SLIM_VK_RIGHT:
		ret = TPLList_Common_DisposeRightKeyEvent(self, in_event);
		break;
	case SLIM_VK_DOWN:
		ret = TPLList_Common_DisposeDownKeyEvent(self, in_event);
		break;
	case SLIM_VK_HOME:
		ret = TPLList_Common_DisposeHomeKeyEvent(self, in_event);
		break;
	case SLIM_VK_END:
		ret = TPLList_Common_DisposeEndKeyEvent(self, in_event);
		break;
	default:
		break;
	}
	PLLIST_DP(("TPLList_OnKeyPress(): %s", (ret ? SLIM_T("Handled") : SLIM_T("Not Handled"))));

	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;	
}

static slim_bool
TPLList_OnKeyRelease(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnKeyRelease(): (%d, %d) modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fModifier));

	TPLList_Common_NotifyKeyEvent(self, in_event);
	ret = TPLList_Common_OnKeyRelease(self, in_event);
	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

static slim_bool
TPLList_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnMouseMove(): (%d, %d) modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fModifier));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	ret = TPLList_Common_OnMouseMove(self, in_event);
	if (ret){
		TPLPlate_Inval(self);
	}
	return slim_true;
}

static slim_bool
TPLList_OnMouseDrag(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnMouseDrag(): (%d, %d) button:%d modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLList_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnMouseDown(): (%d, %d) button:%d modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	ret = TPLList_Common_OnMouseDown(self, in_event);
	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

static slim_bool
TPLList_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnMouseUp(): (%d, %d) button:%d modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLList_OnMouseWheel(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnMouseWheel(): (%d, %d) modifier:%08x delta:%d detail:%d", in_event->u.Wheel.fX, in_event->u.Wheel.fY, in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta, in_event->u.Wheel.fDetail));
	
	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	ret = TPLList_Common_OnMouseWheel(self, in_event);
	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

static slim_bool
TPLList_OnClick(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnClick(): (%d, %d) modifier:%08x delta:%d detail:%d", in_event->u.Wheel.fX, in_event->u.Wheel.fY, in_event->u.Wheel.fModifier, in_event->u.Wheel.fDelta, in_event->u.Wheel.fDetail));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	ret = TPLList_Common_OnClick(self, in_event);
	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

static slim_bool
TPLList_OnDblClick(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	PLLIST_DP(("TPLList_OnDblClick(): (%d, %d) button:%d modifier:%08x", in_event->u.Mouse.fX, in_event->u.Mouse.fY, in_event->u.Mouse.fButton, in_event->u.Mouse.fModifier));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLList_OnContextMenu(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_LIST));

	if (TPLList_Common_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static void
TPLClassList_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;

	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlKeyEventProc(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLList_Initialize;
	interface.fFinalizeProc = TPLList_Finalize;
	interface.fDrawProc = TPLList_Draw;
	interface.fShowProc = TPLList_Show;
	interface.fBlurProc = TPLList_Blur;
	interface.fEnterControlProc = TPLList_EnterControl;
	interface.fMoveToProc = TPLList_MoveTo;
	interface.fResizeProc = TPLList_Resize;
	interface.fSetDisabledProc = TPLList_SetDisabled;
	interface.fQueryUIGuidanceProc = TPLList_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLList_SetControlInfo;
	interface.fGetControlInfoProc = TPLList_GetControlInfo;
	interface.fSetControlValueProc = TPLList_SetControlValue;
	interface.fGetControlValueProc = TPLList_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_KeyPress] = TPLList_OnKeyPress;
	interface.fHandleEventProc[PLATE_EVENT_KeyRelease] = TPLList_OnKeyRelease;
	interface.fHandleEventProc[PLATE_EVENT_MouseMove] = TPLList_OnMouseMove;
	interface.fHandleEventProc[PLATE_EVENT_MouseDrag] = TPLList_OnMouseDrag;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLList_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLList_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseWheel] = TPLList_OnMouseWheel;
	interface.fHandleEventProc[PLATE_EVENT_Click] = TPLList_OnClick;
	interface.fHandleEventProc[PLATE_EVENT_DblClick] = TPLList_OnDblClick;
	interface.fHandleEventProc[PLATE_EVENT_ContextMenu] = TPLList_OnContextMenu;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif /* SLIM_CONFIG_USE_PLATE */

