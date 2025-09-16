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
#ifndef XPVT_TEST_PLAY_TESTS_H
#define XPVT_TEST_PLAY_TESTS_H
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

PUBFUNC void PVR_TESTS_StartPlay(void);

PUBFUNC void PVR_TESTS_StopPlay(void);

PUBFUNC void PVR_TESTS_PlayNotificationMW(void);

PUBFUNC void PVR_TESTS_PLAY_InitDependentModules(void);

PUBFUNC void PVR_TESTS_PLAY_InitPvr(void);

PUBFUNC void PVR_TESTS_PLAY_StartPlay(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStarted(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedEOB(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedEOF(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedBOF(void);

PUBFUNC void PVR_TESTS_PLAY_StopPlay(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStopped(void);

PUBFUNC void PVR_TESTS_PLAY_TerminatePVR(void);

PUBFUNC void PVR_TESTS_PLAY_TerminateDependentModules(void);

PUBFUNC int InitPlayStartSync ( void );

PUBFUNC int InitPlayExStartSync ( void );

PUBFUNC int InitMRDVRPlayExStartSync ( void );

PUBFUNC int InitPlayStartParam ( void );

PUBFUNC int InitPlayMiscParam ( void );


PUBFUNC int InitPlayStartAsync ( void );

PUBFUNC int DeinitPlayStart( void );

PUBFUNC void XPVR_TEST_AddSuite_Play(void);

PUBFUNC void PVR_TESTS_PLAY_SetSpeed (void);

PUBFUNC void PVR_TESTS_PLAY_EnsureSpeedSet(void);

PUBFUNC void PVR_TESTS_PLAY_SetPosition(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePositionSet(void);

PUBFUNC void PVR_TESTS_PLAY_SetSpeed_InvalidXconn (void);

PUBFUNC void PVR_TESTS_PLAY_SetPosition_InvalidXconn (void);

PUBFUNC void PVR_TESTS_PLAY_NotRunning_SetSpeed (void);

PUBFUNC void PVR_TESTS_PLAY_NotRunning_SetPosition (void);

PUBFUNC void PVR_TESTS_PLAY_DisablePlayback (void);

PUBFUNC int InitPlayStartPlayDisabled ( void );

PUBFUNC void PVR_TESTS_PLAY_DisablePvr (void);

PUBFUNC int InitPlayStartPvrDisabled ( void );

PUBFUNC void PVR_TESTS_PLAY_Again(void);

PUBFUNC int InitPlayInvalidStopMode ( void );

PUBFUNC void PVR_TESTS_PLAY_ConfigUpdate(void);

PUBFUNC void PVR_TESTS_PLAY_CallAllGetFunctions(void);

PUBFUNC int InitPlayStartCfgUpdate ( void );

PUBFUNC void PVR_TESTS_PLAY_GetPosition (void);


/*===========================================================================*/


#endif
