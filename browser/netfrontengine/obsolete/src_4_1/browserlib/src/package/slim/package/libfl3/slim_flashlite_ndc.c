
/*
	slim_flashlite_ndc.c
	Copyright(c) 2005-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/www/nsplugin.h>
#include <slim/www/npglue.h>

#include <slim/package/fl3/flapi.h>
#include <slim/package/fl3/slimfl.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE
#ifdef SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT
#ifdef SLIM_CONFIG_DOM

static void *
FlashLite_Allocator_Malloc(AMP_AllocatorContext *in_ctx, size_t in_size)
{
	return NPN_MemAlloc(in_size);
}

static void FlashLite_Allocator_Free(AMP_AllocatorContext *in_ctx, void *in_ptr)
{
	NPN_MemFree(in_ptr);
}

static void
FlashLite_InitializeAllocatorWrapper(struct FI_AllocatorWrapper *in_wrapper)
{
	in_wrapper->pContext = slim_nil;
	in_wrapper->pMemAllocator = FlashLite_Allocator_Malloc;
	in_wrapper->pMemDeallocator = FlashLite_Allocator_Free;
}

static slim_char *
FlashLite_ConvertToUTF8(NPP instance, slim_char *in_str, slim_int in_len)
{
	TBrowserPane	*pane;
	slim_int		pane_charset;
	slim_split_ss	ss;
	slim_int		dst_len;
	slim_char		*buf;

	pane = APA_BrowserPane(instance);
	pane_charset = TBrowserPane_CurrentCharSet(pane);

	SLIM_SPLIT_SS_SET(ss, in_str, in_len);
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UTF_8, pane_charset);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, SLIM_CHARSET_UTF_8, pane_charset);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}

	return buf;
}

static slim_char *
FlashLite_ConvertFromUTF8(NPP instance, slim_char *in_str, slim_int in_len)
{
	TBrowserPane	*pane;
	slim_int		pane_charset;
	slim_split_ss	ss;
	slim_int		dst_len;
	slim_char		*buf;

	pane = APA_BrowserPane(instance);
	pane_charset = TBrowserPane_CurrentCharSet(pane);

	SLIM_SPLIT_SS_SET(ss, in_str, in_len);
	dst_len = CharSet_Convert(slim_nil, &ss, pane_charset, SLIM_CHARSET_UTF_8);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, pane_charset, SLIM_CHARSET_UTF_8);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}

	return buf;
}

static slim_char *
FlashLite_ConvertArchToUTF8(NPP instance, slim_char *in_str, slim_int in_len)
{
	slim_split_ss	ss;
	slim_int		dst_len;
	slim_char		*buf;

	SLIM_SPLIT_SS_SET(ss, in_str, in_len);
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_CHARSET_UTF_8, SLIM_FLASHLITE_ARCH_CHARSET);
	buf = NPN_MemAlloc(dst_len + 1);
	if (!buf) {
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(buf, &ss, SLIM_CHARSET_UTF_8, SLIM_FLASHLITE_ARCH_CHARSET);
		buf[dst_len] = 0;
	} else {
		buf[0] = 0;
	}

	return buf;
}

static slim_bool
FlashLite_InitializeBrowserInfo(NPP instance, struct FI_BrowserURLInfo *url_info)
{
	TURLString		base_url;
	slim_char		*url;
	base_url = APA_BaseURL(instance);

	url = FlashLite_ConvertArchToUTF8(instance, TURLString_Lock(base_url), TURLString_Length(base_url));
	TURLString_Unlock(base_url);
	if (!url) {
		goto error_exit;
	}
	
	url_info->pURLIn = (const char *)url;
	url_info->pageAccessType = 0; /*kPageUrlNormal;*/
	url_info->bIsTrusted = 0;
	return slim_true;

error_exit:
	url_info->pURLIn = slim_nil;
	return slim_false;
}

static void
FlashLite_FinalizeBrowserInfo(NPP instance, struct FI_BrowserURLInfo *url_info)
{
	if (url_info->pURLIn) {
		NPN_MemFree((slim_char *)url_info->pURLIn);
		url_info->pURLIn = slim_nil;
	}
}

void
FlashLite_SetContainerSecurityContext(NPP instance)
{
	struct FI_BrowserURLInfo url_info;
	TFlashObject	*object;

	object = NPP_FlashObject(instance);
	if (!object) {
		return;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return;
	}
	flFI_SetContainerSecurityContext(object, &url_info);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);
}

static slim_bool
FlashLite_CanAccessMovie(NPP instance)
{
	TFlashObject	*object;
	struct FI_BrowserURLInfo url_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		return slim_false;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return slim_false;
	}
	if (!flFI_CanContainerAccessMovie(object, &url_info, SLIM_FLASHLITE_CONFIG_ALLOW_LOCAL_UNTRUSTED)) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return slim_false;
	}
	FlashLite_FinalizeBrowserInfo(instance, &url_info);
	return slim_true;
}

static slim_int
FlashLite_ThrowError(TNDCValue *out_result)
{
	TString str;
	str = String_NewCS(SLIM_T("throw \"ERROR\";"));
	if (!str) {
		return SLIM_E_NOMEM;
	}
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_EVAL;
	out_result->uEval.fEval = str;
	return SLIM_E_OK;
}

static slim_int
flNDCMethod_Play(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int oldstate;

	if (!FlashLite_CanAccessMovie(instance)) {
		return FlashLite_ThrowError(out_result);
	}
	if (in_argc == 0) {
		TFlashLitePlugin_Play(instance, &oldstate);
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
		return SLIM_E_OK;
	}
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_StopPlay(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int oldstate;

	if (!FlashLite_CanAccessMovie(instance)) {
		return FlashLite_ThrowError(out_result);
	}
	if (in_argc == 0) {
		TFlashLitePlugin_Pause(instance, &oldstate);
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
		return SLIM_E_OK;
	}
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_IsPlaying(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	unsigned short is_play;

	if (in_argc != 0) {
		return FlashLite_ThrowError(out_result);
	}

	is_play = TFlashLitePlugin_FIIsPlaying(instance);
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_BOOL;
	out_result->uBool.fBool = is_play ? TRUE : FALSE;
	return SLIM_E_OK;
}

static slim_int
flNDCMethod_TotalFrames(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	unsigned short nFrame;

	if (in_argc != 0) {
		return FlashLite_ThrowError(out_result);
	}
	nFrame = TFlashLitePlugin_FINumberOfFrames(instance);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_result->uInt.fInt = (int)nFrame;
	return SLIM_E_OK;
}

static slim_int
flNDCMethod_Rewind(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int	oldstate;
	slim_bool	success = slim_false;

	if (!FlashLite_CanAccessMovie(instance)) {
		return FlashLite_ThrowError(out_result);
	}
	if (in_argc == 0) {
		if (TFlashLitePlugin_Destroy(instance, &oldstate)) {
			if (TFlashLitePlugin_Restore(instance, &oldstate)) {
				if (TFlashLitePlugin_Pause(instance, &oldstate)) {
					success = slim_true;
				}
			}
		}
	}
	if (!success) {
		return FlashLite_ThrowError(out_result);
	}

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

slim_bool
FlashLite_SetZoom(NPP instance, slim_int in_zoom)
{
	TFlashLitePData *pdata;
	TFlashObject	*object;
	slim_int		scale;
	long			cx, cy;
	NPWindow		*window;
	slim_int		w, h;
	slim_double		factor;

	window = NPP_NPWindow(instance);
	if (!window) {
		return slim_false;
	}
	object = NPP_FlashObject(instance);
	if (!object) {
		return slim_false;
	}
	pdata = NPP2PData(instance);

	flFI_ResetTransform(object);

	if (in_zoom == 0) {
		PData_SetZoomFactor(pdata, 1.0);
	} else {
		factor = PData_ZoomFactor(pdata);
		factor *= 100.0 / in_zoom;
		if ((slim_int)factor >= 32) {
			factor = 32; /* 32 seems to be the max value */
		} else if ((slim_int)factor < 1) {
			factor = 1;
		}
		PData_SetZoomFactor(pdata, factor);
		scale = (long)(factor * 65536);
		w = window->width / 2;
		h = window->height / 2;
		if (w & 1) {
			w--;
		}
		if (h & 1) {
			h--;
		}
		cx = (long)(window->x + w) << 16;
		cy = (long)(window->y + h) << 16;
		flFI_Scale(object, scale, cx, cy);
	}
	return slim_true;
}

static slim_int
flNDCMethod_Zoom(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	slim_int		zoom;

	if (!FlashLite_CanAccessMovie(instance)) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}

	zoom = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
	if (!FlashLite_SetZoom(instance, zoom)) {
		goto error_exit;
	}

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_Pan(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_int		mode;
	long			dx, dy;
	NPWindow		*window;

	if (!FlashLite_CanAccessMovie(instance)) {
		goto error_exit;
	}
	if (in_argc != 3) {
		goto error_exit;
	}
	window = NPP_NPWindow(instance);
	if (!window) {
		goto error_exit;
	}
	
	object = NPP_FlashObject(instance); /* NULL check is already done */
	mode = slim_ss_atoi(in_argv[2], slim_strlen(in_argv[2]), slim_nil, slim_nil);
	if (mode == 0) {
		dx = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil) << 16;
		dy = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil) << 16;
		flFI_Translate(object, -dx, -dy);
	} else if (mode == 1) {
		dx = (slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil) * (slim_int)window->width / 100) << 16;
		dy = (slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil) * (slim_int)window->height / 100) << 16;
		flFI_Translate(object, -dx, -dy);
	} 

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_PercentLoaded(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashLitePData *pdata;
	slim_int		loaded;

	pdata = NPP2PData(instance);
	if (PData_RootContentLoaded(pdata)) {
		loaded = 100;
	} else {
		loaded = 0;
	}
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_result->uInt.fInt = loaded;
	return SLIM_E_OK;
}

static slim_int
flNDCMethod_FlashVersion(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	const char		*version;
	slim_split_ss	ss[2];
	slim_int		major, minor;

	if (in_argc != 0) {
		return FlashLite_ThrowError(out_result);
	}

	version = flFI_GetVersion();

	SLIM_SPLIT_SS_SET(ss[0], (slim_char *)version, slim_strlen((slim_char *)version));
	if (!slim_splboth_char(ss, SLIM_C(','))) {
		goto error_exit;
	}
	major = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
	if (!slim_splboth_char(ss, SLIM_C(','))) {
		goto error_exit;
	}
	minor = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
	
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_INT;
	out_result->uInt.fInt = (major << 16) + minor;
	return SLIM_E_OK;

error_exit:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

static slim_int
flNDCMethod_TCurrentFrame(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0;
	slim_int		frame;
	struct FI_BrowserURLInfo url_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}

	frame = flFI_TCurrentFrame(object, (const char *)argv0, &url_info);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	if (frame >= 0) {
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_INT;
		out_result->uInt.fInt = frame;
		return SLIM_E_OK;
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_TCurrentLabel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*label, *argv0;
	struct FI_BrowserURLInfo url_info;
	struct FI_AllocatorWrapper wrapper;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	FlashLite_InitializeAllocatorWrapper(&wrapper);

	label = (slim_char *)flFI_TCurrentLabel(object, (const char *)argv0, &url_info, &wrapper);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	if (label) {
		TString str;
		str = String_NewCS(label);
		NPN_MemFree(label);
		if (!str) {
			return SLIM_E_NOMEM;
		}
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = str;
		return SLIM_E_OK;
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_TGetProperty(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *argv1;
	slim_char		*value;
	struct FI_BrowserURLInfo url_info;
	struct FI_AllocatorWrapper wrapper;
	struct FI_TargetPropertyInfo prop_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 2) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv1 = FlashLite_ConvertToUTF8(instance, in_argv[1], slim_strlen(in_argv[1]));
	if (!argv1) {
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	FlashLite_InitializeAllocatorWrapper(&wrapper);

	prop_info.pTargetIn = (const char *)argv0;
	prop_info.propertyId = slim_ss_atoi(argv1, slim_strlen(argv1), slim_nil, slim_nil);

	value = (slim_char *)flFI_TGetProperty(object, &prop_info, &url_info, &wrapper);
	NPN_MemFree(argv1);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	if (value) {
		TString str;
		str = String_NewCS(value);
		NPN_MemFree(value);
		if (!str) {
			return SLIM_E_NOMEM;
		}
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = str;
		return SLIM_E_OK;
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_TGetPropertyNum(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *argv1;
	slim_char		*value;
	struct FI_BrowserURLInfo url_info;
	struct FI_AllocatorWrapper wrapper;
	struct FI_TargetPropertyInfo prop_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 2) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv1 = FlashLite_ConvertToUTF8(instance, in_argv[1], slim_strlen(in_argv[1]));
	if (!argv1) {
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	FlashLite_InitializeAllocatorWrapper(&wrapper);

	prop_info.pTargetIn = (const char *)argv0;
	prop_info.propertyId = slim_ss_atoi(argv1, slim_strlen(argv1), slim_nil, slim_nil);

	value = (slim_char *)flFI_TGetProperty(object, &prop_info, &url_info, &wrapper);
	NPN_MemFree(argv1);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	if (value) {
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_INT;
		out_result->uInt.fInt = slim_ss_atoi(value, slim_strlen(value), slim_nil, slim_nil);
		NPN_MemFree(value);
		return SLIM_E_OK;
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_TSetProperty(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *argv1, *argv2;
	struct FI_BrowserURLInfo url_info;
	struct FI_TargetPropertyInfo prop_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 3) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv1 = FlashLite_ConvertToUTF8(instance, in_argv[1], slim_strlen(in_argv[1]));
	if (!argv1) {
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv2 = FlashLite_ConvertToUTF8(instance, in_argv[2], slim_strlen(in_argv[2]));
	if (!argv2) {
		NPN_MemFree(argv1);
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}

	prop_info.pTargetIn = (const char *)argv0;
	prop_info.propertyId = slim_ss_atoi(argv1, slim_strlen(argv1), slim_nil, slim_nil);

	flFI_TSetProperty(object, &prop_info, &url_info, (const char *)argv2);
	NPN_MemFree(argv2);
	NPN_MemFree(argv1);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_GetVariable(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *value, *value2;
	struct FI_BrowserURLInfo url_info;
	struct FI_AllocatorWrapper wrapper;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	FlashLite_InitializeAllocatorWrapper(&wrapper);

	value = flFI_GetVariable2(object, (const char *)argv0, &url_info, &wrapper);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	if (value) {
		value2 = FlashLite_ConvertFromUTF8(instance, value, slim_strlen(value));
		NPN_MemFree(value);
		if (value2) {
			TString str;
			str = String_NewCS(value2);
			NPN_MemFree(value2);
			if (!str) {
				return SLIM_E_NOMEM;
			}
			out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
			out_result->uString.fString = str;
			return SLIM_E_OK;
		} else {
			return SLIM_E_NOMEM;
		}
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_SetVariable(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *argv1;
	struct FI_BrowserURLInfo url_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 2) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv1 = FlashLite_ConvertToUTF8(instance, in_argv[1], slim_strlen(in_argv[1]));
	if (!argv1) {
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}

	flFI_SetVariable2(object, (const char *)argv0, (const char *)argv1, &url_info);
	NPN_MemFree(argv1);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_LoadMovie(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *argv1;
	slim_int		layer;
	struct FI_BrowserURLInfo url_info;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}
	if (in_argc != 2) {
		goto error_exit;
	}
	if (!FlashLite_InitializeBrowserInfo(instance, &url_info)) {
		return SLIM_E_NOMEM;
	}

	/* Adobe checks at here */
	if (!flFI_CanContainerAccessMovie(object, &url_info, SLIM_FLASHLITE_CONFIG_ALLOW_LOCAL_UNTRUSTED)) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		goto error_exit;
	}

	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}
	argv1 = FlashLite_ConvertToUTF8(instance, in_argv[1], slim_strlen(in_argv[1]));
	if (!argv1) {
		NPN_MemFree(argv0);
		FlashLite_FinalizeBrowserInfo(instance, &url_info);
		return SLIM_E_NOMEM;
	}

	layer = slim_ss_atoi(argv0, slim_strlen(argv0), slim_nil, slim_nil);

	flFI_LoadLayer(object, (const char *)argv1, layer, &url_info);
	NPN_MemFree(argv1);
	NPN_MemFree(argv0);
	FlashLite_FinalizeBrowserInfo(instance, &url_info);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

void FlashLite_DoPlayProc(NPP instance);

static slim_int
flNDCMethod_CallFunction(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0, *value;
	int				i;
	struct FI_AllocatorWrapper wrapper;

	if (!FlashLite_CanAccessMovie(instance)) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}
	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		return SLIM_E_NOMEM;
	}
	FlashLite_InitializeAllocatorWrapper(&wrapper);

	object = NPP_FlashObject(instance); /* NULL check is already done */
	value = flFI_CallFunction(object, (const char *)argv0, slim_nil);

	for (i=0; i<5; i++) {
		FlashLite_DoPlayProc(instance);
	}

	value = flFI_CallFunction(object, slim_nil, &wrapper);
	NPN_MemFree(argv0);

	if (value) {
		TString str;
		str = String_NewCS(value);
		NPN_MemFree(value);
		if (!str) {
			return SLIM_E_NOMEM;
		}
		out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = str;
		return SLIM_E_OK;
	}

error_exit:
	return FlashLite_ThrowError(out_result);
}

static slim_int
flNDCMethod_SetReturnValue(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TFlashObject	*object;
	slim_char		*argv0;

	if (!FlashLite_CanAccessMovie(instance)) {
		goto error_exit;
	}
	if (in_argc != 1) {
		goto error_exit;
	}
	argv0 = FlashLite_ConvertToUTF8(instance, in_argv[0], slim_strlen(in_argv[0]));
	if (!argv0) {
		return SLIM_E_NOMEM;
	}

	object = NPP_FlashObject(instance); /* NULL check is already done */
	flFI_SetReturnValueFromContainer(object, (const char *)argv0);
	NPN_MemFree(argv0);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;

error_exit:
	return FlashLite_ThrowError(out_result);
}

slim_int 
flNDCGetter_BackgroundColor(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	TFlashObject	*object;
	struct FI_Color	color;
	slim_int		result;
	slim_char		ccode[8];
	TString			str;
	static const slim_char * const hex = SLIM_T("0123456789ABCDEF");

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}

	result = flFI_GetBackgroundColor(object, &color);
	if (!result) {
		goto error_exit;
	}

	ccode[0] = SLIM_C('#');
	ccode[1] = hex[color.red / 16];
	ccode[2] = hex[color.red % 16];
	ccode[3] = hex[color.green / 16];
	ccode[4] = hex[color.green % 16];
	ccode[5] = hex[color.blue / 16];
	ccode[6] = hex[color.blue % 16];
	ccode[7] = 0;

	str = String_NewCS(ccode);
	if (!str) {
		return SLIM_E_NOMEM;
	}

	out_value->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_value->uString.fString = str;
	return SLIM_E_OK;

error_exit:
	out_value->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

static slim_int
FlashLite_ParseColor(slim_char *in_value, TColor *out_color)
{
	int	i;
	int len;

	len = slim_strlen(in_value);

	if (in_value[0] == '#') {
		if (len != 7) {
			return SLIM_E_GENERIC;
		}
		for (i = 1; i < len; i++) {
			if (!slim_ishex(in_value[i])) {
				return SLIM_E_GENERIC;
			}
		}
		*out_color = (TColor)slim_ss_strtoui(in_value + 1, 6, slim_nil, slim_nil, 16);
	} else {
#ifdef SLIM_FLASHLITE_CONFIG_INVALID_BGCOLOR_NOHASH
		return SLIM_E_GENERIC;
#else
		if (len != 6) {
			return SLIM_E_GENERIC;
		}
		for (i = 0; i < len; i++) {
			if (!slim_ishex(in_value[i])) {
				return SLIM_E_GENERIC;
			}
		}
		*out_color = (TColor)slim_ss_strtoui(in_value, 6, slim_nil, slim_nil, 16);
#endif
	}
	return SLIM_E_OK;
}

static slim_int
flNDCSetter_BackgroundColor(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	TFlashLitePData *pdata;
	TFlashObject	*object;
	THTMLColorInfo	*colorinfo;
	TColor			color;

	object = NPP_FlashObject(instance);
	if (!object) {
		return SLIM_E_OK;
	}
	pdata = NPP2PData(instance);

	colorinfo = HTMLColorInfo_FindSS(in_value, slim_strlen(in_value));
	if (colorinfo) {
		color = colorinfo->fColor;
		TFlashLitePlugin_FISetBackgroundColor(instance, color);
		PData_SetBgColor(pdata, color);
	} else {
		if (FlashLite_ParseColor(in_value, &color) == SLIM_E_OK) {
			TFlashLitePlugin_FISetBackgroundColor(instance, color);
			PData_SetBgColor(pdata, color);
		}
	}
	return SLIM_E_OK;
}

slim_int 
flNDCGetter_AllowScriptAccess(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	TFlashObject	*object;
	slim_int		access_level;
	TString			str;

	object = NPP_FlashObject(instance);
	if (!object) {
		goto error_exit;
	}

	access_level = flFI_GetScriptAccess(object);
	switch (access_level) {
	case 0:
		str = String_NewCS(SLIM_T("Always"));
		break;
	case 1:
		str = String_NewCS(SLIM_T("Never"));
		break;
	case 2:
		str = String_NewCS(SLIM_T("SameDomain"));
		break;
	default:
		goto error_exit;
	}

	if (!str) {
		goto error_exit;
	}

	out_value->uCommon.fType = SLIM_NDC_VALUE_TYPE_STRING;
	out_value->uString.fString = str;
	return SLIM_E_OK;

error_exit:
	out_value->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

static slim_int
flNDCSetter_AllowScriptAccess(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, slim_char *in_value)
{
	TFlashObject	*object;
	slim_int		access_level;

	object = NPP_FlashObject(instance);
	if (!object) {
		return SLIM_E_OK;
	}

	if (!slim_strcmp_nocase(in_value, SLIM_T("Always"))) {
		access_level = 0;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("Never"))) {
		access_level = 1;
	} else if (!slim_strcmp_nocase(in_value, SLIM_T("SameDomain"))) {
		access_level = 2;
	} else {
		return SLIM_E_OK;
	}

	flFI_SetScriptAccess(object, access_level);
	return SLIM_E_OK;
}

SLIM_PRIVATE SLIM_ROM TNDCMethodInfo cSlim_flMethod[] = {
	{ SLIM_T("Play"), flNDCMethod_Play, slim_nil },
	{ SLIM_T("StopPlay"), flNDCMethod_StopPlay, slim_nil },
	{ SLIM_T("IsPlaying"), flNDCMethod_IsPlaying, slim_nil },
	{ SLIM_T("TotalFrames"), flNDCMethod_TotalFrames, slim_nil },
	{ SLIM_T("Rewind"), flNDCMethod_Rewind, slim_nil },
	{ SLIM_T("Zoom"), flNDCMethod_Zoom, slim_nil },
	{ SLIM_T("Pan"), flNDCMethod_Pan, slim_nil },
	{ SLIM_T("PercentLoaded"), flNDCMethod_PercentLoaded, slim_nil },
	{ SLIM_T("FlashVersion"), flNDCMethod_FlashVersion, slim_nil },
	{ SLIM_T("TCurrentFrame"), flNDCMethod_TCurrentFrame, slim_nil },
	{ SLIM_T("TCurrentLabel"), flNDCMethod_TCurrentLabel, slim_nil },
	{ SLIM_T("TGetProperty"), flNDCMethod_TGetProperty, slim_nil },
	{ SLIM_T("TGetPropertyNum"), flNDCMethod_TGetPropertyNum, slim_nil },
	{ SLIM_T("TSetProperty"), flNDCMethod_TSetProperty, slim_nil },
	{ SLIM_T("TSetPropertyNum"), flNDCMethod_TSetProperty, slim_nil },
	{ SLIM_T("GetVariable"), flNDCMethod_GetVariable, slim_nil },
	{ SLIM_T("SetVariable"), flNDCMethod_SetVariable, slim_nil },
	{ SLIM_T("LoadMovie"), flNDCMethod_LoadMovie, slim_nil },
	{ SLIM_T("CallFunction"), flNDCMethod_CallFunction, slim_nil },
	{ SLIM_T("SetReturnValue"), flNDCMethod_SetReturnValue, slim_nil }
};

SLIM_PRIVATE SLIM_ROM TNDCPropInfo cSlim_flProp[] = {
	{ SLIM_T("BackgroundColor"), flNDCGetter_BackgroundColor, flNDCSetter_BackgroundColor, slim_nil },
	{ SLIM_T("AllowScriptAccess"), flNDCGetter_AllowScriptAccess, flNDCSetter_AllowScriptAccess, slim_nil }
};

#endif /* SLIM_CONFIG_DOM */

NPError
flNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;

#ifdef SLIM_CONFIG_DOM
    if (variable == NPPVpluginNF3DirectConnect) {
		TNDCObjectInfo object;
		TNDCMethodInfo method[SLIM_ARRAYSIZE(cSlim_flMethod)];
		TNDCPropInfo prop[SLIM_ARRAYSIZE(cSlim_flProp)];

		slim_memcpy(method, (void*)cSlim_flMethod, sizeof(method));
		slim_memcpy(prop, (void*)cSlim_flProp, sizeof(prop));
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps = SLIM_ARRAYSIZE(prop);
		object.fPropList = prop;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = NPN_RegisterNDCObject(instance, &object);
	}
#endif
	return err;
}

static TString
FlashLite_MakeJSString(slim_char *in_str)
{
	TString			jsstring;
	slim_split_ss	ss;
	slim_char		*utf_buf;
	slim_int		dst_len;

	SLIM_SPLIT_SS_SET(ss, in_str, slim_strlen(in_str));
	dst_len = CharSet_Convert(slim_nil, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_CHARSET_UTF_8);
	utf_buf = NPN_MemAlloc(dst_len + 2);
	if (!utf_buf) {
		return slim_nil;
	}
	if (dst_len > 0) {
		dst_len = CharSet_Convert(utf_buf, &ss, SLIM_FLASHLITE_UTF16_CHARSET, SLIM_CHARSET_UTF_8);
		utf_buf[dst_len] = 0;
		utf_buf[dst_len + 1] = 0;
	} else {
		utf_buf[0] = 0;
		utf_buf[1] = 0;
	}

	jsstring = FlashLite_EscapeUTF16StringForJS(utf_buf, slim_false);
	NPN_MemFree(utf_buf);
	return jsstring;
}

SLIM_API int
TFlashLitePlugin_SIEvalJS(struct MM_Object* pMMObj, const char* expression)
{
	NPP			instance;
	slim_int	err;
	TString		script, exp;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}
	if (APA_BrowserPref(instance)->fRunJavaScript == slim_false) {
		return 0;
	}

	script = String_NewCS(SLIM_T("javascript:"));
	if (!script) {
		return 0;
	}
	exp = FlashLite_MakeJSString((slim_char *)expression);
	if (!exp) {
		TString_Delete(script);
		return 0;
	}
	if (!TString_AppendTS(script, exp)) {
		TString_Delete(exp);
		TString_Delete(script);
		return 0;
	}
	TString_Delete(exp);

	err = NPN_GetURL(instance, (const char*)TString_Lock(script), (const char*)SLIM_T("_self"));
	TString_Unlock(script);
	TString_Delete(script);
	if (err == NPERR_NO_ERROR) {
		return 1;
	}
	return 0;
}

SLIM_API void *
TFlashLitePlugin_SIGetDomObjectId(struct MM_Object *pMMObj, struct FI_AllocatorWrapper * allocWrapper)
{
	NPP			instance;
	TString		id;
	slim_char	*ptr;
	slim_int	len;
	const		slim_char doc[] = "document.";

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return NULL;
	}
	id = NPP_ObjectId(instance);
	if (!id) {
		return NULL;
	}

	len = slim_strlen((slim_char *)doc);
	ptr = (slim_char *)allocWrapper->pMemAllocator(allocWrapper->pContext, TString_Length(id) + len + 1);
	slim_memcpy(ptr, (slim_char *)doc, len);
	slim_memcpy(ptr + len, TString_Lock(id), TString_Length(id) + 1);
	TString_Unlock(id);
	return ptr;
}

#endif/*SLIM_FLASHLITE_CONFIG_USE_DIRECT_CONNECT*/
#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif/*SLIM_CONFIG_USE_FLASHLITE*/
