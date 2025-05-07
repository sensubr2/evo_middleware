/*
Copyright (c) NDS Limited 2007-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/**
@if STANDALONE_ICD
@mainpage Audience Measurement System 
@par STB Components
- @ref AMS_API
@endif
*/

#ifndef AMS_API_H_
#define AMS_API_H_

#ifdef __cplusplus
extern "C" {
#endif


/** @brief AMS_API   status  */
typedef enum _AMS_API_STATUSES
{
   AMS_API_STATUS_OK,       
   AMS_API_STATUS_FAILURE,
   AMS_API_WRONG_PARAM,
   AMS_API_QUEUE_FULL,
   AMS_API_NOT_INITIALIZED
} AMS_API_STATUS;


/** @brief AMS_API  events sources  */
typedef enum _AMS_API_EVENT_SOURCES
{
   AMS_API_EVENT_SOURCE_UNDEF,  /*!< @brief The enum undefined value. */
   AMS_API_EVENT_SOURCE_MIDDLEWARE,
   AMS_API_EVENT_SOURCE_APPLICATION,
   AMS_API_EVENT_SOURCE_VERIFIER,
   AMS_API_EVENT_SOURCE_PVR,
   AMS_API_EVENT_SOURCE_HEADEND,
   AMS_API_EVENT_SOURCE_LAST    /*!< @brief enum last value */
} AMS_API_EVENT_SOURCE;


/** @brief AMS_API  events types  */
typedef enum _AMS_API_EVENTS
{
	AMS_API_EVENT_UNDEF,  /*!< @brief The enum undefined value. */

	/* Middleware - Live events */
	AMS_API_EVENT_POWER_UP,
	AMS_API_EVENT_PROGRAM_ON,
	AMS_API_EVENT_PROGRAM_OFF,
	AMS_API_EVENT_LIVE_OFF,
	AMS_API_EVENT_STANDBY_IN,
	AMS_API_EVENT_STANDBY_OUT,

	/* Middleware -Stream events */
	AMS_API_EVENT_STREAM_ON,
	AMS_API_EVENT_STREAM_RUNNING,
	AMS_API_EVENT_STREAM_WAITING,
	AMS_API_EVENT_STREAM_OFF,
	
	/* Middleware -STB  events */
	AMS_API_EVENT_SIGNAL_LOSS,
	AMS_API_EVENT_SIGNAL_LOCK,
	
	/*Middleware -interactive Application events */
	AMS_API_EVENT_APP_START,
	AMS_API_EVENT_APP_END,
	AMS_API_EVENT_APP_DATA,
	
	/* PVR - Playback events */
	AMS_API_EVENT_PLAY_OPEN,
	AMS_API_EVENT_OFFSET,
	AMS_API_EVENT_SPEED,
	AMS_API_EVENT_END_OF_FILE,
	AMS_API_EVENT_PLAY_OFF,
		
	/* PVR- DVR  events */
	AMS_API_EVENT_RECORDING,
	AMS_API_EVENT_DELETION,
		
	/* Headend events */
	AMS_API_EVENT_IMMEDIATE_CALLBACK,
		
	AMS_EVENT_LAST  /*!< @brief enum last value */
} AMS_API_EVENT;

/*===========================================================================*/
/** @brief 	Initialize the AMS task
	@param[in] task_priority  	task priority  determined by the middleware
	
	@retval one of the following values:
	@retval AMS_STATUS_OK            if  the initialization was done successfully, or
	@retval AMS_STATUS_FAILURE  if the initialization failed.
*/
AMS_API_STATUS AMS_Init(unsigned char task_priority); 

/*===========================================================================*/

/*===========================================================================*/
/** @brief 	callback function to send events to the AMS
	@param[in] event_source  	type of reporting component
	@param[in] ams_event                name of the event
	@param[in] event_length          length of event payload
	@param[in] event_payload       event data -  the structure if payload is according to the event_type
	
	@retval one of the following values:
	@retval AMS_STATUS_OK               if completed successfully, or
	@retval AMS_STATUS_FAILURE    if general failure ,or.
	@retval AMS_WRONG_PARAM        if event parameter error, or
	@retval AMS_QUEUE_FULL              if the event queue is full and the event will not be logged, or
	@retval AMS_NOT_INITIALIZED  if the AMS Engine has not been initialized
*/
AMS_API_STATUS AMS_Event(AMS_API_EVENT_SOURCE  event_source,
					     AMS_API_EVENT         ams_event,
                         unsigned char         event_length,
	                     unsigned char         *event_payload);	

/*===========================================================================*/


#ifdef __cplusplus
}
#endif
/** @}
  * End of AMS_API group 
*/
#endif
