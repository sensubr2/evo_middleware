/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 *******************************************************************************
 *
 *  Project Name         : User Profile Manager
 *  Task/Module Name     : User Profile Manager
 *  File Name            : upm.h
 *  Author               : Devendhiran Subbaiah
 *  Originated           : 
 *
 *  Description          : AppEngine header file for user profile management.
 *
 ******************************************************************************/

#ifndef _UPM_H_
#define _UPM_H_

/************************************ Macros *********************************/
#define UPM_SINGLE_PROPERTY     (1)

/**************************** Functions Declaration **************************/

/******************************************************************************
 *
 * Function Name :   ENGAPIUPMSendPropertyRequest
 * Description   :   Function to send the property request to UPM server
 *                   provided by application.
 * Parameters    :   DUPM_API_PROPERTY_REQUEST *request_info
 *                   DUPM_API_HANDLE *request_handle
 *
 * Returns       :   DUPM_API_STATUS -
 *                      DUPM_API_STATUS_OK/DUPM_API_STATUS_PARTIAL
 *                          if request sent is SYNC and success.
 *                      DUPM_API_STATUS_ASYNCH if request sent is ASYNC.
 *                      others if request sent is failed.
 *
 *****************************************************************************/
DUPM_API_STATUS ENGAPIUPMSendPropertyRequest(
        _in_out_ DUPM_API_PROPERTY_REQUEST *request_info,
        _out_ DUPM_API_HANDLE *request_handle);

/******************************************************************************
 *
 * Function Name :   ENGAPIUPMRegisterResponseListener
 * Description   :   Function to register for the response callback.
 * Parameters    :   DUPM_API_ResponseListenerCb handler - listener method.
 *
 * Returns       :   None
 *
 *****************************************************************************/
void ENGAPIUPMRegisterResponseListener(_in_ DUPM_API_ResponseListenerCb handler);

/******************************************************************************
 *
 * Function Name :   ENGAPIUPMRegisterPropertyChangeHandler
 * Description   :   Function to register for the property change callback.
 * Parameters    :   DUPM_API_PropertyListenerCb handler - listener method.
 *
 * Returns       :   None
 *
 *****************************************************************************/
void ENGAPIUPMRegisterPropertyChangeHandler(
        _in_ DUPM_API_PropertyListenerCb handler);

/******************************************************************************
 *
 * Function Name :   ENGAPIUPMFreePropertyInfo
 * Description   :   Function to free up memory allocated for property info.
 * Parameters    :   _in_out_ DUPM_API_PROPERTY_INFO *property_info
 *                   _in_ USHORT num_property
 *
 * Returns       :   None
 *
 *****************************************************************************/
void ENGAPIUPMFreePropertyInfo(_in_out_ DUPM_API_PROPERTY_INFO *property_info,
        _in_ USHORT num_property);

/******************************************************************************
 *
 * Function Name :   UPM_Handler
 * Description   :   Function to handle UPM events
 * Parameters    :   _in_ ULONG event
 *                   _in_ void* payload
 *
 * Returns       :   None
 *
 *****************************************************************************/
void UPM_Handler(_in_ ULONG event, _in_ void* payload);

/******************************************************************************
 *
 * Function Name :   UPM_Init
 * Description   :   Function to initialize UPM module info
 * Parameters    :   None
 *
 * Returns       :   None
 *
 *****************************************************************************/
void UPM_Init(void);

/******************************************************************************
 *
 * Function Name :   UPM_SetServerInformation
 * Description   :   Function to set/initialize UPM server
 * Parameters    :   _in_ ULONG event
 *                   _in_ void* payload
 *
 * Returns       :   None
 *
 *****************************************************************************/
void UPM_SetServerInformation(void);

#ifdef FEATURE_CONTENT_USER_RATING
/*******************************************************************************
*  Function Name        : UPM_HandleCAStatusCardStatus
*  Description          : Function to handle the card status event.
*  Parameters           : payload - Payload of the card status.
*  Returns              : Return OK if it's success otherwise ERROR
******************************************************************************/

STATUS UPM_HandleCAStatusCardStatus(_in_ void* payload);

/*******************************************************************************
*  Function Name        : UPM_HandleCAStatusCardConfigEx
*  Description          : Function to handle the card config event.
*  Parameters           : payload - Payload of the card config.
*  Returns              : Return OK if it's success otherwise ERROR
******************************************************************************/

STATUS UPM_HandleCAStatusCardConfigEx(_in_ void* payload);
#endif

#endif /* _UPM_H_ */

