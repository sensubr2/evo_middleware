/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_client sd_client
 * @{
 */
/**
 * 
 * @file   sd_client.h
 * @author Keren Tal
 * @date   Sun Dec 14 14:04:24 2008
 * 
 * @brief Client thread. Handles the callbacks to clients to raise 
 *        signaling data.
 */

#ifndef SD_CLIENT_NFY_H
#define SD_CLIENT_NFY_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "asmlib_sd_event.h"
#include "asmlib_sd.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
typedef enum _SD_CLIENT_CONTROL_MESSAGE_TYPE
{
    E_SD_CLIENT_CONTROL_MESSAGE_INVALID,
    E_SD_CLIENT_RAISE_EVENT_CONTROL_MESSAGE,
    E_SD_CLIENT_REGISTER_CONTROL_MESSAGE,
    E_SD_CLIENT_UNREGISTER_CONTROL_MESSAGE,
    E_SD_CLIENT_TERM_CONTROL_MESSAGE,
	E_SD_CLIENT_READ_DONE_CONTROL_MESSAGE,
	E_SD_CLIENT_REGISTER_RASP_CONTROL_MESSAGE,
    E_SD_CLIENT_UNREGISTER_RASP_CONTROL_MESSAGE,
	E_SD_CLIENT_RASP_EVENT_CONTROL_MESSAGE,
    E_SD_CLIENT_CONTROL_MESSAGE_LAST
} SD_CLIENT_CONTROL_MESSAGE_TYPE;

typedef struct _CLIENT_REGISTER_OUT_PARAMS
{
    ASMLIB_SD_CLIENT_ID  *p_client_handle;
} CLIENT_REGISTER_OUT_PARAMS;

typedef struct _CLIENT_READ_DONE_OUT_PARAMS
{
    ASMLIB_SD_EVENT    *p_sd_event;
} CLIENT_READ_DONE_OUT_PARAMS;

typedef struct _SD_CLIENT_OUT_PARAMS
{
    SD_CLIENT_CONTROL_MESSAGE_TYPE tag;
    union
    {
		CLIENT_REGISTER_OUT_PARAMS     register_client;
		CLIENT_READ_DONE_OUT_PARAMS    read_done;
    } params;
} SD_CLIENT_OUT_PARAMS;

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/** 
 * @brief callback to caller when request is done
 * 
 * @param SD_CLIENT_NFY_DONE_CB callback function pointer
 * 
 * @return void
 * 
 * @temporal synchronous, immediate
 */
typedef void (*SD_CLIENT_NFY_DONE_CB)(
    const SD_CLIENT_OUT_PARAMS *p_params,
    const void                 *p_user_data,
    SYSTEM_STATUS               status);

/** 
 * @brief Init module. creates client nfy thread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_CLIENT_NFY_Term
 */
SYSTEM_STATUS SD_CLIENT_NFY_Init(void);

/** 
 * @brief Terminate the thread
 * @pre SD_CLIENT_NFY_Init
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_CLIENT_NFY_Init
 */
SYSTEM_STATUS SD_CLIENT_NFY_Term(void);

/** 
 * @brief Register new client for signaling info callbacks
 * @pre SD_CLIENT_NFY_Init
 * 
 * @param func client's callback function
 * @param p_client_handle returned client handle
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal asynchronous, long 
 * @sa SD_CLIENT_NFY_Unregister
 */
SYSTEM_STATUS SD_CLIENT_NFY_Register(
    ASMLIB_SD_SDNFY_SignalingCallback   func,
    ASMLIB_SD_CLIENT_ID             *p_client_handle,
    SD_CLIENT_NFY_DONE_CB     done_callback);

/** 
 * @brief Unregister client. stop receiving callbacks
 * @pre SD_CLIENT_NFY_Register
 * 
 * @param client_handle client to remove
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal asynchronous, long 
 * @sa SD_CLIENT_NFY_Register
 */
SYSTEM_STATUS SD_CLIENT_NFY_UnRegister(
    ASMLIB_SD_CLIENT_ID          client_handle,
    SD_CLIENT_NFY_DONE_CB done_callback);

/** 
 * @brief Request to raise event to client. 
 *        Called by the session in reactor thread when event
 *        was received and parsed, and should be raise to higher levels.
 * @pre signaling event received from the devices, parsed and should be raised
 * 
 * @param p_sd_event the event to be raised
 * @param p_user_data private data
 * @param done_callback callback to notify the session when the event was raised
 *                      and can be released.
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 */
SYSTEM_STATUS SD_CLIENT_NFY_RaiseEvent(
    ASMLIB_SD_EVENT              *p_sd_event,
    void                  *p_user_data,
    SD_CLIENT_NFY_DONE_CB  done_callback);

/** 
 * @brief Request to raise rasp notification to clients registered for that. 
 *        Called by the session in reactor thread when rasp event was recieved,
 *   parsed and indexes had been raised to clients.
 */
SYSTEM_STATUS SD_CLIENT_NFY_RaiseRaspEvent(void* user_data);

/** 
 * @brief Notify that client finished using the event
  * 
 * @param client_handle the client id to remove
 * @param p_event the event which was read
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 */
SYSTEM_STATUS SD_CLIENT_NFY_ReadDone(
	ASMLIB_SD_EVENT              *p_sd_event);


/** 
 * @brief Register new client for rasp notifications callbacks.
 * It is assumed it is called after SD_CLIENT_NFY_Register() has been already called
 * for this client.
 * @pre SD_CLIENT_NFY_Init
 * 
 * @param func client's callback function
 * @param p_client_handle returned client handle
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal asynchronous, long 
 * @sa SD_CLIENT_NFY_UnRegisterRaspNFy
 */
SYSTEM_STATUS SD_CLIENT_NFY_RegisterRaspNFy(ASMLIB_SD_SDNFY_RaspCallback   func,
											ASMLIB_SD_CLIENT_ID             *p_client_handle,
											SD_CLIENT_NFY_DONE_CB     done_callback);

/** 
 * @brief Unregister client. stop receiving callbacks
 * @pre SD_CLIENT_NFY_RegisterRaspNFy
 * 
 * @param client_handle client to remove
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal asynchronous, long 
 * @sa SD_CLIENT_NFY_RegisterRaspNFy
 */
SYSTEM_STATUS SD_CLIENT_NFY_UnRegisterRaspNFy(
    ASMLIB_SD_CLIENT_ID          client_handle,
	SD_CLIENT_NFY_DONE_CB     done_callback);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_CLIENT_H */

/** @} end addtogroup sd_client
 */
