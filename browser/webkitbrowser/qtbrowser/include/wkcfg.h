/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser client configuration
*  File Name           :  wkcfg.h
*  Author              :
*
*  Description         :  Project specific configurations
*
******************************************************************************/

#ifndef __WKCFG_H__
#define __WKCFG_H__

#include "wkcfg_project.h"

#ifndef WEBKIT_BROWSER_MEMORY_PARTITION_SIZE
    #define WEBKIT_BROWSER_MEMORY_PARTITION_SIZE    (80*1024*1024) /* Currently Unused */
#endif

/* WEBKIT_BROWSER_APP_NAME string should not contain any space.
 * if required to add version follow below syntax,
 * Evolution/1.0 (or) projectname/1.0
 * These changes you can see in useragent string.
 */
#ifndef WEBKIT_BROWSER_APP_NAME
    #define WEBKIT_BROWSER_APP_NAME                     "Evolution"
#endif

#ifndef WEBKIT_BROWSER_DEVICE_NAME_FOR_USER_AGENT
    #define WEBKIT_BROWSER_DEVICE_NAME_FOR_USER_AGENT   "Unknown"
#endif

#ifndef WEBKIT_BROWSER_ORGANIZATION_NAME
    #define WEBKIT_BROWSER_ORGANIZATION_NAME            "CISCO"
#endif

#ifndef WEBKIT_BROWSER_ENABLE_PROGRESS_ICON
    #define WEBKIT_BROWSER_ENABLE_PROGRESS_ICON         TRUE
#endif

#ifndef WEBKIT_BROWSER_ENABLE_SCROLL_BAR
    #define WEBKIT_BROWSER_ENABLE_SCROLL_BAR            FALSE
#endif

#ifndef WEBKIT_BROWSER_TRANSPARENT_BACKGROUND
    #define WEBKIT_BROWSER_TRANSPARENT_BACKGROUND       TRUE
#endif

#ifndef WEBKIT_BROWSER_PROGRESS_ICON_URL
    #define WEBKIT_BROWSER_PROGRESS_ICON_URL            ":/icons/loading_animation.gif"
#endif

#ifndef WEBKIT_BROWSER_DEFAULT_STYLE_SHEET
    #define WEBKIT_BROWSER_DEFAULT_STYLE_SHEET      "file:/css/default.css"
#endif

#ifndef WEBKIT_BROWSER_ERROR_PAGE_URL
    #define WEBKIT_BROWSER_ERROR_PAGE_URL           "file:/app/fileError.htm"
#endif

#ifndef WEBKIT_ERROR_PAGE_DEFAULT_LANGUAGE
#define WEBKIT_ERROR_PAGE_DEFAULT_LANGUAGE          "eng"
#endif

#ifndef WEBKIT_BROWSER_SSL_CERTIFICATES_PATH
    #define WEBKIT_BROWSER_SSL_CERTIFICATES_PATH            "/NDS/ssl/certs/*.crt"
#endif

#ifndef WEBKIT_BROWSER_MAX_PAGES_TO_CACHE
    #define WEBKIT_BROWSER_MAX_PAGES_TO_CACHE           (3)
#endif

#ifndef WEBKIT_BROWSER_MAX_NUM_OF_DOMAINS_FOR_SAVING_COOKIE
    #define WEBKIT_BROWSER_MAX_NUM_OF_DOMAINS_FOR_SAVING_COOKIE  (20)
#endif

#ifndef WEBKIT_BROWSER_MAX_NUM_OF_COOKIE_PER_DOMAIN
    #define WEBKIT_BROWSER_MAX_NUM_OF_COOKIE_PER_DOMAIN (50)
#endif

#ifndef WEBKIT_BROWSER_COOKIE_WRITE_INTERVAL
    #define WEBKIT_BROWSER_COOKIE_WRITE_INTERVAL            (0) /* In milliseconds, (0) will be saved in the time of exiting browser */
#endif

#ifndef WEBKIT_BROWSER_COOKIE_FILE_NAME
    #define WEBKIT_BROWSER_COOKIE_FILE_NAME                 "cookie.dat"
#endif

#ifndef WEBKIT_BROWSER_VIRTUAL_KEYBOARD_URL
    #define WEBKIT_BROWSER_VIRTUAL_KEYBOARD_URL             "file:///STB_FFS/keyboard.html"
#endif

/* To set the geometry to virtual keyboard
 * #define WEBKIT_BROWSER_VIRTUAL_KEYBOARD_GEOMETRY "x=0:y=0:width=1280:height=720"
 * NOTE: format of string should same like as above example including space.
 */

#ifndef WEBKIT_BROWSER_MEMORY_THRESHOLD_MAX_BYTES
    #define WEBKIT_BROWSER_MEMORY_THRESHOLD_MAX_BYTES       (100*1024*1024)
#endif

#ifndef WEBKIT_BROWSER_MEMORY_THRESHOLD_TRIGGER_TIME
    #define WEBKIT_BROWSER_MEMORY_THRESHOLD_TRIGGER_TIME    500 /* Last memory threshold trigger happened more than this milliseconds before */
#endif

#ifndef WEBKIT_BROWSER_JS_HEAP_MAX_BYTES
    #define WEBKIT_BROWSER_JS_HEAP_MAX_BYTES                (100*1024*1024)
#endif

#ifndef WEBKIT_BROWSER_SYSTEM_HEAP_MAX_BYTES
    #define WEBKIT_BROWSER_SYSTEM_HEAP_MAX_BYTES            (100*1024*1024)
#endif

#ifndef WEBKIT_BROWSER_CSS_MEDIA_TYPE
    #define WEBKIT_BROWSER_CSS_MEDIA_TYPE "" /* Set CSS media type needed tv/screen/handheld/projection/print as string */
#endif

/* To enable/disable timer based repainting */
#ifndef WEBKIT_BROWSER_ENABLE_TIMER_BASED_REPAINT
    #define WEBKIT_BROWSER_ENABLE_TIMER_BASED_REPAINT TRUE
#endif

/* To enable/disable native loading icon */
#ifndef WEBKIT_BROWSER_ENABLE_NATIVE_LOADING_ICON
    #define WEBKIT_BROWSER_ENABLE_NATIVE_LOADING_ICON FALSE
#endif

#ifndef WEBKIT_BROWSER_TOTAL_CACHE_CAPACITY
    #define WEBKIT_BROWSER_TOTAL_CACHE_CAPACITY             (8*1024*1024)
#endif

/* In some projects EPG controlls exit on standby
 * Hence with this configuration EPG can overide
 * overiide the default behavior on STANDBY key press
 */
#ifndef WEBKIT_BROWSER_EXIT_ON_STANDBY
    #define WEBKIT_BROWSER_EXIT_ON_STANDBY TRUE
#endif

#ifndef WEBKIT_BROWSER_ENABLE_MEMORY_PROFILE_JSAPI
    #define WEBKIT_BROWSER_ENABLE_MEMORY_PROFILE_JSAPI FALSE
#endif

/* For giving direct file access to browser asserts like error page, keyboard etc., specify path as below.
 *
 * If project having JAVA EPG, then browser asserts should be placed in EPG assert folder.
 *      #define WEBKIT_BROWSER_ALLOWED_DIRECT_ACCESS_PATHS { "file:/browser" }
 *
 * If project having only HTML EPG, then browser asserts should be placed in /NDS/bin folder.
 *      #define WEBKIT_BROWSER_ALLOWED_DIRECT_ACCESS_PATHS { "file:/NDS/bin" }
 */
#ifndef WEBKIT_BROWSER_ALLOWED_DIRECT_ACCESS_PATHS
    #define WEBKIT_BROWSER_ALLOWED_DIRECT_ACCESS_PATHS {0}
#endif

/*
 * If project is not adding any whitelist url, by default browser will allow all URLs.
 * Default macro: "#define WEBKIT_BROWSER_ALLOWED_URL_LIST {0}"
 *
 * The above define can be overridden by project.
 *
 * If project wants to support all http not "https" URL then need to added
 * in like below in project config file.
 *    #define WEBKIT_BROWSER_ALLOWED_URL_LIST { "http://"}
 * For both http and https
 *    #define WEBKIT_BROWSER_ALLOWED_URL_LIST { "http://", "https://"}
 *
 * Project is providing till domain in config file, then corresponding domain
 * and all the pages present in that domain are allowed by browser.
 *    #define WEBKIT_BROWSER_ALLOWED_URL_LIST {"http://10.197.21.203", "http://192.100.1.385"}
 */
#ifndef WEBKIT_BROWSER_ALLOWED_URL_LIST
    #define WEBKIT_BROWSER_ALLOWED_URL_LIST {0}
#endif

#ifndef WEBKIT_BROWSER_ENABLE_DRAW_AT_ONCE
    #define WEBKIT_BROWSER_ENABLE_DRAW_AT_ONCE FALSE
#endif

#ifndef WEBKIT_BROWSER_DRAW_AT_ONCE_TIMEOUT
    #define WEBKIT_BROWSER_DRAW_AT_ONCE_TIMEOUT 0 /* Draw At Once feature will allow draw after waiting for this many sec for resource load. If value <=0 means no timeout. */
#endif

/* Enables batch blit to optimize the 2D blitting. */
#ifndef WEBKIT_BROWSER_ENABLE_BATCH_BLIT
    #define WEBKIT_BROWSER_ENABLE_BATCH_BLIT TRUE
#endif

#ifndef WEBKIT_BROWSER_USE_GRAPHICS_WEBVIEW
    #define WEBKIT_BROWSER_USE_GRAPHICS_WEBVIEW FALSE
#endif

/* Browser Local Storage Feature related configuration */
#ifndef WEBKIT_BROWSER_ENABLE_LOCAL_STORAGE
    #define WEBKIT_BROWSER_ENABLE_LOCAL_STORAGE FALSE
#endif

/* HTML5 APPCache Feature related configuration */
#ifndef WEBKIT_BROWSER_ENABLE_OFFLINE_APP_CACHE
    #define WEBKIT_BROWSER_ENABLE_OFFLINE_APP_CACHE FALSE
#endif

/* Sync Cookie data to flash with write */
#ifndef WEBKIT_BROWSER_ENABLE_SYNC_WRITE_TO_FLASH
    #define WEBKIT_BROWSER_ENABLE_SYNC_WRITE_TO_FLASH FALSE
#endif

/* Size has to mention in bytes */
#ifndef WEBKIT_BROWSER_OFFLINE_APP_CACHE_SIZE
    #define WEBKIT_BROWSER_OFFLINE_APP_CACHE_SIZE   (256*1024)
#endif

#ifndef WEBKIT_BROWSER_PERSISTENT_STORAGE_ROOT_DIR_NAME
    #define WEBKIT_BROWSER_PERSISTENT_STORAGE_ROOT_DIR_NAME  ""  /* DIR NAME is project specific default empty */
#endif

#ifndef WEBKIT_BROWSER_ADDITIONAL_MIME_TYPES_SUPPORTED
#define WEBKIT_BROWSER_ADDITIONAL_MIME_TYPES_SUPPORTED    ""
#endif

#ifndef WEBKIT_BROWSER_ADDITIONAL_CODECS_SUPPORTED
#define WEBKIT_BROWSER_ADDITIONAL_CODECS_SUPPORTED        ""
#endif

/* For reading mouse event from device and post to webpage.
 * Need to enable only if library supports mouse cursor drawing.
 * check corresponding *.so are present in NDS lib directory.
 */
#ifndef WEBKIT_BROWSER_ENABLE_CURSOR_KEY_HANDING
    #define WEBKIT_BROWSER_ENABLE_CURSOR_KEY_HANDING FALSE
#endif

/* For reading keyboard event from device and post to webpage.
 * check corresponding *.so are present in NDS lib directory.
 */
#ifndef WEBKIT_BROWSER_ENABLE_KEYBOARD_KEY_HANDING
    #define WEBKIT_BROWSER_ENABLE_KEYBOARD_KEY_HANDING FALSE
#endif

#ifndef WEBKIT_BROWSER_ACCELERATED_COMPOSITION
    #define WEBKIT_BROWSER_ACCELERATED_COMPOSITION TRUE
#endif

#ifdef FEATURE_PCM_PLAYER_SUPPORT
#ifndef MAX_NO_PLAYER_SESSIONS
#define MAX_NO_PLAYER_SESSIONS 1
#endif
#endif

/* WEBKIT_BROWSER_CUSTOM_INJECTIONS allows project specific javascripts to be injected
 * to browser, hence application can use by default without any external inclusion.
 *
 * Sample:
 *  Define necessory injection with file URL in wkcfg_project.h as shown below:
 *  #defioe  WEBKIT_BROWSER_CUSTOM_INJECTIONS      \
 *              QLatin1String("file:/jspa_cmaf_key_event_codes.js")
 *
 *  Similarly multiple files can be injected by appending URLs using insertion 
 *  operator '<<' followed by file URLs as shown below:
 *  #define WEBKIT_BROWSER_CUSTOM_INJECTIONS  \
 *              QLatin1String("file:/jspa_device.js")  \
 *              << QLatin1String("file:/jspa_notify.js")  \
 *              << QLatin1String("file:/jspa_cmaf_key_event_codes.js")
 *
 *  In Bharti project, javascripts are available in EPG asset bin and files can be
 *  refered as file:/jspa_cmaf_key_event_codes.js  URL.
 *  NOTE: Its project responsibility to pull javascript from MH_VWS component
 */
#ifndef WEBKIT_CUSTOM_NON_DEFAULT_KEY_MAPPING
    #define WEBKIT_CUSTOM_NON_DEFAULT_KEY_MAPPING   {0, Qt::Key_unknown, 0}
#endif

#ifndef WEBKIT_VOLUME_CONTROL_ALLOWED_BY_APPS
    #define WEBKIT_VOLUME_CONTROL_ALLOWED_BY_APPS TRUE
#endif

#endif /* __WKCFG_H__ */

