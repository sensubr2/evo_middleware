/* copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************
*
*  Project Name               :  Blink Browser
*  Task/Module Name           :  Blink Browser Client configuration
*  File Name                  :  bz_config.h
*  Author                     :  Bopanna(bdevaiah)
*  Description                :  Project specific configurations
**********************************************************************/

#ifndef BROWSER_INCLUDE_BZ_CONFIG_H_
#define BROWSER_INCLUDE_BZ_CONFIG_H_

#include "bz_config_project.h"

#ifndef BZ_JSPA_DIR
#define BZ_JSPA_DIR "/NDS/assets/jspa/"
#endif

#ifndef BZ_JSPA_INJECTION_CONFIG
#define BZ_JSPA_INJECTION_CONFIG  \
  {"JSPA_NOTIFY", "jspa_notify.js"}, \
  {"JSPA_DEVICE", "jspa_device.js"},
#endif

/* BZ_BLINK_BROWSER_APP_NAME string should not contain any space.
 * if required to add version follow below syntax,
 * Evolution/1.0 (or) projectname/1.0
 * These changes you can see in useragent string.
 */
#ifndef BZ_BROWSER_APP_NAME
#define BZ_BROWSER_APP_NAME "Evolution"
#endif

/* Add Chromium version to UserAgent if it is a IEX build, it will be useful
 * in selenium test execution.
 */
#ifdef BZAPP_IEX_DEBUG
#define BZ_BROWSER_SHOW_CHROME_VERSION 1
#endif

#ifndef BZ_BROWSER_SHOW_CHROME_VERSION
#define BZ_BROWSER_SHOW_CHROME_VERSION 0
#endif

/* Memory limits for various types. Limits should be in the following manner
 * { Min_Soft_Limit, Max_Soft_Limit, Hard_Limit, Memory_Type }
 * Value Should be specified in MB. If the value is set to 0, that memory type
 * will not be considered for monitoring.
 *
 * Note: Graphics memory currently there is no action on MIN/MAX and hence set
 * all the three value equal to HARD_LIMIT.
 */
#ifndef BZ_BROWSER_ITV_MEMORY_LIMIT_IN_MB
#define BZ_BROWSER_ITV_MEMORY_LIMIT_IN_MB \
  {\
    { 60, 70, 75, blaze::MEMORY_TYPE_SYSTEM_HEAP }, \
    { 90, 90, 90, blaze::MEMORY_TYPE_GRAPHICS}, \
  }
#endif /* BZ_BROWSER_ITV_MEMORY_LIMIT_IN_MB */

#ifndef BZ_BROWSER_EPG_MEMORY_LIMIT_IN_MB
#define BZ_BROWSER_EPG_MEMORY_LIMIT_IN_MB \
  {\
    { 70, 80, 85, blaze::MEMORY_TYPE_SYSTEM_HEAP }, \
    { 90, 90, 90, blaze::MEMORY_TYPE_GRAPHICS}, \
  }
#endif /* BZ_BROWSER_EPG_MEMORY_LIMIT_IN_MB */

#ifndef BZ_BROWSER_PERSISTENT_STORAGE_ROOT_PATH
#define BZ_BROWSER_PERSISTENT_STORAGE_ROOT_PATH "/mnt/flash/"
#endif

#ifndef BZ_BROWSER_MAX_COOKIES_PER_DOMAIN
#define BZ_BROWSER_MAX_COOKIES_PER_DOMAIN 50
#endif

#ifndef BZ_BROWSER_MAX_COOKIES_ALLOWED
#define BZ_BROWSER_MAX_COOKIES_ALLOWED 1000
#endif

#ifndef BZ_BROWSER_COOKIE_DISK_SAVE_INTERVAL_IN_MINUTES
#define BZ_BROWSER_COOKIE_DISK_SAVE_INTERVAL_IN_MINUTES 15
#endif

/* Used to set the file system location of the custom error page.
 * All resources should be accessible by browser process.
 *
 * e.g.
 * #define BZ_BROWSER_ERROR_PAGE_PATH "/NDS/assets/error_page/index.html"
 *
 * The given custom page will be loaded incase of network/http/ssl errors with
 * appropriate errorCode, lang(user selected language in ISO639 encoding),
 * extendedErrorCode and errorURL(always percentage encoded).
 *
 * e.g.
 * file:/NDS/assets/fileError.htm?errorCode=1.202&lang=eng
 *                &extendedErrorCode=-104&errorURL=http://www.google.com
*/
#ifndef BZ_BROWSER_ERROR_PAGE_PATH
#define BZ_BROWSER_ERROR_PAGE_PATH ""
#endif

#ifndef BZ_BROWSER_VIRTUAL_KEYBOARD_URL
#define BZ_BROWSER_VIRTUAL_KEYBOARD_URL ""
#endif

#ifndef BZ_BROWSER_GFX_RESOLUTION_WIDTH
#define BZ_BROWSER_GFX_RESOLUTION_WIDTH 1280
#endif

#ifndef BZ_BROWSER_GFX_RESOLUTION_HEIGHT
#define BZ_BROWSER_GFX_RESOLUTION_HEIGHT 720
#endif

#ifndef BZ_BROWSER_VIRTUAL_KEYBOARD_BOUNDS
#define BZ_BROWSER_VIRTUAL_KEYBOARD_BOUNDS {0, 0, 1280, 720}
#endif

#ifdef FEATURE_NONTS_PLAYBACK
#define MIME_TYPE_VIDEO_MP4   {"video/mp4"  }
#else
#define MIME_TYPE_VIDEO_MP4
#endif
/*
 * This Configuration specify the supported media mimetype and codecs
 * in 2 dimensional array format.
 * Each array has following format:
 * {"mimeType", "codec1", "codec2", .... }
 * 
 * To add new media supported mime type add the new array of
 * above specified format.
 * e.g. 
 *    {"audio/webm", "opus", "vorbis"}, \
 */
#ifndef BZ_BROWSER_SUPPORTED_MEDIA_MIME_CODECS
#define BZ_BROWSER_SUPPORTED_MEDIA_MIME_CODECS \
    {"audio/mpeg"      },     \
    {"audio/aac"       },     \
    {"video/mpeg"      },     \
    {"audio/aacp"      },     \
    {"audio/x-wav"     },     \
    {"video/mp2t"      },     \
    {"video/x-m2ts"    },     \
    MIME_TYPE_VIDEO_MP4

/*  configuration examples:
    {"video/mp4", "avc1.42E01E", "mp4a.40.2"}, \
    {"video/webm", "opus", "vorbis", "vp8", "vp8.0", "vp9", "vp9.0"}, \
    {"audio/webm", "opus", "vorbis"}, \
    {"video/ogg", "opus", "theora", "vorbis"}, \
    {"audio/ogg", "opus", "vorbis"}
*/
#endif

/* Below pramater specifies the local storage configuration.
 *
 * To specify max disk/flash space available for all Local
 * local storage data set BZ_BROWSER_PERSISTENCE_STORAGE_LIMIT_FOR_LOCAL_STORAGE in bytes
 *
 * To restrict the max allocated storage per domain set BZ_BROWSER_LOCAL_STORAGE_QUOTA_PER_DOMAIN in bytes
 */
#ifndef BZ_BROWSER_PERSISTENCE_STORAGE_LIMIT_FOR_LOCAL_STORAGE
#define BZ_BROWSER_PERSISTENCE_STORAGE_LIMIT_FOR_LOCAL_STORAGE (10*1024*1024)
#endif

#ifndef BZ_BROWSER_LOCAL_STORAGE_QUOTA_PER_DOMAIN
#define BZ_BROWSER_LOCAL_STORAGE_QUOTA_PER_DOMAIN (1 * 1024 * 1024)
#endif

/* When BZ_BROWSER_SHOULD_SHOW_CUSTOM_ERROR_PAGE is enabled (set to 1) browser
  displays custom error pages instead of default error page loaded by chromium
*/
#ifndef BZ_BROWSER_SHOULD_SHOW_CUSTOM_ERROR_PAGE
#define BZ_BROWSER_SHOULD_SHOW_CUSTOM_ERROR_PAGE  0
#endif

#endif  //  BROWSER_INCLUDE_BZ_CONFIG_H_

