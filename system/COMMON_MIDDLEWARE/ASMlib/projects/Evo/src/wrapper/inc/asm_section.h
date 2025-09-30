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

#ifndef _ASM_SECTION_H_
#define _ASM_SECTION_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/************************************************************************/
/*							ASM SESSION APIs                            */
/************************************************************************/

/*===========================================================================*/
/**  @brief Handles an ASM section data
*
*  @param[in] pAsmSectionData Points to a section data
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SECTION_HandleSection(const ASM_SECTION_DATA* pAsmSectionData);


#endif      /* _ASM_SECTION_H_ */

