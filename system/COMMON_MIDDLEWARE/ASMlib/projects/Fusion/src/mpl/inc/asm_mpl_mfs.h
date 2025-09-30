/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASM_MPL_MFS_H_
#define _ASM_MPL_MFS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_types.h"
#include "asm_common.h"
#include "asm_event.h"
#include "asmlib_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/************************************************************************/
/*							ASM MPL MFS APIs                        */
/************************************************************************/

/*===========================================================================*/
/*===========================================================================*/
/**  @brief Inits MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Init(void);

/*===========================================================================*/
/*===========================================================================*/
/**  @brief Terms MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_Term(void);


/* @} */

#endif      /* _ASM_MPL_MFS_H_ */

