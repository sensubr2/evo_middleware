/*
	plclass.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE

static void TPLClassInterface_SetDefault(TPLClassInterface *self);

slim_bool
TPLGlobal_Class_Initialize(TPLGlobal *self)
{
	slim_int i;
	slim_int result;
	TPLClass *plate_cls, *native_cls;

	plate_cls = native_cls = slim_nil;
	self->fSkinManager = slim_nil;
	self->fStyleManager = slim_nil;
	self->fIsDefaultStyleApplied = slim_false;

	for (i = 0; i < PLATE_CLASS_NUM_MAX; i++) {
		self->fClass[i] = slim_nil;
	}
	self->fClassNum = 0;

	/* plate class */
	plate_cls = PLClass_New();
	if (plate_cls == slim_nil) {
		return slim_false;
	}

	/* native class */
	native_cls = PLClass_New();
	if (native_cls == slim_nil) {
		goto native_alloc_error;
	}

	/* skin manager */
	self->fSkinManager = PLSkinManager_New();
	if (self->fSkinManager == slim_nil) {
		goto skinman_alloc_error;
	}
	/* style manager */
	self->fStyleManager = PLStyleManager_New(self);
	if (!self->fStyleManager){
		goto styleman_alloc_error;
	}

	result = TPLClass_Initialize(plate_cls, PLATE_CLASSID_PLATE, 0);
	if (result != SLIM_E_OK) {
		goto cls_init_error;
	}
	result = TPLClass_Initialize(native_cls, PLATE_CLASSID_NATIVE, 0);
	if (result != SLIM_E_OK) {
		goto native_init_error;
	}

	TPLGlobal_Class_Register(self, native_cls);
	TPLGlobal_Class_Register(self, plate_cls);

	return slim_true;

native_init_error:
	TPLClass_Finalize(plate_cls);
cls_init_error:
	TPLStyleManager_Delete(self->fStyleManager);
styleman_alloc_error:
	TPLSkinManager_Delete(self->fSkinManager);
skinman_alloc_error:
	TPLClass_Delete(native_cls);
native_alloc_error:
	TPLClass_Delete(plate_cls);

	return slim_false;
}

void
TPLGlobal_Class_Finalize(TPLGlobal *self)
{
	slim_int i;

	for (i = 0; i < PLATE_CLASS_NUM_MAX; i++){
		if (self->fClass[i] != slim_nil){
			TPLClass_Finalize(self->fClass[i]);
			TPLClass_Delete(self->fClass[i]);
			self->fClass[i] = slim_nil;
		}
	}
	TPLSkinManager_Delete(self->fSkinManager);
	TPLStyleManager_Delete(self->fStyleManager);
}

void
TPLGlobal_Class_Register(TPLGlobal *self, TPLClass *inout_cls)
{
	SLIM_ASSERT(self->fClassNum < PLATE_CLASS_NUM_MAX);

	inout_cls->fSelf = self->fClassNum;
	self->fClass[self->fClassNum] = inout_cls;
	self->fClassNum += 1;
}

void
PLGlobal_DefaultSkinPixelMapFinalize(TWWWPixelMap *in_pixmap)
{
	if (in_pixmap){
		TWWWPixelMap_Finalize(in_pixmap);
		slim_memory_free(in_pixmap);
	}
}

TPLSkin
TPLGlobal_Class_SetSkinPixelMap(TPLGlobal *self, TPLClass *in_cls, slim_int in_state_flag, slim_int in_id,
								slim_int in_size_from, slim_int in_size_to, TWWWPixelMap *in_pixmap)
{
	TPLSkin skin;
	slim_bool result;

	skin = PLSkin_New();
	if (skin){
		result = TPLSkinManager_RegisterSkin(self->fSkinManager, in_cls->fControlType, in_state_flag, in_id, in_size_from, in_size_to, skin);
		if (result){
			TPLSkin_SetPixelMap(skin, in_pixmap);
		}else{
			TPLSkin_Delete(skin);
			skin = slim_nil;
		}
	}
	return skin;
}

slim_bool
TPLGlobal_Class_SetSkinSeparate(TPLGlobal *self, TPLClass *in_cls, TPLSkin in_skin,
								slim_int in_x1, slim_int in_x2, slim_int in_y1, slim_int in_y2,
								slim_bool in_center_fill, TColor in_center_color)
{
	return TPLSkin_SetSeparate(in_skin, in_x1, in_x2, in_y1, in_y2);
}

TPLSkin
TPLGlobal_Class_GetSkin(TPLGlobal *self, TPLClass *in_cls, slim_int in_state_flag, slim_int in_id, slim_int in_size)
{
	return TPLSkinManager_GetSkin(self->fSkinManager, in_cls->fControlType, in_state_flag, in_id, in_size);
}

slim_bool
TPLGlobal_Class_UnregisterSkin(TPLGlobal *self, TPLSkin in_skin)
{
	return TPLSkinManager_UnregisterSkin(self->fSkinManager, in_skin);
}

slim_bool
TPLGlobal_Class_DeleteSkin(TPLGlobal *self, TPLSkin in_skin)
{
	slim_bool ret;

	ret = TPLSkinManager_UnregisterSkin(self->fSkinManager, in_skin);
	if (ret){
		TPLSkin_Delete(in_skin);
	}
	return ret;
}

void
TPLGlobal_ClearSkin(TPLGlobal *self)
{
	TPLSkinManager_Reset(self->fSkinManager);
}

TWWWPixelMapClassPool *
TPLGlobal_Class_GetPixelMapClassPool(TPLGlobal *self, TPLClass *in_cls)
{
	return &self->fBrowser->fPageDepotClass.fWWWPixelMapClassPool;
}

slim_int
TPLGlobal_Class_GetNativePixelMapType(TPLGlobal *self, slim_int in_src_pixmap_type)
{
	return self->fBrowser->fPageDepotClass.fWWWImageClass.fPixelMapTypeTo[in_src_pixmap_type].fNativePixelMapType;
}

void
TPLGlobal_Class_SetDrawType(TPLGlobal *self, TPLClass *in_cls, slim_int in_drawtype)
{
	TPLClass_SetDrawType(in_cls, in_drawtype);
}


/* -- style  */

slim_bool
TPLGlobal_Class_SetPWSStyle(TPLGlobal *self, slim_byte *in_style_ptr, slim_int in_style_binary_size)
{
	slim_bool result;

	SLIM_ASSERT(in_style_ptr);
	SLIM_ASSERT(in_style_binary_size > 0);

	TPLStyleManager_SetResource(self->fStyleManager, in_style_ptr, in_style_binary_size);
	result = TPLStyleManager_Apply(self->fStyleManager, slim_true);

	if (result) {
		return slim_true;
	} else {
		TPLStyleManager_SetResource(self->fStyleManager, slim_nil, 0);
		return slim_false;
	}
}

slim_byte *
TPLGlobal_Class_UnsetPWSStyle(TPLGlobal *self)
{
	SLIM_ASSERT(self->fStyleManager);
	return TPLStyleManager_UnsetResource(self->fStyleManager);
}

void
TPLGlobal_Class_SetDefaultStyleApplied(TPLGlobal *self, slim_bool in_applied)
{
	self->fIsDefaultStyleApplied = in_applied;
}

slim_bool
TPLGlobal_Class_IsDefaultStyleApplied(TPLGlobal *self)
{
	return self->fIsDefaultStyleApplied;
}

TWWWPixelMapClassPool *
TPLGlobal_GetPixelMapClassPool(TPLGlobal *self)
{
	return &self->fBrowser->fPageDepotClass.fWWWPixelMapClassPool;
}

/* -- class */

TPLClass *
PLClass_New(void)
{
	TPLClass *cls;
	cls = slim_memory_alloc(sizeof(TPLClass));
	if (cls){
		slim_memset(cls, 0, sizeof(TPLClass));
	}
	return cls;
}

void
TPLClass_Delete(TPLClass *self)
{
	if (self){
		slim_memory_free(self);
	}
}

slim_int
TPLClass_Initialize(TPLClass *self, TPLClassId in_super, slim_int in_contextsize)
{
	self->fDefaultStyle = slim_memory_zeroalloc(sizeof(TPLStyle));
	if (!self->fDefaultStyle){
		return SLIM_E_NOMEM;
	}
	self->fSuper = in_super;
	self->fContextSize = in_contextsize;
	self->fControlType = PWS_CONTROLTYPE_NONE;
	self->fDrawType = PWS_CONTROL_DRAWTYPE_BUILTIN;
	TPLClassInterface_SetDefault(&self->fInterface);
	return SLIM_E_OK;
}

void
TPLClass_Finalize(TPLClass *self)
{
	if (self){
		if (self->fDefaultStyle){
			slim_memory_free(self->fDefaultStyle);
			self->fDefaultStyle = slim_nil;
		}
	}
}

void
TPLClass_SetType(TPLClass *self, slim_int in_type)
{
	self->fType = in_type;
}

void
TPLClass_SetControlType(TPLClass *self, slim_int in_skintype)
{
	self->fControlType = in_skintype;
}

void
TPLClass_SetDrawType(TPLClass *self, slim_int in_drawtype)
{
	self->fDrawType = in_drawtype;
}

slim_int
TPLClass_GetDrawType(TPLClass *self)
{
	return self->fDrawType;
}


TPLStyle *
TPLClass_GetStyle(TPLClass *self)
{
	return self->fDefaultStyle;
}

slim_bool
TPLClass_IsPane(TPLClass *self)
{
	return (self->fType == PLATE_CLASSTYPE_PANE);
}

slim_bool
TPLClass_IsCompo(TPLClass *self)
{
	return (self->fType == PLATE_CLASSTYPE_COMPO);
}

void
TPLClass_SetInterface(TPLClass *self, TPLClassInterface *in_interface)
{
	slim_int i;

	if (in_interface->fInitializeProc){
		self->fInterface.fInitializeProc = in_interface->fInitializeProc;
	}
	if (in_interface->fFinalizeProc){
		self->fInterface.fFinalizeProc = in_interface->fFinalizeProc;
	}
	if (in_interface->fDrawProc){
		self->fInterface.fDrawProc = in_interface->fDrawProc;
	}
	if (in_interface->fShowProc){
		self->fInterface.fShowProc = in_interface->fShowProc;
	}
	if (in_interface->fFocusProc){
		self->fInterface.fFocusProc = in_interface->fFocusProc;
	}
	if (in_interface->fBlurProc){
		self->fInterface.fBlurProc = in_interface->fBlurProc;
	}
	if (in_interface->fEnterControlProc){
		self->fInterface.fEnterControlProc = in_interface->fEnterControlProc;
	}
	if (in_interface->fLeaveControlProc){
		self->fInterface.fLeaveControlProc = in_interface->fLeaveControlProc;
	}
	if (in_interface->fMoveToProc){
		self->fInterface.fMoveToProc = in_interface->fMoveToProc;
	}
	if (in_interface->fResizeProc){
		self->fInterface.fResizeProc = in_interface->fResizeProc;
	}
	if (in_interface->fSetDisabledProc){
		self->fInterface.fSetDisabledProc = in_interface->fSetDisabledProc;
	}
	if (in_interface->fQueryUIGuidanceProc){
		self->fInterface.fQueryUIGuidanceProc = in_interface->fQueryUIGuidanceProc;
	}
	if (in_interface->fQueryCursorProc){
		self->fInterface.fQueryCursorProc = in_interface->fQueryCursorProc;
	}
	if (in_interface->fSetControlInfoProc){
		self->fInterface.fSetControlInfoProc = in_interface->fSetControlInfoProc;
	}
	if (in_interface->fGetControlInfoProc){
		self->fInterface.fGetControlInfoProc = in_interface->fGetControlInfoProc;
	}
	if (in_interface->fSetControlValueProc){
		self->fInterface.fSetControlValueProc = in_interface->fSetControlValueProc;
	}
	if (in_interface->fGetControlValueProc){
		self->fInterface.fGetControlValueProc = in_interface->fGetControlValueProc;
	}
	for (i = 0; i < PLATE_EVENTS; i++){
		if (in_interface->fHandleEventProc[i]){
			self->fInterface.fHandleEventProc[i] = in_interface->fHandleEventProc[i];
		}
	}
}

void
TPLClassInterface_Clear(TPLClassInterface *self)
{
	slim_memset(self, 0, sizeof(TPLClassInterface));
}

static slim_bool
TPLDefault_Initialize(TPLPlate self)
{
	return slim_true;
}

static void
TPLDefault_Finalize(TPLPlate self)
{
}

static slim_bool
TPLDefault_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	return slim_false;
}

static void
TPLDefault_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
}

static slim_bool
TPLDefault_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	return slim_false;
}

slim_bool
TPLDefault_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	return slim_false;
}

static void
TPLDefault_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
}

static void
TPLDefault_Show(TPLPlate self, slim_bool in_show)
{
	TPLPlate_SetShow(self, in_show);
}

static slim_bool
TPLDefault_Focus(TPLPlate self)
{
	return slim_false;
}

static slim_bool
TPLDefault_Blur(TPLPlate self)
{
	return slim_false;
}

static void
TPLDefault_EnterControl(TPLPlate self)
{
}

static void
TPLDefault_LeaveControl(TPLPlate self)
{
}

static void
TPLDefault_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	iTPLPlate *iplate;
	slim_int dx, dy;

	iplate = TPLPlate_Locate(self);
	dx = in_x - iplate->fBoundRect.fX;
	dy = in_y - iplate->fBoundRect.fY;
	iplate->fBoundRect.fX += dx;
	iplate->fBoundRect.fY += dy;
	iplate->fContentRect.fX += dx;
	iplate->fContentRect.fY += dy;
	TPLPlate_Unlocate(self);
}

static void
TPLDefault_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = in_height;
	TPLPlate_Unlocate(self);

	TPLPlate_CalcContentRectFromBoundRect(self);
}

static void
TPLDefault_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_disabled);
	TPLPlate_Unlocate(self);
}

static slim_int
TPLDefault_QueryUIGuidance(TPLPlate self)
{
	return PWS_UIGUIDANCE_FLAG_NONE;
}

static slim_int
TPLDefault_QueryCursor(TPLPlate self, slim_int in_x, slim_int in_y)
{
	return SLIM_CURSOR_SHAPE_DEFAULT;
}

static slim_bool
TPLDefault_OnAny(TPLPlate self, TPLEvent *in_event)
{
	return slim_false;
}

static void
TPLClassInterface_SetDefault(TPLClassInterface *self)
{
	slim_int i;

	TPLClassInterface_Clear(self);
	self->fInitializeProc = TPLDefault_Initialize;
	self->fFinalizeProc = TPLDefault_Finalize;
	self->fDrawProc = TPLDefault_Draw;
	self->fShowProc = TPLDefault_Show;
	self->fFocusProc = TPLDefault_Focus;
	self->fBlurProc = TPLDefault_Blur;
	self->fEnterControlProc = TPLDefault_EnterControl;
	self->fLeaveControlProc = TPLDefault_LeaveControl;
	self->fMoveToProc = TPLDefault_MoveTo;
	self->fResizeProc = TPLDefault_Resize;
	self->fSetDisabledProc = TPLDefault_SetDisabled;
	self->fQueryUIGuidanceProc = TPLDefault_QueryUIGuidance;
	self->fQueryCursorProc = TPLDefault_QueryCursor;
	self->fSetControlInfoProc = TPLDefault_SetControlInfo;
	self->fGetControlInfoProc = TPLDefault_GetControlInfo;
	self->fSetControlValueProc = TPLDefault_SetControlValue;
	self->fGetControlValueProc = TPLDefault_GetControlValue;
	for (i = 0; i < PLATE_EVENTS; i++){
		self->fHandleEventProc[i] = TPLDefault_OnAny;
	}
}

void
TPLClassInterface_SetDefaultControlKeyEventProc(TPLClassInterface *self)
{
	self->fHandleEventProc[PLATE_EVENT_KeyPress] = TPLPlate_DefaultControl_OnKeyPress;
	self->fHandleEventProc[PLATE_EVENT_KeyRelease] = TPLPlate_DefaultControl_OnKeyRelease;
}

void
TPLClassInterface_SetDefaultControlMouseEventProc(TPLClassInterface *self)
{
	self->fHandleEventProc[PLATE_EVENT_MouseMove] = TPLPlate_DefaultControl_OnMouseMove;
	self->fHandleEventProc[PLATE_EVENT_MouseDrag] = TPLPlate_DefaultControl_OnMouseDrag;
	self->fHandleEventProc[PLATE_EVENT_MouseDown] = TPLPlate_DefaultControl_OnMouseDown;
	self->fHandleEventProc[PLATE_EVENT_MouseUp] = TPLPlate_DefaultControl_OnMouseUp;
	self->fHandleEventProc[PLATE_EVENT_MouseWheel] = TPLPlate_DefaultControl_OnMouseWheel;
	self->fHandleEventProc[PLATE_EVENT_DblClick] = TPLPlate_DefaultControl_OnDblClick;
	self->fHandleEventProc[PLATE_EVENT_ContextMenu] = TPLPlate_DefaultControl_OnContextMenu;
	self->fHandleEventProc[PLATE_EVENT_Click] = TPLPlate_DefaultControl_OnClick;
}

#endif
