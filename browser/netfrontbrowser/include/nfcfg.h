/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :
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

#ifndef _NFCFG_H
#define _NFCFG_H

#include "nfcfg_project.h"

#ifdef FEATURE_NETFRONT_ALL_ON /* Used for NetFront CI compilation */
#define ENABLE_PLUGIN_SERVICE_SELECTION
#define ENABLE_PLUGIN_IVG_SUPPORT
#define ENABLE_PLUGIN_IP_SUPPORT
#define ENABLE_PLUGIN_CA_INFO
#define ENABLE_PLUGIN_PIN_CONTROL
#define ENABLE_PLUGIN_CABLE_VOD
/* Enable Inbound Audio and Text Tacklist support for Html5 video element */
#define ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT 
#ifndef NETFRONT_USER_KEYBOARD
#define NETFRONT_USER_KEYBOARD         (TRUE)
#endif /* NETFRONT_USER_KEYBOARD */
#endif /* FEATURE_NETFRONT_ALL_ON */

#ifndef NETFRONT_MAIN_HEAP_SIZE
    #define NETFRONT_MAIN_HEAP_SIZE (8 * 1024 * 1024)
#endif

#ifndef NETFRONT_SUB_HEAP_SIZE
    #define NETFRONT_SUB_HEAP_SIZE  0
#endif

#ifndef NETFRONT_SUB_HEAP_COUNT
    #define NETFRONT_SUB_HEAP_COUNT 0
#endif

#ifndef NETFRONT_USER_AGENT_STRING
    #define NETFRONT_USER_AGENT_STRING  "Get Netfront"
#endif

#ifndef NETFRONT_CHAR_SET
    #define NETFRONT_CHAR_SET   SLIM_CHARSET_UTF_8
#endif

#ifndef NETFRONT_LANGSET
    #define NETFRONT_LANGSET    SLIM_I18N_LANGSET_UNIVERSAL
#endif

#ifndef NETFRONT_AUTO_DETECT_LANGSET
    #define NETFRONT_AUTO_DETECT_LANGSET    SLIM_I18N_LANGSET_WESTERN
#endif

#ifndef NETFRONT_COOKIE_MODE
    #define NETFRONT_COOKIE_MODE    SLIM_HTTP_COOKIE_ALWAYS_SET
#endif

#ifndef NETFRONT_COOKIE_PERSISTANCE
#define NETFRONT_COOKIE_PERSISTANCE (TRUE)
#endif

#ifndef NETFRONT_COOKIES_AUTO_SAVE_TIMER_IN_MINS
#define NETFRONT_COOKIES_AUTO_SAVE_TIMER_IN_MINS -1
#endif

#ifndef NETFRONT_USER_KEYBOARD
#define NETFRONT_USER_KEYBOARD (FALSE)
#endif

#ifndef NETFRONT_ENABLE_USER_SCRIPT
    #define NETFRONT_ENABLE_USER_SCRIPT     (FALSE)
#endif

#ifndef NETFRONT_DTVBANK_TRANSACT_TIMEOUT_SEC
#define NETFRONT_DTVBANK_TRANSACT_TIMEOUT_SEC   3
#endif

#ifndef NETFRONT_EXIT_ON_STANDBY_IN_OVERLAY
#define NETFRONT_EXIT_ON_STANDBY_IN_OVERLAY (TRUE)
#endif

#ifndef	NETFRONT_MAX_TOTALCOOKIES
	#define	NETFRONT_MAX_TOTALCOOKIES	1000
#endif

#ifndef	NETFRONT_MAX_COOKIES_PERDOMAIN
	#define	NETFRONT_MAX_COOKIES_PERDOMAIN	20
#endif

#ifndef NETFRONT_L1_CACHE_NUM_ENTRIES
    #define NETFRONT_L1_CACHE_NUM_ENTRIES   100
#endif

#ifndef NETFRONT_L1_CACHE_TOTAL_SIZE
    #define NETFRONT_L1_CACHE_TOTAL_SIZE    1024*1024
#endif

#ifndef NETFRONT_L1_CACHE_CONTENT_SIZE
    #define NETFRONT_L1_CACHE_CONTENT_SIZE  900*1024
#endif


#ifndef NETFRONT_L2_CACHE_NUM_ENTRIES
	#define NETFRONT_L2_CACHE_NUM_ENTRIES               (1000)
#endif

#ifndef NETFRONT_L2_CACHE_TOTAL_SIZE
	#define NETFRONT_L2_CACHE_TOTAL_SIZE                (2*1024*1024)
#endif

#ifndef NETFRONT_L2_CACHE_CONTENT_SIZE
	#define NETFRONT_L2_CACHE_CONTENT_SIZE              (1*1024*1024)
#endif

#ifndef NETFRONT_L2_CACHE_DIR
	#define NETFRONT_L2_CACHE_DIR  ("STB_BFS")
#endif



#ifndef NETFRONT_CACHE_MODE
    #define NETFRONT_CACHE_MODE SLIM_CONTENT_CACHE_CACHEFIRST
#endif

#ifndef NETFRONT_HTTP_NUM_STREAMS
    #define NETFRONT_HTTP_NUM_STREAMS   8
#endif

#ifndef NETFRONT_TABLE_LAYOUT
    #define NETFRONT_TABLE_LAYOUT   SLIM_PREF_TABLELAYOUT_ASBLOCK
#endif

#ifndef NETFRONT_CSS_MEDIA_TYPE
    #define NETFRONT_CSS_MEDIA_TYPE     SLIM_CSS_MT_ALL
#endif

#ifndef NETFRONT_RUN_JAVA_SCRIPT
    #define NETFRONT_RUN_JAVA_SCRIPT    slim_true
#endif

#ifndef NETFRONT_MAX_HISTORIES
    #define NETFRONT_MAX_HISTORIES  20
#endif

#ifndef NETFRONT_PIXEL_MAP_PROTECT_IN_MEMORY_CRISIS
    #define NETFRONT_PIXEL_MAP_PROTECT_IN_MEMORY_CRISIS slim_false
#endif

#ifndef NETFRONT_FIT_INTO_PANE
    #define NETFRONT_FIT_INTO_PANE  slim_true
#endif

#ifndef NETFRONT_ALLOW_COOKIES_FOR_FILE_DVB_PROTOCOLS
    #define NETFRONT_ALLOW_COOKIES_FOR_FILE_DVB_PROTOCOLS slim_false
#endif

/* ******************************* */

#ifndef NETFRONT_CANVAS_MARGIN_WIDTH
    #define NETFRONT_CANVAS_MARGIN_WIDTH    50
#endif

#ifndef NETFRONT_CANVAS_MARGIN_HEIGHT
    #define NETFRONT_CANVAS_MARGIN_HEIGHT   50
#endif

#ifndef NETFRONT_FOCUS_OUTLINE_COLOR_ARGB
    #define NETFRONT_FOCUS_OUTLINE_COLOR_ARGB   SLIM_COLOR_ARGB(255, 255, 127, 0)
#endif

/* */
#ifndef NETFRONT_FOCUS_PANE_OUTLINE_COLOR_ARGB
    #define NETFRONT_FOCUS_PANE_OUTLINE_COLOR_ARGB      SLIM_COLOR_ARGB(255, 255, 255, 255)
#endif

#ifndef NETFRONT_FOCUS_PANE_OUTLINE_FRAME_WIDTH
    #define NETFRONT_FOCUS_PANE_OUTLINE_FRAME_WIDTH     10
#endif

#ifndef NETFRONT_FOCUS_PANE_OUTLINE_STYLE
    #define NETFRONT_FOCUS_PANE_OUTLINE_STYLE   SLIM_STYLE_ENUM_SOLID
#endif

#ifndef NETFRONT_KINSOKU
    #define NETFRONT_KINSOKU    slim_false
#endif

/* *************** EBL **************** */

#ifndef NETFRONT_EBL_PANEL_WIDTH
    #define NETFRONT_EBL_PANEL_WIDTH    (720)
#endif

#ifndef NETFRONT_EBL_PANEL_HEIGHT
    #define NETFRONT_EBL_PANEL_HEIGHT   (572)
#endif

#ifndef NETFRONT_EBL_PANEL_WIDTH_HD
    #define NETFRONT_EBL_PANEL_WIDTH_HD (1280)
#endif

#ifndef NETFRONT_EBL_PANEL_HEIGHT_HD
    #define NETFRONT_EBL_PANEL_HEIGHT_HD (716)
#endif

#ifndef NETFRONT_EBL_WRAP_MODE
    #define NETFRONT_EBL_WRAP_MODE      EBL_E_WRAP_AS_IS
#endif

#ifndef NETFRONT_EBL_SCROLLBAR_SIZE
    #define NETFRONT_EBL_SCROLLBAR_SIZE 25
#endif

#ifndef NETFRONT_EBL_COOKIE_PATH
    #define NETFRONT_EBL_COOKIE_PATH        ("STB_FFS/cookies.data")
#endif

/* ******************************* */

#ifndef NETFRONT_LAUNCHING_PATH
    #define NETFRONT_LAUNCHING_PATH         ("file:/STB_FFS/loadingScreen.html")
#endif

#ifndef NETFRONT_KEYBOARD_PANEL_URL
    #define NETFRONT_KEYBOARD_PANEL_URL     ("file:/keyboard.htm")
#endif

#ifndef NETFRONT_USER_SCRIPT_URL
/* XML should look something like below  
*   <scriptlist>
*   <script src="" type="text/javascript" charset="utf-8">
*       <include url=""></include>
*       <include url=""></include>
*   </script> 
</scriptlist> */
    #define NETFRONT_USER_SCRIPT_URL        ("file:/NDS_EXT/injection.xml")
#endif

#ifndef NETFRONT_ENABLE_TAB_INDEX
    #define NETFRONT_ENABLE_TAB_INDEX   slim_true
#endif

#ifndef NETFRONT_SCRIPT_MAX_STAY_TIME
    #define NETFRONT_SCRIPT_MAX_STAY_TIME   1000
#endif

#ifndef NETFRONT_EDITOR_DRAW_DELAY_PERIOD
    #define NETFRONT_EDITOR_DRAW_DELAY_PERIOD   80
#endif

#ifndef NETFRONT_IMAGE_DECODE_MAX_STAY_TIME
    #define NETFRONT_IMAGE_DECODE_MAX_STAY_TIME SLIM_INT_MAX
#endif

/* ************** Default Values ***************** */

#ifndef NETFRONT_PROXY_USED
    #define NETFRONT_PROXY_USED slim_false
#endif

#ifndef NETFRONT_PROXY_HOST_ADDRESS
    #define NETFRONT_PROXY_HOST_ADDRESS slim_nil
#endif

#ifndef NETFRONT_WAIT_DECODE_IMAGE
    #define NETFRONT_WAIT_DECODE_IMAGE  SLIM_PREF_WAITDECODEIMAGE_DELAYED
#endif

#ifndef NETFRONT_ENABLE_CURSOR
    #define NETFRONT_ENABLE_CURSOR  slim_true
#endif

#ifndef NETFRONT_ENABLE_FRAME_SET
    #define NETFRONT_ENABLE_FRAME_SET   slim_true
#endif

#ifndef NETFRONT_WINDOW_ZOOM_IN_OUT_RATIO
    #define NETFRONT_WINDOW_ZOOM_IN_OUT_RATIO   SLIM_FIXED_POINT(1, 1)
#endif

#ifndef NETFRONT_TEXT_ZOOM_IN_OUT_RATIO
    #define NETFRONT_TEXT_ZOOM_IN_OUT_RATIO  SLIM_FIXED_POINT(1, 1)
#endif


#ifndef NETFRONT_IMAGE_ZOOM_IN_OUT_RATIO
    #define NETFRONT_IMAGE_ZOOM_IN_OUT_RATIO    SLIM_FIXED_POINT(1, 1)
#endif

#ifndef NETFRONT_PARSER_MAX_STAY_TIME
    #define NETFRONT_PARSER_MAX_STAY_TIME   100
#endif

#ifndef NETFRONT_EDITOR_MAX_STAY_TIME_BG
    #define NETFRONT_EDITOR_MAX_STAY_TIME_BG    150
#endif

#ifndef NETFRONT_EDITOR_MAX_STAY_TIME_FG
    #define NETFRONT_EDITOR_MAX_STAY_TIME_FG    150
#endif

#ifndef NETFRONT_PAGE_MAKER_MAX_STAY_TIME
    #define NETFRONT_PAGE_MAKER_MAX_STAY_TIME   100
#endif

#ifndef NETFRONT_IMAGE_DISABLE
    #define NETFRONT_IMAGE_DISABLE  SLIM_FLAG_NONE
#endif

#ifndef NETFRONT_DISABLE_FILE_P
    #define NETFRONT_DISABLE_FILE_P slim_false
#endif

#ifndef NETFRONT_DISABLE_FILE_P_CHARSET
    #define NETFRONT_DISABLE_FILE_P_CHARSET SLIM_CHARSET_UNCERTAIN
#endif

#ifndef NETFRONT_START_PAGE
    #define NETFRONT_START_PAGE slim_nil
#endif

#ifndef NETFRONT_UTF8_ENCODE_URL
    #define NETFRONT_UTF8_ENCODE_URL    slim_false
#endif

#ifndef NETFRONT_USE_IDN
    #define NETFRONT_USE_IDN    slim_false
#endif

#ifndef NETFRONT_DOC_TYPE_MODE
    #define NETFRONT_DOC_TYPE_MODE  SLIM_PREF_DOCTYPEMODE_AUTO
#endif

#ifndef NETFRONT_LOAD_PAGE_AS_IS
    #define NETFRONT_LOAD_PAGE_AS_IS    slim_false
#endif

#ifndef NETFRONT_ENABLE_EMBED
    #define NETFRONT_ENABLE_EMBED   slim_true
#endif

#ifndef NETFRONT_DISPLAY_TABLE
    #define NETFRONT_DISPLAY_TABLE  slim_true
#endif

#ifndef NETFRONT_WORD_WRAP
    #define NETFRONT_WORD_WRAP  slim_true
#endif

#ifndef NETFRONT_ENABLE_MARQUEE
    #define NETFRONT_ENABLE_MARQUEE slim_true
#endif

#ifndef NETFRONT_USER_STYLE_SHEET
    #define NETFRONT_USER_STYLE_SHEET   slim_nil
#endif

#ifndef NETFRONT_FOCUS_OUTLINE_WIDTH
    #define NETFRONT_FOCUS_OUTLINE_WIDTH                3
#endif
#ifndef NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_CONTROL
    #define NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_CONTROL    3
#endif
#ifndef NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_IFRAME
    #define NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_IFRAME     3
#endif
#ifndef NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_PLUGIN
    #define NETFRONT_FOCUS_OUTLINE_WIDTH_FOR_PLUGIN     3
#endif
#ifndef NETFRONT_FRAME_SET_THUMBNAIL
    #define NETFRONT_FRAME_SET_THUMBNAIL                slim_false
#endif
#ifndef NETFRONT_IMAGE_RECT_FRAME
    #define NETFRONT_IMAGE_RECT_FRAME                   slim_true
#endif
#ifndef NETFRONT_IMAGE_RECT_ALT
    #define NETFRONT_IMAGE_RECT_ALT                     slim_true
#endif
#ifndef NETFRONT_NOTIFY_FRAME_SET_STATE
    #define NETFRONT_NOTIFY_FRAME_SET_STATE             slim_false
#endif

#ifndef NETFRONT_BROWSERLIB_PROPERTY_CYCLIC_FOCUS
	#define NETFRONT_BROWSERLIB_PROPERTY_CYCLIC_FOCUS   slim_true
#endif

#ifndef NETFRONT_ALLOW_HTTP_AND_HTTPS_PAGES
    #define NETFRONT_ALLOW_HTTP_AND_HTTPS_PAGES         slim_false
#endif

#ifndef NETFRONT_HTTP_MAX_AUTH_TRIES
    #define NETFRONT_HTTP_MAX_AUTH_TRIES    (SLIM_CONFIG_CONTENT_MAXPAGEAUTH)
#endif

/* Static Operations {CORE_KEY_EVENT, STATIC_NF_OPERATION, mask) */
#ifndef NF_STATIC_OPERATIONS
#define NF_STATIC_OPERATIONS   {{EV_NONE, 0, 0}}
#endif

/* Custom Key Mapping for the proeject {CORE_KEY_EVENT, SLIM_KEY_EVENT, mask) */
#ifndef NF_CUSTOM_KEY_EVENT_MAP
#define NF_CUSTOM_KEY_EVENT_MAP     {{EV_IR_KEY_CANCEL, SLIM_VK_ESCAPE, 0}, \
                                     {EV_FP_KEY_CANCEL, SLIM_VK_ESCAPE, 0} }
#endif

/* For giving access to file:/ path  
    Ex:  #define NF_WHITE_LIST_URL_PATHS   { "file:/sample.js" \
                                                                     ,"file:/sample.png" \
                                                                    } */
#ifndef NF_WHITE_LIST_URL_PATHS
#define NF_WHITE_LIST_URL_PATHS         {NULL}
#endif

/* If empty, all URL's are allowed. If valid, only those are allowed. Applicable for http, https URL's only. */
#ifndef NF_ALLOWED_URL_LIST
#define NF_ALLOWED_URL_LIST             {NULL}
#endif

/* For main page contents, error page will be displayed, only for the asset this configuration is applicable */
#ifndef NF_ENABLE_ERROR_PAGE_ON_DISALLOWD_ASSET
#define NF_ENABLE_ERROR_PAGE_ON_DISALLOWD_ASSET (FALSE)
#endif

#ifndef NF_STATIC_SD_MENU_IMAGE_FILE
#define NF_STATIC_SD_MENU_IMAGE_FILE    ("file:/sdstaticmenu.png")
#endif

#ifndef NF_STATIC_HD_MENU_IMAGE_FILE
#define NF_STATIC_HD_MENU_IMAGE_FILE    ("file:/hdstaticmenu.png")
#endif

#ifndef NF_STATIC_MENU_SD_LOCATION
#define NF_STATIC_MENU_SD_LOCATION {0, 0 ,0, 0}
#endif

#ifndef NF_STATIC_MENU_HD_LOCATION
#define NF_STATIC_MENU_HD_LOCATION {0, 0 ,0, 0}
#endif

#ifndef NETFRONT_EBL_PANEL_TOP_MARGIN
#define NETFRONT_EBL_PANEL_TOP_MARGIN       (0)
#endif

#ifndef NETFRONT_EBL_PANEL_BOTTOM_MARGIN
#define NETFRONT_EBL_PANEL_BOTTOM_MARGIN    (0)
#endif

#ifndef NETFRONT_EBL_PANEL_LEFT_MARGIN
#define NETFRONT_EBL_PANEL_LEFT_MARGIN      (0)
#endif

#ifndef NETFRONT_EBL_PANEL_RIGHT_MARGIN
#define NETFRONT_EBL_PANEL_RIGHT_MARGIN     (0)
#endif

#ifdef NF_STATIC_MENU_HEIGHT
#ifndef NF_STATIC_MENU_HEIGHT_SD
#define NF_STATIC_MENU_HEIGHT_SD (NF_STATIC_MENU_HEIGHT)
#endif /* NF_STATIC_MENU_HEIGHT_SD */
#ifndef NF_STATIC_MENU_HEIGHT_HD
#define NF_STATIC_MENU_HEIGHT_HD (NF_STATIC_MENU_HEIGHT)
#endif /* NF_STATIC_MENU_HEIGHT_HD */
#endif /* NF_STATIC_MENU_HEIGHT */


#ifndef NF_ERROR_PAGE_DEFAULT_LANGUAGE
#define NF_ERROR_PAGE_DEFAULT_LANGUAGE {'e','n','g'}
#endif


/*key pad & dialog box related defines*/

#ifdef ENABLE_TEXT_INPUT_VIA_KEYPAD
#define ENABLE_VIRTUAL_KEYPAD
#define NF_USE_OFF_SCREEN_CANVAS
#endif

#ifdef ENABLE_DIALOG_BOX
#define ENABLE_VIRTUAL_KEYPAD
#define NF_USE_OFF_SCREEN_CANVAS
#endif


#ifndef NETFRONT_BROWSER_NDS_PLATFORM
#define NETFRONT_BROWSER_NDS_PLATFORM    ("NDS_EVOLUTION")
#endif

#ifndef NETFRONT_BROWSER_NDS_USER_AGENT
#define NETFRONT_BROWSER_NDS_USER_AGENT  ("NETFRONT_NDS_EVOL")
#endif




#ifndef NETFRONT_BROWSER_NDS_PLATFORM
#define NETFRONT_BROWSER_NDS_PLATFORM    ("NDS_EVOLUTION")
#endif

#ifndef NETFRONT_BROWSER_NDS_USER_AGENT
#define NETFRONT_BROWSER_NDS_USER_AGENT  ("NETFRONT_NDS_EVOL")
#endif

#ifdef NF_FULL_SCREEN_MODE
	#define NETFRONT_EBL_PANEL_WIDTH_HD    1280
	#define NETFRONT_EBL_PANEL_HEIGHT_HD   720
	#define NETFRONT_EBL_PANEL_WIDTH	   720
	#define NETFRONT_EBL_PANEL_HEIGHT	   576
#endif

#ifndef NF_ERROR_PAGE_DISPLAY_MASK
    #define NF_ERROR_PAGE_DISPLAY_MASK (NF_ERROR_TYPE_MASK_ALL)
#endif


#ifndef NETFRONT_FONT_EXACT_MATCH
#define NETFRONT_FONT_EXACT_MATCH (FALSE)
#endif

#ifndef NETFRONT_DEFAULT_SYSTEM_FONT_SIZE
#define NETFRONT_DEFAULT_SYSTEM_FONT_SIZE 20
#endif

#ifndef NETFRONT_BROWSER_ENABLE_STD_USER_AGENT
#define NETFRONT_BROWSER_ENABLE_STD_USER_AGENT (TRUE)
#endif

#ifndef NETFRONT_BROWSER_PRODUCT_NAME
#define NETFRONT_BROWSER_PRODUCT_NAME   "Media-Highway Evolution"
#endif

#ifndef NETFRONT_DEFAULT_SYSTEM_FONT_INDEX
#define NETFRONT_DEFAULT_SYSTEM_FONT_INDEX  0
#endif

#ifndef NETFRONT_PAGE_DRAW_AT_ONCE
#define NETFRONT_PAGE_DRAW_AT_ONCE  (slim_false)
#endif

#ifndef NETFRONT_PIXELMAP_TYPE
#define NETFRONT_PIXELMAP_TYPE          (SLIM_WWWPIXMAP_RGB32)
#endif

#ifndef NETFRONT_PIXELMAP_TYPE_ALPHA
#define NETFRONT_PIXELMAP_TYPE_ALPHA    (SLIM_WWWPIXMAP_ARGB32)
#endif

#ifndef NF_CUSTOM_NON_DEFAULT_KEY_EVENT_MAP
#define  NF_CUSTOM_NON_DEFAULT_KEY_EVENT_MAP  {{0}}
#endif

/* For setting the player content mime type */
#ifndef NF_PLAYER_CONTENT_TYPE_MAP
/* #define NF_PLAYER_CONTENT_TYPE_MAP   {{"application/x-nds-mpeg-audio", CONTENT_FORMAT_TYPE_MPEG2_TS_AUDIO_ONLY}, \
                                        {"application/x-nds-mpeg",CONTENT_FORMAT_TYPE_MPEG2_TS} } */
   #define NF_PLAYER_CONTENT_TYPE_MAP   {{0}}
#endif

#ifndef NF_PIN_TYPE_LIST
#define NF_PIN_TYPE_LIST {GENERIC_PIN_TYPE_CARD}
#endif

#ifndef NETFRONT_FORCED_KEYBOARD_LAUNCH
#define NETFRONT_FORCED_KEYBOARD_LAUNCH (slim_false)
#endif

/**************************************************Netfront testsuite defines*************************************/
#ifdef ENABLE_NF_TESTSUITE

#ifndef NETFRONT_FILE_START_PATH
#define NETFRONT_FILE_START_PATH                 ("/NDS/output")
#endif

#ifndef NETFRONT_BINARY_FILE_START_PATH
#define NETFRONT_BINARY_FILE_START_PATH          ("/NDS/output")
#endif

#ifndef NETFRONT_XML_BIN_RESULT_PATH
#define NETFRONT_XML_BIN_RESULT_PATH             ("/NDS/bin_result.xml")
#endif

#ifndef NETFRONT_XML_RESULT_PATH
#define NETFRONT_XML_RESULT_PATH                 ("/NDS/xml_result.xml")
#endif

#endif /* ENABLE_NF_TESTSUITE */

#endif /* _NFCFG_H */
