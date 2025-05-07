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
*  Task/Module Name    : MDM MRDVR testcases
*  File Name		   : suite_mdm_mrdvr.c
*  Author			   : Shridevi B
*  Originated		   : 16/4/2012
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
#include "mdm_mrdvr_testcase.h"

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
*  Function Name   : TestSuite_MDMMRDVR()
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
STATUS TestSuite_MDMMRDVR(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    /*  */
    indx = testcase_id % MDMMRDVR_TESTCASE_001;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MDMMRDVR", 
        "[indx][testcase_id]:[%u][%d] ------ENTRY",
        indx, testcase_id));

    switch(testcase_id)
    {
        case MDMMRDVR_TESTCASE_001: /* base content id*/
        {          
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------BASE CONTENT DATA------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_002: /* pdl asset id */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PDL ASSET ID------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_003: /* pdl group id */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PDL GROUP ID------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_004: /* program id */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PROGRAM ID------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_005: /* channel number */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CHANNEL NUMBER------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_006: /* recorded duration */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORDED DURATION------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_007: /* recorded exception code */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORDED EXCEPTION CODE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_008: /* disk estimated size */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------DISK ESTIMATED SIZE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR_TESTCASE_009: /* object_id */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------OBJECT ID------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
                
        case MDMMRDVR_TESTCASE_010: /* channel_name */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CHANNEL NAME------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_011: /* disk_quota_name */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------DISK QUOTA NAME------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_012: /* signup_crid_info */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------SIGNUP CRID INFO------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_013: /* oppv_opcode */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------OPPV OPCODE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_014: /* restricted_flag */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RESTRICTED FLAG------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_015: /* playing_flag */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PLAYING FLAG------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_016: /* keep_flag */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------KEEP FLAG------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_017: /* locked_flag */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------LOCKED FLAG------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_018: /* viewed_flag */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------VIEWED FLAG------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_019: /* fully_viewed */  
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------FULLY VIEWED------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_020: /* booking_time */ 
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------BOOKING TIME------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR_TESTCASE_021: /* recorded_start_date_time */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORDED START DATE TIME------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
                
        case MDMMRDVR_TESTCASE_022: /* record_status */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORD STATUS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_023: /* content_status */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CONTENT STATUS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_024: /* reminder_status */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------REMINDER STATUS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_025: /* service_type */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------SERVICE TYPE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR_TESTCASE_026: /* download_status */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------DOWNLOAD STATUS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_027: /* record_size */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORD SIZE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_028: /* last_playback_position */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------LAST PLAYBACK POSITION------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR_TESTCASE_029: /* genre */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------GENRE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_030: /* purchase_info */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PURCHASE INFO------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_031: /* content_instance */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CONTENT INSTANCE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_032: /* booking type */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------BOOKING TYPE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;

        case MDMMRDVR_TESTCASE_033: /* record details */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------RECORD DETAILS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_034: /* content drm flags */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CONTENT DRM FLAGS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_035: /* content_uri */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------CONTENT URI------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
            
        case MDMMRDVR_TESTCASE_036: /* pdl content type */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------PDL CONTENT TYPE------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        case MDMMRDVR_TESTCASE_037: /* synopsis */
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_MDMMRDVR",
                "---------------SYNOPSIS------------------"));
           
            status = MDMMRDVR_001_RetrieveMetaDataForPropSet(indx);
        }
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MDMMRDVR", "!!!!!! default case, testcase:[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MDMMRDVR", "TC_id:[%d], status:[%d] -----Exit",
        testcase_id, status));

    return(status);
}
