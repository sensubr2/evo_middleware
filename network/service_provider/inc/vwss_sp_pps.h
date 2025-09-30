/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Personal Planner Serivce
*  Task/Module Name    : SP PPS
*  File Name           : dpa_json_pps.h
*  Author              : Vamsi U
*  Originated          : 29-Oct-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the PPM module
*
******************************************************************************/
#ifndef __VWSS_SP_PPS_H__
#define __VWSS_SP_PPS_H__

#include "vwss_sp.h"

/*!
 *  @ingroup VWSS PPS service provider constants
 *  @{
 */

#define DVB_PREFIX                  "dvb://"

#define MAX_NO_OF_PPM_PARAMETERS    (30)
#define MAX_HTTP_RESP_PAYLOAD_LEN       (256)
#define MAX_HTTP_RESP_ADD_HEADER_LEN    (256)
#define MAX_PAYLOAD_INFO_LEN            (256)
#define PATH_KEYWORD_LENGTH         (32)
#define HOUSEHOLD_ID_LENGTH         (32)
#define PROFILE_ID_LENGTH           (32)
#define TIME_FORMAT_LENGTH          (32)
#define SERVICE_NAME_LENGTH         (64)
#define MAX_DB_QUERY_LENGTH         (512)
#define DVB_OR_CONTENT_REF_LENGTH   (32)
#define RECURRENCE_LENGTH           (32)

#define PPS_REQ_PATH_HOUSEHOLDS        "households"
#define PPS_REQ_PATH_BOOKINGS          "bookings"
#define PPS_REQ_PATH_REMINDERS          "reminders"
#define PPS_REQ_PATH_KEEP               "keep"
#define PPS_REQ_PATH_LOCK               "lock"
#define PPS_REQ_PATH_MANAGEMENT         "management"
#define PPS_REQ_PATH_LAST_POSITION      "lastPosition"
#define PPS_REQ_PATH_LAST_PLAY          "lastPlay"
#define PPS_REQ_PATH_RECURRENCE         "recurrence"
#define PPS_REQ_PATH_EPISODES           "episodes"
#define PPS_REQ_PATH_RECORDINGS         "recordings"
#define PPS_REQ_PATH_PDL                "pdl"
#define PPS_REQ_PVRS_INFO               "catalog/pvrs"
#define PPS_REQ_PVR_INFO_WITH_DEVICE_ID "catalog/pvr/?"

#define PPS_REQ_PAYLOAD_MEDIA           "media"
#define PPS_REQ_PAYLOAD_URI             "uri"

#define PPS_REQ_QUERY_AUDIO_LANGUAGES   "audioLanguages"

#define PPS_OPERATION_STOP          "stop"
#define PPS_OPERATION_PAUSE         "pause"
#define PPS_OPERATION_CONTINUE      "continue"

#define JSON_FIELD_URI                  "uri"
#define JSON_FIELD_PPS_DEVICE_ID        "deviceId"
#define JSON_FIELD_FREE_DISK_SPACE      "freeDiskSpace"
#define JSON_FIELD_TOTAL_DISK_SPACE     "totalDiskSpace"
#define JSON_FIELD_BOOKED_DISK_SPACE    "futureUsedDiskSpace"
#define JSON_FIELD_PPS_REQUIRE_SYNC     "requiresSynchronization"
#define JSON_FIELD_PPS_IS_SYNC          "isSynchronized"
#define JSON_FIELD_PPS_LAST_SYNC        "lastSynchronization"
#define JSON_FIELD_INSTANCE_ID          "instanceId"
#define JSON_FIELD_KEY_FILE_URL         "keyfileUrl"
#define JSON_FIELD_FILE_SIZE            "fileSize"
#define JSON_FIELD_TITLE                "title"
#define JSON_FIELD_SYNOPSIS             "synopsis"
#define JSON_FIELD_DURATION             "duration"
#define JSON_FIELD_ASSET_ID             "physicalContentId"

#define PPS_LANGUAGE_COUNT      (10)

#define RESOLVE_STRING(x)    #x
#define GET_STRING_FROM_INTEGER(x)  RESOLVE_STRING(x)


#define CHECK_REQUEST_PARAMS(request_params) \
        request_params == NULL || request_params->response_callback == NULL|| \
        request_params->path == NULL || request_params->method == NULL

/*! @} */

/*!
 *  \brief Request type for PPS service provider
 */

typedef enum _SP_PPM_REQUEST_TYPE_
{
    SP_PPM_REQ_TYPE_INVALID,

    SP_PPM_REQ_TYPE_BOOKING,
    SP_PPM_REQ_TYPE_REMINDER,
    SP_PPM_REQ_TYPE_PDL,
    SP_PPM_REQ_TYPE_CTLG_KEEP,
    SP_PPM_REQ_TYPE_CTLG_LOCK,
    SP_PPM_REQ_TYPE_CTLG_MANAGEMENT,
    SP_PPM_REQ_TYPE_CTLG_VWD_LASTPOSITION,
    SP_PPM_REQ_TYPE_CTLG_VWD_LASTPLAY,
    SP_PPM_REQ_TYPE_ADD_LISTS,
    SP_PPM_REQ_TYPE_DELETE,
    SP_PPM_REQ_TYPE_POST_RECURRENCE,
    SP_PPM_REQ_TYPE_DELETE_RECURRENCE,
    SP_PPM_REQ_TYPE_DELETE_RECURRENCE_EPISODES,
    SP_PPM_REQ_TYPE_DELETE_RECURRENCE_BOOKINGS,
    SP_PPM_REQ_TYPE_DELETE_RECURRENCE_RECORDINGS,
/* ENABLE_RCE_SUPPORT */
    SP_PPM_REQ_TYPE_ADD_BOOKMARK,
    SP_PPM_REQ_TYPE_REMOVE_BOOKMARK,
/* ENABLE_RCE_SUPPORT */
    SP_PPM_REQ_TYPE_GET_ALL_PVR_DISK_INFO,
    SP_PPM_REQ_TYPE_GET_DISK_INFO,
    SP_PPM_REQ_TYPE_PDL_BOOKING,
    SP_PPM_REQ_TYPE_TRANSCODE_BOOKING, /* ENABLE_SYNC_AND_GO */
    SP_PPM_REQ_TYPE_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM,
    SP_PPM_REQ_TYPE_DELETE_TRANSCODE_ITEM,
    SP_PPM_REQ_TYPE_UPDATE_QUEUE_POSITION, /* ENABLE_SYNC_AND_GO */
    SP_PPM_REQ_TYPE_LAST_VALUE
} SP_PPM_REQUEST_TYPE;

/******************************************************************************
 *  Function Name : VWSS_SP_PPS_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to create/update a PPM events
 *
 *  \param[IN]      request_params - the Service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \param[OUT]     status
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            PPM should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_PPS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

#endif /* __VWSS_SP_PPS_H__ */

