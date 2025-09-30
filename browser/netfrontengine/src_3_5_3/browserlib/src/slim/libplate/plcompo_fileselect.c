/*
	plcompo_fileselect.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define PLFILESELECT_FLAG_NONE		0x0000
#define PLFILESELECT_FLAG_EDITING	0x0001
#define PLFILESELECT_FLAG_READONLY	0x0002

struct TPLFileSelectContext_ {
	slim_int fFlag;
	TPLPlate fText;
	TPLPlate fButton;
	TString fFilePath;
	TString fDisplayName;
	TString fMIMEType;
	TString fAccept;
	TAWSWindow fWindow;
	TAWSFont fFont;
	slim_int fInputType;
	slim_int fSize;
};
typedef struct TPLFileSelectContext_ TPLFileSelectContext;


static void TPLClassFileSelect_SetInterface(TPLClass *in_cls);
static void TPLFileSelect_SetDisabled(TPLPlate self, slim_bool in_disabled);

slim_bool
TPLGlobal_ClassFileSelect_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}

	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLFileSelectContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	TPLClass_SetDrawType(cls, PWS_CONTROL_DRAWTYPE_SKIN);
	TPLGlobal_Class_Register(self, cls);

	TPLClassFileSelect_SetInterface(cls);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassFileSelect_Finalize(TPLGlobal *self)
{
}

static slim_bool
TPLFileSelect_Initialize(TPLPlate self)
{
	TPLPlate text, button;
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	text = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_TEXT);
	if (!text){
		return slim_false;
	}

	button = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_BUTTON);
	if (!button){
		TPLPlate_Delete(text);
		return slim_false;
	}

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	ctx->fFlag = PLFILESELECT_FLAG_NONE;
	ctx->fText = text;
	ctx->fButton = button;
	ctx->fFilePath = slim_nil;
	ctx->fDisplayName = slim_nil;
	ctx->fMIMEType = slim_nil;
	ctx->fAccept = slim_nil;
	ctx->fWindow = slim_nil;
	ctx->fFont = slim_nil;
	ctx->fInputType = -1;
	ctx->fSize = 0;
	TPLPlate_UnlocateContext(self);

	return slim_true;
}

static void
TPLFileSelect_Finalize(TPLPlate self)
{
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (ctx->fText){
		TPLPlate_Delete(ctx->fText);
	}
	if (ctx->fButton){
		TPLPlate_Delete(ctx->fButton);
	}
	if (ctx->fFilePath){
		TString_Delete(ctx->fFilePath);
	}
	if (ctx->fMIMEType){
		TString_Delete(ctx->fMIMEType);
	}
	if (ctx->fDisplayName){
		TString_Delete(ctx->fDisplayName);
	}
	if (ctx->fAccept){
		TString_Delete(ctx->fAccept);
	}
	TPLPlate_UnlockContext(self);
}

slim_bool
TPLFileSelect_SetButtonLabel(TPLPlate self, TString in_text)
{
	TPLFileSelectContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	ret = TPLButton_SetText(ctx->fButton, in_text);
	TPLPlate_UnlockContext(self);
	return ret;
}

static TString
TPLFileSelect_QueryDisplayName(TPLPlate self, TString in_path)
{
	TPLGlobal *global;
	TString displayname;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	global = TPLPlate_GetGlobal(self);
	displayname = slim_nil;
	if (global->fFileSelectControlQueryNameProc){
		displayname = (global->fFileSelectControlQueryNameProc)(self, in_path, global->fFileSelectControlQueryNameArg);
	}
	return displayname;
}

slim_bool
TPLFileSelect_SetFilePath(TPLPlate self, TString in_text)
{
	TPLFileSelectContext *ctx;
	TString filepath;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	ret = slim_false;
	if (in_text) {
		filepath = String_NewTS(in_text);
	} else {
		filepath = String_NewSS(SLIM_T(""), 0);
	}
	if (filepath) {
		if (ctx->fFilePath) {
			TString_Delete(ctx->fFilePath);
		}
		ctx->fFilePath = filepath;
		ret = slim_true;
	}
	TPLPlate_UnlockContext(self);

	if (ret){
		TPLPlate_Inval(self);
	}
	return ret;
}

TString
TPLFileSelect_GetFilePath(TPLPlate self)
{
	TPLFileSelectContext *ctx;
	TString str;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	str = ctx->fFilePath;
	TPLPlate_UnlocateContext(self);

	return str;
}

slim_bool
TPLFileSelect_SetDisplayName(TPLPlate self, TString in_text)
{
	TPLFileSelectContext *ctx;
	TString displayname;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	ret = slim_false;
	if (in_text){
		displayname = String_NewTS(in_text);
	} else {
		displayname = String_NewSS(SLIM_T(""), 0);
	}
	if (displayname) {
		if (TPLText_SetText(ctx->fText, displayname)) {
			if (ctx->fDisplayName) {
				TString_Delete(ctx->fDisplayName);
			}
			ctx->fDisplayName = displayname;
			ret = slim_true;
		} else {
			TString_Delete(displayname);
		}
	}
	TPLPlate_UnlockContext(self);

	if (ret) {
		TPLPlate_Inval(self);
	}
	return ret;
}

TString
TPLFileSelect_GetDisplayName(TPLPlate self)
{
	TPLFileSelectContext *ctx;
	TString str;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	str = ctx->fDisplayName;
	TPLPlate_UnlocateContext(self);

	return str;
}

slim_bool
TPLFileSelect_SetMIMEType(TPLPlate self, TString in_text)
{
	TPLFileSelectContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (ctx->fMIMEType){
		TString_Delete(ctx->fMIMEType);
		ctx->fMIMEType = slim_nil;
	}
	if (in_text){
		ctx->fMIMEType = String_NewTS(in_text);
	} else {
		ctx->fMIMEType = String_NewSS(SLIM_T(""), 0);
	}
	ret = (ctx->fMIMEType) ? slim_true : slim_false;
	TPLPlate_UnlockContext(self);
	return ret;
}

TString
TPLFileSelect_GetMIMEType(TPLPlate self)
{
	TPLFileSelectContext *ctx;
	TString str;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	str = ctx->fMIMEType;
	TPLPlate_UnlocateContext(self);

	return str;
}

static void
TPLFileSelect_SetFont(TPLPlate self, TAWSFont in_font)
{
	TPLFileSelectContext *ctx;

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	ctx->fFont = in_font;
	TPLText_SetFont(ctx->fText, in_font);
	TPLButton_SetFont(ctx->fButton, in_font);
	TPLPlate_UnlockContext(self);
}


slim_bool
TPLFileSelect_IsEditing(TPLPlate self)
{
	TPLFileSelectContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLFILESELECT_FLAG_EDITING) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

void
TPLFileSelect_SetEditing(TPLPlate self, slim_bool in_editing)
{
	TPLFileSelectContext *ctx;
	slim_bool editing, changed;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	editing = SLIM_FLAG_CK(ctx, PLFILESELECT_FLAG_EDITING) ? slim_true : slim_false;
	changed = ((in_editing && !editing) || (!in_editing && editing)) ? slim_true : slim_false;
	SLIM_FLAG_OP(ctx, PLFILESELECT_FLAG_EDITING, in_editing);
	TPLPlate_UnlockContext(self);

	if (changed){
		TPLPlate_NotifyEnterControl(self, in_editing);
	}
}

static void
TPLFileSelect_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TPLFileSelectContext *ctx;
	TPLPlate text, button;
	TAWSControlInfo info;
	slim_int text_width, text_height, button_width, button_height;

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	text = ctx->fText;
	button = ctx->fButton;
	TPLPlate_UnlocateContext(self);

	TPLText_CalcNaturalSize(text, in_info, &text_width, &text_height);

	slim_memcpy(&info, in_info, sizeof(TAWSControlInfo));
	info.fText = TPLButton_GetText(button);
	if (info.fText) {
		TPLButton_CalcNaturalSize(button, &info, &button_width, &button_height);
	} else {
		button_width = 0;
		button_height = 0;
	}

	*out_width = text_width + button_width;
	*out_height = SLIM_MAX(text_height, button_height);
}

static slim_bool
TPLFileSelect_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TAWSControlInfo button_info;
	TAWSControlInfo text_info;
	TPLFileSelectContext *ctx;
	TPLGlobal *global;
	TPLPlate button_control;
	TPLPlate text_control;
	TString accept_str;
	TString display_name;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	global = TPLPlate_GetGlobal(self);

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	button_control = ctx->fButton;
	text_control = ctx->fText;
	TPLPlate_UnlocateContext(self);
	SLIM_D(ctx = slim_nil);

	/* child button control */
	slim_memcpy(&button_info, in_info, sizeof(TAWSControlInfo));
	button_info.fInputType = SLIM_PAGEINPUT_BUTTON;
	button_info.fColor = SLIM_COLOR_TRANSPARENT;
	button_info.fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	if (global->fPref.fFileSelectControlButtonLabel != slim_nil) {
		button_info.fText = String_NewTS(global->fPref.fFileSelectControlButtonLabel);
	} else {
		button_info.fText = String_NewCS(SLIM_T("select"));
	}
	if (!button_info.fText) {
		return slim_false;
	}
	ret = TPLPlate_SetControlInfo(button_control, &button_info);
	TString_Delete(button_info.fText);
	if (!ret) {
		return slim_false;
	}

	/* display name */
	display_name = slim_nil;
	if (in_info->fText && (TString_Length(in_info->fText) > 0)) {
		if (!TPLFileSelect_SetFilePath(self, in_info->fText)) {
			return slim_false;
		}
		display_name = TPLFileSelect_QueryDisplayName(self, in_info->fText);
		if (display_name) {
			TPLFileSelect_SetDisplayName(self, display_name);
		} else {
			display_name = String_NewTS(in_info->fText);
		}
	} else {
		display_name = String_NewCS(SLIM_T(""));
	}
	if (!display_name) {
		return slim_false;
	}

	/* child text control */
	slim_memcpy(&text_info, in_info, sizeof(TAWSControlInfo));
	text_info.fInputType = SLIM_PAGEINPUT_TEXT;
	text_info.fText = display_name;
	ret = TPLPlate_SetControlInfo(text_control, &text_info);
	TString_Delete(display_name);
	if (!ret) {
		return slim_false;
	}

	/* mode */
	/* Don't apply the mode-flag to textfield. It cause the security holes. */
	TPLPlate_SetMode(text_control, SLIM_AWS_TEXT_DIRECTION_LTR);

	/* font */
	TPLFileSelect_SetFont(self, in_info->fAWSFont);

	/* accept str */
	if (in_info->fAccept) {
		accept_str = String_NewTS(in_info->fAccept);
		if (!accept_str) {
			return slim_false;
		}
	} else {
		accept_str = slim_nil;
	}

	/* other */
	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (ctx->fAccept) {
		TString_Delete(ctx->fAccept);
	}
	ctx->fAccept = accept_str;
	SLIM_FLAG_OP(ctx, PLFILESELECT_FLAG_READONLY, in_info->fReadonly);
	ctx->fWindow = in_info->fAWSWindow;
	ctx->fInputType = in_info->fInputType;
	ctx->fSize = in_info->fSize;
	TPLPlate_UnlockContext(self);
	return slim_true;
}

static void
TPLFileSelect_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLFileSelectContext *ctx;
	TAWSControlInfo info;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);

	out_info->fReadonly = SLIM_FLAG_CK(ctx, PLFILESELECT_FLAG_READONLY) ? slim_true : slim_false;
	out_info->fAccept = ctx->fAccept;
	out_info->fAWSWindow = ctx->fWindow;
	out_info->fAWSFont = ctx->fFont;
	out_info->fInputType = ctx->fInputType;
	out_info->fSize = ctx->fSize;
	out_info->fText = ctx->fFilePath;
	TPLPlate_GetControlInfo(ctx->fText, &info);
	out_info->fCharset = info.fCharset;

	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLFileSelect_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	TPLFileSelectContext *ctx;
	TString displayname;
	slim_bool done, needdraw;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	done = slim_false;
	needdraw = slim_false;
	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_TEXT:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_FILE_FULLPATH:
		done = TPLFileSelect_SetFilePath(self, in_value->u.fFullPath);
		if (done) {
			displayname = TPLFileSelect_QueryDisplayName(self, in_value->u.fFullPath);
			if (displayname) {
				done = TPLFileSelect_SetDisplayName(self, displayname);
				TString_Delete(displayname);
			} else {
				done = TPLFileSelect_SetDisplayName(self, in_value->u.fFullPath);
			}
		}
		needdraw = slim_true;
		break;
	case SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE:
		done = TPLFileSelect_SetMIMEType(self, in_value->u.fMIMEType);
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
			TPLFileSelect_SetDisabled(self, in_value->u.fDisabled);
			needdraw = slim_true;
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_READONLY:
		/* The LeaveControlProc is already called by the PWSSetControlValue */
		ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
		SLIM_FLAG_OP(ctx, PLFILESELECT_FLAG_READONLY, in_value->u.fReadonly);
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_MAXLENGTH:
		ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
		TPLText_SetMaxLength(ctx->fText, in_value->u.fMaxLength);
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SELECT:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		TPLFileSelect_SetFont(self, in_value->u.fAWSFont);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
		TPLPlate_SetControlValue(ctx->fText, in_value);
		TPLPlate_UnlocateContext(self);
		/* The text-aling don't apply to the button label. */
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTDECORATION:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
		TPLPlate_SetControlValue(ctx->fText, in_value);
		TPLPlate_UnlocateContext(self);
		break;
	}
	if (needdraw){
		TPLPlate_Inval(self);
	}
	return done;
}

static slim_bool
TPLFileSelect_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	TPLFileSelectContext *ctx;
	slim_bool done;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_TEXT:
		if (ctx->fDisplayName){
			out_value->u.fText.fText = String_NewTS(ctx->fDisplayName);
		}else if (ctx->fFilePath){
			out_value->u.fText.fText = String_NewTS(ctx->fFilePath);
		}else{
			out_value->u.fText.fText = String_NewCS(SLIM_T(""));
		}
		done = (out_value->u.fText.fText)? slim_true : slim_false;
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		TPLFileSelect_CalcNaturalSize(self, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for fileselect compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_VALUE_FILE_FULLPATH:
		if (ctx->fFilePath){
			out_value->u.fFullPath = String_NewTS(ctx->fFilePath);
		}else{
			out_value->u.fFullPath = String_NewCS(SLIM_T(""));
		}
		done = (out_value->u.fFullPath) ? slim_true : slim_false;
		break;
	case SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE:
		if (ctx->fMIMEType){
			out_value->u.fMIMEType = String_NewTS(ctx->fMIMEType);
		}else{
			out_value->u.fMIMEType = String_NewCS(SLIM_T(""));
		}
		done = (out_value->u.fMIMEType) ? slim_true : slim_false;
		break;
	}
	TPLPlate_UnlockContext(self);
	return done;
}

static void
TPLFileSelect_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLFileSelectContext *ctx;
	iTPLPlate *iplate;
	slim_bool is_draw;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	iplate = TPLPlate_Locate(ctx->fText);
	is_draw = (iplate->fBoundRect.fWidth > 0) ? slim_true : slim_false;
	TPLPlate_Unlocate(self);

	if (TPLPlate_IsFocused(self)) {
		TPL_SetFocusedTarget(TPLPlate_GetPL(self), ctx->fText);
		if (is_draw) {
			TPLPlate_Draw(TPLPlate_GetParent(self), in_dc, ctx->fText, slim_true);
		}
		TPL_SetFocusedTarget(TPLPlate_GetPL(self), ctx->fButton);
		TPLPlate_Draw(TPLPlate_GetParent(self), in_dc, ctx->fButton, slim_true);
		TPL_SetFocusedTarget(TPLPlate_GetPL(self), self);
	} else {
		if (is_draw) {
			TPLPlate_Draw(TPLPlate_GetParent(self), in_dc, ctx->fText, slim_true);
		}
		TPLPlate_Draw(TPLPlate_GetParent(self), in_dc, ctx->fButton, slim_true);
	}
	TPLPlate_UnlockContext(self);
}

static void
TPLFileSelect_Show(TPLPlate self, slim_bool in_show)
{
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	TPLPlate_SetShow(self, in_show);

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	TPLPlate_Show(ctx->fText, in_show);
	TPLPlate_Show(ctx->fButton, in_show);
	TPLPlate_UnlocateContext(self);
}

static void
TPLFileSelect_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	iTPLPlate *iplate;
	TPLFileSelectContext *ctx;
	TRect rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fX = iplate->fContentRect.fX = in_x;
	iplate->fBoundRect.fY = iplate->fContentRect.fY = in_y;
	TPLPlate_Unlocate(self);

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (TPLPlate_IsRTL(self)){
		TPLPlate_MoveTo(ctx->fButton, in_x, in_y);
		TPLPlate_GetBoundRect(ctx->fButton, &rect);
		TPLPlate_MoveTo(ctx->fText, in_x + rect.fWidth, in_y);
	} else {
		TPLPlate_MoveTo(ctx->fText, in_x, in_y);
		TPLPlate_GetBoundRect(ctx->fText, &rect);
		TPLPlate_MoveTo(ctx->fButton, in_x + rect.fWidth, in_y);
	}
	TPLPlate_UnlockContext(self);
}

static void
TPLFileSelect_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;
	TPLFileSelectContext *ctx;
	slim_int button_width, text_width, button_height;
	TRect rect;
	slim_int width_margin;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);

	TPLButton_CalcControlSize(ctx->fButton, &button_width, &button_height);
	button_width = SLIM_MIN(button_width, in_width);

	text_width = in_width - button_width;
	iplate = TPLPlate_Locate(ctx->fText);
	width_margin = iplate->fPadding[SLIM_STYLE_LEFT] +
		iplate->fBorder[SLIM_STYLE_LEFT] + iplate->fInternalMargin[SLIM_STYLE_LEFT];
	width_margin += iplate->fPadding[SLIM_STYLE_RIGHT] +
		iplate->fBorder[SLIM_STYLE_RIGHT] + iplate->fInternalMargin[SLIM_STYLE_RIGHT];
	TPLPlate_Unlocate(ctx->fText);
	if (width_margin < text_width) {
		TPLPlate_Resize(ctx->fText, text_width, in_height);
	} else {
		text_width = 0;
		button_width = in_width;
		TRect_SetXYWH(&rect, 0, 0, 0, 0);
		TPLPlate_SetBoundRect(ctx->fText, &rect);
		TPLPlate_SetContentRect(ctx->fText, &rect);
	}

	TPLPlate_Resize(ctx->fButton, button_width, in_height);

	if (TPLPlate_IsRTL(self)) {
		TPLPlate_GetBoundRect(ctx->fButton, &rect);
	} else {
		TPLPlate_GetBoundRect(ctx->fText, &rect);
	}
	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fWidth = iplate->fContentRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = iplate->fContentRect.fHeight = in_height;
	iplate->fBoundRect.fX = iplate->fContentRect.fX = rect.fX;
	iplate->fBoundRect.fY = iplate->fContentRect.fY = rect.fY;
	TPLPlate_Unlocate(self);
	TPLPlate_UnlockContext(self);
}

static slim_bool
TPLFileSelect_Blur(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	if (TPLFileSelect_IsEditing(self)) {
		TPLPlate_LeaveCompo(self);
	}
	TPLFileSelect_SetEditing(self, slim_false);
	return slim_true;
}

static void
TPLFileSelect_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	iTPLPlate *iplate;
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_disabled);
	TPLPlate_Unlocate(self);

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	TPLPlate_SetDisabled(ctx->fText, in_disabled);
	TPLPlate_SetDisabled(ctx->fButton, in_disabled);
	TPLPlate_UnlocateContext(self);
}

static void
TPLFileSelect_EnterControl(TPLPlate self)
{
	TPLGlobal *global;
	slim_bool ret;
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	global = TPLPlate_GetGlobal(self);
	ret = slim_false;
	
	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (global->fFileSelectControlEnterProc && !SLIM_FLAG_CK(ctx, PLFILESELECT_FLAG_READONLY)) {
		ret = (global->fFileSelectControlEnterProc)(self, global->fFileSelectControlEnterArg);
	}
	TPLPlate_UnlockContext(self);

	TPLFileSelect_SetEditing(self, ret);
}

static void
TPLFileSelect_LeaveControl(TPLPlate self)
{
	TPLGlobal *global;
	slim_bool ret;
	TPLFileSelectContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	global = TPLPlate_GetGlobal(self);
	ret = slim_false;

	ctx = (TPLFileSelectContext *)TPLPlate_LockContext(self);
	if (global->fFileSelectControlLeaveProc && !SLIM_FLAG_CK(ctx, PLFILESELECT_FLAG_READONLY)) {
		ret = (global->fFileSelectControlLeaveProc)(self, global->fFileSelectControlLeaveArg);
	}
	TPLPlate_UnlockContext(self);

	if (ret){
		TPLFileSelect_SetEditing(self, slim_false);
		TPLPlate_Inval(self);
	}
}

static slim_int
TPLFileSelect_QueryCursor(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TRect text_r;
	TPLFileSelectContext *ctx;
	slim_int shape;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_FILESELECT));

	ctx = (TPLFileSelectContext *)TPLPlate_LocateContext(self);
	TPLPlate_GetBoundRect(ctx->fText, &text_r);
	if (in_x < text_r.fWidth){
		shape = TPLPlate_QueryCursor(ctx->fText, in_x, in_y);
	}else{
		shape = TPLPlate_QueryCursor(ctx->fButton, in_x - text_r.fWidth, in_y);
	}
	TPLPlate_UnlocateContext(self);

	return shape;
}

static void
TPLClassFileSelect_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlKeyEventProc(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLFileSelect_Initialize;
	interface.fFinalizeProc = TPLFileSelect_Finalize;
	interface.fDrawProc = TPLFileSelect_Draw;
	interface.fShowProc = TPLFileSelect_Show;
	interface.fMoveToProc = TPLFileSelect_MoveTo;
	interface.fResizeProc = TPLFileSelect_Resize;
	interface.fEnterControlProc = TPLFileSelect_EnterControl;
	interface.fLeaveControlProc = TPLFileSelect_LeaveControl;
	interface.fBlurProc = TPLFileSelect_Blur;
	interface.fQueryCursorProc = TPLFileSelect_QueryCursor;
	interface.fSetDisabledProc = TPLFileSelect_SetDisabled;
	interface.fQueryUIGuidanceProc = TPLPlate_DefaultControl_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLFileSelect_SetControlInfo;
	interface.fGetControlInfoProc = TPLFileSelect_GetControlInfo;
	interface.fSetControlValueProc = TPLFileSelect_SetControlValue;
	interface.fGetControlValueProc = TPLFileSelect_GetControlValue;
	TPLClass_SetInterface(in_cls, &interface);
}

#endif
