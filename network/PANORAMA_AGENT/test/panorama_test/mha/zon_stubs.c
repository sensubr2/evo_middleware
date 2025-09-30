#include "wanip.h"
#include "test_utils.h"

int WANIP_Init(void);
int WANIP_Term(void);
int WANIP_OpenInboundSession(in_port_t port, WANIP_Protocol_t protocol,
                              WANIP_InboundSessionType_t type, const char *description,
                             WANIP_Listener_t *listener);
int WANIP_CloseInboundSession(in_port_t port, WANIP_Protocol_t protocol);
const char *ipvx_addr_ntoa(const ipvx_addr_t *ip, char *str);


static struct WANIPStubSession_tag {
    in_port_t port;
    WANIP_Listener_t* listener;
} WANIPStubSession;

static int holdPortMapping;

#define IP_STR_MAX_LEN 60 

/*******************************************************************************************/
/*ZON PORT MAPPING stub functions*/
/********************************************************************************************/

int WANIP_Init(void)
{
    holdPortMapping = 0;
    return 0;
}

/**********************************************************************************************/

int WANIP_Term(void)
{
    return 0;
}

/********************************************************************************************/

int WANIP_OpenInboundSession(in_port_t port, WANIP_Protocol_t protocol,
                              WANIP_InboundSessionType_t type, const char *description,
                              WANIP_Listener_t *listener)
{
    WANIPStubSession.port = port;
    WANIPStubSession.listener = listener;
    printf("DBG ZON OPEN SESSION hold = %d\n", holdPortMapping);
    if (!holdPortMapping)
    {
	STUBS_ResumePortMapping(port);
        printf("DBG ZON RESUME PORT MAPPING");
    }

    return 0;
}

/*********************************************************************************************/

int WANIP_CloseInboundSession(in_port_t port, WANIP_Protocol_t protocol)
{
    if (port == WANIPStubSession.port)
    {
        WANIPStubSession.port = 0;
    }
    return 0;
}

/**********************************************************************************************/

const char *ipvx_addr_ntoa(const ipvx_addr_t *ip, char *ipStr)
{
    printf("DBG ZON STUBS : address : %s\n", inet_ntoa(ip->addr.v4));
    switch(ip->family)
    {
        case AF_INET:
            snprintf(ipStr, IP_STR_MAX_LEN, "%s", inet_ntoa(ip->addr.v4));
            printf("DBG ZON STUBS V4: address : %s\n", ipStr);
            break;
        case AF_INET6:
            snprintf(ipStr, IP_STR_MAX_LEN, "%s", inet_ntoa(ip->addr.v6));
            printf("DBG ZON STUBS V6: address : %s\n", ipStr);
            break;
        default:
            return NULL;

    }
    return ipStr;

}
/**************************************************************************************/

void STUBS_HoldPortMapping(void)
{
    holdPortMapping = 1;
    printf("DBG ZON HOLD = %d\n", holdPortMapping);
}

/**************************************************************************************/
void STUBS_ResumePortMapping(in_port_t port)
{
    static WANIP_InboundSession_t session;
    session.public_port = port;
    session.public_addr.family = AF_INET;
    PAN_TEST_UTILS_get_ip_struct(SIOCGIFADDR, "eth0", &session.public_addr.addr.v4);
    if (WANIPStubSession.listener != NULL)
    {
        WANIPStubSession.listener->cb(&session, NULL);
    }
    holdPortMapping = 0;
}

/*******************************************************************************************/
/*END ZON PORT MAPPING stub functions*/
/********************************************************************************************/




