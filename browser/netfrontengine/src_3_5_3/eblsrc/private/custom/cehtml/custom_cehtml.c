/*
	custom_cehtml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
/*#include <apps/browser/private.h>*/

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */
#include <slim/package/libbrow/brwlib.h>
#include <slim/app/ce_apppeer.h>
#include <slim/config/sdkconf.h>

#include <custom/cehtml/custom_cehtml.h>

/* Browser Capability's constant values */
#define CEA_SUPPORT_HSCROLL
#define CEA_SUPPORT_VSCROLL
#undef CEA_SUPPORT_POINTER

/* Supported Mime extensions */
#define CEA_SUPPORT_MIME_LIST
static const slim_int mime_list[SLIM_CEA_2014_A_MIME_MAX] = {CEA_MIME_TEXT_HTML, CEA_MIME_APPLICATION_XHTML,
	CEA_MIME_TEXT_XML, CEA_MIME_APPLICATION_XML, CEA_MIME_APPLICATION_X_JAVASCRIPT, CEA_MIME_UNDEFINED, 
	CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED,
	CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED, CEA_MIME_UNDEFINED };

#endif /* CE-HTML Extension */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION /* CE-HTML Extension */

slim_int
StandardBrowser_InquiryCapability()
{
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	TCEACapability *out_capability;
	slim_int ret_value;
	slim_int mime_count;
	slim_int overlay_type;
	SLIM_DP(("StandardBrowser_InquiryCapability()\n"));

	/* Allocate memory for TCEACapability */
	out_capability = (TCEACapability *)slim_memory_alloc(sizeof(TCEACapability));
	if (out_capability == slim_nil) {
		return SLIM_E_NOMEM;
	}

	/* Get unknown sizes: Font and VKey */
	ret_value = ceaExtGetFontInfoSizePeer(&(out_capability->fFont_length));
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump_capability;
	}

	ret_value = ceaExtGetVKeyInfoSizePeer(&(out_capability->fVKey_length));
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump_capability;
	}

	/* Allocate memory for Font and VKey */
	out_capability->fFont = (TCEAFont *)slim_memory_alloc((out_capability->fFont_length) * sizeof(TCEAFont));
	if (out_capability->fFont == slim_nil) {
		ret_value = SLIM_E_NOMEM;
		goto exit_jump_capability;
	}

	out_capability->fVKey = (slim_int *)slim_memory_alloc((out_capability->fVKey_length) * sizeof(slim_int));
	if (out_capability->fVKey == slim_nil) {
		ret_value = SLIM_E_NOMEM;
		goto exit_jump;
	}

	/********* Information from Peer  ***********/
	/* Get Font and VKey information */
	ret_value = ceaExtGetFontInfoPeer(out_capability->fFont);
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump;
	}

	ret_value = ceaExtGetVKeyInfoPeer(out_capability->fVKey);
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump;
	}

	/* Get <overlaylocal> and <overlay> information */
	ret_value = ceaExtGetOverlayInfoPeer(slim_true, &overlay_type);
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump;
	}
	out_capability->fOverlayLocal = overlay_type;
	
	ret_value = ceaExtGetOverlayInfoPeer(slim_false, &overlay_type);
	if (ret_value != SLIM_E_OK ) {
		goto exit_jump;
	}
	out_capability->fOverlay = overlay_type;

	/********* Information from configuration files  ***********/
	/* Width and Height */
#if (SDK_CONFIG_DOM0_SCREEN_WIDTH > 0 && SDK_CONFIG_DOM0_SCREEN_HEIGHT > 0)
	out_capability->fWidth = SDK_CONFIG_DOM0_SCREEN_WIDTH;
	out_capability->fHeight = SDK_CONFIG_DOM0_SCREEN_HEIGHT;
#else
	ret_value = SLIM_E_GENERIC;
	goto exit_jump;
#endif /* SDK_CONFIG_DOM0_SCREEN_ */

	/* Colors */
#if (SDK_CONFIG_DOM0_SCREEN_COLORDEPTH > 16)
	out_capability->fColors = CEA_COLORS_TRUECOLOR;
#elif (SDK_CONFIG_DOM0_SCREEN_COLORDEPTH == 16)
	out_capability->fColors = CEA_COLORS_HIGH;
#elif (SDK_CONFIG_DOM0_SCREEN_COLORDEPTH >= 12)
	out_capability->fColors = CEA_COLORS_MEDIUM;
#elif (SDK_CONFIG_DOM0_SCREEN_COLORDEPTH >= 8)
	out_capability->fColors = CEA_COLORS_LOW;
#else
	ret_value = SLIM_E_GENERIC;
	goto exit_jump;
#endif /* SDK_CONFIG_DOM0_SCREEN_COLORDEPTH */

	/* Security SSL and TLS*/
#ifdef SLIM_CONFIG_USE_SSL
	out_capability->fSecuritySSL = slim_true;
#ifdef SLIM_CONFIG_CRYPT_USE_AES
	out_capability->fSecurityTLS = slim_true;
#else /* SLIM_CONFIG_CRYPT_USE_AES */
	out_capability->fSecurityTLS = slim_false;
#endif /* SLIM_CONFIG_CRYPT_USE_AES */

#else /* SLIM_CONFIG_USE_SSL */
	out_capability->fSecuritySSL = slim_false;
	out_capability->fSecurityTLS = slim_false;
#endif /* SLIM_CONFIG_USE_SSL */

	/* Downloads inside the browser */
#ifdef SLIM_CONFIG_CEA_2014_A_SUPPORT_DOWNLOAD_HTTP
	out_capability->fDownloadHTTP = slim_true;
#else
	out_capability->fDownloadHTTP = slim_false;
#endif /* CEA_2014_A_SUPPORT_DOWNLOAD_HTTP */

#ifdef SLIM_CONFIG_CEA_2014_A_SUPPORT_DOWNLOAD_FTP
	out_capability->fDownloadFTP = slim_true;
#else
	out_capability->fDownloadFTP = slim_false;
#endif /* CEA_2014_A_SUPPORT_DOWNLOAD_FTP */

		/* Third Party Notifications */
#ifdef SLIM_CONFIG_CEA_2014_A_SUPPORT_NOTIFICATIONS
	out_capability->fNotificationScripts = slim_true;
#else
	out_capability->fNotificationScripts = slim_false;
#endif /* CEA_2014_A_SUPPORT_NOTIFICATIONS */

	/* Save-Restore functionality */
#ifdef SLIM_CONFIG_CEA_2014_A_SUPPORT_SAVERESTORE
	out_capability->fSaveRestore = slim_true;
#else
	out_capability->fSaveRestore = slim_false;
#endif /* CEA_2014_A_SUPPORT_SAVERESTORE */

	/********* Constant information defined in custom_cehtml.c ***********/
	/* Horizontal and Vertical Scroll bars */
#ifdef CEA_SUPPORT_HSCROLL
	out_capability->fHscroll = slim_true;
#else
	out_capability->fHscroll = slim_false;
#endif /* CEA_2014_A_SUPPORT_HSCROLL */

#ifdef CEA_SUPPORT_VSCROLL
	out_capability->fVscroll = slim_true;
#else
	out_capability->fVscroll = slim_false;
#endif /* CEA_2014_A_SUPPORT_VSCROLL */

	 /* Pointer device (mouse and others) */
#ifdef CEA_SUPPORT_POINTER
	out_capability->fPointer = slim_true;
#else
	out_capability->fPointer = slim_false;
#endif /* CEA_2014_A_SUPPORT_POINTER */

	/* Mime-types not required by CEA-2014_A and not specified in A/V profiles */
	for (mime_count = 0; mime_count < SLIM_CEA_2014_A_MIME_MAX; mime_count++ ) {
#ifdef CEA_SUPPORT_MIME_LIST
		out_capability->fMimeExtension[mime_count] = mime_list[mime_count];
#else
		out_capability->fMimeExtension[mime_count] = CEA_MIME_UNDEFINED;	
#endif /* CEA_2014_A_SUPPORT_MIME_LIST */
	}

	ret_value = ceaExtSetBrowserCapabilityPeer(out_capability);

	/* Release allocated memory */
exit_jump:
	if (out_capability->fVKey != slim_nil) {
		slim_memory_free(out_capability->fVKey);
		out_capability->fVKey = slim_nil;
	}
	if (out_capability->fFont != slim_nil) {
		slim_memory_free(out_capability->fFont);
		out_capability->fFont = slim_nil;
	}
exit_jump_capability:
	slim_memory_free(out_capability);
	out_capability = slim_nil;

	return ret_value;
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	return SLIM_E_GENERIC;
}

slim_bool
StandardBrowser_CEAHandleOpenURI(TBrowserLib *self, TBrowserWindow *in_window)
{

	slim_bool ret_ua_value, ret_uri_value;

	ret_ua_value = StandardBrowser_CEAChangeUserAgent(self,in_window);
	ret_uri_value = StandardBrowser_CEAChangeURI(self,in_window);

	if(ret_ua_value && ret_uri_value) {
		return slim_true;
	}
	return slim_false;
}

slim_bool
StandardBrowser_CEAChangeUserAgent(TBrowserLib *self, TBrowserWindow *in_window)
{

#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	slim_int ret_value = SLIM_E_GENERIC;
	TString useragent_str = slim_nil;
	slim_char *profile = slim_nil;
	TBrowserPrefSet	prefset;


	/***** Get new User-Agent from DLNA and set it ******/
	/* Add User-Agent Prefix */
	useragent_str = String_NewCS(CEA_USERAGENT_PREFIX);
	if (useragent_str == slim_nil) {
		goto exit_jump;
	}
	/* Allocate memory for profile slim_char* */
	profile = (slim_char *)slim_memory_alloc(sizeof(slim_char)*CEA_USERAGENT_PROFILE_MAX);
	if (profile == slim_nil) {
		goto exit_jump;
	}
	/* Get DLNA's profile information */
	ret_value = ceaExtGetUserAgentProfilePeer(profile, CEA_USERAGENT_PROFILE_MAX);
	if (ret_value != SLIM_E_OK) {
		goto exit_jump;
	}
	/* Concatenate profile information */
	if (!TString_AppendCS(useragent_str, profile)) {
		goto exit_jump;
	}
	/* Add User-Agent Prefix */
	if (!TString_AppendCS(useragent_str, CEA_USERAGENT_SUFFIX)) {
		goto exit_jump;
	}
	/* Set User-Agent */
#ifdef SLIM_CONFIG_DEBUG
	SLIM_DP(("CE-HTML User-Agent: %s", TString_Lock(useragent_str)));
	TString_Unlock(useragent_str);
#endif

	TBrowserPrefSet_Initialize(&prefset, slim_false);
	TBrowserPrefSet_Set(&prefset, fNavigatorUserAgent, String_NewTS(useragent_str));
	TBrowser_SetPref(self->fBrowser, &prefset, slim_true);
	TBrowserPrefSet_Finalize(&prefset); /* This releases TBrowserPrefSet_Set(,,String_NewTS()) */

exit_jump:
	/* Release memory */
	if (profile != slim_nil) {
		slim_memory_free(profile);
		profile = slim_nil;
	}
	if (useragent_str != slim_nil) {
		TString_Delete(useragent_str);
		useragent_str = slim_nil;
	}

	if (ret_value == SLIM_E_OK) {
		return slim_true;
	}
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	return slim_false;
}


slim_bool
StandardBrowser_CEAChangeURI(TBrowserLib *self, TBrowserWindow *in_window )
{
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA  /*This is not needed for standard HBBTV product so disable to avoid linking errors while building for target*/
	slim_char *uri;
	slim_int ret_value = SLIM_E_OK;
	slim_int nRes = slim_false;
	SLIM_DP(("CE-HTML: StandardBrowser_Event(OPEN_URI) \n"));
	uri = (slim_char *)slim_memory_alloc(sizeof(slim_char)*CEA_GETURI_MAXLENGTH);
	if (uri == slim_nil) {
		ret_value = SLIM_E_GENERIC;
		goto exit_jump;
	}

	/* Get DLNA's URI */
	ret_value = ceaExtGetURIPeer(uri, CEA_GETURI_MAXLENGTH, CEA_GETURI_TYPE_EVENT_URI);
	if (ret_value != SLIM_E_OK || uri == slim_nil) {
		goto exit_jump;
	}

	/* Set URI use set location */
	SLIM_DP(("CE-HTML URI: %s", uri));
#if  0 	
	TAppBrowser_SetLocation(in_app, uri); 
#else
	nRes = TBrowserLib_WindowSetLocation(self,			/* ブラウザライブラリのインスタンス */
											 uri, 								/* URL文字列 */
											 in_window,	/* コンテンツを取得するWindow */
											 SLIM_CONTENT_METHOD_GET,				/* HTTPメソッド */
											 0, 									/* キャッシュモードフラグ */
											 0, /* SLIM_CONTENT_POST_URLENCODED, */	/* POSTデータエンコード方法 */
											 slim_nil,								/* POSTデータ */
											 0,										/* POSTデータサイズ */
											 SLIM_MIME_UNCERTAIN);					/* コンテンツタイプ指定 */


#endif
exit_jump:
	if (uri != slim_nil) {
		slim_memory_free(uri);
		uri = slim_nil;
	}

	if (ret_value != SLIM_E_OK) {
		return slim_false;
	}
#endif /*SLIM_CONFIG_SUPPORT_FULL_CEA*/
	return slim_true;
}

#endif /* CE-HTML Extension */
