/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           :  rtspmain.h
*  Author              :  Mohammed Nazeel
*  Originated          :  
*
*  Description         : Header file.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/

/* RTSP Message Queue Events */

#ifndef RTSP_MAIN_H
#define RTSP_MAIN_H




/****************************************************************************************
        PAYLOADs
***************************************************************************************/
typedef struct pl_rtsp_play_ex
{
    uint32_t session_handle;
    PLAY_EX play;
}PL_RTSP_PLAY_EX;

typedef struct pl_rtsp_start_play
{
    uint32_t   session_handle;
} PL_RTSP_START_PLAY;

typedef struct pl_rtsp_create_session
{
    uint32_t   session_handle;
} PL_RTSP_CREATE_SESSION;

typedef struct pl_rtsp_destroy_session
{
    uint32_t   session_handle;
    bool forced;
} PL_RTSP_DESTROY_SESSION;

typedef struct pl_rtsp_start_session
{
    uint32_t   session_handle;
} PL_RTSP_START_SESSION;

typedef struct pl_rtsp_stop_session
{
    uint32_t   session_handle;
} PL_RTSP_STOP_SESSION;

typedef struct pl_rtsp_pause
{
    uint32_t   session_handle;
} PL_RTSP_PAUSE;

typedef struct pl_rtsp_resume_play
{
    uint32_t   session_handle;
} PL_RTSP_RESUME_PLAY;

typedef struct pl_rtsp_set_scale
{
    uint32_t   session_handle;
    int32_t scale_num;
    uint32_t scale_denom;
} PL_RTSP_SET_SCALE;

typedef struct pl_rtsp_set_speed
{
    uint32_t   session_handle;
    uint8_t   speed_num;
    uint8_t   speed_denom;
} PL_RTSP_SET_SPEED;

typedef struct pl_rtsp_set_position
{
    uint32_t   session_handle;
    bool   abs_flag;
    uint32_t   position;
    int32_t offset;
} PL_RTSP_SET_POSTION;

typedef struct pl_rtsp_getparameter
{
    uint32_t   session_handle;
    uint8_t param_type;
    void * value;
} PL_RTSP_GETPARAMETER;

typedef struct pl_rtsp_servermessage
{
    int32_t  socket;
} PL_RTSP_SERVERMESSAGE;

typedef struct pl_rtsp_position_update
{
    uint32_t   session_handle;
} PL_RTSP_POSITION_UPDATE;


typedef struct pl_rtsp_window_update
{
    uint32_t   session_handle;
} PL_RTSP_WINDOW_UPDATE;

typedef struct pl_rtsp_timer_expired
{
    uint32_t timer_id;   /* ULive01717772 */
} PL_RTSP_TIMER_EXPIRED;

typedef struct pl_rtsp_client_authorise
{
    uint32_t   session_handle;
} PL_RTSP_CLIENT_AUTHORISE;

typedef struct pl_rtsp_nat_traversal
{
    uint32_t   session_handle;
} PL_RTSP_NAT_TRAVERSAL;

typedef struct rtsp_payload
{
    uint32_t event;
    union
    {
    PL_RTSP_PLAY_EX    play_ex;
    PL_RTSP_START_PLAY start_play;
    PL_RTSP_CREATE_SESSION create_session;
    PL_RTSP_DESTROY_SESSION destroy_session;
    PL_RTSP_START_SESSION start_session;
    PL_RTSP_STOP_SESSION stop_session;
    PL_RTSP_PAUSE pause;
    PL_RTSP_RESUME_PLAY resume_play;
    PL_RTSP_SET_SCALE set_scale;
    PL_RTSP_SET_SPEED set_speed;
    PL_RTSP_SET_POSTION set_position;
    PL_RTSP_GETPARAMETER get_parameter;
    PL_RTSP_SERVERMESSAGE server_message;
    PL_RTSP_POSITION_UPDATE position_update;
    PL_RTSP_WINDOW_UPDATE window_update;
    PL_RTSP_TIMER_EXPIRED timer_exp;
    PL_RTSP_CLIENT_AUTHORISE client_auth;
    PL_RTSP_NAT_TRAVERSAL nat_trav;
    }pld;
} RTSP_PAYLOAD;

void SetSessionTable(uint32_t session_handle);
void ResetSessionTable(uint32_t session_handle);
void RtspResponseCallbackFunction(uint32_t session_handle,uint32_t event,uint16_t status, void * parameter);
bool IsSessionHandleValid(uint32_t session_handle);
uint8_t RtspIsSynch(uint32_t session_handle);
uint16_t RegisterResponseCallback(uint32_t session_handle,RTSP_RESPONSE_CB function_ptr);
void RtspSetSynch(uint32_t session_handle,uint8_t synch);
void RtspWaitOnSemaphore(uint32_t session_handle);
uint16_t RtspGetStatus(uint32_t session_handle);
extern char*Rtsp_GetVersion(void);

#endif /* RTSP_MAIN_H */
