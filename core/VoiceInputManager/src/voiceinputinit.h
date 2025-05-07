/*
    Copyright (c) Synamedia Limited

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _VOICEINPUTINIT_H_
#define _VOICEINPUTINIT_H_

#include "voiceinputmanager.h"

#define VIM_DISPATCHER_TASK_PRIORITY        232
#define VIM_DISPATCHER_TASK_STACK_SIZE      (16*1024)
#define VIM_DISPATCHER_QUEUE_SIZE  8

#define VIM_MAX_CLIENT 1

/* Events defined for Dispatcher Task*/
typedef enum _VIM_DISPATCHER_EVENT
{
    VIM_DISPATCHER_EVENT_START_VIM,
    VIM_DISPATCHER_EVENT_REGISTER_CLIENT,
    VIM_DISPATCHER_EVENT_DEREGISTER_CLIENT,
    VIM_DISPATCHER_EVENT_START_AUDIO,
    VIM_DISPATCHER_EVENT_STOP_AUDIO,
    VIM_DISPATCHER_EVENT_SWITCH_APP_MODE,
    VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE
}VIM_DISPATCHER_EVENT;

/* Data Structure defined for Dispatcher Handler*/
typedef struct _VIM_DispatcherHndler
{
    VIM_DISPATCHER_EVENT event;
    void (*handler)(void *payload);
}VIM_DispatcherHandler;

/*Payload for VIM_DISPATCHER_EVENT_REGISTER_CLIENT*/
typedef struct _VIM_DispatcherRegisterClientPld
{
    USHORT client_id;
}VIM_DispatcherRegisterClientPld;

/*Payload for VIM_DISPATCHER_EVENT_START_AUDIO*/
typedef struct _VIM_DispatcherStartAudioPld
{
    USHORT client_id;
    VIM_SRC_TYPE src_type;
    VIM_AUDIO_FORMAT_TYPE audio_format;
}VIM_DispatcherStartAudioPld;

/*Payload for VIM_DISPATCHER_EVENT_STOP_AUDIO*/
typedef struct _VIM_DispatcherStopAudioPld
{
    USHORT client_id;
    VIM_SRC_TYPE src_type;
}VIM_DispatcherStopAudioPld;

/*Payload for VIM_DISPATCHER_EVENT_SWITCH_APP_MODE*/
typedef struct _VIM_DispatcherSwitchAppModePld
{
    USHORT client_id;
    VIM_SRC_TYPE src_type;
    VIM_APP_MODE app_mode;
}VIM_DispatcherSwitchAppModePld;

/*Payload for VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE*/
typedef struct _VIM_DispatcherPipeStatePld
{
    USHORT client_id;
    VIM_VoiceData_t pipe_state_data;
}VIM_DispatcherPipeStatePld;

/* Data structure defined for Client Handler*/
typedef struct _VIM_ClientHandler
{
    USHORT client_id;
    STATUS (*clientcallbk)(VIM_VoiceData_t* payload);
    VIM_VoiceData_t voice_data[VIM_SRC_TYPE_MAX];
}VIM_ClientHandler;

void VIM_EventHandler(int client_id, void *payload);

#endif /*_VOICEINPUTINIT_H_*/
