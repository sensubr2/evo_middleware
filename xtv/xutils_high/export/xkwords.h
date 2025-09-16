/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
 \Purpose: interface to keywords tables

  ===========================================================================
  VSS file:    $Workfile: xkwords.h $    $Revision: 1 $
  VSS last change:    $Author: Dkharito $    $Date: 5/20/04 4:50p $    $Modtime: 5/20/04 4:50p $
  
\*****************************************************************************/

#ifndef _XKEYWORDS_H_
#define _XKEYWORDS_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Init (void);
/*!<
  \Description: Initialized the module
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Term (void);
/*!<
  \Description: Terminates the module
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void XKEYWORDS_DisplayAll(void);
/*!<
  \Description: Debug display of internal data.
  \Parameters: 
      \- void : 
  \Returns: nothing
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Test(void);
/*!<
  \Description: Used for testing the xkeywords.
  \Parameters: 
      \- void : 
  \Returns: XSTATUS_OK if test passed. Test results are printed to the screen
			and should be looked at too.
\*===========================================================================*/

#endif

