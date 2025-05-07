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

#ifndef _VIMMANAGER_H_
#define _VIMMANAGER_H_

/*! \mainpage
 * \section intro_sec Introduction
 *  Voice Input Manager Manager Interface
 *
 * This Document contains the interfaces of voice input Manager component.
 * These interfaces are designed to provide voice input services to applications.\n
 * This document is to help the voice input manager component developers and the application
 * framework developers.
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 *
 */


/*! \file voiceinputmanager.h
 *  \brief voice input Manager Component Interface
 *
 * This file contains the interfaces to develop voice input manager.
 * These interfaces are designed to abstract evolution middleware from the underlying
 * voice input drivers and their dependent components to support voice.\n
 * This document is to help the vim component developers and the middleware
 * developers.
 * The interfaces are sub categorised into
 * \attention All the interfaces are \b syncronous unless otherwise specified as \b asyncronous.
 */

/*!
* Voice input manager Pipe Name Length.
* Voice data shall be available in that Pipe
*/
#define VIM_AUDIO_PIPE_NAME_LENGTH 20

/*!
* Voice input manager Invalid Client ID defination.
*/
#define VIM_INVALID_CLIENT_ID 0XFFFF

/*!
* Voice input manager supported Voice source types.
*/
typedef enum vim_src_type
{
    VIM_SRC_TYPE_MIC,
    VIM_SRC_TYPE_BT,
    VIM_SRC_TYPE_RF4CE,
    VIM_SRC_TYPE_MAX
}VIM_SRC_TYPE;

/*!
* Voice input manager supported Audio format types
*/
typedef enum vim_audio_format_type
{
    VIM_AUDIO_FORMAT_TYPE_PCM_16KHz,
    VIM_AUDIO_FORMAT_TYPE_PCM_32KHz,
    VIM_AUDIO_FORMAT_TYPE_PCM_48KHz,
    VIM_AUDIO_FORMAT_TYPE_UNKNOWN
}VIM_AUDIO_FORMAT_TYPE;

/*!
* VIM Data Pumping state of the PIPE
* These are VIM events shalle be supported to Client
*/
typedef enum vim_audio_pipe_state
{
    VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE,
    VIM_AUDIO_PIPE_STATE_AVAILABLE,
    VIM_AUDIO_PIPE_STATE_PUMPING,
    VIM_AUDIO_PIPE_STATE_PAUSED
}VIM_AUDIO_PIPE_STATE;

/*!
* VIM APP mode defined in this data structure.
* If the VIM_SRC_TYPE is VIM_SRC_TYPE_MIC, vim should
* configre underlying components according to app mode.
*/
typedef enum vim_app_mode
{
    VIM_APP_MODE_CDI,
    VIM_APP_MODE_OTT,
    VIM_APP_MODE_UNKNOWN
}VIM_APP_MODE;

/* !
* Data Structure defined for Voice Data and this shall be the payload
* of client notification callback
* Voice Data shall be avaialble on respective PIPE based on src type;
*/
typedef struct vim_voicedata_t
{
    VIM_SRC_TYPE src_type;
    VIM_AUDIO_PIPE_STATE pipe_state;
    VIM_APP_MODE vim_mode;
    char audio_pipe_name[VIM_AUDIO_PIPE_NAME_LENGTH];
}VIM_VoiceData_t;

/* !
* Notification event handler defined for VIM Client
*/
typedef STATUS (*VIM_notification_event_handler)(VIM_VoiceData_t* payload);


 /*!
 * \brief  This interface is to initialise the Voice input manager component.
 *
 * As part of this the voice input manager shall initialise it's internal data structures.
 * Also, any helper components can be initialized \n
 * It shall create all the threads needed to operate.
 * Once the interface returns, Middleware can make any other manager interface
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_Initialise(void);

/*!
 * \brief  This interface is to terminate the Voice Input manager.
 *
 * As part of this the voice input manager shall freeup all the resources.\n
 * voice input manager shall kill all the threads it has created.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_Terminate(void);

 /*!
 * \brief  This interface is to start the Voice input manager component.
 *
 * As part of this the voice input manager shall start helper components 
 * Also, VIM may register dedicated event handlers with respective helper layers\n

 * If Start is successful, VIM may recieve event notification form below helper layars
 * external a
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_Start(void);


/* FIXME register client return value may change depending upon how we will monitor the fd.
                new API call may be added or register client itself can share the fd that is opened to monitor
                */

/*!
 * \brief  This interface is to register client(s) the Voice Input manager which is/are interested
 *            to get the voice from VIM_SRC_TYPE.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_RegisterClient(USHORT *client_id, VIM_notification_event_handler client_callback_fn);

/*!
 * \brief  This interface is to De-register client(s) the Voice Input manager which is/are interested
 *            to get the voice from VIM_SRC_TYPE.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_DeRegisterClient(USHORT client_id);

/*!
 * \brief  This interface is to configure underlying components to start reception of audio
 *            from VIM_SRC_TYPE.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
STATUS VIM_StartAudio(USHORT client_id,VIM_SRC_TYPE voice_src_type,VIM_AUDIO_FORMAT_TYPE audio_format_type );

/*!
 * \brief  This interface is to configure underlying components to stop reception of audio
 *            from VIM_SRC_TYPE.
 *
 * \return  0 on sucess.\n -1 on failure.
 */

STATUS VIM_StopAudio(USHORT client_id,VIM_SRC_TYPE voice_src_type);

/*!
 * \brief  This interface is to configure the underlying components into CDI mode form OTT mode
 *            and vice versa for VIM_SRC_TYPE.
 *
 * \return  0 on sucess.\n -1 on failure.
 */

STATUS VIM_SwitchAppMode(USHORT client_id,VIM_SRC_TYPE voice_src_type,VIM_APP_MODE req_app_mode);


#endif /*!_VIMMANAGER_H_*/

