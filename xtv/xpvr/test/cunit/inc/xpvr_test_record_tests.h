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
#ifndef XPVT_TEST_RECORD_TESTS_H
#define XPVT_TEST_RECORD_TESTS_H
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
/** @brief A set of play tests
    @param[in] none
	@return none
*/
PUBFUNC int PVR_TESTS_SetRecordTestScenario1(void);

PUBFUNC void PVR_TESTS_StartRecord(void);

PUBFUNC XSTATUS PVR_TESTS_RECORD_InitDependentModules(void);

PUBFUNC void PVR_TESTS_StopRecord(void);

PUBFUNC void XPVR_TEST_AddSuite_Record(void);

PUBFUNC void XPVR_TEST_Cleanup_Record();



/*===========================================================================*/


#endif
