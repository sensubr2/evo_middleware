/*****************************************************************************
*  Copyright (c) 2013  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :
*  File Name           :  apicommon.h
*  Author              :  Karthick R
*  Originated          :  22/12/13
*
*  Description         :  Header file for the API commonly used across modules.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef APICOMMON_HEADER

#define APICOMMON_HEADER

typedef enum _xcon_stop_reason
{
    /* 0xC001 */ XCON_STOP_REASON_RESOURCE_NOT_AVAILABLE =0xC001,   /* Resource not found */
    /* 0xC002 */ XCON_STOP_REASON_INVALID_CARD,                     /* Wrong Card Inserted */
    /* 0xC003 */ XCON_STOP_REASON_CARD_NOT_INSERTED,                /* Card is not inserted */
    /* 0xC004 */ XCON_STOP_REASON_FEATURE_DISABLED,                 /* Feature is disabled */
    /* 0xC005 */ XCON_STOP_REASON_DECODER_NOT_AVAILABLE,            /* Decoder device is not currently available */
    /* 0xC006 */ XCON_STOP_REASON_FILE_ERROR,                       /* File system Error */
    /* 0xC007 */ XCON_STOP_REASON_PROGRAM_FAILED,                   /* Program Error */
    /* 0xC008 */ XCON_STOP_REASON_META_DATA_CORRUPTED,              /* Meta data corrupted */
    /* 0xC009 */ XCON_STOP_REASON_DEVICE_CONFIGURATION_FAILED,      /* Device configuration failed */
    /* 0xC00A */ XCON_STOP_REASON_CONTENT_NOT_AUTHORISED,           /* Content is not authorised */
    /* 0xC00B */ XCON_STOP_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED,
    /* 0xC00C */ XCON_STOP_REASON_DRM_NOT_ENTITLED,
    /* 0xC00D */ XCON_STOP_REASON_DRM_ENTITLEMENT_EXPIRED,
    /* 0xC00E */ XCON_STOP_REASON_DRM_IDENTITY_RENEWAL_FAILED,
    /* 0xC00F */ XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_FAILED,
    /* 0xC010 */ XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT,
    /* 0xC011 */ XCON_STOP_REASON_DRM_PLAYBACK_NOT_ALLOWED,
    /* 0xC012 */ XCON_STOP_REASON_DRM_CONCURRENCY_ERROR,
    /* 0xC013 */ XCON_STOP_REASON_DRM_ACCESS_DENIED,
    /* 0xC014 */ XCON_STOP_REASON_DRM_DOMAIN_RESTRICTED,
    /* 0xC015 */ XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ERROR,
    /* 0xC016 */ XCON_STOP_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME,
    /* 0xC017 */ XCON_STOP_REASON_DRM_SUBLICENSE_MISSING,
    /* 0xC018 */ XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT,
    /* 0xC019 */ XCON_STOP_REASON_NETWORK_CONNECTION_FAILED,        /* Network connection failure */
    /* 0xC01A */ XCON_STOP_REASON_NETWORK_DOWN,                     /* Network Down */
    /* 0xC01B */ XCON_STOP_REASON_RUNTIME_DEVICE_ERROR,             /* Any device runtime failure */
    /* 0xC01C */ XCON_STOP_REASON_CARD_REMOVED,
    /* 0xC01D */ XCON_STOP_REASON_STOPPED_FOR_SCANNING,
    /* 0xC01E */ XCON_STOP_REASON_THERMAL_SHUTDOWN,
    /* 0xC01F */ XCON_STOP_REASON_STOPPED_FOR_SOFTWARE_UPDATE,
    /* 0xC020 */ XCON_STOP_REASON_HDD_DOWN,
    /* 0xC021 */ XCON_STOP_REASON_CA_DESCRAMBLING_NOT_ALLOWED

}XCON_STOP_REASON;


/*! \brief This Enumeration is list of error codes on remote actions */
typedef enum _remote_action_error
{
    REMOTE_ACTION_ERROR_RESOURCE_NOT_AVAILABLE = 0xAC00,
    REMOTE_ACTION_ERROR_INVALID_CARD,                     /* Wrong Card Inserted */
    REMOTE_ACTION_ERROR_CARD_NOT_INSERTED,                /* Card is not inserted */
    REMOTE_ACTION_ERROR_FEATURE_DISABLED,                 /* Feature is disabled */
    REMOTE_ACTION_ERROR_DECODER_NOT_AVAILABLE,            /* Decoder device is not currently available */
    REMOTE_ACTION_ERROR_CONTENT_UNAUTHORIZED,             /* Content is not authorized to stream, currently this error code
                                                                is set to the events which are IPPV and not CA viewed */
    REMOTE_ACTION_ERROR_CONTENT_NOT_FOUND                 /* Content Not found */

}REMOTE_ACTION_ERROR;

#endif /*!APICOMMON_HEADER*/

