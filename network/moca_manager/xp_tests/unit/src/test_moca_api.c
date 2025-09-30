/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Novaprova
*  Task/Module Name  : moca_manager: moca api.c
*  File Name         : test_moca_api.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       : NP test cases for moca_api.c
*

******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* Intermodule includes */
#include "moca_api.h"
#include "xmoca.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"
#include "mock_moca_api.h"

/*******************************************************************************
 *  Function Name : set_up
 *  Description   : this function Assiciate runtime mocks
 ******************************************************************************/
    UBYTE Dummymalloc[500];

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("MOCA_TaskInit", &NPM_MOCA_TaskInit);
        np_mock_by_name("MOCA_GetMocaDefaultConfig", &NPM_MOCA_GetMocaDefaultConfig);
        np_mock_by_name("MOCA_ValidateConfigParams", &NPM_MOCA_ValidateConfigParams);
        np_mock_by_name("MOCA_XMoCAInit", &NPM_MOCA_XMoCAInit);
        np_mock_by_name("MOCA_WriteFIFO", &NPM_MOCA_WriteFIFO);
        np_mock_by_name("MOCA_UpdateEventHandlerMask", &NPM_MOCA_UpdateEventHandlerMask);
        np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);
        np_mock_by_name("MOCA_ReadConfigValues", &NPM_MOCA_ReadConfigValues);
        np_mock_by_name("MOCA_DiagnosticsGetDeviceInfo", &NPM_MOCA_DiagnosticsGetDeviceInfo);
        np_mock_by_name("MOCA_DiagnosticsGetInterfaceinfo", &NPM_MOCA_DiagnosticsGetInterfaceinfo);
        np_mock_by_name("MOCA_DiagnosticsGetNetworkInfo", &NPM_MOCA_DiagnosticsGetNetworkInfo); 
        np_mock_by_name("MOCA_RegisterEventHandler", &NPM_MOCA_RegisterEventHandler); 
        np_mock_by_name("APIPseudoMalloc", &NPM_APIPseudoMalloc); 

        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : tear_down
 *  Description   :this function Unmock the function runtime
 ******************************************************************************/


static int tear_down(void)
{
    int status = -1;
    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Unmock the function runtime */
        np_unmock_by_name("MOCA_ReadConfigValues");
        np_unmock_by_name("MOCA_XMoCAInit");
        np_unmock_by_name("MOCA_GetHelperState");
        np_unmock_by_name("MOCA_GetMocaDefaultConfig");
        np_unmock_by_name("MOCA_ValidateConfigParams");
        np_unmock_by_name("MOCA_TaskInit");
        np_unmock_by_name("MOCA_WriteFIFO");
        np_unmock_by_name("MOCA_UpdateEventHandlerMask");
        np_unmock_by_name("MOCA_DiagnosticsGetDeviceInfo");
        np_unmock_by_name("MOCA_DiagnosticsGetInterfaceinfo");
        np_unmock_by_name("MOCA_DiagnosticsGetNetworkInfo");
        np_unmock_by_name("MOCA_RegisterEventHandler");
        np_unmock_by_name("APIPseudoMalloc");
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_HelperInit_Positive
 *  Description   : positive test cases for MOCA_API_HelperInit
 ******************************************************************************/
 
static void test_MOCA_API_HelperInit_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_XMoCAInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_TaskInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_SUCCESS);
}


/*******************************************************************************
 *  Function Name : test_MOCA_API_HelperInit_HelperinitFail
 *  Description   : failure test cases for MOCA_API_HelperInit
 ******************************************************************************/
static void test_MOCA_API_HelperInit_HelperinitFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value = MOCA_STATUS_FILE_OPEN_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FILE_OPEN_FAILED);

    return_value = MOCA_STATUS_CFG_ERROR;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_CFG_ERROR);

    return_value =MOCA_STATUS_FILE_CLOSE_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FILE_CLOSE_FAILED);

    return_value =MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_XMoCAInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_INIT_FAILED);

    return_value =MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadConfigValues",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_XMoCAInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_TASK_INIT_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_TaskInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_HelperInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_FAILED);

}


/*******************************************************************************
 *  Function Name : test_MOCA_API_Activate_Positive
 *  Description   : positive test cases for MOCA_API_Activate
 ******************************************************************************/

static void test_MOCA_API_Activate_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

    return_value=MOCA_STATUS_DISABLED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=2;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}


/*******************************************************************************
 *  Function Name : test_MOCA_API_Activate_ActivateFail
 *  Description   : failure test cases for MOCA_API_Activate
 ******************************************************************************/

static void test_MOCA_API_Activate_ActivateFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_TASK_INIT_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_FAILED);

    return_value=MOCA_STATUS_DISABLED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FIFO_WRITE_FAILED);

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FIFO_WRITE_FAILED);
}


/*******************************************************************************
 *  Function Name : test_MOCA_API_Reset_Positive
 *  Description   : positive test cases for MOCA_API_Reset
 ******************************************************************************/


static void test_MOCA_API_Reset_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Reset();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_Reset_ResetFail
 *  Description   :failure test cases for MOCA_API_Reset
 ******************************************************************************/

static void test_MOCA_API_Reset_ResetFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Reset();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_Reset();
    NP_ASSERT_EQUAL(status, MOCA_STATUS_FIFO_WRITE_FAILED);

}

/*******************************************************************************
 *  Function Name : test_MOCA_API_Disable_Positive
 *  Description   : positive test cases for MOCA_API_Disable
 ******************************************************************************/

static void test_MOCA_API_Disable_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_Disable();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_Disable_DisableFail
 *  Description   : failure test cases for MOCA_API_Disable
 ******************************************************************************/

static void test_MOCA_API_Disable_DisableFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Disable();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Disable();
    NP_ASSERT_EQUAL(status, MOCA_STATUS_FIFO_WRITE_FAILED);
}


/*******************************************************************************
 *  Function Name : test_MOCA_API_GetDeviceInfo_Positive
 *  Description   : positive test cases for MOCA_API_GetDeviceInfo
 ******************************************************************************/

static void test_MOCA_API_GetDeviceInfo_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_DEVICE_INFO *devInfo;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetDeviceInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_GetDeviceInfo(&devInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetDeviceInfo_GetDeviceInfoFail
 *  Description   : failure test cases for MOCA_API_GetDeviceInfo
 ******************************************************************************/

static void test_MOCA_API_GetDeviceInfo_GetDeviceInfoFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_DEVICE_INFO *devInfo;

    return_value=MOCA_STATUS_GET_STATUS_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetDeviceInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetDeviceInfo(&devInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_STATUS_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetInterfaceInfo_Positive
 *  Description   : positive test cases for MOCA_API_GetInterfaceInfo
 ******************************************************************************/

static void test_MOCA_API_GetInterfaceInfo_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_INTERFACE_INFO *InterfaceInfo;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetInterfaceinfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetInterfaceInfo(&InterfaceInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetInterfaceInfo_GetInterfaceInfoFail
 *  Description   : negative test cases for MOCA_API_GetInterfaceInfo
 ******************************************************************************/

static void test_MOCA_API_GetInterfaceInfo_GetInterfaceInfoFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_INTERFACE_INFO *InterfaceInfo;

    return_value=MOCA_STATUS_GET_STATUS_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetInterfaceinfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetInterfaceInfo(&InterfaceInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_STATUS_FAILED);

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetInterfaceinfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetInterfaceInfo(&InterfaceInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetNetworkInfo_Positive
 *  Description   : positive test cases for MOCA_API_GetNetworkInfo
 ******************************************************************************/


static void test_MOCA_API_GetNetworkInfo_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_NETWORK_INFO *NWInfo;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetNetworkInfo(&NWInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetNetworkInfo_GetNetworkInfoFail
 *  Description   : negative test cases for MOCA_API_GetNetworkInfo
 ******************************************************************************/

static void test_MOCA_API_GetNetworkInfo_GetNetworkInfoFail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_NETWORK_INFO *NWInfo;

    return_value=MOCA_STATUS_INVALID_PARAMS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetNetworkInfo(&NWInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_INVALID_PARAMS);

    return_value=MOCA_STATUS_GET_STATUS_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetNetworkInfo(&NWInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_STATUS_FAILED);

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DiagnosticsGetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_GetNetworkInfo(&NWInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetDefaultConfig_Positive
 *  Description   : positive test cases for MOCA_API_GetDefaultConfig
 ******************************************************************************/

static void test_MOCA_API_GetDefaultConfig_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_CONFIG_PARAMS *mocaConfigParams;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaDefaultConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_GetDefaultConfig(&mocaConfigParams);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaDefaultConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_GetDefaultConfig(&mocaConfigParams);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

    return_value=MOCA_STATUS_DISABLED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaDefaultConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_GetDefaultConfig(&mocaConfigParams);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetDefaultConfig_DefaultConfigFail
 *  Description   : negative test cases for MOCA_API_GetDefaultConfig
 ******************************************************************************/

static void test_MOCA_API_GetDefaultConfig_DefaultConfigFail(void)
{
    MOCA_CONFIG_PARAMS *mocaConfigParams;
    
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaDefaultConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_GetDefaultConfig(&mocaConfigParams);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_UpdateEventHandlerMask_positive
 *  Description   : positive test cases for MOCA_API_UpdateEventHandlerMask
 ******************************************************************************/

static void test_MOCA_API_UpdateEventHandlerMask_positive(void)
{
    MOCA_HANDLE handler;
    ULONG mask;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_UpdateEventHandlerMask",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_UpdateEventHandlerMask(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_UpdateEventHandlerMask_negative
 *  Description   : negative test cases for MOCA_API_UpdateEventHandlerMask
 ******************************************************************************/

static void test_MOCA_API_UpdateEventHandlerMask_negative(void)
{
    MOCA_HANDLE handler;
    ULONG mask;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_UpdateEventHandlerMask",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_UpdateEventHandlerMask(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    
    return_value=MOCA_STATUS_TASK_INIT_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
    status=MOCA_API_UpdateEventHandlerMask(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_RegisterEventHandler_positive
 *  Description   : positive test cases for MOCA_API_RegisterEventHandler
 ******************************************************************************/

static void test_MOCA_API_RegisterEventHandler_positive(void)
{
    MOCAEventHandler handler;
    ULONG mask;
    
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_RegisterEventHandler",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_RegisterEventHandler(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_RegisterEventHandler_negative
 *  Description   : negative test cases forMOCA_API_RegisterEventHandler
 ******************************************************************************/

static void test_MOCA_API_RegisterEventHandler_negative(void)
{
    MOCAEventHandler handler;
    ULONG mask;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_RegisterEventHandler",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_API_RegisterEventHandler(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    
    return_value=MOCA_STATUS_TASK_INIT_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
    status=MOCA_API_RegisterEventHandler(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_HANDLE_INVALID);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_SetConfigParams_positive
 *  Description   : positive test cases for MOCA_API_SetConfigParams
 ******************************************************************************/

static void test_MOCA_API_SetConfigParams_positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_CONFIG_PARAMS moca_config;

    moca_config.frequency=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_status=0;
    moca_config.password_length=0;
    moca_config.bridge_status=1;

    
     
    return_value = &Dummymalloc[0];
    npf_status = NPF_API_returnAlways("APIPseudoMalloc",
                                    &return_value,
                                    4);

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ValidateConfigParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_SetConfigParams_fail
 *  Description   : negative test cases for MOCA_API_SetConfigParams
 ******************************************************************************/

static void test_MOCA_API_SetConfigParams_fail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_CONFIG_PARAMS moca_config;
    MOCA_EV_PAYLOAD mocaPayload ;

    
    moca_config.frequency=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_status=0;
    moca_config.password_length=0;
    moca_config.bridge_status=1;

    return_value = &Dummymalloc[0];
    npf_status = NPF_API_returnAlways("APIPseudoMalloc",
                                    &return_value,
                                    4);


    return_value=MOCA_STATUS_INIT_FAILED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_INIT_FAILED);


    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ValidateConfigParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ValidateConfigParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_WriteFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FIFO_WRITE_FAILED);

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value = NULL;
    npf_status = NPF_API_returnAlways("APIPseudoMalloc",
                                    &return_value,
                                    4);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ValidateConfigParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_MEMORY_UNAVAILABLE);
}

