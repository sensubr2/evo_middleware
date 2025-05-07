/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  NVRAM
*  File Name           :  nvmtest.c
*  Author              :  karuppaiya.k
*  Originated          :  15/05/2010
*
*  Description         :  NVRAM debugging support functions.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   devarajm  $$Date:   May 17 2012 12:35:30  $
*
*****************************************************************************/
#if (defined (NVRAM_MANAGER_SUPPORTED) && defined (ENABLE_NVRAM_CUNIT_TEST) &&  defined (CORE_NVM_DBG))

/* ANSI includes */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"

/* API includes */
#include "apitype.h"
#include "apinvram.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "Automated.h"
#include "Basic.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

/* Intramodule includes */
#include "core_env.h"
#include "nvmcore.h"
#include "coredbg.h"

/******************************************
 *
 * Defines
 *
 ******************************************/
#define CU_NUM_OF_SUITES                    (3)     /* currently not used, for future use */
#define CU_SUITE_FROM                       (1)     /* suite start */
#define CU_SUITE_TO                         (3)     /* suite end */
#define CU_AUTOMATED                        (1)     /* for CUNIT automation for xml report */

#define CU_NVM_KEY_OFFSET                   (nvramtop - sizeof(nvramkey))
#define CU_NVM_KEY_CHECK_SUM_OFFSET         (CU_NVM_KEY_OFFSET - sizeof(nvmkeychksum))
#define CU_NVM_START_OFFSET                 (CU_NVM_KEY_CHECK_SUM_OFFSET - sizeof(nvmfilestart))
#define CU_CORE_AREA_CHECKSUM_OFFSET        (CU_NVM_START_OFFSET - sizeof(coreareachksum))
#define CU_NVM_USED_OFFSET                  (CU_CORE_AREA_CHECKSUM_OFFSET - sizeof(nvmused))
#define CU_SIGNATURE_HARD_CODED             0xDEADBEEF
#define CU_SCAN_STATUS_COMPLETE_CORRUPTION  (3)

/******************************************
 *
 * Constants
 *
 ******************************************/

/******************************************
 *
 * Global Variables
 *
 ******************************************/
ULONG ResizeCheckSum[MAX_NVRAM_AREA_TYPE][2];

/******************************************
 *
 * Local Variables
 *
 ******************************************/
char    path[100];
ULONG   nvramtop;
ULONG   nvramkey;
ULONG   nvmkeychksum;
ULONG   nvmfilestart;
ULONG   coreareachksum;
ULONG   nvmused;

/******************************************
 *
 * Local Functions
 *
 ******************************************/
int             CUT_NVM_InitTestSuite( void );
int             CUT_NVM_CleanTestSuite( void );
void            CUT_NVM_StartTest( void );
BOOLEAN         CUT_NVM_AddTestSuite( ULONG n_suites, ULONG suite_from, ULONG suite_to );
CU_ErrorCode    CUT_NVM_ValidateNvramReadWrite( ULONG suite_num );
CU_ErrorCode    CUT_NVM_ValidateExtendedNvram( ULONG suite_loop );
CU_ErrorCode    CUT_NVM_ValidateNvramCorruptionScan( ULONG suite_loop );
void            CUT_NVM_RunTests( void );
void            CUT_NVM_PrintResults(UBYTE* Msg1, UBYTE* Msg2);
void            CUT_NVM_ValidateNVRAMWrite(void);
void            CUT_NVM_ValidateNVRAMRead(void);
void            CUT_NVM_DuplicateWriteToCoreArea(void);
void            CUT_NVM_DuplicateWriteToCompArea(void);
void            CUT_NVM_GetNvramOffsets(void);
void            CUT_NVM_ValidateCalcKeyCheckSumWrite(void);
void            CUT_NVM_ValidateCalcStartSizeCheckSum(void);
void            CUT_NVM_ValidateStoreCommonNvmFile(void);
void            CUT_NVM_ValidateCORE_ResizeNvram(void);
void            CUT_NVM_ValidateScanStartSizeCorruption(suite_loop);

/****************************************************************************
 *
 *  Function Name : CUT_NVM_InitTestSuite
 *  Description   : Initialization function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : Zero.
 *
 ******************************************************************************/
int CUT_NVM_InitTestSuite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_CleanTestSuite
 *  Description   : Cleanup function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : Zero.
 *
 ******************************************************************************/
int CUT_NVM_CleanTestSuite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_StartTest
 *  Description   : Function to trigger nvram Cunit testcases.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_StartTest( void )
{
    NVM_DBG ((  CORE_SEVERITY_NONE,     \
                INS_FILE_LINE,          \
                "\nCUT_NVM_StartTest",  \
                "Enter the Test Suite"  \
            ));

    if(CUE_SUCCESS == CU_initialize_registry())
    {
        if(TRUE == CUT_NVM_AddTestSuite(CU_NUM_OF_SUITES, CU_SUITE_FROM, CU_SUITE_TO))
        {
            /* Run the Test Suites */
            CUT_NVM_RunTests();
            CU_cleanup_registry();
        }
        else
        {
            NVM_DBG ((  CORE_SEVERITY_NONE,                                 \
                        INS_FILE_LINE,                                      \
                        "\nCUT_NVM_StartTest",                              \
                        "\n--ERR-- Failed to initialise NVRAM CUnit suites" \
                    ));
        }
    }
    else
    {
        NVM_DBG ((  CORE_SEVERITY_NONE,                                 \
                    INS_FILE_LINE,                                      \
                    "\nCUT_NVM_StartTest",                              \
                    "--ERR-- Failed to initialise NVRAM CUnit registry" \
                ));
    }

    NVM_DBG ((  CORE_SEVERITY_NONE,     \
                INS_FILE_LINE,          \
                "\nCUT_NVM_StartTest",  \
                "Exit the Test Suite"   \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_AddTestSuite
 *  Description   : This function will run suites and its respective testcase.
 *
 *  Param[in]     :  n_suites - currently not used
 *  Param[in]     :  suite_from - suite start
 *  Param[in]     :  suite_to - suite end
 *
 *  Modifies      : None.
 *
 *  Returns       : BOOLEAN, TRUE  - if suite & test case registry success
 *                           FALSE - if suite & test case registry fails
 *
 ******************************************************************************/
BOOLEAN CUT_NVM_AddTestSuite(ULONG n_suites, ULONG suite_from, ULONG suite_to)
{
    BOOLEAN         return_status = TRUE;
    ULONG           suite_loop    = 0;
    CU_ErrorCode    error         = CUE_SUCCESS;

    /* PC-Lint 715 */
    n_suites = n_suites;

    /* Get the nvram offsets */
    CUT_NVM_GetNvramOffsets();

    for(suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        switch(suite_loop)
        {
            case 1:
            {
                error = CUT_NVM_ValidateNvramReadWrite(suite_loop);
            }
            break;
            case 2:
            {
                error = CUT_NVM_ValidateExtendedNvram(suite_loop);
            }
            break;
            case 3:
            {
                error = CUT_NVM_ValidateNvramCorruptionScan(suite_loop);
            }
            break;
            default:
            {
                NVM_DBG ((  CORE_SEVERITY_NONE,                         \
                            INS_FILE_LINE,                              \
                            "CUT_NVM_AddTestSuite",                     \
                            "--ERR-- ========= default case ========"   \
                        ));
            }
            break;
        }

        if(error != CUE_SUCCESS)
        {
            return_status = FALSE;
        }
        else
        {
            return_status = TRUE;
        }
    }
    return (return_status);
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateNvramReadWrite
 *  Description   : This function configures the test case related to
 *                  nvram read write operation and triggers the test case
 *                  respecitve to this suite.
 *
 *                  [Test Cases]:
 *                    1) [Suite - Validate Nvram ReadWrite]: "Validate NVRAM Write".
 *                    2) [Suite - Validate Nvram ReadWrite]: "Validate NVRAM Read".
 *                    3) [Suite - Validate Nvram ReadWrite]: "Validate Duplicate Write to Core Area".
 *                    4) [Suite - Validate Nvram ReadWrite}: "Validate Duplicate Write to Comp Area".
 *
 *  Arguments In  : suite_num - suite number
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       : CU_ErrorCode - cunit error code
 *
 ******************************************************************************/
CU_ErrorCode CUT_NVM_ValidateNvramReadWrite(ULONG suite_num)
{
    CU_ErrorCode    error_code;

    suite_num = suite_num; /* pclint */

    /* test case for registering */
    CU_TestInfo test_ver_change[] =
        {
            {"[Suite - Validate Nvram ReadWrite]:Validate NVRAM Write",                   CUT_NVM_ValidateNVRAMWrite},
            {"[Suite - Validate Nvram ReadWrite]:Validate NVRAM Read",                    CUT_NVM_ValidateNVRAMRead},
            {"[Suite - Validate Nvram ReadWrite]:Validate Duplicate Write to Core Area",  CUT_NVM_DuplicateWriteToCoreArea},
            {"[Suite - Validate Nvram ReadWrite]:Validate Duplicate Write to Comp Area",  CUT_NVM_DuplicateWriteToCompArea},
            CU_TEST_INFO_NULL
        };

    /* suite init and clean-up registering */
    CU_SuiteInfo suite_ver_change[] =
        {
            { "[Suite - ValidateNvramReadWrite]:Test's for NVRAM Read Write Operations", CUT_NVM_InitTestSuite, CUT_NVM_CleanTestSuite, test_ver_change },
            CU_SUITE_INFO_NULL
        };

    NVM_DBG ((  CORE_SEVERITY_NONE,                 \
                INS_FILE_LINE,                      \
                "\nCUT_NVM_ValidateNvramReadWrite", \
                "\nRegister Suites.."               \
            ));

    error_code = CU_register_suites(suite_ver_change);

    return (error_code);
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateExtendedNvram
 *  Description   : This function configures the test case related to
 *                  extended nvram layout and triggers the test case
 *                  respecitve to this suite.
 *
 *                  [Test Cases]:
 *                    1) [Suite - Validate Extended NVRAM]: "Validate KeyChecksum Calculation".
 *                    2) [Suite - Validate Extended NVRAM]: "Validate Start-Size Checksum Calculation".
 *                    3) [Suite - Validate Extended NVRAM]: "Validate Store CommonNvmFile".
 *                    4) [Suite - Validate Extended NVRAM]: "Validate Component Resize".
 *
 *  Arguments In  : suite_num - suite number
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       : CU_ErrorCode - cunit error code
 *
 ******************************************************************************/
CU_ErrorCode CUT_NVM_ValidateExtendedNvram(ULONG suite_num)
{
    CU_ErrorCode    error_code;

    suite_num = suite_num; /* pclint */

    /* test case for registering */
    CU_TestInfo test_ver_change[] =
        {
            {"[Suite - Validate Extended NVRAM]:Validate KeyChecksum Calculation",          CUT_NVM_ValidateCalcKeyCheckSumWrite},
            {"[Suite - Validate Extended NVRAM]:Validate Start-Size Checksum Calculation",  CUT_NVM_ValidateCalcStartSizeCheckSum},
            {"[Suite - Validate Extended NVRAM]:Validate Store CommonNvmFile",              CUT_NVM_ValidateStoreCommonNvmFile},
            {"[Suite - Validate Extended NVRAM]:Validate Component Resize",                 CUT_NVM_ValidateCORE_ResizeNvram},
            CU_TEST_INFO_NULL
        };

    /* suite init and clean-up registering */
    CU_SuiteInfo suite_ver_change[] =
        {
            { "[Suite - Validate Extended NVRAM]:Test's for Extended NVRAM Layout", CUT_NVM_InitTestSuite, CUT_NVM_CleanTestSuite, test_ver_change },
            CU_SUITE_INFO_NULL
        };

    NVM_DBG ((  CORE_SEVERITY_NONE,                 \
                INS_FILE_LINE,                      \
                "\nCUT_NVM_ValidateExtendedNvram",  \
                "\nRegister Suites.."               \
            ));

    error_code = CU_register_suites(suite_ver_change);

    return (error_code);
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateNvramCorruptionScan
 *  Description   : This function configures the test case related to
 *                  nvram corruption scan and triggers the test case
 *                  respecitve to this suite.
 *
 *                  [Test Cases]:
 *                    1) [Suite - Validate Nvram Corruption Scan]: "Validate KeyChecksum Calculation".
 *
 *  Arguments In  : suite_num - suite number
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.*
 *  Returns       : CU_ErrorCode - cunit error code
 *
 ******************************************************************************/
CU_ErrorCode CUT_NVM_ValidateNvramCorruptionScan(ULONG suite_num)
{
    CU_ErrorCode    error_code;

    suite_num = suite_num; /* pclint */

    /* test case for registering */
    CU_TestInfo test_ver_change[] =
        {
            {"[Suite - Validate Nvram Corruption Scan]:Validate Corruption Scan Algorithm", CUT_NVM_ValidateScanStartSizeCorruption},
            CU_TEST_INFO_NULL
        };

    /* suite init and clean-up registering */
    CU_SuiteInfo suite_ver_change[] =
        {
            { "[Suite - Validate Nvram Corruption Scan]:Test's for Nvram Corruption Scan", CUT_NVM_InitTestSuite, CUT_NVM_CleanTestSuite, test_ver_change },
            CU_SUITE_INFO_NULL
        };

    NVM_DBG ((  CORE_SEVERITY_NONE,                         \
                INS_FILE_LINE,                              \
                "\nCUT_NVM_ValidateNvramCorruptionScan",    \
                "\nRegister Suites.."                       \
            ));

    error_code = CU_register_suites(suite_ver_change);

    return (error_code);
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_RunTests
 *  Description   : To run testcase and output the result in the form of file
 *                  or console for either automated or basic.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_RunTests(void)
{
#ifdef CU_AUTOMATED
    /*for automated mode*/
    memset(path, 0, sizeof (path));
    sprintf(path, "/NDS/NVRAM_CUnitTest-");

    CU_set_output_filename(path);           /* sets the path for output XML file */
    CU_automated_run_tests();               /* runs the registered suites and tests */
    (void) CU_list_tests_to_file();         /* generates the test list XML file */
#endif

#ifdef CU_BASIC
    /*for basic mode*/
    CU_basic_set_mode( CU_BRM_VERBOSE );
    CU_basic_run_tests();
#endif
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_PrintResults
 *  Description   : Prints C-unit test case result.
 *
 *  Arguments In  : Msg1 => carries name of the test executed.
 *                  Msg2 => carries result either pass or fail.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_PrintResults(UBYTE* Msg1, UBYTE* Msg2)
{
    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "CUT_NVM_PrintResults",             \
                "%s %s\n",                          \
                Msg1, Msg2                          \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_GetNvramOffsets
 *  Description   : to get nvram offset address.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void CUT_NVM_GetNvramOffsets(void)
{
    extern  void    TestFunc_GetNvramOffsets( ULONG* nvramtop, ULONG* nvramkey,
                                              ULONG* nvmkeychksum, ULONG* nvmfilestart,
                                              ULONG* coreareachksum, ULONG* nvmused
                                            );

    TestFunc_GetNvramOffsets(
                              &nvramtop,
                              &nvramkey,
                              &nvmkeychksum,
                              &nvmfilestart,
                              &coreareachksum,
                              &nvmused
                            );
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateNVRAMWrite
 *  Description   : to validate APIWriteNVRAMEx input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateNVRAMWrite(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    UBYTE   buffer[10];

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "\nCUT_NVM_ValidateNVRAMWrite",     \
                "started\n"                         \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite with <MIN_NVRAM_AREA_TYPE";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)0, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite with >MAX_NVRAM_AREA_TYPE";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)40, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite from reserved area";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)14, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite with invalid address/offset";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)1, (nvramtop+1024), 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite with invalid length";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)10, 0, (nvramtop+1024), buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMWrite with NULL buffer";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)10, 0, 10, NULL);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "\nCUT_NVM_ValidateNVRAMWrite",     \
                "completed\n"                       \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateNVRAMRead
 *  Description   : to validate APIReadNVRAMEx input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateNVRAMRead(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    UBYTE   buffer[10];

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "\nCUT_NVM_ValidateNVRAMRead",      \
                "started\n"                         \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead with <MIN_NVRAM_AREA_TYPE";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)0, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead with >MAX_NVRAM_AREA_TYPE";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)40, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead from reserved area";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)14, 0, 10, buffer);
    CU_ASSERT_EQUAL(status, ERROR);
    Msg2 = (UBYTE*) ((status == ERROR)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead with invalid address/offset";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)2, (5*1024), 10, buffer);
    CU_ASSERT_EQUAL(status, ERROR);
    Msg2 = (UBYTE*) ((status == ERROR)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead with invalid length";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)3, 0, (nvramtop+1024), buffer);
    CU_ASSERT_EQUAL(status, ERROR);
    Msg2 = (UBYTE*) ((status == ERROR)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateNVRAMRead with NULL buffer";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)10, 0, 10, NULL);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,  \
                "\nCUT_NVM_ValidateNVRAMRead",      \
                "completed\n"                       \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_DuplicateWriteToCoreArea
 *  Description   : to validate duplicate data writing to CORE AREA NVRAM, by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_DuplicateWriteToCoreArea(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    UBYTE   buffer[5];

    extern STATUS NVM_ReadDataFromCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);
    extern STATUS NVM_WriteDataToCoreArea(ULONG offset, ULONG length, UBYTE *nvram_data_p);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_DuplicateWriteToCoreArea",   \
                "started\n"                             \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_DuplicateWriteToCoreArea with same content";
    status = NVM_ReadDataFromCoreArea(350, 4, buffer);
    status = NVM_WriteDataToCoreArea(350, 4, buffer);
    CU_ASSERT_EQUAL(status, OK);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    buffer[3] = 12;
    buffer[2] = 78;
    Msg1 = (UBYTE*) "CUT_NVM_DuplicateWriteToCoreArea with differ content";
    status = NVM_WriteDataToCoreArea(350, 4, buffer);
    CU_ASSERT_EQUAL(status, OK);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_DuplicateWriteToCoreArea",   \
                "completed\n"                           \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_DuplicateWriteToCompArea
 *  Description   : to validate duplicate data writing to COMPONENT AREA NVRAM, by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_DuplicateWriteToCompArea(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    UBYTE   buffer[5];

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_DuplicateWriteToCompArea",   \
                "started\n"                             \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_DuplicateWriteToCompArea with same content";
    status = APIReadNVRAMEx((NVRAM_AREA_TYPE)10, 4, 4, buffer);
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)10, 4, 4, buffer);
    CU_ASSERT_EQUAL(status, OK);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    buffer[3] = 12;
    buffer[2] = 78;
    Msg1 = (UBYTE*) "CUT_NVM_DuplicateWriteToCompArea with differ content";
    status = APIWriteNVRAMEx((NVRAM_AREA_TYPE)10, 4, 4, buffer);
    CU_ASSERT_EQUAL(status, OK);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_DuplicateWriteToCompArea",   \
                "completed\n"                           \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateCalcKeyCheckSumWrite
 *  Description   : to validate NVM_CalculateKeyCheckSumAndWrite input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateCalcKeyCheckSumWrite(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    ULONG   nvm_key_checksum;
    ULONG   checksum_read;
    ULONG   key_read;

    extern  STATUS  TestFunc_WrapCalcKeyCheckSumWrite();
    extern  void    TestFunc_ReadWordFromNVRAM();

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,          \
                "\nCUT_NVM_ValidateCalcKeyCheckSumWrite",   \
                "started\n"                                 \
            ));

    Msg1   = (UBYTE*) "NVM_CalculateKeyCheckSumAndWrite with FALSE, FALSE, NULL";
    status = TestFunc_WrapCalcKeyCheckSumWrite(FALSE, FALSE, NULL);
    CU_ASSERT_EQUAL(status, OK);
    Msg2   = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_CalculateKeyCheckSumAndWrite with FALSE, FALSE, != NULL";
    status = TestFunc_WrapCalcKeyCheckSumWrite(FALSE, FALSE, &nvm_key_checksum);
    CU_ASSERT_EQUAL(status, OK);
    if((nvm_key_checksum == 824))   status = OK;
    Msg2   = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_CalculateKeyCheckSumAndWrite with FALSE, TRUE, != NULL";
    status = TestFunc_WrapCalcKeyCheckSumWrite(FALSE, TRUE, &nvm_key_checksum);
    CU_ASSERT_EQUAL(status, OK);
    TestFunc_ReadWordFromNVRAM(CU_NVM_KEY_CHECK_SUM_OFFSET, &checksum_read);
    if((nvm_key_checksum == 824) && (status == OK) && (checksum_read == 824))   status = OK;
    CU_ASSERT_EQUAL(status, OK);
    Msg2   = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_CalculateKeyCheckSumAndWrite with TRUE, FALSE, != NULL";
    status = TestFunc_WrapCalcKeyCheckSumWrite(TRUE, FALSE, NULL);
    CU_ASSERT_EQUAL(status, OK);
    TestFunc_ReadWordFromNVRAM(CU_NVM_KEY_OFFSET, &key_read);
    if((status == OK) && (key_read == CU_SIGNATURE_HARD_CODED))   status = OK;
    CU_ASSERT_EQUAL(status, OK);
    Msg2   = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_CalculateKeyCheckSumAndWrite with all are valid";
    status = TestFunc_WrapCalcKeyCheckSumWrite(TRUE, TRUE, &nvm_key_checksum);
    CU_ASSERT_EQUAL(status, OK);
    TestFunc_ReadWordFromNVRAM(CU_NVM_KEY_OFFSET, &key_read);
    if((nvm_key_checksum == 824) && (status == OK) && (key_read == CU_SIGNATURE_HARD_CODED))   status = OK;
    CU_ASSERT_EQUAL(status, OK);
    Msg2   = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,          \
                "\nCUT_NVM_ValidateCalcKeyCheckSumWrite",   \
                "completed\n"                               \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateCalcStartSizeCheckSum
 *  Description   : to validate CalculateStartSizeCheckSum input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateCalcStartSizeCheckSum(void)
{
    UBYTE   *Msg1, *Msg2;
    USHORT  checksum;
    STATUS  status = NOT_OK;
    ULONG   ustart = 0x1C;
    ULONG   usize  = 0x8B;

    extern  USHORT  TestFunc_WrapCalcStartSizeCheckSum(UBYTE* start, UBYTE* size);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,          \
                "\nCUT_NVM_ValidateCalcStartSizeCheckSum",  \
                "started\n"                                 \
            ));

    Msg1     = (UBYTE*) "CUT_NVM_ValidateCalcStartSizeCheckSum with start=NULL, size=NULL";
    checksum = TestFunc_WrapCalcStartSizeCheckSum(NULL, NULL);
    if(checksum == 0)   status = OK;
    CU_ASSERT_EQUAL(status, OK);
    Msg2     = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1     = (UBYTE*) "CUT_NVM_ValidateCalcStartSizeCheckSum with start != NULL, size != NULL";
    checksum = TestFunc_WrapCalcStartSizeCheckSum((UBYTE*)&ustart, (UBYTE*)&usize);
    if(checksum == 167)   status = OK;
    CU_ASSERT_EQUAL(status, OK);
    Msg2     = (UBYTE*)((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,          \
                "\nCUT_NVM_ValidateCalcStartSizeCheckSum",  \
                "completed\n"                               \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateStoreCommonNvmFile
 *  Description   : to validate NVM_StoreCommonNvmFile input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateStoreCommonNvmFile(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;

    extern  STATUS  TestFunc_WrapStoreCommonNvmFile();

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_ValidateStoreCommonNvmFile", \
                "started\n"                             \
            ));

    Msg1   = (UBYTE*) "NVM_StoreCommonNvmFile with <MIN_NVRAM_AREA_TYPE";
    status = TestFunc_WrapStoreCommonNvmFile((NVRAM_AREA_TYPE)0);
    CU_ASSERT_EQUAL(status, NOT_OK);
    Msg2   = (UBYTE*) ((status == NOT_OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_StoreCommonNvmFile with =MAX_NVRAM_AREA_TYPE";
    status = TestFunc_WrapStoreCommonNvmFile((NVRAM_AREA_TYPE)23);
    CU_ASSERT_EQUAL(status, OK);
    Msg2   = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1   = (UBYTE*) "NVM_StoreCommonNvmFile with >MAX_NVRAM_AREA_TYPE";
    status = TestFunc_WrapStoreCommonNvmFile((NVRAM_AREA_TYPE)40);
    CU_ASSERT_EQUAL(status, NOT_OK);
    Msg2   = (UBYTE*) ((status == NOT_OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_ValidateStoreCommonNvmFile", \
                "completed\n"                           \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateCORE_ResizeNvram
 *  Description   : to validate CORE_ResizeNvram input param (all possible combination) by using C-Unit.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       :  None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateCORE_ResizeNvram(void)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;
    ULONG   checksum_calc = 0;
    ULONG   count;
    BOOLEAN equal  = TRUE;
    UBYTE   area_index = 0;

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_ValidateCORE_ResizeNvram",   \
                "started\n"                             \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with <MIN_NVRAM_AREA_TYPE";
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)0, 50);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with >MAX_NVRAM_AREA_TYPE";
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)40, 50);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with resize length=0";
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)10, 0);
    CU_ASSERT_EQUAL(status, ILLEGAL_PARAMETER);
    Msg2 = (UBYTE*) ((status == ILLEGAL_PARAMETER)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with valid area type";

    area_index = 2;
    for (count = area_index+1; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        checksum_calc = CORE_CalculateNVRAMAreaChecksum((NVRAM_AREA_TYPE)count);
        ResizeCheckSum[count][0] = checksum_calc;
    }
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)area_index, 100);

    for (count = area_index+1; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        checksum_calc = CORE_CalculateNVRAMAreaChecksum((NVRAM_AREA_TYPE)count);
        ResizeCheckSum[count][1] = checksum_calc;
    }

    for (count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,                              \
                    "CUT_NVM_ValidateCORE_ResizeNvram",                             \
                    "Area Count[%d] ChecksumB4Resize[%u] ChecksumAfResize[%u]\n",   \
                    count, ResizeCheckSum[count][0], ResizeCheckSum[count][1]       \
                ));

        if (ResizeCheckSum[count][0] != ResizeCheckSum[count][1])
        {
            equal = FALSE;
        }
    }

    CU_ASSERT_EQUAL(equal, TRUE);
    Msg2 = (UBYTE*) ((equal == TRUE)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1  = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with last area type resize";
    equal = TRUE; /* set the flag again */

    area_index = 7;
    for (count = area_index+1; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        checksum_calc = CORE_CalculateNVRAMAreaChecksum((NVRAM_AREA_TYPE)count);
        ResizeCheckSum[count][0] = checksum_calc;
    }
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)area_index, 100);

    for (count = area_index+1; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        checksum_calc = CORE_CalculateNVRAMAreaChecksum((NVRAM_AREA_TYPE)count);
        ResizeCheckSum[count][1] = checksum_calc;
    }

    for (count = 0; count < (UBYTE)MAX_NVRAM_AREA_TYPE; ++count)
    {
        NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,                              \
                    "CUT_NVM_ValidateCORE_ResizeNvram",                             \
                    "Area Count[%d] ChecksumB4Resize[%u] ChecksumAfResize[%u]\n",   \
                    count, ResizeCheckSum[count][0], ResizeCheckSum[count][1]       \
                ));

        if (ResizeCheckSum[count][0] != ResizeCheckSum[count][1])
        {
            equal = FALSE;
        }
    }

    CU_ASSERT_EQUAL(equal, TRUE);
    Msg2 = (UBYTE*) ((equal == TRUE)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    Msg1 = (UBYTE*) "CUT_NVM_ValidateCORE_ResizeNvram with reserved area type";
    status = CORE_ResizeNvram((NVRAM_AREA_TYPE)5, 100);
    CU_ASSERT_EQUAL(status, OK);
    Msg2 = (UBYTE*) ((status == OK)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,      \
                "\nCUT_NVM_ValidateCORE_ResizeNvram",   \
                "completed\n"                           \
            ));
}

/****************************************************************************
 *
 *  Function Name : CUT_NVM_ValidateScanStartSizeCorruption
 *  Description   : to validate nvram corruption scan algorithm.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/
void CUT_NVM_ValidateScanStartSizeCorruption(suite_loop)
{
    UBYTE   *Msg1, *Msg2;
    STATUS  status = NOT_OK;

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,              \
                "\nCUT_NVM_ValidateScanStartSizeCorruption",    \
                "started\n"                                     \
            ));

    Msg1 = (UBYTE*) "CUT_NVM_ValidateScanStartSizeCorruption by corrupting the nvram header";
    TestFunc_CorruptCommonNvmFiles();
    status = TestFunc_ScanStartSizeCorruption();
    CU_ASSERT_EQUAL(status, CU_SCAN_STATUS_COMPLETE_CORRUPTION);
    Msg2 = (UBYTE*) ((status == CU_SCAN_STATUS_COMPLETE_CORRUPTION)? "PASSED" : "FAILED");
    CUT_NVM_PrintResults(Msg1, Msg2);

    NVM_DBG ((  CORE_SEVERITY_NONE, INS_FILE_LINE,              \
                "\nCUT_NVM_ValidateScanStartSizeCorruption",    \
                "completed\n"                                   \
            ));
}
#endif /* (defined (NVRAM_MANAGER_SUPPORTED) && defined (ENABLE_NVRAM_CUT_TEST) && defined(CORE_NVM_DBG)) */
