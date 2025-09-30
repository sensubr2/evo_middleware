
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"

#include "mock_vcpwsc_task.h"

#define VCPWSC_DBG(params);

#define VCPWSC_DBG(params) //printf("vcpwsc_mem.c %d> ", __LINE__); printf params; printf("\n");
#define VCPWSC_MEM_POOL_NAME "VCPWSC_MEM"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("SYSTEMITC_API_Init", &NPM_SYSTEMITC_API_Init);
            np_mock_by_name("SYSTEMITC_API_CreateEventQueue", &NPM_SYSTEMITC_API_CreateEventQueue);
            np_mock_by_name("SYSTEMITC_API_Term", &NPM_SYSTEMITC_API_Term);
            np_mock_by_name("SYSTEMITC_API_PostEvent", &NPM_SYSTEMITC_API_PostEvent);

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
    int status = -1;
    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            /* Unmock the function runtime */
            np_unmock_by_name("SYSTEMITC_API_Init");
            np_unmock_by_name("SYSTEMITC_API_CreateEventQueue");
            np_unmock_by_name("SYSTEMITC_API_Term");
            np_unmock_by_name("SYSTEMITC_API_PostEvent");

            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_CreateQueue_CheckforNULLCreateQueue(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = NULL;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Init",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Term",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateQueue();
    NP_ASSERT_EQUAL(npf_status,NULL);
}

static void test_VCPWSC_CreateQueueCheckforValidCreateQueue(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = SYSTEM_STATUS_OK;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Init",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("SYSTEMITC_API_CreateEventQueue",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Term",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateQueue();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_OK);
}

static void test_VCPWSC_CreateQueueCheckforInValidCreateQueue(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = SYSTEM_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Init",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("SYSTEMITC_API_CreateEventQueue",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways("SYSTEMITC_API_Term",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateQueue();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_NOT_OK);
}

static void test_VCPWSC_PostEvent_CheckforNULLmsg(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg = {0};

    return_value = SYSTEMITC_ERR_PARAMETER;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_PostEvent",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_PostEvent(&msg);
    NP_ASSERT_EQUAL(npf_status,SYSTEMITC_ERR_PARAMETER);
}

static void test_VCPWSC_PostEvent_CheckforValidPostEvent(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;

    SYSTEM_STATUS return_value = SYSTEMITC_NOT_OK;
    PL_VCPWSC_TASK_MSG msg ={0};

    return_value = SYSTEMITC_OK;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_PostEvent",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_PostEvent(&msg);
    NP_ASSERT_EQUAL(npf_status,SYSTEMITC_OK);
}

static void test_VCPWSC_PostEvent_CheckforInValidPostEvent(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEMITC_OK;
    PL_VCPWSC_TASK_MSG msg ={0};

    return_value = SYSTEMITC_NOT_OK;
    npf_status = NPF_API_returnAlways("SYSTEMITC_API_PostEvent",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_PostEvent(&msg);
    NP_ASSERT_EQUAL(npf_status,SYSTEMITC_NOT_OK);
}