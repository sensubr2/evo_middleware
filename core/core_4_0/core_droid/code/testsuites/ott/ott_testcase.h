/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name         : CORE DROID
*  Task/Module Name     : OTT Suite
*  File Name            : ott_testcase.h
*  Author               : Gururaj Kheni
*  Originated           : 03/08/2011
*
*  Description          : OTT function prototype and macros defines
*
**************************************************************************/

#ifndef _SUITE_OTT_H_
#define _SUITE_OTT_H_

#include "testsuite.h"


/*************** OTT HARDCODED VALUES *****************************************/

#define TEST_OTT_SAT_BOUQUET         (0x62c0)    /* OTT enabled SATELLITE Bouquet ID */

/* Satellite Services */
#define TEST_OTT_SAT_SUBTITLE_SER    (102)       /* Subtitle enabled SATELLITE service */
#define TEST_OTT_SAT_RADIO_SER       (107)       /* RADIO SATELLITE service */
#define TEST_OTT_SAT_PARENTAL_SER    (112)       /* Parental Locked SATELLITE service */
#define TEST_OTT_SAT_INTERACTIVE_SER (121)       /* Interactive SATELLITE service */
#define TEST_OTT_SAT_HD_SERVICE      (109)       /* HD SATELLITE service */

/* IP Services */
#define TEST_OTT_IP_SUBTITLE_SER     (302)       /* Subtitle enabled IP service*/
#define TEST_OTT_IP_SERVICE_1        (303)       /* Any IP Service */
#define TEST_OTT_IP_SERVICE_2        (301)       /* Any IP Service */

/******************************************************************************/
 
#define OTT_TESTCASE_001   (OTT_TESTCASE_ID_BASE + 1)
#define OTT_TESTCASE_002   (OTT_TESTCASE_ID_BASE + 2)
#define OTT_TESTCASE_003   (OTT_TESTCASE_ID_BASE + 3)
#define OTT_TESTCASE_004   (OTT_TESTCASE_ID_BASE + 4)
#define OTT_TESTCASE_005   (OTT_TESTCASE_ID_BASE + 5)
#define OTT_TESTCASE_006   (OTT_TESTCASE_ID_BASE + 6)
#define OTT_TESTCASE_007   (OTT_TESTCASE_ID_BASE + 7)
#define OTT_TESTCASE_008   (OTT_TESTCASE_ID_BASE + 8)     
#define OTT_TESTCASE_009   (OTT_TESTCASE_ID_BASE + 9)     
#define OTT_TESTCASE_010   (OTT_TESTCASE_ID_BASE + 10)     
#define OTT_TESTCASE_011   (OTT_TESTCASE_ID_BASE + 11)
#define OTT_TESTCASE_012   (OTT_TESTCASE_ID_BASE + 12)
#define OTT_TESTCASE_013   (OTT_TESTCASE_ID_BASE + 13)
#define OTT_TESTCASE_014   (OTT_TESTCASE_ID_BASE + 14)
#define OTT_TESTCASE_015   (OTT_TESTCASE_ID_BASE + 15)     
#define OTT_TESTCASE_016   (OTT_TESTCASE_ID_BASE + 16)
#define OTT_TESTCASE_017   (OTT_TESTCASE_ID_BASE + 17)
#define OTT_TESTCASE_018   (OTT_TESTCASE_ID_BASE + 18)
#define OTT_TESTCASE_019   (OTT_TESTCASE_ID_BASE + 19)
#define OTT_TESTCASE_020   (OTT_TESTCASE_ID_BASE + 20)
#define OTT_TESTCASE_021   (OTT_TESTCASE_ID_BASE + 21)
#define OTT_TESTCASE_022   (OTT_TESTCASE_ID_BASE + 22)
#define OTT_TESTCASE_023   (OTT_TESTCASE_ID_BASE + 23)
#define OTT_TESTCASE_024   (OTT_TESTCASE_ID_BASE + 24)
#define OTT_TESTCASE_025   (OTT_TESTCASE_ID_BASE + 25)
#define OTT_TESTCASE_026   (OTT_TESTCASE_ID_BASE + 26)
#define OTT_TESTCASE_027   (OTT_TESTCASE_ID_BASE + 27)
#define OTT_TESTCASE_028   (OTT_TESTCASE_ID_BASE + 28)
#define OTT_TESTCASE_029   (OTT_TESTCASE_ID_BASE + 29)
#define OTT_TESTCASE_030   (OTT_TESTCASE_ID_BASE + 30)
#define OTT_TESTCASE_031   (OTT_TESTCASE_ID_BASE + 31)
#define OTT_TESTCASE_032   (OTT_TESTCASE_ID_BASE + 32)
#define OTT_TESTCASE_033   (OTT_TESTCASE_ID_BASE + 33)
#define OTT_TESTCASE_034   (OTT_TESTCASE_ID_BASE + 34)
#define OTT_TESTCASE_035   (OTT_TESTCASE_ID_BASE + 35)
#define OTT_TESTCASE_036   (OTT_TESTCASE_ID_BASE + 36)
#define OTT_TESTCASE_037   (OTT_TESTCASE_ID_BASE + 37)
#define OTT_TESTCASE_038   (OTT_TESTCASE_ID_BASE + 38)
#define OTT_TESTCASE_039   (OTT_TESTCASE_ID_BASE + 39)
#define OTT_TESTCASE_040   (OTT_TESTCASE_ID_BASE + 40)
#define OTT_TESTCASE_041   (OTT_TESTCASE_ID_BASE + 41)
#define OTT_TESTCASE_042   (OTT_TESTCASE_ID_BASE + 42)
#define OTT_TESTCASE_043   (OTT_TESTCASE_ID_BASE + 43)
#define OTT_TESTCASE_044   (OTT_TESTCASE_ID_BASE + 44)
#define OTT_TESTCASE_045   (OTT_TESTCASE_ID_BASE + 45)
#define OTT_TESTCASE_046   (OTT_TESTCASE_ID_BASE + 46)
#define OTT_TESTCASE_047   (OTT_TESTCASE_ID_BASE + 47)
#define OTT_TESTCASE_048   (OTT_TESTCASE_ID_BASE + 48)
#define OTT_TESTCASE_049   (OTT_TESTCASE_ID_BASE + 49)
#define OTT_TESTCASE_050   (OTT_TESTCASE_ID_BASE + 50)
#define OTT_TESTCASE_051   (OTT_TESTCASE_ID_BASE + 51)
#define OTT_TESTCASE_052   (OTT_TESTCASE_ID_BASE + 52)
#define OTT_TESTCASE_053   (OTT_TESTCASE_ID_BASE + 53)
#define OTT_TESTCASE_054   (OTT_TESTCASE_ID_BASE + 54)
#define OTT_TESTCASE_055   (OTT_TESTCASE_ID_BASE + 55)
#define OTT_TESTCASE_056   (OTT_TESTCASE_ID_BASE + 56)
#define OTT_TESTCASE_057   (OTT_TESTCASE_ID_BASE + 57)
#define OTT_TESTCASE_058   (OTT_TESTCASE_ID_BASE + 58)
#define OTT_TESTCASE_059   (OTT_TESTCASE_ID_BASE + 59)
#define OTT_TESTCASE_060   (OTT_TESTCASE_ID_BASE + 60)
#define OTT_TESTCASE_061   (OTT_TESTCASE_ID_BASE + 61)
#define OTT_TESTCASE_062   (OTT_TESTCASE_ID_BASE + 62)
#define OTT_TESTCASE_063   (OTT_TESTCASE_ID_BASE + 63)
#define OTT_TESTCASE_064   (OTT_TESTCASE_ID_BASE + 64)
#define OTT_TESTCASE_065   (OTT_TESTCASE_ID_BASE + 65)
#define OTT_TESTCASE_066   (OTT_TESTCASE_ID_BASE + 66)
#define OTT_TESTCASE_067   (OTT_TESTCASE_ID_BASE + 67)
#define OTT_TESTCASE_068   (OTT_TESTCASE_ID_BASE + 68)
#define OTT_TESTCASE_069   (OTT_TESTCASE_ID_BASE + 69)
#define OTT_TESTCASE_070   (OTT_TESTCASE_ID_BASE + 70)
#define OTT_TESTCASE_071   (OTT_TESTCASE_ID_BASE + 71)
#define OTT_TESTCASE_072   (OTT_TESTCASE_ID_BASE + 72)
#define OTT_TESTCASE_073   (OTT_TESTCASE_ID_BASE + 73)
#define OTT_TESTCASE_074   (OTT_TESTCASE_ID_BASE + 74)
#define OTT_TESTCASE_075   (OTT_TESTCASE_ID_BASE + 75)
#define OTT_TESTCASE_076   (OTT_TESTCASE_ID_BASE + 76)
#define OTT_TESTCASE_077   (OTT_TESTCASE_ID_BASE + 77)
#define OTT_TESTCASE_078   (OTT_TESTCASE_ID_BASE + 78)
#define OTT_TESTCASE_079   (OTT_TESTCASE_ID_BASE + 79)
#define OTT_TESTCASE_080   (OTT_TESTCASE_ID_BASE + 80)
#define OTT_TESTCASE_081   (OTT_TESTCASE_ID_BASE + 81)
#define OTT_TESTCASE_082   (OTT_TESTCASE_ID_BASE + 82)
#define OTT_TESTCASE_083   (OTT_TESTCASE_ID_BASE + 83)
#define OTT_TESTCASE_084   (OTT_TESTCASE_ID_BASE + 84)
#define OTT_TESTCASE_085   (OTT_TESTCASE_ID_BASE + 85)
#define OTT_TESTCASE_086   (OTT_TESTCASE_ID_BASE + 86)
#define OTT_TESTCASE_087   (OTT_TESTCASE_ID_BASE + 87)
#define OTT_TESTCASE_088   (OTT_TESTCASE_ID_BASE + 88)
#define OTT_TESTCASE_089   (OTT_TESTCASE_ID_BASE + 89)
#define OTT_TESTCASE_090   (OTT_TESTCASE_ID_BASE + 90)
#define OTT_TESTCASE_091   (OTT_TESTCASE_ID_BASE + 91)
#define OTT_TESTCASE_092   (OTT_TESTCASE_ID_BASE + 92)
#define OTT_TESTCASE_093   (OTT_TESTCASE_ID_BASE + 93)
#define OTT_TESTCASE_094   (OTT_TESTCASE_ID_BASE + 94)
#define OTT_TESTCASE_095   (OTT_TESTCASE_ID_BASE + 95)
#define OTT_TESTCASE_096   (OTT_TESTCASE_ID_BASE + 96)
#define OTT_TESTCASE_097   (OTT_TESTCASE_ID_BASE + 97)
#define OTT_TESTCASE_098   (OTT_TESTCASE_ID_BASE + 98)
#define OTT_TESTCASE_099   (OTT_TESTCASE_ID_BASE + 99)
#define OTT_TESTCASE_100   (OTT_TESTCASE_ID_BASE + 100)
#define OTT_TESTCASE_101   (OTT_TESTCASE_ID_BASE + 101)
#define OTT_TESTCASE_102   (OTT_TESTCASE_ID_BASE + 102)
#define OTT_TESTCASE_103   (OTT_TESTCASE_ID_BASE + 103)
#define OTT_TESTCASE_104   (OTT_TESTCASE_ID_BASE + 104)
#define OTT_TESTCASE_105   (OTT_TESTCASE_ID_BASE + 105)
#define OTT_TESTCASE_106   (OTT_TESTCASE_ID_BASE + 106)
#define OTT_TESTCASE_107   (OTT_TESTCASE_ID_BASE + 107)
#define OTT_TESTCASE_108   (OTT_TESTCASE_ID_BASE + 108)
#define OTT_TESTCASE_109   (OTT_TESTCASE_ID_BASE + 109)
#define OTT_TESTCASE_110   (OTT_TESTCASE_ID_BASE + 110)
#define OTT_TESTCASE_111   (OTT_TESTCASE_ID_BASE + 111)
#define OTT_TESTCASE_112   (OTT_TESTCASE_ID_BASE + 112)
#define OTT_TESTCASE_113   (OTT_TESTCASE_ID_BASE + 113)
#define OTT_TESTCASE_114   (OTT_TESTCASE_ID_BASE + 114)
#define OTT_TESTCASE_115   (OTT_TESTCASE_ID_BASE + 115)
#define OTT_TESTCASE_116   (OTT_TESTCASE_ID_BASE + 116)
#define OTT_TESTCASE_117   (OTT_TESTCASE_ID_BASE + 117)
#define OTT_TESTCASE_118   (OTT_TESTCASE_ID_BASE + 118)
#define OTT_TESTCASE_119   (OTT_TESTCASE_ID_BASE + 119)
#define OTT_TESTCASE_120   (OTT_TESTCASE_ID_BASE + 120)
#define OTT_TESTCASE_121   (OTT_TESTCASE_ID_BASE + 121)
#define OTT_TESTCASE_122   (OTT_TESTCASE_ID_BASE + 122)
#define OTT_TESTCASE_123   (OTT_TESTCASE_ID_BASE + 123)
#define OTT_TESTCASE_124   (OTT_TESTCASE_ID_BASE + 124)
#define OTT_TESTCASE_125   (OTT_TESTCASE_ID_BASE + 125)
#define OTT_TESTCASE_126   (OTT_TESTCASE_ID_BASE + 126)
#define OTT_TESTCASE_127   (OTT_TESTCASE_ID_BASE + 127)
#define OTT_TESTCASE_128   (OTT_TESTCASE_ID_BASE + 128)
#define OTT_TESTCASE_129   (OTT_TESTCASE_ID_BASE + 129)
#define OTT_TESTCASE_130   (OTT_TESTCASE_ID_BASE + 130)
#define OTT_TESTCASE_131   (OTT_TESTCASE_ID_BASE + 131)
#define OTT_TESTCASE_132   (OTT_TESTCASE_ID_BASE + 132)
#define OTT_TESTCASE_133   (OTT_TESTCASE_ID_BASE + 133)
#define OTT_TESTCASE_134   (OTT_TESTCASE_ID_BASE + 134)
#define OTT_TESTCASE_135   (OTT_TESTCASE_ID_BASE + 135)
#define OTT_TESTCASE_136   (OTT_TESTCASE_ID_BASE + 136)
#define OTT_TESTCASE_137   (OTT_TESTCASE_ID_BASE + 137)
#define OTT_TESTCASE_138   (OTT_TESTCASE_ID_BASE + 138)
#define OTT_TESTCASE_139   (OTT_TESTCASE_ID_BASE + 139)
#define OTT_TESTCASE_140   (OTT_TESTCASE_ID_BASE + 140)
#define OTT_TESTCASE_141   (OTT_TESTCASE_ID_BASE + 141)
#define OTT_TESTCASE_142   (OTT_TESTCASE_ID_BASE + 142)
#define OTT_TESTCASE_143   (OTT_TESTCASE_ID_BASE + 143)
#define OTT_TESTCASE_144   (OTT_TESTCASE_ID_BASE + 144)
#define OTT_TESTCASE_145   (OTT_TESTCASE_ID_BASE + 145)
#define OTT_TESTCASE_146   (OTT_TESTCASE_ID_BASE + 146)
#define OTT_TESTCASE_147   (OTT_TESTCASE_ID_BASE + 147)
#define OTT_TESTCASE_148   (OTT_TESTCASE_ID_BASE + 148)
#define OTT_TESTCASE_149   (OTT_TESTCASE_ID_BASE + 149)
#define OTT_TESTCASE_150   (OTT_TESTCASE_ID_BASE + 150)
#define OTT_TESTCASE_151   (OTT_TESTCASE_ID_BASE + 151)
#define OTT_TESTCASE_152   (OTT_TESTCASE_ID_BASE + 152)
#define OTT_TESTCASE_153   (OTT_TESTCASE_ID_BASE + 153)
#define OTT_TESTCASE_154   (OTT_TESTCASE_ID_BASE + 154)
#define OTT_TESTCASE_155   (OTT_TESTCASE_ID_BASE + 155)
#define OTT_TESTCASE_156   (OTT_TESTCASE_ID_BASE + 156)
#define OTT_TESTCASE_157   (OTT_TESTCASE_ID_BASE + 157)
#define OTT_TESTCASE_158   (OTT_TESTCASE_ID_BASE + 158)
#define OTT_TESTCASE_159   (OTT_TESTCASE_ID_BASE + 159)
#define OTT_TESTCASE_160   (OTT_TESTCASE_ID_BASE + 160)
#define OTT_TESTCASE_161   (OTT_TESTCASE_ID_BASE + 161)
#define OTT_TESTCASE_162   (OTT_TESTCASE_ID_BASE + 162)
#define OTT_TESTCASE_163   (OTT_TESTCASE_ID_BASE + 163)
#define OTT_TESTCASE_164   (OTT_TESTCASE_ID_BASE + 164)
#define OTT_TESTCASE_165   (OTT_TESTCASE_ID_BASE + 165)
#define OTT_TESTCASE_166   (OTT_TESTCASE_ID_BASE + 166)
#define OTT_TESTCASE_167   (OTT_TESTCASE_ID_BASE + 167)
#define OTT_TESTCASE_168   (OTT_TESTCASE_ID_BASE + 168)
#define OTT_TESTCASE_169   (OTT_TESTCASE_ID_BASE + 169)
#define OTT_TESTCASE_170   (OTT_TESTCASE_ID_BASE + 170)
#define OTT_TESTCASE_171   (OTT_TESTCASE_ID_BASE + 171)
#define OTT_TESTCASE_172   (OTT_TESTCASE_ID_BASE + 172)
#define OTT_TESTCASE_173   (OTT_TESTCASE_ID_BASE + 173)
#define OTT_TESTCASE_174   (OTT_TESTCASE_ID_BASE + 174)
#define OTT_TESTCASE_175   (OTT_TESTCASE_ID_BASE + 175)
#define OTT_TESTCASE_176   (OTT_TESTCASE_ID_BASE + 176)
#define OTT_TESTCASE_177   (OTT_TESTCASE_ID_BASE + 177)
#define OTT_TESTCASE_178   (OTT_TESTCASE_ID_BASE + 178)
#define OTT_TESTCASE_179   (OTT_TESTCASE_ID_BASE + 179)
#define OTT_TESTCASE_180   (OTT_TESTCASE_ID_BASE + 180)
#define OTT_TESTCASE_181   (OTT_TESTCASE_ID_BASE + 181)
#define OTT_TESTCASE_182   (OTT_TESTCASE_ID_BASE + 182)
#define OTT_TESTCASE_183   (OTT_TESTCASE_ID_BASE + 183)
#define OTT_TESTCASE_184   (OTT_TESTCASE_ID_BASE + 184)
#define OTT_TESTCASE_185   (OTT_TESTCASE_ID_BASE + 185)
#define OTT_TESTCASE_186   (OTT_TESTCASE_ID_BASE + 186)
#define OTT_TESTCASE_187   (OTT_TESTCASE_ID_BASE + 187)
#define OTT_TESTCASE_188   (OTT_TESTCASE_ID_BASE + 188)
#define OTT_TESTCASE_189   (OTT_TESTCASE_ID_BASE + 189)
#define OTT_TESTCASE_190   (OTT_TESTCASE_ID_BASE + 190)
#define OTT_TESTCASE_191   (OTT_TESTCASE_ID_BASE + 191)
#define OTT_TESTCASE_192   (OTT_TESTCASE_ID_BASE + 192)
#define OTT_TESTCASE_193   (OTT_TESTCASE_ID_BASE + 193)
#define OTT_TESTCASE_194   (OTT_TESTCASE_ID_BASE + 194)
#define OTT_TESTCASE_195   (OTT_TESTCASE_ID_BASE + 195)
#define OTT_TESTCASE_196   (OTT_TESTCASE_ID_BASE + 196)
#define OTT_TESTCASE_197   (OTT_TESTCASE_ID_BASE + 197)
#define OTT_TESTCASE_198   (OTT_TESTCASE_ID_BASE + 198)
#define OTT_TESTCASE_199   (OTT_TESTCASE_ID_BASE + 199)
#define OTT_TESTCASE_200   (OTT_TESTCASE_ID_BASE + 200)
#define OTT_TESTCASE_201   (OTT_TESTCASE_ID_BASE + 201)
#define OTT_TESTCASE_202   (OTT_TESTCASE_ID_BASE + 202)


/************* Global function declaration ****************/
STATUS Test_OTT_CreateServiceList(void);

/************* Test case declarations ********************/
/* Test case to create service list */

STATUS OTT_001_CreateServiceListHybrid(ULONG testcase_id);

STATUS OTT_001_CreateServiceListHybrid(ULONG testcase_id);

STATUS OTT_002_TuneToVariousServices(ULONG testcase_id);

STATUS OTT_005_ChannelZapTestcases(ULONG testcase_id);

STATUS OTT_010_STBToStandbyModeWhileChannelZapHybrid(ULONG testcase_id);

STATUS OTT_013_StandByWhileTuningHybrid(ULONG testcase_id);

STATUS OTT_014_GetSubtitleLangForServiceHybrid(ULONG testcase_id);

STATUS OTT_016_APISubtitleLangInvalidParams(ULONG testcase_id);

STATUS OTT_020_APINumSubtitleLangsInvalidParams(ULONG testcase_id);

STATUS OTT_024_GetAudioLangForServiceHybrid(ULONG testcase_id);

STATUS OTT_026_APIAudioLangInvalidParams(ULONG testcase_id);

STATUS OTT_030_APINumAudioLangsInvalidParams(ULONG testcase_id);

STATUS OTT_034_GetServiceNameHybrid(ULONG testcase_id);

STATUS OTT_036_APIServiceNameInvalidParams(ULONG testcase_id);

STATUS OTT_040_GetServiceProviderHybrid(ULONG testcase_id);

STATUS OTT_042_APIServiceProviderInvalidParams(ULONG testcase_id);

STATUS OTT_046_GetServiceInfoHybrid(ULONG testcase_id);

STATUS OTT_048_APIServiceInfoInvalidParams(ULONG testcase_id);

STATUS OTT_051_GetServiceTypeHybrid(ULONG testcase_id);

STATUS OTT_053_APIServiceTypeInvalidParams(ULONG testcase_id);

STATUS OTT_056_GetServiceRefForAllServices(ULONG testcase_id);

STATUS OTT_057_GetBouquetServiceRefForHybrid(ULONG testcase_id);

STATUS OTT_059_APIBouquetServiceRefInvalidParams(ULONG testcase_id);

STATUS OTT_062_GetServiceRefToPseudoChannelHybrid(ULONG testcase_id);

STATUS OTT_064_ServiceRefToPseudoChannelInvalidParams(ULONG testcase_id);

STATUS OTT_067_GetPseudoChannelToServiceRefHybrid(ULONG testcase_id);

STATUS OTT_068_PseudoChannelToServiceRefInvalidParams(ULONG testcase_id);

STATUS OTT_071_GetBouquetServiceTypeHybrid(ULONG testcase_id);

STATUS OTT_073_GetBouquetServiceTypeInvalidParams(ULONG testcase_id);

STATUS OTT_076_GetNumBouquetServicesForHybrid(ULONG testcase_id);

STATUS OTT_078_NumBouquetServicesInvalidParams(ULONG testcase_id);

STATUS OTT_081_GetNumOfServicesHybrid(ULONG testcase_id);

STATUS OTT_082_GetNextPseudoChNumForHybrid(ULONG testcase_id);

STATUS OTT_084_NextPseudoChNumForInvalidParams(ULONG testcase_id);

STATUS OTT_087_GetPrevPseudoChNumForHybrid(ULONG testcase_id);

STATUS OTT_089_PrevPseudoChNumForInvalidParams(ULONG testcase_id);

STATUS OTT_092_GetSDTEpgInformationServiceHybrid(ULONG testcase_id);

STATUS OTT_094_SDTEpgInformationForInvalidParams(ULONG testcase_id);

STATUS OTT_096_GetSchEpgInformationServiceHybrid(ULONG testcase_id);

STATUS OTT_098_GetNumOfHDServicesHybrid(ULONG testcase_id);

STATUS OTT_099_GetSchGridWindowEventsRequest(ULONG testcase_id);

STATUS OTT_103_GetSchEventInfoByTimeForHybrid(ULONG testcase_id);

STATUS OTT_105_GetSchEventExtendedInfoForHybrid(ULONG testcase_id);

STATUS OTT_107_GetExtendedEventInfoForHybrid(ULONG testcase_id);

STATUS OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid(ULONG testcase_id);

STATUS OTT_111_GetSchEventServiceGroupForHybrid(ULONG testcase_id);

STATUS OTT_113_CheckEventGroupForHybrid(ULONG testcase_id);

STATUS OTT_115_GetEventListForHybrid(ULONG testcase_id);

STATUS OTT_118_GetRecordReplayAccessInfo(ULONG testcase_id);

STATUS OTT_135_CancelGridWindowEventsRequestHybrid(ULONG testcase_id);

STATUS OTT_137_EnableEitServiceHybrid(ULONG testcase_id);

STATUS OTT_138_DisableEitServiceThenGetEventDescriptionHybrid(ULONG testcase_id);

STATUS OTT_139_DisableAllEitServicesTwiceHybrid(ULONG testcase_id);

STATUS OTT_140_GetServiceName(ULONG testcase_id);

STATUS OTT_141_EnableEitPF(ULONG testcase_id);

STATUS OTT_143_GetPfEventDescription(ULONG testcase_id);

STATUS OTT_144_GetPfEventRating(ULONG testcase_id);

STATUS OTT_145_GetPfEventContent(ULONG testcase_id);

#endif
