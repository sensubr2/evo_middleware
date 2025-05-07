/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _HNSM_SRV_PLAY_SESSION_H_
#define _HNSM_SRV_PLAY_SESSION_H_

#define MAX_LANG_LEN                                        (3)
#define MAX_AUDIO_LANGUAGES                                     (20)
#define MAX_SUBTITLE_LANGUAGES                                     (20)
#define PLAY_SESSIONS_GET_RESP_MAX_LANG_ARRAY_LENGTH      (MAX_AUDIO_LANGUAGES*MAX_LANG_LEN)/* Here 3 is langauge size and MAX LANG in PMT is 20*/
#define HNSM_INVALID_PLAY_POSITION (0x7FFFFFFF) /* CD APP passes 0x7FFFFFFF play position for Audio & Subtitle language changes */


typedef struct _HNSM_PLAY_SESSION_GET_AUD_RESPONSE
{
    UBYTE audio_langs[PLAY_SESSIONS_GET_RESP_MAX_LANG_ARRAY_LENGTH];
    UBYTE no_of_aud_lang;
}HNSM_PLAY_SESSION_GET_AUD_RESPONSE;

typedef struct _HNSM_PLAY_POSITION_INFO
{
    BOOLEAN is_valid_play_position;
    LONG play_position;
}HNSM_PLAY_POSITION_INFO;

typedef struct _HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE
{
    UBYTE subt_langs[PLAY_SESSIONS_GET_RESP_MAX_LANG_ARRAY_LENGTH];
    UBYTE no_of_subt_lang;
}HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE;

typedef struct _HNSMS_PLAY_SESSION_RESPONSE
{
    HNSMS_SESSION_HANDLE hnsm_ssn_handle;
    LONG keep_alive_rate;
    LONG start_play_position;
    SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS param;
    HNSM_PLAY_SESSION_GET_AUD_RESPONSE get_audio_response;
    HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE get_subt_response;
} HNSMS_PLAY_SESSION_RESPONSE;


/**************************************************************************************
 *   Function: HNSMS_CreatePlaySession
 *
 *   Description: This function to create play session.
 *
 *   Returns:
 *     HNSMS_PLAY_SESSION_RESPONSE* if success else NULL
 *
 *   Parameters:
 *      SP_REF_DEVICES_CONTEXT *ctx
 *
 ***************************************************************************************/
HNSM_STATUS HNSMS_CreatePlaySession(SP_REF_DEVICES_CONTEXT *ctx, UBYTE* client_ip, HNSMS_PLAY_SESSION_RESPONSE* play_session_resp);


/**************************************************************************************
 *   Function: HNSMS_DeletePlaySession
 *
 *   Description: This function to delete play session.
 *
 *   Returns:
 *     HNSM_STATUS_SUCCESS if success else HNSM_STATUS_ERROR
 *
 *   Parameters:
 *      HNSMS_SESSION_HANDLE play_ssn_handle
 *
 ***************************************************************************************/
HNSM_STATUS HNSMS_DeletePlaySession(SP_REF_DEVICES_CONTEXT *ctx, UBYTE* client_ip);


/**************************************************************************************
 *   Function: HNSMS_DeletePlaySessionByHNSMSessionHandle
 *
 *   Description: This function to delete play session by HNSM Session Handle.
 *
 *   Returns:
 *     HNSM_STATUS_SUCCESS if success else HNSM_STATUS_ERROR
 *
 *   Parameters:
 *      HNSMS_SESSION_HANDLE hnsm_ssn_handle
 *
 ***************************************************************************************/
HNSM_STATUS HNSMS_DeletePlaySessionByHNSMSessionHandle(HNSMS_SESSION_HANDLE hnsm_ssn_handle);


HNSM_STATUS HNSMS_KeepAlivePlaySession(HNSMS_SESSION_HANDLE play_ssn_handle, UBYTE* client_ip);

HNSM_STATUS HNSMS_GetPlaySessionBySessionHandle(
                                            HNSMS_SESSION_HANDLE play_session_handle,
                                            UBYTE* client_ip,
                                            HNSMS_PLAY_SESSION_RESPONSE *  play_session_resp);


#endif /*_HNSM_SRV_SESSION_H_*/

