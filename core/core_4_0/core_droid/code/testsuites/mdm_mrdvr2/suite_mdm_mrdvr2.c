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
*  Project Name 	   : Core-DROID
*  Task/Module Name    : MDM MRDVR phase 2 testcases
*  File Name		   : suite_mdm_mrdvr2.c
*  Author			   : Shridevi B
*  Originated		   : 12/12/2012
*
*  Description		   : Gets the test case id and calls the corresponding
*						 testcase.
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
#include "mdm_mrdvr2_testcase.h"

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
*  Function Name   : TestSuite_MDMMRDVR2()
*
*  Description	   : This function gets the testcase id and calls the
*					 corresponding testcase
*
*  Parameters	   : [IN] ULONG testcase_id, gives testcase id
*
*  Returns		   : STATUS - OK	  - on SUCCESS
*							  NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_MDMMRDVR2(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    /* index */
    indx = testcase_id % MDMMRDVR2_TESTCASE_001;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MDMMRDVR2", 
        "[indx][testcase_id]:[%u][%d] ------ENTRY",
        indx, testcase_id));

    switch(testcase_id)
    {
        case MDMMRDVR2_TESTCASE_001: /* base content id - remote*/
		case MDMMRDVR2_TESTCASE_051: /* base content id - local */
        {          
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------BASE CONTENT DATA------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_002: /* pdl asset id - remote*/
		case MDMMRDVR2_TESTCASE_052: /* pdl asset id - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PDL ASSET ID------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_003: /* pdl group id - remote*/
		case MDMMRDVR2_TESTCASE_053: /* pdl group id - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PDL GROUP ID------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_004: /* program id - remote*/
		case MDMMRDVR2_TESTCASE_054: /* program id - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PROGRAM ID------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_005: /* channel number - remote*/
		case MDMMRDVR2_TESTCASE_055: /* channel number - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CHANNEL NUMBER------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_006: /* recorded duration - remote*/
		case MDMMRDVR2_TESTCASE_056: /* recorded duration - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORDED DURATION------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_007: /* recorded exception code - remote */
		case MDMMRDVR2_TESTCASE_057: /* recorded exception code - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORDED EXCEPTION CODE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_008: /* disk estimated size - remote*/
		case MDMMRDVR2_TESTCASE_058: /* disk estimated size - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------DISK ESTIMATED SIZE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR2_TESTCASE_009: /* object_id - remote*/
		case MDMMRDVR2_TESTCASE_059: /* object_id - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------OBJECT ID------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
                
        case MDMMRDVR2_TESTCASE_010: /* channel_name - remote*/
		case MDMMRDVR2_TESTCASE_060: /* channel_name - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CHANNEL NAME------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_011: /* disk_quota_name - remote*/
		case MDMMRDVR2_TESTCASE_061: /* disk_quota_name - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------DISK QUOTA NAME------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_012: /* signup_crid_info - remote*/
		case MDMMRDVR2_TESTCASE_062: /* signup_crid_info - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------SIGNUP CRID INFO------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_013: /* oppv_opcode - remote*/
		case MDMMRDVR2_TESTCASE_063: /* oppv_opcode - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------OPPV OPCODE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_014: /* restricted_flag - remote*/
		case MDMMRDVR2_TESTCASE_064: /* restricted_flag - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RESTRICTED FLAG------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_015: /* playing_flag - remote*/
		case MDMMRDVR2_TESTCASE_065: /* playing_flag - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PLAYING FLAG------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_016: /* keep_flag - remote*/
		case MDMMRDVR2_TESTCASE_066: /* keep_flag - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------KEEP FLAG------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_017: /* locked_flag - remote*/
		case MDMMRDVR2_TESTCASE_067: /* locked_flag - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------LOCKED FLAG------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_018: /* viewed_flag - remote*/
		case MDMMRDVR2_TESTCASE_068: /* viewed_flag - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------VIEWED FLAG------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_019: /* fully_viewed - remote*/  
		case MDMMRDVR2_TESTCASE_069: /* fully_viewed - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------FULLY VIEWED------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_020: /* booking_time - remote*/ 
		case MDMMRDVR2_TESTCASE_070: /* booking_time - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------BOOKING TIME------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR2_TESTCASE_021: /* recorded_start_date_time - remote*/
		case MDMMRDVR2_TESTCASE_071: /* recorded_start_date_time - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORDED START DATE TIME------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
                
        case MDMMRDVR2_TESTCASE_022: /* record_status - remote*/
		case MDMMRDVR2_TESTCASE_072: /* record_status - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORD STATUS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_023: /* content_status - remote*/
		case MDMMRDVR2_TESTCASE_073: /* content_status - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CONTENT STATUS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_024: /* reminder_status - remote*/
		case MDMMRDVR2_TESTCASE_074: /* reminder_status - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------REMINDER STATUS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_025: /* service_type - remote*/
		case MDMMRDVR2_TESTCASE_075: /* service_type - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------SERVICE TYPE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR2_TESTCASE_026: /* download_status - remote*/
		case MDMMRDVR2_TESTCASE_076: /* download_status - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------DOWNLOAD STATUS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_027: /* record_size - remote*/
		case MDMMRDVR2_TESTCASE_077: /* record_size - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORD SIZE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_028: /* last_playback_position - remote*/
		case MDMMRDVR2_TESTCASE_078: /* last_playback_position - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------LAST PLAYBACK POSITION------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR2_TESTCASE_029: /* genre - remote*/
		case MDMMRDVR2_TESTCASE_079: /* genre - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------GENRE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_030: /* purchase_info - remote*/
		case MDMMRDVR2_TESTCASE_080: /* purchase_info - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PURCHASE INFO------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_031: /* content_instance - remote*/
		case MDMMRDVR2_TESTCASE_081: /* content_instance - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CONTENT INSTANCE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_032: /* booking type - remote*/
		case MDMMRDVR2_TESTCASE_082: /* booking type - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------BOOKING TYPE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR2_TESTCASE_033: /* record details - remote*/
		case MDMMRDVR2_TESTCASE_083: /* record details - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------RECORD DETAILS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_034: /* content drm flags - remote*/
		case MDMMRDVR2_TESTCASE_084: /* content drm flags - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CONTENT DRM FLAGS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_035: /* content_uri - remote*/
		case MDMMRDVR2_TESTCASE_085: /* content_uri - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------CONTENT URI------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR2_TESTCASE_036: /* pdl content type - remote*/
		case MDMMRDVR2_TESTCASE_086: /* pdl content type - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------PDL CONTENT TYPE------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR2_TESTCASE_037: /* synopsis - remote*/
		case MDMMRDVR2_TESTCASE_087: /* synopsis - local */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR2",
                "---------------SYNOPSIS------------------"));
           
            status = MDMMRDVR2_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MDMMRDVR2", "!!!!!! default case, testcase:[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MDMMRDVR2", "TC_id:[%d], status:[%d] -----Exit",
        testcase_id, status));

    return(status);
}
