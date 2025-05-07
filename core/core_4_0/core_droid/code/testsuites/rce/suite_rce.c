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
*  Task/Module Name    : PPM-RCE(Personal Planner Manager - RCE feature)
*  File Name           : suite_rce.c
*  Author              : Akshay R
*  Originated          : 16/12/2014
*
*  Description         : This file contains RCE suite function and
*                        PPM-RCE test-cases
*
*********************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Xtv includes */
/* none */

/* AppEngine Includes */
/* none */

/* Other Module Includes */
/* none */

/* Core includes */
#include "coredbg.h"
#include "stdint.h"

/* Core Droid includes */
#include "rce_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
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
STATUS TestSuite_Rce (ULONG testcase_id)
{
    static int l_count = 0;
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_Rce", "testcase_id:[%u] --Entry", testcase_id));

    /* Execute a RCE_000_TestInit call first time.*/
    if (l_count == 0)
    {
        status = RCE_000_TestInit();
        if (status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "TestSuite_Rce", "RCE Test init failed"));
            return NOT_OK;
        }
        l_count++;
    }

    switch (testcase_id)
    {
        case RCE_TESTCASE_001:
            
            status = RCE_001_CreateSnapshotAddAndRemoveBookmark_Success ();
            break;

        default: 

            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "TestSuite_Rce", "Invalid Test-case id: %d", testcase_id));
            status = ERROR;
    }

    return (status);    
}

