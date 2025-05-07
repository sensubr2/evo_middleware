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
*  Project Name        : Core-DROID
*  Task/Module Name    : Mediashare Navigator testcases
*  File Name           : suite_nav_ms.c
*  Author              : Manjunath B
*  Originated          : 27/03/2012
*
*  Description         : Gets the testcase id and calls the corresponding
*                        testcase.
*
******************************************************************************/
/* ANSI includes */
/* none */

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coredbg.h"
#include "nav_ms_testcase.h"
#include "testsuite.h"

/* MACRO DECLARATIONS */
/* none */

/* ENUMS DECLERATIONS */
/* none */



/* STRUCTURE & UNION DECLERATIONS */
/* none */



/* STATIC VARIABLE DECLERATIONS */
/* none */



/* GLOBAL VARIABLE DECLERATIONS */
/* none */



/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_NAVMS_DiscoveryTestcases(ULONG testcase_id);

static STATUS Test_NAVMS_BrowsingTestcases(ULONG testcase_id);

static STATUS Test_NAVMS_SearchTestcases(ULONG testcase_id);



/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : TestSuite_NAVMS()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding function
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_NAVMS(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NAVMS",
        "==============================<<<<<TESTCASE-ENTRY>>>>>TC-ID=[%d]===============================",
        testcase_id));

    if((testcase_id >= NAVMS_TESTCASE_001) &&
       (testcase_id <= NAVMS_TESTCASE_100))
    {
        /* MS Discovery testcases testcase-id range is between 22401-22500 */
        status = Test_NAVMS_DiscoveryTestcases(testcase_id);
    }
    else
    if((testcase_id >= NAVMS_TESTCASE_101) &&
       (testcase_id <= NAVMS_TESTCASE_200))
    {
        /* MS browsing testcases testcase-id range is between 22501-22600 */
        status = Test_NAVMS_BrowsingTestcases(testcase_id);
    }
    else
    if((testcase_id >= NAVMS_TESTCASE_201) &&
       (testcase_id <= NAVMS_TESTCASE_300))
    {
        /* MS search testcases testcase-id range is between 22601-22700 */
        status = Test_NAVMS_SearchTestcases(testcase_id);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "TestSuite_NAVMS",
            "<<<<<INVALID TESTCASE ID>>>>> testcase_id=[%d]", testcase_id));
    }


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_NAVMS",
        "==============================<<<<<TESTCASE-EXIT>>>>>>STATUS=[%d]=================================",
    status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscoveryTestcases()
*
*  Description     : This function gets the testcase id and calls Mediashare device
*                    discovery testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscoveryTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscoveryTestcases", "ENTRY, TC-ID=[%d]", testcase_id));

    switch(testcase_id)
    {
        case NAVMS_TESTCASE_001:
        {
            status = NAVMS_001_DiscoverMediashareServers();
        }
        break;

        case NAVMS_TESTCASE_002:
        case NAVMS_TESTCASE_003:
        {
            status = NAVMS_002_DiscGetDeviceInfoReq(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_004:
        case NAVMS_TESTCASE_005:
        {
            status = NAVMS_004_DiscGetDeviceInfoReqStr(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_006:
        case NAVMS_TESTCASE_007:
        {
            status = NAVMS_006_DiscGetDeviceListReq(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_008:
        {
            status = NAVMS_008_DiscGetAllRequestProp();
        }
        break;
        
        case NAVMS_TESTCASE_009:
        {
            status = NAVMS_009_DiscGetAllPropsFromSameHandle();
        }
        break;

        case NAVMS_TESTCASE_010:
        {
            status = NAVMS_010_DiscGetPartialAndCompleteListProp();
        }
        break;

        case NAVMS_TESTCASE_011:
        {
            status = NAVMS_011_DiscGetPartialAndCompleteInfoProp();
        }
        break;

        case NAVMS_TESTCASE_012:
        {
            status = NAVMS_012_DiscGetPartialAndCompleteStrProp();
        }
        break;

        case NAVMS_TESTCASE_013:
        {
            status =  NAVMS_013_DiscInMultipleSessions();
        }
        break;

        case NAVMS_TESTCASE_014:
        case NAVMS_TESTCASE_015:
        {
            status = NAVMS_014_DiscGetPropForAllSessionDevices(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_016:
        {
            status = NAVMS_016_DiscGetPropForRendererDevice();
        }
        break;

        case NAVMS_TESTCASE_017:
        {
            status = NAVMS_017_DiscInStandByMode();
        }
        break;

        case NAVMS_TESTCASE_018:
        {
            status = NAVMS_018_DiscStandbyInMiddleOfDiscovery();
        }
        break;

        case NAVMS_TESTCASE_019:
        {
            status = NAVMS_019_DiscStopBeforeGettingList();
        }
        break;

        case NAVMS_TESTCASE_020:
        {
            status = NAVMS_020_DiscMultipleSessionsWtDiffParambag();
        }
        break;

        case NAVMS_TESTCASE_021:
        case NAVMS_TESTCASE_022:
        case NAVMS_TESTCASE_023:
        case NAVMS_TESTCASE_024:
        case NAVMS_TESTCASE_025:
        case NAVMS_TESTCASE_026:
        case NAVMS_TESTCASE_027:
        case NAVMS_TESTCASE_028:
        case NAVMS_TESTCASE_029:
        case NAVMS_TESTCASE_030:
        
        {
            indx = testcase_id % NAVMS_TESTCASE_021;
            status = NAVMS_021_DiscForVariousInputParams(indx);
        }
        break;

        case NAVMS_TESTCASE_031:
        case NAVMS_TESTCASE_032:
        {
            status = NAVMS_031_DiscInfoReqForVariousParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_033:
        case NAVMS_TESTCASE_034:
        case NAVMS_TESTCASE_035:
        case NAVMS_TESTCASE_036:
        {
            status = NAVMS_033_DiscListReqForVariousParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_037:
        case NAVMS_TESTCASE_038:
        {
            status = NAVMS_037_DiscInfoReqStrForVariousParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_039:
        {
            status = NAVMS_039_DiscInvalidParmInOneSession();
        }
        break;

        case NAVMS_TESTCASE_040:
        {
            status = NAVMS_040_DiscPassInvalidTypeInOneSession();
        }
        break;

        case NAVMS_TESTCASE_041:
        case NAVMS_TESTCASE_042:
        case NAVMS_TESTCASE_043:
        case NAVMS_TESTCASE_044:
        {
            status = NAVMS_041_DiscForIncompleteParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_045:
        {
            status =  NAVMS_045_DiscMoreThanMaxSessions();
        }
        break;

        case NAVMS_TESTCASE_046:
        {
            status = NAVMS_046_DiscGetPropAfterDiscoveryStop();
        }
        break;

        case NAVMS_TESTCASE_047:
        case NAVMS_TESTCASE_048:
        {
            status = NAVMS_047_DiscWithoutSetParambag(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_049:
        case NAVMS_TESTCASE_050:
        {
            status = NAVMS_049_DiscStartForInvalidParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_051:
        case NAVMS_TESTCASE_052:
        {
            status = NAVMS_051_DiscStopForInvalidHandle(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_053:
        case NAVMS_TESTCASE_054:
        case NAVMS_TESTCASE_055:
        {
            status = NAVMS_053_DiscGetPropertiesForInvalidParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_056:
        case NAVMS_TESTCASE_057:
        {
            status = NAVMS_056_DiscGetPropForNullParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_058:
        case NAVMS_TESTCASE_059:
        {
            status = NAVMS_058_DiscDeviceInfoReqForNullParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_060:
        case NAVMS_TESTCASE_061:
        {
            status = NAVMS_060_DiscDeviceListReqForNullParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_062:
        case NAVMS_TESTCASE_063:
        {
            status = NAVMS_062_DiscDeviceInfoReqStrForNullParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_064:
        {
            status = NAVMS_064_DiscStopInOneSession();
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscoveryTestcases", "EXIT, STATUS=[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowsingTestcases()
*
*  Description     : This function gets the testcase id and calls Mediashare
*                    browsing testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMS_BrowsingTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowsingTestcases", "ENTRY, TC-ID=[%d]", testcase_id));
    
    switch(testcase_id)
    {
        case NAVMS_TESTCASE_101:
        case NAVMS_TESTCASE_102:
        case NAVMS_TESTCASE_103:
        case NAVMS_TESTCASE_104:
        case NAVMS_TESTCASE_105:
        case NAVMS_TESTCASE_106:
        {
            status = NAVMS_101_BrowForMetadataProperties(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_107:
        case NAVMS_TESTCASE_108:
        case NAVMS_TESTCASE_109:
        {
            status = NAVMS_107_BrowContForDirectChild(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_110:
        case NAVMS_TESTCASE_111:
        case NAVMS_TESTCASE_112:
        case NAVMS_TESTCASE_113:
        case NAVMS_TESTCASE_114:
        case NAVMS_TESTCASE_115:
        case NAVMS_TESTCASE_116:
        case NAVMS_TESTCASE_117:
        case NAVMS_TESTCASE_118:
        case NAVMS_TESTCASE_119:
        case NAVMS_TESTCASE_120:
        case NAVMS_TESTCASE_121:
        {
            status = NAVMS_110_BrowVariousBrowseReqs(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_122:
        case NAVMS_TESTCASE_123:
        case NAVMS_TESTCASE_124:
        case NAVMS_TESTCASE_125:
        case NAVMS_TESTCASE_126:
        case NAVMS_TESTCASE_127:
        case NAVMS_TESTCASE_128:
        case NAVMS_TESTCASE_129:
        {
            status = NAVMS_122_BrowByPassingDeviceId(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_130:
        {
            status = NAVMS_130_BrowMultTimesForSameHandle();
        }
        break;

        case NAVMS_TESTCASE_131:
        {
            status = NAVMS_131_BrowAgainBySameHandleForDiffObjId();
        }
        break;

        case NAVMS_TESTCASE_132:
        {
            status = NAVMS_132_BrowAgainBySameHandleForDiffFlag();
        }
        break;

        case NAVMS_TESTCASE_133:
        {
            status = NAVMS_133_BrowAgainBySameHandleForDiffParambag();
        }
        break;

        case NAVMS_TESTCASE_134:
        {
            status = NAVMS_134_BrowInMultipleSessions();
        }
        break;

        case NAVMS_TESTCASE_135:
        {
            status = NAVMS_135_BrowseInMultipleSessionsByDiffParambag();
        }
        break;

        case NAVMS_TESTCASE_136:
        {
            status = NAVMS_136_BrowCreateMoreThanMaxSessions();
        }
        break;

        case NAVMS_TESTCASE_137:
        {
            status = NAVMS_137_BrowInvalidParambagInOneSession();
        }
        break;

        case NAVMS_TESTCASE_138:
        {
            status = NAVMS_138_BrowStopBeforeResponse();
        }
        break;

        case NAVMS_TESTCASE_139:
        {
            status = NAVMS_139_BrowWithoutSetParambag();
        }
        break;

        case NAVMS_TESTCASE_140:
        {
            status = NAVMS_140_BrowForInvalidParamHandle();
        }
        break;

        case NAVMS_TESTCASE_141:
        case NAVMS_TESTCASE_142:
        case NAVMS_TESTCASE_143:
        case NAVMS_TESTCASE_144:
        case NAVMS_TESTCASE_145:
        case NAVMS_TESTCASE_146:
        case NAVMS_TESTCASE_147:
        case NAVMS_TESTCASE_148:
        case NAVMS_TESTCASE_149:
        case NAVMS_TESTCASE_150:
        case NAVMS_TESTCASE_151:
        case NAVMS_TESTCASE_152:
        case NAVMS_TESTCASE_153:
        case NAVMS_TESTCASE_154:
        case NAVMS_TESTCASE_155:
        case NAVMS_TESTCASE_156:
        {
            indx = testcase_id % NAVMS_TESTCASE_141;
            status = NAVMS_141_BrowByInvalidParambagParams(indx);
        }
        break;

        case NAVMS_TESTCASE_157:
        case NAVMS_TESTCASE_158:
        {
            status = NAVMS_157_BrowNullCheckInCreateSession(testcase_id);
        }
        break;
        
        case NAVMS_TESTCASE_159:
        case NAVMS_TESTCASE_160:
        case NAVMS_TESTCASE_161:
        case NAVMS_TESTCASE_162:
        {
            status = NAVMS_159_BrowForInvalidParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_163:
        {
            status = NAVMS_163_BrowDestroyInvalidSessionHandle();
        }
        break;

        case NAVMS_TESTCASE_164:
        case NAVMS_TESTCASE_165:
        case NAVMS_TESTCASE_166:
        case NAVMS_TESTCASE_167:
        {
            status = NAVMS_164_BrowByNullParams(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsingTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowsingTestcases", "EXIT, STATUS=[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SearchTestcases()
*
*  Description     : This function gets the testcase id and calls Mediashare
*                    search testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMS_SearchTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_SearchTestcases", "ENTRY, TC-ID=[%d]", testcase_id));

    switch(testcase_id)
    {
        case NAVMS_TESTCASE_201:
        {
            status = NAVMS_201_SrchContentsInRootContainer();
        }
        break;

        case NAVMS_TESTCASE_202:
        case NAVMS_TESTCASE_203:
        case NAVMS_TESTCASE_204:
        case NAVMS_TESTCASE_205:
        case NAVMS_TESTCASE_206:
        case NAVMS_TESTCASE_207:
        case NAVMS_TESTCASE_208:
        case NAVMS_TESTCASE_209:
        case NAVMS_TESTCASE_210:
        {
            status = NAVMS_202_SrchForDiffConfiguration(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_211:
        case NAVMS_TESTCASE_212:
        case NAVMS_TESTCASE_213:
        case NAVMS_TESTCASE_214:
        case NAVMS_TESTCASE_215:
        case NAVMS_TESTCASE_216:
        case NAVMS_TESTCASE_217:
        case NAVMS_TESTCASE_218:
        case NAVMS_TESTCASE_219:
        case NAVMS_TESTCASE_220:
        case NAVMS_TESTCASE_221:
        case NAVMS_TESTCASE_222:
        case NAVMS_TESTCASE_223:
        {
            status = NAVMS_211_SrchForDiffFilterCriteria(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_224:
        case NAVMS_TESTCASE_225:
        case NAVMS_TESTCASE_226:
        case NAVMS_TESTCASE_227:
        case NAVMS_TESTCASE_228:
        case NAVMS_TESTCASE_229:
        {
            status = NAVMS_224_SrchForDiffSortCriteria(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_230:
        case NAVMS_TESTCASE_231:
        case NAVMS_TESTCASE_232:
        case NAVMS_TESTCASE_233:
        case NAVMS_TESTCASE_234:
        {
            status = NAVMS_230_SrchForDiffSearchCriteria(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_235:
        case NAVMS_TESTCASE_236:
        {
            status = NAVMS_235_SrchForDiffTypeOfDev(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_237:
        case NAVMS_TESTCASE_238:
        case NAVMS_TESTCASE_239:
        {
            status = NAVMS_237_SrchForOtherReqLang(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_240:
        case NAVMS_TESTCASE_241:
        case NAVMS_TESTCASE_242:
        case NAVMS_TESTCASE_243:
        case NAVMS_TESTCASE_244:
        case NAVMS_TESTCASE_245:
        case NAVMS_TESTCASE_246:
        case NAVMS_TESTCASE_247:
        case NAVMS_TESTCASE_248:
        {
            status = NAVMS_240_SrchForDiffAssetTypes(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_249:
        {
            status = NAVMS_249_SrchMultipleTimeBySameHndl();
        }
        break;

        case NAVMS_TESTCASE_250:
        {
            status = NAVMS_250_SrchByDiffReqForSameHndl();
        }
        break;

        case NAVMS_TESTCASE_251:
        {
            status = NAVMS_251_SrchByDiffFilterForSameHndl();
        }
        break;

        case NAVMS_TESTCASE_252:
        {
            status = NAVMS_252_SrchByDiffSortCriteriaForSameHndl();
        }
        break;
        
        case NAVMS_TESTCASE_253:
        {
            status = NAVMS_253_SrchInMultipleSessions();
        }
        break;

        case NAVMS_TESTCASE_254:
        {
            status = NAVMS_254_SrchByDiffParambagInMltpleSessions();
        }
        break;

        case NAVMS_TESTCASE_255:
        {
            status = NAVMS_255_SrchByDiffReqInEachSession();
        }
        break;

        case NAVMS_TESTCASE_256:
        {
            status = NAVMS_256_SrchByDiffFiltersInEachSession();
        }
        break;

        case NAVMS_TESTCASE_257:
        {
            status = NAVMS_257_SrchByDiffSortCriteriaInEachSession();
        }
        break;

        case NAVMS_TESTCASE_258:
        {
            status = NAVMS_258_SrchMoreThanMaxSessions();
        }
        break;

        case NAVMS_TESTCASE_259:
        case NAVMS_TESTCASE_260:
        case NAVMS_TESTCASE_261:
        case NAVMS_TESTCASE_262:
        case NAVMS_TESTCASE_263:
        {
            status = NAVMS_259_SrchForVariousReqt(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_264:
        case NAVMS_TESTCASE_265:
        case NAVMS_TESTCASE_266:
        case NAVMS_TESTCASE_267:
        case NAVMS_TESTCASE_268:
        case NAVMS_TESTCASE_269:
        case NAVMS_TESTCASE_270:
        case NAVMS_TESTCASE_271:
        {
            status = NAVMS_264_SrchByIncompleteParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_272:
        case NAVMS_TESTCASE_273:
        case NAVMS_TESTCASE_274:
        case NAVMS_TESTCASE_275:
        {
            status = NAVMS_272_SrchByInvalidParams(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_276:
        {
            status = NAVMS_276_SrchAfterDestroySessionHandle();
        }
        break;

        case NAVMS_TESTCASE_277:
        {
            status = NAVMS_277_SrchDestroySessionBeforeResponse();
        }
        break;

        case NAVMS_TESTCASE_278:
        case NAVMS_TESTCASE_279:
        {
            status = NAVMS_278_SrchByInvalidDevInfo(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_280:
        {
            status = NAVMS_280_SrchDestroyByInvalidHandle();
        }
        break;      

        case NAVMS_TESTCASE_281:
        case NAVMS_TESTCASE_282:
        {
            status = NAVMS_281_SrchWithoutSetParambag(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_283:
        case NAVMS_TESTCASE_284:

        {
            status = NAVMS_283_SrchCreateSessionByNullParam(testcase_id);
        }
        break;

        case NAVMS_TESTCASE_285:
        {
            status = NAVMS_285_SrchByNullReq();
        }
        break;

        case NAVMS_TESTCASE_286:
        {
            status = NAVMS_286_SrchByNullParamValues();
        }
		break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SearchTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_SearchTestcases", "EXIT, status ==[%d]", status));

    return(status);
}
