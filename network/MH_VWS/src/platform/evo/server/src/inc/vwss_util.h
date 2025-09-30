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
*  Project Name        : VWS Server Util
*  Task/Module Name    : VWS Server Util
*  File Name           : vwss_util.c
*  Author              : Shruthi Muralidhara
*  Originated          : 06-Jul-2015
*
*  Description         : This file provides generic utilities required for
*                        VWS Server
*
******************************************************************************/

#ifndef __VWSS_UTIL_H__
#define __VWSS_UTIL_H__

#define DVB_SEPARATOR                   ';'
#define DVB_PREFIX                      "dvb://"
#define DVB_PREFIX_LENGTH               (6)
#define SEPERATOR_TILT                  '~'
#define SEPERATOR_COLON                  ':'
#define PPS_CI_INDICATOR_CHAR           '?'
#define PPS_PROFILE_INDICATOR_CHAR      '$'
#define PPS_TRANS_QUEUE_POS_INDICATOR_CHAR      '#'

#define IS_HEX(in) ((in >= 'a' && in <= 'f') || \
                      (in >= 'A' && in <= 'F') || \
                      (in >= '0' && in <= '9'))

#define MAX_BASE_REQUEST_PATH_LEN       (128) /* Request path length skipping /pps/households/<456>/ */

#define ADD_BOOKING_REQUEST_PATH_STRING                  "bookings"
#define ADD_REMINDER_REQUEST_PATH_STRING                 "reminders"
#define ADD_PDL_BOOKING_REQUEST_PATH_STRING              "pdl"
#define ADD_TRANSCODE_REQUEST_PATH_STRING                "catalog/?/transcodes"
#define CANCEL_BOOKING_REQUEST_PATH_STRING               "catalog/?/management"
#define UPDATE_RECURRENCE_REQUEST_PATH_STRING            "catalog/?/recurrence"
#define UPDATE_KEEP_REQUEST_PATH_STRING                  "catalog/?/keep"
#define UPDATE_LOCK_REQUEST_PATH_STRING                  "catalog/?/lock"
#define UPDATE_LASTVIEWED_REQUEST_PATH_STRING            "catalog/?/viewed/$/lastPosition" /* catalog/<ContentID>/viewed/<UserProfile ID>/lastPosition */
#define UPDATE_LASTPLAY_REQUEST_PATH_STRING              "catalog/?/lastPlay"
#define UPDATE_TRANSCODE_QUEUE_POS_PATH_STRING           "catalog/?/transcodes/$/queuePosition/#"

#define DELETE_RECURRENCE_RECORDINGS_REQUEST_PATH_STRING "catalog/?/recurrence/recordings"
#define DELETE_RECURRENCE_BOOKINGS_REQUEST_PATH_STRING   "catalog/?/recurrence/bookings"
#define DELETE_RECURRENCE_EPISODES_REQUEST_PATH_STRING   "catalog/?/recurrence/episodes"
#define DELETE_CATALOG_REQUEST_PATH_STRING               "catalog/?"
#define DELETE_BOOKMARK_REQUEST_PATH_STRING              "?/bookmarks/?"
#define DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM_REQUEST_PATH_STRING         "catalog/?/transcodes"
#define DELETE_INDIVIDUAL_TRANSCODE_REQUEST_PATH_STRING  "catalog/?/transcodes/$"

/* Added for REF APIs */
#define DELETE_AGG_LIB_BOOKINGS_REQUEST_PATH_STRING                     "bookings/?"
#define POST_AGG_LIB_MANAGE_BOOKINGS_REQUEST_PATH_STRING                "manageBookings"
#define DELETE_AGG_LIB_INDIVIDUAL_TRANSCODE_REQUEST_PATH_STRING         "transcodebookings/$"
#define DELETE_AGG_LIB_STOP_RECORD_REQUEST_PATH_STRING                  "bookings/recordingState/inProgress/?"
#define DELETE_AGG_LIB_STOP_PDL_DOWNLOAD_INPROGRESS_REQUEST_PATH_STRING "bookings/downloadingState/inProgress/?"
#define PAUSE_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING                  "bookings/downloadingState/inProgress/?"
#define RESUME_AGG_LIB_VOD_DOWNLOAD_REQUEST_PATH_STRING                 "bookings/downloadingState/suspended/?"
#define ADD_AGG_LIB_TRANSCODEBOOKINGS_REQUEST_PATH_STRING               "transcodebookings"
#define DELETE_AGG_LIB_REMINDER_REQUEST_PATH_STRING                     "reminders/?"
#define DELETE_RECORDINGS_RETAIN_SEASON_BOOKINGS                        "bookings/?/season"
#define UPDATE_AGG_LIB_TRANSCODE_QUEUE_POS_PATH_STRING                  "transcodebookings/?/queuePosition"
#define DELETE_AGG_LIB_SERIES_TRANSCODE_REQUEST_PATH_STRING             "transcodebookings/?/season"
#define UPDATE_AGG_LIB_BOOKINGS_PROPERTIES_REQUEST_PATH_STRING          "bookings/?"
#define UPDATE_AGG_LIB_REMINDER_REQUEST_PATH_STRING                     "reminders/?"

/* Data to pass as type_ascii for ASCII Control Characters sequence */
#define IS_CTRL_CHAR    (1 << 0)
#define IS_EXT_CHAR     (1 << 1)
#define IS_ALPHA_CHAR   (1 << 2)
#define IS_DIGIT_CHAR   (1 << 3)

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetLocatorFromDVBUrl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get locator from DVB Url .
 *
 *  \param[IN]      dvb_url
 *
 *  \param[OUT]     locator
 *
 *  \return         VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *****************************************************************************/

SYSTEM_STATUS VWSS_UTIL_GetLocatorFromDVBUrl( UBYTE *dvb_url, LOCATOR *locator);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetServiceContentIdentifer
 *****************************************************************************/
 /*!
 *  \brief          An interface to get service content_identifier from DVB Url .
 *
 *  \param[IN]      src_str
 *
 *  \param[OUT]     content_identifier
 *
 *  \return         VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *****************************************************************************/

SYSTEM_STATUS VWSS_UTIL_GetServiceContentIdentifer(const uint8_t *src_str, uint8_t *content_identifier);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetServiceContentIdentifer
 *****************************************************************************/
 /*!
 *  \brief          An interface to get event content_identifier from DVB Url/opaque string .
 *
 *  \param[IN]      src_str
 *
 *  \param[OUT]     content_identifier
 *
 *  \return         VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *****************************************************************************/

SYSTEM_STATUS VWSS_UTIL_GetEventContentIdentifer(const uint8_t *src_str, uint8_t *content_identifier);

/******************************************************************************
 *  Function Name : VWSS_UTIL__GetValidDeviceID
 *****************************************************************************/
 /*!
 *  \brief          An interface to validate and copy house device id
 *
 *  \param[IN]      src - string which contains device id
 *
 *  \param[OUT]     dest - to store device id
 *
 *  \return         VWSS_API_STATUS_OK/VWSS_API_STATUS_INVALID_PARAMETER/VWSS_API_STATUS_MANDATORY_PARAM_MISSING.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetValidDeviceID(UBYTE *src, UBYTE *dest);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetTokenUsingIndicator
 *****************************************************************************/
 /*!
 *  \brief  Will fetch the token from PPS Query (Can be used to retrieve content identifier)
 *
 *  \param[IN] path to fetch token
 *
 *  \param[IN] indicator to identify the token location in the URI
 *
 * \param[OUT] *token to store the token fetched from the given PPS Query
 *
 * \return VWSS_API_STATUS_OK
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetTokenUsingIndicator(uint8_t *path,uint8_t *ref,char indicator,uint8_t *token);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetDeviceId
 *****************************************************************************/
 /*!
 *  \brief  Util to get cached device id
 *
 *  \param[OUT] *device_id to store cached device id
 *
 * \return VWSS_API_STATUS_OK
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetDeviceId( UBYTE* device_id );

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetPlaySessionURL
 *****************************************************************************/
 /*!
 *  \brief  Util to Play Session URL
 *
 *  \param[OUT] *play_session_url
 *
 *  \param[IN] *content_identifier_prefix
 *
 *  \param[IN] *content_identifier
 *
 * \return VWSS_API_STATUS_OK
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetPlaySessionURL(UBYTE *play_session_url, UBYTE *content_identifier_prefix,
                                                    UBYTE *content_identifier);

/*****************************************************************************
 *  Function Name : VWSS_UTIL_UnescapeString
 *****************************************************************************/
 /*!
 *  \brief removing unescaped strings(spl characters) from url
 * example
 * [Input]              %20%QUERY_PARAMS%20%
 * [Output]            "QUERY_PARAMS"
 * \param[IN]url: string contains unescaped strings
 * \param[IN]length: length of url
 * \return removed string
 *
 *****************************************************************************/
UBYTE* VWSS_UTIL_UnescapeString(UBYTE *url, USHORT *length);

/******************************************************************************
 *  Function Name : VWS_UTIL_AsciiCCStrip
 *****************************************************************************
*!
 *  \brief          An interface to process check string passed and
 *                  remove ASCII control characters.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *
*****************************************************************************/
SYSTEM_STATUS VWS_UTIL_AsciiCCStrip(const uint8_t *string, uint8_t type_ascii);

#endif /* __VWSS_UTIL_H__ */

