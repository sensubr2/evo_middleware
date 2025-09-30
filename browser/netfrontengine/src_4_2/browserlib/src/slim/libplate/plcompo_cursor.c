/*
	plcompo_cursor.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

struct TPLCursorContext_ {
	slim_int fType;
};
typedef struct TPLCursorContext_ TPLCursorContext;

static void TPLClassCursor_SetInterface(TPLClass *in_cls);

slim_bool
TPLGlobal_ClassCursor_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLCursorContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_CURSOR);

	TPLGlobal_Class_Register(self, cls);
	TPLClassCursor_SetInterface(cls);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassCursor_Finalize(TPLGlobal *self)
{
}

static slim_bool
TPLCursor_Initialize(TPLPlate self)
{
	TRect rect;
	TPLCursorContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));

	TRect_SetXYWH(&rect, 0, 0, 20, 20);
	TPLPlate_SetBoundRect(self, &rect);

	ctx = (TPLCursorContext *)TPLPlate_LocateContext(self);
	ctx->fType = SLIM_CURSOR_SHAPE_DEFAULT;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static void
TPLCursor_Finalize(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));
}

void
TPLCursor_SetType(TPLPlate self, slim_int in_type)
{
	TPLCursorContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));

	ctx = (TPLCursorContext *)TPLPlate_LocateContext(self);
	ctx->fType = in_type;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLCursor_GetType(TPLPlate self)
{
	TPLCursorContext *ctx;
	slim_int type;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));

	ctx = (TPLCursorContext *)TPLPlate_LocateContext(self);
	type = ctx->fType;
	TPLPlate_UnlocateContext(self);
	return type;
}

slim_bool
TPLCursor_HotSpotInfo_GetPosition(TPLPlate self, slim_int *out_x, slim_int *out_y)
{
	TPLClass *cls;
	TPLGlobal *global;
	TPLSkin skin;
	TPLCursorContext *ctx;
	slim_int cursor_type;
	TPLCursor_HotSpotInfo hotspot_info;
	iTPLCursor_HotSpotInfo *ihotspot_info;

	SLIM_ASSERT(out_x);
	SLIM_ASSERT(out_y);

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	ctx = (TPLCursorContext *)TPLPlate_LocateContext(self);
	cursor_type = ctx->fType;
	TPLPlate_UnlocateContext(self);

	skin = TPLGlobal_Class_GetSkin(global, cls, PWS_STATEFLAG_NORMAL, cursor_type, 0);
	if (skin){
		hotspot_info = (TPLCursor_HotSpotInfo)TPLSkin_GetAuxData(skin);
		if (hotspot_info){
			ihotspot_info = TPLCursor_HotSpotInfo_Locate(hotspot_info);
			*out_x = ihotspot_info->fX;
			*out_y = ihotspot_info->fY;
			TPLCursor_HotSpotInfo_Unlocate(hotspot_info);
			return slim_true;
		}
	}
	*out_x = PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION;
	*out_y = PLATE_CURSOR_HOTSPOT_ILLEGAL_POSITION;
	return slim_false;
}

static void
TPLCursor_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLClass *cls;
	TPLCursorContext *ctx;
	TPLGlobal *global;
	TPLSkin skin;
	TRect bound;
	iTPLPlate *iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));

	iplate = TPLPlate_Lock(self);
	ctx = (TPLCursorContext *)TPLPlate_LockContext(self);
	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TRect_SetRect(&bound, &iplate->fBoundRect);

	if (ctx->fType != SLIM_CURSOR_SHAPE_NONE){
		skin = TPLGlobal_Class_GetSkin(global, cls, PWS_STATEFLAG_NORMAL, ctx->fType, bound.fHeight);
		if (skin){
			TPLPlate_DrawSkin(in_pane, in_dc, skin, &bound);
		}
	}
	TPLPlate_UnlockContext(self);
	TPLPlate_Unlock(self);
}

static void
TPLCursor_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_CURSOR));

	TPLCursor_DrawSkin(self, in_dc, in_pane);
}

static void
TPLClassCursor_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	interface.fInitializeProc = TPLCursor_Initialize;
	interface.fFinalizeProc = TPLCursor_Finalize;
	interface.fDrawProc = TPLCursor_Draw;
	interface.fSetControlInfoProc = slim_nil;
	interface.fSetControlValueProc = slim_nil;
	interface.fGetControlValueProc = slim_nil;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
