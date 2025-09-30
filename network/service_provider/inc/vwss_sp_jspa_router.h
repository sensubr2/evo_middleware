/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
***********************************************************************
*
* Project Name     : MH_VWS
* Task/Module Name :
* File Name        : vwss_sp_jspa_router.h
* Author           : Maheshwari D
* Description      : Provides JSPA Notification interfaces for JSPA Agent
*
***********************************************************************/

#ifndef VWSS_SP_JSPA_ROUTER_H_
#define VWSS_SP_JSPA_ROUTER_H_



/******************************************************************************
 *  Function Name : SP_JSPA_Router_Init
 *****************************************************************************/
 /*!
 *  \brief          An interface to process JSPA Notification Router Initi.
 *
 *  \param[IN]    None
 *
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            JSPA Agent should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSPA_Router_Init(void);


/******************************************************************************
 *  Function Name : SP_JSPA_CreateEventSource
 *****************************************************************************/
 /*!
 *  \brief         An interface to create an EventSource , this will create a communication channel for event propagation
 *			from the MW to the HTML Application by setting the http response header as "Content-Type: text / event-stream"
 *			and enabling the multipart response header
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
SYSTEM_STATUS SP_JSPA_CreateEventSource(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : SP_JSPA_RegisterEventNotification
 *****************************************************************************/
 /*!
 *  \brief          An interface to register for an event type e.g. presentation status, network status etc. The communication channel
 *			 which was setup using the CreateEventSource API shall be used to post the event notification to the requesting Application
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            EventSource should be created.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSPA_RegisterEventNotification(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : SP_JSPA_UnRegisterEventNotification
 *****************************************************************************/
 /*!
 *  \brief          An interface to un-register for an event type e.g. presentation status, network status etc.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            EventSource creaton and eventRegistration should be done.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSPA_UnRegisterEventNotification(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : SP_JSPA_DeleteEventSource
 *****************************************************************************/
 /*!
 *  \brief          An interface to delete the event source object
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            EventSource creation
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSPA_DeleteEventSource(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : SP_JSPA_ROUTER_PostUnitTestEvent
 *****************************************************************************/
 /*!
 *  \brief          An interface to post unit test notifications
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            EventSource creaton and eventRegistration should be done.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSPA_ROUTER_PostUnitTestEvent(VWSS_SP_REQUEST_PARAMS * request_params);


#endif /* VWSS_SP_JSPA_ROUTER_H_ */

