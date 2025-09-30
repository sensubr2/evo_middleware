/*
	brwlib.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwlib.c
 * @brief ÉuÉâÉEÉULibé¿ëÃ
 */
#include <slim/package/libbrow/brwlib.h>
#include <slim/private/package/libbrow/brwlibpv.h>
#ifdef BROWSERLIB_CONFIG_USE_DRM
#include <slim/package/drm/drmpeer.h>
#include <slim/package/drm/drmutil.h>
#endif

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
#include <slim/private/package/libbrow/pgthmbnl.h>
#endif

/*-----íËêî-----*/
/* ÉtÉ@ÉCÉãópÉoÉbÉtÉ@ */
#define BROWSERLIB_FILE_LOAD 512

/* ëÆê´ñº */
#define BROWSERLIB_ATTRIBUTE_HREF		"href"

/* ëÆê´íl */
#define BROWSERLIB_ATTR_HREF_MAILTO		"mailto:"
#define BROWSERLIB_ATTR_HREF_TEL		"tel:"
#define BROWSERLIB_ATTR_HREF_TELAV		"tel-av:"

#define BROWSERLIB_FILE_EXTENSION_IFM	"ifm"

#define BROWSERLIB_SCHEME_HTTP			"http:"
#define BROWSERLIB_SCHEME_HTTPS			"https:"
#define BROWSERLIB_SCHEME_MAILTO		"mailto:"
#define BROWSERLIB_SCHEME_FILE			"file:"
#define BROWSERLIB_SCHEME_PICT			"pict:"

#define BROWSERLIB_ATTRIBUTE_CTI		"cti"
#define BROWSERLIB_ATTRIBUTE_KANA		"kana"
#define BROWSERLIB_ATTRIBUTE_EMAIL		"email"
#define BROWSERLIB_ATTRIBUTE_TELBOOK	"telbook"

#define BROWSERLIB_ATTRIBUTE_OBJECT		"object"
#define BROWSERLIB_OBJECT_MARK		'#'

#define BROWSERLIB_HTTP_HEADER_TRANSFER_ENCODING			"Transfer-Encoding"
#define BROWSERLIB_HTTP_HEADERVALUE_CHUNKED			"Chunked"

#define BROWSERLIB_COMMENT_EXTENSION_COPYNO	"copy=\"NO\""

#define BROWSERLIB_GIF_PREFIX_GIF87A	"GIF87a"
#define BROWSERLIB_GIF_PREFIX_GIF89A	"GIF89a"
#define BROWSERLIB_JPEG_PREFIX			"\377\330\377"

#define BROWSERLIB_DELIMITERS			"&,=? +"

#define BROWSERLIB_BOTH_DELIMITERS			"/,+"

#define BROWSERLIB_PARAM_SEPARATOR		'?'
#define BROWSERLIB_PATH_SEPARATOR		'/'
#define BROWSERLIB_DEFAULTSEPARATOR_LENGTH	3
#define BROWSERLIB_SEPARATOR_MINLENGTH	2

#define BROWSERLIB_ELEMENT_META					SLIM_T("META")
#define BROWSERLIB_META_ATTRIBUTE_HTTP_EQUIV	SLIM_T("http-equiv")
#define BROWSERLIB_META_ATTRIBUTE_CACHE_CONTROL	SLIM_T("Cache-Control")
#define BROWSERLIB_META_VALUE_CONTENT			SLIM_T("content")
#define BROWSERLIB_META_VALUE_NO_STORE			SLIM_T("no-store")

/* BGSound */
#define BROWSERLIB_BGSOUND_STRING						SLIM_T("bgsound")
#define BROWSERLIB_BGSOUND_LOOP_STRING					SLIM_T("loop")
#define BROWSERLIB_BGSOUND_LOOP_ATTR_INFINITE_STRING	SLIM_T("infinite")
#define BROWSERLIB_BGSOUND_BALANCE_STRING				SLIM_T("balance")
#define BROWSERLIB_BGSOUND_VOLUME_STRING				SLIM_T("volume")
#define BROWSERLIB_BGSOUND_LOOP_DEFAULT_VALUE		1
#define BROWSERLIB_BGSOUND_LOOP_INFINITE_VALUE		-1
#define BROWSERLIB_BGSOUND_BALANCE_DEFAULT_VALUE	0
#define BROWSERLIB_BGSOUND_VOLUME_DEFAULT_VALUE		0

SLIM_PRIVATE SLIM_ROM slim_int cBrwlib_CertNameInfo[] = {
	SLIM_CERT_NAME_C,
	SLIM_CERT_NAME_S,
	SLIM_CERT_NAME_L,
	SLIM_CERT_NAME_ST,
	SLIM_CERT_NAME_O,
	SLIM_CERT_NAME_OU,
	SLIM_CERT_NAME_CN,
	SLIM_CERT_NAME_EMAIL,
};

/*----- É}ÉNÉç -----*/

#define CheckCallBack(self,name) if (!(self)->fCallBacks->f##name##Proc) { (self)->fCallBacks->f##name##Proc=TBrowserLib_Default##name; }
#ifndef TContent_IsSavedPage
#define TContent_IsSavedPage(cont) TContent_CheckMultiContentClassID((cont),SLIM_MULTICONT_CLSID_PAGESAVE)
#endif
/*-----îÒåˆäJä÷êî-----*/

static void BrowserLib_PWS_ShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show);
static void BrowserLib_PWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy);
static slim_bool BrowserLib_PWS_SetControlValue(TAWSControl in_control, TPageInputValue *in_value);
static slim_bool BrowserLib_PWS_GetControlValue(TAWSControl in_control, TPageInputValue *out_value);
static void BrowserLib_PWS_MoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y);
static slim_bool BrowserLib_PWS_Text_LeaveProc(TAWSControl in_control, slim_opaque in_arg);
static slim_bool BrowserLib_PWS_Text_EnterProc(TAWSControl in_control, slim_opaque in_arg);
static TBrowserLibMouseEvent* TBrowserLib_WindowLastMouseEvent(TBrowserLib *self, TBrowserWindow *in_window);
static slim_bool TBrowserLib_WindowIsSmartFocusHandlerEnabled(TBrowserLib *self, TBrowserWindow *in_window);

static void
BrowserLib_WakeUpCallback(slim_opaque in_aux)
{
#ifdef STB_PATCHES_207
	static slim_bool _in_progress = slim_false;
	
	if (_in_progress)
	{
		SLIM_DP(("[LP_DEBUG]<%d> BrowserLib_WakeUpCallback called while ALREADY IN PROGRESS !!!!!!!\n", slimGetTickCountPeer()));
		return;
	}
	else
	{
		_in_progress = slim_true;
	}
#endif /* STB_PATCHES_207 */
	{
	
	TBrowserLib *lib = (TBrowserLib*)in_aux;

	if(TBrowserLib_WackUpCallBackProc(lib)){
		(*TBrowserLib_WackUpCallBackProc(lib))(lib);
	}
	TBrowserMain_WakeUp(&lib->fBrowserMain);
	}
#ifdef STB_PATCHES_207
	_in_progress = slim_false;
#endif
}

static void
TBrowserLib_ApplyColumnRendering(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	if (in_enable) {
		TBrowserWindow_SetColumnRendering(in_window, slim_true);
		TBrowserWindow_SetBlockHeightPolicy(in_window, SLIM_PREF_BLOCKHEIGHTPOLICY_STRETCH);
	} else {
		TBrowserWindow_SetColumnRendering(in_window, slim_false);
		TBrowserWindow_SetBlockHeightPolicy(in_window, SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL);
	}
}

#ifdef SLIM_CONFIG_USE_HTTP
/* automatic connect */
static slim_bool
BrowserLib_ConnectCallback(TBrowser *self, THTTPChannel in_channel, TURLString in_url, slim_int in_method,
						TPostData in_post_data, slim_opaque in_aux)
{
	return slim_false; /* Call TBrowser_PostConnectDialog() always */
}
#endif /* SLIM_CONFIG_USE_HTTP */

TBrowserTimer
BrowserLib_SetTimer(TBrowserTimerImpl *self, slim_int in_time, BrowserTimer_TimerProc in_proc, slim_opaque in_arg)
{
	TBrowserLib *lib = (TBrowserLib *)self->fUserData;
	slim_int id;

	for (id = 0; id < SLIM_ARRAYSIZE(lib->fTimers); id++) {
		if (lib->fTimers[id].fProc == slim_nil) {
			lib->fTimers[id].fProc = in_proc;
			lib->fTimers[id].fArg = in_arg;
			lib->fTimers[id].fTimeout = in_time;
			lib->fTimers[id].fLast = slimGetTickCount();
			return (TBrowserTimer)(id + 1);
		}
	}
	SLIM_ASSERT(slim_false);
	return (TBrowserTimer)slim_nil;
}

slim_bool
BrowserLib_KillTimer(TBrowserTimerImpl *self, TBrowserTimer in_timer)
{
	TBrowserLib *lib = (TBrowserLib *)self->fUserData;
	slim_int id = (slim_int)in_timer - 1;

	lib->fTimers[id].fProc = slim_nil;
	return slim_true;
}

slim_int 
BrowserLib_MakeAbsoluteURLSS(TURLSchemeInfoClass *in_scheme_class, slim_char *in_base,
	slim_int in_base_len, slim_char *in_url, slim_int in_url_len, void *out_buf,
	slim_int in_buf_len)
{
	slim_char *url_str;
	slim_int result, scheme_id, len;
	TURLString base_url, url;

	base_url = slim_nil;
	url = slim_nil;

	base_url = URLString_NewSS(in_base, in_base_len);
	if (base_url == slim_nil) {
		return SLIM_E_NOMEM;
	}

	result = URLString_MakeAbsoluteURL(base_url, in_url, in_url_len, in_scheme_class, &url,
		&scheme_id);
	if (result != SLIM_E_OK) {
		goto end;
	}

	len = TURLString_Length(url);
	if (out_buf == slim_nil) {
		result = len;
		goto end;
	}

	if (len > in_buf_len - 1) {
		len = in_buf_len - 1;
		if (len < 0) {
			result = SLIM_E_GENERIC;
			goto end;
		}
	}

	url_str = TURLString_Lock(url);
	slim_memcpy(out_buf, url_str, len);
	((slim_char *)out_buf)[len] = SLIM_C('\0');
	TURLString_Unlock(url);

	result = len;

end:
	if (url != slim_nil) {
		TURLString_Delete(url);
	}
	if (base_url != slim_nil) {
		TURLString_Delete(base_url);
	}

	return result;
}

TBrowserWindow *
TBrowserLib_LookupBrowserWindow(TBrowserLib *self, TAWSWindow in_window)
{
	TBrowserWindow *top, *window;

	if (in_window == slim_nil)
		return slim_nil;
	top = window = TBrowserLib_Browser(self)->fBrowserWindowClass.fBrowserWindow;
	while (window != slim_nil) {
		if (window->fAWSWindow == in_window)
			break;
		window = window->fNext;
		if (window == top) {
			window = slim_nil;
			break;
		}
	}
	if (window == slim_nil) {
		top = window = TBrowserLib_Browser(self)->fViewerWindowClass.fBase.fBrowserWindow;
		while (window != slim_nil) {
			if (window->fAWSWindow == in_window)
				break;
			window = window->fNext;
			if (window == top) {
				window = slim_nil;
				break;
			}
		}
	}
	return window;
}

void
TBrowserLib_SetUserAgentString(TBrowserLib *self, TString in_ua_string)
{
	TBrowserPrefSet	ps;

	if (TBrowserLib_PropertyUserAgent(self))
		TString_Delete(TBrowserLib_PropertyUserAgent(self));
	TBrowserLib_PropertySetUserAgent(self,String_NewTS(in_ua_string));
	TBrowserPrefSet_Initialize(&ps, slim_false);
	TBrowserPrefSet_Set(&ps, fNavigatorUserAgent, String_NewTS(in_ua_string));
	TBrowser_SetPref(TBrowserLib_Browser(self), &ps, slim_true);
	TBrowserPrefSet_Finalize(&ps);
}

slim_int
PageInclForeach_FindImageByContent(slim_pix in_pix, TPageInclusion *in_incl, slim_opaque in_arg)
{
	if(in_incl->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE &&
	   in_incl->fContent == (TContent)in_arg )
		return SLIM_FOREACH_E_BREAK;
	return SLIM_FOREACH_E_CONTINUE;
}

slim_bool 
TBrowser_PaneImageIsIFM(TBrowser *self, TBrowserPane *in_pane, TContent in_cont)
{
	TPageDepot *depot;
	TPageInclusion_Image *incl;
	TWWWPixelMap *pixmap;
	slim_pix pix;
	slim_bool ok;
	TString filename;
	TURLString url = slim_nil;
	slim_split_ss ss[2];

	if(!in_pane || !in_cont)
		return slim_false;

	if(TContent_MakeDispositionFileName(in_cont, &filename) == SLIM_E_OK){
		SLIM_SPLIT_SS_SET(ss[0], TString_Locate(filename), TString_Length(filename));
	}else{
		filename = slim_nil;
		url = TContent_URL(in_cont);
		SLIM_SPLIT_SS_SET(ss[0], TURLString_Locate(url), TURLString_Length(url));
	}
	ok = slim_false;
	if(slim_rsplbefore_char(ss, SLIM_C('.'))){
		ok = slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_T(BROWSERLIB_FILE_EXTENSION_IFM), 3);
	}
	if(filename){
		TString_Unlocate(filename);
		TString_Delete(filename);
	}else{
		TURLString_Unlocate(url);
	}

	if(!ok)
		return slim_false;

	depot = TBrowserPane_PageDepot(in_pane);
	pix = TPageDepot_InclusionList_Foreach(depot, slim_pix_nil, PageInclForeach_FindImageByContent, (slim_opaque)in_cont);
	if(!pix)
		return slim_false;

	ok = slim_false;
	incl = TPageDepot_LocateItem(depot, pix);
	if((incl->fFlag & SLIM_IMAGEINC_FRAMESDETERMINED) &&
	   TWWWImage_Frames(incl->fImage) == 1){
		pixmap = TWWWImage_LockPixelMap(incl->fImage, 0);
		ok = (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_TRANSPARENT);
		TWWWImage_UnlockPixelMap(incl->fImage, 0);
	}
	TPageDepot_UnlocateItem(depot, pix);
	return ok;
}

void
TBrowserLib_CheckSecureContentRequest(
	TBrowserLib *self, 
	TBrowserWindow *in_bw, 
	TURLString in_url)
{
	TURLString url;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];

	url = in_url;
	slim_split_url_ss(TURLString_Lock(url), TURLString_Length(url), ss);
	if (slim_ss_istreq_cs(
			ss[SLIM_SPLITURL_SCHEME].s, 
			ss[SLIM_SPLITURL_SCHEME].len, 
			SLIM_T(BROWSERLIB_SCHEME_HTTPS))) {
		
		TBrowserLib_NotifyStateChange(self, in_bw, BROWSERLIB_STATECHANGE_SECURE, slim_true);
	}
	if (slim_ss_istreq_cs(
			ss[SLIM_SPLITURL_SCHEME].s, 
			ss[SLIM_SPLITURL_SCHEME].len, 
			SLIM_T(BROWSERLIB_SCHEME_HTTP))) {
		TBrowserLib_NotifyStateChange(self, in_bw, BROWSERLIB_STATECHANGE_SECURE, slim_false);
	}
	TURLString_Unlock(url);
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇ…í«â¡Ç∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_blw ÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óù
 * @param in_bw ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 */
void
TBrowserLib_AddLibWindow(TBrowserLib *self, TBrowserLibWindow *in_blw, TBrowserWindow *in_bw)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (self,in_blw,in_bw ÇÕëSÇƒslim_nilà»äOÇ∆ëzíË) */

	/* ÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇÃçÄñ⁄Ç…ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇê›íË */
	in_blw->fBrowserWindow = in_bw;

	/* ÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇÃÉäÉìÉNí£ë÷Ç¶ (ññîˆÇ≈ÇÕÇ»Ç≠êÊì™Ç…í«â¡) */
	in_blw->fNext = self->fLibWindow;
	self->fLibWindow = in_blw;

	/* ägí£ÉfÅ[É^èâä˙âª */
	TBrowserLib_Function_LibWindowEnhancingDataInitialize(self,in_blw);
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇ©ÇÁçÌèúÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_bw ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval SLIM_E_OK (ê¨å˜)
 * @retval SLIM_E_NOTFOUND (ïsê¨å˜) çÌèúëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉEÇ™å©Ç¬Ç©ÇÁÇ»Ç©Ç¡ÇΩ
 * @retval SLIM_E_GENERIC (ïsê¨å˜) ó\ä˙ÇπÇ ÉGÉâÅ[
 */
slim_int
TBrowserLib_DeleteLibWindow(TBrowserLib *self, TBrowserWindow *in_bw)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (self,in_bw ÇÕëSÇƒslim_nilà»äOÇ∆ëzíË) */

	TBrowserLibWindow *blw;			/* íÖñ⁄ÉeÅ[ÉuÉã */
	TBrowserLibWindow *prev_blw;	/* ëOÉeÅ[ÉuÉã */
	
	/* É`ÉFÉCÉìç\ë¢ÇÃêÊì™Window */
	blw = self->fLibWindow;

	/* àŸèÌÉPÅ[ÉX */
	if (blw == slim_nil) {
		return SLIM_E_GENERIC;
	}

	/* É`ÉFÉCÉìç\ë¢ÇÃêÊì™WindowÇçÌèúÇ∑ÇÈèÍçá */
	if (blw->fBrowserWindow == in_bw) {
		self->fLibWindow = blw->fNext;
	}
	else {
		prev_blw = blw;
		blw = blw->fNext;
		while (blw != slim_nil) {
			if (blw->fBrowserWindow == in_bw) {
				break;
			}
			prev_blw = blw;
			blw = blw->fNext;
		}

		/* çÌèúëŒè€ÇÃWindowÇ™Ç›Ç¬Ç©ÇÁÇ»Ç©Ç¡ÇΩ */
		if (blw == slim_nil) {
			/* àŸèÌÉPÅ[ÉX */
			return SLIM_E_NOTFOUND;
		}

		prev_blw->fNext = blw->fNext;
	}

	if(blw->fPageLoadInfo){
		TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),blw->fPageLoadInfo);
		slim_memory_free(blw->fPageLoadInfo);
		blw->fPageLoadInfo = slim_nil;
	}

	/* ägí£ÉfÅ[É^èIóπèàóù */
	TBrowserLib_Function_LibWindowEnhancingDataTidy(self, blw);
	slim_memory_free(blw);

	return SLIM_E_OK;
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇ…ëŒâûÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇíTÇµèoÇ∑
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_bw ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval TBrowserLibWindowÇÃÉ|ÉCÉìÉ^ (ê¨å˜)
 * @retval slim_nil (ïsê¨å˜)
 */
TBrowserLibWindow *
TBrowserLib_FindLibWindow(TBrowserLib *self, TBrowserWindow *in_bw)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (self,in_bw ÇÕëSÇƒslim_nilà»äOÇ∆ëzíË) */

	TBrowserLibWindow *blw;		/* íÖñ⁄ÉeÅ[ÉuÉã */
	
	for (blw = self->fLibWindow; blw != slim_nil; blw = blw->fNext) {
		if (blw->fBrowserWindow == in_bw) {
			return blw;
		}
	}

	return slim_nil;
}

static TBrowserWindow *
TBrowserLib_FindBrowserWindowByURL(TBrowserLib *self, TURLString in_url)
{
	TBrowserLibWindow *blw;
	TBrowserWindow *bw;
	TBrowserLibPageInfo info;

	blw = self->fLibWindow;
	if (blw == slim_nil) {
		return slim_nil;
	}
	for (bw = blw->fBrowserWindow; blw != slim_nil; blw = blw->fNext) {
		slim_memset(&info, 0, sizeof(TBrowserLibPageInfo));
		if (TBrowserLib_WindowPageInfo(self, bw, TBrowserWindow_RootPane(bw), &info) == SLIM_E_OK) {
			if (TURLString_EqualUS(info.fURL, in_url)) {
				TBrowserLib_TidyPageInfo(self, &info);
				return bw;
			}
			TBrowserLib_TidyPageInfo(self, &info);
		}
	}
	return slim_nil;
}

#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
void
TBrowserLib_LibWindowRenovateInit(TBrowserLib *self)
{
	TBrowserLibWindow* libWindow = self->fLibWindow;
	while (libWindow) {
		libWindow->fRenovate = slim_false;
		libWindow = libWindow->fNext;
	}
}
#endif

void
TBrowserLib_AddDownloadInfo(TBrowserLib *self, TBrowserLibDownloadInfo *in_downloadInfo)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (self,in_downloadInfo ÇÕëSÇƒslim_nilà»äOÇ∆ëzíË) */

	/* É_ÉEÉìÉçÅ[ÉhèÓïÒÇÃÉäÉìÉNí£ë÷Ç¶ (ññîˆÇ≈ÇÕÇ»Ç≠êÊì™Ç…í«â¡) */
	in_downloadInfo->fNext = self->fDownloadInfo;
	self->fDownloadInfo = in_downloadInfo;
}

slim_int
TBrowserLib_DeleteDownloadInfo(TBrowserLib *self, TBrowserLibDownloadInfo *in_downloadInfo)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (self,in_downloadInfo ÇÕëSÇƒslim_nilà»äOÇ∆ëzíË) */

	TBrowserLibDownloadInfo *downloadInfo;
	TBrowserLibDownloadInfo *prev_downloadInfo;
	
	/* É`ÉFÉCÉìç\ë¢ÇÃêÊì™É_ÉEÉìÉçÅ[ÉhèÓïÒ */
	downloadInfo = self->fDownloadInfo;

	/* àŸèÌÉPÅ[ÉX */
	if (in_downloadInfo == slim_nil || downloadInfo == slim_nil) {
		return SLIM_E_GENERIC;
	}

	/* É`ÉFÉCÉìç\ë¢ÇÃêÊì™É_ÉEÉìÉçÅ[ÉhèÓïÒÇçÌèúÇ∑ÇÈèÍçá */
	if (downloadInfo == in_downloadInfo) {
		self->fDownloadInfo = downloadInfo->fNext;
	}
	else {
		prev_downloadInfo = downloadInfo;
		downloadInfo = downloadInfo->fNext;
		while (downloadInfo != slim_nil) {
			if (downloadInfo == in_downloadInfo) {
				break;
			}
			prev_downloadInfo = downloadInfo;
			downloadInfo = downloadInfo->fNext;
		}

		/* çÌèúëŒè€ÇÃÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇ™Ç›Ç¬Ç©ÇÁÇ»Ç©Ç¡ÇΩ */
		if (downloadInfo == slim_nil) {
			/* àŸèÌÉPÅ[ÉX */
			return SLIM_E_NOTFOUND;
		}

		prev_downloadInfo->fNext = downloadInfo->fNext;
	}

	/* ÉXÉgÉäÅ[ÉÄÇçÌèúÇ∑ÇÈ */
	if (downloadInfo->fHelperPix) {
		THelperApp_DeleteStream(&(TBrowserLib_Browser(self)->fHelperApp), downloadInfo->fHelperPix);
		downloadInfo->fHelperPix = slim_nil;
	}
	/* ObjectParamÇçÌèúÇ∑ÇÈ */
	slim_memory_free(downloadInfo);

	return SLIM_E_OK;
}

/** É_ÉEÉìÉçÅ[ÉhÇhÇcÇ…ëŒâûÇ∑ÇÈÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇíTÇµèoÇ∑
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_id É_ÉEÉìÉçÅ[ÉhÇhÇc
 * @retval TBrowserLibDownloadInfoÇÃÉ|ÉCÉìÉ^ (ê¨å˜)
 * @retval slim_nil (ïsê¨å˜)
 */
SLIM_API TBrowserLibDownloadInfo *
TBrowserLib_FindDownloadInfo(TBrowserLib *self, slim_int in_id)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (selfÇÕslim_nilà»äOÇ∆ëzíË) */

	TBrowserLibDownloadInfo *downloadInfo;
	
	for (downloadInfo = self->fDownloadInfo; downloadInfo != slim_nil; downloadInfo = downloadInfo->fNext) {
		if (downloadInfo->fId == in_id) {
			return downloadInfo;
		}
	}

	return slim_nil;
}

/** StreamPixÇ…ëŒâûÇ∑ÇÈÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇíTÇµèoÇ∑
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pix StreamPix
 * @retval TBrowserLibDownloadInfoÇÃÉ|ÉCÉìÉ^ (ê¨å˜)
 * @retval slim_nil (ïsê¨å˜)
 */
TBrowserLibDownloadInfo *
TBrowserLib_FindDownloadInfoByHelperPix(TBrowserLib *self, slim_pix in_pix)
{
	/* ÉpÉâÉÅÅ[É^É`ÉFÉbÉNÇÕé¿é{ÇµÇ»Ç¢ (selfÇÕslim_nilà»äOÇ∆ëzíË) */

	TBrowserLibDownloadInfo *downloadInfo;
	
	for (downloadInfo = self->fDownloadInfo; downloadInfo != slim_nil; downloadInfo = downloadInfo->fNext) {
		if (downloadInfo->fHelperPix == in_pix) {
			return downloadInfo;
		}
	}

	return slim_nil;
}

/** ÉRÉ}ÉìÉhÉtÉbÉN
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_cmd ÉuÉâÉEÉUÉRÉ}ÉìÉh
 * @param in_reply ÉäÉvÉâÉC
 * @retval SLIM_E_OK	ÉtÉbÉNÇÃåãâ Ç™slim_true
 * @retval SLIM_E_GENERIC ÉtÉbÉNÇÃåãâ Ç™ slim_false
 * @retval SLIM_E_NOTFOUND ÉtÉbÉNÇ∑Ç◊Ç´ä÷êîñ≥Çµ
 */
slim_int
TBrowserLib_CallBrCmdHook(
	TBrowserLib *self, 
	TBrowserCommand *in_cmd, 
	TBrowserReply *in_reply)
{
	TBrowserLibBrCmdHandler *cur;
	cur = self->fBrCmdHandlers;
	while (cur != slim_nil) {
		if (cur->fCode == in_cmd->fCommandID) {
			if (cur->fBrowserLibBrCmdProc){
				return (*cur->fBrowserLibBrCmdProc)(cur->fContext, in_cmd, in_reply);
			}
		}
		cur = cur->fNext;
	}
	return SLIM_E_NOTFOUND;
}

slim_int
BrowserLib_FindInclusionProc(slim_pix in_pix, TPageInclusion *incl, slim_opaque in_arg)
{
	slim_int result;
	iTContent *icontent;
	iTContentSpec *ispec;
	if (in_pix == slim_pix_nil || incl == slim_nil)
		return SLIM_FOREACH_E_CONTINUE;
	if(incl->fInclusionType != SLIM_PAGEINCL_TYPE_IMAGE)
		return SLIM_FOREACH_E_CONTINUE;
	if(incl->fContent == slim_nil )
		return SLIM_FOREACH_E_CONTINUE;
	if(!incl->fRequestURL)
		return SLIM_FOREACH_E_CONTINUE;
	if(TURLString_EqualUS(incl->fRequestURL, (TURLString)in_arg))
		return SLIM_FOREACH_E_BREAK;

	/* Check redirection */
	result = SLIM_FOREACH_E_CONTINUE;
	icontent = TContent_Lock(incl->fContent);
	if (icontent) {
		ispec = TContentSpec_Lock(icontent->fContentSpec);
		if (ispec) {
			if (ispec->fURL && TURLString_EqualUS(ispec->fURL, (TURLString)in_arg))
				result = SLIM_FOREACH_E_BREAK;
			TContentSpec_Unlock(icontent->fContentSpec);
		}
		TContent_Unlock(incl->fContent);
	}
	return result;
}

slim_pix
BrowserLib_FindInclusion(TPageDepot *self, TURLString in_url)
{
	if (!in_url)
		return slim_pix_nil;

	return TPageDepot_InclusionList_Foreach(self, slim_pix_nil, BrowserLib_FindInclusionProc, (slim_opaque)in_url);
}

slim_int
GIF_SkipDataSubblocks(slim_char *in_p, slim_int in_len, slim_char **out_p, slim_int *out_len,
							slim_char *in_pattern)
{
	slim_char *p = in_p;
	slim_int len = in_len;
	slim_int blocksize = 1;
	slim_int result = SLIM_FLAG_NONE; 
	slim_int pattern_len = 0; 
	slim_int match_len = 0; /* a length of substring matched in a prev subblock */
	slim_split_ss ss[2];

	if (in_pattern)
		pattern_len = slim_strlen(in_pattern);

	while (blocksize != 0) {
		if (len < 1)
			return result | SLIM_POLL_ERROR;
		blocksize = p[0];
		SLIM_SS_FORWARD(p, len, 1);
		if (len < blocksize)
			return result | SLIM_POLL_ERROR;
		if (blocksize != 0) {
			/* matching */
			if (in_pattern) {
				if (match_len > 0) {
					if (blocksize >= pattern_len - match_len) {
						if (slim_ss_streq_cs(p, pattern_len - match_len, in_pattern + match_len))
							result |= SLIM_FLAG_NO_REDISTRIBUTABLE;
					} else {
						if (slim_ss_streq_ss(p, blocksize, in_pattern + match_len, blocksize)) {
							match_len += blocksize;
							SLIM_SS_FORWARD(p, len, blocksize);
							continue;
						}
					}
				}
				match_len = 0;
				if (blocksize >= pattern_len) {
					SLIM_SPLIT_SS_SET(ss[0], p, blocksize);
					if (slim_splboth_str(ss, in_pattern))
						result |= SLIM_FLAG_NO_REDISTRIBUTABLE;
					match_len = pattern_len - 1;
				} else {
					match_len = blocksize;
				}
				for(; match_len > 0; match_len--) {
					if (slim_ss_streq_ss(p + blocksize - match_len, match_len, in_pattern, match_len))
						break;
				}
			}
			SLIM_SS_FORWARD(p, len, blocksize);
		}
	}
	*out_p = p;
	*out_len = len;
	return result;
}

slim_int
GIF89a_IsReDistributable(slim_char *in_p, slim_int in_len)
{
	slim_char *p;
	slim_int len, result, table_flag, table_size;

	result = SLIM_FLAG_NONE;

	p = in_p;
	len = in_len;
	/* Header */
	if (len < 6)
		return result | SLIM_POLL_ERROR;
	SLIM_SS_FORWARD(p, len, 6);
	/* Logical Screen Descriptor */
	if (len < 7)
		return result | SLIM_POLL_ERROR;
	table_flag = p[4] & 0x80;
	table_size = 3 * (1 << ((p[4] & 7) + 1));
	SLIM_SS_FORWARD(p, len, 7);
	if (table_flag) {
		if (len < table_size)
			return result | SLIM_POLL_ERROR;
		SLIM_SS_FORWARD(p, len, table_size);
	}
	/* Data */
	while(len > 0) {
		switch(p[0]) {
		case 0x2c:	/* Table-Based Image */
			/* Image Descriptor */
			if (len < 10)
				return result | SLIM_POLL_ERROR;
			table_flag = p[9] & 0x80;
			table_size = 3 * (1 << ((p[9] & 7) + 1));
			SLIM_SS_FORWARD(p, len, 10);
			/* Local Color Table */
			if (table_flag) {
				if (len < table_size)
					return result | SLIM_POLL_ERROR;
				SLIM_SS_FORWARD(p, len, table_size);
			}
			/* Image Data */
			if (len < 1)
				return result | SLIM_POLL_ERROR;
			SLIM_SS_FORWARD(p, len, 1);
			result |= GIF_SkipDataSubblocks(p, len, &p, &len, slim_nil);
			if (SLIM_POLL_FLAG(result))
				return result;
			break;
		case 0x21:
			SLIM_SS_FORWARD(p, len, 1);
			if (len < 1)
				return result | SLIM_POLL_ERROR;
			switch(p[0]) {
			case 0x01:	/* Plain Text Extension */
			case 0xf9:	/* Graphic Control Extension */
			case 0xff:	/* Application Extension */
			default:
				SLIM_SS_FORWARD(p, len, 1);
				result |= GIF_SkipDataSubblocks(p, len, &p, &len, slim_nil);
				if (SLIM_POLL_FLAG(result))
					return result;
				break;
			case 0xfe:	/* Comment Extension */
				SLIM_SS_FORWARD(p, len, 1);
				result |= GIF_SkipDataSubblocks(p, len, &p, &len, SLIM_T(BROWSERLIB_COMMENT_EXTENSION_COPYNO));
				if (SLIM_POLL_FLAG(result))
					return result;
				break;
			}
			break;
		default:
			goto trailer;
		}
	}
trailer:
	if (len < 1)
		return result | SLIM_POLL_ERROR;
	if (p[0] != 0x3b)
		return result | SLIM_POLL_ERROR;
	SLIM_SS_FORWARD(p, len, 1);
	return result;
}

slim_int
JPEG_IsReDistributable(slim_char *in_p, slim_int in_len)
{
	slim_char *p;
	slim_int len, blocklength, result;
	slim_split_ss ss[2];

	result = SLIM_FLAG_NONE;

	p = in_p;
	len = in_len;

	/* SOI */
	if (len < 2)
		return result | SLIM_POLL_ERROR;
	if (p[0] != 0xff || p[1] != 0xd8)
		return result | SLIM_POLL_ERROR;
	SLIM_SS_FORWARD(p, len, 2);

	while(len >= 4 && p[0] == 0xff) {
		switch(p[1]) {
		case 0xfe:	/* COM */
			blocklength = SLIM_PEEK_16_BE_UA(&p[2]);
			if (len < blocklength + 2)
				return result | SLIM_POLL_ERROR;
			/* Ugh!: ??? */
			SLIM_SPLIT_SS_SET(ss[0], p + 4, blocklength - 2);
			if (slim_splboth_str(ss, SLIM_T(BROWSERLIB_COMMENT_EXTENSION_COPYNO)))
				result |= SLIM_FLAG_NO_REDISTRIBUTABLE;
			SLIM_SS_FORWARD(p, len, blocklength + 2);
			break;
		case 0xda:	/* SOS */
			blocklength = SLIM_PEEK_16_BE_UA(&p[2]);
			if (len < blocklength + 2)
				return result | SLIM_POLL_ERROR;
			SLIM_SS_FORWARD(p, len, blocklength + 2);
			/* ECS */
			/* Ugh!: This source is right? */
			while(len > 0) {
				while(len > 0 && p[0] != 0xff)
					SLIM_SS_FORWARD(p, len, 1);
				if (len > 1 && (p[1] == 0x00 || (p[1] >= 0xd0 && p[1] <= 0xd7))) {
					/* 00 or RST */
					SLIM_SS_FORWARD(p, len, 2);
				} else
					break;
			}
			break;
		default:
			blocklength = SLIM_PEEK_16_BE_UA(&p[2]);
			if (len < blocklength + 2)
				return result | SLIM_POLL_ERROR;
			SLIM_SS_FORWARD(p, len, blocklength + 2);
			break;
		}
	}
	/* EOI */
	if (len < 2)
		return result | SLIM_POLL_ERROR;
	if (p[0] != 0xff || p[1] != 0xd9)
		return result | SLIM_POLL_ERROR;
	SLIM_SS_FORWARD(p, len, 2);
	return result;
}

slim_bool
ImageDecoder_IsReDistributable(slim_byte *in_buf, slim_int in_len)
{
	slim_int result;
	if (slim_ss_prefix_cs(in_buf, in_len, SLIM_T(BROWSERLIB_GIF_PREFIX_GIF89A))) {
		result = GIF89a_IsReDistributable(in_buf, in_len);
	} else if (slim_ss_prefix_cs(in_buf, in_len, SLIM_T(BROWSERLIB_GIF_PREFIX_GIF87A))) {
		result = SLIM_FLAG_NO_REDISTRIBUTABLE;
	} else if (slim_ss_prefix_cs(in_buf, in_len, SLIM_T(BROWSERLIB_JPEG_PREFIX)) && (in_buf[3] & 0xF0) >= 0xC0) {
		result = JPEG_IsReDistributable(in_buf, in_len);
	} else {
		result = SLIM_FLAG_NO_REDISTRIBUTABLE; /* unknown */
	}
	SLIM_ASSERT(SLIM_POLL_FLAG(result) == SLIM_FLAG_NONE);
	return !(result & SLIM_FLAG_NO_REDISTRIBUTABLE);
}

slim_bool
TBrowserLib_IsReDistributable(TBrowserLib *self,TContent in_content)
{
	slim_vhandle content;
	slim_char *p;
	slim_int len;
	slim_bool result;

	content = TContent_Content(in_content);
	len = TContent_CurrentLength(in_content);
	p = slim_vhandle_lock(content);
	result = ImageDecoder_IsReDistributable(p, len);
	slim_vhandle_unlock(content);
	return result;
}

slim_bool
TBrowserPane_ElementAttrValToRawString(
	TBrowserPane *self, 
	slim_pix in_pix,
	slim_char *in_name, 
	slim_int in_len, 
	TString *out_value)
{
	TPageOutline *outline = TBrowserPane_PageOutline(self);
	TOutlineItem *item = TPageOutline_LocateItem(outline, in_pix);
	slim_offlen val = {0,0};

	*out_value = slim_nil;
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
		if (TPageOutline_FindAttributeBySS(
			outline, 
			item->uElement.fAttrPix, 
			in_name, 
			in_len,
			/* SLIM_xxMLSCHEMA_ANON */(-1),
			&val.off,
			&val.len) != slim_false) {
			TPageOutline_UnlocateItem(outline, in_pix);
			if(val.off >= 0){
				slim_char *str = TPageOutline_LockContentString(outline, val.off);
				*out_value = String_NewSS(str, val.len);
				TPageOutline_UnlockContentString(outline);
			}
			return slim_true;
		}
	}
	TPageOutline_UnlocateItem(outline, in_pix);
	return slim_false;
}

TString
BrowserLib_ZapInvalidChars(TString in_str, slim_bool (*in_delim_proc)(TI18NChar *))
{
	slim_split_ss ss[2];
	TStringFormatCookie cookie;
	TString tmp;

	tmp = String_NewSS(SLIM_T(BROWSERLIB_STRING_NULL), 0);
	TString_StartFormat(tmp, &cookie);
	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(in_str), TString_Length(in_str));
	slim_ss_zapwhite(&ss[0].s, &ss[0].len);
	while (slim_i18n_splboth_delim_ctype(ss, SLIM_CHARSET_SHIFT_JIS, in_delim_proc)) {
		TString_FormatSS(tmp, &cookie, ss[1].s, ss[1].len);
		TString_FormatChar(tmp, &cookie, SLIM_C(' '));
	}
	TString_FormatSS(tmp, &cookie, ss[1].s, ss[1].len);
	TString_EndFormat(tmp, &cookie);
	TString_Unlock(in_str);

	return tmp;
}

slim_bool
BrowserLib_InvalidCharsForKanaAttr(TI18NChar *in_char)
{
	if (in_char->fType == SLIM_I18NCHAR_TYPE_ASCII
		|| in_char->fType == SLIM_I18NCHAR_TYPE_JP_KANA)
		return slim_false;
	return slim_true;
}

slim_bool
BrowserLib_InvalidCharsForEmailAttr(TI18NChar *in_char)
{
	if (in_char->fType == SLIM_I18NCHAR_TYPE_ASCII)
		return slim_false;
	return slim_true;
}

slim_bool
BrowserLib_InvalidCharsForTelbookAttr(TI18NChar *in_char)
{
	TI18NChar ucs_char;
	slim_int ucs;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_SHIFT_JIS:
		if(in_char->fBytes != 2 || in_char->fChar[0] < 0xF8)
			return slim_false;
		if(in_char->fChar[0] == 0xF8){
			return (0x9F <= in_char->fChar[1] && in_char->fChar[1] <= 0xFC);
		}else if(in_char->fChar[0] == 0xF9){
			return (0x40 <= in_char->fChar[1] && in_char->fChar[1] <= 0xFC && in_char->fChar[1] != 0x7F);
		}
		return slim_false;
	case SLIM_CHARSET_UTF_8:
		slim_i18n_convch_ucs_utf8_to_ucs4be(in_char, &ucs_char);
		if(ucs_char.fBytes < 4 || ucs_char.fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
			return slim_false;
		ucs = slim_i18n_ucs_ucs4_to_int(&ucs_char);
		return (0xE63E <= ucs && ucs <= 0xF7FF);
	default:
		return slim_false;
	}
}

TString
BrowserLib_EncodeMailToURL(TString in_str)
{
	TStringFormatCookie cookie;
	TString result;
	slim_split_ss ss[2];

	result = String_NewSS(SLIM_T(BROWSERLIB_STRING_NULL), 0);
	if (result == slim_nil)
		return slim_nil;
	TString_StartFormat(result, &cookie);
	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(in_str), TString_Length(in_str));
	TString_FormatSS(result, &cookie, SLIM_T(BROWSERLIB_SCHEME_MAILTO), 7); /* Ugh! */
	SLIM_SS_FORWARD(ss[0].s, ss[0].len, 7);
	while (slim_splbefore_delim(ss, SLIM_T(BROWSERLIB_DELIMITERS))) {
		TString_FormatEscapeSS(result, &cookie, ss[1].s, ss[1].len, slim_false);
		switch (ss[0].s[0]) {
		case SLIM_C('+'):
			TString_FormatSS(result, &cookie, SLIM_T("%2b"), 3);
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 1);
			break;
		case SLIM_C(' '):
			TString_FormatSS(result, &cookie, SLIM_T("%20"), 3);
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 1);
			break;
		default:
			TString_FormatChar(result, &cookie, ss[0].s[0]);
			SLIM_SS_FORWARD(ss[0].s, ss[0].len, 1);
			break;
		}
	}
	TString_FormatEscapeSS(result, &cookie, ss[1].s, ss[1].len, slim_false);
	
	TString_Unlock(in_str);
	TString_EndFormat(result, &cookie);

	return result;
}

void
TBrowserLibWindow_RefreshCountInc( TBrowserLibWindow *self )
{
	self->fCountRefresh++;
}

void
TBrowserLibWindow_RefreshCountReset( TBrowserLibWindow *self )
{
	self->fCountRefresh = 0;
}

slim_bool
TString_IsNoSave(TString in_value)
{
	/* Cache-ControlÉwÉbÉ_Å[ílämîF(no-store) */
	slim_char* value;
	slim_bool ret;
	value = TString_Lock(in_value);
	ret = slim_ss_istreq_cs(value, TString_Length(in_value),SLIM_T(HTTP_HEADER_CACHE_CONTROL_NOSTORE));
	TString_Unlock(in_value);
	return ret;
}

slim_int
TBrowserLib_InsertFileSchemePrefix(TBrowserLib *self, slim_char *in_url, slim_char **out_url)
{
	/* ÉXÉLÅ[ÉÄîªíË */
	slim_int scheme_length = slim_strlen(SLIM_T(BROWSERLIB_SCHEME_FILE));
	*out_url = slim_nil;
	if(!TBrowserLib_PropertyFileSchemePrefix(self))
		return SLIM_E_GENERIC;
	if (slim_ss_istreq_cs(
		in_url,
		scheme_length,
		SLIM_T(BROWSERLIB_SCHEME_FILE))) {
		/* "file:"ÇÃèÍçá */
		slim_int index = 0;
		slim_int in_url_length = slim_strlen(in_url);
		slim_int separator_count = 0;
		for (index = scheme_length;index < in_url_length;index++,separator_count++) {
			if (in_url[index] != SLIM_C(BROWSERLIB_PATH_SEPARATOR)
				|| separator_count >= BROWSERLIB_DEFAULTSEPARATOR_LENGTH) {
				if (separator_count < BROWSERLIB_SEPARATOR_MINLENGTH) {
					/* "file:"ÇÃå„Ç…ë±Ç≠'/'ÇÃêîÇ™BROWSERLIB_SEPARATOR_MINLENGTHñ¢ñûÇÕñ≥å¯ */
					return SLIM_E_OK;
				} else {
					slim_char *prefix = TString_Lock(TBrowserLib_PropertyFileSchemePrefix(self));
					slim_int prefix_length = slim_strlen(prefix);
					slim_int url_length = in_url_length + prefix_length + BROWSERLIB_DEFAULTSEPARATOR_LENGTH + 1;
					if (slim_ss_istreq_cs(in_url + index, prefix_length, prefix) == slim_false) {
						/* in_urlÇ…prefixÇ™ë∂ç›ÇµÇ»Ç¢èÍçá */
						*out_url = slim_memory_alloc(url_length);
						if (*out_url) {
							/* '0'Ç≈èâä˙âªÇµÇΩå„ÅA */
							/* "file:" + "///" + prefix("HazelFile:") + ÉpÉXãyÇ—ÉtÉ@ÉCÉãñºòAåã */
							*out_url = slim_strncat(
								slim_strcat(
									slim_memset(
										slim_strncat(
											slim_memset(*out_url, 0, url_length), 
											in_url, 
											scheme_length) + scheme_length, 
										BROWSERLIB_PATH_SEPARATOR, 
										BROWSERLIB_DEFAULTSEPARATOR_LENGTH), 
									prefix) - scheme_length, 
								in_url + index, 
								(in_url_length - index));
							
							if (in_url[in_url_length - 1] == BROWSERLIB_PATH_SEPARATOR) {
								/* in_urlÇÃññîˆÇ™'/'ÇÃèÍçáÇÕèúãé */
								(*out_url)[slim_strlen(*out_url) - 1] = '\0';
							}
						} else {
							TString_Unlock(TBrowserLib_PropertyFileSchemePrefix(self));
							return SLIM_E_NOMEM;
						}
					} else {
						/* in_urlÇ…prefixÇ™ë∂ç›Ç∑ÇÈèÍçáÇÕÉRÉsÅ[ */
						*out_url = slim_memory_alloc(in_url_length + 1);
						slim_memcpy(*out_url, in_url, in_url_length + 1);
					}
					TString_Unlock(TBrowserLib_PropertyFileSchemePrefix(self));
					return SLIM_E_OK;
				}
			}
		}
	}
	return SLIM_E_OK;
}

/** ÉtÉHÅ[ÉJÉXà⁄ìÆèàóù
 * @param self			ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane		ÉuÉâÉEÉUÉyÉCÉìÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_dir		à⁄ìÆï˚å¸
 * @param in_d			ÉXÉNÉçÅ[Éãó 
 * @param in_key		ÉLÅ[ÉRÅ[Éh
 * @retval BROWSERLIB_FOCUSMOVEíl
 */
slim_int 
TBrowserLib_FocusMove(
	TBrowserLib *self, 
	TBrowserPane *in_pane, 
	slim_int in_dir,
	slim_int in_key,
	slim_int in_char,
	slim_int in_modifier)
{
	slim_int result = BROWSERLIB_FOCUSMOVE_NOACTION;
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowserWindow *window = TBrowserPane_BrowserWindow(in_pane);
	TFocusMoveInfo info;
	TFocusHandler *handler = TBrowserLib_WindowFocusHandler(self,window);
	slim_int scroll;
	TBrowserLibWindow *libwindow;

	libwindow = TBrowserLib_FindLibWindow(self, window);

	slim_memset(&info, 0, sizeof(TFocusMoveInfo));

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	scroll = 0;
#endif
	switch(in_key){
		case SLIM_VK_HOME:
			TBrowser_PaneScrollTo(browser, in_pane, 0, 0);
			scroll = in_pane->fPageLayout.fDocumentHeight;
			break;
		case SLIM_VK_END:
			TBrowser_PaneScrollTo(browser, in_pane, 0, in_pane->fPageLayout.fDocumentHeight);
			scroll = in_pane->fPageLayout.fDocumentHeight;
			break;
		case SLIM_VK_LEFT:
		case SLIM_VK_RIGHT:
			scroll = TBrowserLibWindow_PropertyMoveWScroll(libwindow);
			break;
		case SLIM_VK_UP:
		case SLIM_VK_DOWN:
			scroll = TBrowserLibWindow_PropertyMoveHScroll(libwindow);
			break;
		case SLIM_VK_PAGE_UP:
		case SLIM_VK_PAGE_DOWN:
			scroll = TBrowserLibWindow_PropertyMovePageHScroll(libwindow);
			break;
		case SLIM_VK_TAB:
			handler = TBrowserLib_GetFocusHandlerJump(self);
			break;
#ifdef STB_PATCHES_242
		case SLIM_VK_ESCAPE:
			
			break;
#endif
		default:
			return slim_false;
	}
	TBrowser_FocusMoveInfo(TBrowserLib_Browser(self), in_pane->fBrowserWindow, &info, 0, 0);
	/* à⁄ìÆèàóù */
	if (in_key == SLIM_VK_PAGE_UP 
		|| in_key == SLIM_VK_PAGE_DOWN 
		|| in_key == SLIM_VK_HOME 
		|| in_key == SLIM_VK_END) {
		/* PageUp PageDown Home End*/
		TFocusHandler_SetXBasicScrollAmount(
			handler, 
			scroll, 
			SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);
		TFocusHandler_SetYBasicScrollAmount(
			handler, 
			scroll, 
			SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);
		/* HOME,ENDÇÃèÍçáèÌÇ…êÊì™Ç©ç≈å„ÇÃÉtÉHÅ[ÉJÉXÇ…ìñÇƒÇÈ*/
		if(	in_key == SLIM_VK_HOME || in_key == SLIM_VK_END){
			slim_pix target;
			slim_pix prev = slim_pix_nil;
			slim_int dir = SLIM_EVT_PREV;
			TFocusMoveInfo outinfo;
			if(in_key == SLIM_VK_END){
				dir = SLIM_EVT_NEXT;
			}
			target = TFocusMoveInfo_FocusTarget(&info,dir);
			while(target != slim_pix_nil){
				prev = target;
				TBrowser_FocusMoveInfoByTarget(browser,window,&outinfo,target,0,0);
				target = TFocusMoveInfo_FocusTarget(&outinfo,dir);
			}
			if(prev){
				TBrowser_SetFocus(browser,window,in_pane,prev,0,0);
			}
		}
		else{
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
			TBrowser_WindowMoveFocus(
				browser,
				TBrowserPane_BrowserWindow(in_pane),
				handler,
				in_dir,
				slim_nil);
#else
			TBrowser_WindowMoveFocus(
				browser,
				TBrowserPane_BrowserWindow(in_pane),
				handler,
				in_dir);
#endif
		}
	}
#ifdef STB_PATCHES_242
	else if(in_key == SLIM_VK_ESCAPE){	
		TBrowserPane *root_pane = TBrowserWindow_RootPane(window);
		if(info.fFocusedPane != root_pane ){
			TBrowserWindow_SetFocus(window, root_pane, slim_pix_nil);		
		}		
	}
#endif
	else {
		/* è„â∫ç∂âE */
		TFocusHandler_SetXBasicScrollAmount(
			handler, 
			scroll, 
			SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);
		TFocusHandler_SetYBasicScrollAmount(
			handler, 
			scroll, 
			SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL);
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
		TBrowser_WindowMoveFocus(
			browser,
			TBrowserPane_BrowserWindow(in_pane),
			handler,
			in_dir,
			slim_nil);
#else
		TBrowser_WindowMoveFocus(
			browser,
			TBrowserPane_BrowserWindow(in_pane),
			handler,
			in_dir);
#endif
	}
	TBrowserLib_CheckUpdateUIGuidance(self,in_pane);
	return result;
}

slim_int 
iTFilepChannel_DefaultDoOpen(iTFilepChannel *iself, TContentSpec in_spec, TURLString in_url)
{
	TFilepChannelClass *classe = (TFilepChannelClass *)iself->fBase.fClass;
	slim_char *file_scheme = slim_nil;
	slim_char *prefixed_url = slim_nil;
	slim_char *url = slim_nil;
	TString file, pref_file;
	TURLString pref_url;
	slim_int stream, poll;

	poll = iTFilepChannel_PrepareDoOpen(iself, in_spec, in_url, &file); 
	if(poll != SLIM_POLL_DONE){
		return poll;
	}

	/* file:ÉXÉLÅ[ÉÄîªíË */
	url = TURLString_Lock(in_url);
	if (slim_ss_istreq_cs(
		url,
		slim_strlen(SLIM_T(BROWSERLIB_SCHEME_FILE)),
		SLIM_T(BROWSERLIB_SCHEME_FILE)) == slim_false) {
		/* file:ÉXÉLÅ[ÉÄÇ≈ÇÕñ≥Ç¢ÇÃÇ≈fileÉXÉLÅ[ÉÄÇïtâ¡Ç∑ÇÈ */
		file_scheme = slim_memory_alloc(slim_strlen(SLIM_T(BROWSERLIB_SCHEME_FILE)) + slim_strlen(url) + 1);
		if (file_scheme) {
			file_scheme = slim_strncat(
				slim_strncat(
					slim_memset(
						file_scheme, 
						0, 
						slim_strlen(SLIM_T(BROWSERLIB_SCHEME_FILE)) + slim_strlen(url) + 1), 
					SLIM_T(BROWSERLIB_SCHEME_FILE), 
					slim_strlen(SLIM_T(BROWSERLIB_SCHEME_FILE)) + 1),
				url,
				slim_strlen(url) + 1);
		}
	} else {
		file_scheme = slim_memory_alloc(slim_strlen(url) + 1);
		if (file_scheme) {
			slim_memcpy(file_scheme, url, slim_strlen(url) + 1);
		}
	}
	TURLString_Unlock(in_url);
	if (file_scheme == slim_false) {
		TString_Delete(file);
		return SLIM_POLL_ERROR;
	}

	/* ÉvÉåÉtÉBÉbÉNÉXí«â¡ */
	if (TBrowserLib_InsertFileSchemePrefix(
		(TBrowserLib*)classe->fBase.fUserData,
		file_scheme,
		&prefixed_url) == SLIM_E_OK && prefixed_url) {

		pref_url = URLString_NewCS(prefixed_url);

		poll = iTFilepChannel_PrepareDoOpen(iself, in_spec, pref_url, &pref_file); 

		stream = (*classe->fFileOpenPeer)(TString_Lock(pref_file), SLIM_STREAM_READ);

		TString_Unlock(pref_file);
		TString_Delete(pref_file);
		TURLString_Delete(pref_url);
		slim_memory_free(prefixed_url);
	} else {
		slim_char		*fileName;
		slim_char		*fileNameWithoutParam;
		slim_char		*posPtr;

		fileName = TString_Lock(file);
		/* check for parameter in local file name (file-URL) */
		/* if so, remove them from file name */
		posPtr = slim_memchr( fileName, BROWSERLIB_PARAM_SEPARATOR, slim_strlen(fileName) );
		if ( posPtr != slim_nil ) {
			slim_int pos = posPtr - fileName;
			fileNameWithoutParam = slim_memory_zeroalloc(pos+1);
			slim_strncpy(fileNameWithoutParam, fileName, pos);
			stream = (*classe->fFileOpenPeer)( fileNameWithoutParam, SLIM_STREAM_READ);
			slim_memory_free(fileNameWithoutParam);
		}
		else {
			stream = (*classe->fFileOpenPeer)( fileName, SLIM_STREAM_READ);
		}
		TString_Unlock(file);
	}
	slim_memory_free(file_scheme);
	TString_Delete(file);
	if (stream == SLIM_FILEP_E_GENERIC) {
		TContentSpec_SetErrorCode(in_spec, SLIM_FILEP_E_OPEN);
		return SLIM_POLL_ERROR;
	}
	return iTFilepChannel_FinishDoOpen(iself, in_spec, stream);
}

static slim_bool
IsValidPluginImage(TPageInclusion_NPStream *in_incl)
{
	/* ÉCÉìÉNÉãÅ[ÉWÉáÉìÉ^ÉCÉvÇÃÉ`ÉFÉbÉN*/
	if (in_incl->fBase.fInclusionType != SLIM_PAGEINCL_TYPE_NSP_STREAM ||
		!in_incl->fBase.fContent)
		return slim_false;
	/* éÊìæäÆóπÉ`ÉFÉbÉN */
	if(!TContent_IsComplete(in_incl->fBase.fContent))
		return slim_false;
	return slim_true;
}

TContent
TBrowser_PaneBackgroundImageContent(TBrowser *self, TBrowserPane *in_pane)
{
	TPageInclusion_Image *incl;
	TPageEditor *editor;
	TPageDepot *depot;
	TContent content;
	slim_pix bgimage_pix, incl_pix;

	editor = TBrowserPane_PageEditor(in_pane);
	depot = TBrowserPane_PageDepot(in_pane);
	bgimage_pix = editor->fPageLayout->fCanvasStyle.fBackgroundImage;
	content = slim_nil;
	
	if (bgimage_pix){
		incl_pix = TPageDepot_ParentItem(depot, bgimage_pix);
		incl = TPageDepot_LockItem(depot, incl_pix);
		if(incl->fBase.fContent){
			if(TContent_CheckDone(incl->fBase.fContent)){
				content = incl->fBase.fContent;
			}
		}
		TPageDepot_UnlockItem(depot, incl_pix);
	}
	return content;
}

void TBrowserLib_SetBackUpCacheType(TBrowserLib *self,slim_int in_cachetype)
{
	if(!self->fCacheType){
		self->fCacheType = BrowserHistory_CacheMode(&TBrowserLib_Browser(self)->fBrowserHistoryClass);
		BrowserHistory_SetCacheMode(&TBrowserLib_Browser(self)->fBrowserHistoryClass,in_cachetype);
	}
}

void TBrowserLib_ReturnBackUpCacheType(TBrowserLib *self)
{
	if(self->fCacheType){
		BrowserHistory_SetCacheMode(&TBrowserLib_Browser(self)->fBrowserHistoryClass,self->fCacheType);
		self->fCacheType = 0;
	}
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃäeéÌÉLÅ[óLå¯ñ≥å¯èÛë‘ÇçƒåvéZÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ÉuÉâÉEÉUÉyÉCÉì
 * @param out_uiguidance ÉKÉCÉ_ÉìÉXèÓïÒ
 * @retval slim_bool  slim_true ê¨å˜
 *                    slim_false é∏îs
 */
slim_bool
TBrowserLib_DefaultUpdateUIGuidance(TBrowserLib *self, TBrowserPane *in_pane, slim_int *out_uiguidance)
{
	out_uiguidance = 0;
	return slim_true;
}

slim_bool TBrowserLib_IgnoreHttpHeaderStatusCode(TBrowserLib *self, slim_char* in_status)
{
	if (slim_ss_istreq_ss(in_status,
		slim_strlen(in_status),
		SLIM_T(BROWSERLIB_HTTP_HEADER_STATUS_NOTFOUND),
		slim_strlen(SLIM_T(BROWSERLIB_HTTP_HEADER_STATUS_NOTFOUND))))
		return !slim_false;
	return slim_false;
}

slim_int 
TBrowserLib_ProgressX(TBrowserLib *self)
{
	slim_int timeout, id, cur;
	slim_bool called;

#ifdef SLIM_CONFIG_DEBUG_PROGRESS_TIMES
	slim_int delta_null = 0;
	slim_int time_exit;
	slim_int time_enter = slimGetTickCount();
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_TIMES */

	if(self->fSuspend)
		return SLIM_INT_MAX;
	switch (self->fState) {
	case BROWSERLIB_STATE_NORMAL:
		TBrowserMain_SwitchToNormalProcess(&self->fBrowserMain);
		break;

	case BROWSERLIB_STATE_WAIT_REPLY:
		TBrowserMain_SwitchToLimitedProcess(&self->fBrowserMain);
		break;
	}
	called = slim_false;

check_timer:
	for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
		if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0) {
			cur = slimGetTickCount();
			if (self->fTimers[id].fTimeout == 0)
				self->fTimers[id].fTimeout = -1; /* don't call next time */
			self->fTimers[id].fTimeout -= cur - self->fTimers[id].fLast;
			self->fTimers[id].fLast = cur;
			if (self->fTimers[id].fTimeout <= 0) {
				called = slim_true;
				(*self->fTimers[id].fProc)(self->fTimers[id].fArg);
			}
		}
	}
	if (!called) {
		TBrowserMain_WakeUp(&self->fBrowserMain);
		called = slim_true; /* Don't goto twice. */
		goto check_timer;
	}
	/* re-check timeout */
	timeout = SLIM_INT_MAX;
	for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
		if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0)
			timeout = SLIM_MIN(timeout, self->fTimers[id].fTimeout);
	}

#ifdef SLIM_CONFIG_DEBUG_PROGRESS_TIMES
	time_exit = slimGetTickCount();
	if (time_exit == time_enter)
	{
		delta_null++;
	}
	else
	{
		if (delta_null != 0)
		{
			SLIM_DP(("[DEBUG_TIMING] TBrowserLib_ProgressX() %d times with delta_t == 0",delta_null));
			delta_null = 0;
		}
		SLIM_DP(("[DEBUG_TIMING] TBrowserLib_ProgressX() %12d (%6d)]",time_enter,(time_exit-time_enter)));
	}
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_TIMES */
	return timeout;
}

slim_bool
TBrowserLib_RenovateCheckAndAbort(TBrowserLib *self)
{
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
	TBrowserCommand *fCommand;
	slim_int num, no;
	TBrowserCommand peek_cmd;
	slim_bool ret = slim_false;
	TBrowserLibWindow *window;
	TBrowser *browser = TBrowserLib_Browser(self);
	/* Renovateèàóùé¿çsëOÇ…ä˘Ç…RenovateÉRÉ}ÉìÉhÇ™é¿çsíÜÇÃèÍçá */
	/* RenovateÉRÉ}ÉìÉhÇíÜé~Ç∑ÇÈÅB */
	TBrowserLib_LibWindowRenovateInit(self);
	num = TBrowser_CommandNum(browser);
	for (no=num-1;no>=0;no--) {
		if (!TBrowser_CommandPeek(browser, no, &peek_cmd)){
			continue;
		}
		if (peek_cmd.fCommandID != SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE) {
			continue;
		}
		/* ìØÇ∂windowÇÃRenovateÇÃÇ›ëjé~Ç∑ÇÈ */
		window = TBrowserLib_FindLibWindow(self,peek_cmd.u.RequestRenovate.fPane->fBrowserWindow);
		if(window){
			if(window->fRenovate){
				fCommand = TBrowser_CommandFetch(browser, no);
				if (fCommand && !TBrowserCommand_IsTidied(fCommand)){
					TBrowserCommand_Abort(fCommand);
					TBrowserCommand_Finalize(fCommand);
					ret = slim_true;
				}
			}
			else{
				window->fRenovate = slim_true;
			}
		}
	}
	TBrowserLib_LibWindowRenovateInit(self);
	return ret;
#else
	return slim_false;
#endif
}

/** ÉqÉXÉgÉäà⁄ìÆÇµÇÊÇ§Ç∆ÇµÇƒÇ¢ÇÈÉRÉìÉeÉìÉcÇÃÉÅÉ\ÉbÉhÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_n > 0 : frow , in_n < 0: back(ëOå„in_nÇÃílÇæÇØà⁄ìÆ)
 * @retval ÉÅÉ\ÉbÉh
 */
slim_int
TBrowserLib_CheckHistoryMethod(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n)
{
	TBrowserHistory *history;
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	slim_pix entry_pix, pane_pix;
	slim_int ret = SLIM_E_GENERIC;
	slim_int i;

	history = &(in_window->fHistory);
	entry_pix = history->fCurrentEntry;
	if (in_n > 0) {
		for (i = 0; i < in_n; i++) {
			entry_pix = TBrowserHistory_NextEntry(history, entry_pix);
			if (slim_pix_nil == entry_pix) {
				return SLIM_E_GENERIC;
			}
		}
	} else {
		for (i = in_n; i < 0; i++) {
			entry_pix = TBrowserHistory_PrevEntry(history, entry_pix);
			if (slim_pix_nil == entry_pix) {
				return SLIM_E_GENERIC;
			}
		}
	}
	entry = TBrowserHistory_LocateItem(history, entry_pix);
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(history, entry_pix);
	pane_node = TBrowserHistory_LockItem(history, pane_pix);
	if(pane_node){
		content_node = TBrowserHistory_LockItem(history, pane_node->fContent);
		if(content_node){
			ret = content_node->fMethod;
			TBrowserHistory_UnlockItem(history, pane_node->fContent);
		}
		TBrowserHistory_UnlockItem(history, pane_pix);
	}
	return ret;
}

slim_bool
TBrowserLib_MakeDownloadInfo(TBrowserLib *self,slim_int in_id,slim_pix in_helperpix,TBrowserLibDownloadInfo* out_info)
{
	TContentRequest req;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *s;
	TStreamContent content;
	iTContentSpec *iself;
	TBrowser* browser = TBrowserLib_Browser(self);

	if (out_info) {
		slim_memset(out_info, 0, sizeof(TBrowserLibDownloadInfo));
		out_info->fId = in_id;
		out_info->fHelperPix = in_helperpix;
		content = THelperApp_StreamContent(&browser->fHelperApp,in_helperpix);
		out_info->fType = TStreamContent_ContentType(content);
		out_info->fSuspending = slim_false;
		out_info->fHelperDownloadConsume = TBrowserLib_PropertyHelperDownloadConsume(self);
		out_info->fAborted = slim_false;
		iself = TContentSpec_Locate(TStreamContent_ContentSpec(content));
	
		TContentRequest_I18NInitializeUS(&req, iself->fClass, SLIM_CONTENT_CACHE_CACHEFIRST | SLIM_CONTENT_BY_USER, SLIM_HTTP_METHOD_GET, slim_nil, iself->fURL, SLIM_CHARSET_US_ASCII, slim_nil);
		
		/* DL ëŒè€Ç™ÉlÉbÉgÉèÅ[ÉNê⁄ë±Ç™ïKóvÇ©í≤ç∏ */
		s = TURLString_Lock(TContentRequest_URL(&req));
		slim_split_url_ss(s,TURLString_Length(TContentRequest_URL(&req)), ss);
		/* fileÉXÉLÅ[ÉÄÇÕëŒè€äOÇ…Ç∑ÇÈ */
		if(!slim_ss_istreq_cs(ss[SLIM_SPLITURL_SCHEME].s,ss[SLIM_SPLITURL_SCHEME].len,SLIM_T(BROWSERLIB_SCHEME_FILE))){
			out_info->fCache = !TContentRequest_IsNetworkConnectionRequired(&req);
		}
		TURLString_Unlock(TContentRequest_URL(&req));
		TContentSpec_Unlocate(TStreamContent_ContentSpec(content));
		TContentRequest_Finalize(&req);
	} else {
		return slim_false;
	}
	return slim_true;
}

/** TBrowserMainèâä˙âªä÷êîìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_proc ì¡éÍÇ»Mainèâä˙âªä÷êî
 */
void 
TBrowserLib_SetMainInitilizeProc(TBrowserLib* self,TBrowserLib_Main_InitializeProc in_proc)
{
	self->fMainInitializeProc = in_proc;
}

slim_bool 
TBrowserLib_DefaultNeedConnection(TBrowserLib *self, TBrowserWindow* in_window, TContentRequest* in_ContentRequest)
{
	slim_bool need_connection = slim_false;
	if (in_ContentRequest->fMethod == SLIM_CONTENT_METHOD_POST){
		return TContentRequest_IsNetworkConnectionRequired(in_ContentRequest);
	}
	/* âÊñ ÉÅÉÇÇ©Ç«Ç§Ç©îªíË */
    if(TBrowserLib_WindowIsContentPageSave(self, in_window) ){
		/* âÊñ ÉÅÉÇÇ™FlashÉRÉìÉeÉìÉcÇ≈Ç†ÇÍÇŒê⁄ë±Ç∑ÇÈ */
		if(( TContentRequest_By(in_ContentRequest) & SLIM_CONTENT_BY_EMBED ) != 0 ){
			need_connection = slim_true;
		}
		else{
			slim_char *s;
			slim_split_ss ss[SLIM_SPLITURL_SPLITS];
			s = TURLString_Lock(TContentRequest_URL(in_ContentRequest));
			slim_split_url_ss(s, TURLString_Length(TContentRequest_URL(in_ContentRequest)), ss);
			/* ÉtÉ@ÉCÉã,pictÉXÉLÅ[ÉÄÇÃîªíË */
			if(!slim_ss_istreq_cs(ss[SLIM_SPLITURL_SCHEME].s,ss[SLIM_SPLITURL_SCHEME].len,SLIM_T(BROWSERLIB_SCHEME_FILE)) &&
				!slim_ss_istreq_cs(ss[SLIM_SPLITURL_SCHEME].s,ss[SLIM_SPLITURL_SCHEME].len,SLIM_T(BROWSERLIB_SCHEME_PICT))){
				TContent cont;
				/* ÉRÉìÉeÉìÉcÇäJÇ¢ÇƒÇ›ÇƒTContentÇ™éÊÇÍÇÍÇŒÅAÇªÇÍÇÕÉyÅ[ÉWÉÅÉÇÇ…ë∂ç›Ç∑ÇÈÇ∆Ç¢Ç§éñ */
				if(Content_Open(in_ContentRequest->fClass, in_ContentRequest, &cont) == SLIM_E_OK){
					if(!TContent_Content(cont)){
						need_connection = slim_true;
					}
					TContent_Close(cont);
				}
			}
			else{
				/* ÉtÉ@ÉCÉãÉXÉLÅ[ÉÄÇ»ÇÁÇŒê⁄ë±ÇÃïKóvÇ»Çµ */
				need_connection = slim_false;
			}
			TURLString_Unlock(TContentRequest_URL(in_ContentRequest));
		}
	}
	else{
		need_connection = TContentRequest_IsNetworkConnectionRequired(in_ContentRequest);
	}
	return need_connection;
}

void
TBRLocalParam_BrowserLib_LocalParam_Tidy(TBRLocalParam *self)
{
	/*Local paramÇ…allocÇ∑ÇÈï®Ç™èoóàÇΩÇÃÇ»ÇÁÅAÇ±Ç±Ç…âï˙èàóùÇãLèqÇ∑ÇÈ*/
}

void
TBrowserLibWindow_InitProperty(TBrowserLibWindowProperty *self, TBrowserLibProperty *in_libproperty)
{
	self->fMovePageHScroll = in_libproperty->fMovePageHScroll;
	self->fMovePageWScroll = in_libproperty->fMovePageWScroll;
	self->fMoveHScroll = in_libproperty->fMoveHScroll;
	self->fMoveWScroll = in_libproperty->fMoveWScroll;
}

slim_bool
TBrowserLib_BrowserWindow_Init(TBrowserLib *self, TBrowserWindow *in_window, TBrowserWindow *in_parent_window)
{
	/* BrowserWindowÇÃèâä˙âªéûÇ…åƒÇ—èoÇ≥ÇÍÇÈ
	   Ç±Ç±Ç≈ÅALibWindowÇ÷ÇÃåqÇ¨çûÇ›ÇçsÇ§ */
	TBrowserLibWindow *lw, *parent_libwindow;
	slim_int i=0;

	lw = slim_memory_zeroalloc(sizeof(TBrowserLibWindow));
	if (lw == slim_nil) {
		return slim_false;
	}

	if (slim_nil == in_parent_window) {
		/* TBrowesrLibWindowÇÃèâä˙ílê›íË */
		lw->fPreferedContentType = SLIM_MIME_UNCERTAIN;
		for (i=0; i<BROWSERLIB_RENDERINGMODES; i++) {
			lw->fFocusHandler[i] = self->fFocusHandler[i];
		}
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		lw->fPointerMode = BROWSERLIB_POINTERMODE_UNUSED;
#endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
		TBrowserLibWindow_InitProperty(&lw->fProperty, &self->fProperty);
	} else {
		/* åpè≥å≥LibWindowÇÃê›íËílÇÃà¯åpÇ¨ */
		parent_libwindow = TBrowserLib_FindLibWindow(self, in_parent_window);
		lw->fPreferedContentType = SLIM_MIME_UNCERTAIN;
		for (i=0; i<BROWSERLIB_RENDERINGMODES; i++) {
			lw->fFocusHandler[i] = parent_libwindow->fFocusHandler[i];
		}
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		lw->fPointerMode = parent_libwindow->fPointerMode;
#endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
		slim_memcpy(&lw->fProperty, &parent_libwindow->fProperty, sizeof(TBrowserLibWindowProperty));
	}
#ifdef SLIM_CONFIG_USE_PLATE
	TPWSWindowEventListener_Initialize(&lw->fKeyEventListener, in_window);
#else
	TAWSWindowEventListener_Initialize(&lw->fKeyEventListener, in_window);
#endif
	lw->fSaveImageContent = slim_nil;

	/* ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇ…í«â¡ */
	TBrowserLib_AddLibWindow(self, lw, in_window);
	return slim_true;
}

void
TBrowserLib_BrowserWindow_Tidy(TBrowserLib *self,TBrowserWindow *in_window)
{
	TBrowserLibWindow *lw;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	/* LibWindowÇ©ÇÁÇÃêÿÇËó£Çµ&âï˙èàóù */
	SLIM_ASSERT(lw->fSaveImageContent == slim_nil);

#ifdef SLIM_CONFIG_USE_PLATE
	TPWSEventListener_Finalize(&lw->fKeyEventListener);
#else
	TAWSEventListener_Finalize(&lw->fKeyEventListener);
#endif

	/* ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇ©ÇÁçÌèú */
	TBrowserLib_DeleteLibWindow(self, in_window);
}

slim_bool
BrowserWindow_Init(
	TBrowserWindow *self,
	TBrowserWindowClass *in_class,
	TBrowser *in_browser,
	TAWSWindow in_aws_mainframe,
	TAWSSplitter in_aws_splitter,
	TAWSPane in_aws_pane,
	TBrowserWindow *in_parent_window,
	slim_int in_device_type)
{
	TBrowserLib* lib = TBrowser_BrowserLib(in_browser);
#ifdef SLIM_CONFIG_USE_HBBTV_BROADCAST_INDEP_FIX
	if(self)
		self->fAppMgr=slim_nil;
#endif
	if(lib->fWindowDefaultInitProc){
		if(!(lib->fWindowDefaultInitProc(self,in_class,in_browser,in_aws_mainframe,in_aws_splitter,in_aws_pane,in_parent_window,in_device_type))){
			return slim_false;
		}
	}
	return 	TBrowserLib_BrowserWindow_Init(lib, self, in_parent_window);
}

void
BrowserWindow_Tidy(TBrowserWindow *self)
{
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	TBLibSwiftNaviParam *param;
	TBrowserWindow_SwiftNavi_NotifyEndScrollProc backup;
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */
	TBrowserLib* lib = 	TBrowser_BrowserLib(TBrowserWindow_Browser(self));

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	/* Tidy swift */
	param = TBrowserLib_SwiftNaviParam(lib);
	if (param->fContext.fWindow == self) {
		backup = TSwiftNaviSetting_SetNotifyEndScrollProc(&param->fSetting, slim_nil);
		TSwiftNaviContext_Brake(&param->fContext);
		TSwiftNaviSetting_SetNotifyEndScrollProc(&param->fSetting, backup);
	}
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */
	TBrowserLib_BrowserWindow_Tidy(lib, self);
	if(lib->fWindowDefaultTidyProc){
		lib->fWindowDefaultTidyProc(self);
	}
}

slim_bool
BrowserViewerWindow_Init(
	TBrowserWindow *self,
	TBrowserWindowClass *in_class,
	TBrowser *in_browser,
	TAWSWindow in_aws_mainframe,
	TAWSSplitter in_aws_splitter,
	TAWSPane in_aws_pane,
	TBrowserWindow *in_parent_window,
	slim_int in_device_type)
{
	TBrowserLib* lib = TBrowser_BrowserLib(in_browser);
	if(lib->fViewerWindowDefaultInitProc){
		if(!(lib->fViewerWindowDefaultInitProc(self,in_class,in_browser,in_aws_mainframe,in_aws_splitter,in_aws_pane,in_parent_window,in_device_type))){
			return slim_false;
		}
	}
	return 	TBrowserLib_BrowserWindow_Init(lib, self, in_parent_window);
}

void
BrowserViewerWindow_Tidy(TBrowserWindow *self)
{
	TBrowserLib* lib = 	TBrowser_BrowserLib(TBrowserWindow_Browser(self));
	TBrowserLib_BrowserWindow_Tidy(lib, self);
	if(lib->fViewerWindowDefaultTidyProc){
		lib->fViewerWindowDefaultTidyProc(self);
	}
}

static void 
History_Update(TBrowserHistory *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	TBrowserLib *lib = TBrowser_BrowserLib(self->fBrowser);
	TBrowserLib_Function_UpdateHistory(lib,self,in_pane,in_req);
}

void
TBrowserLib_SetLastProgressPercent(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_percent)
{
	TBrowserLibWindow *lw;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	lw->fLastProgressPercent = in_percent;
}

slim_int
TBrowserLib_LastProgressPercent(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibWindow *lw;
	slim_int res;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	res = lw->fLastProgressPercent;

	return res;
}

static slim_int
TCert_IssuerRDN(TCert *self, slim_int in_attr, TBrowserLibRDNInfo *out_issuer)
{
	slim_char *substr;

	SLIM_ASSERT(out_issuer != slim_nil);
	if (out_issuer == slim_nil) {
		return SLIM_E_INVAL;
	}

	if (in_attr >= SLIM_ARRAYSIZE(cBrwlib_CertNameInfo)) {
		return SLIM_E_INVAL;
	}

	if (TCert_BeginPeekIssuerRDN(self, cBrwlib_CertNameInfo[in_attr])) {
		out_issuer->fLen = TCert_PeekIssuerRDN(self, &substr);
		if (out_issuer->fLen > 0) {
			out_issuer->fName = slim_memory_zeroalloc(out_issuer->fLen * sizeof(slim_char));
			if (out_issuer->fName == slim_nil) {
				TCert_EndPeekIssuerRDN(self);
				return SLIM_E_NOMEM;
			}
			slim_memcpy(out_issuer->fName, substr, out_issuer->fLen);
		} else {
			out_issuer->fName = slim_nil;
		}
		out_issuer->fStrType = TCert_PeekIssuerRDNStrType(self);
		TCert_EndPeekIssuerRDN(self);
	} else {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

static slim_int
TCert_SubjectRDN(TCert *self, slim_int in_attr, TBrowserLibRDNInfo *out_subject)
{
	slim_char *substr;

	SLIM_ASSERT(out_subject != slim_nil);
	if (out_subject == slim_nil) {
		return SLIM_E_INVAL;
	}

	if (in_attr >= SLIM_ARRAYSIZE(cBrwlib_CertNameInfo)) {
		return SLIM_E_INVAL;
	}

	if (TCert_BeginPeekSubjectRDN(self, cBrwlib_CertNameInfo[in_attr])) {
		out_subject->fLen = TCert_PeekSubjectRDN(self, &substr);
		if (out_subject->fLen > 0) {
			out_subject->fName = slim_memory_zeroalloc(out_subject->fLen * sizeof(slim_char));
			if (out_subject->fName == slim_nil) {
				TCert_EndPeekSubjectRDN(self);
				return SLIM_E_NOMEM;
			}
			slim_memcpy(out_subject->fName, substr, out_subject->fLen);
		} else {
			out_subject->fName = slim_nil;
		}
		out_subject->fStrType = TCert_PeekSubjectRDNStrType(self);
		TCert_EndPeekSubjectRDN(self);
	} else {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

static slim_int
TCert_SerialNumber(TCert *self, TBrowserLibSerialNumber *out_serial_num)
{
	slim_char *substr;

	SLIM_ASSERT(out_serial_num != slim_nil);
	if (out_serial_num == slim_nil) {
		return SLIM_E_INVAL;
	}
	out_serial_num->fLen = TCert_PeekSerialNumber(self, &substr);
	if (out_serial_num->fLen > 0) {
		out_serial_num->fNumber = slim_memory_zeroalloc(out_serial_num->fLen * sizeof(slim_char));
		if (out_serial_num->fNumber == slim_nil) {
			return SLIM_E_NOMEM;
		}
		slim_memcpy(out_serial_num->fNumber, substr, out_serial_num->fLen);
	} else {
		out_serial_num->fNumber = slim_nil;
	}
	return SLIM_E_OK;
}

static TBrowserLibMouseEvent*
TBrowserLib_WindowLastMouseEvent(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibWindow* libWindow = TBrowserLib_FindLibWindow(self, in_window);
	return &libWindow->fLastMouseEvent;
}

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
/* BLib SwiftNavi impl */
static TSwiftNaviTimerID
TBrowserLib_SwiftNaviSetTimer(TSwiftNaviTimerEngine self, slim_int in_hz, void (*in_proc)(TSwiftNaviTimerArg), TSwiftNaviTimerArg in_arg)
{
	TBrowserLib *brwlib = (TBrowserLib*)self;
	struct TBrowserLibTimer_ *timer;

	timer = &TBrowserLib_SwiftNaviParam(brwlib)->fTimer;

	if (timer->fProc == slim_nil) {
		timer->fProc = (BrowserTimer_TimerProc)in_proc;
		timer->fArg = in_arg;
		timer->fTimeout = in_hz;
		timer->fLast = slimGetTickCount();

		return (TSwiftNaviTimerID)self;
	}
	SLIM_ASSERT(slim_false);
	return (TSwiftNaviTimerID)0;
}

static void
TBrowserLib_SwiftNaviKillTimer(TSwiftNaviTimerEngine self, TSwiftNaviTimerID in_id)
{
	TBrowserLib *brwlib;
	struct TBrowserLibTimer_ *timer;

	if (in_id == (TSwiftNaviTimerID)self) {
		brwlib = (TBrowserLib*)self;
		timer = &TBrowserLib_SwiftNaviParam(brwlib)->fTimer;
		timer->fProc = slim_nil;
	}
}

static slim_int
TBrowserLib_SwiftNaviProgress(TBrowserLib *self)
{
	slim_int timeout, cur;
	struct TBrowserLibTimer_ *timer;

	timeout = SLIM_INT_MAX;
	timer = &TBrowserLib_SwiftNaviParam(self)->fTimer;
	if (timer->fProc != slim_nil) {
		cur = slimGetTickCount();
		timer->fTimeout -= cur - timer->fLast;
		timer->fLast = cur;
		if (timer->fTimeout == 0)
			timer->fTimeout = -1; /* don't call next time */
		if (timer->fTimeout < 0) {
			(*timer->fProc)(timer->fArg);
		}
		if (timer->fProc != slim_nil)
			timeout = SLIM_MIN(timeout, SLIM_MAX(0, timer->fTimeout));
	}
	return timeout;
}

static void
TBrowserLib_TidySwiftNaviTimer(TBrowserLib *self)
{
	TBrowserLib_SwiftNaviParam(self)->fTimer.fProc = slim_nil;
	TBrowserLib_SwiftNaviParam(self)->fTimer.fArg = slim_nil;
	TBrowserLib_SwiftNaviParam(self)->fTimer.fTimeout = 0;
	TBrowserLib_SwiftNaviParam(self)->fTimer.fLast = 0;
}

slim_bool
TBrowserWindow_BLibSwiftNavi_NotifyStartScroll(TBrowserWindow *in_window)
{
	TFocusMoveInfo cur_info;
	TBrowserLib *lib;
	TBLibSwiftNaviParam *param;
	slim_int res, pointer_mode;

	SLIM_ASSERT(in_window != slim_nil);
	lib = TBrowser_BrowserLib(TBrowserWindow_Browser(in_window));
	SLIM_ASSERT(lib != slim_nil);
	param = TBrowserLib_SwiftNaviParam(lib);
	param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	res = TBrowserLib_WindowPointerMode(lib, in_window, &pointer_mode);
	if (res != SLIM_E_OK)
		return slim_true;
	switch (pointer_mode) {
	case BROWSERLIB_POINTERMODE_NORMAL:
		if (TBrowserLib_WindowIsSmartFocusHandlerEnabled(lib, in_window)) {
			TBrowser_FocusMoveInfo(TBrowserWindow_Browser(in_window), in_window, &cur_info, 0, 0);
			TRect_SetRect(&param->fPrevFocusRect, &cur_info.fFocusedTargetRect);
		}
		break;
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	case BROWSERLIB_POINTERMODE_VP:
		TBrowserLib_PlateVP_WindowEnableVP(TBrowser_BrowserLib(TBrowserWindow_Browser(in_window)), in_window, slim_false);
		break;
#endif
	default:
		break;
	}
	return slim_true;
}

/* imp in nf_browser_swiftnavi.c */
slim_bool TBrowserPane_IsFrameSetFX(TBrowserPane *self);

slim_bool
TBrowserWindow_BLibSwiftNavi_NotifyScroll(TBrowserWindow *in_window, slim_int in_dx, slim_int in_dy)
{
	TBrowser *browser;
	TBrowserLib *brwlib;
	TBLibSwiftNaviParam *param;
	TBrowserPane *pane;
	slim_int dx, dy, ox, oy, ret, mode;

	browser = TBrowserWindow_Browser(in_window);
	brwlib = TBrowser_BrowserLib(browser);
	param = TBrowserLib_SwiftNaviParam(brwlib);
	if (SLIM_ABS(in_dx) > SLIM_ABS(in_dy)) {
		if (in_dx > 0)
			param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_LEFT;
		else
			param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_RIGHT;

		if (in_dy > 0)
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_BOTTOM;
		else if (in_dy < 0)
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_TOP;
		else
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	} else {
		if (in_dy > 0)
			param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_TOP;
		else
			param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_BOTTOM;

		if (in_dx > 0)
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_LEFT;
		else if (in_dx < 0)
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_RIGHT;
		else
			param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	}
	dx = in_dx;
	dy = in_dy;
	pane = in_window->fFocusedPane;
	ret = TBrowserLib_WindowRenderingMode(brwlib, in_window, &mode);
	if (ret == SLIM_E_OK) {
		if (mode != BROWSERLIB_RENDERINGMODE_DESKTOP)
			pane = TBrowserWindow_RootPane(in_window);
		else if (pane == slim_nil || TBrowserPane_IsFrameSetFX(pane))
			pane = TBrowserWindow_RootPane(in_window);
	}
	ox = pane->fPageLayout.fDisplayLeft;
	oy = pane->fPageLayout.fDisplayTop;
	TBrowser_PaneScrollBy(browser, pane, dx, dy);
	dx -= (pane->fPageLayout.fDisplayLeft - ox);
	dy -= (pane->fPageLayout.fDisplayTop - oy);
	return (dx != in_dx || dy != in_dy);
}

static slim_bool
TBrowserWindow_BLibSwiftNavi_CalcDirectionInfos(TBrowserWindow *in_window, TRect *out_rect, slim_int *out_maindir)
{
	TBrowserPane *root_pane;
	TBLibSwiftNaviParam *param;
	TPageLayout *layout;
	TRect rect;
	slim_int ringht, bottom;

	root_pane = TBrowserWindow_RootPane(in_window);
	layout = &root_pane->fPageLayout;
	ringht = layout->fViewPortWidth;
	bottom = layout->fViewPortHeight;
	param = TBrowserLib_SwiftNaviParam(TBrowser_BrowserLib(TBrowserWindow_Browser(in_window)));
	TRect_SetXYWH(&rect, 0, 0, 0, 0);
	switch (param->fMainMoveDir) {
	case SLIM_SMART_FOCUS_TARGET_TOP:
		if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_LEFT)
			TRect_SetXYWH(&rect, 0, 0, 10, 10);
		else if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_RIGHT)
			TRect_SetXYWH(&rect, ringht, 0, 10, 10);
		else
			SLIM_ASSERT(param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_NONE);
			TRect_SetXYWH(&rect, param->fPrevFocusRect.fX, 0, 10, 10);
		break;
	case SLIM_SMART_FOCUS_TARGET_BOTTOM:
		if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_LEFT)
			TRect_SetXYWH(&rect, 0, bottom, 10, 10);
		else if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_RIGHT)
			TRect_SetXYWH(&rect, ringht, bottom, 10, 10);
		else
			SLIM_ASSERT(param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_NONE);
			TRect_SetXYWH(&rect, param->fPrevFocusRect.fX, bottom, 10, 10);
		break;
	case SLIM_SMART_FOCUS_TARGET_LEFT:
		if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_TOP)
			TRect_SetXYWH(&rect, 0, 0, 10, 10);
		else if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_BOTTOM)
			TRect_SetXYWH(&rect, 0, bottom, 10, 10);
		else
			SLIM_ASSERT(param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_NONE);
			TRect_SetXYWH(&rect, 0, param->fPrevFocusRect.fY, 10, 10);
		break;
	case SLIM_SMART_FOCUS_TARGET_RIGHT:
		if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_TOP)
			TRect_SetXYWH(&rect, ringht, 0, 10, 10);
		else if (param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_BOTTOM)
			TRect_SetXYWH(&rect, ringht, bottom, 10, 10);
		else
			SLIM_ASSERT(param->fSubMoveDir == SLIM_SMART_FOCUS_TARGET_NONE);
			TRect_SetXYWH(&rect, ringht, param->fPrevFocusRect.fY, 10, 10);
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	*out_rect = rect;
	*out_maindir = param->fMainMoveDir;

	return slim_true;
}

void
TBrowserWindow_BLibSwiftNavi_NotifyEndScroll(TBrowserWindow *in_window)
{
	TRect rect;
	TBrowserLibMouseEvent event, *last_event;
	TPointerHandler *pointer_handler;
	TFocusHandler *focus_handler;
	TBrowserLib *brwlib;
	TBrowserPane *biggest_pane;
	slim_int res, pointer_mode, rendering_mode;
	slim_int x, y, dir;
	slim_bool ok;

	SLIM_ASSERT(in_window != slim_nil);
	brwlib = TBrowser_BrowserLib(TBrowserWindow_Browser(in_window));
	SLIM_ASSERT(brwlib != slim_nil);
	res = TBrowserLib_WindowPointerMode(brwlib, in_window, &pointer_mode);
	if (res != SLIM_E_OK)
		return;
	switch (pointer_mode) {
	case BROWSERLIB_POINTERMODE_NORMAL:
		focus_handler = TBrowserLib_WindowFocusHandler(brwlib, in_window);
		if (focus_handler == &(brwlib->fDefaultFocusHandler))
			break; /* not SmartFocusHandler */
		if (TBrowserWindow_BLibSwiftNavi_CalcDirectionInfos(in_window, &rect, &dir) != slim_false) {
			/* This should be SLIM_SMART_FOCUS_TARGET_CENTER */
			res = TBrowserLib_WindowRenderingMode(brwlib, in_window, &rendering_mode);
			if (res == SLIM_E_OK && rendering_mode != BROWSERLIB_RENDERINGMODE_DESKTOP) {
				biggest_pane = SmartFocusHandler_BiggestPaneInView(in_window);
				SmartFocusHandler_AutoSetFocus(focus_handler, biggest_pane, &rect, dir);
			} else {
				SmartFocusHandler_AutoSetFocus(focus_handler, TBrowserWindow_FocusedPane(in_window), &rect, dir);
			}
		}
		break;
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	case BROWSERLIB_POINTERMODE_VP:
		TBrowserLib_PlateVP_WindowEnableVP(brwlib, in_window, slim_true);
		pointer_handler = TBrowser_PlateVP_PointerHandler(TBrowserWindow_Browser(in_window));
		ok = TPointerHandler_GetPointerStates(pointer_handler, in_window, &x, &y, slim_nil, slim_nil);
		if (ok) {
			TPointerHandler_WindowMoveCursorTo(pointer_handler, in_window, x, y);
		}
		break;
#endif
	case BROWSERLIB_POINTERMODE_DEVICE:
		last_event = TBrowserLib_WindowLastMouseEvent(brwlib, in_window); /* accessing without memory allocation is safe */
		event.fID = SLIM_EVENT_MOUSEMOVE;
		event.fX = last_event->fX;
		event.fY = last_event->fY;
		event.fModifiers = last_event->fModifiers;
		TBrowserLib_WindowEmitMouseEvent(brwlib, in_window, brwlib->fUIEventHandler, &event);
		break;
	default:
		break;
	}
}

static void
TBrowserLib_InitializeSwiftNaviParam(TBrowserLib *self)
{
	TBLibSwiftNaviParam *param;

	/* prepare timer */
	TBrowserLib_TidySwiftNaviTimer(self);

	param = TBrowserLib_SwiftNaviParam(self);
	/* init setting */
	TSwiftNaviSetting_Initialize(&param->fSetting, (TSwiftNaviTimerEngine)self, (TSwiftNaviTimerEngine_SetTimerProc)TBrowserLib_SwiftNaviSetTimer, (TSwiftNaviTimerEngine_KillTimerProc)TBrowserLib_SwiftNaviKillTimer);
	TSwiftNaviSetting_SetNotifyStartScrollProc(&param->fSetting, (TBrowserWindow_SwiftNavi_NotifyStartScrollProc)TBrowserWindow_BLibSwiftNavi_NotifyStartScroll);
	TSwiftNaviSetting_SetNotifyEndScrollProc(&param->fSetting, (TBrowserWindow_SwiftNavi_NotifyEndScrollProc)TBrowserWindow_BLibSwiftNavi_NotifyEndScroll);
	TSwiftNaviSetting_SetNotifyScrollProc(&param->fSetting, (TBrowserWindow_SwiftNavi_NotifyScrollProc)TBrowserWindow_BLibSwiftNavi_NotifyScroll);

	/* init context */
	TSwiftNaviContext_Initialize(&param->fContext, &param->fSetting);

	/* BLib expansion */
	param->fMainMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	param->fSubMoveDir = SLIM_SMART_FOCUS_TARGET_NONE;
	TRect_SetXYWH(&param->fPrevFocusRect, 0, 0, 0, 0);
}

static void
TBrowserLib_FinalizeSwiftNaviParam(TBrowserLib *self)
{
	TBLibSwiftNaviParam *param;

	param = TBrowserLib_SwiftNaviParam(self);

	/* finalize context */
	TSwiftNaviContext_Finalize(&param->fContext);
	/* finalize setting */
	TSwiftNaviSetting_Finalize(&param->fSetting);
	/* finalize timer */
	TBrowserLib_TidySwiftNaviTimer(self);
}

slim_int
TBrowserLib_SwiftNaviSetFirstVelocity(TBrowserLib *self, slim_int in_fv)
{
	return TSwiftNaviSetting_SetFirstVelocity(&TBrowserLib_SwiftNaviParam(self)->fSetting, in_fv);
}

slim_int
TBrowserLib_SwiftNaviSetFriction(TBrowserLib *self, slim_int in_friction)
{
	return TSwiftNaviSetting_SetFriction(&TBrowserLib_SwiftNaviParam(self)->fSetting, in_friction);
}

slim_int
TBrowserLib_SwiftNaviSetProcessCycle(TBrowserLib *self, slim_int in_cycle)
{
	return TSwiftNaviSetting_SetProcessCycle(&TBrowserLib_SwiftNaviParam(self)->fSetting, in_cycle);
}
#endif /* BROWSERLIB_CONFIG_USE_SWIFTNAVI */

#if defined SLIM_CONFIG_USE_VFDOMEXTENSION && defined SLIM_CONFIG_DEBUG
extern slim_bool TBrowser_Debug_SetVFDOMExternalInterface(TBrowser *self);
extern slim_bool TBrowser_Debug_SetVFDOMFavouritesInterface(TBrowser *self);
#endif /* end SLIM_CONFIG_USE_VFDOMEXTENSION && SLIM_CONFIG_DEBUG */

/*-----API-----*/

/*-----èâä˙âªèIóπèàóùãyÇ—äeéÌê›íË-----*/

/** ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃèâä˙âª
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_browser TBrowserÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_aws AWS Interface
 * @param in_embed_aws Embed AWS Interface
 * @param in_pixmap_type AWSÇ™ÉTÉ|Å[ÉgÇ∑ÇÈÉøñ≥ÇµÇÃÉJÉâÅ[ÉtÉHÅ[É}ÉbÉg
 * @param in_alpha_pixmap_type AWSÇ™ÉTÉ|Å[ÉgÇ∑ÇÈÉøóLÇËÇÃÉJÉâÅ[ÉtÉHÅ[É}ÉbÉg
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_Initialize(TBrowserLib *self, TBrowser *in_browser, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed_aws, slim_int in_pixmap_type, slim_int in_alpha_pixmap_type)
{
	TBrowser *browser;
	TBrowserLibPvEnhancingFunc* func;
	slim_pix pix;
	TBrowserLib_LocalParam *param,new_param;
	slim_int i=0;
	/*slim_int mime_type_id;*/

	self->fBrowser = in_browser;
	browser = TBrowserLib_Browser(self);
	TBrowser_SetAWSInterface(browser, in_aws, in_embed_aws);
	TBrowser_SetNativePixelMapType(browser, SLIM_WWWPIXMAP_RGB32, in_pixmap_type);
	TBrowser_SetNativePixelMapType(browser, SLIM_WWWPIXMAP_ARGB32, in_alpha_pixmap_type);
	TBrowser_RegisterChannel(browser, SLIM_URL_SCHEME_HTTP,  (TContentChannelClass *)&browser->fHTTPChannelClass);
	TBrowser_RegisterChannel(browser, SLIM_URL_SCHEME_HTTPS, (TContentChannelClass *)&browser->fHTTPChannelClass);
	URLSchemeInfo_Register(&browser->fURLSchemeInfoClass, SLIM_T(BROWSERLIB_SCHEME_MAILTO), SLIM_FLAG_NONE);
	URLSchemeInfo_Register(&browser->fURLSchemeInfoClass, SLIM_T(BROWSERLIB_ATTR_HREF_TEL), SLIM_FLAG_NONE);
	
	/* set default image */
	TBrowser_SetDefaultImage(browser);

	/* Dialogs */
	TBrowser_EnableAuthDialog(browser);
	TBrowser_EnableServerCertConfirmDialog(browser);
	TBrowser_EnableClientCertSelectDialog(browser);

	/* Initialize internal state */
	self->fState = BROWSERLIB_STATE_NORMAL;

	{
		/* TBrowserPrefSet */
		TBrowserPrefSet set;
		TBrowserPrefSet_Initialize(&set, slim_false);
		TBrowserPrefSet_Set(&set, fNotifyStreamState, SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKING | SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKED);
		TBrowserPrefSet_Set(&set, fNotifyFrameSetState, slim_true);
#ifdef SLIM_CONFIG_OBJECT_FOCUS /*(wildcat 20100316) here no use, cause EBL layer will recover it*/
		/* 
		   (wildcat 20100311) for object & plugin inclusion set default, if not set, those object will not be conside as a inclusion item, so the search inclusion action will 
		   not found them ,such as focus will not found them,and the event will not handle to it. 
		*/  
		TBrowserPrefSet_Set(&set, fQueryRequestInclMask, 
							SLIM_BRWIN_QUERY_REQINCL_IMAGE 
							| SLIM_BRWIN_QUERY_REQINCL_EXT_CSS 
							| SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT 
							| SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM 
							| SLIM_BRWIN_QUERY_REQINCL_OBJECT);

#endif
		/* JS related */
		TBrowserPrefSet_Set(&set, fRunJavaScript, slim_true);

		TBrowser_SetPref((TBrowser *)in_browser, &set, slim_true);
		TBrowserPrefSet_Finalize(&set);
	}
	
	/* Initialize BrowserLib Property */
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_MOVE_H_SCROLL, (slim_opaque)BROWSERLIB_SCROLL_HEIGHT);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_MOVE_W_SCROLL, (slim_opaque)BROWSERLIB_SCROLL_WIDTH);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_MOVE_PAGE_H_SCROLL, (slim_opaque)BROWSERLIB_PAGE_SCROLL_HEIGHT);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_MOVE_PAGE_W_SCROLL, (slim_opaque)BROWSERLIB_PAGE_SCROLL_WIDTH);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_KEYREPEAT_INITIALDELAY, (slim_opaque)0);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_KEYREPEAT_DELAY, (slim_opaque)0);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_HTTP_BYTE_RANGE_REQUEST, (slim_opaque)slim_true);
	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_COLUMN_RENDERING, (slim_opaque)slim_false);

	/* ÉtÉ@ÉCÉãÉXÉLÅ[ÉÄëŒâû */
	browser->fFilepChannelClass.fBase.fUserData = (slim_opaque)self;
	browser->fFilepChannelClass.fDoOpen = iTFilepChannel_DefaultDoOpen;

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	browser->fDVBChannelClass.fBase.fUserData = (slim_opaque)self;
#endif

	/* Hook HTTP Header Received Callback */
	self->fHTTPHeaderReceivedCallback = TBrowser_HTTPChannelClass(browser)->fHeaderReceivedCallback;
	self->fHTTPHeaderReceivedCallbackAux = TBrowser_HTTPChannelClass(browser)->fHeaderReceivedCallbackAux;

	self->fTimerImpl.fUserData = (slim_opaque)self;
	self->fTimerImpl.fSetTimer = BrowserLib_SetTimer;
	self->fTimerImpl.fKillTimer = BrowserLib_KillTimer;

	/* local param */
	pix = TBrowser_FindLocalParam(browser, BROWSERLIB_BRLCPRM_BROWSER);
	if(pix){
		param = (TBrowserLib_LocalParam *)TBrowser_LockLocalParam(browser, pix);
		param->fBrowserLib = self;
		TBrowser_UnlockLocalParam(browser, pix);
	}
	else{
		TBRLocalParam_Init(&new_param.fBase, BROWSERLIB_BRLCPRM_BROWSER, TBRLocalParam_BrowserLib_LocalParam_Tidy);
		new_param.fBrowserLib = self;
		pix = TBrowser_AppendLocalParam(browser, &new_param.fBase,sizeof(TBrowserLib_LocalParam));
		if(!pix){
			return SLIM_E_GENERIC;
		}
	}
	/* window class */
	if(browser->fBrowserWindowClass.fInitProc){
		self->fWindowDefaultInitProc = browser->fBrowserWindowClass.fInitProc;
	}
	if(browser->fBrowserWindowClass.fTidyProc){
		self->fWindowDefaultTidyProc = browser->fBrowserWindowClass.fTidyProc;
	}
	browser->fBrowserWindowClass.fInitProc = BrowserWindow_Init;
	browser->fBrowserWindowClass.fTidyProc = BrowserWindow_Tidy;

	if(browser->fViewerWindowClass.fBase.fInitProc){
		self->fViewerWindowDefaultInitProc = browser->fViewerWindowClass.fBase.fInitProc;
	}
	if(browser->fViewerWindowClass.fBase.fTidyProc){
		self->fViewerWindowDefaultTidyProc = browser->fViewerWindowClass.fBase.fTidyProc;
	}
	browser->fViewerWindowClass.fBase.fInitProc = BrowserViewerWindow_Init;
	browser->fViewerWindowClass.fBase.fTidyProc = BrowserViewerWindow_Tidy;

	/* Function Initialize*/
	self->fEnhancingFunc = slim_memory_alloc(sizeof(TBrowserLibPvEnhancingFunc));
	if (self->fEnhancingFunc) {
		slim_memset(self->fEnhancingFunc, 0, sizeof(TBrowserLibPvEnhancingFunc));
		func = TBrowserLib_PvEnhancingFunc(self);
		func->fProcessNotifyWindowState = TBrowserLib_ProcessNotifyWindowState;
		func->fLibWindowEnhancingDataInitialize = TBrowserLibWindow_DefaultEnhancingDataInitialize;
		func->fLibWindowEnhancingDataTidy = TBrowserLibWindow_DefaultEnhancingDataTidy;
		func->fRequestExScheme = TBrowserLib_RequestExScheme;
		func->fWindowPageSave = TBrowserLib_DefaultWindowPageSave;
		func->fIsReDistributable = TBrowserLib_IsReDistributable;
		func->fUpdateUIGuidance = TBrowserLib_DefaultUpdateUIGuidance;
		func->fIgnoreHttpHeaderStatusCode = TBrowserLib_IgnoreHttpHeaderStatusCode;
		func->fProgress = TBrowserLib_ProgressX;
		func->fWindowSetImageSaveMode = TBrowserLib_DefaultWindowSetImageSaveMode;
		func->fWindowPageInfo = TBrowserLib_DefaultWindowPageInfo;
		func->fRequestRedirectConfirm = TBrowserLib_RequestRedirectConfirm;
		func->fNeedConnection = TBrowserLib_DefaultNeedConnection;
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
		func->fUIEventHandlerInitialize = TBrowserLib_DefaultUIEventHandlerInitialize;
#endif
		func->fIsImageNoSave = TBrowserLib_DefaultIsImageNoSave;
		func->fWindowDeselectFrame = TBrowserLib_DefaultWindowDeselectFrame;
		func->fWindowSelectFrame = TBrowserLib_DefaultWindowSelectFrame;
		func->fUpdateHistory = TBrowserLib_DefaultUpdateHistory;
		func->fKeyChar = TBrowserLib_DefaultKeyChar;
		func->fKeyPress = TBrowserLib_DefaultKeyPress;
		func->fKeyRelease = TBrowserLib_DefaultKeyRelease;
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
		func->fGainVstPageThumbnailSizeProc = slim_nil;
#endif
	} else {
		return SLIM_E_NOMEM;
	}

	/* statechange */
	self->fStateChangeProc = TBrowserLib_DefaultNotifyStateChange;
	/* CmdHandler */
	self->fCallBacks = slim_nil;

	/* ValidPlugin */
	browser->fPageDepotClass.fIsValidPluginImage = IsValidPluginImage;
	/* FocusHandler */
	TFocusHandler_Initialize(&self->fDefaultFocusHandler, browser);
	TFocusHandler_SetAutoClear(&self->fDefaultFocusHandler, slim_true);
	TBrowserLib_SetFocusHandler(self,&self->fDefaultFocusHandler);
	TBrowserLib_SetFocusHandlerJump(self);

	for (i=0; i<SLIM_SMART_FOCUS_HANDLER_TYPES; i++) {
		TSmartFocusHandler_Initialize(&(self->fSmartFocusHandler[i]), browser);
		TSmartFocusHandler_SetCyclic(&(self->fSmartFocusHandler[i]), slim_false);
		TSmartFocusHandler_InitHistory(&(self->fSmartFocusHandler[i]));
	}
	TSmartFocusHandler_SetFocusHandlerType(&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD]), SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD);
	TSmartFocusHandler_SetFocusHandlerType(&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL]), SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL);

	/* focus move */
	self->fNotifyFocusMoveProc = slim_nil;

	/* DRM */
#ifdef BROWSERLIB_CONFIG_USE_DRM
	self->fDRMManager.fGetMediaObject = GetMediaObject;
	self->fDRMManager.fUserData = (slim_opaque)self;
	browser->fContentClass.fDRMManager = &self->fDRMManager;

	/* DRMíºì«Ç›çûÇ›Ç÷ÇÃëŒâû */
	TBrowser_RegisterDRMContentHandler(browser);
#endif

#ifdef BROWSERLIB_CONFIG_USE_JAD
	if (!TNSPlugin_RegisterJadClass(&browser->fNSPlugin)) {
		return SLIM_E_NOMEM;
	}
	TBrowser_SetPluginHandler(TBrowserLib_Browser(self), SLIM_MIME_TEXT_VND_SUN_J2ME_APP_DESCRIPTOR, SLIM_FLAG_NONE);
	slim_memset(&self->fJAMAttrsInfo, 0, sizeof(TJAMAttrsInfo));
	self->fNotifyJAMAttrsInfoProc = slim_nil;
#endif

	/* MaxRefresh */
	self->fMaxRefresh = BROWSERLIB_DEFAULT_MAX_REFRESH;

	/* Setup BrowserMain */
	TBrowserCommandHandler_Initialize(&self->fBrowserCommandHandler, browser, BrowserLib_HandleCommand, (slim_opaque)self);

	/*ReplyStatus Init*/
	TBrowserLib_ReplySetStatus(self,BROWSERLIB_REPLY_STATES_ALL_END);

	/* helper */
	browser->fHelperApp.fFlag = SLIM_HELPAPP_FLAG_NOTIFY_PROGRESSINFO;

	/* pagesave list*/
	TSavedPageDataFeeder_Initialize(&self->fSavedPageDataFeeder,TSavedPageDataFeeder_FeedProc,TSavedPageDataFeeder_IsThereProc,(slim_opaque)self);
	TBrowser_SetSavedPageDataFeeder(browser,&self->fSavedPageDataFeeder);

	if(browser->fBrowserHistoryClass.fUpdate){
		self->fDefaultHistoryUpdateProc = browser->fBrowserHistoryClass.fUpdate;
	}
	browser->fBrowserHistoryClass.fUpdate = History_Update;

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	/* visited page thumbnail - disabled */
	self->fVstPageThumbnailCache = slim_nil;
	self->fVstPageThumbnailMaker = slim_nil;
	self->fVstPageThumbnailEnable = slim_false;
	self->fIsCreatingPageThumbnail = slim_false;
	self->fGetPageThumbnailDrawContextProc = slim_nil;
	self->fReleasePageThumbnailDrawContextProc = slim_nil;
#endif

	self->fIsJSSchemeEnabled = slim_true;

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
	/* Reserve memory for memory crisis */
	TBrowserLib_MemoryCrisisRecovery_Initialize(self);
#endif

	/* key repeat */
	slim_memset((void*)&self->fKeyRepeatTimerArg, 0, sizeof(TKeyRepeatArg));
	self->fKeyRepeatTimerId = (TBrowserTimer)-1;

	self->fRewriteRedirectHTTPMethod = slim_false;

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	/* Init SwiftNavi mode param */
	TBrowserLib_InitializeSwiftNaviParam(self);
#endif /* end BROWSERLIB_CONFIG_USE_SWIFTNAVI */

	if(self->fMainInitializeProc){
		self->fMainInitializeProc(&self->fBrowserMain, browser, &self->fTimerImpl, (slim_opaque)self);
	}
	else{
		TBrowserMain_Initialize(&self->fBrowserMain, browser, &self->fTimerImpl, (slim_opaque)self);
	}
	TBrowserMain_SetDefaultCommandHandler(&self->fBrowserMain, &self->fBrowserCommandHandler);

	/* Register MIME */
	/*TBrowserLib_RegisterHelperDownloadType(self, SLIM_MIME_UNKNOWN);*/
/*
	TBrowserLib_RegisterHelperDownloadType(self, SLIM_MIME_UNCERTAIN);
	TBrowserLib_RegisterHelperDownloadType(self, SLIM_MIME_AUDIO_X_WAV);
	TBrowserLib_RegisterHelperDownloadType(self, SLIM_MIME_AUDIO_MIDI);

	mime_type_id = MIMEInfo_Register(&in_browser->fMIMEInfoClass, SLIM_T("application/vnd.oma.dd+xml"), SLIM_T("dd"), BROWSERLIB_MIME_TYPE_DNLD_DDV1);
	if (ContentHandler_FindHandler(&in_browser->fContentHandlerClass, mime_type_id) == slim_pix_nil) {
		TBrowser_HelperAppRegisterCommandTypeAvail(in_browser, mime_type_id, slim_nil);
	}
	mime_type_id = MIMEInfo_Register(&in_browser->fMIMEInfoClass, SLIM_T("application/vnd.oma.dd2+xml"), SLIM_T("dd2"), BROWSERLIB_MIME_TYPE_DNLD_DDV2);
	if (ContentHandler_FindHandler(&in_browser->fContentHandlerClass, mime_type_id) == slim_pix_nil) {
		TBrowser_HelperAppRegisterCommandTypeAvail(in_browser, mime_type_id, slim_nil);
	}
	mime_type_id = MIMEInfo_Register(&in_browser->fMIMEInfoClass, SLIM_T("text/vnd.sun.j2me.app-descriptor"), SLIM_T("jad"), BROWSERLIB_MIME_TYPE_DNLD_JAD);
	if (ContentHandler_FindHandler(&in_browser->fContentHandlerClass, mime_type_id) == slim_pix_nil) {
		TBrowser_HelperAppRegisterCommandTypeAvail(in_browser, mime_type_id, slim_nil);
	}
	mime_type_id = MIMEInfo_Register(&in_browser->fMIMEInfoClass, SLIM_T("application/vnd.sun.jad"), SLIM_T("jad"), BROWSERLIB_MIME_TYPE_DNLD_JAD);
	if (ContentHandler_FindHandler(&in_browser->fContentHandlerClass, mime_type_id) == slim_pix_nil) {
		TBrowser_HelperAppRegisterCommandTypeAvail(in_browser, mime_type_id, slim_nil);
	}
*/
#if defined SLIM_CONFIG_USE_VFDOMEXTENSION && defined SLIM_CONFIG_DEBUG
	{
		TBrowser_Debug_SetVFDOMExternalInterface(in_browser);
		TBrowser_Debug_SetVFDOMFavouritesInterface(in_browser);
	}
#endif

	/* webdata */
	self->fUseInlineTextInput = slim_false;

	/* WakeUp */
	TBrowser_SetWakeUpCallback(browser, BrowserLib_WakeUpCallback, (slim_opaque)self);
	TBrowserMain_Run(&self->fBrowserMain);

	slim_memset(&self->fTextControlCallBacks, 0, sizeof(TBrowserLibTextControlCallBacks));
	self->fTextControlCallBackArg = slim_nil;
	return SLIM_E_OK;
}

/** ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃèIóπèàóù
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void
TBrowserLib_Finalize(TBrowserLib *self)
{
	TBrowserLibPvEnhancingFunc* func;
	TBrowserLibBrCmdHandler *cmd_handler;
	slim_int i=0;

	TBrowserMain_Stop(&self->fBrowserMain);
	TSavedPageDataFeeder_Finalize(&self->fSavedPageDataFeeder);
#ifndef STB_PATCHES_LINUX_OPTIMIZATION
	TBrowserMain_Finalize(&self->fBrowserMain);
#endif /* !STB_PATCHES_LINUX_OPTIMIZATION */
	TBrowserCommandHandler_Finalize(&self->fBrowserCommandHandler);

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	TBrowserLib_FinalizeSwiftNaviParam(self);
#endif
	/* Property çÌèú */
	if (TBrowserLib_PropertyUserAgent(self))
		TString_Delete(TBrowserLib_PropertyUserAgent(self));
	if (TBrowserLib_PropertyFileSchemePrefix(self))
		TString_Delete(TBrowserLib_PropertyFileSchemePrefix(self));
	if(TBrowserLib_PropertyAuthFileName(self))
		TString_Delete(TBrowserLib_PropertyAuthFileName(self));
	if(TBrowserLib_PropertyCookieFileName(self))
		TString_Delete(TBrowserLib_PropertyCookieFileName(self));
	if(TBrowserLib_PropertyVisitListName(self))
		TString_Delete(TBrowserLib_PropertyVisitListName(self));
	/* É_ÉEÉìÉçÅ[ÉhèÓïÒçÌèú */
	while (self->fDownloadInfo != slim_nil) {
		TBrowserLib_DeleteDownloadInfo(self,self->fDownloadInfo);
	}

	for (i=0; i<SLIM_SMART_FOCUS_HANDLER_TYPES; i++) {
		TSmartFocusHandler_Finalize(&(self->fSmartFocusHandler[i]));
	}
	TFocusHandler_Finalize(&self->fDefaultFocusHandler);
	TFocusHandler_Finalize(&self->fFocusHandlerJump);

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
	/* Memory Crisis Reserve */
	TBrowserLib_MemoryCrisisRecovery_Finalize(self);
#endif

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	/* visited page thumbnail */
	if (self->fVstPageThumbnailEnable) {
		SLIM_ASSERT(self->fVstPageThumbnailMaker != slim_nil);
		SLIM_ASSERT(self->fVstPageThumbnailCache != slim_nil);
		TPageThumbnailMaker_RemoveTask(self->fVstPageThumbnailMaker, self->fVstPageThumbnailTaskID);
		TPageThumbnailMaker_Delete(self->fVstPageThumbnailMaker);
		TPageThumbnailCache_Delete(self->fVstPageThumbnailCache);
	}
#endif

	/* EnhancingFunc */
	func = TBrowserLib_PvEnhancingFunc(self);
	slim_memory_free(func);

	/* CmdHandler */
	if (self->fCallBacks) {
		slim_memory_free(self->fCallBacks);
	}
	while (self->fBrCmdHandlers != slim_nil) {
		cmd_handler = self->fBrCmdHandlers;
		self->fBrCmdHandlers = cmd_handler->fNext;
		slim_memory_free(cmd_handler);
	}

	/* Redirect URL */
	if (self->fRedirectURL) {
		TURLString_Delete(self->fRedirectURL);
		self->fRedirectURL = slim_nil;
	}
	/* TBrowserLibWindowÇÕåƒèoë§Ç≈çÌèúçœÇ»ÇÃÇ≈Ç±Ç±Ç≈çÌèúÇ∑ÇÈïKóvÇÕÇ»Ç¢ */
}

/* Ugh!: The following function should be defined in NF3 core */
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
#ifndef TBrowser_WindowSetQueryStartScript
#define TBrowser_WindowSetQueryStartScript(browser, window, enable) \
	((void)((window)->fWindowPref.fDepotFlag = ((enable) ? (window)->fWindowPref.fDepotFlag | SLIM_DEPOT_QUERY_START_SCRIPT : (window)->fWindowPref.fDepotFlag & ~SLIM_DEPOT_QUERY_START_SCRIPT)))
#endif
#endif

/** ÉuÉâÉEÉUê›íË
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ê›íËÇçsÇ§ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_set ê›íËÇ∑ÇÈTBrowserPrefSet
 * @param in_renovate âÊñ çƒï`âÊÉtÉâÉO
 */
SLIM_API void
TBrowserLib_SetPref(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPrefSet *in_set, slim_bool in_renovate)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowser_SetPref(browser, in_set, slim_true);

	if (in_set->fFlag.fNavigatorUserAgent)
		TBrowserLib_SetUserAgentString(self, in_set->fPref.fNavigatorUserAgent);

	/* apply changes to current window */
	if (in_window == slim_nil)
		return;

	if (in_set->fFlag.fFitIntoPane)
		TBrowser_WindowSetFitIntoPane(browser, in_window , in_set->fPref.fFitIntoPane);
	if (in_set->fFlag.fDisplayTable)
		TBrowser_WindowSetDisplayTable(browser, in_window , in_set->fPref.fDisplayTable);
	if (in_set->fFlag.fEnableEmbed)
		TBrowser_WindowSetEnableEmbed(browser, in_window , in_set->fPref.fEnableEmbed);
	if (in_set->fFlag.fWordWrap)
		TBrowser_WindowSetWordWrap(browser, in_window , in_set->fPref.fWordWrap);
	if (in_set->fFlag.fKinsoku)
		TBrowser_WindowSetKinsoku(browser, in_window , in_set->fPref.fKinsoku);
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
	if (in_set->fFlag.fImageDisables)
		TBrowser_WindowSetImageDisables(browser, in_window , in_set->fPref.fImageDisables);
#else
	if (in_set->fFlag.fDisplayImage)
		TBrowser_WindowSetDisplayImage(browser, in_window , in_set->fPref.fDisplayImage);
#endif
	if (in_set->fFlag.fAnimateImage)
		TBrowser_WindowSetAnimateImage(browser, in_window , in_set->fPref.fAnimateImage);
	if (in_set->fFlag.fCSSDisables)
		TBrowser_WindowSetCSSDisables(browser, in_window , in_set->fPref.fCSSDisables);
	if (in_set->fFlag.fScriptDisables)
		TBrowser_WindowSetScriptDisables(browser, in_window , in_set->fPref.fScriptDisables);
	if (in_set->fFlag.fAutoSetFocus)
		TBrowser_WindowSetAutoSetFocus(browser, in_window , in_set->fPref.fAutoSetFocus);
	if (in_set->fFlag.fTableLayout)
		TBrowser_WindowSetTableLayout(browser, in_window , in_set->fPref.fTableLayout);
	if (in_set->fFlag.fProgressiveOnlyDisplayed)
		TBrowser_WindowSetProgressiveDisplayMode(browser, in_window , in_set->fPref.fProgressiveOnlyDisplayed);
	if (in_set->fFlag.fImageRectAlt)
		TBrowser_WindowSetImageRectAlt(browser, in_window , in_set->fPref.fImageRectAlt);
#ifdef STB_PATCHES_118
        if (in_set->fFlag.fImageRectFrame)
                                TBrowser_WindowSetImageRectFrame(browser, in_window , in_set->fPref.fImageRectFrame);
        if (in_set->fFlag.fImageDisplayLoadingIcon)
                                TBrowser_WindowSetImageDisplayLoadingIcon(browser, in_window , in_set->fPref.fImageDisplayLoadingIcon);
#endif
	if(in_set->fFlag.fSendCookie)
		TBrowser_WindowSetSendCookie(browser, in_window ,in_set->fPref.fSendCookie);
	if(in_set->fFlag.fSendReferer)
		TBrowser_WindowSetSendReferer(browser, in_window ,in_set->fPref.fSendReferer);
	if(in_set->fFlag.fCSSMediaTypes)
		TBrowser_WindowSetCSSMediaTypes(browser, in_window ,in_set->fPref.fCSSMediaTypes);
	if(in_set->fFlag.fAutoLoadImageBound)
		TBrowser_WindowSetAutoLoadImageBound(browser, in_window ,in_set->fPref.fAutoLoadImageBound);
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP012
	if (in_set->fFlag.fQueryStartScript) {
		TBrowser_WindowSetQueryStartScript(browser, in_window, in_set->fPref.fQueryStartScript);
	}
#endif


	/* åªçsÇ≈ÇÕçsÇÌÇ»Ç¢ */
	/*
	if(in_set->fFlag.fQueryRequestInclMask)
		TBrowser_WindowSetQueryRequestInclMask(browser, in_window ,in_set->fPref.fQueryRequestInclMask);
	*/

	if (in_renovate) {
		if (in_set->fFlag.fFitIntoPane
			|| in_set->fFlag.fDisplayTable
			|| in_set->fFlag.fEnableEmbed
			|| in_set->fFlag.fWordWrap
			|| in_set->fFlag.fKinsoku
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
			|| in_set->fFlag.fImageDisables
#else
			|| in_set->fFlag.fDisplayImage
#endif
			|| in_set->fFlag.fAnimateImage
			|| in_set->fFlag.fCSSDisables
			|| in_set->fFlag.fScriptDisables
			|| in_set->fFlag.fAutoSetFocus
			|| in_set->fFlag.fTableLayout
			|| in_set->fFlag.fProgressiveOnlyDisplayed
			|| in_set->fFlag.fImageRectAlt){
			TBrowserLib_RenovateCheckAndAbort(self);
			TBrowser_WindowRenovate(browser, in_window, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, SLIM_FLAG_NONE);
		}
	}
}

/** èÿñæèëDBÇÉIÅ[ÉvÉìÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param out_cert èÿñæèëÉäÉXÉgÇéÛÇØéÊÇÈÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_OpenCertDB(TBrowserLib *self, TCertList *out_cert)
{
	return TBrowser_OpenCertDB(TBrowserLib_Browser(self),out_cert);
}

/** èÿñæèëDBÇÉNÉçÅ[ÉYÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_cert èÿñæèëÉäÉXÉg
 */
SLIM_API void
TBrowserLib_CloseCertDB(TBrowserLib *self, TCertList in_cert)
{
	TBrowser_CloseCertDB(TBrowserLib_Browser(self), in_cert);
}

SLIM_API slim_int
TBrowserLib_CertInfo(TBrowserLib *self, TCertList in_list, slim_int in_index, TBrowserLibCertInfo *out_info)
{
	slim_int err, i;
	TCert *cert = slim_nil;


	SLIM_ASSERT(in_list != slim_nil);
	SLIM_ASSERT(out_info != slim_nil);

	if (in_list == slim_nil || out_info == slim_nil) {
		return SLIM_E_INVAL;
	}

	if (in_index < 0 || in_index >= TCertList_Length(in_list)) {
		return SLIM_E_INVAL;
	}

	if (TCertList_BeginDecode(in_list, in_index, &cert) != SLIM_CERT_E_OK) {
		return SLIM_E_GENERIC;
	}

	slim_memset(out_info, 0, sizeof(TBrowserLibCertInfo));

	out_info->fVersion = TCert_PeekVersion(cert);
	out_info->fSignAlgo = TCert_PeekSignAlgo(cert);
	TCert_PeekValidityStart(cert, &out_info->fValidityStart);
	TCert_PeekValidityEnd(cert, &out_info->fValidityEnd);
	out_info->fRSAPublicKeyBits = TCert_PeekRSAPublicKeyBits(cert);
	err = TCert_SerialNumber(cert, &out_info->fSerialNumber);
	if (err != SLIM_E_OK) {
		goto error_exit;
	}
	for (i = 0; i < SLIM_ARRAYSIZE(out_info->fIssuerRDN); i++) {
		err = TCert_IssuerRDN(cert, i, &out_info->fIssuerRDN[i]);
		if (err != SLIM_E_OK) {
			goto error_exit;
		}
	}
	for (i = 0; i < SLIM_ARRAYSIZE(out_info->fSubjectRDN); i++) {
		err = TCert_SubjectRDN(cert, i, &out_info->fSubjectRDN[i]);
		if (err != SLIM_E_OK) {
			goto error_exit;
		}
	}

	TCertList_EndDecode(in_list, cert);

	return SLIM_E_OK;

error_exit:
	TBrowserLibCertInfo_Tidy(out_info);
	TCertList_EndDecode(in_list, cert);

	return err;
}

SLIM_API void
TBrowserLibCertInfo_Tidy(TBrowserLibCertInfo *self)
{
	slim_int i;

	for (i = 0; i < BROWSERLIB_CERT_NAMES; i++) {
		if (self->fIssuerRDN[i].fName != slim_nil) {
			slim_memory_free(self->fIssuerRDN[i].fName);
		}
		if (self->fSubjectRDN[i].fName != slim_nil) {
			slim_memory_free(self->fSubjectRDN[i].fName);
		}
	}
	if (self->fSerialNumber.fNumber != slim_nil) {
		slim_memory_free(self->fSerialNumber.fNumber);
	}
}

SLIM_API slim_int
TBrowserLib_FindCertListIndexByType(TBrowserLib *self, TCertList in_list, slim_int in_index, slim_int in_type)
{
	slim_int i, n, count;

	if (in_list == slim_nil || in_index < 0) {
		return -1;
	}

	n = TCertList_Length(in_list);
	if (in_index > n) {
		return -1;
	}

	count = 0;
	for (i = 0; i < n; i++) {
		if (!(TCertList_Flag(in_list, i) & SLIM_CERTLIST_FLAG_DELETED) &&
			TCertList_CertType(in_list, i) == in_type) {
			if (count == in_index) {
				return i;
			}
			count++;
		}
	}

	return -1;
}

/** ÉRÉìÉeÉìÉcï\é¶Ç…égópÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉEÇçÏê¨
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_aws_wnd AWS Window
 * @param in_aws_splitter AWS Splitter
 * @param in_aws_pane AWS Pane
 * @retval TBrowserWindowÇÃÉCÉìÉXÉ^ÉìÉX ê¨å˜
 * @retval 0 ïsê¨å˜
 */
SLIM_API TBrowserWindow *
TBrowserLib_NewBrowserWindow(TBrowserLib *self, TAWSWindow in_aws_wnd, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane)
{
	return TBrowserLib_NewBrowserWindowWithInherit(self, in_aws_wnd, in_aws_splitter, in_aws_pane, slim_nil);
}

/** ÉRÉìÉeÉìÉcï\é¶Ç…égópÇ∑ÇÈåªç›ÇÃwindowèÓïÒÇåpè≥ÇµÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇçÏê¨
 * @param self Browser Libraly instance
 * @param in_aws_wnd AWS Window
 * @param in_aws_splitter AWS Splitter
 * @param in_aws_pane AWS Pane
 * @param in_window	Window to be inherited
 * @retval TBrowserWindow instance 	!= slim_nil	succeeded
 * @retval 							== slim_nil error 
 */
SLIM_API TBrowserWindow *
TBrowserLib_NewBrowserWindowWithInherit(TBrowserLib *self, TAWSWindow in_aws_wnd, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_window)
{
	TBrowserWindow *bw;
	TBrowser *browser;
	slim_int mode, ret;

	browser = TBrowserLib_Browser(self);
	bw = TBrowser_WindowNewWithInherit(browser, in_aws_wnd, in_aws_splitter, in_aws_pane, in_window);
	if (bw == slim_nil) {
		return slim_nil;
	}

	ret = TBrowserLib_WindowRenderingMode(self, in_window, &mode);
	if (ret != SLIM_E_OK) {
		mode = BROWSERLIB_RENDERINGMODE_DESKTOP;
	}
	TBrowserLib_ApplyColumnRendering(self, bw, self->fColumnRendering);
	TBrowserLib_WindowSetRenderingMode(self, bw, mode);
#ifdef SLIM_CONFIG_USE_CANVAS
	TBrowser_WindowSetEnableCanvasElement(browser, bw, slim_true);
#endif

	return bw;
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇçÌèúÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_bw çÌèúÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 */
SLIM_API void
TBrowserLib_DeleteBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw)
{
	TBrowser *browser;

	/* This function needs TContent, then it can't be called from TBrowserLib_BrowserWindow_Tidy() */
	TBrowserLib_CreateVisitedPageThumbnail(self, in_bw, slim_true);

	browser = TBrowserLib_Browser(self);
	TBrowser_WindowDelete(browser, in_bw);
}

/** TBrowserÉIÉuÉWÉFÉNÉgÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval TBrowserÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^
 */
SLIM_API TBrowser* 
TBrowserLib_Browser(TBrowserLib *self)
{
	return (TBrowser*)self->fBrowser;
}

/** äeéÌÉuÉâÉEÉUÉRÉ}ÉìÉhÉRÅ[ÉãÉoÉbÉNê›íË
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_handlers ÉRÉ}ÉìÉhÉRÅ[ÉãÉoÉbÉN
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int
TBrowserLib_SetCmdHandlers(TBrowserLib *self, TBrowserLibCmdHandlers *in_callback)
{
	return 0;
}

SLIM_API slim_int
TBrowserLib_SetCallBacks(TBrowserLib *self, TBrowserLibCallBacks *in_callback)
{
	/* ÉnÉìÉhÉâÉZÉbÉgÇì¸ÇÍë÷Ç¶ÇÈ */
	if (!self->fCallBacks) {
		self->fCallBacks = slim_memory_alloc(sizeof(TBrowserLibCallBacks));
		if (!self->fCallBacks) {
			return SLIM_E_NOMEM;
		}
	}
	slim_memcpy(self->fCallBacks, in_callback, sizeof(TBrowserLibCallBacks));

	/* ñ¢ê›íËÇÃÉnÉìÉhÉâÇ…ÉfÉtÉHÉãÉgê›íËÇçsÇ§ */
	CheckCallBack(self,NotifyError);
	CheckCallBack(self,NotifyContentError);
	CheckCallBack(self,RequestConnection);
	CheckCallBack(self,RequestExSchemeRequest);
	CheckCallBack(self,RequestAuth);
	CheckCallBack(self,RequestRedirectConfirm);
	CheckCallBack(self,RequestCookieConfirm);
	CheckCallBack(self,RequestHistoryBackForwConfirm);
	CheckCallBack(self,RequestServerCertConfirm);
	CheckCallBack(self,RequestClientCertSelect);
	CheckCallBack(self,RequestStartScript);
	CheckCallBack(self,Helper);
/*	CheckCallBack(self,HelperData);*/
/*	CheckCallBack(self,HelperDone);*/
	CheckCallBack(self,RequestJSAlert);
	CheckCallBack(self,RequestJSConfirm);
	CheckCallBack(self,RequestJSPrompt);
#ifdef SLIM_CONFIG_DOM
	CheckCallBack(self,RequestJSTimeout);
#endif /* SLIM_CONFIG_DOM */
	CheckCallBack(self,RequestOpenWindow);
	CheckCallBack(self,RequestCloseWindow);
	CheckCallBack(self,RequestDeleteWindow);
#ifdef SLIM_CONFIG_USE_WML
	CheckCallBack(self,NotifyWMLError);
#endif
	CheckCallBack(self,NotifyInputFormatError);
	CheckCallBack(self,NotifyXMLSAXError);
#ifdef BROWSERLIB_CONFIG_USE_DRM
	CheckCallBack(self,RequestGetMediaObject);
	CheckCallBack(self,RequestGetMediaObjectDetermine);
#endif
	CheckCallBack(self,RequestPost);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	CheckCallBack(self,RequestWMLSAlert);
	CheckCallBack(self,RequestWMLSConfirm);
	CheckCallBack(self,RequestWMLSPrompt);
#endif
	CheckCallBack(self,NotifyPaneState);
	CheckCallBack(self,NotifyWindowState);
	CheckCallBack(self,NotifyFrameSetState);
	CheckCallBack(self,RequestSendHTTPRequest);
	CheckCallBack(self,NotifyContentState);
	CheckCallBack(self,NotifyStreamState);
	CheckCallBack(self,NotifyChangeBrowsingMode);

	if (!self->fNotifyUIGuidanceProc) 
		self->fNotifyUIGuidanceProc = TBrowserLib_DefaultNotifyUIGuidance;
	if (!self->fWakeUpCallBackProc) 
		self->fWakeUpCallBackProc = TBrowserLib_DefaultWakeUpCallBack;
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	if (in_callback->fGetPageThumbnailDrawContextProc == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (in_callback->fReleasePageThumbnailDrawContextProc == slim_nil) {
		return SLIM_E_INVAL;
	}
	self->fGetPageThumbnailDrawContextProc = in_callback->fGetPageThumbnailDrawContextProc;
	self->fReleasePageThumbnailDrawContextProc = in_callback->fReleasePageThumbnailDrawContextProc;
#endif
	return SLIM_E_OK;
}

/** ÉuÉâÉEÉUÉRÉ}ÉìÉhèàóùÇÉtÉbÉNÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_type	ÉRÉ}ÉìÉhÉ^ÉCÉv
 * @param in_handler	ÉRÉ}ÉìÉhÉnÉìÉhÉâ
 * @param in_context	ÉÜÅ[ÉUÉRÉìÉeÉLÉXÉgíl
 * @retval slim_true	ê¨å˜
 * @retval slim_false	ïsê¨å˜
 */
SLIM_API slim_bool 
TBrowserLib_HookBrowserCommand(
	TBrowserLib *self, 
	slim_int in_code, 
	TBrowserLib_HookBrCmdProc in_handler, 
	slim_opaque in_context)
{
	TBrowserLibBrCmdHandler *cur = self->fBrCmdHandlers;
	TBrowserLibBrCmdHandler *prev = slim_nil;

	while (cur != slim_nil) {
		if (in_code == cur->fCode) {
			if (in_handler == slim_nil) {
				if (prev == slim_nil)
					self->fBrCmdHandlers = cur->fNext;
				else
					prev->fNext = cur->fNext;
				slim_memory_free(cur);
			} else {
				cur->fBrowserLibBrCmdProc = in_handler;
				cur->fContext = in_context;
			}
			return slim_true;
		}
		prev = cur;
		cur = cur->fNext;
	}

	cur = slim_memory_alloc(sizeof(TBrowserLibCallBacks));
	if (cur == slim_nil)
		return slim_false;

	cur->fCode = in_code;
	cur->fBrowserLibBrCmdProc = in_handler;
	cur->fContext = in_context;
	cur->fNext = slim_nil;
	if (prev)
		prev->fNext = cur;
	else
		self->fBrCmdHandlers = cur;

	return slim_true;
}

/** ï∂éöéQè∆ÅEé¿ëÃéQè∆Ç…ëŒÇ∑ÇÈë„ë÷ï∂éöóÒïœä∑ÉRÅ[ÉãÉoÉbÉNä÷êîÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param proc CDataFormatter_SubstituteUnicodeProcå^Ç≈ÇÃÉRÅ[ÉãÉoÉbÉNä÷êîéwíË
 */
SLIM_API void 
TBrowserLib_SetSubstituteUnicodeProc(TBrowserLib *self,CDATAFormatter_SubstituteUnicodeProc proc)
{
	TBrowser_SetSubstituteUnicodeProc(TBrowserLib_Browser(self),proc);
}

/** ëäëŒURLÇ©ÇÁê‚ëŒURLÇ÷ÇÃïœä∑
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_base ÉxÅ[ÉXURL
 * @param in_base_len ÉxÅ[ÉXURLí∑
 * @param in_url URL
 * @param in_url_len URLí∑
 * @param out_buf åãâ ÇéÛÇØéÊÇÈÉoÉbÉtÉ@
 * @param in_buf_len åãâ ÇéÛÇØéÊÇÈÉoÉbÉtÉ@í∑
 * @retval >=0 åãâ ï∂éöóÒÇÃí∑Ç≥
 * @retval SLIM_E_GENERIC	é∏îs
 * @retval SLIM_E_NOMEM 	ÉÅÉÇÉäïsë´
 */
SLIM_API slim_int 
TBrowserLib_MakeAbsoluteURLSS(
	TBrowserLib *self, 
	slim_char *in_base, 
	slim_int in_base_len, 
	slim_char *in_url, 
	slim_int in_url_len, 
	void *out_buf, 
	slim_int in_buf_len)
{
	return BrowserLib_MakeAbsoluteURLSS(
		&TBrowserLib_Browser(self)->fURLSchemeInfoClass, 
		in_base, 
		in_base_len, 
		in_url, 
		in_url_len, 
		out_buf, 
		in_buf_len);
}

/** ÉuÉâÉEÉUÉvÉçÉpÉeÉBÇê›íËÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_property ÉvÉçÉpÉeÉBéÌï 
 * @param in_set ÉfÅ[É^É|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int
TBrowserLib_SetProperty(TBrowserLib *self, slim_int in_property, slim_opaque in_set)
{
	TBrowserLibWindow *window;
	TBrowser *br;
	TAWSInterface *aws_if;
	slim_int i=0;
	switch (in_property){
		case BROWSERLIB_PROPERTY_USERAGENTSTRING:
			TBrowserLib_SetUserAgentString(
				self,
				(TString)in_set);
			return SLIM_E_OK;

		case BROWSERLIB_PROPERTY_SETIMAGE:
			if (TBrowser_SetImage(
					TBrowserLib_Browser(self),
					((TBrowserLibSetImage*)in_set)->fType,
					((TBrowserLibSetImage*)in_set)->fContentType,
					((TBrowserLibSetImage*)in_set)->fData,
					((TBrowserLibSetImage*)in_set)->fSize) == slim_false){
				return SLIM_E_GENERIC;
			} else {
				return SLIM_E_OK;
			}

		case BROWSERLIB_PROPERTY_L2CACHE_DIR:
		{
			slim_int ret;
			TString dir_string = (TString)in_set;

			ret = TBrowser_ChangeL2CacheDir(
				TBrowserLib_Browser(self),
				TString_Lock(dir_string),
				TString_Length(dir_string));

			TString_Unlock(dir_string);
			return ret;
		}

		case BROWSERLIB_PROPERTY_FILESCHEME_PREFIX:
			if(TBrowserLib_PropertyFileSchemePrefix(self))
				TString_Delete(TBrowserLib_PropertyFileSchemePrefix(self));
			TBrowserLib_PropertySetFileSchemePrefix(self,String_NewTS((TString)in_set));
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_ENABLE_AUTO_SAVE_VISITLIST:
			TBrowserLib_PropertySetVisitListAutoSave(self,(slim_bool)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VISITLIST_FILENAME:
			if(TBrowserLib_PropertyVisitListName(self))
				TString_Delete(TBrowserLib_PropertyVisitListName(self));
			TBrowserLib_PropertySetVisitListName(self,String_NewTS((TString)in_set));
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_AUTH_FILENAME:
			if(TBrowserLib_PropertyAuthFileName(self))
				TString_Delete(TBrowserLib_PropertyAuthFileName(self));
			TBrowserLib_PropertySetAuthFileName(self,String_NewTS((TString)in_set));
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_COOKIE_FILENAME:
			if(TBrowserLib_PropertyCookieFileName(self))
				TString_Delete(TBrowserLib_PropertyCookieFileName(self));
			TBrowserLib_PropertySetCookieFileName(self,String_NewTS((TString)in_set));
			return SLIM_E_OK;
#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
		case BROWSERLIB_PROPERTY_ENABLE_BGSOUND:
			if((slim_bool)in_set)
				TBrowser_HTMLEnableBGSound(TBrowserLib_Browser(self));
			else
				TBrowser_HTMLDisableBGSound(TBrowserLib_Browser(self));
			return SLIM_E_OK;
#endif
		case BROWSERLIB_PROPERTY_MOVE_PAGE_SCROLL:
			TBrowserLib_PropertySetMovePageHScroll(self,(slim_int)in_set);
			TBrowserLib_PropertySetMovePageWScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MOVE_SCROLL:
			TBrowserLib_PropertySetMoveHScroll(self,(slim_int)in_set);
			TBrowserLib_PropertySetMoveWScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_ENABLE_HTTPREQUEST_PROC:
			if((slim_bool)in_set)
				TBrowser_EnableConnectDialog(TBrowserLib_Browser(self), BrowserLib_ConnectCallback, (slim_opaque)TBrowserLib_Browser(self));
			else
				TBrowser_EnablePostDialog(TBrowserLib_Browser(self));
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MAX_REFRESH:
			if((slim_int)in_set < -1) { /* when using no refresh, in_set is -1 */
				return SLIM_E_GENERIC;
			}
			self->fMaxRefresh = (slim_int)in_set;
			window = self->fLibWindow;
			while(window != slim_nil){
				window->fCountRefresh = 0;
				window = window->fNext;
			}
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MOVE_PAGE_W_SCROLL:
			TBrowserLib_PropertySetMovePageWScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MOVE_W_SCROLL:
			TBrowserLib_PropertySetMoveWScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MOVE_PAGE_H_SCROLL:
			TBrowserLib_PropertySetMovePageHScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_MOVE_H_SCROLL:
			TBrowserLib_PropertySetMoveHScroll(self,(slim_int)in_set);
			return SLIM_E_OK;
#ifdef SLIM_CONFIG_USE_TINYHTML
		case BROWSERLIB_PROPERTY_BROWSING_MODE:
			TBrowser_SetBrowsingMode(TBrowserLib_Browser(self),(slim_int)in_set);
			return SLIM_E_OK;
#endif
		case BROWSERLIB_PROPERTY_HELPER_DOWNLOAD_CONSUME:
			TBrowserLib_PropertySetHelperDownloadConsume(self, (slim_bool)in_set);
			return SLIM_E_OK;
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_WIDTH:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenWidth = (slim_int)in_set;
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_HEIGHT:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenHeight = (slim_int)in_set;
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILTOP:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenAvailRect.fY = (slim_int)in_set;
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILLEFT:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenAvailRect.fX = (slim_int)in_set;
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILWIDTH:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenAvailRect.fWidth = (slim_int)in_set;
			br->fPageLayoutClass.fColumnRenderingAvailWidth = (slim_int)in_set;
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_DOM0_SCREEN_AVAILHEIGHT:
			br = TBrowserLib_Browser(self);
			aws_if = br->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY];
			aws_if->fDeviceCaps.fScreenAvailRect.fHeight = (slim_int)in_set;
			return SLIM_E_OK;
#endif
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		case BROWSERLIB_PROPERTY_VP_SET_CURSOR_DISTANCE:
			TBrowserLib_PlateVP_PropertySetVPDistance(self, (slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VP_SET_CURSOR_MAX_SPEED_RATIO:
			TBrowserLib_PlateVP_PropertySetVPMaxSpeedRatio(self, (slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VP_SET_DISPLAY_LENGTH_FOR_CURSOR_MAX_SPEED:
			TBrowserLib_PlateVP_PropertySetVPDisplayLength(self, (slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VP_SET_FORCUS_RANGE:
			TBrowserLib_PlateVP_PropertySetVPFocusRange(self, (slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VP_FRAMESET_OPERATION_MODE:
			TBrowserLib_PlateVP_PropertySetVPFramesetOperationMode(self, (slim_int)in_set);
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_VP_BEHAVIOR_VERSION:
			TBrowserLib_PlateVP_PropertySetVPBehaviorVersion(self, (slim_int)in_set);
			return SLIM_E_OK;
#endif
		case BROWSERLIB_PROPERTY_CYCLIC_FOCUS:
			for (i=0; i<SLIM_SMART_FOCUS_HANDLER_TYPES; i++) {
				TSmartFocusHandler_SetCyclic(&(self->fSmartFocusHandler[i]), (slim_bool)in_set);
			}
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_FOCUSNAVIGATION:
			switch ((slim_int)in_set) {
			case BROWSERLIB_FOCUSNAVIGATION_DEFAULT:
				TSmartFocusHandler_SetFocusHandlerType(&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL]), SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL);
				break;
			case BROWSERLIB_FOCUSNAVIGATION_4WAYFIXED:
				TSmartFocusHandler_SetFocusHandlerType(&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL]), SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD);
				break;
			default:
				return SLIM_E_INVAL;
			}
			return SLIM_E_OK;
		case BROWSERLIB_PROPERTY_ENABLE_JS_SCHEME:
			self->fIsJSSchemeEnabled = (slim_bool)in_set;
			return SLIM_E_OK;
	case BROWSERLIB_PROPERTY_MEMORYCRISIS_RESERVE:
#ifndef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
		return SLIM_E_GENERIC; /* not supported on this configuration */
#else
		if ((slim_int)in_set < 0) {
			return SLIM_E_INVAL;
		} else if ((slim_int)in_set == self->fMemoryCrisisReserveContext.fMemoryCrisisReserveSize) {
			/* do nothing */
		} else {
			if (self->fMemoryCrisisReserveContext.fMemoryCrisisReserve != slim_nil) {
				slim_handle_free(self->fMemoryCrisisReserveContext.fMemoryCrisisReserve);
				self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = slim_nil;
			}
			if ((slim_int)in_set > 0) {
				slim_handle reserve = slim_handle_alloc((slim_int)in_set);
				self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = reserve;
				if (reserve == slim_nil)
					return SLIM_E_NOMEM;
			}
			self->fMemoryCrisisReserveContext.fMemoryCrisisReserveSize = (slim_int)in_set;
		}
		return SLIM_E_OK;
#endif /* end BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY */
	case BROWSERLIB_PROPERTY_KEYREPEAT_INITIALDELAY:
		if ((slim_int)in_set < 0)
			return SLIM_E_INVAL;
		TBrowserLib_PropertySetKeyRepeatInitialDelay(self, (slim_int)in_set);
		return SLIM_E_OK;
	case BROWSERLIB_PROPERTY_KEYREPEAT_DELAY:
		if ((slim_int)in_set < 0)
			return SLIM_E_INVAL;
		TBrowserLib_PropertySetKeyRepeatDelay(self, (slim_int)in_set);
		return SLIM_E_OK;

	case BROWSERLIB_PROPERTY_HTTP_BYTE_RANGE_REQUEST:
		TBrowserLib_EnableHTTPByteRangeRequest(self, (slim_bool)in_set);
		return SLIM_E_OK;

	case BROWSERLIB_PROPERTY_REWRITE_REDIRECT_HTTPMETHOD:
		self->fRewriteRedirectHTTPMethod = (slim_bool)in_set;
		return SLIM_E_OK;

	case BROWSERLIB_PROPERTY_COLUMN_RENDERING:
		self->fColumnRendering = (slim_bool)in_set;
		return SLIM_E_OK;

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	case BROWSERLIB_PROPERTY_SWIFTNAVI_FIRSTVELOCITY:
		return TBrowserLib_SwiftNaviSetFirstVelocity(self, (slim_int)in_set);
	case BROWSERLIB_PROPERTY_SWIFTNAVI_FRICTION:
		return TBrowserLib_SwiftNaviSetFriction(self, (slim_int)in_set);
	case BROWSERLIB_PROPERTY_SWIFTNAVI_PROCESSCYCLE:
		return TBrowserLib_SwiftNaviSetProcessCycle(self, (slim_int)in_set);
#endif

	default:
			return SLIM_E_GENERIC;
	}
}

/** ÉEÉBÉìÉhÉEñàÇ…ÉuÉâÉEÉUÉvÉçÉpÉeÉBÇê›íËÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_property ÉvÉçÉpÉeÉBéÌï 
 * @param in_set ÉfÅ[É^É|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int
TBrowserLib_WindowSetProperty(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_property, slim_opaque in_set)
{
	TBrowserLibWindow *libwindow;

	libwindow = TBrowserLib_FindLibWindow(self, in_window);
	switch (in_property) {
	case BROWSERLIB_PROPERTY_MOVE_H_SCROLL:
		TBrowserLibWindow_PropertySetMoveHScroll(libwindow, (slim_int)in_set);
		return SLIM_E_OK;
	case BROWSERLIB_PROPERTY_MOVE_W_SCROLL:
		TBrowserLibWindow_PropertySetMoveWScroll(libwindow, (slim_int)in_set);
		return SLIM_E_OK;
	case BROWSERLIB_PROPERTY_MOVE_PAGE_H_SCROLL:
		TBrowserLibWindow_PropertySetMovePageHScroll(libwindow, (slim_int)in_set);
		return SLIM_E_OK;
	case BROWSERLIB_PROPERTY_MOVE_PAGE_W_SCROLL:
		TBrowserLibWindow_PropertySetMovePageWScroll(libwindow, (slim_int)in_set);
		return SLIM_E_OK;
#ifdef SLIM_CONFIG_USE_TINYHTML
	case BROWSERLIB_PROPERTY_BROWSING_MODE:
		/* This case should be handled by TBrowserLib_WindowSetRenderingMode */
		TBrowser_WindowSetBrowsingMode(TBrowserLib_Browser(self), libwindow->fBrowserWindow, (slim_int)in_set);
		return SLIM_E_OK;
#endif
	default:
		return SLIM_E_GENERIC;
	}
}

 /** ÉÜÅ[ÉUÅ[ÉfÅ[É^ÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_userdata ÉÜÅ[ÉUÅ[ÉfÅ[É^
 */
SLIM_API void
TBrowserLib_SetUserData(TBrowserLib *self, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
}

/*-----ÉuÉâÉEÉUëÄçÏ-----*/

/** ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃäeéÌÉvÉçÉOÉåÉXèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval sleepâ¬î\éûä‘(íPà msec)
 */
SLIM_API slim_int 
TBrowserLib_Progress(TBrowserLib *self)
{
	slim_int sleep;
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	slim_int sleep_swift;
#endif

	sleep = TBrowserLib_Function_Progress(self);
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	sleep_swift = TBrowserLib_SwiftNaviProgress(self);
	sleep = SLIM_MIN(sleep, sleep_swift);
#endif
	return sleep;
}

/** ÉuÉâÉEÉUÇÉTÉXÉyÉìÉhèÛë‘Ç…Ç∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_OKà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_Suspend(TBrowserLib *self)
{
	if(TBrowserLib_ReplyStatus(self) != BROWSERLIB_REPLY_STATES_ALL_END
		&& TBrowserLib_ReplyStatus(self) != BROWSERLIB_REPLY_STATES_REPLY_END){
		/* pending command reply must be processed */
		return SLIM_E_WOULDBLOCK;
	}

	self->fSuspend = slim_true;

	return SLIM_E_OK;
}

/** ÉuÉâÉEÉUÇÃÉTÉXÉyÉìÉhèÛë‘ÇâèúÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_OKà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_Resume(TBrowserLib *self)
{
	if (self->fSuspend)
		self->fSuspend = slim_false;
	BrowserLib_WakeUpCallback((slim_opaque)self);
	return SLIM_E_OK;
}

/** ÉRÉìÉeÉìÉcéÊìæóvãÅÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_url URLï∂éöóÒ
 * @param in_window ÉRÉìÉeÉìÉcÇéÊìæÇ∑ÇÈWindow
 * @param in_method HTTPÉÅÉ\ÉbÉh
 * @param in_flag ägí£óp(0ÇéwíË)
 * @param in_encoding POSTÉfÅ[É^ÉGÉìÉRÅ[Éhï˚ñ@
 * @param in_data POSTÉfÅ[É^
 * @param in_data_len POSTÉfÅ[É^ÉTÉCÉY
 * @param in_prefered_content_type ÉRÉìÉeÉìÉcÉ^ÉCÉvéwíË
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowSetLocation(
	TBrowserLib *self, 
	slim_char *in_url,
	TBrowserWindow *in_window, 
	slim_int in_method, 
	slim_int in_flag, 
	slim_int in_encoding, 
	slim_byte *in_data, 
	slim_int in_data_len, 
	slim_int in_prefered_content_type)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowserLibWindow *libWindow = TBrowserLib_FindLibWindow(self, in_window);
	TContentRequest req;
	TURLString url;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowserPane *pane;
#endif
	slim_int is_ok;

	/* Ugh! needs charset. */
	slim_int charset = LangSetInfo_GetArchCharSet(browser->fI18NConverterClass.fArchLangSet);
	/* in_url is not escaped, so escape it (nocdata) */
#if SLIM_CORE_CURRENT_VERSION > SLIM_CORE_VERSION_3_3_SP009
	slim_int err = slim_www_make_html_url_nocdata(
		slim_nil, 
		in_url, 
		slim_strlen(in_url), 
		charset, 
		charset,
		&browser->fURLSchemeInfoClass, 
		&url, 
		slim_nil);
#else
	slim_int err = slim_www_make_html_url_nocdata(
		slim_nil, 
		in_url, 
		slim_strlen(in_url), 
		charset, 
		&browser->fURLSchemeInfoClass, 
		slim_nil,
		&url, 
		slim_nil);
#endif

	if (err != SLIM_E_OK)
		return SLIM_E_GENERIC;

	err = TContentRequest_I18NInitializeUS(
		&req, 
		&browser->fContentClass, 
		SLIM_CONTENT_BY_USER, 
		SLIM_CONTENT_METHOD_POST, 
		slim_nil, 
		url, 
		SLIM_CHARSET_US_ASCII, 
		slim_nil);

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	pane = TBrowserWindow_RootPane(in_window);
#else
	TBrowserWindow_RootPane(in_window);
#endif
	TURLString_Delete(url);
	TContentRequest_Finalize(&req);
	if (in_method == SLIM_CONTENT_METHOD_GET) {
		slim_int flg = SLIM_CONTENT_BY_USER;
		if(in_flag){
			flg |= in_flag;
		}
		is_ok = TBrowser_WindowSetLocation(browser, in_window, in_url,  flg);
		err = (is_ok ? SLIM_E_OK : SLIM_E_GENERIC);
	} else if (in_method == SLIM_CONTENT_METHOD_POST) {
		err = TBrowserLib_SetLocationWithPost(self, in_url, in_window, in_flag, in_encoding, in_data, in_data_len, in_prefered_content_type);
	}
	libWindow->fPreferedContentType = in_prefered_content_type;
	return err;
}

/** ÉRÉìÉeÉìÉcéÊìæóvãÅÇçsÇ§(POST)
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_url URLï∂éöóÒ
 * @param in_window ÉRÉìÉeÉìÉcÇéÊìæÇ∑ÇÈWindow
 * @param in_method HTTPÉÅÉ\ÉbÉh
 * @param in_flag ägí£óp(0ÇéwíË)
 * @param in_encoding POSTÉfÅ[É^ÉGÉìÉRÅ[Éhï˚ñ@
 * @param in_data POSTÉfÅ[É^
 * @param in_data_len POSTÉfÅ[É^ÉTÉCÉY
 * @param in_prefered_content_type ÉRÉìÉeÉìÉcÉ^ÉCÉvéwíË
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
slim_int
TBrowserLib_SetLocationWithPost(
	TBrowserLib *self, 
	slim_char *in_url,
	TBrowserWindow *in_window,
	slim_int in_flag, 
	slim_int in_encoding, 
	slim_byte *in_data, 
	slim_int in_data_len, 
	slim_int in_prefered_content_type)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowserLibWindow *libWindow = TBrowserLib_FindLibWindow(self, in_window);
	TContentRequest req;
	slim_bool result;
	TURLString url;
	TBrowserPane *pane;

	/* Ugh! needs charset. */
	slim_int charset = LangSetInfo_GetArchCharSet(browser->fI18NConverterClass.fArchLangSet);
	/* in_url is not escaped, so escape it (nocdata) */
#if SLIM_CORE_CURRENT_VERSION > SLIM_CORE_VERSION_3_3_SP009
	slim_int err = slim_www_make_html_url_nocdata(
		slim_nil, 
		in_url, 
		slim_strlen(in_url), 
		charset, 
		charset,
		&browser->fURLSchemeInfoClass, 
		&url, 
		slim_nil);
#else
	slim_int err = slim_www_make_html_url_nocdata(
		slim_nil, 
		in_url, 
		slim_strlen(in_url), 
		charset, 
		&browser->fURLSchemeInfoClass, 
		slim_nil,
		&url, 
		slim_nil);
#endif
	if (err != SLIM_E_OK)
		return SLIM_E_GENERIC;

	err = TContentRequest_I18NInitializeUS(
		&req, 
		&browser->fContentClass, 
		SLIM_CONTENT_BY_USER, 
		SLIM_CONTENT_METHOD_POST, 
		slim_nil, 
		url, 
		SLIM_CHARSET_US_ASCII, 
		slim_nil);

	pane = TBrowserWindow_RootPane(in_window);

	TContentRequest_SetPostDataSS(&req, in_encoding, in_data, in_data_len);
	result = TBrowserPane_SetLocation(pane, slim_nil, &req);
	TURLString_Delete(url);
	TContentRequest_Finalize(&req);

	libWindow->fPreferedContentType = in_prefered_content_type;

	return (result ? SLIM_E_OK : SLIM_E_GENERIC);
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃÉäÉçÅ[ÉhèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_force slim_trueÇéwíËÇ∑ÇÈÇ∆cacheÇñ≥éãÇµÇƒçƒì«Ç›çûÇ›ÇçsÇ§ÅB
 * @retval SLIM_E_OK		ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowReload(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int in_flag)
{
	slim_int flag;
	/* NF3.4à»è„ */
	switch(in_flag){
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
	case BROWSERLIB_RELOAD_MODE_NORMAL_ALL:
		flag = SLIM_RELOAD_MODE_NORMAL_ALL;
		break;
	case BROWSERLIB_RELOAD_MODE_FORCE_ALL:
		flag = SLIM_RELOAD_MODE_FORCE_ALL;
		break;
	case BROWSERLIB_RELOAD_MODE_WEAK_ALL:
		flag = SLIM_RELOAD_MODE_WEAK_ALL;
		break;
#else
	case BROWSERLIB_RELOAD_MODE_NORMAL_ALL:
	case BROWSERLIB_RELOAD_MODE_WEAK_ALL:
		flag = slim_false;
		break;
	case BROWSERLIB_RELOAD_MODE_FORCE_ALL:
		flag = slim_true;
		break;
#endif
	default:
		SLIM_ASSERT_MSG(slim_false,"specify an appropriate value BROWSERLIB_RELOAD_MODE_xxx");
		return SLIM_E_GENERIC;
		break;
	}
	if (TBrowser_WindowReload(TBrowserLib_Browser(self), in_window, flag))
		return SLIM_E_OK;
	return SLIM_E_GENERIC;
}

SLIM_API slim_int 
TBrowserLib_WindowSetLocationPageMemoURL(
	TBrowserLib *self, 
	TBrowserWindow *in_window)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	if(TBrowserLib_WindowIsContentPageSave(self, in_window)){
		TURLString url;
		TString str;
		slim_int err, ret, mode, charset;
		if (browser->fPref.fUseIDN) {
			mode = SLIM_URL_READABLE_DEFAULT_IDN;
		} else {
			mode = SLIM_URL_READABLE_DEFAULT_NOIDN;
		}
		charset = LangSetInfo_GetArchCharSet(browser->fI18NConverterClass.fArchLangSet);
		err = TBrowser_PaneMakeURLReadableString(browser, TBrowserWindow_RootPane(in_window), charset, mode, &str);
		if (err != SLIM_E_OK) {
			return SLIM_E_GENERIC;
		}
		url = URLString_NewTS(str);
		ret = TBrowser_WindowSetLocation(browser, in_window, TURLString_Lock(url), SLIM_CONTENT_CACHE_NOCACHE);
		TURLString_Unlock(url);
		TURLString_Delete(url);
		TString_Delete(str);
		if(ret == slim_false)
			return SLIM_E_GENERIC;
		else
			return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}
/** ï\é¶íÜPaneÇÃÉäÉçÅ[ÉhèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param in_force slim_trueÇéwíËÇ∑ÇÈÇ∆cacheÇñ≥éãÇµÇƒçƒì«Ç›çûÇ›ÇçsÇ§ÅB
 * @retval SLIM_E_OK		ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_PaneReload(
	TBrowserLib *self, 
	TBrowserPane *in_pane, 
	slim_int in_flag)
{
	slim_int flag;
	switch(in_flag){
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_4_SP000
	case BROWSERLIB_RELOAD_MODE_NORMAL_ALL:
		flag = SLIM_RELOAD_MODE_NORMAL_ALL;
		break;
	case BROWSERLIB_RELOAD_MODE_FORCE_ALL:
		flag = SLIM_RELOAD_MODE_FORCE_ALL;
		break;
	case BROWSERLIB_RELOAD_MODE_WEAK_ALL:
		flag = SLIM_RELOAD_MODE_WEAK_ALL;
		break;
#else
	case BROWSERLIB_RELOAD_MODE_NORMAL_ALL:
	case BROWSERLIB_RELOAD_MODE_WEAK_ALL:
		flag = slim_false;
		break;
	case BROWSERLIB_RELOAD_MODE_FORCE_ALL:
		flag = slim_true;
		break;
#endif
	default:
		SLIM_ASSERT_MSG(slim_false,"specify an appropriate value BROWSERLIB_RELOAD_MODE_xxx");
		return SLIM_E_GENERIC;
		break;
	}
	if (TBrowser_PaneReload(TBrowserLib_Browser(self), in_pane, flag))
		return SLIM_E_OK;
	return SLIM_E_GENERIC;
}

SLIM_API slim_int 
TBrowserLib_PaneSetLocationPageMemoURL(
	TBrowserLib *self, 
	TBrowserPane *in_pane)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	if(TBrowserLib_WindowIsContentPageSave(self, in_pane->fBrowserWindow)){
		TURLString url;
		TString str;
		slim_int ret,method = 0;
		slim_int err, charset, mode;
		TContentRequest req;
		iTContentSpec *ispec;
		iTContent *icontent;

		if (browser->fPref.fUseIDN) {
			mode = SLIM_URL_READABLE_DEFAULT_IDN;
		} else {
			mode = SLIM_URL_READABLE_DEFAULT_NOIDN;
		}
		charset = LangSetInfo_GetArchCharSet(browser->fI18NConverterClass.fArchLangSet);
		err = TBrowser_PaneMakeURLReadableString(browser, in_pane, charset, mode, &str);
		if (err != SLIM_E_OK) {
			return SLIM_E_GENERIC;
		}
		url = URLString_NewTS(str);
		
		if (in_pane->fContent) {
			icontent = TContent_Lock(in_pane->fContent);
			if (icontent) {
				ispec = TContentSpec_Lock(icontent->fContentSpec);
				if (ispec) {
					method = ispec->fMethod;
					TContentSpec_Unlock(icontent->fContentSpec);
				}
				TContent_Unlock(in_pane->fContent);
			}
		}
		/* in_url is not escaped, so escape it (nocdata) */
		err = TContentRequest_I18NInitializeUS(&req, &browser->fContentClass, SLIM_CONTENT_CACHE_NOCACHE, method, slim_nil, url, SLIM_CHARSET_US_ASCII, slim_nil);
		if ((err != SLIM_E_OK) || (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN)){
			if ((err == SLIM_E_INVAL) || (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN)) {
				TBrowser_PostError(browser, SLIM_BROWSER_ERROR_TYPE_WINDOW, in_pane->fBrowserWindow, SLIM_BROWSER_ERROR_BADURL, url, 0); 
			}
			if (err == SLIM_E_OK) {
				TContentRequest_Finalize(&req);
			}
			TURLString_Delete(url);
			TString_Delete(str);
			return slim_false; /* SLIM_E_NOMEM, SLIM_E_INVAL, SCHEME_UNKNOWN */
		}
		ret = TBrowserPane_SetLocation(in_pane, in_pane, &req);
		TURLString_Delete(url);
		TString_Delete(str);
		if (ret == slim_false)
			return SLIM_E_GENERIC;
		else
			return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

static slim_bool
TBrowserCommand_IsMatchedWithRequestInclusion(TBrowserCommand *self, slim_opaque in_arg)
{
	return ((self->fCommandID == SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION) &&
		(self->u.RequestInclusion.fBrowserPane->fBrowserWindow == (TBrowserWindow*)in_arg));
}

static void
TBrowserLib_ZapRequestInclusion(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBRCmdMatchParam param;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fProc = TBrowserCommand_IsMatchedWithRequestInclusion;
	param.u.Callback.fArg = (slim_opaque)in_window;
	TBrowser_ZapCommandsByParam(TBrowserLib_Browser(self), &param);
}

/** ÉuÉâÉEÉUÇÃÉAÉ{Å[ÉgèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @retval SLIM_E_OK		ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowAbort(TBrowserLib *self, TBrowserWindow *in_window)
{
	if (slim_nil==in_window) {
		return SLIM_E_INVAL;
	}

	if(!TBrowserLib_GetStateChangeInfo(self, in_window, BROWSERLIB_STATECHANGE_LOADING)) {
		/* Abort works only in loading */
		return SLIM_E_GENERIC;
	}

	/* ÉRÉìÉeÉìÉcì«Ç›çûÇ›ÇÃíÜé~ */
	TBrowser_WindowAbort(TBrowserLib_Browser(self), in_window);
	TBrowserLib_ZapRequestInclusion(self, in_window);

	return SLIM_E_OK;
}

/** Keep-AliveíÜHTTPê⁄ë±ÇÇ∑Ç◊ÇƒêÿífÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_CloseAllKeepAlive(TBrowserLib *self)
{
	TBrowser_CloseAllKeepAlive(TBrowserLib_Browser(self));
	return SLIM_E_OK;
}

/** HTTP Keep-AliveÇ©Ç«Ç§Ç©ï‘Ç∑
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval slim_false	KeepAliveíÜÇ≈Ç»Ç¢
 * @retval è„ãLà»äO		KeepAliveíÜ
 */
SLIM_API slim_bool 
TBrowserLib_IsKeepAlive(TBrowserLib *self)
{
	THTTPStreamPool* pool = &TBrowserLib_Browser(self)->fHTTPChannelClass.fStreamClass.fStreamPool;
    return THTTPTCPStream_IsKeepAlive (&pool->fStreams[0]);
}

/** ÉuÉâÉEÉUÉRÉìÉeÉìÉcÉLÉÉÉbÉVÉÖÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearCache(TBrowserLib *self)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowser_ClearL1Cache(browser);
	TBrowser_ClearL2Cache(browser);
}

/** SSLÉZÉbÉVÉáÉìÉLÉÉÉbÉVÉÖÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearSSLSessionCache(TBrowserLib *self)
{
	TBrowser_ClearSSLSessionCache(TBrowserLib_Browser(self));
}

/** ÉuÉâÉEÉUîFèÿèÓïÒÉLÉÉÉbÉVÉÖÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearAuthCache(TBrowserLib *self)
{
	TBrowser_ClearAuthCache(TBrowserLib_Browser(self));
}

/** ÉuÉâÉEÉUÉRÉìÉeÉìÉcñKñ‚ÉäÉXÉgÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearVisitList(TBrowserLib *self)
{
	TBrowserVisit *visit = TBrowser_VisitList(TBrowserLib_Browser(self));
	TBrowserVisit_MakeEmpty(visit);

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	if (self->fVstPageThumbnailEnable) {
		SLIM_ASSERT(self->fVstPageThumbnailCache);
		TPageThumbnailCache_MakeEmpty(self->fVstPageThumbnailCache);
	}
#endif
}

/** DNSÉLÉÉÉbÉVÉÖÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearDNSCache(TBrowserLib *self)
{
	TBrowser_ClearDNSCache(TBrowserLib_Browser(self));
}

/** ÉqÉXÉgÉäÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_WindowClearHistory(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	slim_bool in_back, 
	slim_bool in_forw)
{
	TBrowser_WindowHistoryClear(TBrowserLib_Browser(self), in_window, in_back, in_forw);
}

/** ÉNÉbÉLÅ[ÇÉNÉäÉAÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API void 
TBrowserLib_ClearCookie(TBrowserLib *self)
{
	TBrowser_ClearCookieEntries(TBrowserLib_Browser(self));
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃï∂éöÉRÅ[ÉhÇïœçXÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ïœçXëŒè€ÇÃÉyÉCÉì
 * @param in_charset ï∂éöÉRÅ[Éh(SLIM_CHARSET_SHIFT_JISìô)
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowSetPageCharset(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int in_charset,
	slim_int in_langset)
{
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowChangeCurrentI18NConvParam(
		TBrowserLib_Browser(self),
		in_window,
		in_charset,
		in_langset);

	return SLIM_E_OK;
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃÉAÉjÉÅÅ[ÉVÉáÉìGIFÇÃêßå‰ÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_op êßå‰ÉRÅ[Éh
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowControlAnimation(
   TBrowserLib *self, 
   TBrowserWindow* in_window, 
   slim_int in_op)
{
	switch (in_op) {
	case BROWSERLIB_CONTROLANIMATION_CMD_START:
		TBrowser_WindowSetAnimateImage(TBrowserLib_Browser(self), in_window, slim_true);
		break;
	case BROWSERLIB_CONTROLANIMATION_CMD_STOP:
		TBrowser_WindowSetAnimateImage(TBrowserLib_Browser(self), in_window, slim_false);
		break;
	case BROWSERLIB_CONTROLANIMATION_CMD_PAUSE:
		/* FlashëŒâûéûÇ…égópÇ∑ÇÈó\íË */
		break;
	case BROWSERLIB_CONTROLANIMATION_CMD_RESTART:
		/* FlashëŒâûéûÇ…égópÇ∑ÇÈó\íË */
		break;
	default:
		return SLIM_E_GENERIC;
	}
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowRenovate(
		TBrowserLib_Browser(self),
		in_window,
		SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE,
		SLIM_INT_MIN);
	return SLIM_E_OK;
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃÉLÅ[ÉCÉxÉìÉgèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_key ÉLÅ[ÉRÅ[Éh
 * @param in_pane ÉuÉâÉEÉUÉyÉCÉì
 * @param in_viewrect ÉuÉâÉEÉUÉyÉCÉìÇÃÉEÉBÉìÉhÉEÉTÉCÉY
 * @param in_scroll ÉXÉNÉçÅ[Éãó 
 * @param in_margin ÉAÉìÉJÅ[ÇÉtÉHÅ[ÉJÉXà⁄ìÆëŒè€Ç∆Ç∑ÇÈâÊñ óÃàÊÇ…ëŒÇ∑ÇÈÉ}Å[ÉWÉì
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_bool 
TBrowserLib_PaneHandleKeyEvent(
	TBrowserLib *self, 
	TBrowserPane *in_pane, 
	slim_int in_key, 
	slim_int in_char,
	slim_int in_modifier,
	slim_int in_event)
{
	slim_bool ret = slim_false;
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	if(self->fUIEventHandler){
		/* UIEventHandlerégópéûÇÕñ{APIÇíºê⁄åƒÇ—èoÇµÇƒÇÕÇ»ÇÁÇ»Ç¢ */
		return slim_false;
	}
#endif
	switch(in_event){
	case BROWSERLIB_KEY_EVENT_PRESS:
		ret = TBrowserLib_Function_KeyPress(self,in_pane,in_key,in_char,in_modifier);
		if(in_char != SLIM_CHAR_UNDEFINED && ret != slim_false){
			/* ÉLÅ[ÉRÅ[ÉhÇ∆ï∂éöÉRÅ[ÉhÇ™ìØéûÇ…í ím*/
			ret = TBrowserLib_Function_KeyChar(self,in_pane,in_key,in_char,in_modifier);
		}
		break;
	case BROWSERLIB_KEY_EVENT_RELEASE:
		ret = TBrowserLib_Function_KeyRelease(self,in_pane,in_key,in_char,in_modifier);
		break;
	case BROWSERLIB_KEY_EVENT_CHAR:
		ret = TBrowserLib_Function_KeyChar(self,in_pane,in_key,in_char,in_modifier);
		break;
	default:
		break;
	};
	return ret;
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃäeéÌÉLÅ[óLå¯ñ≥å¯èÛë‘ÇçƒåvéZÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ÉuÉâÉEÉUÉyÉCÉì
 */
SLIM_API void
TBrowserLib_PaneUpdateUIGuidance(TBrowserLib *self, TBrowserPane *in_pane)
{
	TBrowserWindow *bw;
	slim_int uiguidance;
	TBrowserLibWindow *blw;

	if (in_pane == slim_nil) {
		return;
	}

	bw = in_pane->fBrowserWindow;

	uiguidance = 0;

	blw = TBrowserLib_FindLibWindow(self, bw);
	if (blw == slim_nil) {
		return;
	}

	if (self->fNotifyFocusMoveProc) {
		(*self->fNotifyFocusMoveProc)(self, bw);
	}

	if( TBrowserLib_Function_UpdateUIGuidance(self, in_pane, &uiguidance) ) {
		blw->fUIGuidance = uiguidance;
		TBrowserLib_NotifyUIGuidance(self,blw);
	}
}

/** ÉyÅ[ÉWÉqÉXÉgÉäÇÃà⁄ìÆÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ÉqÉXÉgÉäà⁄ìÆÇ∑ÇÈwindow
 * @param in_n éwíËÇµÇΩÉyÅ[ÉWêîÇæÇØÅAÉqÉXÉgÉäÇëOå„à⁄ìÆÇ∑ÇÈ
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowHistoryBackForw(TBrowserLib *self, TBrowserWindow* in_window, slim_int in_n)
{
	TBrowser *browser;
	slim_int ret;

	if (!TBrowserWindow_IsViewerMode(in_window)) {
		browser = TBrowserLib_Browser(self);
		if (TBrowser_WindowHistoryCanGo(browser, in_window, in_n)) {
			ret = TBrowserLib_CheckHistoryCache(self, in_window, in_n);
			if (!ret) {
				TBrowserLib_SetBackUpCacheType(self, SLIM_CONTENT_CACHE_NOCACHE);
			}
			if ((in_n < 0) && (!TBrowser_WindowHistoryCanGo(browser, in_window, 1))) {
				/* Back from the top of history */
				TBrowserLib_CreateVisitedPageThumbnail(self, in_window, slim_false);
			}
			TBrowser_WindowHistoryBackForw(browser, in_window, in_n);
			if (!ret) {
				TBrowserLib_ReturnBackUpCacheType(self);
			}
			return SLIM_E_OK;
		}
	}
	return SLIM_E_GENERIC;
}

/** åªç›ÉAÉNÉeÉBÉuÇ»ÉuÉâÉEÉUÉyÉCÉìÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval ÉAÉNÉeÉBÉuÇ»ÉuÉâÉEÉUÉyÉCÉì
 * @retval éÊìæÇ≈Ç´Ç»Ç©Ç¡ÇΩèÍçáÇ…ÇÕslim_nilÇï‘Ç∑ÅB
 */
SLIM_API TBrowserPane* 
TBrowserLib_WindowActiveBrowserPane(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowserWindow_FocusedPane(in_window);
}

/** ÉÜÅ[ÉUÅ[ÉfÅ[É^ÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 */
SLIM_API slim_opaque 
TBrowserLib_UserData(TBrowserLib *self)
{
	return self->fUserData;
}

/** ÉEÉBÉìÉhÉEì‡ÇÃÉyÅ[ÉWëSëÃÇÃÉNÉäÉAÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
 * @retval != slim_false ê¨å˜
 * @retval == slim_false é∏îs
 */
SLIM_API slim_bool 
TBrowserLib_WindowClear(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowClear(TBrowserLib_Browser(self), in_window);
}

/** ÉvÉçÉOÉåÉXèÓïÒÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€Ç∆Ç∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param out_info ÉvÉçÉOÉåÉXèÓïÒç\ë¢ëÃÇ÷ÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_WindowProgressInfo(
	TBrowserLib *self, 
	TBrowserWindow *in_window,
	TBrowserProgressInfo *out_info)
{
	TBrowser_WindowProgressInfo(
		TBrowserLib_Browser(self),
		in_window,
		out_info);
}

SLIM_API void
TBrowserLib_WindowOptimizedProgressInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibWindowProgressInfo *out_info)
{
	TBrowserProgressInfo info;
	TBrowserLibCountImageArg arg;

	TBrowser_WindowProgressInfo(TBrowserLib_Browser(self), in_window, &info);
	out_info->fDoneFlag = info.fDoneFlag;
	out_info->fTotalRequestLength = info.fTotalRequestLength;
	out_info->fTotalRequestSent = info.fTotalRequestSent;
	out_info->fContents = info.fContents;
	out_info->fTotalCurrentLength = info.fTotalCurrentLength;
	out_info->fTotalContentLength = info.fTotalContentLength;
	out_info->fUnknownContents = info.fUnknownContents;
	out_info->fUnknownCurrentLength = info.fUnknownCurrentLength;
	out_info->fPercent = info.fPercent;

	if (TBrowserLib_LastProgressPercent(self, in_window) <= info.fPercent) {
		out_info->fOptimizedPercent = info.fPercent;
	} else {
		out_info->fOptimizedPercent = TBrowserLib_LastProgressPercent(self, in_window);
	}
	TBrowserLib_SetLastProgressPercent(self, in_window, out_info->fOptimizedPercent);

	/* count image inclusion */
	slim_memset(&arg, 0, sizeof(TBrowserLibCountImageArg));
	arg.fInclusionType = SLIM_PAGEINCL_TYPE_IMAGE;
	arg.fContentType = BROWSERLIB_COUNT_MIME_TYPE_ALL;
	arg.fCountType = BROWSERLIB_COUNT_TYPE_DONE;
	arg.fFlag = 0;
	arg.fCheckValidImage = slim_false;
	TBrowserLib_WindowCountInclusionEx(self, in_window, &arg);
	out_info->fTotalImages = arg.fTotalCount;
	out_info->fTotalLoadedImages = arg.fCount;
}

SLIM_API void
TBrowserLib_TidyWindowOptimizedProgressInfo(TBrowserLib *self, TBrowserLibWindowProgressInfo *in_info)
{
	slim_memset(in_info, 0, sizeof(TBrowserLibWindowProgressInfo));
}

/** éwíËÇ≥ÇÍÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃÉyÅ[ÉWëSëÃÇÃägëÂÅ^èkè¨ÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
 * @param in_zoom       ägëÂó¶
 * @param in_renovate   âÊñ çƒï`âÊÉtÉâÉO
 */
SLIM_API void 
TBrowserLib_WindowSetZoom(TBrowserLib *self, TBrowserWindow *in_window,slim_int in_zoom, slim_bool in_renovate)
{
	slim_int number, denom;
	TBrowser *browser = TBrowserLib_Browser(self);

	TBrowser_WindowSetMag(browser, in_window, 1, 1);

	number = in_zoom;
	denom = 100;

	TBrowser_WindowSetMag(browser, in_window, number, denom);
	if (in_renovate == slim_false)
		return;
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowRenovate(browser, in_window, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, 0);
}

/** éwíËÇ≥ÇÍÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃï∂éöÉTÉCÉYÇÃägëÂÅ^èkè¨ÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
 * @param in_zoom       ägëÂó¶
 * @param in_renovate   âÊñ çƒï`âÊÉtÉâÉO
 */
SLIM_API void 
TBrowserLib_WindowSetFontZoom(TBrowserLib *self, TBrowserWindow *in_window,slim_int in_zoom, slim_bool in_renovate)
{
	slim_int number, denom;
	TBrowser *browser = TBrowserLib_Browser(self);

	TBrowser_WindowSetTextMag(browser, in_window, 1, 1);

	number = in_zoom;
	denom = 100;

	TBrowser_WindowSetTextMag(browser, in_window, number, denom);
	if (in_renovate == slim_false)
		return;
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowRenovate(browser, in_window, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, 0);
}

/** ÉEÉBÉìÉhÉEì‡ÇÃâÊëúÉTÉCÉYÇÃägëÂÅ^èkè¨ÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
 * @param in_zoom       ägëÂó¶
 * @param in_renovate   âÊñ çƒï`âÊÉtÉâÉO
 */
SLIM_API void 
TBrowserLib_WindowSetImageZoom(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_zoom, slim_bool in_renovate)
{
	slim_int number, denom;
	TBrowser *browser = TBrowserLib_Browser(self);

	TBrowser_WindowSetImageMag(browser, in_window, 1, 1);

	number = in_zoom;
	denom = 100;

	TBrowser_WindowSetImageMag(browser, in_window, number, denom);
	if (in_renovate == slim_false)
		return;
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowRenovate(browser, in_window, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, 0);
}

/** éwíËÇ≥ÇÍÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃÉyÅ[ÉWëSëÃÇÃÉYÅ[ÉÄílÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
*/
SLIM_API slim_int 
TBrowserLib_WindowZoom(TBrowserLib *self, TBrowserWindow *in_window)
{
	slim_int		number, denom, zoom;
/**/
	SLIM_ASSERT(in_window != slim_nil);
	denom = TBrowserWindow_MagDenom(in_window);
	number = TBrowserWindow_MagNumer(in_window);

	zoom = (number * 100) / denom;
	return zoom;
}


/** éwíËÇ≥ÇÍÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃÉtÉHÉìÉgÇÃÉYÅ[ÉÄílÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
*/
SLIM_API slim_int 
TBrowserLib_WindowFontZoom(TBrowserLib *self, TBrowserWindow *in_window)
{
	slim_int		number, denom, zoom;
/**/
	SLIM_ASSERT(in_window != slim_nil);
	denom = TBrowserWindow_TextMagDenom(in_window);
	number = TBrowserWindow_TextMagNumer(in_window);

	zoom = (number * 100) / denom;
	return zoom;
}

/** éwíËÇ≥ÇÍÇΩÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃÉCÉÅÅ[ÉWÇÃÉYÅ[ÉÄílÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window		ëŒè€ÇÃÉuÉâÉEÉUWindow
*/
SLIM_API slim_int
TBrowserLib_WindowImageZoom(TBrowserLib *self, TBrowserWindow *in_window)
{
	slim_int		number, denom, zoom;
/**/
	SLIM_ASSERT(in_window != slim_nil);
	denom = TBrowserWindow_ImageMagDenom(in_window);
	number = TBrowserWindow_ImageMagNumer(in_window);

	zoom = (number * 100) / denom;
	return zoom;
}

slim_bool 
TBrowserLib_DefaultWindowSelectFrame(TBrowserLib *self,TBrowserWindow* in_window, TBrowserPane *in_pane)
{
	TBrowser *browser;
	TBrowserPane *pane, *selected_pane, *parent_pane;
	slim_bool ret;
	browser = TBrowserLib_Browser(self);
	pane = in_pane;

	if (in_window == slim_nil) {
		return slim_false;
	}
	if (pane == slim_nil) {
		/* When not pointing any pane */
		TFocusMoveInfo info;
		TBrowser_FocusMoveInfo(browser, in_window, &info, 0, 0);
		pane = info.fFocusedPane;
	}

	/* if pane is rootpane,
	 * ret -> slim_true and selected_pane -> slim_nil.
	 * ret have to be slim_false.
	 * and it can not check by ret's value if it did Frame-in.
	 */
	ret = TBrowser_WindowSelectPane(browser, in_window, pane);
	selected_pane = TBrowserWindow_SelectedPane(in_window);
	if (selected_pane == slim_nil) {
		return slim_false;
	}
	SLIM_ASSERT(in_window->fTextSelectionPane != slim_nil);
	parent_pane = in_window->fTextSelectionPane;

	while (parent_pane != slim_nil) {
		if (parent_pane == selected_pane) {
			return slim_true; /* if selected_pane is fTextSelectionPane or the one of parent panes of fTextSelectionPane, not change */
		}
		parent_pane = TBrowser_WindowSearchParentFrame(browser, in_window, parent_pane);
	}

	/* delete the display of text searched before and change the search start pane */
	TBrowserWindow_StartTextSelection(in_window, selected_pane); /* initialize : selected_pane */
	in_window->fTextSelectionPane = selected_pane;

	return ret;
}

/** ÉtÉåÅ[ÉÄÇÃëIë
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëIëÇ∑ÇÈÉyÉCÉìÇ™ä‹Ç‹ÇÍÇƒÇ¢ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_pane	ëIëÇ∑ÇÈÉyÉCÉì
 * @retval != slim_false 	ê¨å˜
 * @retval == slim_false 	é∏îs
 */
SLIM_API slim_bool 
TBrowserLib_WindowSelectFrame(
	TBrowserLib *self, 
	TBrowserWindow *in_window,
	TBrowserPane *in_pane)
{
	return TBrowserLib_Function_WindowSelectFrame(self, in_window,in_pane);
}

slim_bool
TBrowserLib_DefaultWindowDeselectFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowDeselectPane(TBrowserLib_Browser(self),in_window);
}

/** ÉtÉåÅ[ÉÄÇÃëIëÇÃâèú
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëIëÇâèúÇ∑ÇÈÉyÉCÉìÇ™ä‹Ç‹ÇÍÇƒÇ¢ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false 	ê¨å˜
 * @retval == slim_false 	é∏îs
 */
SLIM_API slim_bool 
TBrowserLib_WindowDeselectFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowserLib_Function_WindowDeselectFrame(self,in_window);
}

/** ÉtÉåÅ[ÉÄóLñ≥ÇÃämîF
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ÉtÉåÅ[ÉÄÇÃóLñ≥ÇämîFÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false 	ÉtÉåÅ[ÉÄÇ™ë∂ç›Ç∑ÇÈ
 * @retval == slim_flase 	ÉtÉåÅ[ÉÄÇ™ë∂ç›ÇµÇ»Ç¢
 */
SLIM_API slim_bool 
TBrowserLib_WindowIsFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowHasNextSplitFrame(TBrowserLib_Browser(self), in_window);
}

/** ëIëÇ≥ÇÍÇƒÇ¢ÇÈÉtÉåÅ[ÉÄÇÃéÊìæ
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëIëÇ≥ÇÍÇƒÇ¢ÇÈÉtÉåÅ[ÉÄÇéÊìæÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_nil 	ëIëÇ≥ÇÍÇƒÇ¢ÇÈÉtÉåÅ[ÉÄÇÃÉyÉCÉì
 * @retval == slim_nil 	ëIëÇ≥ÇÍÇƒÇ¢Ç»Ç¢
 */
SLIM_API TBrowserPane* 
TBrowserLib_WindowSelectedFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowserWindow_SelectedPane(in_window);
}

/** ëOå„ÇÃÉtÉåÅ[ÉÄÇÃåüçı
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ÉtÉåÅ[ÉÄÇéÊìæÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_pane	ãNì_Ç∆Ç∑ÇÈÉyÉCÉì
 * @param in_n		éüÇÃÉtÉåÅ[ÉÄÅiê≥ÇÃílÅjÅAëOÇÃÉtÉåÅ[ÉÄÅiïâÇÃílÅj
 * @retval != slim_nil 	ÉtÉåÅ[ÉÄÇÃÉyÉCÉì
 * @retval == slim_nil 	ÉtÉåÅ[ÉÄÇ™ë∂ç›ÇµÇ»Ç¢
*/
SLIM_API TBrowserPane* 
TBrowserLib_WindowSearchFrame(
	TBrowserLib *self, 
	TBrowserWindow *in_window,
	TBrowserPane *in_pane,
	slim_int in_n)
{
	if (in_n > 0) {
		return TBrowser_WindowSearchNextSplitFrame(
			TBrowserLib_Browser(self), 
			in_window, 
			in_pane);
	} else if (in_n < 0) {
		return TBrowser_WindowSearchPrevSplitFrame(
			TBrowserLib_Browser(self), 
			in_window, 
			in_pane);
	} else {
		return slim_nil;
	}
}

TBrowserPane *
TBrowserLib_WindowRootIFrame(TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserPane *root_pane, *iframe_pane;

	SLIM_ENTER(BrowserLib_IMODE_RootIFrame);

	root_pane = in_window->fRootPane;
	if (!in_pane)
		return root_pane;
	iframe_pane = in_pane;
	while (iframe_pane != root_pane) {
		if (iframe_pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)
			break;
		iframe_pane = iframe_pane->fParent;
	}
	return iframe_pane;
}

/* Uguuu
	ïWèÄÇÃAPI(TBrowser_WindowSearchNextFrame)Ç≈ÇÕÅAîÒÉtÉåÅ[ÉÄì‡ÇÃÉCÉìÉâÉCÉìÉtÉåÅ[ÉÄÇåüçıÇ≈Ç´Ç»Ç¢à◊
	TBrowserPane_IsSelectablePaneÇäOÇµÇΩAPIÇà⁄êA
*/
TBrowserPane *
TBrowserLib_WindowSearchNextFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_bool in_ignore_iframe)
{
	TBrowserPane *root_pane, *start_pane, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool found;

	start_pane = (in_pane != slim_nil ? in_pane : in_window->fFocusedPane);
	root_pane = in_ignore_iframe ? TBrowserLib_WindowRootIFrame(in_window, start_pane) : TBrowserWindow_RootPane(in_window);
	if (start_pane == slim_nil)
		start_pane = root_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	found = slim_false;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)) {
			    TBrowserPaneTraverse_SkipDescendants(&trav); 
			} else {
				found = slim_true;
				break;
			}
		}
	}
	if (!found && start_pane != root_pane) {
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			if (dir == SLIM_DOWN) {
				if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) && (pane != root_pane)) {
				    TBrowserPaneTraverse_SkipDescendants(&trav); 
				} else {
					found = slim_true;
					break;
				}
			}
		}
	}
	if (found)
		return pane;
	else
		return slim_nil;
}

TBrowserPane *
TBrowserLib_WindowSearchPrevFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_bool in_ignore_iframe)
{
	TBrowserPane *root_pane, *start_pane, *prev_pane, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;

	start_pane = (in_pane != slim_nil ? in_pane : in_window->fFocusedPane);
	root_pane = in_ignore_iframe ? TBrowserLib_WindowRootIFrame(in_window, start_pane) : TBrowserWindow_RootPane(in_window);
	if (start_pane == slim_nil)
		start_pane = root_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	prev_pane = start_pane;
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		if (dir == SLIM_DOWN) {
			if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT))
			    TBrowserPaneTraverse_SkipDescendants(&trav); 
			else
				prev_pane = pane;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}

	if (start_pane != root_pane) {
		pane = root_pane;
		dir = SLIM_DOWN;
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			if (dir == SLIM_DOWN) {
				if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) && (pane != root_pane))
				    TBrowserPaneTraverse_SkipDescendants(&trav); 
				else
					prev_pane = pane;
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	}

	return (prev_pane != start_pane ? prev_pane : slim_nil);
}

/** ÉtÉåÅ[ÉÄÇÃåüçı
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ÉtÉåÅ[ÉÄÇéÊìæÇ∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_pane	ãNì_Ç∆Ç∑ÇÈÉyÉCÉì
 * @param in_n		éüÇÃÉtÉåÅ[ÉÄÅiê≥ÇÃílÅjÅAëOÇÃÉtÉåÅ[ÉÄÅiïâÇÃílÅj
 * @retval != slim_nil 	ÉtÉåÅ[ÉÄÇÃÉyÉCÉì
 * @retval == slim_nil 	ÉtÉåÅ[ÉÄÇ™ë∂ç›ÇµÇ»Ç¢
*/
SLIM_API TBrowserPane*
TBrowserLib_WindowSearchFrameWithIFrame(TBrowserLib *self, TBrowserWindow *in_window,TBrowserPane *in_pane,slim_int in_n, slim_int in_ignore_iframe)
{
	if (in_n > 0) {
		return TBrowserLib_WindowSearchNextFrame(self,in_window,in_pane,in_ignore_iframe);
	} else if (in_n < 0) {
		return TBrowserLib_WindowSearchPrevFrame(self,in_window,in_pane,in_ignore_iframe);
	} else {
		return slim_nil;
	}
}

/** ëOå„ÇÃÉtÉåÅ[ÉÄÇ÷ÇÃà⁄ìÆ
 * @param self		ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ÉtÉåÅ[ÉÄÇ™ë∂ç›Ç∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_n		éüÇÃÉtÉåÅ[ÉÄÅiê≥ÇÃílÅjÅAëOÇÃÉtÉåÅ[ÉÄÅiïâÇÃílÅj
 * @retval != slim_false 	ê¨å˜
 * @retval == slim_false 	é∏îs
*/
SLIM_API slim_bool 
TBrowserLib_WindowMoveFrame(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n)
{
	TFocusMoveInfo info;
	TBrowserPane *move_before = slim_nil;
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowser_FocusMoveInfo(browser, in_window, &info, 0, 0);
	move_before = info.fFocusedPane;
	if (in_n > 0) {
		TBrowser_WindowNextSplitFrame(browser, in_window);
	} else if (in_n < 0) {
		TBrowser_WindowPrevSplitFrame(browser, in_window);
	} else {
		return slim_false;
	}
	TBrowser_FocusMoveInfo(browser, in_window, &info, 0, 0);
	return (move_before != info.fFocusedPane);
}

/*-----âÊñ ÉÅÉÇãyÇ—âÊëúï€ë∂-----*/

/** ï\é¶íÜÇÃÉRÉìÉeÉìÉcÇâÊñ ÉÅÉÇÇ∆ÇµÇƒï€ë∂Ç∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param inout_len out_bufÇÃÉTÉCÉYéwíËÅAÇ®ÇÊÇ—ï‘ãpÉfÅ[É^ÉTÉCÉY
 * @param out_buf ÉfÅ[É^ÇéÛÇØéÊÇÈÉoÉbÉtÉ@
 * @param in_flag ÉyÅ[ÉWï€ë∂ÉtÉâÉO
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_WOULDBLOCK	ê¨å˜(ñ¢ï€ë∂ÉfÅ[É^óLÇË)
 * @retval è„ãLà»äO				ïsê¨å˜
 */
slim_int 
TBrowserLib_DefaultWindowPageSave(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int *inout_len, 
	slim_char *out_buf, 
	slim_int in_flag)
{
	slim_int ret;
	TBrowserPane *pane;
	TBrowserLibWindow* libWindow = TBrowserLib_FindLibWindow(self,in_window);

	if (libWindow == slim_nil){
		return SLIM_E_GENERIC;
	}
	pane = TBrowserWindow_RootPane(in_window);
	if (pane->fContent == slim_nil) {
		return SLIM_E_GENERIC;
	}

	if (*inout_len == 0) {
		if (libWindow->fPageSaveInfo == slim_nil)
			return SLIM_E_OK;
		TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		slim_memory_free(libWindow->fPageSaveInfo);
		libWindow->fPageSaveInfo = slim_nil;
		return SLIM_E_OK;
	}
	if (libWindow->fPageSaveInfo == slim_nil) {
		TBrowserLib_CallBackUserData user;
		libWindow->fPageSaveInfo = slim_memory_alloc(sizeof(TBrowserPageSaveInfo));
		if (libWindow->fPageSaveInfo == slim_nil)
			return SLIM_E_NOMEM;
		TBrowser_InitializePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		user.fLib = self;
		user.fWindow = in_window;
		libWindow->fPageSaveInfo->fUserData = (slim_opaque)&user;
		ret = TBrowser_WindowMakePageSaveInfo(TBrowserLib_Browser(self), in_window, libWindow->fPageSaveInfo, in_flag);
		if (ret != SLIM_E_OK) {
			slim_memory_free(libWindow->fPageSaveInfo);
			libWindow->fPageSaveInfo = slim_nil;
			return ret;
		}
	}
	ret = TBrowserPageSaveInfo_Serialize(libWindow->fPageSaveInfo, SLIM_PAGESAVE_FORMAT_SLIM, out_buf, *inout_len);
	if (ret == SLIM_E_OK) {
		*inout_len = 0;
		TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		slim_memory_free(libWindow->fPageSaveInfo);
		libWindow->fPageSaveInfo = slim_nil;
	} else {
		*inout_len = ret;
		ret = SLIM_E_WOULDBLOCK;
	}
	return ret;
}

SLIM_API slim_int 
TBrowserLib_WindowPageSave(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int *inout_len, 
	slim_char *out_buf, 
	slim_int in_flag)
{
	return TBrowserLib_Function_WindowPageSave(self,in_window,inout_len,out_buf,in_flag);
}

/** âÊñ ÉÅÉÇÇÉçÅ[ÉhÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_len ï€ë∂ÉfÅ[É^ÉoÉbÉtÉ@í∑
 * @param in_buf ï€ë∂ÉfÅ[É^ÉoÉbÉtÉ@
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_WOULDBLOCK	ê¨å˜(ñ¢ï€ë∂ÉfÅ[É^óLÇË)
 * @retval è„ãLà»äO				ïsê¨å˜
 */
static slim_int 
TBrowserLib_WindowPageLoadX(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int in_len, 
	slim_char *in_buf,
	slim_int in_type)
{
	slim_int ret = SLIM_E_GENERIC;
	TBrowserLibWindow* libWindow = TBrowserLib_FindLibWindow(self,in_window);
	if (libWindow == slim_nil){
		return SLIM_E_GENERIC;
	}

	if (libWindow->fPageLoadInfo == slim_nil) {
		libWindow->fPageLoadInfo = slim_memory_alloc(sizeof(TBrowserPageSaveInfo));
		if (libWindow->fPageLoadInfo == slim_nil)
			return SLIM_E_NOMEM;
		TBrowser_InitializePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageLoadInfo);
	}
	if (in_len >= 0) {
		ret = TBrowserPageSaveInfo_Deserialize(libWindow->fPageLoadInfo, in_type, in_buf, in_len);
		if (ret == SLIM_E_OK) {
			TBrowser *browser = TBrowserLib_Browser(self);
			if (TBrowser_WindowReadPageSaveInfo(browser, in_window, libWindow->fPageLoadInfo) == slim_false)
				ret = SLIM_E_GENERIC;
			TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageLoadInfo);
			slim_memory_free(libWindow->fPageLoadInfo);
			libWindow->fPageLoadInfo = slim_nil;
		} else {
			if (ret < 0 || ret == SLIM_E_WOULDBLOCK) {
				if(ret == SLIM_E_WOULDBLOCK){
					ret = SLIM_E_WOULDBLOCK;
				}
				else{
					ret = SLIM_E_GENERIC;
				}
				TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageLoadInfo);
				slim_memory_free(libWindow->fPageLoadInfo);
				libWindow->fPageLoadInfo = slim_nil;
			}
		}
	} else {
		/* cancel page load */
		if(libWindow->fPageLoadInfo){
			TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageLoadInfo);
			slim_memory_free(libWindow->fPageLoadInfo);
			libWindow->fPageLoadInfo = slim_nil;
			ret = SLIM_E_OK;
		}
	}

	return ret;
}

SLIM_API slim_int 
TBrowserLib_PanePageSave(
	TBrowserLib *self, 
	TBrowserPane *in_pane, 
	slim_int *inout_len, 
	slim_char *out_buf, 
	slim_int in_flag)
{
#if SLIM_CORE_CURRENT_VERSION >= SLIM_CORE_VERSION_3_3_SP011
	slim_int ret;
	TBrowserLibWindow* libWindow = TBrowserLib_FindLibWindow(self,in_pane->fBrowserWindow);
	if (libWindow == slim_nil){
		return SLIM_E_GENERIC;
	}

	if (*inout_len == 0) {
		if (libWindow->fPageSaveInfo == slim_nil)
			return SLIM_E_OK;
		TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		slim_memory_free(libWindow->fPageSaveInfo);
		libWindow->fPageSaveInfo = slim_nil;
		return SLIM_E_OK;
	}
	if (libWindow->fPageSaveInfo == slim_nil) {
		TBrowserLib_CallBackUserData user;
		libWindow->fPageSaveInfo = slim_memory_alloc(sizeof(TBrowserPageSaveInfo));
		if (libWindow->fPageSaveInfo == slim_nil)
			return SLIM_E_NOMEM;
		TBrowser_InitializePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		user.fLib = self;
		user.fWindow = in_pane->fBrowserWindow;
		user.fPane = in_pane;
		libWindow->fPageSaveInfo->fUserData = (slim_opaque)&user;
		ret = TBrowser_PaneMakePageSaveInfo(TBrowserLib_Browser(self), in_pane, libWindow->fPageSaveInfo, in_flag);
		if (ret != SLIM_E_OK) {
			slim_memory_free(libWindow->fPageSaveInfo);
			libWindow->fPageSaveInfo = slim_nil;
			return ret;
		}
	}
	ret = TBrowserPageSaveInfo_Serialize(libWindow->fPageSaveInfo, SLIM_PAGESAVE_FORMAT_SLIM, out_buf, *inout_len);
	if (ret == SLIM_E_OK) {
		*inout_len = 0;
		TBrowser_FinalizePageSaveInfo(TBrowserLib_Browser(self),libWindow->fPageSaveInfo);
		slim_memory_free(libWindow->fPageSaveInfo);
		libWindow->fPageSaveInfo = slim_nil;
	} else {
		*inout_len = ret;
		ret = SLIM_E_WOULDBLOCK;
	}
	return ret;
#else
	SLIM_ASSERT(slim_false);
	return SLIM_E_GENERIC;
#endif
}

static slim_int
TBrowserLib_CopyContent(TBrowserLib *self, TContent in_content, slim_int in_offset, slim_int *inout_len, slim_byte *out_buf)
{
	slim_int max, cur;
	slim_vhandle image;
	slim_byte *buf;
	if(TContent_IsDRM(in_content)){
		max = TContent_OriginalCurrentLength(in_content);
		image = TContent_OriginalContent(in_content);
	}
	else{
		max = TContent_CurrentLength(in_content);
		image = TContent_Content(in_content);
	}
	if (image) {
		buf = slim_vhandle_lock(image);
		cur = SLIM_MIN(*inout_len, max - in_offset);
		slim_memcpy(out_buf, buf + in_offset, cur);
		*inout_len = cur;
		slim_vhandle_unlock(image);
	} else
		cur = 0;

	if (max == in_offset + cur)
		return SLIM_E_OK;
	return SLIM_E_WOULDBLOCK;
}

/** åªç›ÉtÉHÅ[ÉJÉXíÜÇÃâÊëúÉfÅ[É^ÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param in_offset éÊìæÇ∑ÇÈÉfÅ[É^ÉIÉtÉZÉbÉg
 * @param inout_len out_bufÇÃÉTÉCÉYéwíËÅAÇ®ÇÊÇ—ï‘ãpÉfÅ[É^ÉTÉCÉY
 * @param out_buf ÉfÅ[É^ÇéÛÇØéÊÇÈÉoÉbÉtÉ@
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_OKà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowImageSave(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	slim_int in_offset, 
	slim_int *inout_len, 
	slim_byte *out_buf)
{
	TBrowser *browser;
	TContent content;

	browser = TBrowserLib_Browser(self);
	content = TBrowser_PaneSelectedImageData(browser, in_pane);
	if (content) {
		return TBrowserLib_CopyContent(self, content, in_offset, inout_len, out_buf);
	}
	return SLIM_E_GENERIC;
}

/** îwåiâÊëúÉfÅ[É^ÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param in_offset éÊìæÇ∑ÇÈÉfÅ[É^ÉIÉtÉZÉbÉg
 * @param inout_len out_bufÇÃÉTÉCÉYéwíËÅAÇ®ÇÊÇ—ï‘ãpÉfÅ[É^ÉTÉCÉY
 * @param out_buf ÉfÅ[É^ÇéÛÇØéÊÇÈÉoÉbÉtÉ@
 * @retval SLIM_E_OK			ê¨å˜
 * @retval SLIM_E_OKà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowBGImageSave(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	slim_int in_offset, 
	slim_int *inout_len, 
	slim_byte *out_buf)
{
	TBrowser *browser;
	TContent content;

	browser = TBrowserLib_Browser(self);
	content = TBrowser_PaneBackgroundImageContent(browser, in_pane);
	if (content) {
		slim_int max, cur;
		slim_vhandle image;
		slim_byte *buf;
		if(TContent_IsDRM(content)){
			max = TContent_OriginalCurrentLength(content);
			image = TContent_OriginalContent(content);
		}
		else{
			max = TContent_CurrentLength(content);
			image = TContent_Content(content);
		}
		if (image) {
			buf = slim_vhandle_lock(image);
			cur = SLIM_MIN(*inout_len, max - in_offset);
			slim_memcpy(out_buf, buf + in_offset, cur);
			*inout_len = cur;
			slim_vhandle_unlock(image);
		} else
			cur = 0;

		if (max == in_offset + cur)
			return SLIM_E_OK;
		return SLIM_E_WOULDBLOCK;
	}
	return SLIM_E_GENERIC;
}

slim_bool
TBrowserLib_PaneIsFrameSrcChanged(TBrowserLib *self, TBrowserPane *in_pane,slim_bool in_search_child_pane)
{
	TBrowserPaneTraverse trav;
	slim_int dir = SLIM_DOWN;
	TBrowserPane *pane;

	TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while(!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP)){
		if( (dir == SLIM_DOWN) && (pane->fContent)){
			if (pane->fContent && pane->fSourceURL) {
				if (!TURLString_CompareUS(TBrowserPane_URL(pane), pane->fSourceURL, SLIM_URLSS_CMP_ALL)) {
					return slim_true;		/* frame was moved. */
				}
			}
		}
		if(in_search_child_pane)
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		else
			break;
	}
	return slim_false;
}

slim_bool
TBrowserLib_WindowIsFrameSrcChanged(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserPane *root;

	root = TBrowserWindow_RootPane(in_window);

	if(!root){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	return TBrowserLib_PaneIsFrameSrcChanged(self,root,slim_true);
}

/* almost copy from slim_browser_app.c */
static slim_int
PageInclusionList_Foreach_CountValidImage(slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg)
{
	TBrowserLibCountImageArg *arg;
	TPageInclusion_Image *image_incl;

	arg = (TBrowserLibCountImageArg *)in_arg;
	image_incl = (TPageInclusion_Image *)in_inclusion;

	if(TPageDepot_IsValidImage(arg->fDepot, in_pix) &&
	   !(image_incl->fFlag & SLIM_IMAGEINC_HAS_BACKGROUND))
			arg->fCount++;
	return SLIM_FOREACH_E_CONTINUE;
}

slim_int
TBrowserLib_CountSelectableImages(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserLibCountImageArg arg;

	SLIM_ASSERT(self);
	SLIM_ASSERT(in_window);
	SLIM_ASSERT(in_pane);
	if (in_pane == slim_nil) {
		return 0;
	}
	arg.fDepot = &in_pane->fPageDepot;
	arg.fCount = 0;
	TPageDepot_InclusionList_Foreach(&in_pane->fPageDepot, slim_pix_nil, PageInclusionList_Foreach_CountValidImage, (slim_opaque)&arg);

	return arg.fCount;
}

slim_int 
TBrowserLib_DefaultWindowSetImageSaveMode(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	slim_int in_op)
{
	slim_int images;
	TBrowserLibWindow* libWindow = TBrowserLib_FindLibWindow(self,in_window);
	slim_int pointermode = 0;
	if (libWindow == slim_nil){
		return SLIM_E_GENERIC;
	}

	pointermode = libWindow->fPointerMode;

	switch (in_op) {
	case BROWSERLIB_IMAGESAVE_CMD_ENTER:
		SLIM_ASSERT(!TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_pane)));
		/* check selectable image counts */
		images = TBrowserLib_CountSelectableImages(self, in_window, in_pane);
		if (images == 0)
			return SLIM_E_INVAL;
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		switch (pointermode) {
		case BROWSERLIB_POINTERMODE_NORMAL:
		case BROWSERLIB_POINTERMODE_UNUSED:
			break;
		default:
			TBrowserLib_PlateVP_WindowEnableVP(self, in_window, slim_false);
			break;
		}
#endif
		TBrowser_PaneSetImageSelectMode(TBrowserLib_Browser(self), in_pane, slim_true);
		break;
	case BROWSERLIB_IMAGESAVE_CMD_EXIT:
		SLIM_ASSERT(TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_pane)));
		TBrowser_PaneSetImageSelectMode(TBrowserLib_Browser(self), in_pane, slim_false);
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		switch (pointermode) {
		case BROWSERLIB_POINTERMODE_NORMAL:
		case BROWSERLIB_POINTERMODE_UNUSED:
			break;
		default:
			TBrowserLib_PlateVP_WindowEnableVP(self, in_window, slim_true);
			break;
		}
#endif
		break;
	default:
		return SLIM_E_GENERIC;
	}
	return SLIM_E_OK;
}

/** âÊëúëIëÉÇÅ[ÉhÇÃê›íËÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param in_op âÊëúëIëÉÇÅ[Éh
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowSetImageSaveMode(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	slim_int in_op)
{
	return TBrowserLib_Function_WindowSetImageSaveMode(self,in_window,in_pane,in_op);
}

/** âÊëúëIëÉÇÅ[ÉhÇ©Ç«Ç§Ç©îªíËÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @retval slim_true âÊëúëIëÉÇÅ[Éh
 * @retval slim_false í èÌÉAÉìÉJÅ[ëIëÉÇÅ[Éh
 */
SLIM_API slim_bool 
TBrowserLib_WindowIsImageSaveMode(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane)
{
	TPageEditor *editor = TBrowserPane_PageEditor(in_pane);
	if (editor){
		return (TPageEditor_IsSelectImageMode(editor)? slim_true:slim_false);
	}
	return slim_false;
}

slim_int
BrowserLib_CountImagesProc(
	slim_pix in_pix, 
	TPageInclusion *in_inclusion, 
	slim_opaque in_arg)
{
	TBrowserLibCountImageArg *arg = (TBrowserLibCountImageArg *)in_arg;
	TPageInclusion_Image *inc_img = (TPageInclusion_Image *)in_inclusion;

	switch (inc_img->fBase.fInclusionType) {
	case SLIM_PAGEINCL_TYPE_IMAGE:
		if (inc_img->fBase.fContent
			&& TContent_CheckDone(inc_img->fBase.fContent)
			&& TContent_CurrentLength(inc_img->fBase.fContent) > 0) {

			if ((arg->fFlag & SLIM_PANEIMGS_FLAG_ANIM) == SLIM_PANEIMGS_FLAG_ANIM) {
				if (!(TWWWImage_Frames(inc_img->fImage) > 1))
					break;
			}
			if (arg->fFlag & SLIM_PANEIMGS_FLAG_DISPLAYED) {
				if (!TPageDepot_IsImgInclDisplayed(arg->fDepot, in_pix, inc_img, slim_nil))
					break;
			}
			/*éwíËÇ≥ÇÍÇΩÉRÉìÉeÉìÉgÉ^ÉCÉvÇÃÇ›*/
			if(TContent_ContentType(inc_img->fBase.fContent) == arg->fContentType){
				arg->fCount++;
			}
			/*ÉRÉìÉeÉìÉgÉ^ÉCÉvñ≥Çµ*/
			else if(arg->fContentType == -1){
				arg->fCount++;
			}
		}
		break;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

/*-----ÉRÉìÉeÉìÉcèÓïÒéÊìæ-----*/

/** ï\é¶íÜÉRÉìÉeÉìÉcÇ…ä‹Ç‹ÇÍÇÈâÊëúÇÃêîÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param in_content_type ÉJÉEÉìÉgëŒè€Ç∆Ç∑ÇÈâÊëúÇÃMIME Type
 * @param in_displayed_only ï\é¶íÜÇÃâÊëúÇÃÇ›ÇÉJÉEÉìÉgÇ∑ÇÈÇ©Ç«Ç§Ç©
 * @param in_animation_only Animation GIFâÊëúÇÉJÉEÉìÉgÇ∑ÇÈÇ©Ç«Ç§Ç©
 * @retval slim_true èåèÇ…çáívÇµÇΩâÊëúêî
 */
SLIM_API slim_int 
TBrowserLib_WindowCountImages(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	slim_int in_content_type, 
	slim_bool in_displayed_only, 
	slim_bool in_animation_only)
{
	TBrowserLibCountImageArg arg;

	arg.fDepot = &(in_pane->fPageDepot);
	arg.fCount = 0;
	arg.fContentType = in_content_type;
	arg.fFlag = 0;
	if (in_displayed_only)
		arg.fFlag |= SLIM_PANEIMGS_FLAG_DISPLAYED;
	if (in_animation_only)
		arg.fFlag |= SLIM_PANEIMGS_FLAG_ANIM;
	if(!in_pane->fPageDepot.fPageInclusionList)
		return 0;

	TPageDepot_InclusionList_Foreach(
		&(in_pane->fPageDepot), 
		slim_pix_nil, 
		BrowserLib_CountImagesProc, 
		(slim_opaque)&arg);

	return arg.fCount;
}

static TContent
TBrowserLib_PaneImageContentByXY(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y)
{
	TPageElementInfo info;
	TContent res;
	slim_int x, y;

#ifdef SLIM_CONFIG_USE_PLATE
	TPWSPane_GetContentPosition(in_pane->fAWSPane, &x, &y);
	x = in_x - x;
	y = in_y - y;
#else
	SLIM_ASSERT(0);
#endif
	if (!TBrowser_PanePageElementInfo(TBrowserLib_Browser(self), in_pane, x, y, &info))
		return slim_nil;

	res = slim_nil;
	if (TPageElementInfo_Type(&info) == SLIM_PAGEELEMINFO_TYPE_IMAGE) {
		res = TPageElementInfo_ImageContent(&info);
	}
	TPageElementInfo_Tidy(&info);
	return res;
}

static TContent
TBrowserLib_FindPaneImageContent(TBrowserLib *self, TBrowserPane *in_pane)
{
	TContent content;
	TBrowser *browser;
	TBrowserWindow *window;
	TBrowserLibMouseEvent *event;
	slim_int res, pointer_mode;

	window = TBrowserPane_BrowserWindow(in_pane);
	browser = TBrowserWindow_Browser(window);
	res = TBrowserLib_WindowPointerMode(self, window, &pointer_mode);
	if (res != SLIM_E_OK)
		return slim_nil;

	content = slim_nil;
	switch (pointer_mode) {
	case BROWSERLIB_POINTERMODE_DEVICE:
		event = TBrowserLib_WindowLastMouseEvent(self, window);
		content = TBrowserLib_PaneImageContentByXY(self, in_pane, event->fX, event->fY);
		break;
	case BROWSERLIB_POINTERMODE_UNUSED: /* ugh !; is it ok ? */
		/* fall through. assume normal pointer mode if VP is not enabled */
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	case BROWSERLIB_POINTERMODE_VP:
		{
			slim_int x, y;
			TPointerHandler *handler;
			if (!TBrowser_PlateVP_WindowIsEnable(browser, window))
				return slim_nil;
			handler = TBrowser_VirtualPointer_PointerHandler(browser);
			if (slim_nil == handler)
				return slim_nil;
			if (!TPointerHandler_GetPointerStates(handler, window, &x, &y, slim_nil, slim_nil))
				return slim_nil;
			content = TBrowserLib_PaneImageContentByXY(self, in_pane, x, y);
		}
		break;
#endif
	case BROWSERLIB_POINTERMODE_NORMAL:
		content = TBrowser_PaneSelectedImageData(browser, in_pane);
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
	return content;
}

/** åªç›ÉtÉHÅ[ÉJÉXíÜÇÃâÊëúÉfÅ[É^èÓïÒÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param out_info èÓïÒÇéÛÇØéÊÇÈTBrowserLibImageInfoÉIÉuÉWÉFÉNÉgÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_PaneImageInfo(
	TBrowserLib *self, 
	TBrowserPane *in_pane, 
	TBrowserLibImageInfo *out_info)
{
	TContent content;

	content = TBrowserLib_FindPaneImageContent(self, in_pane);
	if (content == slim_nil)
		return SLIM_E_NOTFOUND;

	if(TBrowserLib_PaneImageContentInfo(self,in_pane,content,out_info)){
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

/** åªç›ÉtÉHÅ[ÉJÉXíÜÇÃâÊëúÉfÅ[É^èÓïÒÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_info äJï˙Ç∑ÇÈTBrowserLibImageInfoÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_TidyImageInfo(
	TBrowserLib *self, 
	TBrowserLibImageInfo *in_info)
{
	if (in_info->fURL)
		TURLString_Delete(in_info->fURL);
}

slim_int 
TBrowserLib_DefaultWindowPageInfo(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	TBrowserLibPageInfo *out_info)
{
	TContent content;
	TBrowser *browser;
	slim_int charset, mode, err;
	TString str;
#ifdef BROWSERLIB_CONFIG_USE_DRM
	iTContent *iself;
	slim_int drm_type;
#endif/*BROWSERLIB_CONFIG_USE_DRM*/

	browser = TBrowserLib_Browser(self);
	content = TBrowser_PaneContent(browser, in_pane);
	if (content == slim_nil)
		return SLIM_E_GENERIC;

	if (out_info == slim_nil) 
		return SLIM_E_NOMEM;
	slim_memset(out_info,0,sizeof(TBrowserLibPageInfo));
	(out_info)->fContentType = TContent_ContentType(content);
	(out_info)->fCharset = TBrowserPane_CurrentCharSet(in_pane);
	(out_info)->fInternalCharset = TBrowser_PaneInternalCharset(browser, in_pane);
	(out_info)->fCurrentLength = TContent_CurrentLength(content);
	(out_info)->fContentLength = TContent_ContentLength(content);
	(out_info)->fOriginalLength = TContent_OriginalCurrentLength(content);
	(out_info)->fIsPageSave = 
		(TBrowserLib_PaneIsContentPageSave(self, in_pane) == slim_false) ? slim_false : slim_true;
	(out_info)->fTitle = TBrowserLib_PaneMakeTitle(self, in_pane);

	if (browser->fPref.fUseIDN) {
		mode = SLIM_URL_READABLE_DEFAULT_IDN;
	} else {
		mode = SLIM_URL_READABLE_DEFAULT_NOIDN;
	}
	charset = LangSetInfo_GetArchCharSet(browser->fI18NConverterClass.fArchLangSet);
	err = TBrowser_PaneMakeURLReadableString(browser, TBrowserWindow_RootPane(in_window), charset, mode, &str);
	if (err == SLIM_E_OK) {
		(out_info)->fURL = URLString_NewTS(str);
		TString_Delete(str);
	} else {
		(out_info)->fURL = slim_nil;
	}

	(out_info)->fHTTPStatusCode = TContent_StatusCode(content);
#ifdef BROWSERLIB_CONFIG_USE_DRM
	if(!TContent_HasDRMMediaContent(content)){
		drm_type = SLIM_DRM_TYPE_UNKNOWN;
	}else{
		iself = TContent_Locate(content);
		drm_type = (slim_int)TDRMMediaObject_UserData(iself->fMediaObject);
		TContent_Unlocate(content);
	}
	(out_info)->fDRMType = drm_type;
#endif /*BROWSERLIB_CONFIG_USE_DRM*/

	/* ì«Ç›çûÇ›íÜÇÕno-saveÉ`ÉFÉbÉNÇçsÇÌÇ»Ç¢ */
	if (TBrowserLib_WindowGetStateChangeInfo(self,in_window,BROWSERLIB_STATECHANGE_LOADING) ||
		TBrowserLib_WindowGetStateChangeInfo(self,in_window,BROWSERLIB_STATECHANGE_FORMATTING)){
		return SLIM_E_OK;
	}
	if(!TPageDepot_CheckFlag(&in_pane->fPageDepot, SLIM_DEPOT_STARTED))
		return SLIM_E_OK;
	(out_info)->fHTTPHeader = TContent_HTTPHeader(content);
	(out_info)->fNoSave = slim_false;
	if ((out_info)->fHTTPHeader) {
		TString value;
		(out_info)->fHTTPHeader = String_NewTS((out_info)->fHTTPHeader);
		if (TBrowserLib_HeaderValue(
				self,
				(out_info)->fHTTPHeader,
				SLIM_T(HTTP_HEADER_CACHE_CONTROL),
				BROWSERLIB_HEADER_FORMAT_STRING,
				slim_nil,
				&value) != slim_false) {
			(out_info)->fNoSave = TString_IsNoSave(value);
			TString_Delete(value);
		}
	}

	/* metaóvëfÇ≈Cache-ControlÇÃno-storeÇ™éwíËÇ≥ÇÍÇΩÉRÉìÉeÉìÉcÇ
	   ï€ë∂ïsâ¬Ç∆Ç∑ÇÈÇÊÇ§Ç…Ç∑ÇÈ   */
	if(!(out_info)->fNoSave){
		TOutlineNodeList* list;
		slim_int i;
		slim_pix pix = slim_nil;
		TString cache = slim_nil;
		TString nostor = slim_nil;
		slim_char* cache_s;
		slim_char* nostor_s;

		i = slim_strlen(BROWSERLIB_ELEMENT_META);
		list = TBrowser_PaneGetElementsByTagName(browser, in_pane, BROWSERLIB_ELEMENT_META, slim_strlen(BROWSERLIB_ELEMENT_META));
		if(list){
			for(i = 0; i < list->fLength; i++){
				pix = TOutlineNodeList_NthNode(list, i);
				if(pix){
					TBrowser_PaneElementAttrValToStringByOutline(browser, in_pane, pix, BROWSERLIB_META_ATTRIBUTE_HTTP_EQUIV, slim_strlen(BROWSERLIB_META_ATTRIBUTE_HTTP_EQUIV), &cache);
					TBrowser_PaneElementAttrValToStringByOutline(browser, in_pane, pix, BROWSERLIB_META_VALUE_CONTENT, slim_strlen(BROWSERLIB_META_VALUE_CONTENT), &nostor);
					if(cache && nostor){
						cache_s = TString_Lock(cache);
						nostor_s = TString_Lock(nostor);
						if (slim_ss_istreq_cs(cache_s, TString_Length(cache), BROWSERLIB_META_ATTRIBUTE_CACHE_CONTROL)) {
							if (slim_ss_istreq_cs(nostor_s, TString_Length(nostor), BROWSERLIB_META_VALUE_NO_STORE)) {
								/* ÉRÉìÉeÉìÉcï€ë∂ïsâ¬ */
								(out_info)->fNoSave = !slim_false;
								TString_Unlock(cache);
								TString_Delete(cache);
								TString_Unlock(nostor);
								TString_Delete(nostor);
								break;
							}
						}
						TString_Unlock(cache);
						TString_Unlock(nostor);
					}
					if(cache){
						TString_Delete(cache);
						cache = slim_nil;
					}
					if(nostor){
						TString_Delete(nostor);
						nostor = slim_nil;
					}
				}
			}
			TOutlineNodeList_Delete(list);		
		}
	}
	return SLIM_E_OK;
}

/** ï\é¶íÜÇÃÉyÅ[ÉWèÓïÒÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane ëŒè€ÇÃBrowserPane
 * @param out_info èÓïÒÇéÛÇØéÊÇÈTBrowserLibPageInfoÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowPageInfo(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	TBrowserPane *in_pane, 
	TBrowserLibPageInfo *out_info)
{
	return TBrowserLib_Function_WindowPageInfo(self, in_window, in_pane, out_info);
}

/** ÉyÅ[ÉWèÓïÒÇäJï˙Ç∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_info äJï˙Ç∑ÇÈÉyÅ[ÉWèÓïÒÇ÷ÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_TidyPageInfo(
	TBrowserLib *self, 
	TBrowserLibPageInfo *in_info)
{
	if (in_info->fTitle)
		TString_Delete(in_info->fTitle);
	if (in_info->fURL)
		TURLString_Delete(in_info->fURL);
	if (in_info->fHTTPHeader)
		TString_Delete(in_info->fHTTPHeader);
	return;
}

/** ï\é¶íÜÉRÉìÉeÉìÉcÇÃèÿñæèëÉäÉXÉgÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃBrowserWindow
 * @param in_pane éÊìæëŒè€ÇÃÉyÉCÉì
 * @retval éÊìæÇ…ê¨å˜ÇµÇΩèÍçáTCertListÉIÉuÉWÉFÉNÉgÇï‘Ç∑ÅB
 * @retval éÊìæÇ…é∏îsÇµÇΩèÍçáÇ…ÇÕslim_nilÇ™ï‘Ç≥ÇÍÇÈÅB
 */
SLIM_API TCertList 
TBrowserLib_PaneCertList(TBrowserLib *self, TBrowserPane *in_pane)
{
	return TBrowser_PaneCertList(TBrowserLib_Browser(self), in_pane);
}

/** HTTPîFèÿèÓïÒÇÃéÊìæÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_url îFèÿèÓïÒÇéÊìæÇ∑ÇÈURLï∂éöóÒ
 * @param in_realm realmï∂éöóÒ
 * @param out_user ÉÜÅ[ÉUñºï∂éöóÒÇéÛÇØéÊÇÈTStringÉ|ÉCÉìÉ^
 * @param out_passwd ÉpÉXÉèÅ[Éhï∂éöóÒÇéÛÇØéÊÇÈTStringÉ|ÉCÉìÉ^
 * @param out_realm realmï∂éöóÒÇéÛÇØéÊÇÈTStringÉ|ÉCÉìÉ^
 * @retval slim_true	ê¨å˜
 * @retval slim_false	ïsê¨å˜
 */
SLIM_API slim_bool 
TBrowserLib_MakeHTTPAuthInfo(
	TBrowserLib *self, 
	slim_char *in_url, 
	slim_char *in_realm, 
	TString *out_user, 
	TString *out_passwd, 
	TString *out_realm)
{
	return TBrowser_MakeHTTPAuthInfo(
		TBrowserLib_Browser(self), 
		in_url, 
		in_realm, 
		out_user, 
		out_passwd, 
		out_realm);
}

/** ï\é¶íÜÇÃçáåvÉRÉìÉeÉìÉcÉTÉCÉYÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ÉRÉìÉeÉìÉcÉTÉCÉYÇéÊìæÇ∑ÇÈÉEÉBÉìÉhÉE
 * @retval 0à»è„ÇÃíl	ê¨å˜ ÉRÉìÉeÉìÉcçáåvÉTÉCÉY
 * @retval ïâÇÃíl		ïsê¨å˜
 */
SLIM_API slim_int 
TBrowserLib_WindowTotalContentSize(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserProgressInfo info;
	TContent content;

	slim_memset(&info, 0, sizeof(info));
	info.fDoneFlag = ~SLIM_FLAG_NONE;
	info.fPercent = -1;
	TBrowserWindow_CalcProgressInfo(in_window, &info);

	content = TBrowser_PaneContent(
		TBrowserLib_Browser(self),
		TBrowserLib_WindowActiveBrowserPane(self,in_window));
	if (content == slim_nil)
		return SLIM_E_GENERIC;
	return info.fTotalCurrentLength + info.fUnknownCurrentLength;
}

/** HTTPÉwÉbÉ_ílÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_headers HTTPÉwÉbÉ_ï∂éöóÒ(TBrowserLib_DownloadParam()Ç≈éÊìæÇµÇΩï∂éöóÒ) 
 * @param in_name ílÇéÊìæÇ∑ÇÈÉwÉbÉ_ñº
 * @param in_format ílÉtÉHÅ[É}ÉbÉg
 * @param in_paramname ílÇéÊìæÇ∑ÇÈÉwÉbÉ_ÉpÉâÉÅÅ[É^ñº
 * @param out_value éÊìæÇµÇΩíl
 * @retval slim_true	ê¨å˜
 * @retval slim_false	ïsê¨å˜
 */
SLIM_API slim_bool 
TBrowserLib_HeaderValue(
	TBrowserLib *self, 
	TString in_headers, 
	slim_char *in_name, 
	slim_int in_format, 
	slim_char *in_paramname, 
	void *out_value)
{
	slim_split_ss ss[3];
	slim_int len;
	slim_char *val;
	slim_bool found = slim_false; 
	slim_bool ret = slim_false;

	if (in_headers == slim_nil)
		return slim_false;

	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(in_headers), TString_Length(in_headers));
	if (slim_inet_find_header(ss, in_name, slim_strlen(in_name))) {
		val = ss[1].s;
		len = ss[1].len;
		slim_ss_zapwhite(&val, &len);
		found = slim_true;
		if (in_paramname) {
			found = slim_false;
			SLIM_SPLIT_SS_SET(ss[0], val, len);
			while (slim_inet_split_header_params(ss)) {
				if (slim_ss_istreq_cs(ss[2].s, ss[2].len, in_paramname)) {
					val = ss[1].s;
					len = ss[1].len;
					slim_ss_zapwhite(&val, &len);
					found = slim_true;
				}
			}
		}
		if (found) {
			switch (in_format) {
			case BROWSERLIB_HEADER_FORMAT_INT:
				*(slim_int *)out_value = slim_ss_strtoi(val, len, &val, &len, 0);
				if (len == 0)
					ret = slim_true;
				break;
			case BROWSERLIB_HEADER_FORMAT_STRING:
				*(TString *)out_value = String_NewSS(val, len);
				ret = slim_true;
				break;
			default:
				break;
			}
		}
	}
	TString_Unlock(in_headers);
	return ret;
}

/** ÉuÉâÉEÉUèÛë‘ïœâªèÓïÒÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_type éÊìæÇ∑ÇÈèÛë‘ïœâªèÓïÒÉ^ÉCÉv
 * @retval in_type == BROWSERLIB_STATECHANGE_UIGUIDANCEÇÃèÍçá
 * @retval Å®åªç›ÇÃÉKÉCÉhèÓïÒÇÃORíl
 * @retval in_type != BROWSERLIB_STATECHANGE_UIGUIDANCEÇÃèÍçá
 * @retval Å®slim_trueÅièàóùíÜÅjÇ‹ÇΩÇÕslim_false
 */
SLIM_API slim_int 
TBrowserLib_WindowGetStateChangeInfo(TBrowserLib *self, TBrowserWindow* in_window, slim_int in_type)
{
	TBrowserLibWindow *libwin;
	libwin = TBrowserLib_FindLibWindow(self,in_window);
	if(!libwin){
		return slim_false;
	}
	if (libwin->fStateChange & (1 << in_type))
		return slim_true;
	return slim_false;
}

/** UIïœâªèÓïÒÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval åªç›ÇÃÉKÉCÉhèÓïÒÇÃORíl
 */
SLIM_API slim_int
TBrowserLib_WindowGetUIGuidanceInfo(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibWindow *blw;

	blw = TBrowserLib_FindLibWindow(self, in_window);
	if(blw != slim_nil){
		return blw->fUIGuidance;
	}
	else{
		return 0;
	}

}

/*-----É_ÉEÉìÉçÅ[Éhä÷êî-----*/
/** É_ÉEÉìÉçÅ[ÉhíÜÉRÉìÉeÉìÉcèÓïÒÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_id É_ÉEÉìÉçÅ[ÉhID
 * @param out_info É_ÉEÉìÉçÅ[ÉhèÓïÒ
 * @retval != slim_false	ê¨å˜
 * @retval == slim_false	ïsê¨å˜
 */
SLIM_API slim_bool
TBrowserLib_DownloadParamInfo(TBrowserLib *self, slim_int in_id ,TBrowserLibDownloadParamInfo *out_info)
{
	TBrowserLibDownloadInfo *downloadInfo;
	downloadInfo = TBrowserLib_FindDownloadInfo(self, in_id);
	if (downloadInfo == slim_nil || downloadInfo->fHelperPix == slim_pix_nil) {
		return slim_false;
	}
	return TBrowserLib_DownloadParam(self,downloadInfo,out_info);
}

slim_bool
TContentSpec_IsChunked(TContentSpec self)
{
	slim_split_ss ss;
	slim_offlen val;
	TString header;
	slim_bool res;

	header = TContentSpec_HTTPHeader(self);
	if (!header)
		return slim_false;
	if (!TContentSpec_FindHTTPHeaderByID(self, SLIM_TKID_HPHDR_Transfer_Encoding_, &val))
		return slim_false;
	SLIM_SPLIT_SS_SET(ss, TString_Lock(header) + val.off, val.len);
	slim_ss_zapwhite(&ss.s, &ss.len);
	res = (slim_ss_iprefix_cs(ss.s, ss.len, SLIM_T(BROWSERLIB_HTTP_HEADERVALUE_CHUNKED)));
	TString_Unlock(header);
	return res;
}

/** É_ÉEÉìÉçÅ[ÉhíÜÉRÉìÉeÉìÉcèÓïÒÇéÊìæÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_info ì‡ïîÉ_ÉEÉìÉçÅ[ÉhèÓïÒ
 * @param out_info É_ÉEÉìÉçÅ[ÉhèÓïÒ
 * @retval != slim_false	ê¨å˜
 * @retval == slim_false	ïsê¨å˜
 */
SLIM_API slim_bool
TBrowserLib_DownloadParam(TBrowserLib *self,TBrowserLibDownloadInfo *in_info,TBrowserLibDownloadParamInfo *out_info)
{
	TBrowser *browser;
	TStreamContent content = slim_nil;
	iTStreamContent *icontent = slim_nil;
	TString httphead = slim_nil;
	TURLString url = slim_nil;
	slim_memset(out_info,0,sizeof(TBrowserLibDownloadParamInfo));

	/* äYìñÇ∑ÇÈÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇéÊìæÇ∑ÇÈ */
	browser = TBrowserLib_Browser(self);
	content = THelperApp_StreamContent(&browser->fHelperApp, in_info->fHelperPix);
	
	url = TStreamContent_URL(content);
	if(url){
		out_info->fURL = slim_memory_zeroalloc(TURLString_Length(url)+1);
		if(out_info->fURL){
			slim_memcpy(out_info->fURL,TURLString_Lock(url),TURLString_Length(url));
			TURLString_Unlock(url);
		}
		else{
			return slim_false;
		}
	}

	out_info->fType = in_info->fType;
	out_info->fStatusCode = TStreamContent_StatusCode(content);
	out_info->fMethod = TStreamContent_Method(content);
	httphead = TStreamContent_HTTPHeader(content);
	icontent = TStreamContent_Lock(content);
	out_info->fIsChunk = TContentSpec_IsChunked(icontent->fContentSpec);
	if(httphead){
		out_info->fHTTPHeader = slim_memory_zeroalloc(TString_Length(httphead)+1);
		if(out_info->fHTTPHeader){
			slim_memcpy(out_info->fHTTPHeader,TString_Lock(httphead),TString_Length(httphead));
			TURLString_Unlock(httphead);
		}
		else{
			goto error;
		}
	}
	TStreamContent_Unlock(content);
	return slim_true;
error:
	TBrowserLib_TidyDownloadParamInfo(self,out_info);
	TStreamContent_Unlock(content);
	return slim_false;
}

SLIM_API void
TBrowserLib_TidyDownloadParamInfo(TBrowserLib *self, TBrowserLibDownloadParamInfo *out_info)
{
	if(out_info->fHTTPHeader){
		slim_memory_free(out_info->fHTTPHeader);
		out_info->fHTTPHeader = slim_nil;
	}
	if(out_info->fURL){
		slim_memory_free(out_info->fURL);
		out_info->fURL = slim_nil;
	}
}

/** É_ÉEÉìÉçÅ[ÉhèàóùÇàÍéûí‚é~ÅAçƒäJÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_suspend ÉTÉXÉyÉìÉhÅEÉåÉWÉÖÅ[ÉÄéwíË
 * @param in_id É_ÉEÉìÉçÅ[ÉhID
 * @retval != slim_false	ê¨å˜
 * @retval == slim_false	ïsê¨å˜
 */
SLIM_API slim_bool
TBrowserLib_SuspendHelper(TBrowserLib *self, slim_bool in_suspend, slim_int in_id)
{
	slim_bool old;
	TBrowser *browser;
	TStreamContent content;
	iTStreamContent *icontent;
	iTContentSpec *ispec;
	THTTPStream stream;
	TBrowserLibDownloadInfo *downloadInfo;

	/* äYìñÇ∑ÇÈÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇéÊìæÇ∑ÇÈ */
	downloadInfo = TBrowserLib_FindDownloadInfo(self, in_id);
	if (downloadInfo == slim_nil || downloadInfo->fHelperPix == slim_pix_nil) {
		return slim_false;
	}

	browser = TBrowserLib_Browser(self);
	content = THelperApp_StreamContent(&browser->fHelperApp, downloadInfo->fHelperPix);
	if (content == slim_nil)
		return slim_false;
	old = downloadInfo->fSuspending;
	downloadInfo->fSuspending = in_suspend;
	if (downloadInfo->fSuspending == old)
		return slim_true;

	if(downloadInfo->fSuspending != slim_false){
		if (downloadInfo->fHelperDownloadConsume) {
			TStreamContent_SetWindowSize(content, 0);
		}
		icontent = TStreamContent_Lock(content);
		if (icontent) {
			ispec = TContentSpec_Lock(icontent->fContentSpec);
			if (ispec && ispec->fContentChannel
				&& ispec->fContentChannelClass == (TContentChannelClass*)&browser->fHTTPChannelClass) {
				stream = THTTPChannel_Lock((THTTPChannel)ispec->fContentChannel)->fStream;
				if (stream) {
					iTHTTPStream *istream;
					slim_bool old;

					/* Set stream resumable temporariry. */
					istream = THTTPStream_Lock(stream);
					old = THTTPStreamPool_IsTimerResumable(&istream->fClass->fStreamPool);
					THTTPStreamPool_SetTimerResumable(&istream->fClass->fStreamPool, slim_true);
					THTTPStream_SuspendTimer(stream);
					THTTPStreamPool_SetTimerResumable(&istream->fClass->fStreamPool, old);
					THTTPStream_Unlock(stream);
				}
				THTTPChannel_Unlock((THTTPChannel)ispec->fContentChannel);
			}
			TContentSpec_Unlock(icontent->fContentSpec);
		}
		TStreamContent_Unlock(content);
	}
	else{
		if (downloadInfo->fHelperDownloadConsume) {
			TStreamContent_SetWindowSize(content, -1);
		}
		icontent = TStreamContent_Lock(content);
		if (icontent) {
			ispec = TContentSpec_Lock(icontent->fContentSpec);
			if (ispec && ispec->fContentChannel
				&& ispec->fContentChannelClass == (TContentChannelClass*)&browser->fHTTPChannelClass) {
				stream = THTTPChannel_Lock((THTTPChannel)ispec->fContentChannel)->fStream;
				if (stream) {
					iTHTTPStream *istream;
					slim_bool old;

					/* Set stream resumable temporariry. */
					istream = THTTPStream_Lock(stream);
					old = THTTPStreamPool_IsTimerResumable(&istream->fClass->fStreamPool);
					THTTPStreamPool_SetTimerResumable(&istream->fClass->fStreamPool, slim_true);
					THTTPStream_ResumeTimer(stream);
					THTTPStreamPool_SetTimerResumable(&istream->fClass->fStreamPool, old);
					THTTPStream_Unlock(stream);
				}

				THTTPChannel_Unlock((THTTPChannel)ispec->fContentChannel);
			}
			TContentSpec_Unlock(icontent->fContentSpec);
		}
		TStreamContent_Unlock(content);
	}
	return slim_true;
}

static slim_bool
TBrowserCommand_IsMatchedWithHelperCommands(TBrowserCommand *self, slim_opaque in_arg)
{
	if ((self->fCommandID != SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL)
		&& (self->fCommandID != SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO)) {
		return slim_false;
	}
	if (self->u.HelperProgressInfo.fStreamPix != (slim_pix)in_arg) {
		return slim_false;
	}
	return slim_true;
}

/** É_ÉEÉìÉçÅ[ÉhÇÃÉAÉ{Å[ÉgèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_id É_ÉEÉìÉçÅ[ÉhID
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int
TBrowserLib_AbortHelper(TBrowserLib *self, slim_int in_id)
{
	TStreamContent content;
	TBrowser *browser;
	TBrowserLibDownloadInfo *downloadInfo;
	TBRCmdMatchParam param;

	/* äYìñÇ∑ÇÈÉ_ÉEÉìÉçÅ[ÉhèÓïÒÇéÊìæÇ∑ÇÈ */
	downloadInfo = TBrowserLib_FindDownloadInfo(self, in_id);
	if (downloadInfo == slim_nil) {
		return SLIM_E_GENERIC;
	}

	browser = TBrowserLib_Browser(self);

	/* ÉRÉìÉeÉìÉcèÓïÒÇéÊìæÇ∑ÇÈ */
	content = THelperApp_StreamContent(&browser->fHelperApp, downloadInfo->fHelperPix);
		
	if(downloadInfo->fIsLockd){
		TStreamContent_UnlockData(content);
		downloadInfo->fIsLockd = slim_false;
	}

	/* É_ÉEÉìÉçÅ[ÉhÇíÜé~Ç∑ÇÈ */
	TStreamContent_Abort(content);
	downloadInfo->fAborted = slim_true;

	param.fType = SLIM_BRCMD_MATCH_CALLBACK;
	param.u.Callback.fProc = TBrowserCommand_IsMatchedWithHelperCommands;
	param.u.Callback.fArg = (slim_opaque)downloadInfo->fHelperPix;
	TBrowser_ZapCommandsByParam(TBrowserLib_Browser(self), &param);
	return SLIM_E_OK;
}

/*-----è„ãLà»äOÇÃä÷êî-----*/

/** BrowserLibÇ…êVÇµÇ¢BrowserWindowÇí«â¡Ç∑ÇÈÅB
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_bw í«â¡Ç∑ÇÈÉuÉâÉEÉUÉEÉBÉìÉhÉEÅBÇ∑Ç≈Ç…BrowserÇ…ÉZÉbÉgÇ≥ÇÍÇƒÇ¢ÇÈÇ±Ç∆ÇëOíÒÇ∆Ç∑ÇÈÅB
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO		ïsê¨å˜
 */
SLIM_API slim_int
TBrowserLib_SetBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw)
{
	/* å›ä∑ê´ÇÃà◊Ç…écÇµÇƒÇ®Ç≠ 
	   é¿ç€ÇÃèàóùÇÕWindowClassÇÃinitialprocÇ…ê›íËÇ≥ÇÍÇΩTBrowserLib_BrowserWindow_InitÇ≈çsÇ¡ÇƒÇ¢ÇÈ*/
	return SLIM_E_OK;
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÉuÉâÉEÉUÉEÉBÉìÉhÉEä«óùÇ©ÇÁçÌèúÇ∑ÇÈ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_bw ÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval SLIM_E_OK (ê¨å˜)
 * @retval SLIM_E_NOTFOUND (ïsê¨å˜) çÌèúëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉEÇ™å©Ç¬Ç©ÇÁÇ»Ç©Ç¡ÇΩ
 * @retval SLIM_E_GENERIC (ïsê¨å˜) ó\ä˙ÇπÇ ÉGÉâÅ[
 */
SLIM_API slim_int
TBrowserLib_RemoveBrowserWindow(TBrowserLib *self, TBrowserWindow *in_bw)
{
	/* å›ä∑ê´ÇÃà◊Ç…écÇµÇƒÇ®Ç≠ 
	   é¿ç€ÇÃèàóùÇÕWindowClassÇÃtidyprocÇ…ê›íËÇ≥ÇÍÇΩTBrowserLib_BrowserWindow_TidyÇ≈çsÇ¡ÇƒÇ¢ÇÈ*/
	return SLIM_E_OK;
}

/** GetPaneProcÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param ê›íËÇ∑ÇÈGetPaneProcÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_SetGetPaneRectProc(TBrowserLib* self,TBrowserLib_GetPaneRectProc in_proc)
{
	/* å›ä∑ê´ÇÃà◊Ç…écÇµÇƒÇ®Ç≠ */
	SLIM_ASSERT(slim_false);
}

/** TBrowserLib_NotifyUiGuidanceProcÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param ê›íËÇ∑ÇÈTBrowserLib_NotifyUiGuidanceProcÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_SetUIGuidanceProc(TBrowserLib* self, TBrowserLib_NotifyUIGuidanceProc in_proc)
{
	self->fNotifyUIGuidanceProc = in_proc;
}

/** ÉoÉbÉNÉOÉâÉEÉìÉhéûÇÃÉvÉçÉOÉåÉXèàóùÇçsÇ§
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval sleepâ¬î\éûä‘(íPà msec)
 */
SLIM_API slim_int
TBrowserLib_BackGroundProgress(TBrowserLib *self)
{
	slim_int timeout, id, cur;
	slim_bool called;

	if(self->fSuspend)
		return SLIM_INT_MAX;
	switch (self->fState) {
	case BROWSERLIB_STATE_NORMAL:
		TBrowserMain_SwitchToNormalProcess(&self->fBrowserMain);
		break;

	case BROWSERLIB_STATE_WAIT_REPLY:
		TBrowserMain_SwitchToLimitedProcess(&self->fBrowserMain);
		break;
	}
	called = slim_false;

	TBrowserMain_BackGroundSetTimer(&self->fBrowserMain, 0);
check_timer:
	for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
		if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0) {
			cur = slimGetTickCount();
			if (self->fTimers[id].fTimeout == 0)
				self->fTimers[id].fTimeout = -1; /* don't call next time */
			self->fTimers[id].fTimeout -= cur - self->fTimers[id].fLast;
			self->fTimers[id].fLast = cur;
			if (self->fTimers[id].fTimeout <= 0) {
				called = slim_true;
				(*self->fTimers[id].fProc)(self->fTimers[id].fArg);
			}
		}
	}
	if (!called) {
		/* If no back-ground process, call fore-ground process */
		TBrowserMain_WakeUp(&self->fBrowserMain);
		called = slim_true; /* Don't goto twice. */
		goto check_timer;
	}
	/* re-check timeout */
	timeout = SLIM_INT_MAX;
	for (id = 0; id < SLIM_ARRAYSIZE(self->fTimers); id++) {
		if (self->fTimers[id].fProc != slim_nil && self->fTimers[id].fTimeout >= 0)
			timeout = SLIM_MIN(timeout, self->fTimers[id].fTimeout);
	}
	return timeout;
}

/** ÉRÉìÉeÉìÉcÇÃÉeÉLÉXÉgéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ÉeÉLÉXÉgÇéÊìæÇ∑ÇÈÉuÉâÉEÉUÉyÉCÉì
 * @param in_ln â¸çsÇï\Ç∑ï∂éöóÒÅiCï∂éöóÒÅjó·: SLIM_T("\r\n")
 * @param in_flg ÉeÉLÉXÉgî≤Ç´èoÇµÇÃîÕàÕ
 * @retval != slim_nil	ê¨å˜
 * @retval == slim_nil	é∏îs
 */
SLIM_API TString
TBrowserLib_PaneContentText(TBrowserLib *self, TBrowserPane *in_pane, slim_char *in_ln,slim_int in_flg)
{
	TString str;
	TRect r;
	TBrowser* browser = TBrowserLib_Browser(self);
	TBrowserWindow* window = TBrowserPane_BrowserWindow(in_pane);
	slim_int flg;
	switch(in_flg){
		case BROWSERLIB_CONTENTTEXT_VIEWABLE_PANE:
			/* ílÇéÊìæÇ∑ÇÈÇΩÇﬂàÍéûìIÇ…ÉtÉâÉOÇïœçX */
			flg = in_pane->fPageLayout.fFlag;
			in_pane->fPageLayout.fFlag = SLIM_LAYOUT_SCROLLING_YES;
			TPageLayout_ContentRect(&in_pane->fPageLayout, &r);
			in_pane->fPageLayout.fFlag = flg;
			break;
		case BROWSERLIB_CONTENTTEXT_PANE_ALL:
			TRect_SetXYXY(&r, 0, 0, SLIM_INT_MAX, SLIM_INT_MAX);
			break;
		default:
			return slim_false;
	}
	TBrowser_PaneSelectTextByRect(browser,in_pane,&r,slim_true);
	str = TBrowser_WindowMakeSelectedTextString(browser,window,in_ln);
	TBrowser_WindowClearTextSelection(browser,window);
	return str;
}

/** TBrowserLib_WakeUpCallBackProcÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_proc ê›íËÇ∑ÇÈTBrowserLib_WakeUpCallBackProcÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_SetWakeUpCallBackProc(TBrowserLib* self, TBrowserLib_WakeUpCallBackProc in_proc)
{
	self->fWakeUpCallBackProc = in_proc;
}

/** ÉqÉXÉgÉäÇÃëOå„à⁄ìÆÇÃâ¬î€ñ‚Ç¢çáÇÌÇπ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_n êiÇﬁÉyÅ[ÉWêîÅiê≥ÇÃílÅjÅAñﬂÇÈÉyÅ[ÉWêîÅiïâÇÃílÅjéwíËÇ≥ÇÍÇΩÉyÅ[ÉWêîÇæÇØ
               ÉqÉXÉgÉäÇÃëOå„Ç…à⁄ìÆÇ≈Ç´ÇÈÇ©Ç«Ç§Ç©Çí≤Ç◊ÇÈÅB
 * @param out_url à⁄ìÆå„ÇÃÉyÅ[ÉWÇÃURL ï∂éöóÒslim_nil ÇéwíËÇ∑ÇÈÇ∆ÅAURL ï∂éöóÒÇï‘Ç≥Ç»Ç¢ÅB
 * @param out_title à⁄ìÆå„ÇÃÉyÅ[ÉWÇÃÉ^ÉCÉgÉãï∂éöóÒ slim_nil ÇéwíËÇ∑ÇÈÇ∆ÅAÉ^ÉCÉgÉãï∂éöóÒÇï‘Ç≥Ç»Ç¢ÅB
 * @param out_title	óvëfÇ™éwíËÇ≥ÇÍÇƒÇ¢Ç»Ç¢èÍçáÇÕslim_nil Çï‘Ç∑ÅB
 * @param out_charset É^ÉCÉgÉãï∂éöóÒÇÃCharsetÅiÅwNF3 SLIM API édólèëÅxëÊ3 èÕÇéQè∆Åj
 * @retval != slim_false à⁄ìÆâ¬î\
 * @retval == slim_false à⁄ìÆïsâ¬î\
 */
SLIM_API slim_bool
TBrowserLib_WindowHistoryCanBackForw(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_n, TURLString *out_url, TString *out_title, slim_int *out_charset)
{
	TString str;
	TStringFormatCookie cookie;
	TURLString url;
	TFixedString fragment;
	slim_bool ok;

	if (out_url)
		*out_url = slim_nil;
	if (out_title)
		*out_title = slim_nil;
	if (out_charset)
		*out_charset = SLIM_CHARSET_UNKNOWN;
	if (!in_window)
		return slim_false;
	if (!out_url && !out_title)
		return TBrowserHistory_CanBackForw(&in_window->fHistory, in_n);
	if (!out_url) {
		return TBrowserHistory_MakeURLTitle(&in_window->fHistory, in_n,
			slim_nil, slim_nil, slim_nil, slim_nil, out_title, out_charset);
	}

	ok = TBrowserHistory_MakeURLTitle(&in_window->fHistory, in_n,
		&url, slim_nil, &fragment, slim_nil, out_title, out_charset);
	if (!ok)
		return slim_false;
	str = String_NewSS(slim_nil, 0);
	if (str) {
		TString_ContinueFormat(str, &cookie, 0);
		ok = TString_FormatSS(str, &cookie, TURLString_Lock(url), TURLString_Length(url));
		TURLString_Unlock(url);
		if (ok && fragment) {
			ok = TString_FormatUnescapeSS(str, &cookie, TFixedString_Lock(fragment), TFixedString_Length(fragment));
			TFixedString_Unlock(fragment);
		}
		TString_EndFormat(str, &cookie);
		if (!ok) {
			TString_Delete(str);
			str = slim_nil;
		}
	}
	if (str) {
		*out_url = URLString_NewTS(str);
		TString_Delete(str);
	}
	TURLString_Delete(url);
	if (fragment)
		TFixedString_Delete(fragment);
	if (*out_url == slim_nil) {
		if (out_title && *out_title) {
			TString_Delete(*out_title);
			*out_title = slim_nil;
		}
		return slim_false;
	}
	return slim_true;
}

/** ÉuÉâÉEÉUÉEÉBÉìÉhÉEÇÃç¸êV
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_reason	ç¸êVÇÃå¥àˆ
          SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED
          AWS ÇÃFont Ç…ÇÊÇËï`âÊÇ≥ÇÍÇÈï∂éöÇÃëÂÇ´Ç≥Ç™ïœâªÇµÇΩ
          SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE
          ÉuÉâÉEÉYÉÇÅ[ÉhÇ™êÿÇËë÷ÇÌÇ¡ÇΩ
 */
SLIM_API void 
TBrowserLib_WindowRenovate(TBrowserLib *self,TBrowserWindow *in_window,slim_int in_reason)
{
	TBrowserLib_ApplyColumnRendering(self, in_window, self->fColumnRendering);
	TBrowser_WindowRenovate(TBrowserLib_Browser(self), in_window, in_reason, SLIM_FLAG_NONE);
}

/** ÉãÅ[ÉgÉhÉLÉÖÉÅÉìÉgÇÃSSL ï€åÏÇÃóLñ≥
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false ï€åÏÇ†ÇË
 * @retval == slim_false ï€åÏÇ»Çµ
 */
SLIM_API slim_bool
TBrowserLib_WindowIsRootDocSecure(TBrowserLib *self,TBrowserWindow *in_window)
{
	return TBrowser_IsRootDocSecure(TBrowserLib_Browser(self),in_window);
}

/** ÉyÉCÉìì‡ÇÃÉhÉLÉÖÉÅÉìÉgÇÃSSL ï€åÏÇÃóLñ≥
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃÉuÉâÉEÉUÉyÉCÉì
 * @retval != slim_false ï€åÏÇ†ÇË
 * @retval == slim_false ï€åÏÇ»Çµ
 */
SLIM_API slim_bool
TBrowserLib_PaneIsDocSecure(TBrowserLib *self,TBrowserPane *in_pane)
{
	return TBrowser_IsPaneDocSecure(TBrowserLib_Browser(self),in_pane);
}

/** ÉtÉHÅ[ÉJÉXÇµÇƒÇ¢ÇÈÉAÉìÉJÅ[ÇÃÉIÉuÉWÉFÉNÉgóvëfÇÃëÆê´ílÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_attname éÊìæÇ∑ÇÈëÆê´ñº
 * @param in_attlen in_attnameÇÃí∑Ç≥
 * @param out_value ëÆê´íl
 * @retval != slim_false ëÆê´ílÇ™éÊìæÇ≈Ç´ÇΩ
 * @retval == slim_false ëÆê´ílÇ™éÊìæÇ≈Ç´Ç»Ç©Ç¡ÇΩ
 */
SLIM_API slim_bool
TBrowserLib_WindowFocusedAnchorObjectElementInfo(TBrowserLib *self, TBrowserWindow *in_window,slim_char* in_attname,slim_int in_attlen,TString* out_value)
{
	TFocusMoveInfo info;
	slim_pix pix = slim_nil;
	TString attrval;
	TBrowser *browser = TBrowserLib_Browser(self);
	TBrowserPane *pane = TBrowserWindow_FocusedPane(in_window);

	TBrowser_FocusMoveInfo(browser, in_window, &info, 0, 0);
	if(TBrowser_PaneElementAttrValToStringByFocusTarget(
		browser, 
		pane, 
		TFocusMoveInfo_FocusedTarget(&info), 
		SLIM_T(BROWSERLIB_ATTRIBUTE_HREF), 
		slim_strlen(SLIM_T(BROWSERLIB_ATTRIBUTE_HREF)), 
		&attrval)) {
		if (attrval) {
			slim_char *idref = TString_Lock(attrval);
			slim_int len = TString_Length(attrval);
			slim_ss_zapwhite(&idref, &len);
			if (TString_Length(attrval) > 0 && idref[0] == SLIM_C(BROWSERLIB_OBJECT_MARK)) {
				TString name;
				idref++; /* skip # */
				len--;
				pix = TBrowser_PaneGetElementByID(browser, pane, idref, len, &name);
				if (pix) {
					if (!name || !slim_ss_istreq_ss(TString_Lock(name), TString_Length(name), SLIM_T(BROWSERLIB_ATTRIBUTE_OBJECT),slim_strlen(SLIM_T(BROWSERLIB_ATTRIBUTE_OBJECT))))
						pix = slim_pix_nil;
					if (name) {
						TString_Unlock(name);
						TString_Delete(name);
					}
				}
			}
			TString_Unlock(attrval);
			TString_Delete(attrval);
		}
	}
	if (pix == slim_pix_nil) {
		return slim_false;
	} else {
		slim_bool ok = TBrowser_PaneElementAttrValToStringByOutline(browser, pane, pix, in_attname, in_attlen, out_value);
		return ok;
	}
}

TBrowserPane *
TBrowserLib_WindowSearchNextFrameWithinSelectedFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserPane *root_pane, *start_pane, *pane, *selected_pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool found;
	selected_pane = TBrowserWindow_SelectedPane(in_window);
	if (selected_pane == slim_nil) {
		selected_pane = TBrowserWindow_RootPane(in_window);
	}

	start_pane = in_pane;
	root_pane = selected_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	found = slim_false;

	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			found = slim_true;
			break;
		}
	}

	if (!found && start_pane != root_pane) {
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			if (dir == SLIM_DOWN) {
				found = slim_true;
				break;
			}
		}
	}

	if (found != slim_false) {
		return pane;
	} else if (selected_pane != slim_nil) {
		return root_pane;
	}

	return slim_nil;
}

TBrowserPane *
TBrowserLib_WindowSearchPrevFrameWithinSelectedFrame(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserPane *root_pane, *start_pane, *prev_pane, *pane, *selected_pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	selected_pane = TBrowserWindow_SelectedPane(in_window);
	if (selected_pane == slim_nil) {
		selected_pane = TBrowserWindow_RootPane(in_window);
	}

	start_pane = in_pane;
	root_pane = selected_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	prev_pane = start_pane;
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);

	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		if (dir == SLIM_DOWN) {
			prev_pane = pane;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}

	if (start_pane != root_pane) {
		pane = root_pane;
		dir = SLIM_DOWN;
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			if (dir == SLIM_DOWN) {
				prev_pane = pane;
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	}

	if (prev_pane != start_pane) {
		return prev_pane;
	} else if (selected_pane != slim_nil) {
		return root_pane;
	}

	return slim_nil;
}

/** ï∂éöóÒÇÃåüçı
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_s åüçıÇ∑ÇÈï∂éöóÒÅiïîï™ï∂éöóÒÅj
 * @param in_len in_s ÇÃí∑Ç≥ÅiÉoÉCÉgÅj
 * @param in_charset CharsetÅiÅwNF3 SLIM API édólèëÅxëÊ3 èÕÇéQè∆Åj
 * @param in_flag 	åüçıÉtÉâÉO(ORíl)
 * @retval != slim_false åüçıåãâ Ç†ÇË
 * @retval == slim_false åüçıåãâ Ç»Çµ
 */
SLIM_API slim_bool
TBrowserLib_WindowSearchText(TBrowserLib *self, TBrowserWindow *in_window, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag)
{
	slim_int ret, flag;
	slim_bool vp_enable;
	TBrowser *browser;
	TBrowserPane *pane, *current_pane, *next_pane, *root_pane, *last_pane, *selected_pane, *stop_pane, *focused_pane;

	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(in_s != slim_nil);
	SLIM_ASSERT(0 <= in_len);

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	vp_enable = TBrowserLib_PlateVP_WindowIsEnableVP(self, in_window);
#else
	vp_enable = slim_false;
#endif

	browser = TBrowserLib_Browser(self);
	root_pane = TBrowserWindow_RootPane(in_window);
	focused_pane = TBrowserWindow_FocusedPane(in_window);
	selected_pane = TBrowserWindow_SelectedPane(in_window);
	if (selected_pane != slim_nil) {
		root_pane = selected_pane; /* if it did Focus-in, it changes rootpane's value into selected_pane. */
	}
	last_pane = TBrowserLib_WindowSearchPrevFrameWithinSelectedFrame(self, in_window, root_pane);

	/* search only Current frame */
	if (!(in_flag & SLIM_BROWSER_TEXTSEARCH_RECURSIVE)) {
		in_window->fTextSelectionPane = focused_pane;
		ret = TBrowser_WindowSearchText(browser, in_window, in_s, in_len, in_charset, in_flag);
		return ret;
	}

	/* search from Current frame to Iframes */
	flag = in_flag;
	if (in_flag & SLIM_BROWSER_TEXTSEARCH_ROUND) {
		flag = in_flag ^ SLIM_BROWSER_TEXTSEARCH_ROUND; /* no need PaneSearchText()'s round function */
	}

	if (!vp_enable) { /* VP Disable : When using no VP, have to use Focus's movements for search text */
		if (in_window->fTextSelectionPane != focused_pane) {
			TBrowserWindow_StartTextSelection(in_window, focused_pane);
			in_window->fTextSelectionPane = focused_pane;
		}
	}

	pane = in_window->fTextSelectionPane;
	if (in_flag & SLIM_BROWSER_TEXTSEARCH_UPWARD) {
		stop_pane = last_pane;
		if (in_flag & SLIM_BROWSER_TEXTSEARCH_TAIL) {
			TBrowserWindow_StartTextSelection(in_window, pane);
			pane = last_pane; /* search start pane is tail */
		}
	} else {
		stop_pane = root_pane;
		if (in_flag & SLIM_BROWSER_TEXTSEARCH_HEAD) {
			TBrowserWindow_StartTextSelection(in_window, pane);
			pane = root_pane; /* search start pane is head */
		}
	}

	ret = TBrowser_PaneSearchText(browser, pane, in_s, in_len, in_charset, flag);
	current_pane = pane;
	while (!ret) {
		if (in_flag & SLIM_BROWSER_TEXTSEARCH_UPWARD) {
			next_pane = TBrowserLib_WindowSearchPrevFrameWithinSelectedFrame(self, in_window, pane);
		} else {
			next_pane = TBrowserLib_WindowSearchNextFrameWithinSelectedFrame(self, in_window, pane);
		}

		if ((next_pane == stop_pane) && !(in_flag & SLIM_BROWSER_TEXTSEARCH_ROUND)) {
			goto no_text_end; /* if using StartTextSelection(), it will search in the last pane continually */
		}
		if ((next_pane == current_pane) && (root_pane != last_pane)) { /* the condition of finishing searching text when round search */
			goto no_text_end;
		}

		in_window->fTextSelectionPane = next_pane;
		TBrowserWindow_StartTextSelection(in_window, next_pane); /* initialize only next_pane */

		ret = TBrowser_PaneSearchText(browser, next_pane, in_s, in_len, in_charset, flag);
		if (root_pane == last_pane) {
			return ret; /* only rootpane, round search - finish searching text after searching once more from rootpane's head */
		}
		if (ret) {
			in_window->fTextSelectionPane = current_pane; /* delete only a display before when finding next text */
			TBrowser_WindowClearTextSelection(browser, in_window);
			in_window->fTextSelectionPane = next_pane;
		}

		pane = next_pane;
	}

	if (!vp_enable) { /* VP Disable */
		TBrowser_SetFocus(browser, in_window, pane, slim_pix_nil, 0, 0);
	}
	TBrowser_ScrollFrameIntoView(browser, in_window, pane, slim_pix_nil, slim_true); /* Frame scroll */
	return ret;

no_text_end :
	in_window->fTextSelectionPane = current_pane;
	return ret;
}

/** ÉCÉìÉâÉCÉìÉtÉåÅ[ÉÄämîF
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false ÉCÉìÉTÉCÉhÉtÉåÅ[ÉÄì‡
 * @retval == slim_false ÉCÉìÉTÉCÉhÉtÉåÅ[ÉÄÇ…ãèÇ»Ç¢
 */
SLIM_API slim_bool
TBrowserLib_WindowIsInlineFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	if(TBrowser_WindowSearchParentFrame(TBrowserLib_Browser(self),
		in_window,
		TBrowserWindow_FocusedPane(in_window))){
		return slim_true;
	}
	return slim_false;
}

/** ÉCÉìÉâÉCÉìÉtÉåÅ[ÉÄÇ©ÇÁÉãÅ[ÉgÉyÉCÉìÇ÷ÇÃà⁄ìÆ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false à⁄ìÆÇ≈Ç´ÇΩ
 * @retval == slim_false à⁄ìÆÇ≈Ç´Ç»Ç©Ç¡ÇΩ
 */
SLIM_API slim_bool
TBrowserLib_WindowExitInlineFrame(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowParentFrame(TBrowserLib_Browser(self),in_window);
}

/** MIMEInfoÉNÉâÉXÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @retval != slim_false éÊìæèoóàÇΩ
 * @retval == slim_false éÊìæèoóàÇ»Ç©Ç¡ÇΩ
 */
SLIM_API TMIMEInfoClass*
TBrowserLib_MIMEInfoClass(TBrowserLib *self)
{
	return TBrowser_MIMEInfoClass(TBrowserLib_Browser(self));
}

/** Cookie ÉGÉìÉgÉäÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param out_len CookieÉGÉìÉgÉäÇÃCSV ï∂éöóÒÇÃí∑Ç≥
 */
SLIM_API slim_bool
TBrowserLib_SaveCookieEntries(TBrowserLib *self)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	slim_int outlen = 0;
	slim_int desc,write,ret;
	slim_byte* data;
	TString str;
	slim_int res = slim_false;
	if(!TBrowserLib_PropertyCookieFileName(self))
		return slim_false;

	str = TBrowser_SaveCookieEntries(browser, &outlen);
	if(!str)
		return slim_false;
	desc = slimFileOpenPeer(
		TString_Lock(TBrowserLib_PropertyCookieFileName(self)),
		SLIM_STREAM_WRITE|SLIM_STREAM_CREATE|SLIM_STREAM_TRUNCATE);	
	if (desc == -1) {
		goto exit;
	}
	data = TString_Lock(str);
	write = TString_Length(str);
	res = slim_true;
	while(write > 0){
		ret = slimFileWritePeer(desc , data, write);
		if(ret == -1){
			res = slim_false;
			break;
		}
		write -= ret;
		data += ret;
	}
	TString_Unlock(str);
	slimFileClosePeer(desc);
exit:
	TString_Unlock(TBrowserLib_PropertyCookieFileName(self));
	TString_Delete(str);
	return res;
}

/** Cookie ÉGÉìÉgÉäÇÃïúãA
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_s Cookie ÉGÉìÉgÉäÇÃCSV ï∂éöóÒÇ÷ÇÃÉ|ÉCÉìÉ^Åiïîï™ï∂éöóÒÅj
 * @param in_len Cookie ÉGÉìÉgÉäÇÃCSV ï∂éöóÒÇÃí∑Ç≥
 */
SLIM_API slim_bool
TBrowserLib_LoadCookieEntries(TBrowserLib *self)
{
	slim_byte *ptr = slim_nil;
	slim_int desc;
	slim_bool retv = slim_false;
	if(!TBrowserLib_PropertyCookieFileName(self))
		return slim_false;

	desc = slimFileOpenPeer(TString_Lock(TBrowserLib_PropertyCookieFileName(self)),SLIM_STREAM_READ);
	TString_Unlock(TBrowserLib_PropertyCookieFileName(self));
	if (desc != -1){
		slim_int size,offset,ret;
		slim_byte *p;
		size = BROWSERLIB_FILE_LOAD;
		offset = 0;
		ptr = slim_memory_alloc(size);
		if (ptr != slim_nil){
			while ((ret = slimFileReadPeer(desc, ptr + offset, size - offset)) > 0){
				offset += ret;
				size += BROWSERLIB_FILE_LOAD;
				p = slim_memory_realloc(ptr, size);
				if (p == slim_nil)
					goto exit_func;
				ptr = p;
			}
			TBrowser_LoadCookieEntries(TBrowserLib_Browser(self), ptr,offset );
			ret = slim_true;
			slim_memory_free(ptr);
		}
		slimFileClosePeer(desc);
		retv = slim_true;
	}
	return retv;
exit_func:
	slim_memory_free(ptr);
	slimFileClosePeer(desc);
	return slim_false;
}

static slim_word
Slim_Checksum(slim_char *in_buf, slim_int in_len)
{
	slim_char *p = in_buf;
	slim_word cksum = 0, upper_bit;
	slim_int i;

	for (i = upper_bit = 0; i < in_len; i++, upper_bit++) {
		if (upper_bit & 0x01) {
			cksum += *p++;
		} else {
			cksum += (*p++ << 8);
		}
	}
	while (cksum & 0xffff0000) {
		cksum = (cksum & 0xffff) + ((cksum >> 16) & 0xffff);
	}

	return cksum;
}

SLIM_API slim_bool
TBrowserLib_LoadVisitList(TBrowserLib *self)
{
	slim_int desc = -1;
	slim_byte *ptr = slim_nil;
	slim_bool ret;
	slim_int size,offset,len;
	slim_byte *p;

	if(!TBrowserLib_PropertyVisitListName(self))
		return slim_false;
	desc = slimFileOpenPeer(TString_Lock(TBrowserLib_PropertyVisitListName(self)),SLIM_STREAM_READ);
	TString_Unlock(TBrowserLib_PropertyVisitListName(self));
	ret = slim_false;
	if (desc != -1){
		size = BROWSERLIB_FILE_LOAD;
		offset = 0;
		ptr = slim_memory_alloc(size);
		if (ptr != slim_nil){
			while ((len = slimFileReadPeer(desc, ptr + offset, size - offset)) > 0){
				offset += len;
				size += BROWSERLIB_FILE_LOAD;
				p = slim_memory_realloc(ptr, size);
				if (p == slim_nil)
					goto exit_func;
				ptr = p;
			}
			TBrowserLib_PropertySetVisitListChecksum(self, Slim_Checksum(ptr, offset));
			TBrowser_VisitDeserialize(TBrowserLib_Browser(self), ptr, offset);
			ret = slim_true;
			slim_memory_free(ptr);
		}
		slimFileClosePeer(desc);
	}
	return ret;

exit_func:
	slim_memory_free(ptr);
	slimFileClosePeer(desc);
	return slim_false;
}

SLIM_API slim_bool
TBrowserLib_SaveVisitList(TBrowserLib *self)
{
	slim_int len;
	slim_byte *buf;
	TString file;
	slim_bool ret;
	slim_int desc;
	slim_int remain;
	slim_byte *data;
	slim_int checksum;
	TBrowser* browser = TBrowserLib_Browser(self);
	if (!TBrowserLib_PropertyVisitListName(self)) {
		return slim_false;
	}
	file = slim_nil;

	ret = slim_false;
	len = TBrowser_VisitSerialize(browser, slim_nil, 0);
	buf = slim_memory_alloc(len);
	if (!buf) {
		goto exit_func1;
	}
	len = TBrowser_VisitSerialize(browser, buf, len);
	checksum = Slim_Checksum(buf, len);
	if(TBrowserVisit_Items(&(browser->fBrowserWindowClass.fBrowserVisit)) > 0 ){
		if (TBrowserLib_PropertyVisitListChecksum(self) == checksum) {
			ret = slim_true;
			goto exit_func2;
		}
	}
	desc = slimFileOpenPeer(TString_Lock(TBrowserLib_PropertyVisitListName(self)),
							SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	TString_Unlock(TBrowserLib_PropertyVisitListName(self));
	if (desc == -1) {
		goto exit_func2;
	}
	remain = len;
	data = buf;
	ret = slim_true;
	while (remain > 0) {
		len = slimFileWritePeer(desc, data, remain);
		if (len < 0) {
			goto exit_func3;
		}
		remain -= len;
		data += len;
	}
	TBrowserLib_PropertySetVisitListChecksum(self, checksum);
	ret = slim_true;
 exit_func3:
	slimFileClosePeer(desc);
 exit_func2:
	slim_memory_free(buf);
 exit_func1:
	if (file) {
		TString_Unlock(file);
		TString_Delete(file);
	}
	return ret;
}

SLIM_API slim_bool
TBrowserLib_LoadAuth(TBrowserLib *self)
{
	slim_char *file;
	slim_int desc;
	slim_byte *data = slim_nil;
	TBrowser *browser = TBrowserLib_Browser(self);

	if(!TBrowserLib_PropertyAuthFileName(self))
		return slim_false;

	file = TString_Lock(TBrowserLib_PropertyAuthFileName(self));
	if(!file){
		goto exit_func1;
	}

	desc = slimFileOpenPeer( file, SLIM_STREAM_READ );
	TString_Unlock(TBrowserLib_PropertyAuthFileName(self));
	if(desc != -1){
		slim_int size, offset,result;
		slim_byte *p;
		size = BROWSERLIB_FILE_LOAD;
		offset = 0;
		data = slim_memory_alloc(size);
		if(data){
			while((result = slimFileReadPeer(desc, data + offset, size - offset)) > 0 ){
				offset += result;
				size += BROWSERLIB_FILE_LOAD;
				p = slim_memory_realloc(data, size);
				if(!p){
					goto exit_func3;
				}
				data = p;
			}
			result = TBrowser_DeserializeAuthInfo(browser, data, offset, slim_nil);
			slim_memory_free(data);
		}else{
			goto exit_func2;
		}
		slimFileClosePeer(desc);
	}else{
		goto exit_func1;
	}
	return slim_true;

exit_func3:
	slim_memory_free(data);
exit_func2:
	slimFileClosePeer(desc);
exit_func1:
	return slim_false;
}

SLIM_API slim_bool
TBrowserLib_SaveAuth(TBrowserLib *self)
{
	slim_int  len, len2, desc,write,offset = 0;
	slim_bool ret;
	slim_byte *data = slim_nil;
	slim_char *file;
	TBrowser *browser = TBrowserLib_Browser(self);

	if(!TBrowserLib_PropertyAuthFileName(self))
		return slim_false;

	ret = slim_false;
	len = TBrowser_SerializeAuthInfo(browser, slim_nil, 0, slim_nil);

	data = (slim_byte *)slim_memory_alloc(len);
	if(!data){
		return slim_false;
	}

	len2 = TBrowser_SerializeAuthInfo(browser, data, len, slim_nil);

	file = TString_Lock(TBrowserLib_PropertyAuthFileName(self));
	if(!file) {
		goto exit_func;
	}

	desc = slimFileOpenPeer(file, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	TString_Unlock(TBrowserLib_PropertyAuthFileName(self));
	if(desc == -1){
		goto exit_func;
	}

	write = len2;
	while(write > 0){
		len = slimFileWritePeer(desc, data + offset, write );
		if(len == -1){
			slimFileClosePeer(desc);
			goto exit_func;
		}
		write -= len;
		offset += len;
	}
	slimFileClosePeer(desc);
	ret = slim_true;

exit_func:
	slim_memory_free(data);
	return ret;
}

static slim_pix
TBrowserLib_FindNextFocusValidImage(TBrowserLib *self, TPageDepot *in_depot, slim_int in_dir)
{
	slim_pix pix, found_pix = slim_pix_nil;
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	slim_bool valid;

	if(in_dir == SLIM_EVT_PREV){
		pix = TPageDepot_LastChild(in_depot, in_depot->fImageEntryList);
	}else{
		pix = TPageDepot_FirstChild(in_depot, in_depot->fImageEntryList);
	}

	while(pix){
		target = TPageDepot_LockItem(in_depot, pix);
		valid =  slim_false;
		switch (target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			if (target->uImageEntry.fPageImage) {
				valid = TPageDepot_IsValidImage(in_depot,
					TPageDepot_ParentItem(in_depot, target->uImageEntry.fPageImage));
			}
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			if (target->uNPStreamEntry.fPageEmbed) {
				page_embed = TPageDepot_LockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
				if (page_embed->fNPStreamInclusionPix) {
					valid = TPageDepot_IsValidImage(in_depot, page_embed->fNPStreamInclusionPix);
				}
				TPageDepot_UnlockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
			}
			break;
		default:
			break;
		}
		TPageDepot_UnlockItem(in_depot, pix);
		if (valid) {
			found_pix = pix;
			break;
		}
		if(in_dir == SLIM_EVT_PREV)
			pix = TPageDepot_PrevItem(in_depot, pix);
		else
			pix = TPageDepot_NextItem(in_depot, pix);
	}
	return found_pix;
}

SLIM_API slim_pix
TBrowserLib_WindowFindNextValidImagePix(TBrowserLib *self,TBrowserWindow *in_window,TFocusMoveInfo *in_cur_info, slim_int in_dir,TFocusMoveInfo *out_next_info)
{
	TPageDepot *depot;
	slim_pix pix;

	if(!TBrowserLib_WindowIsImageSaveMode(self,in_window,TBrowserWindow_FocusedPane(in_window))){
		return slim_pix_nil;
	}
	if(!in_cur_info && !out_next_info){
		return slim_pix_nil;
	}
	slim_memset(out_next_info,0,sizeof(TFocusMoveInfo));
	depot = &in_cur_info->fFocusedPane->fPageDepot;
	switch (in_dir) {
	case BROWSERLIB_FIND_PREV:
		pix = in_cur_info->fEventTarget[SLIM_EVT_PREV];
		if (!pix && !in_cur_info->fFocusedEventTarget){
			pix = TBrowserLib_FindNextFocusValidImage(self,depot,SLIM_EVT_PREV);
		}
		break;
	default:	/* BROWSERLIB_FIND_NEXT */
		pix = in_cur_info->fEventTarget[SLIM_EVT_NEXT];
		if (!pix && !in_cur_info->fFocusedEventTarget){
			pix = TBrowserLib_FindNextFocusValidImage(self,depot,SLIM_EVT_NEXT);
		}
		break;
	}
	TBrowser_FocusMoveInfoByTarget(TBrowserLib_Browser(self), in_window, out_next_info, pix, 0, 0);
	if(in_cur_info->fFocusedEventTarget == out_next_info->fFocusedEventTarget){
		return slim_pix_nil;
	}
	return out_next_info->fFocusedEventTarget;
}

SLIM_API slim_int
TBrowserLib_UsingL2CacheEntries(TBrowserLib* self)
{
	THTTPContentCache *iself;
	TSpecList *list;
	THTTPL2Cache *l2;
	iself = TBrowser_Cache(TBrowserLib_Browser(self));
	l2 = &iself->fL2CacheInfo;
	list = &l2->fBase.fList;
	return TSpecList_Items(list);
}

SLIM_API TString
TBrowserLib_UsingL2CacheFileName(TBrowserLib* self,slim_int in_entry)
{
	THTTPContentCache *iself;
	TSpecList *list;
	THTTPL2Cache *l2;
	slim_pix pix;
	THTTPL2CacheEntry *entry;
	slim_char* fname;
	TString ret;
	slim_int cnt;
	iself = TBrowser_Cache(TBrowserLib_Browser(self));
	l2 = &iself->fL2CacheInfo;
	list = &l2->fBase.fList;
	pix = TSpecList_First(list);
	for(cnt =0 ; cnt < in_entry ;cnt++){
		pix = TSpecList_Next(list, pix);
		if(!pix){
			break;
		}
	}
	if(!pix){
		return slim_nil;
	}
	entry = TSpecList_LockItem(list,pix);
	fname = TString_Lock(entry->fFileName);
	ret = String_NewSS(fname,TString_Length(entry->fFileName));
	if(!ret){
		ret = slim_nil;
	}
	TString_Unlock(entry->fFileName);
	TSpecList_UnlockItem(list, pix);
	return ret;
}

#ifdef BROWSERLIB_CONFIG_USE_DRM
slim_int
SetMediaObject(TDRMManager *self, TContent in_cont, TDRMUsageContext *in_ctx, TDRMMediaObject *in_mediaobj,TBrowserLibMediaObject *out_libobj)
{
	TDCFHeaderInfo out_info;
	slim_int drm_type;
	TString http_header = slim_nil;
	slim_vhandle content_hdl;
	slim_int content_type;
	slim_int content_len;
	slim_int mime_ID;

	int ret;
	if(!in_cont) {
		return SLIM_E_GENERIC;
	}
	if (!in_mediaobj){
		return SLIM_E_GENERIC;
	}
	if (!out_libobj){
		return SLIM_E_GENERIC;
	}
	/* Get HTTPHeader */
	http_header = TContent_HTTPHeader(in_cont);

	/* Get Content */
	content_hdl = TContent_Content(in_cont);
	if(!content_hdl){
		return SLIM_E_GENERIC;
	}

	/* Get ContentType */
	content_type = TContent_ContentType(in_cont);

	/* Get ContentLength */
	content_len = TContent_CurrentLength(in_cont);
	if(content_len <= 0) {
		return SLIM_E_GENERIC;
	}
	
	slim_memset(out_libobj,0,sizeof(TBrowserLibMediaObject));
	out_libobj->fDRMMediaObject = in_mediaobj;
	out_libobj->fDRMUsageContext = in_ctx;
	out_libobj->fContent = TContent_Content(in_cont);
	out_libobj->fHttpheader = TContent_HTTPHeader(in_cont);
	out_libobj->fMimetype = TContent_ContentType(in_cont);
	out_libobj->fActionType = SLIM_E_WOULDBLOCK;
	if(out_libobj->fContent){
		out_libobj->fContentLength = TContent_ContentLength(in_cont);
		out_libobj->fCurrentLength = TContent_CurrentLength(in_cont);
	}
	drm_type = SLIM_DRM_TYPE_UNKNOWN;
	if(http_header){
		slim_drm_object_mimetype(TString_Lock(http_header), TString_Length(http_header), content_hdl, content_len, content_type, &mime_ID, &drm_type);
		TString_Unlock( http_header );
	}

	if(drm_type != SLIM_DRM_TYPE_FORWARDLOCK){
		ret = slim_drmcontent_header_info_parse(slim_vhandle_locate(out_libobj->fContent),TContent_ContentLength(in_cont),&out_info);
		slim_vhandle_unlocate(out_libobj->fContent);
		if(ret < 0){
			out_libobj->fUID = slim_nil;	
		}
		else{
			out_libobj->fUID = out_info.fContentURI;
		}
	}
	return SLIM_E_OK;
}

slim_int
GetMediaObject(TDRMManager *self, TContent in_cont, TDRMUsageContext *in_ctx, TDRMMediaObject *out_mediaobj)
{
	TBrowserLibMediaObject object;
	TBrowserLib* lib;
	lib = (TBrowserLib*)self->fUserData;
	if(SetMediaObject(self,in_cont,in_ctx,out_mediaobj,&object) != SLIM_E_OK)
		return SLIM_E_GENERIC;
	if(object.fContent && object.fMimetype){
		TBrowserLib_ReplyCheckInit(lib,BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT);
		TBrowserLib_RequestGetMediaObject(lib,&object);
		/* Ç±ÇÃAPIÇÕìØä˙API */
		if(object.fOk == slim_false){
			return SLIM_E_GENERIC;
		}
		else{
			return SLIM_E_OK;
		}
	}
	return SLIM_E_GENERIC;
}

slim_int
GetMediaObjectDetermine(TDRMManager *self, TContent in_cont, TDRMUsageContext *in_ctx, TDRMMediaObject *out_mediaobj)
{
	TBrowserLib* lib;
	TBrowserLibMediaObject object;
	lib = (TBrowserLib*)self->fUserData;
	if(SetMediaObject(self,in_cont,in_ctx,out_mediaobj,&object) != SLIM_E_OK)
		return SLIM_E_GENERIC;
	if(object.fContent && object.fMimetype){
		TBrowserLib_ReplyCheckInit(lib,BROWSERLIB_REPLY_REQUEST_GET_MEDIA_OBJECT_DETERMIN);
		TBrowserLib_RequestGetMediaObjectDetermine(lib,&object);
		/* Ç±ÇÃAPIÇÕìØä˙API */
		switch(object.fActionType){
			case SLIM_E_OK:
				TDRMMediaObject_SetContentType(out_mediaobj, object.fSetContentType);
				return SLIM_E_OK;
				break;
			case SLIM_E_WOULDBLOCK:
				return SLIM_E_WOULDBLOCK;
				break;
			case SLIM_E_NOTFOUND:
				return SLIM_E_NOTFOUND;
				break;
			case SLIM_E_GENERIC:
			default:
				break;
		}
	}
	return SLIM_E_GENERIC;
}

slim_int
TContent_GetDRMMediaObjectDetermin(TContent self, TDRMUsageContext *in_context, TDRMMediaObject *out_object)
{
	slim_int err;
	slim_bool same_usage;
	iTContent *iself;
	TContentClass *myclass;
	TDRMUsageContext *cur_ctx;
	TDRMMediaObject medobj, *cur_obj;

	if(!TContent_IsDRM(self))
		return SLIM_E_INVAL;

	iself = TContent_Locate(self);
	cur_ctx = iself->fUsageContext;
	cur_obj = iself->fMediaObject;
	TContent_Unlocate(self);

	same_usage = (cur_ctx && TDRMUsageContext_IsEqual(cur_ctx, in_context));
	if(same_usage && cur_obj){
		if(out_object)
			TDRMMediaObject_Copy(out_object, cur_obj);
		return SLIM_E_OK;
	}

	myclass = TContent_Class(self);
	TDRMMediaObject_Initialize(&medobj);
	if(!myclass->fDRMManager){
		err = SLIM_DRMMAN_E_DENIED;
	}else{
		err = TDRMManager_GetMediaObject(myclass->fDRMManager, self, in_context, &medobj);
	}
	if(err != SLIM_E_OK){
		TDRMMediaObject_Finalize(&medobj);
		if(cur_obj)
			TDRMMediaObject_Delete(cur_obj);
		if(cur_ctx)
			TDRMUsageContext_Delete(cur_ctx);
		iself = TContent_Lock(self);
		iself->fUsageContext = slim_nil;
		iself->fMediaObject = slim_nil;
		if(err == SLIM_DRMMAN_E_DENIED) {
			iself->fMediaObject = DRMMediaObject_New(); /* empty data */
			if (iself->fMediaObject == slim_nil) {
				err = SLIM_E_NOMEM;
			}
		}
		TContent_Unlock(self);
		return err;
	}

	if(!same_usage){
		if(cur_ctx){
			TDRMUsageContext_Finalize(cur_ctx);
		}else{
			iself = TContent_Lock(self);
			iself->fUsageContext = DRMUsageContext_New();
			cur_ctx = iself->fUsageContext;
			TContent_Unlock(self);
			if(!cur_ctx){
				TDRMMediaObject_Finalize(&medobj);
				return SLIM_E_NOMEM;
			}
		}
		TDRMUsageContext_Copy(cur_ctx, in_context);
	}

	if(cur_obj){
		TDRMMediaObject_Finalize(cur_obj);
	}else{
		iself = TContent_Lock(self);
		iself->fMediaObject = DRMMediaObject_New();
		cur_obj = iself->fMediaObject;
		TContent_Unlock(self);
		if(!cur_obj){
			TDRMMediaObject_Finalize(&medobj);
			return SLIM_E_NOMEM;
		}
	}
	TDRMMediaObject_Copy(cur_obj, &medobj);
	if(out_object)
		TDRMMediaObject_Copy(out_object, &medobj);

	return SLIM_E_OK;
}

slim_int
Browser_HandleDRMContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane)
{
	TDRMUsageContext dummy;
	slim_int err;
	TBrowser* browser;
	slim_int mime_type;
	SLIM_ASSERT(TContent_IsDRM(in_content));
	browser = TBrowserPane_Browser(in_pane);
	browser->fContentClass.fDRMManager->fGetMediaObject = GetMediaObjectDetermine;
	/* DRM */
	TDRMUsageContext_Initialize(&dummy);
	err = TContent_GetDRMMediaObjectDetermin(in_content, &dummy, slim_nil);
	if (err == SLIM_E_WOULDBLOCK){
		return SLIM_E_WOULDBLOCK;
	} else if (err == SLIM_E_NOTFOUND) {
		return SLIM_E_NOTFOUND;
	}
	browser->fContentClass.fDRMManager->fGetMediaObject = GetMediaObject;
	mime_type = TContent_RequestedMIMEType(in_content);
	if (mime_type < 0) {
		mime_type = TContent_DRMMediaContentType(in_content);
	}
	return ContentHandler_FindHandlerAndHandleContent(self->fCommon.fClass, mime_type, in_content, in_pane);
}

slim_bool
TBrowser_RegisterDRMContentHandler(TBrowser *self)
{
	slim_pix pix;

	pix = ContentHandler_NewCallbackHandler(
		&self->fContentHandlerClass, Browser_HandleDRMContent, slim_nil, slim_nil);
	if (!pix)
		return slim_false;
	if (!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_VND_OMA_DRM_MESSAGE, pix, slim_nil))
		return slim_false;
	if (!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_VND_OMA_DRM_CONTENT, pix, slim_nil))
		return slim_false;
	return slim_true;
}

slim_bool
slim_drm_object_mimetype(slim_char *in_header, slim_int in_headerlen, 
	slim_vhandle in_content, slim_int in_contentlen, slim_int in_contenttype, slim_int *out_mimetype, slim_int *out_drmtype)
{
	TDCFHeaderInfo info;
	TMIMEInfo *mime_type = slim_nil;
	slim_byte *boundary_ptr = slim_nil;
	slim_int boundary_len = 0;
	slim_char *mediatype_str = slim_nil;
	slim_int mediatype_len = 0;
	slim_char *content_ptr = slim_nil;

	if(!in_header || in_headerlen == 0 || !in_content || in_contentlen == 0) {
		return slim_false;
	}
	if(!out_drmtype || !out_mimetype) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	*out_drmtype = SLIM_DRM_TYPE_UNKNOWN;
	*out_mimetype = SLIM_MIME_UNKNOWN;

	content_ptr = (slim_char*)slim_vhandle_lock(in_content);
	
	switch(in_contenttype){
	case SLIM_MIME_APPLICATION_VND_OMA_DRM_CONTENT:
		/* Separate Delivery */
		if (slim_drmcontent_header_info_parse(content_ptr, in_contentlen, &info) <= 0){
			goto errexit;
		}
		mime_type = MIMEInfo_FindSS(info.fContentType, info.fContentTypeLen);
		if (!mime_type) {
			goto errexit;
		}
		*out_drmtype = SLIM_DRM_TYPE_SEPARATE;
		break;
	case SLIM_MIME_APPLICATION_VND_OMA_DRM_MESSAGE:
		/* ForwardLock/CombinedDelivery/ForwardLockedSeparateDelivery */
		if(SLIM_E_OK != slim_drmmessage_boundary_str(in_header, in_headerlen, &boundary_ptr, &boundary_len)){
			goto errexit;
		}
		
		if(SLIM_E_OK != slim_drmmessage_drm_type(content_ptr, in_contentlen, boundary_ptr, boundary_len, out_drmtype)) {
			goto errexit;
		}			
		if(SLIM_E_OK != slim_drmmessage_media_type(content_ptr, in_contentlen, boundary_ptr, boundary_len, &mediatype_str, &mediatype_len)) {
			goto errexit;
		}
		mime_type = MIMEInfo_FindSS(mediatype_str, mediatype_len);
		if (!mime_type) {
			goto errexit;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto errexit;
	}

	if(*out_drmtype == SLIM_DRM_TYPE_FL_SEPARATE) {
		*out_mimetype = SLIM_MIME_APPLICATION_VND_OMA_DRM_CONTENT;
	} else {
		*out_mimetype = mime_type->fBase.fID;
	}
	slim_vhandle_unlock(in_content);
	return slim_true;

errexit:
	slim_vhandle_unlock(in_content);
	*out_drmtype = SLIM_DRM_TYPE_UNKNOWN;
	*out_mimetype = SLIM_MIME_UNKNOWN;
	return slim_false;

}
#endif /*BROWSERLIB_CONFIG_USE_DRM*/

void
TBrowserLib_CheckUpdateUIGuidance(TBrowserLib *self, TBrowserPane *in_pane)
{
	TBrowserWindow *bw;
	slim_int uiguidance;
	TBrowserLibWindow *blw;

	bw = in_pane->fBrowserWindow;

	uiguidance = 0;

	blw = TBrowserLib_FindLibWindow(self, bw);
	if(blw == slim_nil)
		return;

	if (self->fNotifyFocusMoveProc) {
		(*self->fNotifyFocusMoveProc)(self, bw);
	}

	if( TBrowserLib_Function_UpdateUIGuidance(self, in_pane, &uiguidance) ) {
		if(blw->fUIGuidance == uiguidance){
			return;
		}
		else{
			blw->fUIGuidance = uiguidance;
			TBrowserLib_NotifyUIGuidance(self,blw);
		}
	}
}

/** ÉqÉXÉgÉäà⁄ìÆÇµÇÊÇ§Ç∆ÇµÇƒÇ¢ÇÈÉRÉìÉeÉìÉcÇ™∑¨Øº≠Ç…Ç†ÇÈÇ©Ç«Ç§Ç©Çí≤Ç◊Ç?
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_n > 0 : frow , in_n < 0: back(ëOå„in_nÇÃílÇæÇØà⁄ìÆ)
 * @retval slim_true	ÉLÉÉÉbÉVÉÖÇ†ÇË
 * @retval slim_false	ÉLÉÉÉbÉVÉÖñ≥Çµ
 */
slim_bool
TBrowserLib_CheckHistoryCache(TBrowserLib *self, TBrowserWindow* in_window, slim_int in_n)
{
	TBrowserHistory *history;
	THistoryEntry *entry;
	THistoryNodePane *pane_node;
	THistoryNodeContent *content_node;
	iTMultiContentReviver* multi;
	THTTPCacheKey key;
	slim_pix entry_pix, pane_pix;
	slim_int type;
	slim_bool ret=slim_true;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *s;
	slim_int new_len;
	TURLString new_str;
	slim_int id;
	slim_int i;

	history = &(in_window->fHistory);
	entry_pix = history->fCurrentEntry;
	if (in_n > 0) {
		for (i = 0; i < in_n; i++) {
			entry_pix = TBrowserHistory_NextEntry(history, entry_pix);
			if (slim_pix_nil == entry_pix) {
				return slim_false;
			}
		}
	} else {
		for (i = in_n; i < 0; i++) {
			entry_pix = TBrowserHistory_PrevEntry(history, entry_pix);
			if (slim_pix_nil == entry_pix) {
				return slim_false;
			}
		}
	}
	entry = TBrowserHistory_LocateItem(history, entry_pix);
	pane_pix = entry->fPaneNode;
	TBrowserHistory_UnlocateItem(history, entry_pix);
	pane_node = TBrowserHistory_LockItem(history, pane_pix);
	content_node = TBrowserHistory_LockItem(history, pane_node->fContent);
	
	/* É}ÉãÉ`ÉRÉìÉeÉìÉgÇ© */
	if(content_node->fMultiContentReviver){
		multi = TMultiContentReviver_Lock(content_node->fMultiContentReviver);
		id = multi->fClass->fMultiContentClass->fClassID;
		TMultiContentReviver_Unlock(content_node->fMultiContentReviver);
		/* âÊñ ÉÅÉÇÇ»ÇÁÉLÉÉÉbÉVÉÖÇ…Ç†ÇË */
		if(id == SLIM_MULTICONT_CLSID_PAGESAVE){
			TBrowserHistory_UnlockItem(history, pane_node->fContent);
			TBrowserHistory_UnlockItem(history, pane_pix);
			return slim_true;
		}
	}

	s = TURLString_Lock(content_node->fURL);
	slim_split_url_ss(s, TURLString_Length(content_node->fURL), ss);
	/* file ÉXÉLÅ[ÉÄÇÕèúäO */
	if(!slim_ss_istreq_cs(ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len, SLIM_T(BROWSERLIB_SCHEME_FILE))){
		/* ÉtÉâÉOÉÅÉìÉgÇ™óLÇÈÇ∆ÉLÉÉÉbÉVÉÖÇ…ë∂ç›ÇµÇ»Ç¢Ç∆åæÇÌÇÍÇÈÇÃÇ≈çÌèú */
		new_len = TURLString_Length(content_node->fURL) - ss[SLIM_SPLITURL_FRAGMENT].len;
		new_str = URLString_NewSS(s, new_len);
		if(!new_str){
			TURLString_Unlock(content_node->fURL);
			TBrowserHistory_UnlockItem(history, pane_node->fContent);
			TBrowserHistory_UnlockItem(history, pane_pix);
			return slim_false;
		}
		key.fURL = new_str;
		key.fMethod = content_node->fMethod;
		key.fPostData = content_node->fPostData;
		if(THTTPContentCache_Find(TBrowser_Cache(history->fBrowser), slim_true, &key, &type) == slim_pix_nil){
			ret = slim_false;
		}
		TURLString_Delete(new_str);
	}

	TURLString_Unlock(content_node->fURL);
	TBrowserHistory_UnlockItem(history, pane_node->fContent);
	TBrowserHistory_UnlockItem(history, pane_pix);
	return ret;
}

SLIM_API void 
TBrowserLib_SetNotifyStateChangeProc(TBrowserLib* self,TBrowserLib_NotifyStateChangeProc in_proc)
{
	self->fStateChangeProc = in_proc;
}

slim_int
BrowserLib_CountProc(
	slim_pix in_pix, 
	TPageInclusion *in_inclusion, 
	slim_opaque in_arg)
{
	TBrowserLibCountImageArg *arg = (TBrowserLibCountImageArg *)in_arg;
	TPageInclusion_Image *inc_img = (TPageInclusion_Image *)in_inclusion;
	slim_bool error,done,abort,valid;
	slim_bool is_inctype = slim_false;
	slim_bool is_contenttype = slim_false;
	slim_bool is_counttype = slim_false;
	slim_bool is_flag = slim_false;
	slim_int type;

	if(!TPageDepot_CheckFlag(arg->fDepot, SLIM_DEPOT_STARTED))
		return SLIM_FOREACH_E_CONTINUE;
	if(!inc_img->fBase.fContent)
		return SLIM_FOREACH_E_CONTINUE;

	valid = slim_true;
	if (arg->fCheckValidImage)
		valid = inc_img->fFlag & SLIM_IMAGEINC_VALID_IMAGE;
	done = TContent_IsComplete(inc_img->fBase.fContent);
	abort = TContent_IsAbort(inc_img->fBase.fContent);
	error = TContent_IsError(inc_img->fBase.fContent);
	type = TContent_ContentType(inc_img->fBase.fContent);
	/* ÉJÉEÉìÉgÉ^ÉCÉv */
	switch(arg->fCountType)
	{
		case BROWSERLIB_COUNT_TYPE_DONE:
			if(done){
				if(!abort && !error && valid)
					is_counttype = slim_true;
			}
			break;
		case BROWSERLIB_COUNT_TYPE_ABORT:
			if(abort){
				is_counttype = slim_true;
			}
			break;
		case BROWSERLIB_COUNT_TYPE_ERROR:
			if(error){
				is_counttype = slim_true;
			}
			break;
		case BROWSERLIB_COUNT_TYPE_LOADING:
			if(!(done && abort && error)){
				is_counttype = slim_true;
			}
			break;
		case BROWSERLIB_COUNT_TYPE_ALL:
			is_counttype = slim_true;
			break;
		default:
			break;
	}
	
	/*incéwíË*/
	if(arg->fInclusionType == inc_img->fBase.fInclusionType){
		is_inctype = slim_true;
	}
	else if(arg->fInclusionType == BROWSERLIB_COUNT_INCLUSION_TYPE_ALL){
		is_inctype = slim_true;
	}
	/*ÉRÉìÉeÉìÉgÉ^ÉCÉvéwíË*/
	if(type == arg->fContentType){
		is_contenttype = slim_true;
	}
	else if(arg->fContentType == BROWSERLIB_COUNT_MIME_TYPE_ALL){
		is_contenttype = slim_true;
	}
	/* ÉtÉâÉOÇÃÉ`ÉFÉbÉN */
	if(arg->fFlag != 0){
		if(inc_img->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE){
			if (inc_img->fBase.fContent
				&& TContent_CheckDone(inc_img->fBase.fContent)
				&& TContent_CurrentLength(inc_img->fBase.fContent) > 0) {
				/*ÉAÉjÉÅÅ[ÉVÉáÉìgifämîF*/
				if ((arg->fFlag & SLIM_PANEIMGS_FLAG_ANIM) == SLIM_PANEIMGS_FLAG_ANIM) {
					if (!(TWWWImage_Frames(inc_img->fImage) > 1))
						return SLIM_FOREACH_E_CONTINUE;
				}
				/*ï\é¶âÊëúÇÃÇ›ämîF*/
				if (arg->fFlag & SLIM_PANEIMGS_FLAG_DISPLAYED) {
					if (!TPageDepot_IsImgInclDisplayed(arg->fDepot, in_pix, inc_img, slim_nil))
						return SLIM_FOREACH_E_CONTINUE;
				}
				is_flag = slim_true;
			}
		}
	}
	else{
		is_flag = slim_true;
	}
	if(is_contenttype && is_counttype && is_inctype && is_flag){
		arg->fCount++;
	}
	if(is_contenttype && is_inctype && is_flag) {
		arg->fTotalCount++;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

/** PaneÇ…ä‹Ç‹ÇÍÇÈinclusionêîÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃÉuÉâÉEÉUÉyÉCÉì
 * @param in_inclusiontype ÉCÉìÉNÉãÅ[ÉWÉáÉìÉ^ÉCÉvéwíË
 * @param in_mimetype MIME TypeéwíË
 * @param in_counttype ÉJÉEÉìÉgÉ^ÉCÉvéwíË
 * @retval èåèÇ…àÍívÇµÇΩinclusionêî
 */
SLIM_API slim_int
TBrowserLib_PaneCountInclusion(
	TBrowserLib* self,
	TBrowserPane* in_pane,
	slim_int in_inclusiontype,
	slim_int in_mimetype,
	slim_int in_counttype)
{
	TBrowserLibCountImageArg arg;
	slim_memset(&arg,0,sizeof(TBrowserLibCountImageArg));
	arg.fDepot = &(in_pane->fPageDepot);
	arg.fContentType = in_mimetype;
	arg.fCountType = in_counttype;
	arg.fInclusionType = in_inclusiontype;
	arg.fFlag = 0;
	arg.fCheckValidImage = slim_true;

	TBrowserLib_PaneCountInclusionEx(self, in_pane, &arg);

	return arg.fCount;
}

void 
TBrowserLib_PaneCountInclusionEx(
	TBrowserLib* self,
	TBrowserPane* in_pane,
	TBrowserLibCountImageArg *inout_arg)
{
	TPageDepot_InclusionList_Foreach(&(in_pane->fPageDepot), slim_pix_nil,BrowserLib_CountProc,(slim_opaque)inout_arg);
}

SLIM_API slim_int
TBrowserLib_WindowCountInclusion(
	TBrowserLib* self,
	TBrowserWindow* in_window,
	slim_int in_inclusiontype,
	slim_int in_mimetype,
	slim_int in_counttype)
{
	TBrowserLibCountImageArg arg;
	slim_memset(&arg,0,sizeof(TBrowserLibCountImageArg));
	arg.fContentType = in_mimetype;
	arg.fCountType = in_counttype;
	arg.fInclusionType = in_inclusiontype;
	arg.fFlag = 0;
	arg.fCheckValidImage = slim_true;

	TBrowserLib_WindowCountInclusionEx(self, in_window, &arg);

	return arg.fCount;
}

void 
TBrowserLib_WindowCountInclusionEx(
	TBrowserLib* self,
	TBrowserWindow* in_window,
	TBrowserLibCountImageArg *inout_arg)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	TBrowserPane *root;
	slim_int dir = SLIM_DOWN;

	root = TBrowserWindow_RootPane(in_window);

	if(!root){
		SLIM_ASSERT(slim_false);
		return;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while(!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)){
		if( (dir == SLIM_DOWN) && (pane->fContent)){
			inout_arg->fDepot = &(pane->fPageDepot);
			TBrowserLib_PaneCountInclusionEx(self,pane,inout_arg);
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
}

/* BackGroundProgress */
/* TBrowserMainì‡ïîÇ…éËÇì¸ÇÍÇÁÇÍÇ»Ç¢ÇΩÇﬂÅAÇ±ÇøÇÁÇ…à⁄ìÆÇµâ¸ë¢ÇµÇΩ*/
/* äÓñ{ìIÇ»ãììÆÇÕTBrowserMainÇÃÉÇÉmÇ∆ïœÇÌÇÁÇ»Ç¢ */

struct TBRMainHandleCmdArg {
	TBrowserCommand *fCommand;
	slim_int fError;
};

enum {
	SLIM_BRMAIN_FOREACH_HANDLE_CMD,
	SLIM_BRMAIN_FOREACH_FIND_HNDL,
	SLIM_BRMAIN_FOREACH_FIND_PRM,
	SLIM_BRMAIN_FOREACH_TIDY,
	SLIM_BRMAIN_FOREACHs
};

static slim_pix
TBrowserMain_BackGroundForeachRemoveCommandHandler(TBrowserMain *self, slim_int in_type, slim_opaque in_arg, TBrowserCommandHandler **out_handler)
{
	slim_pix cur, next, root;

	root = slim_pix_nil;
	cur = TDataArena_FirstChild(self->fArena, self->fDefaultHandler);
	while(!root){
		if(!cur){
			/* default handler should be removed at the last */
			root = self->fDefaultHandler;
			cur = root;
		}
		next = TDataArena_NextItem(self->fArena, cur);
		TDataArena_RemoveItem(self->fArena, cur);
		cur = next;
	}
	return slim_pix_nil;
}

static slim_pix
TBrowserMain_BackGroundForeachCommandHandler(TBrowserMain *self, slim_int in_type, slim_opaque in_arg, TBrowserCommandHandler **out_handler)
{
	TBRCommandHandlerHolder *holder, *default_holder;
	slim_pix found;
	TBrowserCommandHandler *handler = slim_nil;
	TDataArenaVisit visit;

	if(in_type == SLIM_BRMAIN_FOREACH_TIDY){
		return TBrowserMain_BackGroundForeachRemoveCommandHandler(self, in_type, in_arg, out_handler);
	}

	found = slim_pix_nil;
	default_holder = slim_nil;
	TDataArena_BeginVisit(self->fArena, self->fDefaultHandler, &visit);
	holder = TDataArena_VisitFirstChild(self->fArena, &visit);
	while(!default_holder){
		if(!holder){
			/* default handler should be visited at the last */
			default_holder = TDataArena_VisitAt(self->fArena, self->fDefaultHandler, &visit);
			holder = default_holder;
		}
		handler = holder->fCommandHandler;

		switch(in_type){
		case SLIM_BRMAIN_FOREACH_FIND_HNDL:
			if(handler == (TBrowserCommandHandler *)in_arg)
				found = visit.fIndex;
			break;
		case SLIM_BRMAIN_FOREACH_FIND_PRM:
		{
			TBRCmdMatchParam *arg = (TBRCmdMatchParam *)in_arg;
			if(TBRCmdMatchParam_Equal(&holder->fMatchParam, arg))
				found = visit.fIndex;
			break;
		}
		case SLIM_BRMAIN_FOREACH_HANDLE_CMD:
		{
			struct TBRMainHandleCmdArg *arg = (struct TBRMainHandleCmdArg *)in_arg;
			if(!TBrowserCommand_IsMatched(arg->fCommand, &holder->fMatchParam))
				break;
			if(!handler)
				break;
			arg->fError = TBrowserCommandHandler_HandleCommand(handler, arg->fCommand);
			if(TBrowserCommand_IsTidied(arg->fCommand)){
				found = visit.fIndex;
			}
			break;
		}
		default:
			break;
		}

		if(found)
			break;
		holder = TDataArena_VisitNext(self->fArena, &visit);
	}
	TDataArena_EndVisit(self->fArena, &visit);

	if(out_handler)
		*out_handler = handler;
	return found;
}

static slim_int
TBrowserMain_BackGroundHandleCommand(TBrowserMain *self)
{
	struct TBRMainHandleCmdArg arg;

	while(TBrowser_CommandNum(self->fBrowser) > 0){
		arg.fCommand = TBrowser_CommandFetch(self->fBrowser, 0);
		SLIM_ASSERT(arg.fCommand != slim_nil);
		if(!arg.fCommand){
			return 0;
		}

		if(arg.fCommand->fCommandID == SLIM_BRCOMMAND_NOTIFY_ERROR){
			switch(arg.fCommand->u.Error.fErrorCode){
			case SLIM_BROWSER_ERROR_NOMEMORY:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC);
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_IMAGE:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE);
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_AWS:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS);
				break;
			}
		}

		arg.fError = SLIM_E_OK;
		TBrowserMain_BackGroundForeachCommandHandler(
			self, SLIM_BRMAIN_FOREACH_HANDLE_CMD, (slim_opaque)&arg, slim_nil);
	
		SLIM_ASSERT(TBrowserCommand_IsTidied(arg.fCommand));
		if(!TBrowserCommand_IsTidied(arg.fCommand)){
			TBrowserCommand_Abort(arg.fCommand);
			TBrowserCommand_Finalize(arg.fCommand);
		}
		
		if(arg.fError == SLIM_E_WOULDBLOCK)
			return 0;
		if(arg.fError == SLIM_E_IOSLEEP)
			return SLIM_INT_MAX;
	}
	return 0;
}

#define TBrowserMain_RecoverMemory(self,flag) ((self)->fRecoverMemory ? (*(self)->fRecoverMemory)((self),(flag)) : (void)0)
#define TBrowserMain_PreProgress(self) ((self)->fPreProgress ? (*(self)->fPreProgress)((self)) : 0)
#define TBrowserMain_PostProgress(self) ((self)->fPostProgress ? (*(self)->fPostProgress)((self)) : SLIM_INT_MAX)

slim_int
TBrowserMain_BackGroundProgress(TBrowserMain *self)
{
	slim_int min_sleep, sleep,count;

	if(TBrowserMain_IsRunning(self)){
		 /* reentry */
		SLIM_DP(("Reenter to Progress"));
		return SLIM_INT_MAX;
	}

	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);
	
	/* memory crisis */
	if (TBrowserMain_IsMemoryCrisis(self) && 
	    TBrowser_NumOfProgressingWindows(self->fBrowser) == 0) {
		TBrowserMain_RecoverMemory(self, self->fFlag & SLIM_BRMAIN_MASK_MEMORYCRISIS);
		TBrowserMain_ClearFlag(self, SLIM_BRMAIN_MASK_MEMORYCRISIS);
	}

	min_sleep = SLIM_INT_MAX;
	if(TBrowser_CommandNum(self->fBrowser) > 0){
		/* dispatch commands */
		min_sleep = TBrowserMain_BackGroundHandleCommand(self);
	} else {
		/* progress */
		min_sleep = SLIM_INT_MAX;

		sleep = TBrowser_ContentProgress(self->fBrowser, &count);
		min_sleep = SLIM_MIN(min_sleep, sleep);

		sleep = THelperApp_Progress(&self->fBrowser->fHelperApp);
		min_sleep = SLIM_MIN(min_sleep, sleep);
	}

	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);
	return min_sleep;
}

slim_bool
TBrowserMain_BackGroundSetTimer(TBrowserMain *self, slim_int in_time)
{
	SLIM_ASSERT(self->fTimerImpl != slim_nil);
	SLIM_ASSERT(self->fTimerImpl->fSetTimer != slim_nil);
	
	if(self->fTimer)
		TBrowserMain_BackGroundKillTimer(self);
	self->fTimer = (*self->fTimerImpl->fSetTimer)(self->fTimerImpl, in_time, TBrowserMain_BackGroundOnTimer, (slim_opaque)self);
	return (self->fTimer != slim_nil);
}

slim_bool
TBrowserMain_BackGroundKillTimer(TBrowserMain *self)
{
	slim_bool ok;
	SLIM_ASSERT(self->fTimerImpl != slim_nil);
	SLIM_ASSERT(self->fTimerImpl->fKillTimer != slim_nil);
	if(!self->fTimer)
		return slim_false;
	ok = (*self->fTimerImpl->fKillTimer)(self->fTimerImpl, self->fTimer);
	self->fTimer = slim_nil;
	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_WAKING_UP);
	return ok;
}

void
TBrowserMain_BackGroundOnTimer(slim_opaque in_arg)
{
	TBrowserMain *self = (TBrowserMain *)in_arg;
	slim_int min_sleep;

	TBrowserMain_BackGroundKillTimer(self);

	if(TBrowserMain_IsStopped(self))
		return;

	min_sleep = TBrowserMain_BackGroundProgress(self);
		
	if(min_sleep == SLIM_INT_MAX)
		return;

	if(self->fTimer){
		/* must be waked up */
		SLIM_ASSERT(TBrowserMain_IsWakingUp(self));
		return;
	}

	TBrowserMain_BackGroundSetTimer(self, min_sleep); /* Ugh!: handle error */
	return;
}

/** ÉwÉãÉpÅ[ÉAÉvÉäÉPÅ[ÉVÉáÉìÇÃMIMEÉ^ÉCÉvÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_mimetype	ìoò^Ç∑ÇÈMIMEÉ^ÉCÉv
 * @retval != slim_false	ê¨å˜
 * @retval == slim_false	é∏îs
 */
SLIM_API slim_bool
TBrowserLib_RegisterHelperDownloadType(TBrowserLib *self, slim_int in_mimetype)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	return TBrowser_HelperAppRegisterCommandTypeAvail(browser, in_mimetype, slim_nil);
}

/** ÉvÉâÉOÉCÉìÇÃìoò^
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_class	ìoò^Ç∑ÇÈÉvÉâÉOÉCÉìÉNÉâÉX
 * @retval != slim_false	ê¨å˜
 * @retval == slim_false	é∏îs
 */
 #ifdef SLIM_CONFIG_USE_NSPLUGIN
SLIM_API slim_bool
TBrowserLib_RegisterNSPluginClass(TBrowserLib *self, TNSPlugin_Class *in_class)
{
	TNSPlugin *plugin;
	plugin = &TBrowserLib_Browser(self)->fNSPlugin;
	return TNSPlugin_RegisterClass(plugin, in_class);
}
#endif
/** ì¸óÕÇµÇΩï∂éöóÒÇÃóLå¯É`ÉFÉbÉN
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_value	FEPÇ©ÇÁì¸óÕÇµÇΩï∂éöóÒ
 * @param in_format	WML/CSSÇÃì¸óÕóvëfÇ≈éwíËÇ≥ÇÍÇΩå`éÆëÆê´íl
 * @param in_charset	in_valueÇÃcharset, SLIM_CHARSET_XXX
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO	é∏îs
 */
SLIM_API slim_int 
TBrowserLib_CheckWAPInputFormat(TBrowserLib *self, slim_char *in_value, slim_char *in_format, slim_int in_charset)
{
	TString value;
	slim_bool result;

	SLIM_ASSERT(in_value);

	value = String_NewCS(in_value);
	if(value == slim_nil){
		return SLIM_E_NOMEM;
	}
	result = slim_www_check_input_format(value, in_format, slim_strlen(in_format), in_charset);
	TString_Delete(value);

	if(!result){
		return SLIM_E_INVAL;
	}else{
		return SLIM_E_OK;
	}
}

static TAWSPane
TBrowserWindow_GetPWSPaneByXY(TBrowserWindow *self, slim_int in_x, slim_int in_y)
{
	TPWSContext *pws_context;

	pws_context = TBrowserWindow_GetPWSContext(self);
	return TPWSContext_GetPWSPaneByXY(pws_context, in_x, in_y);
}


static slim_pix
TBrowserLib_WindowFocusedTargetXY(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_display_x, slim_int in_display_y, TBrowserPane **out_pane)
{
	TPageElementInfo info;
	TBrowserPane *pane, *parent_pane;
	TPageOutline *outline;
	TPageEditor *editor;
	TOutlineItem_Element *item;
	TEditorItem_Element *elem;
	slim_pix target, outline_pix;
	slim_int x, y;
#ifdef SLIM_CONFIG_USE_PLATE
	TAWSPane pws_pane;
#endif

#ifdef SLIM_CONFIG_USE_PLATE
	pws_pane = TBrowserWindow_GetPWSPaneByXY(in_window, in_display_x, in_display_y);
	pane = TPWSPane_GetBrowserPane(pws_pane);
	TPWSPane_GetContentPosition(pws_pane, &x, &y);
	x = in_display_x - x;
	y = in_display_y - y;
#else
	SLIM_ASSERT(0);
	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil)
		pane = TBrowserWindow_RootPane(in_window);
#endif
	if (!TBrowser_PanePageElementInfo(TBrowserWindow_Browser(in_window), pane, x, y, &info))
		return slim_pix_nil;
	target = TPageElementInfo_FocusTargetPix(&info);
	TPageElementInfo_Tidy(&info);
	if (target == slim_pix_nil &&
		pane != TBrowserWindow_RootPane(in_window)) {
		/* find associated target pix */
		outline_pix = pane->fFramePix;
		parent_pane = pane->fParent;
		SLIM_ASSERT(parent_pane != slim_nil);
		outline = TBrowserPane_PageOutline(parent_pane);
		editor = TBrowserPane_PageEditor(parent_pane);
		if (outline != slim_nil && outline_pix != slim_pix_nil) {
			item = TPageOutline_LocateItem(outline, outline_pix);
			if (TOutlineItem_IsElement(item) && item->fEditorElement != slim_pix_nil) {
				elem = TPageEditor_LocateItem(editor, item->fEditorElement);
				target = elem->fEventTarget;
				TPageEditor_UnlocateItem(editor, item->fEditorElement);
				if (target != slim_pix_nil) {
					pane = parent_pane;
				}
			}
			TPageOutline_UnlocateItem(outline, outline_pix);
		}
	}

	if (out_pane != slim_nil)
		*out_pane = pane;
	return target;
}

slim_pix
TBrowserLib_FocusedTarget(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane **out_pane)
{
	TBrowser *browser;
	TFocusMoveInfo moveinfo;
	TBrowserLibMouseEvent *event;
	TBrowserPane *pane;
	slim_pix target;
	slim_int res, pointer_mode;

	browser = TBrowserLib_Browser(self);
	target = slim_pix_nil;
	pane = slim_nil;
	res = TBrowserLib_WindowPointerMode(self, in_window, &pointer_mode);
	if (res != SLIM_E_OK)
		goto end;

	switch (pointer_mode) {
	case BROWSERLIB_POINTERMODE_DEVICE:
		event = TBrowserLib_WindowLastMouseEvent(self, in_window);
		target = TBrowserLib_WindowFocusedTargetXY(self, in_window, event->fX, event->fY, &pane);
		break;
	case BROWSERLIB_POINTERMODE_UNUSED: /* ugh !; is it ok ? */
		/* fall through. assume normal pointer mode if VP is not enabled */
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	case BROWSERLIB_POINTERMODE_VP:
		{
			slim_int x, y;
			TPointerHandler *handler;
			if (!TBrowser_PlateVP_WindowIsEnable(browser, in_window)) {
				goto end;
			}
			handler = TBrowser_VirtualPointer_PointerHandler(browser);
			if (slim_nil == handler) {
				goto end;
			}
			if (!TPointerHandler_GetPointerStates(handler, in_window, &x, &y, slim_nil, slim_nil)) {
				goto end;
			}
			target = TBrowserLib_WindowFocusedTargetXY(self, in_window, x, y, &pane);
		}
		break;
#endif /* end BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
	case BROWSERLIB_POINTERMODE_NORMAL:
		TBrowser_FocusMoveInfo(browser, in_window, &moveinfo, 0, 0);
		target = TFocusMoveInfo_FocusedTarget(&moveinfo);
		pane = moveinfo.fFocusedPane;
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
end:
	if (out_pane != slim_nil)
		*out_pane = pane;
	return target;
}

slim_pix
TBrowserPane_OutlinePix(TBrowserPane *in_pane, slim_pix in_target)
{
	TPageDepot *depot;
	TPageFocusTargetCommon *depot_item;
	slim_pix outline_pix;

	depot = &in_pane->fPageDepot;
	depot_item = TPageDepot_LockItem(depot, in_target);
	outline_pix = depot_item->fOutlinePix;
	TPageDepot_UnlockItem(depot, in_target);

	return outline_pix;
}

slim_pix
TPageOutline_AttributePix(TPageOutline *in_outline, slim_pix in_outline_pix)
{
	TOutlineItem *outline_item;
	slim_pix attr_pix;

	outline_item = TPageOutline_LocateItem(in_outline, in_outline_pix);
	attr_pix = outline_item->uElement.fAttrPix;
	TPageOutline_UnlocateItem(in_outline, in_outline_pix);

	return attr_pix;
}

/** åªç›ÇÃÉtÉHÅ[ÉJÉXÇÃëÆê´ÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param out_num	ëÆê´ÇÃêîÇï‘Ç∑ïœêîÇ÷ÇÃÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO	é∏îs
 */
SLIM_API slim_int
TBrowserLib_WindowFocusedElementAttributeNum(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_num)
{
	TBrowserPane *pane;
	slim_pix target;
	TPageOutline *outline;
	TOutlineAttributes *attrs;
	slim_pix outline_pix;
	slim_pix attr_pix;

	target = TBrowserLib_FocusedTarget(self, in_window, &pane);
	if (slim_pix_nil == target || slim_nil == pane) {
		*out_num = 0;
		return SLIM_E_GENERIC;
	}
	outline_pix = TBrowserPane_OutlinePix(pane, target);
	outline = TBrowserPane_PageOutline(pane);
	attr_pix = TPageOutline_AttributePix(outline, outline_pix);
	if (slim_pix_nil == attr_pix) {
		*out_num = 0;
		return SLIM_E_GENERIC;
	}
	attrs = TPageOutline_LockItem(outline, attr_pix);
	*out_num = attrs->fLength;
	TPageOutline_UnlockItem(outline, attr_pix);

	return SLIM_E_OK;
}

slim_int
TBrowserLibElementAttribute_InitByTOutlineAttributes(
	TBrowserLibElementAttribute *self,
	TOutlineAttributes *in_attrs,
	TPageOutline *in_outline, slim_int in_nth)
{
	slim_split_ss name_ss;
	slim_char *value;
	slim_int value_len;

	/* initialize */
	self->fName = slim_nil;
	self->fValue = slim_nil;

	/* attribute name */
	if(!TOutlineNameID_Lock(&in_attrs->fList[in_nth].fNameID, slim_false, &name_ss)) {
		return SLIM_E_GENERIC;
	}
	self->fName = slim_memory_zeroalloc(name_ss.len + 1);
	if (slim_nil == self->fName) {
		TOutlineNameID_Unlock(&in_attrs->fList[in_nth].fNameID, slim_false);
		return SLIM_E_NOMEM;
	}
	slim_memcpy(self->fName, name_ss.s, name_ss.len);
	TOutlineNameID_Unlock(&in_attrs->fList[in_nth].fNameID, slim_false);

	/* attribute value */
	if (in_attrs->fList[in_nth].fValue.off < 0) {
		/* No value. For example, "<a foobar href='foobar'>foobar</a>". */
		value_len = 0;
	} else {
		value_len = in_attrs->fList[in_nth].fValue.len;
	}
	self->fValue = slim_memory_zeroalloc(value_len + 1);
	if (slim_nil == self->fValue) {
		slim_memory_free(self->fName);
		return SLIM_E_NOMEM;
	}
	if (value_len > 0) {
		SLIM_ASSERT(in_attrs->fList[in_nth].fValue.off >= 0);
		value = TPageOutline_LockContentString(in_outline, in_attrs->fList[in_nth].fValue.off);
		slim_memcpy(self->fValue, value, value_len);
		TPageOutline_UnlockContentString(in_outline);
	}

	return SLIM_E_OK;

}

/** åªç›ÇÃÉtÉHÅ[ÉJÉXÇÃëÆê´ÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_nth	éÊìæÇ∑ÇÈnî‘ñ⁄ÇÃëÆê´
 * @param out_attr	ëÆê´èÓïÒÇéÛÇØéÊÇÈTBrowserLibElementAttributeÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO	é∏îs
 */
SLIM_API slim_int 
TBrowserLib_WindowFocusedElementAttribute(
	TBrowserLib *self,
	TBrowserWindow *in_window,
	slim_int in_nth,
	TBrowserLibElementAttribute *out_attr)
{
	TBrowserPane *pane;
	slim_pix target;
	TPageOutline *outline;
	TOutlineAttributes *attrs;
	slim_int ret;
	slim_pix outline_pix;
	slim_pix attr_pix;

	target = TBrowserLib_FocusedTarget(self, in_window, &pane);
	if (slim_pix_nil == target || slim_nil == pane) {
		return SLIM_E_GENERIC;
	}
	outline_pix = TBrowserPane_OutlinePix(pane, target);
	outline = TBrowserPane_PageOutline(pane);
	attr_pix = TPageOutline_AttributePix(outline, outline_pix);

	if (slim_pix_nil == attr_pix) {
		return SLIM_E_GENERIC;
	}
	attrs = TPageOutline_LockItem(outline, attr_pix);
	/* nth should be in range of existing attributes. */
	if (in_nth >= attrs->fLength) {
		TPageOutline_UnlockItem(outline, attr_pix);
		return SLIM_E_INVAL;
	} else {
		ret = TBrowserLibElementAttribute_InitByTOutlineAttributes(out_attr, attrs, outline, in_nth);
		TPageOutline_UnlockItem(outline, attr_pix);
		return ret;
	}
}

/** ÉtÉHÅ[ÉJÉXëÆê´ÇÃâï˙
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_attr	âï˙Ç∑ÇÈTBrowserLibElementAttributeÉIÉuÉWÉFÉNÉgÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void 
TBrowserLib_TidyElementAttribute(TBrowserLib *self, TBrowserLibElementAttribute *in_attr)
{
	slim_memory_free(in_attr->fName);
	slim_memory_free(in_attr->fValue);
	slim_memset(in_attr, 0, sizeof(TBrowserLibElementAttribute));
}

slim_int
TBrowserLibElementName_InitByOutlineName(TBrowserLibElementName *self, TPageOutline *in_outline, slim_pix in_outline_pix)
{
	TOutlineItem *outline_item;
	slim_split_ss elementname_ss;

	/* initialize */
	self->fName = slim_nil;

	outline_item = TPageOutline_LockItem(in_outline, in_outline_pix);
	if (TOutlineItem_IsHTMLElement(outline_item)) {
		TOutlineItem_GetHTMLElementInfoX(outline_item, &elementname_ss);
#ifdef SLIM_CONFIG_USE_WML
	} else if (TOutlineItem_IsWMLElement(outline_item)) {
		TOutlineItem_GetWMLElementInfoX(outline_item, &elementname_ss);
#endif
	} else {
		SLIM_DP(("TBrowserLibElementName_InitByOutlineName(): Neither HTML nor WML"));
		TPageOutline_UnlockItem(in_outline, in_outline_pix);
		return SLIM_E_INVAL;
	}
	SLIM_ASSERT(elementname_ss.len > 0);
	if (elementname_ss.len < 0) {
		return SLIM_E_GENERIC;
	}
	TPageOutline_UnlockItem(in_outline, in_outline_pix);
	self->fName = slim_memory_zeroalloc(elementname_ss.len + 1);
	if (slim_nil == self->fName) {
		return SLIM_E_NOMEM;
	}
	slim_memcpy(self->fName, elementname_ss.s, elementname_ss.len);

	return SLIM_E_OK;
}

/** åªç›ÇÃÉtÉHÅ[ÉJÉXÇÃóvëfñºÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param out_attr	óvëfñºèÓïÒÇéÛÇØéÊÇÈTBrowserLibElementNameÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^É^
 * @retval SLIM_E_OK	ê¨å˜
 * @retval è„ãLà»äO	é∏îs
 */
SLIM_API slim_int
TBrowserLib_WindowFocusedElementName(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibElementName *out_elementname)
{
	TBrowserPane *pane;
	slim_pix target;
	TPageOutline *outline;
	slim_int ret;
	slim_pix outline_pix;

	target = TBrowserLib_FocusedTarget(self, in_window, &pane);
	if (slim_pix_nil == target || slim_nil == pane) {
		return SLIM_E_GENERIC;
	}
	outline_pix = TBrowserPane_OutlinePix(pane, target);
	outline = TBrowserPane_PageOutline(pane);
	ret = TBrowserLibElementName_InitByOutlineName(out_elementname, outline, outline_pix);

	return ret;
}

/** ÉtÉHÅ[ÉJÉXëÆê´ÇÃâï˙
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_elementname	âï˙Ç∑ÇÈTBrowserLibElementNameÉIÉuÉWÉFÉNÉgÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void
TBrowserLib_TidyElementName(TBrowserLib *self, TBrowserLibElementName *in_elementname)
{
	slim_memory_free(in_elementname->fName);
	slim_memset(in_elementname, 0, sizeof(TBrowserLibElementName));
}

/** óLå¯Ç»ÉtÉHÅ[ÉJÉXîªíË
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window	ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval != slim_false 	óLå¯Ç»ÉtÉHÅ[ÉJÉX
 * @retval == slim_false 	ÉtÉHÅ[ÉJÉXÇ™ñ≥Ç¢ÅAÇ‹ÇΩÇÕñ≥å¯Ç»ÉtÉHÅ[ÉJÉX
 */
SLIM_API slim_bool
TBrowserLib_WindowHasFocusedTaeget(TBrowserLib *self,TBrowserWindow *in_window)
{
	if(TBrowserLib_FocusedTarget(self,in_window,slim_nil) != slim_pix_nil){
		return slim_true;
	}
	return slim_false;
}

/** îwåiâÊëúÇÃâÊëúèÓïÒÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃÉuÉâÉEÉUÉyÉCÉì
 * @param out_info èÓïÒÇéÛÇØéÊÇÈTBrowserLibImageInfoÉIÉuÉWÉFÉNÉgÇ÷ÇÃÉ|ÉCÉìÉ^
 * @retval SLIM_E_OK ê¨å˜
 * @retval è„ãLà»äO é∏îs
 */
SLIM_API slim_int
TBrowserLib_PaneBGImageInfo(TBrowserLib *self, TBrowserPane *in_pane, TBrowserLibImageInfo *out_info)
{
	TContent content;
	content = TBrowser_PaneBackgroundImageContent(TBrowserLib_Browser(self),in_pane);
	if(TBrowserLib_PaneImageContentInfo(self,in_pane,content,out_info)){
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

slim_bool
TBrowserLib_PaneImageContentInfo(TBrowserLib *self,TBrowserPane* in_pane,TContent in_content,TBrowserLibImageInfo *out_info)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowser *browser;*/
#else
	TBrowser *browser;
#endif
	slim_bool ret;
	slim_pix pix;
	TPageInclusion_Image *incl;
	TPageDepot *depot;

	ret = slim_false;
	slim_memset(out_info, 0, sizeof(TBrowserLibImageInfo));
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TBrowserLib_Browser(self);
#else
	browser = TBrowserLib_Browser(self);
#endif
	if (in_content) {
		out_info->fHTTPHeader = TContent_HTTPHeader(in_content);
		out_info->fDecodeOK = slim_false;
		out_info->fNoSave = slim_false;
		out_info->fURL = URLString_NewUS(TContent_URL(in_content));
		if(TContent_IsDRM(in_content)){
			out_info->fContentType = TContent_OriginalContentType(in_content);
			out_info->fContentLength = TContent_OriginalContentLength(in_content);
			out_info->fCurrentLength = TContent_OriginalCurrentLength(in_content);
			/* DMÇÕì]ëóïsâ¬ */
			if(out_info->fContentType == SLIM_MIME_APPLICATION_VND_OMA_DRM_MESSAGE)
				out_info->fRedistributable = slim_false;
			else
				out_info->fRedistributable = slim_true;
		}
		else{
			out_info->fContentType = TContent_ContentType(in_content);
			out_info->fCurrentLength = TContent_CurrentLength(in_content);
			out_info->fContentLength = TContent_ContentLength(in_content);
			out_info->fRedistributable = TBrowserLib_Function_IsReDistributable(self,in_content);
			/* check image frame validity(image frame is transparent gif and not animated) */
		}
		/* check garbage */
		depot = &in_pane->fPageDepot;
		pix = BrowserLib_FindInclusion(depot, out_info->fURL);
		if (pix != slim_pix_nil) {
			incl = TPageDepot_LockItem(depot, pix);
			if (incl && incl->fFlag & SLIM_IMAGEINC_VALID_IMAGE)
				if ( !(incl->fFlag & SLIM_IMAGEINC_CORRUPT_IMAGE) )
					out_info->fDecodeOK = slim_true;
			TPageDepot_UnlockItem(depot, pix);
		}
		out_info->fNoSave = TBrowserLib_Function_IsImageNoSave(self,in_pane,in_content);
		ret = slim_true;
	}
	return ret;
}

slim_bool
TBrowserLib_DefaultIsImageNoSave(TBrowserLib *self, TBrowserPane *in_pane,TContent in_content)
{
	TString value;
	slim_bool ret = slim_false;
	TString header = TContent_HTTPHeader(in_content);
	if(header){
		if(TBrowserLib_HeaderValue(self,header,SLIM_T(HTTP_HEADER_CACHE_CONTROL),BROWSERLIB_HEADER_FORMAT_STRING,slim_nil,&value) != slim_false){
			ret = TString_IsNoSave(value);
			TString_Delete(value);
		}
	}
	return ret;
}

#ifdef BROWSERLIB_CONFIG_USE_BGSOUND
/** ÉyÉCÉìÇ…ä‹Ç‹ÇÍÇÈBGSoundêîÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃÉuÉâÉEÉUÉyÉCÉì
 * @retval ÉyÉCÉìÇ…ä‹Ç‹ÇÍÇÈBGSoundêî
 */
SLIM_API slim_int 
TBrowserLib_PaneBGSoundNum(TBrowserLib *self,TBrowserPane *in_pane)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TOutlineNodeList *node_list;
	slim_int ret = 0;
	node_list = TBrowser_PaneGetElementsByTagName(browser, in_pane, BROWSERLIB_BGSOUND_STRING, slim_strlen(BROWSERLIB_BGSOUND_STRING));
	if(node_list){
		ret = TOutlineNodeList_Length(node_list);
		TOutlineNodeList_Delete(node_list);
	}
	return ret;
}

/** ÉEÉBÉìÉhÉEÇ…ä‹Ç‹ÇÍÇÈBGSoundêîÇÃéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @retval ÉEÉBÉìÉhÉEÇ…ä‹Ç‹ÇÍÇÈBGSoundêî
 */
SLIM_API slim_int
TBrowserLib_WindowBGSoundNum(TBrowserLib *self,TBrowserWindow *in_window)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	TBrowserPane *root;
	slim_int dir = SLIM_DOWN;
	slim_int sum = 0;

	root = TBrowserWindow_RootPane(in_window);

	if(!root){
		SLIM_ASSERT(slim_false);
		return 0;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while(!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)){
		if( (dir == SLIM_DOWN) && (pane->fContent)){
			sum += TBrowserLib_PaneBGSoundNum(self,pane);
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	return sum;
}

slim_pix
TBrowser_GetBGSoundOutlinePix(TBrowser *self, TBrowserPane *in_pane, slim_pix in_focus_target)
{
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix outline_pix;
	slim_pix prev_item;

	if (!in_focus_target) {
		return slim_pix_nil;
	}

	outline_pix = TPageDepot_FocusTargetOutlinePix(TBrowserPane_PageDepot(in_pane), in_focus_target);
	if (!outline_pix) {
		return slim_pix_nil;
	}

	outline = TBrowserPane_PageOutline(in_pane);

	item = TPageOutline_LockItem(outline, outline_pix);
	if (TOutlineItem_GetHTMLElementInfo(item) != SLIM_TOKEN_HTEL_img) {
		TPageOutline_UnlockItem(outline, outline_pix);
		return slim_pix_nil;
	}

	prev_item = TPageOutline_PrevItem(outline, outline_pix);
	if (!prev_item) {
		return slim_pix_nil;
	}

	item = TPageOutline_LockItem(outline, prev_item);
	if (TOutlineItem_GetHTMLElementInfo(item) != SLIM_TOKEN_HTEL_bgsound) {
		goto error;
	}
	TPageOutline_UnlockItem(outline, prev_item);

	return prev_item;

error:
	TPageOutline_UnlockItem(outline, prev_item);

	return slim_pix_nil;
}

slim_int
TString_GetBGSoundLoopValue(TString in_value)
{
	slim_int loop = BROWSERLIB_BGSOUND_LOOP_DEFAULT_VALUE;
	slim_char *s = TString_Locate(in_value);
	slim_int length = TString_Length(in_value);
	if (slim_ss_istreq_cs(s, length, SLIM_T(BROWSERLIB_BGSOUND_LOOP_ATTR_INFINITE_STRING)) == slim_false) {
		/* "INFINITE"à»äOÇ™éwíËÇ≥ÇÍÇΩèÍçá */
		loop = slim_ss_atoi(s, length, slim_nil, slim_nil);
	}
	else{
		/* INFINITE */
		loop = BROWSERLIB_BGSOUND_LOOP_INFINITE_VALUE;
	}
	TString_Unlocate(in_value);
	return loop;
}

slim_int
TString_GetBGSoundVoluneValue(TString in_value)
{
	slim_int volume = BROWSERLIB_BGSOUND_VOLUME_DEFAULT_VALUE;
	slim_char *s = TString_Locate(in_value);
	slim_int length = TString_Length(in_value);
	volume = slim_ss_atoi(s, length, slim_nil, slim_nil);
	TString_Unlocate(in_value);
	return volume;
}

slim_int
TString_GetBGSoundBalanceValue(TString in_value)
{
	slim_int Balance = BROWSERLIB_BGSOUND_BALANCE_DEFAULT_VALUE;
	slim_char *s = TString_Locate(in_value);
	slim_int length = TString_Length(in_value);
	Balance = slim_ss_atoi(s, length, slim_nil, slim_nil);
	TString_Unlocate(in_value);
	return Balance;
}

slim_bool
TBrowserLib_SetBGSoundInfo(TBrowserLib *self,TBrowserPane *in_pane, slim_pix in_outlinepix, TBrowserLibBGSoundInfo *outinfo,TContent in_content)
{
	TString hed,value;
	TURLString url;
	TBrowser *browser = TBrowserLib_Browser(self);
	slim_bool ret = slim_true;

	slim_memset(outinfo,0,sizeof(TBrowserLibBGSoundInfo));

	outinfo->fContent = TContent_Content(in_content);
	outinfo->fLength = TContent_ContentLength(in_content);
	outinfo->fIsComplete = TContent_IsComplete(in_content);

	hed = TContent_HTTPHeader(in_content);
	if(hed){
		outinfo->fHTTPHeader = slim_memory_zeroalloc(TString_Length(hed)+1);
		if(outinfo->fHTTPHeader){
			outinfo->fHTTPHeader = slim_memcpy(outinfo->fHTTPHeader,TString_Lock(hed),TString_Length(hed));
			TString_Unlock(hed);
		}
	}
	else{
		ret = slim_false;
	}
	
	url = TContent_URL(in_content);
	outinfo->fURL = slim_memory_zeroalloc(TURLString_Length(url)+1);
	if(outinfo->fURL){
		outinfo->fURL = slim_memcpy(outinfo->fURL,TURLString_Lock(url),TURLString_Length(url));
		TURLString_Unlock(url);
	}
	else{
		ret = slim_false;
	}

	outinfo->fMimeType = TContent_ContentType(in_content);
	
	/*loop*/
	TBrowser_PaneElementAttrValToStringByOutline(browser,in_pane,in_outlinepix,BROWSERLIB_BGSOUND_LOOP_STRING,slim_strlen(BROWSERLIB_BGSOUND_LOOP_STRING),&value);
	if(value){
		outinfo->fLoop = TString_GetBGSoundLoopValue(value);
		TString_Delete(value);
	}
	else{
		outinfo->fLoop = BROWSERLIB_BGSOUND_LOOP_DEFAULT_VALUE;
	}

	/* BALANCE */
	TBrowser_PaneElementAttrValToStringByOutline(browser,in_pane,in_outlinepix,BROWSERLIB_BGSOUND_BALANCE_STRING,slim_strlen(BROWSERLIB_BGSOUND_BALANCE_STRING),&value);
	if(value){
		outinfo->fBalance = TString_GetBGSoundBalanceValue(value);
		TString_Delete(value);
	}
	else{
		outinfo->fBalance = BROWSERLIB_BGSOUND_BALANCE_DEFAULT_VALUE;
	}
	
	/* volume */
	TBrowser_PaneElementAttrValToStringByOutline(browser,in_pane,in_outlinepix,BROWSERLIB_BGSOUND_VOLUME_STRING,slim_strlen(BROWSERLIB_BGSOUND_VOLUME_STRING),&value);
	if(value){
		outinfo->fVolume = TString_GetBGSoundVoluneValue(value);
		TString_Delete(value);
	}
	else{
		outinfo->fVolume = BROWSERLIB_BGSOUND_VOLUME_DEFAULT_VALUE;
	}

	/* no-save */
	if(outinfo->fHTTPHeader){
		if(TBrowserLib_HeaderValue(self,hed,SLIM_T(HTTP_HEADER_CACHE_CONTROL),BROWSERLIB_HEADER_FORMAT_STRING,slim_nil,&value)){
			outinfo->fNoSave = TString_IsNoSave(value);
			TString_Delete(value);
		}
	}
	if(!ret){
		TBrowserLib_TidyBGSoundInfo(self,outinfo);
	}
	return ret;
}

/** ÉyÉCÉìÇ…ä‹Ç‹ÇÍÇÈBGSoundÇÃèÓïÒéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_pane ëŒè€ÇÃÉuÉâÉEÉUÉyÉCÉì
 * @param in_nth éÊìæÇ∑ÇÈnî‘ñ⁄ÇÃBGSound
 * @param outinfo èÓïÒÇéÛÇØéÊÇÈTBrowserLibBGSoundInfoÇÃÉ|ÉCÉìÉ^
 * @retval slim_false é∏îs
 * @retval !slim_false ê¨å˜
 */
SLIM_API slim_bool
TBrowserLib_PaneBGSoundInfo(TBrowserLib *self,TBrowserPane *in_pane,slim_int in_nth,TBrowserLibBGSoundInfo *outinfo)
{
	TBrowser *browser = TBrowserLib_Browser(self);
	TOutlineNodeList *node_list;
	slim_pix node;
	TContent content;
	slim_bool ret = slim_false;

	if(in_nth < 0){
		return slim_false;
	}

	node_list = TBrowser_PaneGetElementsByTagName(browser, in_pane, BROWSERLIB_BGSOUND_STRING, slim_strlen(BROWSERLIB_BGSOUND_STRING));
	if(node_list){
		node = TOutlineNodeList_NthNode(node_list, in_nth);
		if(node){
			content = TBrowser_PaneGetBGSoundContent(browser, in_pane, node);
			if(content){
				ret = TBrowserLib_SetBGSoundInfo(self,in_pane,node,outinfo,content);
			}
		}
		TOutlineNodeList_Delete(node_list);
	}
	return ret;
}

/** ÉEÉBÉìÉhÉEÇ…ä‹Ç‹ÇÍÇÈBGSoundÇÃèÓïÒéÊìæ
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_window ëŒè€ÇÃÉuÉâÉEÉUÉEÉBÉìÉhÉE
 * @param in_nth éÊìæÇ∑ÇÈnî‘ñ⁄ÇÃBGSound
 * @param outinfo èÓïÒÇéÛÇØéÊÇÈTBrowserLibBGSoundInfoÇÃÉ|ÉCÉìÉ^
 * @retval slim_false é∏îs
 * @retval !slim_false ê¨å˜
 */
SLIM_API slim_bool
TBrowserLib_WindowBGSoundInfo(TBrowserLib *self,TBrowserWindow *in_window,slim_int in_nth,TBrowserLibBGSoundInfo *outinfo)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	TBrowserPane *root;
	slim_int dir = SLIM_DOWN;
	slim_int sum = 0;
	slim_int psum = 0;
	slim_int nth;
	slim_bool ret = slim_false;
	root = TBrowserWindow_RootPane(in_window);

	if(!root){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while(!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)){
		if( (dir == SLIM_DOWN) && (pane->fContent)){
			sum += TBrowserLib_PaneBGSoundNum(self,pane);
			if(sum >= in_nth){
				nth = in_nth - psum;
				ret = TBrowserLib_PaneBGSoundInfo(self,pane,nth,outinfo);
				break;
			}
			psum = sum;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	return ret;
}

/** TBrowserLibBGSoundInfoÇÃâï˙
 * @param self ÉuÉâÉEÉUÉâÉCÉuÉâÉäÇÃÉCÉìÉXÉ^ÉìÉX
 * @param in_info âï˙Ç∑ÇÈTBrowserLibBGSoundInfoÇÃÉ|ÉCÉìÉ^
 */
SLIM_API void
TBrowserLib_TidyBGSoundInfo(TBrowserLib *self,TBrowserLibBGSoundInfo *in_info)
{
	if(in_info->fHTTPHeader){
		slim_memory_free(in_info->fHTTPHeader);
	}
	if(in_info->fURL){
		slim_memory_free(in_info->fURL);
	}
	slim_memset(in_info,0,sizeof(TBrowserLibBGSoundInfo));
}
#endif

SLIM_API slim_int 
TBrowserLib_CheckMemoryError(TBrowserLib *self)
{
	slim_int num, no;
	TBrowserCommand peek_cmd;
	slim_int ret = 0;
	TBrowser *browser = TBrowserLib_Browser(self);

	num = TBrowser_CommandNum(browser);
	for (no=num-1;no>=0;no--) {
		if (!TBrowser_CommandPeek(browser, no, &peek_cmd)){
			continue;
		}
		if (peek_cmd.fCommandID != SLIM_BRCOMMAND_NOTIFY_ERROR) {
			continue;
		}
		switch(peek_cmd.u.Error.fErrorCode){
			case SLIM_BROWSER_ERROR_NOMEMORY:
				ret |= BROWSERLIB_ERROR_NOMEMORY;
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_IMAGE:
				ret |= BROWSERLIB_ERROR_NOMEMORY_IMAGE;
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_AWS:
				ret |= BROWSERLIB_ERROR_NOMEMORY_AWS;
				break;
			default:
				break;
		}
	}
	return ret;
}

slim_bool
TBrowserLib_WindowIsContentPageSave(TBrowserLib *self, TBrowserWindow *in_window)
{
	if(SLIM_BRWIN_SAVEDPAGETYPE_NONE != TBrowser_WindowSavedPageType(TBrowserLib_Browser(self), in_window)){
		return slim_true;
	}
	return slim_false;
}

TString
TBrowserLib_PaneMakeTitle(TBrowserLib *self, TBrowserPane *in_pane)
{
	if (!in_pane || !in_pane->fTitle)
		return slim_nil;
	return String_NewTS(in_pane->fTitle);
}

SLIM_API slim_int
TBrowserLib_WindowSavedPageType(TBrowserLib *self, TBrowserWindow *in_window)
{
	if(!in_window)
		return SLIM_BRWIN_SAVEDPAGETYPE_NONE;
	return TBrowserLib_PaneSavedPageType(self,in_window->fRootPane);
}

slim_int
TBrowserLib_PaneSavedPageType(TBrowserLib *self, TBrowserPane *in_pane)
{
	TContent cont;
	if(!in_pane)
		return SLIM_BRWIN_SAVEDPAGETYPE_NONE;
	cont = in_pane->fContent;
	if(!cont || !TContent_CheckMultiContentClassID(cont, SLIM_MULTICONT_CLSID_PAGESAVE))
		return SLIM_BRWIN_SAVEDPAGETYPE_NONE;

	if(TContent_By(cont) & (SLIM_CONTENT_BY_HISTORYBACK | SLIM_CONTENT_BY_HISTORYFORW))
		return SLIM_BRWIN_SAVEDPAGETYPE_ON_HISTORY;
	return SLIM_BRWIN_SAVEDPAGETYPE_LOADED;
}

slim_bool
TBrowserLib_PaneIsContentPageSave(TBrowserLib *self, TBrowserPane *in_pane)
{
	slim_int ret = TBrowserLib_PaneSavedPageType(self,in_pane);
	if( ret == SLIM_BRWIN_SAVEDPAGETYPE_LOADED ||
		ret == SLIM_BRWIN_SAVEDPAGETYPE_ON_HISTORY){
		return slim_true;
	}
	return slim_false;
}

TBrowserLib* 
TBrowser_BrowserLib(TBrowser *self)
{
	slim_pix pix;
	TBrowserLib* lib = slim_nil;
	TBrowserLib_LocalParam *param;
	pix = TBrowser_FindLocalParam(self, BROWSERLIB_BRLCPRM_BROWSER);
	if(pix){
		param = (TBrowserLib_LocalParam *)TBrowser_LockLocalParam(self, pix);
		lib = param->fBrowserLib;
		TBrowser_UnlockLocalParam(self, pix);
	}
	return lib;
}

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
slim_bool
TBrowserLib_CallUIEventHandlerAppHandler(TBrowserLib* self,TUIEventHandler *in_handler,TUIEvent *in_event)
{
	slim_bool notify_app, ret = slim_false;

	if (self->fAppEventFilterProc[in_event->fEventType] &&
		self->fAppEventHandleProc[in_event->fEventType])
		notify_app = (*self->fAppEventFilterProc[in_event->fEventType])(in_handler, in_event);
	else
		notify_app = slim_false;
	if (notify_app)
		ret = !((*self->fAppEventHandleProc[in_event->fEventType])(in_handler, in_event));
	return ret;
}

slim_bool
TBrowserLib_HandleKeyDownEvent(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	TBrowserLib* self = TBrowser_BrowserLib(TUIEvent_Browser(in_event));
	slim_int key = TUIEvent_KeyCode(in_event);
	slim_int keychar = TUIEvent_KeyChar(in_event);
	TBrowserPane *pane = TUIEvent_BrowserPane(in_event);
	/* êÊÇ…ê›íËÇµÇƒÇ†Ç¡ÇΩÉRÅ[ÉãÉoÉbÉNÇåƒÇ—èoÇ∑ */
	if(TBrowserLib_CallUIEventHandlerAppHandler(self,in_handler,in_event)){
		return slim_false;
	}
	return TBrowserLib_Function_KeyPress(self,pane,key,keychar,TUIEvent_Modifier(in_event));
}

slim_bool
TBrowserLib_HandleKeyUpEvent(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	TBrowserLib* self = TBrowser_BrowserLib(TUIEvent_Browser(in_event));
	slim_int key = TUIEvent_KeyCode(in_event);
	slim_int keychar = TUIEvent_KeyChar(in_event);
	TBrowserPane *pane = TUIEvent_BrowserPane(in_event);
	/* êÊÇ…ê›íËÇµÇƒÇ†Ç¡ÇΩÉRÅ[ÉãÉoÉbÉNÇåƒÇ—èoÇ∑ */
	if(TBrowserLib_CallUIEventHandlerAppHandler(self,in_handler,in_event)){
		return slim_false;
	}
	return TBrowserLib_Function_KeyRelease(self,pane,key,keychar,TUIEvent_Modifier(in_event));
}

slim_bool
TBrowserLib_HandleKeyCharEvent(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	TBrowserLib* self = TBrowser_BrowserLib(TUIEvent_Browser(in_event));
	slim_int key = TUIEvent_KeyCode(in_event);
	slim_int keychar = TUIEvent_KeyChar(in_event);
	TBrowserPane *pane = TUIEvent_BrowserPane(in_event);

	/* êÊÇ…ê›íËÇµÇƒÇ†Ç¡ÇΩÉRÅ[ÉãÉoÉbÉNÇåƒÇ—èoÇ∑ */
	if(TBrowserLib_CallUIEventHandlerAppHandler(self,in_handler,in_event)){
		return slim_false;
	}
	return TBrowserLib_Function_KeyChar(self,pane,key,keychar,TUIEvent_Modifier(in_event));
}

void TBrowserLib_DefaultUIEventHandlerInitialize(TBrowserLib *self, TUIEventHandler *in_handler)
{
	TUIEventHandler_RegisterDefaultAppHandler(in_handler, SLIM_NF_BRUIEV_KEYDOWN, SLIM_NF_BRUIEV_FILTER_APP_DEFAULT, TBrowserLib_HandleKeyDownEvent);
	TUIEventHandler_RegisterDefaultAppHandler(in_handler, SLIM_NF_BRUIEV_KEYUP, SLIM_NF_BRUIEV_FILTER_APP_DEFAULT, TBrowserLib_HandleKeyUpEvent);
	TUIEventHandler_RegisterDefaultAppHandler(in_handler, SLIM_NF_BRUIEV_KEYCHAR, SLIM_NF_BRUIEV_FILTER_APP_DEFAULT, TBrowserLib_HandleKeyCharEvent);
}

SLIM_API void
TBrowserLib_SetUIEventHandler(TBrowserLib *self, TUIEventHandler *in_handler)
{
	self->fUIEventHandler = in_handler;
	slim_memcpy(&self->fAppEventFilterProc,in_handler->fAppDefaultEventFilterProc,(sizeof(UIEventHandler_FilterProc) * SLIM_NF_BRUIEV_EVENTS));
	slim_memcpy(&self->fAppEventHandleProc,in_handler->fAppDefaultEventHandleProc,(sizeof(UIEventHandler_HandleProc) * SLIM_NF_BRUIEV_EVENTS));
	TBrowserLib_Function_UIEventHandlerInitialize(self,in_handler);
}
#endif

/** Get Pane viewport rect
 * @param self TBrowserLib object
 * @param in_pane TBrowserPane object
 * @param out_rect pointer to TRect object for receiving viewport rect.
 * @retval !=slim_false succeeded
 * @retval ==slim_false some error
 */
SLIM_API slim_bool
TBrowserLib_PaneViewRect(TBrowserLib *self, TBrowserPane *in_pane, TRect *out_rect)
{
	TPageLayout *layout;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_pane != slim_nil);
	SLIM_ASSERT(out_rect != slim_nil);
	if (self == slim_nil || in_pane == slim_nil || out_rect == slim_nil)
		return slim_false;

	layout = &in_pane->fPageLayout;
	TRect_SetXYWH(out_rect, layout->fDisplayLeft, layout->fDisplayTop, TPageLayout_ContentWidth(layout), TPageLayout_ContentHeight(layout));

	return slim_true;
}

/** Scrolls pane (by specifying coordinates)
 * @param self TBrowserLib object
 * @param in_pane TBrowserPane object
 * @param in_x x absolute coordinate after scrolling (document coordinate system of entire content)
 * @param in_y y absolute coordinate after scrolling (document coordinate system of entire content)
 * @retval !=slim_false succeeded
 * @retval ==slim_false some error
 */
SLIM_API slim_bool
TBrowserLib_PaneScrollTo(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y)
{
	TBrowser_PaneScrollTo(TBrowserLib_Browser(self), in_pane, in_x, in_y);
	return slim_true;
}

/** Scrolls pane (by specifying movement distance)
 * @param self TBrowserLib object
 * @param in_pane TBrowserPane object
 * @param in_dx Scroll distance in x direction (pixels)
 * @param in_dy Scroll distance in y direction (pixels)
 * @retval !=slim_false succeeded
 * @retval ==slim_false some error
 */
SLIM_API slim_bool
TBrowserLib_PaneScrollBy(TBrowserLib *self, TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy)
{
	TBrowser_PaneScrollBy(TBrowserLib_Browser(self), in_pane, in_dx, in_dy);
	return slim_true;
}

/** Get Pane document rect
 * @param self TBrowserLib object
 * @param in_pane TBrowserPane object
 * @param out_rect pointer to TRect object for receiving viewport rect.
 * @retval !=slim_false succeeded
 * @retval ==slim_false some error
 */
SLIM_API slim_bool
TBrowserLib_PaneDocumentRect(TBrowserLib *self, TBrowserPane *in_pane, TRect *out_rect)
{
	TPageLayout *layout;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_pane != slim_nil);
	SLIM_ASSERT(out_rect != slim_nil);
	if (self == slim_nil || in_pane == slim_nil || out_rect == slim_nil)
		return slim_false;

	if (TBrowserPane_IsFrameSet(in_pane)) {
		layout = &in_pane->fPageLayout;
		TRect_SetXYWH(out_rect, 0, 0, layout->fViewPortWidth, layout->fViewPortHeight);
	} else {
		layout = &in_pane->fPageLayout;
		TRect_SetXYWH(out_rect, 0, 0, layout->fDocumentWidth, layout->fDocumentHeight);
	}

	return slim_true;
}

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
enum {
	BROWSERLIB_PAGETHUMBNAIL_STATE_START = 0,
	BROWSERLIB_PAGETHUMBNAIL_STATE_CREATING,
	BROWSERLIB_PAGETHUMBNAIL_STATE_COPYING,
	BROWSERLIB_PAGETHUMBNAIL_STATE_DONE
};

static slim_int
TBrowserLib_PageThumbnailCopyPixelMap(TBrowserLib *self, TBrowserLibPageThumbnail *in_pagethumbnail, TOffScreenCookie *in_cookie)
{
	slim_int lines, offset, pixelbytes, rowbytes;
	slim_int y;
	slim_byte *dst;
	slim_byte *pixel;

	switch(in_cookie->fColorType) {
	case SLIM_WWWPIXMAP_RGB32:
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_RGB16:
		pixelbytes = in_pagethumbnail->fPixelMap.fPixelMapClass->fBytesPerPixel;
		rowbytes = in_pagethumbnail->fPixelMap.fRowBytes;
		y = 0;
		dst = TWWWPixelMap_LockPixel(&in_pagethumbnail->fPixelMap, slim_nil, slim_nil);
		while ((pixel = (slim_byte *)TOffScreenCookie_GetNextBlock(in_cookie, &lines, &offset)) != slim_nil){
			while (lines--){
				slim_memcpy(dst, pixel, offset * pixelbytes);
				y++;
				pixel = pixel + (offset * pixelbytes);
				dst += rowbytes;
			}
		}
		TWWWPixelMap_UnlockPixel(&in_pagethumbnail->fPixelMap);
		return SLIM_E_OK;
	default:
		return SLIM_E_GENERIC;
	}
}

/** Start creating PageThumbnail image
 * @param self TBrowserLib object
 * @param in_window TBrowserWindow object
 * @param in_width width of image
 * @param in_height height of image
 * @param in_whole_image
 * @retval SLIM_E_OK succeeded
 * @retval SLIM_E_NOMEM memory error
 * @retval SLIM_E_GENERIC other error
 * @note If this API returns SLIM_E_OK status, caller must call TidyPageThumbnail when they get things done.
 */
SLIM_API slim_int
TBrowserLib_CreatePageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_width, slim_int in_height, slim_bool in_whole_image)
{
	TBrowserLibPageThumbnail *pagethumbnail;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	if (self == slim_nil || in_window == slim_nil)
		return SLIM_E_GENERIC;
	if (self->fPageThumbnail)
		return SLIM_E_GENERIC;
	self->fPageThumbnail = pagethumbnail = slim_memory_alloc(sizeof(TBrowserLibPageThumbnail));
	if (pagethumbnail == slim_nil)
		return SLIM_E_NOMEM;
	pagethumbnail->fState = BROWSERLIB_PAGETHUMBNAIL_STATE_START;
	pagethumbnail->fWidth = in_width;
	pagethumbnail->fHeight = in_height;
	pagethumbnail->fWholeImage = in_whole_image;
	pagethumbnail->fWindow = in_window;
	pagethumbnail->fPixelMapInitialized = slim_false;
	pagethumbnail->fOffscreen = slim_nil;

	self->fIsCreatingPageThumbnail = slim_true;
	return SLIM_E_OK;
}

/** Build PageThumbnail image progressivly
 * @param self TBrowserLib object
 * @param in_window TBrowserWindow object
 * @retval SLIM_E_OK succeeded
 * @retval SLIM_E_WOULDBLOCK still creating
 * @retval SLIM_E_NOMEM memory error
 * @retval SLIM_E_GENERIC other error
 */
SLIM_API slim_int
TBrowserLib_PageThumbnailProgress(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowser *browser;
	TBrowserLibPageThumbnail *pagethumbnail;
	TBrowserWindow *bw;
	TBrowserPane *target_pane;
	TAWSDrawContext dc;
	TPWSContext *ctx;
	TRect r, old_view;
	TOffScreenCookie cookie;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	if (self == slim_nil || in_window == slim_nil)
		return SLIM_E_GENERIC;
	if (self->fPageThumbnail == slim_nil || self->fPageThumbnail->fWindow != in_window)
		return SLIM_E_GENERIC;

	TRect_Offset0(&old_view);
	browser = TBrowserLib_Browser(self);
	pagethumbnail = self->fPageThumbnail;
	bw = pagethumbnail->fWindow;
	ctx = TBrowserWindow_GetPWSContext(bw);
	target_pane = TBrowserWindow_SelectedPane(in_window);
	if (slim_nil == target_pane) {
		target_pane = TBrowserWindow_RootPane(pagethumbnail->fWindow);
	}
	switch(pagethumbnail->fState) {
	case BROWSERLIB_PAGETHUMBNAIL_STATE_START:
		pagethumbnail->fPixelMapInitialized = slim_true;
		TWWWPixelMap_Initialize(&pagethumbnail->fPixelMap, &browser->fPageDepotClass.fWWWPixelMapClassPool); /* Initialize never fails */
		pagethumbnail->fOffscreen = TPWSContext_NewOffScreen(ctx, pagethumbnail->fWidth, pagethumbnail->fHeight);
		if (pagethumbnail->fOffscreen == slim_nil) {
			pagethumbnail->fPixelMapInitialized = slim_false;
			TWWWPixelMap_Finalize(&pagethumbnail->fPixelMap);
			return SLIM_E_NOMEM;
		}
		if (pagethumbnail->fWholeImage) {
			TBrowserLib_PaneDocumentRect(self, target_pane, &r);
			TPWSOffScreen_SetVirtualSize(pagethumbnail->fOffscreen, r.fWidth, r.fHeight);
		} else {
			TBrowserLib_PaneViewRect(self, target_pane, &r);
			TRect_Offset0(&r);
			TPWSOffScreen_SetVirtualSize(pagethumbnail->fOffscreen, r.fWidth, r.fHeight);
		}
		TPWSOffScreen_Clear(pagethumbnail->fOffscreen, SLIM_COLOR_TRANSPARENT);
		pagethumbnail->fState = BROWSERLIB_PAGETHUMBNAIL_STATE_CREATING;
		return SLIM_E_WOULDBLOCK;
	case BROWSERLIB_PAGETHUMBNAIL_STATE_CREATING:
		/* TODO banding in WholeImage mode */
		TPWSOffScreen_SetExclusive(pagethumbnail->fOffscreen, slim_true);
		TPWSOffScreen_Start(pagethumbnail->fOffscreen);
		TBrowserLib_PaneViewRect(self, target_pane, &r);
		if (pagethumbnail->fWholeImage) {
			TRect_SetRect(&old_view, &r);
			TBrowserLib_PaneDocumentRect(self, target_pane, &r);
			TPageLayout_ScrollToX(&target_pane->fPageLayout, 0, 0, slim_false);
			TPWSContext_SetVirtualVisibleRect(ctx, &r);
		} else {
			TRect_Offset0(&r);
		}

		dc = (*self->fGetPageThumbnailDrawContextProc)(TBrowserPane_AWSPane(target_pane), &r);
		PWSSetClipRect(TBrowserPane_AWSPane(target_pane), dc, &r);
		TBrowser_PanePaintByOriginalCoordinate(browser, target_pane, dc, &r);
		(*self->fReleasePageThumbnailDrawContextProc)(TBrowserPane_AWSPane(target_pane), dc);
		TPWSOffScreen_Stop(pagethumbnail->fOffscreen);
		if (pagethumbnail->fWholeImage) {
			TPWSContext_UnsetVirtualVisibleRect(ctx);
			TPageLayout_ScrollToX(&target_pane->fPageLayout, old_view.fX, old_view.fY, slim_false);
		}
		TPWSOffScreen_SetExclusive(pagethumbnail->fOffscreen, slim_false);
		pagethumbnail->fState = BROWSERLIB_PAGETHUMBNAIL_STATE_COPYING;
		/* fall thru */
	case BROWSERLIB_PAGETHUMBNAIL_STATE_COPYING:
		/* copy from offscreen */
		TRect_SetXYWH(&r, 0, 0, pagethumbnail->fWidth, pagethumbnail->fHeight);
		TPWSOffScreen_LockAll(pagethumbnail->fOffscreen, &cookie);
		/* alloc pixelmap */
		TWWWPixelMap_SetType(&pagethumbnail->fPixelMap, cookie.fColorType);
		TWWWPixelMap_SetSize(&pagethumbnail->fPixelMap, pagethumbnail->fWidth, pagethumbnail->fHeight);
		pagethumbnail->fPixelMap.fValidLines = pagethumbnail->fHeight;
		if (!TWWWPixelMap_AllocPixels(&pagethumbnail->fPixelMap)) {
			TPWSOffScreen_UnlockAll(pagethumbnail->fOffscreen, &cookie);
			TWWWPixelMap_Finalize(&pagethumbnail->fPixelMap);
			return SLIM_E_NOMEM;
		}
		TBrowserLib_PageThumbnailCopyPixelMap(self, pagethumbnail, &cookie);
		TPWSOffScreen_UnlockAll(pagethumbnail->fOffscreen, &cookie);
		pagethumbnail->fState = BROWSERLIB_PAGETHUMBNAIL_STATE_DONE;
		/* fall thru */
	case BROWSERLIB_PAGETHUMBNAIL_STATE_DONE:
		TPWSOffScreen_Delete(pagethumbnail->fOffscreen);
		pagethumbnail->fOffscreen = slim_nil;
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

/** Get PageThumbnail image
 * @param self TBrowserLib object
 * @param in_window TBrowserWindow object
 * @param out_pixmap pointer to the pointer of TWWWPixelMap
 * @retval SLIM_E_OK succeeded
 * @retval SLIM_E_NOMEM memory error
 * @retval SLIM_E_GENERIC other error
 */
SLIM_API slim_int
TBrowserLib_GetPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, TWWWPixelMap **out_pixmap)
{
	TBrowserLibPageThumbnail *pagethumbnail;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	if (self == slim_nil || in_window == slim_nil)
		return SLIM_E_GENERIC;
	if (self->fPageThumbnail == slim_nil || self->fPageThumbnail->fWindow != in_window)
		return SLIM_E_GENERIC;
	SLIM_ASSERT(out_pixmap != slim_nil);
	if (out_pixmap == slim_nil)
		return SLIM_E_GENERIC;
	pagethumbnail = self->fPageThumbnail;
	if (pagethumbnail == slim_nil)
		return SLIM_E_GENERIC;
	if (pagethumbnail->fState == BROWSERLIB_PAGETHUMBNAIL_STATE_DONE) {
		*out_pixmap = &pagethumbnail->fPixelMap;
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

/** Tidy PageThumbnail image
 * @param self TBrowserLib object
 * @param in_window TBrowserWindow object
 * @retval none
 */
SLIM_API void
TBrowserLib_TidyPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window)
{
	TRect rect;
	slim_int width, height;
	TBrowserPane *rootpane;
	TBrowserLibPageThumbnail *pagethumbnail;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	if (self == slim_nil || in_window == slim_nil)
		return;
	if (self->fPageThumbnail == slim_nil || self->fPageThumbnail->fWindow != in_window)
		return;
	pagethumbnail = self->fPageThumbnail;
	if (pagethumbnail) {
		if (pagethumbnail->fPixelMapInitialized)
			TWWWPixelMap_Finalize(&pagethumbnail->fPixelMap);
		if (pagethumbnail->fOffscreen != slim_nil)
			TPWSOffScreen_Delete(pagethumbnail->fOffscreen);
		slim_memory_free(pagethumbnail);
	}
	self->fPageThumbnail = slim_nil;
	self->fIsCreatingPageThumbnail = slim_false;

	/* Adjust position of InlineTextInput */
	rootpane = TBrowserWindow_RootPane(in_window);
	TBrowserPane_AWSGetPaneGeometry(rootpane, &width, &height);
	TRect_SetXYWH(&rect, 0, 0, width, height);
	PWSInvalRect(TBrowserPane_AWSPane(rootpane), &rect);
	PWSUpdatePane(TBrowserPane_AWSPane(rootpane));
	return;
}
#endif /* BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */

#ifdef BROWSERLIB_CONFIG_USE_JAD
SLIM_API TJAMAttrsInfo *
TBrowserLib_JAMAttrsInfo(TBrowserLib *self)
{
	return &self->fJAMAttrsInfo;
}

SLIM_API void
TBrowserLib_SetNotifyJAMAttrsInfoProc(TBrowserLib *self, TBrowserLib_NotifyJAMAttrsInfoProc in_proc)
{
	SLIM_ASSERT(self != slim_nil);
	self->fNotifyJAMAttrsInfoProc = in_proc;
}
#endif

/**
 * Creates a new browser window in response to TBrowserLibRequestOpenWindow.
 *
 * @param self is a pointer to the browser library object.
 * @param[in] in_request is a pointer to the TBrowserLibRequestOpenWindow structure.
 * @param[out] out_pane is a pointer to a pointer to a browser pane object to be created.
 *
 * @retval !=slim_nil Created browser window object.
 * @retval ==slim_nil Fail to create.
 */
SLIM_API TBrowserWindow *
TBrowserLib_PaneNewWindow(TBrowserLib *self, TBrowserLibRequestOpenWindow *in_request, TBrowserPane **out_pane)
{
	TFixedString target_name;
	TFixedString feature;
	TBrowserPane *pane;
	TBrowserWindow *window;

	target_name = slim_nil;
	feature = slim_nil;
	pane = slim_nil;
	window = slim_nil;

	if (in_request->fTargetname != slim_nil) {
		target_name = FixedString_NewCS(in_request->fTargetname);
		if (target_name == slim_nil) {
			goto end;
		}
	}

	if (in_request->fFeature != slim_nil) {
		feature = FixedString_NewCS(in_request->fFeature);
		if (feature == slim_nil) {
			goto end;
		}
	}

	pane = TBrowserPane_NewWindow(in_request->fSrcpane, target_name, feature, in_request->fBy);
	if (pane != slim_nil) {
		window = TBrowserPane_BrowserWindow(pane);
	}

end:
	if (target_name != slim_nil) {
		TFixedString_Delete(target_name);
	}
	if (feature != slim_nil) {
		TFixedString_Delete(feature);
	}

	if (out_pane != slim_nil) {
		*out_pane = pane;
	}

	return window;
}

SLIM_API void 
TBrowserLib_WindowAbortScript(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowser_WindowAbortScript(TBrowserLib_Browser(self),in_window);
}


SLIM_API void 
TBrowserLib_SetPageSaveListCallBacks(TBrowserLib *self,TBrowserLib_PageSaveFeedProc in_feedproc,TBrowserLib_PageSaveFeedEndProc in_feedendproc)
{
	self->fFeedProc = in_feedproc;
	self->fFeedEndProc = in_feedendproc;
}

SLIM_API slim_int
TBrowserLib_WindowPageLoadByID(TBrowserLib *self, TBrowserWindow *in_window, slim_opaque in_id)
{
	if(!self->fFeedProc || !self->fFeedEndProc)
		return SLIM_E_NOTFOUND;
	if(TBrowser_WindowReadSavedPageByID(TBrowserLib_Browser(self),in_window,in_id)){
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

slim_bool 
TSavedPageDataFeeder_IsThereProc(TSavedPageDataFeeder *self, TSavedPageDataID in_id)
{
	/* ÉqÉXÉgÉäÇ©ÇÁåƒÇŒÇÍÇ»Ç¢Ç±Ç∆Ç‡óLÇÈÇÃÇ≈èÌÇ… slim_trueÇï‘Ç∑*/
	/* ë∂ç›ämîFÇÕFeed ProcÇ≈ë„ópÇ≈Ç´ÇÈ*/
	return slim_true;
}

slim_int
TSavedPageDataFeeder_FeedProc(TSavedPageDataFeeder *self, TSavedPageDataID in_id, TBrowserPageSaveInfo *inout_info)
{
	TBrowserLib* lib = (TBrowserLib*)self->fUserData;
	slim_byte* outbuf = slim_nil;
	slim_int out_len = 0;
	slim_int ret = SLIM_E_OK;
	slim_int deseri_ret = SLIM_E_GENERIC;
	slim_int offset = 0;
	slim_int len = 0;
	if(inout_info->fUserData){
		len = (slim_int)inout_info->fUserData;
	}
	while(ret == SLIM_E_OK || ret == SLIM_E_WOULDBLOCK){
		if(!(deseri_ret > SLIM_E_OK)){
			ret = lib->fFeedProc(lib,in_id,len,&outbuf,&out_len);
			len += out_len;
		}
		/* SLIM_E_WOULDBLOCK Ç≈Ç‡ÉfÅ[É^Ç™ê›íËÇ≥ÇÍÇƒÇ¢ÇÍÇŒÉfÉVÉäÉAÉâÉCÉYÇ∑ÇÈ */
		if(ret == SLIM_E_OK || ret == SLIM_E_WOULDBLOCK){
			deseri_ret = TBrowserPageSaveInfo_Deserialize(inout_info,SLIM_PAGESAVE_FORMAT_SLIM,(outbuf+offset),(out_len-offset));
			if(deseri_ret == SLIM_E_OK){
				/*ê≥èÌèIóπ*/
				lib->fFeedEndProc(lib,in_id,deseri_ret);
				break;
			}
			else if(deseri_ret > 0){
				/* deseri_retï™ì«Ç›çûÇÒÇæÇÃÇ≈ ÉIÉtÉZÉbÉg*/
				offset += deseri_ret;
			}
			else{
				if(deseri_ret != SLIM_E_WOULDBLOCK){
					/*SLIM_E_WOULDBLOCKà»äOÇ»ÇÁèIóπ*/
					lib->fFeedEndProc(lib,in_id,deseri_ret);
					ret = deseri_ret;
					break;
				}
				else if(ret == SLIM_E_WOULDBLOCK){
					inout_info->fUserData = (slim_opaque)(len);
					break;
				}
				else{
					/*SLIM_E_WOULDBLOCKÇÕÅAì«Ç›çûÇ›ë±çs*/
					offset = 0;
				}
			}
		}
		else{
			/* FeedProcÇ™ SLIM_E_OK,SLIM_E_WOULDBLOCKà»äO */
			lib->fFeedEndProc(lib,in_id,ret);
		}
	}
	return ret;
}

void 
TBrowserLib_DefaultUpdateHistory(TBrowserLib *self,TBrowserHistory *in_history, TBrowserPane *in_pane, TContentRequest *in_req)
{
	if(self->fDefaultHistoryUpdateProc){
		self->fDefaultHistoryUpdateProc(in_history,in_pane,in_req);
	}
	else{
		TBrowserHistory_DefaultUpdate(in_history, in_pane, in_req);
	}

	if(!in_pane->fContent || !in_pane->fNextContent)
		return;

	if(TContent_IsSavedPage(in_pane->fContent)){
		slim_bool keep;

		keep = (TBrowser_WindowSavedPageDataID(TBrowserLib_Browser(self), in_history->fBrowserWindow) != slim_nil);

		if(keep &&
		   (!(TContent_By(in_pane->fContent) & SLIM_CONTENT_BY_HISTORY) &&
		    (TContent_IsSavedPage(in_pane->fNextContent)))){
			keep = slim_false;
		}
		if(keep)
			TBrowserHistory_KeepPane(in_history, in_pane);
		else
			TBrowserHistory_DoNotKeepPane(in_history, in_pane);
	}
}

SLIM_API slim_opaque
TBrowserLib_WindowSavedPageID(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowSavedPageDataID(TBrowserLib_Browser(self),in_window);
}

SLIM_API void
TBrowserLib_WindowHistoryClearBySavedPageDataID(TBrowserLib *self, TBrowserWindow *in_window, slim_opaque in_id)
{
	TBrowser_WindowHistoryClearBySavedPageDataID(TBrowserLib_Browser(self),in_window,in_id);
}

SLIM_API slim_int
TBrowserLib_PaneSelectableImages(TBrowserLib *self, TBrowserPane *in_pane)
{
	slim_pix pix;
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	slim_int valid = 0;

	if(!TPageDepot_CheckFlag(&in_pane->fPageDepot, SLIM_DEPOT_STARTED)){
		return SLIM_E_GENERIC;
	}

	pix = TPageDepot_FirstChild(&in_pane->fPageDepot, in_pane->fPageDepot.fImageEntryList);

	while(pix){
		target = TPageDepot_LockItem(&in_pane->fPageDepot, pix);
		switch (target->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			if (target->uImageEntry.fPageImage) {
				if(TPageDepot_IsValidImage(&in_pane->fPageDepot,TPageDepot_ParentItem(&in_pane->fPageDepot, target->uImageEntry.fPageImage))){
					valid++;
				}
			}
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			if (target->uNPStreamEntry.fPageEmbed) {
				page_embed = TPageDepot_LockItem(&in_pane->fPageDepot, target->uNPStreamEntry.fPageEmbed);
				if (page_embed->fNPStreamInclusionPix) {
					if(TPageDepot_IsValidImage(&in_pane->fPageDepot, page_embed->fNPStreamInclusionPix)){
						valid++;
					}
				}
				TPageDepot_UnlockItem(&in_pane->fPageDepot, target->uNPStreamEntry.fPageEmbed);
			}
			break;
		default:
			break;
		}
		TPageDepot_UnlockItem(&in_pane->fPageDepot, pix);
		pix = TPageDepot_NextItem(&in_pane->fPageDepot, pix);
	}
	return valid;
}

SLIM_API slim_int 
TBrowserLib_WindowSelectableImages(TBrowserLib* self,TBrowserWindow *in_window)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	TBrowserPane *root;
	slim_int dir = SLIM_DOWN;
	slim_int sum = 0;
	slim_int ret;

	root = TBrowserWindow_RootPane(in_window);

	if(!root){
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while(!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)){
		if( (dir == SLIM_DOWN) && (pane->fContent)){
			ret = TBrowserLib_PaneSelectableImages(self,pane);
			if(ret < 0){
				return ret;
			}
			sum += ret;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	return sum;
}

SLIM_API slim_int
TBrowserLib_WindowSelectedText(TBrowserLib *self, TBrowserWindow *in_window, slim_char *in_ln, TBrowserLibWindowSelectedText *out_text)
{
	TBrowser *browser;
	TString str;
	slim_int str_len;
	slim_char *str_char;

	browser = TBrowserLib_Browser(self);
	str = TBrowser_WindowMakeSelectedTextString(browser, in_window, in_ln);
	if (slim_nil == str) {
		out_text->fSelectedText = slim_nil;
		return SLIM_E_GENERIC;
	}
	str_len = TString_Length(str);
	out_text->fSelectedText = slim_memory_zeroalloc(str_len + 1);
	if (slim_nil == out_text->fSelectedText) {
		TString_Delete(str);
		return SLIM_E_NOMEM;
	}
	str_char = TString_Lock(str);
	slim_memcpy(out_text->fSelectedText, str_char, str_len);
	TString_Unlock(str);
	TString_Delete(str);
	return SLIM_E_OK;
}

SLIM_API void
TBrowserLib_TidySelectedText(TBrowserLib *self, TBrowserLibWindowSelectedText *in_text)
{
	SLIM_ASSERT(slim_nil != in_text->fSelectedText);
	if(slim_nil != in_text->fSelectedText)
		slim_memory_free(in_text->fSelectedText);
	slim_memset(in_text, 0, sizeof(TBrowserLibWindowSelectedText));
}

slim_bool 
TBrowserLib_SetFocusHandler(TBrowserLib *self,TFocusHandler *in_handler)
{
	slim_int i=0;
	SLIM_ASSERT(in_handler != slim_nil);
	if(!in_handler){
		return slim_false;
	}
	for (i=0; i<BROWSERLIB_RENDERINGMODES; i++) {
		self->fFocusHandler[i] = in_handler;
	}
	return slim_true;
}

slim_bool 
TBrowserLib_SetFocusHandlerJump(TBrowserLib *self)
{	
	TFocusHandler *focus_handler;

	if (slim_nil != self)
	{
		focus_handler = &self->fFocusHandlerJump;
		TFocusHandler_Initialize(focus_handler, TBrowserLib_Browser(self));
		TFocusHandler_SetHandlerType(focus_handler, SLIM_NF_BRFOCUS_TYPE_JUMP);
		TFocusHandler_SetUseAltList(focus_handler, slim_true);
		TFocusHandler_SetCyclic(focus_handler, slim_true);
		TFocusHandler_SetAutoClear(focus_handler, slim_true);
		TFocusHandler_SetWindowView(focus_handler, slim_true);
		TFocusHandler_SetNoHScroll(focus_handler, slim_false);

		return slim_true;
	}
	else
	{
		return slim_false;
	}
}

TFocusHandler* 
TBrowserLib_GetFocusHandlerJump(TBrowserLib *self)
{
	if (slim_nil != self)
	{
		return &self->fFocusHandlerJump;
	}

	return slim_nil;
}

slim_bool
TBrowserLib_WindowSetFocusHandler(TBrowserLib *self,TBrowserWindow *in_window,TFocusHandler *in_handler)
{
	TBrowserLibWindow *window;
	slim_int i=0;
	SLIM_ASSERT(in_handler != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	if(!in_window || !in_handler){
		return slim_false;
	}
	window = TBrowserLib_FindLibWindow(self,in_window);
	if(window){
		for (i=0; i<BROWSERLIB_RENDERINGMODES; i++) {
			window->fFocusHandler[i] = in_handler;
		}
		return slim_true;
	}
	return slim_false;
}

TFocusHandler*
TBrowserLib_FocusHandler(TBrowserLib *self)
{
	return self->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP];
}

TFocusHandler*
TBrowserLib_WindowFocusHandler(TBrowserLib *self,TBrowserWindow *in_window)
{
	TBrowserLibWindow *window;
	slim_int mode = 0;
	window = TBrowserLib_FindLibWindow(self,in_window);
	if(window){
		if (TBrowserLib_WindowRenderingMode(self, in_window, &mode)!=SLIM_E_OK) {
			mode = BROWSERLIB_RENDERINGMODE_DESKTOP;
		}
		return window->fFocusHandler[mode];
	}
	return TBrowserLib_FocusHandler(self);
}

static slim_bool
TBrowserLib_WindowNextGuidance(TBrowserLib* self, TBrowserWindow* in_window, slim_int in_dir)
{
	TFocusHandler* focushandler = TBrowserLib_WindowFocusHandler(self, in_window);
	if (focushandler!=&(self->fDefaultFocusHandler)) {
		return TSmartFocusHandler_SearchNext_4WayGuidance(focushandler, in_window, in_dir);
	} else {
		return slim_false;
	}
}

slim_bool 
TBrowserLib_DefaultKeyPress(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	TBrowserWindow* bw = TBrowserPane_BrowserWindow(in_pane);
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	if(!self->fUIEventHandler && in_key != SLIM_VK_ENTER){
		TBrowser_WindowNotifyKeyPress(browser,bw,in_key,in_char,in_modifier);
	}
#else
	if(in_key != SLIM_VK_ENTER){
		TBrowser_WindowNotifyKeyPress(browser,bw,in_key,in_char,in_modifier);
	}
#endif
	switch(in_key) {
	case SLIM_VK_LEFT:
		TBrowserLib_FocusMove(self, in_pane, SLIM_LEFT, in_key,in_char,in_modifier);
		break;
	case SLIM_VK_RIGHT:
		TBrowserLib_FocusMove(self, in_pane, SLIM_RIGHT, in_key,in_char,in_modifier);
		break;
	case SLIM_VK_UP:
	case SLIM_VK_PAGE_UP:
	case SLIM_VK_HOME:
		TBrowserLib_FocusMove(self, in_pane, SLIM_UP, in_key,in_char,in_modifier);
		break;
	case SLIM_VK_DOWN: 
	case SLIM_VK_PAGE_DOWN:
	case SLIM_VK_END:
		TBrowserLib_FocusMove(self, in_pane, SLIM_DOWN, in_key,in_char,in_modifier);
		break;
#ifdef STB_PATCHES_219a
	case SLIM_VK_ENTER:
		break;
#endif /* STB_PATCHES_219a */
	case SLIM_VK_TAB:
		if (in_modifier & SLIM_SHIFT_MASK)
		{
			TBrowserLib_FocusMove(self, in_pane, SLIM_LEFT, in_key,in_char,in_modifier);
		}
		else
		{
			TBrowserLib_FocusMove(self, in_pane, SLIM_RIGHT, in_key,in_char,in_modifier);
		}
		break;
#ifdef STB_PATCHES_242
	case SLIM_VK_ESCAPE:
		TBrowserLib_FocusMove(self, in_pane, SLIM_DOWN, in_key,in_char,in_modifier);
		break;
#endif
		
#ifdef STB_PATCHES_167
	case SLIM_VK_BACK_SPACE:
#ifdef STB_PATCHES_219a
        if(TBrowserLib_WindowHistoryBackForw(self, bw, -1)==SLIM_E_GENERIC)
            TBrowser_PostError(browser, SLIM_BROWSER_ERROR_TYPE_PANE,bw->fFocusedPane, SLIM_BROWSER_ERROR_KEY_NOT_HANDLED, slim_nil, in_key);
#else /* STB_PATCHES_219a */
        TBrowserLib_WindowHistoryBackForw(self, bw, -1);
#endif /* STB_PATCHES_219a */
		break;
#endif /* STB_PATCHES_167 */
	default:
#ifdef STB_PATCHES_219a
        TBrowser_PostError(browser, SLIM_BROWSER_ERROR_TYPE_PANE,bw->fFocusedPane, SLIM_BROWSER_ERROR_KEY_NOT_HANDLED, slim_nil,in_key);
#endif /* STB_PATCHES_219a */
		break;
	}
	return slim_true;
}

slim_bool 
TBrowserLib_DefaultKeyRelease(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	TBrowserWindow* bw = TBrowserPane_BrowserWindow(in_pane);
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	if(!self->fUIEventHandler){
		TBrowser_WindowNotifyKeyRelease(browser,bw,in_key,in_char,in_modifier);
	}
#else
	TBrowser_WindowNotifyKeyRelease(browser,bw,in_key,in_char,in_modifier);
#endif
	return slim_true;
}

slim_bool 
TBrowserLib_DefaultKeyChar(TBrowserLib *self,TBrowserPane *in_pane, slim_int in_key, slim_int in_char, slim_int in_modifier)
{
	TBrowser* browser = TBrowserLib_Browser(self);
	TBrowserWindow* bw = TBrowserPane_BrowserWindow(in_pane);
	switch(in_char){
	case SLIM_C('\n'):
	case SLIM_C('\r'):
		if (TBrowserLib_WindowIsImageSaveMode(self,in_pane->fBrowserWindow,in_pane)) {
			return slim_false;
		}
#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
		if(!self->fUIEventHandler){
			TBrowser_WindowNotifyKeyPress(browser,bw,SLIM_VK_ENTER,SLIM_INTERNAL_NEWLINE,in_modifier);
		}
#else
		TBrowser_WindowNotifyKeyPress(browser,bw,SLIM_VK_ENTER,SLIM_INTERNAL_NEWLINE,in_modifier);
#endif
		return slim_true;
		break;
		
#ifdef SLIM_CONFIG_USE_HBBTV
	default:
		if 	((in_char >= SLIM_C('0') && in_char <= SLIM_C('9'))
			|| (in_char >= SLIM_C('a') && in_char <= SLIM_C('z'))
			|| (in_char >= SLIM_C('A') && in_char <= SLIM_C('Z'))
			|| in_char == SLIM_C('#') || in_char == SLIM_C('*'))
			return TBrowser_WindowNotifyAccessKey(browser, bw, in_char);
#else
	case SLIM_C('0'):
	case SLIM_C('1'):
	case SLIM_C('2'):
	case SLIM_C('3'):
	case SLIM_C('4'):
	case SLIM_C('5'):
	case SLIM_C('6'):
	case SLIM_C('7'):
	case SLIM_C('8'):
	case SLIM_C('9'):
	case SLIM_C('#'):
	case SLIM_C('*'):
		return TBrowser_WindowNotifyAccessKey(browser, bw, in_char);
		break;
	default:
#endif /* SLIM_CONFIG_USE_HBBTV */
		break;
	}
	return slim_false;
}


#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
SLIM_API void 
TBrowserLib_WindowChangeBrowsingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode, slim_bool in_renovate)
{
	TBrowser_WindowChangeBrowsingMode(TBrowserLib_Browser(self),in_window,in_mode);
	if (in_renovate == slim_false)
		return;
	TBrowserLib_RenovateCheckAndAbort(self);
	TBrowser_WindowRenovate(TBrowserLib_Browser(self), in_window, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, 0);
}
#endif

/**
 * Resolves character references in a given attribute value string.
 *
 * @param       self       Browser Library instance
 * @param[in]   in_window  Target browser window
 * @param[in]   in_attr    Pointer to TBrowserLibElementAttribute object returned from
 *                         TBrowserLib_WindowFocusedElementAttribute
 * @param[out]  out_attr   Pointer to TBrowserLibElementAttribute object that receives attribute
 *                         information
 *
 * @retval  SLIM_E_OK       Successful
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * When the TBrowserLibElementAttribute objects becomes useless, you have to call
 * TBrowserLib_TidyElementAttribute() to finalize the objects.
 */
SLIM_API slim_int
TBrowserLib_WindowResolveAttrCharRefs(TBrowserLib *self, TBrowserWindow *in_window,
	TBrowserLibElementAttribute *in_attr, TBrowserLibElementAttribute *out_attr)
{
	slim_char *name, *value;
	slim_int name_len, value_len, charset;
	TBrowserPane *pane;
	TPageOutline *outline;

	SLIM_ASSERT(self != slim_nil);
	if (self == slim_nil) {
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		return SLIM_E_GENERIC;
	}

	pane = TBrowserWindow_FocusedPane(in_window);
	SLIM_ASSERT(pane != slim_nil);
	if (pane == slim_nil) {
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(TBrowserPane_IsStarted(pane));
	if (!TBrowserPane_IsStarted(pane)) {
		/* for safety */
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(in_attr != slim_nil);
	SLIM_ASSERT(in_attr->fName != slim_nil);
	SLIM_ASSERT(in_attr->fValue != slim_nil);
	if (in_attr == slim_nil || in_attr->fName == slim_nil || in_attr->fValue == slim_nil) {
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(out_attr != slim_nil);
	if (out_attr == slim_nil) {
		return SLIM_E_GENERIC;
	}

	out_attr->fName = slim_nil;
	out_attr->fValue = slim_nil;

	name = slim_nil;
	value = slim_nil;

	name_len = slim_strlen(in_attr->fName);
	name = slim_memory_alloc(name_len + 1);
	if (name == slim_nil) {
		return SLIM_E_NOMEM;
	}
	slim_memcpy(name, in_attr->fName, name_len);
	name[name_len] = SLIM_C('\0');

	value_len = slim_strlen(in_attr->fValue);
	outline = TBrowserPane_PageOutline(pane);
	charset = TPageOutline_ContentStringCharSet(outline);

	/*
	 * In this implementation, we use SLIM_CDATAFMT_CASE_PRESERVE. It is used in
	 * TBrowser_PaneElementAttrValToStringByFocusTarget macro function to get attribute value string
	 * of a focused target element.
	 *
	 *
	 * TBrowser_PaneElementAttrValToStringByFocusTarget with SLIM_CDATAFMT_CASE_PRESERVE
	 *   TBrowser_PaneElementAttrValToStringX
	 *     TBrowserPane_ElementAttrValToString
	 *       slim_www_make_html_cdata_string
	 *         WWWUtil_MakeHTMLCDATAStr with SLIM_WWW_UTIL_CDATA_TYPE_TSTRING
	 *
	 * slim_www_make_html_cdata_memory
	 *   WWWUtil_MakeHTMLCDATAStr with SLIM_WWW_UTIL_CDATA_TYPE_CHAR
	 */
	value = slim_www_make_html_cdata_memory(in_attr->fValue, value_len, pane, charset, charset,
		SLIM_CDATAFMT_CASE_PRESERVE);
	if (value == slim_nil) {
		/**
		 * @todo  We should distinguish formatting error (SLIM_E_INVAL) and insufficient memory
		 *        error (SLIM_E_NOMEM) from others (SLIM_E_GENERIC). But we can't do it at present
		 *        because slim_www_make_html_cdata_memory doesn't return any error code.
		 */
		slim_memory_free(name);
		return SLIM_E_GENERIC;
	}

	out_attr->fName = name;
	out_attr->fValue = value;

	return SLIM_E_OK;
}

#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
/**
 * Settings Visit Page Thumbnail is enabled
 *
 * @param      self           Browser Library Instance
 * @param[in]  in_dirname     name of directory stored thumbnail
 * @param[in]  in_block_size  block size of file
 * @param[in]  in_capacity    Maximum of total size
 *
 * @retval  SLIM_E_OK       Success
 * @retval  SLIM_E_INVAL    Parameter is incorrect
 * @retval  SLIM_E_NOMEM    Memory shortage
 * @retval  SLIM_E_GENERIC  Error
 *
 * This function enable feature to make page thumbnail that used history visited.
 * Created thumbnail data is saved to files. Files are created in in_dirname. in_dirname 
 * have to be terminated with a directory separator character. For example, "SLIM_T("vpt\\")".
 */
SLIM_API slim_int
TBrowserLib_EnableVisitedPageThumbnail(TBrowserLib *self, slim_char *in_dirname, slim_int in_block_size, slim_int in_capacity)
{
	slim_int result;
	slim_opaque task_id;
	TPageThumbnailCache cache;
	TPageThumbnailMaker maker;
	TPageThumbnailMakerTask task;

	if (self->fVstPageThumbnailEnable) {
		return SLIM_E_INVAL;
	}

	SLIM_ASSERT(self->fVstPageThumbnailCache == slim_nil);
	SLIM_ASSERT(self->fVstPageThumbnailMaker == slim_nil);

	cache = slim_nil;
	maker = slim_nil;

	cache = PageThumbnailCache_New();
	if (cache == slim_nil) {
		return SLIM_E_NOMEM;
	}

	maker = PageThumbnailMaker_New();
	if (maker == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error_exit;
	}
	TPageThumbnailMaker_SetCallback(maker, self->fGetPageThumbnailDrawContextProc, self->fReleasePageThumbnailDrawContextProc);

	result = TPageThumbnailCache_SetSLIMFileDevice(cache, in_dirname, in_block_size, in_capacity);
	if (result != SLIM_E_OK) {
		goto error_exit;
	}

	TPageThumbnailMakerTask_Initialize(&task);
	task.fInvokeAt = SLIM_PGTHMBNLMAKER_AT_WILL;
	task.fPrependFlag = SLIM_PGTHMBNLCACHE_FLAG_PURGE;
	task.fCache = cache;
	result = TPageThumbnailMaker_AddTask(maker, &task, &task_id);
	TPageThumbnailMakerTask_Finalize(&task);
	if (result != SLIM_E_OK) {
		if (result == SLIM_E_NOTFOUND) {
			result = SLIM_E_GENERIC;
		}
		goto error_exit;
	}

	self->fVstPageThumbnailCache = cache;
	self->fVstPageThumbnailMaker = maker;
	self->fVstPageThumbnailTaskID = task_id;
	self->fVstPageThumbnailEnable = slim_true;

	return SLIM_E_OK;

error_exit:
	if (maker != slim_nil) {
		TPageThumbnailMaker_Delete(maker);
	}
	if (cache != slim_nil) {
		TPageThumbnailCache_Delete(cache);
	}

	return result;
}

/**
 * Settings Visit Page Thumbnail is disabled
 *
 * @param  self  Browser Library Instance
 *
 * @return  None
 *
 * This function disable feature to make page thumbnail that used history visited.
 */
SLIM_API void
TBrowserLib_DisableVisitedPageThumbnail(TBrowserLib *self)
{
	if (self->fVstPageThumbnailEnable) {
		TPageThumbnailMaker_RemoveTask(self->fVstPageThumbnailMaker, self->fVstPageThumbnailTaskID);
		TPageThumbnailMaker_Delete(self->fVstPageThumbnailMaker);
		self->fVstPageThumbnailMaker = slim_nil;
		TPageThumbnailCache_Delete(self->fVstPageThumbnailCache);
		self->fVstPageThumbnailCache = slim_nil;
		self->fVstPageThumbnailEnable = slim_false;
	}
}

/**
 * Gets thumbnail data of a visited page which specified by a URL
 *
 * @param       self			Browser Library Instance
 * @param[in]   in_url			URL of web page that made thumbnail
 * @param[in]   in_decode       TWWWImage (slim_true) or byte array (slim_false)
 * @param[out]  out_thumbnail	Thumbnail structure
 *
 * @retval  SLIM_E_OK        Success
 * @retval  SLIM_E_NOTFOUND  Thumbnail is not found
 * @retval  SLIM_E_INVAL     Parameter is incorrect
 * @retval  SLIM_E_NOMEM     Memory shortage
 * @retval  SLIM_E_GENERIC   Error	
 *
 * This function gets thumbnail that compatible in_url.
 * Must call TBrowserLib_TidyVisitedPageThumbnail(), after call this function.
 */
SLIM_API slim_int
TBrowserLib_GetVisitedPageThumbnail(TBrowserLib *self, slim_char *in_url, slim_bool in_decode,
	TBrowserLibThumbnail *out_thumbnail)
{
	slim_bool ok;
	slim_byte *data;
	slim_int flag, result;
	TURLString url;
	TBrowser *browser;
	TBrowserWindow *window;
	TPageThumbnail thumbnail;
	TPageThumbnailCacheKey key;

	SLIM_ASSERT(self != slim_nil);

	if (in_url == slim_nil || out_thumbnail == slim_nil) {
		return SLIM_E_INVAL;
	}

	if (!self->fVstPageThumbnailEnable) {
		return SLIM_E_INVAL;
	}

	url = URLString_NewCS(in_url);
	if (url == slim_nil) {
		return SLIM_E_NOMEM;
	}

	if (in_decode) {
		flag = SLIM_FLAG_NONE;
	} else {
		flag = SLIM_PGTHMBNLCACHE_FLAG_ENCODED_IMAGE;
	}
	window = TBrowserLib_FindBrowserWindowByURL(self, url);
	if (window != slim_nil) {
		TBrowserLib_CreateVisitedPageThumbnail(self, window, slim_false);
	}
	browser = TBrowserLib_Browser(self);
	ok = TPageThumbnail_Initialize(&thumbnail, &browser->fPageDepotClass.fWWWImageClass);
	if (ok) {
		key.fURL = url;
		result = TPageThumbnailCache_Lookup(self->fVstPageThumbnailCache, flag, &key, &thumbnail);
		switch (result) {
		case SLIM_PGTHMBNLCACHE_E_INVAL_SIGNATURE:
		case SLIM_PGTHMBNLCACHE_E_INVAL_MDTYPE:
		case SLIM_PGTHMBNLCACHE_E_INVAL_MD:
		case SLIM_PGTHMBNLCACHE_E_INVAL_IMG_FORMAT:
			result = SLIM_E_GENERIC;
			break;
		default:
			break;
		}

		if (result == SLIM_E_OK) {
			out_thumbnail->fMIMEType = SLIM_MIME_IMAGE_PNG;	/** @todo */
			if (in_decode) {
				out_thumbnail->fIsRawData = slim_false;
				out_thumbnail->fImage = thumbnail.fImage;
				out_thumbnail->fData = slim_nil;
				out_thumbnail->fLength = 0;
				thumbnail.fImage = slim_nil;	/* dirty... */
			} else {
				out_thumbnail->fIsRawData = slim_true;
				out_thumbnail->fImage = slim_nil;
				out_thumbnail->fData = slim_memory_alloc(thumbnail.fDataSize);
				if (out_thumbnail->fData != slim_nil) {
					data = slim_handle_lock(thumbnail.fData);
					slim_memcpy(out_thumbnail->fData, data, thumbnail.fDataSize);
					slim_handle_unlock(thumbnail.fData);
					out_thumbnail->fLength = thumbnail.fDataSize;
				} else {
					result = SLIM_E_NOMEM;
				}
			}
		}

		TPageThumbnail_Finalize(&thumbnail);
	} else {
		result = SLIM_E_NOMEM;
	}

	TURLString_Delete(url);

	return result;
}

/**
 * Tidies a thumbnail structure
 *
 * @param      self          Browser Library Instance
 * @param[in]  in_thumbnail  Thumbnail structure
 *
 * @return  None
 */
SLIM_API void
TBrowserLib_TidyThumbnail(TBrowserLib *self, TBrowserLibThumbnail *in_thumbnail)
{
	if (in_thumbnail->fImage != slim_nil) {
		TWWWImage_Delete(in_thumbnail->fImage);
		in_thumbnail->fImage = slim_nil;
	}

	if (in_thumbnail->fData != slim_nil) {
		slim_memory_free(in_thumbnail->fData);
		in_thumbnail->fData = slim_nil;
	}
}

static slim_int
TBrowserLib_GetVstPageThmbnlInfoProc(slim_opaque in_user_data, slim_opaque in_task_id, TBrowserWindow *in_window, TPageThumbnailInfo *out_info)
{
	TBrowserLib *self;
	slim_int width, height;
	slim_opaque user_data;
	TBrowserLibPvEnhancingFunc* func;

	self = (TBrowserLib *)in_user_data;
	user_data = TBrowserLib_UserData(self);
	func = TBrowserLib_PvEnhancingFunc(self);
	SLIM_ASSERT(func->fGainVstPageThumbnailSizeProc);
	(*func->fGainVstPageThumbnailSizeProc)(self, user_data, in_window, &out_info->fRect, &width, &height);

	out_info->fWholeImage = slim_false;
	out_info->fWidth = width;
	out_info->fHeight = height;

	return SLIM_E_OK;
}

/**
 * Sets TBrowserLib_GainVisitedPageThumbnailSizeProc()
 *
 * @param	self			Browser Library Instance
 * @param	in_proc			Pointer to TBrowserLib_GainVisitedPageThumbnailSizeProc()
 *
 * @return NONE
 *
 * This function sets TBrowserLib_GainVisitedPageThumbnailSizeProc().
 * If TBrowserLib_GainVisitedPageThumbnailSizeProc isn't set, thumbnail size is currently displayed area.
 * If userdata is need, sets userdata with TBrowserLib_SetUserData().
 */
void
TBrowserLib_SetGainVisitedPageThumbnailSizeProc(TBrowserLib *self, TBrowserLib_GainVisitedPageThumbnailSizeProc in_proc)
{
	TBrowserLibPvEnhancingFunc* func;

	if (in_proc == slim_nil || !self->fVstPageThumbnailEnable) {
		return;
	}

	TPageThumbnailMaker_SetGetInfoProc(self->fVstPageThumbnailMaker, TBrowserLib_GetVstPageThmbnlInfoProc, 
		(slim_opaque)self, self->fVstPageThumbnailTaskID);

	func = TBrowserLib_PvEnhancingFunc(self);
	func->fGainVstPageThumbnailSizeProc = in_proc;
}
#endif /* BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */

void
TBrowserLib_CreateVisitedPageThumbnail(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_force)
{
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	TPageThumbnailCacheKey key;

	if (!self->fVstPageThumbnailEnable) {
		return;
	}
	if (!in_force) {
		key.fURL = TBrowserPane_URL(TBrowserWindow_RootPane(in_window));
		if (TPageThumbnailCache_Lookup(self->fVstPageThumbnailCache, SLIM_FLAG_NONE, &key, slim_nil) != SLIM_E_NOTFOUND) {
			return;
		}
	}
	self->fIsCreatingPageThumbnail = slim_true;
	TPageThumbnailMaker_NotifyEvent(self->fVstPageThumbnailMaker, SLIM_PGTHMBNLMAKER_AT_WILL, in_window);
	self->fIsCreatingPageThumbnail = slim_false;
#endif /* BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */
}

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
void TPageEditor_FireEventAtElementX(TPageEditor *self, slim_pix in_element_pix, TPageEvent *in_event, slim_pix in_before_this);

static void
TBrowserWindow_EraseHoverEffect(TBrowserWindow *self)
{
	TPageEvent event;
	TBrowserPane *pane;
	TPageEditor *editor;
	slim_pix pix;

	pane = self->fMouseMovePane;
	if (pane == slim_nil)
		return;
	editor = TBrowserPane_PageEditor(pane);
	pix = editor->fLastMouseMovePix;
	if (pix == slim_pix_nil)
		return;
	event.u.Mouse.fX/* = 0*/; /* which value should be set ?? */
	event.u.Mouse.fY/* = 0*/;
	event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
	event.u.Mouse.fButton = SLIM_MOUSEBUTTON_NONE;
	event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_MOUSEOUT];
	event.u.Mouse.fEventTypeName = slim_nil;
	event.u.Mouse.fCurrentFlag = event.u.Mouse.fEventType->fFlag;
	event.u.Mouse.fRelatedTarget = slim_pix_nil;
	event.u.Mouse.fParamHolderPix = slim_pix_nil;
	TPageEditor_FireEventAtElementX(editor, pix, &event, slim_pix_nil);
}

SLIM_API slim_int
TBrowserLib_WindowSetPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserLibWindow *window;
	TBrowserPane *focused_pane;
	TBrowserPrefSet set;
	slim_bool autosetfocus = slim_false;
	slim_bool enablevp = slim_false;

	window = TBrowserLib_FindLibWindow(self,in_window);
	if(!window){
		return SLIM_E_NOTFOUND;
	}

	switch (in_mode) {
	case BROWSERLIB_POINTERMODE_NORMAL:
		autosetfocus = slim_true;
		enablevp = slim_false;
		break;
	case BROWSERLIB_POINTERMODE_VP:
		autosetfocus = slim_false;
		enablevp = slim_true;
		break;
	case BROWSERLIB_POINTERMODE_DEVICE:
		autosetfocus = slim_false;
		enablevp = slim_false;
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}

	TBrowserWindow_EraseHoverEffect(in_window);

	TBrowserLib_PlateVP_WindowEnableVP(self, in_window, enablevp);
	TBrowserLib_PlateVP_WindowShowVP(self, in_window, enablevp);

	TBrowserPrefSet_Initialize(&set, slim_false);
	TBrowserPrefSet_Set(&set, fAutoSetFocus, autosetfocus);
	TBrowserLib_SetPref(self, in_window, &set, slim_false);
	TBrowserPrefSet_Finalize(&set);

	TBrowser_WindowSetAutoSetFocus(TBrowserLib_Browser(self), in_window, autosetfocus);

	switch (in_mode) {
	case BROWSERLIB_POINTERMODE_NORMAL:
		if (BROWSERLIB_POINTERMODE_VP == window->fPointerMode) {
			if (TBrowserLib_PlateVP_WindowSetFocusToNearlyTarget(self, in_window)) {
				break;
			}
		}
		focused_pane = TBrowserWindow_FocusedPane(in_window);
		if (focused_pane != slim_nil) {
			TBrowserWindow_SetFocus(in_window, focused_pane, focused_pane->fFocusedEventTarget);
			break;
		}
		TPageDepot_AutoSetFocus(&TBrowserWindow_RootPane(in_window)->fPageDepot);
		break;
	case BROWSERLIB_POINTERMODE_VP:
		TBrowserLib_PlateVP_WindowMoveCursorToNearlyFocusedTarget(self, in_window);
		TBrowserWindow_SetFocus(in_window, TBrowserWindow_RootPane(in_window), slim_pix_nil);
		break;
	case BROWSERLIB_POINTERMODE_DEVICE:
		if (BROWSERLIB_POINTERMODE_VP == window->fPointerMode) {
			TBrowserLib_PlateVP_WindowSetFocusToNearlyTarget(self, in_window);
		}
		TBrowserWindow_SetFocus(in_window, TBrowserWindow_RootPane(in_window), slim_pix_nil);
		break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	default:
		return SLIM_E_NOTSUPPORTED;
#endif
	}

	window->fPointerMode = in_mode;
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_WindowPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_mode)
{
	TBrowserLibWindow *window;
	window = TBrowserLib_FindLibWindow(self,in_window);
	if(window){
		if (!out_mode) {
			return SLIM_E_GENERIC;
		}
		*out_mode = window->fPointerMode;
		return SLIM_E_OK;
	}
	return SLIM_E_NOTFOUND;
}
#else /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
SLIM_API slim_int
TBrowserLib_WindowSetPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode)
{
	return SLIM_E_NOTSUPPORTED;
}

SLIM_API slim_int
TBrowserLib_WindowPointerMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_mode)
{
	return SLIM_E_NOTSUPPORTED;
}
#endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */

slim_bool
TBrowserLib_SetFocusHandlerWithRenderingMode(TBrowserLib *self, TFocusHandler *in_handler, slim_int in_mode)
{
	switch (in_mode) {
	case BROWSERLIB_RENDERINGMODE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_SMARTFIT:
	case BROWSERLIB_RENDERINGMODE_TEXT:
		break;
	default:
		return slim_false;
	}
	self->fFocusHandler[in_mode] = in_handler;
	return slim_true;
}

slim_bool
TBrowserLib_WindowSetFocusHandlerWithRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, TFocusHandler *in_handler, slim_int in_mode)
{
	TBrowserLibWindow* window = slim_nil;

	window = TBrowserLib_FindLibWindow(self,in_window);
	if (!window) {
		return slim_false;
	}
	switch (in_mode) {
	case BROWSERLIB_RENDERINGMODE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_SMARTFIT:
	case BROWSERLIB_RENDERINGMODE_TEXT:
		break;
	default:
		return slim_false;
	}
	window->fFocusHandler[in_mode] = in_handler;
	return slim_true;
}

TFocusHandler*
TBrowserLib_FocusHandlerWithRenderingMode(TBrowserLib *self, slim_int in_mode)
{
	switch (in_mode) {
	case BROWSERLIB_RENDERINGMODE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_SMARTFIT:
	case BROWSERLIB_RENDERINGMODE_TEXT:
		break;
	default:
		return slim_nil;
	}
	return self->fFocusHandler[in_mode];
}

TFocusHandler*
TBrowserLib_WindowFocusHandlerWithRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserLibWindow* window = slim_nil;

	window = TBrowserLib_FindLibWindow(self,in_window);
	if (!window) {
		return slim_nil;
	}
	switch (in_mode) {
	case BROWSERLIB_RENDERINGMODE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP:
	case BROWSERLIB_RENDERINGMODE_SMARTFIT:
	case BROWSERLIB_RENDERINGMODE_TEXT:
		break;
	default:
		return slim_nil;
	}
	return window->fFocusHandler[in_mode];
}

static void
TBrowserLibWindow_SetLastRenderingMode(TBrowserLibWindow* in_window, slim_int in_mode)
{
	in_window->fLastRenderingMode = in_mode;
}

static slim_int
TBrowserLibWindow_LastRenderingMode(TBrowserLibWindow* in_window)
{
	return in_window->fLastRenderingMode;
}

static  slim_bool
TBrowserLib_WindowSetDisableBGImage(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_disable)
{
	slim_int prev, next;

	prev = TBrowserWindow_ImageDisables(in_window);
	if (in_disable) {
		next = prev | SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND;
		TBrowserWindow_SetIgnoreDisplayNone(in_window, slim_true);
	} else {
		if ((prev & SLIM_DEPOT_IMAGE_DISABLES) == SLIM_DEPOT_IMAGE_DISABLES) {
			next = prev | SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND;
			TBrowserWindow_SetIgnoreDisplayNone(in_window, slim_true);
		} else {
			next = prev & ~SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND;
			TBrowserWindow_SetIgnoreDisplayNone(in_window, slim_false);
		}
	}
	if (next != prev)
		TBrowserWindow_SetImageDisables(in_window, next);
	return (next != prev);
}

static void
TBrowserLib_WindowSetDisableImageMarker(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_disable)
{
	slim_int prev, next;

	prev = TBrowserWindow_ImageDisables(in_window);
	if (in_disable) {
		next = prev | SLIM_DEPOT_DISABLE_IMAGE_MARKER;
	} else {
		if ((prev & SLIM_DEPOT_IMAGE_DISABLES) == SLIM_DEPOT_IMAGE_DISABLES) {
			next = prev | SLIM_DEPOT_DISABLE_IMAGE_MARKER;
		} else {
			next = prev & ~SLIM_DEPOT_DISABLE_IMAGE_MARKER;
		}
	}
	if (next != prev)
		TBrowserWindow_SetImageDisables(in_window, next);
}

static void
TBrowserLib_WindowResetRenderingMode(TBrowserLib *self, TBrowserWindow *in_window)
{
	/* --- Mobile Desktop Mode --- */
	TBrowserWindow_SetSlashingFloat(in_window, slim_false);
	TBrowserWindow_SetBlockHeightPolicy(in_window, SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL);
	TBrowserWindow_SetLineHeightPolicy(in_window, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
	TBrowserWindow_SetBlockWidthPolicy(in_window, SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL);
	TBrowserWindow_SetRestrictHSpace(in_window, slim_false);
	TBrowserWindow_SetRestrictVSpace(in_window, slim_false);
	/* For expand frame setting */
	TBrowserWindow_SetEnablePseudoFrame(in_window, slim_false);
	TBrowserWindow_SetFrameWidthPolicy(in_window, SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL);
	TBrowserWindow_SetFrameHeightPolicy(in_window, SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL);
	TBrowserWindow_SetIFrameWidthPolicy(in_window, SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL);
	TBrowserWindow_SetIFrameHeightPolicy(in_window, SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL);

	/* --- SmartFit --- */
	TBrowser_WindowSetTableLayout(TBrowserLib_Browser(self), in_window, SLIM_PREF_TABLELAYOUT_ORDINARY);
	TBrowser_WindowSetFitIntoPane(TBrowserLib_Browser(self), in_window, slim_false);
	TBrowserWindow_SetCSSPreferredMediaType(in_window, SLIM_FLAG_NONE);
	TBrowserLib_WindowSetDisableBGImage(self, in_window, slim_false);
	TBrowserLib_WindowSetDisableImageMarker(self, in_window, slim_false);
	TBrowserWindow_SetLuminanceThreshold(in_window, 0);
	TBrowser_WindowSetImageRectAlt(TBrowserLib_Browser(self), in_window, slim_false);
	TBrowserWindow_SetImagePlaceHolderSimpleSettings(in_window, TBrowserLib_Browser(self)->fPref.fSimpleImagePlaceHolder);
	TBrowserLib_ApplyColumnRendering(self, in_window, self->fColumnRendering);
}

static void
TBrowserLib_WindowApplyMobileDeskTop(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_mobile_desktop)
{
	if (in_mobile_desktop) {
		TBrowserWindow_SetSlashingFloat(in_window, slim_false);
		TBrowserWindow_SetBlockHeightPolicy(in_window, SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL);
		TBrowserWindow_SetLineHeightPolicy(in_window, SLIM_PREF_LINEHEIGHTPOLICY_NORMAL);
		TBrowserWindow_SetBlockWidthPolicy(in_window, SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL);
		TBrowserWindow_SetRestrictHSpace(in_window, slim_false);
		TBrowserWindow_SetRestrictVSpace(in_window, slim_false);
		/* For expand frame setting */
		TBrowserWindow_SetEnablePseudoFrame(in_window, slim_true);
		TBrowserWindow_SetFrameWidthPolicy(in_window, SLIM_PREF_FRAMEWIDTHPOLICY_STRETCH);
		TBrowserWindow_SetFrameHeightPolicy(in_window, SLIM_PREF_FRAMEHEIGHTPOLICY_FIT);
		TBrowserWindow_SetIFrameWidthPolicy(in_window, SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL);
		TBrowserWindow_SetIFrameHeightPolicy(in_window, SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL);
	} else {
		TBrowserWindow_SetSlashingFloat(in_window, slim_true);
		TBrowserWindow_SetBlockHeightPolicy(in_window, SLIM_PREF_BLOCKHEIGHTPOLICY_FIT);
		TBrowserWindow_SetLineHeightPolicy(in_window, SLIM_PREF_LINEHEIGHTPOLICY_FIT);
		TBrowserWindow_SetBlockWidthPolicy(in_window, SLIM_PREF_BLOCKWIDTHPOLICY_STRETCH);
		TBrowserWindow_SetRestrictHSpace(in_window, slim_true);
		TBrowserWindow_SetRestrictVSpace(in_window, slim_true);
		/* For expand frame setting */
		TBrowserWindow_SetEnablePseudoFrame(in_window, slim_true);
		TBrowserWindow_SetFrameWidthPolicy(in_window, SLIM_PREF_FRAMEWIDTHPOLICY_FILL);
		TBrowserWindow_SetFrameHeightPolicy(in_window, SLIM_PREF_FRAMEHEIGHTPOLICY_FIT);
		TBrowserWindow_SetIFrameWidthPolicy(in_window, SLIM_PREF_IFRAMEWIDTHPOLICY_FILL);
		TBrowserWindow_SetIFrameHeightPolicy(in_window, SLIM_PREF_IFRAMEHEIGHTPOLICY_FIT);
	}
}

static void
TBrowserLib_WindowApplySmartFit(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_smartfit)
{
	if (in_smartfit){
		TBrowser_WindowSetTableLayout(TBrowserLib_Browser(self), in_window, SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
		TBrowser_WindowSetFitIntoPane(TBrowserLib_Browser(self), in_window, slim_true);
		TBrowserWindow_SetCSSPreferredMediaType(in_window, SLIM_CSS_MT_HANDHELD);
		if (!(TBrowserWindow_ImageDisables(in_window) & SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND)) {
				TBrowserWindow_SetRestrictTextIndent(in_window, slim_false); 
		}
		TBrowserWindow_SetLuminanceThreshold(in_window, 70); /* Opera SSR/MSR compatibility */
		TBrowser_WindowSetImageRectAlt(TBrowserLib_Browser(self), in_window, slim_true);
		TBrowserWindow_SetImagePlaceHolderSimpleSettings(in_window, slim_true);

		/* Disable ColumnRendering */
		TBrowserLib_ApplyColumnRendering(self, in_window, slim_false);
	}else{
		TBrowser_WindowSetTableLayout(TBrowserLib_Browser(self), in_window, SLIM_PREF_TABLELAYOUT_ORDINARY);
		TBrowser_WindowSetFitIntoPane(TBrowserLib_Browser(self), in_window, slim_false);
		TBrowserWindow_SetCSSPreferredMediaType(in_window, SLIM_FLAG_NONE);
		TBrowserLib_WindowSetDisableBGImage(self, in_window, slim_false);
		TBrowserLib_WindowSetDisableImageMarker(self, in_window, slim_false);
		TBrowserWindow_SetLuminanceThreshold(in_window, 0);
		TBrowser_WindowSetImageRectAlt(TBrowserLib_Browser(self), in_window, slim_false);
		TBrowserWindow_SetImagePlaceHolderSimpleSettings(in_window, TBrowserLib_Browser(self)->fPref.fSimpleImagePlaceHolder);
		TBrowserLib_ApplyColumnRendering(self, in_window, self->fColumnRendering);
	}
}

SLIM_API slim_int
TBrowserLib_WindowSetRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserLibWindow *window = slim_nil;
	slim_int bmode = 0;
	slim_int dosmartfit = slim_false;
	slim_int i=0;

	window = TBrowserLib_FindLibWindow(self,in_window);
	if(!window){
		return SLIM_E_NOTFOUND;
	}

	switch (in_mode) {
	case BROWSERLIB_RENDERINGMODE_DESKTOP:
		bmode = SLIM_BROWSER_FULL_BROWSING_MODE;
		TBrowserLib_WindowResetRenderingMode(self, in_window);
		break;
	case BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP:
		bmode = SLIM_BROWSER_FULL_BROWSING_MODE;
		dosmartfit = slim_false;
		break;
	case BROWSERLIB_RENDERINGMODE_SMARTFIT:
		bmode = SLIM_BROWSER_FULL_BROWSING_MODE;
		dosmartfit = slim_true;
		break;
#ifdef SLIM_CONFIG_USE_TINYHTML
	case BROWSERLIB_RENDERINGMODE_TEXT:
		bmode = SLIM_BROWSER_TEXT_BROWSING_MODE;
		dosmartfit = slim_true;
		break;
#endif
	default:
		return SLIM_E_NOTSUPPORTED;
	}

	if (in_mode != BROWSERLIB_RENDERINGMODE_DESKTOP) {
		TBrowserLib_WindowApplySmartFit(self, in_window, dosmartfit);
		TBrowserLib_WindowApplyMobileDeskTop(self, in_window, in_mode == BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP);
	}
#ifdef SLIM_CONFIG_USE_TINYHTML
	TBrowser_WindowSetBrowsingMode(TBrowserLib_Browser(self), in_window, bmode);
#endif
	TBrowserLibWindow_SetLastRenderingMode(window, in_mode);

	for (i=0; i<SLIM_SMART_FOCUS_HANDLER_TYPES; i++) {
		TSmartFocusHandler_InitHistory(&(self->fSmartFocusHandler[i]));
	}

	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_WindowRenderingMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_mode)
{
	TBrowserLibWindow *window = slim_nil;
	slim_int mode = 0;

	window = TBrowserLib_FindLibWindow(self,in_window);
	if(!window){
		return SLIM_E_NOTFOUND;
	}
	mode = TBrowserLibWindow_LastRenderingMode(window);
	if (out_mode) {
		*out_mode = mode;
	}
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_EnableSmartFocusHandler(TBrowserLib* self, slim_bool in_enable)
{
	slim_bool ok = slim_false;

	if (in_enable!=slim_false) {
		ok = TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				(TFocusHandler *)&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD]),
				BROWSERLIB_RENDERINGMODE_DESKTOP);
		
		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				(TFocusHandler *)&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_STANDARD]),
				BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP);

		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				(TFocusHandler *)&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL]),
				BROWSERLIB_RENDERINGMODE_SMARTFIT);

		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				(TFocusHandler *)&(self->fSmartFocusHandler[SLIM_SMART_FOCUS_HANDLER_TYPE_VERTICAL]),
				BROWSERLIB_RENDERINGMODE_TEXT);
	} else {
		ok = TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				&(self->fDefaultFocusHandler),
				BROWSERLIB_RENDERINGMODE_DESKTOP);
		
		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				&(self->fDefaultFocusHandler),
				BROWSERLIB_RENDERINGMODE_MOBILE_DESKTOP);

		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				&(self->fDefaultFocusHandler),
				BROWSERLIB_RENDERINGMODE_SMARTFIT);

		ok = ok && TBrowserLib_SetFocusHandlerWithRenderingMode(self,
				&(self->fDefaultFocusHandler),
				BROWSERLIB_RENDERINGMODE_TEXT);
	}

	if (ok!=slim_false) {
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

SLIM_API slim_bool
TBrowserLib_IsSmartFocusHandlerEnabled(TBrowserLib* self)
{
	TFocusHandler* handler = slim_nil;
	slim_bool enabled = slim_false;

	handler = TBrowserLib_FocusHandlerWithRenderingMode(self, BROWSERLIB_RENDERINGMODE_DESKTOP);
	if (handler!=&(self->fDefaultFocusHandler)) {
		enabled = slim_true;
	} else {
		enabled = slim_false;
	}

	return enabled;
}

static slim_bool
TBrowserLib_WindowIsSmartFocusHandlerEnabled(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibWindow *lw;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
	/*TFocusHandler *handler = slim_nil;*/
#else
	TFocusHandler *handler = slim_nil;
#endif

	lw = TBrowserLib_FindLibWindow(self, in_window);

	if (lw == slim_nil) {
		return slim_false;
	}
	if (lw->fFocusHandler[BROWSERLIB_RENDERINGMODE_DESKTOP] == &(self->fDefaultFocusHandler)) {
		return slim_false;
	}
	return slim_true;
}

#define IS_KEYCODE_SCROLLMOVE(code) ((code) == SLIM_VK_TAB || (code) == SLIM_VK_PAGE_UP || (code) == SLIM_VK_PAGE_DOWN || (code) == SLIM_VK_END || (code) == SLIM_VK_HOME || (code) == SLIM_VK_LEFT || (code) == SLIM_VK_UP || (code) == SLIM_VK_RIGHT || (code) == SLIM_VK_DOWN)
#define BrowserLib_IsAvailableVP(self) \
	(((self)->fKeyCode == SLIM_VK_ENTER || (self)->fKeyCode == SLIM_VK_UP || (self)->fKeyCode == SLIM_VK_DOWN || \
	  (self)->fKeyCode == SLIM_VK_RIGHT || (self)->fKeyCode == SLIM_VK_LEFT) ? slim_true : slim_false)

static slim_int
TBrowserLib_UpdatePointerPosition(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, slim_int in_keycode)
{
	TBrowserLibMouseEvent event, *last_event;
	TBrowserLibWindow *libwnd;
	slim_int ret;

	libwnd = TBrowserLib_FindLibWindow(self, in_window);
	SLIM_ASSERT(libwnd != slim_nil);
	ret = SLIM_E_GENERIC;
	switch (libwnd->fPointerMode) {
	case BROWSERLIB_POINTERMODE_VP:
#ifndef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
		ret = SLIM_E_OK; /* do nothing */
#else
		switch (in_keycode) {
		case SLIM_VK_HOME:
		case SLIM_VK_END:
		case SLIM_VK_PAGE_UP:
		case SLIM_VK_PAGE_DOWN:
			{
				slim_bool ok;
				slim_int x, y;
				TPointerHandler *pointer_handler;
				pointer_handler = TBrowser_PlateVP_PointerHandler(TBrowserWindow_Browser(in_window));
				ok = TPointerHandler_GetPointerStates(pointer_handler, in_window, &x, &y, slim_nil, slim_nil);
				if (ok) {
					TPointerHandler_WindowMoveCursorTo(pointer_handler, in_window, x, y);
					ret = SLIM_E_OK;
				}
			}
			break;
		default:
			ret = SLIM_E_OK; /* do nothing for other keys */
			break;
		}
#endif /* end BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
		break;
	case BROWSERLIB_POINTERMODE_NORMAL:
		ret = SLIM_E_OK; /* do nothing */
		break;
	case BROWSERLIB_POINTERMODE_DEVICE:
		if (!IS_KEYCODE_SCROLLMOVE(in_keycode)) {
			ret = SLIM_E_OK; /* do nothing for other keys */
			break;
		}
		last_event = TBrowserLib_WindowLastMouseEvent(self, in_window); /* accessing without memory allocation is safe */
		event.fID = SLIM_EVENT_MOUSEMOVE;
		event.fX = last_event->fX;
		event.fY = last_event->fY;
		event.fModifiers = last_event->fModifiers;
		ret = TBrowserLib_WindowEmitMouseEvent(self, in_window, in_handler, &event);
		break;
	case BROWSERLIB_POINTERMODE_UNUSED:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ret;
}

static slim_int
TPageDepot_ProcessAllPageEvent(TPageDepot *self)
{
	TPageEvent *event;
	slim_pix pix, next;
	slim_int poll, sleep, min_sleep;

	if (self->fEventList == slim_pix_nil)
		return SLIM_INT_MAX;
	min_sleep = SLIM_INT_MAX;
	pix = TPageDepot_FirstChild(self, self->fEventList);
	while (pix != slim_pix_nil) {
		event = TPageDepot_LockItem(self, pix);
		poll = TPageDepot_EventProgress(self, pix, event, &sleep);
		next = TPageDepotItem_NextItem(event);
		TPageDepot_UnlockItem(self, pix);
		min_sleep = SLIM_MIN(min_sleep, sleep);
		if (poll != SLIM_POLL_DONE) {
			break;
		}
		TPageDepot_RemoveItem(self, pix);
		pix = next;
	}
	return min_sleep;
}

static slim_int
TBrowserLib_ProcessAllPageEvent(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageEditor *editor;
	slim_int ret;

	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
	}
	SLIM_ASSERT(pane != slim_nil);
	depot = &pane->fPageDepot;
	editor = &pane->fPageLayout.fPageEditor;
	ret = SLIM_INT_MAX;

	/* To avoid crash, check PageDepot is available or not. */
	if ((pane->fContent != slim_nil)
	 && (TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
	 && (editor->fContextRoot != slim_nil)) {
		/* TPageDepot_Start() has been completed. */
		ret = TPageDepot_ProcessAllPageEvent(depot);
	}
	return ret;
}

SLIM_API slim_int
TBrowserLib_WindowEmitMouseEvent(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, TBrowserLibMouseEvent *in_event)
{
	TAWSEventListener listener;
	TBrowserPane *pane;
	TBrowserLibMouseEvent *event;
	slim_int sleep, res;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_handler != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(in_event != slim_nil);

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	if (TBrowserLib_PlateVP_WindowIsEnableVP(self, in_window)) {
		return SLIM_E_GENERIC;
	}
#endif

#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(pane != slim_nil);
	TPWSPaneEventListener_Initialize(&listener, pane);
#else
	pane = TBrowserWindow_FocusedPane(in_window);
	if (pane == slim_nil) {
		pane = TBrowserWindow_RootPane(in_window);
		SLIM_ASSERT(pane != slim_nil);
	}
	TAWSPaneEventListener_Initialize(&listener, pane);
#endif
	res = SLIM_E_OK;
	switch (in_event->fID){
	default:
		res = SLIM_E_INVAL;
		break;
	case SLIM_EVENT_MOUSEDOWN:
#ifdef PLATE_CONFIG_USE_TOOLTIP
		TPWSContext_ClearToolTip(TBrowserWindow_GetPWSContext(in_window));
#endif
		TUIEventHandler_EmitMouseDownEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fButtonID, in_event->fModifiers, in_event->fDetail);
		break;
	case SLIM_EVENT_MOUSEUP:
		TUIEventHandler_EmitMouseUpEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fButtonID, in_event->fModifiers, in_event->fDetail);
		break;
	case SLIM_EVENT_MOUSEMOVE:
		TUIEventHandler_EmitMouseMoveEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fModifiers);
		break;
	case SLIM_EVENT_MOUSEWHEEL:
		TUIEventHandler_EmitMouseWheelEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fModifiers, in_event->fWheelDelta, in_event->fDetail);
		break;
	case SLIM_EVENT_CLICK:
#ifdef PLATE_CONFIG_USE_TOOLTIP
		TPWSContext_ClearToolTip(TBrowserWindow_GetPWSContext(in_window));
#endif
		TUIEventHandler_EmitClickEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fButtonID, in_event->fModifiers, in_event->fDetail);
		break;
	case SLIM_EVENT_DBLCLICK:
#ifdef PLATE_CONFIG_USE_TOOLTIP
		TPWSContext_ClearToolTip(TBrowserWindow_GetPWSContext(in_window));
#endif
		TUIEventHandler_EmitDblClickEvent(in_handler, &listener, in_event->fX, in_event->fY, in_event->fButtonID, in_event->fModifiers);
		break;
	}
#ifdef SLIM_CONFIG_USE_PLATE
	TPWSEventListener_Finalize(&listener);
#else
	TAWSEventListener_Finalize(&listener);
#endif

	event = TBrowserLib_WindowLastMouseEvent(self, in_window); /* temporary use is safe */
	event->fX = in_event->fX;
	event->fY = in_event->fY;
	event->fModifiers = in_event->fModifiers;
	sleep = TBrowserLib_ProcessAllPageEvent(self, in_window);
	if (sleep == 0) {
		BrowserLib_WakeUpCallback((slim_opaque)self);
	}

	return res;
}

#ifdef BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY
/* memory crisis recovery */
struct TMemoryCrisisRecoveryInfo_ {
	TURLString fSafePage;

	slim_bool fIsCurrentPageSafe;

	slim_bool fMemoryCrisisOccurred;
	slim_bool fContentErrorOccurred;

	slim_bool fRecovering;
};
typedef struct TMemoryCrisisRecoveryInfo_ TMemoryCrisisRecoveryInfo;

struct TMemoryCrisisRecovery_LocalParam_ {
	TBRLocalParam fBase;
	TMemoryCrisisRecoveryInfo fInfo;
};
typedef struct TMemoryCrisisRecovery_LocalParam_ TMemoryCrisisRecovery_LocalParam;

static void
TMemoryCrisisRecoveryInfo_Initialize(TMemoryCrisisRecoveryInfo* self)
{
	slim_memset((void *)self, 0, sizeof(TMemoryCrisisRecoveryInfo));

	return;
}

static void
TMemoryCrisisRecoveryInfo_Finalize(TMemoryCrisisRecoveryInfo* in_info)
{
	if (in_info) {
		if (in_info->fSafePage) {
			TURLString_Delete(in_info->fSafePage);
		}
	}
}

static void
TMemoryCrisisRecovery_LocalParam_Tidy(TBRLocalParam *iself)
{
	TMemoryCrisisRecovery_LocalParam *self = (TMemoryCrisisRecovery_LocalParam*)iself;

	TMemoryCrisisRecoveryInfo_Finalize(&self->fInfo);
}

static slim_bool
TMemoryCrisisRecovery_LocalParam_Initialize(TMemoryCrisisRecovery_LocalParam *self)
{
	slim_memset(self, 0, sizeof(TMemoryCrisisRecovery_LocalParam));

	TBRLocalParam_Init(&self->fBase,
					   BROWSERLIB_BRWINLCPRM_MEMORYCRISIS_INFO,
					   TMemoryCrisisRecovery_LocalParam_Tidy);
	TMemoryCrisisRecoveryInfo_Initialize(&self->fInfo);
	return slim_true;
}

static slim_bool
TBrowserWindow_MemoryCrisisRecovery_Init(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TBrowserLib *brwlib;
	TMemoryCrisisRecovery_LocalParam param;
	slim_pix pix;
	slim_bool ret;


#ifdef SLIM_CONFIG_DEBUG
	pix = TBrowser_FindLocalParam(in_browser, BROWSERLIB_BRWINLCPRM_MEMORYCRISIS_INFO);
	SLIM_ASSERT(pix == slim_pix_nil);
#endif

	if (!TMemoryCrisisRecovery_LocalParam_Initialize(&param))
		return slim_false;
	pix = TBrowserWindow_AppendLocalParam(self, (void*)&param, sizeof(param));
	if (pix == slim_pix_nil) {
		goto failed;
	}

	/* delegate to next initialization */
	brwlib = TBrowser_BrowserLib(in_browser);
	SLIM_ASSERT(brwlib != slim_nil);

	if (brwlib->fMemoryCrisisReserveContext.fBrowserWindow_BackupInitProc != slim_nil) {
		ret = (*brwlib->fMemoryCrisisReserveContext.fBrowserWindow_BackupInitProc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
		if (!ret)
			goto failed;
	}
	return slim_true;

failed:
	TBRLocalParam_Tidy(&param.fBase);
	/* leave appended param */
	return slim_false;
}

slim_bool
TBrowserLib_MemoryCrisisRecovery_Initialize(TBrowserLib *self)
{
	TBrowser *browser;

	browser = self->fBrowser;
	self->fMemoryCrisisReserveContext.fBrowserWindow_BackupInitProc = browser->fBrowserWindowClass.fInitProc;
	browser->fBrowserWindowClass.fInitProc = TBrowserWindow_MemoryCrisisRecovery_Init;
	self->fMemoryCrisisReserveContext.fMemoryCrisisReserveSize = 0;
	self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = slim_nil;
	self->fMemoryCrisisReserveContext.fIsMemoryCrisisRecovered = slim_false;
	return slim_true;
}

void
TBrowserLib_MemoryCrisisRecovery_Finalize(TBrowserLib *self)
{
	if (self->fMemoryCrisisReserveContext.fMemoryCrisisReserve != slim_nil) {
		slim_handle_free(self->fMemoryCrisisReserveContext.fMemoryCrisisReserve);
		self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = slim_nil; /* for safe */
	}
}

static TMemoryCrisisRecoveryInfo*
TBrowserWindow_MemoryCrisisRecoveryInfo(TBrowserWindow* in_window)
{
	TMemoryCrisisRecoveryInfo *info = slim_nil;
	slim_pix pix = slim_pix_nil;
	TDataArena *arena = slim_nil;
	TMemoryCrisisRecovery_LocalParam *ref = slim_nil;

	if (!in_window) {
		return slim_nil;
	}

	pix = TBrowserWindow_FindLocalParam(in_window, BROWSERLIB_BRWINLCPRM_MEMORYCRISIS_INFO);
	if (pix != slim_pix_nil) {
		arena = &in_window->fApp->fDataArena;
		ref = (TMemoryCrisisRecovery_LocalParam*)TDataArena_LocateItem(arena, pix);
		SLIM_ASSERT(ref);

		info = &(ref->fInfo);
		TDataArena_UnlocateItem(arena, pix);
	}
	return info;
}

static slim_bool
TBrowserLib_MemoryCrisisRecoveryInfo_IsSafePage(TBrowserLib* self)
{
	TBrowserCommand_SetLocation* cmd = slim_nil;
	TContentRequest* req = slim_nil;

	cmd = &self->fCmd->u.SetLocation;
	req = &cmd->fContentRequest;

	if (!req->fURL) {
		/* not safe: no url available */
		return slim_false;
	}
	if (!TURLString_IsHTTP(req->fURL)) {
		/* not safe: not http (https, about, file, etc...) */
		return slim_false;
	}
	if (req->fMethod != SLIM_HTTP_METHOD_GET) {
		/* not safe: POST, CONNECT, etc... */
		return slim_false;
	}
	if (TContentRequest_IsFormSubmit(req)) {
		/* not safe: form submission may occur */
		return slim_false;
	}

	return slim_true;
}

void
TBrowserLib_MemoryCrisisRecoveryInfo_SetSafePage(TBrowserLib* self, TBrowserCommand_SetLocation *in_cmd, slim_bool in_safe)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;
	TBrowserPane* pane = slim_nil;
	TBrowserWindow* window = slim_nil;

	pane = in_cmd->fBrowserPane;
	if (!pane) {
		/* no pane specified */
		return;
	}
	window = TBrowserPane_BrowserWindow(pane);
	if (!window) {
		return;
	}
	info = TBrowserWindow_MemoryCrisisRecoveryInfo(window);
	if (!info) {
		return;
	}

	info->fIsCurrentPageSafe = in_safe;
}

void
TBrowserLib_MemoryCrisisRecoveryInfo_SetMemoryCrisisOccurred(TBrowserLib* self, TBrowserWindow *in_window, slim_bool in_occurred)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;
	TBrowserWindow* window = slim_nil;
	TBrowserLibWindow *win=slim_nil, *start=slim_nil;

	if (in_window) {
		window = in_window;
	} else {
		win = start = self->fLibWindow;
		if (!start) {
			/* no windows available */
			return;
		}
		window = start->fBrowserWindow;
		if (!window) {
			/* window already deleted */
			return;
		}
	}

	do {
		if (!TBrowserWindow_IsViewerMode(window)) {
			info = TBrowserWindow_MemoryCrisisRecoveryInfo(window);
			if (info) {
				info->fMemoryCrisisOccurred = in_occurred;
			}
		}
		if (in_window) {
			return;
		}
		win = win->fNext;
		if (!win) {
			return;
		}
		window = win->fBrowserWindow;
	} while (win!=start);
}

void
TBrowserLib_MemoryCrisisRecoveryInfo_SetContentErrorOccurred(TBrowserLib* self, TBrowserWindow *in_window, slim_bool in_occurred)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;
	TBrowserWindow* window = slim_nil;
	TBrowserLibWindow *win=slim_nil, *start=slim_nil;

	if (in_window) {
		window = in_window;
	} else {
		win = start = self->fLibWindow;
		if (!start) {
			/* no windows available */
			return;
		}
		window = start->fBrowserWindow;
		if (!window) {
			/* window already deleted */
			return;
		}
	}

	do {
		if (!TBrowserWindow_IsViewerMode(window)) {
			info = TBrowserWindow_MemoryCrisisRecoveryInfo(window);
			if (info) {
				info->fContentErrorOccurred = in_occurred;
			}
		}
		if (in_window) {
			return;
		}
		win = win->fNext;
		if (!win) {
			return;
		}
		window = win->fBrowserWindow;
	} while (win!=start);
}

void
TBrowserLib_MemoryCrisisWindowAbort(TBrowserLib* self, TBrowserWindow *in_window)
{
	TBrowserWindow* window = slim_nil;
	TBrowserLibWindow *win=slim_nil, *start=slim_nil;

	if (in_window) {
		window = in_window;
	} else {
		win = start = self->fLibWindow;
		if (!start) {
			/* no windows available */
			return;
		}
		window = start->fBrowserWindow;
		if (!window) {
			/* window already deleted */
			return;
		}
	}

	if (self->fMemoryCrisisReserveContext.fMemoryCrisisReserve != slim_nil) {
		slim_handle_free(self->fMemoryCrisisReserveContext.fMemoryCrisisReserve);
		self->fMemoryCrisisReserveContext.fMemoryCrisisReserve = slim_nil;
	}

	do {
		TBrowserLib_Abort(self, window);
		TBrowser_WindowAbortScript(TBrowserLib_Browser(self), window);
		if (in_window) {
			return;
		}
		win = win->fNext;
		if (!win) {
			return;
		}
		window = win->fBrowserWindow;
	} while (win!=start);
}

static slim_bool
TBrowserLib_MemoryCrisisRecovery_ReallocateMemoryCrisisReserve(TBrowserLib* self)
{
	TBrowser* browser = TBrowserLib_Browser(self);

	if (browser->fMemoryCrisisReserve) {
		return slim_true;
	}
	browser->fMemoryCrisisReserve = slim_handle_alloc(SLIM_CONFIG_BROWSER_MEMORY_CRISIS_RESERVE);
	if (browser->fMemoryCrisisReserve == slim_nil)
		return slim_false;

	return slim_true;
}

void
TBrowserLib_MemoryCrisisRecoveryInfo_UpdateInfo(TBrowserLib* self, TBrowserCommand_SetLocation *in_cmd)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;
	TURLString url = slim_nil;
	TBrowserPane* pane = slim_nil;
	TBrowserWindow* window = slim_nil;
	slim_bool byuser = slim_true;

	pane = in_cmd->fBrowserPane;

	if (!pane) {
		/* no pane specified */
		return;
	}

	window = TBrowserPane_BrowserWindow(pane);

	if (!(window && TBrowserWindow_RootPane(window)==pane)) {
		/* only checks for root-pane */
		/* child panes (frame, iframs) shouldn't be candidate for safe-page */
		return;
	}
	if (TBrowserWindow_IsViewerMode(window)) {
		/* ignore the case of viewer mode */
		return;
	}

	info = TBrowserWindow_MemoryCrisisRecoveryInfo(window);
	if (!info) {
		return;
	}

	url = TBrowserPane_URL(pane);

	/* whether the "current" page can be safe-page */
	if (TContentRequest_By(&(in_cmd->fContentRequest))&SLIM_CONTENT_BY_USER) {
		if (info->fRecovering) {
			info->fRecovering = slim_false;
			byuser = slim_false;
		} else {
			/* this page-transition may occurred by user's interaction */
			byuser = slim_true;
		}
	} else {
		/* this page-transition may be occurred automatically (script, redirect, etc...) */
		byuser = slim_false;
	}
	if (url && byuser && info->fIsCurrentPageSafe &&
		!info->fMemoryCrisisOccurred &&
		!info->fContentErrorOccurred) {
		TURLString nurl = slim_nil;
		/* store current url as safe page */
		if (info->fSafePage) {
			TURLString_Delete(info->fSafePage);
		}

		/* the last page was safe-page */
		nurl = URLString_NewUS(url);
		if (nurl) {
			info->fSafePage = nurl;
		}
	}

	/* whether request url can be a candidate of safe-page */
	if (TBrowserLib_MemoryCrisisRecoveryInfo_IsSafePage(self)) {
		/* the next page is a candidate of safe page */
		info->fIsCurrentPageSafe = slim_true;
	} else {
		/* the next page should not be a candidate of safe page */
		info->fIsCurrentPageSafe = slim_false;
	}

	info->fMemoryCrisisOccurred = slim_false;
	info->fContentErrorOccurred = slim_false;

	TBrowserLib_MemoryCrisisRecovery_ReallocateMemoryCrisisReserve(self);
	/* just ignore the error... */
}

static slim_bool
TBrowserLib_MemoryCrisisRecovery_BackToSpecifiedURL(TBrowserLib* self, TBrowserWindow* in_window, TURLString in_url)
{
	TBrowser* browser = slim_nil;
	slim_int i=0;
	slim_bool found = slim_false;
	TURLString url = slim_nil;
	slim_int type = 0;

	if (TBrowserWindow_IsViewerMode(in_window)) {
		return slim_false;
	}

	browser = TBrowserLib_Browser(self);

	while (!found) {
		i--;
		if (!TBrowserLib_HistoryCanBackForw(self, in_window, i, &url, slim_nil, slim_nil)) {
			return slim_false;
		}
		if (!url) {
			continue;
		}
		found = TURLString_CompareUS(in_url, url, SLIM_URLSS_CMP_ALL);
		TURLString_Delete(url);
		url = slim_nil;
	}

	/* force obtain from network to omit urgy errors... */

	type = BrowserHistory_CacheMode(&browser->fBrowserHistoryClass);
	BrowserHistory_SetCacheMode(&browser->fBrowserHistoryClass, SLIM_CONTENT_CACHE_NOCACHE);

	TBrowser_WindowHistoryBackForw(browser, in_window, i);

	BrowserHistory_SetCacheMode(&browser->fBrowserHistoryClass, type);

	return slim_true;
}

/* APIs */

SLIM_API slim_bool
TBrowserLib_IsRecoveringMemoryCrisis(TBrowserLib* self, TBrowserWindow* in_window)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;

	if (!in_window) {
		return slim_false;
	}

	if (TBrowserWindow_IsViewerMode(in_window)) {
		return slim_false;
	}

	info = TBrowserWindow_MemoryCrisisRecoveryInfo(in_window);
	if (!info) {
		return slim_false;
	}

	return info->fRecovering;
}

SLIM_API slim_bool
TBrowserLib_RecoverMemoryCrisis(TBrowserLib* self, TBrowserWindow* in_window)
{
	TMemoryCrisisRecoveryInfo* info = slim_nil;
	slim_bool result = slim_false;

	if (!in_window) {
		return slim_false;
	}

	if (TBrowserWindow_IsViewerMode(in_window)) {
		return slim_false;
	}

	/* at least, windowclear should be done */
	TBrowserLib_ZapRequestInclusion(self, in_window);
	if (!TBrowserLib_WindowClear(self, in_window)) {
		return slim_false;
	}

	info = TBrowserWindow_MemoryCrisisRecoveryInfo(in_window);
	if (!info) {
		return slim_false;
	}

	if (!info->fSafePage) {
		return slim_false;
	}
	result = TBrowserLib_MemoryCrisisRecovery_BackToSpecifiedURL(self, in_window, info->fSafePage);
	if (!result) {
		return slim_false;
	}
	info->fRecovering = slim_true;
	return slim_true;
}

SLIM_API slim_bool
TBrowserLib_IsMemoryCrisisRecovered(TBrowserLib *self)
{
	return self->fMemoryCrisisReserveContext.fIsMemoryCrisisRecovered;
}
#endif /* BROWSERLIB_CONFIG_USE_MEMORYCRISISRECOVERY */

static void
TBrowserLib_KeyRepeatProc(slim_opaque in_arg)
{
	TKeyRepeatArg *arg;
	TBrowserLib *blib;
	TUIEventHandler *handler;
	TAWSEventListener *listener;
	TBrowserTimer id;
	TBrowserLibKeyEvent *event;

	arg = (TKeyRepeatArg *)in_arg;
	blib = arg->fBrowserLib;
	listener = &arg->fListener;
	handler = arg->fHandler;
	event = &arg->fEvent;
	id = blib->fKeyRepeatTimerId;

	if (handler) {
		TUIEventHandler_EmitKeyCharEvent(handler, listener, event->fKeyChar, event->fModifiers);
		TUIEventHandler_EmitKeyDownEvent(handler, listener, event->fKeyCode, event->fModifiers);
	}
	TBrowserTimerImpl_KillTimer(&blib->fTimerImpl, id);
	id = TBrowserTimerImpl_SetTimer(&blib->fTimerImpl, arg->fDelay, TBrowserLib_KeyRepeatProc, (slim_opaque)arg);
	blib->fKeyRepeatTimerId = id;
}

void
TBrowserLib_EndKeyRepeat(TBrowserLib *self)
{	
	TKeyRepeatArg *arg;
	if ((slim_int)self->fKeyRepeatTimerId < 0)
		return;

	TBrowserTimerImpl_KillTimer(&self->fTimerImpl, self->fKeyRepeatTimerId);

	arg = &self->fKeyRepeatTimerArg;
	TPWSEventListener_Finalize(&arg->fListener);
	slim_memset(arg, 0, sizeof(TKeyRepeatArg));
	self->fKeyRepeatTimerId = (slim_opaque)-1;
}

void
TBrowserLib_StartKeyRepeat(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, TBrowserLibKeyEvent *in_event, slim_int in_init_delay, slim_int in_delay)
{
	TKeyRepeatArg *arg;
	TBrowserTimer id;

	SLIM_ASSERT(self);
	SLIM_ASSERT(in_window);
	SLIM_ASSERT(in_handler);
	SLIM_ASSERT(in_event);

	if (self == slim_nil || in_window == slim_nil || in_handler == slim_nil || in_event == slim_nil)
		return;
	if (in_init_delay <= 0 && in_delay <= 0)
		return;
	if (in_event->fKeyCode != SLIM_VK_LEFT && in_event->fKeyCode != SLIM_VK_RIGHT && in_event->fKeyCode != SLIM_VK_UP && in_event->fKeyCode != SLIM_VK_DOWN
		&& in_event->fKeyCode != SLIM_VK_PAGE_DOWN && in_event->fKeyCode != SLIM_VK_PAGE_UP)
		return;

	TBrowserLib_EndKeyRepeat(self);

	arg = &self->fKeyRepeatTimerArg;

	arg->fBrowserLib = self;
	arg->fDelay = in_delay;
	TPWSWindowEventListener_Initialize(&arg->fListener, in_window);
	arg->fHandler = in_handler;
	slim_memcpy(&arg->fEvent, in_event, sizeof(arg->fEvent));
	id = TBrowserTimerImpl_SetTimer(&self->fTimerImpl, in_init_delay, TBrowserLib_KeyRepeatProc, (slim_opaque)arg);
	self->fKeyRepeatTimerId = id;
}

SLIM_API slim_int
TBrowserLib_WindowEmitKeyEvent(TBrowserLib *self, TBrowserWindow *in_window, TUIEventHandler *in_handler, TBrowserLibKeyEvent *in_event)
{
	TBrowserLibWindow *lw;
	TAWSEventListener *listener;
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	slim_int sleep;
#endif

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_handler != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(in_event != slim_nil);

	if (!(in_event->fID == SLIM_EVENT_KEYPRESS || in_event->fID == SLIM_EVENT_KEYRELEASE)) {
		return SLIM_E_INVAL;
	}

	lw = TBrowserLib_FindLibWindow(self, in_window);
	listener = &lw->fKeyEventListener;
	if (in_event->fID == SLIM_EVENT_KEYPRESS) {
#ifdef PLATE_CONFIG_USE_TOOLTIP
		TPWSContext_ClearToolTip(TBrowserWindow_GetPWSContext(in_window));
#endif
		TBrowserLib_StartKeyRepeat(self, in_window, in_handler, in_event, TBrowserLib_PropertyKeyRepeatInitialDelay(self), TBrowserLib_PropertyKeyRepeatDelay(self));
		TUIEventHandler_EmitKeyDownEvent(in_handler, listener, in_event->fKeyCode, in_event->fModifiers);
		TUIEventHandler_EmitKeyCharEvent(in_handler, listener, in_event->fKeyChar, in_event->fModifiers);
		if (IS_KEYCODE_SCROLLMOVE(in_event->fKeyCode)) {
			TBrowserLib_UpdatePointerPosition(self, in_window, in_handler, in_event->fKeyCode);
		}
	} else if (in_event->fID == SLIM_EVENT_KEYRELEASE) {
		TBrowserLib_EndKeyRepeat(self);
		TUIEventHandler_EmitKeyUpEvent(in_handler, listener, in_event->fKeyCode, in_event->fModifiers);
		if (IS_KEYCODE_SCROLLMOVE(in_event->fKeyCode)) {
			TBrowserLib_UpdatePointerPosition(self, in_window, in_handler, in_event->fKeyCode);
		}
	}
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	if (TBrowserLib_PlateVP_WindowIsEnableVP(self, in_window)) {
		sleep = TBrowserLib_ProcessAllPageEvent(self, in_window);
		if (sleep == 0) {
			BrowserLib_WakeUpCallback((slim_opaque)self);
		}
	}
#endif
	return SLIM_E_OK;
}

SLIM_API void
TBrowserLib_EnableHTTPByteRangeRequest(TBrowserLib* self, slim_bool in_enable)
{
	THTTPStreamClass* classe = slim_nil;
	classe = &TBrowserLib_Browser(self)->fHTTPChannelClass.fStreamClass;

	THTTPHdrRestriction_Set(&classe->fReqHdrRestriction, SLIM_TKID_HPHDR_If_Range_, in_enable);
	THTTPHdrRestriction_Set(&classe->fReqHdrRestriction, SLIM_TKID_HPHDR_Range_, in_enable);

	TBrowserLib_PropertyEnableHTTPByteRangeRequest(self, in_enable);
}

SLIM_API slim_bool
TBrowserLib_HTTPByteRangeRequest(TBrowserLib* self)
{
	return TBrowserLib_PropertyHTTPByteRangeRequest(self);
}

SLIM_API slim_bool
TBrowserLib_WindowIsPageLayOutStarted(TBrowserLib *self, TBrowserWindow* in_window)
{
	TBrowserPane* pane = slim_nil;
	TPageLayout* layout = slim_nil;

	SLIM_ASSERT(in_window);

	pane = TBrowserWindow_RootPane(in_window);
	if (!pane) {
		return slim_false;
	}
	layout = &(pane->fPageLayout);
	if (!layout) {
		return slim_false;
	}

	if (layout->fDocumentHeight > 0 && (layout->fFlag & SLIM_LAYOUT_STARTED)) {
		return slim_true;
	} else {
		return slim_false;
	}
}

SLIM_API slim_bool
TBrowserLib_IsPageLayOutStarted(TBrowserLib *self)
{
	TBrowserWindowClass *classe = slim_nil;
	TBrowserWindow *window = slim_nil;

	classe = &self->fBrowser->fBrowserWindowClass;
	window = classe->fBrowserWindow;
	return TBrowserLib_WindowIsPageLayOutStarted(self, window);
}

SLIM_API slim_int
TBrowserLib_OverwriteRedirectURL(TBrowserLib* self, slim_char *in_url)
{
	TURLString new_url = slim_nil;
	TURLString url = TBrowserLib_RedirectURL(self);

	if (!url || !in_url) {
		TBrowserLib_SetRedirectURL(self, slim_nil);
		return SLIM_E_INVAL;
	}

	if (self->fCmd->fCommandID != SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG) {
		TBrowserLib_SetRedirectURL(self, slim_nil);
		return SLIM_E_GENERIC;
	}

	new_url = URLString_NewCS(in_url);

	if (!new_url) {
		TBrowserLib_SetRedirectURL(self, slim_nil);
		return SLIM_E_NOMEM;
	}

	TBrowserLib_SetRedirectURL(self, new_url);

	return SLIM_E_OK;
}

/* ugh!; this function should be removed to proper source: slim_content.c ? */
static void
TContentSpecList_ForceExpire(TContentSpecList *self, slim_pix in_first)
{
	slim_time expires;
	TContentSpec cur;
	slim_pix pix;

	pix = in_first;
	expires.day = expires.msec = 0;
	while (pix != slim_pix_nil) {
		TContentSpecList_GetItem(self, pix, &cur);
		TContentSpec_SetExpiresX(cur, SLIM_CONTENT_EXPIRE_VALID, &expires);
		TContentSpec_SetExpired(cur, slim_true);
		pix = TContentSpecList_NextItem(self, pix);
	}
}

SLIM_API void
TBrowserLib_ClearL0Cache(TBrowserLib *self)
{
	TBrowser *browser;
	TContentSpecList *list;

	browser = TBrowserLib_Browser(self);
	list = &browser->fContentClass.fContentSpecList;
	TContentSpecList_ForceExpire(list, TContentSpecList_FirstItem(list));
	TContentSpecList_ForceExpire(list, TContentSpecList_DoneSpecPix(list));
}

SLIM_API slim_int 
TBrowserLib_WindowPageLoad(
	TBrowserLib *self, 
	TBrowserWindow *in_window, 
	slim_int in_len, 
	slim_char *in_buf)
{
	return TBrowserLib_WindowPageLoadX(self, in_window, in_len, in_buf, SLIM_PAGESAVE_FORMAT_SLIM);
}

SLIM_API slim_int
TBrowserLib_WindowPageLoadMHT(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_len, slim_char *in_buf)
{
	return TBrowserLib_WindowPageLoadX(self, in_window, in_len, in_buf, SLIM_PAGESAVE_FORMAT_MHT);
}

SLIM_API slim_int 
TBrowserLib_WindowFocusedAnchorURL(TBrowserLib *self, TBrowserWindow *in_window, slim_char *out_buf, slim_int *inout_buf_len)
{
	TBrowser *browser;
	TBrowserPane *pane;
#ifdef SLIM_CONFIG_USE_WML
	slim_pix focus_pix, outline_pix, go_elem_pix;
#else
	slim_pix focus_pix, outline_pix;
#endif
	TOutlineItem *item;
	TPageOutline *outline; 
	slim_int href_off, href_len, err, len, schemeid;
	slim_char *s;
	TURLString url;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(inout_buf_len != slim_nil);
	if (inout_buf_len == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (out_buf != slim_nil) {
		SLIM_ASSERT(*inout_buf_len > 0);
		if (!(*inout_buf_len > 0)) {
			return SLIM_E_INVAL;
		}
	}

	browser = TBrowserLib_Browser(self);
	focus_pix = TBrowserLib_FocusedTarget(self, in_window, &pane);
	if (focus_pix == slim_pix_nil || slim_nil == pane) {
		return SLIM_E_GENERIC;
	}

	outline = TBrowserPane_PageOutline(pane);
	outline_pix = TPageDepot_FocusTargetOutlinePix(TBrowserPane_PageDepot(pane), focus_pix);
	item = TPageOutline_LocateItem(outline, outline_pix);
#ifdef SLIM_CONFIG_USE_WML
	if (TOutlineItem_IsWMLElement(item)) {
		if (!TPageOutline_FindWMLAttributeByTKID(outline, item->uElement.fAttrPix, SLIM_TKID_WMLAT_href, &href_off, &href_len)) {
			if (!TPageOutline_FindDescendantWMLElementByTKID(outline, outline_pix, SLIM_TKID_WMLEL_go, &go_elem_pix)) {
				TPageOutline_UnlocateItem(outline, outline_pix);
				return SLIM_E_NOTFOUND;
			}
			if (!TPageOutline_FindWMLElementAttributeByTKID(outline, go_elem_pix, SLIM_TKID_WMLAT_href, &href_off, &href_len)) {
				TPageOutline_UnlocateItem(outline, outline_pix);
				return SLIM_E_NOTFOUND;
			}
		}
	} else {
		/*
		 * If you change the below code, you must change the code between #else and #endif.
		 */
		if (!TPageOutline_FindHTMLAttributeByTKID(outline, item->uElement.fAttrPix, SLIM_TKID_HTAT_href, &href_off, &href_len)) {
			TPageOutline_UnlocateItem(outline, outline_pix);
			return SLIM_E_NOTFOUND;
		}
	}
#else
	if (!TPageOutline_FindHTMLAttributeByTKID(outline, item->uElement.fAttrPix, SLIM_TKID_HTAT_href, &href_off, &href_len)) {
		TPageOutline_UnlocateItem(outline, outline_pix);
		return SLIM_E_NOTFOUND;
	}
#endif /* SLIM_CONFIG_USE_WML */
	TPageOutline_UnlocateItem(outline, outline_pix);
	
	s = TPageOutline_LockContentString(outline, href_off);
	err = URLString_MakeAbsoluteURL(TNetDoc_BaseURL(TBrowserPane_NetDoc(pane)), s, href_len, &browser->fURLSchemeInfoClass, &url, &schemeid);
	if (err == SLIM_E_OK) {
		if (out_buf != slim_nil) {
			slim_memset(out_buf, 0, *inout_buf_len);
			len = TURLString_Length(url);
			SLIM_ASSERT(len <= *inout_buf_len);
			slim_memcpy(out_buf, TURLString_Lock(url), len);
			TURLString_Unlock(url);
		}
		*inout_buf_len = TURLString_Length(url);
		TURLString_Delete(url);
	}
	TPageOutline_UnlockContentString(outline);
	return err;
}

TBrowserPane*
TBrowserLib_WindowGetFocusedBrowserPane(TBrowserLib *self, TBrowserWindow *in_window)
{
	TFocusMoveInfo moveinfo;
	TAWSPane pws_pane;
	TBrowserLibMouseEvent *event;
	TBrowserPane *pane;
	TBrowser *browser;
	slim_int res, pointer_mode;

	pane = slim_nil;
	res = TBrowserLib_WindowPointerMode(self, in_window, &pointer_mode);
	if (res != SLIM_E_OK)
		goto end;

	browser = TBrowserWindow_Browser(in_window);
	switch (pointer_mode) {
	case BROWSERLIB_POINTERMODE_DEVICE:
		event = TBrowserLib_WindowLastMouseEvent(self, in_window);
		pws_pane = TBrowserWindow_GetPWSPaneByXY(in_window, event->fX, event->fY);
		pane = TPWSPane_GetBrowserPane(pws_pane);
		break;
	case BROWSERLIB_POINTERMODE_UNUSED: /* ugh !; is it ok ? */
		/* fall through. assume normal pointer mode if VP is not enabled */
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	case BROWSERLIB_POINTERMODE_VP:
		{
			slim_int x, y;
			TPointerHandler *handler;
			if (!TBrowser_PlateVP_WindowIsEnable(browser, in_window)) {
				goto end;
			}
			handler = TBrowser_VirtualPointer_PointerHandler(browser);
			if (slim_nil == handler) {
				goto end;
			}
			if (!TPointerHandler_GetPointerStates(handler, in_window, &x, &y, slim_nil, slim_nil)) {
				goto end;
			}
			pws_pane = TBrowserWindow_GetPWSPaneByXY(in_window, x, y);
			pane = TPWSPane_GetBrowserPane(pws_pane);
		}
		break;
#endif /* end BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
	case BROWSERLIB_POINTERMODE_NORMAL:
		TBrowser_FocusMoveInfo(browser, in_window, &moveinfo, 0, 0);
		pane = moveinfo.fFocusedPane;
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
end:
	return pane;
}

SLIM_API slim_int 
TBrowserLib_WindowFocusedImageInfo(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibImageInfo *out_info)
{
	TBrowserPane *pane;

	pane = TBrowserLib_WindowGetFocusedBrowserPane(self, in_window);
	if (pane == slim_nil)
		return SLIM_E_GENERIC;
	return TBrowserLib_PaneImageInfo(self, pane, out_info);
}

SLIM_API slim_int
TBrowserLib_WindowStartFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window, TBrowserLibImageInfo *out_info)
{
	TContent content;
	TBrowserLibWindow *lw;
	TBrowserPane *pane;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	SLIM_ASSERT(lw->fSaveImageContent == slim_nil);

	pane = TBrowserLib_WindowGetFocusedBrowserPane(self, in_window);
	if (pane == slim_nil)
		return SLIM_E_GENERIC;
	content = TBrowserLib_FindPaneImageContent(self, pane);
	if (content == slim_nil)
		return SLIM_E_NOTFOUND;
	if (out_info != slim_nil) {
		if (!TBrowserLib_PaneImageContentInfo(self,pane,content,out_info))
			return SLIM_E_GENERIC;
	}

	lw->fSaveImageContent = content;

	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowserLib_WindowFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_offset, slim_int *inout_len, slim_byte *out_buf)
{
	TBrowserLibWindow *lw;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	if (lw->fSaveImageContent == slim_nil)
		return SLIM_E_GENERIC;
	return TBrowserLib_CopyContent(self, lw->fSaveImageContent, in_offset, inout_len, out_buf);
}

SLIM_API void
TBrowserLib_WindowEndFocusedImageSave(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowserLibWindow *lw;

	lw = TBrowserLib_FindLibWindow(self, in_window);
	SLIM_ASSERT(lw->fSaveImageContent != slim_nil);

	lw->fSaveImageContent = slim_nil;
}

SLIM_API slim_int
TBrowserLib_SetWMLLooseMode(TBrowserLib *self)
{
#ifdef SLIM_CONFIG_USE_WML
	TBrowser *brw;
	brw = TBrowserLib_Browser(self);

	WMLParser_IgnoreUnknowns(&brw->fWMLParserClass, slim_true);
	WMLParser_OmitValidation(&brw->fWMLParserClass, slim_true);
	WMLParser_IgnoreGrammarError(&brw->fWMLParserClass, slim_true);
	WMLParser_PermitInvalidReference(&brw->fWMLParserClass, slim_true);
	return SLIM_E_OK;
#else
	return SLIM_E_INVAL;
#endif
}

#ifdef SLIM_CONFIG_USE_PLATE
static slim_bool
TBrowserLib_WindowIsSelectingControl(TBrowserLib* self, TBrowserWindow* in_window)
{
	TPWSContext *ctx = slim_nil;
	TPWSUIGuidanceInfo info;
	slim_bool selected = slim_false;

	ctx = TBrowserWindow_GetPWSContext(in_window);
	TPWSContext_GetUIGuidanceInfo(ctx, &info);
	if (info.fFocusedControl) {
		selected = TPWSControl_IsEditing(info.fFocusedControl);
	}

	return selected;
}
#endif /* SLIM_CONFIG_USE_PLATE */

SLIM_API slim_int
TBrowserLib_WindowUIGuidance(TBrowserLib* self, TBrowserWindow* in_window, slim_int* out_guidance)
{
	TBrowser* browser = slim_nil;
	slim_int guidance = SLIM_FLAG_NONE;

	SLIM_ASSERT(in_window != slim_nil);
	if (slim_nil == in_window) {
		return SLIM_E_INVAL;
	}
	SLIM_ASSERT(out_guidance != slim_nil);
	if (slim_nil == out_guidance) {
		return SLIM_E_INVAL;
	}

	browser = TBrowserLib_Browser(self);

#ifdef SLIM_CONFIG_USE_PLATE
	if (TBrowserLib_WindowIsSelectingControl(self, in_window)) {
		TPWSContext* ctx = slim_nil;
		TPWSUIGuidanceInfo ctrl_info;

		ctx = TBrowserWindow_GetPWSContext(in_window);
		TPWSContext_GetUIGuidanceInfo(ctx, &ctrl_info);
		if(ctrl_info.fOperable & PLATE_UIGUIDANCE_FLAG_UP){
			guidance |= BROWSERLIB_UIGUIDANCE_UP;
		}
		if(ctrl_info.fOperable & PLATE_UIGUIDANCE_FLAG_DOWN){
			guidance |= BROWSERLIB_UIGUIDANCE_DOWN;
		}
		if(ctrl_info.fOperable & PLATE_UIGUIDANCE_FLAG_LEFT){
			guidance |= BROWSERLIB_UIGUIDANCE_LEFT;
		}
		if(ctrl_info.fOperable & PLATE_UIGUIDANCE_FLAG_RIGHT){
			guidance |= BROWSERLIB_UIGUIDANCE_RIGHT;
		}
		if(ctrl_info.fOperable & PLATE_UIGUIDANCE_FLAG_ENTER){
			guidance |= BROWSERLIB_UIGUIDANCE_SELECT;
		}
		guidance |= BROWSERLIB_UIGUIDANCE_CANCEL;
# ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
	} else if (TBrowser_PlateVP_WindowIsEnable(browser, in_window)){
		slim_int tmp_guidance = SLIM_FLAG_NONE;

		TPointerHandler_WindowGetUIGuidanceInfo(TBrowser_VirtualPointer_PointerHandler(browser), in_window, &tmp_guidance);
		if(tmp_guidance & SLIM_GUIDANCE_UP){
			guidance |= BROWSERLIB_UIGUIDANCE_UP;
		}
		if(tmp_guidance & SLIM_GUIDANCE_DOWN){
			guidance |= BROWSERLIB_UIGUIDANCE_DOWN;
		}
		if(tmp_guidance & SLIM_GUIDANCE_LEFT){
			guidance |= BROWSERLIB_UIGUIDANCE_LEFT;
		}
		if(tmp_guidance & SLIM_GUIDANCE_RIGHT){
			guidance |= BROWSERLIB_UIGUIDANCE_RIGHT;
		}
		if(tmp_guidance & SLIM_GUIDANCE_ENTER){
			guidance |= BROWSERLIB_UIGUIDANCE_SELECT;
		}
		if (TBrowserLib_IsInlineFrame(self, in_window)) {
			guidance |= BROWSERLIB_UIGUIDANCE_CANCEL;
		}
# endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
	} else
#endif /* SLIM_CONFIG_USE_PLATE */
	{
		TBrowserLibWindow* lw =  slim_nil;
		TBrowserPane *pane = slim_nil;
		TPageLayout *layout = slim_nil;
		TFocusHandler* focushandler = slim_nil;
		TFocusMoveInfo info;
		slim_int pointermode = 0;
		slim_bool up=slim_false, down=slim_false, left=slim_false, right=slim_false;

		lw = TBrowserLib_FindLibWindow(self, in_window);
		if (!lw) {
			return SLIM_E_INVAL;
		}
		pointermode = lw->fPointerMode;
		TBrowser_FocusMoveInfo(browser, in_window, &info, 0, 0);
		pane = slim_nil;
		if (pointermode == BROWSERLIB_POINTERMODE_DEVICE) {
			pane = TBrowserWindow_FocusedPane(in_window);
			if (!pane) {
				pane = TBrowserWindow_RootPane(in_window);
			}
		}
		if (pane != slim_nil) {
			slim_int disp_top, disp_left;
			slim_int width, height;
			slim_int doc_width, doc_height;

			layout = &pane->fPageLayout;
			disp_top = layout->fDisplayTop;
			disp_left = layout->fDisplayLeft;
			width = TPageLayout_ContentWidth(layout);
			height = TPageLayout_ContentHeight(layout);
			doc_width = layout->fDocumentWidth;
			doc_height = layout->fDocumentHeight;
			up = (disp_top > 0);
			down = (((doc_height - height) - disp_top) > 0);
			left = (disp_left > 0);
			right = (((doc_width - width) - disp_left) > 0);
		} else {
			if (focushandler==&(self->fDefaultFocusHandler)) {
				return SLIM_E_INVAL;
			}
			up = TBrowserLib_WindowNextGuidance(self, in_window, SLIM_UP);
			down = TBrowserLib_WindowNextGuidance(self, in_window, SLIM_DOWN);
			left = TBrowserLib_WindowNextGuidance(self, in_window, SLIM_LEFT);
			right = TBrowserLib_WindowNextGuidance(self, in_window, SLIM_RIGHT);
		}
		if (up) {
			guidance |= BROWSERLIB_UIGUIDANCE_UP;
		}
		if (down) {
			guidance |= BROWSERLIB_UIGUIDANCE_DOWN;
		}
		if (left) {
			guidance |= BROWSERLIB_UIGUIDANCE_LEFT;
		}
		if (right) {
			guidance |= BROWSERLIB_UIGUIDANCE_RIGHT;
		}
		if (info.fFocusedTargetViewable) {
			guidance |= BROWSERLIB_UIGUIDANCE_SELECT;
		}
		if (TBrowserLib_IsInlineFrame(self, in_window)) {
			guidance |= BROWSERLIB_UIGUIDANCE_CANCEL;
		}
	}

	*out_guidance = guidance;
	return SLIM_E_OK;
}

SLIM_API void
TBrowserLib_SetNotifyFocusMoveProc(TBrowserLib* self, TBrowserLib_NotifyFocusMoveProc in_proc)
{
	self->fNotifyFocusMoveProc = in_proc;
}

enum {
	SLIM_PANELCPRM_CONTENT_REQUEST = SLIM_BRLCPRM_PANE_start + 2000,	/* Ugh!: */
	SLIM_PANELCPRMS
};

typedef struct TPaneLocalParam_RequestPagePref_ TPaneLocalParam_RequestPagePref;
struct TPaneLocalParam_RequestPagePref_ {
	TPaneLocalParam fBase;
	TBrowserPane *fSrcPane;
	TContentRequest fContentRequest;
};

static slim_int
TContentRequest_Duplicate(TContentRequest *self, TContentRequest *out_request)
{
	slim_int err;

	SLIM_ASSERT(slim_nil != out_request);
	SLIM_ASSERT(slim_nil != self->fClass);
	SLIM_ASSERT(slim_nil != self->fURL);

	if (out_request == slim_nil || self->fClass == slim_nil || self->fURL == slim_nil) {
		return SLIM_E_INVAL;
	}

	err = TContentRequest_I18NInitializeUS(out_request, self->fClass, self->fFlag, self->fMethod, self->fReferer,
		self->fURL, self->fURLCharSet, self->fRefererContent);
	if(err != SLIM_E_OK)
		return err;

	if(self->fFragment) {
		out_request->fFragment = String_NewTS(self->fFragment);
		if(!out_request->fFragment)
			goto no_memory_error;
	}

	if(self->fPostData) {
		if(!TContentRequest_SetPostData(out_request, self->fPostData))
			goto no_memory_error;
	}

	if(self->fHTTPHeader) {
		out_request->fHTTPHeader = String_NewTS(self->fHTTPHeader);
		if(!out_request->fHTTPHeader)
			goto no_memory_error;
	}

	out_request->fRequestTypeFlag = self->fRequestTypeFlag;

	return SLIM_E_OK;

no_memory_error:
	TContentRequest_Finalize(out_request);
	return SLIM_E_NOMEM;
}

static void
TPaneLocalParam_RequestPagePref_Tidy(TBRLocalParam *self)
{
	TPaneLocalParam_RequestPagePref *param;
	
	param = (TPaneLocalParam_RequestPagePref*)self;
	param->fSrcPane = slim_nil;
	TContentRequest_Finalize(&param->fContentRequest);
	slim_memset(&param->fContentRequest, 0, sizeof(TContentRequest));
}

static slim_bool
TPaneLocalParam_RequestPagePref_Duplicate(TPaneLocalParam *self, TPaneLocalParam *in_new_param)
{
	TPaneLocalParam_RequestPagePref *param, *new_param;
	slim_int err;
	slim_bool ret;
	
	param = (TPaneLocalParam_RequestPagePref*)self;
	new_param = (TPaneLocalParam_RequestPagePref*)in_new_param;
	ret = slim_true;

	err = TContentRequest_Duplicate(&param->fContentRequest, &new_param->fContentRequest);
	if(err != SLIM_E_OK) {
		slim_memset(&new_param->fContentRequest, 0, sizeof(TPaneLocalParam_RequestPagePref));
		ret = slim_false;
	}
	return ret;
}

static slim_pix
TBrowserPane_PaneLocalParam_RequestPagePref(TBrowserPane *self)
{
	TPaneLocalParam_RequestPagePref param;
	slim_pix pix;
	
	pix = TBrowserPane_FindLocalParam(self, SLIM_PANELCPRM_CONTENT_REQUEST);
	if (pix != slim_pix_nil) {
		return pix;
	}
	
	if (!TPaneLocalParam_Init(&param.fBase, SLIM_PANELCPRM_CONTENT_REQUEST,
	                          TPaneLocalParam_RequestPagePref_Tidy, sizeof(TPaneLocalParam_RequestPagePref),
	                          TPaneLocalParam_RequestPagePref_Duplicate)) {
		return slim_pix_nil;
	}

	param.fSrcPane = slim_nil;
	slim_memset(&param.fContentRequest, 0, sizeof(TContentRequest));

	pix = TBrowserPane_AppendLocalParam(self, &param.fBase);
	if (pix == slim_pix_nil) {
		TBRLocalParam_Tidy((TBRLocalParam*)&param);
		return slim_pix_nil;
	}
	return pix;
}

slim_int
TBrowserLib_PrepareRetryRequest(TBrowserLib *self, TContentRequest *in_request, TBrowserPane *in_src_pane, TBrowserPane *in_target_pane)
{
	TPaneLocalParam_RequestPagePref *param;
	TContentRequest req;
	slim_pix param_pix;
	slim_int err;
	
	if (!in_request || !in_target_pane)
		return SLIM_E_GENERIC;

	TBrowserLib_SetContentErrorPane(self, in_target_pane);

	param_pix = TBrowserPane_PaneLocalParam_RequestPagePref(in_target_pane);
	if (param_pix == slim_pix_nil) {
		SLIM_ASSERT(param_pix != slim_pix_nil);
		return SLIM_E_GENERIC;
	}
	
	err = TContentRequest_Duplicate(in_request, &req);
	if (err != SLIM_E_OK) {
		return err;
	}
	
	param = (TPaneLocalParam_RequestPagePref*)TBrowser_LockLocalParam(TBrowserLib_Browser(self), param_pix);
	param->fSrcPane = in_src_pane;
	TContentRequest_Finalize(&param->fContentRequest);
	TContentRequest_Move(&param->fContentRequest, &req);
	TBrowser_UnlockLocalParam(TBrowserLib_Browser(self), param_pix);
	return SLIM_E_OK;
}

SLIM_API slim_bool
TBrowserLib_PaneRetryRequest(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	TBrowserPane *pane, *root;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool target_pane_exist = slim_false;
	slim_bool ret;
	TPaneLocalParam_RequestPagePref *param;
	slim_pix param_pix;
	TBrowserPane *src_pane;
	TContentRequest *req_src, req_dst;

	SLIM_ASSERT(in_window != slim_nil);
	SLIM_ASSERT(in_pane != slim_nil);

	if (in_pane == slim_nil) {
		return slim_false;
	}
	param_pix = TBrowserPane_FindLocalParam(in_pane, SLIM_PANELCPRM_CONTENT_REQUEST);
	if (param_pix == slim_pix_nil) {
		return slim_false;
	}
	param = (TPaneLocalParam_RequestPagePref*)TBrowser_LocateLocalParam(TBrowserLib_Browser(self), param_pix);
	src_pane = param->fSrcPane;
	req_src = &param->fContentRequest;
	TBrowser_UnlocateLocalParam(TBrowserLib_Browser(self), param_pix);

	root = pane = TBrowserWindow_RootPane(in_window);
	if (root) {
		TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
		dir = SLIM_DOWN;
		while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			if (dir == SLIM_DOWN) {
				if(pane == in_pane){
					target_pane_exist = slim_true;
					break;
				}
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	}
	if (!target_pane_exist)
		return slim_false;

	if (TContentRequest_Duplicate(req_src, &req_dst) != SLIM_E_OK) {
		return slim_false;
	}
	ret = TBrowserPane_SetLocation(in_pane, src_pane, &req_dst);

	return ret;
}

SLIM_API slim_bool
TBrowserLib_WindowRetryRequest(TBrowserLib *self, TBrowserWindow *in_window)
{
	slim_bool ret;
	ret = TBrowserLib_PaneRetryRequest(self, in_window, TBrowserLib_ContentErrorPane(self));
	return ret;
}

static void
TPageEditor_MarkAllFloatBaseDirty(TPageEditor *self, slim_pix in_box_pix)
{
	TPageEditorTraverse trav;
	TEditorItem *item;
	slim_int dir;
	slim_pix pix;

	/* Ugh!: blocking tree traverse */
	TPageEditorTraverse_Initialize(&trav, in_box_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_box_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageEditor_LockItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				item->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
				break;
			}
			TPageEditor_UnlockItem(self, pix);
		}
	}
}

static void
TBrowserPane_ResizePane(TBrowserPane *self)
{
	TPageLayout_Resize(&self->fPageLayout);
	TPageEditor_AdjustDisplayPosition(TBrowserPane_PageEditor(self), self->fPageLayout.fDisplayLeft, self->fPageLayout.fDisplayTop);
}

static slim_bool
TBrowser_WindowReformat(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	TPageEditor *editor;
	TEditorFormatState format_state;
	slim_int dir, dummy;
	slim_pix pix;

	if (!self || !in_window) {
		return slim_false;
	}
	root = TBrowserWindow_RootPane(in_window);
	if (!root) {
		return slim_false;
	}

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for(;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			break;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN  && TBrowserPane_IsStarted(pane) && !TBrowserPane_IsFrameSet(pane)) {
			TBrowserPane_SetPagePref(pane);
			TBrowserPane_ResizePane(pane);
			editor = TBrowserPane_PageEditor(pane);
			pix = TPageEditor_FirstChild(editor, TPageEditor_Root(editor));
			if (pix) {
				TPageEditor_ComputeElementStyleX(editor, pix, &dummy);
				TPageEditor_MarkAllFloatBaseDirty(editor, editor->fContextRoot);
				format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
				TPageEditor_FormatElement(editor, pix, &format_state);
			}
		}
	}
	TBrowser_WakeUpApplication(self);
	return slim_true;
}

SLIM_API void
TBrowserLib_WindowReformat(TBrowserLib *self, TBrowserWindow *in_window)
{
	SLIM_ASSERT(self != slim_nil && in_window != slim_nil);
	if (self == slim_nil || in_window == slim_nil) {
		return;
	}
	TBrowser_WindowReformat(TBrowserLib_Browser(self), in_window);
}

#ifdef SLIM_CONFIG_USE_WAPSTACK

#define TBrowser_UseWAPStack(self, on)		(HTTPStream_SetWAPStack(TBrowser_HTTPStreamClass((self)), (on)))
#define HTTPStream_SetWAPStack(cls, on)		SLIM_FLAG_OP((cls), SLIM_HTTP_STREAM_FLAG_WAPSTACK, (on))

SLIM_API slim_int
TBrowserLib_UseWAPStack(TBrowserLib *self, slim_bool in_use)
{
	TBrowser *browser;

	if (self == slim_nil)
		return SLIM_E_INVAL;
	browser = TBrowserLib_Browser(self);
	if (browser == slim_nil)
		return SLIM_E_INVAL;
	TBrowser_UseWAPStack(browser, in_use);
	return SLIM_E_OK;
}
#endif /* end SLIM_CONFIG_USE_WAPSTACK */

/* IME related functions */
SLIM_API void
TBrowserLib_SetTextControlCallBacks(TBrowserLib *self, TBrowserLibTextControlCallBacks *in_callback, slim_opaque in_arg)
{
	slim_memcpy(&self->fTextControlCallBacks, in_callback, sizeof(TBrowserLibTextControlCallBacks));
	self->fTextControlCallBackArg = in_arg;
}

static TBrowserLibWindow*
TBrowserLib_FindLibWindowByTPLPlate(TBrowserLib *self, TPLPlate in_plplate)
{
	TBrowserWindow *bwindow;
	TBrowserLibWindow *lib_window;

	bwindow = TPL_GetBrowserWindow(TPLPlate_GetPL(in_plplate));
	lib_window =self->fLibWindow;
	while (lib_window != slim_nil) {
		if (lib_window->fBrowserWindow == bwindow)
			break;
		lib_window = lib_window->fNext;
	}
	SLIM_ASSERT(lib_window != slim_nil);
	return lib_window;
}

static slim_bool
BrowserLib_PWS_Text_EnterProc(TAWSControl in_control, slim_opaque in_arg)
{
	TBrowserLib *blib;
	TAWSControlInfo info;
	TRect rect;
	slim_opaque text_control;
	TFontMetricsInfo met_info;
	slim_int height;
	TBrowserLibWindow *lib_window;
	
	blib = (TBrowserLib*)in_arg;
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);
	TPWSControl_GetControlInfo(in_control, &info);
	TPWSControl_GetRect(in_control, &rect);
	PWSGetFontMetricsInfo(info.fAWSPane, info.fAWSFont, &met_info);
	height = met_info.fAscent + met_info.fDescent + 6;
	rect.fHeight = SLIM_MAX(height, rect.fHeight);

	SLIM_ASSERT(lib_window->fTextControl == slim_nil);

	if (blib->fTextControlCallBacks.fEnterTextControlProc == slim_nil)
		return slim_false;
	text_control = blib->fTextControlCallBacks.fEnterTextControlProc(in_control, &info, &rect, blib->fTextControlCallBackArg);
	if (text_control == slim_nil)
		return slim_false;
	lib_window->fTextControl = text_control;
	return slim_true;
}

static slim_bool
BrowserLib_PWS_Text_LeaveProc(TAWSControl in_control, slim_opaque in_arg)
{
	TBrowserLib *blib;
	TAWSControlInfo info;
	TString str;
	slim_bool ret;
	TBrowserLibWindow *lib_window;

	blib = (TBrowserLib*)in_arg;
	TPWSControl_GetControlInfo(in_control, &info);
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);

	SLIM_ASSERT(lib_window->fTextControl != slim_nil);
	SLIM_ASSERT(blib->fTextControlCallBacks.fGetTextControlValueProc != slim_nil);
	if (blib->fTextControlCallBacks.fGetTextControlValueProc == slim_nil)
		return slim_false;
	ret = blib->fTextControlCallBacks.fGetTextControlValueProc(lib_window->fTextControl, info.fCharset, &str, blib->fTextControlCallBackArg);
	if (ret) {
		TPWSTextControl_SetText(in_control, str);
		TString_Delete(str);
	}
	SLIM_ASSERT(blib->fTextControlCallBacks.fLeaveTextControlProc != slim_nil);
	if (blib->fTextControlCallBacks.fLeaveTextControlProc == slim_nil)
		return slim_false;
	blib->fTextControlCallBacks.fLeaveTextControlProc(in_control, lib_window->fTextControl, blib->fTextControlCallBackArg);
	lib_window->fTextControl = slim_nil;
	return slim_true;
}

static void
BrowserLib_PWS_MoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y)
{
	TBrowserLib *blib;
	TBrowserLibWindow *lib_window;
	slim_int x, y;
	slim_bool is_creating_thumb;
	
	blib = TBrowser_BrowserLib(TPLPlate_GetBrowser(in_pane));
	is_creating_thumb = slim_false;
#ifdef BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL
	is_creating_thumb = blib->fIsCreatingPageThumbnail;
#endif

	PWSMoveControlTo(in_pane, in_control, in_type, in_x, in_y);
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);

	if (TPWSControl_IsEditing(in_control) && TPLPlate_GetClassId(in_control) == PLATE_CLASSID_TEXT && !is_creating_thumb) {
		if (blib->fTextControlCallBacks.fMoveTextControlProc != slim_nil) {
			TPWSControl_GetPosition(in_control, &x, &y);
			blib->fTextControlCallBacks.fMoveTextControlProc(lib_window->fTextControl, x, y, blib->fTextControlCallBackArg);
		}
	}
}

static slim_bool
BrowserLib_PWS_GetControlValue(TAWSControl in_control, TPageInputValue *out_value)
{
	TBrowserLib *blib;
	TBrowserLibWindow *lib_window;
	slim_bool done;
	
	blib = TBrowser_BrowserLib(TPLPlate_GetBrowser(in_control));
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);
	if ((TPWSControl_IsEditing(in_control))
	 && (TPLPlate_GetClassId(in_control) == PLATE_CLASSID_TEXT)
	 && (out_value->fValueType == SLIM_PAGEINPUT_VALUE_TEXT)) {
		if (blib->fTextControlCallBacks.fGetTextControlValueProc == slim_nil)
			return slim_false;
		done = blib->fTextControlCallBacks.fGetTextControlValueProc(lib_window->fTextControl, out_value->u.fText.fCharset, &out_value->u.fText.fText, blib->fTextControlCallBackArg);
	} else {
		done = PWSGetControlValue(in_control, out_value);
	}
	return done;
}

static slim_bool
BrowserLib_PWS_SetControlValue(TAWSControl in_control, TPageInputValue *in_value)
{
	TBrowserLib *blib;
	TBrowserLibWindow *lib_window;
	slim_bool done;
	
	blib = TBrowser_BrowserLib(TPLPlate_GetBrowser(in_control));
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);
	if ((TPWSControl_IsEditing(in_control))
	 && (TPLPlate_GetClassId(in_control) == PLATE_CLASSID_TEXT)
	 && (in_value->fValueType == SLIM_PAGEINPUT_VALUE_TEXT)) {
		if (blib->fTextControlCallBacks.fSetTextControlValueProc == slim_nil)
			return slim_false;
		done = blib->fTextControlCallBacks.fSetTextControlValueProc(lib_window->fTextControl, in_value->u.fText.fCharset, in_value->u.fText.fText, blib->fTextControlCallBackArg);
	} else {
		done = PWSSetControlValue(in_control, in_value);
	}
	return done;
}

static void
BrowserLib_PWS_ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	slim_int x, y;
	TBrowserLib *blib;
	TBrowserLibWindow *lib_window;
	TPageEventTarget *evt;
	TAWSControl focused_control;
	slim_pix dummy_pix;
	TBrowserPane *pane;

	PWSScrollPane(in_pane, in_dc, in_r, in_dx, in_dy);
	blib = TBrowser_BrowserLib(TPLPlate_GetBrowser(in_pane));
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_pane);

	/* Get focused control from event target. */
	pane = TPLPane_GetBrowserPane(in_pane);
	if (pane->fFocusedEventTarget) {
		evt = TPageDepot_LocateItem(TBrowserPane_PageDepot(pane), pane->fFocusedEventTarget);
		if (evt)
			focused_control = TPageEditor_ElementAWSControl(TBrowserPane_PageEditor(pane), evt->fEditorElement, &dummy_pix);
		TPageDepot_UnlocateItem(TBrowserPane_PageDepot(pane), pane->fFocusedEventTarget);
	} else {
		focused_control = slim_nil;
	}

	if (focused_control == slim_nil)
		return;
	if (TPWSControl_IsEditing(focused_control) && TPLPlate_GetClassId(focused_control) == PLATE_CLASSID_TEXT) {
		if (blib->fTextControlCallBacks.fMoveTextControlProc != slim_nil) {
			TPWSControl_GetPosition(focused_control, &x, &y);
			blib->fTextControlCallBacks.fMoveTextControlProc(lib_window->fTextControl, x, y, blib->fTextControlCallBackArg);
		}
	}
}

static void
BrowserLib_PWS_ShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show)
{
	TBrowserLib *blib;
	TBrowserLibWindow *lib_window;

	PWSShowControl(in_pane, in_dc, in_control, in_type, in_show);
	blib = TBrowser_BrowserLib(TPLPlate_GetBrowser(in_pane));
	lib_window = TBrowserLib_FindLibWindowByTPLPlate(blib, in_control);
	if (TPWSControl_IsEditing(in_control) && TPLPlate_GetClassId(in_control) == PLATE_CLASSID_TEXT) {
		if (blib->fTextControlCallBacks.fShowTextControlProc == slim_nil)
			return;
		blib->fTextControlCallBacks.fShowTextControlProc(lib_window->fTextControl, in_show, blib->fTextControlCallBackArg);
	}
}

SLIM_API void
TBrowserLib_InitTextControlProcs(TBrowserLib *self)
{
	TBrowser *brw;
	TPWSGlobalContext *pwsctx;
	TPLGlobal *plglobal;

	brw = TBrowserLib_Browser(self);
	pwsctx = TBrowser_PWSGlobalContext(brw);
	plglobal = (TPLGlobal*)pwsctx->fImplementation;
	SLIM_ASSERT(plglobal != slim_nil);
	TPWSGlobalContext_TextControl_SetEnterProc(pwsctx, BrowserLib_PWS_Text_EnterProc, (slim_opaque)self);
	TPWSGlobalContext_TextControl_SetLeaveProc(pwsctx, BrowserLib_PWS_Text_LeaveProc, (slim_opaque)self);

	plglobal = (TPLGlobal *)pwsctx->fImplementation;
	plglobal->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY].fMoveControlToProc = BrowserLib_PWS_MoveControlTo;
	plglobal->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY].fGetControlValueProc = BrowserLib_PWS_GetControlValue;
	plglobal->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY].fSetControlValueProc = BrowserLib_PWS_SetControlValue;
	plglobal->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY].fScrollPaneProc = BrowserLib_PWS_ScrollPane;
	plglobal->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY].fShowControlProc = BrowserLib_PWS_ShowControl;

	self->fUseInlineTextInput = slim_true;
}
/* Don't use Virtual pointer when we use EBL_USE_MULTIPLE_THREADS */
#ifdef STB_PATCHES_104
#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER

SLIM_API void
TBrowserLib_WindowResize(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowser *browser;
	TBrowserPane *rootpane;
	TPointerHandler *handler;
	TPointerHandlerPref pref;
	slim_int width, height;
	slim_int mode;
	slim_int x, y;
	slim_int margin_w, margin_h;

	if (in_window == slim_nil) {
		return;
	}
	browser = TBrowserLib_Browser(self);
	rootpane = TBrowserWindow_RootPane(in_window);

	TBrowser_WindowResize(browser, in_window);

	/* Handle each Pointer Mode */
	if (TBrowserLib_WindowPointerMode(self, in_window, &mode) == SLIM_E_OK) {
		switch (mode) {
		case BROWSERLIB_POINTERMODE_NORMAL:
			break;
		case BROWSERLIB_POINTERMODE_VP:
			/* Adjust VP Cursor Position */
			TBrowserPane_AWSGetPaneGeometry(rootpane, &width, &height);
			handler = TBrowser_VirtualPointer_PointerHandler(browser);
			SLIM_ASSERT(handler != slim_nil);
			TPointerHandler_GetPref(handler, &pref);
			SLIM_ASSERT(0 < pref.fDenominatorPageScroll);
			TBrowserLib_PlateVP_WindowGetVPStatus(self, in_window, &x, &y, slim_nil);

			margin_w = width / pref.fDenominatorPageScroll;
			margin_h = height / pref.fDenominatorPageScroll;
			x = SLIM_MIN(x, (width - margin_w));
			y = SLIM_MIN(y, (height - margin_h));
			TBrowserLib_PlateVP_WindowMoveCursorTo(self, in_window, x, y);
			break;
		case BROWSERLIB_POINTERMODE_DEVICE:
		case BROWSERLIB_POINTERMODE_UNUSED:
		default:
			break;
		}
	}
}
#endif /* End USE Virtual Pointer */
#else /* !STB_PATCHES_104 */
SLIM_API void
TBrowserLib_WindowResize(TBrowserLib *self, TBrowserWindow *in_window)
{
	TBrowser *browser;
	TBrowserPane *rootpane;
	TPointerHandler *handler;
	TPointerHandlerPref pref;
	slim_int width, height;
	slim_int mode;
	slim_int x, y;
	slim_int margin_w, margin_h;

	if (in_window == slim_nil) {
		return;
	}
	browser = TBrowserLib_Browser(self);
	rootpane = TBrowserWindow_RootPane(in_window);

	TBrowser_WindowResize(browser, in_window);

	/* Handle each Pointer Mode */
	if (TBrowserLib_WindowPointerMode(self, in_window, &mode) == SLIM_E_OK) {
		switch (mode) {
		case BROWSERLIB_POINTERMODE_NORMAL:
			break;
		case BROWSERLIB_POINTERMODE_VP:
			/* Adjust VP Cursor Position */
			TBrowserPane_AWSGetPaneGeometry(rootpane, &width, &height);
			handler = TBrowser_VirtualPointer_PointerHandler(browser);
			SLIM_ASSERT(handler != slim_nil);
			TPointerHandler_GetPref(handler, &pref);
			SLIM_ASSERT(0 < pref.fDenominatorPageScroll);
			TBrowserLib_PlateVP_WindowGetVPStatus(self, in_window, &x, &y, slim_nil);

			margin_w = width / pref.fDenominatorPageScroll;
			margin_h = height / pref.fDenominatorPageScroll;
			x = SLIM_MIN(x, (width - margin_w));
			y = SLIM_MIN(y, (height - margin_h));
			TBrowserLib_PlateVP_WindowMoveCursorTo(self, in_window, x, y);
			break;
		case BROWSERLIB_POINTERMODE_DEVICE:
		case BROWSERLIB_POINTERMODE_UNUSED:
		default:
			break;
		}
	}
}
#endif /* end !STB_PATCHES_104 */

#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
SLIM_API slim_bool
TBrowserLib_SwiftNaviAccelerate(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_ax, slim_int in_ay)
{
	TBLibSwiftNaviParam *param;
	slim_bool ret;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_window != slim_nil);
	param = TBrowserLib_SwiftNaviParam(self);
	ret = TSwiftNaviContext_Accelerate(&param->fContext, in_window, in_ax*100, in_ay*100);
	if (TSwiftNaviContext_IsActive(&param->fContext)) {
		TBrowser_WakeUpApplication(TBrowserWindow_Browser(in_window));
	}
	return ret;
}

SLIM_API void
TBrowserLib_SwiftNaviBrake(TBrowserLib *self)
{
	TBLibSwiftNaviParam *param;

	SLIM_ASSERT(self != slim_nil);
	param = TBrowserLib_SwiftNaviParam(self);
	TSwiftNaviContext_Brake(&param->fContext);
}

SLIM_API slim_bool
TBrowserLib_SwiftNaviIsActive(TBrowserLib *self)
{
	TBLibSwiftNaviParam *param;

	SLIM_ASSERT(self != slim_nil);
	param = TBrowserLib_SwiftNaviParam(self);
	return TSwiftNaviContext_IsActive(&param->fContext);
}
#endif /* end BROWSERLIB_CONFIG_USE_SWIFTNAVI */

