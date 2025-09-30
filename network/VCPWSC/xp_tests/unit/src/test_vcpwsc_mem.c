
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
#include "mock_vcpwsc_mem.h"

#define VCPWSC_MEM_POOL_NAME "VCPWSC_MEM"

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("SYSTEMUTIL_CTX_ContextCreate", &NPM_SYSTEMUTIL_CTX_ContextCreate);
            np_mock_by_name("MEMMAN_API_FreeStaticP", &NPM_MEMMAN_API_FreeStaticP);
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
            np_unmock_by_name("SYSTEMUTIL_CTX_ContextCreate");
            np_unmock_by_name("MEMMAN_API_FreeStaticP");
            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_CreateSysUtilContext_CheckforNULLSysUtilContext(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = SYSTEMUTIL_STATUS_NULL_POINTER;
    npf_status = NPF_API_returnAlways("SYSTEMUTIL_CTX_ContextCreate",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateSysUtilContext();
    NP_ASSERT_EQUAL(npf_status,SYSTEMUTIL_STATUS_NULL_POINTER);
}

static void test_VCPWSC_CreateSysUtilContext_CheckforValidSysUtilContext(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = SYSTEM_STATUS_OK;
    npf_status = NPF_API_returnAlways("SYSTEMUTIL_CTX_ContextCreate",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateSysUtilContext();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_OK);
}

static void test_VCPWSC_CreateSysUtilContext_CheckforInValidSysUtilContext(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;

    return_value = SYSTEM_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("SYSTEMUTIL_CTX_ContextCreate",
                                      &return_value,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_CreateSysUtilContext();
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_NOT_OK);
}

static void test_VCPWSC_MemPoolFreeMemory_CheckforNullfreemempool(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;

    return_value = SYSTEMUTIL_STATUS_NULL_POINTER;
    npf_status = NPF_API_returnAlways("MEMMAN_API_FreeStaticP",
                                       &return_value,
                                       sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_MemPoolFreeMemory(NULL);
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_NOT_OK);
}

static void test_VCPWSC_MemPoolFreeMemory_Checkforinvalidfreemempool(void)
{
    NPF_STATUS               npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_NOT_OK;
    void *vcpwsc_alloc_ptr;
    return_value = SYSTEM_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("MEMMAN_API_FreeStaticP",
                                    &return_value,
                                    sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = VCPWSC_MemPoolFreeMemory(&vcpwsc_alloc_ptr);
    NP_ASSERT_EQUAL(npf_status,SYSTEM_STATUS_NOT_OK);
}

