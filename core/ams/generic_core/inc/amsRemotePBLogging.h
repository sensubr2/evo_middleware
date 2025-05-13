/*****************************************************************************
*  Copyright (c) 2017 : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Evolution / DBS
*  Task/Module Name    :  AMS Remote Playback logging structure
*  File Name           :  amsRemotePBLogging.h
*  Author              :  Chandra Prakash
*  Originated          :  17-05-2017
*
*  Description         :  AMS remote playback logging related structurs and
*                      :  defines
*                      :
******************************************************************************/

#ifndef AMS_REMOTE_PB_LOGGING_H
#define AMS_REMOTE_PB_LOGGING_H

#ifdef __cplusplus
extern "C" {
#endif


#define AMS_MAX_ASSET_ID_LENGTH       256    /* Size should be same as XCATALOG_XTV_S_ASSET_ID_LEN */
#define AMS_MAX_SERVER_ID_LENGTH      128
#define AMS_REMOTE_SERVER_IDENTIFIER  "RSTB"
#define AMS_LOCAL_SERVER_IDENTIFIER   "LSTB"


/****************************************/
/*      AMS_BOOKING_TYPE                */
/****************************************/
typedef enum _AMS_BOOKING_TYPE_
{
    AMS_BOOKING_TYPE_UNDEF,
    AMS_BOOKING_TYPE_REMINDER,
    AMS_BOOKING_TYPE_RECORD,
    AMS_BOOKING_TYPE_SOFTWARE_DOWNLOAD,
    AMS_BOOKING_TYPE_DOWNLOAD,
    AMS_BOOKING_TYPE_LAST
}AMS_BOOKING_TYPE;

/****************************************/
/*      AMS_BOOKING_BASE_TYPE           */
/****************************************/
typedef enum _AMS_BOOKING_BASE_TYPE_
{
    AMS_BOOKING_BASE_TYPE_UNDEF,
    AMS_BOOKING_BASE_TYPE_TIMER,
    AMS_BOOKING_BASE_TYPE_EPG,
    AMS_BOOKING_BASE_TYPE_DOWNLOAD,
    AMS_BOOKING_BASE_TYPE_AUTOTUNE,
    AMS_BOOKING_BASE_TYPE_LAST
}AMS_BOOKING_BASE_TYPE;

/****************************************/
/*      AMS_BOOKING_SOURCE              */
/****************************************/
typedef enum _AMS_BOOKING_SOURCE_
{
    AMS_BOOKING_SOURCE_UNDEF,
    AMS_BOOKING_SOURCE_USER,
    AMS_BOOKING_SOURCE_REMOTE,
    AMS_BOOKING_SOURCE_BOOKABLE_PROMO,
    AMS_BOOKING_SOURCE_PUSH_SIGNUP,
    AMS_BOOKING_SOURCE_SERIES_SIGNUP,
    AMS_BOOKING_SOURCE_TIME_BASED_SIGNUP,
    AMS_BOOKING_SOURCE_DYNAMIC,
    AMS_BOOKING_SOURCE_LAST
}AMS_BOOKING_SOURCE;

/****************************************/
/*      AMS_BOOKING_SOURCE              */
/****************************************/
typedef struct _AMS_BOOKING_DETAILS_
{
    AMS_BOOKING_TYPE      booking_type;
    AMS_BOOKING_BASE_TYPE base_type;
    AMS_BOOKING_SOURCE    booking_source;
}AMS_BOOKING_DETAILS;

/****************************************/
/*      AMS_RETRIEVAL_SOURCE            */
/****************************************/
typedef enum _AMS_RETRIEVAL_SOURCE_
{
   AMS_RETRIEVAL_SOURCE_UNDEF   = 0U, /*!<  Undefined value         */
   AMS_RETRIEVAL_SOURCE_CMDC    = 1U, /*! retrieval Source CMDC     */
   AMS_RETRIEVAL_SOURCE_HTTP    = 2U, /*! retrieval Source HTTP     */
   AMS_RETRIEVAL_SOURCE_MRDVR   = 3U, /*! retrieval Source MRDVR    */
   AMS_RETRIEVAL_SOURCE_PCDB    = 4U, /*! retrieval Source PCDB     */
   AMS_RETRIEVAL_SOURCE_MHC     = 5U, /*! retrieval Source MHC     */
   AMS_RETRIEVAL_SOURCE_CACHE   = 6U, /*! retrieval Source CACHE    */
   AMS_RETRIEVAL_SOURCE_LAST    = 32U /*!<  Last value              */
}AMS_RETRIEVAL_SOURCE;


/****************************************************/
/*      AMS LOGGING STRUCTURES - Start              */
/****************************************************/

/* Note: Update XPVR_MAX_REMOTE_LOGGING_CONTENT accordingly, if modifying below structures */

typedef struct _AMS_REC_EVENT_DETAILS_ {
    AMS_SERVICE_REF service_ref;
} AMS_REC_EVENT_DETAILS;

typedef struct _AMS_PDL_EVENT_DETAILS_ {
    AMS_UCHAR asset_id_length;
    AMS_UCHAR asset_id[AMS_MAX_ASSET_ID_LENGTH];
} AMS_PDL_EVENT_DETAILS;

/*Logging structure for the MRDVR source*/
typedef struct _AMS_MRDVR_CONTENT_DETAILS_{
    AMS_BOOKING_DETAILS booking_details;
    AMS_UCHAR server_identifier[AMS_MAX_SERVER_ID_LENGTH];
    AMS_ULONG duration_real;
    AMS_ULONG recorded_time;
    union {
        AMS_PDL_EVENT_DETAILS pdl_event;
        AMS_REC_EVENT_DETAILS rec_event;
    } event_details;
} AMS_MRDVR_CONTENT_DETAILS;

/* Logging Structure for AMS */
typedef struct _AMS_REMOTE_CONTENT_LOGGING_DETAILS_ {
    AMS_RETRIEVAL_SOURCE content_source;
    union {
        AMS_MRDVR_CONTENT_DETAILS mrdvr_content_details;
    } details;
} AMS_REMOTE_CONTENT_LOGGING_DETAILS;

/****************************************************/
/*      AMS LOGGING STRUCTURES - End                */
/****************************************************/


#ifdef __cplusplus
}
#endif


#endif /* AMS_REMOTE_PB_LOGGING_H */
