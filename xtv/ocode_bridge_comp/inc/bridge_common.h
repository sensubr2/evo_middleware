/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: Bridge_Common.h $    $Revision: 2 $
  VSS last change:    $Author: Dkharito $    $Date: 1/07/04 9:57p $    $Modtime: 1/07/04 8:36p $

\*****************************************************************************/

#ifndef _BRIDGE_COMMON_H_
#define _BRIDGE_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XOTVCH_STATUS MyStubInternal(
   			_in_ int     request,
            _in_ voidF   data
			);
/*!<
  \Description: Handle bridge function calls, internal function to be called by the MyStub function which is in the OTV function table.
  \Parameters:
      \- request   Function index to call.
      \- data   Function parameters.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_IsMaster (_out_ XBOOL *pIsMaster);
/*!<
  \Description: Checks whether current call is running on the OPENTV Master Instance.
 		To be used by the Slave when calling the OPENTV Master Instance from the EPG interpreter.
  \Parameters:
      \- pIsMaster XTRUE if current call is running on OPENTV Master Instance.
  \Returns:
\*===========================================================================*/

#endif /* _BRIDGE_COMMON_H_ */

