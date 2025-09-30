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
*  File Name         : test_moca_mgr.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       : NP test cases for moca_mgr.c
*

******************************************************************************/

#include "type.h"
#include "string.h"
#include <fcntl.h>
#include <sys/stat.h>
#include "errno.h"
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"
#include "moca_lib_interface.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include <np.h>
#include "np_mock_framework.h"
#include "mock_moca_mgr.h"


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
            np_mock_by_name("MOCA_GetHelperState", &NPM_MOCA_GetHelperState);
            np_mock_by_name("MOCA_GetInterfaceStatus",&NPM_MOCA_GetInterfaceStatus);
            np_mock_by_name("MOCA_GetNetworkInfo",&NPM_MOCA_GetNetworkInfo);
            np_mock_by_name("MOCA_Intialize",&NPM_MOCA_Intialize);
            np_mock_by_name("MocaMainEventInit",&NPM_MocaMainEventInit);
            np_mock_by_name("MOCA_DisableInterface",&NPM_MOCA_DisableInterface);
            np_mock_by_name("MOCA_EnableInterface",&NPM_MOCA_EnableInterface);
            np_mock_by_name("MOCA_CopyEPGConfig2MOCAConfig",&NPM_MOCA_CopyEPGConfig2MOCAConfig);
            np_mock_by_name("MOCA_L2MEReset",&NPM_MOCA_L2MEReset);
            np_mock_by_name("MOCA_GetInterfaceInfo",&NPM_MOCA_GetInterfaceInfo);
            np_mock_by_name("MOCA_ManagedDeviceQuery",&NPM_MOCA_ManagedDeviceQuery);
            np_mock_by_name("MOCA_GetNodeStats",&NPM_MOCA_GetNodeStats);
	        np_mock_by_name("MOCA_GetCapabilities",&NPM_MOCA_GetCapabilities);
	        np_mock_by_name("MOCA_GetMocaConfig",&NPM_MOCA_GetMocaConfig);
    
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
            np_unmock_by_name("MOCA_GetInterfaceStatus");       
            np_unmock_by_name("MOCA_GetNetworkInfo");
            np_unmock_by_name("MOCA_GetHelperState");
            np_unmock_by_name("MOCA_Intialize");
            np_unmock_by_name("MOCA_GetCapabilities");
            np_unmock_by_name("MocaMainEventInit");
            np_unmock_by_name("MOCA_DisableInterface");
            np_unmock_by_name("MOCA_EnableInterface");
            np_unmock_by_name("MOCA_CopyEPGConfig2MOCAConfig");
            np_unmock_by_name("MOCA_L2MEReset");
            np_unmock_by_name("MOCA_ManagedDeviceQuery");
            np_unmock_by_name("MOCA_GetInterfaceInfo");
            np_unmock_by_name("MOCA_GetNodeStats");
			np_unmock_by_name("MOCA_GetMocaConfig");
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
 *  Function Name : test_MOCA_ChnlFrequency2CurFrequency_validation
 *  Description   : validation test cases for MOCA_ChnlFrequency2CurFrequency
 ******************************************************************************/

static void test_MOCA_ChnlFrequency2CurFrequency_validation(void)
{
     NPF_STATUS     npf_status = NPF_STATUS_OK;
    uint32_t currentFrequency=XMOCA_CHANNEL_FREQUENCY_525MHZ;

    npf_status=MOCA_ChnlFrequency2CurFrequency(currentFrequency);
    NP_ASSERT_EQUAL(npf_status,525);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_550MHZ);
    NP_ASSERT_EQUAL(npf_status,550);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_575MHZ);
    NP_ASSERT_EQUAL(npf_status,575);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_600MHZ);
    NP_ASSERT_EQUAL(npf_status,600);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_625MHZ);
    NP_ASSERT_EQUAL(npf_status,625);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_675MHZ);
    NP_ASSERT_EQUAL(npf_status,675);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_700MHZ);
    NP_ASSERT_EQUAL(npf_status,700);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_725MHZ);
    NP_ASSERT_EQUAL(npf_status,725);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_750MHZ);
    NP_ASSERT_EQUAL(npf_status,750);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_800MHZ);
    NP_ASSERT_EQUAL(npf_status,800);

    npf_status=MOCA_ChnlFrequency2CurFrequency(XMOCA_CHANNEL_FREQUENCY_825MHZ);
    NP_ASSERT_EQUAL(npf_status,825);
   }

/*******************************************************************************
 *  Function Name : test_MOCA_CurFrequency2ChnlFrequency_validation
 *  Description   : validation test cases for MOCA_CurFrequency2ChnlFrequency
 ******************************************************************************/

static void test_MOCA_CurFrequency2ChnlFrequency_validation(void)
{
     NPF_STATUS     npf_status = NPF_STATUS_OK;

    npf_status=MOCA_CurFrequency2ChnlFrequency(525);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_525MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(550);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_550MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(575);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_575MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(600);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_600MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(625);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_625MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(675);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_675MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(700);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_700MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(725);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_725MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(750);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_750MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(800);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_800MHZ);

    npf_status=MOCA_CurFrequency2ChnlFrequency(825);
    NP_ASSERT_EQUAL(npf_status,XMOCA_CHANNEL_FREQUENCY_825MHZ);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetDeviceInfo_null
 *  Description   : null test cases for MOCA_DiagnosticsGetDeviceInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetDeviceInfo_null(void)
{
 NPF_STATUS     npf_status = NPF_STATUS_OK;
 MOCA_DEVICE_INFO *dev_info=NULL;
npf_status =MOCA_DiagnosticsGetDeviceInfo(dev_info);
NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_INVALID_PARAMS);

}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetDeviceInfo
 *  Description   : positive test cases for MOCA_DiagnosticsGetDeviceInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetDeviceInfo_positive(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_DEVICE_INFO dev_info;
    XMoCAStatus mocaStatus;
    MOCA_CONFIGURATION mocaConfig;
    MOCA_STATUS status;

    np_mock_by_name("MOCA_ChnlFrequency2CurFrequency",&NPM_MOCA_ChnlFrequency2CurFrequency);

        
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value = 575;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ChnlFrequency2CurFrequency",
                                      &return_value,
                                      sizeof(uint32_t));
    

    npf_status =MOCA_DiagnosticsGetDeviceInfo(&dev_info);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    NP_ASSERT_EQUAL(dev_info.lof,575);
    np_unmock_by_name("MOCA_ChnlFrequency2CurFrequency");

}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetDeviceInfo_negative
 *  Description   : negative test cases for MOCA_DiagnosticsGetDeviceInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetDeviceInfo_negative(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_DEVICE_INFO *dev_info;
     MOCA_DEVICE_INFO devinf;
    XMoCAStatus mocaStatus;
    MOCA_CONFIGURATION mocaConfig;
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
 
    npf_status =MOCA_DiagnosticsGetDeviceInfo(&dev_info);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_GET_STATUS_FAILED);
    

}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetInterfaceinfo_null
 *  Description   : null test cases for MOCA_DiagnosticsGetInterfaceinfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetInterfaceinfo_null(void)
{
   NPF_STATUS   npf_status = NPF_STATUS_OK;
   MOCA_INTERFACE_INFO *moca_interface =NULL;
   npf_status = MOCA_DiagnosticsGetInterfaceinfo(moca_interface);
   NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_INVALID_PARAMS);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetNetworkInfo_null
 *  Description   : null test cases for MOCA_DiagnosticsGetNetworkInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetNetworkInfo_null(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_NETWORK_INFO *networkStats=NULL;
    npf_status = MOCA_DiagnosticsGetNetworkInfo(networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_INVALID_PARAMS);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetNetworkInfo_Negative
 *  Description   : Negative test cases for MOCA_DiagnosticsGetNetworkInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetNetworkInfo_Negative(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_NETWORK_INFO *networkStats;
    

    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    

    npf_status = MOCA_DiagnosticsGetNetworkInfo(&networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_GET_STATUS_FAILED);
    

}

/*******************************************************************************
 *  Function Name : test_CloseMocaFifoFDs_Fail
 *  Description   : Fail test cases for CloseMocaFifoFDs
 ******************************************************************************/

static void test_CloseMocaFifoFDs_Fail(void)
{
     NPF_STATUS npf_status = NPF_STATUS_OK;
     int32_t moca_read_fifo_fd;
     int32_t moca_write_fifo_fd;
     npf_status = CloseMocaFifoFDs(MOCA_INVALID_HANDLE, moca_write_fifo_fd);
     NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_XMoCAInit_positive
 *  Description   : positive test cases for MOCA_XMoCAInit
 ******************************************************************************/

static void test_MOCA_XMoCAInit_positive(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    np_mock_by_name("AddMocaFifoFDs",&NPM_AddMocaFifoFDs);
	np_mock_by_name("MOCA_GetCapabilities",&NPM_MOCA_GetCapabilities);
    np_mock_by_name("IsMoCAInitAllowed",&NPM_IsMoCAInitAllowed);

    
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

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "AddMocaFifoFDs",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    np_unmock_by_name("AddMocaFifoFDs");
	np_unmock_by_name("IsMoCAInitAllowed");

}

/*******************************************************************************
 *  Function Name : test_MOCA_XMoCAInit_Negative
 *  Description   : Negative test cases for MOCA_XMoCAInit
 ******************************************************************************/

static void test_MOCA_XMoCAInit_Negative(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_NETWORK_INFO *networkStats;
    np_mock_by_name("AddMocaFifoFDs",&NPM_AddMocaFifoFDs);
    np_mock_by_name("MOCA_GetCapabilities",&NPM_MOCA_GetCapabilities);
	np_mock_by_name("IsMoCAInitAllowed",&NPM_IsMoCAInitAllowed);


    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    

    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value =MOCA_STATUS_CFG_READ_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value =MOCA_STATUS_CFG_READ_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetHelperState",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_Intialize",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetCapabilities",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value =MOCA_STATUS_CFG_READ_OK;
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

    return_value =FALSE;
    npf_status = NPF_API_returnAlways(
                                      "IsMoCAInitAllowed",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_HW_NOT_SUPPORTED);

    return_value =MOCA_STATUS_CFG_READ_OK;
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
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MocaMainEventInit",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value =MOCA_STATUS_CFG_READ_OK;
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

    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "AddMocaFifoFDs",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    npf_status = MOCA_XMoCAInit();
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
    np_unmock_by_name("AddMocaFifoFDs");
    np_unmock_by_name("IsMoCAInitAllowed");

}

/*******************************************************************************
 *  Function Name : test_MOCA_SetConfigParams_positive
 *  Description   : positive test cases for MOCA_SetConfigParams
 ******************************************************************************/

static void test_MOCA_SetConfigParams_positive(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    XMoCAStatus  moca_status;
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_CopyEPGConfig2MOCAConfig",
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
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "AddMocaFifoFDs",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_SetConfigParams(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);

    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_CopyEPGConfig2MOCAConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_SEARCHING;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_SetConfigParams(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_SetConfigParams_negative
 *  Description   : negative test cases for MOCA_SetConfigParams
 ******************************************************************************/

static void test_MOCA_SetConfigParams_negative(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    XMoCAStatus  moca_status;
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_CopyEPGConfig2MOCAConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_SetConfigParams(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_CFG_ERROR);

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_CopyEPGConfig2MOCAConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_SEARCHING;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_SetConfigParams(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_CopyEPGConfig2MOCAConfig",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "MOCA_GetInterfaceStatus",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_SEARCHING;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_SetConfigParams(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_Activate_positive
 *  Description   : positive test cases for MOCA_Activate_positive
 ******************************************************************************/

static void test_MOCA_Activate_positive(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;

	
    printf("novaprova entering   \n\n\n");
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_Activate(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_Activate_negative
 *  Description   : negative test cases for MOCA_Activate
 ******************************************************************************/

static void test_MOCA_Activate_negative(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
	
    printf("novaprova entering   \n\n\n");
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_Activate(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_ACTIVATE_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_EnableMoca_positive
 *  Description   : positive test cases for MOCA_EnableMoca
 ******************************************************************************/

static void test_MOCA_EnableMoca_positive(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_EnableMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}


/*******************************************************************************
 *  Function Name : test_MOCA_EnableMoca_negative
 *  Description   : negative test cases for MOCA_EnableMoca
 ******************************************************************************/

static void test_MOCA_EnableMoca_negative(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_EnableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_EnableMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DisableMoca_positive
 *  Description   : positive test cases for MOCA_DisableMoca
 ******************************************************************************/

static void test_MOCA_DisableMoca_positive(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DisableMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DisableMoca_negative
 *  Description   : negative test cases for MOCA_DisableMoca
 ******************************************************************************/

static void test_MOCA_DisableMoca_negative(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_DisableInterface",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status =MOCA_DisableMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_ResetMoca_positive
 *  Description   : positive test cases for MOCA_ResetMoca
 ******************************************************************************/

static void test_MOCA_ResetMoca_positive(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    return_value =MOCA_STATUS_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_L2MEReset",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status =MOCA_ResetMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_ResetMoca_negative
 *  Description   : negative test cases for MOCA_ResetMoca
 ******************************************************************************/

static void test_MOCA_ResetMoca_negative(void)
{
    void *payload;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    
    
    return_value =MOCA_STATUS_NOT_OK ;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_L2MEReset",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status =MOCA_ResetMoca(&payload);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetNetworkInfo_positive
 *  Description   : positive test cases for MOCA_DiagnosticsGetNetworkInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetNetworkInfo_positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_OK;
    XMoCAStatus moca_status;
    MOCA_NETWORK_INFO networkStats;
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DiagnosticsGetNetworkInfo(&networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetNetworkInfo_negative
 *  Description   : negative test cases for MOCA_DiagnosticsGetNetworkInfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetNetworkInfo_negative(void)
{
    NPF_STATUS npf_status = NPF_STATUS_OK;
    XMoCAStatus moca_status;
    MOCA_NETWORK_INFO networkStats;
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DiagnosticsGetNetworkInfo(&networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_GET_STATUS_FAILED);

    return_value = MOCA_STATUS_OK;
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

    npf_status = MOCA_DiagnosticsGetNetworkInfo(&networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetNetworkInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DiagnosticsGetNetworkInfo(&networkStats);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
    
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetInterfaceinfo_positive
 *  Description   : positive test cases for MOCA_DiagnosticsGetInterfaceinfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetInterfaceinfo_positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_OK;
    XMoCAStatus moca_status;
    MOCA_INTERFACE_INFO moca_interface;
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
    
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ManagedDeviceQuery",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetNodeStats",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DiagnosticsGetInterfaceinfo(&moca_interface);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    
}

/*******************************************************************************
 *  Function Name : test_MOCA_DiagnosticsGetInterfaceinfo_negative
 *  Description   : negative test cases for MOCA_DiagnosticsGetInterfaceinfo
 ******************************************************************************/

static void test_MOCA_DiagnosticsGetInterfaceinfo_negative(void)
{
    NPF_STATUS npf_status = NPF_STATUS_OK;
    XMoCAStatus moca_status;
    MOCA_INTERFACE_INFO moca_interface;
    SYSTEM_STATUS  return_value;
    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    npf_status = MOCA_DiagnosticsGetInterfaceinfo(&moca_interface);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_GET_STATUS_FAILED);


    
    return_value = MOCA_STATUS_OK;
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

    
    npf_status = MOCA_DiagnosticsGetInterfaceinfo(&moca_interface);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceStatus",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_status.interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    moca_status.isNC=0;
    moca_status.failedAdmissions=1;
    moca_status.currentFrequency=550;
        
    npf_status = NPF_API_setParamAlways(
                        "MOCA_GetInterfaceStatus",
                        2,
                        &moca_status,
                        sizeof(XMoCAStatus));

    return_value = MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetInterfaceInfo",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    
    return_value = MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ManagedDeviceQuery",
                                      &return_value,
                                      sizeof(MOCA_STATUS));


    npf_status = MOCA_DiagnosticsGetInterfaceinfo(&moca_interface);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
    
}

/*******************************************************************************
 *  Function Name : test_AddMocaFifoFDs_static
 *  Description   : negative test cases for AddMocaFifoFDs_static
 ******************************************************************************/

static void test_AddMocaFifoFDs_static(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
	np_mock_by_name("IsMoCAInitAllowed",&NPM_IsMoCAInitAllowed);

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
    np_unmock_by_name("IsMoCAInitAllowed");

}


