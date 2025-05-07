/****************************Copyright (c) 2010  : NDS*************************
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
*******************************************************************************
*
*  Project Name         : CORE DROID
*  Task/Module Name     : OTT Suite
*  File Name            : suite_ott.c
*  Author               : Gururaj Kheni
*  Originated           : 03/08/2011
*
*  Description          : Gets the test case id and calls the corresponding
*                         testcase for OTT.
*
******************************************************************************/
/* ANSI includes */
/* none */

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "ott_testcase.h"


/******************************************************************************
*
*  Function Name : TestSuite_OTT
*
*  Description   : This function gets the testcase id and calls the
*                  corresponding testcase.
*
*  Param[IN]     : ULONG testcase_id, gives test case id.
*
*  Returns       : OK - on success
*                  NOT_OK - on failure
*
******************************************************************************/
STATUS TestSuite_OTT(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "TestSuite_OTT"," testcase_id - %d", testcase_id));

    Test_OTT_CreateServiceList();

    switch(testcase_id)
    {
        case OTT_TESTCASE_001:
        {
            status = OTT_001_CreateServiceListHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_002:
        case OTT_TESTCASE_003:
        case OTT_TESTCASE_004:
        {
            status = OTT_002_TuneToVariousServices(testcase_id);
        }
        break;

        case OTT_TESTCASE_005:
        case OTT_TESTCASE_006:
        case OTT_TESTCASE_007:
        case OTT_TESTCASE_008:
        case OTT_TESTCASE_009:
        {
            status = OTT_005_ChannelZapTestcases(testcase_id);
        }
        break;

        case OTT_TESTCASE_010:
        case OTT_TESTCASE_011:
        case OTT_TESTCASE_012:
        {
            status = OTT_010_STBToStandbyModeWhileChannelZapHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_013:
        {
            status = OTT_013_StandByWhileTuningHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_014:
        case OTT_TESTCASE_015:
        {
            status = OTT_014_GetSubtitleLangForServiceHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_016:
        case OTT_TESTCASE_017:
        case OTT_TESTCASE_018:
        case OTT_TESTCASE_019:
        {
            status = OTT_016_APISubtitleLangInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_020:
        case OTT_TESTCASE_021:
        case OTT_TESTCASE_022:
        case OTT_TESTCASE_023:
        {
            status = OTT_020_APINumSubtitleLangsInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_024:
        case OTT_TESTCASE_025:
        {
            status = OTT_024_GetAudioLangForServiceHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_026:
        case OTT_TESTCASE_027:
        case OTT_TESTCASE_028:
        case OTT_TESTCASE_029:
        {
            status = OTT_026_APIAudioLangInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_030:
        case OTT_TESTCASE_031:
        case OTT_TESTCASE_032:
        case OTT_TESTCASE_033:
        {
            status = OTT_030_APINumAudioLangsInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_034:
        case OTT_TESTCASE_035:
        {
            status = OTT_034_GetServiceNameHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_036:
        case OTT_TESTCASE_037:
        case OTT_TESTCASE_038:
        case OTT_TESTCASE_039:
        {
            status = OTT_036_APIServiceNameInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_040:
        case OTT_TESTCASE_041:
        {
            status = OTT_040_GetServiceProviderHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_042:
        case OTT_TESTCASE_043:
        case OTT_TESTCASE_044:
        case OTT_TESTCASE_045:
        {
            status = OTT_042_APIServiceProviderInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_046:
        case OTT_TESTCASE_047:
        {
            status = OTT_046_GetServiceInfoHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_048:
        case OTT_TESTCASE_049:
        case OTT_TESTCASE_050:
        {
            status = OTT_048_APIServiceInfoInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_051:
        case OTT_TESTCASE_052:
        {
            status = OTT_051_GetServiceTypeHybrid(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_053:
        case OTT_TESTCASE_054:
        case OTT_TESTCASE_055:
        {
            status = OTT_053_APIServiceTypeInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_056:
        {
            status = OTT_056_GetServiceRefForAllServices(testcase_id);
        }
        break;

        case OTT_TESTCASE_057:
        case OTT_TESTCASE_058:
        {
            status = OTT_057_GetBouquetServiceRefForHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_059:
        case OTT_TESTCASE_060:
        case OTT_TESTCASE_061:
        {
            status = OTT_059_APIBouquetServiceRefInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_062:
        case OTT_TESTCASE_063:
        {
            status = OTT_062_GetServiceRefToPseudoChannelHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_064:
        case OTT_TESTCASE_065:
        case OTT_TESTCASE_066:
        {
            status = OTT_064_ServiceRefToPseudoChannelInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_067:
        {
            status = OTT_067_GetPseudoChannelToServiceRefHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_068:
        case OTT_TESTCASE_069:
        case OTT_TESTCASE_070:
        {
            status = OTT_068_PseudoChannelToServiceRefInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_071:
        case OTT_TESTCASE_072:
        {
            status = OTT_071_GetBouquetServiceTypeHybrid(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_073:
        case OTT_TESTCASE_074:
        case OTT_TESTCASE_075:
        {
            status = OTT_073_GetBouquetServiceTypeInvalidParams(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_076:
        case OTT_TESTCASE_077:
        {
            status = OTT_076_GetNumBouquetServicesForHybrid(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_078:
        case OTT_TESTCASE_079:
        case OTT_TESTCASE_080:
        {
            status = OTT_078_NumBouquetServicesInvalidParams(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_081:
        {
            status = OTT_081_GetNumOfServicesHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_082:
        case OTT_TESTCASE_083:
        {
            status = OTT_082_GetNextPseudoChNumForHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_084:
        case OTT_TESTCASE_085:
        case OTT_TESTCASE_086:
        {
            status = OTT_084_NextPseudoChNumForInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_087:
        case OTT_TESTCASE_088:
        {
            status = OTT_087_GetPrevPseudoChNumForHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_089:
        case OTT_TESTCASE_090:
        case OTT_TESTCASE_091:
        {
            status = OTT_089_PrevPseudoChNumForInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_092:
        case OTT_TESTCASE_093:
        {
            status = OTT_092_GetSDTEpgInformationServiceHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_094:
        case OTT_TESTCASE_095:
        {
            status = OTT_094_SDTEpgInformationForInvalidParams(testcase_id);
        }
        break;

        case OTT_TESTCASE_096:
        case OTT_TESTCASE_097:
        {
            status = OTT_096_GetSchEpgInformationServiceHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_098:
        {
            status = OTT_098_GetNumOfHDServicesHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_099:
        case OTT_TESTCASE_100:
        case OTT_TESTCASE_101:
        case OTT_TESTCASE_102:
        {
            status = OTT_099_GetSchGridWindowEventsRequest(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_103:
        case OTT_TESTCASE_104:
        {
            status = OTT_103_GetSchEventInfoByTimeForHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_105:
        case OTT_TESTCASE_106:
        {
            status = OTT_105_GetSchEventExtendedInfoForHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_107:
        case OTT_TESTCASE_108:
        {
            status = OTT_107_GetExtendedEventInfoForHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_109:
        case OTT_TESTCASE_110:
        {
            status = OTT_109_GetSchSeriesCridInfoForSatelliteEventHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_111:
        case OTT_TESTCASE_112:
        {
            status = OTT_111_GetSchEventServiceGroupForHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_113:
        case OTT_TESTCASE_114:
        {
            status = OTT_113_CheckEventGroupForHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_115:
        case OTT_TESTCASE_116:
        case OTT_TESTCASE_117:
        {
            status = OTT_115_GetEventListForHybrid(testcase_id);
        }
		break;

        case OTT_TESTCASE_118:
        case OTT_TESTCASE_119:
        case OTT_TESTCASE_120:
        case OTT_TESTCASE_121:
        case OTT_TESTCASE_122:
        case OTT_TESTCASE_123:
        case OTT_TESTCASE_124:
        case OTT_TESTCASE_125:
        case OTT_TESTCASE_134:
        {
            status = OTT_118_GetRecordReplayAccessInfo(testcase_id);
        }
        break;

        case OTT_TESTCASE_135:
        case OTT_TESTCASE_136:
        {
            status = OTT_135_CancelGridWindowEventsRequestHybrid(testcase_id);
        }
        break;
            
        case OTT_TESTCASE_137:
        {
            status = OTT_137_EnableEitServiceHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_138:
        {
            status = OTT_138_DisableEitServiceThenGetEventDescriptionHybrid(testcase_id);
        }
        break;

        case OTT_TESTCASE_139:
        {
            status = OTT_139_DisableAllEitServicesTwiceHybrid(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_140:
        {
            status = OTT_140_GetServiceName(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_141:
        case OTT_TESTCASE_142:
        {
            status = OTT_141_EnableEitPF(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_143:
        {
            status = OTT_143_GetPfEventDescription(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_144:
        {
            status = OTT_144_GetPfEventRating(testcase_id);
        }
        break;
        
        case OTT_TESTCASE_145:
        {
            status = OTT_145_GetPfEventContent(testcase_id);
        }
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "TestSuite_OTT","testcase_id- %d, deafult case****", testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
                     "TestSuite_OTT"," status - %d", status));
        
    return(status);
}

