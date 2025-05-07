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

#ifndef __HNSM_MEM_H__ /* __HNSM_MEM_H__ */
#define __HNSM_MEM_H__


/******************************************************************************\
  \Include files
\******************************************************************************/
#include "systemutil_ctx.h"

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
HNSM_INT_STATUS HNSM_Mem_Init(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

HNSM_INT_STATUS HNSM_Mem_Term(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

SYSTEMUTIL_CTX_Context HNSM_Mem_GetContextHandle(void);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

SYSTEM_STATUS HNSM_Mem_Free(_HNSM_IN_ void *ptr);
/*!<
  \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
  \Parameters: None
  \Returns: HNSM_STATUS on successful completion, other if error occured
\*===========================================================================*/

void* HNSM_Mem_Alloc(_HNSM_IN_ uint32_t size);
 /*!<
   \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
   \Parameters: None
   \Returns: HNSM_STATUS on successful completion, other if error occured
 \*===========================================================================*/

 int HNSM_Mem_PrintMsg(_HNSM_IN_ char *msg);
 /*!<
   \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
   \Parameters: None
   \Returns: HNSM_STATUS on successful completion, other if error occured
 \*===========================================================================*/

 int HNSM_Mem_PrintError(_HNSM_IN_ char *msg);
 /*!<
   \Description: initialize a HNSM component , and allocates memory(MEMMAN), register with UPNP and creates HNSM thread . 
   \Parameters: None
   \Returns: HNSM_STATUS on successful completion, other if error occured
 \*===========================================================================*/

#endif /* __HNSM_MEM_H__ */

