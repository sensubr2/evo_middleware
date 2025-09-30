#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "xtv1_037.h"

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiscrmn.h"
#include "apidld.h"
#include "api_dvci.h"
#include "apicagen.h"
#include "appams.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppENgine */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipf_application_manager.h>
#endif

#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "netfrontpanel.h"
#include "netfrontui.h"
#include "nfopacity.h"
#include "netfronttimer.h"
#include "nfp_videowindow.h"
#include "nfp_keyconfigurator.h"
#include "nfp_keyboard.h"
#include "nffile.h"
#include "nfplugin.h"
#include "nfavcomp.h"
#include "pinman.h"
#include "netfrontconfig.h"
#include "nfpeerhandler.h"
#include "netfrontdebug.h"
#include "netfunctdec.h"

#ifdef ENABLE_NF_URL_TESTING
    #define NF_URL_MIN_LENGTH 6
#endif

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_ENG_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifdef SLIM_CONFIG_USE_HBBTV
typedef struct _HBBTV_APP_DATA
{
    TString appid;
    slim_pix apppix;
}HBBTV_APP_DATA;
#endif

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
typedef enum _LOADING_ICON_ACTIVE_STATE
{
    LOADING_ICON_INACTIVE,
    LOADING_ICON_ACTIVE
}LOADING_ICON_ACTIVE_STATE;
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

static TAG f_fg_area = 0;
static TAG f_bg_area = 0;
static TAG f_onscr_plane_id = NULL;

/* pointer to created panel*/
NetFrontContext    nfc;

#ifdef PATCH_IGNORE_KEYS_ON_LOADING
static BOOLEAN f_is_page_loading = FALSE;
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
static LOADING_ICON_ACTIVE_STATE f_loading_icon_active_state    = LOADING_ICON_INACTIVE;
static LOADING_ICON_DOC_STATE    f_loading_icon_doc_state       = DOCSTATE_END;
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

static Netfront_app_engine  f_netAppEngine;
static UBYTE                *f_iApp_url = NULL;


static void UIFinalize(void);
static void InitializeNetFrontLibrary(void);
static STATUS SetHomePageURL(UBYTE *home_page_url);
static void PostInitAdaptation(void);

#ifndef SLIM_CONFIG_USE_HBBTV
static STATUS InitializePanel(void);
#endif /* !SLIM_CONFIG_USE_HBBTV */

static void InitializeConfig(void);
static STATUS PreInitAdaptation(UBYTE *home_page_url, TAG area_tag, TAG offscreen_area_tag, TAG onscr_plane_id);
static STATUS PreProcessURL(UBYTE* home_page_url);

#ifdef SLIM_CONFIG_USE_HBBTV
static STATUS InitializeHbbTVAppMgr(void);
static void UpdateConfigOnAppCreation(void);
static STATUS InitializeHbbTV(void);
static STATUS CreateHbbTVApplication(void);
static STATUS CreateKeyboardApp(void);
static HBBTV_APP_DATA f_keyboard_app_data;
static HBBTV_APP_DATA f_content_app_data;
#endif /* SLIM_CONFIG_USE_HBBTV */

#if defined(SLIM_CONFIG_USE_HBBTV) || defined(STB_PATCHES_SOP_WHITE_LIST)
static void AddWhiteList(void);
#endif /* SLIM_CONFIG_USE_HBBTV || STB_PATCHES_SOP_WHITE_LIST */

#ifdef STB_PATCHES_SOP_BLACK_LIST
static void AddAllowedUrlList(void);
#endif /* STB_PATCHES_SOP_BLACK_LIST */

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
static void ShowLoadingIcon(void);
static void HideLoadingIcon(void);
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

#ifdef SLIM_CONFIG_USE_USERSCRIPT
static void EnableUserScript(NF_ENGINE_DATA_TYPE_EFront appzfront, NF_ENGINE_DATA_TYPE_EPanel hezpanel);
#endif/* SLIM_CONFIG_USE_USERSCRIPT */

STATUS NetfrontEng_Init(UBYTE *szHomePageURL, TAG area_tag, TAG offscreen_area_tag, TAG onscr_plane_id)
{
    STATUS status = ERROR;
    NF_ENTRY_DBG(("NetfrontEng_Init"));

#ifdef ENABLE_NF_MEMTRACER
    NFMEMTRACER_Init();
#endif /*ENABLE_NF_MEMTRACER*/

    status = PreInitAdaptation(szHomePageURL, area_tag, offscreen_area_tag, onscr_plane_id);
    if (status == OK)
    {
        InitializeNetFrontLibrary();
        if (f_netAppEngine.appEzFront)
        {
            nfc.engine_instance = f_netAppEngine;
            InitializeConfig();

#ifdef SLIM_CONFIG_USE_HBBTV
            status = InitializeHbbTV();
#else
            status = InitializePanel();
#endif /* SLIM_CONFIG_USE_HBBTV */

            if (status == OK)
            {
                PostInitAdaptation();
            }
        }
        else
        {
            status = ERROR;
            NF_ERROR_DBG(("NetfrontEng_Init: f_netAppEngine.appEzFront is NULL "));
        }
    }
    NF_EXIT_DBG(("NetfrontEng_Init"));
    return status;
}

BOOLEAN NETFRONTENG_IsHDResolution(void)
{
    USHORT  display_resolution = 0;
    BOOLEAN is_hd              = FALSE;

    NF_ENTRY_DBG(("NETFRONTENG_IsHDResolution"));

    APIDavinci_GetInputResolution(&display_resolution);
    if((display_resolution == DR_1280X720P) || (display_resolution == DR_1920X1080I))
    {
        is_hd = TRUE;
    }

    NF_EXIT_DBG(("NETFRONTENG_IsHDResolution"));
    return (is_hd);
}

STATUS NetFrontBrowser_Hide(void)
{
#ifdef SLIM_CONFIG_USE_HBBTV
    slim_handle app_mgr = slim_nil;
#endif /* SLIM_CONFIG_USE_HBBTV */

    NF_ENTRY_DBG(("NetFrontBrowser_Hide"));
    KeyConfigurator_ResetState();
    UIFinalize();
    if (f_netAppEngine.appEzFront != NULL)
    {
        if (NETFRONTCONFIG_IsPersistantCookie() == TRUE)
        {
            NFCOOKIES_SaveToFile();
        }
    }

#ifdef SLIM_CONFIG_USE_HBBTV
    if (f_netAppEngine.appEzFront != NULL)
    {
        app_mgr = NF_ENGINE_API_Front_getAppMgr(f_netAppEngine.appEzFront);
    }

    if (app_mgr)
    {
#ifdef NF_VERSION_MAJOR_FOUR
        EBL_deleteAllPanels(f_netAppEngine.appEzFront);
#endif /* NF_VERSION_MAJOR_FOUR */
        TOIPFAppMgr_Finalize((TOIPFAppMgr) app_mgr);
        NETFRONTPANEL_FinalizeKeyboard();
    }
    NetfrontPanel_SetContentPanel(slim_nil);
#else

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
    NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_DOC_END);
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

    NetfrontPanel_Finalize();
#endif
    if (f_netAppEngine.appEzFront != NULL)
    {
        NF_ENGINE_API_Front_finalize(f_netAppEngine.appEzFront, NULL);
        f_netAppEngine.appEzFront = slim_nil;
        nfc.engine_instance.appEzFront = slim_nil;
    }

   /* Finalize NF opacity only if feature diversity is enabled */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
    NetFrontOpacity_Finalize();
#endif

    NFFILE_Finalize();

#ifdef ENABLE_STATUS_BAR
    RemoveStatusBar();
#endif /*ENABLE_STATUS_BAR*/

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NFAVCOMP_ResetState();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    if (Netfront_IsOverlayApp() == FALSE)
    {
        APIDavinci_CloseDownEngine();
    }

    APIClearArea(f_fg_area, 0);

    if (TRUE == VideoWindow_IsUsed())
    {
        ENGAPISystemEnableIOVideoWindows(FALSE, FALSE);
        VideoWindow_ClearAllState();
    }

    if (f_iApp_url != NULL)
    {
        NetfrontMemory_Free(f_iApp_url);
        f_iApp_url = NULL;
    }

#ifdef ENABLE_NF_MEMTRACER
    NFMEMTRACER_DisplayResult();
    NFMEMTRACER_Finalize();
#endif /*ENABLE_NF_MEMTRACER*/

    NF_EXIT_DBG(("NetFrontBrowser_Hide"));
    return OK;
}

#ifdef SLIM_CONFIG_USE_HBBTV
void NETFRONTENG_ShowKeyboardApp(void)
{
    TOIPFAppMgr app_mgr = slim_nil;
    NF_ENTRY_DBG(("NETFRONTENG_ShowKeyboardApp"));

    app_mgr = NF_ENGINE_API_Front_getAppMgr(f_netAppEngine.appEzFront);
    if((app_mgr != slim_nil) && (f_keyboard_app_data.apppix != slim_nil) && (f_keyboard_app_data.appid != slim_nil))
    {
        /* Activating the keyboard Application */
        TOIPFAppMgr_ShowApp(app_mgr, f_keyboard_app_data.apppix, f_keyboard_app_data.appid);
        NF_DBG(("NETFRONTENG_ShowKeyboardApp: keyboard application activated"));
    }

    NF_EXIT_DBG(("NETFRONTENG_ShowKeyboardApp"));
}

void NETFRONTENG_ShowContentApp(void)
{
    TOIPFAppMgr app_mgr = slim_nil;
    NF_ENTRY_DBG(("NETFRONTENG_ShowContentApp"));

    app_mgr = NF_ENGINE_API_Front_getAppMgr(f_netAppEngine.appEzFront);
    if((app_mgr != slim_nil) && (f_content_app_data.apppix != slim_nil) && (f_content_app_data.appid != slim_nil))
    {
        /* Activating the content Application */
        TOIPFAppMgr_ShowApp(app_mgr, f_content_app_data.apppix, f_content_app_data.appid);
        NF_DBG(("NETFRONTENG_ShowContentApp: content application activated"));
    }

    NF_EXIT_DBG(("NETFRONTENG_ShowContentApp"));
}
#endif

void NetFrontEng_GetFGAreaTag(TAG *on_screen)
{
    NF_ENTRY_DBG(("NetFrontEng_GetFGAreaTag"));
    *on_screen = f_fg_area;
    NF_EXIT_DBG(("NetFrontEng_GetFGAreaTag"));
}

void NETFRONTENG_GetOnScreenPlaneId(TAG *onscr_plane_id)
{
    NF_ENTRY_DBG(("NETFRONTENG_GetOnScreenPlaneId"));
    *onscr_plane_id = f_onscr_plane_id;
    NF_EXIT_DBG(("NETFRONTENG_GetOnScreenPlaneId"));
}


/* The function to be called when timer expires!!! */
void NetFrontEng_EngineProgress(void)
{
    NF_ENTRY_DBG(("NetFrontEng_EngineProgress"));

    NetFrontTimer_EnableFilter();
#ifdef ENABLE_MENU_PANEL

    if (NetfrontPanel_IsMenuDisplayed() == TRUE)
    {
        NF_ENGINE_DATA_TYPE_SEFront*   iself = NULL;
        slim_int sleep = 0;
        iself = slim_handle_lock(f_netAppEngine.appEzFront);
        sleep = NetfrontPanel_Progress(iself->browserLib);
        NF_ENGINE_API_Front_setTimer(iself->browserLib, sleep, (slim_opaque)f_netAppEngine.appEzFront);

        slim_handle_unlock(f_netAppEngine.appEzFront);
    }
    else
#endif /* ENABLE_MENU_PANEL */
    if ( (f_netAppEngine.appEzFront != NULL) && (NetfrontInit_GetStatus() == NETFRONT_BROWSER_WORKING) )
    {
        NF_ENGINE_API_Front_progress(f_netAppEngine.appEzFront);
    }
    NetFrontTimer_DisableFilterAndSetTimeout();

    NF_EXIT_DBG(("NetFrontEng_EngineProgress"));
    return;
}


NF_ENGINE_DATA_TYPE_EFront
    NetfrontEng_getEZFront(void)
    {
        return (nfc.engine_instance.appEzFront);
    }


STATUS NetfrontEng_SetHomePage(NF_ENGINE_DATA_TYPE_EPanel panel)
{
    slim_int error = SLIM_E_GENERIC;

    NF_ENTRY_DBG (("NetfrontEng_SetHomePage"));

    error = NF_ENGINE_API_Panel_setLocation(panel,  f_iApp_url);
    NF_DBG(("NetfrontEng_SetHomePage: Home Page URL [%s] ", f_iApp_url));

    if (error != SLIM_E_OK)
    {
        NF_FATAL_DBG(("Unable to set the location URL [%s] to Browser  - Error Code = %d\n", f_iApp_url, error));

        NetfrontInit_SetErrorCode(APPMGR_ERROR_FILE_OPEN);

#ifdef FEATURE_OVERLAY_APP
        if (Netfront_IsOverlayApp() == TRUE)
        {
            APPMGRExitOverlayApplication();
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            APISetMarkerEvent(MARKER_NETFRONT_EXIT);
        }
    }

    NF_EXIT_DBG(("NetfrontEng_SetHomePage"));
    return OK;
}

UBYTE* NetFrontEng_GetHomePageURL(void)
{
    return f_iApp_url;
}

void NetfrontEng_Exit(NF_EXIT_STATE enNFExitState)
{
    BOOLEAN is_exit_all = FALSE;

    NF_ENTRY_DBG (("NetfrontEng_Exit"));

    NF_DBG(("NetfrontEng_Exit: NFExitState[%d]", enNFExitState));

    if( enNFExitState == APPMGR_EXIT_ALL )
    {
        is_exit_all = TRUE;
    }

#ifdef FEATURE_OVERLAY_APP
    if (Netfront_IsOverlayApp() == TRUE)
    {
        APPMGRExitOverlayApplication();
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        APPMGRApplicationFinished(is_exit_all);
    }

    NF_EXIT_DBG (("NetfrontEng_Exit"));
}

#ifdef PATCH_IGNORE_KEYS_ON_LOADING
void
NetfrontEng_SetPageLoadingStatus(BOOLEAN state)
{
    NF_ENTRY_DBG(("NetfrontEng_SetPageLoadingStatus"));
    f_is_page_loading = state;
    NF_EXIT_DBG(("NetfrontEng_SetPageLoadingStatus"));
}

BOOLEAN
NetfrontEng_GetPageLoadingStatus(void)
{
    NF_ENTRY_DBG(("NetfrontEng_GetPageLoadingStatus"));
    NF_EXIT_DBG(("NetfrontEng_GetPageLoadingStatus"));
    return f_is_page_loading;
}
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/


void NetFrontEng_LaunchErrorPageTriggerURL(void)
{
    slim_int inout_url_len = 0;
    slim_char *url = slim_nil;
    NF_ENTRY_DBG(("NetFrontEng_LaunchErrorPageTriggerURL"));
    EBLPanel_getURL(NetfrontPanel_GetContentPanel(), slim_nil, &inout_url_len);
    if (inout_url_len > 0)
    {
        url = NetfrontMemory_Malloc(inout_url_len + 1);
        if (url != slim_nil)
        {
            EBLPanel_getURL(NetfrontPanel_GetContentPanel(), url, &inout_url_len);
            if (inout_url_len > 0)
            {
                slim_char *actual_url = (slim_char *)strstr((const char *)url, (const char *)"&errorURL=");
                if (actual_url)
                {
                    actual_url += slim_strlen((UBYTE *)"&errorURL=");
                    NF_DBG(("NetFrontEng_LaunchErrorPageTriggerURL: Acutal page"
                        " Url while on error page [%s] ", actual_url));
                    NF_ENGINE_API_Panel_setLocation(NetfrontPanel_GetContentPanel(),  actual_url);
                }
            }
            NetfrontMemory_Free(url);
        }
    }
    NF_EXIT_DBG(("NetFrontEng_LaunchErrorPageTriggerURL"));
}

BOOLEAN NETFRONTENG_IsActive(void)
{
    BOOLEAN is_active = FALSE;

    NF_ENTRY_DBG(("NETFRONTENG_IsActive"));

#ifdef FEATURE_OVERLAY_APP
    if (TRUE == Netfront_IsOverlayApp())
    {
        if (APPMGR_APP_STATE_ACTIVE_FOCUSSED == APPMGRGetOverlayAppState())
        {
            is_active = TRUE;
        }
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        is_active = TRUE;
    }

    NF_DBG(("NETFRONTENG_IsActive: is_active[%d]", is_active));
    NF_EXIT_DBG(("NETFRONTENG_IsActive"));
    return(is_active);
}

#ifndef SLIM_CONFIG_USE_HBBTV
static STATUS InitializePanel(void)
{
    STATUS status = ERROR;

    status = NetfrontPanel_Initialise(f_fg_area);

    if (status == OK)
    {
        status = NetfrontEng_SetHomePage(NetfrontPanel_GetContentPanel());
    }

    return status;
}
#endif /* !SLIM_CONFIG_USE_HBBTV */

static void PostInitAdaptation(void)
{
    BOOLEAN is_logging_enabled = FALSE;

#ifdef ENABLE_TEXT_INPUT_VIA_KEYPAD
    NF_ENGINE_API_Front_RegisterCB_textEditor(f_netAppEngine.appEzFront,EZPlus_texteditorproc, NULL);
#endif /*ENABLE_TEXT_INPUT_VIA_KEYPAD*/

    if(NFCFG_IsKeyboardEnabled() == TRUE)
    {
        NF_ENGINE_API_Front_RegisterCB_textEditor(f_netAppEngine.appEzFront, KEYBOARD_Activate, NULL);
    }
    APPAMS_IsTransitionLoggingEnabled(&is_logging_enabled);
    if(is_logging_enabled)
    {
        APPAMS_SignalApplicationStart();
    }
    Netfront_SetDebugCallbacks();

#ifdef ENABLE_NDS_SGW
    SGW_RegisterNDSDigestAuthCreate();
#endif /* ENABLE_NDS_SGW */

    /* Initialize NF opacity only if feature diversity is enabled */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
    NetFrontOpacity_Initialize(f_netAppEngine.appEzFront);
#endif /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    /* Reset the subtitle state to the user setting*/
    NFAVCOMP_RestoreUserState();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#if defined(SLIM_CONFIG_USE_HBBTV) || defined(STB_PATCHES_SOP_WHITE_LIST)
    AddWhiteList();
#endif /* SLIM_CONFIG_USE_HBBTV || STB_PATCHES_SOP_WHITE_LIST */

#ifdef STB_PATCHES_SOP_BLACK_LIST
    AddAllowedUrlList();
#endif /* STB_PATCHES_SOP_BLACK_LIST */

    if (NFCFG_IsUserScriptEnabled())
    {
#ifdef SLIM_CONFIG_USE_USERSCRIPT     
        EnableUserScript(f_netAppEngine.appEzFront, NetfrontPanel_GetContentPanel());
#endif /* SLIM_CONFIG_USE_USERSCRIPT */        
    }

    NFPLUGIN_Initialize();
}

#ifdef SLIM_CONFIG_USE_HBBTV


static STATUS InitializeHbbTV(void)
{
    STATUS status          = ERROR;
    RECT_AREA content_area = {0};

    NetfrontPanel_GetContentBrowserArea(&content_area);
    EBL_setDefaultPanelSize(f_netAppEngine.appEzFront, content_area.width, content_area.height);

    status = InitializeHbbTVAppMgr();
    if (status == OK)
    {
        if (f_iApp_url != NULL)
        {
            if(NFCFG_IsKeyboardEnabled() == TRUE)
            {
                /* Creating the keyboard application */
                CreateKeyboardApp();
            }
            status = CreateHbbTVApplication();
            if (status == OK)
            {
                UpdateConfigOnAppCreation();
            }
        }
    }

    return status;
}


static STATUS InitializeHbbTVAppMgr(void)
{
    STATUS status = ERROR;
    TOIPFAppMgr app_mgr;

    app_mgr = TOIPFAppMgr_Initialize((slim_opaque)f_netAppEngine.appEzFront);
    if (app_mgr != slim_nil)
    {
        NF_ENGINE_API_Front_setAppMgr(f_netAppEngine.appEzFront, (slim_handle)app_mgr);
        status = OK;
    }

    NF_DBG(("InitializeHbbTVAppMgr return status = [%d]", status));

    return status;
}

static STATUS CreateHbbTVApplication(void)
{
    STATUS status = ERROR;
    slim_bool app_create_status = slim_false;
    TOIPFAppMgr app_mgr;
    TBrowserWindow * brwindow = slim_nil;
    slim_opaque panel = slim_nil;
    TString appid = slim_nil;
    slim_pix apppix = slim_nil;
    TString srcappid = String_NewCS(SLIM_T("apid: 0000"));

    app_mgr = NF_ENGINE_API_Front_getAppMgr(f_netAppEngine.appEzFront);

    if (app_mgr != slim_nil)
    {
        /* TODO: Remove srcappid as tjere is no parent for this app */
        app_create_status = TOIPFAppMgr_CreateApp(app_mgr, f_iApp_url, slim_false, srcappid, slim_pix_nil,
            OIPFAPPLICATIONTYPE_USER, &appid , &brwindow, &panel, &apppix);
        if (app_create_status)
        {
            status = OK;
		    f_content_app_data.appid   = appid;
			f_content_app_data.apppix  = apppix;
        }
    }

    NF_DBG(("CreateHbbTVApplication returns status = [%d]", status));
    return status;
}

static STATUS CreateKeyboardApp(void)
{
    STATUS status = ERROR;
    slim_bool app_create_status = slim_false;
    TOIPFAppMgr app_mgr;
    TBrowserWindow * brwindow = slim_nil;
    slim_opaque panel = slim_nil;
    TString kb_appid = slim_nil;
    slim_pix kb_apppix = slim_nil;
    TString srcappid = String_NewCS(SLIM_T("apid:0001"));

    app_mgr = NF_ENGINE_API_Front_getAppMgr(f_netAppEngine.appEzFront);

    if (app_mgr != slim_nil)
    {
        app_create_status = TOIPFAppMgr_CreateApp(app_mgr, (slim_char*)NETFRONT_KEYBOARD_PANEL_URL, slim_false, srcappid, slim_pix_nil,
            OIPFAPPLICATIONTYPE_USER, &kb_appid , &brwindow, &panel, &kb_apppix);
        if (app_create_status)
        {
            status = OK;
            f_keyboard_app_data.appid   = kb_appid;
            f_keyboard_app_data.apppix  = kb_apppix;
        }
    }

    NF_DBG(("CreateKeyboardApp return status:[%d]", status));
    return status;
}

static void UpdateConfigOnAppCreation(void)
{
    NF_ENGINE_DATA_TYPE_EPanel panel = slim_nil;

    panel = EBL_GetCurrentPanel(f_netAppEngine.appEzFront);
    if (panel != slim_nil)
    {
        NetfrontPanel_SetContentPanel(panel);

        NF_ENGINE_API_Front_RegisterCB_uiControl(f_netAppEngine.appEzFront, NetFrontPanelEventHandler, NULL);
        NF_ENGINE_API_Panel_setFocusHandlerType(panel, SLIM_NF_BRFOCUS_TYPE_CUSTOM_4WAY);
    }
}
#endif /* SLIM_CONFIG_USE_HBBTV */

#if defined(SLIM_CONFIG_USE_HBBTV) || defined(STB_PATCHES_SOP_WHITE_LIST)
static void AddWhiteList(void)
{
    USHORT path_idx             = 0;
    ULONG  file_path_list_size  = 0;
    UBYTE *file_path_list[]     = NF_WHITE_LIST_URL_PATHS;

    EBL_addWhiteFile(f_netAppEngine.appEzFront, (slim_char *)"file:/NDS_EXT/");

    file_path_list_size = sizeof(file_path_list)/sizeof(UBYTE*);
    
    if (file_path_list_size)
    {
        for (path_idx = 0; path_idx < file_path_list_size; path_idx++)
        {
            if (NULL != file_path_list[path_idx])
            {
                /* Adding project configured white list paths */
                EBL_addWhiteFile(f_netAppEngine.appEzFront, (slim_char *)file_path_list[path_idx]);
            }
        }
    }
}
#endif /* SLIM_CONFIG_USE_HBBTV || STB_PATCHES_SOP_WHITE_LIST */

#ifdef STB_PATCHES_SOP_BLACK_LIST
static void AddAllowedUrlList(void)
{
    UBYTE   *path_list[]      = NF_ALLOWED_URL_LIST;
    ULONG   path_list_size    = 0;
    USHORT  path_count        = 0;
    BOOLEAN is_url_list_valid = FALSE;

    path_list_size = sizeof(path_list) / sizeof(UBYTE *);

    if (0 < path_list_size)
    {
        for (path_count = 0; path_count < path_list_size; ++path_count)
        {
            if (NULL != path_list[path_count])
            {
                is_url_list_valid = TRUE;

                EBL_addBlackFile(f_netAppEngine.appEzFront, (slim_char *)path_list[path_count]);
            }
        }

        if (TRUE == is_url_list_valid)
        {
            EBL_addBlackFile(f_netAppEngine.appEzFront, (slim_char *)FILE_IDENTIFIER);

            EBL_addBlackFile(f_netAppEngine.appEzFront, (slim_char *)DVB_LOWER_CASE_IDENTIFIER);
            EBL_addBlackFile(f_netAppEngine.appEzFront, (slim_char *)DVB_UPPER_CASE_IDENTIFIER);

            EBL_enableBlackList(f_netAppEngine.appEzFront, slim_true);
        }
    }
}
#endif /* STB_PATCHES_SOP_BLACK_LIST */

#ifdef SLIM_CONFIG_USE_USERSCRIPT
static void EnableUserScript(NF_ENGINE_DATA_TYPE_EFront appzfront, NF_ENGINE_DATA_TYPE_EPanel hezpanel)
{
    TBrowser       *tbrowser       = NULL;
    TBrowserWindow *browser_window = slim_nil;
    slim_int       engine_status   = SLIM_E_GENERIC;

    tbrowser = NF_ENGINE_API_Front_getBrowser(appzfront);

    if (NULL != tbrowser)
    {
        engine_status = TBrowser_SetUserScriptURL(tbrowser, (slim_char*)NETFRONT_USER_SCRIPT_URL,
            slim_strlen((slim_char*)NETFRONT_USER_SCRIPT_URL), SLIM_CHARSET_UTF_8, SLIM_FLAG_NONE);
        
        if (SLIM_E_OK == engine_status)
        {
            browser_window = EBLPanel_getBrowserWindow(hezpanel);
            if (NULL != browser_window)
            {
                TBrowser_WindowSetEnableUserScript(tbrowser, browser_window, slim_true);
            }
        }
        else
        {
            NF_ERROR_DBG(("EnableUserScript: TBrowser_SetUserScriptURL failed, "
                "engine_status[%d]", engine_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("EnableUserScript: NF_ENGINE_API_Front_getBrowser failed"));
    }
}
#endif /* SLIM_CONFIG_USE_USERSCRIPT */

static void InitializeConfig(void)
{

    /* set the preferences for this instance of Netfront */
    NetFrontEngineSetPreferences(f_netAppEngine.appEzFront);

    if (NETFRONTCONFIG_IsPersistantCookie() == TRUE)
    {
        NFCOOKIES_LoadFromFile(f_netAppEngine.appEzFront);
    }
}

static void InitializeNetFrontLibrary(void)
{
    NF_ENGINE_DATA_TYPE_EnvironmentPrefs   envPrefs = {0};

    envPrefs.iniPath           = slim_nil;
    envPrefs.platformSeparator = (unsigned char *)"\\";
    envPrefs.platformLinefeed  = (unsigned char *)"\r\n";
    envPrefs.wirelessProfile   = FALSE;
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
    envPrefs.mallocProc        = NFTANKMEM_TankMalloc;
    envPrefs.freeProc          = NFTANKMEM_TankFree;
    envPrefs.heap              = NULL; /* Do not create here */
    envPrefs.heapSize          = NFMEM_GetMaxMemory();
#ifdef SLIM_CONFIG_MOD_MEMORY
    envPrefs.reallocProc                = NFTANKMEM_TankRealloc;
    envPrefs.tankMemoryAutoExtend       = slim_false;
    envPrefs.tankMemoryMinSubTankBytes  = (slim_int)NFTANKMEM_GetSubTankSize;
    envPrefs.tankMemoryMaxTotalBytes    = (slim_int)NFMEM_GetMaxMemory;
#endif /* SLIM_CONFIG_MOD_MEMORY */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */

    NF_DBG(("NetForntEng: Calling Initialize "));

    f_netAppEngine.appEzFront = NF_ENGINE_API_Front_initialize(NULL,       /*pd */
                                    NetFrontTimer_SetTimeOut, /*NetFrontTimer_SetTimeOut, timer proc */
                                    &f_netAppEngine, /* timer proc arg */
                                    NetFrontpre_CommandCallBack, /* precommand */
                                    NetFrontpost_CommandCallBack, /* postcommand */
                                    envPrefs,   /*sEZBEnvironmentPrefs in_envPrefs,*/
                                    &f_netAppEngine /* in_arg */
                                );
}

static STATUS SetHomePageURL(UBYTE *home_page_url)
{
    STATUS status = ERROR;

#ifdef ENABLE_NF_URL_TESTING
    UBYTE  *nf_launch_url        = NULL;
    USHORT nf_launch_url_length  = 0;

    nf_launch_url = getenv("NF_URL");
    APIStrLen(nf_launch_url, &nf_launch_url_length);
#endif
#ifdef _WIN32
    USHORT length = 0;
    if (home_page_url[0] == 'f' || home_page_url[0] == 'F')
    {
        APIStrLen (home_page_url, &length);
        f_iApp_url = NetfrontMemory_Malloc(length + 8);
        if (f_iApp_url)
        {
            memset(f_iApp_url, 0, (length+8));
            APIStrCpy (f_iApp_url, "file:/");
            APIStrCat (f_iApp_url, &home_page_url[8]);
            status = OK;
            NF_DBG(("SetHomePageURL: MHDK Local URL: Home Page URL [%s] ", f_iApp_url));
        }
        else
        {
            NF_ERROR_DBG(("SetHomePageURL: Unable to alloc mem of size [%d]", length));
        }
    }
    else
#endif /* _WIN32 */
#ifdef ENABLE_NF_URL_TESTING
    if (nf_launch_url != NULL)
    {
        if (nf_launch_url_length > NF_URL_MIN_LENGTH)
        {
            f_iApp_url = NFMEM_Malloc(nf_launch_url_length + 1);
            if (f_iApp_url)
            {
                APIStrCpy(f_iApp_url, nf_launch_url);
                status = OK;
            }
            else
            {
                NF_ERROR_DBG(("SetHomePageURL: Unable to alloc mem of size [%d]", (nf_launch_url_length + 1)));
            }
        }
        else
        {
            NF_ERROR_DBG(("SetHomePageURL: Invalid URL[%s]", nf_launch_url));
        }
    }
    else
#endif
    {
        status = PreProcessURL(home_page_url);
    }

    return status;
}

static STATUS PreProcessURL(UBYTE* home_page_url)
{
    USHORT url_length = 0;
    STATUS status = ERROR;

    status = APIStrLen(home_page_url, &url_length);
    if (status == OK)
    {
        /* check if url is having schema "dsmcc:/" or "DSMCC:/" */
        if ((0 == strncmp((char *)home_page_url, DSMCC_LOWER_CASE_IDENTIFIER, DSMCC_IDENTIFIER_LEN)) ||
            (0 == strncmp((char *)home_page_url, DSMCC_UPPER_CASE_IDENTIFIER, DSMCC_IDENTIFIER_LEN)))
        {
            /* dsmcc:/ has to replaced by dvb://, so length is (url_length - 7 + 6) */
            f_iApp_url = NetfrontMemory_Malloc(url_length - 1);
            if (f_iApp_url)
            {
                sprintf((char *)f_iApp_url, "%s", DVB_LOWER_CASE_IDENTIFIER);
                APIStrnCpy(f_iApp_url + DVB_IDENTIFIER_LEN,
                           home_page_url + DSMCC_IDENTIFIER_LEN,
                           (url_length - DSMCC_IDENTIFIER_LEN));
            }
            else
            {
                status = ERROR;
            }
       }
       else
       {
            f_iApp_url = NetfrontMemory_Malloc(url_length);
            if (f_iApp_url)
            {
                APIStrCpy (f_iApp_url, home_page_url);
            }
            else
            {
                status = ERROR;
            }
       }
       NF_DBG(("PreProcessURL: Home Page URL is [%s]", f_iApp_url));
   }
   return status;
}

static STATUS PreInitAdaptation(UBYTE *home_page_url, TAG area_tag, TAG offscreen_area_tag, TAG onscr_plane_id)
{
    STATUS status = ERROR;

    NFFILE_Initialize();
    NFPEER_Initialize ();
    KeyConfigurator_ResetState();
    NetfrontPanel_PreInitialise(area_tag);

    if (home_page_url != NULL)
    {
        status = SetHomePageURL(home_page_url);
    }
    else
    {
        NF_ERROR_DBG(("PreInitAdaptation: Note: URL is NULL!!!"));
#ifdef SLIM_CONFIG_USE_HBBTV
        /* We are allowing the NetFront engine to initialize even if the URL is
           NULL, becuase, AIT trigger can be sent separately after initializing
           NetFront Engine for HbbTV applications */
        status = OK;
#endif
    }

    f_fg_area = area_tag;
    f_bg_area = offscreen_area_tag;
    f_onscr_plane_id = onscr_plane_id;

    /*start the DV3 engine*/
    APIClearArea(f_fg_area, 0);
    APIClearArea(f_bg_area, 0);
    APIShowArea(f_fg_area, TRUE);

#ifdef FEATURE_OVERLAY_APP
    if (Netfront_IsOverlayApp() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
    {
        APIDavinci_StartEngine(f_fg_area, f_bg_area);
    }

    return status;
}

static void UIFinalize(void)
{
#if defined (ENABLE_VIRTUAL_KEYPAD) || defined (ENABLE_DIALOG_BOX) || defined (ENABLE_CONTEXTUAL_ZOOM)
    STATUS status = ERROR;
#endif /* ENABLE_VIRTUAL_KEYPAD || ENABLE_DIALOG_BOX || ENABLE_CONTEXTUAL_ZOOM */

#ifdef ENABLE_VIRTUAL_KEYPAD
    /*Finalise the keyinput module*/
    status = KEYINPUT_Finalize();
    NF_DBG(("NETFRONTENG.C Finalize-KEYINPUT_Finalize status[%X]",status ));
#endif /* ENABLE_VIRTUAL_KEYPAD */

#ifdef ENABLE_DIALOG_BOX
    /*Finalise the dialog module*/
    status = DIALOG_Finalize();
    NF_DBG(("NETFRONTENG.C Finalize-DIALOG_Finalize status[%X]",status ));
#endif /*ENABLE_DIALOG_BOX*/

#ifdef ENABLE_CONTEXTUAL_ZOOM
    /*Finalise the zoominout module*/
    status = NFZOOMINOUT_Finalize();
    NF_DBG(("NETFRONTENG.C Finalize-DIALOG_Finalize status[%X]",status ));
#endif /*ENABLE_CONTEXTUAL_ZOOM*/
    return;
}

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
void NETFRONTENG_ShowLoadingIcon(LOADING_ICON_EVENT_STATE event_state)
{
    BOOLEAN          is_overlap_app    = FALSE;
#ifdef FEATURE_OVERLAY_APP
    APPMGR_APP_STATE overlay_app_state = APPMGR_APP_STATE_UNDEF;
#endif /* FEATURE_OVERLAY_APP */

    NF_ENTRY_DBG(("NETFRONTENG_ShowLoadingIcon"));

    is_overlap_app = Netfront_IsOverlayApp();

#ifdef FEATURE_OVERLAY_APP
    overlay_app_state = APPMGRGetOverlayAppState();
    NF_DBG(("NETFRONTENG_ShowLoadingIcon: overlay_app_state[%d]", overlay_app_state));
#endif /* FEATURE_OVERLAY_APP */

    NF_DBG(("NETFRONTENG_ShowLoadingIcon: f_loading_icon_doc_state[%d] is_overlap_app[%d]",
        f_loading_icon_doc_state, is_overlap_app));

    switch(event_state)
    {
        case LOADING_ICON_EVENT_DOC_START:
        {
#ifdef FEATURE_OVERLAY_APP
            if (is_overlap_app)
            {
                if (DOCSTATE_END == f_loading_icon_doc_state)
                {
                    if (APPMGR_APP_STATE_ACTIVE_FOCUSSED == overlay_app_state)
                    {
                        ShowLoadingIcon();
                    }
                    else
                    {
                        f_loading_icon_active_state = LOADING_ICON_ACTIVE;
                    }
                }
            }
            else
#endif /* FEATURE_OVERLAY_APP*/
            {
                if (DOCSTATE_END == f_loading_icon_doc_state)
                {
                    ShowLoadingIcon();
                }
            }

            f_loading_icon_doc_state = DOCSTATE_START;
        }
        break;

        case LOADING_ICON_EVENT_FOCUS:
        {
            if (is_overlap_app && (DOCSTATE_START == f_loading_icon_doc_state))
            {
                ShowLoadingIcon();
            }
        }
        break;

        default:
            NF_ERROR_DBG(("NETFRONTENG_ShowLoadingIcon: invalid event_state"));
        break;
    }

    NF_EXIT_DBG(("NETFRONTENG_ShowLoadingIcon"));
}

void NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_STATE event_state)
{
    BOOLEAN          is_overlap_app    = FALSE;
#ifdef FEATURE_OVERLAY_APP
    APPMGR_APP_STATE overlay_app_state = APPMGR_APP_STATE_UNDEF;
#endif /* FEATURE_OVERLAY_APP */

    NF_ENTRY_DBG(("NETFRONTENG_HideLoadingIcon"));

    is_overlap_app = Netfront_IsOverlayApp();

#ifdef FEATURE_OVERLAY_APP
    overlay_app_state = APPMGRGetOverlayAppState();
    NF_DBG(("NETFRONTENG_ShowLoadingIcon: overlay_app_state[%d]", overlay_app_state));
#endif /* FEATURE_OVERLAY_APP */

    NF_DBG(("NETFRONTENG_HideLoadingIcon: f_loading_icon_doc_state[%d] is_overlap_app[%d]",
        f_loading_icon_doc_state, is_overlap_app));

    switch(event_state)
    {
        case LOADING_ICON_EVENT_DOC_END:
        {
#ifdef FEATURE_OVERLAY_APP
            if (is_overlap_app)
            {
                if (DOCSTATE_START == f_loading_icon_doc_state)
                {
                    if (APPMGR_APP_STATE_ACTIVE_FOCUSSED == overlay_app_state)
                    {
                        HideLoadingIcon();
                    }
                    else
                    {
                        f_loading_icon_active_state = LOADING_ICON_INACTIVE;
                    }
                }
            }
            else
#endif /* FEATURE_OVERLAY_APP */
            {
                if (DOCSTATE_START == f_loading_icon_doc_state)
                {
                    HideLoadingIcon();
                }
            }

            f_loading_icon_doc_state = DOCSTATE_END;
        }
        break;

        case LOADING_ICON_EVENT_MINIMIZE:
        {
            if (is_overlap_app && (DOCSTATE_START == f_loading_icon_doc_state))
            {
                HideLoadingIcon();
            }
        }
        break;

        default:
            NF_ERROR_DBG(("NETFRONTENG_HideLoadingIcon: invalid event_state"));
        break;
    }

    NF_EXIT_DBG(("NETFRONTENG_HideLoadingIcon"));
}

static void ShowLoadingIcon(void)
{
    STATUS  status                  = ERROR;
    BOOLEAN is_draw_at_once_enabled = FALSE;

    is_draw_at_once_enabled = NETFRONTCONFIG_IsDrawAtOnceEnabled();

    NF_DBG(("ShowLoadingIcon: f_loading_icon_active_state[%d] is_draw_at_once_enabled[%d]",
        f_loading_icon_active_state, is_draw_at_once_enabled));

    if (LOADING_ICON_INACTIVE == f_loading_icon_active_state)
    {
        if (TRUE == is_draw_at_once_enabled)
        {
            APIDavinci_OnscreenLock(0);
        }

        status = APPMGRShowLoadingIcon();
        NF_DBG(("ShowLoadingIcon: APPMGRShowLoadingIcon - status[%d]", status));

        f_loading_icon_active_state = LOADING_ICON_ACTIVE;
    }
}

static void HideLoadingIcon(void)
{
    STATUS  status                  = ERROR;
    BOOLEAN is_draw_at_once_enabled = FALSE;

    is_draw_at_once_enabled = NETFRONTCONFIG_IsDrawAtOnceEnabled();

    NF_DBG(("HideLoadingIcon: f_loading_icon_active_state[%d] is_draw_at_once_enabled[%d]",
        f_loading_icon_active_state, is_draw_at_once_enabled));

    if (LOADING_ICON_ACTIVE == f_loading_icon_active_state)
    {
        status = APPMGRHideLoadingIcon();
        NF_DBG(("HideLoadingIcon: APPMGRHideLoadingIcon - status[%d]", status));

        f_loading_icon_active_state = LOADING_ICON_INACTIVE;

        if (TRUE == is_draw_at_once_enabled)
        {
            APIDavinci_OnscreenUnlock();
        }
    }
}
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

