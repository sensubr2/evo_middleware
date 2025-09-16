#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* API includes */
#include "apippm.h"
#include "apircm.h"

#include "rcm_log.h"

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_rcm_test_internal_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("RCM_TEST_SUIT", &g_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_rcm_test_internal_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
static void test_rcm_local_check_conflict_FailureCases(void)
{
    LOCATOR booked_xtv_event_loc = { {0} };
    BOOLEAN conflict_exists = FALSE;

    booked_xtv_event_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;

#if 0
    /* Pass DVB EVENT LOCATOR (instead of XTV EVENT LOCATOR), expect API failure */
    CU_ASSERT_EQUAL(RCM_API_STATUS_NOT_OK,
                    RCM_Local_CheckConflict(PPM_API_BOOKING_TYPE_REMIND,
                                            &booked_xtv_event_loc,
                                            &conflict_exists));
#endif
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo rcm_test_internal[] = {
    {"[RCM : InternalTests]  : Check conflict with invalid, boked event locator]",
     test_rcm_local_check_conflict_FailureCases},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_rcm_internal_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[RCM_Internal_Tests]", init_rcm_test_internal_suit,
        cleanup_rcm_test_internal_suit, rcm_test_internal
    };
    return &this_suit_info;
}

