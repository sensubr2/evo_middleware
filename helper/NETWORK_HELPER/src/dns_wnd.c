/**
 * @file       dns_wnd.c 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB DNS related functions 
 */

#if defined (WINNT_MSVC)
#ifndef __DATAIZE__
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iphlpapi.h>
#endif
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#endif

#if defined(CROSSNT)
#include <sys/types.h>
#include <windows.h>
#endif

#include <sys/types.h>

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <WTypes.h>
 
/* Windows IP Helper Lib */
#include <iphlpapi.h>

#include <DNSCache.h>

#include <IPHelperInt.h>
#include <nds/xnet.h>



/*****************************************/
/*****************************************/
/**************** DEFINE *****************/
/*****************************************/
#define DBUG_ENTER(a) 
#define DBUG_VOID_RETURN  return
#define DBUG_RETURN(a)    return(a)


/* Max number of nameservers managed by our NetDB implementation */
/* A Primary NS and a Secondary NS */
#define NET_DNS_MAX_NAMESERVERS        (2)

#define MAX_KEY_LENGTH 255
#define MAX_VALUE_NAME 16383

#define BUFSIZE      (1024)




/***************************************/
/**************** TYPES ****************/
/***************************************/

/* Nameserver information */
typedef struct
{
    uint16_t        Family;            /* AF_INET or AF_INET6 */
    struct in_addr  Sin;     /* IPv4 Address */
    uint16_t        Port;              /* Port number */
}
t_NameServer;


/* Structure used to store for a network adapter */
/* the DNS servers information                   */
typedef struct _TAdapterDNSServers
{
  char AdapterName[MAX_ADAPTER_NAME_LENGTH + 4];
  t_NameServer NameServers[NET_DNS_MAX_NAMESERVERS];
} TAdapterDNSServers;



/****************************************/
/**************** STATIC ****************/
/****************************************/
/* Is the library initialized ? */
static int s_IPHelperLibInitialized = 0;

/* Store informations about nameservers */
static t_NameServer s_NSList[NET_DNS_MAX_NAMESERVERS];
static XNetDNServerInfo     s_NSList[NET_DNS_MAX_NAMESERVERS];


/* Allocation/Deallocation functions pointers */
static void *(*s_alloc) (size_t) = NULL;
static void (*s_free) (void *) = NULL;

static int GetDNSServersAddr(char* key, char* nameserver, int len);
static int SetDNSServersAddr(char*, char*, unsigned long);
static void printdnsinfo(void);




#define NB_DOTS_IN_FQN      (1)

/* Check if the hostname is in FQN format */
/* Count the number of dots in the string */
static int IsFQN(const char *hostname)
{
    int i, found = 0;

    DBUG_ENTER("IsFQN");

    if (!hostname)
    {
        DBUG_RETURN(0);
    }

    for (i = 0; hostname[i]; i++)
    {
        if (hostname[i] == '.')
            found++;
    }

    DBUG_RETURN((found >= NB_DOTS_IN_FQN)?1:0);
}


/* This function parses a string in which some nameservers are defined */
/* Update the adapter structure with the correct information           */
static int ParseNameServersString(TAdapterDNSServers *adapter, char* nameservers)
{
    char *ptr = NULL;

    DBUG_ENTER("ParseNameServersString");

    memset(adapter->NameServers, 0, sizeof(adapter->NameServers));

    /* There is at least one address */
    if (strlen(nameservers))
    {
        ptr = (char*)memchr(nameservers, ',', strlen(nameservers));
        /* 2 nameservers addresses are present */
        if (ptr != NULL)
        {
            *ptr = 0;
            ptr++;

            /* Address 1 */
            if (inet_pton(AF_INET, nameservers, &adapter->NameServers[0].u.Sin) <= 0) 
            {
                IPLIB_ERROR(("The string nameservers contains error ?!"));
                DBUG_RETURN(-1); 
            }
            else
            {
                adapter->NameServers[0].Family = AF_INET;
                adapter->NameServers[0].Port = NET_DNS_DEFAULT_PORT;
            }

            /* Address 2 */
            if (inet_pton(AF_INET, ptr, &adapter->NameServers[1].u.Sin) <= 0) 
            {
                IPLIB_ERROR(("The string nameservers contains error ?!"));
                DBUG_RETURN(-1); 
            }
            else
            {
                adapter->NameServers[1].Family = AF_INET;
                adapter->NameServers[1].Port = NET_DNS_DEFAULT_PORT;
            }
        }
        /* Only 1 nameserver address is present */
        else
        {
            if (inet_pton(AF_INET, nameservers, &adapter->NameServers[0].u.Sin) <= 0) 
            {
                IPLIB_ERROR(("The resolv.conf file contains error ?!"));
                DBUG_RETURN(-1); 
            }
            else
            {
                adapter->NameServers[0].Family = AF_INET;
                adapter->NameServers[0].Port = NET_DNS_DEFAULT_PORT;
            }
        }
    }

    DBUG_RETURN(0);
}






/* Get the Network adapters list with the DNS Nameservers addresses */
static int GetAdaptersDNSInfo(TAdapterDNSServers **listAdaptersInfo)
{
  IP_ADAPTER_INFO *pAdapterInfo, *pAdapter;
  DWORD dwRetVal;
  TAdapterDNSServers* list;
  unsigned long ulOutBufLen;
  unsigned int nbAdapters = 0;
  unsigned int i=0;
  char nameservers[50];

  DBUG_ENTER("GetAdaptersDNSInfo");

  if (!listAdaptersInfo) 
    {
      IPLIB_ERROR(("Invalid parameter !\n"));
    DBUG_RETURN(-1);
  }

  /* Get adapters information */
    pAdapterInfo = (IP_ADAPTER_INFO *) s_alloc(sizeof(IP_ADAPTER_INFO));
    ulOutBufLen = sizeof(IP_ADAPTER_INFO);

    if (GetAdaptersInfo(pAdapterInfo, &ulOutBufLen) != ERROR_SUCCESS) {
        s_free(pAdapterInfo);
        pAdapterInfo = (IP_ADAPTER_INFO *)s_alloc(ulOutBufLen);
    }

    if ((dwRetVal = GetAdaptersInfo(pAdapterInfo, &ulOutBufLen)) != NO_ERROR) {
   IPLIB_ERROR(("Call to GetAdaptersInfo failed.\n"));
    DBUG_RETURN(-1);
    }

  /* Count the number of adapters */
    pAdapter = pAdapterInfo;
    while (pAdapter) {
    nbAdapters++;
    pAdapter = pAdapter->Next;
  }

  /* Allocate the place to store DNS information */
  *listAdaptersInfo = (TAdapterDNSServers*)s_alloc(nbAdapters*sizeof(TAdapterDNSServers));
  if (!*listAdaptersInfo)
  {
    IPLIB_ERROR(("malloc problem\n"));
    DBUG_RETURN(-1);
  }

  /* Copy the Adapter Name and DNS Servers address in the structure */
  i = 0;
    pAdapter = pAdapterInfo;
  list = *listAdaptersInfo;
    while (pAdapter) {
    strcpy(list[i].AdapterName, pAdapter->AdapterName);
    GetDNSServersAddr(pAdapter->AdapterName, nameservers, sizeof(nameservers));  
    ParseNameServersString(&list[i], nameservers);
    i++;
    pAdapter = pAdapter->Next;
  }
  
  s_free(pAdapterInfo);
  DBUG_RETURN(nbAdapters);
}




/* For each network adapter, this function sets some DNS Servers addresses */
/* The nameserver string contains one or two IP addresses in dot notation  */
/* and separated by a coma                                                 */
static int SetAdaptersDNSInfo(char* nameserver, int len)
{
  IP_ADAPTER_INFO *pAdapterInfo, *pAdapter;
  unsigned long ulOutBufLen;
  DWORD dwRetVal;

  DBUG_ENTER("SetAdaptersDNSInfo");

  /* Get adapters information */
    pAdapterInfo = (IP_ADAPTER_INFO *) s_alloc(sizeof(IP_ADAPTER_INFO));
    ulOutBufLen = sizeof(IP_ADAPTER_INFO);

    if (GetAdaptersInfo(pAdapterInfo, &ulOutBufLen) != ERROR_SUCCESS) {
        s_free(pAdapterInfo);
        pAdapterInfo = (IP_ADAPTER_INFO *)s_alloc(ulOutBufLen);
    }

    if ((dwRetVal = GetAdaptersInfo(pAdapterInfo, &ulOutBufLen)) != NO_ERROR) {
   IPLIB_ERROR(("Call to GetAdaptersInfo failed.\n"));
    DBUG_RETURN(-1);
    }

 /* For each network adapter, set the new DNS Servers addresses */
    pAdapter = pAdapterInfo;
    while (pAdapter) {
    SetDNSServersAddr(pAdapter->AdapterName, nameserver, len);
    pAdapter = pAdapter->Next;
  }
  
  s_free(pAdapterInfo);
  DBUG_RETURN(0);
}




/* For a given network adapter, this function gets the DNS Servers addresses */
/* The nameserver string contains one or two IP addresses in dot notation    */
/* and separated by a coma                                                   */
int GetDNSServersAddr(char* key, char* nameserver, int len) 
{
    HKEY hKey;
    DWORD dwBufLen=len;
    LONG lRet;
    char subKey[MAX_KEY_LENGTH] = "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters\\Interfaces\\";

    DBUG_ENTER("GetDNSServersAddr");

    /* Check input parameters */
    if ((!key) || (!nameserver))
    {
      IPLIB_ERROR(("Invalid parameter\n"));
      DBUG_RETURN(-1);
    }

    /* Check if there is enough place to create the key */
    if ((strlen(subKey)+strlen(key)+1) > sizeof(subKey))
      {
        IPLIB_ERROR(("Not enough space to create the key\n"));
        DBUG_RETURN(-1);
      }

    /* Create the subkey */
    strcat(subKey, key);

    /* Empty the nameserver string */
    memset(nameserver, 0, len);

    /* Open the registry */
    lRet = RegOpenKeyEx(HKEY_LOCAL_MACHINE, subKey, 0, KEY_QUERY_VALUE, &hKey);
    if (lRet != ERROR_SUCCESS)
    {
      IPLIB_ERROR(("RegOpenKeyEx failed !\n"));
      DBUG_RETURN(-1);
    }

    /* Query the registry */
    lRet = RegQueryValueEx(hKey, "NameServer", NULL, NULL, (LPBYTE) nameserver, &dwBufLen);
    if (lRet != ERROR_SUCCESS)
    {
      IPLIB_ERROR(("RegQueryValueEx failed !\n"));
      DBUG_RETURN(-1);
    }

    /* Close the registry */
    RegCloseKey(hKey);

    DBUG_RETURN(0);
}



/* For a given network adapter, this function sets the DNS Servers addresses */
/* The nameserver string contains one or two IP addresses in dot notation    */
/* and separated by a coma                                                   */
int SetDNSServersAddr(char* key, char* nameServersAddr, unsigned long len) 
{
    HKEY hKey;
    LONG lRet;
    char subKey[MAX_KEY_LENGTH] = "SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters\\Interfaces\\";

    /* Check input parameters */
    if ((!key) || (!nameServersAddr))
    {
      IPLIB_ERROR(("Invalid parameter\n"));
      DBUG_RETURN(-1);
    }

    /* Check if there is enough place to create the key */
    if ((strlen(subKey)+strlen(key)+1) > sizeof(subKey))
      {
        IPLIB_ERROR(("Not enough space to create the key\n"));
        DBUG_RETURN(-1);
      }

    /* Create the subkey */
    strcat(subKey, key);

    /* Open the registry */
    lRet = RegOpenKeyEx(HKEY_LOCAL_MACHINE, subKey, 0, KEY_SET_VALUE, &hKey);
    if (lRet != ERROR_SUCCESS)
    {
      IPLIB_ERROR(("RegOpenKeyEx failed !\n"));
      DBUG_RETURN(-1);
    }

    /* Set the value */
    lRet = RegSetValueEx(hKey, "NameServer", 0, REG_SZ, (LPBYTE) nameServersAddr, len);
    if (lRet != ERROR_SUCCESS)
    {
      IPLIB_ERROR(("RegSetValueEx failed !\n"));
      DBUG_RETURN(-1);
    }

    /* Flush the writing */
    RegFlushKey(hKey);

    /* Close the registry */
    RegCloseKey(hKey);

    DBUG_RETURN(0);
}


/* Display the DNS Servers information */
static void printdnsinfo(void)
{
  TAdapterDNSServers *listAdaptersInfo;
  int i;
  int nbAdapters=0;
  char straddr[20];

  DBUG_ENTER("printdnsinfo");

  nbAdapters=GetAdaptersDNSInfo(&listAdaptersInfo);
  IPLIB_TRACE(("Nb Adapters = %d\n", nbAdapters));

  for (i=0; i<nbAdapters; i++)
  {
    IPLIB_TRACE(("Adapter #%d\n", i));
    IPLIB_TRACE(("==========\n"));
    IPLIB_TRACE(("Name = %s\n", listAdaptersInfo[i].AdapterName));
      if (listAdaptersInfo[i].NameServers[0].Family != 0)
      {
          if (inet_ntop(listAdaptersInfo[i].NameServers[0].Family, &listAdaptersInfo[i].NameServers[0].u.Sin.S_un.S_addr, straddr, sizeof(straddr)) == NULL)
          {
              IPLIB_ERROR(("Conversion error\n"));
              DBUG_VOID_RETURN;
          }
          IPLIB_TRACE(("DNS Address 1 : %s:%d\n", straddr, listAdaptersInfo[i].NameServers[0].Port));
      }

      if (listAdaptersInfo[i].NameServers[1].Family != 0)
      {
          if (inet_ntop(listAdaptersInfo[i].NameServers[1].Family, &listAdaptersInfo[i].NameServers[1].u.Sin.S_un.S_addr, straddr, sizeof(straddr)) == NULL)
          {
              IPLIB_ERROR(("Conversion error\n"));
              DBUG_VOID_RETURN;
          }
          IPLIB_TRACE(("DNS Address 2 : %s:%d\n", straddr, listAdaptersInfo[i].NameServers[1].Port));
      }
      IPLIB_TRACE(("\n"));
  }

  s_free(listAdaptersInfo);
  
  DBUG_VOID_RETURN;
}






/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/

int32_t IPHelperDNSInit(void *(*alloc) (size_t), void (*free) (void *))
{
    DBUG_ENTER("IPHelperLibInit");

    if (s_IPHelperLibInitialized)
    {
        IPLIB_ERROR(("IP Helper Library already initialized !zation of NetDB failed !\n"));
        DBUG_RETURN(NET_DNS_SUCCESS);
    }

    if ((alloc == NULL) || (free == NULL))
    {
        IPLIB_ERROR(("Invalid parameter !\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }

    s_alloc = alloc;
    s_free = free;

    /* Nameservers list */
    memset(s_NSList, 0, sizeof(s_NSList));

    /* Initialize memory managment functions */
    if (MhwDNSCacheInit(s_alloc, s_free) < 0)
    {
        IPLIB_ERROR(("DNS Cache initialization failed !\n"));
        DBUG_RETURN(NET_DNS_INTERNAL_ERROR);
    }

    s_IPHelperLibInitialized = 1;

        IPLIB_TRACE(("IP Helper Library initialized\n"));

    DBUG_RETURN(NET_DNS_SUCCESS);
}



/*****************/
/* DNS functions */
/*****************/
int32_t xnet_dns_set_server(    XNetHostAddress *serverAddr,
    uint16_t   port,
    uint8_t    priority)
{
    int i;
    struct in_addr sin;

    DBUG_ENTER("xnet_dns_set_server");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }
    if ( ( priority < XNET_DNS_SRV_HIGH_PRIORITY ) &&
        ( priority > XNET_DNS_SRV_LOW_PRIORITY ) )
    {
        IPLIB_ERROR(("Invalid priority\n"));
    }

    /* Check the input parameters */
    if ((!serverAddr) || (serverAddr->addressType != AF_INET) ||
            (inet_pton(AF_INET, serverAddr, &sin) <= 0))
    {
        IPLIB_ERROR(("Invalid parameter\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }

#if 0
    /* For the moment, we only use the default dns port */
    /* TO DO : Take into acccount another dns port      */
    if (port != NET_DNS_DEFAULT_PORT)
    {
        IPLIB_ERROR(("Not yet implemented ! Use the default DNS port (53)\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }


/******************************************************/
/*************      WINDOWS SPECIFIC      *************/
/******************************************************/
    {
        char nameservers[NET_DNS_MAX_NAMESERVERS*20];
        char straddr[20];

        IPLIB_TRACE(("Update each Network Adapters with correct nameservers...\n"));

        /* Set the new ns server information in the local structure */
        s_NSList[prio].Family = AF_INET;
        memcpy(&s_NSList[prio].u.Sin, &sin, sizeof(sin));
        s_NSList[prio].Port = port;

        /* Empty the strings to set nameservers */
        memset(nameservers, 0, sizeof(nameservers));
        memset(straddr, 0, sizeof(straddr));

        /* Build the string */
        for (i = 0; i < NET_DNS_MAX_NAMESERVERS; i++)
        {
            if (s_NSList[i].Family != 0)
            {
                if (inet_ntop(s_NSList[i].Family, &s_NSList[i].u.Sin, straddr, sizeof(straddr)) == NULL)
                {
                    IPLIB_ERROR(("Conversion error\n"));
                }
                else
                {
                    if (strlen(nameservers) != 0)
                    {
                      strcat(nameservers, ",");
                    }
                    strcat(nameservers, straddr);
                }
            }
        }
        IPLIB_TRACE(("NameServers : %s\n", nameservers));

        /* Update the network adapters with the new DNS addresses */
        SetAdaptersDNSInfo(nameservers, strlen(nameservers));
    }
#endif
    /* All is OK */
    DBUG_RETURN(NET_DNS_SUCCESS);
}


int32_t xnet_dns_clear_server(
    uint8_t    priority)
{
    struct in_addr sin;
    int i, found = 0;

    DBUG_ENTER("net_dns_del_server");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }

    /* Check the input parameters */
    if ( ( priority < XNET_DNS_SRV_HIGH_PRIORITY ) &&
        ( priority > XNET_DNS_SRV_LOW_PRIORITY ) )
    {
        IPLIB_ERROR(("Invalid priority\n"));
    }

    DBUG_RETURN(NET_DNS_SUCCESS);
#if 0
    /* List all ns servers and remove the server if possible */
    memset( &s_NSList[priority], 0, sizeof(XNetDNServerInfo) );


/******************************************************/
/*************      WINDOWS SPECIFIC      *************/
/******************************************************/
    if (found)
    {
        char nameservers[NET_DNS_MAX_NAMESERVERS*20];
        char straddr[20];

        IPLIB_TRACE(("Update each Network Adapters with correct nameservers...\n"));

        /* Empty the strings to set nameservers */
        memset(nameservers, 0, sizeof(nameservers));
        memset(straddr, 0, sizeof(straddr));

        /* Build the string */
        for (i = 0; i < NET_DNS_MAX_NAMESERVERS; i++)
        {
            if (s_NSList[i].Family != 0)
            {
                if (inet_ntop(s_NSList[i].Family, &s_NSList[i].u.Sin, straddr, sizeof(straddr)) == NULL)
                {
                    IPLIB_ERROR(("Conversion error\n"));
                }
                else
                {
                    if (strlen(nameservers) != 0)
                    {
                      strcat(nameservers, ",");
                    }
                    strcat(nameservers, straddr);
                }
            }
        }
        IPLIB_TRACE(("NameServers : %s\n", nameservers));

        /* Update the network adapters with the new DNS addresses */
        SetAdaptersDNSInfo(nameservers, strlen(nameservers));

        DBUG_RETURN(NET_DNS_SUCCESS);
    }
    else
    {
        IPLIB_TRACE(("Nameserver not found !\n"));
        DBUG_RETURN(NET_DNS_UNKNOWN_SERVER);
    }
#endif
}




struct hostent *net_dns_gethostbyname(const char *host_name)
{
    struct hostent *phost;

    DBUG_ENTER("net_dns_gethostbyname");

    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByName(host_name);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_TRACE(("Host not found in the cache, => DNS query...\n"));
        phost = gethostbyname(host_name);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_TRACE(("Host found and added to the DNS cache\n"));
            MhwDNSCacheAddAddressWithoutTTL(DNS_CACHE_TYPE_BIND, phost, 0 /* priority */ , 0xFFFFFFFF /* origin */ );
        }
    }
    else
    {
        IPLIB_TRACE(("Host found in the cache\n"));
    }

    DBUG_RETURN(phost);
}




int32_t xnet_dns_gethostbyaddr(
    XNetHostAddress *address,
    XNetHostEntry *entry)
{
    struct hostent *phost;

    DBUG_ENTER("xnet_dns_gethostbyaddr");

    /* Search in the cache in the entry is present */
    phost = MhwDNSCacheGetHostByAddr(address, 4, -1);

    /* If not, we need to make a DNS request */
    if (!phost)
    {
        IPLIB_TRACE(("Host not found in the cache, => DNS query...\n"));
        phost = gethostbyaddr(address, length, type);

        /* If it is successful, we add the entry to the cache */
        if (phost)
        {
            IPLIB_TRACE(("Host found and added to the DNS cache\n"));
            MhwDNSCacheAddAddressWithoutTTL(DNS_CACHE_TYPE_BIND, phost, 0 /* priority */ , 0xFFFFFFFF /* origin */ );
        }
    }
    else
    {
        IPLIB_TRACE(("Host found in the cache\n"));
    }

    DBUG_RETURN(phost);
}


int32_t xnet_dns_add_host(
            XNetHostName        *hostName,
            XNetHostAddress     *hostAddr,
            uint32_t            priority,
            uint32_t            origin)
{
    struct hostentttl   host;
    struct in_addr      sin;
    char                *aliases[1], *addr[2];
    int                 ret;

    DBUG_ENTER("xnet_dns_add_host");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }

    /* Check the input parameters */
    if (!hostName || !hostAddr || (inet_pton(AF_INET, hostAddr, &sin) <= 0) ||
        (origin == NET_DNS_RESERVED_ORIGIN))
    {
        IPLIB_ERROR(("Invalid parameter\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }

    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The host_name parameter is not a FQN\n"));
        DBUG_RETURN(NET_DNS_NOT_FQN);
    }

    /* Check if the hostname is already present in the cache */
    if (MhwDNSCacheIsHostnamePresent(DNS_CACHE_TYPE_USER, hostName, origin))
    {
        IPLIB_ERROR(("The host_name is already present in the cache\n"));
        DBUG_RETURN(NET_DNS_HOST_ALREADY_PRESENT);
    }

    /* No alias */
    aliases[0] = NULL;

    /* Set the host IP address */
    addr[0] = (char *)&sin;
    addr[1] = NULL;

    /* Create a struct hostent to give to the cache */
    host.hp.h_name = (char *)host_name;
    host.hp.h_aliases = aliases;
    host.hp.h_addrtype = AF_INET;
    host.hp.h_length = 4;
    host.hp.h_addr_list = addr;
    host.ttl = -1;              /* No TTL for user entry, always valid */

    /* Add the DNS entry to the USER cache */
    ret = MhwDNSCacheAddAddress(DNS_CACHE_TYPE_USER, &host, priority, origin);
    if (ret == DNS_CACHE_NO_MEMORY)
    {
        IPLIB_ERROR(("Add cache problem (allocation or cache full)\n"));
        DBUG_RETURN(NET_DNS_NO_MEMORY);
    }

    if (ret < 0)
    {
        IPLIB_ERROR(("Internal error\n"));
        DBUG_RETURN(NET_DNS_INTERNAL_ERROR);
    }

    IPLIB_TRACE(("Host added to DNS cache\n"));

    DBUG_RETURN(NET_DNS_SUCCESS);
}






/* the host_name could is in FQN format (not an IP address) */
int32_t xnet_dns_delete_host(
            XNetHostName    *hostName,
            uint32_t        origin)
{
    DBUG_ENTER("xnet_dns_delete_host");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }

    /* Check input parameters */
    if (!host_name)
    {
        IPLIB_ERROR(("Invalid parameter\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }

    /* Check the hostname format */
    if (!IsFQN(hostName))
    {
        IPLIB_ERROR(("The host_name parameter is not a FQN\n"));
        DBUG_RETURN(NET_DNS_NOT_FQN);
    }

    /* Remove the hostname from the DNS cache */
    if (MhwDNSCacheRemoveByNameAndOrigin(DNS_CACHE_TYPE_USER, hostName, origin) < 0)
    {
        IPLIB_ERROR(("Hostname not found\n"));
        DBUG_RETURN(NET_DNS_UNKNOWN_HOST);
    }
    else
    {
        IPLIB_TRACE(("Host removed from the DNS cacke\n"));
    }

    DBUG_RETURN(NET_DNS_SUCCESS);
}





int32_t xnet_dns_flush(uint32_t origin)
{
    DBUG_ENTER("xnet_dns_flush");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }

    /* Remove the host with its origin */
    if (MhwDNSCacheRemoveByOrigin(DNS_CACHE_TYPE_USER, origin) < 0)
    {
        IPLIB_TRACE(("No entry with this origin !!??\n"));
    }
    else
    {
        IPLIB_TRACE(("Flush done successfully\n"));
    }

    DBUG_RETURN(NET_DNS_SUCCESS);
}


int32_t xnet_dns_get_servers(XNetDNServersInfo *dnsInfo)
{
    DBUG_ENTER("xnet_dns_get_servers");

    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges\n"));
        DBUG_RETURN(NET_DNS_INSUFFICIENT_PRIVILEGES);
    }

    /* Check the input parameters */
    if (!dnsInfo)
    {
        IPLIB_ERROR(("Invalid parameter\n"));
        DBUG_RETURN(NET_DNS_INVALID_PARAMETER);
    }

    /* Set default values for nameservers */
    dnsInfo->highPriority.address = NULL;
    dnsInfo->highPriority.port = 0;
    dnsInfo->lowPriority.address = NULL;
    dnsInfo->lowPriority.port = 0;

    if (s_NSList[0].Family != 0)
    {
        /* For the high priority server */
        dnsInfo->highPriority.address = strdup(inet_ntoa(s_NSList[0].u.Sin));
        dnsInfo->highPriority.port = NET_DNS_DEFAULT_PORT;
    }
    if (s_NSList[1].Family != 0)
    {
        /* For the low priority server */
        dnsInfo->lowPriority.address = strdup(inet_ntoa(s_NSList[1].u.Sin));
        dnsInfo->lowPriority.port = NET_DNS_DEFAULT_PORT;
    }
    DBUG_RETURN(NET_DNS_SUCCESS);
}
