/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _ASM_ITC_H_
#define _ASM_ITC_H_

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "systemitc_api.h"
#include <semaphore.h>
/* ASM private header file - ITC details */

/******************************************************************************\
  \Definitions
\******************************************************************************/

/******************************************************************************\
  \Constants
\******************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
SYSTEMITC_API_QUEUE* ASM_ITC_GetMainQueueHandle(void);
/*!<
  \Description: get the ASM queue handle
  \Parameters:
  \Returns: the ASM queue handle
\*===========================================================================*/
SYSTEMUTIL_CTX_Context ASM_ITC_GetMainCtxHandle(void);
/*!<
  \Description: get the ASM task context handle
  \Parameters:
  \Returns: the ASM context handle
\*===========================================================================*/
#endif /* _ASM_ITC_H_ */
