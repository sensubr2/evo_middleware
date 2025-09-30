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

#ifndef ATM_TEST_INPUT_PROMO_H
#define ATM_TEST_INPUT_PROMO_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "atm_test_utils.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


typedef struct ATM_TEST_INPUT_PROMO_RECORD_
{
	uint32_t	campaign_num;
	uint32_t	appearances;
}ATM_TEST_INPUT_PROMO_RECORD;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void ATM_TEST_INPUT_PROMO_SendPromo(void);


#endif /* ATM_TEST_INPUT_PROMO_H */



