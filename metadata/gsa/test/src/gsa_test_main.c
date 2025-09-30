/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
 *  gsa_test_main.c
 *
 *
*/

#include <stdio.h>
#include <string.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include <stdarg.h>
#include "time.h"

#include "systemconfig.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_test_header.h"

MEMMAN_API_MemoryPoolHandle  *f_p_gsa_test_mem_pool_handle;
static sem_t f_test_sem;


uint32_t GetSeverity(uint32_t  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);

char* getMsg(uint32_t  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);

int GSA_Test_Init(void);

void *GSA_PORT_malloc(uint32_t size);
void GSA_PORT_free(void *ptr);
char* getMsg(uint32_t  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);



static void *GSA_TEST_ThreadMalloc(uint32_t size)
{
   printf("memory allocat size %d", size);
   return MEMMAN_API_AllocStaticP(f_p_gsa_test_mem_pool_handle, size);
}


/**  @brief free function passed to SYSTEMUTIL for thread destruction
 *	 @param[in] ptr
 *	 @return SYSTEM_STATUS
 */
static SYSTEM_STATUS GSA_TEST_ThreadFree(void *ptr)
{
    printf("Inside GSA_TEST_ThreadFree\n");
   return MEMMAN_API_FreeStaticP(f_p_gsa_test_mem_pool_handle, ptr);
}


/**  @brief DIAG function passed to SYSTEMUTIL for thread related messages.
 *	 @param[in] msg.
 *	 @return 0
 */
static int GSA_TEST_Thread_PrintMsg(char *msg)
{

	printf("GSETEST_Thread_PrintMsg %s\n", msg);
	return 0;

}

/**  @brief DIAG function passed to SYSTEMUTIL for thread related error messages.
*   @param[in] msg.
*   @return 0
*/
static int GSA_TEST_Thread_PrintError(char *msg)
{
    printf("GSA_TEST_Thread_PrintError %s\n", msg);
    return 0;
}

/*******************************************************************************
*
*    Function Name :
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void GSA_Debug ( uint16_t  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
    char core_log_buffer[512]={0};
    uint16_t header_length = 0;
    va_list argptr;

    sprintf(core_log_buffer,"%d %s %d %s",severity, szFilename, nLine, fun_name);
    header_length = (uint16_t) strlen(core_log_buffer);
    core_log_buffer[header_length] = ' ';

    va_start(argptr, msg);

    vsprintf(core_log_buffer + header_length + 1, msg, argptr);

    va_end(argptr);

    printf ("%s\n", core_log_buffer);

    return;
}


/*-----------------------------------------------------------------------------------------------------------------------------*/
char* getMsg(uint32_t  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...)
{
	static char core_log_buffer[512]={0};
    uint8_t header_length = 0;
    va_list argptr;

	va_start(argptr, msg);

    vsprintf(core_log_buffer + header_length + 1, msg, argptr);

    va_end(argptr);
    return core_log_buffer;

}

/*-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------*/
static GSA_BASIC_STATUS GSA_TEST_PrepareMemory(void)
{
GSA_BASIC_STATUS status = GSA_STATUS_OK;
uint32_t error = 0U;
SYSTEMCONFIG_HANDLE config_handle;
//SYSTEM_STATUS apiStatus;


/* Memory pool details */
char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
uint32_t poolNameLen = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
uint32_t poolFlags = 0U;
uint32_t systemutil_ExtraMemory = 0U;

/* Read all the values I need from the config file first... */
if (SYSTEMCONFIG_OpenFile("gsa_test.cfg", &config_handle) != SYSTEMCONFIG_STATUS_OK)
{
    status = GSA_STATUS_NOT_OK;
}
else
{
    /* --- Memory pool stuff --- */

    /* What's my memory pool? */
    if (SYSTEMCONFIG_GetStringValue(config_handle, "memory_pool", "pool_name", &poolNameLen, poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1U;
    }

    /* And do we need any memory pool flags? */
    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "pool_flags", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 2U;
    }

    /* Extra memory for systemutil thread */

    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "systemutil_extramemory", &systemutil_ExtraMemory) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1024U;
    }

    /* --- Close up... --- */
    /* We're done here - Close up the file */
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
    {
        status = GSA_STATUS_NOT_OK;
    }

    if (status != GSA_STATUS_OK)
    {
        if (error != 0U)
        {
        }
        status = GSA_STATUS_NOT_OK;
    }
}

if (status != GSA_STATUS_OK)
{
}
else
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;


    memman_status = MEMMAN_API_MemoryPoolCreateP(&f_p_gsa_test_mem_pool_handle,
                                                 poolName,
                                                 poolFlags,
                                                 NULL,
                                                 systemutil_ExtraMemory,
                                                 (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                 0U);

    if ((memman_status != MEMMAN_API_STATUS_OK) &&
        (memman_status != MEMMAN_API_STATUS_POOL_EXISTS))
    {
        status = GSA_STATUS_NOT_OK;
    }
    else
    {

    }
}
return status;
}

/*--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------*/

int GSA_Test_Init(void)
{
return 0;
}

/*--------------------------------------------------------------------------------------------------------------------------------------*/

static void * GSA_mainTestThread(void * args)
{

	CU_pSuite pSuite[5] = {NULL,NULL,NULL,NULL,NULL};
	int f_RunNumber = 0;

    printf("Inside GSA_mainTestThread\n");

	if (CUE_SUCCESS != CU_initialize_registry())
	{
	    return NULL;
	}

	for(f_RunNumber = 0; f_RunNumber < 1;f_RunNumber++)
	{
	    printf("Going to run the test for %d time\n",f_RunNumber+1);

        pSuite[0] = CU_add_suite("Parameter Bag Suite", GSA_Test_Init, NULL);
	    if (NULL == pSuite[0])
	    {
	        CU_cleanup_registry();
	        return NULL;
	    }
#if 1
        if (NULL == CU_add_test(pSuite[0], "1.1 GSA_Test_ParaBagCreateDestroy", Test_GSA_PARAMMGR_ParameterBagCreateDestroy))
	    {
	        CU_cleanup_registry();
	        return NULL;
	    }



        if (NULL == CU_add_test(pSuite[0], "1.2 GSA_Test_Paramgr_MAX_Param_Create", Test_GSA_PARAMMGR_MAX_ParameterBagCreate))
        {
            CU_cleanup_registry();
            return NULL;
        }

#if 0
        if (NULL == CU_add_test(pSuite[0], "1.3 GSA_Test_Free_and_allot_parambag", Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBag))
        {
        	CU_cleanup_registry();
        	return NULL;
        }
#endif


        if (NULL == CU_add_test(pSuite[0], "1.4 GSA_Test_Invalid_paramBagCreateDestroy", Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroy))
        {
        	CU_cleanup_registry();
        	return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.5 GSA_Test_SetGet_Parameters", Test_GSA_PARAMMGR_ParameterBagSetGetParameters))
        {
        CU_cleanup_registry();
        return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.6 GSA_Test_SetOverwriteGet_Parameters", Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParameters))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.7 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.8 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.9 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_DVR", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_DVR))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.10 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_SI", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_multiple_SI))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.11 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_wrong_source", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_wrong_source))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.12 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_all_sources", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocator_Count_Criteria_all_sources))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[0], "1.13 Test_GSA_PARAMMGR_RequetInvalidParam", Test_GSA_PARAMMGR_RequetInvalidParam))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.14 Test_GSA_PARAMMGR_RequetInvalidParam_TYPE", Test_GSA_PARAMMGR_RequetInvalidParam_TYPE))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.15 Test_GSA_PARAMMGR_PARAM_TYPE_ORDER_CHANGE", Test_GSA_PARAMMGR_PARAM_TYPE_ORDER_CHANGE))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.16 Test_GSA_PARAMMGR_Request_Ivalid_Source", Test_GSA_PARAMMGR_Request_Ivalid_Source))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[0], "1.17 Test_GSA_PARAMMGR_Request_Two_Source", Test_GSA_PARAMMGR_Request_Two_Source))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[0], "1.18 Test_GSA_PARAMMGR_New_Filter_param", Test_GSA_PARAMMGR_New_Filter_param))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.19 Test_GSA_PARAMMGR_New_Filter_param_ADult_Flag", Test_GSA_PARAMMGR_New_Filter_param_ADult_Flag))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[0], "1.20 Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int", Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.21 Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int_req", Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_int_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.22 Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str", Test_GSA_PARAMMGR_Request_same_type_same_source_same_value_str))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.23 Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req", Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_str_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.24 Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre", Test_GSA_PARAMMGR_Request_same_type_same_source_diff_value_aggre))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.25 Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_str", Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_str))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.26 Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_int_req", Test_GSA_PARAMMGR_Request_same_type_diff_sources_diff_value_int_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.27 Test_GSA_PARAMMGR_Request_same_type_diff_source_diff_value_aggre", Test_GSA_PARAMMGR_Request_same_type_diff_source_diff_value_aggre))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.28 Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str", Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.29 Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_int_req", Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_int_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.30 Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre", Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.31 Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_str", Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_str))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.32 Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_int_req", Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_same_value_int_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.33 Test_GSA_PARAMMGR_Request_same_type_diff_two_source_diff_value_aggre", Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.34 Test_GSA_PARAMMGR_Request_same_type_diff_2_source_diff_value_aggre", Test_GSA_PARAMMGR_Request_same_type_diff_2_source_diff_value_aggre))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.35 Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_ID", Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_ID))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.36 Test_GSA_PARAMMGR_ParameterBagSetGetJumpString", Test_GSA_PARAMMGR_ParameterBagSetGetJumpString))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.37 Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode", Test_GSA_PARAMMGR_ParameterBagSetGetCarouselMode))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.38 Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex", Test_GSA_PARAMMGR_ParameterBagSetGetSkipIndex))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.39 Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType", Test_GSA_PARAMMGR_ParameterBagSetGetRecommendationType))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[0], "1.40 Test_GSA_PARAMMGR_ParameterBagSetGetAudioOrSubtitle", Test_GSA_PARAMMGR_ParameterBagSetGetAudioOrSubtitle))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.41 Test_GSA_PARAMMGR_ParameterBagSetGet_WindowSize", Test_GSA_PARAMMGR_ParameterBagSetGet_WindowSize))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[0], "1.42 Test_GSA_PARAMMGR_ParameterBagSetGetContentIdentifier", Test_GSA_PARAMMGR_ParameterBagSetGetContentIdentifier))
        {
          CU_cleanup_registry();
          return NULL;
        }

/* For Code Coverage*/
        if (NULL == CU_add_test(pSuite[0], "1.43 Test_GSA_PARAMMGR_Request_same_type_same_sources_diff_value_int_req_with_plain_string", Test_GSA_PARAMMGR_Request_same_type_same_sources_diff_value_int_req_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.44 Test_GSA_PARAMMGR_Request_same_type_diff_2_source_same_value_aggre_with_plain_string", Test_GSA_PARAMMGR_Request_same_type_diff_2_source_same_value_aggre_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.45 Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str_with_plain_string", Test_GSA_PARAMMGR_Request_same_type_diff_two_sources_diff_value_str_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.46 Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre_with_plain_string", Test_GSA_PARAMMGR_Request_same_type_diff_two_source_same_value_aggre_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.47 Test_GSA_PARAMMGR_DRM_Search_Criteria_Flag", Test_GSA_PARAMMGR_DRM_Search_Criteria_Flag))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.48 Test_GSA_PARAMMGR_ParameterBagSet_VOD_Asset_locator", Test_GSA_PARAMMGR_ParameterBagSet_VOD_Asset_locator))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[0], "1.49 Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys", Test_GSA_PARAMMGR_ParameterBagSetGetClassifiction_Keys))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.50 Test_GSA_PARAMMGR_ParameterBagSetGetPDL_VOD_ASSET", Test_GSA_PARAMMGR_ParameterBagSetGetPDL_VOD_ASSET))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.51 Test_GSA_PARAMMGR_Request_SetGetMultipleTimes", Test_GSA_PARAMMGR_Request_SetGetMultipleTimes))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.52 Test_GSA_PARAMMGR_ParameterBagSetGetServiceIDList", Test_GSA_PARAMMGR_ParameterBagSetGetServiceIDList))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.53 Test_GSA_PARAMMGR_ParameterBagSetGetStringList", Test_GSA_PARAMMGR_ParameterBagSetGetStringList))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[0], "1.54 Test_GSA_PARAMMGR_ParameterBagSetGetUserWishlist", Test_GSA_PARAMMGR_ParameterBagSetGetUserWishlist))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif


        pSuite[1] = CU_add_suite("Search   Suite", GSA_Test_Init, NULL);
        if (NULL == pSuite[1])
        {
            CU_cleanup_registry();
            return NULL;
        }
#if 1

       if (NULL == CU_add_test(pSuite[1], "2.1 GSA_Test_GSA_API_SearchStart_Normal_GetResults", GSA_Test_GSA_API_SearchStart_Normal_GetResults))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[1], "2.2 GSA_Test_GSA_API_SearchStart_Multiple_Plugins", GSA_Test_GSA_API_SearchStart_Multiple_Plugins))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.3 GSA_Test_Search_Start_Stop_Normal", GSA_Test_Search_Start_Stop_Normal))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.4 GSA_Test_GSA_API_Retreave_Next_Previous", GSA_Test_GSA_API_Retreave_Next_Previous))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.5 GSA_Test_GSA_API_Retreave_Reset_Index_Retreave", GSA_Test_GSA_API_Retreave_Reset_Index_Retreave))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.6 GSA_Test_GSA_API_SearchStart_BeforeRegister", GSA_Test_GSA_API_SearchStart_BeforeRegister))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.7 GSA_Test_GSA_API_SearchStarh_InvalidParams", GSA_Test_GSA_API_SearchStarh_InvalidParams))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.8 GSA_Test_GSA_API_Search_No_Matching_Plugins", GSA_Test_GSA_API_Search_No_Matching_Plugins))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.9 GSA_Test_GSA_API_SearchStop_InvalidParams", GSA_Test_GSA_API_SearchStop_InvalidParams))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.10 GSA_Test_GSA_API_Search_Close_Invalid_Params", GSA_Test_GSA_API_Search_Close_Invalid_Params))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.11 GSA_Test_GSA_API_Search_Get_Result_Count_Invalid_Params", GSA_Test_GSA_API_Search_Get_Result_Count_Invalid_Params))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.12 GSA_Test_GSA_API_Search_Retreave_Results_Invalid_Params", GSA_Test_GSA_API_Search_Retreave_Results_Invalid_Params))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.13 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Thumbnail_Url", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Thumbnail_Url))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.14 GSA_Test_Search_Start_Stop_Normal_AVAILABILITY", GSA_Test_Search_Start_Stop_Normal_AVAILABILITY))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.15 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Availability", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Availability))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.16 GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut", GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.17 GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut_No_Alram_Expire", GSA_Test_GSA_API_SearchStart_Normal_GetResults_TimeOut_No_Alram_Expire))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.18 GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset", GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[1], "2.19 GSA_Test_GSA_API_SearchStart_Normal_Dlna_SI_Resultset", GSA_Test_GSA_API_SearchStart_Normal_Dlna_SI_Resultset))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.20 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Decending", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Decending))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.21 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Ascending", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Releveny_Ascending))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.22 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Decending", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Decending))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.23 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Ascending", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Source_Ascending))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.24 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.25 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin_CB", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Expand_Results_OnePlugin_CB))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.26 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Sort_name", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Sort_name))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.27 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SpecialChronological", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SpecialChronological))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.28 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Video_Format", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Video_Format))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.28 GSA_Test_GSA_API_SearchStart_Normal_Vod_library", GSA_Test_GSA_API_SearchStart_Normal_Vod_library))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.29 GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT", GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.30 GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV", GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV))
        {
          CU_cleanup_registry();
          return NULL;
        }
         if (NULL == CU_add_test(pSuite[1], "2.31 GSA_Test_GSA_API_SearchStart_PDLPluginFail", GSA_Test_GSA_API_SearchStart_PDLPluginFail))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.32 GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginFail", GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginFail))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.33 GSA_Test_GSA_API_SearchStart_TwoPlugins_OnePluginFail", GSA_Test_GSA_API_SearchStart_TwoPlugins_OnePluginFail))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.34 GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_InvalidHandle", GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_InvalidHandle))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.35 GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_SourceNull", GSA_Test_GSA_API_SearchStart_RetreiveResultSourceInfo_SourceNull))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.36 GSA_Test_GSA_API_SearchStart_MultiplePlugins_TwoPluginsFail", GSA_Test_GSA_API_SearchStart_MultiplePlugins_TwoPluginsFail))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.37 GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT", GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_PREV_NEXT_Multiple_jump))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.38 GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_Partial_Resultset_PREV_NEXT", GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_Partial_Resultset_PREV_NEXT))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.39 GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_failed_Resultset_PREV_NEXT", GSA_Test_GSA_API_SearchStart_Normal_MultiPlugins_One_plugin_failed_Resultset_PREV_NEXT))
        {
          CU_cleanup_registry();
          return NULL;
        }

/*This test is required the changes in source code . After discuss with architect, we will enable this test*/
#if 0
       if (NULL == CU_add_test(pSuite[1], "2.40 GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_JumpToEnd_NEXT", GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_JumpToEnd_NEXT))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

         if (NULL == CU_add_test(pSuite[1], "2.41 GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_ResetIndex_NEXT", GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_ResetIndex_NEXT))
            {
              CU_cleanup_registry();
              return NULL;
            }

        if (NULL == CU_add_test(pSuite[1], "2.42 GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_WithoutJumpToEndPREV", GSA_Test_GSA_API_SearchStart_Normal_TwoPlugins_Completed_Resultset_WithoutJumpToEndPREV))
            {
              CU_cleanup_registry();
              return NULL;
            }

        if (NULL == CU_add_test(pSuite[1], "2.43 GSA_Test_GSA_API_SearchStart_MultiplePlugins_Jump_to_End_prev", GSA_Test_GSA_API_SearchStart_MultiplePlugins_Jump_to_End_prev))
            {
              CU_cleanup_registry();
              return NULL;
            }

        if (NULL == CU_add_test(pSuite[1], "2.44 GSA_Test_GSA_API_SearchStart_CarouselModeON", GSA_Test_GSA_API_SearchStart_CarouselModeON))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.45 GSA_Test_GSA_API_SearchStart_CarouselModeOFF", GSA_Test_GSA_API_SearchStart_CarouselModeOFF))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.46 GSA_Test_GSA_API_SearchStart_CarouselModeON_Multiplugin", GSA_Test_GSA_API_SearchStart_CarouselModeON_Multiplugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.47 GSA_Test_GSA_API_SearchStart_NoCarouselMode_Multiplugin", GSA_Test_GSA_API_SearchStart_NoCarouselMode_Multiplugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.48 GSA_Test_GSA_API_SearchStart_CharJump_Multiplugin", GSA_Test_GSA_API_SearchStart_CharJump_Multiplugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.49 GSA_Test_GSA_API_SearchStart_prev_next_retrieval", GSA_Test_GSA_API_SearchStart_prev_next_retrieval))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.50 GSA_Test_GSA_API_SearchStart_Skip_Count", GSA_Test_GSA_API_SearchStart_Skip_Count))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.51 GSA_Test_GSA_API_SearchStart_Skip_Count_CarouselON", GSA_Test_GSA_API_SearchStart_Skip_Count_CarouselON))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.52 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.53 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default_NEW", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Default_NEW))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.54 GSA_Test_Search_Start_Close_Normal_Offline", GSA_Test_Search_Start_Close_Normal_Offline))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.55 GSA_Test_Search_Start_Close_Normal_Offline_stop", GSA_Test_Search_Start_Close_Normal_Offline_stop))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.56 GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource", GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.57 GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_Supported", GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_Supported))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.58 GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_NotSupported_ServerConfig", GSA_Test_GSA_API_SearchStart_ThreePlugins_1_plugin_NotSupported_ServerConfig))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.59 GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_Home_Network", GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_Home_Network))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.60 GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_New_callback", GSA_Test_GSA_API_SearchStart_ThreePlugins_DLNA_New_callback))
        {
          CU_cleanup_registry();
          return NULL;
        }

#if 1
        if (NULL == CU_add_test(pSuite[1], "2.61 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_Stop", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_Stop))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.62 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.63 GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin", GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.64 GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_Stop", GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_Stop))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[1], "2.65 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_retreive_Stop_multiple_plugin", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_offline_search_retreive_Stop_multiple_plugin))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[1], "2.66 GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_UNknown_complete", GSA_Test_Search_Start_Close_Normal_Offline_Retrieve_One_Plugin_UNknown_complete))
        {
          CU_cleanup_registry();
          return NULL;
        }

/* Code coverage */
        if (NULL == CU_add_test(pSuite[1], "2.67 GSA_Test_Search_Start_Close_FailureNotReady", GSA_Test_Search_Start_Close_FailureNotReady))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.68 GSA_Test_Search_Start_Close_FailureOutOfMemory", GSA_Test_Search_Start_Close_FailureOutOfMemory))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.69 GSA_Test_Search_Start_Close_FailureOutOfResource", GSA_Test_Search_Start_Close_FailureOutOfResource))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.70 GSA_Test_Search_Start_Close_FailureInvalidParam", GSA_Test_Search_Start_Close_FailureInvalidParam))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.71 GSA_Test_Search_Start_Close_FailureInvalidParam_All", GSA_Test_Search_Start_Close_FailureInvalidParam_All))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

         if (NULL == CU_add_test(pSuite[1], "2.72 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_with_plain_string", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        /*This is to cover various DLAN result sets in destroy result elememt in search */
        if (NULL == CU_add_test(pSuite[1], "2.73 GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_for_Multiple_DLNA_ResultElem_Type", GSA_Test_GSA_API_SearchStart_Normal_Dlna_Resultset_for_Multiple_DLNA_ResultElem_Type))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.74 GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource_with_Aggregation_done_by_gsa", GSA_Test_GSA_API_SearchStart_ThreePlugins_2plugin_SameSource_with_Aggregation_done_by_gsa))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.75 GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginWentOffline_WhileRetrieval", GSA_Test_GSA_API_SearchStart_MultiplePlugins_OnePluginWentOffline_WhileRetrieval))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.76 GSA_Test_GSA_API_SearchStart_ThreePlugins_1plugin_not_validated_offline_with_Aggregation_done_by_gsa", GSA_Test_GSA_API_SearchStart_ThreePlugins_1plugin_not_validated_offline_with_Aggregation_done_by_gsa))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.77 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_LogicalChNumber", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_LogicalChNumber))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.78 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_PopularityRating", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_PopularityRating))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.79 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_ExhibitionTime", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_ExhibitionTime))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.80 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Downloadendtime", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_Downloadendtime))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.81 GSA_Test_GSA_API_SearchStart_Two_Plugins_With_Source_Order_Capability_Not_Supported", GSA_Test_GSA_API_SearchStart_Two_Plugins_With_Source_Order_Capability_Not_Supported))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.82 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetTwoSearchTargetList", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetTwoSearchTargetList))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.83 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneSearchTargetList", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneSearchTargetList))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.84 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneInvalidSearchTargetList", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_SetOneInvalidSearchTargetList))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.85 GSA_Test_GSA_API_SearchStart_Two_plugins_samesource_with_different_search_source", GSA_Test_GSA_API_SearchStart_Two_plugins_samesource_with_different_search_source))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.86 GSA_Test_GSA_API_SearchStart_Three_Plugins_With_Skip_Count_Supported", GSA_Test_GSA_API_SearchStart_Three_Plugins_With_Skip_Count_Supported))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.87 GSA_Test_GSA_API_SearchStart_Single_Plugin_Sort_Recorded_Duration", GSA_Test_GSA_API_SearchStart_Single_Plugin_Sort_Recorded_Duration))
        {
          CU_cleanup_registry();
          return NULL;
        }
        if (NULL == CU_add_test(pSuite[1], "2.88 GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SeriesFirst", GSA_Test_GSA_API_SearchStart_Multiple_Plugins_Sort_SeriesFirst))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.89 GSA_Test_GSA_API_SearchStart_Normal_GetResults_Two_Plugins_TimeOutSuccess", GSA_Test_GSA_API_SearchStart_Normal_GetResults_Two_Plugins_TimeOutSuccess))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif
#if 1
#if 1
        if (NULL == CU_add_test(pSuite[1], "2.90 GSA_Test_GSA_API_SearchStart_Fail", GSA_Test_GSA_API_SearchStart_Fail))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.91 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Skip_Count", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Skip_Count))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.92 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1Failure", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1Failure))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.93 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbFailure", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbFailure))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.94 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbTimeout", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin1CbTimeout))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.95 GSA_Test_GSA_API_SearchStart_Async_Retrieval_MultiPlugin", GSA_Test_GSA_API_SearchStart_Async_Retrieval_MultiPlugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.96 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2Failure", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2Failure))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif
        if (NULL == CU_add_test(pSuite[1], "2.97 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbFailure", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbFailure))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.98 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbTimeout", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin2CbTimeout))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[1], "2.99 GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin3_Skip_Supported", GSA_Test_GSA_API_SearchStart_Async_Retrieval_Plugin3_Skip_Supported))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

/* Auto complete test cases
Total test :18 */


        pSuite[2] = CU_add_suite("Auto-complete search   Suite", GSA_Test_Init, NULL);
        if (NULL == pSuite[2])
        {
            CU_cleanup_registry();
            return NULL;
        }
#if 1

        if (NULL == CU_add_test(pSuite[2], "3.1 GSA_Test_GSA_API_AutoComplete_Create_Destroy_Session",
    		GSA_Test_GSA_API_AutoComplete_Create_Destroy_Session))
        {
         	CU_cleanup_registry();
         	return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.2 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults",
        	GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults))
        {
         	CU_cleanup_registry();
         	return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.3 GSA_Test_GSA_API_AutoCompleteCreateSession_InvalidSource",
        	GSA_Test_GSA_API_AutoCompleteCreateSession_InvalidSource))
        {
          	 CU_cleanup_registry();
         	 return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.4 GSA_Test_GSA_API_AutoCompleteStop_Normal",
        	GSA_Test_GSA_API_AutoCompleteStop_Normal))
        {
           CU_cleanup_registry();
           return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.5 GSA_Test_GSA_API_AutoCompleteStart_Normal_System String",
        				GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString))
        {
        	 	CU_cleanup_registry();
        		 return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.6 GSA_Test_GSA_API_AutoCompleteStart_Stop_Start", GSA_Test_GSA_API_AutoCompleteStart_Stop_Start))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.7 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar",
        				 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.8 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar_not_req",
        				 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_NextChar_not_req))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.9 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.10 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.11 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_TimeOut_All_Plugin",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_TimeOut_All_Plugin))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.12 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_OnePlugin_TimeOut",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_OnePlugin_TimeOut))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.13 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_No_Plugin_TimeOut",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_Complete_No_Plugin_TimeOut))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.14 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete_with_next_char",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SystemString_Multiple_Plugins_Complete_with_next_char))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.15 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SearchInOnePlugIn_TimerExpiredAndResultsNotifiedASameTime",
                             GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_SearchInOnePlugIn_TimerExpiredAndResultsNotifiedASameTime))
        {
          CU_cleanup_registry();
          return NULL;
        }
#if 0
        if (NULL == CU_add_test(pSuite[2], "3.16 GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session",
                             GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

        if (NULL == CU_add_test(pSuite[2], "3.17 GSA_Test_GSA_API_AutoCompleteStart_InvalidString",
                                                        GSA_Test_GSA_API_AutoCompleteStart_InvalidString))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.18 GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle",
                                                        GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle))
        {
          CU_cleanup_registry();
          return NULL;
        }


        if (NULL == CU_add_test(pSuite[2], "3.19 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_All",
                                                        GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_All))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.20 GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_One_failed",
                                                        GSA_Test_GSA_API_AutoCompleteStart_Normal_GetResults_Multiple_plugins_STOP_One_failed))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.21 GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session_Parambag_Destroyed_before_destroy_session",
                                                        GSA_Test_GSA_API_AutoComplete_Repeated_Create_Destroy_Session_Parambag_Destroyed_before_destroy_session))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.22 GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle_with_plain_string",
                                                        GSA_Test_GSA_API_AutoCompleteStart_Multiple_plugins_GetParamBaghandle_with_plain_string))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.23 GSA_Test_GSA_API_AutoCompleteStart_Normal_Two_plugins_Repeated_For_5_Times_SystemString",
                                                        GSA_Test_GSA_API_AutoCompleteStart_Normal_Two_plugins_Repeated_For_5_Times_SystemString))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[2], "3.24 GSA_Test_GSA_API_AC_Start_Normal_GetResults_Multiple_plugins_Complete_Less_Results_OnePlugin_TimeOut",
                             GSA_Test_GSA_API_AC_Start_Normal_GetResults_Multiple_plugins_Complete_Less_Results_OnePlugin_TimeOut))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

/* Query test cases
TOTAL: 7*/
#if 1
        pSuite[3] = CU_add_suite("Query Param   Suite", GSA_Test_Init, NULL);
        if (NULL == pSuite[3])
        {
            CU_cleanup_registry();
            return NULL;
        }
#if 1

        if (NULL == CU_add_test(pSuite[3], "4.1 GSA_Test_Query_Normal_Start_Retrieve_Integers",GSA_Test_Query_Normal_Start_Retrieve_Integers ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.2 GSA_Test_Query_Normal_Start_Retrieve_System_String",GSA_Test_Query_Normal_Start_Retrieve_System_String ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.3 GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins",GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.4 GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins",GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins ))
        {
            CU_cleanup_registry();
            return NULL;
        }


        if (NULL == CU_add_test(pSuite[3], "4.5 GSA_Test_Query_Normal_Start_Retrieve_Integers_Nb_Param",GSA_Test_Query_Normal_Start_Retrieve_System_String_Multiple_plugins ))
        {
            CU_cleanup_registry();
            return NULL;
        }


        if (NULL == CU_add_test(pSuite[3], "4.6 GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_Nb_Param",GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_Nb_Param ))
        {
            CU_cleanup_registry();
            return NULL;
        }
#if 0
        if (NULL == CU_add_test(pSuite[3], "4.7 GSA_Test_Query_Normal_Repeated_Start_Close",GSA_Test_Query_Normal_Repeated_Start_Close ))
        {
            CU_cleanup_registry();
            return NULL;
        }
#endif

        if (NULL == CU_add_test(pSuite[3], "4.8 GSA_Test_Query_Normal_Start_Retrieve_Integer_More_Plugins_WithSameData",GSA_Test_Query_Normal_Start_Retrieve_Integer_More_Plugins_WithSameData ))
        {
            CU_cleanup_registry();
            return NULL;
        }

         if (NULL == CU_add_test(pSuite[3], "4.9 GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_one_plugin_fail",GSA_Test_Query_Normal_Start_Retrieve_Integer_Multiple_plugins_one_plugin_fail ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.10 GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromOnePlugins",GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromOnePlugins ))
        {
            CU_cleanup_registry();
            return NULL;
        }

          if (NULL == CU_add_test(pSuite[3], "4.11 GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromMultiplePlugins",GSA_Test_Query_Normal_Start_Retrieve_Integer_FailedFromMultiplePlugins ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.12 GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateData",GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateData ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.13 GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateDataWith_Diff_SortKey",GSA_Test_Query_Normal_Start_Retrieve_IntegersForAggregateDataWith_Diff_SortKey ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.14 GSA_Test_Query_Normal_Start_Retrieve_Integers_for_Descending_Sorting_Order",GSA_Test_Query_Normal_Start_Retrieve_Integers_for_Descending_Sorting_Order ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[3], "4.15 GSA_Test_Query_Normal_Start_fail",GSA_Test_Query_Normal_Start_fail ))
        {
            CU_cleanup_registry();
            return NULL;
        }
#endif
#endif


#if 1
        pSuite[4] = CU_add_suite("Parameter Bag Suite Ex And Query Param   Suite", GSA_Test_Init, NULL);
        if (NULL == pSuite[4])
        {
            CU_cleanup_registry();
            return NULL;
        }


        if (NULL == CU_add_test(pSuite[4], "5.1 GSA_Test_ParaBagCreateDestroyEx", Test_GSA_PARAMMGR_ParameterBagCreateDestroyEx))
        {
            CU_cleanup_registry();
            return NULL;
        }

#if 0
        if (NULL == CU_add_test(pSuite[4], "5.2 GSA_Test_Paramgr_MAX_Param_CreateEx", Test_GSA_PARAMMGR_MAX_ParameterBagCreateEx))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.3 GSA_Test_Free_and_allot_parambagEx", Test_GSA_PARAMMGR_MAX_FreeAndAllotParameterBagEx))
        {
            CU_cleanup_registry();
            return NULL;
        }
#endif
        if (NULL == CU_add_test(pSuite[4], "5.4 GSA_Test_Invalid_paramBagCreateDestroyEx", Test_GSA_PARAMMGR_INVALID_ParameterBagCreateDestroyEx))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.5 GSA_Test_SetGet_ParametersEx", Test_GSA_PARAMMGR_ParameterBagSetGetParametersEx))
        {
        CU_cleanup_registry();
        return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.6 GSA_Test_SetOverwriteGet_ParametersEx", Test_GSA_PARAMMGR_ParameterBagSetOverwriteGetParametersEx))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.7 Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx", Test_GSA_PARAMMGR_ParameterBagSetGetChannelLocatorEx))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.8 GSA_Test_Query_Normal_Start_Retrieve_IntegersEx",GSA_Test_Query_Normal_Start_Retrieve_IntegersEx ))
        {
            CU_cleanup_registry();
            return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.9 GSA_Test_Search_Start_Stop_NormalEx", GSA_Test_Search_Start_Stop_NormalEx))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.10 GSA_Test_GSA_API_SearchStart_Multiple_PluginsEx", GSA_Test_GSA_API_SearchStart_Multiple_PluginsEx))
        {
          CU_cleanup_registry();
          return NULL;
        }

        if (NULL == CU_add_test(pSuite[4], "5.11 GSA_Test_GSA_API_SearchStart_Normal_Dlna_ResultsetEx", GSA_Test_GSA_API_SearchStart_Normal_Dlna_ResultsetEx))
        {
          CU_cleanup_registry();
          return NULL;
        }
#endif

        /* Run all tests using the CUnit Automated interface */

           printf("Start CU_automated_run_tests\n");
           CU_automated_run_tests();
           printf("Start CU_list_tests_to_file\n");
           (void) CU_list_tests_to_file();
           printf("Start CU_list_stats_to_file\n");
           (void) CU_list_stats_to_file();
           printf("Start CU_cleanup_registry\n");
	       CU_cleanup_registry();
           printf("End CU_cleanup_registry\n");
	}
    (void)sem_post(&f_test_sem);

     printf("End GSA_mainTestThread\n");
return 0;
}

/*---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------*/
int main(int argc, char **argv)
 {
	 SYSTEM_STATUS status;
	 uint32_t mainexit_value;
	 uint32_t * p_mainexit_value = &mainexit_value;
	 SYSTEMUTIL_THR_Thread_t  GSA_TEST_MAIN_THREAD = SYSTEMUTIL_THR_INITIALIZER;
	 static SYSTEMUTIL_CTX_Context ctx;
     GSA_BASIC_STATUS gsa_status;
     int sem_value = -1;

	 argv = argv;
	 argc = argc;
#if 0
     {
        void test_code ( void );
        test_code();
     }
#endif
	 status = MEMMAN_Init();
     if(MEMMAN_API_STATUS_OK != status)
     {
        printf("main:-> MEMMAN_Init failed\n");
     }
	 gsa_status =  GSA_TEST_PrepareMemory();
     if(GSA_STATUS_OK != gsa_status)
     {
        printf("main->GSA_TEST_PrepareMemory failed\n");
     }
     (void) sem_init(&f_test_sem, 0, 0U);

	 /* ============================================================================================================= */
		/* The following section initialises and runs a thread using SYSTEMUTIL.  */

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        printf("main-> SYSTEMUTIL_THR_Init failed\n");
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetProcessName("gsa_test_process",16U))
    {
        printf("main->SYSTEMUTIL_THR_SetProcessNamefailed\n");
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&ctx,
                                                                  GSA_TEST_ThreadMalloc,
                                                                  GSA_TEST_ThreadFree,
                                                                  GSA_TEST_Thread_PrintMsg,
                                                                  GSA_TEST_Thread_PrintError))
    {
        printf("main->SYSTEMUTIL_CTX_ContextCreate failed\n");
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&GSA_TEST_MAIN_THREAD, "gsa_test.cfg", "GSA_MAIN_THREAD"))
    {
        printf("main->SYSTEMUTIL_THR_InitThreadParamFromConfigFile\n");
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(&GSA_TEST_MAIN_THREAD, SYSTEMUTIL_THR_STATE_JOINABLE))
    {
        printf("main->SYSTEMUTIL_THR_SetDetachState failed\n");
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(&GSA_TEST_MAIN_THREAD, "GSA_TEST_MAIN_THREAD", GSA_mainTestThread, NULL, ctx))
    {
        printf("main->SYSTEMUTIL_THR_Create failed\n");
    }
    else
    {
        status = GSA_STATUS_OK;
    }

    if (status == GSA_STATUS_OK)
    {
        sem_value = sem_wait(&f_test_sem);
        if(0 == sem_value)
        {
            (void) SYSTEMUTIL_THR_Join(&GSA_TEST_MAIN_THREAD, (void **) &p_mainexit_value);
        }

        (void) sem_destroy(&f_test_sem);
        (void)SYSTEMUTIL_CTX_ContextDestroy(ctx);

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
        {
            printf("SYSTEMUTIL_THR_Term failed\n");
        }
        (void)MEMMAN_API_MemoryPoolDestroyP(f_p_gsa_test_mem_pool_handle);
    }

    else
    {
        printf("GSA_MAIN_THREAD create error");
    }

    return 0;
 	}
