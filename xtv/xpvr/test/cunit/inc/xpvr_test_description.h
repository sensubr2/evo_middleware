/*****************************************************************************\
  Copyright (C) 2010  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage xpvr Testing Plan

      @author Prince Gupta
      @version 1.0.0
      @date 22/12/2010

    @section Document Information & Copyright

        Document Title: XTV: xpvr Test plan  @n
        Document Number:     @n
        Release date:   @n
        Owner: MathuS   @n
        Writer: Prince Gupta   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2010. All rights reserved. @n@n

        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.

  @section References
  list of documents and other reference sources containing information that may be 
  essential to understanding topics in this document. @n
	
  <a HREF="C:\Documents and Settings\princeg\Desktop"> XPVR_cunit_basic_guide </a>
  @section Introduction
    This document came to describe the xpvr testing plan.The xpvr testing is done using cunit.This Test Plan tests various functionalities of PVR like live,record, playback etc.
	To test these functionalities various stubs of different components are written which interact with PVR. 

	@n 
*/


#ifndef XPVR_TEST_DESCRIPTION_H
#define XPVR_TEST_DESCRIPTION_H

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
  @defgroup TODO_TESTS ToDo Tests
   @brief todo tests.
 */
	/**
	  @defgroup LIVE_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup LIVE_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup LIVE_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup PLAY_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup PLAY_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup PLAY_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup RECORD_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup RECORD_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup RECORD_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup CLEANUP_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup CLEANUP_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup CLEANUP_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup RB_PLAY_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup RB_PLAY_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup RB_PLAY_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup RB_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup RB_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup RB_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */

/**
	  @defgroup MISC_BASIC_TESTS Basic Test cases
	   @brief Basic tests.
	 */
	 /**
	  @defgroup MISC_ADVANCE_TESTS Advance Test cases
	   @brief Advance tests.
	 */
	 /**
	  @defgroup MISC_EDGE_TESTS Edge Test cases
	   @brief Edge test cases.
	 */



/*****************************************************************************\
  \XPVR_INIT_TESTS
\*****************************************************************************/
/**
  @defgroup XPVR_INIT_TESTS [1] xpvr init Tests
   @brief Test xpvr init/term and changes between different operation modes.
 */

/** @addtogroup XPVR_INIT_TESTS */
/* @{ */

#define XPVR_INIT_TERM_1	"[1.1] Initialize and Termination test case"
		/*!< @brief Initialize and Termination of dependent and PVR modules */

/* @} */

/*****************************************************************************\
  \LIVE_TESTS
\*****************************************************************************/

/**
  @defgroup LIVE_TESTS [2] Live Tests
   @brief Test live.c module and panel which handles the logic of creating a
   new live viewing of a channel.These test cases takes various components into account which interact with the Live viewing.
   RCM and MW stubs are used to check the behaviour of start live function.@n
 */

/** @addtogroup LIVE_TESTS */
/* @{ */

/** @addtogroup LIVE_BASIC_TESTS */
/* @{ */

#define LiveStart_Test_case_Success	"[1] Test Start Live - Success"
/*!<@brief This is a live success testcase where Live Strategy is set to "Monitor", Tuner is allocated, configured and run*/

#define LiveStart_Test_case_TunerFailure_NotSet	"[2] Test Start Live - Tuner Failure - Tuner Not Set" 
/*!<@brief This is a live testcase to ensure live failure where Tuner action is not set*/

#define LiveStart_Test_case_TunerFailure_Incomplete	"[3] Test Start Live - Tuner Failure - Incomplete Setting"
/*!<@brief This is a live testcase to ensure live failure where Tuner action is incompletely set*/

#define LiveStart_Test_case_Success_ForceTune	"[4] Test Start Live - Success - Force Tune"
/*!<@brief This is a live success testcase where Live Strategy is set to "Force Tune", Tuner is allocated, configured and run*/

#define LiveStart_Test_case_NoTuner_DeferedTune	"[5] Test Start Live - No Tuner - Defered Tune"
/*!<@brief This is a live testcase to ensure live failure when Live Strategy is set to "Defered Tune" and Tuner is not allocated*/

#define LiveStart_Test_case_UseSpecificTuner_NotSet	"[6] Test Start Live - Use Specific Tuner - Not Set"
/*!<@brief This is a live testcase to ensure live failure when Live Strategy is set to "Use Specific Tuner" but the correspondig Tuner is set*/

#define LiveStart_Test_case_UseSpecificTuner_Success	"[7] Test Start Live - Use Specific Tuner - Success"
/*!<@brief This is a live success testcase where Live Strategy is set to "Use Specific Tuner", Tuner is allocated, configured and run*/

#define LiveStart_Test_case_Snatch_Simple	"[8] Test Start Live - Snatch Strategy - Simple"
/*!<@brief This is a live success testcase where Live Strategy is set to "Snatch" , Tuner is allocated, configured and run*/

#define LiveStart_Test_case_Exclusive_Simple	"[9] Test Start Live - Exclusive Strategy - Simple"
/*!<@brief This is a live success testcase where Live Strategy is set to "Exclusive" , Tuner is allocated, configured and run*/

#define LiveStart_Test_case_Stop_Unknown	"[10] Test Start Live - Stopped for unknown reason"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to unknown reason*/

#define LiveStart_Test_case_Stop_CAError	"[11] Test Start Live - Stopped due to CA Error"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to CA error*/

#define LiveStart_Test_case_Stop_TuneFail	"[12] Test Start Live - Stopped due to Tuner Failure"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to Tuner failuer*/

#define LiveStart_Test_case_Stop_ServiceFail	"[13] Test Start Live - Stopped due Service Failure"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to Service failure*/

#define LiveStart_Test_case_Stop_ServiceNotAvailable	"[14] Test Start Live - Stopped due Service Non Availability"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to non-availability of Service*/

#define LiveStart_Test_case_Stop_ProgramFail	"[15] Test Start Live - Stopped due Program Failure"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to Program failure*/

#define LiveStart_Test_case_Stop_StreamFail	"[16] Test Start Live - Stopped due to Stream Failure"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to Stream failure*/

#define LiveStart_Test_case_Stop_SignalLoss	"[17] Test Start Live - Stopped due Signal Loss"
/*!<@brief This is a live testcase to test the handling of abnormal live stop due to Signal loss*/

#define LiveStart_Test_case_Config_live_viewing	"[18] Test Start Live - use XPVR_ConfigLiveViewing and XPVR_StopLiveViewing"
/*!<@brief This is a live testcase to test XPVR_ConfigLiveViewing API & XPVR_LiveConfigUpdate API's*/


/* Viasat OTT start */
#define LiveSetPosition_Sync_Test_case "[2.0] Test Live Sync Set Position"
/*!<@brief When Xconnection is exist for XHTTP_FRONTEND and SetPosition is sync,
we expect synchronous reply from  MW API*/
#define LiveSetSpeed_Sync_Test_case "[2.1] Test Live Sync Set Speed"
/*!<@brief When Xconnection is exist for XHTTP_FRONTEND and SetSpeed is sync,
we expect synchronous reply from  MW API*/
#define LiveSetPosition_Async_Test_case "[2.2] Test Live Async Set Position"
/*!<@brief When Xconnection is exist for XHTTP_FRONTEND and SetPosition is Async,
we expect to get the MW notification asynchronously*/
#define LiveSetSpeed_Async_Test_case "[2.3] Test Live Async Set Speed"
/*!<@brief When Xconnection is exist for XHTTP_FRONTEND and SetSpeed is Async,
we expect to get the MW notification asynchronously*/
#define LiveSetPosition_Invalid_Frontend_Test_case "[2.4] Test Live Set Position for Invalid Frontend"
/*!<@brief When we call SetPosition with invalid front end, we expect to get the apropriate error code */
#define LiveSetSpeed_Invalid_Frontend_Test_case "[2.5] Test Live Set Speed for Invalid Frontend"
/*!<@brief When we call SetSpeed with invalid front end, we expect to get the apropriate error code */
#define LiveSetPosition_ConnNotRunning_Test_Case "[2.6] Test Live Set Position for XConn not running"
/*!<@brief When we call SetPosition when live is not running, we expect to get the apropriate error code */
#define LiveSetSpeed_ConnNotRunning_Test_Case "[2.7] Test Live Set Speed for XConn not running"
/*!<@brief When we call SetSpeed when live is not running, we expect to get the apropriate error code */
#define LiveSetPosition_InvalidXconn_Test_Case "[2.8] Test Live Set Position for invalid XConn"
/*!<@brief When we call SetPosition with invalid Xconn, we expect to get the apropriate error code */
#define LiveSetSpeed_InvalidXconn_Test_Case "[2.9] Test Live Set Speed for invalid XConn"
/*!<@brief When we call SetSpeed with invalid Xconn, we expect to get the apropriate error code */
/* Viasat OTT end */

/* Unified player start */
#define LiveSetSpeed_Sync_LiveGetSpeed_Test_Case "[2.10] Test Live Set Speed sync and get speed"
/*!<@brief we call SetSpeed sync and try to get the speed */
#define LiveSetSpeed_Async_LiveGetSpeed_Test_Case "[2.11] Test Live Set Speed async and get speed"
/*!<@brief we call SetSpeed async and try to get the speed */
#define LiveSetPosition_Sync_LiveGetPosition_Test_Case "[2.12] Test Live Set Position sync and get position"
/*!<@brief we call SetPosition sync and try to get the speed */
#define LiveSetPosition_Async_LiveGetPosition_Test_Case "[2.13] Test Live Set Position async and get position"
/*!<@brief we call SetPosition asyn and try to get the position */
#define LiveGetSpeed_Wo_Setting_Test_Case "[2.14] Test Live Get speed with out setting any speed"
/*!<@brief try to  get the speed with out setting it */
#define LivePositionPolling_Test_Case "[2.15] Test Live position polling mechanism"
/*!<@brief Checking the live position polling mechanism */
#define IPLive_Connect_Return_Error_Test_Case "[2.16] Test Configure function returning an error"
/*!<@brief Checking the behaviour for IP live when the XMW_COnfigure function returning an error */
#define IPLive_Stop_ConnectionRefused_Error_Test_Case "[2.17] Test Ip stop error(connection refused) "
/*!<@brief Checking behaviour when the IP connection gets the connection refused message */
#define IPLive_Warn_Underflow_Run_under_flow_recovered_Test_Case "[2.18] Test Ip Live gets warn under flow and run recovered"
/*!<@brief Checking behaviour when the IP connection gets warn under flow and after that it gets the under flow recovered*/
#define LiveStartEx_Wo_speed_n_offset_Test_case	"[2.19] Test Start Live using StartEX wo speeed n offset"
/*!<@brief Live test case to start normal satellite front end live using startex  */
#define IPLiveStartEx_With_speed_n_offset_as_illegal_Test_case	"[2.20] IP live start with speed n offset set as illegal from engine" 
/*!<@brief Live test case to start IP live using startex by specifying offset and speed as illegal value*/
#define IPLiveStartEx_Wo_speed_n_offset_set_Test_case	"[2.21] IP live start without speed n offset set in the param bag from engine" 
/*!<@brief Live test case to start IP live using startex with out setting offset and speed in param bag*/
#define IPLiveStartEx_With_speed_n_offset_Test_case	"[2.22] IP live start with speed n offset from engine"
/*!<@brief Live test case to start IP live using startex by specifying offset and speed as proper value*/
/* Unified player end */
/* Fast channel zap start */
#define LiveChannelZap_with_select_av_sync_Test_case	"[2.23] ILive channel zap with select av service return sync"
/*!<@brief channel zap with select av service return sync ok */
#define LiveChannelZap_with_select_av_async_Test_case	"[2.24] ILive channel zap with select av service return async"
/*!<@brief channel zap with select av service return async ok */
#define LiveChannelZap_with_select_av_err_sync_Test_case	"[2.25] ILive channel zap with select av service return err sync"
/*!<@brief channel zap with select av service return sync error */
/* Fast Channel zap end */

/* @} */
/** @addtogroup LIVE_ADVANCE_TESTS */
/* @{ */

#define LiveAdvanceCases Tests to be added here

/* @} */

/** @addtogroup LIVE_EDGE_TESTS */
/* @{ */

#define LiveEdgeCases Tests to be added here

/* @} */


/* @} */

/*****************************************************************************\
  \PLAY_TESTS
\*****************************************************************************/

/**
  @defgroup PLAY_TESTS [3] Play Tests
   @brief Test play.c module and panel which handles the logic of playing
   an event file.@n This tests check play without RB.@n
 */

/** @addtogroup PLAY_TESTS */
/* @{ */

/** @addtogroup PLAY_BASIC_TESTS */
/* @{ */


#define PlayStart_Test_case_1	"3.1.1 Test Play started with normal conditions"
/*!<@brief This test case tests start of play under normal conditions.We insert a dummy record in the catalog and try to play it.
Ensuring in the last that the play has started.*/

#define PlayStart_Test_case_2	"3.1.2 Test Play started with Playback Disabled"
/*!<@brief This test case tests start of play with Playback Disabled.We insert a dummy record in the catalog and try to play it.
An error is expected.*/


#define PlayStart_Test_case_3	"3.1.3 Test Play started with Pvr Disabled"
/*!<@brief This test case tests start of play with Pvr Disabled.We insert a dummy record in the catalog and try to play it.
An error is expected.*/

#define PlayStart_Test_case_4	"3.1.4 Test Playback the already playing event"
/*!<@brief This test case tests the failure to playback the already playing event.We insert a dummy record in the catalog and play it 2 times. Second time playback is before the end of first time playback.
An error is expected.*/

#define PlayStart_Test_case_5	"3.1.5 Test Playback an event and stop with invalid stop mode"
/*!<@brief This test case tests the start of play and stop with an invalid stop mode.We insert a dummy record in the catalog and play it then stop it with an invalid stop mode.
An error is expected.*/

#define PlayStart_Test_case_6	"3.1.6 Test Playback an event and update the stop mode"
/*!<@brief This test case tests the start of play and update the stop mode.We insert a dummy record in the catalog and play it then change the stop mode.
Ensure that the stop mode has been changed.*/

#define PlayStart_Test_case_7	"3.1.7 Playback an event and test all the get functions"
/*!<@brief This test case tests the start of play and test all the get functions.We insert a dummy record in the catalog and play it then test all the get functions.*/

#define PlayStart_Test_case_8	"3.1.8 Playback an event and test asynchronous call to get position"
/*!<@brief This test case tests the start of play and test asynchronous call to get position.*/

#define PlayStart_Test_case_9	"3.1.9 Test Play started with normal conditions using XPVR_StartPlayEx API"
/*!<@brief This test case tests the start of play using XPVR_StartPlayEx API*/

#define PlayStart_Test_case_10	"3.1.10 Test Play started with XPVR_PlayParams set of API"
/*!<@brief This test case tests the start of play using XPVR_PlayParams set of  API*/

#define PlayStart_Test_case_11	"3.1.11 Test Miscellaneous play and pvr functions"
/*!<@brief This test case tests the start of play using XPVR_PlayParams set of  API*/

#define PlayStart_Test_case_12	"3.1.12 Playback an event and test beginning of file reached"
/*!<@brief This test case tests playback reaching beginning of file*/

#define PlayStart_Test_case_13	"3.1.13 Playback an event and test end of file reached"
/*!<@brief This test case tests playback reaching end of file*/

#define PlayStart_Test_case_14	"3.1.14 Test Play started with normal conditions using XPVR_StartPlayProgramEx API for MR-DVR"
/*!<@brief This test case tests the start of play using XPVR_StartPlayProgramEx API for MR-DVR*/

#define PlayStart_Test_case_15	"3.1.15 Playback an event and test end of buffer scenario for MR-DVR"
/*!<@brief This test case tests the MR-DVR playback reaching end of buffer due to network bandwidth issue*/

#define PlaySetSpeed_Test_case_1   "3.2.1 Test Play Started and change the speed Synchronously"
/*!<@brief This test case tests start of play under normal conditions with change of speed with success.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the speed is changed and then ensure that the speed is changed. */

#define PlaySetSpeed_Test_case_2   "3.2.2 Test Play Started and change the speed with Invalid Xconnection"
/*!<@brief This test case tests start of play under normal conditions with change of speed with invalid xconnection.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the speed is changed with invalid xconn, an error message is expected */

#define PlaySetSpeed_Test_case_3   "3.2.3 Test Play Started and change the speed with event not running"
/*!<@brief This test case tests start of play under normal conditions with change of speed with event not running.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started and stopped after which the speed is changed, an error message is expected */

#define PlaySetSpeed_Test_case_4   "3.2.4 Test Play Started and change the speed Asynchronously"
/*!<@brief This test case tests start of play under normal conditions with change of speed Asynchronously with success.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the speed is changed and then ensure that the speed is changed. */

#define PlaySetPosition_Test_case_1   "3.3.1 Test Play Started and change the position"
/*!<@brief This test case tests start of play under normal conditions with change of position with success.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the position is changed and then ensure that the position is changed. */

#define PlaySetPosition_Test_case_2   "3.3.2 Test Play Started and change the position with Invalid Xconnection"
/*!<@brief This test case tests start of play under normal conditions with change of position with invalid xconnection.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the position is changed with invalid xconn, an error message is expected */

#define PlaySetPosition_Test_case_3   "3.3.3 Test Play Started and change the position with event not running"
/*!<@brief This test case tests start of play under normal conditions with change of position with event not running.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started and stopped after which the position is changed, an error message is expected */


#define PlaySetPosition_Test_case_4   "3.3.4 Test Play Started and change the position Asynchronously"
/*!<@brief This test case tests start of play under normal conditions with change of position Asynchronously with success.We insert a dummy record in the catalog and try to play it.
Ensuring that the play started after which the position is changed and then ensure that the position is changed. */

/* @} */

/** @addtogroup PLAY_ADVANCE_TESTS */
/* @{ */

#define PlayAdvanceCases Tests to be added here

/* @} */

/** @addtogroup PLAY_EDGE_TESTS */
/* @{ */

#define PlayEdgeCases Tests to be added here

/* @} */

/* @} */

/*****************************************************************************\
  \RECORD_TESTS
\*****************************************************************************/

/**
  @defgroup RECORD_TESTS [4] Record Tests
   @brief Test record.c module and panel which handles the logic of recording
   an event file.@n This tests check record without RB.@n 
 */

/** @addtogroup RECORD_TESTS */
/* @{ */

	/** @addtogroup RECORD_BASIC_TESTS */
	/* @{ */

	#define RecordStart_Test_case1  "[4.1] Test Recording (Tuner:assigned,Disc:assigned,xconn:sync)"
    /*!<@brief This test case test start of recording when tuner and disk are assigned successfully and connection is made synchronously.
	    We insert a dummy booking in the catalog and try to start recordingon that file. Then setting some hard coded values for SGT, Duration and EGT we try to check if proper states are followed.
	    We check for 5 states PRE_TUNE,SGT,BODY,EGT and PAST_EGT*/
    
	#define RecordStart_Test_case2  "[4.2] Test Recording with recording Available"
	    /*!<@brief This test case test start of recording when the middleware doesnot allow the recording to start. An error is Expected*/

	#define RecordStart_Test_case3  "[4.3] Test Recording with Tuner conflict"
	    /*!<@brief This test case test start of recording with tuner booking conflict resolved by the user by cancelling this recording. An error is Expected*/

	#define RecordStart_Test_case4  "[4.4] Test Recording with Disk full"
	    /*!<@brief This test case test the scenario in which recording falis due to Disk full. An error is Expected*/   
	
	#define RecordStart_Test_case5  "[4.5] Test Recording with recording Disable"
	    /*!<@brief This test case test the record start when recording is disabled. An error is Expected*/ 

	#define RecordStart_Test_case6  "[4.6] Utils Stubs"
	    /*!<@brief Utils Stubs*/ 

	/* @} */
	
/** @addtogroup RECORD_ADVANCE_TESTS */
/* @{ */

#define RecordAdvanceCases Tests to be added here

/* @} */

/** @addtogroup RECORD_EDGE_TESTS */
/* @{ */

#define RecordEdgeCases Tests to be added here

/* @} */

/* @} */

/*****************************************************************************\
  \RB_TESTS
\*****************************************************************************/

/**
  @defgroup RB_TESTS [5] Review Buffer Tests
   @brief Test review buffer functionally, c&s mechanism, and their many edge cases.@n
 */

/** @addtogroup RB_TESTS */
/* @{ */

/** @addtogroup RB_BASIC_TESTS */
/* @{ */

#define RB_TESTS_1	"[5.1] RB start (on non-SFRB)" /*!< @brief TODO [5.1] */
#define RB_TESTS_2	"[5.2] RB start (on SFRB)" /*!< @brief TODO [5.2] */
#define RB_TESTS_3	"[5.3] RB stop (on non-SFRB)" /*!< @brief TODO [5.3] */
#define RB_TESTS_4	"[5.4] RB stop (on SFRB)" /*!< @brief TODO [5.4] */
#define RB_TESTS_5	"[5.5] RB Cut (on SFRB)" /*!< @brief TODO [5.5] */
#define RB_TESTS_6	"[5.6] RB C&S (on SFRB)" /*!< @brief TODO [5.6] */

/* @} */

/** @addtogroup RB_ADVANCE_TESTS */
/* @{ */

#define RBAdvanceCases Tests to be added here

/* @} */

/** @addtogroup RB_EDGE_TESTS */
/* @{ */

#define RBEdgeCases Tests to be added here

/* @} */	

/* @} */

/*****************************************************************************\
  \RB_PLAY_TESTS
\*****************************************************************************/

/**
  @defgroup RB_PLAY_TESTS [6] Review Buffer with play Tests
   @brief Test play on RB, and Split mechanism.@n
 */

/** @addtogroup RB_PLAY_TESTS */
/* @{ */

/** @addtogroup RB_PLAY_BASIC_TESTS */
/* @{ */

#define RB_PLAY_TESTS_1	"[6.1] RB Play start" /*!< @brief TODO [6.1] */
#define RB_PLAY_TESTS_2	"[6.2] RB Play stop" /*!< @brief TODO [6.2] */
#define RB_PLAY_TESTS_3	"[6.3] RB Play, RB stop" /*!< @brief TODO [6.3] */
#define RB_PLAY_TESTS_4	"[6.4] RB Split start" /*!< @brief TODO [6.4] */
#define RB_PLAY_TESTS_5	"[6.5] RB Split stop" /*!< @brief TODO [6.5] */
#define RB_PLAY_TESTS_6	"[6.6] RB Split, RB stop" /*!< @brief TODO [6.6] */
/* @} */

/** @addtogroup RB_PLAY_ADVANCE_TESTS */
/* @{ */

#define RBPlayAdvanceCases Tests to be added here

/* @} */

/** @addtogroup RB_PLAY_EDGE_TESTS */
/* @{ */

#define RBPlayEdgeCases Tests to be added here

/* @} */

/* @} */



/*****************************************************************************\
  \PVR_CLEANUP_TESTS
\*****************************************************************************/

/**
  @defgroup PVR_CLEANUP_TESTS [7] Cleanup scenarios Tests
   @brief Test the cleanup mechanism, in pvr, pvr_cleanup & pvr_recover.@n
 */

/** @addtogroup PVR_CLEANUP_TESTS */
/* @{ */

/** @addtogroup CLEANUP_BASIC_TESTS */
/* @{ */

#define PVR_CLEANUP_TESTS_1	"[7.1] Cleanup (nothing to clean)" /*!< @brief TODO [7.1] */
#define PVR_CLEANUP_TESTS_2 "[7.2] Cleanup (clean events, recordings & RB)" /*!< @brief TODO [7.2] */
#define PVR_CLEANUP_TESTS_3 "[7.3] Recover RB and/or Recordings and Cleanup" /*!< @brief TODO [7.3] */
/* @} */

/** @addtogroup CLEANUP_ADVANCE_TESTS */
/* @{ */

#define PVRCleanupAdvanceCases Tests to be added here

/* @} */

/** @addtogroup CLEANUP_EDGE_TESTS */
/* @{ */

#define PVRCleanupEdgeCases Tests to be added here

/* @} */

/* @} */

/*****************************************************************************\
  \PVR_MISC_TESTS
\*****************************************************************************/

/**
  @defgroup PVR_MISC_TESTS [8] miscellaneous tests
   @brief Test some peripheral project specific mechanisms
   & rarly changes/affected code.@n
 */

/** @addtogroup PVR_MISC_TESTS */
/* @{ */

/** @addtogroup MISC_BASIC_TESTS */
/* @{ */

#define PVR_MISC_TESTS_1	"[8.1] PPC" /*!< @brief TODO [8.1] */
#define PVR_MISC_TESTS_2	"[8.2] DTune" /*!< @brief TODO [8.2] */
/* @} */

/** @addtogroup MISC_ADVANCE_TESTS */
/* @{ */

#define MiscAdvanceCases Tests to be added here

/* @} */

/** @addtogroup MISC_EDGE_TESTS */
/* @{ */

#define MiscEdgeCases Tests to be added here

/* @} */

/* @} */


/*****************************************************************************\
  \TRANSCODE_TESTS
\*****************************************************************************/

/**
  @defgroup TRANSCODE_TESTS [9] transcoding tests
   @brief Test the transcoding module functionality.@n
 */

/** @addtogroup TRANSCODE_TESTS */
/* @{ */

/** @addtogroup TRANSCODE_TESTS */
/* @{ */

#define TranscodeStart_Test_case_1	"[9.1] Test transcode start with normal conditions" 
#define TranscodeStart_Test_case_2	"[9.2] Test transcode start with Transcode Disabled" 
#define TranscodeStart_Test_case_3	"[9.3] Test transcode start with already completed"
#define TranscodeStart_Test_case_4	"[9.4] Test transcode start with already transcode on same program" 
#define TranscodeStart_Test_case_5	"[9.5] Test transcode EOF notification handling" 
#define TranscodeStart_Test_case_6	"[9.6] Test transcode start with decoder unavailable"
#define TranscodeStart_Test_case_7	"[9.7] Test transcode start with disk unavailable" 
#define TranscodeStart_Test_case_8	"[9.8] Test transcode decoder unavalible while running" 
#define TranscodeStart_Test_case_9	"[9.9] Test transcode start with decoder unavailable and stop immediately" 
#define TranscodeStart_Test_case_10	"[9.10] Test transcode stopped due to error" 
#define TranscodeStart_Test_case_11	"[9.11] Test transcode start with disk unavailable in disk mode warn" 
#define TranscodeStart_Test_case_12	"[9.12] Test transcode recovery" 
#define TranscodeStart_Test_case_13	"[9.13] Test transcode decoder unavalible while running and stop immediately" 
#define TranscodeStart_Test_case_14	"[9.14] Test transcode in recovery to suspend and in recovery to stop" 

/* @} */



#endif /* XPVR_TEST_DESCRIPTION_H */

