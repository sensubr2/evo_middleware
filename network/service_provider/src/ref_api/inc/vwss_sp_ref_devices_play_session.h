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
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF PLAY SESSION
*  File Name           : vwss_sp_ref_play_session.h
*  Author              : Surendra Singh
*  Originated          : 15-July-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the Play Session module
*
******************************************************************************/

#ifndef __VWSS_SP_REF_PLAY_SESSION_H__
#define __VWSS_SP_REF_PLAY_SESSION_H__

#define PLAY_SESSION_URL_SCHEME                         "http://"

#define JSON_REF_PLAY_SESSION_ID                        "id"
#define JSON_REF_PLAY_SESSION_KEEP_ALIVE_RATE           "keepAliveRate"
#define JSON_REF_PLAY_SESSION_START_PLAY_POSITION       "startPlayPosition"
#define JSON_REF_PLAY_SESSION_AUDIO_LANGUAGES           "audioLanguages"
#define JSON_REF_PLAY_SESSION_SUBTITLE_LANGUAGES        "subtitleLanguages"
#define JSON_REF_TRICK_MODES                            "trickModes"
#define JSON_REF_TRICK_MODES_IS_RESTRICTIONED           "restricted"
#define JSON_REF_TRICK_MODES_DISABLED                   "disabledTrickModes"
#define JSON_REF_TRICK_MODE_REWIND                      "rewind"
#define JSON_REF_TRICK_MODE_FAST_FORWARD                "fast-forward"

#define JSON_REF_LINK_SUBTITLE_URL                      "subtitleUrl"
#define JSON_REF_LINK_TEAR_DOWN_URL                     "tearDown"
#define JSON_REF_LINK_KEEPALIVE_URL                     "keepAlive"


#define PLAY_SESSION_LIVE_STREAMING_PLAY_ID_START_INDEX             (6)
#define PLAY_SESSION_RECORDED_CONTENT_STREAMING_PLAY_ID_START_INDEX (10)

#define PLAY_SESSION_MAX_PLAY_SESSION_ID_LENGTH                     (32)
#define PLAY_SESSION_PLAY_URL_LENGTH                                (VWS_MAX_URI_LEN)
#define PLAY_SESSION_SUBTITLE_URL_LENGTH                            (VWS_MAX_URI_LEN)
#define PLAY_SESSION_TEAR_DOWN_URL_LENGTH                           (VWS_MAX_URI_LEN)

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Play_Session_ProcessPlaySessionsPostRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/devices/deviceID/Playsessions/' pattern requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessPlaySessionsPostRequest(SP_REF_DEVICES_CONTEXT *ctx);



/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionKeepAlivePostRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/devices/deviceID/Playsessions/playsessionID/keepalive'requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionKeepAlivePostRequest(SP_REF_DEVICES_CONTEXT *ctx);



/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionGetRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/devices/deviceID/Playsessions/sessionID' pattern requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionGetRequest(SP_REF_DEVICES_CONTEXT *ctx);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionDeleteRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/devices/deviceID/Playsessions/sessionID' pattern requests.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx);

#endif /* __VWSS_SP_REF_PLAY_SESSION_H__ */

