/*
	slim_npp_simple.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/npglue.h>

/* simple plugin */

#define SLIM_NPP_SIMPLE_FLAG_WINDOWLESS		0x00000001
#define SLIM_NPP_SIMPLE_FLAG_TRANSPARENT	0x00000002
#define SLIM_NPP_SIMPLE_FLAG_ACTIVE			0x00000004

struct TSimplePData_ {
	NPWindow *fNPWindow;
	slim_int fX;
	slim_int fY;
	slim_int fFlag;
	slim_int fDelay;
	TColor fForegroundColor;
	TColor fBackgroundColor;
	TColor fBackground2Color;
	slim_int fCursorShape;
	NPMIMEType fMIMEType;
	NPStream *fStream;
	slim_char *fMessage;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener fSimpleMouseDownEventListener;
#endif
};
typedef struct TSimplePData_ TSimplePData;

#ifdef SLIM_CONFIG_LOOM
SII_ROM jsbFNativeFunctionProc Simple__method__foo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};

SII_ROM jsbFNativeFunctionProc Simple__method__newobject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};

SII_ROM jsbFNativeFunctionProc Simple__method__sampleEval__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_Call,
	jsbFBindObject_NDCMethod_EvalReturn,
};

SII_ROM jsbFNativeFunctionProc Simple__method__setSize__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static NPError
smpNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

static void
smpNPP_Shutdown(void)
{
}

static NPError
smpNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
		   char* argv[], NPSavedData* saved)
{
	TSimplePData *pdata;
	TURLString url;
	slim_int charset, err;

	instance->pdata = NPN_MemAlloc(sizeof(TSimplePData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TSimplePData*)instance->pdata;
	pdata->fMIMEType = pluginType;
	pdata->fMessage = SLIM_T("");
	pdata->fNPWindow = slim_nil;
	pdata->fDelay = 1000;
	pdata->fForegroundColor = SLIM_COLOR_WHITE;
	pdata->fBackgroundColor = SLIM_COLOR_BLUE;
	pdata->fBackground2Color = SLIM_COLOR_TRANSPARENT;
	pdata->fFlag = SLIM_FLAG_NONE;
	pdata->fCursorShape = SLIM_CURSOR_SHAPE_DEFAULT;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Initialize(&pdata->fSimpleMouseDownEventListener, argc, argn, argv, SLIM_T("onsimplemousedown"), 17);
#endif
	for(; argc > 0; argc--, argn++, argv++) {
		slim_char *sargn = (slim_char *)*argn;
		slim_char *sargv = (slim_char *)*argv;
		TColor color;
		if (slim_strcmp(sargn, SLIM_T("text")) == 0) {
			color = slim_www_read_html_color(sargv, slim_strlen(sargv));
			if (color != SLIM_COLOR_TRANSPARENT)
				pdata->fForegroundColor = color;
		} else if (slim_strcmp(sargn, SLIM_T("bgcolor")) == 0) {
			color = slim_www_read_html_color(sargv, slim_strlen(sargv));
			if (color != SLIM_COLOR_TRANSPARENT)
				pdata->fBackgroundColor = color;
		} else if (slim_strcmp(sargn, SLIM_T("bgcolor2")) == 0) {
			color = slim_www_read_html_color(sargv, slim_strlen(sargv));
			if (color != SLIM_COLOR_TRANSPARENT)
				pdata->fBackground2Color = color;
		} else if (slim_strcmp(sargn, SLIM_T("wmode")) == 0) {
			if (slim_strcmp(sargv, SLIM_T("transparent")) == 0)
				pdata->fFlag |= SLIM_NPP_SIMPLE_FLAG_WINDOWLESS | SLIM_NPP_SIMPLE_FLAG_TRANSPARENT;
			else if (slim_strcmp(sargv, SLIM_T("opaque")) == 0)
				pdata->fFlag |= SLIM_NPP_SIMPLE_FLAG_WINDOWLESS;
		} else if (slim_strcmp(sargn, SLIM_T("delay")) == 0) {
			pdata->fDelay = slim_ss_safe_strtoi(sargv, slim_strlen(sargv), slim_nil, slim_nil, 10, slim_nil);
			if (pdata->fDelay < 100)
				pdata->fDelay = 100;
			if (pdata->fDelay > 100000)
				pdata->fDelay = 100000;
		}
		SLIM_NSP_DP(("[%s,%s]", sargn, sargv));
	}

	err = APA_MakePluginURL(instance, &url, &charset);
	if (err == SLIM_E_OK) {
		SLIM_DP(("NPP_New: url = %s", TURLString_Lock(url)));
		SLIM_D(TURLString_Unlock(url));
		TURLString_Delete(url);
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("NPP_New: no url"));
	}
	{
		slim_int wtype, width, worigin, htype, height, horigin;
		APA_GetStyleSize(instance, &wtype, &width, &worigin, &htype, &height, &horigin);
		SLIM_DPW(("width = "));
		switch(wtype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", width)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", width)); break;
		}
		switch(worigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DPW((", height = "));
		switch(htype) {
		case APA_STYLE_AUTO:	SLIM_DPW(("auto")); break;
		case APA_STYLE_PX:	SLIM_DPW(("%dpx", height)); break;
		case APA_STYLE_PERCENT:	SLIM_DPW(("%d%%", height)); break;
		}
		switch(horigin) {
		case APA_STYLE_ORIGIN_AUTHOR: SLIM_DPW((" author")); break;
		case APA_STYLE_ORIGIN_USER: SLIM_DPW((" user")); break;
		case APA_STYLE_ORIGIN_USERAGENT: SLIM_DPW((" useragent")); break;
		default: SLIM_DPW((" anon")); break;
		}
		SLIM_DP((""));
	}

	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
	if (pdata->fFlag & SLIM_NPP_SIMPLE_FLAG_WINDOWLESS)
		NPN_SetValue(instance, NPPVpluginWindowBool, (void *)FALSE);
	if (pdata->fFlag & SLIM_NPP_SIMPLE_FLAG_TRANSPARENT)
		NPN_SetValue(instance, NPPVpluginTransparentBool, (void *)TRUE);

	return NPERR_NO_ERROR;
}

static NPError
smpNPP_Destroy(NPP instance, NPSavedData** save)
{
	TSimplePData *p;
	p = instance->pdata;

#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&p->fSimpleMouseDownEventListener);
#endif
	NPN_MemFree(p);
	return NPERR_NO_ERROR;
}

static void
smpNSPlugin_Progress(NPP instance)
{
	TSimplePData *p;
	TRect r;
	NPWindow *npwindow;

	p = instance->pdata;
	p->fMessage = SLIM_T("progress");
	npwindow = p->fNPWindow;

	if (!npwindow || !npwindow->window)
		return;
	TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
	APA_InvalRect(instance, p->fNPWindow->window, &r);
	APA_UpdateWindow(instance, p->fNPWindow->window);
}

static NPError
smpNPP_SetWindow(NPP instance, NPWindow* window)
{
	TSimplePData *p;
	p = instance->pdata;
	p->fNPWindow = window;
	p->fStream = slim_nil;

	if (window->window) {
		if (!(p->fFlag & SLIM_NPP_SIMPLE_FLAG_ACTIVE)) {
			APA_SetTimer(instance, p->fDelay, smpNSPlugin_Progress);
			p->fFlag |= SLIM_NPP_SIMPLE_FLAG_ACTIVE;
		}
	} else {
		APA_KillTimer(instance);
		p->fFlag &= ~SLIM_NPP_SIMPLE_FLAG_ACTIVE;
	}
	SLIM_DP(("smpNPP_SetWindow(%d,%d,%d,%d)", window->x, window->y, window->width, window->height));
	return NPERR_NO_ERROR;
}

static NPError
smpNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable,
				 uint16* stype)
{
	TSimplePData *p;
	p = instance->pdata;
	p->fStream = stream;
	*stype = NP_ASFILE;
	return NPERR_NO_ERROR;
}

static NPError
smpNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TSimplePData *p;
	p = instance->pdata;
	p->fStream = slim_nil;
	return NPERR_NO_ERROR;
}

static int32
smpNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

static int32
smpNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

static void
smpNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	int32 len;
	APA_LockStream(instance, stream, &len);
#else
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
#endif
	APA_UnlockStream(instance, stream);
}

static void
smpAPA_DrawText(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	if (in_len == 0)
		return;
	APA_DrawText(instance, in_window, in_dc, in_font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color);
}

static void
smpNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
	TFontStyle font_style;
	TAWSFont font;
	TAWSEmbedWindow window;
	NPWindow *npwindow;
	TSimplePData *pdata;
	slim_int charset;
	slim_char buf[64], *s, *mes;
	slim_int off_x, off_y;

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;
	window = npwindow->window;
	mes = pdata->fMessage;

	if (pdata->fFlag & SLIM_NPP_SIMPLE_FLAG_WINDOWLESS) {
#ifdef SLIM_CONFIG_NSPLUGIN_COMPAT_WINDOWLESS
		off_x = npwindow->x;
		off_y = npwindow->y;
#else
		off_x = 0;
		off_y = 0;
#endif
	} else {		
		off_x = 0;
		off_y = 0;
	}

	if (pdata->fFlag & SLIM_NPP_SIMPLE_FLAG_TRANSPARENT) {
		slim_int x, y;
		TRect rect;
		for (y = 0; y < npwindow->height; y += 10) {
			for (x = 0; x < npwindow->width; x += 10) {
				TColor color;
				if (((x + y) / 10) & 1)
					color = pdata->fBackgroundColor;
				else
					color = pdata->fBackground2Color;
				if (color == SLIM_COLOR_TRANSPARENT)
					continue;
				TRect_SetXYWH(&rect, x + off_x, y + off_y, 10, 10);
				TRect_IntersectRect(&rect, in_r, &rect);
				if (!TRect_IsEmpty(&rect))
					APA_FillRect(instance, window, in_dc, &rect, color);
			}
		}
	} else {
		APA_FillRect(instance, window, in_dc, in_r, pdata->fBackgroundColor);
		off_x = 0;
		off_y = 0;
	}
	/* We use charset for DirectConnect for drawing text as well */
	charset = APA_ArchCharSet(instance);

	font_style.fFontSize = SLIM_FONT_SIZE_MEDIUM;
	font_style.fFontSizeAdjust = 0;
	font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
	font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
	font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
	font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;

	font = APA_FindFont(instance, slim_nil, &font_style, charset);
	smpAPA_DrawText(instance, window, in_dc, font, mes, slim_strlen(mes), charset, off_x, off_y, npwindow->width, npwindow->height, pdata->fForegroundColor);
	s = buf;
	s += slim_format_int(s, slimGetTickCount());
	smpAPA_DrawText(instance, window, in_dc, font, buf, s - buf, charset, off_x, off_y + 20, npwindow->width, npwindow->height - 20, pdata->fForegroundColor);
	s = buf;
	s += slim_format_cs(s, SLIM_T("(x, y) = ("));
	s += slim_format_int(s, pdata->fX);
	s += slim_format_cs(s, SLIM_T(","));
	s += slim_format_int(s, pdata->fY);
	s += slim_format_cs(s, SLIM_T(")"));
	smpAPA_DrawText(instance, window, in_dc, font, buf, s - buf, charset, off_x, off_y + 40, npwindow->width, npwindow->height - 40, pdata->fForegroundColor);
	APA_ForgetFont(instance, font);
}

#ifdef SLIM_CONFIG_DOM
static slim_int
smpNSPlugin_DispatchSimpleMouseDownEvent(NPP instance, slim_int in_x, slim_int in_y)
{
	/*
		Sample HTML:
		<embed	type = "application/x-simple-plugin"
				id = foo
				onsimplemousedown = "alert(this + ': ' + event.x + ', ' + event.y);">
	*/
	TSimplePData *pdata = instance->pdata;
	slim_char buf[11 * 2 + 3 + 3 + 1], *s;

	/* javascript object literal: {x:%d, y:%d} */
	s = &buf[0];
	s += slim_format_ss(s, SLIM_T("{x:"), 3);
	s += slim_format_int(s, in_x);
	s += slim_format_ss(s, SLIM_T(",y:"), 3);
	s += slim_format_int(s, in_y);
	s += slim_format_ss(s, SLIM_T("}"), 1);
	return APA_DispatchEvent(instance, &pdata->fSimpleMouseDownEventListener, &buf[0], s - &buf[0]);
}
#endif

static int16
smpNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TSimplePData *pdata;
	TRect r;
	NPWindow *npwindow;

	pdata = instance->pdata;
	npwindow = pdata->fNPWindow;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
		smpNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
		break;
	case SLIM_EVENT_MOUSEDOWN:
		pdata->fX = aws_event->fX;
		pdata->fY = aws_event->fY;

		if (!npwindow || !npwindow->window)
			break;
		TRect_SetXYWH(&r, 0, 0, npwindow->width, npwindow->height);
		pdata->fMessage = SLIM_T("mousedown");
		APA_InvalRect(instance, pdata->fNPWindow->window, &r);
		APA_UpdateWindow(instance, pdata->fNPWindow->window);
		if (pdata->fStream) {
			NPN_DestroyStream(instance, pdata->fStream, NPRES_USER_BREAK);
			pdata->fStream = slim_nil;
		}
#ifdef SLIM_CONFIG_DOM
		smpNSPlugin_DispatchSimpleMouseDownEvent(instance, aws_event->fX, aws_event->fY);
#endif
		break;
	case SLIM_EVENT_KEYPRESS:
		SLIM_DP(("x-simple-plugin handle keypress: %x", aws_event->fKeyChar));
		switch(aws_event->fKeyCode){
		case SLIM_VK_G:
			NPN_GetURL(instance, "http://www.google.co.jp", "_self");
			break;
		case SLIM_VK_H:
			NPN_GetURL(instance, "http://www.google.co.jp", NULL);
			break;
		case SLIM_VK_P:
			NPN_PostURL(instance, "http://www.google.co.jp", "_self", 0, "", 0);
			break;
		case SLIM_VK_O:
			NPN_PostURL(instance, "http://www.google.co.jp", NULL, 0, "", 0);
			break;
		case SLIM_VK_C:
			pdata->fCursorShape++;
			if (pdata->fCursorShape >= SLIM_CURSOR_SHAPE_enums)
				pdata->fCursorShape = SLIM_CURSOR_SHAPE_DEFAULT;
			APA_SetCursorShape(instance, pdata->fCursorShape, (slim_opaque)slim_nil);
			break;
		}
		break;
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_DOM
static slim_int
smpNDCMethod_foo(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TString str;
	TStringFormatCookie cookie;
	slim_int i;

	SLIM_DP(("simple plugin's %s() is called. %s/%s", in_info->fMethodName, in_obj->fUserData, in_info->fUserData));
	str = String_NewSS(slim_nil, 0);
	if (!str)
		return SLIM_E_NOMEM;
	TString_ContinueFormat(str, &cookie, 0);
	for(i = 0; i < in_argc; i++) {
		if (!TString_FormatCS(str, &cookie, in_argv[i]))
			goto memory_error;
	}
	TString_EndFormat(str, &cookie);
	out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_result->uString.fString = str;
	return SLIM_E_OK;

memory_error:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_E_NOMEM;
}

/* */

static slim_int
smpNDCGetter_value(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	slim_int number;

	SLIM_DP(("simple plugin %s's getter is called.", in_info->fPropName));

	number = (slim_int)in_obj->fUserData;
	out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_value->uInt.fInt = number;
	return SLIM_E_OK;
}

static slim_int
smpNDCSetter_value(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	SLIM_DP(("simple plugin %s's setter is called.", in_info->fPropName));
	SLIM_DP(("%s", in_value));
	return SLIM_E_OK;
}

static slim_int
smpNDCMethod_newobject(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNDCObjectInfo object;
	TNDCPropInfo prop[1];
	slim_int number;

	SLIM_DP(("simple plugin's %s() is called. %s/%s", in_info->fMethodName, in_obj->fUserData, in_info->fUserData));

	if (in_argc > 0)
		number = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
	else
		number = 0;

	slim_memset(prop, 0, sizeof(prop));
	prop[0].fPropName = SLIM_T("value");
	prop[0].fGetterProc = smpNDCGetter_value;
	prop[0].fSetterProc = smpNDCSetter_value;
	slim_memset(&object, 0, sizeof(object));
	object.fProps = SLIM_ARRAYSIZE(prop);
	object.fPropList = prop;
	object.fUserData = (slim_opaque)number;
	return APA_NewNDCObject(instance, &object, out_result);
}

/* sampleEval */

static slim_int
smpNDCMethod_sampleEval(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TString str;

	SLIM_DP(("simple plugin's %s() is called. %s/%s", in_info->fMethodName, in_obj->fUserData, in_info->fUserData));
	str = String_NewCS(SLIM_T("[{name:'HTML', url:'http://www.w3.org/TR/html4/', toString:function() {return this.name + ':' + this.url}},"
							   "{name:'DOM', url:'http://www.w3.org/TR/DOM-Level-3-Core/', toString:function() {return this.name + ':' + this.url}}]"));
	if (!str)
		return SLIM_E_NOMEM;
	out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
	out_result->uEval.fEval = str;
	return SLIM_E_OK;
}

static slim_int
smpNDCMethod_setSize(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int width, height;

	if (in_argc >= 2) {
		width = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
		height = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);
		APA_SetStyleSize(instance, APA_STYLE_PX, width, APA_STYLE_PX, height);
	}
	out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

static slim_int
smpNDCGetter_bar(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	TString str;

	SLIM_DP(("simple plugin %s's getter is called. %s/%s", in_info->fPropName, in_obj->fUserData, in_info->fUserData));

	str = String_NewCS(SLIM_T("Hello wired."));
	if (!str)
		return SLIM_E_NOMEM;
	out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_value->uString.fString = str;
	return SLIM_E_OK;
}

static slim_int
smpNDCSetter_bar(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	SLIM_DP(("simple plugin %s's setter is called. %s/%s", in_info->fPropName, in_obj->fUserData, in_info->fUserData));
	SLIM_DP(("%s", in_value));
	return SLIM_E_OK;
}

static slim_int
smpNDCGetter_baz(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	SLIM_DP(("simple plugin %s's getter is called", in_info->fPropName));

	out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_value->uInt.fInt = slimGetTickCount();
	return SLIM_E_OK;
}

static slim_int
smpNDCSetter_baz(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	SLIM_DP(("simple plugin %s's setter is called", in_info->fPropName));
	SLIM_DP(("%s", in_value));
	return SLIM_E_OK;
}
#endif

static NPError
smpNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
	TNDCObjectInfo object;
	TNDCMethodInfo method[4];
	TNDCPropInfo prop[2];

    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(method, 0, sizeof(method));
		method[0].fMethodName = SLIM_T("foo");
		method[0].fMethodProc = smpNDCMethod_foo;
		method[0].fUserData = (slim_opaque)SLIM_T("method foo");
#ifdef SLIM_CONFIG_LOOM
		method[0].fCallProcArray = Simple__method__foo__ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif
		method[1].fMethodName = SLIM_T("newobject");
		method[1].fMethodProc = smpNDCMethod_newobject;
		method[1].fUserData = (slim_opaque)SLIM_T("method newobject");
#ifdef SLIM_CONFIG_LOOM
		method[1].fCallProcArray = Simple__method__newobject__ProcArray;
		method[1].fConstructProcArray = slim_nil;
#endif
		method[2].fMethodName = SLIM_T("sampleEval");
		method[2].fMethodProc = smpNDCMethod_sampleEval;
		method[2].fUserData = (slim_opaque)SLIM_T("method sampleEval");
#ifdef SLIM_CONFIG_LOOM
		method[2].fCallProcArray = Simple__method__sampleEval__ProcArray;
		method[2].fConstructProcArray = slim_nil;
#endif
		method[3].fMethodName = SLIM_T("setSize");
		method[3].fMethodProc = smpNDCMethod_setSize;
		method[3].fUserData = (slim_opaque)SLIM_T("method setSize");
#ifdef SLIM_CONFIG_LOOM
		method[3].fCallProcArray = Simple__method__setSize__ProcArray;
		method[3].fConstructProcArray = slim_nil;
#endif
		slim_memset(prop, 0, sizeof(prop));
		prop[0].fPropName = SLIM_T("bar");
		prop[0].fGetterProc = smpNDCGetter_bar;
		prop[0].fSetterProc = smpNDCSetter_bar;
		prop[0].fUserData = (slim_opaque)SLIM_T("prop bar");
		prop[1].fPropName = SLIM_T("baz");
		prop[1].fGetterProc = smpNDCGetter_baz;
		prop[1].fSetterProc = smpNDCSetter_baz;
		prop[1].fUserData = (slim_opaque)SLIM_T("prop baz");
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps = SLIM_ARRAYSIZE(prop);
		object.fPropList = prop;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;

    return err;
}

/* register class */

static slim_bool
TNSPlugin_InitializeSimpleClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NPError err;
	err = smpNPP_Initialize();
	return (err == NPERR_NO_ERROR);
}

static void
TNSPlugin_FinalizeSimpleClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	smpNPP_Shutdown();
}

slim_bool
TNSPlugin_RegisterSimpleClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeSimpleClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeSimpleClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0; /* Ugh!: ??? */
	plugin_class.fNPPFuncs.newp = smpNPP_New;
	plugin_class.fNPPFuncs.destroy = smpNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = smpNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = smpNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = smpNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = smpNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = smpNPP_WriteReady;
	plugin_class.fNPPFuncs.write = smpNPP_Write;
	plugin_class.fNPPFuncs.event = smpNPP_HandleEvent;
	plugin_class.fNPPFuncs.getvalue = smpNPP_GetValue;

	plugin_class.fName = String_NewCS(SLIM_T("simple plugin name"));
	plugin_class.fDescription = String_NewCS(SLIM_T("simple plugin description"));
	plugin_class.fMIMEType = String_NewCS(SLIM_T("application/x-simple-plugin"));
	plugin_class.fSuffixes = String_NewCS(SLIM_T("smp, smp2")); /* delimit by spaces or a comma. */
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("simple plugin file (*.smp)"));
	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);
	return slim_false;
}
