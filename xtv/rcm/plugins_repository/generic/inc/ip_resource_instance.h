/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: IP_INSTANCE derived from RESOURCE_INSTANCE.
  It represents an ip instance in the system.

\*****************************************************************************/

#ifndef _IP_INSTANCE_
#define _IP_INSTANCE_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "resource_instance.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef RESOURCE_INSTANCE	IP_INSTANCE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS IP_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT	*p_ip,
					_out_	IP_INSTANCE						*_this);
/*!<
  \Description: Initializes the resource instance. Sets its virtual functions
  and its data fields.
  \Parameters:
      \- p_tuner : Holds information that can identify the resource.instance.
      \- _this : Pointer to the instance itself.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

#endif/*IP_INSTANCE*/
