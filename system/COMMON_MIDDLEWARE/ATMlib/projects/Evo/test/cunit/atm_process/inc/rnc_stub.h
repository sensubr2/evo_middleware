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

#ifndef RNC_STUB_H
#define RNC_STUB_H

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
void RNC_STUB_SendPam(uint8_t *pam_buffer, uint32_t pam_length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  RNC stub registers for ATM's callback, to receive Bit Offset Profile Updates
    @return None 
*/
void RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE mode, bool update_invalid_bit_offset);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  RNC stub unregisters from ATM's profile updates callback
    @return None 
*/
void RNC_STUB_UnregisterToAtmBitOffsetProfileCb(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  RNC stub reads specific profile_id Bit Offset value
    @return None 
*/
bool RNC_STUB_ReadProfileIdBitOffset(uint16_t profile_id, uint8_t *bit_offset_value);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  RNC stub Get number of Bit Offset reports for last profile update
    @return None 
*/
uint32_t RNC_STUB_GetNumberOfBitOffsetReports(void);
/*===========================================================================*/


/*===========================================================================*/

#endif /* RNC_STUB_H */

