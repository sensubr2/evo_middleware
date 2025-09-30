/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef VGC_NTF_STUB_H
#define VGC_NTF_STUB_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "stdint.h"
#include "stdbool.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  
    @return None 
*/
void VGC_NTF_STUB_DPE_SendPam(uint8_t *data, uint32_t length);
void VGC_NTF_STUB_DPE_SendBlacklist(uint8_t *data, uint32_t length);

/*===========================================================================*/

#endif /* VGC_NTF_STUB_H */

