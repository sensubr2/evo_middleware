#include "type.h"
#include "apitype.h"
#include "apiofs.h"


typedef enum
{
  IP_IF_UNKNOWN = 0,
  IP_IF_UP,
  IP_IF_DOWN
}OPER_STATUS;

typedef enum
{
	IF_CARRIER_DETECTED = 0,
	IF_IP_ADDRESS_UPDATED
}IP_IF_EVENT;

typedef struct
{
  int          ifNum;       /* valid value if >= 0 */
  IP_IF_TYPE   ifType;
  OPER_STATUS  operStatus;
}IP_IF_INFO;



typedef enum dhcp_status {
    DHCP_FAILED,
    DHCP_SUCCESS
}DHCP_STATUS;


 void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status)
 {
 };

 STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo)
{
    return OK;
}

 BOOLEAN InterfaceFailed(void)
{
    return TRUE;
}

void SetInterfaceFailed(void)
{
    return;
}

STATUS IpIfaceDial(void)
{
    return OK;
}

STATUS IpIfaceGetConfig(IP_IF_TYPE if_type, IP_NETWK_IFACE *cfg)
{
    return OK;
}
STATUS IpIfaceHangUp(void)
{
    return OK;
}
STATUS IpIfaceDialEx(IP_IF_TYPE if_type)
{
	return OK;
}
STATUS IpIfaceConfig(IP_NETWK_IFACE *pConfig)
{
    return OK;
}