/*
	wave_aws_util.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>
#include <slim/basis/archchst.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

SLIM_ROM SLIM_PRIVATE TColor cSlim_WaveAWSContext_PolygonalFocusColors[] = {
	SLIM_COLOR_RGB(36,26,102),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(0,255,255),
	SLIM_COLOR_RGB(34,102,187),
	SLIM_COLOR_RGB(36,26,102)
};

/*					*/
/*	TWaveAWSContext	*/
/*					*/
slim_bool
TWaveAWSContext_Initialize(TWaveAWSContext *self)
{
	slim_int index;

	slim_memset(self, 0, sizeof(TWaveAWSContext));

	self->fTextBoxMaxLength = -1;
	self->fFlag = SLIM_FLAG_NONE;
	self->fFileButtonLabel = slim_nil;
	self->fFileButtonCharset = SLIM_I18N_LANGSET_WESTERN_ARCHCHSET;
	self->fPrepareNewControlProc = slim_nil;
	self->fCleanupNewControlProc = slim_nil;
	self->fMaxControlsPerWindow = -1;
	self->fButtonLabelMaxLength = -1;
	self->fEmbedKeyFilterProc = slim_nil;
	self->fDrawFocusOutlinePenProc = slim_nil;
	self->fDrawFocusOutlinePenContext = slim_nil;
	self->fFocusOutlineColor = SLIM_COLOR_BLACK;
	self->fDropDownListWBP = slim_nil;

	self->fUserData = slim_nil;

	self->fSkinID[WAVE_AWS_PAGEINPUT_TEXT] = WAVE_SKIN_TEXTBOX;
	self->fSkinID[WAVE_AWS_PAGEINPUT_PASSWORD] = WAVE_SKIN_TEXTBOX;
	self->fSkinID[WAVE_AWS_PAGEINPUT_CHECKBOX] = WAVE_SKIN_CHECKBOX;
	self->fSkinID[WAVE_AWS_PAGEINPUT_RADIO] = WAVE_SKIN_RADIO;
	self->fSkinID[WAVE_AWS_PAGEINPUT_SUBMIT] = WAVE_SKIN_PUSH;
	self->fSkinID[WAVE_AWS_PAGEINPUT_RESET] = WAVE_SKIN_PUSH;
	self->fSkinID[WAVE_AWS_PAGEINPUT_FILE] = WAVE_SKIN_TEXTBOX;
	self->fSkinID[WAVE_AWS_PAGEINPUT_FILE_BUTTON] = WAVE_SKIN_PUSH;
	self->fSkinID[WAVE_AWS_PAGEINPUT_BUTTON] = WAVE_SKIN_PUSH;
	self->fSkinID[WAVE_AWS_PAGEINPUT_TEXTAREA] = WAVE_SKIN_TEXTBOX;
	self->fSkinID[WAVE_AWS_PAGEINPUT_SELECT_CHOICE] = WAVE_SKIN_CHOICE;
	self->fSkinID[WAVE_AWS_PAGEINPUT_SELECT_CHOICE_MULTIPLE] = WAVE_SKIN_CHOICE;
	self->fSkinID[WAVE_AWS_PAGEINPUT_SELECT_LIST] = WAVE_SKIN_LIST;
	self->fSkinID[WAVE_AWS_PAGEINPUT_SELECT_LIST_MULTIPLE] = WAVE_SKIN_LIST;

	for (index = 0; index < WAVE_AWS_PAGEINPUT_TYPES; index++){
		self->fCSSBaseID[index] = -1; 
	}

	self->fPolygonalFocusColor = WAVE_AWSCONTEXT_POLYGONAL_FOCUS_COLOR;
	self->fPolygonalFocusColors = (TColor*)cSlim_WaveAWSContext_PolygonalFocusColors;
	self->fPolygonalFocusWidth = SLIM_ARRAYSIZE(cSlim_WaveAWSContext_PolygonalFocusColors);

	self->fFramedFocusColor = WAVE_AWSCONTEXT_FRAMED_FOCUS_COLOR;
	self->fFramedFocusWidth = WAVE_AWSCONTEXT_FRAMED_FOCUS_WIDTH;

	return slim_true;
}

void
TWaveAWSContext_Finalize(TWaveAWSContext *self)
{
	slim_memset(self, 0, sizeof(TWaveAWSContext));
}

void
TWaveAWSContext_EnableFileControlTextBoxFocus(TWaveAWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_AWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS;
	}else{
		self->fFlag &= ~WAVE_AWS_CONTEXT_FLAG_FILECTRL_TEXTBOX_FOCUS;
	}
}

void
TWaveAWSContext_EnablePolygonalFocus(TWaveAWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_AWS_CONTEXT_FLAG_POLYGONAL_FOCUS;
	}else{
		self->fFlag &= ~WAVE_AWS_CONTEXT_FLAG_POLYGONAL_FOCUS;
	}
}

void
TWaveAWSContext_SetPolygonalFocusColor(TWaveAWSContext *self, slim_int in_width, TColor in_color)
{
	self->fPolygonalFocusWidth = in_width;
	self->fPolygonalFocusColor = in_color;
	self->fPolygonalFocusColors = slim_nil;
}

void
TWaveAWSContext_SetPolygonalFocusColors(TWaveAWSContext *self, slim_int in_width, TColor *in_colors)
{
	self->fPolygonalFocusWidth = in_width;
	self->fPolygonalFocusColors = in_colors;
}

void
TWaveAWSContext_EnableFramedFocus(TWaveAWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_AWS_CONTEXT_FLAG_FRAMED_FOCUS;
	}else{
		self->fFlag &= ~WAVE_AWS_CONTEXT_FLAG_FRAMED_FOCUS;
	}
}

void
TWaveAWSContext_SetFramedFocusColor(TWaveAWSContext *self, slim_int in_width, TColor in_color)
{
	self->fFramedFocusColor = in_color;
	self->fFramedFocusWidth = in_width;
}

void
TWaveAWSContext_EnableEmbedFullScreenFocus(TWaveAWSContext *self, slim_bool in_enable)
{
	if (in_enable){
		self->fFlag |= WAVE_AWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS;
	}else{
		self->fFlag &= ~WAVE_AWS_CONTEXT_FLAG_EMBED_FULLSCREEN_FOCUS;
	}
}

/*							*/
/*	TextBoxAWSRestriction	*/
/*							*/
#define TextBoxAWSRestriction_New0()	((TTextBoxAWSRestriction)slim_handle_zeroalloc(sizeof(iTTextBoxAWSRestriction)))
#define TTextBoxAWSRestriction_Delete0(self)	slim_handle_free((slim_handle)(self))
#define TTextBoxAWSRestriction_Locate(self)	slim_handle_locate((slim_handle)(self))
#define TTextBoxAWSRestriction_Unlocate(self)	slim_handle_unlocate((slim_handle)(self))
#define TTextBoxAWSRestriction_TextBox(self)	((TWnd)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fTextBox))) 

static slim_int
TTextBoxAWSRestriction_CalcMaxLength(TTextBoxAWSRestriction self, slim_int in_max_length)
{
	TWaveAWSContext *awsctx;
	TWnd textbox, pane;

	textbox = TTextBoxAWSRestriction_TextBox(self);
	pane = TWnd_Parent(textbox);
	SLIM_ASSERT(pane != slim_nil && TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(textbox))));

	awsctx = TPaneCompo_WaveAWSContext(pane);
	if (awsctx == slim_nil){
		return in_max_length;
	}
	
	if (TWaveAWSContext_TextBoxMaxLength(awsctx) <= -1){
		/* no limit */
		return in_max_length;
	}
	if (in_max_length <= -1){
		return TWaveAWSContext_TextBoxMaxLength(awsctx);
	}
	return SLIM_MIN(in_max_length, TWaveAWSContext_TextBoxMaxLength(awsctx));
}


TTextBoxAWSRestriction
TextBoxAWSRestriction_New(TWnd in_textbox, TString in_input_format, slim_int in_input_restriction, slim_bool in_deny_empty, slim_int in_max_length)
{
	TTextBoxAWSRestriction restriction;
	iTTextBoxAWSRestriction *irest;
	TString rest_arg;

	restriction = TextBoxAWSRestriction_New0();
	if (!restriction){
		return slim_nil;
	}
	if (in_input_format){
		rest_arg = String_NewTS(in_input_format);
		if (!rest_arg){
			goto error_exit;
		}
	}else{
		rest_arg = slim_nil;
	}
	irest = TTextBoxAWSRestriction_Locate(restriction);	
	irest->fTextBox = in_textbox;
	irest->fInputRestrictionArgs = rest_arg;
	irest->fInputRestriction = in_input_restriction;
	irest->fFlag = SLIM_FLAG_NONE;
	if (in_deny_empty){
		irest->fFlag |= WAVE_TEXTBOXAWSRESTRICTION_FLAG_DENY_EMPTY;
	}
	irest->fMaxLength = TTextBoxAWSRestriction_CalcMaxLength(restriction, in_max_length);
	TTextBoxAWSRestriction_Unlocate(restriction);

	return restriction;
error_exit:
	TTextBoxAWSRestriction_Delete0(restriction);
	return slim_nil;
}

void
TTextBoxAWSRestriction_Delete(TTextBoxAWSRestriction self)
{
	iTTextBoxAWSRestriction *irest;
	TString rest_arg;

	irest = TTextBoxAWSRestriction_Locate(self);	
	rest_arg = irest->fInputRestrictionArgs;
	irest->fInputRestriction = SLIM_AWS_INPUT_REST_NONE;
	irest->fFlag = SLIM_FLAG_NONE;
	TTextBoxAWSRestriction_Unlocate(self);

	if (rest_arg){
		TString_Delete(rest_arg);
	}
	TTextBoxAWSRestriction_Delete0(self);
}

TString
TTextBoxAWSRestriction_InputRestrictionArgsX(TTextBoxAWSRestriction self)
{
	return ((TString)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fInputRestrictionArgs)));
}

slim_int
TTextBoxAWSRestriction_InputRestrictionX(TTextBoxAWSRestriction self)
{
	return (slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fInputRestriction)));
}

slim_int
TTextBoxAWSRestriction_FlagX(TTextBoxAWSRestriction self)
{
	return (slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fFlag)));
}

slim_int
TTextBoxAWSRestriction_MaxLengthX(TTextBoxAWSRestriction self)
{
	return (slim_handle_peek_int((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fMaxLength)));
}

slim_bool
TTextBoxAWSRestriction_SetMaxLength(TTextBoxAWSRestriction self, slim_int in_max_length)
{
	iTTextBoxAWSRestriction *irest;
	slim_char *s;
	slim_int len, max_len;
	TString text;
	TWnd textbox;

	textbox = TTextBoxAWSRestriction_TextBox(self);
	text = TTextBoxCompo_TString(textbox);
	if (!text){
		return slim_false;
	}
	max_len = TTextBoxAWSRestriction_CalcMaxLength(self, in_max_length);
	s = TString_Lock(text);
	len = wave_aws_chop_string_by_character_length(s, TString_Length(text), TWnd_Charset(textbox), max_len);
	TTextBoxCompo_SetSS(textbox, s, len);	/* set chopped string */
	TString_Unlock(text);
	TString_Delete(text);
	irest = TTextBoxAWSRestriction_Locate(self);
	irest->fMaxLength = max_len;
	TTextBoxAWSRestriction_Unlocate(self);
	return slim_true;
}

slim_pix
TTextBoxAWSRestriction_FormPixX(TTextBoxAWSRestriction self)
{
	return ((slim_pix)slim_handle_peek_ptr((self), SLIM_OFFSETOF(iTTextBoxAWSRestriction, fFormPix)));
}

void
TTextBoxAWSRestriction_SetFormPix(TTextBoxAWSRestriction self, slim_pix in_form_pix)
{
	iTTextBoxAWSRestriction *iself;

	iself = TTextBoxAWSRestriction_Locate(self);
	iself->fFormPix = in_form_pix;
	TTextBoxAWSRestriction_Unlocate(self);
}

slim_int
wave_aws_chop_string_by_character_length(slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_chars_length)
{
	TI18NCharLenInfo leninfo;
	slim_char *s;
	slim_int len, remain, first_char_len, char_count;

	SLIM_ASSERT(in_s);

	if (in_chars_length <= -1){
		return in_len;
	}
	if (in_chars_length == 0){
		return 0;
	}

	remain = in_len;
	s = in_s;
	len = 0;
	char_count = 0;
	TI18NCharLenInfo_Init(&leninfo, in_charset);
	while (remain > 0 && char_count < in_chars_length){
		first_char_len = slim_i18n_fastcharlen(s, remain, &leninfo);
		if (first_char_len <= 0){
			break;	/* broken string. */
		}
		len += first_char_len;
		s += first_char_len;
		remain -= first_char_len;
		char_count++;
	}
	return len;
}

slim_bool
wave_aws_make_char_width_info(TGraphics *in_g, TFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
	slim_int i, sz;
	slim_byte buf[2];

	TGraphics_SetCharset(in_g, in_charset);

	switch (in_charset){
	case SLIM_CHARSET_US_ASCII:
	case SLIM_CHARSET_ISO_8859_1:
		buf[1] = SLIM_C('\0');
		for (i = 0; i < 256; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		return slim_true;
		break;

#ifdef SLIM_CONFIG_USE_JAPANESE
	case SLIM_CHARSET_SHIFT_JIS:
		buf[1] = SLIM_C('\0');
		/* us-ascii */
		for (i = 0; i <= 128; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		/* hankaku kana */
		for (i = 160; i < 224; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		/* trailer */
		for (i = 253; i < 256; i++) {
			buf[0] = (slim_byte)i;
			sz = TGraphics_CharsWidth(in_g, in_font, (slim_char *)&buf[0], 0, 1);
			out_info->fCharWidth[i] = (slim_short)sz;
		}
		sz = TGraphics_CharsWidth(in_g, in_font, SLIM_T("\x88\x9F"), 0, 2);
		for (i = 129; i < 160; i++)
			out_info->fCharWidth[i] = (slim_short)sz;
		for (i = 224; i < 252; i++)
			out_info->fCharWidth[i] = (slim_short)sz;
		return slim_true;
		break;
#endif
#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
	case SLIM_CHARSET_GB2312:
		/* Ugh! implement SLIM_CHARSET_GB2312 */
		return slim_false;
		break;
#endif
	case SLIM_CHARSET_UTF_8:
		/* Not implement yet */
		return slim_false;
	default:
		/* Ugh! Implement this */
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_false;
}


/*					*/
/*	AWS Control CSS	*/
/*					*/
#define TWaveAWSCSSStyle_Delete(self)	slim_memory_free((self))

#ifdef WAVE_CONFIG_AWS_USE_CSS_COLOR
static TWaveAWSCSSStyle *
WaveAWSCSSStyle_New(TWnd in_control, slim_int in_input_type, slim_int in_base_skin_id)
{
	TWaveAWSCSSStyle *cssstyle;
	slim_opaque style;
	TSkinPart *skin;
	slim_int skin_size, style_size;
	TWave *wave;

	wave = TWnd_Wave(in_control);
	cssstyle = slim_memory_alloc(sizeof(TWaveAWSCSSStyle));
	if (!cssstyle){
		return slim_nil;
	}

	slim_memcpy(&cssstyle->fBase, TWnd_Style(in_control), sizeof(TGUIStyle));

	if (in_base_skin_id != -1){
		if (!skin_find(in_base_skin_id, &skin, &skin_size, &style, &style_size)) {
			goto error_exit;
		}
	}

	switch (in_input_type){
	case WAVE_AWS_PAGEINPUT_FILE:
	case WAVE_AWS_PAGEINPUT_TEXT:
	case WAVE_AWS_PAGEINPUT_PASSWORD:
	case WAVE_AWS_PAGEINPUT_TEXTAREA:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_TextBoxCompo_ClassDefaultStyle(wave);
		}
		slim_memcpy(&cssstyle->u.fTextBoxStyle, (TTextBoxCompoStyle*)style, sizeof(TTextBoxCompoStyle));
		break;
	case WAVE_AWS_PAGEINPUT_CHECKBOX:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_ButtonCompo_ClassDefaultStyle(wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX);
		}
		slim_memcpy(&cssstyle->u.fButtonStyle, (TButtonCompoStyle*)style, sizeof(TButtonCompoStyle));
		break;
	case WAVE_AWS_PAGEINPUT_RADIO:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_ButtonCompo_ClassDefaultStyle(wave, WAVE_BUTTONCOMPO_TYPE_RADIO);
		}
		slim_memcpy(&cssstyle->u.fButtonStyle, (TButtonCompoStyle*)style, sizeof(TButtonCompoStyle));
		break;
	case WAVE_AWS_PAGEINPUT_SUBMIT:
	case WAVE_AWS_PAGEINPUT_RESET:
	case WAVE_AWS_PAGEINPUT_BUTTON:
	case WAVE_AWS_PAGEINPUT_FILE_BUTTON:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_ButtonCompo_ClassDefaultStyle(wave, WAVE_BUTTONCOMPO_TYPE_PUSH);
		}
		slim_memcpy(&cssstyle->u.fButtonStyle, (TButtonCompoStyle*)style, sizeof(TButtonCompoStyle));
		break;
	case WAVE_AWS_PAGEINPUT_SELECT_LIST:
	case WAVE_AWS_PAGEINPUT_SELECT_LIST_MULTIPLE:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_ListCompo_ClassDefaultStyle(wave);
		}
		slim_memcpy(&cssstyle->u.fListStyle, (TListCompoStyle*)style, sizeof(TListCompoStyle));
		break;
	case WAVE_AWS_PAGEINPUT_SELECT_CHOICE:
	case WAVE_AWS_PAGEINPUT_SELECT_CHOICE_MULTIPLE:
		if (in_base_skin_id == -1){
			style = (slim_opaque)TWave_ChoiceCompo_ClassDefaultStyle(wave);
		}
		slim_memcpy(&cssstyle->u.fChoiceStyle, (TChoiceCompoStyle*)style, sizeof(TChoiceCompoStyle));
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto error_exit;
	}
	return cssstyle;

error_exit:
	TWaveAWSCSSStyle_Delete(cssstyle);
	return slim_nil;
}

slim_bool
TAWSXXXCompo_ApplyCSSColor(TWnd self, TColor in_color, TColor in_backgroundcolor)
{
	TWaveAWSContext *ctx;
	TWaveAWSCSSStyle *cssstyle, *filestyle;
	TTextBoxCompoStyle *textstyle;
	TChoiceCompoStyle *choicestyle;
	TButtonCompoStyle *buttonstyle;
	TListCompoStyle *liststyle;
	slim_int id, wave_input_type;
	TWave *wave;
	TWnd pane, btn;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ctx = TPaneCompo_WaveAWSContext(pane);
	if (!ctx){
		return slim_true;
	}

	cssstyle = TAWSXXXCompo_WaveAWSCSSStyle(self);
	wave_input_type = TAWSXXXCompo_WaveInputType(self);

	if (!SLIM_COLOR_ALPHA_IS_OPAQUE(SLIM_COLOR_PEEK_TRANSPARENT(in_backgroundcolor))){
		/* apply normal skin */
		TAWSXXXCompo_RemoveCSSColor(self);
		TWnd_SetSkinID(self, TWaveAWSContext_AWSSkinID(ctx, wave_input_type));
		return slim_true;
	}

	if (!cssstyle){
		if (TWaveAWSContext_AWSCSSBaseID(ctx, wave_input_type) != -1){
			id = TWaveAWSContext_AWSCSSBaseID(ctx, wave_input_type);
		}else{
			id = -1;
		}
		cssstyle = WaveAWSCSSStyle_New(self, wave_input_type, id);
		if (!cssstyle){
			return slim_false;
		}
	}

	cssstyle->fBase.fCompoNonFocusColor = in_backgroundcolor;

	TWnd_SetSkinID(self, -1);
	TWnd_SetStyle(self, &cssstyle->fBase);

	switch (wave_input_type){
	case WAVE_AWS_PAGEINPUT_FILE:
		btn = (TWnd)TWnd_UserData(self);
		if (TWnd_ID(btn) & WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS){
			filestyle = (TWaveAWSCSSStyle*)TWnd_Style(self);
		}else{
			if (TWaveAWSContext_AWSCSSBaseID(ctx, WAVE_AWS_PAGEINPUT_FILE_BUTTON) != -1){
				id = TWaveAWSContext_AWSCSSBaseID(ctx, WAVE_AWS_PAGEINPUT_FILE_BUTTON);
			}else{
				id = -1;
			}
			filestyle = WaveAWSCSSStyle_New(self, WAVE_AWS_PAGEINPUT_FILE_BUTTON, id);
			if (!filestyle){
				SLIM_ASSERT(!(TAWSXXXCompo_IDFlag(self) & WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS));
				TWaveAWSCSSStyle_Delete(cssstyle);
				return slim_false;
			}
		}
		
		TWnd_SetSkinID(btn, -1);
		TWnd_SetStyle(btn, &filestyle->fBase);

		buttonstyle = &filestyle->u.fButtonStyle;

		buttonstyle->fSurfaceColor[0] = in_backgroundcolor;
		buttonstyle->fSurfaceColor[1] = in_backgroundcolor;
		buttonstyle->fTextColor[0] = in_color;
		buttonstyle->fTextColor[1] = in_color;
		buttonstyle->fTextColor[2] = in_color;

		TButtonCompo_SetStyle(btn, buttonstyle);
		TAWSXXXCompo_OrIDFlag(btn, WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS);
		/* fall through. */
	case WAVE_AWS_PAGEINPUT_TEXT:
	case WAVE_AWS_PAGEINPUT_PASSWORD:
	case WAVE_AWS_PAGEINPUT_TEXTAREA:
		textstyle = &cssstyle->u.fTextBoxStyle;
	
		textstyle->fBackgroundColor = in_backgroundcolor;
		textstyle->fFocusedBackgroundColor = in_backgroundcolor;
		textstyle->fTextColor = in_color;
		textstyle->fFocusedTextColor = in_color;

		TTextBoxCompo_SetStyle(self, textstyle);
		break;
	case WAVE_AWS_PAGEINPUT_CHECKBOX:
	case WAVE_AWS_PAGEINPUT_RADIO:
	case WAVE_AWS_PAGEINPUT_SUBMIT:
	case WAVE_AWS_PAGEINPUT_RESET:
	case WAVE_AWS_PAGEINPUT_BUTTON:
		buttonstyle = &cssstyle->u.fButtonStyle;

		buttonstyle->fSurfaceColor[0] = in_backgroundcolor;
		buttonstyle->fSurfaceColor[1] = in_backgroundcolor;
		buttonstyle->fTextColor[0] = in_color;
		buttonstyle->fTextColor[1] = in_color;
		buttonstyle->fTextColor[2] = in_color;

		TButtonCompo_SetStyle(self, buttonstyle);
		break;
	case WAVE_AWS_PAGEINPUT_SELECT_LIST:
		liststyle = &cssstyle->u.fListStyle;

		liststyle->fItemBackgroundColor[0] = in_backgroundcolor;	/* normal background */ 
		liststyle->fItemTextColor[0] = in_color;	/* normal color */

		TListCompo_SetStyle(self, liststyle);
		break;
	case WAVE_AWS_PAGEINPUT_SELECT_CHOICE:
		choicestyle = &cssstyle->u.fChoiceStyle;

		choicestyle->fSurfaceColor[0] = in_backgroundcolor;
		choicestyle->fSurfaceColor[2] = in_backgroundcolor;
		choicestyle->fTextColor[0] = in_color;
		choicestyle->fTextColor[2] = in_color;
		choicestyle->fDropDownListStyle.fItemBackgroundColor[0] = in_backgroundcolor;
		choicestyle->fDropDownListStyle.fItemTextColor[0] = in_color;

		TChoiceCompo_SetStyle(self, choicestyle);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TAWSXXXCompo_OrIDFlag(self, WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS);
	return slim_true;
}

#else

slim_bool
TAWSXXXCompo_ApplyCSSColor(TWnd self, TColor in_color, TColor in_backgroundcolor)
{
	TWaveAWSContext *ctx;
	slim_int wave_input_type;
	TWave *wave;
	TWnd pane;

	wave = TWnd_Wave(self);
	pane = TWnd_Parent(self);
	
	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(wave)));

	ctx = TPaneCompo_WaveAWSContext(pane);
	wave_input_type = TAWSXXXCompo_WaveInputType(self);
	if (ctx){
		TWnd_SetSkinID(self, TWaveAWSContext_AWSSkinID(ctx, wave_input_type));
	}
	return slim_true;
}
#endif

void
TAWSXXXCompo_RemoveCSSColor(TWnd self)
{
	TWaveAWSCSSStyle *cssstyle;
	TWnd btn;

	cssstyle = TAWSXXXCompo_WaveAWSCSSStyle(self);
	if (cssstyle){
		TWaveAWSCSSStyle_Delete(cssstyle);
		TAWSXXXCompo_AndIDFlag(self, ~WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS);
	}
	if (TAWSXXXCompo_WaveInputType(self) == WAVE_AWS_PAGEINPUT_FILE){
		btn = (TWnd)TWnd_UserData(self);
		cssstyle = TAWSXXXCompo_WaveAWSCSSStyle(btn);
		if (cssstyle){
			TWaveAWSCSSStyle_Delete(cssstyle);
			TAWSXXXCompo_AndIDFlag(btn, ~WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS);
		}
	}
}

TWaveAWSCSSStyle *
TAWSXXXCompo_WaveAWSCSSStyle(TWnd self)
{
	if (TAWSXXXCompo_IDFlag(self) & WAVE_AWS_CONTROL_IDFLAG_APPLY_CSS){
		return (TWaveAWSCSSStyle*)TWnd_Style(self);
	}
	return slim_nil;
}


slim_pix
TAWSXXXCompo_PageInputPix(TWnd self)
{
	if (TAWSXXXCompo_WaveInputType(self) == WAVE_AWS_PAGEINPUT_FILE){
		return (slim_pix)TWnd_UserData((TWnd)TWnd_UserData(self));
	}
	return (slim_pix)TWnd_UserData(self);
}



