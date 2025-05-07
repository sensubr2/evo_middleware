/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : test_nw_dev_selection.c
*  Description     : 
*  Author          : 
*  Module/Component: core_4_0
*  Date            : 
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:  Varunk   $$Date: 27 oct, 2015    $
*
********************************************************************************************** */

/* ....... COMPLETE FILE HEADER, SKIPPED HERE ....... */
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <semaphore.h>
#include <string.h>

#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"

/*HDI Includes */
#include "hditype.h"

#include "device.h"
#include "xtv1_037.h"

#include "osw_ether.h"

/* API includes */
#include "apitype.h"
#include "apidev.h"
#include "apievent.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apiofs.h"

/* Intermodule includes */
#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
//#include "storage_api.h"
#include "coretask.h"

#include "coredbg.h"
#include "ip_util.h"
#include "ipevent.h"
#include "trwifidev.h"
#include "network_dev.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Include mock files */
#include "treck/code/mock_nw_dev_selection.h"

static int set_up(void)
{
    int status = -1;       /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {         /* Assiciate runtime mocks */
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
        np_mock_by_name("SetNwPreferencePriority", &NPM_SetNwPreferencePriority);
        np_mock_by_name("UpdateIPInterfaceDetailsAndSelectForConnect", &NPM_UpdateIPInterfaceDetailsAndSelectForConnect);
#endif
        status = 0;     
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }
    return (status); 
}

static int tear_down(void)
{
    int status = -1;       /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {         /* Unmock the function runtime */
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
        np_unmock_by_name("SetNwPreferencePriority");
        np_unmock_by_name("UpdateIPInterfaceDetailsAndSelectForConnect");
#endif
        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }
    return (status);
} 

#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
void test_HandleIpIfacePriorityChange_Ethernet()
{
    NW_DEV_TYPE 		dev_type = ETHERNET_DEV;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    STATUS 				status = NOT_OK;
    STATUS              returnValue;
	NW_DEV_TYPE          dev_type1;
    NPF_EXPECT_PARAM    SetNwPreferencePriority_test_result = NPF_EXPECT_PARAM_NOT_CALLED;

	/* Setup mock behaviour */
    npf_status = NPF_API_expectParamValueAlways(
                        "SetNwPreferencePriority",
                        &SetNwPreferencePriority_test_result,
                        1,
                        &dev_type,
                        sizeof(dev_type));	
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	returnValue = OK;
    npf_status = NPF_API_returnAlways(
                        "UpdateIPInterfaceDetailsAndSelectForConnect",
                        &returnValue,
                        sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
	/* call function under test */
    status = HandleIpIfacePriorityChange(&dev_type);
	
	/* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);	
    NP_ASSERT_EQUAL(SetNwPreferencePriority_test_result, NPF_EXPECT_PARAM_OK);
}

void test_HandleIpIfacePriorityChange_Wifi()
{
    NW_DEV_TYPE 		dev_type = WIFI_DEV;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    STATUS 				status = NOT_OK;
    STATUS              returnValue;
    NPF_EXPECT_PARAM    SetNwPreferencePriority_test_result = NPF_EXPECT_PARAM_NOT_CALLED; 
	
	/* Setup mock behaviour */
    npf_status = NPF_API_expectParamValueAlways(
                        "SetNwPreferencePriority",
                        &SetNwPreferencePriority_test_result,
                        1,
                        &dev_type,
                        sizeof(dev_type));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

	returnValue = OK;
    npf_status = NPF_API_returnAlways(
                        "UpdateIPInterfaceDetailsAndSelectForConnect",
                        &returnValue,
                        sizeof(uint32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);
	
    /* call function under test */ 
    status = HandleIpIfacePriorityChange(&dev_type);
	
	/* Check for all assert conditions */
    NP_ASSERT_EQUAL(status, OK);	
    NP_ASSERT_EQUAL(SetNwPreferencePriority_test_result, NPF_EXPECT_PARAM_OK);
}
#endif

