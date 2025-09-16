/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The tuner factory is an implementation of the Resource Factory.
  It has all the abilities of resource factory.
  Its specific abilities are :
	1.Initialize itself.
	2.Expose itself to  others.

\*****************************************************************************/

#ifndef _TUNER_RESOURCE_FACTORY_H_
#define _TUNER_RESOURCE_FACTORY_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include	"resource_factory.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	void TF_Init( void );
/*!<
  \Description: Initialize the tuner factory. Allocates place to store its
  instances and sets its virtual table of functions.
  \Returns: void.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC	XSTATUS TF_GetFactory(
						_out_		RESOURCE_FACTORY	**p_factory_addr);
/*!<
  \Description: Return a pointer to the tuner factory.
  \Parameters:
      \- factory : Pointer to the factory.
  \Returns: X_OK when no problems ocurred
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TF_GetResourceInstance(
					_in_	RCM_RESOURCE_INSTANCE_ID	instance_id,
					_in_	RCM_HOST_ID					host_id,
                    _out_   RESOURCE_INSTANCE           **p_resource_instance);
/*!<
  \Description: Return a pointer to the requested tuner instance.
  \Parameters:
      \- p_resource_instance : Pointer to the instance.
  \Returns: X_OK when no problems ocurred
			X_ERROR otherwise.
\*===========================================================================*/


#endif/*_TUNER_RESOURCE_FACTORY_H*/
