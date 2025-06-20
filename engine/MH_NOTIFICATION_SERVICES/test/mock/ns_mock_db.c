
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV include */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"

#include "apidev.h"

#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#if 0
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* MSP includes */
#include "mspif.h"
#endif /* 0 */

/*LPS*/
#include "lpsapi_util.h"
/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "corestubs.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
//#include "dlna.h"
//#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
//#include "clientdef.h"
#ifdef FEATURE_ENABLE_HEP_SUPPORT
#include "appevent.h"
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

#include "xtvcontrol.h"
#include "pluggabledevice.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "cmc_util.h"

/* For Logger */
#include "applog.h"

#include "db_client_api.h"
#include "dp_api.h"
#include "service_api.h"

DBC_CallbackFunction f_test_tms_schedulelist_update_callback = NULL;
DBC_CallbackFunction f_test_tms_pf_update_callback = NULL;

SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    if (client_info && client_info->callback)
    {
        f_test_tms_schedulelist_update_callback = client_info->callback;
        f_test_tms_pf_update_callback = client_info->callback;
        *client_handle = DP_API_INVALID_HANDLE;
    }

    return return_status;
}

SYSTEM_STATUS DBC_DeRegisterClient (
                        DBC_CLIENT_HANDLE client_handle)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    if(client_handle == DP_API_INVALID_HANDLE)
    {
        return_status = DP_API_STATUS_OK;
    }

    return return_status;
}

SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle,
                                                  DBC_IBSI_INFO *ibsi_info)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle, DBC_INFO *dbc_info)
{
    return DP_API_STATUS_OK;
}
