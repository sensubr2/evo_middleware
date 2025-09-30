#include <stdio.h>
#include <nds/xnet.h>
#include "system_common.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include <string.h>
#include "systemutil_common.h"


uint16_t UPNP_MGR_GetIPv4AddressAsString(char *iface_str_IpAddress)
{
    strcpy(iface_str_IpAddress, "10.201.76.68");
    return 0;
}
