/****************************Copyright (c) 2011  : NDS*************************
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
*  Project Name        : Core DROID
*  Task/Module Name    : Thumbnail Cache
*  File Name           : suite_mdm_thumbnailcache.c
*  Author              : Basawaraj B
*  Originated          : 17/1/2012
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
#include "mdm_thumbnailcache_testcase.h"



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
/* none */


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */

/*******************************************************************************
*
*  Function Name   : TestSuite_MDMTHUMBNAILCACHE()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding testcase
*
*  Parameters      : [IN] uint32_t testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_MDMTHUMBNAILCACHE(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

	indx = testcase_id % MDMTHUMBNAILCACHE_TESTCASE_017;
	
	
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MDMTHUMBNAILCACHE", 
        "[indx][testcase_id]:[%d][%d] ------ENTRY",
        indx, testcase_id));
    
    switch(testcase_id)
    {
        case MDMTHUMBNAILCACHE_TESTCASE_001: /* data acquistion with invalid region Id */
        {
            status = MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_002: /* data acquistion with null image data config */
        {
            status = MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_003: /* configure data acquistion with null localisation info */
        {
            status = MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_004:  /*configure data acquistion with invalid source */
        {
            status = MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_005:  /* configure data acquistion with invalid asset type */
        {
            status = MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_006:  /*configure data acquistion with invalid asset property */
        {
            status = MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp(testcase_id); 
        }
        break;

#if 0 /* SB: as of now, not valid for thumbnail caching */
        case MDMTHUMBNAILCACHE_TESTCASE_007:
        {
            status = MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_008:
        {
            status = MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask(testcase_id); 
        }
        break;
#endif

        case MDMTHUMBNAILCACHE_TESTCASE_009:  /*Request Metadata with asset config param as null */
        {
            status = MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_010:  /*equest Metadata with image data info as null */
        {
            status = MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_011:  /*Request Metadata with listener as Null */
        {
            status = MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_012:  /* Request Metadata with request handle as null*/
        {
            status = MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_013:  /*Request Metadata with invalid asset type */
        {
            status = MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_014:  /*Request Metadata with invalid asset property */
        {
            status = MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp(testcase_id); 
        }
        break;

        case MDMTHUMBNAILCACHE_TESTCASE_015:  /* Request Metadata with invalid locator type */
        {
            status = MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType(testcase_id); 
        }
        break;
		
#if 0 /* SB not valid scenario as of now */
        case MDMTHUMBNAILCACHE_TESTCASE_016:  /* Request Metadata with invalid locator handle */
        {
            status = MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle(testcase_id); 
        }
        break;
#endif
        case MDMTHUMBNAILCACHE_TESTCASE_017:  /* download  image with valid URL */
		case MDMTHUMBNAILCACHE_TESTCASE_018:  /* download image with invalid URL  */
		case MDMTHUMBNAILCACHE_TESTCASE_019:  /* downloading  image with two valid same image URL */
		case MDMTHUMBNAILCACHE_TESTCASE_020:  /* downloading image with two valid different image URL*/
		case MDMTHUMBNAILCACHE_TESTCASE_021:  /* downloading  image with one valid and one invalid image url */
		case MDMTHUMBNAILCACHE_TESTCASE_022:  /* downloading  image with two invalid image URL */
		case MDMTHUMBNAILCACHE_TESTCASE_023:  /* downloading  image with valid URL - on demand  */
		case MDMTHUMBNAILCACHE_TESTCASE_024:  /* downloading  image with NULL URL and a valid content id - on demand*/
		case MDMTHUMBNAILCACHE_TESTCASE_025:  /* more than 50 KB image download */
		case MDMTHUMBNAILCACHE_TESTCASE_026:  /* all invalid uri - on demand*/
		case MDMTHUMBNAILCACHE_TESTCASE_027:  /* download content from 20 url*/
		case MDMTHUMBNAILCACHE_TESTCASE_028:  /* 30 uri to be downloaded on demand*/
		case MDMTHUMBNAILCACHE_TESTCASE_029:  /* A null url - on demand*/
		case MDMTHUMBNAILCACHE_TESTCASE_030:  /* all invalid content id*/
		case MDMTHUMBNAILCACHE_TESTCASE_032:  /* destroy data with data pointer downloaded on demand*/
        {
            status = MDMTHUMBNAILCACHE_017_GetMetadata(indx); 
        }
        break;

		case MDMTHUMBNAILCACHE_TESTCASE_031:  /* invalid CATALOGUE ID*/
        {
            status = MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId(indx); 
        }
        break;
 
        case MDMTHUMBNAILCACHE_TESTCASE_033:  /* Validate MList URLs with TOC DB */
        {
            status = MDMTHUMBNAILCACHE_033_ValidateMediaListUrlWithTocDB(testcase_id);
        }
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MDMTHUMBNAILCACHE", 
                "!!!!!! default case, testcase:[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MDMTHUMBNAILCACHE", "status:[%d] -----Exit",
        status));

    return(status);
}
