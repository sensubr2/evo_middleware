/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_DEBUG_UTILS_H_
#define _CAMPMAN_DEBUG_UTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef ATM_CAMPMAN_DEBUG_ON

/*===========================================================================*/
/** @brief Print all the Campaign DB
	@return none
*/
void CAMPMAN_DEBUG_UTILS_PrintCat(void); 
/*===========================================================================*/

#else	/*ATM_CAMPMAN_DEBUG_ON*/

#define CAMPMAN_DEBUG_UTILS_PrintCat()

#endif	/*ATM_CAMPMAN_DEBUG_ON*/

#endif /*_CAMPMAN_DEBUG_UTILS_H_*/

