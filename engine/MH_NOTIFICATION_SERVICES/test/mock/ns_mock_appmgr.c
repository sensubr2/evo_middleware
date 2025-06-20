#include <stdlib.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"


#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrintent.h"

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



/*****************************************************************************
 Defines
 ****************************************************************************/



/*****************************************************************************
 Global Variables
 ****************************************************************************/

APPMGRWebIntentRequestListener f_test_tms_on_intent_listener_callback = NULL;


/*****************************************************************************
 Function definitions
 ****************************************************************************/
 APPMGR_WI_STATUS APPMGRRegisterWebIntentListener(APPMGRWebIntentRequestListener intentListener)
 {
    f_test_tms_on_intent_listener_callback = intentListener;
    return APPMGR_WI_STATUS_OK;
 }
 APPMGR_WI_STATUS APPMGRRemoveWebIntentListener()
 {
    f_test_tms_on_intent_listener_callback = NULL;
    return APPMGR_WI_STATUS_OK;
 }

