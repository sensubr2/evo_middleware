/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

 Scope: Implementation of Videoscape Web Service Client
 ======

 History
 ========

 +----------+-------------+------------------------------------------------------+
 |  Author  |   Date      |  Comments                                            |
 +----------+-------------+------------------------------------------------------+
 | Y. CHEN  |  14/02/2013 |                                                      |
 +----------+-------------+------------------------------------------------------+


 PUBLIC FUNCTIONS :
 =================
*/

#ifndef _VWSC_API_H_
#define _VWSC_API_H_

#include "vws_common.h"

EXTERN_C_BEGIN

/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises all components related to the Videoscape Web Service.
     This function must be called once only during initialisation.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during Videoscape Web Service initialisation.
*/

SYSTEM_STATUS VWS_Init(void);

/** -------------------------------------------------------------------------------- **/
/**  @brief terminates all components related to the AnyTime Guide.
     This function must be called when terminating the component.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during AnyTime Guide end phase.
*/
SYSTEM_STATUS VWS_Term(void);

/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises all components related to the Videoscape Web Service.
     This function must be called once only during initialisation.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during Videoscape Web Service initialisation.
*/
SYSTEM_STATUS VWSC_API_Init(void);

/** -------------------------------------------------------------------------------- **/
/**  @brief terminates all components related to the AnyTime Guide.
     This function must be called when terminatinf the component.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during AnyTime Guide end phase.
*/
SYSTEM_STATUS VWSC_API_Terminate(void);


/** @brief Register an alias to HTTP Server
 *  @retval #VWS_STATUS_OK if the call is successful.
 *  @retval #VWS_STATUS_ERROR if an error occurred during the call.
 *
 *  Use to proxy a local file path through HTTP URL
 */
SYSTEM_STATUS VWSC_API_Register_HTTP_Server_Alias(const char *url_path, const char *physical_path);

/** @brief Register VWS event status
 *
 *  @param[in] vws_event_status - control notifying VWS event status
 *
 */
void VWSC_API_RegisterEventStatus(bool vws_event_status);

typedef void (*VWSCEventStatusHandler)(uint32_t vws_id, char *url, char *status, uint32_t http_code);

SYSTEM_STATUS VWSC_API_RegisterTMSEventStatusHandler(VWSCEventStatusHandler handler);
/** @} */

EXTERN_C_END

#endif   /* !_VWSC_API_H_ */
