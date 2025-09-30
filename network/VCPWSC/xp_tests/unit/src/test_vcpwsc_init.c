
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

 /*Intramodule includes */
#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"

#include "mock_vcpwsc_init.h"

/*Defines*/
#define VCPWSC_DBG(params) //printf("vcpwsc_init.c %d> ", __LINE__); printf params; printf("\n");

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            VCPWSC_Init();
            /* Assiciate runtime mocks */
            np_mock_by_name("SYSTEMUTIL_DLIST_Init", &NPM_SYSTEMUTIL_DLIST_Init);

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
            np_unmock_by_name("SYSTEMUTIL_DLIST_Init");

            status = 0;
        }
        else
        {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
        }
        return (status);
}

static void test_VCPWSC_GetInitStatus_CheckingPositiveInitStatus(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    BOOLEAN vcpwsc_init_status = TRUE;

    VCPWSC_SetInitStatus(TRUE);

    vcpwsc_init_status = VCPWSC_GetInitStatus();
    NP_ASSERT_EQUAL(vcpwsc_init_status, TRUE);
}

static void test_VCPWSC_GetInitStatus_CheckingNegetiveInitStatus(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    BOOLEAN vcpwsc_init_status = FALSE;

    VCPWSC_SetInitStatus(FALSE);

    vcpwsc_init_status = VCPWSC_GetInitStatus();
    NP_ASSERT_EQUAL(vcpwsc_init_status, FALSE);
}

