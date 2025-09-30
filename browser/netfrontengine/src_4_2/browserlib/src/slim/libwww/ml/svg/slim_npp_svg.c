/*
	slim_npp_svg.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/ml/svg/svg.h>
#include <slim/www/ml/svg/svgplyr.h>
#include <slim/www/ml/svg/svgglue.h>
#include <slim/www/ml/svg/svgnpp.h>
#include <slim/private/www/ml/svg/svgnpp.h>

#ifdef  SLIM_CONFIG_USE_SVG

#ifdef SLIM_CONFIG_USE_NSPLUGIN
static slim_bool
APA_SVGIsDisplayed(NPP instance)
{
	TPageDepot* depot;
	TBrowserPane* pane;
	TNSPlugin_Instance* ndata;

	pane = NPN_BrowserPane(instance);
	depot = TBrowserPane_PageDepot(pane);
	ndata = NPP_NSPlugin_Instance(instance);

	return TPageDepot_IsNPInclDisplayed(depot, slim_pix_nil, ndata->fNPInstancePix, slim_nil);
}

/*
 *  TNFSVGPData implmentation
 */
static slim_int
NFSVGPData_Initialize(TNFSVGPDataClass* in_cls, TWWWPixelMapClassPool* in_pmclses, TContentClass* in_content_cls, TSVGTextDraw* in_draw)
{
	slim_int  err;

	err = NFSVGPlayer_Initialize(&(in_cls->fBase), in_pmclses, in_content_cls, in_draw);
	if (SLIM_E_OK != err) {
		return err;
	}

	return SLIM_E_OK;

}

static void
NFSVGPData_Finalize(TNFSVGPDataClass* in_cls)
{
	NFSVGPlayer_Finalize(&(in_cls->fBase));
}

#define TNFSVGPData_DebugLogTimeLeave(self) ((self)->fDebug.fTimeLeave = slimGetTickCount())
#define TNFSVGPData_DebugPrintPassedByLast(self) SLIM_DP(("[NFSVG Debug] passed by last: %d", (slimGetTickCount() - (self)->fDebug.fTimeLeave)))
#define TNFSVGPData_DebugLogTimeEnter(self) ((self)->fDebug.fTimeEnter = slimGetTickCount())
#define TNFSVGPData_DebugPrintPassedByEnter(self) SLIM_DP(("[NFSVG Debug] passed by enter: %d", (slimGetTickCount() - (self)->fDebug.fTimeEnter)))

static slim_int
TNFSVGPData_Initialize(TNFSVGPData* self, TNFSVGPDataClass* in_cls, slim_int in_pmtype)
{
	slim_bool ok;

	slim_memset(self, 0, sizeof(TNFSVGPData));
	ok = TNFSVGPlayer_Initialize(&self->fBase, &in_cls->fBase, in_pmtype);
	if (!ok) {
		return slim_false;
	}
	self->fExpire = SLIM_INT_MAX;

	return slim_true;
}

static void
TNFSVGPData_Finalize(TNFSVGPData* self)
{
	TNFSVGPlayer_Finalize(&(self->fBase));
}

static void svgNSPlugin_Progress(NPP instance);

static void
TNFSVGPData_SetTimer(TNFSVGPData *self, slim_int in_sleep)
{
	slim_int expire_tick;

	NPP instance = self->fNPP;
	expire_tick = in_sleep + slimGetTickCount();
	if (self->fExpire > expire_tick) {
		self->fExpire = expire_tick;
		APA_SetTimer(instance, in_sleep, svgNSPlugin_Progress);
	}
}

void
TNFSVGPData_SetURL(TNFSVGPlayer *base, TFixedString in_url, TFixedString in_target)
{
	TNFSVGPData *self = (TNFSVGPData *) base;
	NPP instance = self->fNPP;
	char *url, *target;

	url = (char *) TFixedString_Lock(in_url);
	target = in_target ? (char *) TFixedString_Lock(in_target) : "_self";
	NPN_GetURL(instance,  url, target);
	if (in_target) {
		TFixedString_Unlock(in_target);
	}
	TFixedString_Unlock(in_url);
}

void
TNFSVGPData_FocusNextOrScroll(TNFSVGPlayer *base)
{
	TRect focus_rect, window_rect;
	slim_pix focus = TNFSVGPlayer_NextFocus(base, TNFSVGPlayer_CurrentFocus(base));
	slim_bool scroll = slim_true;

	if (slim_pix_nil != focus) {
		slim_int w, h;
		TNFSVGPlayer_FocusBound(base, focus, &focus_rect);
		TNFSVGPlayer_WindowSize(base, &w, &h);
		TRect_SetXYWH(&window_rect, 0, 0, w, h);
		if (TRect_IntersectRect(&window_rect, &focus_rect, 0))
			scroll = slim_false;
	}

	if (scroll) {
		TNFSVGPlayer_Scroll(base, 0, 50);
	} else {
		TNFSVGPlayer_NavigateFocus(base, SLIM_NFSVG_NAV_NEXT);
		TNFSVGPlayer_ScrollToRect(base, &focus_rect);
	}
}

void
TNFSVGPData_FocusPrevOrScroll(TNFSVGPlayer *base)
{
	TRect focus_rect, window_rect;
	slim_pix focus = TNFSVGPlayer_PrevFocus(base, TNFSVGPlayer_CurrentFocus(base));
	slim_bool scroll = slim_true;

	if (slim_pix_nil != focus) {
		slim_int w, h;
		TNFSVGPlayer_FocusBound(base, focus, &focus_rect);
		TNFSVGPlayer_WindowSize(base, &w, &h);
		TRect_SetXYWH(&window_rect, 0, 0, w, h);
		if (TRect_IntersectRect(&window_rect, &focus_rect, 0))
			scroll = slim_false;
	}

	if (scroll) {
		TNFSVGPlayer_Scroll(base, 0, -50);
	} else {
		TNFSVGPlayer_NavigateFocus(base, SLIM_NFSVG_NAV_PREV);
		TNFSVGPlayer_ScrollToRect(base, &focus_rect);
	}
}


slim_int
TNFSVGPData_HandleUIEvent(TNFSVGPlayer *base, TSVGUIEvent* in_evt)
{
	slim_int iret;

	iret = TNFSVGPlayer_HandleUIEventBase(base, in_evt);
	if (SLIM_E_OK == iret) {
		return SLIM_E_OK;
	}

	switch (in_evt->fType) {
	case SLIM_EVENT_KEYPRESS:
		/* TODO: handle event */
		switch(TSVGUIEvent_KeyCode(in_evt)) {
		case SLIM_VK_I:
		case SLIM_VK_1:
		case SLIM_VK_NUMPAD1:
			TNFSVGPlayer_ScaleView(base, 80);
			break;
		case SLIM_VK_O:
		case SLIM_VK_3:
		case SLIM_VK_NUMPAD3:
			TNFSVGPlayer_ScaleView(base, 125);
			break;
		case SLIM_VK_R:
		case SLIM_VK_9:
		case SLIM_VK_NUMPAD9:
			TNFSVGPlayer_RotateView(base, 45);
			break;
		case SLIM_VK_L:
		case SLIM_VK_7:
		case SLIM_VK_NUMPAD7:
			TNFSVGPlayer_RotateView(base, -45);
			break;
		case SLIM_VK_5:
		case SLIM_VK_NUMPAD5:
		case SLIM_VK_0:
		case SLIM_VK_NUMPAD0:
			TNFSVGPlayer_ResetView(base);
			break;
		case SLIM_VK_UP:
		case SLIM_VK_2:
		case SLIM_VK_NUMPAD2:
			TNFSVGPData_FocusPrevOrScroll(base);
			break;
		case SLIM_VK_DOWN:
		case SLIM_VK_8:
		case SLIM_VK_NUMPAD8:
			TNFSVGPData_FocusNextOrScroll(base);
			break;
		case SLIM_VK_LEFT:
		case SLIM_VK_6:
		case SLIM_VK_NUMPAD6:
			TNFSVGPlayer_Scroll(base, -50, 0);
			break;
		case SLIM_VK_RIGHT:
		case SLIM_VK_4:
		case SLIM_VK_NUMPAD4:
			TNFSVGPlayer_Scroll(base, 50, 0);
			break;
		case SLIM_VK_TAB:
			TNFSVGPlayer_NavigateFocus(base, SLIM_NFSVG_NAV_NEXT);
			break;
		case SLIM_VK_P:
			TNFSVGPlayer_NavigateFocus(base, SLIM_NFSVG_NAV_PREV);
			break;
		default:
			break;
		}
	}
	return SLIM_E_OK;
}

static slim_int
NFSVGPData_EventFromAWSEvent(TAWSEvent* in_aws, TSVGUIEvent* out_svg)
{
	slim_int iret;

	switch (in_aws->fType) {
	case SLIM_EVENT_KEYPRESS:
		TSVGUIEvent_SetKeyPress(out_svg, in_aws->fKeyCode);
		iret = SLIM_E_OK;
		break;
	default:
		iret = SLIM_E_NOTFOUND;
		break;
	}

	return iret;
}

static slim_int
TNFSVGPData_PostKeyEvent(TNFSVGPData *self, TAWSEvent *in_event)
{
	slim_int iret;
	TSVGUIEvent evt;

	iret = NFSVGPData_EventFromAWSEvent(in_event, &evt);
	if (SLIM_E_OK == iret) {
		iret = TNFSVGPlayer_PostUIEvent(&self->fBase, &evt);
		TNFSVGPData_SetTimer(self, 0);
		return iret;
	} else {
		SLIM_DP(("[SVG] Can Not Find Appropriate SVG Event"));
		return SLIM_E_OK;
	}
}


/*
 * NDC bindings
 */
#ifdef SLIM_CONFIG_DOM

static void
slim_svg_setup_pdata(NPP in_npp, TNFSVGPData** out_pdata)
{
	*out_pdata = in_npp->pdata;
	SLIM_ASSERT(*out_pdata);
	(*out_pdata)->fNPP = in_npp;
}

SLIM_PRIVATE slim_int
NDCMethod_start(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_pause(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_seek(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);

	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_beginElementById(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	slim_char* s;
	slim_int   len;

	slim_svg_setup_pdata(instance, &pdata);
	if (1 != in_argc) { goto cleanup; }

	s   = in_argv[0];
	len = slim_strlen(in_argv[0]);
	TNFSVGPlayer_BeginElementById(&(pdata->fBase), s, len, 0);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_endElementById(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	slim_char* s;
	slim_int   len;

	slim_svg_setup_pdata(instance, &pdata);
	if (1 != in_argc) { goto cleanup; }

	s   = in_argv[0];
	len = slim_strlen(in_argv[0]);
	TNFSVGPlayer_EndElementById(&(pdata->fBase), s, len, 0);
	TNFSVGPData_SetTimer(pdata, 0);
	
 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_rotate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	slim_char* s;
	slim_int   len;
	slim_int   num;

	slim_svg_setup_pdata(instance, &pdata);
	if (1 != in_argc) { goto cleanup; }

	s   = in_argv[0];
	len = slim_strlen(in_argv[0]);
	num = slim_ss_atoi(s, len, slim_nil, slim_nil);

	TNFSVGPlayer_RotateView(&(pdata->fBase), num);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_scale(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	slim_char* s;
	slim_int   len, num;

	slim_svg_setup_pdata(instance, &pdata);
	if (1 != in_argc) { goto cleanup; }

	s   = in_argv[0];
	len = slim_strlen(in_argv[0]);
	num = slim_ss_atoi(s, len, slim_nil, slim_nil);

	TNFSVGPlayer_ScaleView(&(pdata->fBase), num);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_translate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	slim_char* s;
	slim_int   len;
	slim_int   x, y;

	slim_svg_setup_pdata(instance, &pdata);
	if (2 != in_argc) { goto cleanup; }

	s   = in_argv[0];
	len = slim_strlen(in_argv[0]);
	x   = slim_ss_atoi(s, len, slim_nil, slim_nil);
	s   = in_argv[1];
	len = slim_strlen(in_argv[1]);
	y   = slim_ss_atoi(s, len, slim_nil, slim_nil);

	TNFSVGPlayer_Scroll(&(pdata->fBase), x, y);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_identity(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);
	if (0 != in_argc) { goto cleanup; }

	TNFSVGPlayer_ResetView(&(pdata->fBase));
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_next(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);
	if (0 != in_argc) { goto cleanup; }

	TNFSVGPlayer_NavigateFocus(&(pdata->fBase), SLIM_NFSVG_NAV_NEXT);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_previous(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;

	slim_svg_setup_pdata(instance, &pdata);
	if (0 != in_argc) { goto cleanup; }

	TNFSVGPlayer_NavigateFocus(&(pdata->fBase), SLIM_NFSVG_NAV_PREV);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}

SLIM_PRIVATE slim_int
NDCMethod_activate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	TNFSVGPData *pdata;
	TSVGUIEvent evt;

	slim_svg_setup_pdata(instance, &pdata);
	if (0 != in_argc) { goto cleanup; }

	TSVGUIEvent_SetKeyPress(&evt, SLIM_VK_ENTER);
	TNFSVGPlayer_PostUIEvent(&(pdata->fBase), &evt);
	TNFSVGPData_SetTimer(pdata, 0);

 cleanup:
	out_result->uCommon.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
	return SLIM_E_OK;
}


#endif

/*
 * plug-in interfaces
 */
NPError
svgNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{

	NPError err = NPERR_GENERIC_ERROR;

#ifdef SLIM_CONFIG_USE_SMIL
	if(variable == NPNVNF3_SMIL_FINISH){
		slim_int *ptr;
		ptr = ret_value;
		*ptr = 0;
		err = NPERR_NO_ERROR;
	}
#endif

#ifdef SLIM_CONFIG_DOM
    if (variable == NPPVpluginNF3DirectConnect) {
		TNDCObjectInfo object;
		TNDCMethodInfo method[12];
#ifdef STB_PATCHES_216a
		slim_pix ndc;
#endif /* STB_PATCHES_216a */

		slim_memset(method, 0, sizeof(method));

		method[0].fMethodName = SLIM_T("start");
		method[0].fMethodProc = NDCMethod_start;
		method[0].fUserData = (slim_opaque)SLIM_T("method start");

		method[1].fMethodName = SLIM_T("pause");
		method[1].fMethodProc = NDCMethod_pause;
		method[1].fUserData = (slim_opaque)SLIM_T("method pause");

		method[2].fMethodName = SLIM_T("seek");
		method[2].fMethodProc = NDCMethod_seek;
		method[2].fUserData = (slim_opaque)SLIM_T("method seek");

		method[3].fMethodName = SLIM_T("beginElementById");
		method[3].fMethodProc = NDCMethod_beginElementById;
		method[3].fUserData = (slim_opaque)SLIM_T("method beginElementById");

		method[4].fMethodName = SLIM_T("endElementById");
		method[4].fMethodProc = NDCMethod_endElementById;
		method[4].fUserData = (slim_opaque)SLIM_T("method endElementById");

		method[5].fMethodName = SLIM_T("scale");
		method[5].fMethodProc = NDCMethod_scale;
		method[5].fUserData = (slim_opaque)SLIM_T("method scale");

		method[6].fMethodName = SLIM_T("rotate");
		method[6].fMethodProc = NDCMethod_rotate;
		method[6].fUserData = (slim_opaque)SLIM_T("method rotate");

		method[7].fMethodName = SLIM_T("translate");
		method[7].fMethodProc = NDCMethod_translate;
		method[7].fUserData = (slim_opaque)SLIM_T("method translate");

		method[8].fMethodName = SLIM_T("identity");
		method[8].fMethodProc = NDCMethod_identity;
		method[8].fUserData = (slim_opaque)SLIM_T("method identity");

		method[9].fMethodName = SLIM_T("next");
		method[9].fMethodProc = NDCMethod_next;
		method[9].fUserData = (slim_opaque)SLIM_T("method next");

		method[10].fMethodName = SLIM_T("previous");
		method[10].fMethodProc = NDCMethod_previous;
		method[10].fUserData = (slim_opaque)SLIM_T("method previous");

		method[11].fMethodName = SLIM_T("activate");
		method[11].fMethodProc = NDCMethod_activate;
		method[11].fUserData = (slim_opaque)SLIM_T("method activate");


		slim_memset(&object, 0, sizeof(object));
		object.fMethods = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
#ifdef STB_PATCHES_216a
		err = NPN_RegisterNDCObject(instance, &object,  &ndc, slim_nil);
#else /* STB_PATCHES_216a */
		err = NPN_RegisterNDCObject(instance, &object);
#endif /* STB_PATCHES_216a */
	}
#endif /* SLIM_CONFIG_DOM */

	return err;
}

static slim_int
TBrowser_SVGPixelMapType(TBrowser* self)
{
	slim_int ret;
	ret = self->fPageDepotClass.fWWWImageClass.fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType;

#ifdef SLIM_SVG_CONFIG_USE_NPP_ARGB16SPECIAL
	if (ret == SLIM_WWWPIXMAP_ARGB16) {
		ret = SLIM_WWWPIXMAP_SPECIAL16;
	}
#endif

	return ret;
}


NPError
svgNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved)
{
	TBrowser* browser;
	TBrowserPane* pane;
	TNFSVGPData *pdata;
	TNFSVGPDataClass *cdata;
	slim_bool ok;
	
	instance->pdata = NPN_MemAlloc(sizeof(TNFSVGPData));
	if (!instance->pdata)
		return NPERR_OUT_OF_MEMORY_ERROR;

	pdata = (TNFSVGPData*)instance->pdata;
	pdata->fNPP = instance;

	for(; argc > 0; argc--, argn++, argv++) {
		SLIM_NSP_DP(("[%s,%s]", *argn, *argv));
	}
	/* nf3 compatible window. nf3 dll plugin must call it. */
	/* call it in NPP_New. */
	NPN_SetValue(instance, NPNVNF3WindowBool, (void*)TRUE);

	cdata = (TNFSVGPDataClass *)NPN_GetClassUserData(instance);
	pane  =  NPP_NSPlugin_Instance(instance)->fBrowserPane;
	browser = TBrowserPane_Browser(pane);

	ok = TNFSVGPData_Initialize(pdata, cdata, TBrowser_SVGPixelMapType(browser));
	if (!ok)
		goto err_exit;
	pdata->fDisplayMode = mode;
	
	return NPERR_NO_ERROR;

 err_exit:
	NPN_MemFree(pdata);
	return NPERR_OUT_OF_MEMORY_ERROR;
}

NPError
svgNPP_Destroy(NPP instance, NPSavedData** save)
{
	TNFSVGPData *pdata;

	pdata = instance->pdata;
	SLIM_ASSERT(pdata);
	pdata->fNPP = instance;

	TNFSVGPData_Finalize(pdata);
	NPN_MemFree(pdata);

	return NPERR_NO_ERROR;
}

#define SLIM_SVG_PLUGIN_MIN_ANIM_SLEEP_TIME 1
#define SLIM_SVG_PLUGIN_MAX_IOSLEEP_TIME 300

static void
svgNSPlugin_Progress(NPP instance)
{
	TNFSVGPData *pdata = instance->pdata;
	slim_int err;
	slim_int sleep;
	TRect rect;
	TString title;
	TBrowserPane *pane;
	slim_int charset;

#if 0
	TNFSVGPData_DebugPrintPassedByLast(pdata);
	TNFSVGPData_DebugLogTimeEnter(pdata);
#endif

	pdata->fExpire = SLIM_INT_MAX;
	pdata->fNPP = instance;
	APA_KillTimer(instance);

	if (!TNFSVGPlayer_IsOpen(&pdata->fBase)) {
		return;
	}

	if (!APA_SVGIsDisplayed(instance)) {
		return;
	}

	/* TODO: do not igore this error */
	err = TNFSVGPlayer_Progress(&pdata->fBase);

	switch (err) {
	case SLIM_E_OK:
		sleep = SLIM_MAX(SLIM_SVG_PLUGIN_MIN_ANIM_SLEEP_TIME, TNFSVGPlayer_SleepTime(&pdata->fBase));
		pane = NPP_NSPlugin_Instance(instance)->fBrowserPane;
		if (pdata->fDisplayMode == NP_FULL) {
			if (!pane->fTitle) {
				charset = TNFSVGPlayer_Charset(&pdata->fBase);
				err = TNFSVGPlayer_MakeTitle(&pdata->fBase, &title);
				if (SLIM_E_OK == err) {
					TBrowserPane_SetTitle(pane, title, charset);
					TString_Delete(title);
				} else if (SLIM_E_NOTFOUND != err) {
					SLIM_SVG_TRACE();
				}
			}
		}
		break;
	case SLIM_E_WOULDBLOCK:
		sleep = 0;
		break;
	case SLIM_E_IOSLEEP:
		sleep = SLIM_MAX(SLIM_SVG_PLUGIN_MIN_ANIM_SLEEP_TIME, TNFSVGPlayer_SleepTime(&pdata->fBase));
		sleep = SLIM_MIN(sleep, SLIM_SVG_PLUGIN_MAX_IOSLEEP_TIME);
		break;
	default:
		TNFSVGPlayer_Close(&pdata->fBase);
		sleep = SLIM_INT_MAX; /* ? */
		break;
	}
	if (SLIM_INT_MAX != sleep)
		TNFSVGPData_SetTimer(pdata, sleep);

#if 0
	TNFSVGPData_DebugPrintPassedByEnter(pdata);
	TNFSVGPData_DebugLogTimeLeave(pdata);
#endif

	TNFSVGPlayer_ScreenInvalRect(&(pdata->fBase), &rect);
	if (!TRect_IsEmpty(&rect) && !TNFSVGPlayer_IsRendering(&(pdata->fBase))) {
		APA_InvalRect(instance, NPP_AWSEmbedWindow(instance), &rect);
		APA_UpdateWindow(instance, NPP_AWSEmbedWindow(instance));
	}

}

NPError
svgNPP_SetWindow(NPP instance, NPWindow* window)
{
	TNFSVGPData *pdata = instance->pdata;
	slim_bool ok;
	slim_int width, height;
	TRect window_rect;

	pdata->fNPP = instance;

	if (pdata->fDisplayMode == NP_FULL)
		ok = TNFSVGPlayer_SetWindowSize(&pdata->fBase, window->width, window->height, SLIM_NFSVG_WINDOW_FULL);
	else
		ok = TNFSVGPlayer_SetWindowSize(&pdata->fBase, window->width, window->height, SLIM_NFSVG_WINDOW_EMBED);
	if (!ok)
		return NPERR_OUT_OF_MEMORY_ERROR;

	TNFSVGPlayer_WindowSize(&pdata->fBase, &width, &height);
	TRect_SetXYWH(&window_rect, 0, 0, width, height);
	if (pdata->fDisplayMode == NP_FULL) {
		TRect viewport_rect, r;
		APA_GetViewportRect(instance, &viewport_rect);
		TRect_IntersectRect(&window_rect, &viewport_rect, &r);
		TNFSVGPlayer_SetViewportRect(&pdata->fBase, &r);
	} else {
		TNFSVGPlayer_SetViewportRect(&pdata->fBase, &window_rect);
	}

	TNFSVGPData_SetTimer(pdata, 0);
	return NPERR_NO_ERROR;
}

NPError
svgNPP_NewStream(NPP instance, NPMIMEType type, NPStream* stream, NPBool seekable, uint16* stype)
{
	TNFSVGPData *pdata = (TNFSVGPData *)instance->pdata;
	TContent content;
	TNFSVGContentSource content_source;
	TNFSVGPDataClass *cdata;
	TBrowserPane* pane;
	slim_int err;
	slim_bool ok;
	slim_char *s;
	slim_int len;

	pdata->fNPP = instance;

	content_source = slim_nil;
	content = NPN_StreamContent(instance, stream);

	if (!content)
		goto failure;

	*stype = NP_NORMAL;

	cdata = (TNFSVGPDataClass *)NPN_GetClassUserData(instance);
	content_source = NFSVGContentSource_New(&cdata->fBase.fNFSVGContentSourceClass, content);
	pane  =  NPP_NSPlugin_Instance(instance)->fBrowserPane;

	if (!content_source)
		goto failure;
	
	TNFSVGContentSource_SetOwnContent(content_source, slim_false);
	
	if (pdata->fDisplayMode == NP_FULL)
		ok = TNFSVGPlayer_Open(&pdata->fBase, content_source, SLIM_NFSVG_WINDOW_FULL);
	else
		ok = TNFSVGPlayer_Open(&pdata->fBase, content_source, SLIM_NFSVG_WINDOW_EMBED);

	if (!ok)
		goto failure;

	TNFSVGPData_SetTimer(pdata, 0);
	TNFSVGPlayer_SetTextDC(&pdata->fBase, (TSVGTextDrawContext)pane);

	if (!cdata->fPref->fSystemLanguage) {
		return NPERR_NO_ERROR;
	}

	s = TString_Lock(cdata->fPref->fSystemLanguage);
	len = TString_Length(cdata->fPref->fSystemLanguage);
	err = TNFSVGPlayer_SetSystemLanguage(&pdata->fBase, s, len);
	TString_Unlock(cdata->fPref->fSystemLanguage);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto failure;
	}

	return NPERR_NO_ERROR;

 failure:
	if (content_source) {
		TContentSource_Delete((TContentSource)content_source);
	}

	return  NPERR_OUT_OF_MEMORY_ERROR;
}

NPError
svgNPP_DestroyStream(NPP instance, NPStream* stream, NPReason reason)
{
	TNFSVGPData *pdata;
	pdata = instance->pdata;
	pdata->fNPP = instance;
	return NPERR_NO_ERROR;
}

int32
svgNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

int32
svgNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

void
svgNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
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
svgNSPlugin_DrawFocusOutline(NPP instance, TAWSDrawContext in_dc, TRect *in_rect)
{
	TRect outline;
	slim_int line_width = 1;
	TColor color = SLIM_COLOR_RGB(255, 128, 128);

#if 0	
	line_width = SLIM_MIN(in_rect->fWidth, in_size);
	line_width = SLIM_MIN(in_rect->fHeight, line_width);
#endif

	TRect_SetXYWH(&outline, in_rect->fX, in_rect->fY, in_rect->fWidth, line_width);
	APA_FillRect(instance, NPP_AWSEmbedWindow(instance), in_dc, &outline, color);

	TRect_SetXYWH(&outline, in_rect->fX, (in_rect->fY + in_rect->fHeight - line_width), in_rect->fWidth, line_width);
	APA_FillRect(instance, NPP_AWSEmbedWindow(instance), in_dc, &outline, color);

	TRect_SetXYWH(&outline, in_rect->fX, in_rect->fY, line_width,  in_rect->fHeight);
	APA_FillRect(instance, NPP_AWSEmbedWindow(instance), in_dc, &outline, color);

	TRect_SetXYWH(&outline, (in_rect->fX + in_rect->fWidth - line_width), in_rect->fY, line_width, in_rect->fHeight);
	APA_FillRect(instance, NPP_AWSEmbedWindow(instance), in_dc, &outline, color);
}

static void
APA_SVGBitBlt(NPP instance, TAWSEmbedWindow in_window, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,	TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
#ifdef SLIM_SVG_CONFIG_USE_NPP_ARGB16SPECIAL
	TWWWPixelMap pixmap;
	void *pixel, *mask, *palette;
	slim_int   type;

	/*
	 * normalize pixelmap type: 
	 * we assume that SLIM_WWWPIXMAP_SPECIAL16 has same format as argb16
	 */

	if (in_pixmap->fPixelMapType == SLIM_WWWPIXMAP_SPECIAL16) {
		type = SLIM_WWWPIXMAP_ARGB16;
	} else {
		type = in_pixmap->fPixelMapType;
	}

	TWWWPixelMap_Initialize(&pixmap, in_pixmap->fPixelMapClassPool);
	TWWWPixelMap_SetType(&pixmap, type);
	TWWWPixelMap_SetSize(&pixmap, in_pixmap->fWidth, in_pixmap->fHeight);
	pixel = TWWWPixelMap_LockPixel(in_pixmap, &mask, &palette);
	TWWWPixelMap_SetStaticPixels(&pixmap, pixel, mask, palette);
	APA_BitBlt(instance, in_window, in_dc, &pixmap, in_r, in_src_x, in_src_y);
	TWWWPixelMap_UnlockPixel(in_pixmap);
	TWWWPixelMap_Finalize(&pixmap);

#else
	SLIM_ASSERT(in_pixmap->fPixelMapType != SLIM_WWWPIXMAP_SPECIAL16);
	APA_BitBlt(instance, in_window, in_dc, in_pixmap, in_r, in_src_x, in_src_y);
#endif
}

static void
svgNSPlugin_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
	TAWSEmbedWindow embed_window = NPP_AWSEmbedWindow(instance);
	TNFSVGPData *pdata = instance->pdata;
	TRect inval, fbound;
	slim_int sleep;

	TNFSVGPlayer_AddScreenInvalRect(&pdata->fBase, in_r);

	if (TNFSVGPlayer_IsOpen(&pdata->fBase) &&
		!TNFSVGPlayer_IsRendering(&pdata->fBase)) {

		TNFSVGPlayer_ScreenInvalRect(&pdata->fBase, &inval);
		APA_SVGBitBlt(instance, embed_window, in_dc, &pdata->fBase.fOffScreen, &inval, inval.fX, inval.fY);
		TNFSVGPlayer_ClearScreenInvalRect(&pdata->fBase);

		if (TNFSVGPlayer_HasFocus(&pdata->fBase)) {
			TNFSVGPlayer_CurrentFocusBound(&pdata->fBase, &fbound);
			svgNSPlugin_DrawFocusOutline(instance, in_dc, &fbound);
			TNFSVGPlayer_AddScreenInvalRect(&pdata->fBase, &fbound); /* should be cleared on next paint */
		}

	} else {
		APA_FillRect(instance, embed_window, in_dc, in_r, SLIM_COLOR_WHITE);
	}

	sleep = SLIM_MAX(SLIM_SVG_PLUGIN_MIN_ANIM_SLEEP_TIME, TNFSVGPlayer_SleepTime(&pdata->fBase));
	if (SLIM_INT_MAX != sleep) { 
		TNFSVGPData_SetTimer(pdata, sleep);
	}

}


static void
NPP_SVGBlur(NPP instance)
{
	TBrowserPane* pane;
	TAWSEmbedInterface* awse;
	pane   = NPP_NSPlugin_Instance(instance)->fBrowserPane;
	awse   = pane->fBrowserWindow->fAWSEmbedInterface;
	awse->fRequestNativeFocusProc(pane->fAWSPane, slim_nil);	
}

int16
svgNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event = (TAWSEvent*)event;
	TNFSVGPData *pdata = instance->pdata;
	int16 processed = TRUE;
	slim_int iret;

	pdata->fNPP = instance;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
		svgNSPlugin_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
		break;
	case SLIM_EVENT_MOUSEDOWN:
		break;
	case SLIM_EVENT_KEYPRESS:
		switch (aws_event->fKeyCode) {
		case SLIM_VK_BACK_SPACE:
		case SLIM_VK_ESCAPE:
			/* 
			 * handle these special keys to ensure that
			 * user can gt the focus back to root pane from SVG window.
			 */
			NPP_SVGBlur(instance);
			break;
		default:
			iret = TNFSVGPData_PostKeyEvent(pdata, aws_event);
			TNFSVGPData_SetTimer(pdata, 0);
			processed = (int16)(SLIM_E_OK == iret);
			break;
		}
		break;
	default:
		processed = FALSE;
		break;
	}
	return processed;
}


slim_bool
TNSPlugin_StartSVGClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	slim_int err;
	TSVGPrefSet svgpref;
	TNFSVGPDataClass *cdata;
	TNSPlugin_SVGClass* cls;
	TWWWPixelMapClassPool* pmclasses;

	pmclasses = &self->fBrowser->fPageDepotClass.fWWWPixelMapClassPool;

	cls = (TNSPlugin_SVGClass *)in_class;
	cdata = NPN_MemAlloc(sizeof(TNFSVGPDataClass));
	if (!cdata)
		goto err_exit;

	cdata->fPref = cls->fPref;
	in_class->fUserData = (slim_opaque)cdata;
	
	err = NFSVGPData_Initialize(cdata, pmclasses, &self->fBrowser->fContentClass, cls->fTextDraw);

	if (SLIM_E_OK != err)
		goto err_exit_1;

	SVGPlayer_SetXMLReaderClass(cdata->fBase.fSVGPlayerClass, &self->fBrowser->fTextXMLReaderClass);

#ifdef SLIM_SVG_CONFIG_USE_NPP_ARGB16SPECIAL
	WWWImage_SVGInitialize(&(cls->fImageClass), pmclasses, TBrowser_SVGPixelMapType(self->fBrowser));
	SVGPlayer_SetWWWImageClass(cdata->fBase.fSVGPlayerClass, &cls->fImageClass);
#else
	SVGPlayer_SetWWWImageClass(cdata->fBase.fSVGPlayerClass, &self->fBrowser->fPageDepotClass.fWWWImageClass);
#endif
	cdata->fBase.fSetURLProc = TNFSVGPData_SetURL;
	cdata->fBase.fHandleUIEventProc = TNFSVGPData_HandleUIEvent;
	/* image decoders */
#ifdef SLIM_CONFIG_USE_GIF
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_IMAGE_GIF, &self->fBrowser->fGIFDecoderClass.fBase))
		goto err_exit_2;
#endif
#ifdef SLIM_CONFIG_USE_JPEG
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_IMAGE_JPEG, &self->fBrowser->fIJGJPEGDecoderClass.fBase))
		goto err_exit_2;
#endif
#ifdef SLIM_CONFIG_USE_PNG
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_IMAGE_PNG, &self->fBrowser->fLIBPNGDecoderClass.fBase))
		goto err_exit_2;
#endif
#ifdef SLIM_CONFIG_USE_MNG
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_VIDEO_X_MNG, &self->fBrowser->fMNGDecoderClass.fBase))
		goto err_exit_2;
#endif

#ifdef SLIM_CONFIG_USE_WBMP
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_IMAGE_WBMP, &self->fBrowser->fWBMPDecoderClass.fBase))
		goto err_exit_2;
#endif
#ifdef SLIM_CONFIG_USE_BMP
	if (!SVGPlayer_RegisterImageDecoderClass(cdata->fBase.fSVGPlayerClass, SLIM_MIME_IMAGE_BMP, &self->fBrowser->fBMPDecoderClass.fBase))
		goto err_exit_2;
#endif

	SVGPlayer_PrefSet(cdata->fBase.fSVGPlayerClass, &svgpref);
	TSVGPrefSet_Set(&svgpref, fLangset, self->fBrowser->fPref.fI18NArchLangSet);
	TSVGPrefSet_Set(&svgpref, fCharset, LangSetInfo_GetArchCharSet(self->fBrowser->fPref.fI18NArchLangSet));
	TSVGPrefSet_Set(&svgpref, fMaxStayDepot, self->fBrowser->fPref.fPageMakerMaxStayTime);
	TSVGPrefSet_Set(&svgpref, fMaxStayMake, self->fBrowser->fPref.fPageMakerMaxStayTime);
	TSVGPrefSet_Set(&svgpref, fMaxStayRender, self->fBrowser->fPref.fPageMakerMaxStayTime);
	TSVGPrefSet_Set(&svgpref, fMaxStayTotal, self->fBrowser->fPref.fPageMakerMaxStayTime);
	SVGPlayer_SetPrefSet(cdata->fBase.fSVGPlayerClass, &svgpref);

	return slim_true;

 err_exit_2:
	NFSVGPData_Finalize(cdata);
 err_exit_1:
	NPN_MemFree(cdata);
 err_exit:
	return slim_false;
}

void
TNSPlugin_EndSVGClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	TNFSVGPDataClass *cdata = (TNFSVGPDataClass *)in_class->fUserData;
	SLIM_ASSERT(cdata);
	NFSVGPData_Finalize(cdata);
	NPN_MemFree(cdata);
}


slim_bool
TNSPlugin_SVGClass_Init(TNSPlugin_SVGClass *in_class, slim_char* in_mimetype, slim_char* in_suffixes, slim_char* in_file_open_name, TSVGTextDraw* in_draw, TNFSVGPluginPref* in_pref)
{
	slim_memset(in_class, 0, sizeof(TNSPlugin_SVGClass));
	in_class->fBase.fSize = sizeof(TNSPlugin_SVGClass);
	in_class->fBase.fClassInitProc = TNSPlugin_StartSVGClass;
	in_class->fBase.fClassFinProc = TNSPlugin_EndSVGClass;
	in_class->fBase.fNPPFuncs.size = sizeof(NPPluginFuncs);
	in_class->fBase.fNPPFuncs.version = 0; /* Ugh!: ??? */
	in_class->fBase.fNPPFuncs.newp = svgNPP_New;
	in_class->fBase.fNPPFuncs.destroy = svgNPP_Destroy;
	in_class->fBase.fNPPFuncs.setwindow = svgNPP_SetWindow;
	in_class->fBase.fNPPFuncs.newstream = svgNPP_NewStream;
	in_class->fBase.fNPPFuncs.destroystream = svgNPP_DestroyStream;
	in_class->fBase.fNPPFuncs.asfile = svgNPP_StreamAsFile;
	in_class->fBase.fNPPFuncs.writeready = svgNPP_WriteReady;
	in_class->fBase.fNPPFuncs.write = svgNPP_Write;
	in_class->fBase.fNPPFuncs.event = svgNPP_HandleEvent;
	in_class->fBase.fNPPFuncs.getvalue = svgNPP_GetValue;
	in_class->fBase.fName = String_NewCS(SLIM_T("SVG"));
	in_class->fBase.fDescription = String_NewCS(SLIM_T("SVG"));
	in_class->fBase.fMIMEType = String_NewCS(in_mimetype);
	in_class->fBase.fSuffixes = String_NewCS(in_suffixes); /* delimit by spaces or a comma. */
	in_class->fBase.fFileOpenName = String_NewCS(in_file_open_name);
	in_class->fTextDraw = in_draw;
	in_class->fPref = in_pref;

	if (!in_class->fBase.fName) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	if (!in_class->fBase.fDescription) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	if (!in_class->fBase.fMIMEType) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	if (!in_class->fBase.fSuffixes) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	if (!in_class->fBase.fFileOpenName) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	return slim_true;

err_exit:
	if (in_class->fBase.fName) {
		TString_Delete(in_class->fBase.fName);
		in_class->fBase.fName = slim_nil;
	}
	if (in_class->fBase.fDescription) {
		TString_Delete(in_class->fBase.fDescription);
		in_class->fBase.fDescription = slim_nil;
	}
	if (in_class->fBase.fMIMEType) {
		TString_Delete(in_class->fBase.fMIMEType);
		in_class->fBase.fMIMEType = slim_nil;
	}
	if (in_class->fBase.fSuffixes) {
		TString_Delete(in_class->fBase.fSuffixes);
		in_class->fBase.fSuffixes = slim_nil;
	}
	if (in_class->fBase.fFileOpenName) {
		TString_Delete(in_class->fBase.fFileOpenName);
		in_class->fBase.fFileOpenName = slim_nil;
	}

	return slim_false;
}

void
TNSPlugin_SVGClass_Tidy(TNSPlugin_SVGClass *in_class)
{
	TString_Delete(in_class->fBase.fName);
	TString_Delete(in_class->fBase.fDescription);
	TString_Delete(in_class->fBase.fMIMEType);
	TString_Delete(in_class->fBase.fSuffixes);
	TString_Delete(in_class->fBase.fFileOpenName);
}

static slim_bool
TNSPlugin_RegisterSVGClassX(TNSPlugin *self, TSVGTextDraw* in_draw, TNFSVGPluginPref *in_pref, slim_char* in_mimetype, slim_char* in_suffixes, slim_char* in_file_open_name)
{
	TNSPlugin_SVGClass plugin_class;
	slim_bool ok;

	SLIM_ASSERT(in_mimetype);
	SLIM_ASSERT(in_suffixes);
	SLIM_ASSERT(in_file_open_name);

	ok = TNSPlugin_SVGClass_Init(&plugin_class, in_mimetype, in_suffixes, in_file_open_name, in_draw, in_pref);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = TNSPlugin_RegisterClass(self, &plugin_class.fBase);
	if (!ok) {
		SLIM_SVG_TRACE();
		TNSPlugin_SVGClass_Tidy(&plugin_class);
		return slim_false;
	}

	return slim_true;
}

SLIM_API slim_bool
TNSPlugin_RegisterSVGClass(TNSPlugin *self, TSVGTextDraw* in_draw, TNFSVGPluginPref *in_pref)
{
	return TNSPlugin_RegisterSVGClassX(self, in_draw, in_pref, SLIM_SVG_CONTENT_TYPE_CS, SLIM_SVG_DEFAULT_SUFFIXES_CS, SLIM_SVG_DEFAULT_FILE_OPEN_NAME_CS);
}

slim_bool
TNSPlugin_RegisterSVGClassByName(TNSPlugin *self, TSVGTextDraw* in_draw, TNFSVGPluginPref *in_pref, slim_char* in_mimetype, slim_char* in_suffixes, slim_char* in_file_open_name)
{
	return TNSPlugin_RegisterSVGClassX(self, in_draw, in_pref, in_mimetype, in_suffixes, in_file_open_name);
}


/* TBrowser */
slim_pix TBrowser_SVG_TargetInstance(TBrowser *self);
TNFSVGPlayer *TBrowser_SVG_NFSVGPlayer(TBrowser *self, slim_pix in_pix);
void TBrowser_SVG_RequestNativeFocus(TBrowser *self, slim_pix in_pix);

static slim_pix
TNSPlugin_FindSVGClass(TNSPlugin *self)
{
	slim_split_ss plugin_type;
	slim_pix plugin_class_pix;

	/* Find SVG Plugin Class */
	plugin_type.s = MIMEInfo_GetItemName(SLIM_TKID_MIME_image_svg_xml);
	plugin_type.len = MIMEInfo_GetItemNameLen(SLIM_TKID_MIME_image_svg_xml);
	plugin_class_pix = TNSPlugin_FindClass(self, &plugin_type, slim_nil, slim_nil, slim_nil);

	return plugin_class_pix;
}

slim_pix
TBrowser_SVG_TargetInstance(TBrowser *self)
{
	slim_pix plugin_class_pix, instance_pix;

	plugin_class_pix = TNSPlugin_FindSVGClass(&self->fNSPlugin);
	if (plugin_class_pix == slim_pix_nil)
		return slim_pix_nil;

	instance_pix = TNSPlugin_FirstChild(&self->fNSPlugin, plugin_class_pix);
	return instance_pix;
}

TNFSVGPlayer *
TBrowser_SVG_NFSVGPlayer(TBrowser *self, slim_pix in_pix)
{
	TNSPlugin_Instance *svg_plugin;
	TNFSVGPData *pdata;

	svg_plugin = TNSPlugin_LockItem(&self->fNSPlugin, in_pix);
	pdata = svg_plugin->fNPInstance->pdata;
	TNSPlugin_UnlockItem(&self->fNSPlugin, in_pix);
	return &pdata->fBase;
}

void
TBrowser_SVG_RequestNativeFocus(TBrowser *self, slim_pix in_pix)
{
	TNSPlugin_Instance *svg_plugin;
	TAWSEmbedInterface *embed;
	TAWSPane pane;
	TAWSEmbedWindow embed_window;

	svg_plugin = TNSPlugin_LockItem(&self->fNSPlugin, in_pix);
	embed = svg_plugin->fBrowserPane->fBrowserWindow->fAWSEmbedInterface;
	pane = svg_plugin->fBrowserPane->fAWSPane;
	embed_window = svg_plugin->fAWSEmbedWindow;
	TNSPlugin_UnlockItem(&self->fNSPlugin, in_pix);

	if (!embed->fRequestNativeFocusProc) {
		SLIM_DP(("TBrowser_SVG_RequestNativeFocus: EAWS-RequestNativeFocus not implemented"));
		return;
	}

	embed->fRequestNativeFocusProc(pane, embed_window);
}
#endif /*SLIM_CONFIG_USE_NSPLUGIN*/

/*
 * this is not npp related, but place here for convenience.
 * in SVG, only this file depends TBrowser.
 */

/**
 * initialize TSVGDecoderClass. you should finalize the class
 * using TBrowser_TidySVGDecoder() before application shutdown.
 * @param in_class decoder class to initialize
 */
SLIM_API slim_bool
TBrowser_InitSVGDecoder(TBrowser* self, TSVGDecoderClass* in_class)
{
	slim_int err;

	err = SVGDecoder_Initialize(in_class);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SVGDecoder_SetXMLReaderClass(in_class, &(self->fTextXMLReaderClass));
	SVGDecoder_SetWWWImageClass(in_class, &(self->fPageDepotClass.fWWWImageClass));
	SVGDecoder_SetWWWPixelMapClassPool(in_class, &(self->fPageDepotClass.fWWWPixelMapClassPool));
	SVGDecoder_SetMIMEInfoClass(in_class, &(self->fMIMEInfoClass));

	return slim_true;
}

SLIM_API slim_bool
TBrowser_RegisterSVGDecoder(TBrowser* self, TSVGDecoderClass* in_class)
{
	return PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_SVG, &in_class->fBase);
}

/**
 * finalize svg decoder class that is initialized 
 * by TBrowser_InitSVGDecoder()
 */
SLIM_API void
TBrowser_TidySVGDecoder(TBrowser* self, TSVGDecoderClass* in_class)
{
	SVGDecoder_Finalize(in_class);
}

/*
 * TNFSVGPluginPref API
 */
SLIM_API void
TNFSVGPluginPref_Initialize(TNFSVGPluginPref *self)
{
	self->fSystemLanguage = slim_nil;
}

SLIM_API void
TNFSVGPluginPref_Finalize(TNFSVGPluginPref *self)
{
	if (self->fSystemLanguage) {
		TString_Delete(self->fSystemLanguage);
		self->fSystemLanguage = slim_nil;
	}
}


#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
