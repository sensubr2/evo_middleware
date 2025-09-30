/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  netfrontconfig.c
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#include "xtv1_037.h"
#endif
#include "device.h"
#include "hditype.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiofs.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "cfg.h"
#include "memcfg.h"
#include "appevent.h"
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "textrev.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "pinman.h"

/* NetFront specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netappdef.h"
#include "netfunctdec.h"

/* NetFront Adaptation layer specific headers */
#include "netfrontpanel.h"
#include "netfrontconfig.h"


#define USER_AGENT_STRING_START_NAME        "Mozilla/5.0"
#define USER_AGENT_CATEGORY_NAME            "DTV"
#define USER_AGENT_IDENTIFIER_NAME          "TV"
#define USER_AGENT_BROWSER_NAME             "NetFront"
#define USER_AGENT_STRING_MAX_LENGTH        255
#define USER_AGENT_RENDER_ENGINE            "like Gecko"
#define NF_ADAPTAION_LAYER_VER_MAX_LENGTH   30

#define NETFRONT_FOCUS_RING_WIDTH                3
#define NETFRONT_FOCUS_RING_WIDTH_FOR_CONTROL    3
#define NETFRONT_FOCUS_RING_WIDTH_FOR_IFRAME     3
#define NETFRONT_FOCUS_RING_WIDTH_FOR_PLUGIN     3

static  NF_ENGINE_DATA_TYPE_SEFrontPrefSet   ezfront_prefs;
static  TBrowserPrefSet    browser_prefs;

extern char* GetMHCoreNetFrontBrowserVersion(void);
static void RegisterUserAgentField(void);


void NetFrontEngineSetPreferences(NF_ENGINE_DATA_TYPE_EFront   appEzFront)
{
    TBrowserLib*       browser_lib     = NULL;
    /* TPWSPrefSet        prefset         = {{0}}; */
    TColor             focus_color     = 0;
    TBrowser*          tbrowser        = NULL;
    ENG_PROXY_SETTING  proxy_setting   = {{0}};
    STATUS             status          = ERROR;
    RECT_AREA          content_area    = {0};

    browser_lib = NF_ENGINE_API_Front_getBrowserLib(appEzFront);

    /* Initialize EZFront Settings manager */
    NF_ENGINE_API_Front_BrowserPrefSet_initialize(&browser_prefs, slim_false);
    NF_ENGINE_API_Front_PrefSet_initialize(&ezfront_prefs, slim_false);


    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fI18NRequestedCharSet,  NETFRONT_CHAR_SET);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fI18NArchLangSet,       NETFRONT_LANGSET);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fI18NAutoDetectLangSet, NETFRONT_AUTO_DETECT_LANGSET);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fWaitDecodeImage,       NETFRONT_WAIT_DECODE_IMAGE);

	if(NETFRONTCONFIG_IsPersistantCookie() == TRUE)
	{
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fCookieMode,            NETFRONT_COOKIE_MODE);
		NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fMaxTotalCookies,	   NETFRONT_MAX_TOTALCOOKIES);
		NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fMaxCookiesPerDomain,   NETFRONT_MAX_COOKIES_PERDOMAIN);
	}

    status = ENGAPISystemGetProxyServerSetting(&proxy_setting);


    if(status == OK)
    {
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fUseProxy, slim_true);
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fProxyHTTPPort,
                                    proxy_setting.port);
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fProxyHTTPSPort,
                                    proxy_setting.secure_port);
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fProxyHost,
                                    FixedString_NewCS(SLIM_T(proxy_setting.server_domain)));
    }



    /* Cache Related */
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL1Entries,             NETFRONT_L1_CACHE_NUM_ENTRIES);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL1TotalSize,           NETFRONT_L1_CACHE_TOTAL_SIZE);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL1ContentSize,         NETFRONT_L1_CACHE_CONTENT_SIZE);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fCacheMode,             NETFRONT_CACHE_MODE);

#ifdef NETFRONT_USE_L2_CACHE
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2Entries, NETFRONT_L2_CACHE_NUM_ENTRIES);
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2TotalSize, NETFRONT_L2_CACHE_TOTAL_SIZE);
        NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2ContentSize, NETFRONT_L2_CACHE_CONTENT_SIZE);

#endif



    /* Maximum number of connections */
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fHTTPMaxStreams,        NETFRONT_HTTP_NUM_STREAMS);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEnableCursor,          NETFRONT_ENABLE_CURSOR);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEnableFrameSet,        NETFRONT_ENABLE_FRAME_SET );
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fTableLayout,           NETFRONT_TABLE_LAYOUT );


    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fMag,                   NETFRONT_WINDOW_ZOOM_IN_OUT_RATIO);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fTextMag,               NETFRONT_TEXT_ZOOM_IN_OUT_RATIO);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fImageMag,              NETFRONT_IMAGE_ZOOM_IN_OUT_RATIO);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fCSSMediaTypes,         NETFRONT_CSS_MEDIA_TYPE);

#if 0  /* Not Used as of now */
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fImageResizeAlgorithm, SLIM_PREF_IMAGERESIZE_SIMPLE); //SLIM_PREF_IMAGERESIZE_SIMPLE, SLIM_PREF_IMAGERESIZE_BILINEAR, SLIM_PREF_IMAGERESIZES
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fContentParserMaxStayTime,  SLIM_INT_MAX);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEditorMaxStayTimeBG,       SLIM_INT_MAX);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEditorMaxStayTimeFG,       SLIM_INT_MAX);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fPageMakerMaxStayTime,      SLIM_INT_MAX);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEditorDrawDelayPeriod, 300);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fEditorDrawDelayPeriod, 300);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fWaitDecodeImage,SLIM_INT_MAX);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2Entries, 1000);
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2TotalSize, (10*1024*1024));
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fL2ContentSize, (6*1024*1024));
    NF_ENGINE_API_Front_BrowserPrefSet_set(&browser_prefs, fDefaultStyleSheet, String_NewCS("D:\\defultCss.css"));
#endif
    NetfrontPanel_GetContentBrowserArea(&content_area);

    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fDefaultPanelWidth,            content_area.width);
    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fDefaultPanelHeight,           content_area.height);

    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fWrapMode,                     NETFRONT_EBL_WRAP_MODE);
    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fScrollbarSize,                NETFRONT_EBL_SCROLLBAR_SIZE);

	if(NETFRONTCONFIG_IsPersistantCookie() == TRUE)
	{
    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fCookiePath,                   String_NewCS(SLIM_T(NETFRONT_EBL_COOKIE_PATH)));
	}

    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fScriptMaxStayTime,            NETFRONT_SCRIPT_MAX_STAY_TIME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fContentParserMaxStayTime,     NETFRONT_PARSER_MAX_STAY_TIME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEditorMaxStayTimeBG,          NETFRONT_EDITOR_MAX_STAY_TIME_BG);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEditorMaxStayTimeFG,          NETFRONT_EDITOR_MAX_STAY_TIME_FG);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEditorDrawDelayPeriod,        NETFRONT_EDITOR_DRAW_DELAY_PERIOD);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fImageDecodeMaxStayTime,       NETFRONT_IMAGE_DECODE_MAX_STAY_TIME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fPageMakerMaxStayTime,         NETFRONT_PAGE_MAKER_MAX_STAY_TIME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fImageDisables,                NETFRONT_IMAGE_DISABLE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fDisableFilep,                 NETFRONT_DISABLE_FILE_P);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFilepCharSet,                 NETFRONT_DISABLE_FILE_P_CHARSET);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fStartPage,                    NETFRONT_START_PAGE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fUTF8EncodedURL,               NETFRONT_UTF8_ENCODE_URL);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fUseIDN,                       NETFRONT_USE_IDN);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fAutoSetFocus,                 slim_true);
#ifdef FEATURE_OVERLAY_APP
    if (Netfront_IsOverlayApp() == TRUE)
    {
        NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fCanvasMarginWidth,        NETFRONT_CANVAS_MARGIN_WIDTH);
        NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fCanvasMarginHeight,       NETFRONT_CANVAS_MARGIN_HEIGHT);
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fCanvasMarginWidth,        NETFRONT_CANVAS_MARGIN_WIDTH);
        NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fCanvasMarginHeight,       NETFRONT_CANVAS_MARGIN_HEIGHT);
    }

    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fDocTypeMode,				    NETFRONT_DOC_TYPE_MODE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidth, 		    NETFRONT_FOCUS_OUTLINE_WIDTH);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForControl,   NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_CONTROL);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForIFrame,    NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_IFRAME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForPlugin,    NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_PLUGIN);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFrameSetThumbnail,			    NETFRONT_FRAME_SET_THUMBNAIL);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineInside, 		    slim_true);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fImageRectFrame, 			    NETFRONT_IMAGE_RECT_FRAME);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fImageRectAlt,                  NETFRONT_IMAGE_RECT_ALT);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineCSSOverwrite,      slim_true);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fNotifyFrameSetState,           NETFRONT_NOTIFY_FRAME_SET_STATE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fPixelMapProtectInMemoryCrisis, NETFRONT_PIXEL_MAP_PROTECT_IN_MEMORY_CRISIS);

    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fLoadPageAsIs,     	   NETFRONT_LOAD_PAGE_AS_IS);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFitIntoPane,          NETFRONT_FIT_INTO_PANE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEnableEmbed,          NETFRONT_ENABLE_EMBED);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fDisplayTable,         NETFRONT_DISPLAY_TABLE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fWordWrap,             NETFRONT_WORD_WRAP);

    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEnableMarquee,        NETFRONT_ENABLE_MARQUEE);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fEnableTabIndex,       NETFRONT_ENABLE_TAB_INDEX);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fKinsoku,              NETFRONT_KINSOKU);

    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fRunJavaScript,        NETFRONT_RUN_JAVA_SCRIPT);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fUserStyleSheet,       NETFRONT_USER_STYLE_SHEET);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fMaxHistories,         NETFRONT_MAX_HISTORIES);

#ifdef ENABLE_CSS_HOVER_SUPPORT
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fPDConfig,             SLIM_EDITOR_FLAG_NO_POINTING_DEVICE);
#endif /* ENABLE_CSS_HOVER_SUPPORT */

   	NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fNavigatorPlatform,    String_NewCS(SLIM_T(NETFRONT_BROWSER_NDS_PLATFORM)));
    RegisterUserAgentField();
	NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fBlinkOnPeriod,        slim_true);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fAllowHTTPandHTTPS,    NETFRONT_ALLOW_HTTP_AND_HTTPS_PAGES);
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fMaxPageAuth,          NETFRONT_HTTP_MAX_AUTH_TRIES);
#ifdef STB_PATCHES_COOKIE_ALLOW_PROTOCOLS
    NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fCookieAllowProtocols, NETFRONT_ALLOW_COOKIES_FOR_FILE_DVB_PROTOCOLS);
#endif

#if 0  /* Not Used as of now */
    EZBFront_Settings_loadDefaultStyleSheet(appEzFront, "D:\\defultCss.css");
    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fRapidRendering, slim_true);
    NF_ENGINE_API_Front_PrefSet_set(&ezfront_prefs, fDefaultBrowsingMode, EZB_E_BROWSING_FULL); //EZB_E_BROWSING_FULL, EZB_E_BROWSING_TEXT, EZB_E_BROWSING_RAPID
#endif

    focus_color = NETFRONT_FOCUS_OUTLINE_COLOR_ARGB;
    NF_ENGINE_API_Front_SetDrawFocusOutlineColor(appEzFront, focus_color);

    /* For Setting the focused text color in the textbox */
#ifdef NETFRONT_TEXT_BOX_FOCUS_TEXT_COLOR_ARGB
    EBL_setTextBoxFocusColor(appEzFront, NETFRONT_TEXT_BOX_FOCUS_TEXT_COLOR_ARGB);
#endif

    /* Scrolling Settings
       As we are using the NDS navigation model, the scrolling amount will
       be decided by the navigation module instead NetFront browser. The UP/DOWN
       navigation will be link wise, if no links are available, it will scroll
       by 25%. For PAGE UP/DOWN, scroll amount will be 80% of the page. Here
       these value should be defined different for page & link navigation,
       inorder to indetify it in the navigation model. (Reason is that key
       pressed will not be sent to the navigation module from NetFront)
     */
    TBrowserLib_SetProperty(browser_lib, BROWSERLIB_PROPERTY_MOVE_PAGE_SCROLL,   (slim_opaque)400);
    TBrowserLib_SetProperty(browser_lib, BROWSERLIB_PROPERTY_MOVE_SCROLL,        (slim_opaque)50);

    TBrowserLib_SetProperty(browser_lib, BROWSERLIB_PROPERTY_CYCLIC_FOCUS,       (slim_opaque)NETFRONT_BROWSERLIB_PROPERTY_CYCLIC_FOCUS);

    tbrowser = NF_ENGINE_API_Front_getBrowser(appEzFront);
	if(tbrowser != NULL)
	{
#ifdef NETFRONT_USE_L2_CACHE
       TBrowser_ChangeL2CacheDir(tbrowser, SLIM_T(NETFRONT_L2_CACHE_DIR), slim_strlen(SLIM_T(NETFRONT_L2_CACHE_DIR)) );
#endif
    }

    /*TPWSPrefSet_Initialize(&prefset);
    TPWSPrefSet_SetFocusPaneOutline(&prefset, NETFRONT_FOCUS_PANE_OUTLINE_FRAME_WIDTH, focus_color, SLIM_STYLE_ENUM_SOLID);
    TPWSGlobalContext_SetPref(tbrowser->fPlateGlobalContext, &prefset);
    TPWSPrefSet_Finalize(&prefset);
   */
#ifdef EBL_USE_DRAWATONCE
   EBL_enableDrawAtOnce(appEzFront, NETFRONT_PAGE_DRAW_AT_ONCE);
#endif /* EBL_USE_DRAWATONCE */

#ifdef STB_PATCHES_DISABLE_APP_CONSUMING_KEY
    EBL_disableAppConsuming(appEzFront, NETFRONT_FORCED_KEYBOARD_LAUNCH);
#endif /* STB_PATCHES_DISABLE_APP_CONSUMING_KEY */

#ifdef SLIM_CONFIG_USE_HBBTV
    NF_ENGINE_API_Front_PrefSet_setPref(appEzFront, &browser_prefs, &ezfront_prefs, NetfrontPanel_GetContentPanel());
#else
    NF_ENGINE_API_Front_PrefSet_setPref(appEzFront, &browser_prefs, &ezfront_prefs);
#endif /*SLIM_CONFIG_USE_HBBTV*/

    NF_ENGINE_API_Front_PrefSet_finalize(&ezfront_prefs);
    NF_ENGINE_API_Front_BrowserPrefSet_finalize(&browser_prefs);

}

BOOLEAN NETFRONTCONFIG_IsPersistantCookie(void)
{
	BOOLEAN	persistent_cookie = FALSE;
	persistent_cookie = NETFRONT_COOKIE_PERSISTANCE;
	return	persistent_cookie;
}

void NETFRONTCONFIG_EnableOutlineFocus(BOOLEAN is_focus_ring_enabled)
{
	NF_ENGINE_API_Front_BrowserPrefSet_initialize(&browser_prefs, slim_false);
        NF_ENGINE_API_Front_PrefSet_initialize(&ezfront_prefs, slim_false);
        if (is_focus_ring_enabled == TRUE)
        {
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidth, 		    NETFRONT_FOCUS_RING_WIDTH);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForControl,   NETFRONT_FOCUS_RING_WIDTH_FOR_CONTROL);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForIFrame,    NETFRONT_FOCUS_RING_WIDTH_FOR_IFRAME);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForPlugin,    NETFRONT_FOCUS_RING_WIDTH_FOR_PLUGIN);
        }
        else
        {
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidth, 		    0);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForControl,   0);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForIFrame,    0);
            NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fFocusOutlineWidthForPlugin,    0);
        }
#ifdef SLIM_CONFIG_USE_HBBTV
        NF_ENGINE_API_Front_PrefSet_setPref(nfc.engine_instance.appEzFront, &browser_prefs, &ezfront_prefs, NetfrontPanel_GetContentPanel());
#else
        NF_ENGINE_API_Front_PrefSet_setPref(nfc.engine_instance.appEzFront, &browser_prefs, &ezfront_prefs);
#endif /*SLIM_CONFIG_USE_HBBTV*/        
        NF_ENGINE_API_Front_PrefSet_finalize(&ezfront_prefs);
        NF_ENGINE_API_Front_BrowserPrefSet_finalize(&browser_prefs);
}

static void RegisterUserAgentField(void)
{
    UBYTE  user_agent[USER_AGENT_STRING_MAX_LENGTH] = {0};
    BYTE  nf_adap_layer_ver_details[NF_ADAPTAION_LAYER_VER_MAX_LENGTH] = {0};
    BYTE* nf_adap_layer_ver = NULL;
    BOOLEAN is_std_user_agent = NETFRONT_BROWSER_ENABLE_STD_USER_AGENT;
    USHORT user_agent_length = 0;

    if(is_std_user_agent == TRUE)
    {
    strncpy((char*)nf_adap_layer_ver_details,(const char*)GetMHCoreNetFrontBrowserVersion(),
                strlen((const char *)GetMHCoreNetFrontBrowserVersion()));
    nf_adap_layer_ver = (BYTE*)strtok((char*)nf_adap_layer_ver_details,(const char*)" ");

        APISprintf(0, (UBYTE*)user_agent,(const UBYTE*)"%s (%s; %s/%s(%s); %s; %s) %s/%d.%d",
                   USER_AGENT_STRING_START_NAME, USER_AGENT_CATEGORY_NAME,
                   NETFRONT_BROWSER_PRODUCT_NAME, nf_adap_layer_ver,
                   NETFRONT_EBL_RELEASE_VERSION, USER_AGENT_RENDER_ENGINE,
                   USER_AGENT_IDENTIFIER_NAME, USER_AGENT_BROWSER_NAME,
                   SLIM_VERSION_MAJOR, SLIM_VERSION_MINOR);
    }
    else
    {
        APIStrLen((const UBYTE *)NETFRONT_BROWSER_NDS_USER_AGENT, &user_agent_length);
        APIStrnCpy(user_agent, (const UBYTE *)NETFRONT_BROWSER_NDS_USER_AGENT, user_agent_length);
    }

   NF_ENGINE_API_Front_PrefSet_set(&browser_prefs, fNavigatorUserAgent, String_NewCS(SLIM_T(user_agent)));
}



