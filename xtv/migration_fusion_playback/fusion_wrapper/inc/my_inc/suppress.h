/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: define the XPUSH API FOR APPLICATIONS

  ===========================================================================
  VSS file:    $Workfile: SUPPRESS.h $    $Revision: 4 $
  VSS last change:    $Author: Mfriedma $    $Date: 6/08/04 3:42p $    $Modtime: 6/08/04 3:42p $
  
\*****************************************************************************/


#ifndef _SUPRESS_H_
#define _SUPRESS_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"
#include "xpush_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define E_SUPPRESS_TIME_PASSED 211
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS SUPPRESS_Add  (
_in_ XPUSH_UCRID				ucrid,
_in_ XTIME						*exp_time
);
/*!<
  \Description: set client default signup policy
  \Parameters:
    \- ucrid: ucrid to suppress
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS SUPPRESS_Check  (
_in_ XPUSH_UCRID			ucrid,
_out_ XBOOL				*is_sup
);
/*!<
  \Description: set client default signup policy
  \Parameters:
    \- ucrid: ucrid which may was supressed
	\- is_sup:is ucrid 
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/





#endif  /* _SUPRESS_H_ */




