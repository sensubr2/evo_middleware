/*******************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

=================================================================================
Description:
~~~~~~~~~~~~

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xporting.h"
#include "devmgr.h"
#include "harmutil.h"
#include "xtvfsapi.h"
#include "string.h"
#include "type.h"
#include "lowleveltests.h"
#include "llt-streaming.h"
#include "llt-fs.h"
#include "llt-pdl.h"
#include "llt_vgc.h"
#ifdef LLT_DRM
#include "drmagent.h"
#endif

#include "system_common.h"

/* For the NDSCOM stubs */
#include "ndscomglue.h"
#include "msl_srv_avds.h"
/******************************************************************************\
\Definitions
\******************************************************************************/
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif
#define RUNTIME_CI_INI_FILE          "DroidRunTimeConfig.ini"
#define MAX_PATH_SIZE                   100

extern char single_Test_Name[100];
extern int single_Test_Mode;
int number_of_tests=0;



XDEBUG_DEFINE_VAR(LLT)
XDEBUG_DEFINE_FILE(__FILE__, LLT)

/*****************************************************************************\
\Constants
\*****************************************************************************/
static const char *LLT_VersionString = "@(#) " __FILE__ " " __DATE__ "@" __TIME__ " " SYSTEM;

/*****************************************************************************\
\Variables
\*****************************************************************************/
#define DEFINE_TEST(name, function) {function, E_LLT_TEST_STATUS_NOT_RUN, name},
XSTATUS LLT_GetFileLength (char* filePath, XI64 *pFileLength);
XSTATUS LLT_GetPosition(XCONNECTION xcon, XULONG* position);
void LLT_Create_XML_Results(void);

LLT_TEST_DATA Test_Data[] =
{ 

/*
#ifdef MGW_CLIENT
			DEFINE_TEST("LLT_STR_MGW_CLIENT_LIVE", LLT_STR_MGW_CLIENT_LIVE)
#else
	
			DEFINE_TEST("LLT_GATEWAY_LIVE_STREAM", LLT_GATEWAY_LIVE_STREAM)
#endif

*/

#ifdef LLT_MGW
DEFINE_TEST("LLT_MGW_LIVE_CLEAR_STREAM_IPCLIENT", LLT_MGW_LIVE_CLEAR_STREAM_IPCLIENT)
DEFINE_TEST("LLT_MGW_LIVE_CLEAR_STREAM_GATEWAY", LLT_MGW_LIVE_CLEAR_STREAM_GATEWAY)

DEFINE_TEST("LLT_MGW_LIVE_CA_STREAM_IPCLIENT", LLT_MGW_LIVE_CA_STREAM_IPCLIENT)
DEFINE_TEST("LLT_MGW_LIVE_CA_STREAM_GATEWAY", LLT_MGW_LIVE_CA_STREAM_GATEWAY)
#endif


#if defined LLT_DRM
//DEFINE_TEST("LLT_DRM_GetPurchaseHistory",LLT_DRM_GetPurchaseHistory)
DEFINE_TEST("LLT_TEST_DRM_Activate",LLT_TEST_DRM_Activate)
DEFINE_TEST("LLT_TEST_DRM_HN_INTERNAL_SAC",LLT_TEST_DRM_HN_INTERNAL_SAC)
DEFINE_TEST("LLT_TEST_DRM_HN_Proximity",LLT_TEST_DRM_HN_Proximity)
DEFINE_TEST("LLT_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR",LLT_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR)
DEFINE_TEST("LLT_VGC_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR",LLT_VGC_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR)
DEFINE_TEST("LLT_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END",LLT_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END)
DEFINE_TEST("LLT_VGC_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END",LLT_VGC_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END)
//DEFINE_TEST("LLT_VGC_DRM_Renewal_And_Terminate_ASTRO",LLT_VGC_DRM_Renewal_And_Terminate_ASTRO)

DEFINE_TEST("LLT_DRM_GetEchoMessage_YES_SGW_SIMULATOR",LLT_DRM_GetEchoMessage_YES_SGW_SIMULATOR)
DEFINE_TEST("LLT_VGC_DRM_GetEchoMessage_YES_SGW_SIMULATOR",LLT_VGC_DRM_GetEchoMessage_YES_SGW_SIMULATOR)
DEFINE_TEST("LLT_DRM_GetEchoMessage_YES_E2E_HEAD_END",LLT_DRM_GetEchoMessage_YES_E2E_HEAD_END)
DEFINE_TEST("LLT_VGC_DRM_GetEchoMessage_YES_E2E_HEAD_END",LLT_VGC_DRM_GetEchoMessage_YES_E2E_HEAD_END)

#ifdef LLT_DRM_OTT 
DEFINE_TEST("LLT_STR_VOD_PLAYREADY",LLT_STR_VOD_PLAYREADY)
DEFINE_TEST("LLT_STR_LIVE_OTT_DSAM_VOD",LLT_STR_LIVE_OTT_DSAM_VOD)
DEFINE_TEST("LLT_STR_LIVE_OTT_DSAM_VOD_PAUSE_RESUME",LLT_STR_LIVE_OTT_DSAM_VOD_PAUSE_RESUME)
DEFINE_TEST("LLT_STR_LIVE_OTT_DSAM_VOD_JUMP",LLT_STR_LIVE_OTT_DSAM_VOD_JUMP)
DEFINE_TEST("LLT_STR_LIVE_OTT_DSAM_VOD_MULTI_PLAYBACK",LLT_STR_LIVE_OTT_DSAM_VOD_MULTI_PLAYBACK)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_POLARITY", LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_POLARITY)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_PAUSE_RESUME",LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_PAUSE_RESUME)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_JUMP",LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_JUMP)
//DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_CHANNEL_CHANGE",LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_CHANNEL_CHANGE)
//DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_ENCRYPTED", LLT_STR_LIVE_OTT_DRM_ENCRYPTED)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_ENCRYPTED_PAUSE_RESUME", LLT_STR_LIVE_OTT_DRM_ENCRYPTED_PAUSE_RESUME)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_ENCRYPTED_JUMP", LLT_STR_LIVE_OTT_DRM_ENCRYPTED_JUMP)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_ENCRYPTED_CHANNEL_CHANGE", LLT_STR_LIVE_OTT_DRM_ENCRYPTED_CHANNEL_CHANGE)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_ENCRYPTED_POLARITY", LLT_STR_LIVE_OTT_DRM_ENCRYPTED_POLARITY)
DEFINE_TEST("LLT_STR_CA_ENCRYPTED_LIVE_USING_VG_SESSION", LLT_STR_CA_ENCRYPTED_LIVE_USING_VG_SESSION)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_VOD", LLT_STR_LIVE_OTT_DRM_VOD)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_LIVE_VOD",LLT_STR_LIVE_OTT_DRM_LIVE_VOD)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_VOD_PAUSE_RESUME",LLT_STR_LIVE_OTT_DRM_VOD_PAUSE_RESUME)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_VOD_JUMP",LLT_STR_LIVE_OTT_DRM_VOD_JUMP)
DEFINE_TEST("LLT_STR_LIVE_OTT_DRM_VOD_MULTI_PLAYBACK",LLT_STR_LIVE_OTT_DRM_VOD_MULTI_PLAYBACK)
#endif

#else

DEFINE_TEST("LLT_UDP_STR_Basic_MP2_HIGH",LLT_UDP_STR_Basic_MP2_HIGH)//-------------------------------->>>>>>>>>>>>>>>>>>>>>>>>>>>>>>  get multicast
DEFINE_TEST ("LLT_UDP_STR_Channel_Change_IP_2_IP",LLT_UDP_STR_Channel_Change_IP_2_IP)// tested with multicast
DEFINE_TEST ("LLT_UDP_STR_Channel_Change_DSAT_2_IP",LLT_UDP_STR_Channel_Change_DSAT_2_IP)// tested with multicast
DEFINE_TEST ("LLT_UDP_STR_Channel_Change_IP_2_DSAT",LLT_UDP_STR_Channel_Change_IP_2_DSAT) // tested with multicast

//DEFINE_TEST ("Run_testMe_MP2_CLR_LOW",Run_testMe_MP2_CLR_LOW)
#if defined LLT_DTT
 DEFINE_TEST ("TEST_START_STOP_DTT_Channel_Low",TEST_START_STOP_DTT_Channel_Low)//...........................passed with MS_12.0.31 OK (OK = tested also with Get_DTT_Extra_stream_Config funmction)
 // DEFINE_TEST ("TEST_START_STOP_DTT_Channel_High",TEST_START_STOP_DTT_Channel_High)//.........................passed with MS_12.0.31
 // DEFINE_TEST ("TEST_START_STOP_DTT_Channel_AudioOnly",TEST_START_STOP_DTT_Channel_AudioOnly)//...............passed with MS_12.0.31
 DEFINE_TEST ("TEST_START_STOP_DTT_Channel_REPETITIVELY",TEST_START_STOP_DTT_Channel_REPETITIVELY)//..........passed with MS_12.0.31
  //DEFINE_TEST ("TEST_Disconnect_Reconnect_dtt_USB",TEST_Disconnect_Reconnect_dtt_USB)//.......................passed with MS_12.0.31 OK
  //DEFINE_TEST ("TEST_Channel_Change_DTT_to_DSAT",TEST_Channel_Change_DTT_to_DSAT)//...........................passed with MS_12.0.31 OK
  //DEFINE_TEST ("TEST_Channel_Change_DSAT_to_DTT",TEST_Channel_Change_DSAT_to_DTT)//...........................passed with MS_12.0.31 OK
  DEFINE_TEST ("TEST_Channel_Change_DTT_to_DTT",TEST_Channel_Change_DTT_to_DTT)//.............................passed with MS_12.0.31 OK with diffrents param passed with the sasme parameters 28.8.12 
  //DEFINE_TEST ("TEST_Channel_Change_DTT_to_DSAT_REPETITIVELY",TEST_Channel_Change_DTT_to_DSAT_REPETITIVELY)//.passed with MS_12.0.31 OK
 // DEFINE_TEST ("TEST_Channel_Change_DSAT_to_DTT_REPETITIVELY",TEST_Channel_Change_DSAT_to_DTT_REPETITIVELY)//.passed with MS_12.0.31
 DEFINE_TEST ("TEST_Channel_Change_DTT_to_DTT_REPETITIVELY",TEST_Channel_Change_DTT_to_DTT_REPETITIVELY)//.......passed with MS_12.0.31 OK
//DEFINE_TEST ("TEST_DTT_Rec_PlayBack_Low",TEST_DTT_Rec_PlayBack_Low)//.......................................passed with MS_12.0.31 OK
 // DEFINE_TEST ("TEST_DTT_Rec_PlayBack_High",TEST_DTT_Rec_PlayBack_High)//.....................................passed with MS_12.0.31
 // DEFINE_TEST ("TEST_DTT_Rec_PlayBack_AudioOnly",TEST_DTT_Rec_PlayBack_AudioOnly)//...........................passed with MS_12.0.31
  ////DEFINE_TEST ("TEST_DTT_Rec_PlayBack_Pause_Resume_TM",TEST_DTT_Rec_PlayBack_Pause_Resume_TM)//...............passed with MS_12.0.31 OK
  ////DEFINE_TEST ("TEST_DTT_Rec_PlayBack_REPETITIVELY",TEST_DTT_Rec_PlayBack_REPETITIVELY)//.....................passed with MS_12.0.31 OK

  //DEFINE_TEST ("Test_2SR_DTT_foreground_Sat_background",Test_2SR_DTT_foreground_Sat_background)//.....................passed with MS_12.0.31 OK
  //DEFINE_TEST ("Test_2SR_Sat_foreground_DTT_background",Test_2SR_Sat_foreground_DTT_background)//.....................passed with MS_12.0.31 OK
 
 
 
 //DEFINE_TEST ("Test_Rec_Disconnect_Reconnect_USB_DTT",Test_Rec_Disconnect_Reconnect_USB_DTT)//ready for test
 //DEFINE_TEST ("Test_Rec_DTT_Signal_loss",Test_Rec_DTT_Signal_loss)// not in the scope right now
 //DEFINE_TEST ("Test_Rec_DTT_Signal_low",Test_Rec_DTT_Signal_low)// not in the scope right now
   //DEFINE_TEST ("Test_Rec_Playback_DTT_Overnight_High_Bitrate",Test_Rec_Playback_DTT_Overnight_High_Bitrate)//.....................passed with MS_12.0.31 OK
 //DEFINE_TEST ("Test_Rec_PlayBack_Overnight_2SR_DTT_And_Sat",Test_Rec_PlayBack_Overnight_2SR_DTT_And_Sat)
#endif


//DEFINE_TEST ("testMe",testMe)
#if defined LLT_OTT

//DEFINE_TEST("LLT_HTTP_STR_W_OTHER_ACTIVITIES",LLT_HTTP_STR_W_OTHER_ACTIVITIES) //2SR record sat live ott

//CI tests:
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_VOD",LLT_HTTP_STR_Start_Stop_MP2_VOD)  //OTT Ready for CI 10/9/12
//DEFINE_TEST("LLT_HTTP_STR_jump_5_Min_FRD_AVC_SD_VOD_CLR",LLT_HTTP_STR_jump_5_Min_FRD_AVC_SD_VOD_CLR) //OTT Ready for CI 10/9/12
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_VOD_SCR",LLT_HTTP_STR_Start_Stop_MP2_VOD_SCR)  // scrambled vod //OTT Ready for CI 14/11/12
//DEFINE_TEST("LLT_HTTP_STR_jump_5_Min_FRD_MP2_VOD_SCR",LLT_HTTP_STR_jump_5_Min_FRD_MP2_VOD_SCR)//OTT Ready for CI 15/11/12
//DEFINE_TEST ("LLT_HTTP_STR_Channel_Change_IP_2_IP",LLT_HTTP_STR_Channel_Change_IP_2_IP)

//under testing




//Start_Stop:
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_SCR",LLT_HTTP_STR_Start_Stop_MP2_SCR)	
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_CH_3_CLR",LLT_HTTP_STR_Start_Stop_CH_3_CLR)   // clear new encoder
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_LOW",LLT_HTTP_STR_Start_Stop_MP2_LOW) // clear live , CH 2
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_LOW_2",LLT_HTTP_STR_Start_Stop_MP2_LOW_2)  // scrambled live, CH 1

//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_LOW_3",LLT_HTTP_STR_Start_Stop_MP2_LOW_3_SCR)  // terminator - not working, macro blocks.
//DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_HIGH",LLT_HTTP_STR_Start_Stop_MP2_HIGH)

//Channel_Change:
//DEFINE_TEST ("LLT_HTTP_STR_Channel_Change_IP_2_IP",LLT_HTTP_STR_Channel_Change_IP_2_IP)
//DEFINE_TEST ("LLT_HTTP_STR_Channel_Change_DSAT_2_IP",LLT_HTTP_STR_Channel_Change_DSAT_2_IP)
//DEFINE_TEST ("LLT_HTTP_STR_Channel_Change_IP_2_DSAT",LLT_HTTP_STR_Channel_Change_IP_2_DSAT)

//Pause_Resume:
//DEFINE_TEST("LLT_HTTP_STR_Pause_Resume_MP2_VOD",LLT_HTTP_STR_Pause_Resume_MP2_VOD)//avi--------------------- vod back to the future
//DEFINE_TEST("LLT_HTTP_STR_Pause_Resume_MP2_LOW_2",LLT_HTTP_STR_Pause_Resume_MP2_LOW_2)//ott scr live  avi
//DEFINE_TEST("LLT_HTTP_STR_Pause_Resume_MP2_LOW",LLT_HTTP_STR_Pause_Resume_MP2_LOW)//ott clr live  avi

//jump:
//DEFINE_TEST("LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW_2",LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW_2) //ott scr live jump 1 minute forward
//DEFINE_TEST("LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW",LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW)////ott clr live jump
//DEFINE_TEST("LLT_HTTP_STR_jump_1_Min_BCWRD_MP2_LOW_2",LLT_HTTP_STR_jump_1_Min_BCWRD_MP2_LOW_2) //ott scr live jump 1 minute backward

//stress_jump:
//DEFINE_TEST("LLT_HTTP_STR_stress_jump_MP2_LOW_2",LLT_HTTP_STR_stress_jump_MP2_LOW_2) //ott scr live jump stress , several values several times
//DEFINE_TEST("LLT_HTTP_STR_stress_jump_MP2_VOD",LLT_HTTP_STR_stress_jump_MP2_VOD) //ott scr live jump stress , several values several times

#endif
//DEFINE_TEST("LLT_STR_Start_Stop_2SR_SD_SD", LLT_STR_Start_Stop_2SR_SD_SD)
//DEFINE_TEST("LLT_STR_Basic_2SR_SD_SD", LLT_STR_Basic_2SR_SD_SD)//passed
//DEFINE_TEST("LLT_PDL_STR_ASSET4", LLT_PDL_STR_ASSET4)
//DEFINE_TEST("LLT_PDL_PB_ASSET4_1000_1",LLT_PDL_PB_ASSET4_1000_1)
//DEFINE_TEST("LLT_STR_Basic_BDL_PREPARE_MDI_MP4",LLT_STR_Basic_BDL_PREPARE_MDI_MP4)

//DEFINE_TEST("LLT_STR_Basic_BDL_PlayBack_MP2",LLT_STR_Basic_BDL_PlayBack_MP2)
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP2_LOW",LLT_HTTP_STR_Basic_MP2_LOW)


// PVR REGRESSION GENERIC TESTS-CLEAR
//
 DEFINE_TEST("LLT_STR_SimpleAppend_MP2_CLR_LOW", LLT_STR_SimpleAppend_MP2_CLR_LOW)	//passed
 DEFINE_TEST("LLT_STR_SSTricks_MP2_CLR_LOW", LLT_STR_SSTricks_MP2_CLR_LOW)//passed
 DEFINE_TEST("LLT_STR_SPTricks_MP2_CLR_LOW", LLT_STR_SPTricks_MP2_CLR_LOW)//passed
 DEFINE_TEST("LLT_STR_NearLive_MP2_CLR_LOW", LLT_STR_NearLive_MP2_CLR_LOW)//passed
 DEFINE_TEST("LLT_STR_TMStress_MP2_CLR_LOW", LLT_STR_TMStress_MP2_CLR_LOW)//passed
 DEFINE_TEST("LLT_STR_StaticCut_MP2_CLR_LOW", LLT_STR_StaticCut_MP2_CLR_LOW) //passed
 DEFINE_TEST("LLT_STR_CutNearPB_MP2_CLR_LOW", LLT_STR_CutNearPB_MP2_CLR_LOW) //passed
 DEFINE_TEST("LLT_STR_DynamicCut_MP2_CLR_LOW", LLT_STR_DynamicCut_MP2_CLR_LOW) //passed
 DEFINE_TEST("LLT_STR_PBOfActiveRec_MP2_CLR_LOW", LLT_STR_PBOfActiveRec_MP2_CLR_LOW) //passed
  DEFINE_TEST("LLT_STR_PBIframeStress_MP2_CLR_LOW", LLT_STR_PBIframeStress_MP2_CLR_LOW)	//passed
 DEFINE_TEST("LLT_STR_Basic_2SR_SD_SD", LLT_STR_Basic_2SR_SD_SD)//passed
 DEFINE_TEST("LLT_STR_SimpleCut_MP2_CLR_LOW", LLT_STR_SimpleCut_MP2_CLR_LOW)//passed
DEFINE_TEST("LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_LOW", LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_LOW) //MS_SET_POSITION ISSUE
 DEFINE_TEST("LLT_STR_2SR_With_Append_SD_SD", LLT_STR_2SR_With_Append_SD_SD)//passed ?
 DEFINE_TEST("LLT_STR_2SR_And_PB_SD_SD", LLT_STR_2SR_And_PB_SD_SD) //passed
 DEFINE_TEST("LLT_STR_Cut_And_Truncate_SD_SD", LLT_STR_Cut_And_Truncate_SD_SD)	//passed
DEFINE_TEST("LLT_STR_Simple_DivideRec_SD_SD", LLT_STR_Simple_DivideRec_SD_SD) //passed 
DEFINE_TEST("LLT_STR_2SR_And_Cut_SD_SD", LLT_STR_2SR_And_Cut_SD_SD) //passed
 DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW", LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW) //passed

//PVR REGRESSION GENERIC TESTS 

//PVR REGRESSION TESTS FOR VIASAT
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_1", LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_1)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_2", LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_2)
//DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_AVC_CLR_NOR", LLT_STR_SimpleAppend_VIASAT_AVC_CLR_NOR)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_CLR", LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_CLR)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_1", LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_1)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_2", LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_2)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_AVC_SCR_NOR", LLT_STR_SimpleAppend_VIASAT_AVC_SCR_NOR)
// DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_SCR", LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_SCR)
//clear 

//DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_1", LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_1)	//passed
// DEFINE_TEST("LLT_STR_SSTricks_VIASAT_MP2_CLR_NOR_1", LLT_STR_SSTricks_VIASAT_MP2_CLR_NOR_1)//passed
// DEFINE_TEST("LLT_STR_SPTricks_VIASAT_MP2_CLR_NOR_1", LLT_STR_SPTricks_VIASAT_MP2_CLR_NOR_1)//passed
// DEFINE_TEST("LLT_STR_NearLive_VIASAT_MP2_CLR_NOR_1", LLT_STR_NearLive_VIASAT_MP2_CLR_NOR_1)//passed
// DEFINE_TEST("LLT_STR_TMStress_VIASAT_MP2_CLR_NOR_1", LLT_STR_TMStress_VIASAT_MP2_CLR_NOR_1)//passed
// DEFINE_TEST("LLT_STR_StaticCut_VIASAT_MP2_CLR_NOR_1", LLT_STR_StaticCut_VIASAT_MP2_CLR_NOR_1) //passed
// DEFINE_TEST("LLT_STR_CutNearPB_VIASAT_MP2_CLR_NOR_1", LLT_STR_CutNearPB_VIASAT_MP2_CLR_NOR_1) //passed
// DEFINE_TEST("LLT_STR_DynamicCut_VIASAT_MP2_CLR_NOR_1", LLT_STR_DynamicCut_VIASAT_MP2_CLR_NOR_1) //passed
// DEFINE_TEST("LLT_STR_PBOfActiveRec_VIASAT_MP2_CLR_NOR_1", LLT_STR_PBOfActiveRec_VIASAT_MP2_CLR_NOR_1) //passed
// //DEFINE_TEST("LLT_STR_PBIframeStress_VIASAT_MP2_CLR_NOR_1", LLT_STR_PBIframeStress_VIASAT_MP2_CLR_NOR_1)	//passed
// DEFINE_TEST("LLT_STR_Basic_2SR_VIASAT_MP2_CLR_NOR_1_NOR_2", LLT_STR_Basic_2SR_VIASAT_MP2_CLR_NOR_1_NOR_2)//passed
// DEFINE_TEST("LLT_STR_SimpleCut_VIASAT_MP2_CLR_NOR_1", LLT_STR_SimpleCut_VIASAT_MP2_CLR_NOR_1)//passed
////DEFINE_TEST("LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_CLR_NOR_1", LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_CLR_NOR_1) //MS_SET_POSITION ISSUE
// DEFINE_TEST("LLT_STR_2SR_With_Append_VIASAT_MP2_CLR_NOR_1_NOR_2", LLT_STR_2SR_With_Append_VIASAT_MP2_CLR_NOR_1_NOR_2)//passed ?
// DEFINE_TEST("LLT_STR_2SR_And_PB_VIASAT_MP2_CLR_NOR_1_NOR_2_AVC_CLR_NOR", LLT_STR_2SR_And_PB_VIASAT_MP2_CLR_NOR_1_NOR_2_AVC_CLR_NOR) //passed
// DEFINE_TEST("LLT_STR_Cut_And_Truncate_VIASAT_MP2_CLR_NOR_1_NOR_2", LLT_STR_Cut_And_Truncate_VIASAT_MP2_CLR_NOR_1_NOR_2)	//passed
//DEFINE_TEST("LLT_STR_Simple_DivideRec_VIASAT_MP2_CLR_NOR_1_NOR_2", LLT_STR_Simple_DivideRec_VIASAT_MP2_CLR_NOR_1_NOR_2) //passed 
//DEFINE_TEST("LLT_STR_2SR_And_Cut_VIASAT_MP2_CLR_NOR_1_NOR_2", LLT_STR_2SR_And_Cut_VIASAT_MP2_CLR_NOR_1_NOR_2) //passed
// DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_CLR_NOR_1", LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_CLR_NOR_1)
//scrambled
DEFINE_TEST("LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_1", LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_1)	//passed
 DEFINE_TEST("LLT_STR_SSTricks_VIASAT_MP2_SCR_NOR_1", LLT_STR_SSTricks_VIASAT_MP2_SCR_NOR_1)//passed
 DEFINE_TEST("LLT_STR_SPTricks_VIASAT_MP2_SCR_NOR_1", LLT_STR_SPTricks_VIASAT_MP2_SCR_NOR_1)//passed
 DEFINE_TEST("LLT_STR_NearLive_VIASAT_MP2_SCR_NOR_1", LLT_STR_NearLive_VIASAT_MP2_SCR_NOR_1)//passed
 DEFINE_TEST("LLT_STR_TMStress_VIASAT_MP2_SCR_NOR_1", LLT_STR_TMStress_VIASAT_MP2_SCR_NOR_1)//passed
 DEFINE_TEST("LLT_STR_StaticCut_VIASAT_MP2_SCR_NOR_1", LLT_STR_StaticCut_VIASAT_MP2_SCR_NOR_1) //passed
 DEFINE_TEST("LLT_STR_CutNearPB_VIASAT_MP2_SCR_NOR_1", LLT_STR_CutNearPB_VIASAT_MP2_SCR_NOR_1) //passed
 DEFINE_TEST("LLT_STR_DynamicCut_VIASAT_MP2_SCR_NOR_1", LLT_STR_DynamicCut_VIASAT_MP2_SCR_NOR_1) //passed
 DEFINE_TEST("LLT_STR_PBOfActiveRec_VIASAT_MP2_SCR_NOR_1", LLT_STR_PBOfActiveRec_VIASAT_MP2_SCR_NOR_1) //passed
 DEFINE_TEST("LLT_STR_PBIframeStress_VIASAT_MP2_SCR_NOR_1", LLT_STR_PBIframeStress_VIASAT_MP2_SCR_NOR_1)	//passed
 DEFINE_TEST("LLT_STR_Basic_2SR_VIASAT_MP2_SCR_NOR_1_NOR_2", LLT_STR_Basic_2SR_VIASAT_MP2_SCR_NOR_1_NOR_2)//passed
 DEFINE_TEST("LLT_STR_SimpleCut_VIASAT_MP2_SCR_NOR_1", LLT_STR_SimpleCut_VIASAT_MP2_SCR_NOR_1)//passed
//DEFINE_TEST("LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_SCR_NOR_1", LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_SCR_NOR_1) //MS_SET_POSITION ISSUE
 DEFINE_TEST("LLT_STR_2SR_With_Append_VIASAT_MP2_SCR_NOR_1_NOR_2", LLT_STR_2SR_With_Append_VIASAT_MP2_SCR_NOR_1_NOR_2)//passed ?
 DEFINE_TEST("LLT_STR_2SR_And_PB_VIASAT_MP2_SCR_NOR_1_NOR_2_AVC_SCR_NOR", LLT_STR_2SR_And_PB_VIASAT_MP2_SCR_NOR_1_NOR_2_AVC_SCR_NOR) //passed
 DEFINE_TEST("LLT_STR_Cut_And_Truncate_VIASAT_MP2_SCR_NOR_1_NOR_2", LLT_STR_Cut_And_Truncate_VIASAT_MP2_SCR_NOR_1_NOR_2)	//passed
DEFINE_TEST("LLT_STR_Simple_DivideRec_VIASAT_MP2_SCR_NOR_1_NOR_2", LLT_STR_Simple_DivideRec_VIASAT_MP2_SCR_NOR_1_NOR_2) //passed 
DEFINE_TEST("LLT_STR_2SR_And_Cut_VIASAT_MP2_SCR_NOR_1_NOR_2", LLT_STR_2SR_And_Cut_VIASAT_MP2_SCR_NOR_1_NOR_2) //passed
 DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_SCR_NOR_1", LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_SCR_NOR_1)
//PVR REGRESSION TESTS FOR VIASAT

//SCRAMBLED PVR REGRESSION TESTS FOR YES

// DEFINE_TEST("LLT_STR_SimpleAppend_YES_MP2_SCR_LOW", LLT_STR_SimpleAppend_YES_MP2_SCR_LOW)
// DEFINE_TEST("LLT_STR_SSTricks_YES_MP2_SCR_LOW", LLT_STR_SSTricks_YES_MP2_SCR_LOW)//passed
 // DEFINE_TEST("LLT_STR_SPTricks_YES_MP2_SCR_LOW", LLT_STR_SPTricks_YES_MP2_SCR_LOW)//passed
 // DEFINE_TEST("LLT_STR_NearLive_YES_MP2_SCR_LOW", LLT_STR_NearLive_YES_MP2_SCR_LOW)//passed
 // DEFINE_TEST("LLT_STR_TMStress_YES_MP2_SCR_LOW", LLT_STR_TMStress_YES_MP2_SCR_LOW)//passed
 // DEFINE_TEST("LLT_STR_StaticCut_YES_MP2_SCR_LOW", LLT_STR_StaticCut_YES_MP2_SCR_LOW) //passed
 // DEFINE_TEST("LLT_STR_CutNearPB_YES_MP2_SCR_LOW", LLT_STR_CutNearPB_YES_MP2_SCR_LOW) //passed
 // DEFINE_TEST("LLT_STR_DynamicCut_YES_MP2_SCR_LOW", LLT_STR_DynamicCut_YES_MP2_SCR_LOW) //passed
 // DEFINE_TEST("LLT_STR_PBOfActiveRec_YES_MP2_SCR_LOW", LLT_STR_PBOfActiveRec_YES_MP2_SCR_LOW) //passed
  // DEFINE_TEST("LLT_STR_PBIframeStress_YES_MP2_SCR_LOW", LLT_STR_PBIframeStress_YES_MP2_SCR_LOW)	//passed
 // DEFINE_TEST("LLT_STR_Basic_2SR_YES_MP2_SCR", LLT_STR_Basic_2SR_YES_MP2_SCR)//passed
 // DEFINE_TEST("LLT_STR_SimpleCut_YES_MP2_SCR_LOW", LLT_STR_SimpleCut_YES_MP2_SCR_LOW)//passed
// DEFINE_TEST("LLT_STR_PBOfActiveRecWithSetPos_YES_MP2_SCR_LOW", LLT_STR_PBOfActiveRecWithSetPos_YES_MP2_SCR_LOW) //MS_SET_POSITION ISSUE
 // DEFINE_TEST("LLT_STR_2SR_With_Append_YES_MP2_SCR", LLT_STR_2SR_With_Append_YES_MP2_SCR)//passed ?
 // DEFINE_TEST("LLT_STR_2SR_And_PB_YES_MP2_SCR", LLT_STR_2SR_And_PB_YES_MP2_SCR) //passed
 // DEFINE_TEST("LLT_STR_Cut_And_Truncate_YES_MP2_SCR_LOW_AND_NOR", LLT_STR_Cut_And_Truncate_YES_MP2_SCR_LOW_AND_NOR)	//passed
// DEFINE_TEST("LLT_STR_Simple_DivideRec_YES_MP2_SCR_LOW_AND_NOR", LLT_STR_Simple_DivideRec_YES_MP2_SCR_LOW_AND_NOR) //passed 
// DEFINE_TEST("LLT_STR_2SR_And_Cut_YES_MP2_SCR", LLT_STR_2SR_And_Cut_YES_MP2_SCR) //passed
 // DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_YES_MP2_SCR_LOW", LLT_STR_PBOfActiveRecFromEOF_YES_MP2_SCR_LOW)
//SCRAMBLED PVR REGRESSION TESTS FOR YES

// for CI ENPAB2 TEMP NONTS&MEDIASHARE 

DEFINE_TEST("LLT_MEDIA_SHARE_BASIC_MP2_LOW",LLT_MEDIA_SHARE_BASIC_MP2_LOW)
DEFINE_TEST("LLT_MEDIA_SHARE_EOF_MP2_LOW",LLT_MEDIA_SHARE_EOF_MP2_LOW)
DEFINE_TEST("LLT_NON_TS_BASIC_AVC_AAC_IN_MP4",LLT_NON_TS_BASIC_AVC_AAC_IN_MP4)
DEFINE_TEST("LLT_NON_TS_EOF_AVC_AAC_IN_MP4",LLT_NON_TS_EOF_AVC_AAC_IN_MP4)

// for CI ENPAB2 TEMP NONTS&MEDIASHARE
#if defined LLT_MEDIA_SHARE
 
 // DEFINE_TEST("LLT_MEDIA_SHARE_BASIC_MP2_LOW",LLT_MEDIA_SHARE_BASIC_MP2_LOW)
 // DEFINE_TEST("LLT_MEDIA_SHARE_EOF_MP2_LOW",LLT_MEDIA_SHARE_EOF_MP2_LOW)
 // DEFINE_TEST("LLT_MEDIA_SHARE_GET_POSITION_MP2_LOW",LLT_MEDIA_SHARE_GET_POSITION_MP2_LOW)
 // DEFINE_TEST("LLT_MEDIA_SHARE_START_FROM_LAST_VIEWED_TIME_POSITION_MP2_LOW",LLT_MEDIA_SHARE_START_FROM_LAST_VIEWED_TIME_POSITION_MP2_LOW)
 // DEFINE_TEST("LLT_MEDIA_SHARE_TRICK_MODES_MP2_LOW",LLT_MEDIA_SHARE_TRICK_MODES_MP2_LOW)
 // DEFINE_TEST("LLT_MEDIA_SHARE_UNDERFLOWS_MP4_HIGH",LLT_MEDIA_SHARE_UNDERFLOWS_MP4_HIGH)
 
#endif
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP2_LOW",LLT_HTTP_STR_Basic_MP2_LOW)
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP2_LOW",LLT_HTTP_STR_Basic_MP2_LOW)
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP2_HIGH",LLT_HTTP_STR_Basic_MP2_HIGH)
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP4_LOW",LLT_HTTP_STR_Basic_MP4_LOW)
//DEFINE_TEST("LLT_HTTP_STR_Basic_MP4_HIGH",LLT_HTTP_STR_Basic_MP4_HIGH)
//DEFINE_TEST("LLT_HTTP_STR_Performance_Testing_MP2_LOW",LLT_HTTP_STR_Performance_Testing_MP2_LOW)
//DEFINE_TEST("LLT_HTTP_STR_Performance_Testing_MP2_HIGH",LLT_HTTP_STR_Performance_Testing_MP2_HIGH)
//DEFINE_TEST("LLT_HTTP_STR_Performance_Testing_Playback_MP2_HIGH",LLT_HTTP_STR_Performance_Testing_Playback_MP2_HIGH)
//DEFINE_TEST("LLT_HTTP_STR_With_2SR_MP2_HIGH",LLT_HTTP_STR_With_2SR_MP2_HIGH)
//DEFINE_TEST("LLT_HTTP_STR_With_2SR_MP2_LOW",LLT_HTTP_STR_With_2SR_MP2_LOW)

#if defined LLT_OTT

DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_VOD",LLT_HTTP_STR_Start_Stop_MP2_VOD)  //OTT Ready for CI 10/9/12
DEFINE_TEST("LLT_HTTP_STR_jump_5_Min_FRD_AVC_SD_VOD_CLR",LLT_HTTP_STR_jump_5_Min_FRD_AVC_SD_VOD_CLR) //OTT Ready for CI 10/9/12
DEFINE_TEST("LLT_HTTP_STR_Start_Stop_MP2_VOD_SCR",LLT_HTTP_STR_Start_Stop_MP2_VOD_SCR)  // scrambled vod //OTT Ready for CI 14/11/12
DEFINE_TEST("LLT_HTTP_STR_jump_5_Min_FRD_MP2_VOD_SCR",LLT_HTTP_STR_jump_5_Min_FRD_MP2_VOD_SCR)//OTT Ready for CI 15/11/12
DEFINE_TEST ("LLT_HTTP_STR_Channel_Change_IP_2_IP",LLT_HTTP_STR_Channel_Change_IP_2_IP)////OTT Ready for CI 15/11/12

#endif 
#if defined LLT_NON_TS
// DEFINE_TEST("LLT_NON_TS_BASIC_AVC_AAC_IN_MP4",LLT_NON_TS_BASIC_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_BASIC_10mbps_AVC_MP3_IN_TS",LLT_NON_TS_BASIC_10mbps_AVC_MP3_IN_TS)
// DEFINE_TEST("LLT_NON_TS_EOF_AVC_AAC_IN_MP4",LLT_NON_TS_EOF_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_GET_POSITION_AVC_AAC_IN_MP4",LLT_NON_TS_GET_POSITION_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_TRICK_MODES_AVC_AAC_IN_MP4",LLT_NON_TS_TRICK_MODES_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_TRANSITIONS_AVC_AAC_IN_MP4",LLT_NON_TS_TRANSITIONS_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_JUMPS_AVC_AAC_IN_MP4",LLT_NON_TS_JUMPS_AVC_AAC_IN_MP4)
// DEFINE_TEST("LLT_NON_TS_GET_DURATION_AVC_AAC_IN_MP4",LLT_NON_TS_GET_DURATION_AVC_AAC_IN_MP4)

#endif
#endif
//DEFINE_TEST("LLT_STR_PBSpeedTransitionFromZero_MP2_CLR_LOW", LLT_STR_PBSpeedTransitionFromZero_MP2_CLR_LOW) 
//DEFINE_TEST("LLT_STR_PBSpeedTransition_MP2_CLR_LOW", LLT_STR_PBSpeedTransition_MP2_CLR_LOW)  
/*DEFINE_TEST("LLT_STR_Basic_2SR_SD_SD", LLT_STR_Basic_2SR_SD_SD)
DEFINE_TEST("LLT_STR_2SR_And_PB_SD_SD", LLT_STR_2SR_And_PB_SD_SD)	
DEFINE_TEST("LLT_STR_2SR_And_Cut_SD_SD", LLT_STR_2SR_And_Cut_SD_SD)
DEFINE_TEST("LLT_STR_SSTricks_MP2_CLR_LOW", LLT_STR_SSTricks_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_SPTricks_MP2_CLR_LOW", LLT_STR_SPTricks_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_NearLive_MP2_CLR_LOW", LLT_STR_NearLive_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_TMStress_MP2_CLR_LOW", LLT_STR_TMStress_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_SimpleCut_MP2_CLR_LOW", LLT_STR_SimpleCut_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_StaticCut_MP2_CLR_LOW", LLT_STR_StaticCut_MP2_CLR_LOW) 
DEFINE_TEST("LLT_STR_CutNearPB_MP2_CLR_LOW", LLT_STR_CutNearPB_MP2_CLR_LOW) 
DEFINE_TEST("LLT_STR_2SR_With_Append_SD_SD", LLT_STR_2SR_With_Append_SD_SD) 
DEFINE_TEST("LLT_STR_Cut_And_Truncate_SD_SD", LLT_STR_Cut_And_Truncate_SD_SD)	
DEFINE_TEST("LLT_STR_Simple_DivideRec_SD_SD", LLT_STR_Simple_DivideRec_SD_SD)
DEFINE_TEST("LLT_STR_DynamicCut_MP2_CLR_LOW", LLT_STR_DynamicCut_MP2_CLR_LOW)	
DEFINE_TEST("LLT_STR_SimpleAppend_MP2_CLR_LOW", LLT_STR_SimpleAppend_MP2_CLR_LOW)	//passed
DEFINE_TEST("LLT_STR_PBOfActiveRec_MP2_CLR_LOW", LLT_STR_PBOfActiveRec_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_PBIframeStress_MP2_CLR_LOW", LLT_STR_PBIframeStress_MP2_CLR_LOW)
DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW", LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW)	
DEFINE_TEST("LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_LOW", LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_LOW)
*/

//DEFINE_TEST("LLT_FS_XTVFS_Format", LLT_FS_XTVFS_Format)
//	DEFINE_TEST("LLT_FS_XTVFS_SetPartLbl", LLT_FS_XTVFS_SetPartLbl)		
//	DEFINE_TEST("LLT_FS_API42_OpWrRe", LLT_FS_API42_OpWrRe)
//	DEFINE_TEST("LLT_FS_API42_OpnWrSkRdRe", LLT_FS_API42_OpnWrSkRdRe)	
//	DEFINE_TEST("LLT_FS_API42_GetMax", LLT_FS_API42_GetMax)	
//	DEFINE_TEST("LLT_FS_API42_SetSize", LLT_FS_API42_SetSize)	
//	DEFINE_TEST("LLT_FS_API42_GetSize", LLT_FS_API42_GetSize)		
//	DEFINE_TEST("LLT_FS_API42_Truncate", LLT_FS_API42_Truncate)	
//	DEFINE_TEST("LLT_FS_API42_stat", LLT_FS_API42_stat)	
//	DEFINE_TEST("LLT_FS_API42_MkDirRmDir", LLT_FS_API42_MkDirRmDir)	
//	DEFINE_TEST("LLT_FS_API42_GFirstGDone", LLT_FS_API42_GFirstGDone)	
//	DEFINE_TEST("LLT_FS_API42_Enumerate", LLT_FS_API42_Enumerate)		
//	DEFINE_TEST("LLT_FS_Save_ROOT_DIR", LLT_FS_Save_ROOT_DIR)			
//	DEFINE_TEST("LLT_FS_Read_ROOT_DIR", LLT_FS_Read_ROOT_DIR)	
//	DEFINE_TEST("LLT_FS_Fill_5_MB", LLT_FS_Fill_5_MB)	
//	DEFINE_TEST("LLT_FS_XTVFS_GetPartLbl", LLT_FS_XTVFS_GetPartLbl)	
//	DEFINE_TEST("LLT_FS_Fill_1000", LLT_FS_Fill_1000)		
//	DEFINE_TEST("LLT_FS_Remove_1000", LLT_FS_Remove_1000)	
//	DEFINE_TEST("LLT_Fill_1000_Files", LLT_Fill_1000_Files)	
	/*DEFINE_TEST("LLT_SetResu_Rd_Rt_D", LLT_SetResu_Rd_Rt_D)	*/
//	DEFINE_TEST("LLT_FS_Read_ROOT_DIR1", LLT_FS_Read_ROOT_DIR1)	
//	DEFINE_TEST("LLT_Read_5_MB", LLT_Read_5_MB)	
//	DEFINE_TEST("LLT_Write_5MB_Read_2KB",    LLT_Write_5MB_Read_2KB)	 
//	DEFINE_TEST("LLT_Write_5MB_Read_HalfKB", LLT_Write_5MB_Read_05KB)	
///	DEFINE_TEST("LLT_Write_5MB_Read_4KB",    LLT_Write_5MB_Read_4KB)	
#ifdef PDL
	/*********************Pdl tests*************************/
	/**********************START_TEST 1 download trailor small data file 188 byte********************/
	//DEFINE_TEST("LLT_PDL_TOC_TRAILOR",   LLT_PDL_TOC_TRAILOR)	
	/**********************END_TEST  1  download trailor small data file 188 byte********************/
	
	/**********************START_TEST 2 download trailor MDI data file and import the mdi files********************/
	//DEFINE_TEST("LLT_PDL_INDEX_TRAILOR", LLT_PDL_INDEX_TRAILOR)	
	/**********************END_TEST 2 download trailor MDI data file and import the mdi files********************/

	/**********************START_TEST 3 download trailor stream  file from India server********************/
	//DEFINE_TEST("LLT_PDL_STR_TRAILOR",   LLT_PDL_STR_TRAILOR)
	/**********************END_TEST 3 download trailor stream  file from India server********************/

	/**********************START_TEST 4 download asset4 small data file 188 byte (TOC file)********************/
	//DEFINE_TEST("LLT_PDL_TOC_ASSET4",    LLT_PDL_TOC_ASSET4)
	/**********************END_TEST 4 download asset4 small data file 188 byte (TOC file)********************/
	
	/**********************START_TEST 5 download asset4 MDI data file and import the mdi files********************/
	//DEFINE_TEST("LLT_PDL_INDEX_ASSET4",  LLT_PDL_INDEX_ASSET4)
	/**********************END_TEST 5 download asset4 MDI data file and import the mdi files********************/

	/**********************START_TEST 6 download Asset4 stream  file from Israel server********************/
//	DEFINE_TEST("LLT_PDL_STR_ASSET4",  LLT_PDL_STR_ASSET4)
	/**********************END_TEST 6 download Asset4 stream  file from Israel server********************/
	
	/**********************START_TEST 7 Try to download 0 byte********************/
//  DEFINE_TEST("LLT_PDL_LOOP10_ASSET4",    LLT_PDL_LOOP10_ASSET4)
	/**********************END_TEST 7 Try to download 0 byte********************/

	/**********************START_TEST 8 Append DL after reboot********************/
	/*Download of asset4 4 times of 30 sec*/
//	DEFINE_TEST("LLT_PDL_LOOP3_ASSET4",    LLT_PDL_LOOP3_ASSET4)	
	/*Playback  asset4 that was DL*/
//	DEFINE_TEST("LLT_PDL_PB_ASSET4_1000",  LLT_PDL_PB_ASSET4_1000_1)	
	/*Reboot the box during the PB*/
//	DEFINE_TEST("LLT_PDL_Rbt_Drg_PB_ASSET4_1",LLT_PDL_Rbt_Drg_PB_ASSET4_1)	
	/*Continue to DL after the reboot*/
//	DEFINE_TEST("LLT_PDL_LOOP2_ASSET4",    LLT_PDL_LOOP2_ASSET4)	
	/*Playback asset4 now over the append point*/
//	DEFINE_TEST("LLT_PDL_PB_ASSET4_1000_2", LLT_PDL_PB_ASSET4_1000_2)		
	/***********************END_TEST 8 Append DL after reboot********************/

	/***********************START_TEST 9 Trick mode of asset4********************/	
//	DEFINE_TEST("LLT_STR_PB_PDL_ASSET4", LLT_STR_PB_PDL_ASSET4)
	/***********************END_TEST  9 Trick mode of asset4********************/	

	/***********************START_TEST 10 Trick mode of Trailor********************/	
//	DEFINE_TEST("LLT_STR_PB_PDL_TRAILOR", LLT_STR_PB_PDL_TRAILOR)
	/***********************END_TEST 10 Trick mode of Trailor********************/	
	
	/***********************START_TEST 11 Playback during download (DL PL)********************/	
	//DEFINE_TEST("LLT_PDL_DELAY_45_SEC_1",       LLT_PDL_DELAY_45_SEC_1)// for setting the ip address
	//DEFINE_TEST("LLT_PDL_STR_ASSET4_DL_START",  LLT_PDL_STR_ASSET4_DL_START)  //DL (Running mode)for 60
	//DEFINE_TEST("LLT_PDL_DELAY_25_SEC_2",       LLT_PDL_DELAY_25_SEC_2)//
	//DEFINE_TEST("LLT_PDL_START_PB_ASSET4",      LLT_PDL_START_PB_ASSET4)//start playback 
	//DEFINE_TEST("LLT_PDL_DELAY_70_SEC",         LLT_PDL_DELAY_70_SEC)//playback duration = 70 sec
	//DEFINE_TEST("LLT_PDL_STOP_PB",              LLT_PDL_STOP_PB)//then stop
	///***********************END_TEST 11 Playback during download ********************/	
	//
	///***********************START_TEST 12 Playback trick mode during download (DL PL)********************/		
	//DEFINE_TEST("LLT_PDL_ASSET4_APPEND",     LLT_PDL_ASSET4_APPEND)  //DL (Running mode)for 60	
	//DEFINE_TEST("LLT_PDL_START_PB_ASSET4_Test12",LLT_PDL_START_PB_ASSET4_Test12)//start playback 
	//DEFINE_TEST("PB_FF_6_BW_2_FF_4",             PB_FF_6_BW_2_FF_4)//playback duration = 120 sec
	//DEFINE_TEST("LLT_PDL_STOP_PB_Test12",        LLT_PDL_STOP_PB_Test12)//then stop
	//DEFINE_TEST("LLT_Reboot_Test12",             LLT_Reboot_Test12)//reboot
	//DEFINE_TEST("LLT_PDL_START_PB_Test12_2",     LLT_PDL_START_PB_Test12_2)//start playback 
	//DEFINE_TEST("LLT_PDL_STOP_PB_Test12_2",        LLT_PDL_STOP_PB_Test12_2)//then stop

	///***********************END_TEST 12 Playback during download ********************/	

	///***********************START_TEST 13 Playback trick mode during download trailor(DL PL)********************/		
	//DEFINE_TEST("LLT_PDL_STR_TRAILOR_START",     LLT_PDL_STR_TRAILOR_START)  //DL (Running mode)for 60	
	//DEFINE_TEST("LLT_PDL_START_PB_TRAILOR_Test13",LLT_PDL_START_PB_TRAILOR_Test13)//start playback 
	//DEFINE_TEST("PB_FF_6_BW_2_FF_4_TEST13",       PB_FF_6_BW_2_FF_4_TEST13)//playback duration = 120 sec
	//DEFINE_TEST("LLT_PDL_STOP_PB_Test13",        LLT_PDL_STOP_PB_Test13)//then stop
	//DEFINE_TEST("LLT_Reboot_Test13",             LLT_Reboot_Test13)//reboot
	//DEFINE_TEST("LLT_PDL_START_PB_Test13_2",     LLT_PDL_START_PB_Test13_2)//start playback 
	//DEFINE_TEST("LLT_PDL_STOP_PB_Test13_2",        LLT_PDL_STOP_PB_Test13_2)//then stop

	///***********************END_TEST 13 Playback during download trailor *****************/

	/***********************START_TEST 14: STR-DL SRT-PB STP-PB STP-DL + TM ****************/	
	//DEFINE_TEST("LLT_PDL_TRAILOR_START_T14",        LLT_PDL_TRAILOR_START_T14)
	/***********************END_TEST 14 DL SRT PL ST PL ST DL********************/	

	/***********************START_TEST 15: STR-DL SRT-PB STP-PB STP-DL ****************/	
	//DEFINE_TEST("LLT_PDL_TRAILOR_START_T15",        LLT_PDL_TRAILOR_START_T15)
	////DEFINE_TEST("LLT_Reboot_Test13",             LLT_Reboot_Test15)//reboot
	////DEFINE_TEST("LLT_PDL_START_PB_Test13_2",     LLT_PDL_START_PB_Test15_2)//start playback 
	////DEFINE_TEST("LLT_PDL_STOP_PB_Test13_2",        LLT_PDL_STOP_PB_Test15_2)//then stop
	/***********************END_TEST 15: STR-DL SRT-PB STP-PB STP-DL ****************/	

	/***********************START_TEST 16: STR-PB SRT-DL STP-DL STP-PB ****************/	
	//DEFINE_TEST("LLT_PDL_TRAILOR_START_T16",        LLT_PDL_TRAILOR_START_T16)
	/***********************END_TEST 15: STR-DL SRT-PB STP-PB STP-DL ****************/	

	/***********************START_TEST 12 reboot during Download, after reboot continue DL and PB the asset4 ********************/			
	//DEFINE_TEST("LLT_PDL_DELAY_45_SEC", LLT_PDL_DELAY_25_SEC_2)
	//DEFINE_TEST("LLT_PDL_STR_ASSET4_60_SEC_DL",  LLT_PDL_STR_ASSET4_60_SEC_DL)	//start DL asset4 from start (running mode)
	//DEFINE_TEST("LLT_PDL_DELAY_45_SEC_3", LLT_PDL_DELAY_45_SEC_3)//reboot after 45 sec
	//DEFINE_TEST("LLT_Reboot", LLT_Reboot)//reboot
	//DEFINE_TEST("LLT_PDL_DELAY_45_SEC_4", LLT_PDL_DELAY_45_SEC_4)//for setting ip address
	//DEFINE_TEST("LLT_PDL_ASSET4_after_45_sec_RBT",    LLT_PDL_ASSET4_after_45_sec_RBT)// continue DL with append	
	//DEFINE_TEST("LLT_PDL_PB_ASSET4_1000",  LLT_PDL_PB_ASSET4_1000_1)//playback and stop after 120 seconds
	/***********************START_TEST 12 Playback during download ********************/	
#endif
	//DEFINE_TEST("LLT_FS_API42_GetMax", LLT_FS_API42_GetMax)		
	//DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW", LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW)	
	//DEFINE_TEST("LLT_STR_TestPreparation", LLT_STR_TestPreparation)	
	//DEFINE_TEST("LLT_STR_PBOnly", LLT_STR_PBOnly)
	//DEFINE_TEST("LLT_STR_PBOfActiveRec", LLT_STR_PBOfActiveRec)
	//DEFINE_TEST("LLT_STR_PBOfActiveRecFromEOF", LLT_STR_PBOfActiveRecFromEOF)
	//DEFINE_TEST("LLT_STR_PBOnlyIframeStress", LLT_STR_PBOnlyIframeStress)
	//DEFINE_TEST("LLT_STR_PBOnlySpeedTransition", LLT_STR_PBOnlySpeedTransition)
//not to run
	//DEFINE_TEST("LLT_Reboot", LLT_Reboot)	
	//DEFINE_TEST("LLT_FS_XTVFS_CheckFileSystem", LLT_FS_XTVFS_CheckFileSystem)		
};


typedef struct _LLT_PROGRAM_CONFIG
{
    char streamName[32];
    char channelName[200];
	XL_STREAM_CONFIG config;
    XH_PROGRAM_DESCRIPTOR programDescriptor;
} LLT_PROGRAM_CONFIG;

LLT_PROGRAM_CONFIG ProgramConfigs[]={
//Added for Evolution HE
    {
	"CLR_MPEG4_EVO_HE",
	"S200",
	{
	    XL_ENCODING_AVC_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1040000,
		XL_POLARITY_VERTICAL,
		XL_FEC_3_4,
		2750000
	    },
	    XL_AUDIO_AC3_DD
	},
	{
	    2,
	   {{XL_PID_TYPE_VIDEO,0x261,0},{XL_PID_TYPE_AUDIO,0x263,0}},//CLEAR 
		//{{XL_PID_TYPE_VIDEO,0x204,0x504},{XL_PID_TYPE_AUDIO,0x298,0x504}},
	    XFALSE,
		XFALSE,
	    XFALSE,
	}
    },
    {
	"SCR_MPEG4_EVO_HE",
	"S301",
	{
	    XL_ENCODING_AVC_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1040000,
		XL_POLARITY_VERTICAL,
		XL_FEC_3_4,
		2750000
	    },
	    XL_AUDIO_AC3_DD
	},
	{
	    2,
	   {{XL_PID_TYPE_VIDEO,0x271,0},{XL_PID_TYPE_AUDIO,0x272,0}},
		XTRUE,
		XFALSE,
	    XTRUE,		
	}
    },

  {
	"CLR_MPEG4_NEWCO_HE",
	"S303",
	{
	    XL_ENCODING_MPEG2_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1560000,
		XL_POLARITY_HORIZONTAL,
		XL_FEC_7_8,
		3000000
	    },
	    XL_AUDIO_MPEG1_2
	},
	{
	    2,
	   {{XL_PID_TYPE_VIDEO,0x21b,0x1991},{XL_PID_TYPE_AUDIO,0x27f,0x1991}},
		XFALSE,
		XFALSE,
	    XFALSE,		
	}
},

  {
	"SCR_MPEG4_NEWCO_HE",
	"S101",
	{
	    XL_ENCODING_MPEG2_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1560000,
		XL_POLARITY_HORIZONTAL,
		XL_FEC_7_8,
		3000000
	    },
	    XL_AUDIO_MPEG1_2
	},
	{
	    2,
	   {{XL_PID_TYPE_VIDEO,0x218,0x1AE0},{XL_PID_TYPE_AUDIO,0x27c,0x1AE0}},
		XFALSE,
		XFALSE,
	    XFALSE,		
	}
},
	{
	"OTT_DRM_VOD",
    //   "http://10.43.35.136/OTT/B000223892U0-AES/B000223892U0-AES.ptr",
//	"http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000920141-201307111858140000/home-SVOD3000000000920141-201307111858140000.ptr",
//        "http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000921175-201310041319190000/home-SVOD3000000000921175-201310041319190000.m3u8",
        "http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000921175-201310041319190000/home-SVOD3000000000921175-201310041319190000.ptr",
//	"http://10.201.196.78/ottdrm/home/MOVIE/home-SVOD3000000000920149-201308010628170000/home-SVOD3000000000920149-201308010628170000.ptr",
        {
            XL_ENCODING_AVC_SD,
            XL_TRANSPORT_MPEG2,
            {
                #ifdef VXWORKS
        10950000
                #else
                1200000
                #endif
                ,
                XL_POLARITY_VERTICAL,
                XL_FEC_2_3,
                #ifdef VXWORKS
        27500
                #else
                2750000
                #endif
            },
            XL_AUDIO_MPEG2
	},

	{
	    2,
        {{XL_PID_TYPE_AUDIO,0x1E2,0},{XL_PID_TYPE_VIDEO,0x1E1,0}},
//	{{XL_PID_TYPE_AUDIO,0x814,0},{XL_PID_TYPE_VIDEO,0x810,0}},
	    XFALSE,
		XFALSE,
	    XFALSE
	}
    },
       {
	"OTT_DRM_ENCRYPTED_POLARITY",
        "http://10.201.145.3/chunk/180/latest.ptr",
        {
            XL_ENCODING_AVC_SD,
            XL_TRANSPORT_MPEG2,
            {
                1200000,
                XL_POLARITY_VERTICAL,
                XL_FEC_2_3,
                2750000
            },
            XL_AUDIO_MPEG2
	},

	{
	    2,
	{{XL_PID_TYPE_AUDIO,485,0},{XL_PID_TYPE_VIDEO,484,0}},
	//{{XL_PID_TYPE_AUDIO,0x21B,0},{XL_PID_TYPE_VIDEO,0x27F,0}},
	    XFALSE,
		XFALSE,
	    XFALSE
	}
    },
{
        "OTT_PLAYREADY",
/*       "http://cd-stream-od.online.no/cdgotvns/281044_1.ism/Manifest?environment=staging_development&media_type=video&media_pointer=4031430", */
/*	"http://hssserver.in.nds.com/Big%20Buck%20Bunny%20H.264%20720p/BigBuckBunny.ism/manifest",  // this is for clear */
/*	"http://hssserver/Smooth_streaming/SongPack1_Bitrate1_300kbps.ism/manifest",*/
/*	"http://playready.directtaps.net/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720.ism/Manifest",*/
/*	"http://hssserver.in.nds.com/20131004090913_8A17A796BB3641A28EA001344609AEBC/protected/SongPack1_Bitrate1.ism/manifest",*/
/*	"http://hssserver.in.nds.com/20140103105057_7E34651D505C46188F848EDD41EAD4EB/protected/SongPack1_Bitrate1_test.ism/manifest",*/
/*	"http://hssserver.in.nds.com/20140113120612_7ACB0236B9A44259A01CD6134AEBED43/Protected/SongPack1_Bitrate1_300kbps.ism/manifest",*/
//	"http://hssserver.in.nds.com/20140113120612_7ACB0236B9A44259A01CD6134AEBED43/Protected/SongPack1_Bitrate1_300kbps.ism/manifest",  //this is the encypted one
        "http://hssserver.in.nds.com/20140103105057_7E34651D505C46188F848EDD41EAD4EB/Protected/SongPack1_Bitrate1_test.ism/manifest",
/*	"http://172.20.113.16/PR/asset_pr_1/asset_pr_1.ism/Manifest",  */  //Sasi asset this is the encypted one
	
/*	"http://hssserver.in.nds.com/Smooth_streaming/SongPack1_Bitrate1_300kbps.ism/manifest",*/
/*	"http://playready.directtaps.net/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720.ism/Manifest",*/
/*	"http://184.168.221.76/smoothstreaming/SSWSS720H264PR/SuperSpeedway_720.ism/Manifest",*/
        {
            XL_ENCODING_AVC_SD,
            XL_TRANSPORT_MPEG2,
            {
                #ifdef VXWORKS
        10950000
                #else
                1200000
                #endif
                ,
                XL_POLARITY_VERTICAL,
                XL_FEC_2_3,
                #ifdef VXWORKS
        27500
                #else
                2750000
                #endif
            },
            XL_AUDIO_MPEG2
        },

        {
            2,
//            {{XL_PID_TYPE_AUDIO,0x101,0},{XL_PID_TYPE_VIDEO,0x100,0}},
		{{XL_PID_TYPE_AUDIO,0x01,0},{XL_PID_TYPE_VIDEO,0x00,0}},
            XFALSE,
                XFALSE,
            XFALSE
        }
    }
};


/*LLT_STREAM_CONFIG StreamConfigs[]={
    {
	"BDL",
	{
//	    XL_ENCODING_MPEG2_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1691000,
		XL_POLARITY_VERTICAL,
		XL_FEC_3_4,
		2750000
	    },
//	    XL_AUDIO_MPEG2
	}
    },
    {
	"STREAM1",
	{
//	    XL_ENCODING_MPEG2_SD,
	    XL_TRANSPORT_MPEG2,
	    {
		1200000, //1095000
		XL_POLARITY_VERTICAL,
		XL_FEC_2_3,
		2750000
	    },
//	    XL_AUDIO_MPEG2
	}
    },
    {
	"STREAM3",
	{
//	    XL_ENCODING_AVC_HD,
	    XL_TRANSPORT_MPEG2,
	    {
		1200000, //1095000,
		XL_POLARITY_VERTICAL,
		XL_FEC_2_3,
		2750000
	    },
//	    XL_AUDIO_MPEG2
	}
    }
};

LLT_PROGRAM_CONFIG ProgramConfigs[]={
    {
	"BDL",
	"530",
	{
	    2,
	    {
		{
		    XL_PID_TYPE_VIDEO,
		    530,
		    0
		},
		{
		    XL_PID_TYPE_AUDIO,
		    531,
		    0
		}
	    },
	    XFALSE,
	    XFALSE,
	    XFALSE
	}
    },
    {
	"DVD",
	"s3",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x907,0},{XL_PID_TYPE_AUDIO,0x908,0}},
	    XFALSE,
	    XFALSE,
	    XFALSE
	}
    },
    {
	"DVD",
	"s4",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x909,0},{XL_PID_TYPE_AUDIO,0x90a,0}},
	    XFALSE,
	    XFALSE,
	    XFALSE
	}
    },
    {
	"DVD",
	"s5",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x90b,0},{XL_PID_TYPE_AUDIO,0x90c,0}},
	    XFALSE,
	    XFALSE,
	    XFALSE
	}
    },
    {
	"DVD",
	"s6",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x90d,0x502},{XL_PID_TYPE_AUDIO,0x90e,0x502}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    },
    {
	"DVD",
	"s7",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x90f,0x504},{XL_PID_TYPE_AUDIO,0x912,0x504}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    },
    {
	"DVD",
	"s8",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x910,0x506},{XL_PID_TYPE_AUDIO,0x911,0x506}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    },
    {
	"DVD6",
	"DVD6_203",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x200,0x500},{XL_PID_TYPE_AUDIO,0x28a,0x500}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    },
    {
	"DVD",
	"DVD6_204",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x904,0x500},{XL_PID_TYPE_AUDIO,0x905,0x500}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    },
    {
	"DVD",
	"DVD6_205",
	{
	    2,
	    {{XL_PID_TYPE_VIDEO,0x906,0x500},{XL_PID_TYPE_AUDIO,0x907,0x500}},
	    XTRUE,
	    XFALSE,
	    XTRUE
	}
    }

};
*/
typedef struct _DEVICE_LIST
{
    LLT_CONNECTION_TYPE type;
    XULONG idx;
    XCONNECTION xcon;
    XULONG tuner;
    XULONG demux;
    XULONG decoder;
} DEVICE_LIST;

#if defined(LLT_CONFIG_PLATFORM_FBOP)
DEVICE_LIST DeviceList[] =
{
    {LLT_CONNECTION_TYPE_LIVE,0,1,0,2,0},
    {LLT_CONNECTION_TYPE_LIVE,1,1,1,2,0},
    {LLT_CONNECTION_TYPE_LIVE,2,1,2,2,0},
    {LLT_CONNECTION_TYPE_LIVE,3,1,3,2,0},
    {LLT_CONNECTION_TYPE_PLAYBACK,0,2,0,2,0},
    {LLT_CONNECTION_TYPE_RECORD,0,3,0,1,0},
    {LLT_CONNECTION_TYPE_RECORD,1,4,1,2,0},
    {LLT_CONNECTION_TYPE_RECORD,2,5,2,3,0},
    {LLT_CONNECTION_TYPE_RECORD,3,6,3,4,0}
};
#elif defined(LLT_CONFIG_PLATFORM_VTPPB1)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   2,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
        {LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   2,	0},
	{LLT_CONNECTION_TYPE_OTT,0,6,  0,   2,	0},
        {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   2,	0}
};
#elif defined(LLT_CONFIG_PLATFORM_VTPPB3)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   3,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   4,	0},
	{LLT_CONNECTION_TYPE_OTT,0,6,  0,   4,	0},
        {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   4,	0},
        {LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING,0,5,  0,   4,	0}
};
#elif defined(LLT_CONFIG_PLATFORM_VTPSB1)//DTT Viassat samsung 7140 
DEVICE_LIST DeviceList[] =
{									//  id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	    	0,   1,    0,     2,      0},//tested OK
	{LLT_CONNECTION_TYPE_PLAYBACK,  	0,   2,    0,     3,	  0},//tested OK
	{LLT_CONNECTION_TYPE_RECORD,    	0,   3,    0,     0,	  0},//tested OK 1 !!!!
	{LLT_CONNECTION_TYPE_RECORD,    	1,   4,    1,     1,	  0},//tested OK
	
	{LLT_CONNECTION_TYPE_STREAMING, 	0,   5,    0,     4,	  0},
	{LLT_CONNECTION_TYPE_OTT,       	0,   6,    0,     4,	  0},
	
	{LLT_CONNECTION_TYPE_DTT,       	0,   7,    0,     4,	  0},//tested OK
	{LLT_CONNECTION_TYPE_DTT,			1,	 8,    0,	  4,	  0},//tested OK
	{LLT_CONNECTION_TYPE_DTT_RECORD,	0,   9,    0,     3,	  0},//tested OK
	{LLT_CONNECTION_TYPE_DTT_PLAYBACK,  1,  10,    0,     4,	  0},//tested OK
	{LLT_CONNECTION_TYPE_DTT_RECORD,	1,  11,    0,     4,	  0},
	
};
#elif defined(LLT_CONFIG_PLATFORM_DSPAB1)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   3,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   3,	0},
        {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   3,	0}

};
#elif defined(LLT_CONFIG_PLATFORM_DSPAB2)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   3,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   3,	0},
        {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   3,	0},
        {LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING,0,5,  0,   3,	0}

};
#elif defined(LLT_CONFIG_PLATFORM_TCPKB1)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   3,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   3,	0},
        {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   3,	0}

};
#elif defined(LLT_CONFIG_PLATFORM_ENZKB3)
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_LIVE_ON_CLIENT, 0, 1,  0,   6,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   3,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   4,	0},
	{LLT_CONNECTION_TYPE_OTT,0,6,  0,   5,	0},
	{LLT_CONNECTION_TYPE_OTT_DRM,0,6,  0,   5,	0},
    {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   4,	0},
	{LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD,	0,	13,	0,	5,	0}
}; 
#else 
DEVICE_LIST DeviceList[] =
{								//id  xcon tuner  demux  decoder
	{LLT_CONNECTION_TYPE_LIVE,	  0, 1,  0,   2,	0},
	{LLT_CONNECTION_TYPE_PLAYBACK,0, 2,  0,   2,	0},
	{LLT_CONNECTION_TYPE_RECORD,  0, 3,  0,   0,	0},
	{LLT_CONNECTION_TYPE_RECORD,  1, 4,  1,   1,	0},
	{LLT_CONNECTION_TYPE_STREAMING,0,5,  0,   4,	0},
	{LLT_CONNECTION_TYPE_STREAMING,1,6,  0,   4,	0},
    {LLT_CONNECTION_TYPE_NON_TS,0,5,  0,   4,	0},
    {LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION,	  0, 6,  0,   2,	0},
    {LLT_CONNECTION_TYPE_OTT_DRM,0,6,  0,   5,	0}
};
//#error LLT_CONFIG_PLATFORM_foo not defined. No DeviceList available!
#endif /* LLT_CONFIG_PLATFORM_none */


#define LLT_TEST_FILENAME "A:\\LLT.CFG"

/*****************************************************************************\
\Local Function prototypes
\*****************************************************************************/

/*****************************************************************************\
\Public Function bodies
\*****************************************************************************/

void LLT_Task(void *v)
{   
    LLT_TEST test = (LLT_TEST) NULL;
    LLT_TEST old_test = (LLT_TEST) NULL;

    FILE *fp = NULL;
    ULONG startTime = 0;
    ULONG endTime = 0;	
    XDEBUG_DEFINE_FUNC(LLT_Task);
    XDEBUG_MILESTONE_0(0u, "Started");

    LLT_Init();

    #if defined  MS_CUNIT_CLIENT 
	
    while (1)
    {
         X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 60);
    }

    #else
	
    XDEBUG_MILESTONE_0(0u, "Initialized");
    /* TODO: How much time do we need? Can we get this progmatically? */
    X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 10);

    startTime = X_NDS_OS_Get_Time_In_Ticks();

    XDEBUG_MILESTONE_1(0u, "Running test. Time is %u",startTime);

        //(void) LLT_LoadTests(LLT_TEST_FILENAME);
	//(void) LLT_DeleteTests(LLT_TEST_FILENAME);

   fp = fopen(RUNTIME_CI_INI_FILE,"r");
   if(NULL !=fp)
   {
     char path[MAX_PATH_SIZE+1]={0};
     UBYTE *search_str_ptr = NULL;
     UBYTE file_path_found = FALSE;
     int test_param_len=0;
            
     XDEBUG_MILESTONE_1(0u, " CI Runtime Configuration file %s found",RUNTIME_CI_INI_FILE);
     while(fgets(path, MAX_PATH_SIZE, fp) != NULL)
     {
        if ((search_str_ptr = strstr(path, "CONFIG_PATH=")) != NULL)
        {
           search_str_ptr += strlen("CONFIG_PATH=");
           test_param_len = strlen(path)-strlen("CONFIG_PATH=");
           strncpy(single_Test_Name,search_str_ptr,test_param_len);
           single_Test_Mode =TRUE;
           XDEBUG_MILESTONE_1(0u, "Test name: %s ",single_Test_Name);
         }
     }
     if(!single_Test_Mode) 
    {
	XDEBUG_ERROR_0(0u, "Did not find test case parameter CONFIG_PATH in Droid Runtime config ");
    }
    fclose(fp);

   }
   else 
   {
	XDEBUG_ERROR_1(0u, "Did not find CI Runtime Configuration file %s ",RUNTIME_CI_INI_FILE);
   }
	
   if (single_Test_Mode)
   {
     int i;
	 for (i=0;i<sizeof(Test_Data)/sizeof(Test_Data[0]);i++)
	 {
           //  XDEBUG_MILESTONE_2(0u, "Now Checking  test mode in the database: %s (0x%x), Test name len:%d", Test_Data[i].name,Test_Data[i].func);
	   if (strcmp(Test_Data[i].name,single_Test_Name)==0)
	   {
	     Test_Data[0].name=(char *)&single_Test_Name;
		 Test_Data[0].func=Test_Data[i].func;
		 number_of_tests=1;
		 break;
	   
	   }
	 }
	 if (number_of_tests==1)//test found
	 {
	   XDEBUG_MILESTONE_2(0u, "Now running in single test mode test: %s (0x%x)", Test_Data[0].name,Test_Data[0].func);
	 
	 }
	 else 
	 {
	       XDEBUG_ERROR_1(0u, "Did not find requested test: %s in the tests data base!!! single test mode is not going to run any test!!!",single_Test_Name);
		   
	 
	 }
	 
   
   }
   else
   {
	 number_of_tests=sizeof(Test_Data)/sizeof(Test_Data[0]);
   
   }
	
   while(LLT_GetNextTest(&test) == XSTATUS_OK)
    {
		if (test == old_test)
		{
	    	XDEBUG_WARNING_1(0u, "Possible infinite loop: rerunning test 0x%x", test);
			break;
		}
		XDEBUG_MILESTONE_1(0u, "Now running test 0x%x", test);	
		LLT_PrintTestStatus();
		(*test)();
		LLT_PrintTestStatus();
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		old_test = test;
    }
    while (1)
    {
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 60);
		//LLT_PrintTestStatus();
		break;
    }

     #ifdef LLT_DRM
   XDEBUG_MILESTONE_0(0u, "Calling NDS_DrmVerTerminate");
   NDS_DrmVerTerminate ();
   XDEBUG_MILESTONE_0(0u, "NDS_DrmVerTerminate has ended");
   #endif

   endTime = X_NDS_OS_Get_Time_In_Ticks();

   XDEBUG_MILESTONE_1(0u, "End running test. Time is %u",X_NDS_OS_Get_Time_In_Ticks());
   XDEBUG_MILESTONE_2(0u, "All test duration is %d seconds = %d minutes",(((startTime-endTime)/X_NDS_OS_Time_Tick_Per_Sec())/1000),((((startTime-endTime)/X_NDS_OS_Time_Tick_Per_Sec())/1000))/60);

   X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 5);

   exit(1);
   #endif
}

char* GetXconType(int type)	
{
	switch (type)
	{
		case LLT_CONNECTION_TYPE_RECORD: return "LLT_CONNECTION_TYPE_RECORD";
		case LLT_CONNECTION_TYPE_PLAYBACK: return "LLT_CONNECTION_TYPE_PLAYBACK";
		case LLT_CONNECTION_TYPE_LIVE: return "LLT_CONNECTION_TYPE_LIVE";
                case LLT_CONNECTION_TYPE_STREAMING: return "LLT_CONNECTION_TYPE_STREAMING"; 
		case LLT_CONNECTION_TYPE_OTT: return "LLT_CONNECTION_TYPE_OTT"; 
                case LLT_CONNECTION_TYPE_OTT_DRM: return "LLT_CONNECTION_TYPE_OTT_DRM"; 
                case LLT_CONNECTION_TYPE_NON_TS: return "LLT_CONNECTION_TYPE_NON_TS"; 
		case LLT_CONNECTION_TYPE_DTT: return "LLT_CONNECTION_TYPE_DTT";
		case LLT_CONNECTION_TYPE_DTT_RECORD: return "LLT_CONNECTION_TYPE_DTT_RECORD";	
		case LLT_CONNECTION_TYPE_DTT_PLAYBACK: return "LLT_CONNECTION_TYPE_DTT_PLAYBACK";				
                case LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING: return "LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING";	
                case LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION: return "LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION";
		case LLT_CONNECTION_TYPE_LIVE_ON_CLIENT : return "LLT_CONNECTION_TYPE_LIVE_ON_CLIENT";		
		case LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD: return "LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD";
	}		
	return "error";
}
XSTATUS LLT_GetFileLength (char* filename, XI64 *pFileLength)
{

	XSTATUS status = XSTATUS_ERROR;
	XTVFSFileStatus info;

    XDEBUG_DEFINE_FUNC(LLT_GetFileLength );
	/*
	  Initialize return value, in case of error return.
	 */
	XI64SetLong(pFileLength, 0, 0);

	status = XTVFS_stat(filename,&info);

	if (status != XTVFS_SUCCEED)
	{
		/*
			Assume "file not found", to preserve the current behavior.
			It was decided after consulting with XTVFS team.
		 */
		return(XSTATUS_ERROR);
	}

#ifdef XTVFS_64
	if(XI64Negative(&(info.st_size)))
	{
		XDEBUG_MILESTONE_1(0u, "encountered a problem while traying to get file size. answer is: = %d", info.st_size);
		return(XSTATUS_ERROR);
	}
	*pFileLength = info.st_size;
#else
	if (info.st_size < 0)
	{
		XDEBUG_MILESTONE_1(0u, "encountered a problem while traying to get file size. answer is: = %d", info.st_size);
		return(XSTATUS_ERROR);
	}
	XI64SetLong(pFileLength, 0, info.st_size);
#endif

	return(XSTATUS_OK);

}



void LLT_Init(void)
{
    (void) XH_Init();
    (void) XDEBUG_REGISTER(LLT, XTRUE, EXTRA_DEBUG, LLT_VersionString, XDEBUG_UNIT_TEST_NONE);
    return;
}

XSTATUS LLT_StartRecord(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartRecord);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, File: %s",xcon,tuner,demux,filename);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

     status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_RECORD, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_RECORD);
    if (status != X_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    secScrambling.isEnable = XFALSE;
    xhStatus = XH_RecordOpen(tuner, demux,(XUCHAR *)filename, xcon, secScrambling);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_RecordStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordStart(xcon=%d) failed!", xcon);
	xhStatus = XH_RecordClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Recording started (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StopRecord(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopRecord);

    xhStatus = XH_RecordStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_RecordClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Record stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StartPlay(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, XLONG speed)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartPlay);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, File: %s, Demux: %d, Decoder: %d",xcon,filename,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

        status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_PLAYBACK);
    if (status != X_OK) {
	return XSTATUS_ERROR;
    }

    secScrambling.isEnable = XFALSE;
    xhStatus = XH_PlayOpen((XUCHAR *)filename, demux, decoder, xcon, secScrambling);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_PlayOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    LLT_Seek(xcon, position, mode);
    LLT_SetSpeed(xcon, speed);

    xhStatus = XH_PlayStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_PlayStart(xcon=%d) failed!", xcon);
	xhStatus = XH_PlayClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
    XDEBUG_MILESTONE_1(0u, "Playback started (xcon=%d)", xcon);
    return XSTATUS_OK;

}

XSTATUS LLT_StopPlay(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopPlay);

    xhStatus = XH_PlayStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_PlayStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_PlayClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_PlayClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Play stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_Seek(XCONNECTION xcon, XLONG position, XH_SEEK_MODE mode)
{
    XDEBUG_DEFINE_FUNC(LLT_Seek);
    return (XSTATUS) XH_Seek(xcon, position, mode);
}

XSTATUS LLT_GetPosition(XCONNECTION xcon, XULONG* position)
{
    XDEBUG_DEFINE_FUNC(LLT_GetPosition);
	
    return (XSTATUS) XH_GetPosition(xcon, position);
}

/*
XSTATUS LLT_SetPosition_OTT(XCONNECTION xcon, MS_POSITION position, XBOOL bstartDecoders)
{
    XDEBUG_DEFINE_FUNC(LLT_SetPosition_OTT);
    return (XSTATUS) XH_SetPosition_OTT(xcon, position, bstartDecoders);
}
*/

XSTATUS LLT_SetSpeed(XCONNECTION xcon, XLONG speed)
{
    XDEBUG_DEFINE_FUNC(LLT_Seek);
    return (XSTATUS) XH_SetSpeed(xcon, speed);
}

XSTATUS LLT_StartLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartLive);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, Decoder: %d",xcon,tuner,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

     status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_LIVE, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_LIVE);
    if (status != XSTATUS_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveOpen(tuner, demux, decoder, xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_2(0u, "XH_LiveOpen(xcon=%d) failed, status %d!", xcon, xhStatus);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStart(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	xhStatus = XH_LiveClose(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Live started (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StopLive(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopLive);

    xhStatus = XH_LiveStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Live stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

extern unsigned char CORENotifyPnPDeviceInfo_arrive;

XSTATUS LLT_StopDTTLive(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopDTTLive);

    xhStatus = XH_LiveStop_DTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStop_DTT(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveClose_DTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveClose_DTT(xcon=%d) failed!", xcon);
	if(CORENotifyPnPDeviceInfo_arrive==1)//LLT_USB_PLUGGED
		return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "DTT live stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}//XSTATUS LLT_StopDTTLive(XCONNECTION xcon)

XSTATUS   LLT_StartLive_OTT(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartStream);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, URL: %s, Demux: %d, Decoder: %d",xcon,url,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    //XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

    status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_OTT);
    if (status != X_OK) {
	return XSTATUS_ERROR;
    }

    secScrambling.isEnable = XTRUE;
    xhStatus = XH_StreamOpen_OTT((XUCHAR *)url, demux, decoder, xcon,secScrambling);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    LLT_Seek(xcon, position, mode);
    LLT_SetSpeed(xcon, speed);

    xhStatus = XH_StreamStart_OTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStart(xcon=%d) failed!", xcon);
	xhStatus = XH_StreamClose_OTT(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
    XDEBUG_MILESTONE_1(0u, "HTTP Streaming started (xcon=%d)", xcon);
    return XSTATUS_OK;

}
XSTATUS LLT_StopLive_OTT(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopStream);

    xhStatus = XH_StreamStop_OTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStop_OTT(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }
    XDEBUG_MILESTONE_0(0u,"XH_StreamStop_OTT passed"); 	
    xhStatus = XH_StreamClose_OTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "HTTP Streaming stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}


XSTATUS   LLT_StartPlay_NET(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed)
{
     XSTATUS         status;
    XH_STATUS       xhStatus;
   // XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartPlay_NET);
    //SYSTEM_STATUS ret; 
	//ret=AVDS_ReadConfigFile();
	//AVDS_Start_Session("PLAYBACK_FROM_NAS", CheckSpeed, 1000, 7000);
	//if (ret==MSL_SRV_STATUS_OK) 
	 //  XDEBUG_MILESTONE_0(0u, "connected to avds");
    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, URL: %s, Demux: %d, Decoder: %d",xcon,url,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    //XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    //XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

  status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_STREAMING);
    if (status != X_OK) {
	return XSTATUS_ERROR;
    }

    //secScrambling.isEnable = XFALSE;
    xhStatus = XH_Play_NETOpen((XUCHAR *)url, demux, decoder, xcon,position);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    // LLT_Seek(xcon, position, mode);
    // LLT_SetSpeed(xcon, speed);

    xhStatus = XH_Play_NETStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStart(xcon=%d) failed!", xcon);
	xhStatus = XH_Play_NETClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
#ifdef AVDS_ON	
	SYSTEM_STATUS ret; 
	//ret=AVDS_ReadConfigFile();
	// X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 1000);
	ret=AVDS_Start_Session("PLAYBACK_FROM_NAS", CheckSpeed, 1000, 7000);
	if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, "started AVDS session: PLAYBACK_FROM_NAS");
	 else 
	 XDEBUG_MILESTONE_0(0u, " failed to start AVDS session: PLAYBACK_FROM_NAS");
#endif	 
	 
    XDEBUG_MILESTONE_1(0u, "HTTP Streaming has started (xcon=%d)", xcon);
	
    return XSTATUS_OK;

}
XSTATUS LLT_StopPlay_NET(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopPlay_NET);
#ifdef AVDS_ON
	SYSTEM_STATUS ret; 
	AVDS_STATUS  session_status;
	ret = AVDS_Stop_Session("PLAYBACK_FROM_NAS");
    if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, "stopped AVDS session: PLAYBACK_FROM_NAS");
	 else 
	  XDEBUG_MILESTONE_0(0u, "failed to stop AVDS session: PLAYBACK_FROM_NAS");
	  
   ret = AVDS_Query_Status("PLAYBACK_FROM_NAS",10000,&session_status);
    if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, " AVDS query status : PLAYBACK_FROM_NAS OK");
	   if (session_status==AVDS_OK) 
	   XDEBUG_MILESTONE_0(0u, " AVDS RESULT : PLAYBACK_FROM_NAS OK");
	   else{
	XDEBUG_MILESTONE_0(0u, " AVDS RESULT : PLAYBACK_FROM_NAS Failed");
	}
#endif
    xhStatus = XH_Play_NETStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_Play_NETClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "HTTP Streaming has stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS         LLT_GetStreamConfig(char * streamName, XL_STREAM_CONFIG * streamConfig)
{
    size_t i;
    XDEBUG_DEFINE_FUNC(LLT_GetStreamConfig);
    if ((!streamName) || (*streamName == '\0')) {
	XDEBUG_ERROR_0(0u, "No stream name specified!");
	return XSTATUS_ERROR;
    }

    if (!streamConfig) {
	XDEBUG_ERROR_0(0u, "Invalid pointer for streamConfig!");
	return XSTATUS_ERROR;
    }
    for (i= (size_t) 0; i<(sizeof(ProgramConfigs)/sizeof(ProgramConfigs[0])); i++) {
	if (0 == strncmp(streamName, ProgramConfigs[i].streamName, (size_t) 32)) {
	    memcpy(streamConfig, &ProgramConfigs[i].config, sizeof(*streamConfig));
	    return XSTATUS_OK;
	}
    }
    XDEBUG_WARNING_1(0u, "Couldn't find a stream config for %s!", streamName);
    return XSTATUS_ERROR;
}

XSTATUS         LLT_GetProgramDescriptor(char * streamName, char * channelName, XH_PROGRAM_DESCRIPTOR * programDescriptor)
{
    size_t i;
    XDEBUG_DEFINE_FUNC(LLT_GetProgramDescriptor)
	;

    if ((!streamName) || (*streamName == '\0')) {
	XDEBUG_ERROR_0(0u, "No stream name specified!");
	return XSTATUS_ERROR;
    }

    if ((!channelName) || (*channelName == '\0')) {
	XDEBUG_ERROR_0(0u, "No channel name specified!");
	return XSTATUS_ERROR;
    }

    if (!programDescriptor) {
	XDEBUG_ERROR_0(0u, "Invalid pointer for programDescriptor!");
	return XSTATUS_ERROR;
    }

    for (i= (size_t) 0; i<(sizeof(ProgramConfigs)/sizeof(ProgramConfigs[0])); i++) {
	if (
		(0 == strncmp(streamName, ProgramConfigs[i].streamName, (size_t) 32))  &&
		(0 == strncmp(channelName, ProgramConfigs[i].channelName, (size_t) 32))
	   ) {
	    memcpy(programDescriptor, &ProgramConfigs[i].programDescriptor, sizeof(*programDescriptor));
	    XDEBUG_HIGH_REPORT_4(0u, "%s:%s: pids: %d, %s scrambled: ",streamName, channelName, programDescriptor->numPids, programDescriptor->isScrambled ? "" : "not");
	    return XSTATUS_OK;
	}
    }
    XDEBUG_WARNING_2(0u, "Couldn't find a program descriptor for %s:%s!", streamName, channelName);
    return XSTATUS_ERROR;
}

XSTATUS LLT_GetDevices(LLT_CONNECTION_TYPE type, int idx, XCONNECTION * xcon, XULONG * tuner, XULONG * demux, XULONG *decoder)
{
    size_t i;	
    XDEBUG_DEFINE_FUNC(LLT_GetDevices)
	

    for (i=(size_t) 0; i<(sizeof(DeviceList)/sizeof(DeviceList[0])); i++) {
	if ((DeviceList[i].type == type) && (DeviceList[i].idx == idx)) {
	    *xcon = DeviceList[i].xcon;
	    *tuner = DeviceList[i].tuner;
	    *demux = DeviceList[i].demux;
	    *decoder = DeviceList[i].decoder;
	    XDEBUG_HIGH_REPORT_7(0u, "Type (%s) %d:%d: xcon: %d, tuner: %d, demux: %d, decoder: %d", GetXconType(type),type, idx, *xcon, *tuner, *demux, *decoder);
	    return XSTATUS_OK;
	}
    }
    XDEBUG_HIGH_REPORT_2(0u, "No config found for %d:%d!", type, idx);
    return XSTATUS_ERROR;
}

void LLT_Create_XML_Results(void)
{
	size_t i;
    char result_str[200]; 
	char  xml_start[]="<?xml version=\"1.0\"?>\n <?xml-stylesheet type=\"text/xsl\" href=\"LLT_RESULTS.xsl\" ?> \n <LLT_TEST_RUN_REPORT>\n <LLT_HEADER/>\n  <LLT_RESULT_LISTING>\n";
	char  xml_end[]=" </LLT_RESULT_LISTING> \n </LLT_TEST_RUN_REPORT>\n"; 
	FILE * pFile;
	
	XDEBUG_DEFINE_FUNC(LLT_Create_XML_Results)
	;
    //CI 
    
    pFile = fopen ("LLT_RESULTS.xml","w+");
	 if (pFile==NULL)
	 {
	 XDEBUG_WARNING_0(0u, "LLT_RESULTS.xml could not be opened!!!");
	 return;
	 }
   fputs (xml_start,pFile);
   for(i=0; i< number_of_tests; i++) {
	switch (Test_Data[i].result) {
	    case E_LLT_TEST_STATUS_NOT_RUN:
	    strcpy(result_str,"<LLT_RUN_TEST_NOT_RUN>\n <TEST_NAME> ");
		strcat(result_str,Test_Data[i].name);
		strcat(result_str,"</TEST_NAME>\n </LLT_RUN_TEST_NOT_RUN>\n");
		break;
	    case E_LLT_TEST_STATUS_FAILED:
		strcpy(result_str,"<LLT_RUN_TEST_FAILED>\n <TEST_NAME> ");
		strcat(result_str,Test_Data[i].name);
		strcat(result_str,"</TEST_NAME>\n </LLT_RUN_TEST_FAILED>\n");
		break;
	    case E_LLT_TEST_STATUS_PASSED:
		strcpy(result_str,"<LLT_RUN_TEST_PASSED>\n <TEST_NAME> ");
		strcat(result_str,Test_Data[i].name);
		strcat(result_str,"</TEST_NAME>\n </LLT_RUN_TEST_PASSED>\n");
		break;
		default:
		XDEBUG_WARNING_1(0u, "Found unsupported LLT_TEST_STATUS : %d", Test_Data[i].result);
		return;
	}
   fputs (result_str,pFile);}
   fputs (xml_end,pFile);
   fclose (pFile);

}
void LLT_PrintTestStatus(void) {
    size_t i;
    char result_str[10]; /* "To resume" */
    XDEBUG_DEFINE_FUNC(LLT_PrintTestStatus)
	;
    //CI 
    FILE * pFile;
    pFile = fopen ("LLT_RESULTS.txt","w+");
	 if (pFile==NULL)
	 {
	 XDEBUG_WARNING_0(0u, "LLT_RESULTS.txt could not be opened!!!");
	 }
    char LLT_result[100];
    
    for(i=0; i< number_of_tests; i++) {
	switch (Test_Data[i].result) {
	    case E_LLT_TEST_STATUS_NOT_RUN:
		sprintf(result_str, "Not run");
		break;
	    case E_LLT_TEST_STATUS_FAILED:
		sprintf(result_str, "Failed");
		break;
	    case E_LLT_TEST_STATUS_WARNING:
		sprintf(result_str, "Warning");
		break;
	    case E_LLT_TEST_STATUS_PASSED:
		sprintf(result_str, "Passed");
		break;
	    case E_LLT_TEST_STATUS_RUNNING:
		sprintf(result_str, "Running");
		break;
	    case E_LLT_TEST_STATUS_TO_RESUME:
		sprintf(result_str, "To resume");
		break;
	    default:
		sprintf(result_str, "INVALID!");
	}
	XDEBUG_MILESTONE_4(0u, "%20s\t0x%08x\t%d %s",Test_Data[i].name,Test_Data[i].func, Test_Data[i].result, result_str);
	// ci report
  if (pFile!=NULL)
  {  
     sprintf (LLT_result,"%-*s  %s\n", 80,Test_Data[i].name,result_str );

    fputs (LLT_result,pFile);
  }
  
    
  }
   if (pFile!=NULL)
	{
	fclose (pFile);
	}
	
	LLT_Create_XML_Results();
	
 }


XSTATUS LLT_SetTestResult(LLT_TEST test, LLT_TEST_STATUS result)
{
    size_t i;
    XSTATUS status = XSTATUS_ERROR;
    XDEBUG_DEFINE_FUNC(LLT_SetTestResult)
	;

    for(i=0; i< number_of_tests; i++) {
	if (Test_Data[i].func == test) {
	    XDEBUG_HIGH_REPORT_3(0u, "Setting result for test test 0x%X (%s) to %d", test, Test_Data[i].name, result);
	    Test_Data[i].result = result;
	    status = XSTATUS_OK;
	    break;
	}
    }

     if (XSTATUS_OK != status)  
    {
	XDEBUG_WARNING_1(0u, "Test 0x%X not found!", test);
    }

    printf("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : 1\n");		
	
    if (E_LLT_TEST_STATUS_PASSED != result)  
    {
	 printf("CI_CHECKPOINT TOTAL_FAIL_COUNT : 1\n");	
	 printf("CI_COUNT -> 1 FAIL of 1\n");
    }
    else
   {
            printf("CI_CHECKPOINT TOTAL_PASS_COUNT : 1\n");	
	     printf("CI_CHECKPOINT TOTAL_ERROR_COUNT : 0\n");	
            printf("CI_CHECKPOINT TEST PASSED\n");
	   
   }
    return status;

}

XSTATUS LLT_ClearResume(void) {
    XDEBUG_DEFINE_FUNC(LLT_ClearResume)
	;
    XDEBUG_MILESTONE_0(0u, "Disabling resume on reboot");
    return LLT_SetResume((LLT_TEST) NULL);
}

XSTATUS LLT_SetResume(LLT_TEST test) {
    size_t i;
    size_t pos = (size_t) -1;
    XSTATUS status = XSTATUS_ERROR;
    XDEBUG_DEFINE_FUNC(LLT_SetResume)
	;

    XDEBUG_MILESTONE_1(0u, "Setting resume test as 0x%X", test);

    for(i=0; i< sizeof(Test_Data)/sizeof(Test_Data[0]); i++) {
	if (Test_Data[i].func == test) {
	    XDEBUG_HIGH_REPORT_3(0u, "identified test 0x%X (%s) as being at position %d", test, Test_Data[i].name, (int) i);
	    pos = i;
	    break;
	}
    }

    if (test == (LLT_TEST) NULL) {
	for(i=0; i< sizeof(Test_Data)/sizeof(Test_Data[0]); i++) {
	    if (Test_Data[i].result == E_LLT_TEST_STATUS_TO_RESUME) {
		Test_Data[i].result = E_LLT_TEST_STATUS_NOT_RUN;
	    }
	}
	status = XSTATUS_OK;
    } else {
	if (pos == (size_t) -1) {
	    XDEBUG_ERROR_1(0u, "Test 0x%X not found!", test);
	} else {
	    Test_Data[i].result = E_LLT_TEST_STATUS_TO_RESUME;
	    status = XSTATUS_OK;
	}
    }

    /* Save the tests DB on disk */
    LLT_StoreTests(LLT_TEST_FILENAME);
    return status;

}

XSTATUS LLT_GetNextTest(LLT_TEST * test)
{
 	size_t i;
    XSTATUS status = XSTATUS_ERROR;
    XDEBUG_DEFINE_FUNC(LLT_GetNextTest)
	;

    XDEBUG_MILESTONE_0(0u, "Finding next test...");

    *test = (LLT_TEST)NULL;

    for(i=0; i< number_of_tests; i++)
	{
		if (Test_Data[i].result == E_LLT_TEST_STATUS_TO_RESUME)
		{
		    *test = Test_Data[i].func;
			XDEBUG_HIGH_REPORT_3(0u, "Found test 0x%X (%s) at position %d", test, Test_Data[i].name, (int) i);
		    status = XSTATUS_OK;
		    break;
		}
    }

    if (!(*test))
	{
		XDEBUG_HIGH_REPORT_0(0u, "No testing needing resume, looking for the first test not yet run");

		for(i=0; i< number_of_tests; i++)
		{
		    if (Test_Data[i].result == E_LLT_TEST_STATUS_NOT_RUN)
			{
				
				*test = Test_Data[i].func;
				XDEBUG_HIGH_REPORT_3(0u, "Found test 0x%X (%s) at position %d", test, Test_Data[i].name, (int) i);
				status = XSTATUS_OK;
				break;
		    }
		}
    }

    if (!(*test))
	{
		XDEBUG_WARNING_0(0u, "No tests remaining!");
    }
    return status;
}

void LLT_Reboot(void)
{
    volatile int i;

    /* Give some time to flush debug */
    X_NDS_OS_Time_Delay(5 * X_NDS_OS_Time_Tick_Per_Sec());

    /* First try division by 0 */
    i = 5;
    i/=(i-5);

    /* Now try an unaligned pointer deference */
    i = 5;
    i = *(int *)i;

    /* Null ptr deference */
    i = 0;
    i = *(int *)i;

    return;
}

XSTATUS LLT_StoreTests(char * filename)
{
    XSTATUS status = XSTATUS_ERROR;
    XTVFSSTATUS xtvfsstatus;
    xtvfsFile fp =(xtvfsFile) -1;
    int bytes_to_write = 0;
    int bytes_written = 0;

    char validation_str[30];

    XDEBUG_DEFINE_FUNC(LLT_StoreTests)
	;

    XDEBUG_MILESTONE_1(0u, "Storing current tests DB in %s", filename);

    xtvfsstatus = XFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &fp);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

    sprintf(validation_str,"%s %s", __DATE__, __TIME__);
    bytes_to_write = sizeof(validation_str);
    xtvfsstatus = XTVFS_WriteEx(fp, validation_str, bytes_to_write, &bytes_written);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);
    status = (bytes_to_write == bytes_written) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

    bytes_to_write = sizeof(Test_Data);
    xtvfsstatus = XTVFS_WriteEx(fp, (char *)Test_Data, bytes_to_write, &bytes_written);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);
    status = (bytes_to_write == bytes_written) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
    if (fp != (xtvfsFile) -1) {
	XTVFS_Close(fp);
    }
    if (status != XSTATUS_OK) {
	XDEBUG_ERROR_5(0u, "Error occured for file %s: last status %d 0x%x (%d/%d bytes written)", filename, xtvfsstatus, xtvfsstatus, bytes_written, bytes_to_write);
    }
    return status;
}
XSTATUS LLT_LoadTests(char * filename)
{
    XSTATUS status = XSTATUS_ERROR;
    XTVFSSTATUS xtvfsstatus;
    xtvfsFile fp =(xtvfsFile) -1;
    int bytes_to_read = 0;
    int bytes_read = 0;

    char validation_str[30];
    char file_validation_str[30];

    XDEBUG_DEFINE_FUNC(LLT_LoadTests)
	;

    XDEBUG_MILESTONE_1(0u, "Loading current tests DB from %s", filename);

    xtvfsstatus = XFS_Open(filename, XFS_MODE_READ, NULL, &fp);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

    sprintf(validation_str,"%s %s", __DATE__, __TIME__);
    bytes_to_read = sizeof(validation_str);
    xtvfsstatus = XTVFS_ReadEx(fp, file_validation_str, bytes_to_read, &bytes_read);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);
    status = (bytes_to_read == bytes_read) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

    if (0 != strncmp(validation_str, file_validation_str, sizeof(file_validation_str))) {
	XDEBUG_WARNING_2(0u, "Validation string mismatch: disk %s, local %s", file_validation_str, validation_str);
	status = XSTATUS_ERROR;
    }
    XERR_GO(status == XSTATUS_OK);

    bytes_to_read = sizeof(Test_Data);
    xtvfsstatus = XTVFS_ReadEx(fp, (char *) Test_Data, bytes_to_read, &bytes_read);
    status = (xtvfsstatus == XTVFS_SUCCEED) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);
    status = (bytes_to_read == bytes_read) ? XSTATUS_OK : XSTATUS_ERROR;
    XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
    if (fp != (xtvfsFile) -1) {
	XTVFS_Close(fp);
    }
    if (status != XSTATUS_OK) {
	XDEBUG_ERROR_5(0u, "Error occured for file %s: last status %d 0x%x (%d/%d bytes read)", filename, xtvfsstatus, xtvfsstatus, bytes_read, bytes_to_read);
    }
    return status;
}

XSTATUS LLT_DeleteTests(char * filename)
{
    XSTATUS status = XSTATUS_ERROR;
    XTVFSSTATUS xtvfsstatus;
    XDEBUG_DEFINE_FUNC(LLT_DeleteTests)
	;

    xtvfsstatus = XTVFS_Delete(filename);
    if (xtvfsstatus == XTVFS_SUCCEED) {
	status = XSTATUS_OK;
	XDEBUG_MILESTONE_1(0u, "%s deleted successfully", filename);
    } else {
	XDEBUG_ERROR_3(0u, "%s not deleted: %d 0x%x", filename, xtvfsstatus, xtvfsstatus);
    }

    return status;
}


#ifdef HARMONIZER_CONFIG_STUB_COMMUNICATION
XSTATUS NDSCOM_Init (void)
{
    XDEBUG_DEFINE_FUNC(NDSCOM_Init)
	;
    XDEBUG_ASSERT_ZERO("No communication should be done!");
    return XSTATUS_ERROR;
}
XSTATUS NDSCOM_SendMsg		( XUCHAR *comMsg )
{
    XDEBUG_DEFINE_FUNC(NDSCOM_SendMsg)
	;
    XDEBUG_ASSERT_ZERO("No communication should be done!");
    return XSTATUS_ERROR;
}
XSTATUS NDSCOM_ReceiveMsg	( XUCHAR *comMsg )
{
    XDEBUG_DEFINE_FUNC(NDSCOM_ReceiveMsg)
	;
    XDEBUG_ASSERT_ZERO("No communication should be done!");
    return XSTATUS_ERROR;
}
#endif /* HARMONIZER_CONFIG_STUB_COMMUNICATION */

/*void LLT_Test1(void)
{
    LLT_SetTestResult(LLT_Test1, E_LLT_TEST_STATUS_PASSED);
}

void LLT_Test2(void)
{
    LLT_SetTestResult(LLT_Test2, E_LLT_TEST_STATUS_WARNING);
    LLT_SetResume(LLT_Test3);
    LLT_Reboot();
}

void LLT_Test3(void)
{
    LLT_SetTestResult(LLT_Test3, E_LLT_TEST_STATUS_FAILED);
}
*/

XSTATUS   LLT_Start_NON_TS(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed)
{
     XSTATUS         status;
    XH_STATUS       xhStatus;
   // XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_Start_NON_TS);
    //SYSTEM_STATUS ret; 
	//ret=AVDS_ReadConfigFile();
	//AVDS_Start_Session("PLAYBACK_FROM_NAS", CheckSpeed, 1000, 7000);
	//if (ret==MSL_SRV_STATUS_OK) 
	 //  XDEBUG_MILESTONE_0(0u, "connected to avds");
    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, URL: %s, Demux: %d, Decoder: %d",xcon,url,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    //XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    //XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

  status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_NON_TS);
    if (status != X_OK) {
	return XSTATUS_ERROR;
    }

    //secScrambling.isEnable = XFALSE;
    xhStatus = XH_NON_TS_Open((XUCHAR *)url, demux, decoder, xcon,position);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_NON_TS_Open(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    // LLT_Seek(xcon, position, mode);
    // LLT_SetSpeed(xcon, speed);

    xhStatus = XH_NON_TS_Start(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_NON_TS_Start(xcon=%d) failed!", xcon);
	xhStatus = XH_Play_NETClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
#ifdef AVDS_ON	
	SYSTEM_STATUS ret; 
	//ret=AVDS_ReadConfigFile();
	// X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * 1000);
	ret=AVDS_Start_Session("PLAYBACK_FROM_NAS", CheckSpeed, 1000, 7000);
	if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, "started AVDS session: PLAYBACK_FROM_NAS");
	 else 
	 XDEBUG_MILESTONE_0(0u, " failed to start AVDS session: PLAYBACK_FROM_NAS");
#endif	 
	 
    XDEBUG_MILESTONE_1(0u, "NON TS HTTP Streaming has started (xcon=%d)", xcon);
	
    return XSTATUS_OK;

}
XSTATUS LLT_Stop_NON_TS(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_Stop_NON_TS);
#ifdef AVDS_ON
	SYSTEM_STATUS ret; 
	AVDS_STATUS  session_status;
	ret = AVDS_Stop_Session("PLAYBACK_FROM_NAS");
    if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, "stopped AVDS session: PLAYBACK_FROM_NAS");
	 else 
	  XDEBUG_MILESTONE_0(0u, "failed to stop AVDS session: PLAYBACK_FROM_NAS");
	  
   ret = AVDS_Query_Status("PLAYBACK_FROM_NAS",10000,&session_status);
    if (ret==MSL_SRV_STATUS_OK) 
	   XDEBUG_MILESTONE_0(0u, " AVDS query status : PLAYBACK_FROM_NAS OK");
	   if (session_status==AVDS_OK) 
	   XDEBUG_MILESTONE_0(0u, " AVDS RESULT : PLAYBACK_FROM_NAS OK");
	   else{
	XDEBUG_MILESTONE_0(0u, " AVDS RESULT : PLAYBACK_FROM_NAS Failed");
	}
#endif
    xhStatus = XH_NON_TS_Stop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_NON_TS_Stop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_NON_TS_Close(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_NON_TS_Close(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "NON_TS HTTP Streaming has stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StartDTTLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig, DTTV_MODULATION_PARAMS *DTT_streamConfig)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartDTTLive);
	
    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, Decoder: %d",xcon,tuner,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
	
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

    XDEBUG_HIGH_REPORT_0(0u, "LLT_StartDTTLive call to the function DEVMGR_AllocateXcon");
	status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_LIVE, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_DTT);
	
    if (status != XSTATUS_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

	/*
	/////////////////////////////////////////////////////////////////////////////////////////////
	printf(" AVI: DTT_streamConfig from LLT_StartDTTLive\n");	
	printf(" AVI: DTT_streamConfig->carrier_mode=%d (1)\n",DTT_streamConfig->carrier_mode);	
	printf(" AVI: DTT_streamConfig->bandwidth=%d (0)\n",DTT_streamConfig->bandwidth);	
	printf(" AVI: DTT_streamConfig->guard=%d (4)\n",DTT_streamConfig->guard);	
	printf(" AVI: DTT_streamConfig->spectrum_mode=%d (2)\n",DTT_streamConfig->spectrum_mode);	
	printf(" AVI: DTT_streamConfig->qam_mode=%d (2)\n",DTT_streamConfig->qam_mode);	
	printf(" AVI: DTT_streamConfig->code_rate=%d (5)\n",DTT_streamConfig->code_rate);	
	printf(" AVI: DTT_streamConfig->hierarchy=%d (0)\n",DTT_streamConfig->hierarchy);	
	printf(" AVI: DTT_streamConfig->stream_hierarchy=%d (2)\n",DTT_streamConfig->stream_hierarchy);	
	/////////////////////////////////////////////////////////////////////////////////////////////
	*/
    XDEBUG_HIGH_REPORT_0(0u,"LLT_StartDTTLive call to the function XH_LiveDTTOpen");
	xhStatus = XH_LiveDTTOpen(tuner, demux, decoder, xcon, &(*DTT_streamConfig));
	
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_2(0u, "XH_LiveDTTOpen(xcon=%d) failed, status %d!", xcon, xhStatus);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_HIGH_REPORT_0(0u,"LLT_StartDTTLive call to the function XH_LiveStart_DTT");
	xhStatus = XH_LiveStart_DTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStart_DTT(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	xhStatus = XH_LiveClose_DTT(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "DTT Live started (xcon=%d)", xcon);
    return XSTATUS_OK;
}//LLT_StartDTTLive

XSTATUS LLT_StopRecord_DTT(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopRecord_DTT);

    xhStatus = XH_RecordStop_DTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordStop_DTT(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_RecordClose_DTT(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_RecordClose_DTT(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "DTT Record stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}//XSTATUS LLT_StopRecord_DTT(XCONNECTION xcon)

XSTATUS LLT_StartRecord_DTT(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename, DTTV_MODULATION_PARAMS *DTT_streamConfig)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(Function LLT_StartRecord_DTT);
	

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, File: %s",xcon,tuner,demux,filename);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

    status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_RECORD, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_DTT_RECORD);
    if (status != X_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    secScrambling.isEnable = XFALSE;
    xhStatus = XH_RecordOpen_DTT(tuner, demux,(XUCHAR *)filename, xcon, secScrambling,&(*DTT_streamConfig));
    if (xhStatus != XH_OK) {
		XDEBUG_ERROR_1(0u, "XH_RecordOpen_DTT(xcon=%d) failed!", xcon);
		status = DEVMGR_FreeXcon(xcon);
		return XSTATUS_ERROR;
    }
	else 
		XDEBUG_MILESTONE_1(0u, "XH_RecordOpen_DTT(xcon=%d) Success!", xcon);
	

    xhStatus = XH_RecordStart_DTT(xcon);
    if (xhStatus != XH_OK) {
		XDEBUG_ERROR_1(0u, "XH_RecordStart_DTT(xcon=%d) failed!", xcon);
		xhStatus = XH_RecordClose_DTT(xcon);
		status = DEVMGR_FreeXcon(xcon);
		return XSTATUS_ERROR;
    }
	else 
		XDEBUG_MILESTONE_1(0u, "XH_RecordStart_DTT(xcon=%d) Success!", xcon);

    XDEBUG_MILESTONE_1(0u, "DTT Recording started (xcon=%d)", xcon);
	
    return XSTATUS_OK;
}//XSTATUS LLT_StartRecord_DTT(XCONNECTION xcon...

XSTATUS   LLT_StartPlay_UDP(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url, XLONG position, XH_SEEK_MODE mode, XLONG speed)
{
     XSTATUS         status;
    XH_STATUS       xhStatus;
   // XH_SS_DESCRIPTOR secScrambling;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartPlay_UDP);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, URL: %s, Demux: %d, Decoder: %d",xcon,url,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    //XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    //XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

    status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_UDP_MULTICAST_STREAMING);
    if (status != X_OK) {
	return XSTATUS_ERROR;
    }

    //secScrambling.isEnable = XFALSE;
    xhStatus = XH_Play_UDPOpen(url, demux, decoder, xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_Play_UDPOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
/*gidon
    LLT_Seek(xcon, position, mode);
    LLT_SetSpeed(xcon, speed);
*/
    xhStatus = XH_Play_UDPStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStart(xcon=%d) failed!", xcon);
	xhStatus = XH_Play_UDPClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }
    XDEBUG_MILESTONE_1(0u, "HTTP Streaming has started (xcon=%d)", xcon);
    return XSTATUS_OK;

}
XSTATUS LLT_StopPlay_UDP(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopPlay_UDP);

    xhStatus = XH_Play_UDPStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_Play_UDPClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_StreamClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "HTTP Streaming has stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

#ifdef LLT_DRM_OTT

XSTATUS   LLT_StartLive_OTT_DRM(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig,char *url,char *asset_id, XLONG position, XH_SEEK_MODE mode, XLONG speed)   {
	    XSTATUS         status;
	    XH_STATUS       xhStatus;
	    XH_SS_DESCRIPTOR secScrambling;
	    int i;
	    XDEBUG_DEFINE_FUNC(LLT_StartLive_OTT_DRM);

	    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, URL: %s, Demux: %d, Decoder: %d",xcon,url,demux,decoder);
	    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
	    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
	    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);

		
	    for (i=0; i<programDescriptor->numPids; i++) 
		   XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
	    
    	   XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

#ifdef LLT_DRM_PLAYREADY
	    if (X_OK != DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD)) 
#else
	    if (X_OK != DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_PLAYBACK, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_OTT_DRM)) 
#endif

	    {	    	         XDEBUG_ERROR_0(0u, "LLT_StartLive_OTT_DRM : DEVMGR_AllocateXcon failed!");			
			return XSTATUS_ERROR;
	    }

	    secScrambling.isEnable = XTRUE;
		
	    if (XH_OK !=  XH_StreamOpen_LIVE_OTT_DRM((XUCHAR *)url,asset_id, demux, decoder, xcon,secScrambling)) {
		XDEBUG_ERROR_1(0u, "XH_StreamOpen_LIVE_OTT_DRM(xcon=%d) failed!", xcon);
		status = DEVMGR_FreeXcon(xcon);
		return XSTATUS_ERROR;
	    }

	    LLT_Seek(xcon, position, mode);
	    LLT_SetSpeed(xcon, speed);

	    if (XH_OK != XH_StreamStart_LIVE_OTT_DRM(xcon) ) {
		XDEBUG_ERROR_1(0u, "XH_StreamStart_LIVE_OTT_DRM(xcon=%d) failed!", xcon);
		xhStatus = XH_StreamClose_LIVE_OTT_DRM(xcon);
		status = DEVMGR_FreeXcon(xcon);
		return XSTATUS_ERROR;
	    }
		
	    XDEBUG_MILESTONE_1(0u, "OTT DRM HTTP Streaming started (xcon=%d)", xcon);
	    return XSTATUS_OK;

}
XSTATUS LLT_StopLive_OTT_DRM(XCONNECTION xcon)  {
	    XH_STATUS       xhStatus;
	    XSTATUS         status;
	    XDEBUG_DEFINE_FUNC(LLT_StopLive_OTT_DRM);

	    if (XH_OK != XH_StreamStop_LIVE_OTT_DRM(xcon)) {
		XDEBUG_ERROR_1(0u, "XH_StreamStop_LIVE_OTT_DRM(xcon=%d) failed!", xcon);
		return XSTATUS_ERROR;
	    }
	    XDEBUG_MILESTONE_0(0u,"XH_StreamStop_LIVE_OTT_DRM passed"); 	
		
	    if (XH_OK != XH_StreamClose_LIVE_OTT_DRM(xcon)) {
		XDEBUG_ERROR_1(0u, "XH_StreamClose_LIVE_OTT_DRM(xcon=%d) failed!", xcon);
		return XSTATUS_ERROR;
	    }

	    if (XH_OK != DEVMGR_FreeXcon(xcon)) {
		XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
		return XSTATUS_ERROR;
	    }

	    XDEBUG_MILESTONE_1(0u, "OTT DRM HTTP Streaming stopped (xcon=%d)", xcon);
   	    return XSTATUS_OK;
}

XSTATUS LLT_StartLive_Using_VG_SESSION(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XULONG tuner, XL_STREAM_CONFIG * streamConfig,unsigned short network_id,unsigned short service_id,unsigned short CAS_ID)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    int i;
    XDEBUG_DEFINE_FUNC(LLT_StartLive_Using_VG_SESSION);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, Decoder: %d",xcon,tuner,demux,decoder);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

     status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_LIVE, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_LIVE_USING_VG_SESSION);
    if (status != XSTATUS_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveOpen_Using_VG_SESSION(tuner, demux, decoder, xcon,network_id,service_id,CAS_ID);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_2(0u, "XH_LiveOpen_Using_VG_SESSION(xcon=%d) failed, status %d!", xcon, xhStatus);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveStart_Using_VG_SESSION(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStart_Using_VG_SESSION(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	xhStatus = XH_LiveClose_Using_VG_SESSION(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Live (Using VG_SESSION) started (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StopLive_Using_VG_SESSION(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopLive_Using_VG_SESSION);

    xhStatus = XH_LiveStop_Using_VG_SESSION(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveStop_Using_VG_SESSION(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_LiveClose_Using_VG_SESSION(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_LiveClose_Using_VG_SESSION(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Live(Using VG_SESSION) stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}
#endif

#ifdef LLT_MGW
XSTATUS LLT_StartGatewayLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner, XL_STREAM_CONFIG * streamConfig, char *filename,int socdesc)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    XH_SS_DESCRIPTOR secScrambling;
    int i;
	uint32_t SessionId = 0;
	uint32_t sessionHandle;
    XDEBUG_DEFINE_FUNC(LLT_StartGatewayLive);

    XDEBUG_HIGH_REPORT_4(0u, "XCON: %d, Tuner: %d, Demux: %d, File: %s",xcon,tuner,demux,filename);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

     status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_RECORD, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_RECORD);
    if (status != X_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }
	/*Ask VGC to setup sac 4 */
	LLT_MGW_Proximity_GetSessionId(&SessionId);
/*Get session id from client. */
	status = getSessionId(socdesc,&SessionId);
		if (status != X_OK) {
			XDEBUG_ERROR_1(0u, "getSessionId(xcon=%d) failed second tim!", xcon);
			return XSTATUS_ERROR;;
		}

	XDEBUG_HIGH_REPORT_1(0u,"Got session ID =  0x%x", SessionId);
	/*Got client Ses id. Now join running session.*/
	status = LLT_DRM_JoinRunningSessionById(VGC_HOME_NETWORK_URL_TYPE,SessionId,&sessionHandle);
	if (status != X_OK) {
		XDEBUG_ERROR_1(0u, "LLT_DRM_JoinRunningSessionById(xcon=%d) failed!", xcon);
		return XSTATUS_ERROR;
	}

	secScrambling.isEnable = XFALSE;
    xhStatus = XH_GW_StreamLiveOpen(tuner, demux,(XUCHAR *)filename, xcon, secScrambling, socdesc,SessionId);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_StreamLiveOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_GW_StreamLiveStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_StreamLiveStart(xcon=%d) failed!", xcon);
	xhStatus = XH_GW_StreamLiveClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Gateway live started (xcon=%d)", xcon);
    return XSTATUS_OK;
}

XSTATUS LLT_StopGatewayLive(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopGatewayLive);

    xhStatus = XH_GW_StreamLiveStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_StreamLiveStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_GW_StreamLiveClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_StreamLiveClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "Gateway live stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

/************************************************************************************/
XSTATUS LLT_StartMGWClientLive(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG tuner,XULONG decoder, XL_STREAM_CONFIG * streamConfig,int socdesc)
{
    XSTATUS         status;
    XH_STATUS       xhStatus;
    int i;
	uint32_t internalSessionId;
    XDEBUG_DEFINE_FUNC(LLT_StartMGWClientLive);

    XDEBUG_HIGH_REPORT_3(0u, "XCON: %d, Tuner: %d, Demux: %d",xcon,tuner,demux);
    XDEBUG_HIGH_REPORT_3(0u, "Stream config: coding: %d, transport: %d, audio: %d", streamConfig->coding, streamConfig->transport, streamConfig->audioType);
    XDEBUG_HIGH_REPORT_4(0u, "Stream tuning config: frequecy: %d, polarity: %d, fec: %d, symbol rate: %d", streamConfig->tuningConfig.frequency, streamConfig->tuningConfig.polarity, streamConfig->tuningConfig.FEC, streamConfig->tuningConfig.symbol_rate);
    XDEBUG_HIGH_REPORT_1(0u, "Number of pids: %d", programDescriptor->numPids);
    for (i=0; i<programDescriptor->numPids; i++) {
	XDEBUG_HIGH_REPORT_6(0u, "Pid #%d: 0x%X [%d], type: %d, ECM PID: 0x%X [%d]",i,programDescriptor->pidList[i].pid, programDescriptor->pidList[i].pid,programDescriptor->pidList[i].pidType,programDescriptor->pidList[i].ecmPid,programDescriptor->pidList[i].ecmPid);
    }
    XDEBUG_HIGH_REPORT_3(0u, "%s scrambled, %s, valid CW %s needed",programDescriptor->isScrambled ? "" : "not", programDescriptor->isAppend ? "append" : "truncate", programDescriptor->isValidCWNeeded ? "" : "not");

     status = DEVMGR_AllocateXcon(xcon, DEVMGR_ACTION_LIVE, streamConfig, programDescriptor,LLT_CONNECTION_TYPE_LIVE_ON_CLIENT);
    if (status != X_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_AllocateXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }
	
	LLT_MGW_Proximity_GetSessionId(&internalSessionId);
	XDEBUG_HIGH_REPORT_1(0u, "Session Id =  0x%x",internalSessionId);

	status = sendSessionId(socdesc,internalSessionId);
	if (status != X_OK) {
		XDEBUG_ERROR_1(0u, "sendSessionId(xcon=%d) failed!",xcon);
		return XSTATUS_ERROR;
    }
    xhStatus = XH_GW_CL_LiveOpen(tuner, demux,decoder, xcon,socdesc);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveOpen(xcon=%d) failed!", xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_GW_CL_LiveStart(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveStart(xcon=%d) failed!", xcon);
	xhStatus = XH_GW_CL_LiveClose(xcon);
	status = DEVMGR_FreeXcon(xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "MGW client live started (xcon=%d)", xcon);
    return XSTATUS_OK;
}

/************************************************************************************/
XSTATUS LLT_StopMGWClientLive(XCONNECTION xcon)
{
    XH_STATUS       xhStatus;
    XSTATUS         status;
    XDEBUG_DEFINE_FUNC(LLT_StopMGWClientLive);

    xhStatus = XH_GW_CL_LiveStop(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveStop(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    xhStatus = XH_GW_CL_LiveClose(xcon);
    if (xhStatus != XH_OK) {
	XDEBUG_ERROR_1(0u, "XH_GW_CL_LiveClose(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    status = DEVMGR_FreeXcon(xcon);
    if (status != XH_OK) {
	XDEBUG_ERROR_1(0u, "DEVMGR_FreeXcon(xcon=%d) failed!", xcon);
	return XSTATUS_ERROR;
    }

    XDEBUG_MILESTONE_1(0u, "MGW client live stopped (xcon=%d)", xcon);
    return XSTATUS_OK;
}

/************************************************************************************/
#endif
