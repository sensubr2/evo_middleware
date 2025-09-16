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

#ifndef GMS_LOCATOR_H
#define GMS_LOCATOR_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef RCM_TESTS
/*===========================================================================*/
/** @brief Set the isSameTransportStream var. This var is used in the RCM simulation 
	of XMW_LOCATOR_IsSameTransportStream function.
    @return none.
*/
PUBFUNC void GMS_LOCATOR_SetIsSameTransportStream(XBOOL isSame);
/*===========================================================================*/
#endif

#endif /* GMS_LOCATOR_H */

