#ifndef __WKDEBUG_H__
#define __WKDEBUG_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>


/*****************************************************************************/
/* Global Debug */
/* #define WK_ENABLE_ALL_DEBUG */
/* #define WK_ENABLE_ENTRY_EXIT_DEBUG */
/* #define WK_ENABLE_PARAM_DEBUG */

/*****************************************************************************/
/* Module Debug */
/* #define WK_INIT_DEBUG */
/* #define WK_PLUGIN_DEBUG */
/* #define WK_NETWORK_DEBUG */
/*****************************************************************************/


/* Default Modules */
#ifdef ENABLE_WEBKIT_ENGINE_DEBUG
#define WK_DEBUG

/* Basic Modules */
#define WK_INIT_DEBUG
#define WK_LAUNCHER_DEBUG
#define WK_ALERT_DEBUG
#endif

#define DEBUG_MSG(MSG...) MSG

#ifndef WKDBG_MODULE_ID
    /*#warning "WK_MODULE_ID macor has to be defined as one value from ModuleId enum !!! "*/
    #define WKDBG_MODULE_ID (0)
#endif

typedef enum _WkLogLevel {
    WkLogLevelFatal,
    WkLogLevelError,
    WkLogLevelInfo,
    WkLogLevelEntry,
    WkLogLevelExit,
    WkLogLevelMax
} WkLogLevel;

/* Each file should have below definition at the top
        // To Support Dynamic Logging (in future)
        #define WK_MODULE_ID    WkModuleIdGlobal
        // To Support Module based logging
        #define WK_DBG(x)       WK_INIT_DBG(x)
*/

void WKDEBUG_Log(int mouldeId, int logLevel, const char* fileName, int lineNo, const char* funcName, const char *msg, ...);
void WKDEBUG_Init(void);

#ifdef ENABLE_WEBKIT_ENGINE_DEBUG
    #define WK_FATAL_DBG(x) WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelFatal,      __FILE__, __LINE__, __FUNCTION__, DEBUG_MSG x)
    #define WK_ERROR_DBG(x) WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelError,      __FILE__, __LINE__, __FUNCTION__, DEBUG_MSG x)
    #define WK_INFO_DBG(x)  WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelInfo,       __FILE__, __LINE__, __FUNCTION__, DEBUG_MSG x)
#else
    #define WK_FATAL_DBG(x)
    #define WK_ERROR_DBG(x)
    #define WK_INFO_DBG(x)
#endif /* ENABLE_WEBKIT_ENGINE_DEBUG */

#if defined(ENABLE_WEBKIT_ENGINE_DEBUG) && (defined(WK_ENABLE_ALL_DEBUG) || defined(WK_ENABLE_ENTRY_EXIT_DEBUG) || (DIAG_DEBUG_LEVEL >= 6))
    #define WK_ENTRY_DBG(x) WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelEntry,  __FILE__, __LINE__, __FUNCTION__, "Entry ")
    #define WK_EXIT_DBG(x)  WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelExit,  __FILE__, __LINE__, __FUNCTION__, "Exit ")
#else
    #define WK_ENTRY_DBG(x)
    #define WK_EXIT_DBG(x)
#endif

/*****************************************************************************/

#if (defined WK_DEBUG && (defined WK_INIT_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_INIT_DBG(params) WK_INFO_DBG(params)
#else
#define WK_INIT_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_LAUNCHER_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_LAUNCHER_DBG(params) WK_INFO_DBG(params)
#else
#define WK_LAUNCHER_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_VIDEO_WINDOW_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_VIDEO_WINDOW_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_VIDEO_WINDOW_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_SERVICE_SELECTION_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_SERVICE_SELECTION_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_SERVICE_SELECTION_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_APP_MGR_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_APP_MGR_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_APP_MGR_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_CA_INFO_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_CA_INFO_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_CA_INFO_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_DTV_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_DTV_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_DTV_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_SYS_UTILS_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_SYS_UTILS_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_SYS_UTILS_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_KEY_CONFIG_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_KEY_CONFIG_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_KEY_CONFIG_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_IPCONFIG_DBG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_IPCONFIG_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_IPCONFIG_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_SVC_ENQ_DBG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_SVC_ENQ_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_SVC_ENQ_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_PLUGIN_BASE_DEBUG || defined WK_PLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_PLUGIN_BASE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_PLUGIN_BASE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_COOKIE_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_COOKIE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_COOKIE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_DSMCC_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_DSMCC_DEBUG(params) WK_INFO_DBG(params)
#else
#define WK_DSMCC_DEBUG(params)
#endif

#if (defined WK_DEBUG && (defined WK_MEDIA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_MEDIA_DBG(params) WK_INFO_DBG(params)
#else
#define WK_MEDIA_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_EVENT_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_EVENT_DBG(params) WK_INFO_DBG(params)
#else
#define WK_EVENT_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_MUTEX_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_MUTEX_DBG(params) WK_INFO_DBG(params)
#else
#define WK_MUTEX_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_UTIL_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_UTIL_DBG(params) WK_INFO_DBG(params)
#else
#define WK_UTIL_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_IME_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_IME_DBG(params) WK_INFO_DBG(params)
#else
#define WK_IME_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_FILE_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_FILE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_FILE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_GLUE_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_GLUE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_GLUE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_MEMORY_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_MEMORY_DBG(params) WK_INFO_DBG(params)
#else
#define WK_MEMORY_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_CONFIG_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_CONFIG_DBG(params) WK_INFO_DBG(params)
#else
#define WK_CONFIG_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_BROWSERAPP_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_BROWSERAPP_DBG(params) WK_INFO_DBG(params)
#else
#define WK_BROWSERAPP_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_WEBPLUGIN_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_WEBPLUGIN_DBG(params) WK_INFO_DBG(params)
#else
#define WK_WEBPLUGIN_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_QTBROWSER_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_QTBROWSER_DBG(params) WK_INFO_DBG(params)
#else
#define WK_QTBROWSER_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_KEYBOARD_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_KEYBOARD_DBG(params) WK_INFO_DBG(params)
#else
#define WK_KEYBOARD_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_JSPA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JSPA_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JSPA_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_JSPA_AMP_DEBUG || defined WK_JSPA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JSPA_AMP_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JSPA_AMP_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_JSPA_SYS_DEBUG || defined WK_JSPA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JSPA_SYS_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JSPA_SYS_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_JSPA_APPMGR_DEBUG || defined WK_JSPA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JSPA_APPMGR_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JSPA_APPMGR_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_JSPA_FILESYSTEM_DEBUG || defined WK_JSPA_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JSPA_FILESYSTEM_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JSPA_FILESYSTEM_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_INJECTABLE_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_INJECTABLE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_INJECTABLE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_MEMORY_PROFILE_DBG || defined WK_ENABLE_ALL_DEBUG))
#define WK_MEMORY_PROFILE_DBG(params) WK_INFO_DBG(params)
#else
#define WK_MEMORY_PROFILE_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_WEBDRIVER_DBG || defined WK_ENABLE_ALL_DEBUG))
#define WK_WEBDRIVER_DBG(params) WK_INFO_DBG(params)
#else
#define WK_WEBDRIVER_DBG(params)
#endif

#ifdef WK_IEX_DEBUG
#define WK_IEX_DBG(params) WKDEBUG_Log(WKDBG_MODULE_ID, WkLogLevelInfo,       __FILE__, __LINE__, __FUNCTION__, DEBUG_MSG params)
#else
#define WK_IEX_DBG(params)
#endif

#if (defined WK_DEBUG && (defined WK_NETWORK_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_NETWORK_DEBUG(params) WK_INFO_DBG(params)
#else
#define WK_NETWORK_DEBUG(params)
#endif

#if (defined WK_DEBUG && (defined WK_ALERT_DEBUG || defined WK_ENABLE_ALL_DEBUG))
#define WK_JS_DBG(params) WK_INFO_DBG(params)
#else
#define WK_JS_DBG(params)
#endif

/*****************************************************************************/

#ifdef __cplusplus
}
#endif
#endif /*__WKDEBUG_H__*/
