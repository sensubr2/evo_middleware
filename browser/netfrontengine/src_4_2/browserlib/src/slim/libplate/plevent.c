/*
	plevent.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

void
TPLEvent_SetKeyPress(TPLEvent *self, TPLPlate in_target, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_KeyPress;
	self->fTarget = in_target;
	self->u.Key.fCode = in_code;
	self->u.Key.fChar = in_char;
	self->u.Key.fModifier = in_modifier;
	self->u.Key.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetKeyRelease(TPLEvent *self, TPLPlate in_target, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_KeyRelease;
	self->fTarget = in_target;
	self->u.Key.fCode = in_code;
	self->u.Key.fChar = in_char;
	self->u.Key.fModifier = in_modifier;
	self->u.Key.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseMove(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_MouseMove;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseDrag(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_MouseDrag;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseDown(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_MouseDown;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fButton = in_button;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fDetail = in_detail;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseUp(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_MouseUp;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fButton = in_button;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fDetail = in_detail;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseWheel(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_delta, slim_int in_detail, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_MouseWheel;
	self->fTarget = in_target;
	self->u.Wheel.fX = in_x;
	self->u.Wheel.fY = in_y;
	self->u.Wheel.fModifier = in_modifier;
	self->u.Wheel.fDelta = in_delta;
	self->u.Wheel.fDetail = in_detail;
	self->u.Wheel.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetMouseIn(TPLEvent *self, TPLPlate in_target)
{
	self->fType = PLATE_EVENT_MouseIn;
	self->fTarget = in_target;
}

void
TPLEvent_SetMouseOut(TPLEvent *self, TPLPlate in_target)
{
	self->fType = PLATE_EVENT_MouseOut;
	self->fTarget = in_target;
}

void
TPLEvent_SetClick(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_Click;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fButton = in_button;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fDetail = in_detail;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetDblClick(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_DblClick;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fButton = in_button;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetContextMenu(TPLEvent *self, TPLPlate in_target, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	self->fType = PLATE_EVENT_ContextMenu;
	self->fTarget = in_target;
	self->u.Mouse.fX = in_x;
	self->u.Mouse.fY = in_y;
	self->u.Mouse.fButton = in_button;
	self->u.Mouse.fModifier = in_modifier;
	self->u.Mouse.fDetail = in_detail;
	self->u.Mouse.fParamHolderPix = in_param_holder_pix;
}

void
TPLEvent_SetPick(TPLEvent *self, TPLPlate in_target)
{
	self->fType = PLATE_EVENT_Pick;
	self->fTarget = in_target;
}

void
TPLEvent_SetPaint(TPLEvent *self, TPLPlate in_target, TRect *in_r)
{
	self->fType = PLATE_EVENT_Paint;
	self->fTarget = in_target;
	TRect_SetRect(&(self->u.Paint.fRect), in_r);
}

void
TPLEvent_Duplicate(TPLEvent *self, TPLEvent *in_orig)
{
	*self = *in_orig;
}

slim_bool
TPLEvent_Dispatch(TPLEvent *self)
{
	TPLPlate target;
	TPLClass *cls;
	slim_bool ret;

	target = self->fTarget;
	cls = TPLPlate_GetClass(target);
	ret = cls->fInterface.fHandleEventProc[self->fType](target, self);

	if(ret){
		if(self->fType != PLATE_EVENT_MouseIn && self->fType != PLATE_EVENT_MouseOut){
			TPLPlate_Update(self->fTarget);
#if 0
			/* If the platform's event process is fast, the display update is delayed. See nf34-1906.*/
			TBrowser_WakeUpApplication(TPLPlate_GetBrowser(self->fTarget));
#else
			TPL_NotifyUpdate(TPLPlate_GetPL(self->fTarget));
#endif
		}
	}
	return ret;
}

slim_bool
TPLEvent_Redirect(TPLEvent *self, TPLPlate in_target)
{
	TPLClass *cls;

	cls = TPLPlate_GetClass(in_target);
	return cls->fInterface.fHandleEventProc[self->fType](in_target, self);
}

TPL *
PLEvent_GetPL(TAWSEventListener *in_evl)
{
	TPL *pl;

	switch(in_evl->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		pl = (TPL *)in_evl->uWindow.fWindow->fPlateWindowContext->fImplementation;
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		pl = (TPL *)in_evl->uPane.fPane->fBrowserWindow->fPlateWindowContext->fImplementation;
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		pl = (TPL *)in_evl->uPageInput.fPane->fBrowserWindow->fPlateWindowContext->fImplementation;
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		pl = (TPL *)in_evl->uEmbedWindow.fPane->fBrowserWindow->fPlateWindowContext->fImplementation;
		break;
	default:
		SLIM_ASSERT(slim_false);
		pl = slim_nil;
		break;
	}
	return pl;
}

TPLPlate
PLEvent_GetFocusedTarget(TAWSEventListener *in_evl)
{
	return TPL_GetFocusedTarget(PLEvent_GetPL(in_evl));
}

TPLPlate
PLEvent_GetFocusedPane(TAWSEventListener *in_evl)
{
	return TPL_GetFocusedPane(PLEvent_GetPL(in_evl));
}

TPLPlate
PLEvent_GetCapturing(TAWSEventListener *in_evl)
{
	return TPL_GetCapturing(PLEvent_GetPL(in_evl));
}

#ifdef SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET
TPLPlate
PLEvent_GetTargetByXY(TAWSEventListener *in_evl, slim_int in_x, slim_int in_y, slim_bool in_performance)
{
	TAWSPane pane;
	TBrowserPane *brpane, *selected_brpane;

	switch(in_evl->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		brpane = TBrowserWindow_RootPane(in_evl->uWindow.fWindow);
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		brpane = in_evl->uPane.fPane;
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		brpane = in_evl->uPageInput.fPane;
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		brpane = in_evl->uEmbedWindow.fPane;
		break;
	default:
		SLIM_ASSERT(slim_false);
		brpane = slim_nil;
		break;
	}
	
	pane = TBrowserPane_AWSPane(brpane);
	selected_brpane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(brpane));
	if (selected_brpane) {
		pane = TBrowserPane_AWSPane(selected_brpane);	
	}

	return TPLPane_GetNestedTargetByXY(pane, in_x, in_y, in_performance);
}
#else
TPLPlate
PLEvent_GetTargetByXY(TAWSEventListener *in_evl, slim_int in_x, slim_int in_y)
{
	TAWSPane pane;
	TBrowserPane *brpane, *selected_brpane;

	switch(in_evl->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		brpane = TBrowserWindow_RootPane(in_evl->uWindow.fWindow);
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		brpane = in_evl->uPane.fPane;
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		brpane = in_evl->uPageInput.fPane;
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		brpane = in_evl->uEmbedWindow.fPane;
		break;
	default:
		SLIM_ASSERT(slim_false);
		brpane = slim_nil;
		break;
	}
	
	pane = TBrowserPane_AWSPane(brpane);
	selected_brpane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(brpane));
	if (selected_brpane) {
		pane = TBrowserPane_AWSPane(selected_brpane);	
	}
	return TPLPane_GetNestedTargetByXY(pane, in_x, in_y);
}
#endif

#endif

