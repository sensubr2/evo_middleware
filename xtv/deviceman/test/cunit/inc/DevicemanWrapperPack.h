/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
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

#ifndef _DEVICEMAN_WRAPPER_PACK_H_
#define _DEVICEMAN_WRAPPER_PACK_H_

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

/*===========================================================================*/
/**  @brief Adds the device manager tests to CUnits suites
  *
  *  @param[in] bCheckErrors if set to XTRUE, then the error conditions can be 
				checked. The value should be set to XTRUE only in release mode 
				or  in non-assert mode, because error conditions can cause 
				assertions in the code
  */
PUBFUNC void XDEVMAN_AddDevicemanWrapperTests(XBOOL bCheckErrors);

#endif /*_DEVICEMAN_WRAPPER_PACK_H_*/

