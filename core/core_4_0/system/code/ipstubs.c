/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Stubs For Cores without HTTP & TCP/IP
*  Task/Module Name    :    System
*  File Name           :    ipstubs.c
*  Author              :    I.Bartlam
*  Originated          :
*
*  Description         :    Stubs for Cores that do not use HTTP and TCP/IP
*                      :    (i.e. Core types B & C)
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   MCKEER  $$Date:   Jun 09 2003 17:31:58  $
*
******************************************************************************/




/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "coresock.h"

/* Intermodule includes */
#include "ofs.h"
#include "ip_util.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "ca_core.h"

#include "coresock.h"
#include "nss.h"

#ifdef IP_STUBS
PFHOSTENT gethostbyname(PFCHAR name)
{
    return 0;
}

void fdZero(PFDSET fd)
{
    return;
}
void fdSet(int socket, PFDSET fd)
{
    return;
}
/*int IpGetLastError(void)
{
    return E_NXIO;
}

void IpClearLastError(void)
{
    return;
}*/
int IpGetPeerName(int socket, PSOCKADDR peer_addr)
{
    return INVALID_SOCKET;
}
int ioctlsocket(int socket, long command, unsigned long *argp)
{
    return INVALID_SOCKET;
}


void fdClr(int socket, PFDSET fd)
{
    return;
}

int fdIsset(int socket, PFDSET fd)
{
    return 0;
}


word htons(word w)
{
    return w;
}

word ntohs(word w)
{
    return w;
}

dword htonl(dword dw)
{
    return dw;
}

dword ntohl(dword dw)
{
    return dw;
}
int GetSocketError(int socket)
{
    return E_NXIO;
}

int closesocket(int socket)
{
    return E_NOERROR;
}

int socket(int family, int type, int protocol)
{
    return INVALID_SOCKET;
}

int listen(int socketDescriptor, int backLog)
{
    return INVALID_SOCKET;
}

int accept(int listenSocketDescriptor, PSOCKADDR peerAddressPtr, PFINT addressLengthPtr)
{
    return INVALID_SOCKET;
}

int connect(int socket, PCSOCKADDR addr, int addrlen)
{
    return INVALID_SOCKET;
}

int send(int socket, PFCCHAR buffer, int buflen, int flags)
{
    return INVALID_SOCKET;
}

int recv(int socket, PFCHAR buffer, int buflen, int flags)
{
    return INVALID_SOCKET;
}


int select(int fd, PFDSET fread, PFDSET fwrite,
           PFDSET fexception, PCTIMEVAL timeout)
{
    return INVALID_SOCKET;
}

int sendto(int socket, PFCCHAR buffer, int buflen, int flags,
           PCSOCKADDR to, int tolen)
{
    return INVALID_SOCKET;
}

int recvfrom(int socket, PFCHAR buffer, int buflen, int flags,
             PSOCKADDR from, PFINT fromlen)
{
    return INVALID_SOCKET;
}

int setsockopt(int socket, int level, int option_name,
               PFCCHAR option_value, int optionlen)
{
    return INVALID_SOCKET;
}

int getsockopt(int socket, int level, int option_name,
               PFCCHAR option_value, PFINT optionlen)
{
    return INVALID_SOCKET;
}

int bind(int socketDescriptor,
         PCSOCKADDR localAddressPtr,
         int localAddressLength)
{
    return INVALID_SOCKET;
}

int getsockname(int socket,
                    struct sal_sockaddr *my_address_ptr,
                    int *address_len_ptr)
{
    return INVALID_SOCKET;
}

unsigned long inet_addr(char *ipAddressDottedStringPtr)
{
    return 0;
}

BOOLEAN CORE_IsIPStreamingOn(void)
{
    return TRUE;
}
void CORE_SetRECMPid(ULONG xconnection, USHORT recm_pid)
{
    return;
}

STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type)
{
    return OK;
}

STATUS DHCPControlEnable(BOOLEAN state)
{

    return OK;
}

int IpGetLastError(void)
{
    return E_NXIO;
}

void IpClearLastError(void)
{
    return;
}
ETH_STATUS CORE_GetEthernetInterfaceStatus()
{
    return OK;
}

/*
ETH_STATUS CORE_GetEthernetInterfaceStatus()
{
    return OK;
}
*/
NSS_LIB_API NSS_SOCKET NSS_Socket (int family, int type, int protocol)
{
    return 0;
}

NSS_LIB_API int NSS_Connect     (NSS_SOCKET sec_s, PCSOCKADDR sockaddr, int namelen)
{
    return -1;
}
NSS_LIB_API int NSS_Recv        (NSS_SOCKET sec_s, PFCHAR buf, int len, int flags)
{
    return -1;
}

NSS_LIB_API int NSS_Send        (NSS_SOCKET sec_s, PFCCHAR buffer, int bufflen, int flags)
{
    return -1;
}

NSS_LIB_API int NSS_CloseSocket (NSS_SOCKET sec_s)
{
    return -1;
}


NSS_LIB_API int NSS_Select (int fd, PFDSET fread, PFDSET fwrite,
                                    PFDSET fexception, PCTIMEVAL timeout)
{
    return 0;
}




NSS_LIB_API int NSS_IoctlSocket (NSS_SOCKET sec_s, long cmd, unsigned long *arg)
{
    return -1;
}

NSS_LIB_API int NSS_SetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   const char *option_value, int option_len)
{
    return -1;
}

NSS_LIB_API int NSS_GetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   char *option_value, int *option_len)
{
    return -1;
}
/* Return a 32 bytes error code */
NSS_LIB_API unsigned long NSS_XnGetLastError(void)
{
  return (0);
}
NSS_LIB_API int NSS_FdSet     (NSS_SOCKET sec_s, PFDSET set)
{
  return (0);

}
BOOLEAN CheckHMACHash(UBYTE *data, USHORT length, UBYTE *test_digest, UBYTE *p_key, UBYTE key_length)
{
    return TRUE;
}
int tfGetUdpDataLength(int socketDescriptor)
{
    return 0;
}

int tfTftpSetTimeout(int timeout, int retry)
{
    return OK;
}
 ULONG ExtendedTftpGet(char *filename, struct sockaddr *remote_addr, char *tftpbuf, ULONG bufsize, USHORT mode,ULONG blocking, UBYTE nds_flags)
{
    return OK;
}
STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo)
{
    return OK;
}
STATUS IpIfaceConfig(IP_NETWK_IFACE *pConfig)
{
    return OK;
}

STATUS IpIfaceHangUp(void)
{
    return OK;
}

STATUS IpIfaceDial(void)
{
    return OK;
}

STATUS IpIfaceGetConfig(IP_IF_TYPE if_type, IP_NETWK_IFACE *cfg)
{
    return OK;
}

BOOLEAN InterfaceFailed(void)
{
    return OK;
}

void SetInterfaceFailed(void)
{
    return;
}
#endif

#ifndef HTTPC_USED

STATUS OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent)
{
    return ERR_OFS_UNSPECIFIED;
}

STATUS OFSMakeConnection(OFSFNCLBK client_id)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

STATUS OFSPostEx( const UBYTE *object_name,
                 ULONG data_size,
                 const UBYTE *p_data,
                 OBJ_TAG object_tag,
                 OFSFNCLBK SendClientEv)
{
    return ERROR;
}

STATUS OFSCloseConnection(OFSFNCLBK client_id)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

void OfsApiActionSetRemoteLoginDetails(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

void OfsApiActionSetRemotePhoneNumber(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

void OfsActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

void OfsApiActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

STATUS OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK client_id)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

void OfsApiActionConfigProxyServer(MEMORY_TAG *proxy_tag)
{
    return;
}

STATUS OFSConfigUserAgent(const UBYTE *user_agent, OFSFNCLBK client_id)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

void OfsApiActionConfigUserAgent(MEMORY_TAG *user_agent_tag)
{
    return;
}

STATUS OFSSetSecurityMode(UBYTE *security_blob)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

void OfsActionMakeConnection(OFSFNCLBK *client_id, OS_EVENT *mailbox,
    USHORT mailbox_count)
{
    return;
}

void OfsApiActionEstablishConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

void OfsActionCloseConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

STATUS OFSPost(const UBYTE *object_name, ULONG data_size, const UBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

void OfsApiActionPostData(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    return;
}

STATUS OFSGetReturnPathStatus(OFSFNCLBK client_id, OPER_STATUS *ip_if_status)
{
    return RETURN_PATH_NOT_CONFIGURED;
}

#endif


