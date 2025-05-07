/****************************Copyright (c) 2011  : NDS*************************
*
* P R O P R I E T A R Y    &	C O N F I D E N T I A L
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
*  Project Name        : Core DROID
*  Task/Module Name    : MDM RMD
*  File Name           : suite_mdm_rmd.c
*  Author              : Shridevi B
*  Originated          : 4/10/2011
*
*  Description         : Gets the test case id and calls the corresponding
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

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"
#include "mdm_rmd_testcase.h"



/* MACRO DECLARATIONS */
#define TEST_MDMRMD_TIME_DELAY_FOR_CMDC_RESPONSE (60*100) /* 60 seconds */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
/* none */


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */

/*******************************************************************************
*
*  Function Name   : TestSuite_MDMRMD()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding testcase
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_MDMRMD(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;


    /* indx to get the array index of g_test_mdmrmd_tc_input_params */
    indx = testcase_id % MDMRMD_TESTCASE_001;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MDMRMD", 
        "[indx][testcase_id]:[%d][%d] ------ENTRY",
        indx, testcase_id));
    
    switch(testcase_id)
    {
        case MDMRMD_TESTCASE_001: /* Base Content Data */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------BASE CONTENT DATA------------------"));
           
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        /* -------------------- string property -------------------- */
        case MDMRMD_TESTCASE_002: /* synopsis */
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                           "TestSuite_MDMRMD",
                           "---------------SYNOPSIS------------------"));
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;
        
        case MDMRMD_TESTCASE_003: /* short synopsis */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------SHORT SYNOPSIS-----------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_004: /* long synopsis */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------LONG SYNOPSIS-----------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_005: /* marketing message */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------MARKETING MSG------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_006: /* broadcaster */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------BROADCASTER------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_007: /* locator */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------LOCATOR------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_008: /* colappsing locator */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------COLLAPSING LOCATOR-----------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;
            
            
        /* --------------------- boolean property ------------------- */
        case MDMRMD_TESTCASE_009: /* HDCP */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------HDCP------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_010: /* macrovision */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------MACROVISION------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_011: /* audio descriptor */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------AUDIO DESC------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_012: /* mixsource */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------MIXSOURCE------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_013: /* mixcontentID */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------MISCONTENTID------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_014: /* hoh subtitle */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------HOH SUBTITLE-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_015: /* has fecm */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------HAS FECM------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;


        /* --------------------- integer property ------------------- */
        case MDMRMD_TESTCASE_016: /* copy protection */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------COPY PROTECTION------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_017: /* score */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------SCORE------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);          
        }
        break;

        case MDMRMD_TESTCASE_018: /* order number */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------ORDER NUMBER-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;


        /* ------------------- 64bit data property ------------------ */
        case MDMRMD_TESTCASE_019: /* content ID expiry */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CONTENT ID EXPIRY-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_020: /* series ID expiry */           
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------SERIES ID EXPIRY-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;


        /* ------------------- list property ------------------------- */
        case MDMRMD_TESTCASE_021: /* subtitle lang list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------SUBTITLE LANG LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_022: /* keywords list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------KEYWORDS LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_023: /* awards list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------AWARDS LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_024: /* criticts review list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CRITICS REVIEW LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_025: /* audio lang list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------AUDIO LANG LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;


        /* -------------------- structure property ------------------- */
        case MDMRMD_TESTCASE_026: /* drm flags */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------DRM FLAGS-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_027: /* credits list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CREDITS LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_028: /* webkey info list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------WEBKEY INFO LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_029: /* media info list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------MEDIA INFO LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_030: /* related material list */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------RELATED MATERIAL LIST-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_031: /* content instance delivery */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CONTENT INSTANCE DELIVERY-------------------"));
            
            status = MDMRMD_031_RetrieveContentInstanceDelivery(indx);
        }
        break;

        case MDMRMD_TESTCASE_032: /* base offer, offer fecm and offer drm flags */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------BASE OFFER, OFFER FECM, OFFER DRM FLAGS----------"));
            
            status = MDMRMD_032_RetrieveBaseOfferOfferDrmFlagsOfferFecm(indx);
        }
        break;

        case MDMRMD_TESTCASE_033: /* content genre details */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CONTENT GENRE DETAILS-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        case MDMRMD_TESTCASE_034: /* content offer, offer fecm and offer drm flags */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CONTENT OFFER, FECM, OFFER DRM FLAGS-----------"));
            
            status = MDMRMD_034_RetrieveContentOfferOfferDrmFlagsOfferFecm(indx);
        }
        break;

        case MDMRMD_TESTCASE_035: /* content uri */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CONTENT URI-----------"));

            status = MDMRMD_035_RetrieveContentURI(indx);
        }
        break;

        case MDMRMD_TESTCASE_036: /* classification heriarchy */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CLASSIFICATION HEIRARCHY -----------"));
            
            status = MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(indx);
        }
        break;

        case MDMRMD_TESTCASE_037: /* classification id */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CLASSIFICATION ID-----------"));
            
            status = MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(indx);
        }
        break;
        
        case MDMRMD_TESTCASE_038: /* classification num of contents */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CLASSIFICATION NUM OF CONTENTS-----------"));

            status = MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(indx);
        }
        break;
        
        case MDMRMD_TESTCASE_039: /* classification leaf info */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CLASSIFICATION LEAF INFO-----------"));

           status = MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(indx);
        }
        break;
        
        case MDMRMD_TESTCASE_040: /* classification detail */
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "-----------CLASSIFICATION DETAIL-----------"));

            status = MDMRMD_040_RetrieveClassificationDetail(indx);
        }
        break;

        /* NEGATIVE TESTCASES */
        case MDMRMD_TESTCASE_041: 
        {
            status = MDMRMD_041_PerformCancelPerformRequest(indx);
        }
        break;

        case MDMRMD_TESTCASE_042: 
        {
            status = MDMRMD_042_PerformWthCallbkCancelPerformRequest(indx);
        }
        break;

        case MDMRMD_TESTCASE_043: 
        {
            status = MDMRMD_043_PerformCancelTwiceWthoutCallbk(indx);
        }
        break;

#if 0 /* SB: this scenario is covered in test case 36 & 38, going forward will be replaced with new testcase */
        case MDMRMD_TESTCASE_044: 
        {
            status = MDMRMD_044_CancelRequestBeforeResponse(indx);
        }
        break;

        case MDMRMD_TESTCASE_045: 
        {
            status = MDMRMD_045_CancelRequestAfterResponse(indx);
        }
        break;
#endif

        case MDMRMD_TESTCASE_046:
        {
            status = MDMRMD_046_DestroyRequestWithoutCancel(indx);
        }
        break;

        case MDMRMD_TESTCASE_047:
        {
            status = MDMRMD_047_DestroyRequestBeforePerformingRequest(indx);
        }
        break;

        case MDMRMD_TESTCASE_048:
        {
            status = MDMRMD_048_DestroyRequestBeforeCfgRequest(indx);
        }
        break;

#if 0 /* not a valid scenario after changes in MDM code */
        case MDMRMD_TESTCASE_049:
        {
            status = MDMRMD_049_DestroyRequestAndReuseRequestHandle(indx);
        }
        break;
#endif 
        case MDMRMD_TESTCASE_050:
        {
            status = MDMRMD_050_PerformRequestTwice(indx);
        }
        break;

#if 0 /* this test case may create problem so commented, going forward will be replaced with new testcase */
        case MDMRMD_TESTCASE_051:
        {
            status = MDMRMD_051_PerformRequestTwiceWithSinglePend(indx);
        }
        break;
#endif

        case MDMRMD_TESTCASE_052:
        {
            status = MDMRMD_052_RetrieveDataWthStartIndxGrtThnZero(indx);
        }
        break;

        case MDMRMD_TESTCASE_053:
        {
            status = MDMRMD_053_CreateMetadataWithNumOfItemsAsZero(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_054:
        {
            status = MDMRMD_054_CreateMetadataWithMetadataPropListAsNull(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_055:
        {
            status = MDMRMD_055_CreateMetadataWithNumOfStringAsOne(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_056:
        {
            status = MDMRMD_056_CfgRequestWthCfgParamAsNull(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_057:
        {
            status = MDMRMD_057_CfgRequestWthRespCallbkAsNull(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_058:
        {
            status = MDMRMD_058_CfgRequestWthInvalidCfgType(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_059:
        {
            status = MDMRMD_059_CfgRequestWthInvalidRetrievalType(testcase_id);
        }
        break;

#if 0 /* not a valid scenario after changes in MDM code */
        case MDMRMD_TESTCASE_060:
        {
            status = MDMRMD_060_CfgRequestWthInvalidRetrievalSrc(testcase_id);
        }
        break;
#endif

        case MDMRMD_TESTCASE_061:
        {
            status = MDMRMD_061_CfgRequestWthInvalidUserTag(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_062:
        {
            status = MDMRMD_062_CfgFilterWthNumOfFiltersAsZero(testcase_id);
        }
        break;

        case MDMRMD_TESTCASE_063:
        {
            status = MDMRMD_063_CfgFilterWthFilterParamAsNull(testcase_id);
        }
        break;

#if 0 /* not a valid scenario after changes in MDM code */
        case MDMRMD_TESTCASE_064:
        {
            status = MDMRMD_064_DestroyAndReuseMetadataHandle(testcase_id);
        }
        break;
#endif
        /* extended desc */
        case MDMRMD_TESTCASE_065:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------EXTENDED DESC-------------------"));
            
            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;

        /* classification root type */
        case MDMRMD_TESTCASE_066:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CLASSIFICATION ROOT TYPE-------------------"));
            
            status = MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(indx);
        }
        break;

#if 0 /* as of now its not feasible */
        /* catalogue_id */
        case MDMRMD_TESTCASE_067:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------CATALOGUE ID-------------------"));

        status =  MDMRMD_067_RetrieveCatalogueId(indx);
        }
        break;
#endif
        /* Classification Material */
        case MDMRMD_TESTCASE_068:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Classification Material-------------------"));

            status = MDMRMD_040_RetrieveClassificationDetail(indx);
        }
        break;

        /* Classification Media */
        case MDMRMD_TESTCASE_069:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Classification Media-------------------"));

            status = MDMRMD_040_RetrieveClassificationDetail(indx);
        }
        break;

        /* Offer Media */
        case MDMRMD_TESTCASE_070:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Offer Media-------------------"));

            status = MDMRMD_032_RetrieveBaseOfferOfferDrmFlagsOfferFecm(indx);
        }
        break;

        /* Offer Name */
        case MDMRMD_TESTCASE_071:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Offer Name-------------------"));

            status = MDMRMD_032_RetrieveBaseOfferOfferDrmFlagsOfferFecm(indx);
        }
        break;

        /* Offer Priority */
        case MDMRMD_TESTCASE_072:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Offer Priority-------------------"));

            status = MDMRMD_072_RetrieveOfferPriority(indx);
        }
        break;

        /* base offer with sort params */
        case MDMRMD_TESTCASE_073:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Sort Base Offer With Expiry Date-------------------"));

            status = MDMRMD_073_SortBaseOfferWithExpiryDate(indx);
        }
        break;

#if 0 /* as of now its not feasible */
        /* Content Classification Key */
        case MDMRMD_TESTCASE_074:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMRMD",
                "---------------Content Classification Key-------------------"));

            status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);
        }
        break;
#endif

        /* -------------------- dummy testcase -------------------- */
                case MDMRMD_TESTCASE_076: /* synopsis: Dummy testcase */
                case MDMRMD_TESTCASE_077: /* synopsis: Dummy testcase */
                case MDMRMD_TESTCASE_078: /* synopsis: Dummy testcase */
                    
                {
        
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                                   "TestSuite_MDMRMD",
                                   "---------------SYNOPSIS: DUMMY TESTCASE------------------"));
                    status = MDMRMD_001_RetrieveMetaDataForPropsSet(indx);

                    /* status is overridden for dummy testcase to overcome delayed cmdc response issue */
                    status = OK;
                }
                break;


        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MDMRMD", "!!!!!! default case, testcase:[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MDMRMD", "TC_id:[%d], status:[%d] -----Exit",
        testcase_id, status));

    return(status);
}




