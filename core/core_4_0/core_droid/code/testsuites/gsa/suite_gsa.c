/*********************************************************************
* Copyright (c) 2010   : NDS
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
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : GSA(Global Search Aggregator)
*  File Name           : suite_gsa.c
*  Author              : Basawaraj Beli
*  Originated          : 18/07/2011
*
*  Description         : This file contains GSA suite function which
*                        call GSA test cases
*
*********************************************************************/
/* ANSI includes */
/* none */

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "gsa_api.h"
#include "stdint.h"

/* Intramodule includes */
#include "gsa_testcase.h"
#include "testsuite.h"

/* MACRO DECLERATIONS */
#define TEST_GSA_TIME_DELAY_FOR_CMDC_RESPONSE (60 * 100)/* 60 seconds */

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
/* none */

/* STATIC VARIABLE DECLERATIONS */
/* none */

/* GLOBAL VARIABLE DECLERATIONS */
/* none */

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_GSA_Search5bTestcases(USHORT indx,
                                    ULONG testcase_id, 
                                    uint32_t source);
static STATUS Test_GSA_SearchPDL3Testcases(USHORT indx, 
                                    ULONG testcase_id, 
                                    uint32_t source);
static STATUS Test_GSA_AutocompTestcases(USHORT indx, 
                                    ULONG testcase_id, 
                                    uint32_t source);

/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_GSA_Search5bTestcases  
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_Search5bTestcases(USHORT indx, 
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSA_Search5bTestcases",
        "indx:[%u] testcase_id:[%u] source:[0x%x] --Entry", 
        indx, testcase_id, source));
    

    /* search operation for string as event tile,synopsis and both titke and synopsis */
    if( ((testcase_id >= GSA_TESTCASE_001) && (testcase_id <= GSA_TESTCASE_045))
        )
    {
        status = GSA_001_SearchWithDiffSearchStr(indx, testcase_id, source); 
    }
    else
    {
        switch(testcase_id)
        {   
            /* search operation with string field as keyword and credits for DVR source only */
            case GSA_TESTCASE_046:
            case GSA_TESTCASE_047:
            {
                #if 0/* this test case tested for PCDB(DVR source) only */
                status = GSA_046_SearchForKeywdAndCreditFields(indx, testcase_id, source);
                #endif 
            }
            break;
    
            /* search operation without setting search params to param bag for all source */
            case GSA_TESTCASE_048: /* BB: move test case comment here it looks good */
            {
                status = GSA_048_SearchWithOutSettingParamBag(indx, testcase_id, source);       
            }
            break;
    
            /* search multiple operation for single search session for event title in all sources */
            case GSA_TESTCASE_049:
            {
                status = GSA_049_MultipleSearchOperation(indx, testcase_id, source);/* BB: prefix with search for all search test cases "GSA_049_SearchMultipleSearchOperation" */    
            }
            break;
    
            /* search operation(for event title) with less time out value in search cfg */
            case GSA_TESTCASE_050:
            /* search operation(for event title) make sure result_count=0 but retrieve result called with non zero nbElem in all srcs */ 
            case GSA_TESTCASE_051:
            {
                status = GSA_050_SearchWithLessTimeOutAndZeroResltCt(indx, testcase_id, source);    
            }
            break;
    
            /* search operation(for event title) make sure result_count=non zero but retrieve result called with zero nbElem in all srcs */
            case GSA_TESTCASE_052:
            {
                status = GSA_052_SearchWithZeroRetrieveRslt(indx, testcase_id, source);    
            }
            break;
    
            /* search operation for genre and sub-genre */ /* BB: update the comment - check all comments and update in all files */
            case GSA_TESTCASE_053:
            {
                status = GSA_053_SearchForGenreSubGenre(indx, testcase_id, source);    
            }
            break;
    
            /* Search operation, retrieve the resluts lesses then result count for event name in all srcs */
            case GSA_TESTCASE_054:
            {
                status = GSA_054_SearchForRetrvResltLesserThnResltCount(indx, testcase_id, source);     
            }
            break;
    
            /* Search operation for only max parental rating = 15 in all srcs */
            case GSA_TESTCASE_055: 
            /* Search operation for only min parental rating = 0 in all scrs */
            case GSA_TESTCASE_056: 
            {
                status = GSA_055_SearchForMaxAndMinParentalRatingField(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for parental rating Max = 500 in all srcs negative test case - result_count should be zero */
            case GSA_TESTCASE_057:
            {
                status = GSA_057_SearchForNegMaxParentalRating(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for parental rating min = 500 in all srcs negative test case - result_count should be greater than zero */
            case GSA_TESTCASE_058:
            {
                status = GSA_058_SearchForNegMinParentalRating(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for string_field = All fields(genre=0, parental rating(max=15, min=0), CRITERIA_FLAG = SD_event) in all srcs */
            case GSA_TESTCASE_059:
            {
                status = GSA_059_SearchForAllStrField(indx, testcase_id, source);
            }
            break;
    
            /* search operation for event title in all srcs, go to Next Pg till last pg, go to one extra Next Pg and come back to Prev page i,e last pg */ 
            case GSA_TESTCASE_060:
            {
                status = GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for event title in all srcs, Search For NextPg Till last pg And PrevPg Till First pg Plus Extra PrevPg(results should be zero here) */
            case GSA_TESTCASE_061:
            {
                status = GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg(indx, testcase_id, source);
            }
            break;
    
            /* search stop API called after start search notification is complete */
            case GSA_TESTCASE_062:
            {
                status = GSA_062_StopSearchAfterStartSearchStatusComplete(indx, testcase_id, source);
            }
            break;
    
            /* search stop API called when start search notification is in progress */
            case GSA_TESTCASE_063:
            {
#if 0           /* this test case not required */
                status = GSA_063_StopSearchWhenStartSearchInprogress(indx, testcase_id, source);
#endif
            }
            break;
    
    
            /* Search operation for entitlement info */
            case GSA_TESTCASE_064:
            {
                status = GSA_064_SearchForEntitlementInfo(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for classification id */
            case GSA_TESTCASE_065:
            {
                status = GSA_065_SearchWithClassficationID(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for both max and min year of release */
            case GSA_TESTCASE_066:
            {
                status = GSA_066_SearchWithMaxMinYearofRelease(indx, testcase_id, source);
            }
            break;
            
            /* Search operation for catchup PDL events */
            case GSA_TESTCASE_067:
            {
                status = GSA_067_SearchCatupPDLAssets(indx, testcase_id, source);
            }
            break;
    
            /* Search operation for star rating min and max */
            case GSA_TESTCASE_068: 
            case GSA_TESTCASE_069: 
            {
                status = GSA_068_SearchForStarRatingPriceFilters(indx, testcase_id, source);
            }
            break;
                     
            case GSA_TESTCASE_070: /* not required */
            case GSA_TESTCASE_071: /* not required */
            {
#if 0           /* this test case not required */
                status = GSA_068_SearchForStarRatingPriceFilters(indx, testcase_id, source);
#endif
            }
            break;

            /* Search operation for broadcaster name */ 
            case GSA_TESTCASE_072: 
            {
                status = GSA_072_SearchForBroadcasterNameFilter(indx, testcase_id, source);
            }
            break;

            /* Search operation for production location filter */   
            case GSA_TESTCASE_073:
            {
                status = GSA_073_SearchForProdLocFilter(indx, testcase_id, source);
            }
            break;

            /* Search operation for offer id filter */
            case GSA_TESTCASE_074: 
            {
                status = GSA_074_SearchForClientIdOfferIdFilters(indx, testcase_id, source);
            }
            break;
    
            /* BB: are these below test cases tested ...? */     
            case GSA_TESTCASE_075: /* Search operation for SD event criteria flag */
            case GSA_TESTCASE_076: /* Search operation for HD event criteria flag */
            case GSA_TESTCASE_077: /* Search operation for 3D event criteria flag */
            case GSA_TESTCASE_080: /* Search operation for adult criteria flag */
            case GSA_TESTCASE_081: /* Search operation for year of release max */
            case GSA_TESTCASE_082: /* Search operation for year of release min  */  
            {
                status = GSA_075_SearchWithDiffFilters(indx, testcase_id, source);
            }
            break;     
    
            case GSA_TESTCASE_078: /* SR: not required */
            case GSA_TESTCASE_079: /* SR: not required */
            case GSA_TESTCASE_083: /* SR: not required */ 
            case GSA_TESTCASE_084: /* SR: not required */
            {
#if 0   /* this test case not required */           
                status = GSA_075_SearchWithDiffFilters(indx, testcase_id, source);
#endif
            }
            break;  
            
            /* search retrieval for previous page when on first page */
            case GSA_TESTCASE_085:
            {
                status = GSA_085_SearchPrevPgBeingOnFirstPg(indx, testcase_id, source);
            }
            break;        
    
            /* search from frist pg to last pg and from last pg to first pg */
            case GSA_TESTCASE_086: 
            {
                status = GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg(indx, testcase_id, source);
            }
            break;

            /* Search operation for result count more than 100 */
            case GSA_TESTCASE_087: 
            {
                status = GSA_087_SearchForRsltCtMorThn100(indx, testcase_id, source);
            }
            break;
            
            /* search operation for group content */
            case GSA_TESTCASE_088:/* SR: not required */
            {
#if 0           
                status = GSA_088_SearchGroupContentList(indx, testcase_id, source);
#endif
            }
            break;
    
            /* Search operation for language as french */
            case GSA_TESTCASE_089:
            {
                status = GSA_089_SearchInEventTitleForLangFrench(indx, testcase_id, source);
            }
            break;
            
            /* Search operation for language as france */
            case GSA_TESTCASE_090: 
            {
                status = GSA_090_SearchInEventTitleForLangFrance(indx, testcase_id, source);
            }
            break;
    
    
            /* Search API testing for GSA_API_SearchStop with callback function as NULL */
            case GSA_TESTCASE_091:
            {
                status = GSA_091_SearchStopWithCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;
    
            /* Search API testing for GSA_API_SearchStart API with search handle passed as Null */
            case GSA_TESTCASE_092:
            {
                status = GSA_092_SearchStartWithSearchHandleAsNull(indx, testcase_id, source);
            }
            break;
    
            /* Search API testing for GSA_API_SearchStart() with callback function as NULL */
            case GSA_TESTCASE_093:
            {
                status = GSA_093_SearchStartWithCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;
    
            /* Search API testing for GSA_API_SearchRetrieveResults with invalid retrieve direction(-1) */
            case GSA_TESTCASE_094:
            {
                status = GSA_094_SearchWithInvalidRetrieveDirection(indx, testcase_id, source);
            }
            break;
    
            /* Search API testing for GSA_API_SearchRetrieveResults with callback function as NULL */
            case GSA_TESTCASE_095:
            {
                status = GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;
    
            /* Search API testing for GSA_API_SearchClose with callback function as NULL */
            case GSA_TESTCASE_096:
            {
                status = GSA_096_SearchCloseWithCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;

            /* Dummy testcase added to overcome delayed cmdc response at first testcase */
            case GSA_TESTCASE_097:
            case GSA_TESTCASE_098:
            case GSA_TESTCASE_099:  
            {
                status = GSA_001_SearchWithDiffSearchStr(indx, testcase_id, source);
                /* status overiden to overcome delayed cmdc response issue */
                status = OK;
            }
            break;  


            default:
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "Test_GSA_Search5bTestcases", 
                    "<<<<< default testcase_id:[%u] >>>>>", 
                    testcase_id));  
            }
            break;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSA_Search5bTestcases",
        "indx:[%u], testcase_id:[%u], source:[0x%x], status:[%u] --Exit", 
        indx, testcase_id, source, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_SearchPDL3Testcases  
 *
 * Description   : This function calls the respective search PDL3 test case for 
 *                 testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_SearchPDL3Testcases(USHORT indx, 
                                        ULONG testcase_id, 
                                        uint32_t source)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSA_SearchPDL3Testcases",
        "indx:[%u] testcase_id:[%u] source:[0x%x] --Entry", 
        indx, testcase_id, source));

    switch(testcase_id)
    {
        /* Circular navigation, char jump, skip index testcases */      
        /* Search operation for circular naviagtion in forward direction for result count 2
        in sort asceneding order */
        case GSA_TESTCASE_201: /* BB: provide comment for each test case so that it will be more clear what each test case is doing */
        /* Search operation for circular naviagtion in forward direction for result count 10
        in sort asceneding order */
        case GSA_TESTCASE_202:
        /* Search operation for circular naviagtion in forward direction for result count 12
        in sort asceneding order */ 
        case GSA_TESTCASE_203:
        /* Search operation for circular naviagtion in forward direction for result count 12
        in sort descending order */             
        case GSA_TESTCASE_204:  
        {
            status = GSA_201_SearchCircularNavigFwdDirect(indx, testcase_id, source);
        }
        break;  

        /* Search operation for circular naviagtion in reverse direction for result count 2
        in sort asceneding order */
        case GSA_TESTCASE_205:
        /* Search operation for circular naviagtion in reverse direction for result count 10
        in sort asceneding order */
        case GSA_TESTCASE_206:
        /* Search operation for circular naviagtion in reverse direction for result count 12
        in sort asceneding order */     
        case GSA_TESTCASE_207:  
        /* Search operation for circular naviagtion in reverse direction for result count 12
        in sort descending order */ 
        case GSA_TESTCASE_208:  
        {
            status = GSA_205_SearchCircularNavigRevrDirect(indx, testcase_id, source);
        }
        break;
        
        /* Search operation for circular naviagtion in forward and reverse direction
        for result count 2 in sort asceneding order */
        case GSA_TESTCASE_209:
        /* Search operation for circular naviagtion in forward and reverse direction
        for result count 10 in sort asceneding order */ 
        case GSA_TESTCASE_210:
        /* Search operation for circular naviagtion in forward and reverse direction
        for result count 12 in sort asceneding order */ 
        case GSA_TESTCASE_211:
        /* Search operation for circular naviagtion in forward and reverse direction
        for result count 12 in sort descending order */
        case GSA_TESTCASE_212:  
        {
            status = GSA_209_SearchCircularNavigFwdTillEndAndRevr(indx, testcase_id, source);
        }
        break;  

        /* Search operation for circular naviagtion in reverse and forward direction
        for result count 2 in sort asceneding order */
        case GSA_TESTCASE_213:
        /* Search operation for circular naviagtion in reverse and forward direction
        for result count 10 in sort asceneding order */ 
        case GSA_TESTCASE_214:
        /* Search operation for circular naviagtion in reverse and forward direction
        for result count 12 in sort asceneding order */
        case GSA_TESTCASE_215:
        /* Search operation for circular naviagtion in reverse and forward direction
        for result count 12 in sort descending order */
        case GSA_TESTCASE_216:
        {
            status = GSA_213_SearchCircularNavigRevrTillEndAndFwd(indx, testcase_id, source);
        }
        break;
        
        /* Search operation for char jump without skip index */
        /* char jump 'c' with out skip index circular mode OFF for result count 12 ascending order */
        case GSA_TESTCASE_217:
        /* char jump 'c' with out skip index circular mode OFF for result count 12 descending order */  
        case GSA_TESTCASE_218:
        /* char jump 'c' with out skip index circular mode ON for result count 2 ascending order */ 
        case GSA_TESTCASE_219:
        /* char jump 'c' with out skip index circular mode ON for result count 12 ascending order */    
        case GSA_TESTCASE_220:
        /* char jump 'c' with out skip index circular mode ON for result count 12 descending order */   
        case GSA_TESTCASE_221:

        /* Search operation for char jump with possitive skip index */
        
        /* char jump 'z' with skip index value 2 in forward direction with circular mode
        OFF for result count 12 ascending order */
        case GSA_TESTCASE_222:
        /* char jump 'z' with skip index value 2 in forward direction with circular mode
        OFF for result count 12 descending order*/  
        case GSA_TESTCASE_223:
        /* char jump 'z' with skip index value 2 in forward direction with circular mode
        ON for result count 2 ascending order */    
        case GSA_TESTCASE_224:
        /* char jump 'z' with skip index value 2 in forward direction with circular mode
        ON for result count 12 ascending order */
        case GSA_TESTCASE_225:
        /* char jump 'z' with skip index value 2 in forward direction with circular mode
        ON for result count 12 descending order */  
        case GSA_TESTCASE_226:

        /* char jump 'z' with skip index value 6 in forward direction with circular mode
        OFF for result count 12 in ascending order */
        case GSA_TESTCASE_227:
        /* char jump 'z' with skip index value 6 in forward direction with circular mode
        OFF for result count 12 in descending order */  
        case GSA_TESTCASE_228:
            
        /* char jump 'z' with skip index value 6 in forward direction with circular mode
        OFF for result count 2 in ascending order */ 
        case GSA_TESTCASE_229:
        /* char jump 'z' with skip index value 6 in forward direction with circular mode
        OFF for result count 12 in ascending order */
        case GSA_TESTCASE_230:
        /* char jump 'z' with skip index value 6 in forward direction with circular mode
        OFF for result count 12 in descending order */  
        case GSA_TESTCASE_231:

        /* Search operation for char jump with negative skip index */
        
        /* char jump 'c' with skip index value 2 in reverse direction with circular mode
        OFF for result count 12 in ascending order*/
        case GSA_TESTCASE_232:
        /* char jump 'c' with skip index value 2 in reverse direction with circular mode
        OFF for result count 12 in descending order */  
        case GSA_TESTCASE_233:
        /* char jump 'c' with skip index value 2 in reverse direction with circular mode
        ON for result count 2 in ascending order*/    
        case GSA_TESTCASE_234:
        /* char jump 'c' with skip index value 2 in reverse direction with circular mode
        ON for result count 12 in ascending order*/ 
        case GSA_TESTCASE_235:
        /* char jump 'c' with skip index value 2 in reverse direction with circular mode
        ON for result count 12 in descending order*/    
        case GSA_TESTCASE_236:
            
        /* char jump 'c' with skip index value 6 in reverse direction with circular mode
        OFF for result count 12 in ascending order*/
        case GSA_TESTCASE_237:
        /* char jump 'c' with skip index value 6 in reverse direction with circular mode
        OFF for result count 12 in descending order*/   
        case GSA_TESTCASE_238:
        /* char jump 'c' with skip index value 6 in reverse direction with circular mode
        ON for result count 2 in ascending order*/
        case GSA_TESTCASE_239:  
        /* char jump 'c' with skip index value 6 in reverse direction with circular mode
        ON for result count 12 in ascending order*/
        case GSA_TESTCASE_240:
        /* char jump 'c' with skip index value 6 in reverse direction with circular mode
        ON for result count 12 in descending order*/    
        case GSA_TESTCASE_241:  
        {
            status = GSA_217_SearchCharJumpWthAndWthoutSkipIndx(indx, testcase_id, source);
        }
        break;
        
        /* search operation for search string under recomendations */
        case GSA_TESTCASE_242:  
        {
            status = GSA_242_SearchWithTypeRecomendations(indx, testcase_id, source);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "Test_GSA_SearchPDL3Testcases", 
                "<<<<< default testcase_id:[%u] >>>>>", 
                testcase_id));  
        }
        break;
    }   
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSA_SearchPDL3Testcases",
        "indx:[%u], testcase_id:[%u], source:[0x%x], status:[%u] --Exit", 
        indx, testcase_id, source, status));

    return (status);        
}   



/******************************************************************************
 * Function Name : Test_GSA_AutocompTestcases  
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_AutocompTestcases(USHORT indx, 
                                        ULONG testcase_id,
                                        uint32_t source)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSA_AutocompTestcases",
        "indx:[%u] testcase_id:[%u] source:[%u] --Entry", 
        indx, testcase_id, source));

    if((testcase_id >= GSA_TESTCASE_301) &&(testcase_id <= GSA_TESTCASE_318))
    {
        status = GSA_301_AutoCompOperWithDiffStr(indx, testcase_id, source);
    }
    else
    {
        switch(testcase_id)
        {   
                /* autocomp operation with less time_out_limit=1 value and only one source(DVR) */
            case GSA_TESTCASE_319:
            {
                status = GSA_319_AutoCompWthLessTimeOutLimit(indx, testcase_id, source);
            }
            break;

            /* autocomp operation without setting param bag */
            case GSA_TESTCASE_320:
            {
                status = GSA_320_AutoCompWthOutParamBagSet(indx, testcase_id, source);
            }
            break;

            /* autocomplete start operation with NULL as callback function for event title in DVR src only */
            case GSA_TESTCASE_321:
            {
                status = GSA_321_AutoCompStartWithCallbckFuncAsNull(indx, testcase_id, source);
            }
            break;

            /* autocomplete operation to destroy session before autocomplete start notifying the notifications for event title in DVR src only */
            case GSA_TESTCASE_322:
            {
                status = GSA_322_AutoCompDestroyBeforeStartCallbckNotify(indx, testcase_id, source);
            }
            break;

            /* autocomplete operation were auto comp start called twice for event title in DVR src only */
            case GSA_TESTCASE_323:
            {
                status = GSA_323_AutoCompStartCalledTwice(indx, testcase_id, source);
            }
            break;

            /* auto complete stop called after start complete notification */
            case GSA_TESTCASE_324: 
            {
                status = GSA_324_AutoCompStopAfterStartStatusComplete(indx, testcase_id, source);
            }
            break;

            /* auto complete stop called when search in  progress */
            case GSA_TESTCASE_325: 
            {
                status = GSA_325_AutoCompStopWhnSearchInProgress(indx, testcase_id, source);
            }
            break;
            
            /* Auto complete start with invalid for system string handle */
            case GSA_TESTCASE_326: 
            {
                status = GSA_326_AutoCompStartWthInvalidSysStr(indx, testcase_id, source);
            }
            break;      
        
            case GSA_TESTCASE_327: /* Auto complete start for two valid string("cifta" & "b") one after the other */
            case GSA_TESTCASE_328: /* Auto complete start for first invalid string("***") and second valid string("b") */   
            {
                status = GSA_327_AutoCompStartForTwoDiffStrings(indx, testcase_id, source);
            }
            break;      

            case GSA_TESTCASE_329: /* GSA_API_AutocompleteCreateSession() with operation handle passed as NULL */   
            {
                status = GSA_329_AutoCompCreateSessWthOperationHandleAsNull(indx, testcase_id, source);
            }
            break;
            
            case GSA_TESTCASE_330: /* GSA_API_AutocompleteCreateSession() with callback func passed as NULL */  
            {
                status = GSA_330_AutoCompCreateSessWthCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;
        
            case GSA_TESTCASE_331: /* GSA_API_AutocompleteStart() with callback function as NULL */ 
            {
                status = GSA_331_AutoCompStartWthCallbkFuncAsNull(indx, testcase_id, source);
            }
            break;

            case GSA_TESTCASE_332: /* GSA_API_AutocompleteDestroySession() with callback function as NULL */    
            {
                status = GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL(indx, testcase_id, source);
            }
            break;

            default:
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "Test_GSA_AutocompTestcases", 
                    "<<<<< default testcase_id:[%u] >>>>>", 
                    testcase_id));  
            }
            break;
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSA_AutocompTestcases",
        "indx:[%u], testcase_id:[%u], source:[%u] status:[%d] --Exit", 
        indx, testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSA_Search5cTestcases  
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSA_Search5cTestcases(USHORT indx, 
                                    ULONG testcase_id, 
                                    uint32_t source)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSA_Search5cTestcases",
        "indx:[%u] testcase_id:[%u] source:[0x%x] --Entry", 
        indx, testcase_id, source));
	
    switch(testcase_id)
    {   
        case GSA_TESTCASE_601:
        case GSA_TESTCASE_602:
        case GSA_TESTCASE_603:
        case GSA_TESTCASE_604:
        {
            status = GSA_601_SearchAddAssetsToWishlist(indx, testcase_id, source);
        }   
        break;

        case GSA_TESTCASE_605:
        case GSA_TESTCASE_606:
        case GSA_TESTCASE_607:
        case GSA_TESTCASE_608:
        {
            status = GSA_605_SearchLogicalOrAudioSubtitleLang(indx, testcase_id, source);

        }   
        break;

        case GSA_TESTCASE_609:
        case GSA_TESTCASE_610:
        case GSA_TESTCASE_611:
        case GSA_TESTCASE_612:
        {
            status = GSA_609_SearchForMySubscription(indx, testcase_id, source);

        }   
        break;

        case GSA_TESTCASE_613:
        case GSA_TESTCASE_614:
        {
            status = GSA_613_SearchVodWithSequentialSorting(indx, testcase_id, source);

        }   
        break;

        case GSA_TESTCASE_615:
        case GSA_TESTCASE_616:
        case GSA_TESTCASE_617:
        case GSA_TESTCASE_618:
        {
            status = GSA_615_SearchEntlmntPurchacedEvents(indx, testcase_id, source);
        }   
        break;

        
        case GSA_TESTCASE_619:
        case GSA_TESTCASE_620:
        case GSA_TESTCASE_621:
        case GSA_TESTCASE_622:
        {
            status = GSA_619_AutoCompContentIncrementalSuggestion(indx, testcase_id, source);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "Test_GSA_Search5cTestcases", 
                "<<<<< default testcase_id:[%u] >>>>>", 
                testcase_id));  
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSA_Search5cTestcases",
        "indx:[%u], testcase_id:[%u], source:[0x%x], status:[%u] --Exit", 
        indx, testcase_id, source, status));

    return (status);
}


/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : TestSuite_Gsa
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
STATUS TestSuite_Gsa(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_Gsa", "testcase_id:[%u] --Entry", testcase_id));

    /* search astro5b test cases */
    /* test case id range with vod source */
    if((testcase_id >= GSA_TESTCASE_001) && (testcase_id <= GSA_TESTCASE_200))
    {
        indx = (testcase_id % GSA_TESTCASE_001);

        status = Test_GSA_Search5bTestcases(indx, 
                                        testcase_id, 
                                        GSA_SEARCH_SOURCE_VOD);
    }
    
    /* search PDL3 test cases */
    /* test case id range with vod source */
    if((testcase_id >= GSA_TESTCASE_201) && (testcase_id <= GSA_TESTCASE_300))
    {
        indx = (testcase_id % GSA_TESTCASE_201);

        status = Test_GSA_SearchPDL3Testcases(indx, 
                                        testcase_id, 
                                        GSA_SEARCH_SOURCE_VOD);
    }

    /* auto complete astro5b test cases */
    /* test case id range with vod source */
    if((testcase_id >= GSA_TESTCASE_301) && (testcase_id <= GSA_TESTCASE_400))
    {
        indx = (testcase_id % GSA_TESTCASE_301);

        status = Test_GSA_AutocompTestcases(indx, 
                                        testcase_id, 
                                        GSA_SEARCH_SOURCE_VOD);
    }

	
	/* search astro5c test cases */
	/* test case id range with vod source */
	if((testcase_id >= GSA_TESTCASE_601) && (testcase_id <= GSA_TESTCASE_622))
	{
		if((testcase_id >= GSA_TESTCASE_601) && 
            (testcase_id <= GSA_TESTCASE_618))
	    {
	        indx = testcase_id % GSA_TESTCASE_601;
	    }
	    else if((testcase_id >= GSA_TESTCASE_619) && 
	            (testcase_id <= GSA_TESTCASE_622))
	    {
	        indx = testcase_id % GSA_TESTCASE_619;
	    }

		status = Test_GSA_Search5cTestcases(indx, 
										testcase_id, 
										GSA_SEARCH_SOURCE_VOD);
	}

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "TestSuite_Gsa",
        "indx:[%u], testcase_id:[%u], status:[%u] --Exit", 
        indx, testcase_id, status));

    return (status);    
}





