/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF API
*  Task/Module Name    : Service Provider pdl booking
*  File Name           : vwss_sp_ref_lib_pdl_resp.c
*  Author              : Vamsi Uppu
*  Originated          : 14 Oct 2016
*
*  Description         : This file provides the remote action flavour of
*                        implementation for the REF DEVICES API
*                        where JEPG performs required actions for pdl booking.

*
******************************************************************************/
/* standard library includes */
#include "time.h"
#include "sqlite3.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "ucos.h"
#include "coretask.h"

#include "stream.h"
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "service_common.h"
#include "purchase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Inter module includes */
#include "apippm.h"
#include "ppm_helper.h"
#include "content_util.h"
#include "xtvcontrol.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_lib.h"
#include "vwss_sp_ref_devices.h"
#include "vws_platform.h"

SYSTEM_STATUS  VWSS_SP_REF_ExecutePDLRequest(
                    VWSS_SP_REQUEST_PARAMS *request_params, UBYTE *cont_ins_id)
{
    return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
}

void VWSS_SP_REF_REMOTEACTIONNotifyResponse(
                             REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    return;
}

