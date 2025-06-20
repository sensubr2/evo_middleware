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
*  Project Name        :  Application manager public interface
*  Task/Module Name    :  Application manager
*  File Name           :  appmgr.h
*  Author              :  James Wilson
*
*  Description         :  Interface for application manager. Used by both the
*                         IPG and iTV Engines
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.40  $$Author:   vinodm  $$Date:   Jun 12 2007 19:23:42  $
*
******************************************************************************/


/* Generic error codes */
typedef enum
{
    APPMGR_ERROR_NONE                    =(USHORT)(0),
    APPMGR_ERROR_UNKNOWN                =(USHORT)(1),
    APPMGR_ERROR_NO_MEMORY_LEFT            =(USHORT)(2),
    APPMGR_ERROR_FILE_NOT_FOUND            =(USHORT)(3),
    APPMGR_ERROR_FILE_OPEN                =(USHORT)(4),
    APPMGR_ERROR_FONT                    =(USHORT)(5),
    /* HTML Engine specific errors */
    APPMGR_ERROR_JAVASCRIPT                =(USHORT)(6),
    APPMGR_ERROR_HTML_TAG                =(USHORT)(7),
    /*HTTP errors*/
    APPMGR_ERROR_HTTP_BAD_REQUEST        =(USHORT)(8),
    APPMGR_ERROR_HTTP_ACCESS_FORBIDDEN  =(USHORT)(9),
    APPMGR_ERROR_HTTP_CONTENT_NOT_FOUND =(USHORT)(10),
    APPMGR_ERROR_HTTP_CONTENT_GONE      =(USHORT)(11),
    APPMGR_ERROR_HTTP_SERVER_ERROR      =(USHORT)(12),
    /*AppSigning feature related errors */
    APPMGR_ERROR_IN_APPLICATION_SIGNATURE  =(USHORT)(13),
    /* Mchai error */
    APPMGR_ERROR_MCHAI_UNHANDLED_EXCEPTION =(USHORT)(14)
}APPMGR_ERROR_CODE;

#define APPMGR_ERROR_KEYBOARD_MAPPING_BASE          (USHORT)(100)
#define APPMGR_ERROR_KEYBOARD_NOT_FOUND             (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_BASE+1)
#define APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND  (USHORT)(APPMGR_ERROR_KEYBOARD_NOT_FOUND+1)
#define APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED   (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND+1)
#define APPMGR_ERROR_KEYBOARD_TOO_MANY_KEYBOARDS    (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED+1)

/* Content types that an iTV Engine may register as being a handler for. An iTV Engine
   may register as being able to handle more than one content type by ORing content
   types together */
#define APPMGR_CONTENT_TYPE_UNKNOWN (0x00000000)
#define APPMGR_CONTENT_TYPE_HTML    (0x00000001)
#define APPMGR_CONTENT_TYPE_ACC     (0x00000002)
#define APPMGR_CONTENT_TYPE_PNG     (0x00000004)
#define APPMGR_CONTENT_TYPE_JAVA    (0x00000008)

#define INVALID_APP_TAG             (0xFFFF)

/*AMS related */
#define APPAMS_EVENT_APP_TRIGGER        (USHORT)(1)
#define APPAMS_EVENT_APP_LOADED         (USHORT)(2)
#define APPAMS_EVENT_APP_UNLOADED       (USHORT)(3)
#define APPAMS_EVENT_APP_PRIVATE_DATA   (USHORT)(4)

/* Definitions of keyboard key presses that do not appear in apievent.h and do not
   translate to Unicode characters. These keys are "action" keys. Start these constants
   at 0x00080000 so that they do not interfere with 0x0000 - 0xFFFF which are used for
   Unicode character translations. */
#define APPMGR_KEYBOARD_ACTION_BASE         (0x00080000)
#define APPMGR_KEYBOARD_ACTION_PAGE_UP      (APPMGR_KEYBOARD_ACTION_BASE+1)
#define APPMGR_KEYBOARD_ACTION_PAGE_DOWN    (APPMGR_KEYBOARD_ACTION_BASE+2)
#define APPMGR_KEYBOARD_ACTION_HOME         (APPMGR_KEYBOARD_ACTION_BASE+3)
#define APPMGR_KEYBOARD_ACTION_END          (APPMGR_KEYBOARD_ACTION_BASE+4)
#define APPMGR_KEYBOARD_ACTION_INSERT       (APPMGR_KEYBOARD_ACTION_BASE+5)
#define APPMGR_KEYBOARD_ACTION_LANG_TOGGLE  (APPMGR_KEYBOARD_ACTION_BASE+6)
#define APPMGR_KEYBOARD_ACTION_F_KEY_BASE   (APPMGR_KEYBOARD_ACTION_BASE+100)
#define APPMGR_KEYBOARD_ACTION_F1           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+0)
#define APPMGR_KEYBOARD_ACTION_F2           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+1)
#define APPMGR_KEYBOARD_ACTION_F3           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+2)
#define APPMGR_KEYBOARD_ACTION_F4           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+3)
#define APPMGR_KEYBOARD_ACTION_F5           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+4)
#define APPMGR_KEYBOARD_ACTION_F6           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+5)
#define APPMGR_KEYBOARD_ACTION_F7           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+6)
#define APPMGR_KEYBOARD_ACTION_F8           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+7)
#define APPMGR_KEYBOARD_ACTION_F9           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+8)
#define APPMGR_KEYBOARD_ACTION_F10          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+9)
#define APPMGR_KEYBOARD_ACTION_F11          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+10)
#define APPMGR_KEYBOARD_ACTION_F12          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+11)
#define APPMGR_KEYBOARD_ACTION_F13          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+12)
#define APPMGR_KEYBOARD_ACTION_F14          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+13)
#define APPMGR_KEYBOARD_ACTION_F15          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+14)
#define APPMGR_KEYBOARD_ACTION_F16          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+15)
#define APPMGR_KEYBOARD_ACTION_F17          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+16)
#define APPMGR_KEYBOARD_ACTION_F18          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+17)
#define APPMGR_KEYBOARD_ACTION_F19          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+18)
#define APPMGR_KEYBOARD_ACTION_F20          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+19)
#define APPMGR_KEYBOARD_ACTION_F21          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+20)
#define APPMGR_KEYBOARD_ACTION_F22          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+21)
#define APPMGR_KEYBOARD_ACTION_F23          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+22)
#define APPMGR_KEYBOARD_ACTION_F24          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+23)
#define APPMGR_KEYBOARD_ACTION_F25          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+24)
#define APPMGR_KEYBOARD_ACTION_F26          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+25)
#define APPMGR_KEYBOARD_ACTION_F27          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+26)
#define APPMGR_KEYBOARD_ACTION_F28          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+27)
#define APPMGR_KEYBOARD_ACTION_F29          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+28)
#define APPMGR_KEYBOARD_ACTION_F30          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+29)

/* Application specific key codes must be defined from APPMGR_KEYBOARD_USER_DEFINED_BASE onwards */
#define APPMGR_KEYBOARD_USER_DEFINED_BASE   (0x00090000)

/* Length of application ID descriptor */
#define APP_ID_DESCRIPTOR_LEN   (10)

/*********************************************************************************
* The following interface identifiers are used to provide support for the generic
* EPG/iTV callback mechanism.
* Used by APPMGRRegisterCallbacks() & APPMGRInvokeOperation().
*
* Please update STA-15906 when adding new identifiers.
*********************************************************************************/

/* Operation identifiers (grouped according to type of operation) */
typedef enum
{
    APPMGR_CB_IXTV                               =(0x00010000),
    APPMGR_CB_IXTV_SETSPEED                      =(0x00010001),
    APPMGR_CB_IXTV_GETSPEED                      =(0x00010002),
    APPMGR_CB_IXTV_SETPOSITION                   =(0x00010003),
    APPMGR_CB_IXTV_GETPOSITION                   =(0x00010004),
    APPMGR_CB_IXTV_BOF                           =(0x00010005),
    APPMGR_CB_IXTV_EOF                           =(0x00010006),
    APPMGR_CB_IXTV_STOP                          =(0x00010007),
    APPMGR_CB_XTREAMPLAY                         =(0x00010500),
    APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS        =(0x00010501),
    APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED       =(0x00010502),
    APPMGR_CB_BOOK_ENABLEREMINDERS               =(0x00010A00),
    APPMGR_CB_BOOK_SIGNALITVREMINDER             =(0x00010A01),
    APPMGR_CB_BOOK_ACCEPTREMINDER                =(0x00010A02),
    APPMGR_CB_UPDATE_BMAIL_STATUS                =(0x00010B00),
    APPMGR_CB_UPDATE_USER_MUTE_STATUS            =(0x00010B01),
    APPMGR_CB_IPPLAYER                           =(0x00012000),
    APPMGR_CB_IPPLAYER_CREATE_PLAYER             =(0x00012001),
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER            =(0x00012002),
    APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION     =(0x00012003),
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION    =(0x00012004),
    APPMGR_CB_IPPLAYER_START_PLAY                =(0x00012005),
    APPMGR_CB_IPPLAYER_STOP_PLAY                 =(0x00012006),
    APPMGR_CB_IPPLAYER_SET_POSITION              =(0x00012007),
    APPMGR_CB_IPPLAYER_SET_SPEED                 =(0x00012008),
    APPMGR_CB_IPPLAYER_GET_POSITION              =(0x00012009),
    APPMGR_CB_IPPLAYER_GET_SPEED                 =(0x0001200A),
    APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS  =(0x0001200B),
    APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR          =(0x0001200C),
    APPMGR_CB_IPPLAYER_GET_CATALOGUE             =(0x0001200D),
    APPMGR_CB_IPPLAYER_GET_SYNOPSIS              =(0x0001200E),
    APPMGR_CB_IPPLAYER_GET_FECM                  =(0x0001200F),
    APPMGR_CB_IPPLAYER_GET_ASSETID               =(0x00012010),
    APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO   =(0x00012011),
    APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST    =(0x00012012),
    APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST    =(0x00012013),
    APPMGR_CB_AMS_WRITE_APP_TRANSITION_LOG       =(0x00012014),
    APPMGR_CB_AMS_WRITE_APPLICATION_LOG          =(0x00012015),
    APPMGR_CB_REQUEST_RECREATE_OSD               =(0x00012016),
    APPMGR_CB_GET_VIDEO_RESOLUTION               =(0x00012017),
    APPMGR_CB_RETURNPATH                         =(0x00012018),
    APPMGR_CB_READ_RESOURCE                         =(0x00012019),
    APPMGR_CB_RES_ACQUISITION_STATUS             =(0x0001201A),
    APPMGR_CB_SET_APP_TYPE                         =(0x0001201B),
    APPMGR_CB_JEPG_SHUTDOWN                         =(0x0001201C),
    APPMGR_GET_PTS_PCR                           = (0x0001201D),
    APPMGR_CB_GET_APP_FDR                        = (0x0001201E),
    APPMGR_CB_IMAGE_RUNNING_FROM_RAM             = (0x0001201F),
    APPMGR_CB_TERMINATOR                         =(0x00000000)
}APPMGR_CALLBACK_FUNCTION_ID;

/*
  Each callback will be passed the ID of the operation that caused it to be
  invoked and some data that is specific to the operation. Please see below
  for the details of data that is passed for each operation:

  Operation ID                                      Data argument
  ------------                                      -------------

  APPMGR_CB_IPPLAYER_CREATE_PLAYER                  APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA *
  APPMGR_CB_IPPLAYER_DESTROY_PLAYER                 APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA *
  APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION          APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA *
  APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION         APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA *
  APPMGR_CB_IPPLAYER_START_PLAY                     APPMGR_CB_IPPLAYER_START_PLAY_DATA *
  APPMGR_CB_IPPLAYER_STOP_PLAY                      APPMGR_CB_IPPLAYER_STOP_PLAY_DATA *
  APPMGR_CB_IPPLAYER_SET_POSITION                   APPMGR_CB_IPPLAYER_SET_POSITION_DATA *
  APPMGR_CB_IPPLAYER_SET_SPEED                      APPMGR_CB_IPPLAYER_SET_SPEED_DATA *
  APPMGR_CB_IPPLAYER_GET_POSITION                   APPMGR_CB_IPPLAYER_GET_POSITION_DATA *
  APPMGR_CB_IPPLAYER_GET_SPEED                      APPMGR_CB_IPPLAYER_GET_SPEED_DATA *
  APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS       APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA *
  APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR               APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA *
  APPMGR_CB_IPPLAYER_GET_CATALOGUE                  APPMGR_CB_IPPLAYER_GET_CATALOGUE_DATA *
  APPMGR_CB_IPPLAYER_GET_SYNOPSIS                   APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA *
  APPMGR_CB_IPPLAYER_GET_FECM                       APPMGR_CB_IPPLAYER_GET_FECM_DATA *
  APPMGR_CB_IPPLAYER_GET_ASSETID                    APPMGR_CB_IPPLAYER_GET_ASSETID_DATA *

*/

/* Structures and #defines for use with the Callbacks */

#define APPMGR_MAX_EVENT_NAME_LEN   (62)    /* 30 + null terminator - Taken from iKonics+ iPG */

typedef struct {
    SERVICE_REF             service_ref;
    GENRE_SCH_GRID_EVENT    event;
    UBYTE                   flags;
    UBYTE                   event_name[APPMGR_MAX_EVENT_NAME_LEN];
}APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA;

/* These defines are used in the 'flags' bitmap above */
#define APPMGR_BOOK_PREFER_AUTO_TUNE    (1)
#define APPMGR_BOOK_PPV_EVENT           (2)

typedef struct{
    SERVICE_REF     service_ref;
    USHORT          event_id;
    UBYTE           action;
}APPMGR_CB_BOOK_ACCEPTREMINDER_DATA;

/* These defines are used in the 'action' field above */
#define APPMGR_BOOK_REJECT                  (0)
#define APPMGR_BOOK_ACCEPT_AND_AUTO_TUNE    (1)
#define APPMGR_BOOK_ACCEPT_NO_AUTO_TUNE     (2)


/*CQ# 169121 Newly declared structure in appmgr.h causing crash  .*/
typedef struct
{
    UBYTE type;
    ULONG location;
    ULONG id;
    UBYTE *data;
    ULONG size;
    UBYTE link_type;
}APPMGR_CB_READ_RESOURCE_DATA;


typedef struct
{
    TAG obj_tag;
    TAG data;
    ULONG size;
    UBYTE status;
}APPMGR_CB_RES_ACQUISITION_STATUS_DATA;

typedef ULONG APPMGR_CONTENT_TYPE;

typedef USHORT APP_TAG;

typedef enum {
    APPMGR_APPLICATION_STATE_IDLE,
    APPMGR_APPLICATION_STATE_BUSY
} APPMGR_APPLICATION_STATE;

typedef enum {
    APPMGR_APP_TYPE_CEPG,
    APPMGR_APP_TYPE_JEPG,
    APPMGR_APP_TYPE_ITV
}APPMGR_APP_TYPE;

typedef STATUS(*APPMGR_EXIT_CALLBACK)(void);

typedef struct {
    UBYTE   *szStartURL;            /* Start URL */
    APPMGR_EXIT_CALLBACK onExit;    /* Ptr to iPG supplied callback routine that will be
                                       called when control is to be returned to the iPG.
                                       Exit Callback function must return OK if it handles
                                       the callback - ERROR otherwise */
    TAG     area_tag;               /* Screen area tag */
    TAG     offscreen_area_tag;     /* Offscreen area tag */
    BOOLEAN protect_still_plane;    /* If set the iTV Engine must not load new backgound images onto the still plane */
    BOOLEAN video_shown;            /* Whether video is currently being shown (i.e. not hidden) */
} APPMGR_START_DATA;

/* API neutral definition of the SERVICE_STATUS payload associated with
   an EV_SERVICE_STATUS event. The xConnection parameter is only used
   in an XTV build, for non-XTV builds set this parameter to 0 */
typedef struct {
    SERVICE_REF     serviceRef;
    SERVICE_STATUS  status;
    TAG             xConnection;
} APPMGR_SERVICE_STATUS;

/* Each keyboard supported by the EPG must have a keyboard mapping table. The purpose of this
   table is to translate API event codes (such as EV_IR_KEYBOARD_KEY_001) to Unicode characters or
   AppMgr events (APPMGR_KEYBOARD...)
   NOTE : There is currently a limit of 4 keyboards that may be registered with the AppMgr */
typedef struct {
    ISO639 language;            /* The ISO639 language implemented by this keyboard. */
    ULONG  spaceChar;           /* Character for EV_IR_KEYBOARD_KEY_SPACE */
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    ULONG  capsOffTable[193];   /* Table for caps lock off */
    ULONG  capsOnTable[193];    /* Table for caps lock on */
} APPMGR_KEYBOARD_MAPPING_TABLE;

typedef struct {
    const UBYTE  *keyboardName;                     /* User friendly name of this keyboard */
    const APPMGR_KEYBOARD_MAPPING_TABLE **mappings;       /* Array of keyboard mapping table pointers, default language first */
    UBYTE        numLanguages;                      /* Number of ISO639 languages implemented by this keyboard
                                                       (length of mappings array) */
} APPMGR_KEYBOARD;

typedef STATUS(*APPMGR_CALLBACK_FN)(ULONG opId, void *data);

typedef struct {
    ULONG                   opId;
    APPMGR_CALLBACK_FN      callback;
}APPMGR_CALLBACK_ENTRY;

/******************************************************************************
 ************** Data structure needed for IP_Player (VOD) *********************
 ******************************************************************************/
/* General defines */
#define APPMGR_VOD_CUR_POSITION    0x80000000
#define APPMGR_VOD_END_POSITION    0x7FFFFFFF

#define APPMGR_VOD_SEEK_SET     (0)
#define APPMGR_VOD_SEEK_CUR     (1)
#define APPMGR_VOD_SEEK_END     (2)

 /* General error codes */
#define APPMGR_VOD_SESSION_OPEN_ERROR   (4)
#define APPMGR_VOD_IP_NOT_SUPPORTED     (5)
#define APPMGR_VOD_IP_CONNECTIVITY_LOST (6)

/* Catalogue API Errors */
/* NOTE : These error values are from the STB implementation of OOB SI for RCN */
#define APPMGR_VOD_DEMAND_SI_ERROR                 (10)
#define APPMGR_VOD_INVALID_FILENAME                (APPMGR_VOD_DEMAND_SI_ERROR + 1)
#define APPMGR_VOD_ON_DEMAND_SERVER_NOT_SET        (APPMGR_VOD_DEMAND_SI_ERROR + 2)
#define APPMGR_VOD_RETURN_BUFFER_NOT_VALID         (APPMGR_VOD_DEMAND_SI_ERROR + 3)
#define APPMGR_VOD_MEMORY_REQUEST_ERROR            (APPMGR_VOD_DEMAND_SI_ERROR + 4)
#define APPMGR_VOD_ON_DEMAND_SERVERS_NOT_AVAILABLE (APPMGR_VOD_DEMAND_SI_ERROR + 5)
#define APPMGR_VOD_TFTP_REQUEST_ERROR              (APPMGR_VOD_DEMAND_SI_ERROR + 6)
#define APPMGR_VOD_TFTP_BAD_REQUEST                (APPMGR_VOD_DEMAND_SI_ERROR + 7)

/* Structure to store parameters to create IP session */
/* Types of players */
typedef enum
{
    APPMGR_IP_PLAYER = 0
} APPMGR_PLAYER_TYPE;

/* Sort type for getting IP Catalogue from OIG */
typedef enum
{
    APPMGR_SORT_A_Z = 0,
    APPMGR_SORT_BOUQUET_ORDER
} APPMGR_IP_CATALOG_SORT_TYPE;

/* IP player stream status */
typedef enum
{
    APPMGR_STREAM_NOT_STARTED = 0,
    APPMGR_STREAM_PLAY,
    APPMGR_STREAM_PAUSED,
    APPMGR_STREAM_FF,
    APPMGR_STREAM_REWIND,
    APPMGR_STREAM_STOPPED,
    APPMGR_STREAM_REACHED_START,
    APPMGR_STREAM_REACHED_END,
    APPMGR_STREAM_ERROR
} APPMGR_PLAYER_STREAM_STATUS;

/* Maximum even name length */
#define APPMGR_VOD_MAX_EVENT_NAME_LEN (255)

/* VOD Program structure */
typedef struct appmgr_vod_program
{
    UBYTE  event_name[APPMGR_VOD_MAX_EVENT_NAME_LEN]; /* Event name */
    UBYTE  event_genre;         /* Genre and Sub-genre */
    UBYTE  event_content;       /* Content rating */
    UBYTE  event_rating;        /* Parental rating */
    ULONG  event_duration;      /* Event duration */
    USHORT event_id;            /* Event ID */
    USHORT service_id;          /* Service ID */
    USHORT transport_stream_id; /* Transport stream ID */
    USHORT original_network_id; /* Original network ID */
    NDS_TIME  start_date_time;  /* Event starting date/time */
} APPMGR_VOD_PROGRAM;

/* START: ipplayer API argument structures */
/* APPMGR_CB_IPPLAYER_CREATE_PLAYER operation data */
typedef struct
{
    APPMGR_PLAYER_TYPE player_type;    /* IN: player type */
    ULONG *player_handle;              /* OUT: player handle */
} APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA;

/* APPMGR_CB_IPPLAYER_DESTROY_PLAYER operation data */
typedef struct
{
    ULONG player_handle;               /* IN: player handle */
} APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA;

/* APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION operation data */
typedef struct
{
    ULONG   player_handle;             /* IN: player handle */
    UBYTE  *fecm;                      /* IN: fecm data */
    USHORT  fecm_len;                  /* IN: length of fecm data */
    UBYTE  *assetID;                   /* IN: assetID of the event */
    USHORT  assetID_len;               /* IN: assetID length */
    ULONG  *session_handle;            /* OUT: session handle */
} APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA;

/* APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION operation data */
typedef struct
{
    ULONG player_handle;               /* IN: player handle */
    ULONG session_handle;              /* IN: session handle */
} APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA;

/* APPMGR_CB_IPPLAYER_START_PLAY operation data */
typedef struct
{
    ULONG  player_handle;              /* IN: player handle */
    ULONG  session_handle;             /* IN: session handle */
    USHORT event_id;                   /* IN: Event ID */
    USHORT service_id;                 /* IN: Service ID */
    USHORT transport_stream_id;        /* IN: Transport stream ID */
    USHORT original_network_id;        /* IN: Original network ID */
    UBYTE *contentLocation;            /* IN: content location, received from session create success event payload */
    USHORT contentLocation_len;        /* IN: content location length */
    ULONG  start_position;             /* IN: position where to start play */
    ULONG  stop_position;              /* IN: position where to stop play */
    SHORT  speed_num;                  /* IN: speed numerator */
    USHORT speed_den;                  /* IN: speed denominator */
} APPMGR_CB_IPPLAYER_START_PLAY_DATA;

/* APPMGR_CB_IPPLAYER_STOP_PLAY operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
} APPMGR_CB_IPPLAYER_STOP_PLAY_DATA;

/* APPMGR_CB_IPPLAYER_SET_POSITION operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    ULONG offset;                     /* IN: offset from specified position */
    UBYTE whence;                     /* IN: from which position offset needs to be added/subtracted */
} APPMGR_CB_IPPLAYER_SET_POSITION_DATA;

/* APPMGR_CB_IPPLAYER_SET_SPEED operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    SHORT speed_numerator;            /* IN: speed numerator */
    USHORT speed_denominator;         /* IN: speed denominator */
    ULONG position;                   /* IN: from which position speed needs to be changed */
} APPMGR_CB_IPPLAYER_SET_SPEED_DATA;

/* APPMGR_CB_IPPLAYER_GET_POSITION operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    ULONG *postion_in_msecs;          /* OUT: current position */
} APPMGR_CB_IPPLAYER_GET_POSITION_DATA;

/* APPMGR_CB_IPPLAYER_GET_SPEED operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    SHORT *numerator;                 /* OUT: speed numerator */
    USHORT *denominator;              /* OUT: speed denominator */
} APPMGR_CB_IPPLAYER_GET_SPEED_DATA;

/* APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    APPMGR_PLAYER_STREAM_STATUS *stream_status; /* OUT: stream status, e.g. play/pause/ff/rew/stopped */
} APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA;

/* APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    USHORT *player_error;             /* OUT: player error code */
} APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA;

/* APPMGR_CB_IPPLAYER_GET_CATALOGUE operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    NDS_TIME  start_date_time;        /* IN: Event starting date/time */
    UBYTE    *max_events;             /* IN/OUT: max-event-required/max-event-actualy-returned */
    BOOLEAN   direction;              /* IN: direction of the catalogue, TRUE=down, FALSE=upward */
    APPMGR_IP_CATALOG_SORT_TYPE sort_type; /* IN: sort-type, SORT_A_Z/SORT_BOUQUET_ORDER */
    BOOLEAN   ippv_flag;              /* IN: ippv filter is required or not */
    UBYTE     filter_genre;           /* IN: filter genre */
    BOOLEAN   filter_by_sub_genre;    /* IN: sub-genre filter is required or not */
    USHORT    bouquet_id;             /* IN: bouquet-id */
    UBYTE    *title_match_string;     /* IN: title-match-string */
    UBYTE     title_match_len;        /* IN: title-match-string length */
    APPMGR_VOD_PROGRAM *vod_program;  /* OUT: vod-program array to get output vod event list */
} APPMGR_CB_IPPLAYER_GET_CATALOGUE_DATA;

/* APPMGR_CB_IPPLAYER_GET_SYNOPSIS operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *synopsis;               /* OUT: synopsis */
    USHORT   *synopsis_len;           /* IN/OUT: output array size/actual synopsis size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA;

/* PPMGR_CB_IPPLAYER_GET_FECM operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *fecm;                   /* OUT: fecm */
    USHORT   *fecm_len;               /* IN/OUT: output array size/actual fecm size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_FECM_DATA;

/* APPMGR_CB_IPPLAYER_GET_ASSETID operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *assetID;                /* OUT: assetID */
    USHORT   *assetID_len;            /* IN/OUT: output array size/actual assetID size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_ASSETID_DATA;

/* APPMGR_CB_IPPLAYER_GET_SYNOPSIS operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    APPMGR_VOD_PROGRAM *vod_program;  /* OUT: vod-program to get output vod event data */
} APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA;


typedef enum appmgr_program_event_group_type
{
 SERIES_
}APPMGR_PROGRAM_GROUP_TYPE;

/* Direction to search groups or episodes */
 typedef enum appmgr_search_direction
   {
     APPMGR_FORWARD,
     APPMGR_BACKWARD
   }APPMGR_SEARCH_DIRECTION;

typedef enum _APPMGR_IP_CONTENT_FILTER
{
  BROADCAST_AND_ON_DEMAND_,
  BROADCAST_ONLY_,
  ON_DEMAND_ONLY_
}APPMGR_CONTENT_DELIVERY_FILTER;


typedef struct appmgr_program_group_request
{

  UBYTE *sort_string;
  UBYTE sort_string_length;
  UBYTE filter_genre;
  APPMGR_CONTENT_DELIVERY_FILTER content_filter;
  USHORT group_id;
  APPMGR_PROGRAM_GROUP_TYPE group_type;
  USHORT bouquet_id;

  APPMGR_SEARCH_DIRECTION direction;
  BOOLEAN include_current;
  BOOLEAN filter_by_sub_genre;
}APPMGR_PROGRAM_GROUP_REQUEST;

typedef struct appmgr_program_group_response
{
  UBYTE group_name[APPMGR_VOD_MAX_EVENT_NAME_LEN];
  UBYTE group_name_length;
  USHORT group_id;
}APPMGR_PROGRAM_GROUP_RESPONSE;

/*CR169*/
typedef struct _APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST_DATA
{
   APPMGR_PROGRAM_GROUP_REQUEST    program_group_request;
   APPMGR_PROGRAM_GROUP_RESPONSE *program_group_response;
   UBYTE max_entries;
}APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST_DATA;



typedef struct appmgr_program_group_event_list_request
{
   UBYTE                      event_title[APPMGR_VOD_MAX_EVENT_NAME_LEN];
   USHORT                     group_id;
   APPMGR_PROGRAM_GROUP_TYPE       group_type;
   USHORT                     episode_number;
   APPMGR_SEARCH_DIRECTION    direction;
   BOOLEAN                    include_current;
   USHORT                     event_id;
   USHORT                     service_id;
   USHORT                     transport_stream_id;
   USHORT                     original_network_id;
   NDS_TIME                   start_date_time;
   APPMGR_CONTENT_DELIVERY_FILTER   content_filter;

}APPMGR_PROGRAM_GROUP_EVENT_LIST_REQUEST;

typedef struct appmgr_program_group_event_list_response
{

  UBYTE event_title[APPMGR_VOD_MAX_EVENT_NAME_LEN];
  UBYTE title_len;
  UBYTE event_genre;
  UBYTE event_content;
  UBYTE event_rating; /*parental rating*/
  USHORT episode_number;
  ULONG duration;

  USHORT event_id;
  USHORT service_id;
  USHORT transport_stream_id;
  USHORT original_network_id;
  NDS_TIME start_date_time;

}APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE;

typedef struct appmgr_program_event_list
{
   APPMGR_PROGRAM_GROUP_EVENT_LIST_REQUEST  request;
   APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE *response;
   UBYTE max_entries;
}APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST_DATA;


typedef struct appmgr_request_recreate_osd
{

  USHORT  u16DisplayResolution;
  TAG     rNewAreaTag;
  TAG     rNewOffScreenAreaTag;
}APPMGR_CB_REQUEST_RECREATE_OSD_DATA;

typedef struct appmgr_get_video_resolution
{
  USHORT  u16Width;
  USHORT  u16Height;
}APPMGR_CB_GET_VIDEO_RESOLUTION_DATA;

/* END: ipplayer API argument structures */
/* APPMGR_CB_AMS_LOGITVEVENT operation data */
typedef struct {
    ULONG appId;                    /* IN: Application ID */
    ULONG providerId;               /* IN: Provider ID */
    USHORT eventType;               /* IN: Event type - see APPMGR_EVENT_* defs above */
    UBYTE *data;                    /* IN: Pointer to data */
    USHORT dataLength;              /* IN: Length of data provided */
} APPMGR_CB_LOGITVEVENT_DATA;

typedef struct _appmgr_get_pts_pcr_data
{
    UBYTE pts[5];
    UBYTE pcr[5];
    int   componentType;
    TAG   xconn;
}APPMGR_GET_PTS_PCR_DATA;
/******************************************************************************
 ************ END: Data structure needed for IP_Player (VOD) ******************
 ******************************************************************************/

/* APPMGR_CB_UPDATE_BMAIL_STATUS operation data */
typedef struct
{
    UBYTE num_unread;              /*IN : Total numbers of unread Bmails */
    UBYTE total_num;               /*IN : Total numbers of Bmails */
} APPMGR_CB_UPDATE_BMAIL_STATUS_DATA;

/******************************************************************************
 ************ END: Data structure needed for BMAIL Update to EPG **************
 ******************************************************************************/

typedef STATUS(*APPMGR_VERSION_CALLBACK)(UBYTE **version);
typedef STATUS(*APPMGR_STATE_CALLBACK)(APPMGR_APPLICATION_STATE *state);
typedef STATUS(*APPMGR_START_CALLBACK)(APPMGR_START_DATA *start);
typedef STATUS(*APPMGR_HIDE_CALLBACK)(void);
typedef STATUS(*APPMGR_REDRAW_CALLBACK)(TAG areaTag, TAG offscreenAreaTag);
typedef STATUS(*APPMGR_HANDLE_TRIGGER_CALLBACK)(ULONG event, void *payload);
typedef STATUS(*APPMGR_HANDLE_ERROR_CODE_CALLBACK)(USHORT *errorCode);

typedef STATUS (*APPMGR_MODIFY_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
                                               UBYTE *pTextBufOut,
                                               USHORT usStringOutLen,
                                               BOOLEAN bRightToLeftText);

typedef STATUS (*APPMGR_CONVERT_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
                                                USHORT usTextInLen,
                                                UBYTE *pTextBufOut);

typedef STATUS (*APPMGR_SELECT_SERVICE_CALLBACK)(SERVICE_REF *service, TAG xConnection);
typedef STATUS (*APPMGR_CURRENT_SERVICE_STATUS_CALLBACK)(SERVICE_REF *service,
                                                        SERVICE_STATUS *status,
                                                        TAG xConnection);
typedef STATUS (*APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK)(SERVICE_REF *service,
                                                          COMPONENT_TYPE componentType,
                                                          COMPONENT_STATUS *componentStatus,
                                                          TAG xConnection);
typedef STATUS (*APPMGR_SELECT_COMPONENT_CALLBACK)(SERVICE_REF *serviceRef,
                                                  UBYTE componentTag,
                                                  TAG xConnection);
typedef STATUS (*APPMGR_VIDEO_PARAMETERS_CALLBACK)(VIDEO_CONFIG *vc, TAG xConnection);
typedef STATUS (*APPMGR_ENABLE_COMPONENT_CALLBACK)(COMPONENT_TYPE component,
                                                  BOOLEAN enable,
                                                  TAG xConnection);
typedef STATUS (*APPMGR_START_VIDEO_DECODING_CALLBACK)(TAG xConnection);
typedef STATUS (*APPMGR_SET_CURRENT_FREEZE_FRAME_MODE)(VIDEO_STOP_MODES mode, TAG xConnection);
typedef STATUS (*APPMGR_GET_CURRENT_FREEZE_FRAME_MODE)(VIDEO_STOP_MODES *mode, TAG xConnection);

typedef STATUS (*APPMGR_ENQUIRY_SERVICE_NAME)(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_PROVIDER)(SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_INFO)(SERVICE_REF *service_ref, SERV_INFO *service_info);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_TYPE)(SERVICE_REF *service_ref, UBYTE *service_type);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH)(SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table);

typedef STATUS (*APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION)(SERVICE_REF *service_reference,
                                                       USHORT event_id,
                                                       NDS_TIME *date_time,
                                                       UBYTE *event_description,
                                                       UBYTE *max_size,
                                                       BOOLEAN time_search);

typedef STATUS(*APPMGR_ENQUIRE_CURRENT_XCONNECTION)(TAG *enquireXConnection);

typedef STATUS(*APPMGR_SERVICE_STATUS_CALLBACK)(ULONG event, void *payload);

typedef STATUS(*APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK)(BOOLEAN* b_slot_available);

typedef STATUS(*APPMGR_STORE_PURCHASE_RECORD_CALLBACK)(USHORT slot_number, UBYTE *title, UBYTE *price);

typedef STATUS(*APPMGR_LIMITS_OVERRIDEN_CALLBACK)(void);

typedef STATUS(*APPMGR_PIN_VALIDATED_CALLBACK)(UBYTE *pin);

typedef STATUS (*APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT)(SERVICE_REF *service_ref,
                                                      UBYTE present_following,
                                                      UBYTE max_size,
                                                      GENRE_SCH_GRID_EVENT *grid_event);

typedef STATUS (*APPMGR_EVENT_BOOKING_CALLBACK)(SERVICE_REF *service_ref, USHORT event_id);

typedef STATUS (*APPMGR_BLOCKED_SERVICE_CALLBACK)(BOOLEAN *isCurrentServiceBlocked);

typedef STATUS (*APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK)(BOOLEAN *isParentalLockPinRequired);


typedef STATUS (*APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK)(SERVICE_REF *service_ref, USHORT *language_count, TAG xconnection);
typedef STATUS (*APPMGR_GET_AUDIO_LANG_CALLBACK)(SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, TAG xconnection);

/* Returns a string detailing the App Manager library version */
char *AppManager_GetVersion(void);

/* These routines must be called by the host application at system startup. Only call
   those routines for libraries included for a particular customer. */
STATUS AppMgr_Microchai_Init(void);
STATUS AppMgr_Browser_Init(void);

/*****************************************************************************
*
* Function Name :   APPMGRDetermineContentType
* Description   :   Given a URL, try to determine the content type of the file
*                   Called by IPG
*
* Parameters    :   IN  : url - the URL to examine
*                   IN  : data - pointer to the files data (optional)
*                   OUT : contentType - the content type of the URL or APPMGR_CONTENT_TYPE_UNKNOWN
* Returns       :   OK if content type recognised or ERROR
*
*****************************************************************************/
STATUS APPMGRDetermineContentType (UBYTE *url, UBYTE *data, APPMGR_CONTENT_TYPE *contentType);

/*****************************************************************************
*
* Function Name :   APPMGRInit
* Description   :   Call at IPG initialisation (system startup).
*                   Called by IPG
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRInit (void);

/*****************************************************************************
*
* Function Name :   APPMGRRegister
* Description   :   Call by iTV Engine - register the engine with APP manager.
*                   Called by iTV Engine during initialisation phase
*
* Parameters    :   IN  : contentType - content types that this iTV Engine can handle
*                   OUT : appTag - a unigue tag assigned for each iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegister (APPMGR_CONTENT_TYPE contentType, APP_TAG *appTag);

/*****************************************************************************
*
* Function Name :   APPMGRSetCallbacks
* Description   :   Associate the specified callback routines with the specified
*                   iTV Engine.
*                   Called by iTV Engine during initialisation phase
*
* Parameters    :   IN  : appTag - The tag that identifies the iTV Engine
*                   IN  : version - iTV Engine defined function to use to get iTV Engine version, or NULL
*                   IN  : state - iTV Engine defined function to use to get iTV Engine state, or NULL
*                   IN  : show - iTV Engine defined function to use to show iTV Engine
*                   IN  : hide - iTV Engine defined function to use to hide iTV Engine
*                   IN  : redraw - iTV Engine defined function to use to re-draw iTV Engine
*                   IN  : handleTrigger - iTV Engine defined function to use to handle a trigger event, or NULL
*                   IN  : errorCode - iTV Engine defined function to use to obtain last iTV Engine error code, or NULL
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRSetCallbacks (APP_TAG appTag,
                           APPMGR_VERSION_CALLBACK version,
                           APPMGR_STATE_CALLBACK state,
                           APPMGR_START_CALLBACK start,
                           APPMGR_HIDE_CALLBACK hide,
                           APPMGR_REDRAW_CALLBACK redraw,
                           APPMGR_HANDLE_TRIGGER_CALLBACK handleTrigger,
                           APPMGR_HANDLE_ERROR_CODE_CALLBACK errorCode
                           );

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationTag
* Description   :   App manager will return the tag of the iTV Engine that has
*                   registered itself as being able to handle the specified
*                   content type.
*                   Called by IPG
*
* Parameters    :   IN  : contentType - Type of content
*                   OUT : appTag - a unigue tag assigned for each iTV Engine
*
* Returns       :   OK    -
*                   ERROR -
*
*****************************************************************************/
STATUS APPMGRGetApplicationTag (APPMGR_CONTENT_TYPE contentType, APP_TAG *appTag);

/*****************************************************************************
*
* Function Name :   APPMGRStartApplication
* Description   :   Called to show the supplied URL
*                   Called by IPG
*
* Parameters    :   IN  : start - Pointer to start data
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to start
*
*****************************************************************************/
STATUS APPMGRStartApplication (APPMGR_START_DATA *start);

/*****************************************************************************
*
* Function Name :   APPMGRShowApplication
* Description   :   Called to show the application.
*                   Called by iTV engine
*
* Parameters    :   IN  : url - URL of the application to show
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to show
*
*****************************************************************************/
STATUS APPMGRShowApplication (UBYTE *url);

/*****************************************************************************
*
* Function Name :   APPMGRClearApplicationStack
* Description   :   Called to clear the application stack. Use if starting an
*                   application on a new service, in which case previous applications
*                   may no longer be valid.
*                   Called by iTV engine
*
* Parameters    :   nil
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRClearApplicationStack(void);

/*****************************************************************************
*
* Function Name :   APPMGRHide
* Description   :   Called to hide any and all iTV engines so that control
*                   may be returned to the iPG.
*                   Called by IPG
*
* Parameters    :   nil
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to hide
*
*****************************************************************************/
STATUS APPMGRHide (void);

/****************************************************************************
*
* Function Name :   APPMGRHideComplete
* Description   :   Called to inform App Manager that the (possibly asynchronous)
*                   hide call has completed.
*                   Called by iTV engine.
*
* Parameters    :   nil
*
* Returns       :   nil
*
*****************************************************************************/
void APPMGRHideComplete(void);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationFinished
* Description   :   Called to inform App Manager that an iTV engine has finished executing.
*                   Called by iTV Engine
*
* Parameters    :   IN  : exitAllInteractive - TRUE if all interactive application engines
*                                              be shutdown and control returned to the iPG.
*                                              FALSE if App manager should return control to
*                                              the previous app (if any) in the chain.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationFinished (BOOLEAN exitAllInteractive);

/*****************************************************************************
*
* Function Name :   APPMGRRedrawApplication
* Description   :   Called to redraw the application screen (e.g. after
*                   change of line standard).
*                   Called by IPG
*
* Parameters    :   IN  : areaTag - Vsible screen area tag
*                   IN  : offscreenAreaTag - Offscreen (invisible) area tag
*
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRedrawApplication (TAG areaTag, TAG offscreenAreaTag);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationState
* Description   :   Get the state of the iTV Engine.
*                   Called by IPG
*
* Parameters    :   OUT : state - The current state of the iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationState (APPMGR_APPLICATION_STATE *state);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationVersion
* Description   :   Get the version string of specified iTV Engine.
*                   Called by IPG
*
* Parameters    :   IN  : appTag - The iTV Engine to obtain version from
*                   OUT : version - The current version of the iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationVersion (APP_TAG appTag, UBYTE **version);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationErrorCode
* Description   :   Obtain last known iTV Engine error state
*                   Called by IPG
*
* Parameters    :   OUT : errorCode - The last reported error from the iTV
*                         Engine, or APPMGR_ERROR_NONE
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationErrorCode (USHORT *errorCode);

/*****************************************************************************
*
* Function Name :   APPMGRHandleTriggerEvent
* Description   :   The owner application should call this on EV_OFS_TRIGGER events
*                   to allow the iTV Engine/App manager to handle a trigger
*                   Called by IPG
*
* Parameters    :   IN  : event - Standard event parameters
*                   IN  : payload - Standard event parameters
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRHandleTriggerEvent (ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterFont
* Description   :   Register a font with the application manager. If font is supplied
*                   then data & size are ignored.
*                   Called by the IPG
*
* Parameters    :   IN  : font              - Pointer to existing CORE_FONT for static fonts
*                   IN  : data              - Pointer to font data
*                   IN  : size              - Length of font data, for FFS files
*                   IN  : font_face_name    - Font name - ignored for Truedoc
*                   IN  : dynamic           - TRUE is font is dynamic (downloaded)
*                   IN  : language_charset  - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                   IN  : visible_charset   - The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)
*                   IN  : point_size        - Point size the font implements, 0 for scaleable
*                   IN  : font_type         - The CORE type of this font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterFont (CORE_FONT *font,
                           UBYTE *data,
                           ULONG size,
                           UBYTE *font_face_name,
                           BOOLEAN dynamic,
                           UBYTE language_charset,
                           UBYTE visible_charset,
                           UBYTE point_size,
                           UBYTE font_type);

/*****************************************************************************
*
* Function Name :   APPMGRUnregisterAllDynamicFonts
* Description   :   Unregister all dynamic fonts with the application manager.
*                   Note that ALL dynamic fonts are unregistered, regardless of
*                   whether they ae in use or not. The iTV engine must ensure
*                   that this routine is only called on shutdown.
*                   Called by iTV Engine
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRUnregisterAllDynamicFonts (void);

/*****************************************************************************
*
* Function Name :   APPMGRRequestFont
* Description   :   Request a font from the application manager
*                   Called by iTV Engine
*
* Parameters    :   IN     : szFontFaceName - Optional face name of the requested font
*                   IN     : charset        - character set of the requested font
*                   IN/OUT : pFontFormat    - additional font parameters for request.
*                                             parameters updated with selected font details and
*                                             core_font field set on return (if successful)
*
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRequestFont(UBYTE *szFontFaceName, UBYTE charset, FONT_FORMAT *pFontFormat);

/*****************************************************************************
*
* Function Name :   APPMGRReleaseFont
* Description   :   Release a previously requested font
*                   Called by iTV Engine
*
* Parameters    :   IN  : font - The font to release
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRReleaseFont(CORE_FONT *font);

/*****************************************************************************
*
* Function Name :   APPMGRGetNumberFonts
* Description   :   Get the number of fonts known about by the application manager
*                   Called by iTV Engine
*
* Parameters    :   OUT : count - number of fonts
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetNumberFonts(USHORT *count);

/*****************************************************************************
*
* Function Name :   APPMGRGetFontDetails
* Description   :   Get the details of the specified font
*                   Called by iTV Engine
*
* Parameters    :   IN  : index - font index to get details of (from 0 to n-1)
*                   OUT : pointSize - point size of the specified font
*                   OUT : charSet - character set of the specified font
*                   OUT : fontFaceName - face name of the specified font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetFontDetails(USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName);

/*****************************************************************************
*
* Function Name :   APPMGRGetISO639Language
* Description   :   Obtain the ISO639 language code for the application language
*                   (e.g. "eng", "chi").
*                   Called by iTV Engine
*
* Parameters    :   OUT : iso639Language - Pointer to ISO639 language struct
*
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRGetISO639Language (ISO639 *iso639Language);

/*****************************************************************************
*
* Function Name :   APPMGRSetISO639Language
* Description   :   Set the ISO639 language currently in use by the IPG.
*                   Called by IPG
*
* Parameters    :   IN : iso639Language - Pointer to ISO639 language struct
*
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRSetISO639Language (ISO639 *iso639Language);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextModifierFn
* Description   :   Register a text modifier function with the application manager
*                   Currently a limit of 10 text modifier functions is imposed
*                   Called by IPG
*
* Parameters    :   IN : charset        - API character set (e.g. CHARSET_UNICODE)
*                   IN : bPostWordWrap  - TRUE = modify after wordwrap, FALSE = modify before wordwrap
*                   IN : modifyTextBufferFn - function to perform text modification
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterTextModifierFn(UBYTE charset,
                                    BOOLEAN bPostWordWrap,
                                    APPMGR_MODIFY_TEXT_BUFFER_FN modifyTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRGetTextModifierFn
* Description   :   Obtain a text modifier function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN  : charset        - API character set (e.g. CHARSET_UNICODE)
*                   OUT : pPreModifyTextBufferFn - function to perform pre word wrap text modification
*                   OUT : pPostModifyTextBufferFn - function to perform post word wrap text modification
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextModifiers(UBYTE charset,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPreModifyTextBufferFn,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPostModifyTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextConversionFn
* Description   :   Register a text conversion function with the application manager
*                   Currently a limit of 5 text conversion functions is imposed
*                   Called by IPG
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set converted to (e.g. UNICODE)
*                   IN : convertTextBufferFn - function to perform text conversion
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterTextConversionFn(UBYTE fromCharset,
                                      UBYTE toCharset,
                                      APPMGR_CONVERT_TEXT_BUFFER_FN convertTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRGetTextConversionFn
* Description   :   Obtain a text conversion function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set required (e.g. UNICODE)
*                   OUT : convertTextBufferFn - function to perform text conversion
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextConversionFn(UBYTE fromCharset,
                                 UBYTE toCharset,
                                 APPMGR_CONVERT_TEXT_BUFFER_FN *pConvertTextBufferFn);

/*****************************************************************************
*
* Function Name : APPMGRSplitATVEFStartupURL
* Description   : Called when the IPG is active and an ATVEF trigger is
*                 received.  Determinies whether a handling application needs
*                 to be started with the URL associated with the trigger.  If so,
*                 the URL and any expiry date that applies to the trigger
*                 will be passed back to the IPG.
*                 Called by the IPG
*
* Parameters    : IN  : payload    - ATVEF trigger payload (PL_OFS_ATVEF_TRIGGER)
*                 OUT : urlBuffer  - URL obtained from trigger
*                 IN  : bufferSize - size of buffer
*                 OUT : expiry     - pointer to NDS_TIME structure to store any
*                                    expiry date
*
* Returns       : STATUS - OK if a handling application should be started with the URL
*                          provided; ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRSplitATVEFStartupURL(void *payload, UBYTE *urlBuffer,
                                  USHORT urlBufferSize, NDS_TIME *expiry);


/*****************************************************************************
*
* Function Name :   APPMGRRegisterServiceCallbacks
* Description   :   Register callbacks for service selection routines
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : selectService - service selection function
*                   IN  : currentServiceStatus - service status enquiry function
*                   IN  : currentComponentStatus - component status enquiry function
*                   IN  : selectComponent - component selection function
*                   IN  : currentVideoParameters - video parameters enquiry function
*                   IN  : enableComponent - component enable function
*                   IN  : startVideoDecoding - video decode start function
*                   IN  : setCurrentFreezeFrameMode - get current video freeze frame mode
*                   IN  : getCurrentFreezeFrameMode - set current video freeze frame mode
*                   IN  : getServiceName - get the service name of the given service
*                   IN  : getServiceProvider - get the service provider for the given service
*                   IN  : getServiceInfo - get service info from the given service
*                   IN  : getServiceType - get the service type of the given service
*                   IN  : serviceRefToPseudoCh - get the pseudo channel number of the given service
*                   IN  : schEventDescription - get schedule event description
*                   IN  : enquireXConnection - enquire on the current (viewing) X connection
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterServiceCallbacks(APPMGR_SELECT_SERVICE_CALLBACK selectService,
                                      APPMGR_CURRENT_SERVICE_STATUS_CALLBACK currentServiceStatus,
                                      APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK currentComponentStatus,
                                      APPMGR_SELECT_COMPONENT_CALLBACK selectComponent,
                                      APPMGR_VIDEO_PARAMETERS_CALLBACK videoParameters,
                                      APPMGR_ENABLE_COMPONENT_CALLBACK enableComponent,
                                      APPMGR_START_VIDEO_DECODING_CALLBACK startVideoDecoding,
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setCurrentFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getCurrentFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection);


/*****************************************************************************
*
* Function Name :   APPMGRRegisterGenreSchEventEnqCallback
* Description   :   Register callback for schedule event enquiry routine.
*                   Uses GENRE_SCH_GRID_EVENT structure to pass event info.
*                   API3x: APIGenreSchGridEvent,
*                   API4x: APISchGetEventInfoByTime
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : genreSchGridEvent - schedule event enquiry function
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterGenreSchEventEnqCallback(APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT genreSchGridEvent);

/*****************************************************************************
*
* Function Name :   APPMGRGenreSchEventEnq
* Description   :   API neutral replacement for API3 APIGenreSchGridEvent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGenreSchEventEnq(SERVICE_REF *service_ref,
                              UBYTE present_following,
                              UBYTE max_size,
                              GENRE_SCH_GRID_EVENT *grid_event);

/*****************************************************************************
*
* Function Name :   APPMGRServiceSelectService
* Description   :   API neutral replacement for API3 APISelectAVService
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceCurrentServiceStatus
* Description   :   API neutral replacement for API3 APICurrentServiceStatus
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceCurrentServiceStatus(SERVICE_REF *service,
                                         SERVICE_STATUS *status,
                                         TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceCurrentComponentStatus
* Description   :   API neutral replacement for API3 APICurrentComponentStatus
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceCurrentComponentStatus(SERVICE_REF *service,
                                           COMPONENT_TYPE component_type,
                                           COMPONENT_STATUS *component_status,
                                           TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceSelectComponent
* Description   :   API neutral replacement for API3 APISelectComponent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSelectComponent(SERVICE_REF *service_ref,
                                    UBYTE component_tag,
                                    TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceEnquireVideoParameters
* Description   :   API neutral replacement for API3 APIEnquireVideoParameters
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceEnquireVideoParameters(VIDEO_CONFIG *vc,
                                           TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceEnableComponent
* Description   :   API neutral replacement for API3 APIEnableComponent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceEnableComponent(COMPONENT_TYPE component,
                                    BOOLEAN enable,
                                    TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceStartVideoDecoding
* Description   :   API neutral replacement for API3 APIStartVideoDecoding
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceStartVideoDecoding(TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceSetCurrentFreezeFrameMode
* Description   :   API neutral replacement for API3 APISetFreezeFrameMode
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSetCurrentFreezeFrameMode(VIDEO_STOP_MODES mode, TAG xconnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetCurrentFreezeFrameMode
* Description   :   API neutral replacement for API3 APIGetFreezeFrameMode
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceGetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, TAG xconnection);

/*****************************************************************************
*
* Function Name :   APPMGREnquiryGetServiceName
* Description   :   API neutral replacement for API3 APIGetServiceName
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceName (SERVICE_REF *service_ref,
                                    UBYTE *name,
                                    UBYTE max_size);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetServiceProvider
* Description   :   API neutral replacement for API3 APIGetServiceProvider
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceProvider (SERVICE_REF *service_ref,
                                        UBYTE *provider,
                                        UBYTE max_size);

/*****************************************************************************
*
* Function Name :   APPMGRGetServiceInfo
* Description   :   API neutral replacement for API3 APIGetServiceInfo
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceInfo (SERVICE_REF *service_ref,
                                    SERV_INFO *service_info);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetServiceType
* Description   :   API neutral replacement for API3 APIGetServiceType
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceType (SERVICE_REF *service_ref,
                                    UBYTE *service_type);

/*****************************************************************************
*
* Function Name :   APPMGREnquiryServiceRefToPseudoCh
* Description   :   API neutral replacement for API3 APIServiceRefToPseudoCh
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref,
                                         USHORT *ch_no,
                                         TABLE_TYPE table);

/*****************************************************************************
*
* Function Name :   APPMGREnquirySchEventDescription
* Description   :   API neutral replacement for API3 APISchEventDescription
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquirySchEventDescription(SERVICE_REF *service_ref,
                                        USHORT event_id,
                                        NDS_TIME *date_time,
                                        UBYTE *event_description,
                                        UBYTE *max_size,
                                        BOOLEAN time_search);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterServiceHandlerCallbacks
* Description   :   Register handlers for service events
*                   Called by iTV engine during initialisation phase
*
* Parameters    :   IN  : serviceStatus - service status handler
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterServiceHandlerCallbacks(APPMGR_SERVICE_STATUS_CALLBACK serviceStatus);

/*****************************************************************************
*
* Function Name :   APPMGRHandleServiceStatusEvent
* Description   :   Inform the iTV engine that an EV_SERVICE_STATUS event has occured.
*                   Called by iPG EV_SERVICE_STATUS event handler.
*
* Parameters    :   IN  : payload - the payload of the EV_SERVICE_STATUS event.
*
* Returns       :   STATUS from iTV engine registered service status handler
*                   or STATUS_DEFER_DEFAULT if iTV engine not active or iTV engine
*                   not registered a service status handler.
*
*****************************************************************************/
STATUS APPMGRHandleServiceStatusEvent(ULONG event, APPMGR_SERVICE_STATUS *payload);

/*****************************************************************************
*
* Function Name :   APPMGRGetCurrentXConnection
* Description   :   Enquire the current X connection for the viewed video
*                   Called by iTV engine
*
* Parameters    :   OUT : XConnection - The current X connection
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetCurrentXConnection(TAG *XConnection);

/*****************************************************************************
*
* Function Name : APPMGRRegisterCACallbacks
* Description   : Register callbacks for CA related routines
*                 Called by iPG during initialisation phase
*
* Parameters    : IN : isPurchaseSlotFree  - is purchase slot free function
*                 IN : storePurchaseRecord - store purchase record function
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterCACallbacks(APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK isPurchaseSlotFree,
                                 APPMGR_STORE_PURCHASE_RECORD_CALLBACK storePurchaseRecord);

/*****************************************************************************
*
* Function Name : APPMGRIsPurchaseSlotFree
* Description   : Determines whether the Application has any free purchase
*                 slots. This is called by an iTV engine to determine whether
*                 there is a free NVRAM slot to store a record of an
*                 interactive purchase before the purchase is made.
*
* Parameters    : OUT : b_slot_available - Pointer to a BOOLEAN indicating
*                                          whether there is a free purchase
*                                          slot i.e. set to TRUE if free
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsPurchaseSlotFree(BOOLEAN *b_slot_available);

/*****************************************************************************
*
* Function Name : APPMGRStorePurchaseRecord
* Description   : Stores a record of an interactive purchase in NVRAM
*
* Parameters    : IN : slot_number - Slot number used for purchase
*                 IN : szTitle     - Purchase title string
*                 IN : szCost      - Purchase cost string
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRStorePurchaseRecord(USHORT slot_number, UBYTE *szTitle, UBYTE *szCost);

/*****************************************************************************
*
* Function Name : APPMGRRegisterPINCallbacks
* Description   : Registers callbacks for PIN related routines
*                 Called by iPG during initialisation phase
*
* Parameters    : IN : limitsOverriden - Limits overriden function
*                 IN : pinValidated    - PIN validated function
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterPINCallbacks(APPMGR_LIMITS_OVERRIDEN_CALLBACK limitsOverriden,
                                  APPMGR_PIN_VALIDATED_CALLBACK pinValidated);

/*****************************************************************************
*
* Function Name : APPMGRUserLimitsOverriden
* Description   : Notifies the application that user limits have been
*                 overriden using the N3T309 interface (this will have
*                 required a valid PIN entry).  This uses the limits overriden
*                 function that was registered by the EPG on startup.
*
* Parameters    :
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRUserLimitsOverriden(void);

/*****************************************************************************
*
* Function Name : APPMGRPinValidated
* Description   : Notifies the application that a given PIN has been
*                 validated using the N3T309 interface.  This uses the PIN
*                 validated function that was registered by the EPG on
*                 startup.
*
* Parameters    : IN : pin - PIN number that was validated
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRPinValidated(UBYTE *pin);

/*****************************************************************************
*
* Function Name : APPMGRRegisterKeyboards
* Description   : Register 1 or more keyboard definitions for subsequent use
*                 by the iPG and iTV engines. Subsequent calls to this routine
*                 will replace any previous keyboard definitions.
*                 Called by iPG
*
* Parameters    : IN : tables - Array of keyboard definitions
*                 IN : numberKeyboards - length of the tables array
*
* Returns       : OK if successful
*                 ERROR if parameters bad
*                 APPMGR_ERROR_KEYBOARD_TOO_MANY_KEYBOARDS if limit of keyboards exceeded
*
*****************************************************************************/
STATUS APPMGRRegisterKeyboards(const APPMGR_KEYBOARD *keyboards[], UBYTE numberKeyboards);

/*****************************************************************************
*
* Function Name : APPMGREnquireKeyboards
* Description   : Enquire as to available registered keyboard definitons.
*                 Called by iPG or iTV engine
*
* Parameters    : OUT : keyboards - Pointer to array of keyboard definitions
*                 OUT : numberKeyboards - Current number of keyboard definitions
*
* Returns       : OK if successful, ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGREnquireKeyboards(const APPMGR_KEYBOARD ***keyboards, UBYTE *numberKeyboards);

/*****************************************************************************
*
* Function Name : APPMGRREnquireCurrentKeyboard
* Description   : Enquire on the current keyboard and the current language selected
*                 on that keyboard
*                 Called by iPG or iTV engine
*
* Parameters    : OUT : keyboard - Pointer to currently selected keyboard definition
*                 OUT : language - Language code that is selected for the current keyboard
*
* Returns       : OK if successful
*                 ERROR if parameters bad
*                 APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED if keyboard mapping unitialised
*
*****************************************************************************/
STATUS APPMGREnquireCurrentKeyboard (const APPMGR_KEYBOARD **keyboard, ISO639 *language);

/*****************************************************************************
*
* Function Name : APPMGRSelectKeyboardLanguage
* Description   : Set the key mapping table of the current keyboard to the given language code.
*                 The ISO639 language may be specified in any case, e.g. {'e','N','g'}.
*                 Called by iPG or iTV engine
*
* Parameters    : IN : language - keyboard language to use
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*                 - APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND if required mapping unavailable
*                   for this keyboard
*
*****************************************************************************/
STATUS APPMGRSelectKeyboardLanguage (ISO639 language);

/*****************************************************************************
*
* Function Name : APPMGRSelectKeyboard
* Description   : Set the current key mapping table by the user friendly keyboard
*                 name. The name must be specified in the same case as the name
*                 in the keyboard map. On successful selection of the keyboard, the
*                 mapping table will be as last selected by APPMGRSelectKeyboardLanguage, or
*                 the default mapping for this keyboard if APPMGRSelectKeyboardLanguage had
*                 not previously been called for this keyboard.
*                 Called by iPG or iTV engine
*
* Parameters    : IN : name - The user friendly name of the keyboard required.
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*                 - APPMGR_ERROR_KEYBOARD_NOT_FOUND if keyboard with this name is unavailable
*
*****************************************************************************/
STATUS APPMGRSelectKeyboard (UBYTE *name);

/*****************************************************************************
*
* Function Name : APPMGRTranslateKeyboardKey
* Description   : Given an API event code, translate to a character, as defined by
*                 the current keyboard and current character mapping table.
*                 Called by iPG or iTV engine
*
* Parameters    : IN  : keyboardEvent - The API event code
*                 OUT : translation - set to the translated Unicode character
*                       (stored as a USHORT), an APPMGR event code,  or 0 if no
*                       mapping is available.
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGRTranslateKeyboardKey(ULONG keyboardEvent, ULONG *translation);

/*****************************************************************************
*
* Function Name : APPMGRCapsLockPressed
* Description   : MUST be called by an application handling keyboard events when
*                 the caps lock key event is recieved. Updates the App Managers
*                 internal state of the caps lock key.
*                 Called by iPG or iTV engine
*
* Parameters    :
*
* Returns       : OK
*
*****************************************************************************/
STATUS APPMGRCapsLockPressed(void);

/*****************************************************************************
*
* Function Name :   APPMGRSetLastEPGTVService
* Description   :   Called on entering iTV to store the EPG's last valid service
*                   (non iPortal) so that it can be accessed by an iTV app.
*                   Called by EPG
*
* Parameters    :   IN  : *service_ref of the service.
*
* Returns       :   STATUS
*                       ERROR if null parameter else OK
*
*****************************************************************************/
STATUS APPMGRSetLastEPGServiceViewed (SERVICE_REF *service_ref);

/*****************************************************************************
*
* Function Name :   APPMGREnquireLastEPGTVService
* Description   :   Called to enquire upon EPG's last known valid service at
*                   point of starting iTV
*                   Called by iTV Engine
*
* Parameters    :   IN  : *service_ref to store value
*
* Returns       :   STATUS
*                       ERROR if null parameter or not set from EPG else OK
*
*****************************************************************************/
STATUS APPMGREnquireLastEPGServiceViewed (SERVICE_REF *service_ref);

/*****************************************************************************
*
* Function Name :   APPMGRHandleDVBURL
* Description   :   Called to parse and tune to DVB URL
*                   Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       ERROR if null or incomplete parameter
*
*****************************************************************************/
STATUS APPMGRHandleDVBURL(UBYTE *szURL);

/*****************************************************************************
*
* Function Name :   APPMGRHandleEIDURL
* Description   :   Called to parse and tune to EID URL; used by DirecTV
*                   Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       APPMGR_ERROR_UNKNOWN for invalid URL parameter
*
*****************************************************************************/
STATUS APPMGRHandleEIDURL(const UBYTE *szURL);

/*****************************************************************************
*
* Function Name :   APPMGRHandleTVURL
* Description   :   Called to parse and tune to TV URL with parameters (tv:foo
*                   as opposed to tv:, used by DirecTV)
                    Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       APPMGR_ERROR_NONE always (as no parameter checking is done)
*
*****************************************************************************/
STATUS APPMGRHandleTVURL(const UBYTE *szURL);

/*****************************************************************************
*
* Function Name :   APPMGRSpaceOnApplicationStack
* Description   :   Enquire on whether there is any space on the application stack
*                   to enable another application to be launched.
*                   Called by iTV Engine
*
* Returns       :   TRUE    space available for another app
*                   FALSE   no space available for another app
*
*****************************************************************************/
BOOLEAN APPMGRSpaceOnApplicationStack(void);

/*****************************************************************************
*
* Function Name :   APPMGRConfigureHourGlass
* Description   :   Configure (or disable) the hourglass loading indicator
*
* Parameters    :   pubHourGlassBitmap:     Hourglass bitmap image (or NULL to use default)
*                   ulBitmapSize:           Size (in bytes) of the supplied bitmap image
*                   ubNumSecsBeforeShow:    Number of seconds to wait during loading before showing hourglass
*                   usXpos:                 X coordinate of top-left of displayed hourglass
*                   usYpos:                 Y coordinate of top-left of displayed hourglass
*                   bSetAsDefault:          Use the supplied parameters as the default hour glass parameters
*                   bCopyBitmap:            Set to TRUE to have AppMgr copy the data (as in the case of downloaded images)
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRConfigureHourGlass(UBYTE   *pubHourGlassBitmap,
                                ULONG   ulBitmapSize,
                                UBYTE   ubNumSecsBeforeShow,
                                USHORT  usXpos,
                                USHORT  usYpos,
                                BOOLEAN bSetAsDefault,
                                BOOLEAN bCopyBitmap);

/*****************************************************************************
*
* Function Name :   APPMGRGetHourGlassParameters
* Description   :   Get the current operating value of the hour glass
*
* Parameters    :   pusX - current X co-ordinate of hour glass bitmap
*               :   pusY - current X co-ordinate of hour glass bitmap
*               :   pubTimeout - current timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetHourGlassParameters(USHORT *pusX, USHORT *pusY, UBYTE *pubTimeout);

/*****************************************************************************
*
* Function Name :   APPMGRSetHourGlassParameters
* Description   :   Set the current operating value of the hour glass
*
* Parameters    :   usX - new X co-ordinate of hour glass bitmap
*               :   usY - new X co-ordinate of hour glass bitmap
*               :   ubTimeout - new timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetHourGlassParameters(USHORT usX, USHORT usY, UBYTE ubTimeout);

/*****************************************************************************
*
* Function Name :   APPMGRHourGlassSecondTick
* Description   :   Called by the host application (e.g EPG) every second
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRHourGlassSecondTick(void);

/*****************************************************************************
*
* Function Name :   APPMGRShowHourGlass
* Description   :   Show or hide the hour glass indicator.
*
* Parameters    :   bShow : Set to TRUE to show the hour glass, or FALSE to hide
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRShowHourGlass(BOOLEAN bShow);

/*****************************************************************************
*
* Function Name :   APPMGRHideHourGlassArea
* Description   :   Clear the hourglass on the screen if it falls within the given area
*
* Parameters    :   x, y, width, height - coordinates and size of area
* Changes       :
* Returns       :   STATUS - OK if hourglass hidden, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRHideHourGlassArea(USHORT x, USHORT y, USHORT width, USHORT height);

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassVisible
* Description   :   Determine if the hour glass is currently visible
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is visible, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassVisible(void);

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassActive
* Description   :   Determine if the hour glass is currently active.  Note
*                   that being active doesn't imply the hourglass is yet
*                   visible, as it only gets shown after a delay.
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is active, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassActive(void);

/*****************************************************************************
*
* Function Name :   APPMGRRevertToDefaultHourGlass
* Description   :   Revert the current hour glass bitmap, location & timeout to the
*                   default values
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRevertToDefaultHourGlass(void);

/*****************************************************************************
*
* Function Name :   APPMGRRelinquishOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is about to become
*                   invalid. Called by the iTV engine if the off-screen area is about
*                   to be cleared.
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRelinquishOffScreenHourGlassArea(void);

/*****************************************************************************
*
* Function Name :   APPMGRRegainOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is valid again
*                   following a call to APPMGRRelinquishOffScreenHourGlassArea()
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegainOffScreenHourGlassArea(void);

/*****************************************************************************
*
* Function Name : APPMGRRegisterEventBookingCallback
* Description   : Register callback for EPG Event booking
*                 Called by EPG during initialisation phase
*
* Parameters    : IN : epgEventBooking  - pass details of an event to be booked.
*                           EPG is then responsible for telling iTV engine to exit
*                           so that it can proceed through its booking screens.
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterEventBookingCallback (APPMGR_EVENT_BOOKING_CALLBACK epgEventBooking);

/*****************************************************************************
*
* Function Name : APPMGRStartEPGBookingProcess
* Description   : Called by iTV Engine.
*                 Pass details of an event to be booked. EPG is then responsible
*                 for telling iTV engine to exit so that it can proceed through
*                 its booking screens.
*
* Parameters    : IN : service_ref  - which service is the event on
*                 IN : event_id     - DVB event_id
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRStartEPGBookingProcess(SERVICE_REF *service_ref, USHORT event_id);

/*****************************************************************************
*
* Function Name : APPMGRRegisterBlockedServiceCallback
* Description   : Registers the blocked service callback for querying whether
*                 the current service is blocked.
*                 Called by EPG during initialisation phase
*
* Parameters    : IN : isServiceBlocked - Blocked service callback
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterBlockedServiceCallback(APPMGR_BLOCKED_SERVICE_CALLBACK isServiceBlocked);

/*****************************************************************************
*
* Function Name : APPMGRIsCurrentServiceBlocked
* Description   : Called by iTV engine.
*                 Determines whether the current service is blocked.
*
* Parameters    : OUT : isBlocked - Pointer to a boolean flag for indicating
*                                   whether the current service is blocked
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsCurrentServiceBlocked(BOOLEAN *isBlocked);

/*****************************************************************************
*
* Function Name : APPMGRRegisterParentalLockPinRequiredCallback
* Description   : Called by EPG during initialisation phase.
*                 Registers a callback for querying whether an iTV engine
*                 needs to call iVG_OverrideLimits() with a PIN after a N3T309
*                 parental lock exception has been flagged.
*
* Parameters    : IN : isParentalLockPinRequired - Parental lock PIN required
*                                                  callback
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterParentalLockPinRequiredCallback(APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK isParentalLockPinRequired);

/*****************************************************************************
*
* Function Name : APPMGRIsParentalLockPinRequired
* Description   : Called by an iTV engine after a parental lock exception has
*                 been flagged using the N3T309 interface. Determines whether
*                 the iTV engine needs to resolve the problem by calling
*                 iVG_OverrideLimits() with a user PIN. If the iTV engine does
*                 not need to resolve the problem then the EPG will disable
*                 user restrictions in the background without requiring a user
*                 PIN. This will cause the iTV engine to receive a number of
*                 iVG CA status events with the parental lock exception
*                 cleared.
*
* Parameters    : OUT : pinRequired - Pointer to a boolean flag for indicating
*                                     whether the iTV engine needs to resolve
*                                     the parental lock problem by calling
*                                     iVG_OverrideLimits().
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsParentalLockPinRequired(BOOLEAN *pinRequired);


/*****************************************************************************
*
* Function Name :   APPMGRRegisterAudioCallbacks
* Description   :   Register callbacks for Audio Language of current service
*                   enquiry routines.
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : get_num_audio_langs - number of audio langs
*                   IN  : get_audio_lang - audio language enquiry
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterAudioCallbacks(APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK get_num_audio_langs,
                                    APPMGR_GET_AUDIO_LANG_CALLBACK get_audio_lang);

/*****************************************************************************
*
* Function Name :   APPMGRGetNumAudioLangs
* Description   :   API neutral replacement for API3 APINumAudioLangs
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetNumAudioLangs(SERVICE_REF *service_ref,
                                           USHORT *language_count,
                                           TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRGetAudioLang
* Description   :   API neutral replacement for API3 APIAudioLang
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetAudioLang(SERVICE_REF *service_ref,
                          USHORT language_number,
                          ISO639 *language,
                          TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterCallbacks
* Description   :   API to register new interfaces. See STA-15906
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRRegisterCallbacks(APPMGR_CALLBACK_ENTRY *interfaces);

/*****************************************************************************
*
* Function Name :   APPMGRInvokeInterface
* Description   :   API to use new interfaces. See STA-15906
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRInvokeOperation(ULONG opId, void *data);

/*******************************************************************************
 *
 *  Function Name : APPMGRHandleBookingReminderSignal
 *
 *  Description   : Sends a booking reminder to Interactive.
 *                  This consists of
 *                  1) Storing the details of the booking reminder
 *                  2) Posting a marker event
 *
 *                  The EPG will send us one event per second for each outstanding
 *                  reminder but the iApp only wants to receive a single event for each
 *                  so we maintain a list of the reminders we've received and check
 *                  each event we receive isn't in that list before storing it.
 *                  In this function we also walk the list of sent reminders and clear out
 *                  those which haven't had an event in the last minute.
 *
 *  Arguments     : ULONG interface_identifier
 *                  void *params
 *
 *  Modifies      : f_booking_reminder_list and f_booking_reminder_processed_list
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APPMGRHandleBookingReminderSignal(ULONG interface_identifier, void *params);

/*******************************************************************************
 *
 *  Function Name : APPMGRRetrieveBookingReminder
 *
 *  Description   : Retrieves a booking Reminder and gives it to the interactive app
 *                  Does not free the entry in the linked list, moves it to the
 *                  processed list.
 *
 *
 *  Arguments     : reminder_data to be filled in
 *
 *  Modifies      : reminder_data plus the globals
 *                  booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APPMGRRetrieveBookingReminder(APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA* reminder_data);

/*******************************************************************************
 *
 *  Function Name : APPMGRCleanupBookingReminders
 *
 *  Description   : Walks the reminder and processed lists freeing everything.
 *                  Then disables reminders from the EPG.
 *
 *
 *  Arguments     : None
 *
 *  Modifies      : booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void APPMGRCleanupBookingReminders(void);
/*****************************************************************************
*
* Function Name : APPMGRGetAppId
* Description   : Gets the Application ID Descriptor for a given interactive
*                 application. This descriptor must be passed into a number of
*                 iVG Verifier interfaces and has the following format:
*
*                 Field              Length  Description
*                 -----              ------  -----------
*                 Descriptor Tag     1       0x09
*                 Descriptor Length  1       Length of descriptor data
*                 Application ID     4       Unique application ID
*                 Provider ID        4       Unique provider ID
*
* Arguments     : IN: appId - Pointer to a buffer to store the descriptor
*                 IN: url   - Pointer to a URL string for a source file
*                             belonging to the interactive application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*



*****************************************************************************/
STATUS APPMGRGetAppId(UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url);

/*****************************************************************************
*
* Function Name :   APPMGRKeepIFrameOnAppStart
*
* Description   :   Shall not clear the IFrame when an iApp is launched from
*                   within an EPG. Called by iPG during iApp launching.
*
* Argumants     :   IN: keepIFrame - IF TRUE then background shall not be
*                                    cleared.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRKeepIFrameOnAppStart(BOOLEAN keepIFrame);

/*****************************************************************************
*
* Function Name :   APPMGRRestoreUserMuteStatusIfRequired
*
* Description   :   EPG may mute audio before launching the iApp. iTV engine
*                   should enable audio in this case.
*
*                   If the user had muted audio before the app was launched then
*                   audio should remain in muted state. Audio mute status needs
*                   to be restored when an iApp is launched.
*
*                   Restoring of user mute status must be avoided when an iApp
*                   launches another iApp. This function should be called from
*                   within th iTV engine components only.
*
* Argumants     :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRestoreUserMuteStatusIfRequired();

/*****************************************************************************
*
* Function Name :   APPMGRSetInteractiveRunningStatus
*
* Description   :   iTV engine should notify core when an iApp is launched from
*                   within another iApp. This will enable core/casm to post any
*                   graphic object that was already being displayed.
*
*                   This method must be called from within interactive application
*                   only
*
* Argumants     :   running - FALSE an iApp is being shut down.
*                           - TRUE  is an iApp is being launched.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetInteractiveRunningStatus(BOOLEAN running);

/*****************************************************************************
*
* Function Name :   APPMGRGetAutoBiDiProceeeing
*
* Description   :   This function returns whether Right to left automatic string
*                    conversion is enabled or not.(For Languages like Hebrew )
*
* Argumants     :   automatic - Boolean pointer to reflect the status
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetAutoBiDiProceeeing(BOOLEAN *automatic);

/*****************************************************************************
*
* Function Name :   APPMGRSetAutoBiDiProceeeing
*
* Description   :   This function enables Right to left automatic string
*                    conversion .(For Languages like Hebrew )
*
* Argumants     :   automatic - TRUE automatic conversion is enabled.
*                              - FALSE automatic conversion is not enabled.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetAutoBiDiProceeeing(BOOLEAN automatic);                        /* CQ# 155054 */

/*****************************************************************************
*
* Function Name :   APPMGRRecreateOsd
*
* Description   :   Recreatess OSD.
*
* Argumants     :   u16DispResolution - OSD display resolution
*                    onScreenArea      - Visible OSD
*                    offScreenArea     - OFFScreen OSD
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRecreateOsd(USHORT u16DispResolution, TAG *onScreenArea, TAG *offScreenArea);            /* CQ# 155054 */

/*****************************************************************************
*
* Function Name :   APPAMSRegisterCallback
* Description   :   API to register new interfaces for AMS.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPAMSRegisterCallback(APPMGR_CALLBACK_FN callback);

/*****************************************************************************
*
* Function Name :   APPMGREnableTransitionLogging
*
* Description   :   API to register new interfaces for AMS.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGREnableTransitionLogging(BOOLEAN enabled);

/*****************************************************************************
*
* Function Name :   APPMGRSetHashfileConfiguration
*
* Description   :   Should be called by EPG on startup.
*                    Configures whether Application signing is enabled or not.
*                   Sets a boolean variable hashfie_required. If this is set to TRUE,
*                    before loading any application, the presence of the hashfile will be checked and validated.
*                    If this is set to FALSE, if a hashfile is availbel it will be validated, if not,
*                    loading will continue without any validation.
*
* Argumants     :   hashfile_required - FALSE allow the application to load even if hashfile not present
*                   - TRUE  hashfile must be present and verified before loading an application.
*                    defualt value is FALSE, to enable legacy boxes to continue as usual.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetHashfileConfiguration(BOOLEAN hashfile_required);

/*****************************************************************************
*
* Function Name :   APPMGRGetHashfileConfiguration
*
* Description   :   Should be called by HTMLEngine/VMEngine to check
*                    if hashfile is required to be present and valid in order to allow an
*                    application to load.
*
* Argumants     :   BOOLEAN *hashfile_required - FALSE allow the application to load even if hashfile not present
*                   - TRUE  hashfile must be present and verified before loading an application.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetHashfileConfiguration(BOOLEAN *hashfile_required);


/*****************************************************************************
*
* Function Name :   APPMGRGetStartURL
*
* Description   :   Gets the start URL of the current service.
*
* Argumants     :   UBYTE * startURL - pointer to store the URL string
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetStartURL(UBYTE *startURL);

