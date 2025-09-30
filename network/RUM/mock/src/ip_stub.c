#include <stdio.h>
#include <nds/xnet.h>

int32_t xnet_if_get_addresses(
    const XNetIfName                      ifName,
    XNetIpAddress                 * const ifIpAddresses,
    const uint32_t                        numAddresses,
    uint32_t                      * const numAddressesReturned,
    const uint32_t                        ifFilter)
	{
		uint32_t num = 1;
		
		((struct sockaddr_in *)&(ifIpAddresses[0].address))->sin_addr.s_addr = 0x0101c9ac;
		((struct sockaddr_storage *)&(ifIpAddresses[0].address))->ss_family = AF_INET;
				((struct sockaddr_in *)&(ifIpAddresses[1].address))->sin_addr.s_addr = 0x0201c9ac;
		((struct sockaddr_storage *)&(ifIpAddresses[1].address))->ss_family = AF_INET;
		*numAddressesReturned = 2;
		return 0;
	}

uint16_t UPNP_MGR_GetIPv4AddressAsString(char *iface_str_IpAddress)
{
    strcpy(iface_str_IpAddress, "10.201.76.68");
    return 0;
}