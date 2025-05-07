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
*  Project Name        :PMT CACHE CUNIT
*  Task/Module Name    :PMT CACHING CUNIT test harness Function Implementation
*  File Name           :pmt_cache_test.c
*  Author              :Ashokkumar Selvaraj
*  Originated          :28/07/2011
*
*  Description         :This file contains PMT Caching Cunit task related functions
*                       and registering for Cunit.
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "freelist.h"
#include "pmt_st.h"
#include "pmt_tb.h"

/* C-Unit Includes */
#include "Basic.h"
#include "Automated.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

#define MAX_NUM_OF_PMT_CACHED   CORE_CONFIG_MAX_NUM_OF_PMT_TO_CACHE

extern ULONG g_no_of_pmt_cached;
static PMT_CACHE_DATA f_pmt_cache[MAX_NUM_OF_PMT_CACHED];

static int Cunit_pmt_cache_init_suite( void );
static int Cunit_pmt_cache_clean_suite( void );
static void CUT_pmtcache_ValidateSlotAlloc(void);
static void CUT_pmtcache_SlotAlloc(void);
static void CUT_pmtcache_NoFreePMTCacheSlots(void);
static void CUT_pmtcache_SearchHashKeyInCache(void);
static void Cunit_Testsuite_Validate_PMTCacheSlotAlloc(void);
static void Cunit_Testsuite_Validate_SearchInPMTCache(void);
void CUNIT_Test_Cache_SlotAllocationAndSearching(void);


/****************************************************************************
 *
 *  Function Name : Cunit_pmt_cache_init_suite
 *  Description   : Initialization function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : Zero.
 *
  ******************************************************************************/

int Cunit_pmt_cache_init_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : Cunit_pmt_cache_clean_suite
 *  Description   : Cleanup function for test suite registration.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : Zero.
 *
  ******************************************************************************/

int Cunit_pmt_cache_clean_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : CUT_pmtcache_ValidateSlotAlloc
 *  Description   : To validate Slot Allocation uis done properly in PMT Cache by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
  ******************************************************************************/
void CUT_pmtcache_ValidateSlotAlloc(void)
{
    int hash[12] = {17394,5689,2096,4165,32617,47846,23209,54585,43894,57068,65534,65533};
    USHORT cacheIndex = 0;
    USHORT loopcnt = 0;
    STATUS SlotAllocStatus = NOT_OK;

    g_no_of_pmt_cached = 20;
    loopcnt = 0;
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_ValidateSlotAlloc", "Input HashKey Order:"));
    for(loopcnt = 0;loopcnt < 12;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_ValidateSlotAlloc", "Count[%u] hashkey[%u]",loopcnt, (USHORT)hash[loopcnt]));
    }

    loopcnt = 0;
    for(loopcnt = 0;loopcnt < 12;loopcnt++)
    {
        SlotAllocStatus = AllocateSlotToCachePMT(f_pmt_cache, (USHORT)hash[loopcnt], &cacheIndex);
        if (SlotAllocStatus == OK)
        {
            f_pmt_cache[cacheIndex].hash_key = (USHORT)hash[loopcnt];
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_SlotAlloc", "Count[%u] C_Index[%u] TotPmtCached[%lu] Stat[%d]",loopcnt, cacheIndex, g_no_of_pmt_cached, SlotAllocStatus));
            {
                USHORT cnt = 0;
                for(cnt = 0;cnt < 12;cnt++)
                {
                    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddInCache", "Count[%u] hashkey[%u]",cnt, f_pmt_cache[cnt].hash_key));
                }
            }
        }
        else
        {
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_ValidateSlotAlloc", "Slot allocation failed!!! break."));
            break;
        }
    }
}

/****************************************************************************
 *
 *  Function Name : CUT_pmtcache_SlotAlloc
 *  Description   : To validate Slot Allocation uis done properly in PMT Cache by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
  ******************************************************************************/
void CUT_pmtcache_SlotAlloc(void)
{
    int hash[10] = {17394,5689,2096,4165,32617,47846,23209,54585,43894,57068};
    USHORT cacheIndex = 0;
    USHORT loopcnt = 0;
    STATUS SlotAllocStatus = NOT_OK;

    g_no_of_pmt_cached = 0;
    loopcnt = 0;
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SlotAlloc", "Input HashKey Order:"));
    for(loopcnt = 0;loopcnt < 10;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SlotAlloc", "Count[%u] hashkey[%u]",loopcnt, (USHORT)hash[loopcnt]));
    }

    loopcnt = 0;
    for(loopcnt = 0;loopcnt < 10;loopcnt++)
    {
        SlotAllocStatus = AllocateSlotToCachePMT(f_pmt_cache, (USHORT)hash[loopcnt], &cacheIndex);
        if (SlotAllocStatus == OK)
        {
            f_pmt_cache[cacheIndex].hash_key = (USHORT)hash[loopcnt];
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_SlotAlloc", "Count[%u] C_Index[%u] TotPmtCached[%lu] Stat[%d]",loopcnt, cacheIndex, g_no_of_pmt_cached, SlotAllocStatus));
            {
                USHORT cnt = 0;
                for(cnt = 0;cnt < 10;cnt++)
                {
                    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddInCache", "Count[%u] hashkey[%u]",cnt, f_pmt_cache[cnt].hash_key));
                }
            }
        }
        else
        {
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SlotAlloc", "Slot allocation failed!!!"));
        }
    }

    loopcnt = 0;
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SlotAlloc", "Adding Services In Cache Completed..."));
    for(loopcnt = 0;loopcnt < 10;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SlotAlloc", "Count[%u] hashkey[%u]",loopcnt, f_pmt_cache[loopcnt].hash_key));
    }
}


/****************************************************************************
 *
 *  Function Name : CUT_pmtcache_NoFreePMTCacheSlots
 *  Description   : To validate Slot Allocation uis done properly in PMT Cache by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
  ******************************************************************************/
void CUT_pmtcache_NoFreePMTCacheSlots(void)
{
    int hash[12] = {17394,5689,2096,4165,32617,47846,23209,54585,43894,57068,65534,65533};
    USHORT cacheIndex = 0;
    USHORT loopcnt = 0;
    STATUS SlotAllocStatus = NOT_OK;

    g_no_of_pmt_cached = 0;
    loopcnt = 0;
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_NoFreePMTCacheSlots", "Input HashKey Order:"));
    for(loopcnt = 0;loopcnt < 12;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_NoFreePMTCacheSlots", "Count[%u] hashkey[%u]",loopcnt, (USHORT)hash[loopcnt]));
    }

    loopcnt = 0;
    for(loopcnt = 0;loopcnt < 12;loopcnt++)
    {
        SlotAllocStatus = AllocateSlotToCachePMT(f_pmt_cache, (USHORT)hash[loopcnt], &cacheIndex);
        if (SlotAllocStatus == OK)
        {
            f_pmt_cache[cacheIndex].hash_key = (USHORT)hash[loopcnt];
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_SlotAlloc", "Count[%u] C_Index[%u] TotPmtCached[%lu] Stat[%d]",loopcnt, cacheIndex, g_no_of_pmt_cached, SlotAllocStatus));
        }
        else
        {
            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_NoFreePMTCacheSlots", "Slot allocation failed!!!"));
        }
    }

    loopcnt = 0;
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_NoFreePMTCacheSlots", "Adding Services In Cache Completed..."));
    for(loopcnt = 0;loopcnt < 10;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_NoFreePMTCacheSlots", "Count[%u] hashkey[%u]",loopcnt, f_pmt_cache[loopcnt].hash_key));
    }
}

/****************************************************************************
 *
 *  Function Name : CUT_pmtcache_SearchInCacheUsingHashKey
 *  Description   : To Search for given hash key and retrieve the proper slot in PMT Cache by using C-Unit .
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
  ******************************************************************************/
void CUT_pmtcache_SearchHashKeyInCache(void)
{
    int hashkey[12] = {4165,32617,17394,5689,57068,12345,23209,54585,65534,65533,2096,47846};
    USHORT cacheIndex = 0;
    USHORT loopcnt = 0;
    STATUS SlotAllocStatus = NOT_OK;

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SearchHashKeyInCache", "Existing HashKey Order:"));
    loopcnt = 0;
    for(loopcnt = 0;loopcnt < 10;loopcnt++)
    {
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SearchHashKeyInCache", "Count[%u] hashkey[%u]",loopcnt, f_pmt_cache[loopcnt].hash_key));
    }

    loopcnt = 0;
    for(loopcnt = 0;loopcnt < 12;loopcnt++)
    {
        SlotAllocStatus = CheckPMTSectionAvailableInCache(f_pmt_cache, (USHORT)hashkey[loopcnt], &cacheIndex);
        PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_pmtcache_SearchHashKeyInCache", "Count[%u] C_Index[%u] TotPmtCached[%lu] Stat[%d]",loopcnt, cacheIndex, g_no_of_pmt_cached, SlotAllocStatus));
    }
}

/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Validate_PMTCacheSlotAlloc
 *  Description   : To Validate PMT cache slot allocation to store the PMT section.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       : None.
 *
  ******************************************************************************/

void Cunit_Testsuite_Validate_PMTCacheSlotAlloc(void)
{

    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_PMTCacheSlotAlloc", "Test Suite:PMTCacheSlotAllocValidate Register started"));
    suite_handle = CU_add_suite( "PMTCacheSlotAllocValidate", Cunit_pmt_cache_init_suite, Cunit_pmt_cache_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_PMTCacheSlotAlloc", "<ValidateSlotAllocInPMTCache> started"));
    pT_Run  = CU_add_test(suite_handle, "ValidateSlotAllocInPMTCache", CUT_pmtcache_ValidateSlotAlloc);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_PMTCacheSlotAlloc", "<AddServiceInPMTCache> started"));
    pT_Run  = CU_add_test(suite_handle, "AddServiceInPMTCache", CUT_pmtcache_SlotAlloc);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }


    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_PMTCacheSlotAlloc", "<NoPMTCacheSlots> started"));
    pT_Run  = CU_add_test(suite_handle, "NoFreePMTCacheSlots", CUT_pmtcache_NoFreePMTCacheSlots);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_PMTCacheSlotAlloc", "Test Suite:PMTCacheSlotAllocValidate Register Completed suite_handle[0x%X]", suite_handle));
}


/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Validate_SearchInPMTCache
 *  Description   : To search services availability in PMT cache.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *
 *  Returns       : None.
 *
  ******************************************************************************/

void Cunit_Testsuite_Validate_SearchInPMTCache(void)
{

    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_SearchInPMTCache", "Test Suite:SearchInPMTCacheValidate Register started"));
    suite_handle = CU_add_suite( "SearchInPMTCacheValidate", Cunit_pmt_cache_init_suite, Cunit_pmt_cache_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_SearchInPMTCache", "SearchServiceInCache started"));
    pT_Run  = CU_add_test(suite_handle, "SearchServiceInCache", CUT_pmtcache_SearchHashKeyInCache);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Validate_SearchInPMTCache", "Test Suite:SearchInPMTCacheValidate Register Completed suite_handle[0x%X]", suite_handle));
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

void CUNIT_Test_Cache_SlotAllocationAndSearching(void)
{
    CU_ErrorCode error = CUE_SUCCESS;
#if 1
    /*for console mode*/
    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_Cache_SlotAllocationAndSearching", "CUNIT Test case started>>>>>>>>>>>>>>>>>>"));
    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }

    Cunit_Testsuite_Validate_PMTCacheSlotAlloc();
    Cunit_Testsuite_Validate_SearchInPMTCache();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
    CU_set_output_filename("/NDS/bin/pmtcaching");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
#endif /* CUNIT_USE_BASIC */
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    Cunit_Testsuite_Validate_PMTCacheSlotAlloc();
    Cunit_Testsuite_Validate_SearchInPMTCache();
    CU_basic_run_tests();
#endif /* #if 1 */
}

