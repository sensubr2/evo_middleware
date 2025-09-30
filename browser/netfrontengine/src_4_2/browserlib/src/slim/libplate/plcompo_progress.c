/*
	plcompo_progress.c
	Copyright(c) 2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLPROG_DEFAULT_PADDING 2
#define PLPROG_DEFAULT_BORDER 2

#define PLPROG_DEFAULT_COLOR_FG SLIM_COLOR_RGB(65, 105, 225); /* royalblue */
#define PLPROG_DEFAULT_COLOR_BG SLIM_COLOR_RGB(220, 220, 220); /* gainsboro */

struct TPLProgContext_ {
	slim_double fValue;
	slim_double fMax;
	TColor fProgColor;
	TColor fDefaultBackgroundColor;
	TColor fBackgroundColor;
};
typedef struct TPLProgContext_ TPLProgContext;

static void TPLClassProg_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassProg_SetDefaultStyle(TPLGlobal *self);

slim_bool
TPLGlobal_ClassProg_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLProgContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}

	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_PROG);

	TPLGlobal_Class_Register(self, cls);
	TPLClassProg_SetInterface(cls);
	/* style */
	TPLGlobal_ClassProg_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

	void
TPLGlobal_ClassProg_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassProg_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLProgStyle *prog_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_PROG);
	style = cls->fDefaultStyle;
	prog_style = &style->u.fProg;

	prog_style->fProgColor = PLPROG_DEFAULT_COLOR_FG;
	prog_style->fBackgroundColor = PLPROG_DEFAULT_COLOR_BG;
}

static slim_bool
TPLProg_Initialize(TPLPlate self)
{
	TPLStyle *style;
	TPLProgContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));
	style = TPLPlate_GetClassStyle(self);

	ctx = (TPLProgContext *)TPLPlate_LocateContext(self);
	ctx->fValue = 0;
	ctx->fMax = 0;
	ctx->fProgColor = style->u.fProg.fProgColor;
	ctx->fDefaultBackgroundColor = style->u.fProg.fBackgroundColor;
	ctx->fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static void
TPLProg_Finalize(TPLPlate self)
{
	/* nothing to do */
}


static void
TPLProg_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLProgContext *ctx;
	TColor fg_color, bg_color;
	TRect surface, r;
	slim_double position_value;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));

	ctx = (TPLProgContext *)TPLPlate_LocateContext(self);
	if (ctx->fBackgroundColor != SLIM_COLOR_TRANSPARENT) {
		bg_color = ctx->fBackgroundColor;
	} else {
		bg_color = ctx->fDefaultBackgroundColor;
	}
	fg_color = ctx->fProgColor;
	position_value = ctx->fValue / ctx->fMax;
	if (position_value < 0) {
		position_value = 0;
	} else if (position_value > 1.0) {
		position_value = 1.0;
	}
	TPLPlate_UnlocateContext(self);

	/* draw background */
	TPLPlate_GetSurfaceRect(self, &surface);
	TPLPlate_FillRect(in_pane, in_dc, &surface, bg_color);

	/* draw progress */
	TRect_SetXYWH(&r, surface.fX, surface.fY, (slim_int)(surface.fWidth * position_value), surface.fHeight);
	if (position_value > 0) {
		TPLPlate_FillRect(in_pane, in_dc, &r, fg_color);
	}
}

#if 0 
/* todo:these functions need skin */
static TPLSkin
TPLProg_GetSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	TRect surface;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLPlate_GetSurfaceRect(self, &surface);

	return TPLGlobal_Class_GetSkin(global, cls, PWS_STATEFLAG_NORMAL, PWS_SKIN_PROG_ID_BG, surface.fHeight);
}

static void
TPLProg_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLSkin skin;
	TRect surface;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));

	/* draw face */
	TPLPlate_GetSurfaceRect(self, &surface);
	skin = TPLProg_GetSkin(self);
	if (skin) {
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &surface);
	}
}

static void
TPLProg_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	/* dummy */
}
#endif

static void
TPLProg_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLProg_DrawBuiltin(self, in_dc, in_pane);

#if 0 
	/* todo:these functions need skin */
	slim_int type;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));
	drawtype = TPLPlate_CalcDrawType(self);
	TPLPlate_CalcDrawColors(self, drawtype, PWS_STATEFLAG_NORMAL, TPLProg_GetSkin(self), TPLProg_CalcDrawColorsDefaultProc);

	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLProg_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLProg_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
#endif
}

static slim_bool
TPLProg_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));
	/* doing special for progress compo in this case is nothing. 
	 * This case is processed at TPLPlate_GetControlValue(). */
	return slim_true;
}

static slim_bool
TPLProg_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	slim_bool done, needdraw;
	TPLProgContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_PROG));

	done = slim_false;
	needdraw = slim_false;

	ctx = (TPLProgContext *)TPLPlate_LockContext(self);
	switch (in_value->fValueType) {
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		done = slim_true;
		needdraw = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_DVALUE:
		ctx->fValue = in_value->u.fDouble.fValue;
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_DMAX:
		ctx->fMax = in_value->u.fDouble.fMax;
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_DMAXVALUE:
		ctx->fValue = in_value->u.fDouble.fValue;
		ctx->fMax = in_value->u.fDouble.fMax;
		done = slim_true;
		needdraw = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		ctx->fBackgroundColor = in_value->u.fColor.fBackgroundColor;
		done = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPLPlate_UnlockContext(self);

	if (needdraw) {
		TPLPlate_Inval(self);
	}
	return done;
}

static void
TPLClassProg_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLProg_Initialize;
	interface.fFinalizeProc = TPLProg_Finalize;
	interface.fDrawProc = TPLProg_Draw;
	interface.fSetControlValueProc = TPLProg_SetControlValue;
	interface.fGetControlValueProc = TPLProg_GetControlValue;
	
	TPLClass_SetInterface(in_cls, &interface);
}

#endif /* SLIM_CONFIG_USE_PLATE */

