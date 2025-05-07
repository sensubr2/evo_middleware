
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"

/* MHC uni test includes */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "mhc_test_internal.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

void CUNIT_Testing_Listener(
                                uint32_t            user_contex,
                                MHC_API_HANDLE_TYPE handle_type,
                                MHC_API_HANDLE      handle,
                                MHC_API_EVENT       event,
                                MHC_API_TAG         payload )
{
    MHC_TEST_UNREFERENCED_PARAMETER(user_contex);
    MHC_TEST_UNREFERENCED_PARAMETER(handle_type);
    MHC_TEST_UNREFERENCED_PARAMETER(handle);
    MHC_TEST_UNREFERENCED_PARAMETER(event);
    MHC_TEST_UNREFERENCED_PARAMETER(payload);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 1, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Client_create()
{
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_HANDLE          client_handle;
    MHC_API_STATUS          return_status;
    MHC_API_EVENT           event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Client_create");
    do
    {
        strcpy((char *)client_info.app_name, "client_1");

        client_info.listener = Test_MHC_Scenario_Listener;
        return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 1, Testcase 2
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Max_Client_Create()
{
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_STATUS          return_status;
    UBYTE                   i = 0, j = 0;
    char                    client_name[25] = "client_name_";
    MHC_API_HANDLE          client_handle[MHC_MAX_CLIENTS + 1] = {0};
    MHC_API_EVENT           event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Max_Client_Create");
    do
    {
        for (i = 0; i < MHC_MAX_CLIENTS; i++)
        {
            sprintf(client_name, "%d",i);
            strcpy((char *)client_info.app_name, client_name );
            client_info.listener = Test_MHC_Scenario_Listener;
            return_status = MHC_API_CLIENT_CreateClient(&client_info, &client_handle[i]);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            j++;
        }

        if (i != j) break;

        for(i = 0; i < j; i++)
        {
            return_status = MHC_API_CLIENT_DestroyClient(client_handle[i]);
            MHC_CUNIT_CHECK_ASSERT(return_status);

            event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                          "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
            MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
        }
    } while(false);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 1, Testcase 3
 * -----------------------------------------------------------------------
 */
void Test_MHC_Same_Client()
{
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_STATUS          return_status;
    UBYTE                   i = 0;
    MHC_API_HANDLE          client_handle[2];
    MHC_API_EVENT           event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Same_Client");
    do
    {
        for ( i = 0; i < 2; i++ )
        {
            strcpy((char *)client_info.app_name, "client_01");
            client_info.listener = Test_MHC_Scenario_Listener;
            return_status = MHC_API_CLIENT_CreateClient(
                                &client_info,
                                &client_handle[i]);
            if (0 == i) /* success on creating first client  */
            {
                CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
            }
            else if(1 == i) /* succes on creating second client on same name */
            {
                CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
            }
        }

        for ( i = 0; i < 2; i++ )
        {
	        return_status = MHC_API_CLIENT_DestroyClient(client_handle[i]);
	        MHC_CUNIT_CHECK_ASSERT(return_status);

	        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
	                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
	        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
        }
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 1, Testcase 4
 * -----------------------------------------------------------------------
 */
void Test_MHC_Client_Invalid_Handle()
{
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_STATUS          return_status;

    strcpy((char *)client_info.app_name, (char *)"client_01");
    client_info.listener = CUNIT_Testing_Listener;
    return_status = MHC_API_CLIENT_CreateClient(&client_info, NULL);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
}


/*------------------------------------------------------------------------
 *  TESTCASE: Suite 1, Testcase 5
 * -----------------------------------------------------------------------
 */
 void Test_Invalid_Appname()
{
    MHC_API_CLIENT_INFO     client_info;
    MHC_API_HANDLE          client_handle;
    MHC_API_STATUS          return_status;

    strcpy((char *)client_info.app_name,"");
    client_info.listener = CUNIT_Testing_Listener;
    return_status = MHC_API_CLIENT_CreateClient(&client_info,&client_handle);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 2, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Assign_Newlistener(void)
{
    MHC_API_HANDLE  client_handle;
    MHC_API_STATUS  return_status;

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_AssignListener(
                        client_handle,
                        CUNIT_Testing_Listener);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 2, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Unassign_Listener(void)
{
    MHC_API_HANDLE   client_handle;
    MHC_API_STATUS   return_status;

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_AssignListener(client_handle, NULL);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);

    /* Reassign it for a valid listener for cleanup purpose.*/
    return_status = MHC_API_CLIENT_AssignListener(
                        client_handle,
                        Test_MHC_Scenario_Listener);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 2, Testcase 3
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Invalid_Handle(void)
{
    MHC_API_STATUS            return_status;

    return_status = MHC_API_CLIENT_AssignListener(0, CUNIT_Testing_Listener);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 3, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Get_App_Info()
{
    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_APPLICATION_INFO    app_info;
    UBYTE                       total_app_info;

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_GetApplicationInformation (
                          client_handle,
                          1,
                          1,
                          &app_info,
                          &total_app_info );
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_OK);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 3, Testcase 2
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Get_App_Invalid_Handle()
{
    MHC_API_STATUS            return_status;
    MHC_API_APPLICATION_INFO  app_info;
    UBYTE                     total_app_info;

    return_status = MHC_API_CLIENT_GetApplicationInformation (
                          MHC_API_INVALID_HANDLE,
                          1,
                          1,
                          &app_info,
                          &total_app_info );
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 3, Testcase 3
 * -----------------------------------------------------------------------
 */
 void Test_MHC_Invalid_App_info()
{

    MHC_API_STATUS              return_status;
    MHC_API_HANDLE              client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_APPLICATION_INFO    app_info;

    MHC_Get_Client_Handle(&client_handle);
    return_status = MHC_API_CLIENT_GetApplicationInformation (
                  client_handle,
                  1,
                  1,
                  &app_info,
                  NULL );
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_PARAMETER);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 4, Testcase 1
 * -----------------------------------------------------------------------
 */
void Test_MHC_Destroy_Client()
{
    MHC_API_STATUS      return_status;
    MHC_API_HANDLE      client_handle = MHC_API_INVALID_HANDLE;
    MHC_API_EVENT       event_received;

    MHC_LOG_FN_ENTRY("Test_MHC_Destroy_Client");
    do
    {
        MHC_Get_Client_Handle(&client_handle);
        return_status = MHC_API_CLIENT_DestroyClient(client_handle);
        MHC_CUNIT_CHECK_ASSERT(return_status);

        event_received = MHC_TEST_COMMON_INTERFACE_WaitForClientEvent(1000u,
                                                                      "MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS");
        MHC_ASSERT_EQUAL(event_received, MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS);
    } while(false);
}

/*------------------------------------------------------------------------
 *  TESTCASE: Suite 4, Testcase 2
 * -----------------------------------------------------------------------
 */
void Test_MHC_Destroy_Invalid_Handle()
{
    MHC_API_STATUS      return_status;

    return_status = MHC_API_CLIENT_DestroyClient(0);
    CU_ASSERT_EQUAL(return_status, MHC_API_STATUS_INVALID_HANDLE);
}


