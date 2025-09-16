/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _BDLMGRAPI_H_
#define _BDLMGRAPI_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS BDLM_Init(void);
/*!<
  \Description: Initialized the BDLM
                This function must be call before any other call!
  \Parameters:
  \Returns: XSTATUS_OK if succeed other value if not
\*===========================================================================*/

#endif /* _BDLMGRAPI_H_ */

