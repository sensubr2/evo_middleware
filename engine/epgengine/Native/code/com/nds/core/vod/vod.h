/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native
*  File Name           :  vod.h
*  Author              :  Sushovan Sarkar
*  Originated          :
*
*  Description         :  header file for vod over IP native implementation
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   nishanthcv  $$Date:   Apr 25 2007 20:36:34  $
*
******************************************************************************/


#ifndef VOD_H
#define VOD_H
#include "natdata.h"

/************************************************************************
*                   Vod Exception error code                            *
*************************************************************************
*       Equivalent to static final variables in VODException class      *
************************************************************************/
#define VOD_EXCEPTION_NO_ETHERNET_CONN          (1)
#define VOD_EXCEPTION_NO_IP_NETWORK_CONN        (2)
#define VOD_EXCEPTION_NO_OIG_CONN               (3)
#define VOD_EXCEPTION_UNKNOWN                   (4)
#define VOD_EXCEPTION_NO_SRM_CONN               (5)
#define VOD_EXCEPTION_NO_SERVER_CONN            (6)
#define VOD_EXCEPTION_FEATURE_NOT_SUPPORTED     (7)
#define VOD_EXCEPTION_ALREADY_TUNED             (8)
#define VOD_EXCEPTION_IP_CARRIER_NOT_PRESENT    (34)


/************************************************************************
*                   Session event error codes                           *
*************************************************************************
*       Equivalent to static final variables in SessionEvent class      *
*       MAKE SURE THAT THE VALUES ARE SAME AS IN THE SessionEvent class *
************************************************************************/
#define SESSION_ERROR_NONE                      (0)
#define SESSION_ERROR_CREATE_FAILED             (1)
#define SESSION_ERROR_DESTROY_FAILED            (2)
#define SESSION_ERROR_UNKNOWN                   (3)
#define SESSION_ERROR_NO_CALLS                  (4)
#define SESSION_ERROR_REJECTED                  (5)
#define SESSION_ERROR_NO_ASSET                  (6)
#define SESSION_ERROR_NO_RESOURCE               (7)
#define SESSION_ERROR_SRM_TIMEOUT               (8)

/************************************************************************
*                   Stream event error codes                            *
*************************************************************************
*       Equivalent to static final variables in StreamEvent class       *
*       MAKE SURE THAT THE VALUES ARE SAME AS IN THE StreamEvent class  *
************************************************************************/
#define STREAM_ERROR_NONE                       (0)
#define STREAM_ERROR_PLAY_BACK_FAILED           (1)
#define STREAM_ERROR_STOP_FAILED                (2)
#define STREAM_ERROR_SPEED_CHANGE_FAILED        (3)
#define STREAM_ERROR_POSITION_CHANGE_FAILED     (4)
#define STREAM_ERROR_BAD_REQUEST                (5)
#define STREAM_ERROR_NOT_IMPLEMENTED            (6)
#define STREAM_ERROR_NO_MEMORY                  (7)
#define STREAM_ERROR_IMP_LIMIT                  (8)
#define STREAM_ERROR_TRANSIENT                  (9)
#define STREAM_ERROR_NO_RESOURCES               (10)
#define STREAM_ERROR_SERVER_ERROR               (11)
#define STREAM_ERROR_SERVER_FAILURE             (12)
#define STREAM_ERROR_BAD_SCALE                  (13)
#define STREAM_ERROR_BAD_START                  (14)
#define STREAM_ERROR_BAD_STOP                   (15)
#define STREAM_ERROR_MPEG_DELIVERY              (16)
#define STREAM_ERROR_UNKNOWN                    (17)

/** various modes defined in JAVA layer within Stream class ***************/
#define STREAM_MODE_PLAY_INITIATED      (0)
#define STREAM_MODE_PAUSED              (1)
#define STREAM_MODE_PLAYING             (2)
#define STREAM_MODE_STOPPED             (3)
#define STREAM_MODE_STOPPED_AT_BEGIN    (4)
#define STREAM_MODE_STOPPED_AT_END      (5)
#define STREAM_MODE_UNKNOWN             (6)
#define STREAM_MODE_REACHED_LIVE        (7)



/********* messages sent to the JAVA for various asynchronous events ******/
/*  NOTE: THESE VALUES SHOULD BE IN SYNCH WITH W:\VMEngine\lib\src\com\nds\core\vod\Session.java */
#define     MSG_SESSION_CREATE_SUCCESS  (1)
#define     MSG_SESSION_CREATE_FAILURE  (2)
#define     MSG_SESSION_DESTROY_SUCCESS (3)
#define     MSG_SESSION_DESTROY_FAILURE (4)
#define     MSG_SESSION_SERVER_STATUS   (5)

/*  NOTE: THESE VALUES SHOULD BE IN SYNCH WITH W:\VMEngine\lib\src\com\nds\core\vod\Stream.java */
#define     MSG_STREAM_SPEED_CHANGED    (1)
#define     MSG_STREAM_POSITION_CHANGED (2)
#define     MSG_STREAM_MODE_CHANGED     (3)
#define     MSG_STREAM_ERROR            (4)
#define     MSG_STREAM_BUFFER_STATUS_CHANGED (5)

#define URL_TYPE_RTSP (1)
#define URL_TYPE_HTTP (2)

/* These defines are mapped to core apiplay.h player codes*/
#define IP_PLAYER_SRM_REQUEST_TIMED_OUT   (0x202)  /*Unavailability of IP player SRM*/
#define IP_PLAYER_SRV_REP_TIMEOUT         (0x303)  /*Error code for player if unable to connect to VOD server*/

#define TSTV_ASSET       (0x04)

/*******************************************************
*            Data structure                           *
*******************************************************/

typedef struct _vod_event_ref
{
    USHORT    event_id;               /* Event ID */
    USHORT    service_id;             /* Service ID */
    USHORT    transport_stream_id;    /* Transport stream ID */
    USHORT    original_network_id;    /* Original network ID */
    NDS_TIME  start_date_time;        /* Event starting date/time */
} VOD_EVENT_REF;

/***********************************************************
* IMPORTANT: These VOD playload structures are heavily depends
* on payload structures defined in apiplay.h. These structures
* are exact replica of the structures defined in apiplay.h.
* So, these structures must be synchronized with apiplay.h.
* If any changes done in apiplay.h vod playload structures,
* we need to change the structures below accordingly.
***********************************************************/

/* Event payloads */
typedef struct vod_pl_player_session_create_success
{
    ULONG        player_handle;     /* Player handle */
    ULONG        session_handle;    /* Session handle */
    const UBYTE *contentLocation;   /* Content location information */
    USHORT       contentLocation_len; /* Length of Content URL info*/
} PL_PLAYER_SESSION_CREATE_SUCCESS;

typedef struct vod_pl_player_session_create_failure
{
    ULONG    player_handle;   /* Player handle */
    ULONG    session_handle; /* Session handle */
    USHORT   error_code; /* Player failure code */
    USHORT   srm_error_code; /* SRM error code */
} PL_PLAYER_SESSION_CREATE_FAILURE;

typedef struct vod_pl_player_session_destroy_success
{
    ULONG    player_handle;   /* Player handle */
    ULONG    session_handle; /* Session handle */
} PL_PLAYER_SESSION_DESTROY_SUCCESS;

typedef struct vod_pl_player_session_destroy_failure
{
    ULONG    player_handle;   /* Player handle */
    ULONG    session_handle; /* Session handle */
    USHORT   error_code;     /* Player Failure Code */
} PL_PLAYER_SESSION_DESTROY_FAILURE;

typedef struct vod_pl_player_play_success
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
} PL_PLAYER_PLAY_SUCCESS;

typedef struct vod_pl_player_play_initiated
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
} PL_PLAYER_PLAY_INITIATED;

typedef struct vod_pl_player_play_failure
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
    USHORT     error_code; /* Player Failure Code*/
} PL_PLAYER_PLAY_FAILURE;

typedef struct vod_pl_player_stop_success
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
} PL_PLAYER_STOP_SUCCESS;

typedef struct vod_pl_player_stop_failure
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
    USHORT   error_code; /* Player Failure Code*/
} PL_PLAYER_STOP_FAILURE;

typedef struct vod_pl_player_set_position_success
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
} PL_PLAYER_SET_POSITION_SUCCESS;

typedef struct vod_pl_player_set_position_failure
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
    ULONG    current_pos    ; /* Current position */
    USHORT   error_code; /* Player Failure Code*/
} PL_PLAYER_SET_POSITION_FAILURE;

typedef struct vod_pl_player_set_speed_success
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
} PL_PLAYER_SET_SPEED_SUCCESS;

typedef struct vod_pl_player_set_speed_failure
{
    ULONG    player_handle; /* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
    USHORT   error_code;   /* Player Failure Code*/
} PL_PLAYER_SET_SPEED_FAILURE;

typedef struct vod_pl_player_stream_status_change
{
    ULONG player_handle;
    ULONG session_handle;
    USHORT stream_status;
} PL_PLAYER_STREAM_STATUS_CHANGE;

typedef enum _server_type
{
    SRM_SERVER,
    VOD_SERVER
}SERVER_TYPE;

/*! \brief   Event payloads for failure on pinging the RTSP server */
typedef struct pl_player_heartbeat_status
{
    ULONG  player_handle; /*!< Identifies Player */
    ULONG  session_handle; /*!< Identifies Session */
    USHORT status_code;   /*!< HeartBeat status Code*/
    SERVER_TYPE server_type; /*!< Can be SRM , Vod server or any other server*/
} PL_PLAYER_HEARTBEAT_STATUS;

/*! \brief   Different demux's buffer status for the network player  */
typedef enum
{
   BUFFER_UNDERFLOW = 0,        /* When demux runs out of buffer during NW playback */
   BUFFER_UNDERFLOW_RECOVERED   /* When again demux has sufficient buffer to playback */

} PLAYER_BUFFER_STATUS;

typedef struct mediashare_pl_player_buffer_status
{
    ULONG                   player_handle;  /* Identifies Player */
    ULONG                   session_handle; /* Identifies Session */
    PLAYER_BUFFER_STATUS    buffer_status;  /* Buffer status such as BUFFER_UNDERFLOW,
                                               BUFFER_UNDERFLOW_RECOVERED etc */
    void                    *reason;        /* To be used in future */
} PL_PLAYER_BUFFER_STATUS;

/* Native definition of the layout of private fields within the Java com.nds.core.vod.Asset
class that we need to access.  Any changes to the Java class will need to be
reflected in this definition. */
typedef struct _JNI_ASSET
{
    jstring     assetID;
    jstring     uri;
	jstring     urlString;
    jstring     title;
    jstring     synopsis;
    jint        duration;
    jint        genre;
    jint        subGenre;
    jint        userNibbles;
    jint        parentalRating;
    jint        eventID;
    jint        serviceID;
    jint        transportStreamID;
    jint        originalNetworkID;
    jint        ndsTime;
    jint        ndsDate;
    jint        sortStringStartIndex;
    jint        sortStringEndIndex;
    jint        episodeNumber;
	jint        urlType;
    jboolean    ppv;

} JNI_ASSET;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ASSET* JNI_ASSET_REF;
#else
typedef jobject JNI_ASSET_REF;
#endif
typedef struct _JNI_TSTV_INFO
{
    jlong windowStartTime;
    jlong windowEndTime;
}JNI_TSTV_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_TSTV_INFO* JNI_TSTV_INFO_REF;
#else
typedef jobject JNI_TSTV_INFO_REF;
#endif
/* To hold the details of the callback object and method for doing callbacks
* related to the session object in java */
typedef struct _session_callback
{
    jobject     object;
    NAT_METHOD    method;

} SESSION_CALLBACK;

/* To hold the details of the callback object and method for doing callbacks
* related to the stream object in java */
typedef struct _stream_callback
{
    jobject     object;
    NAT_METHOD    method;
} STREAM_CALLBACK;

/* this structure holds the details that needs to be held for a session */
typedef  struct _session_object
{
    BOOLEAN             inUse;                  /* to indicate if this object is in use */
    /* obtained from the JAVA session class */
    jobject             sessionObject;          /* the JAVA session object ID */
    jobject             assetObject;            /* asset Object for which this session is created */
    SESSION_CALLBACK    sessionCallback;        /* session callback object & methods */
    STREAM_CALLBACK     streamCallback;         /* stream callback object & methods */


    /* obtained from the MW */
    ULONG               player_handle;          /* Player handle */
    ULONG               session_handle;         /* Session handle */
    const UBYTE         *contentLocation;       /* Content location information */
    USHORT              contentLocation_len;    /* Length of Content URL info */

    /* determined by this module */
    USHORT              streamMode;
    /* speed of current stream */
    USHORT              speed_denominator;
    SHORT               speed_numerator;
} SESSION_OBJECT;

/* the number of sessions that this native can handle at the same time */
#define     MAX_NUM_SESSION_OBJECTS     (2)

/* this is the max TFTP data size that the core can acquire from OIG - so should be safe to get the FECM/AssetID data */
#define     TFTP_BUFFER_SIZE                 (512)

/* reset the slot - should be called each time slot has to be de-alocated */
extern void ResetSlot(USHORT slot_index);

/* Initialise the slot - should be called to initialise the slot with the data passed by the
* applcation during session creatio */
extern void InitializeSlot(USHORT slot_index, NatEnv* env, jobject sessionObject, jobject sessionCallbackObject, jobject assetObj);

/* find a free slot for use with a new session */
extern BOOLEAN  FindFreeSlot(USHORT* slot);

extern void Session_Finalizer(void *env, jobject jthis);

/* finds the slot location of a existing session */
extern BOOLEAN  FindSlotIndexForSessionObject(jobject jthis, USHORT* slot);

/* Util function to expose the URLType to Vod2player.c */

extern void ITV_Vodplayr_set_URLType(int url_type);

/* to add the NIT section to database */
extern STATUS AddNitSectionToDatabase(USHORT transport_stream_id,USHORT service_id,
									  APPMGR_PLAYER_PARAMETER_DELIVERY_INFO delivery_info);

/* to deregister the NIT section that was added to the database*/
extern STATUS UnregisterNITsection(void);

#define VOD_SERVER_URL_LEN       (255)
#define MAX_MAC_ADDRESS_STRING_LENGTH (32)

extern STATUS VOD2IPPlayerEventHandler (ULONG event, void *payload);
extern void ITV_Vodplayr_set_URLType(int url_type);
extern SESSION_OBJECT* ITV_Vodplayr_get_f_sessionObjectDetails(int slot);


/* Native definition of the layout of private fields within the Java com.nds.core.vod.Vod2Asset
class that we need to access.  Any changes to the Java class will need to be
reflected in this definition. */
typedef struct _JNI_VOD2ASSET
{
    jstring     assetID;
    jstring     uri;
	jstring     urlString;
    jstring     title;
    jstring     synopsis;
    jint        duration;
    jint        genre;
    jint        subGenre;
    jint        userNibbles;
    jint        parentalRating;
    jint        eventID;
    jint        serviceID;
    jint        transportStreamID;
    jint        originalNetworkID;
    jint        ndsTime;
    jint        ndsDate;
    jint        sortStringStartIndex;
    jint        sortStringEndIndex;
    jint        episodeNumber;
	jint        urlType;
    jboolean    ppv;
    jbyteArray  FECM;
    jstring     offeringID;
	jstring     serviceName;
    jint        conditionalAccessMode;
    jint        contentType;
    jlong       groupID;

} JNI_VOD2ASSET;
#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_VOD2ASSET_REF;
#else
typedef JNI_VOD2ASSET* JNI_VOD2ASSET_REF;
#endif

typedef struct _JNI_EVENT_REF
{
    jobject  outer_class_ref;
    jint  event_id;
    jint  service_id;
    jint  transport_stream_id;
    jint  original_network_id;
}JNI_EVENT_REF;

/* to conver status returned by player API to a JNI error code */
jint convertStatusToJniErrorCode(STATUS status);

/* structure to store the latest VOD diagnostic related informtion */
typedef struct _VOD_DIAGNOSITC_DATA
{
    ULONG  tuning_freq;  /*refer: APPMGR_PLAYER_PARAMETER_TUNING_INFO in Appmgr.h*/
    ULONG  symbol_rate;  /*refer: APPMGR_PLAYER_PARAMETER_TUNING_INFO in Appmgr.h*/
    UBYTE  modulation;   /*refer: APPMGR_PLAYER_PARAMETER_TUNING_INFO in Appmgr.h*/
    USHORT service_id;   	    /*refer: APPMGR_CB_IPPLAYER_START_PLAY_DATA in Appmgr.h*/
    USHORT transport_stream_id; /*refer: APPMGR_CB_IPPLAYER_START_PLAY_DATA in Appmgr.h*/
} VOD_DIAGNOSITC_DATA;

/*structure gives a groupID and lnkage service URL to desearilise the VOD Service groupID information*/
typedef struct _JNI_VOD_GROUPID_INFO
{
    jstring serviceURL;
    jint   groupID;
	jint   barkerTSID;
}JNI_VOD_GROUPID_INFO;
#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_VOD_GROUPID_INFO_REF;
#else
typedef JNI_VOD_GROUPID_INFO* JNI_VOD_GROUPID_INFO_REF;
#endif

/*****************************************************************************
*
* Function Name : getVODdiagnosticsData().
* Description   : Getter method to expose the following VOD parameters
*                 1. modulation
*                 2. service ID
*                 3. symbol rate
*                 4. transport steram ID
*                 5. tuning frequency
*                 Which were stored during the lastest VOD session
*
* Parameters    : OUT       : VOD_DIAGNOSITC_DATA : generic structure to hold
*                                                   all VOD related diagnostic parameter
* Returns       : void
*
*****************************************************************************/
extern void getVODdiagnosticsData(VOD_DIAGNOSITC_DATA* diagnostics_data);

typedef struct _JNI_IP_SESSION_PARAM
{
    jobject vendorInfo;
    jstring offeringID;
    jstring serviceName;
    jbyteArray FECM;
    jlong groupID;
    jint  conditionalAccessMode;
    jint  contentType;
    jint   vendorType;
    jint playerID;
    jint sessionID;
    jint modeType;
}JNI_IP_SESSION_PARAM;
#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_IP_SESSION_PARAM_REF;
#else
typedef JNI_IP_SESSION_PARAM* JNI_IP_SESSION_PARAM_REF;
#endif

typedef struct _JNI_CABLE_SESSION_PARAM
{
    jobject vendorInfo;
    jstring offeringID;
    jstring serviceName;
    jbyteArray FECM;
    jlong groupID;
    jint  conditionalAccessMode;
    jint  contentType;
    jint   vendorType;
    jint playerID;
    jint sessionID;
    jint modeType;
}JNI_CABLE_SESSION_PARAM;
#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_CABLE_SESSION_PARAM_REF;
#else
typedef JNI_CABLE_SESSION_PARAM* JNI_CABLE_SESSION_PARAM_REF;
#endif

typedef struct _JNI_HTTP_SESSION_PARAM
{
    jstring playStartPosition;
    jint sessionTimeOut;
} JNI_HTTP_SESSION_PARAM;
#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_HTTP_SESSION_PARAM_REF;
#else
typedef JNI_HTTP_SESSION_PARAM* JNI_HTTP_SESSION_PARAM_REF;
#endif

/*JNI Cable delivery informations structure */
typedef struct _JNI_CABLE_DELIVERY_DESCRIPTOR
{
    jlong frequency;             /* Tuning Frequency */
    jlong symbolRate;               /* Symbol Rate */
    jint modulationType;                /* Modulation */
    jint FECInnerRate;                  /* FEC inner */
    jint FECOuterRate;                  /*  FEC outer*/
}JNI_CABLE_DELIVERY_DESCRIPTOR;

#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_CABLE_DELIVERY_DESCRIPTOR_REF;
#else
typedef JNI_CABLE_DELIVERY_DESCRIPTOR* JNI_CABLE_DELIVERY_DESCRIPTOR_REF;
#endif
/*JNI Ip delivery informations structure */
typedef struct _JNI_IP_DELIVERY_DESCRIPTOR
{
    jobject ipDescriptor;
    jint streamType;
    jbyte descriptorType;
}JNI_IP_DELIVERY_DESCRIPTOR;

typedef enum _delivery_descriptor_type
{
    DELIVERY_DESCRIPTOR_TYPE_SATELLITE,
    DELIVERY_DESCRIPTOR_TYPE_CABLE,
    DELIVERY_DESCRIPTOR_TYPE_TERRESTRIAL,
    DELIVERY_DESCRIPTOR_TYPE_IP
}DELIVERY_DESCRIPTOR_TYPE;

/*JNI HarmonicsEventis vendor specific informations structure */
typedef struct _JNI_HARMONIC_EVENTIS_VENDOR_INFO
{
    jobject       cableParam;
    jbyteArray    purchaseToken;
    jlong         smartCardID;
    jlong         STBSerialID;
}JNI_HARMONIC_EVENTIS_VENDOR_INFO;

#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_HARMONIC_EVENTIS_VENDOR_INFO_REF;
#else
typedef JNI_HARMONIC_EVENTIS_VENDOR_INFO* JNI_HARMONIC_EVENTIS_VENDOR_INFO_REF;
#endif
/*JNI TraxisCisco vendor specific informations structure */
typedef struct _JNI_TRAXIS_CISCO_VENDOR_INFO
{
    jobject     cableParam;
    jstring     offeringID;
    jstring    urlString;
	jint	  urlType;
}JNI_TRAXIS_CISCO_VENDOR_INFO;

#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_TRAXIS_CISCO_VENDOR_INFO_REF;
#else
typedef JNI_TRAXIS_CISCO_VENDOR_INFO* JNI_TRAXIS_CISCO_VENDOR_INFO_REF;
#endif
/*JNI TanbergCiscoIP vendor specific informations structure */
typedef struct _JNI_TRABERG_CISCO_IP_VENDOR_INFO
{
    jobject     ipParam;
    jstring     offeringID;
    jstring     serviceName;
}JNI_TRABERG_CISCO_IP_VENDOR_INFO;

#ifdef FEATURE_STANDARD_JNI
typedef jobject JNI_TRABERG_CISCO_IP_VENDOR_INFO_REF;
#else
typedef JNI_TRABERG_CISCO_IP_VENDOR_INFO* JNI_TRABERG_CISCO_IP_VENDOR_INFO_REF;
#endif

/*JNI TanbergCiscoCable vendor specific informations structure */
typedef struct _JNI_TRABERG_CISCO_CABLE_VENDOR_INFO
{
    jobject     cableParam;
    jstring     offeringID;
    jstring     serviceName;
}JNI_TRABERG_CISCO_CABLE_VENDOR_INFO;

typedef enum _SERVER_PING_STATUS
{
    PING_SUCCESS,
    SRM_SERVER_PING_TIMEOUT,
    VOD_SERVER_PING_TIMEOUT,
    UNKNOWN = 0xFF
}SERVER_PING_STATUS;

typedef struct _JNI_SERVER_PING_STATUS
{
    jint  serverType;
    jint  serverStatus;
    jint  errorGroupCode;
}JNI_SERVER_PING_STATUS;
#ifdef FEATURE_STANDARD_JNI
	typedef jobject JNI_TRABERG_CISCO_CABLE_VENDOR_INFO_REF;
	typedef jobject JNI_SERVER_PING_STATUS_REF;
#else
	typedef JNI_TRABERG_CISCO_CABLE_VENDOR_INFO* JNI_TRABERG_CISCO_CABLE_VENDOR_INFO_REF;
	typedef JNI_SERVER_PING_STATUS* JNI_SERVER_PING_STATUS_REF;
#endif

/*JNI Huawei vendor specific informations structure */
typedef struct _JNI_HUAWEI_VENDOR_INFO
{
    jobject cableParam;
    jobject descriptorType;
    jstring heartBeatUrl;           /* Heart Beat URL for ACS server */
    jstring vodServerUrl;           /* VOD Server URL for ACS server */
    jstring sessionID;              /* Tuning Parameter */
    jstring qamIPAddr;              /* QAM IP port address */
    jstring qamIPPortRange;         /* QAM IP Port range */
    jint heartBeatInterval;         /* Heart Beat interval */
    jint networkID;                 /* Network ID in the assetIDRef*/
    jint transportstreamID;         /* transport Stream ID in the assetIDRef*/
    jint serviceID;                 /*Service ID in the assetIDRef*/
    jint eventID;                   /*Event ID in the assetIDRef*/
}JNI_HUAWEI_VENDOR_INFO;


#ifndef FEATURE_STANDARD_JNI
	typedef JNI_HUAWEI_VENDOR_INFO* JNI_HUAWEI_VENDOR_INFO_OBJREF;
#else
	typedef jobject JNI_HUAWEI_VENDOR_INFO_OBJREF;
#endif

/*JNI Seachange vendor specific informations structure */
typedef struct _JNI_SEACHANGE_VENDOR_INFO
{
    jobject deliveryDescriptor;
    jobject descriptorType;
    jstring  vodServerUrl;           /* VOD Server URL for Seachange server */
    jstring  gatewayMACAddress;
    jlong 	 uniqueTokenID;              /* unoque token ID */
    jlong    contentDuration;          /* Content Duration */
}JNI_SEACHANGE_VENDOR_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SEACHANGE_VENDOR_INFO* JNI_SEACHANGE_VENDOR_INFO_OBJREF;
#else
	typedef jobject JNI_SEACHANGE_VENDOR_INFO_OBJREF;
#endif

/*****************************************************************************
* Function Name :   SetActivePlayerType
* Description   :   Function used to set the current active player type.
*                   Player type can be IP / CABLE / HTTP / NONE.
*                   Current player type must be set, on each time a player is
*                   created / destroyed.
*
* Parameters    :   IN - player_type
*
* Returns       :   NONE
*****************************************************************************/
void SetActivePlayerType(_in_ APPMGR_PLAYER_TYPE player_type);

/*****************************************************************************
* Function Name :   GetActivePlayerType
* Description   :   Function used to get the current active player type.
*                   Player type can be IP / CABLE / HTTP.
*
* Parameters    :   NONE
*
* Returns       :   APPMGR_PLAYER_TYPE - Active player type.
*****************************************************************************/
APPMGR_PLAYER_TYPE GetActivePlayerType(void);

#endif /* VOD_H */


