/*
	plcompo_border.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE


/*#define PLBORDER_DEBUG*/

#ifdef PLBORDER_DEBUG
#define PLBORDER_DP SLIM_DP
#else
#define PLBORDER_DP(arg) ((void)0)
#endif


#define PLBORDER_FLAG_NONE			0x0000
#define PLBORDER_FLAG_VERTICAL		0x0001
#define PLBORDER_FLAG_DRAW_BORDER	0x0002
#define PLBORDER_FLAG_NO_RESIZE		0x0004

struct TPLBorderContext_ {
	TColor fColor;
	slim_int fFlag;
	slim_int fLastMousePointX;
	slim_int fLastMousePointY;
	slim_int fFrameIndex;
};
typedef struct TPLBorderContext_ TPLBorderContext;

static void TPLGlobal_ClassBorder_SetDefaultStyle(TPLGlobal *self);
static void TPLClassBorder_SetInterface(TPLClass *in_cls);

slim_bool
TPLGlobal_ClassBorder_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLBorderContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}

	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	TPLGlobal_Class_Register(self, cls);
	TPLGlobal_ClassBorder_SetDefaultStyle(self);
	TPLClassBorder_SetInterface(cls);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassBorder_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassBorder_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLBorderStyle *border_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_BORDER);
	style = TPLClass_GetStyle(cls);
	border_style = &style->u.fBorder;
	
	border_style->fHighLightColor = SLIM_COLOR_RGB(0xC0, 0xC0, 0xC0);
	border_style->fShadowColor = SLIM_COLOR_RGB(0x80, 0x80, 0x80);
	border_style->fDarkShadowColor = SLIM_COLOR_RGB(0x00, 0x00, 0x00);
}

static slim_bool
TPLBorder_Initialize(TPLPlate self)
{
	TPLBorderContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);
	ctx->fColor = SLIM_COLOR_RGB(0xff, 0xff, 0xff);
	ctx->fFlag = PLBORDER_FLAG_DRAW_BORDER;
	ctx->fLastMousePointX = 0;
	ctx->fLastMousePointY = 0;
	ctx->fFrameIndex = -1;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static void
TPLBorder_Finalize(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));
}

static slim_bool
TPLBorder_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	iTPLPlate *iplate;
	TPLBorderContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	iplate = TPLPlate_Locate(self);
	TRect_SetXYWH(&iplate->fBoundRect, 0, 0, 0, 0);
	TPLPlate_Unlocate(self);

	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLBORDER_FLAG_VERTICAL, in_info->fVertical);
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static slim_bool
TPLBorder_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	slim_bool done;
	TPLBorderContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	done = slim_false;
	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);

	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_STYLE_COLOR:
		ctx->fColor = in_value->u.fColor.fColor;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_FRAMEBORDER:
		SLIM_FLAG_OP(ctx, PLBORDER_FLAG_DRAW_BORDER, in_value->u.fFrameBorder);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_NORESIZE:
		SLIM_FLAG_OP(ctx, PLBORDER_FLAG_NO_RESIZE, in_value->u.fNoResize);
		TPLPlate_SetDisabled(self, in_value->u.fNoResize);
		done = slim_true;
		break;
	}

	TPLPlate_UnlocateContext(self);

	return done;
}

static void
TPLBorder_Show(TPLPlate self, slim_bool in_show)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	TPLPlate_SetShow(self, in_show);
	if (!in_show) {
		if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self) {
			TPL_ReleaseCapture(TPLPlate_GetPL(self));
		}
	}
}

void
TPLBorder_SetFrameIndex(TPLPlate self, slim_int in_index)
{
	TPLBorderContext *ctx;

	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);
	ctx->fFrameIndex = in_index;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLBorder_GetFrameIndex(TPLPlate self)
{
	TPLBorderContext *ctx;
	slim_int index;
	
	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);
	index = ctx->fFrameIndex;
	TPLPlate_UnlocateContext(self);
	return index;
}

static void
TPLBorder_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TColor color;
	TPLBorderContext *ctx;
	TPLBorderStyle *border_style;
	TPLStyle *style;
	TRect rect, bound;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	ctx = (TPLBorderContext *)TPLPlate_LockContext(self);

	TPLPlate_GetBoundRect(self, &bound);
	TPLPlate_FillRect(in_pane, in_dc, &bound, ctx->fColor);

	style = TPLPlate_GetClassStyle(self);
	border_style = &style->u.fBorder;

	TRect_SetRect(&rect, &bound);
	if (SLIM_FLAG_CK(ctx, PLBORDER_FLAG_DRAW_BORDER)) {
		if (SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL)) {
			rect.fWidth = 1;
			if (bound.fWidth > 2){
				rect.fX = bound.fX;
				color = border_style->fHighLightColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
			if (bound.fWidth > 3){
				rect.fX = bound.fX + bound.fWidth - 2;
				color = border_style->fShadowColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
			if (bound.fWidth > 1){
				rect.fX = bound.fX + bound.fWidth - 1;
				color = border_style->fDarkShadowColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
		}else{
			rect.fHeight = 1;
			if (bound.fHeight > 2){
				rect.fY = bound.fY;
				color = border_style->fHighLightColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
			if (bound.fHeight > 3){
				rect.fY = bound.fY + bound.fHeight - 2;
				color = border_style->fShadowColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
			if (bound.fHeight > 1){
				rect.fY = bound.fY + bound.fHeight - 1;
				color = border_style->fDarkShadowColor;
				TPLPlate_FillRect(in_pane, in_dc, &rect, color);
			}
		}
	}else{
		/* fill with white */
		TPLPlate_FillRect(in_pane, in_dc, &rect, SLIM_COLOR_WHITE);
	}

	TPLPlate_UnlockContext(self);
}

static void
TPLBorder_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_BORDER));

	TPLBorder_DrawBuiltin(self, in_dc, in_pane);
}

static TFrameSetSchemaHandle
TPLBorder_GetFrameSetSchemaHandle(TPLPlate self)
{
	TPLPlate parent_pane;

	parent_pane = TPLPlate_GetParent(self);
	SLIM_ASSERT(parent_pane);
	return TPLPane_GetFrameSetSchemaHandle(parent_pane);
}

static void
TPLBorder_SetFrameSetSchemaUsePixelSize(TPLPlate self, slim_bool in_use_pixel_size)
{	
	TFrameSetSchemaHandle frameset_schema_handle;
	TFrameSetSchema *frameset_schema;
	
	frameset_schema_handle = TPLBorder_GetFrameSetSchemaHandle(self);
	SLIM_ASSERT(frameset_schema_handle);
	frameset_schema = TFrameSetSchemaHandle_Locate(frameset_schema_handle);
	frameset_schema->fUsePixelSize = in_use_pixel_size;
	TFrameSetSchemaHandle_Unlocate(frameset_schema_handle);
}

static void
TPLBorder_GetParentPaneSizesByAxis(TPLPlate self, slim_int *out_size, slim_int *out_virtual_size)
{
	TPLPlate parent_pane;
	TPLBorderContext *ctx;
	TRect parent_pane_bound_rect;
	slim_int parent_pane_virtual_width;
	slim_int parent_pane_virtual_height;
	
	parent_pane = TPLPlate_GetParent(self);
	SLIM_ASSERT(TPLPlate_IsClassId(parent_pane, PLATE_CLASSID_PANE));
	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);	
	TPLPlate_GetBoundRect(parent_pane, &parent_pane_bound_rect);
	TPLPane_GetVirtualSize(parent_pane, &parent_pane_virtual_width, &parent_pane_virtual_height);
	if (SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL)) {
		*out_size = parent_pane_bound_rect.fWidth;
		*out_virtual_size = parent_pane_virtual_width;
	} else {
		*out_size = parent_pane_bound_rect.fHeight;
		*out_virtual_size = parent_pane_virtual_height;
	}
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLBorder_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	TPLBorderContext *ctx;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPLPlate_GetParent(self);
#else
	TPLPlate parent_pane;

	parent_pane = TPLPlate_GetParent(self);
	SLIM_ASSERT(TPLPlate_IsClassId(parent_pane, PLATE_CLASSID_PANE));
	SLIM_ASSERT(TPLPane_GetType(parent_pane) == PLATE_PANETYPE_ROOT ||
				TPLPane_GetType(parent_pane) == PLATE_PANETYPE_FRAMESET ||
				TPLPane_GetType(parent_pane) == PLATE_PANETYPE_IFRAME);
#endif

	ctx = (TPLBorderContext *)TPLPlate_LocateContext(self);
	if (!SLIM_FLAG_CK(ctx, PLBORDER_FLAG_NO_RESIZE)) {
		if (TPL_GetCapturing(TPLPlate_GetPL(self)) != self) {
			PLBORDER_DP(("TPLBorder_OnMouseDown:SetCapture"));
			TPLBorder_SetFrameSetSchemaUsePixelSize(self, slim_true);
			ctx->fLastMousePointX = in_event->u.Mouse.fX;
			ctx->fLastMousePointY = in_event->u.Mouse.fY;
			TPL_SetCapture(TPLPlate_GetPL(self), self);
		}
	}
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static slim_bool
TPLBorder_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	TFrameSetSchema *frameset_schema;
	TFrameSetSchemaHandle frameset_schema_handle;
	TPLBorderContext *ctx;
	slim_bool is_vertical;
	slim_int parent_pane_size;
	slim_int parent_pane_virtual_size;

	if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self){
		PLBORDER_DP(("TPLBorder_OnMouseUp:ReleaeCapture"));
		TPL_ReleaseCapture(TPLPlate_GetPL(self));

		TPLBorder_SetFrameSetSchemaUsePixelSize(self, slim_false);		
		ctx = TPLPlate_LockContext(self);
		frameset_schema_handle = TPLBorder_GetFrameSetSchemaHandle(self);
		SLIM_ASSERT(frameset_schema_handle);
		frameset_schema = TFrameSetSchemaHandle_Lock(frameset_schema_handle);
		TPLBorder_GetParentPaneSizesByAxis(self, &parent_pane_size, &parent_pane_virtual_size);
		is_vertical = SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL) ? slim_true : slim_false;
		TFrameSetSchema_ToAbstractSizeOnVirtualGeometry(frameset_schema, parent_pane_size,
														parent_pane_virtual_size, is_vertical);
		TFrameSetSchemaHandle_Unlock(frameset_schema_handle);
		TPLPlate_UnlockContext(self);
	}
	return slim_true;
}

static slim_bool
TPLBorder_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{	
	TFrameSetSchema *frameset_schema;
	TFrameSetSchemaHandle frameset_schema_handle;
	TPLBorderContext *ctx;
	TPLPlate parent_pane;
	TRect parent_pane_bound_rect;
	slim_bool is_vertical;
	slim_int delta;
	slim_int index;
	slim_int parent_pane_size;
	slim_int parent_pane_virtual_size;
	
	/*PLBORDER_DP(("TPLBorder_OnMouseMove: in_event->u.Mouse = (%d, %d)", in_event->u.Mouse.fX, in_event->u.Mouse.fY));*/
	
	if (TPL_GetCapturing(TPLPlate_GetPL(self)) == self){
		parent_pane = TPLPlate_GetParent(self);
		ctx = (TPLBorderContext *)TPLPlate_LockContext(self);
		frameset_schema_handle = TPLBorder_GetFrameSetSchemaHandle(self);
		frameset_schema = TFrameSetSchemaHandle_Lock(frameset_schema_handle);
		index = TPLBorder_GetFrameIndex(self);
		if (SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL)) {
			delta = in_event->u.Mouse.fX - ctx->fLastMousePointX;
		} else {
			delta = in_event->u.Mouse.fY - ctx->fLastMousePointY;
		}
		TPLBorder_GetParentPaneSizesByAxis(self, &parent_pane_size, &parent_pane_virtual_size);
		is_vertical = SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL) ? slim_true : slim_false;
		if (TFrameSetSchema_RepartitionOnVirtualGeometry(frameset_schema, index, delta, parent_pane_size,
														 parent_pane_virtual_size, is_vertical)){
			TPLPlate_GetBoundRect(parent_pane, &parent_pane_bound_rect);
			TPLPane_Revalidate(parent_pane,
							   parent_pane_bound_rect.fWidth,
							   parent_pane_bound_rect.fHeight);
			/* adjust -delta for moved border position */
			if (SLIM_FLAG_CK(ctx, PLBORDER_FLAG_VERTICAL)) {
				ctx->fLastMousePointX = in_event->u.Mouse.fX - delta;
			} else {
				ctx->fLastMousePointY = in_event->u.Mouse.fY - delta;
			}
		}
		TFrameSetSchemaHandle_Unlock(frameset_schema_handle);
		TPLPlate_UnlockContext(self);
	}
	return slim_true;

}

static void
TPLClassBorder_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	interface.fInitializeProc = TPLBorder_Initialize;
	interface.fFinalizeProc = TPLBorder_Finalize;
	interface.fShowProc = TPLBorder_Show;
	interface.fDrawProc = TPLBorder_Draw;
	interface.fSetControlInfoProc = TPLBorder_SetControlInfo;
	interface.fSetControlValueProc = TPLBorder_SetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLBorder_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLBorder_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseMove] = TPLBorder_OnMouseMove;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
