/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file defines the RCM configurator interface.
  Configurators are project specific entitites that allow tweaking FW and
  generic plugin functionality with project specific behavior.

  Configurators are expected to implement the set of function typedefs in the 
  Definitions section. If it does not implement a function that is later called 
  it will cause an assert.

  The functions themselves, in the Functions prototypes section, are wrappers 

An assert will occur if a project specific configurator does not implement some functions from the 
  set of prototypes in the Definitions section, then an assert will be raised 
  though someimplementations 


  Here is an example:
  


\*****************************************************************************/

#ifndef _CONFIGURATOR_H_
#define _CONFIGURATOR_H_

#include "xtvtypes.h"
#include "xtvser_common.h"

/*===========================================================================*/
PUBFUNC XSTATUS CONFIGURATOR_Init(XSYSTEM_MODE_BITMASK mode);
/*!<
  \Description: Perform project specific initializations
  \Parameters: void
  \Returns: X_OK or other XSTATUS values if an error occurred.
\*===========================================================================*/


#endif /* _CONFIGURATOR_H_ */
