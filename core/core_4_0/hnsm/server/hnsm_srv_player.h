/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _HNSM_PLYR_INIT_H_
#define _HNSM_PLYR_INIT_H_

HNSM_INT_STATUS HNSMS_PLAYER_Init(void);
/*!<
  \Description: initialize  component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread .
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

HNSM_INT_STATUS HNSMS_PLAYER_Term(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread .
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

PLAYER_CLIENT_HANDLE  HNSMS_PLAYER_GetHandle(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread .
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread .
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/
void HNSMS_HandlePlayerEvent(_HNSM_IN_ HNSMS_SESSION_PLAYER_EVENT_PAYLOAD  *payload);
/*!<
  \Description: Handle player error
  \Parameters:  Payload contains error type and session handle
  \Returns: None
\*===========================================================================*/
void HNSMS_HandlePlayerError(_HNSM_IN_ HNSMS_PLAYER_ERROR_PAYLOAD  *payload);

#endif /*_HNSM_PLYR_INIT_H_*/

