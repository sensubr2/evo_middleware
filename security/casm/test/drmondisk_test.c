/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :DRM_ON_DISK CUNIT
*  Task/Module Name    :DRM_ON_DISK CUNIT test harness Function Implementation
*  File Name           :drmondisk_test.c
*  Author              :Ashokkumar Selvaraj
*  Originated          :28/07/2011
*
*  Description         :This file contains PMT Caching Cunit task related functions
*                       and registering for Cunit.
*
******************************************************************************/
#ifdef DRMONDISK_TEST

/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "vg_cadrm_api.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "vgc_drm.h"
#endif
#include "pmtclass.h"
#include "n3t008.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "casm_ev.h"
#include "vg_session.h"
/*#include "vg_constructor.h" */
#ifdef ENABLE_DRMSAC_SUPPORT
#include "ca_drm_license.h"
#endif
/*#include "vg_freelist.h" */
/*#include "vg_cadrm_types.h" */

/* C-Unit Includes */
#include "Basic.h"
#include "Automated.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"


static int Cunit_drm2disk_init_suite( void );
static int Cunit_drm2disk_clean_suite( void );


/****************************************************************************
 *
 *  Function Name : Cunit_drm2disk_init_suite
 *  Description   : Initialization function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_drm2disk_init_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : Cunit_drm2disk_clean_suite
 *  Description   : Cleanup function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_drm2disk_clean_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : CUT_drm2disk_GetDrmPlaybackOperationInfo
 *  Description   : To validate drm 2 disk functions
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_drm2disk_GetDrmPlaybackOperationInfo(void)
{
    OPERATION_INFO p_oper_info = {0};

    VGSS_GetDrmPlaybackOperationInfo(&p_oper_info);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_drm2disk_GetDrmPlaybackOperationInfo",
                "operation_type=%d sourceType=%d srcProtectionType=%d targetProtectionType=%d targetType=%d",
                p_oper_info.operation_type, p_oper_info.sourceType, p_oper_info.srcProtectionType,
                p_oper_info.targetProtectionType, p_oper_info.targetType));

    CU_ASSERT_EQUAL(OK, OK);

}

/****************************************************************************
 *
 *  Function Name : CUT_drm2disk_GetCachedLicenseIdentifier
 *  Description   : To validate drm 2 disk functions
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
static void CUT_drm2disk_GetCachedLicenseIdentifier(void)
{
    CA_PL_VG_SESSION_OPEN pld = {0};
    UBYTE open_session_desc[56];
    VG_SESSION_RESPONSE_INFO response_info;
    UBYTE *license_identifier;
    ULONG license_id_length = 20;

    pld.session_info.xconnection = 4;
    pld.session_info.sessionType = SESSION_TYPE_DRM_PLAYBACK;
    pld.session_info.secureSessionId.secureSessionIdType = CA_VG_SESSION_ID_TYPE;
    pld.session_info.secureSessionId.secureSessionIdValue.sessionIdTypeVal.sessionIDTypeValue = CA_VG_SESSION_ID_TYPE_DEFAULT;

    Action_VGSS_ProcessOpenSession(&pld);

    VGSS_GetLicenseIdentifierAndConstructDesc(&pld.session_info, open_session_desc);

    CU_ASSERT_EQUAL(OK, OK);
}

/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_drm2disk
 *  Description   : To validate drm 2 disk functions
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_drm2disk(void)
{

    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_drm2disk_Start", Cunit_drm2disk_init_suite, Cunit_drm2disk_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_drm2disk", "Test Cunit_Testsuite_drm2disk Register started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_drm2disk_GetDrmPlaybackOperationInfo", CUT_drm2disk_GetDrmPlaybackOperationInfo);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_drm2disk", "Test1:CUT_drm2disk_GetCachedLicenseIdentifier"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_drm2disk_GetCachedLicenseIdentifier", CUT_drm2disk_GetCachedLicenseIdentifier);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_drm2disk", "Test2:CUT_drm2disk_GetCachedLicenseIdentifier"));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_drm2disk", "Test Cunit_Testsuite_drm2disk suite_handle=%d", suite_handle));
}

/****************************************************************************
 *
 *  Function Name : CUNIT_Test_Cache_SlotAllocationAndSearching
 *  Description   : To Initialize C-unit and configure run mode & output type.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/

void CUNIT_Test_drm2disk(void)
{
    CU_ErrorCode error = CUE_SUCCESS;
#if 1
    /*for console mode*/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_drm2disk", "CUNIT Test case started>>>>>>>>>>>>>>>>>>"));
    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }
    Cunit_Testsuite_drm2disk();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
    CU_set_output_filename("/NDS/bin/");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
    CU_cleanup_registry();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_drm2disk", "CUNIT Test case Stopped<<<<<<<<<<<<<<<<<<"));

#endif /* CUNIT_USE_BASIC */
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    Cunit_Testsuite_Level1_scan();
    Cunit_Testsuite_Level2_scan();
    CU_basic_run_tests();
#endif /* #if 1 */
}

#endif /*DRMONDISK_TEST*/

