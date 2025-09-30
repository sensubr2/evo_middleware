/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DAI
*  Task/Module Name    :  ATM: API
*  File Name           :  carman_scd_listener.c
*  Author              :  Abiyuth
*  Originated          :  11/11/20
*
*  Description         :  API function to get the activate, deactivate, open ADT and CMP module
*
******************************************************************************/

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include <string.h>
#include "atm_debug.h"

/* project include files */
#include "atmlib_os_wl.h"
#include "atm_internal.h"
#include "atm_debug.h"
#include "carman_common.h"
#include "carman_mgr.h"
#include "carman_scd_listener.h"
#include "atmlib_mpl_carousel.h"
#include "systemconfig.h"
#include "campman.h"
#include "campman_common.h"
#include "campman_manager.h"
#include "fusionsafec.h"
#include "systemalarm.h"

#define ENABLE_DAI_SCD_TEST_TRIGGER

#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
#include "carman_scd_test_data.h"
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/
/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
ATM_DEFINE_LOGGING_ID

#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
#define TEST_VERSION_CHANGE_TIMEOUT 65535
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/

/******************************************************************************
 *  GLOBAL VARIABLES                                                          *
 ******************************************************************************/
#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
uint8_t CMPversion = 0U;
uint8_t ADTversion = 0U;
uint8_t TPTversion = 0;
uint8_t NumberOfCampaignModules = 0U;
uint32_t Campaign_module_ver_num[CARMAN_MAX_NUM_RESOURCES];/*module name is either CMP or CMP_EXT_1 version number*/
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/

/******************************************************************************
 *  STATIC VARIABLES                                                           *
 ******************************************************************************/
#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
static SYSTEMALARM_ALARM_HANDLE test_version_update_alarm_handle;
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/

/******************************************************************************
 *  LOCAL FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
static void ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data);
#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
static void TEST_CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type);
static void TEST_CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type);
static void TEST_CMP_Version_Update(void);
static void TEST_ADT_Version_Update(void);
static void TEST_ADT_version_Update_Callback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle);
static void TEST_CMP_version_Update_Callback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle);
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/

/* ========================================================================== *
 *                           *** GLOBAL FUNCTIONS ***                          */

/* ========================================================================== */
void CARMAN_ML_HandleMessage(const ATMLIB_MSG *msg)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_HandleMessage)

    ATM_LOG_MIL_0("ENTER--->");

    return;
}
SYSTEM_STATUS CARMAN_ML_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
	ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_RunLevelRequest)
	ATMLIB_MPL_CAR_STATUS runlevel_status = ATMLIB_MPL_CAR_STATUS_OK;

    ATM_LOG_MIL_1("carman run_level_request:%d", run_level_request);
	switch(run_level_request)
	{
	case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
		break;

	case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
		break;
	default:
		break;
	}

	return runlevel_status;
}
SYSTEM_STATUS CARMAN_ML_CloseModule(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_CloseModule)
    ATM_LOG_MIL_1("module_type:%d", module_type);
    return CARMAN_STATUS_OK;
}

SYSTEM_STATUS CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ReOpenModule)

    ATM_LOG_MIL_1("module_type:%d", module_type);
#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
    TEST_CARMAN_ML_ReOpenModule(module_type);
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/
	return CARMAN_STATUS_OK;
}

SYSTEM_STATUS CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_ActivateListener)

    ATM_LOG_MIL_1("module_type:%d", module_type);
#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
    TEST_CARMAN_ML_ActivateListener(module_type);
#endif/*ENABLE_DAI_SCD_TEST_TRIGGER*/
    return CARMAN_STATUS_OK;
}

SYSTEM_STATUS CARMAN_ML_DeactivateListener(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(CARMAN_ML_DeactivateListener)

    ATM_LOG_MIL_1("module_type:%d", module_type);
    return CARMAN_STATUS_OK;
}

void StartAllCampaignModulesAfterAborting(void)
{
    ATM_DEBUG_DEFINE_FUNC(StartAllCampaignModulesAfterAborting)

    ATM_LOG_MIL_0("StartAllCampaignModulesAfterAborting: calling");

    return;
}
/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */

/************************************************************************
 * @brief Pass ADT & CMP payload to carman_mgr
 *
 * @param[in] module_type  ADT /CMP
 * @param[in] length  Length of the payload
 * @param[in] data  payload data
 *
 * @retval None
 *
 ************************************************************************/
static void ProcessModule(CARMAN_MODULE_TYPE module_type, uint32_t length, uint8_t *data)
{
	ATM_DEBUG_DEFINE_FUNC(ProcessModule)
	SYSTEM_STATUS	status;

    ATM_LOG_MIL_3("Type=%d, len=%d, data=%d", module_type, length, data);

	status = CARMAN_NewModule(module_type, length, data);
	ATM_XERR_AB_P(status, CARMAN_STATUS_OK);

	ATM_EXIT_POINT
	return;
}

#ifdef ENABLE_DAI_SCD_TEST_TRIGGER
/*=============================================================================
                                        TEST INTERFACE
===============================================================================*/
/************************************************************************
 * @brief Test call back for the ADT version update
 *
 * @param[in] handle  alarm handle
 * @param[in] user_data_handle  user data
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_ADT_version_Update_Callback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle)
{
    ATM_DEBUG_DEFINE_FUNC(TEST_ADT_version_Update_Callback)

    ATM_LOG_MIL_0("ENTER--->");
    TEST_ADT_Version_Update();

    return;
}

/************************************************************************
 * @brief Test call back for the CMP version update
 *
 * @param[in] handle  alarm handle
 * @param[in] user_data_handle  user data
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_CMP_version_Update_Callback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle)
{
    ATM_DEBUG_DEFINE_FUNC(TEST_CMP_version_Update_Callback)

    ATM_LOG_MIL_0("ENTER--->");
    TEST_CMP_Version_Update();

    return;
}

/************************************************************************
 * @brief Start timer to trigger the ADT /CMP version update call back
 *
 * @param[in] module_type  CMP /ADT
 * @param[in] timeout  version update timeout
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_start_version_update_Timer(CARMAN_MODULE_TYPE	module_type,uint32_t timeout)
{
    ATM_DEBUG_DEFINE_FUNC(TEST_start_version_update_Timer)

    SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	SYSTEMTIME_TIMEDATE new_alarm_time;
	SYSTEMALARM_ALARM_INFO alarm_info;
	SYSTEM_STATUS	status;

    status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);

	/* set alarm in MinImpressionTime sec. to update impression */
	new_alarm_time=system_time;
	status=SYSTEMTIME_AddSeconds(&new_alarm_time, timeout);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CARMAN_STATUS_ERROR);

    ATM_LOG_MIL_2("module_type:%d timeout:%d\n",module_type,timeout);

    if(module_type == CARMAN_MODULE_TYPE_ADT)
    {
        alarm_info.alarm_data.abs_info.callback = TEST_ADT_version_Update_Callback;
    }
    else if(module_type == CARMAN_MODULE_TYPE_CAMPAIGN)
    {
        alarm_info.alarm_data.abs_info.callback = TEST_CMP_version_Update_Callback;
    }
	alarm_info.alarm_data.abs_info.timeout = new_alarm_time;
	alarm_info.alarm_data.abs_info.user_data = (uint32_t)NULL;
	alarm_info.is_absolute = true;
	status = SYSTEMALARM_Set(&alarm_info, &test_version_update_alarm_handle);

    ATM_EXIT_POINT
    return;
}

/************************************************************************
 * @brief Reopen the already existing module incase of ADT version change
 *
 * @param[in] module_type  CMP /ADT
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_CARMAN_ML_ReOpenModule(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(TEST_CARMAN_ML_ReOpenModule)

    ATM_LOG_MIL_1("module_type:%d", module_type);

    if(module_type == CARMAN_MODULE_TYPE_ADT)
    {
        ProcessModule(CARMAN_MODULE_TYPE_ADT, sizeof(rawADTData_1_0), rawADTData_1_0);
    }
    else if (module_type == CARMAN_MODULE_TYPE_CAMPAIGN)
    {
        if(CMPversion == 0)
        {
            ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_1_0), rawCMPData_1_0);
        }
        else if(CMPversion == 1)
        {
            ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_2_0), rawCMPData_2_0);
        }

        TEST_start_version_update_Timer(CARMAN_MODULE_TYPE_CAMPAIGN,TEST_VERSION_CHANGE_TIMEOUT);
    }

	return;
}

/************************************************************************
 * @brief Start to process the ADT /CMP module
 *
 * @param[in] module_type  CMP /ADT
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_CARMAN_ML_ActivateListener(CARMAN_MODULE_TYPE	module_type)
{
    ATM_DEBUG_DEFINE_FUNC(TEST_CARMAN_ML_ActivateListener)
    uint32_t ADTMoudleLength = 0,ADTLength=0,TPTLength=0;
    uint8_t* ADTModuledata = NULL;
    int i = 0;
    errno_t rc;

    if(module_type == CARMAN_MODULE_TYPE_ADT)
    {
        ATM_LOG_MIL_2(" module_type:%d Length version_1 payload:%d",module_type,sizeof(rawADTData_1_0));
#ifdef TEST_ADT_TPT_MODULE_COMBINE_SUPPORT
        ADTversion = 0;
        ProcessModule(CARMAN_MODULE_TYPE_ADT, sizeof(rawADTData_1_0), rawADTData_1_0);
#else
        SYSTEM_STATUS status = CARMAN_STATUS_OK;

        MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;

        status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CARMAN, &CARMAN_MemPool);
        ATM_XERR_CHECK_RAISE((ATM_STATUS_OK == status), status, CARMAN_STATUS_ERROR);

        ADTversion = 0;
        TPTversion = 0;
        ADTLength = sizeof(rawADTData_1_0);
        TPTLength = sizeof(rawTPTData_1_0);
        ADTMoudleLength = ADTLength + TPTLength;
        ADTModuledata = (uint8_t *)MEMMAN_API_AllocStaticP(CARMAN_MemPool, ADTMoudleLength);
        if(ADTModuledata != NULL)
        {
            rc = memcpy_s(ADTModuledata,ADTMoudleLength, rawADTData_1_0, ADTLength);
            ATM_XERR_GO(rc == EOK);

            rc = memcpy_s((ADTModuledata+ADTLength),ADTMoudleLength,rawTPTData_1_0,TPTLength);
            ATM_XERR_GO(rc == EOK);
            ProcessModule(CARMAN_MODULE_TYPE_ADT,ADTMoudleLength, ADTModuledata);
        }
#endif
    }
    else if (module_type == CARMAN_MODULE_TYPE_CAMPAIGN)
    {
        ATM_LOG_MIL_2("module_type:%d Length version_1 payload:%d",module_type,sizeof(rawCMPData_1_0));
        Campaign_module_ver_num[0] = 0;
        NumberOfCampaignModules = 1;
        CMPversion = 0;
        ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_1_0), rawCMPData_1_0);
        TEST_start_version_update_Timer(CARMAN_MODULE_TYPE_ADT,TEST_VERSION_CHANGE_TIMEOUT);
    }
    ATM_EXIT_POINT

    return;
}

/************************************************************************
 * @brief Process new version of ADT module
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_ADT_Version_Update(void)
{
    ATM_DEBUG_DEFINE_FUNC(ADT_Version_Update)

    ATM_LOG_MIL_3("module_type:%d Length version_2 payload:%d ADTversion:%d",CARMAN_MODULE_TYPE_ADT,sizeof(rawADTData_2_0),ADTversion);
    (void)SYSTEMALARM_Cancel(test_version_update_alarm_handle);
    if(ADTversion == 0)
    {
        ADTversion = 1;
        ProcessModule(CARMAN_MODULE_TYPE_ADT, sizeof(rawADTData_2_0), rawADTData_2_0);
    }
    else if(ADTversion == 1)
    {
        ADTversion = 0;
        ProcessModule(CARMAN_MODULE_TYPE_ADT, sizeof(rawADTData_1_0), rawADTData_1_0);
    }
    return;
}

/************************************************************************
 * @brief Process new version of CMP module
 *
 * @retval None
 *
 ************************************************************************/
static void TEST_CMP_Version_Update(void)
{
    ATM_DEBUG_DEFINE_FUNC(CMP_Version_Update)
    ATM_LOG_MIL_3("module_type:%d Length version_2 payload:%d CMPversion:%d",CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_2_0),CMPversion);
    (void)SYSTEMALARM_Cancel(test_version_update_alarm_handle);

    if(CMPversion == 0)
    {
        CMPversion = 1;
        ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_2_0), rawCMPData_2_0);
    }
    else if(CMPversion == 1)
    {
        CMPversion = 0;
        ProcessModule(CARMAN_MODULE_TYPE_CAMPAIGN,sizeof(rawCMPData_1_0), rawCMPData_1_0);
    }
    /*For multiple version update, uncomment the below call*/
    //TEST_start_version_update_Timer(CARMAN_MODULE_TYPE_ADT,TEST_VERSION_CHANGE_TIMEOUT);
    return;
}
#endif /*ENABLE_DAI_SCD_TEST_TRIGGER*/

