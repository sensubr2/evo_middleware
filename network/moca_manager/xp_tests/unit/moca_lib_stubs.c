#include "type.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"
#include "moca_api.h"

/* Intermodule includes */

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif
static XMoCACapsEx caps;
static XMoCACapsV1 capsV1;


int32_t xmoca_initialise(void)
{
    return MOCA_STATUS_OK;
}

void xmoca_terminate(void)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_get_caps_ex_versions(const XMoCAIfName ifName,uint32_t * version)
{
    version=2;
    return MOCA_STATUS_OK;
}

int32_t xmoca_get_caps_ex(const XMoCAIfName ifName,XMoCACapsEx * capabilities)
{
	XMoCACapsV1 moca_capsV1;
	capabilities->capability=&moca_capsV1;
    moca_capsV1.basicFeatures=0x2f6;;

    return MOCA_STATUS_OK;

}

int xmoca_open_event_queue(uint8_t queueLength)
{
    return MOCA_STATUS_OK;

}

void xmoca_close_event_queue(const int fd)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_subscribe_events(const int fd,const uint32_t events)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_get_event(const int fd,XMoCAEvent * const event)
{
    return MOCA_STATUS_OK;

}
int32_t xmoca_get_status(const XMoCAIfName ifName,XMoCAStatus * const status)
{
    status->interfaceState=XMOCA_INTERFACE_STATE_LINK_UP;
    status->isNC=1;
    status->failedAdmissions=0;
    status->currentFrequency=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    return MOCA_STATUS_OK;

}

int32_t xmoca_enable(const XMoCAIfName ifName)
{
    return MOCA_STATUS_OK;

}

int32_t xmoca_disable(const XMoCAIfName ifName)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_get_interface_info(const XMoCAIfName ifName,XMoCAInterfaceInfo * const info)
{
    return MOCA_STATUS_OK;
}
int32_t xmoca_get_network_info(const XMoCAIfName ifName,XMoCANetworkInfo * const info)
{
    return MOCA_STATUS_OK;
}
int32_t xmoca_get_node_info(const XMoCAIfName ifName,XMoCAMacStats * const info)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_managed_get_caps(const XMoCAIfName ifName,uint32_t * const supported)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_managed_query(const XMoCAIfName ifName,const uint32_t function,XMoCAManagedInfo * data)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_l2me_get_caps(const XMoCAIfName ifName,uint32_t * const timeout,uint32_t * const operations)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_l2me_start(const XMoCAIfName ifName,XMoCAL2meQuery * data)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_l2me_get_results(const XMoCAIfName ifName,XMoCAL2meResult * const result)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_l2me_cancel(const XMoCAIfName ifName)
{
    return MOCA_STATUS_OK;
}

int32_t xmoca_configure(const XMoCAIfName ifName,const XMoCAConfig *config)
{
    return MOCA_STATUS_OK;
}

