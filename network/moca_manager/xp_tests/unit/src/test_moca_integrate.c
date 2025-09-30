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
*  Task/Module Name  : moca_manager
*  File Name         : test_moca_integrate.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       : NP test cases for moca_manager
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
#include "mock_moca_integrate.h"


UBYTE Dummymalloc[500];

/*******************************************************************************
 *  Function Name : test_MOCA_API_Activate_integrate
 *  Description   :integration test cases for MOCA_API_Activate
 ******************************************************************************/

static void test_MOCA_API_Activate_integrate(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    
    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);

    return_value=MOCA_STATUS_TASK_INIT_SUCCESS;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    status=MOCA_API_Activate();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_SetConfigParams_integrate
 *  Description   :integration test cases for MOCA_API_SetConfigParams
 ******************************************************************************/


static void test_MOCA_API_SetConfigParams_integrate(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    MOCA_CONFIG_PARAMS moca_config;

    np_mock_by_name("APIPseudoMalloc", &NPM_APIPseudoMalloc); 
    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);
    np_mock_by_name("MOCA_IsValidChannelFrequency", &NPM_MOCA_IsValidChannelFrequency);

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
//Supporting for Band F, As this is generic code.
    return_value=TRUE;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_IsValidChannelFrequency",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status= MOCA_API_SetConfigParams(&moca_config);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("APIPseudoMalloc");
    np_unmock_by_name("MOCA_GetHelperState");
    np_unmock_by_name("MOCA_IsValidChannelFrequency");
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_Reset_integrate
 *  Description   :integration test cases for MOCA_API_Reset
 ******************************************************************************/

static void test_MOCA_API_Reset_integrate(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Reset();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("MOCA_GetHelperState");
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_Disable_integrate
 *  Description   :integration test cases for MOCA_API_Disable
 ******************************************************************************/

static void test_MOCA_API_Disable_integrate(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);

    return_value=MOCA_STATUS_ACTIVATED;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_API_Disable();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

    np_unmock_by_name("MOCA_GetHelperState");
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetDeviceInfo_integrate
 *  Description   :integration test cases for MOCA_API_GetDeviceInfo_integrate
 ******************************************************************************/

static void test_MOCA_API_GetDeviceInfo_integrate(void)
{
    MOCA_DEVICE_INFO devInfo;
    MOCA_STATUS status;

    status=MOCA_API_GetDeviceInfo(&devInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetInterfaceInfo
 *  Description   :integration test cases for MOCA_API_GetInterfaceInfo
 ******************************************************************************/

static void test_MOCA_API_GetInterfaceInfo_integrate(void)
{
    MOCA_INTERFACE_INFO InterfaceInfo;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    uint32_t supportedFunctions;
    np_mock_by_name("xmoca_managed_get_caps", &NPM_xmoca_managed_get_caps);
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_managed_get_caps",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    supportedFunctions=1;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_managed_get_caps",
                        2,
                        &supportedFunctions,
                        sizeof(supportedFunctions));
    
    status=MOCA_API_GetInterfaceInfo(&InterfaceInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("xmoca_managed_get_caps");
}

/*******************************************************************************
 *  Function Name : test_MOCA_API_GetNetworkInfo
 *  Description   :integration test cases for MOCA_API_GetNetworkInfo
 ******************************************************************************/

static void test_MOCA_API_GetNetworkInfo(void)
{
    MOCA_NETWORK_INFO NWInfo;
    MOCA_STATUS status;

    status=MOCA_API_GetNetworkInfo(&NWInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_XMoCAInit_integrate
 *  Description   :integration test cases for MOCA_XMoCAInit
 ******************************************************************************/

static void test_MOCA_XMoCAInit_integrate(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;

    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);
    np_mock_by_name("MOCA_Intialize",&NPM_MOCA_Intialize);
    np_mock_by_name("MOCA_GetCapabilities",&NPM_MOCA_GetCapabilities);
    np_mock_by_name("IsMoCAInitAllowed",&NPM_IsMoCAInitAllowed);
    np_mock_by_name("MocaMainEventInit",&NPM_MocaMainEventInit);
    
    return_value =MOCA_STATUS_CFG_READ_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetCapabilities",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =TRUE;
    npf_status = NPF_API_returnAlways(
                                      "IsMoCAInitAllowed",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MocaMainEventInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_FIFO_CREATE_FAILED);
}


/*******************************************************************************
 *  Function Name : test_IsMoCAInitAllowed_static
 *  Description   : positive test cases for IsMoCAInitAllowed_static
 ******************************************************************************/

static void test_IsMoCAInitAllowed_static(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    uint32_t    version;
    MOCA_CONFIGURATION  moca_config;
    XMoCACapsEx  moca_capabilities;
    XMoCACapsV1 moca_capsV1;
    np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);
    np_mock_by_name("MOCA_Intialize", &NPM_MOCA_Intialize);
    np_mock_by_name("xmoca_get_caps_ex_versions", &NPM_xmoca_get_caps_ex_versions);
    np_mock_by_name("xmoca_get_caps_ex", &NPM_xmoca_get_caps_ex);
    np_mock_by_name("AddMocaFifoFDs", &NPM_AddMocaFifoFDs);
    np_mock_by_name("MocaMainEventInit", &NPM_MocaMainEventInit);
    np_mock_by_name("MOCA_GetMocaConfig", &NPM_MOCA_GetMocaConfig);

    return_value =MOCA_STATUS_CFG_READ_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
        return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex_versions",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    version=1;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex_versions",
                        2,
                        &version,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_capsV1.basicFeatures=0X22f6;
    moca_capabilities.capability=&moca_capsV1;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex",
                        2,
                        &moca_capabilities,
                        sizeof(uint32_t));

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(version,1);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_HW_NOT_SUPPORTED);

    return_value =MOCA_STATUS_CFG_READ_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
        return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex_versions",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    version=2;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex_versions",
                        2,
                        &version,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_capsV1.basicFeatures=0X22f6;
    moca_capabilities.capability=&moca_capsV1;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex",
                        2,
                        &moca_capabilities,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_config.xmoca_config.isPreferredNC = MOCA_CONFIG_UNDEFINED;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetMocaConfig",
                        1,
                        &moca_config,
                        sizeof(uint32_t));

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_HW_NOT_SUPPORTED);

    
    return_value =MOCA_STATUS_CFG_READ_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
        return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex_versions",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    version=2;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex_versions",
                        2,
                        &version,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_capsV1.basicFeatures=0x3f6;
    moca_capabilities.capability=&moca_capsV1;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex",
                        2,
                        &moca_capabilities,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_config.xmoca_config.isPreferredNC = 1;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetMocaConfig",
                        1,
                        &moca_config,
                        sizeof(uint32_t));

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_HW_NOT_SUPPORTED);

    return_value =MOCA_STATUS_CFG_READ_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
        return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex_versions",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    version=2;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex_versions",
                        2,
                        &version,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_capsV1.basicFeatures=0x2f6;
    moca_capabilities.capability=&moca_capsV1;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex",
                        2,
                        &moca_capabilities,
                        sizeof(uint32_t));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_config.xmoca_config.isPreferredNC = 1;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetMocaConfig",
                        1,
                        &moca_config,
                        sizeof(uint32_t));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_HW_NOT_SUPPORTED);
}

