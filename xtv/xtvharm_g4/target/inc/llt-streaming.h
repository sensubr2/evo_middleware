/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

\*****************************************************************************/
#ifndef _LLT_STREAMING_H_
#define _LLT_STREAMING_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvtypes.h"
#include "harmonizer.h"
#include "xhdebug.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "xporting.h"
#include "devmgr.h"
#include "harmutil.h"
#include "xtvfsapi.h"
#include "string.h"
#ifdef EOF_NOTIFICATION_IS_SUPPORTED
	#include "shimmessageparser.h"
#endif
#include "lowleveltests.h"
#include <stdlib.h>

void testMe (void);
void LLT_HTTP_STR_Channel_Change_IP_2_DSAT(void);
void LLT_HTTP_STR_Channel_Change_DSAT_2_IP(void);
void LLT_HTTP_STR_Channel_Change_IP_2_IP(void);
void LLT_HTTP_STR_W_OTHER_ACTIVITIES(void);
void LLT_STR_PB_MP2_CLR_LOW(void);
void LLT_STR_PB_MP2_SCR_LOW(void);
void LLT_STR_PB_MP4_CLR_LOW(void);
void LLT_STR_PB_MP4_SCR_LOW(void);
void LLT_STR_PB_MP2_CLR_NOR(void);
void LLT_STR_PB_MP2_SCR_NOR(void);
void LLT_STR_PB_MP4_CLR_NOR(void);
void LLT_STR_PB_MP4_SCR_NOR(void);
void LLT_STR_PB_MP2_CLR_HIGH(void);
void LLT_STR_PB_MP2_SCR_HIGH(void);
void LLT_STR_PB_MP4_CLR_HIGH(void);
void LLT_STR_PB_MP4_SCR_HIGH(void);

void LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_LOW(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_CLR_LOW(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_SCR_LOW(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_NOR(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP2_SCR_NOR(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_CLR_NOR(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_SCR_NOR(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP2_CLR_HIGH(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP2_SCR_HIGH(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_CLR_HIGH(void);
void LLT_STR_PBOfActiveRecWithSetPos_MP4_SCR_HIGH(void);
void LLT_STR_PBOfActiveRecWithSetPos_YES_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_PBOfActiveRecWithSetPos_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_PBSpeedTransitionFromZero_MP2_CLR_LOW(void);
void LLT_STR_PBSpeedTransitionFromZero_MP2_SCR_LOW(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_CLR_LOW(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_SCR_LOW(void);
void LLT_STR_PBSpeedTransitionFromZero_MP2_CLR_NOR(void);
void LLT_STR_PBSpeedTransitionFromZero_MP2_SCR_NOR(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_CLR_NOR(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_SCR_NOR(void);
void LLT_STR_PBSpeedTransitionFromZero_MP2_CLR_HIGH(void);
void LLT_STR_PBSpeedTransitionFromZero_MP2_SCR_HIGH(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_CLR_HIGH(void);
void LLT_STR_PBSpeedTransitionFromZero_MP4_SCR_HIGH(void);

void LLT_STR_PBSpeedTransition_MP2_CLR_LOW(void);
void LLT_STR_PBSpeedTransition_MP2_SCR_LOW(void);
void LLT_STR_PBSpeedTransition_MP4_CLR_LOW(void);
void LLT_STR_PBSpeedTransition_MP4_SCR_LOW(void);
void LLT_STR_PBSpeedTransition_MP2_CLR_NOR(void);
void LLT_STR_PBSpeedTransition_MP2_SCR_NOR(void);
void LLT_STR_PBSpeedTransition_MP4_CLR_NOR(void);
void LLT_STR_PBSpeedTransition_MP4_SCR_NOR(void);
void LLT_STR_PBSpeedTransition_MP2_CLR_HIGH(void);
void LLT_STR_PBSpeedTransition_MP2_SCR_HIGH(void);
void LLT_STR_PBSpeedTransition_MP4_CLR_HIGH(void);
void LLT_STR_PBSpeedTransition_MP4_SCR_HIGH(void);

void LLT_STR_PBIframeStress_MP2_CLR_LOW(void);
void LLT_STR_PBIframeStress_MP2_SCR_LOW(void);
void LLT_STR_PBIframeStress_MP4_CLR_LOW(void);
void LLT_STR_PBIframeStress_MP4_SCR_LOW(void);
void LLT_STR_PBIframeStress_MP2_CLR_NOR(void);
void LLT_STR_PBIframeStress_MP2_SCR_NOR(void);
void LLT_STR_PBIframeStress_MP4_CLR_NOR(void);
void LLT_STR_PBIframeStress_MP4_SCR_NOR(void);
void LLT_STR_PBIframeStress_MP2_CLR_HIGH(void);
void LLT_STR_PBIframeStress_MP2_SCR_HIGH(void);
void LLT_STR_PBIframeStress_MP4_CLR_HIGH(void);
void LLT_STR_PBIframeStress_MP4_SCR_HIGH(void);
void LLT_STR_PBIframeStress_YES_MP2_SCR_LOW(void);
void LLT_STR_PBIframeStress_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_PBIframeStress_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_Basic_BDL_PlayBack_MP2(void);
void LLT_STR_Basic_BDL_PREPARE_MDI_MP4(void);
void LLT_STR_PBOfActiveRec_MP2_CLR_LOW(void);
void LLT_STR_PBOfActiveRec_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRec_MP4_CLR_LOW(void);
void LLT_STR_PBOfActiveRec_MP4_SCR_LOW(void);
void LLT_STR_PBOfActiveRec_MP2_CLR_NOR(void);
void LLT_STR_PBOfActiveRec_MP2_SCR_NOR(void);
void LLT_STR_PBOfActiveRec_MP4_CLR_NOR(void);
void LLT_STR_PBOfActiveRec_MP4_SCR_NOR(void);
void LLT_STR_PBOfActiveRec_MP2_CLR_HIGH(void);
void LLT_STR_PBOfActiveRec_MP2_SCR_HIGH(void);
void LLT_STR_PBOfActiveRec_MP4_CLR_HIGH(void);
void LLT_STR_PBOfActiveRec_MP4_SCR_HIGH(void);
void LLT_STR_PBOfActiveRec_YES_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRec_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_PBOfActiveRec_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_LOW(void);
void LLT_STR_PBOfActiveRecFromEOF_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_CLR_LOW(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_SCR_LOW(void);
void LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_NOR(void);
void LLT_STR_PBOfActiveRecFromEOF_MP2_SCR_NOR(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_CLR_NOR(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_SCR_NOR(void);
void LLT_STR_PBOfActiveRecFromEOF_MP2_CLR_HIGH(void);
void LLT_STR_PBOfActiveRecFromEOF_MP2_SCR_HIGH(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_CLR_HIGH(void);
void LLT_STR_PBOfActiveRecFromEOF_MP4_SCR_HIGH(void);
void LLT_STR_PBOfActiveRecFromEOF_YES_MP2_SCR_LOW(void);
void LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_PBOfActiveRecFromEOF_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_NearLive_MP2_CLR_LOW(void);
void LLT_STR_NearLive_MP2_SCR_LOW(void);
void LLT_STR_NearLive_MP4_CLR_LOW(void);
void LLT_STR_NearLive_MP4_SCR_LOW(void);
void LLT_STR_NearLive_MP2_CLR_NOR(void);
void LLT_STR_NearLive_MP2_SCR_NOR(void);
void LLT_STR_NearLive_MP4_CLR_NOR(void);
void LLT_STR_NearLive_MP4_SCR_NOR(void);
void LLT_STR_NearLive_MP2_CLR_HIGH(void);
void LLT_STR_NearLive_MP2_SCR_HIGH(void);
void LLT_STR_NearLive_MP4_CLR_HIGH(void);
void LLT_STR_NearLive_MP4_SCR_HIGH(void);
void LLT_STR_NearLive_YES_MP2_SCR_LOW(void);
void LLT_STR_NearLive_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_NearLive_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_TMStress_MP2_CLR_LOW(void);
void LLT_STR_TMStress_MP2_SCR_LOW(void);
void LLT_STR_TMStress_MP4_CLR_LOW(void);
void LLT_STR_TMStress_MP4_SCR_LOW(void);
void LLT_STR_TMStress_MP2_CLR_NOR(void);
void LLT_STR_TMStress_MP2_SCR_NOR(void);
void LLT_STR_TMStress_MP4_CLR_NOR(void);
void LLT_STR_TMStress_MP4_SCR_NOR(void);
void LLT_STR_TMStress_MP2_CLR_HIGH(void);
void LLT_STR_TMStress_MP2_SCR_HIGH(void);
void LLT_STR_TMStress_MP4_CLR_HIGH(void);
void LLT_STR_TMStress_MP4_SCR_HIGH(void);
void LLT_STR_TMStress_YES_MP2_SCR_LOW(void);
void LLT_STR_TMStress_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_TMStress_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_SPTricks_MP2_CLR_LOW(void);
void LLT_STR_SPTricks_MP2_SCR_LOW(void);
void LLT_STR_SPTricks_MP4_CLR_LOW(void);
void LLT_STR_SPTricks_MP4_SCR_LOW(void);
void LLT_STR_SPTricks_MP2_CLR_NOR(void);
void LLT_STR_SPTricks_MP2_SCR_NOR(void);
void LLT_STR_SPTricks_MP4_CLR_NOR(void);
void LLT_STR_SPTricks_MP4_SCR_NOR(void);
void LLT_STR_SPTricks_MP2_CLR_HIGH(void);
void LLT_STR_SPTricks_MP2_SCR_HIGH(void);
void LLT_STR_SPTricks_MP4_CLR_HIGH(void);
void LLT_STR_SPTricks_MP4_SCR_HIGH(void);
void LLT_STR_SPTricks_YES_MP2_SCR_LOW(void);
void LLT_STR_SPTricks_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_SPTricks_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_SSTricks_MP2_CLR_LOW(void);
void LLT_STR_SSTricks_MP2_SCR_LOW(void);
void LLT_STR_SSTricks_MP4_CLR_LOW(void);
void LLT_STR_SSTricks_MP4_SCR_LOW(void);
void LLT_STR_SSTricks_MP2_CLR_NOR(void);
void LLT_STR_SSTricks_MP2_SCR_NOR(void);
void LLT_STR_SSTricks_MP4_CLR_NOR(void);
void LLT_STR_SSTricks_MP4_SCR_NOR(void);
void LLT_STR_SSTricks_MP2_CLR_HIGH(void);
void LLT_STR_SSTricks_MP2_SCR_HIGH(void);
void LLT_STR_SSTricks_MP4_CLR_HIGH(void);
void LLT_STR_SSTricks_MP4_SCR_HIGH(void);
void LLT_STR_SSTricks_YES_MP2_SCR_LOW(void);
void LLT_STR_SSTricks_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_SSTricks_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_SimpleCut_MP2_CLR_LOW(void);
void LLT_STR_SimpleCut_MP2_SCR_LOW(void);
void LLT_STR_SimpleCut_MP4_CLR_LOW(void);
void LLT_STR_SimpleCut_MP4_SCR_LOW(void);
void LLT_STR_SimpleCut_MP2_CLR_NOR(void);
void LLT_STR_SimpleCut_MP2_SCR_NOR(void);
void LLT_STR_SimpleCut_MP4_CLR_NOR(void);
void LLT_STR_SimpleCut_MP4_SCR_NOR(void);
void LLT_STR_SimpleCut_MP2_CLR_HIGH(void);
void LLT_STR_SimpleCut_MP2_SCR_HIGH(void);
void LLT_STR_SimpleCut_MP4_CLR_HIGH(void);
void LLT_STR_SimpleCut_MP4_SCR_HIGH(void);
void LLT_STR_SimpleCut_YES_MP2_SCR_LOW(void);
void LLT_STR_SimpleCut_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_SimpleCut_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_CutNearPB_MP2_CLR_LOW(void);
void LLT_STR_CutNearPB_MP2_SCR_LOW(void);
void LLT_STR_CutNearPB_MP4_CLR_LOW(void);
void LLT_STR_CutNearPB_MP4_SCR_LOW(void);
void LLT_STR_CutNearPB_MP2_CLR_NOR(void);
void LLT_STR_CutNearPB_MP2_SCR_NOR(void);
void LLT_STR_CutNearPB_MP4_CLR_NOR(void);
void LLT_STR_CutNearPB_MP4_SCR_NOR(void);
void LLT_STR_CutNearPB_MP2_CLR_HIGH(void);
void LLT_STR_CutNearPB_MP2_SCR_HIGH(void);
void LLT_STR_CutNearPB_MP4_CLR_HIGH(void);
void LLT_STR_CutNearPB_MP4_SCR_HIGH(void);
void LLT_STR_CutNearPB_YES_MP2_SCR_LOW(void);
void LLT_STR_CutNearPB_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_CutNearPB_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_StaticCut_MP2_CLR_LOW(void);
void LLT_STR_StaticCut_MP2_SCR_LOW(void);
void LLT_STR_StaticCut_MP4_CLR_LOW(void);
void LLT_STR_StaticCut_MP4_SCR_LOW(void);
void LLT_STR_StaticCut_MP2_CLR_NOR(void);
void LLT_STR_StaticCut_MP2_SCR_NOR(void);
void LLT_STR_StaticCut_MP4_CLR_NOR(void);
void LLT_STR_StaticCut_MP4_SCR_NOR(void);
void LLT_STR_StaticCut_MP2_CLR_HIGH(void);
void LLT_STR_StaticCut_MP2_SCR_HIGH(void);
void LLT_STR_StaticCut_MP4_CLR_HIGH(void);
void LLT_STR_StaticCut_MP4_SCR_HIGH(void);
void LLT_STR_StaticCut_YES_MP2_SCR_LOW(void);
void LLT_STR_StaticCut_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_StaticCut_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_DynamicCut_MP2_CLR_LOW(void);
void LLT_STR_DynamicCut_MP2_SCR_LOW(void);
void LLT_STR_DynamicCut_MP4_CLR_LOW(void);
void LLT_STR_DynamicCut_MP4_SCR_LOW(void);
void LLT_STR_DynamicCut_MP2_CLR_NOR(void);
void LLT_STR_DynamicCut_MP2_SCR_NOR(void);
void LLT_STR_DynamicCut_MP4_CLR_NOR(void);
void LLT_STR_DynamicCut_MP4_SCR_NOR(void);
void LLT_STR_DynamicCut_MP2_CLR_HIGH(void);
void LLT_STR_DynamicCut_MP2_SCR_HIGH(void);
void LLT_STR_DynamicCut_MP4_CLR_HIGH(void);
void LLT_STR_DynamicCut_MP4_SCR_HIGH(void);
void LLT_STR_DynamicCut_YES_MP2_SCR_LOW(void);
void LLT_STR_DynamicCut_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_DynamicCut_VIASAT_MP2_SCR_NOR_1(void);

void LLT_STR_SimpleAppend_MP2_CLR_LOW(void);
void LLT_STR_SimpleAppend_MP2_SCR_LOW(void);
void LLT_STR_SimpleAppend_MP4_CLR_LOW(void);
void LLT_STR_SimpleAppend_MP4_SCR_LOW(void);
void LLT_STR_SimpleAppend_MP2_CLR_NOR(void);
void LLT_STR_SimpleAppend_MP2_SCR_NOR(void);
void LLT_STR_SimpleAppend_MP4_CLR_NOR(void);
void LLT_STR_SimpleAppend_MP4_SCR_NOR(void);
void LLT_STR_SimpleAppend_MP2_CLR_HIGH(void);
void LLT_STR_SimpleAppend_MP2_SCR_HIGH(void);
void LLT_STR_SimpleAppend_MP4_CLR_HIGH(void);
void LLT_STR_SimpleAppend_MP4_SCR_HIGH(void);
void LLT_STR_SimpleAppend_YES_MP2_SCR_LOW(void);
void LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_SimpleAppend_VIASAT_MP2_CLR_NOR_2(void);
void LLT_STR_SimpleAppend_VIASAT_AVC_CLR_NOR(void);
void LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_CLR(void);
void LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_1(void);
void LLT_STR_SimpleAppend_VIASAT_MP2_SCR_NOR_2(void);
void LLT_STR_SimpleAppend_VIASAT_AVC_SCR_NOR(void);
void LLT_STR_SimpleAppend_VIASAT_AUDIO_ONLY_SCR(void);

void LLT_STR_2SR_With_Append_SD_SD(void);
void LLT_STR_2SR_With_Append_SD_HD(void);
void LLT_STR_2SR_With_Append_HD_HD(void);
void LLT_STR_2SR_With_Append_YES_MP2_SCR(void);
void LLT_STR_2SR_With_Append_VIASAT_MP2_CLR_NOR_1_NOR_2(void);
void LLT_STR_2SR_With_Append_VIASAT_MP2_SCR_NOR_1_NOR_2(void);

void LLT_STR_Basic_2SR_SD_SD(void);
void LLT_STR_Basic_2SR_SD_HD(void);
void LLT_STR_Basic_2SR_HD_HD(void);
void LLT_STR_Basic_2SR_YES_MP2_SCR(void);
void LLT_STR_Basic_2SR_VIASAT_MP2_CLR_NOR_1_NOR_2(void);
void LLT_STR_Basic_2SR_VIASAT_MP2_SCR_NOR_1_NOR_2(void);

void LLT_STR_2SR_And_PB_SD_SD(void);
void LLT_STR_2SR_And_PB_SD_HD(void);
void LLT_STR_2SR_And_PB_HD_HD(void);
void LLT_STR_2SR_And_PB_YES_MP2_SCR(void);
void LLT_STR_2SR_And_PB_VIASAT_MP2_CLR_NOR_1_NOR_2_AVC_CLR_NOR(void);
void LLT_STR_2SR_And_PB_VIASAT_MP2_SCR_NOR_1_NOR_2_AVC_SCR_NOR(void);

void LLT_STR_2SR_And_Cut_SD_SD(void);
void LLT_STR_2SR_And_Cut_SD_HD(void);
void LLT_STR_2SR_And_Cut_HD_HD(void);
void LLT_STR_2SR_And_Cut_YES_MP2_SCR(void);
void LLT_STR_2SR_And_Cut_VIASAT_MP2_CLR_NOR_1_NOR_2(void);
void LLT_STR_2SR_And_Cut_VIASAT_MP2_SCR_NOR_1_NOR_2(void);

void LLT_STR_Simple_DivideRec_SD_SD(void);
void LLT_STR_Simple_DivideRec_SD_HD(void);
void LLT_STR_Simple_DivideRec_HD_HD(void);
void LLT_STR_Simple_DivideRec_YES_MP2_SCR_LOW_AND_NOR(void);
void LLT_STR_Simple_DivideRec_VIASAT_MP2_CLR_NOR_1_NOR_2(void);
void LLT_STR_Simple_DivideRec_VIASAT_MP2_SCR_NOR_1_NOR_2(void);

void LLT_STR_Cut_And_Truncate_SD_SD(void);
void LLT_STR_Cut_And_Truncate_SD_HD(void);
void LLT_STR_Cut_And_Truncate_HD_HD(void);
void LLT_STR_Cut_And_Truncate_YES_MP2_SCR_LOW_AND_NOR(void);
void LLT_STR_Cut_And_Truncate_VIASAT_MP2_CLR_NOR_1_NOR_2(void);
void LLT_STR_Cut_And_Truncate_VIASAT_MP2_SCR_NOR_1_NOR_2(void);

void LLT_STR_TEST_SPEEDS_VIASAT_MP2_CLR_NOR_1(void);
void LLT_STR_TEST_SPEEDS_VIASAT_MP2_SCR_NOR_1(void);

void LLT_HTTP_STR_Start_Stop_MP2_LOW(void);
void LLT_HTTP_STR_Start_Stop_MP2_LOW_Stress(void);
void LLT_HTTP_STR_Start_Stop_MP2_LOW_2(void);
void LLT_HTTP_STR_Start_Stop_MP2_LOW_3_SCR(void);
void LLT_HTTP_STR_Start_Stop_MP2_HIGH(void);
void LLT_HTTP_STR_Start_Stop_MP2_SCR (void);
void LLT_HTTP_STR_Start_Stop_CH_3_CLR (void);
void LLT_HTTP_STR_Start_Stop_MP2_VOD (void);
void LLT_HTTP_STR_Start_Stop_MP2_VOD_SCR (void);

void LLT_HTTP_STR_Pause_Resume_MP2_VOD (void);
void LLT_HTTP_STR_Pause_Resume_MP2_LOW_2(void);//live
void LLT_HTTP_STR_Pause_Resume_MP2_LOW(void);//live

void LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW_2(void);
void LLT_HTTP_STR_jump_1_Min_FRD_MP2_LOW(void);
void LLT_HTTP_STR_jump_1_Min_BCWRD_MP2_LOW_2(void);
void LLT_HTTP_STR_jump_5_Min_FRD_AVC_SD_VOD_CLR(void);
void LLT_HTTP_STR_jump_5_Min_FRD_MP2_VOD_SCR(void);
void LLT_HTTP_STR_jump_1_Min_BCWRD_MP2_VOD(void);
void LLT_HTTP_STR_stress_jump_MP2_VOD(void);

void LLT_HTTP_STR_Basic_MP2_LOW(void);
void LLT_HTTP_STR_Basic_MP2_HIGH(void);
void LLT_HTTP_STR_Basic_MP4_LOW(void);
void LLT_HTTP_STR_Basic_MP4_HIGH(void);
void LLT_HTTP_STR_Performance_Testing_MP2_LOW(void);
void LLT_HTTP_STR_Performance_Testing_MP2_HIGH(void);
void LLT_HTTP_STR_Performance_Testing_Playback_MP2_HIGH(void);
void LLT_HTTP_STR_With_2SR_MP2_HIGH(void);
void LLT_HTTP_STR_With_2SR_MP2_LOW(void); 

//MEDIA SHARE TESTS 
void LLT_MEDIA_SHARE_BASIC_MP2_LOW(void);
void LLT_MEDIA_SHARE_EOF_MP2_LOW(void);
void LLT_MEDIA_SHARE_GET_POSITION_MP2_LOW(void);
void LLT_MEDIA_SHARE_START_FROM_LAST_VIEWED_TIME_POSITION_MP2_LOW(void);
void LLT_MEDIA_SHARE_TRICK_MODES_MP2_LOW(void);
void LLT_MEDIA_SHARE_UNDERFLOWS_MP4_HIGH(void);
//MEDIA SHARE TESTS 

//NON_TS 
void LLT_NON_TS_BASIC_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_EOF_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_BASIC_10mbps_AVC_MP3_IN_TS(void);
void LLT_NON_TS_GET_POSITION_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_TRICK_MODES_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_TRANSITIONS_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_JUMPS_AVC_AAC_IN_MP4(void);
void LLT_NON_TS_GET_DURATION_AVC_AAC_IN_MP4(void);

//NON TS
void Run_testMe_MP2_CLR_LOW(void);

//DTT
void TEST_START_STOP_DTT_Channel_Low(void);
void TEST_START_STOP_DTT_Channel_High(void);
void TEST_START_STOP_DTT_Channel_AudioOnly(void);

void TEST_START_STOP_DTT_Channel_REPETITIVELY(void);

void TEST_Disconnect_Reconnect_dtt_USB(void);

void TEST_Channel_Change_DTT_to_DSAT(void); 
void TEST_Channel_Change_DSAT_to_DTT(void);
void TEST_Channel_Change_DTT_to_DTT(void);

void TEST_Channel_Change_DTT_to_DSAT_REPETITIVELY(void);
void TEST_Channel_Change_DSAT_to_DTT_REPETITIVELY(void);
void TEST_Channel_Change_DTT_to_DTT_REPETITIVELY(void);

void TEST_DTT_Rec_PlayBack_Low(void);
void TEST_DTT_Rec_PlayBack_High(void);
void TEST_DTT_Rec_PlayBack_AudioOnly(void);
void TEST_DTT_Rec_PlayBack_Pause_Resume_TM(void);
void TEST_DTT_Rec_PlayBack_REPETITIVELY(void);

void Test_2SR_DTT_foreground_Sat_background(void);
void Test_2SR_Sat_foreground_DTT_background(void);
void Test_Rec_Disconnect_Reconnect_USB_DTT(void);
void Test_Rec_DTT_Signal_loss(void);
void Test_Rec_DTT_Signal_low(void);
void Test_Rec_Playback_DTT_Overnight_High_Bitrate(void);
void Test_Rec_PlayBack_Overnight_2SR_DTT_And_Sat(void);

void LLT_TEST_DRM_Activate(void);
void LLT_TEST_DRM_HN_INTERNAL_SAC(void) ;
void LLT_TEST_DRM_HN_Proximity(void) ;


//DRM
void LLT_DRM_GetPurchaseHistory(void);
void LLT_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR(void);
void LLT_VGC_DRM_GetEchoMessage_ASTRO_SGW_SIMULATOR(void);
void LLT_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END(void);
void LLT_VGC_DRM_GetEchoMessage_ASTRO_E2E_HEAD_END(void);
void LLT_VGC_DRM_Renewal_And_Terminate_ASTRO(void);

void LLT_DRM_GetEchoMessage_YES_SGW_SIMULATOR(void);
void LLT_VGC_DRM_GetEchoMessage_YES_SGW_SIMULATOR(void);
void LLT_DRM_GetEchoMessage_YES_E2E_HEAD_END(void);
void LLT_VGC_DRM_GetEchoMessage_YES_E2E_HEAD_END(void);

//DRM
//multicast udp streaming

void LLT_UDP_STR_Basic_MP2_HIGH(void);
void LLT_UDP_STR_Channel_Change_IP_2_DSAT(void);
void LLT_UDP_STR_Channel_Change_DSAT_2_IP(void);
void LLT_UDP_STR_Channel_Change_IP_2_IP(void);

//multicast udp streaming 

//LLT_DRM_OTT
void LLT_STR_LIVE_OTT_DRM_ENCRYPTED(void);
void LLT_STR_LIVE_OTT_DRM_ENCRYPTED_PAUSE_RESUME(void);
void LLT_STR_LIVE_OTT_DRM_ENCRYPTED_JUMP(void);
void LLT_STR_LIVE_OTT_DRM_ENCRYPTED_CHANNEL_CHANGE(void);
void LLT_STR_LIVE_OTT_DRM_ENCRYPTED_POLARITY(void);
void LLT_STR_CA_ENCRYPTED_LIVE_USING_VG_SESSION(void);
void LLT_STR_LIVE_OTT_DRM_VOD(void);
void LLT_STR_LIVE_OTT_DRM_VOD_PAUSE_RESUME(void);
void LLT_STR_LIVE_OTT_DRM_VOD_JUMP(void);
void LLT_STR_LIVE_OTT_DRM_VOD_MULTI_PLAYBACK(void);
void LLT_STR_LIVE_OTT_DRM_LIVE_VOD(void);
XSTATUS LLT_STR_LIVE_OTT_DRM_LIVE_VOD_PLAYBACK(char * Platform,char* asset_id,unsigned long PlayTime);
XSTATUS LLT_STR_LIVE_OTT_DRM_VOD_PLAYBACK(char * Platform,int streamType,char * asset_id,unsigned long PlayTime,int MultiPlayback);
void LLT_STR_LIVE_OTT_DSAM_VOD(void);
XSTATUS LLT_STR_LIVE_OTT_DSAM_VOD_PLAYBACK(char * Platform,int streamType,char * asset_id,unsigned long PlayTime,int MultiPlayback);
void LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_POLARITY(void);
void LLT_STR_LIVE_OTT_DSAM_VOD_PAUSE_RESUME(void);
void LLT_STR_LIVE_OTT_DSAM_VOD_JUMP(void);
void LLT_STR_LIVE_OTT_DSAM_VOD_MULTI_PLAYBACK(void);
void LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_JUMP(void);
void LLT_STR_LIVE_OTT_DRM_DSAM_ENCRYPTED_PAUSE_RESUME(void);
void LLT_STR_VOD_PLAYREADY(void);
//DRM

//GW

void LLT_GW_LIVE_CLR_ONE_CLIENT(void);
void LLT_STR_TEST_LIVE_STREAM(void);
void LLT_RUN_CLIENT(void);

void LLT_MGW_LIVE_CLEAR_STREAM_IPCLIENT(void);
void LLT_MGW_LIVE_CLEAR_STREAM_GATEWAY(void);

void LLT_MGW_LIVE_CA_STREAM_IPCLIENT(void);
void LLT_MGW_LIVE_CA_STREAM_GATEWAY(void);

#ifdef __cplusplus
extern }
#endif /* __cplusplus */

#endif /* _LLT_STREAMING_H_ */

