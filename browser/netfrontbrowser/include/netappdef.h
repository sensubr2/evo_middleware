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

#ifndef _NETFRONT_APP_DEF_H
#define _NETFRONT_APP_DEF_H

#include "nfcfg.h"

/*#define ENABLE_NF_MEMTRACER*/

#ifdef ENABLE_NF_MEMTRACER
#include "nfmemtracer.h"
#endif /*ENABLE_NF_MEMTRACER*/

/* To Enable or Disable Browser Menu */
/*#define ENABLE_MENU_PANEL*/
/*#define ENABLE_STATUS_BAR*/

#ifdef  FEATURE_OVERLAY_APP
#ifdef  ENABLE_MENU_PANEL
    #define ENABLE_CONTEXTUAL_ZOOM
#endif /*end of ENABLE_MENU_PANEL*/
#endif /*end of FEATURE_OVERLAY_APP*/

#define NETFRONT_STYLE_MAX_KEY_VALUE      10
#define NETFRONT_MAX_STR_LEN              256
#define NETFRONT_COOKIES_FILE_NAME        NETFRONT_EBL_COOKIE_PATH

#define NF_PANEL_XPOS      (0)
#define NF_PANEL_YPOS      (0)
#define NF_PANEL_SD_WIDTH  (NETFRONT_EBL_PANEL_WIDTH)
#define NF_PANEL_SD_HEIGHT (NETFRONT_EBL_PANEL_HEIGHT)
#define NF_PANEL_HD_WIDTH  (NETFRONT_EBL_PANEL_WIDTH_HD)
#define NF_PANEL_HD_HEIGHT (NETFRONT_EBL_PANEL_HEIGHT_HD)

#define NETFRONT_EBL_DEFAULT_FFS_PRIFIX     ("STB_FFS")

#define MARKER_NETFRONT_INITIALIZATION_FAILED   (3001)

/* Marker event for exiting the overlay application */
#define MARKER_NETFRONT_TERMINATE_APPLICATION   (3002)

/* Marker event for exiting to standby from Netfront */
#define MARKER_NETFRONT_EXIT                    (3003)

/*marker event to do get host by name*/
#define MARKER_NETFRONT_GET_HOST_BY_NAME        (3004)

/*Marker event on setting full screen mode*/
#define MARKER_NETFRONT_HBBTV_SET_FULLSCREEN    (3005)

/* Marker event for keyboard trigger*/
#define MARKER_EV_KEYBOARD_TRIGGER              (3006)

#define MARKER_NETFRONT_MEDIA_FILE_STATUS       (3007)

#define MARKER_NETFRONT_URL_LAUNCH_TRIGGER      (3008)

#define MARKER_NETFRONT_EXIT_ALL                (3009)

#define MARKER_NETFRONT_CANVAS_STATE_CHANGE     (3010)

#define MARKER_NETFRONT_ANIMATION_STATE_CHANGE  (3011)

#define MARKER_NETFRONT_WEBINTENT_ON_INTENT     (3012)

typedef struct Netfront_app_engine_
{
   NF_ENGINE_DATA_TYPE_EFront                 appEzFront;                         /*!< netfront objects */

}Netfront_app_engine;

typedef struct netfront_context_{

   Netfront_app_engine      engine_instance;
}
NetFrontContext;

typedef enum {
    NETFRONT_BROWSER_INACTIVE,  /* 0 */
    NETFRONT_BROWSER_ERROR,     /* 1 */
    NETFRONT_BROWSER_WORKING,   /* 2 */
    NETFRONT_BROWSER_IDLE,      /* 3 */
    NETFRONT_BROWSER_ABORTING   /* 4 */
} BROWSER_STATUS;


/* Identifiers for multiple levels of browser menu */
typedef enum{
        MAIN_MENU = 0,    /* main menu or first level of menu */
        SUB_MENU_LEVEL_1  /* first sub level of menu */
} MENU_LEVEL;

/* Type of zoom operation */
typedef enum {
        ZOOM_TYPE_IN  =  0,
        ZOOM_TYPE_OUT
} ZOOM_TYPE;

typedef enum _NF_EXIT_STATE
{
    APPMGR_NF_EXIT    = 0,
    APPMGR_EXIT_ALL
} NF_EXIT_STATE;


extern NetFrontContext nfc;
extern NF_ENGINE_DATA_TYPE_EPanel        f_hezpanel;

/* Browser Static Operations which can be associated with any key event based
   on the project */
typedef enum _NF_STATIC_OP
{
    NF_STATIC_OP_BACK, /* Goes back in browser history */
    NF_STATIC_OP_BACK_EXIT, /* Goes back in browser history, if no history, exit the browser */
    NF_STATIC_OP_FORWARD, /* Goes forward in browser history */
    NF_STATIC_OP_REFRESH, /* Refreshes the current page */
    NF_STATIC_OP_HOME, /* Launches the home page, history continues */
    NF_STATIC_OP_HELP, /* Launches the help page, URL will be separate configuration, history continues */
    NF_STATIC_OP_EXIT, /* Exit the browser */
    NF_STATIC_OP_CONSUME, /* No action, just consue the mapped key */
    NF_STATIC_OP_MAX
} NF_STATIC_OP;

/* Key Event Mapping Structure
   Maps the Core's key event to NetFront's key code */
typedef struct _NF_KEY_EVENT_MAP
{
    ULONG event;
    ULONG code;
    ULONG mask;
} NF_KEY_EVENT_MAP;


/* Browser Custom Key Mapping - Refer guibase.h for available mappings which
   are not utilized by netfront - This has to be mutually understood by NetFront
   and NDS so that there will not be any overlapping in future.
   These constants are common between MHA and MHCore. */
#define SLIM_VK_CUSTOM_RED          (SLIM_VKBASE + 403)
#define SLIM_VK_CUSTOM_GREEN        (SLIM_VKBASE + 404)
#define SLIM_VK_CUSTOM_YELLOW       (SLIM_VKBASE + 405)
#define SLIM_VK_CUSTOM_BLUE         (SLIM_VKBASE + 406)
#define SLIM_VK_CUSTOM_REWIND       (SLIM_VKBASE + 412)
#define SLIM_VK_CUSTOM_STOP         (SLIM_VKBASE + 413)
#define SLIM_VK_CUSTOM_PLAY         (SLIM_VKBASE + 415)
#define SLIM_VK_CUSTOM_RECORD       (SLIM_VKBASE + 416)
#define SLIM_VK_CUSTOM_FASTFORWARD  (SLIM_VKBASE + 417)
#define SLIM_VK_CUSTOM_CHANNEL_UP   (SLIM_VKBASE + 427)
#define SLIM_VK_CUSTOM_CHANNEL_DN   (SLIM_VKBASE + 428)
#define SLIM_VK_CUSTOM_VOLUME_UP    (SLIM_VKBASE + 447)
#define SLIM_VK_CUSTOM_VOLUME_DN    (SLIM_VKBASE + 448)
#define SLIM_VK_CUSTOM_MUTE         (SLIM_VKBASE + 449)
#define SLIM_VK_CUSTOM_INFO         (SLIM_VKBASE + 457)
#define SLIM_VK_CUSTOM_GUIDE        (SLIM_VKBASE + 458)
#define SLIM_VK_CUSTOM_TELETEXT     (SLIM_VKBASE + 459)
#define SLIM_VK_CUSTOM_SUBTITLE     (SLIM_VKBASE + 460)
#define SLIM_VK_CUSTOM_BACK         (SLIM_VKBASE + 461)
#define SLIM_VK_CUSTOM_MENU         (SLIM_VKBASE + 462)


/*DEFINES OTHER KEYS START FROM 600 */
#define SLIM_VK_CUSTOM_TV_RADIO         (SLIM_VKBASE + 600)
#define SLIM_VK_CUSTOM_EXIT              (SLIM_VKBASE + 601)
#define SLIM_VK_CUSTOM_ITV               (SLIM_VKBASE + 602)
#define SLIM_VK_CUSTOM_OPT               (SLIM_VKBASE + 603)
#define SLIM_VK_CUSTOM_EPG               (SLIM_VKBASE + 604)
#define SLIM_VK_CUSTOM_SEARCH            (SLIM_VKBASE + 605)
#define SLIM_VK_CUSTOM_ARCHIV            (SLIM_VKBASE + 606)
#define SLIM_VK_CUSTOM_TEXT              (SLIM_VKBASE + 607)

/*DEFINES OTHER PRIVATE KEYS*/
#define SLIM_VK_CUSTOM_PRIVATE_000   (SLIM_VKBASE + 1000)
#define SLIM_VK_CUSTOM_PRIVATE_001   (SLIM_VKBASE + 1001)
#define SLIM_VK_CUSTOM_PRIVATE_002   (SLIM_VKBASE + 1002)
#define SLIM_VK_CUSTOM_PRIVATE_003   (SLIM_VKBASE + 1003)
#define SLIM_VK_CUSTOM_PRIVATE_004   (SLIM_VKBASE + 1004)
#define SLIM_VK_CUSTOM_PRIVATE_005   (SLIM_VKBASE + 1005)
#define SLIM_VK_CUSTOM_PRIVATE_006   (SLIM_VKBASE + 1006)
#define SLIM_VK_CUSTOM_PRIVATE_007   (SLIM_VKBASE + 1007)
#define SLIM_VK_CUSTOM_PRIVATE_008   (SLIM_VKBASE + 1008)
#define SLIM_VK_CUSTOM_PRIVATE_009   (SLIM_VKBASE + 1009)
#define SLIM_VK_CUSTOM_PRIVATE_010   (SLIM_VKBASE + 1010)
#define SLIM_VK_CUSTOM_PRIVATE_011   (SLIM_VKBASE + 1011)
#define SLIM_VK_CUSTOM_PRIVATE_012   (SLIM_VKBASE + 1012)
#define SLIM_VK_CUSTOM_PRIVATE_013   (SLIM_VKBASE + 1013)
#define SLIM_VK_CUSTOM_PRIVATE_014   (SLIM_VKBASE + 1014)
#define SLIM_VK_CUSTOM_PRIVATE_015   (SLIM_VKBASE + 1015)


/* Browser Error Code Type Masks */
#define NF_ERROR_TYPE_MASK_ALL      (0xffffffff)
#define NF_ERROR_TYPE_MASK_DNS      (0x01)
#define NF_ERROR_TYPE_MASK_TCP      (0x02)
#define NF_ERROR_TYPE_MASK_AUTH     (0x04)
#define NF_ERROR_TYPE_MASK_TIMEOUT  (0x08)
#define NF_ERROR_TYPE_MASK_SSL      (0x10)
#define NF_ERROR_TYPE_MASK_BADMIME  (0x20)
#define NF_ERROR_TYPE_MASK_DVB      (0x40)

#endif /*_NETFRONT_APP_DEF_H*/

