#include <stdlib.h>
#include "type.h"

#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "tms.h"
#include "tms_internal.h"
#include "nsm.h"
#include "upnp_mgr.h"
#include "netutils.h"



SYSTEM_STATUS NSM_CreateXMPPAccount (XMPP_ACCOUNT_INFO *account_info, TMS_CLIENT_DEVICE_TYPE device_type)
{

 return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS NSM_DeleteXMPPAccount (XMPP_ACCOUNT_INFO *account_info)
{

 return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS NSM_UpdateXMPPDomainInfo(uint8_t *ip_str)
{

 return SYSTEM_STATUS_OK;
}

STATUS NUGetIPInterfaceStatus(NU_INTERFACE_TYPE interface_type,
                              NU_IP_STATUS_CB status_cb_func, ULONG *cb_handle)
{
	return SYSTEM_STATUS_OK;
}

