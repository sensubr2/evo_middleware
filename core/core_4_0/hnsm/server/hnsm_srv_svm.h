/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef __HNSM_SRV_HNSM__

#define __HNSM_SRV_HNSM__

#include "httpserver_api.h"

#define MAX_LANG_SIZE_IN_PMT (3 *20 ) /* Here 3 is langauge size and MAX audio in PMT is 20*/

typedef enum HNSMS_SVM_EVENT_TAG
{
    HNSMS_SVM_EVENT_PMT_AQUIRED,
    HNSMS_SVM_EVENT_LICENSE_BLOB_AQUIRED,
    HNSMS_SVM_EVENT_EIT_PF_AQUIRED,
    HNSMS_SVM_EVENT_SIGNAL_STATUS,
    HNSMS_SVM_EVENT_CADRM_STATUS,
    HNSMS_SVM_EVENT_SERVICE_LIST_UPDATE,
    HNSMS_SVM_EVENT_HORIZENTAL_DEVICE_START_REQ,
    HNSMS_SVM_EVENT_AUDIO_SUBTITLE_LANG_UPDATE,
    HNSMS_SVM_EVENT_CADRM_FINGER_PRINT,
    HNSM_SVM_EVENT_PARENTAL_RATING
}HNSMS_SVM_EVENT;

typedef enum _HNSMS_EVENT{

    HNSMS_EVENT_UNDEF = 0,
    HNSMS_SESSION_EVENT_PLAYER,
    HNSMS_SESSION_EVENT_SVM_PMT_UPDATE, /* PMT update for vertical device */
    HNSMS_SESSION_EVENT_SVM_LICENSE_BLOB_UPDATE, /* License update for vertical device */
    HNSMS_SESSION_EVENT_SVM_EIT_PF_UPDATE, /* EITPF update for vertical device */
    HNSMS_SESSION_EVENT_SVM_SIGNAL_STATUS_UPDATE, /* SIGNAL Status update for vertical device */
    HNSMS_SESSION_EVENT_SVM_CADRM_STATUS_UPDATE, /* CADRM Status update for vertical device */
    HNSMS_EVENT_SVM_SERVICE_LIST_UPDATE,
    HNSMS_EVENT_SVM_HORIZENTAL_DEVICE_START_REQ, /* Stream start request for horizontal device */
    HNSMS_EVENT_SVM_AUDIO_SUBTITLE_LANG_UPDATE, /* Audio and subtitle language update*/
    HNSMS_SESSION_EVENT_SVM_CADRM_FINGER_PRINT, /* CADRM Finger print for vertical device */
    HNSMS_SESSION_EVENT_SVM_PARENTAL_RATING, /* Parental Rating for vertical device */
    HNSMS_EVENT_LAST,
}HNSMS_EVENT;


typedef struct {

    CONTEXT_ID context_id;
    ULONG  pmt_size;
    UBYTE *pmt_data;
} HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD;

typedef struct {

    CONTEXT_ID context_id;
    ULONG  license_id_size;
    UBYTE *license_id;
    ULONG  license_blob_size;
    UBYTE *license_blob;
} HNSMS_SVM_SESSION_LICENSE_DATA_UPDATE_PAYLOAD;

typedef struct {

    CONTEXT_ID context_id;
    ULONG  eit_pf_section_zero_size;
    UBYTE *eit_pf_section_zero;
    ULONG  eit_pf_section_one_size;
    UBYTE *eit_pf_section_one;
} HNSMS_SVM_SESSION_EIT_PF_UPDATE_PAYLOAD;

typedef struct {

    CONTEXT_ID context_id;
    HNSM_MGW_STATUS signal_status;
} HNSMS_SVM_SESSION_SIGNAL_STATUS_UPDATE_PAYLOAD;

typedef struct {
    CONTEXT_ID context_id;
    HNSM_CADRM_STATUS ca_drm_status;
}HNSMS_SVM_CADRM_STATUS_UPDATE_PAYLOAD;

typedef struct {
    CONTEXT_ID context_id;
    HNSM_CADRM_FINGER_PRINT ofp_info;
}HNSMS_SVM_CADRM_FINGER_PRINT_PAYLOAD;


typedef struct {
   HNSM_SERVICE_LIST_UPDATE_INFO list_update_info;
} HNSMS_SVM_SERVICE_LIST_UPDATE_PAYLOAD;


typedef struct {
    HTTPSERVER_API_Connection_t http_connection;
    void* cookie;
} HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD;

typedef struct {
    CONTEXT_ID context_id;
    ULONG xcon;
    ULONG component_type;
    UBYTE langauge[MAX_LANG_SIZE_IN_PMT];
    ULONG num_of_lang;
} HNSMS_SVM_AUDIO_SUBTITLE_LANG_UPDATE_PAYLOAD;

typedef struct {
    CONTEXT_ID context_id;
    UBYTE parental_rating;
} HNSMS_SVM_SESSION_PARENTAL_RATING_PAYLOAD;


typedef union HNSMS_SVM_EVENT_PAYLOAD_TAG
{
    HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD           pmt_update;          /*  The payload for new PMT */
    HNSMS_SVM_SESSION_LICENSE_DATA_UPDATE_PAYLOAD  license_data_update; /* The payload for DRM license data */
    HNSMS_SVM_SESSION_EIT_PF_UPDATE_PAYLOAD        eit_pf_update;       /* The payload for EIT_PF data */
    HNSMS_SVM_SESSION_SIGNAL_STATUS_UPDATE_PAYLOAD signal_status_update; /* The payload for Signal status update */
    HNSMS_SVM_SERVICE_LIST_UPDATE_PAYLOAD  serv_list_update; /* The payload for service list update */
    HNSMS_SVM_CADRM_STATUS_UPDATE_PAYLOAD          cadrm_status_update;  /*The Payload for ca drm status*/
    HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD        horizental_device_req;  /*The Payload for ca drm status*/
    HNSMS_SVM_AUDIO_SUBTITLE_LANG_UPDATE_PAYLOAD   audio_subtitle_lang_update; /*The Payload for Audio and sutitle lang status*/
    HNSMS_SVM_CADRM_FINGER_PRINT_PAYLOAD           finger_print_info; /*The Payload for sending finger print to IPC*/
    HNSMS_SVM_SESSION_PARENTAL_RATING_PAYLOAD      pr_update;           /* The Payload for Parental Rating*/
} HNSMS_SVM_EVENT_PAYLOAD;

/*  The Session session event notification data. */
typedef struct HNSMS_SVM_EVENT_NOTIFY_TAG
{
    HNSMS_SVM_EVENT         event;                                /*!<  The event type */
    HNSMS_SVM_EVENT_PAYLOAD payload;                      /*!<  The event payload data */
} HNSMS_SVM_EVENT_NOTIFY;

/*  The HNSMS session event payload. */
typedef union _HNSMS_EVENT_PAYLOAD
{
     HNSMS_SVM_EVENT_PAYLOAD          svm_event;
} HNSMS_EVENT_PAYLOAD;

typedef struct _HNSMS_EVENT_NOTIFY
{
    HNSMS_EVENT event;
    HNSMS_EVENT_PAYLOAD payload;
}HNSMS_EVENT_NOTIFY;

STATUS HNSMS_SVMNotifications( HNSMS_SVM_EVENT_NOTIFY *notification);

#endif

