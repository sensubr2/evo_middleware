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

#ifndef ATM_TEST_MPL_CONTENT_HOOKS_H_
#define ATM_TEST_MPL_CONTENT_HOOKS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "stdint.h"
#include "stdbool.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Set delay flag to indicate hook it should enter semaphore wait block
    @return None
*/
void ATM_TEST_MPL_CONTENT_HOOKS_DelayMplContentAssetRequest(bool delay);
/*===========================================================================*/
/** @brief  calls sem post to release blocking process
    @return None
*/
void ATM_TEST_MPL_CONTENT_HOOKS_StopDelayMplContentAssetRequest(void);
/*===========================================================================*/
/** @brief  init mpl content hooks semaphore
    @return None
*/
int ATM_TEST_MPL_CONTENT_HOOKS_InitSemMplContentAssetRequest(void);
/*===========================================================================*/
/** @brief destroy mpl content hooks semaphore
    @return None
*/
void ATM_TEST_MPL_CONTENT_HOOKS_DestroySemMplContentAssetRequest(void);
/*===========================================================================*/

#endif /* ATM_TEST_MPL_CONTENT_HOOKS_H_ */
