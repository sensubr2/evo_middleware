/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_BASIC_TESTS_H
#define XPVT_TEST_BASIC_TESTS_H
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
PUBFUNC XBOOL PVR_TESTS_IsTerminating (void);

PUBFUNC void PVR_TESTS_InitLiveXPVR(void);

PUBFUNC void PVR_TESTS_InitFullXPVR(void);

PUBFUNC void PVR_TESTS_TermXPVR(void);

PUBFUNC void PVR_TESTS_BasicInit(void);

#endif
