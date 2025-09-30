/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Cisco and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "vwsc_api.h"

/** -------------------------------------------------------------------------------- **/
/**  @brief Initialises all components related to the Videoscape Web Service.
     This function must be called once only during initialisation.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during Videoscape Web Service initialisation.
*/
SYSTEM_STATUS VWS_Init(void)
{
    return VWSC_API_Init();
}


/** -------------------------------------------------------------------------------- **/
/**  @brief terminates all components related to the AnyTime Guide.
     This function must be called when terminating the component.

     @retval VWS_STATUS_OK if the call is successful.
     @retval VWS_STATUS_ERROR if an error occurred during AnyTime Guide end phase.
*/
SYSTEM_STATUS VWS_Term(void)
{
    return VWSC_API_Terminate();
}
