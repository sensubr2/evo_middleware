/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Defines a function for reporting fatal error in MediaStreamer.
   This interface should be implemented by the higher level API
  
\*****************************************************************************/

#ifndef MS_ERROR_H
#define MS_ERROR_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "ms_types.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void MS_ERROR_NfyFatalError(_in_ MS_STATUS   status,
				    _in_ const char *explanation);
/*!<
  \Description: Reports a fatal error in MediaStreamer (not a local error
  specific to some item).
  \Parameters: 
  \- status : The error status.
  \- explanation : String describing the error 
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

#endif /* MS_ERROR_H */ 
