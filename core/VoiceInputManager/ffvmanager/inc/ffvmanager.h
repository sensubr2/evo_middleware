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

#ifndef _FFVMANAGER_H_
#define _FFVMANAGER_H_

/*! \mainpage
 * \section intro_sec Introduction
 *  Far Field Manager Manager Interface
 *
 * This Document contains the interfaces of ffv Manager component.
 * These interfaces are designed to provide ffv services to applications.\n
 * This document is to help the ffv manager component developers and the application
 * framework developers.
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 *
 */


/*! \file ffvmanager.h
 *  \brief FFV Manager Component Interface
 *
 * This file contains the interfaces to develop ffv manager.
 * These interfaces are designed to abstract evolution middleware from the underlying
 * FFV drivers and their dependent components to support ffv.\n
 * This document is to help the FFV manager component developers and the middleware
 * developers.
 * The interfaces are sub categorised into
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 */

#define FFVM_AUDIO_PIPE_NAME_LENGTH 20
#define FFVM_INVALID_CLIENT_ID 0XFFFF


 /*!
 * FFVM supported Audio source types
 * This data structure is defined according to VIM_AUDIO_FORMAT_TYPE
 */
 typedef enum ffvm_audio_format_type
 {
     FFVM_AUDIO_FORMAT_TYPE_PCM_16KHz,
     FFVM_AUDIO_FORMAT_TYPE_PCM_32KHz,
     FFVM_AUDIO_FORMAT_TYPE_PCM_48KHz,
     FFVM_AUDIO_FORMAT_TYPE_UNKNOWN
 }FFVM_AUDIO_FORMAT_TYPE;

 /*!
 * FFVM supported audio pipe state
 * This data structure is defined according to VIM_AUDIO_PIPE_STATE
 */
 typedef enum ffvm_audio_pipe_state
 {
     FFVM_AUDIO_PIPE_STATE_NOT_AVAILABLE,
     FFVM_AUDIO_PIPE_STATE_AVAILABLE,
     FFVM_AUDIO_PIPE_STATE_PUMPING,
     FFVM_AUDIO_PIPE_STATE_PAUSED
 }FFVM_AUDIO_PIPE_STATE;

 /*!
 * FFVM APP mode defined in this data structure.
 * The data structure is defined acording to VIM_APP_MODE
 * If VIM_APP_MODE is redefined FFVM_APP_MODE also need to be changed, 
 */
typedef enum ffvm_app_mode
{
    FFVM_APP_MODE_CDI,
    FFVM_APP_MODE_OTT,
    FFVM_APP_MODE_UNKNOWN
}FFVM_APP_MODE;

 /*!
 * FFVM data pipe state event payload
 */
 typedef struct ffvm_pipe_event_payload_t
 {
    USHORT client_id;
    FFVM_AUDIO_PIPE_STATE pipe_state;
    char audio_pipe_name[FFVM_AUDIO_PIPE_NAME_LENGTH];
 }FFVM_Pipe_Event_Payload_t;

 typedef void (*NotificationEventhandler) (int clientid, void* payload);


 /*!
 * \brief  This interface is to initialise the ffv manager component and related audio/echo helpers
 *
 * As part of this the ffv manager shall initialise it's internal data structures.\n
 * Once the interface returns, Middleware can make any other manager interface
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 *
 */

/* FIXME if the fd has to be shared to vim, then the init return value might change. Else a 
new api call may be needed*/
STATUS FFVM_Initialise(void);

 /*!
 * \brief  This interface is to terminate the FFV manager.
 *
 * As part of this the ffv manager shall freeup all the resources.\n
 * FFV manager shall kill all the threads it has created.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Terminate(void);

/*!
 * \brief  This interface is to make calls to start(xaudio,xecho,...)
 * *
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Start(NotificationEventhandler clbk);

/*!
 * \brief  This interface is to make calls to start(xaudio,xecho,...)
 * *
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Register_Client(USHORT client_id);
/*!
 * \brief  This interface is to make calls to necessary components(xaudio,xecho,shim,...)
 *to start the audio reception
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Start_Audio(USHORT client_id, FFVM_AUDIO_FORMAT_TYPE ffvm_audio_src_type);

/*!
 * \brief  This interface is to make calls to necessary components(xaudio,xecho,shim,...)
 * to stop the audio reception
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Stop_Audio(USHORT client_id);

/*!
 * \brief  This interface is to make calls to necessary components(xecho and shim)
 * to switch the app mode from cdi to ott and vice versa
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS FFVM_Switch_App_Mode(FFVM_APP_MODE req_app_mode);


#endif /*!_FFVMANAGER_H_*/

