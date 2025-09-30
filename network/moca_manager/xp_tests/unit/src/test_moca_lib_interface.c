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
*  File Name         : test_moca_lib_interface.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       : NP test cases for moca_lib_interface.c
*

******************************************************************************/

#include "type.h"
#include "string.h"
#include <fcntl.h>
#include <sys/stat.h>
#include "errno.h"
#include <unistd.h>

/*CDI Include */
#include "xmoca.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_lib_interface.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include <np.h>
#include "np_mock_framework.h"
#include "mock_moca_lib_interface.h"

/*******************************************************************************
 *  Function Name : set_up
 *  Description   : this function Assiciate runtime mocks
 ******************************************************************************/

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("xmoca_initialise", &NPM_xmoca_initialise);
        np_mock_by_name("xmoca_open_event_queue", &NPM_xmoca_open_event_queue);
        np_mock_by_name("xmoca_subscribe_events", &NPM_xmoca_subscribe_events);
        np_mock_by_name("xmoca_configure", &NPM_xmoca_configure);
        np_mock_by_name("xmoca_l2me_start", &NPM_xmoca_l2me_start);
        np_mock_by_name("xmoca_get_caps_ex_versions", &NPM_xmoca_get_caps_ex_versions);
        np_mock_by_name("xmoca_get_caps_ex", &NPM_xmoca_get_caps_ex);
        np_mock_by_name("xmoca_enable", &NPM_xmoca_enable);
        np_mock_by_name("MOCA_ConfigureInterface", &NPM_MOCA_ConfigureInterface);
        np_mock_by_name("MOCA_GetMocaConfig", &NPM_MOCA_GetMocaConfig);
        np_mock_by_name("xmoca_get_status", &NPM_xmoca_get_status);
        np_mock_by_name("xmoca_get_interface_info", &NPM_xmoca_get_interface_info);
        np_mock_by_name("xmoca_get_network_info", &NPM_xmoca_get_network_info);
        np_mock_by_name("xmoca_get_node_info", &NPM_xmoca_get_node_info);
        np_mock_by_name("xmoca_managed_query", &NPM_xmoca_managed_query);
        np_mock_by_name("xmoca_managed_get_caps", &NPM_xmoca_managed_get_caps);
        np_mock_by_name("xmoca_disable", &NPM_xmoca_disable);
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
        np_unmock_by_name("xmoca_initialise");
        np_unmock_by_name("xmoca_open_event_queue");
        np_unmock_by_name("xmoca_subscribe_events");
        np_unmock_by_name("xmoca_configure");
        np_unmock_by_name("xmoca_l2me_start");
        np_unmock_by_name("xmoca_get_caps_ex_versions");
        np_unmock_by_name("xmoca_get_caps_ex");
        np_unmock_by_name("xmoca_enable");
        np_unmock_by_name("MOCA_ConfigureInterface");   
        np_unmock_by_name("MOCA_GetMocaConfig");
        np_unmock_by_name("xmoca_get_status");
        np_unmock_by_name("xmoca_get_interface_info");
        np_unmock_by_name("xmoca_get_network_info");
        np_unmock_by_name("xmoca_get_node_info");
        np_unmock_by_name("xmoca_managed_query");
        np_unmock_by_name("xmoca_managed_get_caps");
        np_unmock_by_name("xmoca_disable"); 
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
 *  Function Name : test_MOCA_Intialize_Positive
 *  Description   : positive test cases for MOCA_Intialize
 ******************************************************************************/
static void test_MOCA_Intialize_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_initialise",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_Intialize();    
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_Intialize_negative
 *  Description   : negative test cases for MOCA_Intialize
 ******************************************************************************/

static void test_MOCA_Intialize_negative(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_initialise",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_Intialize();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_XMOCA_INIT_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MocaMainEventInit_positive
 *  Description   : positive test cases for MocaMainEventInit
 ******************************************************************************/

static void test_MocaMainEventInit_positive(void)
{
    int32_t *event_queue_fd;
    uint32_t  eventMask;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;

    return_value=1;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_open_event_queue",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_subscribe_events",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MocaMainEventInit(&event_queue_fd,eventMask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK); 
    NP_ASSERT_EQUAL(event_queue_fd,1);  
}

/*******************************************************************************
 *  Function Name : test_MocaMainEventInit_negative
 *  Description   : negative test cases for MocaMainEventInit
 ******************************************************************************/

static void test_MocaMainEventInit_negative(void)
{
    int32_t  event_queue_fd;
    uint32_t  eventMask;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;

    return_value=-1;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_open_event_queue",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MocaMainEventInit(&event_queue_fd,eventMask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_QUEUE_CREATE_FAILED);    
    
    return_value=1;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_open_event_queue",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_subscribe_events",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MocaMainEventInit(&event_queue_fd,eventMask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_EVENT_SUBSCRIBE_FAILED); 

}

/*******************************************************************************
 *  Function Name : test_MOCA_GetCapabilities_null
 *  Description   : null test cases for MOCA_GetCapabilities
 ******************************************************************************/

static void test_MOCA_GetCapabilities_null(void)
{
    XMoCAIfName   ifName;
    MOCA_STATUS status;
    
    status=MOCA_GetCapabilities(ifName,NULL);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_INVALID_PARAMS);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetCapabilities_positive
 *  Description   : positive test cases for MOCA_GetCapabilities
 ******************************************************************************/

static void test_MOCA_GetCapabilities_positive(void)
{
    XMoCAIfName   ifName;
    MOCA_CAPS  mocaCaps;
    uint32_t    version;
    XMoCACapsEx moca_capabilities={0};



    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;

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

    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status, MOCA_STATUS_OK);
    NP_ASSERT_EQUAL(mocaCaps.version,1);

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

    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status, MOCA_STATUS_OK);
    NP_ASSERT_EQUAL(mocaCaps.version,2);
}


/*******************************************************************************
 *  Function Name : test_MOCA_GetCapabilities_negative
 *  Description   : negative test cases for MOCA_GetCapabilities
 ******************************************************************************/

static void test_MOCA_GetCapabilities_negative(void)
{
    XMoCAIfName   ifName;
    MOCA_CAPS  mocaCaps;
    uint32_t    version;
    XMoCACapsEx moca_capabilities={0};



    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex_versions",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_CAPS_FAILED);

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

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_CAPS_EX_FAILED);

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

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_CAPS_EX_FAILED);

    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_caps_ex",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    version=0;
    npf_status = NPF_API_setParamAlways(
                        "xmoca_get_caps_ex_versions",
                        2,
                        &version,
                        sizeof(uint32_t));
    
    status=MOCA_GetCapabilities(ifName,&mocaCaps);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_INVALID_CAPS);
}


/*******************************************************************************
 *  Function Name : test_MOCA_EnableInterface_positive
 *  Description   : positive test cases for MOCA_EnableInterface
 ******************************************************************************/

static void test_MOCA_EnableInterface_positive(void)
{
    XMoCAIfName   interface;
    XMoCAStatus moca_status;
    MOCA_STATUS status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value;

    np_mock_by_name("MOCA_GetInterfaceStatus", &NPM_MOCA_GetInterfaceStatus);
    np_mock_by_name("MOCA_NotifyAPPBridgeInitEvent", &NPM_MOCA_NotifyAPPBridgeInitEvent);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_DOWN;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_ConfigureInterface",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_NotifyAPPBridgeInitEvent",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_enable",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_EnableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("MOCA_GetInterfaceStatus");
    np_unmock_by_name("MOCA_NotifyAPPBridgeInitEvent");

}

/*******************************************************************************
 *  Function Name : test_MOCA_EnableInterface_negative
 *  Description   : negative test cases for MOCA_EnableInterface
 ******************************************************************************/

static void test_MOCA_EnableInterface_negative(void)
{
    XMoCAIfName   interface;
    XMoCAStatus moca_status;
    MOCA_STATUS status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value;

    np_mock_by_name("MOCA_GetInterfaceStatus", &NPM_MOCA_GetInterfaceStatus);
    np_mock_by_name("MOCA_NotifyAPPBridgeInitEvent", &NPM_MOCA_NotifyAPPBridgeInitEvent);

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    status=MOCA_EnableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    
    status=MOCA_EnableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    
    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_DOWN;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));


    npf_status = NPF_API_returnAlways(
                                                                        "moca_status.interfaceState",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_ConfigureInterface",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    
    status=MOCA_EnableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetMocaConfig",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_DOWN;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_ConfigureInterface",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
	
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_NotifyAPPBridgeInitEvent",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_enable",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_EnableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_ENABLE_FAILED);
    np_unmock_by_name("MOCA_GetInterfaceStatus");
    np_unmock_by_name("MOCA_NotifyAPPBridgeInitEvent");

}

/*******************************************************************************
 *  Function Name : test_MOCA_DisableInterface_positive
 *  Description   : positive test cases for MOCA_DisableInterface
 ******************************************************************************/

static void test_MOCA_DisableInterface_positive(void)
{
    XMoCAIfName   interface;
    XMoCAStatus moca_status;
    MOCA_STATUS status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value;
    
    np_mock_by_name("MOCA_GetInterfaceStatus", &NPM_MOCA_GetInterfaceStatus);
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_disable",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_DisableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("MOCA_GetInterfaceStatus");

}


/*******************************************************************************
 *  Function Name : test_MOCA_DisableInterface_negative
 *  Description   : negative test cases for MOCA_DisableInterface
 ******************************************************************************/

static void test_MOCA_DisableInterface_negative(void)
{
    XMoCAIfName   interface;
    XMoCAStatus moca_status;
    MOCA_STATUS status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value;
    
    np_mock_by_name("MOCA_GetInterfaceStatus", &NPM_MOCA_GetInterfaceStatus);
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_DisableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_DOWN;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));
    
    status=MOCA_DisableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_disable",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_DisableInterface(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_DISABLE_FAILED);
    np_unmock_by_name("MOCA_GetInterfaceStatus");

}

/*******************************************************************************
 *  Function Name : test_MOCA_L2MEReset_Positive
 *  Description   : positive test cases for MOCA_L2MEReset
 ******************************************************************************/

static void test_MOCA_L2MEReset_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    return_value=MOCA_STATUS_OK;
    MOCA_STATUS status;
    XMoCAIfName interface;


    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_l2me_start",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_L2MEReset(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}


/*******************************************************************************
 *  Function Name : test_MOCA_L2MEReset_negative
 *  Description   : negative test cases for MOCA_L2MEReset
 ******************************************************************************/

static void test_MOCA_L2MEReset_negative(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    return_value=MOCA_STATUS_NOT_OK;
    MOCA_STATUS status;
    XMoCAIfName interface;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_l2me_start",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_L2MEReset(interface);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_L2ME_RESET_COMMAND_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetInterfaceInfo_positive
 *  Description   : positive test cases for MOCA_GetInterfaceInfo
 ******************************************************************************/

static void test_MOCA_GetInterfaceInfo_positive(void)
{
    XMoCAIfName         mocaIFName;
    XMoCAInterfaceInfo  interface_info;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_OK;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_interface_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetInterfaceInfo(mocaIFName,&interface_info);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetInterfaceInfo_negative
 *  Description   : negative test cases for MOCA_GetInterfaceInfo
 ******************************************************************************/

static void test_MOCA_GetInterfaceInfo_negative(void)
{
    XMoCAIfName         mocaIFName;
    XMoCAInterfaceInfo  interface_info;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_NOT_OK;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_interface_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetInterfaceInfo(mocaIFName,&interface_info);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_INTERFACE_INFO_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetNetworkInfo_positive
 *  Description   : positive test cases for MOCA_GetNetworkInfo
 ******************************************************************************/

static void test_MOCA_GetNetworkInfo_positive(void)
{
    XMoCAIfName         mocaIFName;
    XMoCANetworkInfo   network_info;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_OK;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_network_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetNetworkInfo(mocaIFName,&network_info);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);

}


/*******************************************************************************
 *  Function Name : test_MOCA_GetNetworkInfo_negative
 *  Description   : negative test cases for MOCA_GetNetworkInfo
 ******************************************************************************/

static void test_MOCA_GetNetworkInfo_negative(void)
{
    XMoCAIfName         mocaIFName;
    XMoCANetworkInfo   network_info;

    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_NOT_OK;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_network_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetNetworkInfo(mocaIFName,&network_info);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_NETWORK_INFO_FAILED);

}

/*******************************************************************************
 *  Function Name : test_MOCA_GetNodeStats_positive
 *  Description   : positive test cases for MOCA_GetNodeStats
 ******************************************************************************/

static void test_MOCA_GetNodeStats_positive(void)
{
    XMoCAIfName  mocaIFName;
    XMoCAMacStats  node_stats;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_OK;

    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_node_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetNodeStats(mocaIFName,&node_stats);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetNodeStats_negative
 *  Description   : negative test cases for MOCA_GetNodeStats
 ******************************************************************************/

static void test_MOCA_GetNodeStats_negative(void)
{
    XMoCAIfName  mocaIFName;
    XMoCAMacStats node_stats;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_node_info",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetNodeStats(mocaIFName,&node_stats);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_NODE_STATS_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_ManagedDeviceQuery_positive
 *  Description   : positive test cases for MOCA_ManagedDeviceQuery
 ******************************************************************************/

static void test_MOCA_ManagedDeviceQuery_positive(void)
{
    XMoCAIfName  interface;
    XMoCAManagedInfo managedInfo;
    uint32_t function;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    uint32_t supportedFunctions;
    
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

    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_managed_query",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_ManagedDeviceQuery(interface,1,&managedInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_ManagedDeviceQuery_negative
 *  Description   : negative test cases for MOCA_ManagedDeviceQuery
 ******************************************************************************/

static void test_MOCA_ManagedDeviceQuery_negative(void)
{
    XMoCAIfName  interface;
    XMoCAManagedInfo managedInfo;
    uint32_t function;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    uint32_t supportedFunctions;
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_managed_get_caps",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_ManagedDeviceQuery(interface,1,&managedInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_MANAGED_GET_CAPS_FAILED);

    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_managed_get_caps",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    supportedFunctions=0;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_managed_get_caps",
                        2,
                        &supportedFunctions,
                        sizeof(supportedFunctions));

    status=MOCA_ManagedDeviceQuery(interface,1,&managedInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_MANAGED_GET_CAPS_FAILED);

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
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_managed_query",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_ManagedDeviceQuery(interface,1,&managedInfo);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_MANAGED_DEVICE_QUERY_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetInterfaceStatus_positive
 *  Description   : positive test cases for MOCA_GetInterfaceStatus
 ******************************************************************************/

static void test_MOCA_GetInterfaceStatus_positive(void)
{
    XMoCAIfName  interface;
    XMoCAStatus     moca_status;
    XMoCAStatus  xmoca_status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_status",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetInterfaceStatus(interface,&moca_status);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetInterfaceStatus_negative
 *  Description   : negative test cases for MOCA_GetInterfaceStatus
 ******************************************************************************/

static void test_MOCA_GetInterfaceStatus_negative(void)
{
    XMoCAIfName  interface;
    XMoCAStatus     moca_status;
    XMoCAStatus  xmoca_status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS return_value ;
    MOCA_STATUS status;
    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_status",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    status=MOCA_GetInterfaceStatus(interface,&moca_status);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_GET_STATUS_FAILED);
}

