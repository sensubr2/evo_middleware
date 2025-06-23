#include <stdlib.h>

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
#include "Basic.h"

/* PPM */
#include "apippm.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define DUMMY_CONTENT_IDENTIDIER        "Test_Content_ID"


/*****************************************************************************
 Global Variables
 ****************************************************************************/
PPM_API_NOTIFICATION_LISTENER f_test_tms_pps_event_callback = NULL;


/*****************************************************************************
 Function definitions
 ****************************************************************************/
 
PPM_API_STATUS PPM_API_RegisterClient(const char *client_name,
                                      PPM_API_CLIENT_HANDLE *client_handle)
{
    *client_handle = 0xF00D;
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle,
                                                    PPM_API_NOTIFICATION_LISTENER ppm_listener)
{
    f_test_tms_pps_event_callback = ppm_listener;
    return PPM_API_STATUS_OK;
}

