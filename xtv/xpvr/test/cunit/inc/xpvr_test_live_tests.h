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
#ifndef XPVT_TEST_LIVE_TESTS_H
#define XPVT_TEST_LIVE_TESTS_H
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
/** @brief	Updates the live internal input msg tracker
    @param[in] XUSHORT new internal input
	@return none
*/
void PVR_TESTS_SetInternalLiveInput(XUSHORT new_input);
/*===========================================================================*/

/*===========================================================================*/
/** @brief retrieve the state of the live internal input msg tracker
    @param[in] XUSHORT new internal input
	@return none
*/
void PVR_TESTS_GetInternalLiveInput(XUSHORT current_input);
/*===========================================================================*/


/*===========================================================================*/
/** @brief A set of live tests
    @param[in] none
	@return none
*/
PUBFUNC void PVR_TESTS_StartLiveSync(void);

PUBFUNC void PVR_TESTS_StartLiveAsync(void);

PUBFUNC void PVR_TESTS_StartLiveSyncStop(void);

PUBFUNC void PVR_TESTS_LIVE_InitDependentModules(void);
PUBFUNC void PVR_TESTS_InitDependentModules(void);


PUBFUNC void PVR_TESTS_LIVE_InitDependentModules (void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario1 (void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario2 (void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario3 (void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario4 (void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario (void);
/* Viasat OTT Start */
PUBFUNC int PVR_TESTS_SetPosnSpeedTestSyncScenario(void);

PUBFUNC int PVR_TESTS_SetPosnSpeedTestAsyncScenario(void);

PUBFUNC int PVR_TESTS_SetPosnSpeedTestInvalidFrontendScenario(void);
/* Viasat OTT End */
PUBFUNC void PVR_TESTS_InitDependentModules (void);

PUBFUNC void PVR_TESTS_LIVE_StopLive(void);

PUBFUNC void PVR_TESTS_LIVE_SendRun(void);

PUBFUNC void PVR_TESTS_LIVE_StartLive(void);
/* Viasat OTT Start */
PUBFUNC void PVR_TESTS_LIVE_SetPosition(void);

PUBFUNC void PVR_TESTS_LIVE_SetSpeed (void);

PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetPosition (void);

PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetSpeed (void);

PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetPosition (void);

PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetSpeed (void);
/* Viasat OTT End */
PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStarted(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStopped(void);
/* Viasat OTT Start */ 
PUBFUNC void PVR_TESTS_SetPosition_EnsurePositionSet(void);

PUBFUNC void PVR_TESTS_SetSpeed_EnsureSpeedSet(void);

/* Viasat OTT End */ 
PUBFUNC void PVR_TESTS_InitPVR ( void );

PUBFUNC void PVR_TESTS_TerminatePVR( void );

PUBFUNC void PVR_TESTS_LIVE_StartLive_PendingCase(void);

PUBFUNC void PVR_TESTS_LIVE_RCMRetry(void);

PUBFUNC void PVR_TESTS_LIVE_SetPVRMode ( void );



PUBFUNC void PVR_TESTS_LIVE_TerminateDependentModules ( void );

PUBFUNC void PVR_TESTS_TerminateDependentModules ( void );

PUBFUNC void XPVR_TEST_AddSuite_Live(void);



/*===========================================================================*/


#endif
