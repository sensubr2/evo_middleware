/*******************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation 
 * All rights reserved. 
 *
 * Redistribution and use in source and binary forms, with or without 
 * modification, are permitted provided that the following conditions are met: 
 *
 * * Redistributions of source code must retain the above copyright notice, 
 * this list of conditions and the following disclaimer. 
 * * Redistributions in binary form must reproduce the above copyright notice, 
 * this list of conditions and the following disclaimer in the documentation 
 * and/or other materials provided with the distribution. 
 * * Neither name of Intel Corporation nor the names of its contributors 
 * may be used to endorse or promote products derived from this software 
 * without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR 
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL INTEL OR 
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, 
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY 
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS 
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 ******************************************************************************/


#ifndef UPNPAPI_H
#define UPNPAPI_H


/*!
 * \file
 */


#include "client_table.h"
#include "upnp.h"
#include "VirtualDir.h"        /* for struct VirtualDirCallbacks */
#include "upnp_logs.h"
#include "osport.h"

#define MAX_INTERFACES 256

#define DEFAULT_INTERFACE 1

#define DEV_LIMIT 200

#define NUM_HANDLE 10

#define DEFAULT_MX 5

#define DEFAULT_MAXAGE 1800

#define FILTER_MAX 10

extern size_t g_maxContentLength;

/* 30-second timeout */
#define UPNP_TIMEOUT    30

typedef enum {HND_INVALID=-1,HND_CLIENT,HND_DEVICE} Upnp_Handle_Type;

/* Data to be stored in handle table for */
struct Handle_Info
{
    /*! . */
    Upnp_Handle_Type HType;
    /*! Callback function pointer. */
    Upnp_FunPtr  Callback;
    /*! . */
    char * Cookie;
    /*! 0 = not installed; otherwise installed. */
    int   aliasInstalled;
    /* upnp_timeout event ID*/
    int   TimerEventId;
    
    /* Device Only */
#ifdef INCLUDE_DEVICE_APIS
    /*! URL for the use of SSDP. */
    char  DescURL[LINE_SIZE];
    /*! XML file path for device description. */
    char  DescXML[LINE_SIZE];   
    /* Advertisement timeout */
    int MaxAge;
    /* Description parsed in terms of DOM document */        
    SYSTEMUTIL_XML_Document_t DescDocument;
    /* List of devices in the description document */
    SYSTEMUTIL_XML_NodeList_t DeviceList;
    /* List of services in the description document */
    SYSTEMUTIL_XML_NodeList_t ServiceList; 
    /* table holding subscriptions and URL information */
    service_table ServiceTable; 
    /*! . */
    int MaxSubscriptions;
    /*! . */
    int MaxSubscriptionTimeOut;
    /*! Address family: AF_INET or AF_INET6. */
    int DeviceAf;
#endif
     
    // Client only
#ifdef INCLUDE_CLIENT_APIS
    /*! Client subscription list. */
    ClientSubscription *ClientSubList;
    /*! Active SSDP searches. */
    LinkedList SsdpSearchList;
#endif
};

extern osport_rwlock_t GlobalHndRWLock;


/*!
 * \brief Get handle information.
 *
 * \return HND_DEVICE, UPNP_E_INVALID_HANDLE
 */
Upnp_Handle_Type GetHandleInfo(
    /*! handle pointer (key for the client handle structure). */
    int Hnd,
    /*! handle structure passed by this function. */
    struct Handle_Info **HndInfo); 

#define HandleWriteLock()  \
    osport_rwlock_wrlock(&GlobalHndRWLock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Write lock acquired");


#define HandleReadLock()  \
    osport_rwlock_rdlock(&GlobalHndRWLock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Read lock acquired");


#define HandleUnlock() \
    osport_rwlock_unlock(&GlobalHndRWLock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Unlocked rwlock");


/* WP1746: integration of a 200kb buffer to handle SOAP responses to requests*/

typedef struct _SoapRespBufferStruct
{
    char * buffer;
    size_t size;
    osport_rwlock_t lock;

}SoapRespBufferStruct;


extern SoapRespBufferStruct gSoapRespBufferStruct;


#define BufferLock()  \
    osport_rwlock_wrlock(&gSoapRespBufferStruct.lock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Soap Response buffer locked");

#define BufferUnlock() \
    osport_rwlock_unlock(&gSoapRespBufferStruct.lock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Soap Response buffer unlocked");

/* NDS: WP1746: integration of a 200kb buffer to handle SOAP responses to requests: end */


/* NDS: WP1384: start */
typedef struct _AsyncDownloadItem
{
    char *url;
    SYSTEMUTIL_CTX_Context client_context;
    UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb;
    void *cookie;

}AsyncDownloadItem;
/* NDS: WP1384: end */

typedef struct _RegisteredProperties
{
    char *cli_user_agent;
    char *accept_language;

    char *server_header;
    /*NDS: CQ1726402 & 1732889: start*/
    /* when box is in DEVICE mode */
    char *clientFilter[FILTER_MAX];            /*Filter network CLIENTs using client filter strings*/
    char *clientDomainIDFilter[FILTER_MAX];    /*Filter network CLIENTs on Domain -ID*/
    int NbClientFilterStrings;                 /*Number of client filters added by applications*/
    int NbClientDomainIDFilterStrings;         /*Number of domain-IDs added by applications to filter DEVICEs*/

    /* when box is in client mode */
    char *deviceFilter[FILTER_MAX];            /*Filter network DEVICEs using device filter strings*/
    char *deviceDomainIDFilter[FILTER_MAX];    /*Filter network DEVICEs on Domain -ID*/
    int NbDeviceFilterStrings;                 /*Number of device filters added by applications*/
    int NbDeviceDomainIDFilterStrings;         /*Number of domain-IDs added by applications to filter DEVICEs*/
    /*NDS: CQ1726402 & 1732889: end*/

    osport_rwlock_t lock;

}RegisteredProperties;

extern RegisteredProperties gRegisteredProperties;


#define LOCK_PROP_MUTEX() \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "about to lock properties mutex"); \
    osport_rwlock_wrlock(&gRegisteredProperties.lock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "locked properties mutex");

#define UNLOCK_PROP_MUTEX() \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "about to UNlock properties mutex"); \
    osport_rwlock_unlock(&gRegisteredProperties.lock); \
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__, "Unlocked properties mutex");

/**************************************************************************
 * Function: GetDeviceFilterStrings
 *
 * Parameters:
 *    OUT  int NbStrings: Number of device filter added for all UPNP CLIENTS.
 *
 * Description:
 *    This function returns the array of device filter character strings that applied for all the UPNP devices
 *
 * Return Values: char **
 *
 ***************************************************************************/

char **GetDeviceFilterStrings(int *NbStrings);

/**************************************************************************
 * Function: GetDomain_IdStrings
 *
 * Parameters:
 *    OUT  int NbStrings: Number of domain-Id filters added for all UPNP DEVICE.
 *
 * Description:
 *    This function returns the array of domain-Id character strings that applied for all the UPNP devices
 *
 * Return Values: char **
 *
 ***************************************************************************/

char **GetDomain_IdStrings(int *NbStrings);

bool CheckServerDescription(const char *server_desc, int length);

char * GetInternalUserAgent(void);
char * GetServerHeader(void);
void UpnpFreePropStructure(void);

int GetDeviceFilterNumber(void);

int CheckDeviceFiltering(const char *header);

/*************************************************************************
* Function: GetClientFilterNumber
*
* Parameters:
*      void
*
* Description:
*    This function returns the number of client filters set on server.
*
* Return Values:
*    INT: number of clientFilters set by application to filter clients in network.

*************************************************************************/
int GetClientFilterNumber(void);


/**************************************************************************
 * Function: CheckObjectFiltering
 *
 * Parameters:
 *    IN  char * header: HTTP header value of USER-AGENT or SERVER depending on CLIENT/DEVICE
 *    IN  Type: device Type (either DEV_HND or CLI_HND)
 *
 * Description:
 *    This function does the filtering of domain-Id and device/client filtering from header data.
 *
 * Return Values: bool
 *    TRUE: when found matching string in header
 *    FALSE: when no match found.
 *
 ***************************************************************************/

int CheckObjectFiltering(const char *header, Upnp_Handle_Type type);



/* NDS: WP1784: end */


/*!
 * \brief Get client handle info.
 *
 * \note The logic around the use of this function should be revised.
 *
 * \return HND_CLIENT, HND_INVALID
 */
Upnp_Handle_Type GetClientHandleInfo(
    /*! [in] client handle pointer (key for the client handle structure). */
    int *client_handle_out, 
    /*! [out] Client handle structure passed by this function. */
    struct Handle_Info **HndInfo);

/*!
 * \brief Retrieves the device handle and information of the first device of
 *     the address family spcified.
 *
 * \return HND_DEVICE or HND_INVALID
 */
Upnp_Handle_Type GetDeviceHandleInfo(
    /*! [in] Address family. */
    const int AddressFamily,
    /*! [out] Device handle pointer. */
    int *device_handle_out, 
    /*! [out] Device handle structure passed by this function. */
    struct Handle_Info **HndInfo);

/*!       NDS: WP1706: start
 * \brief Retrieves the device handle and information of the first device of
 *     the address family spcified.
 *     
 *
 * \return HND_DEVICE or HND_INVALID
 */
Upnp_Handle_Type GetDeviceHandleInfoBis(
    /*! [in] Address family. */
    const int AddressFamily,
    /*! [out] Device handle pointer. */
    int device_handle_in,
    /*! [out] Device handle structure passed by this function. */
    struct Handle_Info **HndInfo);

/* NDS: WP1706: end */


extern char gIF_NAME[LINE_SIZE];
/*! INET_ADDRSTRLEN. */
extern char gIF_IPV4[22];
/*! INET6_ADDRSTRLEN. */
extern char gIF_IPV6[65];

extern char gIF_IPV6_ULA_GUA[INET6_ADDRSTRLEN];

extern unsigned gIF_INDEX;


extern unsigned short LOCAL_PORT_V4;
extern unsigned short LOCAL_PORT_V6;


/*! NLS uuid. */
extern Upnp_SID gUpnpSdkNLSuuid;


extern TimerThread gTimerThread;
extern ThreadPool gRecvThreadPool;
extern ThreadPool gSendThreadPool;
extern ThreadPool gMiniServerThreadPool;

/* NDS: CQ1017805: start */
typedef enum {
    UPNP_FUNCNAME_SUBSCRIBE,
    UPNP_FUNCNAME_UNSUBSCRIBE,
    UPNP_FUNCNAME_DK_NOTIFY,
    UPNP_FUNCNAME_QUERY,
    UPNP_FUNCNAME_ACTION,
    UPNP_FUNCNAME_STATUS,
    UPNP_FUNCNAME_DEVDESCRIPTION,
    UPNP_FUNCNAME_SERVDESCRIPTION,
    UPNP_FUNCNAME_MINISERVER,
    UPNP_FUNCNAME_RENEW_SUBS
} UpnpFunName;
/* NDS: CQ1017805: end */

struct  UpnpNonblockParam 
{ 
    UpnpFunName  FunName;
    int   Handle;
    int   TimeOut;
    char  VarName[NAME_SIZE];
    char  NewVal[NAME_SIZE];
    char  DevType[NAME_SIZE];
    char  DevId[NAME_SIZE];
    char  ServiceType[NAME_SIZE];
    char  ServiceVer[NAME_SIZE];
    char  Url[NAME_SIZE];
    Upnp_SID   SubsId;
    char  *Cookie;
    Upnp_FunPtr Fun;
    SYSTEMUTIL_XML_Document_t Header;
    SYSTEMUTIL_XML_Document_t Act;
    struct DevDesc *Devdesc;
};


extern virtualDirList *pVirtualDirList;
extern struct VirtualDirCallbacks virtualDirCallback;


typedef enum {
    WEB_SERVER_DISABLED,
    WEB_SERVER_ENABLED
} WebServerState;


#define E_HTTP_SYNTAX -6


/*!
 * \brief Retrieve interface information and keep it in global variables.
 * If NULL, we'll find the first suitable interface for operation.
 *
 * The interface must fulfill these requirements:
 * \li Be UP.
 * \li Not be LOOPBACK.
 * \li Support MULTICAST.
 * \li Have a valid IPv4 or IPv6 address.
 *
 * We'll retrieve the following information from the interface:
 * \li gIF_NAME -> Interface name (by input or found).
 * \li gIF_IPV4 -> IPv4 address (if any).
 * \li gIF_IPV6 -> IPv6 address (if any).
 * \li gIF_IPV6_ULA_GUA -> ULA or GUA IPv6 address (if any)
 * \li gIF_INDEX -> Interface index number.
 *
 * \return UPNP_E_SUCCESS on success.
 */
int UpnpGetIfInfo(
    /*! [in] Interface name (can be NULL). */
    const char *IfName);


void UpnpThreadDistribution(struct UpnpNonblockParam * Param);


/*!
 * \brief This function is a timer thread scheduled by UpnpSendAdvertisement
 * to the send advetisement again.
 */
void AutoAdvertise(
    /*! [in] Information provided to the thread. */
    void *input); 


/*!
 * \brief Get local IP address.
 *
 * Gets the ip address for the DEFAULT_INTERFACE interface which is up and not
 * a loopback. Assumes at most MAX_INTERFACES interfaces
 *
 * \return UPNP_E_SUCCESS  if successful or UPNP_E_INIT.
 */
int getlocalhostname(
    /*! [out] IP address of the interface. */
    char *out,
    /*! [in] Length of the output buffer. */
    size_t out_len);


/*!
 * \brief Print handle info.
 *    
 * \return UPNP_E_SUCCESS if successful, otherwise returns appropriate error.
 */
int PrintHandleInfo(
    /*! [in] Handle index. */
    UpnpClient_Handle Hnd);

/*!
 * \brief destroys the AsyncDownloadItem structure
 *
 * \return void
 */

/* NDS: WP1384: start */
void free_AsyncDownloadItem(AsyncDownloadItem * downloadItem);
/* NDS: WP1384: end */

extern WebServerState bWebServerState;

/* function to convert the node to a string in UPnP context */
DOMString UpnpNodetoString(SYSTEMUTIL_XML_Node_t doc);

/* NDS: CQ1012768: start */
/* function is redundant with UpnpSetMaxContentLength, so not necessary */

#ifdef UNUSED_UPNP_CODE

/*!
 * \deprecated Use \b UpnpSetMaxContentLength instead.
 *
 * Warning: the Handle argument provided here is not used, so the effect
 * of this function is global to the SDK (= same as \b UpnpSetMaxContentLength).
 */
EXPORT_SPEC int UpnpSetContentLength(
    /*! [in] The handle of the device instance for which the coincoming content
     * length needs to be set. */
    UpnpClient_Handle Hnd,
    /*! [in] Permissible content length */
    IN size_t contentLength
    );
#endif /* NDS: CQ1012768: end */



#endif /* UPNPAPI_H */

