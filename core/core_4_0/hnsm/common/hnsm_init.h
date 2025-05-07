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

#ifndef __INC_HNSM_INIT__ /* __INC_HNSM_INIT__ */
#define __INC_HNSM_INIT__


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
/*===========================================================================*/
STATUS HNSM_Init(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/


STATUS HNSM_Term(void);
/*!<
  \Description: Terminate a HNSM component , and free memory(MEMMAN) and deregister with UPNP component . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

STATUS HNSM_Enable(_in_ BOOLEAN enable);

#ifdef ENABLE_MEDIA_GATEWAY
STATUS HNSM_ControlServices(_in_ BOOLEAN enable);
#endif

extern HNSM_INT_STATUS HNSMC_Init(void);
extern HNSM_INT_STATUS HNSMS_Init(void);
BOOLEAN HNSM_IsOperationStateRunning(void);
#endif /* __INC_HNSM_INIT__ */


