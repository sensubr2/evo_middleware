/*****************************************************************************\
 Copyright (C) 2006-7  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: Internal API for the ENGINE module of XDAT

 ===========================================================================
\*****************************************************************************/


#ifndef _ENGINE_H_
#define _ENGINE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xdat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*public, package and private functions*/
#define PUBFUNC
#define PRVFUNC static



/*****************************************************************************\
  \Global variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_Init(void);
/*!<
  \Description: Initialize the XDAT TESTS module
  \Parameters:
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_ENGINE_Run (XDAT_TEST initial);
/*!<
  \Description: Run XDAT Tests, starting from the given point in the state machine
  \Parameters:
	  \- initial : Test to start from
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#endif      /* #ifndef _ENGINE_H_ */

