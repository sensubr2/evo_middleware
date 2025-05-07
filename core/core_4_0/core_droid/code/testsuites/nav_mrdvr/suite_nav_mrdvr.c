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
*  Task/Module Name    : Navigator testcases
*  File Name           : suite_nav_mrdvr.c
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
#include "nav_mrdvr_testcase.h"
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
static STATUS Test_NAVMRDVR_DiscoveryTestcases(ULONG testcase_id);

static STATUS Test_NAVMRDVR_BrowsingTestcases(ULONG testcase_id);

static STATUS Test_NAVMRDVR_SearchTestcases(ULONG testcase_id);


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : TestSuite_NAVMRDVR()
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
STATUS TestSuite_NAVMRDVR(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NAVMRDVR",
        "==============================<<<<<TESTCASE-ENTRY>>>>>TC-ID=[%d]===============================",
        testcase_id));

    if((testcase_id >= NAVMRDVR_TESTCASE_001) &&
       (testcase_id <= NAVMRDVR_TESTCASE_100))
    {
        /* MRDVR Discovery testcases testcase-id range is between 22401-22500 */
        status = Test_NAVMRDVR_DiscoveryTestcases(testcase_id);
    }
    else
    if((testcase_id >= NAVMRDVR_TESTCASE_101) &&
       (testcase_id <= NAVMRDVR_TESTCASE_300))
    {
        /* MRDVR browsing testcases testcase-id range is between 22501-22700 */
        status = Test_NAVMRDVR_BrowsingTestcases(testcase_id);
    }
    else
    if((testcase_id >= NAVMRDVR_TESTCASE_301) &&
       (testcase_id <= NAVMRDVR_TESTCASE_500))
    {
        /* MRDVR search testcases testcase-id range is between 22701-22900 */
        status = Test_NAVMRDVR_SearchTestcases(testcase_id);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "TestSuite_NAVMRDVR",
            "<<<<<INVALID TESTCASE ID>>>>> testcase_id=[%d]", testcase_id));
    }


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_NAVMRDVR",
        "==============================<<<<<TESTCASE-EXIT>>>>>>STATUS=[%d]=================================",
    status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscoveryTestcases()
*
*  Description     : This function gets the testcase id and calls MRDVR device
*                    discovery testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_DiscoveryTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscoveryTestcases", "ENTRY, TC-ID=[%d]", testcase_id));

    switch(testcase_id)
    {
        case NAVMRDVR_TESTCASE_001:
        {
            status = NAVMRDVR_001_DiscoverMrdvrServers(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_002:
        case NAVMRDVR_TESTCASE_003:
        {
            status = NAVMRDVR_002_DiscGetDeviceInfoReq(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_004:
        case NAVMRDVR_TESTCASE_005:
        {
            status = NAVMRDVR_004_DiscGetDeviceInfoReqStr(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_006:
        case NAVMRDVR_TESTCASE_007:
        {
            status = NAVMRDVR_006_DiscGetDeviceListReq(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_008:
        {
            status =  NAVMRDVR_008_DiscGetPartialAndCompleteListProp(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_009:
        {
            status =  NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_010:
        {
            status =  NAVMRDVR_010_DiscGetPartialAndCompleteStrProp(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_011:
        {
            status =  NAVMRDVR_011_DiscGetAllRequestProp(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_012:
        {
            status =  NAVMRDVR_012_DiscGetAllPropsFromSameHandle(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_013:
        {
            status =  NAVMRDVR_013_DiscInMultipleSessions(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_014:
        case NAVMRDVR_TESTCASE_015:
        {
            status =  NAVMRDVR_014_DiscGetPropForAllSessionDevices(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_016:
        {
            status =  NAVMRDVR_016_DiscGetPropForRendererDevice(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_017:
        {
            status =  NAVMRDVR_017_DiscInStandByMode(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_018:
        {
            status =  NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_019:
        {
            status =  NAVMRDVR_019_DiscStopBeforeGettingList(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_020:
        {
            status =  NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_021:
        case NAVMRDVR_TESTCASE_022:
        case NAVMRDVR_TESTCASE_023:
        case NAVMRDVR_TESTCASE_024:
        case NAVMRDVR_TESTCASE_025:
        case NAVMRDVR_TESTCASE_026:
        case NAVMRDVR_TESTCASE_027:
        case NAVMRDVR_TESTCASE_028:
        {
            indx = testcase_id % NAVMRDVR_TESTCASE_021;
            status =  NAVMRDVR_021_DiscForVariousInputParams(indx);
        }
        break;
        
        case NAVMRDVR_TESTCASE_029:
        case NAVMRDVR_TESTCASE_030:
        {
            status =  NAVMRDVR_029_DiscInfoReqForVariousParams(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_031:
        case NAVMRDVR_TESTCASE_032:
        case NAVMRDVR_TESTCASE_033:
        case NAVMRDVR_TESTCASE_034:
        {
            status =  NAVMRDVR_031_DiscListReqForVariousParams(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_035:
        case NAVMRDVR_TESTCASE_036:
        {
            status =  NAVMRDVR_035_DiscInfoReqStrForVariousParams(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_037:
        {
            status =  NAVMRDVR_037_DiscStopInOneSession(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_038:
        {
            status =  NAVMRDVR_038_DiscInvalidParmInOneSession(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_039:
        {
            status =  NAVMRDVR_039_DiscWthInvalidSessPropType(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_040:
        case NAVMRDVR_TESTCASE_041:
        case NAVMRDVR_TESTCASE_042:
        case NAVMRDVR_TESTCASE_043:
        {
            status =  NAVMRDVR_040_DiscForIncompleteParams(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_044:
        {
            status =  NAVMRDVR_044_DiscMoreThanMaxSessions(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_045:
        {
            status =  NAVMRDVR_045_DiscGetPropAfterDiscoveryStop(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_046:
        case NAVMRDVR_TESTCASE_047:
        {
            status =  NAVMRDVR_046_DiscWithoutSetParambag(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_048:
        case NAVMRDVR_TESTCASE_049:
        {
            status =  NAVMRDVR_048_DiscStartForInvalidParams(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_050:
        case NAVMRDVR_TESTCASE_051:
        {
            status =  NAVMRDVR_050_DiscStopForInvalidHandle(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_052:
        case NAVMRDVR_TESTCASE_053:
        case NAVMRDVR_TESTCASE_054:
        {
            status =  NAVMRDVR_052_DiscGetPropertiesForInvalidParam(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_055:
        case NAVMRDVR_TESTCASE_056:
        {
            status =  NAVMRDVR_055_DiscGetPropForNullParam(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_057:
        case NAVMRDVR_TESTCASE_058:
        {
            status =  NAVMRDVR_057_DiscDeviceInfoReqForNullParam(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_059:
        case NAVMRDVR_TESTCASE_060:
        {
            status =  NAVMRDVR_059_DiscDeviceListReqForNullParam(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_061:
        case NAVMRDVR_TESTCASE_062:
        {
            status =  NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_DiscoveryTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscoveryTestcases", "EXIT, STATUS=[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowsingTestcases()
*
*  Description     : This function gets the testcase id and calls MRDVR device
*                    browsing testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowsingTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowsingTestcases", "ENTRY, TC-ID=[%d]", testcase_id));

    switch(testcase_id)
    {
        case NAVMRDVR_TESTCASE_101:
        case NAVMRDVR_TESTCASE_102:
        {
            status = NAVMRDVR_101_BrowGetContMetadataForFilterTypeAll(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_103:
        case NAVMRDVR_TESTCASE_104:
        {
            status = NAVMRDVR_103_BrowGetContMetadataForSpecificFilterType(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_105:
        {
            status = NAVMRDVR_105_BrowRootDirectChildForAllFilterType(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_106:
        {
            status = NAVMRDVR_106_BrowRootDirectChildForSpecificFilterType(testcase_id);
        }
        break;
            
        case NAVMRDVR_TESTCASE_107:
        {
            status = NAVMRDVR_107_BrowPvrDirectChildForFilterTypeAll(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_108:
        {
            status = NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_109:
        {
            status = NAVMRDVR_109_BrowItemMetadataForFilterTypeAll(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_110:
        {
            status = NAVMRDVR_110_BrowItemMetadataForSpecificFilterType(testcase_id);
        }
        break;
        
        case NAVMRDVR_TESTCASE_111:
        case NAVMRDVR_TESTCASE_112:
        case NAVMRDVR_TESTCASE_113:
        case NAVMRDVR_TESTCASE_114:
        case NAVMRDVR_TESTCASE_115:
        case NAVMRDVR_TESTCASE_116:
        case NAVMRDVR_TESTCASE_117:
        {
            status = NAVMRDVR_111_BrowGetRespCount(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_118:
        case NAVMRDVR_TESTCASE_119:
        case NAVMRDVR_TESTCASE_120:
        case NAVMRDVR_TESTCASE_121:
        case NAVMRDVR_TESTCASE_122:
        case NAVMRDVR_TESTCASE_123:
        case NAVMRDVR_TESTCASE_124:
        case NAVMRDVR_TESTCASE_125:
        {
            status = NAVMRDVR_118_BrowByPassingDeviceId(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_126:
        {
            status = NAVMRDVR_126_BrowSetMultipleFilters(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_127:
        {
            status = NAVMRDVR_127_BrowSetMultipleFiltersWtAll(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_128:
        {
            status = NAVMRDVR_128_BrowSetMultipleFiltersWtInvalid(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_129:
        {
            status = NAVMRDVR_129_BrowInMultipleSessions(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_130:
        {
            status = NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_131:
        {
            status = NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_132:
        {
            status = NAVMRDVR_132_BrowMultTimesForSameHandle(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_133:
        {
            status = NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_134:
        {
            status = NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_135:
        {
            status = NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_136:
        case NAVMRDVR_TESTCASE_137:
        case NAVMRDVR_TESTCASE_138:
        case NAVMRDVR_TESTCASE_139:
        case NAVMRDVR_TESTCASE_140:
        case NAVMRDVR_TESTCASE_141:
        case NAVMRDVR_TESTCASE_142:
        case NAVMRDVR_TESTCASE_143:
        case NAVMRDVR_TESTCASE_144:
        case NAVMRDVR_TESTCASE_145:
        case NAVMRDVR_TESTCASE_146:
        case NAVMRDVR_TESTCASE_147:
        case NAVMRDVR_TESTCASE_148:
        {
            status = NAVMRDVR_136_BrowVariousBrowseReqs(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_149:
        {
            status = NAVMRDVR_149_BrowCreateMoreThanMaxSessions(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_150:
        {
            status = NAVMRDVR_150_BrowInvalidParambagInOneSession(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_151:
        case NAVMRDVR_TESTCASE_152:
        case NAVMRDVR_TESTCASE_153:
        case NAVMRDVR_TESTCASE_154:
        case NAVMRDVR_TESTCASE_155:
        case NAVMRDVR_TESTCASE_156:
        case NAVMRDVR_TESTCASE_157:
        case NAVMRDVR_TESTCASE_158:
        case NAVMRDVR_TESTCASE_159:
        {
            status = NAVMRDVR_151_BrowVariousParamForNavtoolIndx(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_160:
        case NAVMRDVR_TESTCASE_161:
        case NAVMRDVR_TESTCASE_162:
        case NAVMRDVR_TESTCASE_163:
        case NAVMRDVR_TESTCASE_164:
        {
            status = NAVMRDVR_160_BrowVariousParamForRespCount(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_165:
        case NAVMRDVR_TESTCASE_166:
        case NAVMRDVR_TESTCASE_167:
        case NAVMRDVR_TESTCASE_168:
        case NAVMRDVR_TESTCASE_169:
        {
            status = NAVMRDVR_165_BrowVariousParamForPropCount(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_170:
        {
            status = NAVMRDVR_170_BrowWithoutSetParambag(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_171:
        {
            status = NAVMRDVR_171_BrowStopBeforeResponse(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_172:
        {
            status = NAVMRDVR_172_BrowDestroyInvalidSessionHandle(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_173:
        {
            status = NAVMRDVR_173_BrowDestroyInvalidRespHandle(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_174:
        {
            status = NAVMRDVR_174_BrowWthInvalidParamHandle(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_175:
        case NAVMRDVR_TESTCASE_176:
        case NAVMRDVR_TESTCASE_177:
        case NAVMRDVR_TESTCASE_178:
        {
            status = NAVMRDVR_175_BrowForInvalidParams(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_179:
        case NAVMRDVR_TESTCASE_180:
        case NAVMRDVR_TESTCASE_181:
        case NAVMRDVR_TESTCASE_182:
        case NAVMRDVR_TESTCASE_183:
        case NAVMRDVR_TESTCASE_184:
        case NAVMRDVR_TESTCASE_185:
        case NAVMRDVR_TESTCASE_186:
        case NAVMRDVR_TESTCASE_187:
        case NAVMRDVR_TESTCASE_188:
        case NAVMRDVR_TESTCASE_189:
        case NAVMRDVR_TESTCASE_190:
        case NAVMRDVR_TESTCASE_191:
        case NAVMRDVR_TESTCASE_192:
        case NAVMRDVR_TESTCASE_193:
        case NAVMRDVR_TESTCASE_194:
        case NAVMRDVR_TESTCASE_195:
        case NAVMRDVR_TESTCASE_196:
        {
            indx = testcase_id % NAVMRDVR_TESTCASE_179;
            status = NAVMRDVR_179_BrowByInvalidParambagParams(indx);
        }
        break;

        case NAVMRDVR_TESTCASE_197:
        case NAVMRDVR_TESTCASE_198:
        {
            status = NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_199:
        case NAVMRDVR_TESTCASE_200:
        case NAVMRDVR_TESTCASE_201:
        case NAVMRDVR_TESTCASE_202:
        {
            status = NAVMRDVR_199_BrowByNullParams(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_203:
        case NAVMRDVR_TESTCASE_204:
        case NAVMRDVR_TESTCASE_205:
        case NAVMRDVR_TESTCASE_206:
        {
            status = NAVMRDVR_203_NullCheckForParambagParams(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsingTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowsingTestcases", "EXIT, STATUS =[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SearchTestcases()
*
*  Description     : This function gets the testcase id and calls MRDVR navigator
*                    search testcases
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SearchTestcases(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SearchTestcases", "ENTRY, TC-ID=[%d]", testcase_id));

    switch(testcase_id)
    {
        case NAVMRDVR_TESTCASE_301:
        {
            status = NAVMRDVR_301_SrchForPvrCont(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_302:
        case NAVMRDVR_TESTCASE_303:
        case NAVMRDVR_TESTCASE_304:
        case NAVMRDVR_TESTCASE_305:
        case NAVMRDVR_TESTCASE_306:
        case NAVMRDVR_TESTCASE_307:
        case NAVMRDVR_TESTCASE_308:
        case NAVMRDVR_TESTCASE_309:
        case NAVMRDVR_TESTCASE_310:
        {
            status = NAVMRDVR_302_SrchForDiffConfiguration(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_311:
        case NAVMRDVR_TESTCASE_312:
        case NAVMRDVR_TESTCASE_313:
        case NAVMRDVR_TESTCASE_314:
        case NAVMRDVR_TESTCASE_315:
        case NAVMRDVR_TESTCASE_316:
        case NAVMRDVR_TESTCASE_317:
        case NAVMRDVR_TESTCASE_318:
        case NAVMRDVR_TESTCASE_319:
        case NAVMRDVR_TESTCASE_320:
        case NAVMRDVR_TESTCASE_321:
        case NAVMRDVR_TESTCASE_322:
        case NAVMRDVR_TESTCASE_323:
        case NAVMRDVR_TESTCASE_324:
        case NAVMRDVR_TESTCASE_325:
        case NAVMRDVR_TESTCASE_326:
        case NAVMRDVR_TESTCASE_327:
        case NAVMRDVR_TESTCASE_328:
        case NAVMRDVR_TESTCASE_329:
        case NAVMRDVR_TESTCASE_330:
        case NAVMRDVR_TESTCASE_331:
        case NAVMRDVR_TESTCASE_332:
        case NAVMRDVR_TESTCASE_333:
        case NAVMRDVR_TESTCASE_334:
        case NAVMRDVR_TESTCASE_335:
        case NAVMRDVR_TESTCASE_336:
        case NAVMRDVR_TESTCASE_337:
        case NAVMRDVR_TESTCASE_338:
        case NAVMRDVR_TESTCASE_339:
        case NAVMRDVR_TESTCASE_340:
        case NAVMRDVR_TESTCASE_341:
        case NAVMRDVR_TESTCASE_342:
        case NAVMRDVR_TESTCASE_343:
        case NAVMRDVR_TESTCASE_344:
        case NAVMRDVR_TESTCASE_345:
        case NAVMRDVR_TESTCASE_346:
        case NAVMRDVR_TESTCASE_347:
        case NAVMRDVR_TESTCASE_348:
        case NAVMRDVR_TESTCASE_349:
        case NAVMRDVR_TESTCASE_350:
        case NAVMRDVR_TESTCASE_351:
        case NAVMRDVR_TESTCASE_352:
        case NAVMRDVR_TESTCASE_353:
        {
            status = NAVMRDVR_311_SrchForDiffFilterCriteria(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_354:
        case NAVMRDVR_TESTCASE_355:
        {
            status = NAVMRDVR_354_SrchForDiffTypeOfDev(testcase_id);
        }
        break;

        case NAVMRDVR_TESTCASE_356:
        case NAVMRDVR_TESTCASE_357:
		case NAVMRDVR_TESTCASE_358:
        {
            status = NAVMRDVR_356_SrchForOtherReqLang(testcase_id);
        }
        break;

        
        case NAVMRDVR_TESTCASE_359:
        case NAVMRDVR_TESTCASE_360:
        case NAVMRDVR_TESTCASE_361:
        case NAVMRDVR_TESTCASE_362:
        case NAVMRDVR_TESTCASE_363:
        case NAVMRDVR_TESTCASE_364:
        case NAVMRDVR_TESTCASE_365:
        case NAVMRDVR_TESTCASE_366:
        case NAVMRDVR_TESTCASE_367:
        case NAVMRDVR_TESTCASE_368:
        case NAVMRDVR_TESTCASE_369:
        case NAVMRDVR_TESTCASE_370:
        case NAVMRDVR_TESTCASE_371:
        case NAVMRDVR_TESTCASE_372:
        case NAVMRDVR_TESTCASE_373:
        case NAVMRDVR_TESTCASE_374:
        {
            status = NAVMRDVR_359_SrchForDiffSortCriteria(testcase_id);
        }
        break;

		case NAVMRDVR_TESTCASE_375:
        case NAVMRDVR_TESTCASE_376:
        case NAVMRDVR_TESTCASE_377:
        case NAVMRDVR_TESTCASE_378:
        case NAVMRDVR_TESTCASE_379:
        case NAVMRDVR_TESTCASE_380:
        case NAVMRDVR_TESTCASE_381:
        case NAVMRDVR_TESTCASE_382:
        case NAVMRDVR_TESTCASE_383:
        case NAVMRDVR_TESTCASE_384:
        case NAVMRDVR_TESTCASE_385:
        case NAVMRDVR_TESTCASE_386:
        case NAVMRDVR_TESTCASE_387:
        case NAVMRDVR_TESTCASE_388:
        {
            status = NAVMRDVR_375_SrchForDiffSearchCriteria(testcase_id);
        }
        break;

		case NAVMRDVR_TESTCASE_401:
        case NAVMRDVR_TESTCASE_402:
        case NAVMRDVR_TESTCASE_403:
        case NAVMRDVR_TESTCASE_404:
        case NAVMRDVR_TESTCASE_405:
        {
            status = NAVMRDVR_401_SrchForVariousReqt(testcase_id);
        }
        break;

		 case NAVMRDVR_TESTCASE_406:
        {
            status = NAVMRDVR_406_SrchMultipleTimeBySameHndl();
        }
        break;

		case NAVMRDVR_TESTCASE_407:
        {
            status = NAVMRDVR_407_SrchByDiffReqForSameHndl();
        }
        break;

		case NAVMRDVR_TESTCASE_408:
        {
			status = NAVMRDVR_408_SrchByDiffFilterForSameHndl(testcase_id);
		}
        break;

		case NAVMRDVR_TESTCASE_409:
        {
			status = NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl();
		}
		break;

		case NAVMRDVR_TESTCASE_410:
        {
		    status = NAVMRDVR_410_SrchInMultipleSessions();
		}
		break;

		case NAVMRDVR_TESTCASE_411:
        {
		    status = NAVMRDVR_411_SrchByDiffParambagInMltpleSessions();
		}
		break;

		case NAVMRDVR_TESTCASE_412:
        {
		    status = NAVMRDVR_412_SrchByDiffReqInEachSession();
		}
		break;

		case NAVMRDVR_TESTCASE_413:
        {
		    status = NAVMRDVR_413_SrchByDiffFiltersInEachSession(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_414:
        {
		    status = NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession();
		}
		break;

		case NAVMRDVR_TESTCASE_415:
        {
		    status = NAVMRDVR_415_SrchMoreThanMaxSessions();
		}
		break;

        case NAVMRDVR_TESTCASE_416:
        case NAVMRDVR_TESTCASE_417:
        case NAVMRDVR_TESTCASE_418:
        case NAVMRDVR_TESTCASE_419:
        case NAVMRDVR_TESTCASE_420:
        case NAVMRDVR_TESTCASE_421:
        case NAVMRDVR_TESTCASE_422:
        {
		    status = NAVMRDVR_416_SrchByIncompleteParams(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_423:
        {
		    status = NAVMRDVR_423_SrchDestroySessionBeforeResponse();
		}
		break;

		case NAVMRDVR_TESTCASE_424:
        {
		     status = NAVMRDVR_424_SrchAfterDestroySessionHandle();
		}
		break;

		case NAVMRDVR_TESTCASE_425:
        {
		    status = NAVMRDVR_425_SrchMoreThanMaxLimit();
		}
		break;

		case NAVMRDVR_TESTCASE_426:
		case NAVMRDVR_TESTCASE_427:
        {
		    status = NAVMRDVR_426_SrchByInvalidDevInfo(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_428:
		case NAVMRDVR_TESTCASE_429:
		case NAVMRDVR_TESTCASE_430:
		case NAVMRDVR_TESTCASE_431:
        {
		    status = NAVMRDVR_428_SrchByInvalidParams(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_432:
        {
		    status = NAVMRDVR_432_SrchDestroyByInvalidHandle();
		}
		break;

		case NAVMRDVR_TESTCASE_433:
		case NAVMRDVR_TESTCASE_434:
        {
		    status = NAVMRDVR_433_SrchWithoutSetParambag(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_435:
		case NAVMRDVR_TESTCASE_436:
        {
		    status = NAVMRDVR_435_SrchCreateSessionByNullParam(testcase_id);
		}
		break;

		case NAVMRDVR_TESTCASE_437:
        {
		    status = NAVMRDVR_437_SrchByNullReq();
		}
		break;

        case NAVMRDVR_TESTCASE_438:
        case NAVMRDVR_TESTCASE_439:
        case NAVMRDVR_TESTCASE_440:
        case NAVMRDVR_TESTCASE_441:
        case NAVMRDVR_TESTCASE_442:
        case NAVMRDVR_TESTCASE_443:
        case NAVMRDVR_TESTCASE_444:
        case NAVMRDVR_TESTCASE_445:
        case NAVMRDVR_TESTCASE_446:
        case NAVMRDVR_TESTCASE_447:
        case NAVMRDVR_TESTCASE_448:
        case NAVMRDVR_TESTCASE_449:
        case NAVMRDVR_TESTCASE_450:
        case NAVMRDVR_TESTCASE_451:
		{
		    status = NAVMRDVR_438_SrchByNullParamValues(testcase_id);
		}
		break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SearchTestcases",
                "!!!!!NO TESTCASES PRESENT IN THIS ID, testcase_id=[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_SearchTestcases", "EXIT, status ==[%d]", status));

    return(status);
}


