
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "semaphore.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"

/* MHC unit test incldues */
#include "mhc_test_internal.h"
#include "mhc_mock_internal.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

static MHC_API_HANDLE g_client_handle;

void MHC_Set_Client_Handle(MHC_API_HANDLE client_handle)
{
    g_client_handle = client_handle;
}
void MHC_Get_Client_Handle(MHC_API_HANDLE *client_handle)
{
    *client_handle = g_client_handle;
}

int suitecommon_init_func(void)
{
    MHC_API_CLIENT_INFO client_info;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;

    strcpy((char *)client_info.app_name, CUNIT_MHC_CLIENT_NAME);
    client_info.listener = Test_MHC_Scenario_Listener;
    return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);
    MHC_Set_Client_Handle(client_handle);
    return 0;
}

int suitecommon_cleanup_func(void)
{
    int            retval = -1;
    MHC_API_STATUS return_status;
    MHC_API_HANDLE client_handle;
    MHC_API_EVENT  event_received;

    MHC_LOG_FN_ENTRY("suitecommon_cleanup_func");

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_DestroyClient(client_handle);
    if (MHC_API_STATUS_OK == return_status)
    {
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS != event_received)
        {
            MHC_LOG_ERROR(("Failed waiting for client destroy event"));
        }
        else
        {
           retval = 0;
        }
    }
    else
    {
        MHC_LOG_ERROR(("Failed to destroy client. Status = 0x%08X", return_status));
    }

    return retval;
}

int suite_dummy_init_func()
{
    return 0;
}

int suite_dummy_cleanup_func()
{
    return 0;
}
int suite2_init_func(void)
{
    return (suitecommon_init_func());
}

int suite2_cleanup_func(void)
{
    return (suitecommon_cleanup_func());
}

int suite3_init_func(void)
{
    return (suitecommon_init_func());
}

int suite3_cleanup_func(void)
{
    return (suitecommon_cleanup_func());
}

int suite4_init_func(void)
{
    return (suitecommon_init_func());
}

int suite4_cleanup_func(void)
{
    return 0;
}

int suite5_init_func(void)
{
    return (suitecommon_init_func());
}

int suite5_cleanup_func(void)
{
    return (suitecommon_cleanup_func());
}

int suite6_init_func(void)
{
    return (suite_client_session_init_func());
}

int suite6_cleanup_func(void)
{
    return (suite_client_session_cleanup_func());
}


int suite7_init_func(void)
{
    return (suite_client_session_init_func());
}

int suite7_cleanup_func(void)
{
    MHC_API_STATUS           return_status;
    MHC_API_STATUS           final_ret_status=0;
    MHC_API_HANDLE           client_handle;
    MHC_API_EVENT            event_received;
    /* Dnt destroy in cleanup as it is done in
     * Test_MHC_Session_Suspend_Destroyed_Session testcase*/

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_DestroyClient(client_handle);

    if (MHC_API_STATUS_OK !=  return_status)
    {
        final_ret_status = -1;
    }
    else
    {
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS != event_received)
        {
            final_ret_status = -1;
        }
        CoreDebug("cleanup 12 done:client:ret:%x %x %x",return_status,client_handle,event_received);
    }
    return final_ret_status;
}

int suite8_init_func(void)
{
    return (suite_client_session_init_func());
}

int suite8_cleanup_func(void)
{
    return (suite_client_session_cleanup_func());
}

int suite9_init_func(void)
{
    return (suite_client_session_init_func());
}

int suite9_cleanup_func(void)
{
    MHC_API_STATUS           return_status;
    MHC_API_STATUS           final_ret_status=0;
    MHC_API_HANDLE           client_handle;
    MHC_API_EVENT            event_received;

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_DestroyClient(client_handle);

    if (MHC_API_STATUS_OK !=  return_status)
    {
        final_ret_status = -1;
    }
    else
    {
        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        if (MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS != event_received)
        {
            final_ret_status = -1;
        }
        CoreDebug("cleanup 12 done:client:ret:%x %x %x",return_status,client_handle,event_received);
    }
    return final_ret_status;
}

int suite10_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite10_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
     if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite11_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite11_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}


int suite12_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite12_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite13_init_func(void)
{
    return 0;
}

int suite13_cleanup_func(void)
{
    return 0;
}

int suite14_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite14_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite15_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite15_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}


int suite16_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite16_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}
int suite17_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite17_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite18_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite18_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite19_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite19_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}


int suite20_init_func(void)
{
      return 0;
}

int suite20_cleanup_func(void)
{
     return 0;
}

int suite21_init_func(void)
{
      return 0;
}

int suite21_cleanup_func(void)
{
     return 0;
}

int suite22_init_func(void)
{
      return 0;
}

int suite22_cleanup_func(void)
{
     return 0;
}

int suite23_init_func(void)
{
      return 0;
}

int suite23_cleanup_func(void)
{
     return 0;
}

int suite24_init_func(void)
{
      return 0;
}

int suite24_cleanup_func(void)
{
     return 0;
}
int suite25_init_func(void)
{
      return 0;
}

int suite25_cleanup_func(void)
{
     return 0;
}
int suite26_init_func(void)
{
    /* Create media connection necessary for test suite */
    MHC_MOCK_MC_SendUpdate(1, 0, 1u);

    return 0;
}

int suite26_cleanup_func(void)
{
    /* Clear up media connection details */
    MHC_MOCK_MC_SendUpdate(1, 0, 5u);

    (void)MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();

    return 0;
}
int suite27_init_func(void)
{
      return 0;
}

int suite27_cleanup_func(void)
{
     return 0;
}
int suite28_init_func(void)
{
      return 0;
}

int suite28_cleanup_func(void)
{
     return 0;
}
int suite29_init_func(void)
{
    /* Create media connection necessary for test suite */
    MHC_MOCK_MC_SendUpdate(1, 0, 1u);

    return 0;
}

int suite29_cleanup_func(void)
{
    /* Clear up media connection details */
    MHC_MOCK_MC_SendUpdate(1, 0, 5u);

    (void)MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();
    return 0;
}

int suite30_init_func(void)
{
      return 0;
}

int suite30_cleanup_func(void)
{
     return 0;
}

int suite31_init_func(void)
{
      return 0;
}

int suite31_cleanup_func(void)
{
     return 0;
}

int suite32_init_func(void)
{
      return 0;
}

int suite32_cleanup_func(void)
{
     return 0;
}

int suite33_init_func(void)
{
      return 0;
}

int suite33_cleanup_func(void)
{
     return 0;
}

int suite34_init_func(void)
{
      return 0;
}

int suite34_cleanup_func(void)
{
     return 0;
}

int suite35_init_func(void)
{
      return 0;
}

int suite35_cleanup_func(void)
{
     return 0;
}

int suite36_init_func(void)
{
      return 0;
}

int suite36_cleanup_func(void)
{
     return 0;
}

int suite37_init_func(void)
{
      return 0;
}

int suite37_cleanup_func(void)
{
     return 0;
}

int suite38_init_func(void)
{
      return 0;
}

int suite38_cleanup_func(void)
{
     return 0;
}

int suite39_init_func(void)
{
      return 0;
}

int suite39_cleanup_func(void)
{
     return 0;
}

int suite40_init_func(void)
{
      return 0;
}

int suite40_cleanup_func(void)
{
     return 0;
}

int suite41_init_func(void)
{
      return 0;
}

int suite41_cleanup_func(void)
{
     return 0;
}

int suite42_init_func(void)
{
      return 0;
}

int suite42_cleanup_func(void)
{
     return 0;
}

int suite43_init_func(void)
{
      return 0;
}

int suite43_cleanup_func(void)
{
     return 0;
}

int suite44_init_func(void)
{
      return 0;
}

int suite44_cleanup_func(void)
{
     return 0;
}

int suite45_init_func(void)
{
      return 0;
}

int suite45_cleanup_func(void)
{
     return 0;
}

int suite46_init_func(void)
{
      return 0;
}

int suite46_cleanup_func(void)
{
     return 0;
}

int suite47_init_func(void)
{
      return 0;
}

int suite47_cleanup_func(void)
{
     return 0;
}

int suite48_init_func(void)
{
      return 0;
}

int suite48_cleanup_func(void)
{
     return 0;
}

int suite49_init_func(void)
{
      return 0;
}

int suite49_cleanup_func(void)
{
     return 0;
}

/* ULive00877918 */
int suite50_init_func(void)
{
    return 0;
}

int suite50_cleanup_func(void)
{
    return 0;
}


/* ULive00877273 */
int suite51_init_func(void)
{
    MHC_API_STATUS return_status;

    return_status = MHC_Client_Session_With_ACflag(true);
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int suite51_cleanup_func(void)
{
    MHC_API_STATUS return_status;

    return_status= MHC_Client_Session_Cleanup();
    if (MHC_API_STATUS_OK == return_status)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}


int suite52_init_func(void)
{
      return 0;
}

int suite52_cleanup_func(void)
{
     return 0;
}

int suite53_init_func(void)
{
    /* Create media connection necessary for test suite */
    MHC_MOCK_MC_SendUpdate(1, 0, 1u);

    return 0;
}

int suite53_cleanup_func(void)
{
    /* Cleanup media connection created for test suite */
    MHC_MOCK_MC_SendUpdate(1, 0, 5u);

    (void)MHC_TEST_COMMON_INTERFACE_WaitForSystemEvent();

    return 0;
}

int suite54_init_func(void)
{
      return 0;
}

int suite54_cleanup_func(void)
{
     return 0;
}

int suite55_init_func(void)
{
      return 0;
}

int suite55_cleanup_func(void)
{
     return 0;
}

int suite56_init_func(void)
{
      return 0;
}

int suite56_cleanup_func(void)
{
     return 0;
}

int suite57_init_func(void)
{
      return 0;
}

int suite57_cleanup_func(void)
{
     return 0;
}

int suite58_init_func(void)
{
      return 0;
}

int suite58_cleanup_func(void)
{
     return 0;
}

int suite59_init_func(void)
{
      return 0;
}

int suite59_cleanup_func(void)
{
     return 0;
}

int suite60_init_func(void)
{
      return 0;
}

int suite60_cleanup_func(void)
{
     return 0;
}

int suite61_init_func(void)
{
      return 0;
}

int suite61_cleanup_func(void)
{
     return 0;
}

int suite62_init_func(void)
{
      return 0;
}

int suite62_cleanup_func(void)
{
     return 0;
}

int suite63_init_func(void)
{
      return 0;
}

int suite63_cleanup_func(void)
{
     return 0;
}

int suite64_init_func(void)
{
     return 0;
}

int suite64_cleanup_func(void)
{
     return 0;
}


