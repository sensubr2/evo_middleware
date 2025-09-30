/*******************************************************************************
 *
 * Copyright (c) 2000-2003 Intel Corporation 
 * All rights reserved. 
 *
 * Redistribution and use in source and binary forms, with or without 
 * modification, are permitted provided that the following conditions are met: 
 *
 * - Redistributions of source code must retain the above copyright notice, 
 * this list of conditions and the following disclaimer. 
 * - Redistributions in binary form must reproduce the above copyright notice, 
 * this list of conditions and the following disclaimer in the documentation 
 * and/or other materials provided with the distribution. 
 * - Neither name of Intel Corporation nor the names of its contributors 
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

/*!
 * \addtogroup UPnPAPI
 * 
 * @{
 * 
 * \file
 */

//File upnpapi.c
#include "config.h"
#include <assert.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "upnp_logs.h"

#ifndef WIN32_OLD
 #include <sys/socket.h>
 #include <netinet/in.h>
 #include <arpa/inet.h>

 #ifndef SPARC_SOLARIS
// #include <linux/if.h>
  #include <net/if.h>
 #else
  #include <fcntl.h>
  #include <net/if.h>
  #include <sys/sockio.h>
 #endif
#ifndef STBS
 #include <sys/ioctl.h>
 #include <sys/utsname.h>
#endif
#include <unistd.h>
#endif
#include "ThreadPool.h"
#include "upnpapi.h"
#include "httpreadwrite.h"
#include "ssdplib.h"
#include "soaplib.h"
#include "membuffer.h"
#include "httpreadwrite.h"
#include "uuid.h"

// ************************************
//Needed for GENA
#include "gena.h"
#include "service_table.h"
#include "miniserver.h"
// *******************************************

/*
 ********************* */
#ifdef INTERNAL_WEB_SERVER
#include "webserver.h"
#include "urlconfig.h"
#endif // INTERNAL_WEB_SERVER
/*
 ****************** */


#ifndef IN6_IS_ADDR_GLOBAL
#define IN6_IS_ADDR_GLOBAL(a) \
        (((((__const uint8_t *) (a))[0] & htonl(0xff000000)) <= htonl(0x3f000000)   \
                && (((__const uint8_t *) (a))[0] & htonl(0xff000000)) >= htonl(0x20000000)))
#endif /* IS ADDR GLOBAL */

#ifndef IN6_IS_ADDR_ULA
#define IN6_IS_ADDR_ULA(a) \
        ((((__const uint32_t *) (a))[0] & htonl(0xfe000000)) \
        == htonl (0xfc000000))
#endif /* IS ADDR ULA */

/*! This structure is for virtual directory callbacks */
struct VirtualDirCallbacks virtualDirCallback;

/*! Pointer to the virtual directory list. */
virtualDirList *pVirtualDirList;

//Mutex to synchronize the subscription handling at the client side
#ifdef INCLUDE_CLIENT_APIS
osport_mutex_t GlobalClientSubscribeMutex;
#endif
// rwlock to synchronize handles (root device or control point handle)
    osport_rwlock_t GlobalHndRWLock;

/* NDS: WP1746: integration of a 200kb buffer to handle SOAP responses to requests*/
    SoapRespBufferStruct gSoapRespBufferStruct;
/* NDS: WP1746: end */

/* NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    RegisteredProperties gRegisteredProperties;
/* NDS: WP1784: end */


//Mutex to synchronize the uuid creation process
     osport_mutex_t gUUIDMutex;

 /*! Initialization mutex. */
     osport_mutex_t gSDKInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

     TimerThread gTimerThread;

/*! Send thread pool. */
    ThreadPool gSendThreadPool;

/*! Receive thread pool. */
    ThreadPool gRecvThreadPool;

/*! Mini server thread pool. */
    ThreadPool gMiniServerThreadPool;

/*! Flag to indicate the state of web server */
     WebServerState bWebServerState = WEB_SERVER_DISABLED;

/*! Static buffer to contain interface name. (extern'ed in upnp.h) */
char gIF_NAME[LINE_SIZE] = { '\0' };

/*! Static buffer to contain preferred interface name which will be used to route the UPNP data */
static char g_preferred_interface_name[16]={'\0'};

/*! Static buffer to contain interface IPv4 address. (extern'ed in upnp.h) */
char gIF_IPV4[22]/* INET_ADDRSTRLEN*/ = { '\0' };

/*! Static buffer to contain interface IPv6 address. (extern'ed in upnp.h) */
char gIF_IPV6[65]/* INET6_ADDRSTRLEN*/ = { '\0' };

/*! Static buffer to contain interface ULA or GUA IPv6 address. (extern'ed in upnp.h) */
char gIF_IPV6_ULA_GUA[INET6_ADDRSTRLEN] = { '\0' };

/*! Contains interface index. (extern'ed in upnp.h) */
unsigned gIF_INDEX = (unsigned)-1;

/*! local IPv4 port for the mini-server */
unsigned short LOCAL_PORT_V4;

/*! local IPv6 port for the mini-server */
unsigned short LOCAL_PORT_V6;

/*! UPnP device and control point handle table  */
#define NUM_HANDLE 10
static void *HandleTable[NUM_HANDLE];

/*! a local dir which serves as webserver root */
     extern membuffer gDocumentRootDir;

/*! Maximum content-length (in bytes) that the SDK will process on an incoming
 * packet. Content-Length exceeding this size will be not processed and
 * error 413 (HTTP Error Code) will be returned to the remote end point. */
size_t g_maxContentLength = DEFAULT_SOAP_MAX_CONTENT_LENGTH;

/*! Global variable to denote the state of Upnp SDK == 0 if uninitialized,
 * == 1 if initialized. */
     int UpnpSdkInit = 0;

/*! Global variable used in discovery notifications. */
/* NDS: CQ944993: start */
Upnp_SID gUpnpSdkNLSuuid ="";
/* NDS: CQ944993: end */

/* diag segment for UPNP part*/
     DIAG_LOG_uiSegmentId_t diag_upnp = 0U;


/*!
 * \brief (Windows Only) Initializes the Windows Winsock library.
 *
 * \return UPNP_E_SUCCESS on success, UPNP_E_INIT_FAILED on failure.
 */
static int WinsockInit(void)
{
    int retVal = UPNP_E_SUCCESS;
#ifdef WIN32_OLD
    WORD wVersionRequested;
    WSADATA wsaData;
    int err;

    wVersionRequested = MAKEWORD( 2, 2 );
    err = WSAStartup( wVersionRequested, &wsaData );
    if ( err != 0 ) {
        /* Tell the user that we could not find a usable */
        /* WinSock DLL.                                  */
        retVal = UPNP_E_INIT_FAILED;
        goto exit_function;
    }
    /* Confirm that the WinSock DLL supports 2.2.
     * Note that if the DLL supports versions greater
     * than 2.2 in addition to 2.2, it will still return
     * 2.2 in wVersion since that is the version we
     * requested. */
    if ( LOBYTE( wsaData.wVersion ) != 2 ||
            HIBYTE( wsaData.wVersion ) != 2 ) {
        /* Tell the user that we could not find a usable
         * WinSock DLL. */
        WSACleanup( );
        retVal = UPNP_E_INIT_FAILED; 
        goto exit_function;
    }
    /* The WinSock DLL is acceptable. Proceed. */
exit_function:
#else
#endif
    return retVal;
}

/*!
 * \brief Initializes the global mutexes used by the UPnP SDK.
 *
 * \return UPNP_E_SUCCESS on success or UPNP_E_INIT_FAILED if a mutex could not
 *     be initialized.
 */
static int UpnpInitMutexes(void)
{
#ifdef __CYGWIN__
        /* On Cygwin, pthread_mutex_init() fails without this memset. */
        /* TODO: Fix Cygwin so we don't need this memset(). */
        memset(&GlobalHndRWLock, 0, sizeof(GlobalHndRWLock));
#endif
    if( osport_rwlock_init( &GlobalHndRWLock, NULL, g_UPNP_context ) != 0 ) {
        return UPNP_E_INIT_FAILED;
    }

    if (osport_rwlock_init(&gUUIDMutex, NULL, g_UPNP_context) != 0) {
        return UPNP_E_INIT_FAILED;
    }
    /* initialize subscribe mutex. */
#ifdef INCLUDE_CLIENT_APIS
    if (osport_rwlock_init(&GlobalClientSubscribeMutex, NULL, g_UPNP_context) != 0) {
        return UPNP_E_INIT_FAILED;
    }
#endif

    /* NDS: WP1746: integration of a 200kb buffer to handle SOAP responses to requests */
    if(osport_rwlock_init(&gSoapRespBufferStruct.lock, NULL, g_UPNP_context) != 0){
        return UPNP_E_INIT_FAILED;
    }
    /* NDS: WP1746: end */

    return UPNP_E_SUCCESS;
}


/*!
 * \brief Initializes the global threadm pools used by the UPnP SDK.
 *
 * \return UPNP_E_SUCCESS on success or UPNP_E_INIT_FAILED if a mutex could not
 *     be initialized.
 */
static int UpnpInitThreadPools(void)
{
    int ret = UPNP_E_SUCCESS;

    /* NDS: CQ947254: start */
    /* attributes are set via the config file */
    if( ThreadPoolInit( &gSendThreadPool, NULL,"gSendThreadPool" ) != UPNP_E_SUCCESS ) {
        ret = UPNP_E_INIT_FAILED;
        goto exit_function;
    }

    if( ThreadPoolInit( &gRecvThreadPool, NULL, "gRecvThreadPool" ) != UPNP_E_SUCCESS ) {
        ret = UPNP_E_INIT_FAILED;
        goto exit_function;
    }

    if( ThreadPoolInit( &gMiniServerThreadPool, NULL, "gMiniServerThreadPool" ) != UPNP_E_SUCCESS ) {
        ret = UPNP_E_INIT_FAILED;
        goto exit_function;
    }
    /* NDS: CQ947254: end */

exit_function:
    if (ret != UPNP_E_SUCCESS) {
        UpnpSdkInit = 0;
        UpnpFinish();
        UpnpTerminateStack();
    }

    return ret;
}


/*!
 * \brief Performs the initial steps in initializing the UPnP SDK.
 *
 *    \li Winsock library is initialized for the process (Windows specific).
 *    \li The logging (for debug messages) is initialized.
 *    \li Mutexes, Handle table and thread pools are allocated and initialized.
 *    \li Callback functions for SOAP and GENA are set, if they're enabled.
 *    \li The SDK timer thread is initialized.
 *
 * \return UPNP_E_SUCCESS on success.
 */
static int UpnpInitPreamble(void)
{
    int retVal = UPNP_E_SUCCESS;
    int i;
    uuid_upnp nls_uuid;

    retVal = WinsockInit();
    if (retVal != UPNP_E_SUCCESS) {
        return retVal;
    }

#if 0 /*CQ1101908*/
    /* needed by SSDP or other parts. */
    srand( gettimeofday(NULL, NULL ) );      // needed by SSDP or other parts
#endif

    /* Initialize debug output. */
    retVal = UpnpInitLog();
    if (retVal != UPNP_E_SUCCESS) {
        /* UpnpInitLog does not return a valid UPNP_E_*. */
        return UPNP_E_INIT_FAILED;
    }

    UpnpPrintf( UPNP_INFO, API, __FILE__, __LINE__, "Inside UpnpInitPreamble\n" );

    /* Initialize SDK global mutexes. */
    retVal = UpnpInitMutexes();
    if (retVal != UPNP_E_SUCCESS) {
        return retVal;
    }

    /* Create the NLS uuid. */
    uuid_create(&nls_uuid);
    uuid_unpack(&nls_uuid, gUpnpSdkNLSuuid);

    /* Initializes the handle list. */
    HandleWriteLock();
    for (i = 0; i < NUM_HANDLE; ++i) {
        HandleTable[i] = NULL;
    }
    HandleUnlock();

    /* Initialize SDK global thread pools. */
    retVal = UpnpInitThreadPools();
    if (retVal != UPNP_E_SUCCESS) {
        return retVal;
    }

#if EXCLUDE_SOAP == 0
    SetSoapCallback( soap_device_callback );
#endif

#if EXCLUDE_GENA == 0
    SetGenaCallback( genaCallback );
#endif

    /* Initialize the SDK timer thread. */
    retVal = TimerThreadInit( &gTimerThread, &gSendThreadPool );
    if (retVal != UPNP_E_SUCCESS) {
        UpnpFinish();
        UpnpTerminateStack();
        return retVal;
    }

    return UPNP_E_SUCCESS;
}


/*!
 * \brief Finishes initializing the UPnP SDK.
 *    \li The MiniServer is started, if enabled.
 *    \li The WebServer is started, if enabled.
 * 
 * \return UPNP_E_SUCCESS on success or  UPNP_E_INIT_FAILED if a mutex could not
 *     be initialized.
 */
static int UpnpInitStartServers(
    /*! [in] Local Port to listen for incoming connections. */
    unsigned short DestPort)
{
    int retVal = 0;

    UPNP_LOG_FN_ENTRY("UpnpInitStartServers");

#if EXCLUDE_MINISERVER == 0
    LOCAL_PORT_V4 = DestPort;
    LOCAL_PORT_V6 = DestPort;
    retVal = StartMiniServer(&LOCAL_PORT_V4, &LOCAL_PORT_V6);
    if (retVal != UPNP_E_SUCCESS) {
        UPNP_LOG_FATAL(("Miniserver failed to start, returned %d", retVal));
        UpnpFinish(  );
        UpnpTerminateStack();
        return retVal;
    }
#endif

#if EXCLUDE_WEB_SERVER == 0
    membuffer_init(&gDocumentRootDir);
    retVal = UpnpEnableWebserver(WEB_SERVER_ENABLED);
    if (retVal != UPNP_E_SUCCESS) {
        UpnpFinish();
        UpnpTerminateStack();
        return retVal;
    }
#endif

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}

/* \brief SDP routing story US122867 :to set preferred interface name where co-existence is enabled */ 
void UpnpGetPreferredIfaceName(char * prefInterfacename)
{
    if(prefInterfacename != NULL)
    {
        if(strlen(g_preferred_interface_name) != 0)
        { 
            strcpy(prefInterfacename,g_preferred_interface_name);
        }
    }

}

/* NDS: WP786: need a CR for IGD process calls */
/*Additional parametre preferred interface name for projects where multiple interfaces can co exist is supported */ 
int UpnpInitEx(const char *HostIP, unsigned short DestPort, unsigned short ssdpPort, const char * prefInterfaceName, size_t g_Preferrred_Interface_Size)
{
    int ret = UPNP_E_SUCCESS;

    DIAG_DECLARE_FUNCTION("UpnpInitEx");

    /* check for given values */
    if( (ssdpPort == 0) || (DestPort == 0) || (ssdpPort == DestPort))
    {
        ret = UPNP_E_INTERNAL_ERROR;
        goto exit;
    }

    if(FALSE == osport_isInitialized())
    {
        UPNP_LOG_INFO(("OS port is not initialised, hence osport_init is called\n"));
        if(UPNP_E_SUCCESS != osport_init())
        {
            goto exit;
        }
    }

    if(strlen(prefInterfaceName) != 0)
    {
        strncpy(g_preferred_interface_name, prefInterfaceName, g_Preferrred_Interface_Size);
    }
    ret = UpnpInitCommon(HostIP);
    if(ret != UPNP_E_SUCCESS)
    {
        goto exit;
    }

    osport_mutex_lock(&gSDKInitMutex);

    /* overwrite port numbers */
    gConfFileData.miniserver_port = DestPort;
    gConfFileData.ssdp_port = ssdpPort;

    ret = UpnpInitStartServers(gConfFileData.miniserver_port);
    if (ret == UPNP_E_SUCCESS)
    {
        UpnpSdkInit = 1;
        UPNP_LOG_INFO(("Host Ip: %s Host Port: %d\n", gIF_IPV4, LOCAL_PORT_V4));
    }
    osport_mutex_unlock(&gSDKInitMutex);

exit:
    return ret;
}
/* NDS: WP786: end */


/* NDS: WP786: need a CR for IGD process calls */
int UpnpInitCommon(const char *HostIP)
{
    int retVal = UPNP_E_SUCCESS;
    SYSTEM_STATUS ret;

    /* Initializes the ithread library */

    DIAG_DECLARE_FUNCTION("UpnpInit");

    /* Check if we're already initialized. */
    if (UpnpSdkInit == 1) {
        retVal = UPNP_E_INIT;
        goto exit_function;
    }

    osport_mutex_lock(&gSDKInitMutex);

    /*initialisation of SYSTEMUTIL_XML*/
    if ( SYSTEMUTIL_XML_Init() != SYSTEMUTIL_STATUS_OK )
    {
        UpnpPrintf( UPNP_INFO, API, __FILE__, __LINE__, "-1-\n" );
        return UPNP_E_INIT_FAILED;
    }

    /* Perform initialization preamble. */
    retVal = UpnpInitPreamble();
    if (retVal != UPNP_E_SUCCESS) {
        goto exit_function;
    }

    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__,
        "UpnpInit with HostIP=%s\n",
        HostIP ? HostIP : "");

    /* Verify HostIP, if provided, or find it ourselves. */
    if (HostIP != NULL) {
        strncpy(gIF_IPV4, HostIP, sizeof(gIF_IPV4) - 1 );
    } else {
        if( getlocalhostname( gIF_IPV4, sizeof(gIF_IPV4) - 1 ) != UPNP_E_SUCCESS ) {
            retVal = UPNP_E_INIT_FAILED;
            goto exit_function;
        }
    }

    /* Set the UpnpSdkInit flag to 1 to indicate we're successfully initialized. */
    UpnpSdkInit = 1;

    /* NDS: WP1746: integration of a 200kb buffer to handle SOAP responses to requests*/
    gSoapRespBufferStruct.buffer = (char *)calloc(1, ( DEFAULT_SOAP_MAX_CONTENT_LENGTH * sizeof (char)) + 1U );
    gSoapRespBufferStruct.size = DEFAULT_SOAP_MAX_CONTENT_LENGTH;
    /* NDS: WP1746: end */

    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__,
        "Host Ip: %s Host Port: %d\n", gIF_IPV4,
        LOCAL_PORT_V4);

exit_function:
    osport_mutex_unlock(&gSDKInitMutex);

    return retVal;
}
/* NDS: WP786: end */

int UpnpInitializeStack( void )
{
    DIAG_DECLARE_FUNCTION("UpnpInitializeStack");

    if ( osport_init() != UPNP_E_SUCCESS )
    {
        UPNP_LOG_FN_EXIT(UPNP_E_INIT_FAILED);
        return UPNP_E_INIT_FAILED;
    }

    /* NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    (void)memset(&gRegisteredProperties, 0, sizeof(RegisteredProperties));

    if(osport_rwlock_init(&gRegisteredProperties.lock, NULL, g_UPNP_context) != 0)
    {
        return UPNP_E_INIT_FAILED;
    }
    /* NDS: WP1784: end */

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}

/* NDS: WP786: port number retrieval via config file */
int UpnpInit(const char *HostIP)

{
    int ret = UPNP_E_SUCCESS;

    DIAG_DECLARE_FUNCTION("UpnpInit");

    ret = UpnpInitCommon(HostIP);
    if(ret != UPNP_E_SUCCESS)
    {
        goto exit;
    }

    osport_mutex_lock(&gSDKInitMutex);

    ret = UpnpInitStartServers(gConfFileData.miniserver_port);
    if (ret == UPNP_E_SUCCESS)
    {
        UpnpSdkInit = 1;
        UPNP_LOG_INFO(("Host Ip: %s Host Port: %d\n", gIF_IPV4, LOCAL_PORT_V4));
    }
    osport_mutex_unlock(&gSDKInitMutex);

exit:
    return ret;
}
/* NDS: WP786: end */

#ifdef UPNP_ENABLE_IPV6
int UpnpInit2(const char *IfName, unsigned short DestPort)
{
    int retVal;

    DIAG_DECLARE_FUNCTION("UpnpInit2");
    // A FAIRE: ADE: ipv6 desactive
    if( UpnpSdkInit != 1 ) {
        return UPNP_E_FINISH;
    }
    DIAG_LOG_FN_ENTRY(diag_upnp);

    /* Initializes the ithread library */
    //ithread_initialize_library();

    osport_mutex_lock(&gSDKInitMutex);

    /* Check if we're already initialized. */
    if (UpnpSdkInit == 1) {
        retVal = UPNP_E_INIT;
        goto exit_function;
    }

    /* Perform initialization preamble. */
    retVal = UpnpInitPreamble();
    if (retVal != UPNP_E_SUCCESS) {
        goto exit_function;
    }

    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__,
        "UpnpInit2 with IfName=%s, DestPort=%d.\n",
        IfName ? IfName : "", DestPort);

    /* Retrieve interface information (Addresses, index, etc). */
    retVal = UpnpGetIfInfo( IfName );
    if (retVal != UPNP_E_SUCCESS) {
        goto exit_function;
    }

    /* Set the UpnpSdkInit flag to 1 to indicate we're successfully initialized. */
    UpnpSdkInit = 1;

    /* Finish initializing the SDK. */
    retVal = UpnpInitStartServers(DestPort);
    if (retVal != UPNP_E_SUCCESS) {
        UpnpSdkInit = 0;
        goto exit_function;
    }

exit_function:
    osport_mutex_unlock(&gSDKInitMutex);
    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#else
int UpnpInit2(const char *IfName, unsigned short DestPort)
{
   DIAG_DECLARE_FUNCTION("UpnpInit2");

   (void)IfName;
   (void)DestPort;

   if(UpnpSdkInit == 1)
   {
      UPNP_LOG_FATAL(("THIS API MUST NOT BE CALLED WITH FLAG UPNP_ENABLE_IPV6 DEACTIVATED.\n"));
   }

   return -1;
}
#endif

#ifdef DEBUG
/*!
 * \brief Prints thread pool statistics.
 */
void PrintThreadPoolStats(
    /*! [in] The thread pool. */
    ThreadPool *tp,
    /*! [in] The file name that called this function, use the macro
     * __FILE__. */
    const char *DbgFileName,
    /*! [in] The line number that the function was called, use the macro
     * __LINE__. */
    int DbgLineNo,
    /*! [in] The message. */
    const char *msg)
{
    ThreadPoolStats stats;
    ThreadPoolGetStats(tp, &stats);
    UpnpPrintf(UPNP_INFO, API, DbgFileName, DbgLineNo, 
        "%s\n"
        "High Jobs pending: %d\n"
        "Med Jobs Pending: %d\n"
        "Low Jobs Pending: %d\n"
        "Average wait in High Q in milliseconds: %lf\n"
        "Average wait in Med Q in milliseconds: %lf\n"
        "Average wait in Low Q in milliseconds: %lf\n"
        "Max Threads Used: %d\n"
        "Worker Threads: %d\n"
        "Persistent Threads: %d\n"
        "Idle Threads: %d\n"
        "Total Threads: %d\n"
        "Total Work Time: %lf\n"
        "Total Idle Time: %lf\n",
        msg,
        stats.currentJobsHQ,
        stats.currentJobsMQ,
        stats.currentJobsLQ,
        stats.avgWaitHQ,
        stats.avgWaitMQ,
        stats.avgWaitLQ,
        stats.maxThreads,
        stats.workerThreads,
        stats.persistentThreads,
        stats.idleThreads,
        stats.totalThreads,
        stats.totalWorkTime,
        stats.totalIdleTime);
}
#else
static UPNP_INLINE void PrintThreadPoolStats(ThreadPool *tp,
    const char *DbgFileName, int DbgLineNo, const char *msg)
{
    return;
    tp = tp;
    DbgFileName = DbgFileName;
    DbgLineNo = DbgLineNo;
    msg = msg;
}
#endif /* DEBUG */

int UpnpTerminateStack( void )
{
    if (UpnpSdkInit == 0)
    {
        DIAG_DECLARE_FUNCTION("UpnpTerminateStack");
    }

    /* NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    UpnpFreePropStructure();
    /* NDS: WP1784: end */

    osport_term();
    
    UpnpCloseLog();

    return UPNP_E_SUCCESS;
}

int UpnpFinish(void)
{
    int i = 0;
#ifdef INCLUDE_DEVICE_APIS
    UpnpDevice_Handle device_handle;
#endif
#ifdef INCLUDE_CLIENT_APIS
    UpnpClient_Handle client_handle;
#endif
    struct Handle_Info *temp;

     DIAG_DECLARE_FUNCTION("UpnpFinish");

 #ifdef DEBUG
     if (UpnpSdkInit == 0)
     {
        return UPNP_E_FINISH;
     }
 #endif
     DIAG_LOG_FN_ENTRY(diag_upnp);

    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;

    if (UpnpSdkInit == 1)
        UpnpPrintf( UPNP_INFO, API, __FILE__, __LINE__,
                    "UpnpFinish : UpnpSdkInit is ONE\n" );
    PrintThreadPoolStats(&gSendThreadPool, __FILE__, __LINE__,
        "Send Thread Pool");
    PrintThreadPoolStats(&gRecvThreadPool, __FILE__, __LINE__,
        "Recv Thread Pool");
    PrintThreadPoolStats(&gMiniServerThreadPool, __FILE__, __LINE__,
        "MiniServer Thread Pool");
    for (i = 1; i < NUM_HANDLE; i++)
    {
#ifdef INCLUDE_DEVICE_APIS
        if (GetHandleInfo( i, &temp) == HND_DEVICE)
            UpnpUnRegisterRootDevice(i);
#endif
#ifdef INCLUDE_CLIENT_APIS
        if (GetHandleInfo(i, &temp) == HND_CLIENT)
            UpnpUnRegisterClient(i);
    }
#endif
    TimerThreadShutdown( &gTimerThread );
    StopMiniServer(  );
    ThreadPoolShutdown(&gMiniServerThreadPool);
    PrintThreadPoolStats(&gMiniServerThreadPool, __FILE__, __LINE__,
        "MiniServer Thread Pool");

    /* NDS: CQ223450: start */
    ThreadPoolShutdown( &gRecvThreadPool );
    PrintThreadPoolStats(&gRecvThreadPool, __FILE__, __LINE__,
        "Send Thread Pool");

    ThreadPoolShutdown( &gSendThreadPool );
    PrintThreadPoolStats(&gSendThreadPool, __FILE__, __LINE__,
        "Recv Thread Pool");
    /* NDS: CQ223450: end */

#if EXCLUDE_WEB_SERVER == 0
    web_server_destroy();
#endif

#ifdef INCLUDE_CLIENT_APIS
    osport_mutex_destroy( &GlobalClientSubscribeMutex );
#endif
    osport_rwlock_destroy(&GlobalHndRWLock);
    osport_mutex_destroy( &gUUIDMutex );
    /* remove all virtual dirs */
    UpnpRemoveAllVirtualDirs(  );
    /* Clean-up ithread library resources */

    /* NDS: WP1746: integration of a 200kb buffer to handle SOAP responses to requests*/
    free(gSoapRespBufferStruct.buffer);
    osport_mutex_destroy( &gSoapRespBufferStruct.lock );
    /* NDS: WP1746: end */

#ifndef TIMERTHREAD_CODE_ORIGIN
    /* destroy timer mutex */
    osport_mutex_destroy( &gTimerThread.mutex );
#endif
    
    (void)SYSTEMUTIL_XML_Term();

    UpnpSdkInit = 0;

    return UPNP_E_SUCCESS;
}

unsigned short UpnpGetServerPort(void)
{
    DIAG_DECLARE_FUNCTION("UpnpGetServerPort");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return 0;
#endif

    DIAG_LOG_FN_ENTRY(diag_upnp);

    UPNP_LOG_FN_EXIT(LOCAL_PORT_V4);
    return LOCAL_PORT_V4;
}

#ifdef UPNP_ENABLE_IPV6
unsigned short UpnpGetServerPort6(void)
{
    DIAG_DECLARE_FUNCTION("UpnpGetServerPort6");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return 0;
#endif

    DIAG_LOG_FN_ENTRY(diag_upnp);

    UPNP_LOG_FN_EXIT(LOCAL_PORT_V6);
    return LOCAL_PORT_V6;
}
#else
unsigned short UpnpGetServerPort6(void)
{
   DIAG_DECLARE_FUNCTION("UpnpGetServerPort6");

   if(UpnpSdkInit == 1)
   {
      UPNP_LOG_FATAL(("THIS API MUST NOT BE CALLED WITH FLAG UPNP_ENABLE_IPV6 DEACTIVATED.\n"));
   }

   return 0xFFFFFFFFU;
}
#endif

char *UpnpGetServerIpAddress(void)
{
    DIAG_DECLARE_FUNCTION("UpnpGetServerIpAddress");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return 0;
#endif

    DIAG_LOG_FN_ENTRY(diag_upnp);

    UPNP_LOG_FN_EXIT(gIF_IPV4);

    return gIF_IPV4;
}

char *UpnpGetServerIp6Address(void)
{
    DIAG_DECLARE_FUNCTION("UpnpGetServerIp6Address");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return 0;
#endif

    DIAG_LOG_FN_ENTRY(diag_upnp);

    UPNP_LOG_FN_EXIT(gIF_IPV6);

    return gIF_IPV6;
}

char *UpnpGetServerUlaGuaIp6Address(void)
{
    DIAG_DECLARE_FUNCTION("UpnpGetServerUlaGuaIp6Address");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return 0;
#endif

    DIAG_LOG_FN_ENTRY(diag_upnp);

    UPNP_LOG_FN_EXIT(gIF_IPV6_ULA_GUA);
    return gIF_IPV6_ULA_GUA;
}

/*!
 * \brief Get a free handle.
 *
 * \return On success, an integer greater than zero or UPNP_E_OUTOF_HANDLE on
 *  failure.
 */
static int GetFreeHandle()
{
    /* Handle 0 is not used as NULL translates to 0 when passed as a handle */
    int i = 1;

    while (i < NUM_HANDLE && HandleTable[i] != NULL)
        ++i;
    if (i == NUM_HANDLE)
        return UPNP_E_OUTOF_HANDLE;
    else
        return i;
}

/*!
 * \brief Free handle.
 *
 * \return UPNP_E_SUCCESS if successful or UPNP_E_INVALID_HANDLE if not
 */
static int FreeHandle(
    /*! [in] Handle index. */
    int Upnp_Handle)
{
    int ret = UPNP_E_INVALID_HANDLE;

    UPNP_LOG_FN_ENTRY("FreeHandle");
    if (Upnp_Handle < 1 || Upnp_Handle >= NUM_HANDLE) {
        UPNP_LOG_WARN(("Handle %d is out of range", Upnp_Handle));
    } else if (HandleTable[Upnp_Handle] == NULL) {
        UPNP_LOG_WARN(("FreeHandle: HandleTable[%d] is NULL", Upnp_Handle));
    } else {
        free( HandleTable[Upnp_Handle] );
        HandleTable[Upnp_Handle] = NULL;
        ret = UPNP_E_SUCCESS;
    }

    UPNP_LOG_FN_EXIT(ret);
    return ret;
}

#ifdef INCLUDE_DEVICE_APIS
int UpnpRegisterRootDevice(
    const char *DescUrl,
    Upnp_FunPtr Fun,
    const void *Cookie,
    UpnpDevice_Handle *Hnd)
{
    struct Handle_Info *HInfo = NULL;
    int retVal = 0;
    int hasServiceTable = 0;
    char * l_u_agent = NULL;

    DIAG_DECLARE_FUNCTION("UpnpRegisterRootDevice");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    /*NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    if( ( l_u_agent = get_sdk_info(false)) == NULL)
    {
        UPNP_LOG_WARN(("UserAgent not registered, can't register any device yet !"));
        return UPNP_E_INVALID_PARAM;
    }
    free(l_u_agent);
    /* NDS: WP1784: end */


    HandleWriteLock();

    if (Hnd == NULL ||
        Fun == NULL ||
        DescUrl == NULL ||
        strlen(DescUrl) == 0) {
        retVal = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }

#ifdef UPNP_DEBUG_PARAMS
    UPNP_LOG_PARAMS(("param: descUrl = %s",DescUrl));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: = %x",Cookie));
#endif

    *Hnd = GetFreeHandle();
    if (*Hnd == UPNP_E_OUTOF_HANDLE) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    HInfo = (struct Handle_Info *)calloc(1, sizeof (struct Handle_Info));
    if (HInfo == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }
    HandleTable[*Hnd] = HInfo;

    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "Root device URL is %s\n", DescUrl );

    HInfo->aliasInstalled = 0;
    HInfo->TimerEventId = -1;
    HInfo->HType = HND_DEVICE;
    strncpy(HInfo->DescURL, DescUrl, sizeof(HInfo->DescURL) - 1 );
    HInfo->Callback = Fun;
    HInfo->Cookie = (void *)Cookie;
    HInfo->MaxAge = DEFAULT_MAXAGE;
    HInfo->DeviceList = NULL;
    HInfo->ServiceList = NULL;
    HInfo->DescDocument = NULL;
#ifdef INCLUDE_CLIENT_APIS
    ListInit(&HInfo->SsdpSearchList, NULL, NULL);
    HInfo->ClientSubList = NULL;
#endif /* INCLUDE_CLIENT_APIS */

    /* NDS: CQ232060 (UPNP_F46.4.REL): start */
    HInfo->MaxSubscriptions = 200;
    HInfo->MaxSubscriptionTimeOut = 43200;
    /* NDS: CQ232060 (UPNP_F46.4.REL): end */

    HInfo->DeviceAf = AF_INET;

    retVal = UpnpDownloadXmlDoc(HInfo->DescURL, &(HInfo->DescDocument));
    if (retVal != UPNP_E_SUCCESS) {
        UPNP_LOG_ERROR(("error downloading Document: %d",retVal));

#ifdef INCLUDE_CLIENT_APIS
        ListDestroy(&HInfo->SsdpSearchList, 0);
#endif /* INCLUDE_CLIENT_APIS */
        FreeHandle(*Hnd);
        goto exit_function;
    }
    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "UpnpRegisterRootDevice: Valid Description\n"
                         "UpnpRegisterRootDevice: DescURL : %s\n",
                         HInfo->DescURL );

        HInfo->DeviceList =
                SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument, (uint8_t *) "device" );
    if (!HInfo->DeviceList) {
#ifdef INCLUDE_CLIENT_APIS
        ListDestroy( &HInfo->SsdpSearchList, 0 );
#endif /* INCLUDE_CLIENT_APIS */
        SYSTEMUTIL_XML_Document_free( HInfo->DescDocument );
        FreeHandle( *Hnd );
        UPNP_LOG_ERROR(("No devices found for RootDevice"));
        retVal = UPNP_E_INVALID_DESC;
        goto exit_function;
    }

    HInfo->ServiceList = SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument,
                                           (uint8_t *) "serviceList" );
    if (!HInfo->ServiceList) {
        UPNP_LOG_INFO(("No services found for RootDevice !"));
    }

    /*
     * GENA SET UP
     */
    UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                         "UpnpRegisterRootDevice: Gena Check\n" );
    hasServiceTable = getServiceTable(
        (SYSTEMUTIL_XML_Node_t )HInfo->DescDocument,
        &HInfo->ServiceTable,
        HInfo->DescURL);
    if (hasServiceTable) {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice: GENA Service Table\n"
            "Here are the known services:\n");
        printServiceTable( &HInfo->ServiceTable, UPNP_ALL, API );
    } else {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                             "\nUpnpRegisterRootDevice: Empty service table\n" );
    }

    retVal = UPNP_E_SUCCESS;

exit_function:

    HandleUnlock();
    
    if(retVal == UPNP_E_SUCCESS)
    {
        /* Have to send byebye msg at startup of device */
        if (UPNP_E_SUCCESS != AdvertiseAndReply(-1, *Hnd, 0, (struct sockaddr *)NULL, (char *)NULL, 
                                                                        (char *)NULL, (char *)NULL, DEFAULT_MAXAGE)) {
            UPNP_LOG_WARN(("sending byebye failed"));
        }
    }

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_DEVICE_APIS */


/*!
 * \brief Fills the sockadr_in with miniserver information.
 */
static int GetDescDocumentAndURL(
    /* [in] pointer to server address structure. */
    Upnp_DescType descriptionType,
    /* [in] . */
    char *description,
    /* [in] . */
    int config_baseURL,
    /* [in] . */
    int AddressFamily,
    /* [out] . */
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    /* [out] . */
    char *descURL);

/*!
 * \brief Stores the device-description in web-server and returns a description-url
 */
static int GetDescDocumentAndURLEx(
    /* [in] pointer to server address structure. */
    Upnp_DescType descriptionType,
    /* [in] . */
    char *description,
    /* [in] . */
    char *app_url_header,
    /* [in] . */
    int config_baseURL,
    /* [in] . */
    int AddressFamily,
    /* [out] . */
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    /* [out] . */
    char *descURL);

#ifdef INCLUDE_DEVICE_APIS
int UpnpRegisterRootDevice2(
    Upnp_DescType descriptionType,
    const char *description_const,
    size_t bufferLen,   /* ignored */
    int config_baseURL,
    Upnp_FunPtr Fun,
    const void *Cookie,
    UpnpDevice_Handle *Hnd)
{
    return (UpnpRegisterRootDevice4(descriptionType, description_const, bufferLen, config_baseURL, Fun, Cookie, NULL, 0,Hnd));
}
#endif /* INCLUDE_DEVICE_APIS */


#ifdef INCLUDE_DEVICE_APIS
int UpnpRegisterRootDevice3(
    const char *DescUrl,
    Upnp_FunPtr Fun,
    const void *Cookie,
    UpnpDevice_Handle *Hnd,
    const int AddressFamily)
{
    struct Handle_Info *HInfo;
    int retVal = 0;
    int hasServiceTable = 0;
    int handler_index = 0;
    char *l_u_agent = NULL;

    DIAG_DECLARE_FUNCTION("UpnpRegisterRootDevice3");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
    {
        return UPNP_E_FINISH;
    }
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    /*NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    if( (l_u_agent = get_sdk_info(false)) == NULL)
    {
        UPNP_LOG_WARN(("UserAgent not registered, can't register any client yet !"));
        return UPNP_E_INVALID_PARAM;
    }
    free(l_u_agent);
    /* NDS: WP1784: end */


    HandleWriteLock();

    if (Hnd == NULL ||
        Fun == NULL ||
        DescUrl == NULL ||
        strlen(DescUrl) == 0 ||
        (AddressFamily != AF_INET && AddressFamily != AF_INET6)) {
        retVal = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }

    /* Test for already registered IPV6. IPV6 devices might register on multiple
     * IPv6 addresses (link local and GUA or ULA), so we must to check the
     * description URL in the HandleTable. */
    while (handler_index < NUM_HANDLE && HandleTable[handler_index] != NULL) {
        if (strcmp(((struct Handle_Info *)HandleTable[handler_index])->DescURL, DescUrl)) {
            retVal = UPNP_E_ALREADY_REGISTERED;
            goto exit_function;
        }
        handler_index++;
    }
    *Hnd = GetFreeHandle();
    if (*Hnd == UPNP_E_OUTOF_HANDLE) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }
    HInfo = (struct Handle_Info *)calloc(1, sizeof (struct Handle_Info));
    if (HInfo == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }
    HandleTable[*Hnd] = HInfo;
    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "Root device URL is %s\n", DescUrl);
    HInfo->aliasInstalled = 0;
    HInfo->TimerEventId = -1;
    HInfo->HType = HND_DEVICE;
    strncpy(HInfo->DescURL, DescUrl, sizeof(HInfo->DescURL) - 1 );
    HInfo->Callback = Fun;
    HInfo->Cookie = (void *)Cookie;
    HInfo->MaxAge = DEFAULT_MAXAGE;
    HInfo->DeviceList = NULL;
    HInfo->ServiceList = NULL;
    HInfo->DescDocument = NULL;
#ifdef INCLUDE_CLIENT_APIS
    ListInit(&HInfo->SsdpSearchList, NULL, NULL);
    HInfo->ClientSubList = NULL;
#endif /* INCLUDE_CLIENT_APIS */

    /* NDS: CQ232060 (UPNP_F46.4.REL): start */
    HInfo->MaxSubscriptions = 200;
    HInfo->MaxSubscriptionTimeOut = 43200;
    /* NDS: CQ232060 (UPNP_F46.4.REL): end */

    HInfo->DeviceAf = AddressFamily;
    retVal = UpnpDownloadXmlDoc(HInfo->DescURL, &(HInfo->DescDocument));
    if (retVal != UPNP_E_SUCCESS) {
#ifdef INCLUDE_CLIENT_APIS
        ListDestroy(&HInfo->SsdpSearchList, 0);
#endif /* INCLUDE_CLIENT_APIS */
        FreeHandle(*Hnd);
        goto exit_function;
    }
    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "UpnpRegisterRootDevice3: Valid Description\n"
        "UpnpRegisterRootDevice3: DescURL : %s\n",
        HInfo->DescURL);

    HInfo->ServiceList = SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument,
                                           (uint8_t *) "device" );
    if (!HInfo->DeviceList) {
#ifdef INCLUDE_CLIENT_APIS
        ListDestroy(&HInfo->SsdpSearchList, 0);
#endif /* INCLUDE_CLIENT_APIS */
        SYSTEMUTIL_XML_Document_free( HInfo->DescDocument );
        FreeHandle(*Hnd);
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice3: No devices found for RootDevice\n");
        retVal = UPNP_E_INVALID_DESC;
        goto exit_function;
    }

    HInfo->ServiceList = SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument,
                                           (uint8_t *) "serviceList" );
    if (!HInfo->ServiceList) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice3: No services found for RootDevice\n");
    }

    /*
     * GENA SET UP
     */
    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "UpnpRegisterRootDevice3: Gena Check\n" );
    hasServiceTable = getServiceTable(
        (SYSTEMUTIL_XML_Node_t)HInfo->DescDocument,
        &HInfo->ServiceTable,
        HInfo->DescURL);
    if (hasServiceTable) {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice3: GENA Service Table \n"
            "Here are the known services: \n" );
        printServiceTable(&HInfo->ServiceTable, UPNP_ALL, API);
    } else {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "\nUpnpRegisterRootDevice3: Empty service table\n");
    }

    retVal = UPNP_E_SUCCESS;

exit_function:

    HandleUnlock();

    if(retVal == UPNP_E_SUCCESS)
    {
        /* Have to send byebye msg at startup of device */
        if (UPNP_E_SUCCESS != AdvertiseAndReply(-1, *Hnd, 0, (struct sockaddr *)NULL, (char *)NULL, 
                                                                        (char *)NULL, (char *)NULL, DEFAULT_MAXAGE)) {
            UPNP_LOG_WARN(("sending byebye failed"));
        }
    }

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_DEVICE_APIS */

#ifdef INCLUDE_DEVICE_APIS
int UpnpRegisterRootDevice4(
        Upnp_DescType descriptionType,
        const char* description_const,
        size_t bufferLen,
        int config_baseURL,
        Upnp_FunPtr Fun,
        const void* Cookie,
        struct UPNP_Device_Prop *deviceProps,
        int numDeviceProps,
        UpnpDevice_Handle* Hnd)
    {
        struct Handle_Info *HInfo = NULL;
        int retVal = 0;
        int hasServiceTable = 0;
        char *description = (char *)description_const;
        char *l_u_agent = NULL;
        char *app_url_header = NULL;
        int l_index = 0;
    
        DIAG_DECLARE_FUNCTION("UpnpRegisterRootDevice2");
#ifdef DEBUG
        if (UpnpSdkInit != 1)
            return UPNP_E_FINISH;
#endif
        DIAG_LOG_FN_ENTRY(diag_upnp);
    
        /*NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
        if( (l_u_agent = get_sdk_info(false)) == NULL)
        {
            UPNP_LOG_WARN(("UserAgent not registered, can't register any client yet !"));
            return UPNP_E_INVALID_PARAM;
        }
        free(l_u_agent);
        /* NDS: WP1784: end */
    
    
        HandleWriteLock();
    
        if (Hnd == NULL || Fun == NULL) {
            retVal = UPNP_E_INVALID_PARAM;
            goto exit_function;
        }
    
#ifdef UPNP_DEBUG_PARAMS
        UPNP_LOG_PARAMS(("param: descriptionType = %x",descriptionType));
        UPNP_LOG_PARAMS(("param: description_const = %s",description_const));
        UPNP_LOG_PARAMS(("param: bufferLen = %u",bufferLen));
        UPNP_LOG_PARAMS(("param: config_baseURL = %d",config_baseURL));
        UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
        UPNP_LOG_PARAMS(("param: Cookie = %x",Cookie));
        UPNP_LOG_PARAMS(("param: numDeviceProps = %d", numDeviceProps));
#endif
    
        *Hnd = GetFreeHandle();
        if (*Hnd == UPNP_E_OUTOF_HANDLE) {
            retVal = UPNP_E_OUTOF_MEMORY;
            goto exit_function;
        }
    
        HInfo = (struct Handle_Info *)malloc(sizeof (struct Handle_Info));
        if (HInfo == NULL) {
            retVal = UPNP_E_OUTOF_MEMORY;
            goto exit_function;
        }
        HandleTable[*Hnd] = HInfo;
    
        /* prevent accidental removal of a non-existent alias */
        HInfo->aliasInstalled = 0;
    
        /* Extract the Application URL if set in Device Props */
        if (numDeviceProps != 0 && deviceProps != NULL)
        {
            for (l_index = 0; l_index < numDeviceProps; l_index++)
            {
                if (deviceProps[l_index].type == UPNP_DevicePropertyType_App_url_http_resp_header)
                {
                    app_url_header = deviceProps[l_index].string[0];
                    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                               "UpnpRegisterRootDevice4: Valid Application URL Property Set: [%s]\n",
                               app_url_header);
                    break;
                }
            }
        }
        
        retVal = GetDescDocumentAndURLEx(
            descriptionType, description, app_url_header,
            config_baseURL, AF_INET,
            &HInfo->DescDocument, HInfo->DescURL);
        if (retVal != UPNP_E_SUCCESS) {
            FreeHandle(*Hnd);
            goto exit_function;
        }
    
        HInfo->aliasInstalled = config_baseURL != 0;
        HInfo->TimerEventId = -1;
        HInfo->HType = HND_DEVICE;
        HInfo->Callback = Fun;
        HInfo->Cookie = (void *)Cookie;
        HInfo->MaxAge = DEFAULT_MAXAGE;
        HInfo->DeviceList = NULL;
        HInfo->ServiceList = NULL;
#ifdef INCLUDE_CLIENT_APIS
        ListInit(&HInfo->SsdpSearchList, NULL, NULL);
        HInfo->ClientSubList = NULL;
#endif /* INCLUDE_CLIENT_APIS */
    
        /* NDS: CQ232060 (UPNP_F46.4.REL): start */
        HInfo->MaxSubscriptions = 200;
        HInfo->MaxSubscriptionTimeOut = 43200;
        /* NDS: CQ232060 (UPNP_F46.4.REL): end */
    
        HInfo->DeviceAf = AF_INET;
    
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice2: Valid Description\n"
            "UpnpRegisterRootDevice2: DescURL : %s\n",
            HInfo->DescURL);
    
        HInfo->DeviceList =
                SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument, (uint8_t *) "device" );
        if (!HInfo->DeviceList) {
#ifdef INCLUDE_CLIENT_APIS
            ListDestroy(&HInfo->SsdpSearchList, 0);
#endif /* INCLUDE_CLIENT_APIS */
            SYSTEMUTIL_XML_Document_free( HInfo->DescDocument );
#ifdef INTERNAL_WEB_SERVER
            /* NDS: WP1706: start */
            if (HInfo->aliasInstalled)
            {
                /* clean the alias element */
                web_server_clean_alias(&HInfo->DescURL);
            }
            /* NDS: WP1706: end */
#endif /* INTERNAL_WEB_SERVER */
            FreeHandle(*Hnd);
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                "UpnpRegisterRootDevice2: No devices found for RootDevice\n" );
            retVal = UPNP_E_INVALID_DESC;
            goto exit_function;
        }
    
        HInfo->ServiceList = SYSTEMUTIL_XML_Document_getElementsByTagName( HInfo->DescDocument,
                                               (uint8_t *) "serviceList" );
        if (!HInfo->ServiceList) {
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                "UpnpRegisterRootDevice2: No services found for RootDevice\n");
        }
    
        /*
         * GENA SET UP
         */
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "UpnpRegisterRootDevice2: Gena Check\n" );
        hasServiceTable = getServiceTable(
            (SYSTEMUTIL_XML_Node_t)HInfo->DescDocument,
            &HInfo->ServiceTable,
            HInfo->DescURL);
        if (hasServiceTable) {
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                "UpnpRegisterRootDevice2: GENA Service Table\n"
                "Here are the known services: \n");
            printServiceTable(&HInfo->ServiceTable, UPNP_ALL, API);
        } else {
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                "\nUpnpRegisterRootDevice2: Empty service table\n");
        }
    
        retVal = UPNP_E_SUCCESS;
    
    exit_function:
    
        HandleUnlock();
    
        if(retVal == UPNP_E_SUCCESS)
        {
            /* Have to send byebye msg at startup of device */
            if (UPNP_E_SUCCESS != AdvertiseAndReply(-1, *Hnd, 0, (struct sockaddr *)NULL, (char *)NULL, 
                                                                            (char *)NULL, (char *)NULL, DEFAULT_MAXAGE)) {
                UPNP_LOG_WARN(("sending byebye failed"));
            }
        }
    
        UPNP_LOG_FN_EXIT(retVal);
        return retVal;
        bufferLen = bufferLen;
    }


#endif /* INCLUDE_DEVICE_APIS */


#ifdef INCLUDE_DEVICE_APIS
int UpnpUnRegisterRootDevice(UpnpDevice_Handle Hnd)
{
    int retVal = 0;
    struct Handle_Info *HInfo = NULL;

    DIAG_DECLARE_FUNCTION("UpnpUnRegisterRootDevice");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
#endif

#if EXCLUDE_GENA == 0
        if( genaUnregisterDevice( Hnd ) != UPNP_E_SUCCESS )
        return UPNP_E_INVALID_HANDLE;
#endif

    HandleWriteLock(  );
    if( GetHandleInfo( Hnd, &HInfo ) == UPNP_E_INVALID_HANDLE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

#if EXCLUDE_SSDP == 0
    retVal = AdvertiseAndReply(-1, Hnd, 0, (struct sockaddr *)NULL,
        (char *)NULL, (char *)NULL, (char *)NULL,
        HInfo->MaxAge);

    NDS_TimerThreadRemove( &gTimerThread, HInfo->TimerEventId, NULL );
#endif

    HandleWriteLock(  );
    if( GetHandleInfo( Hnd, &HInfo ) == UPNP_E_INVALID_HANDLE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    SYSTEMUTIL_XML_NodeList_free( HInfo->DeviceList );
    SYSTEMUTIL_XML_NodeList_free( HInfo->ServiceList );
    SYSTEMUTIL_XML_Document_free( HInfo->DescDocument );

#ifdef INCLUDE_CLIENT_APIS
    ListDestroy( &HInfo->SsdpSearchList, 0 );
#endif /* INCLUDE_CLIENT_APIS */
#ifdef INTERNAL_WEB_SERVER

    /* NDS: WP1706: start */
    if (HInfo->aliasInstalled)
    {
        /* clean the alias element */
        web_server_clean_alias(&HInfo->DescURL);
    }
    /* NDS: WP1706: end */

#endif /* INTERNAL_WEB_SERVER */

    FreeHandle(Hnd);
    HandleUnlock();

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_DEVICE_APIS */

#ifdef INCLUDE_CLIENT_APIS
int UpnpRegisterClient(Upnp_FunPtr Fun, const void *Cookie,
    UpnpClient_Handle *Hnd)
{
    struct Handle_Info *HInfo;
    int ret = UPNP_E_SUCCESS;
    char *l_u_agent = NULL;

    DIAG_DECLARE_FUNCTION("UpnpRegisterClient");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
           "Inside UpnpRegisterClient \n");
    if (Fun == NULL || Hnd == NULL)
        return UPNP_E_INVALID_PARAM;

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie = %x",Cookie));
#endif

    /*NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */
    if( (l_u_agent = get_sdk_info(true)) == NULL)
    {
        UPNP_LOG_WARN(("UserAgent not registered, can't register any client yet !"));
        HandleUnlock();
        return UPNP_E_INVALID_PARAM;
    }
    free(l_u_agent);
    /* NDS: WP1784: end */


    HandleWriteLock();

    if ((*Hnd = GetFreeHandle()) == UPNP_E_OUTOF_HANDLE) {
        HandleUnlock();
        return UPNP_E_OUTOF_MEMORY;
    }

    HInfo = (struct Handle_Info *)malloc(sizeof(struct Handle_Info));
    if (HInfo == NULL) {
        HandleUnlock();
        return UPNP_E_OUTOF_MEMORY;
    }
    HInfo->HType = HND_CLIENT;
    HInfo->Callback = Fun;
    HInfo->Cookie = (void *)Cookie;
    HInfo->ClientSubList = NULL;
    ListInit(&HInfo->SsdpSearchList, NULL, NULL);
#ifdef INCLUDE_DEVICE_APIS
    HInfo->MaxAge = 0;

    /* NDS: CQ232060 (UPNP_F46.4.REL): start */
    HInfo->MaxSubscriptions = 200;
    HInfo->MaxSubscriptionTimeOut = 43200;
    /* NDS: CQ232060 (UPNP_F46.4.REL): end */

#endif
    HandleTable[*Hnd] = HInfo;
    HandleUnlock();

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}
#endif /* INCLUDE_CLIENT_APIS */

#ifdef INCLUDE_CLIENT_APIS
int UpnpUnRegisterClient(UpnpClient_Handle Hnd)
{
    struct Handle_Info *HInfo;
    ListNode *node = NULL;
    SsdpSearchArg *searchArg = NULL;

    DIAG_DECLARE_FUNCTION("UpnpUnRegisterClient");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
#endif


#if EXCLUDE_GENA == 0
    if (genaUnregisterClient(Hnd) != UPNP_E_SUCCESS)
        return UPNP_E_INVALID_HANDLE;
#endif
    HandleWriteLock();
    if (GetHandleInfo(Hnd, &HInfo) == UPNP_E_INVALID_HANDLE) {
        HandleUnlock();
        return UPNP_E_INVALID_HANDLE;
    }
    /* clean up search list */
    node = ListHead(&HInfo->SsdpSearchList);
    while (node != NULL) {
        searchArg = (SsdpSearchArg *) node->item;
        if (searchArg) {
            free(searchArg->searchTarget);
            free(searchArg);
        }
        ListDelNode(&HInfo->SsdpSearchList, node, 0);
        node = ListHead(&HInfo->SsdpSearchList);
    }
    ListDestroy(&HInfo->SsdpSearchList, 0);
    FreeHandle(Hnd);
    HandleUnlock();


    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}
#endif /* INCLUDE_CLIENT_APIS */

#ifdef INCLUDE_DEVICE_APIS
#ifdef INTERNAL_WEB_SERVER
/*!
 * \brief Determines alias for given name which is a file name or URL.
 *
 * \return UPNP_E_SUCCESS on success, nonzero on failure.
 */
static int GetNameForAlias(
    /*! [in] Name of the file. */
    char *name,
    /*! [out] Pointer to alias string. */
    char **alias)
{
    char *ext;
    char *al;

    ext = strrchr( name, '.' );
    if( ext == NULL || strcasecmp( ext, ".xml" ) != 0 ) {
        return UPNP_E_EXT_NOT_XML;
    }

    al = strrchr( name, '/' );
    if( al == NULL ) {
        *alias = name;
    } else {
        *alias = al;
    }

    return UPNP_E_SUCCESS;
}

/*!
 * \brief Fill the sockadr with IPv4 miniserver information.
 */
static void get_server_addr(
    /*! [out] pointer to server address structure. */
    struct sockaddr *serverAddr)
{
    struct sockaddr_in* sa4 = (struct sockaddr_in*)serverAddr;

    memset( serverAddr, 0, sizeof(struct sockaddr_storage) );

    sa4->sin_family = AF_INET;
    inet_pton( AF_INET, gIF_IPV4, &sa4->sin_addr );
    sa4->sin_port = htons( LOCAL_PORT_V4 );
}

/*!
 * \brief Fill the sockadr with IPv6 miniserver information.
 */
static void get_server_addr6(
    /*! [out] pointer to server address structure. */
    struct sockaddr *serverAddr)
{
    struct sockaddr_in6* sa6 = (struct sockaddr_in6*)serverAddr;

    memset( serverAddr, 0, sizeof(struct sockaddr_storage) );

    sa6->sin6_family = AF_INET6;
    inet_pton(AF_INET6, gIF_IPV6, &sa6->sin6_addr );
    sa6->sin6_port = htons( LOCAL_PORT_V6 );
}


static int GetDescDocumentAndURL(
    Upnp_DescType descriptionType,
    char *description,
    int config_baseURL,
    int AddressFamily,
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    char *descURL)
{
    GetDescDocumentAndURLEx(descriptionType, description, NULL, config_baseURL, AddressFamily, xmlDoc, descURL);
}

static int GetDescDocumentAndURLEx(
    Upnp_DescType descriptionType,
    char *description,
    char *app_url_header,
    int config_baseURL,
    int AddressFamily,
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    char *descURL)
{
    int retVal = 0;
    char *membuf = NULL;
    char aliasStr[LINE_SIZE]="";
    char *temp_str = NULL;
    FILE *fp = NULL;
    size_t fileLen;
    size_t num_read;
    time_t last_modified;
    struct stat file_info;
    struct sockaddr_storage serverAddr;
    SYSTEM_STATUS l_ret;
    struct timeval tv;
    static int l_i = 0;

    if( description == NULL )
        return UPNP_E_INVALID_PARAM;
    /* non-URL description must have configuration specified */
    if (descriptionType != UPNPREG_URL_DESC && !config_baseURL)
        return UPNP_E_INVALID_PARAM;
    /* Get XML doc and last modified time */
    if( descriptionType == UPNPREG_URL_DESC ) {
        retVal = UpnpDownloadXmlDoc(description, xmlDoc);
        if (retVal != UPNP_E_SUCCESS)
            return retVal;
        gettimeofday(&tv, NULL);
        last_modified = tv.tv_sec;
    } else if( descriptionType == UPNPREG_FILENAME_DESC ) {
        retVal = stat( description, &file_info );
        if (retVal == -1)
            return UPNP_E_FILE_NOT_FOUND;
        fileLen = (size_t)file_info.st_size;
        last_modified = file_info.st_mtime;
        fp = fopen(description, "rb");
        if (fp == NULL)
            return UPNP_E_FILE_NOT_FOUND;
        membuf = (char *)malloc(fileLen + 1);
        if (membuf == NULL) {
            fclose(fp);
            return UPNP_E_OUTOF_MEMORY;
        }
        num_read = fread( membuf, 1, fileLen, fp );
        if( num_read != fileLen ) {
            fclose( fp );
            free( membuf );
            return UPNP_E_FILE_READ_ERROR;
        }
        membuf[fileLen] = 0;
        fclose( fp );
        l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) membuf, xmlDoc, g_UPNP_context );
        free( membuf );
    } else if( descriptionType == UPNPREG_BUF_DESC ) {
        gettimeofday(&tv, NULL);
        last_modified = tv.tv_sec;
        l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) description, xmlDoc, g_UPNP_context );
    } else {
        return UPNP_E_INVALID_PARAM;
    }

    if( l_ret != SYSTEMUTIL_STATUS_OK && descriptionType != UPNPREG_URL_DESC ) {
        if (l_ret == SYSTEMUTIL_STATUS_NO_MEMORY)
            return UPNP_E_OUTOF_MEMORY;
        else
            return UPNP_E_INVALID_DESC;
        }
    /* Determine alias */
    if( config_baseURL ) {
        if( descriptionType == UPNPREG_BUF_DESC ) {
            /* NDS: WP1706: start */
            snprintf(aliasStr,sizeof(aliasStr) - 1,"description%u.xml",l_i++);
        /* NDS: WP1706: end */
        } else {
            /* URL or filename */
            retVal = GetNameForAlias( description, &temp_str );
            if( retVal != UPNP_E_SUCCESS ) {
                SYSTEMUTIL_XML_Document_free( *xmlDoc );
                return retVal;
            }
            if( strlen( temp_str ) > ( LINE_SIZE - 1 ) ) {
                SYSTEMUTIL_XML_Document_free( *xmlDoc );
                free( temp_str );
                return UPNP_E_URL_TOO_BIG;
            }
            strncpy(aliasStr, temp_str, sizeof(aliasStr) - 1 );
        }
        if (AddressFamily == AF_INET) {
            get_server_addr((struct sockaddr *)&serverAddr);
        } else {
            get_server_addr6((struct sockaddr *)&serverAddr);
        }

        /* config */
        retVal =
            configure_urlbaseEx(*xmlDoc, (struct sockaddr *)&serverAddr,
                                    aliasStr, last_modified, app_url_header, descURL );
        if( retVal != UPNP_E_SUCCESS ) {
            SYSTEMUTIL_XML_Document_free( *xmlDoc );
            return retVal;
        }
    } else {
        /* Manual */
        if( strlen( description ) > ( LINE_SIZE - 1 ) ) {
            SYSTEMUTIL_XML_Document_free( *xmlDoc );
            return UPNP_E_URL_TOO_BIG;
        }
        strcpy( descURL, description );
    }

    assert( *xmlDoc != NULL );

    return UPNP_E_SUCCESS;
}


#else /* INTERNAL_WEB_SERVER */ /* no web server */
static int GetDescDocumentAndURL(
    Upnp_DescType descriptionType,
    char *description,
    int config_baseURL,
    int AddressFamily,
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    char *descURL)
{
    int retVal = 0;

    if (descriptionType != UPNPREG_URL_DESC || config_baseURL) {
        return UPNP_E_NO_WEB_SERVER;
    }

    if( description == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

    if( strlen( description ) > ( LINE_SIZE - 1 ) ) {
        return UPNP_E_URL_TOO_BIG;
    }
    strcpy( descURL, description );

    retVal = UpnpDownloadXmlDoc(description, xmlDoc);
    if (retVal != UPNP_E_SUCCESS) {
        return retVal;
    }

    return UPNP_E_SUCCESS;
}

static int GetDescDocumentAndURLEx(
    Upnp_DescType descriptionType,
    char *description,
    char *app_url_header,
    int config_baseURL,
    int AddressFamily,
    SYSTEMUTIL_XML_Document_t *xmlDoc,
    char *descURL)
{
    /* TODO: Implement GetDescDocumentAndURLEx when 'INTERNAL_WEB_SERVER' is not defined. */
    return (GetDescDocumentAndURL(descriptionType,description,config_baseURL,AddressFamily,xmlDoc,descURL));
}

#endif /* INTERNAL_WEB_SERVER */
#endif /* INCLUDE_DEVICE_APIS */


/*******************************************************************************
 *
 *                                  SSDP interface
 *
 ******************************************************************************/


#ifdef INCLUDE_DEVICE_APIS
#if EXCLUDE_SSDP == 0
int UpnpSendAdvertisement(UpnpDevice_Handle Hnd, int Exp)
{
    struct Handle_Info *SInfo = NULL;
    int retVal = 0,
     *ptrMx;
    int maxTime = 0, sendTime = 0;
    upnp_timeout *adEvent;
    ThreadPoolJob job;

     DIAG_DECLARE_FUNCTION("UpnpSendAdvertisement");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: Exp = %d",Exp));
#endif

        HandleWriteLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( Exp < 1 )
        Exp = DEFAULT_MAXAGE;
    SInfo->MaxAge = Exp;
    HandleUnlock(  );
    retVal = AdvertiseAndReply( 1, Hnd, 0, ( struct sockaddr * )NULL,
                                ( char * )NULL, ( char * )NULL,
                                ( char * )NULL, Exp );

    if( retVal != UPNP_E_SUCCESS )
        return retVal;
    ptrMx = ( int * )malloc( sizeof( int ) );
    if( ptrMx == NULL )
        return UPNP_E_OUTOF_MEMORY;
    adEvent = ( upnp_timeout * ) malloc( sizeof( upnp_timeout ) );

    if( adEvent == NULL ) {
        free( ptrMx );
        return UPNP_E_OUTOF_MEMORY;
    }
    *ptrMx = Exp;
    adEvent->handle = Hnd;
    adEvent->Event = ptrMx;

    HandleWriteLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) {
        HandleUnlock(  );
        free( adEvent );
        free( ptrMx );
        return UPNP_E_INVALID_HANDLE;
    }
#ifdef SSDP_PACKET_DISTRIBUTE
    TPJobInit( &job, ( start_routine ) AutoAdvertise, adEvent );
    TPJobSetFreeFunction( &job, ( free_routine ) free_upnp_timeout );
    TPJobSetPriority( &job, MED_PRIORITY );

    /* NDS: CQ578821: start */
    if(Exp > 1)
    {
        maxTime = Exp / 2;
    }
    else
    {
        maxTime = 1;
    }

    /* random ratio between half of the exp and -half minus 20%- of the exp */
    sendTime = maxTime - ( ( maxTime * (rand() % 20 )) / 100);
    /* NDS: CQ578821: end */

    if( ( retVal = TimerThreadSchedule( &gTimerThread, sendTime,
                                        REL_SEC, &job, SHORT_TERM,
                                        &( adEvent->eventId ) ) )
        != UPNP_E_SUCCESS ) {
        HandleUnlock(  );
        free( adEvent );
        free( ptrMx );
        return retVal;
    }
#else
    TPJobInit( &job, ( start_routine ) AutoAdvertise, adEvent );
    TPJobSetFreeFunction( &job, ( free_routine ) free_upnp_timeout );
    TPJobSetPriority( &job, MED_PRIORITY );
    if( ( retVal = TimerThreadSchedule( &gTimerThread,
                                        Exp - AUTO_ADVERTISEMENT_TIME,
                                        REL_SEC, &job, SHORT_TERM,
                                        &( adEvent->eventId ) ) )
        != UPNP_E_SUCCESS ) {
        HandleUnlock(  );
        free( adEvent );
        free( ptrMx );
        return retVal;
    }
#endif

    SInfo->TimerEventId = adEvent->eventId;
    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;

}
#endif /* EXCLUDE_SSDP == 0 */
#endif /* INCLUDE_DEVICE_APIS */

#ifdef INCLUDE_DEVICE_APIS
#if EXCLUDE_SSDP == 0
int UpnpSendAdvertisementOnce(UpnpDevice_Handle Hnd, int Exp)
{
    struct Handle_Info *SInfo = NULL;
    int retVal = 0;

    DIAG_DECLARE_FUNCTION("UpnpSendAdvertisementOnce");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: Exp = %d",Exp));
#endif

        HandleWriteLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( Exp < 1 )
        Exp = DEFAULT_MAXAGE;
    SInfo->MaxAge = Exp;
    HandleUnlock(  );
    retVal = AdvertiseAndReply( 1, Hnd, 0, ( struct sockaddr * )NULL,
                                ( char * )NULL, ( char * )NULL,
                                ( char * )NULL, Exp );

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* EXCLUDE_SSDP == 0 */
#endif /* INCLUDE_DEVICE_APIS */

#if EXCLUDE_SSDP == 0
#ifdef INCLUDE_CLIENT_APIS


int UpnpSearchAsync(
    UpnpClient_Handle Hnd,
    int Mx,
    const char *Target_const,
    const void *Cookie_const )
{
    int ret = UPNP_E_SUCCESS;
    struct Handle_Info *SInfo = NULL;
    char *Target = ( char * )Target_const;

     DIAG_DECLARE_FUNCTION("UpnpSearchAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( Mx < 1 )
        Mx = DEFAULT_MX;

    if( Target == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }

    HandleUnlock(  );

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %d",Hnd));
    UPNP_LOG_PARAMS(("param: Mx = %d",Mx));
    UPNP_LOG_PARAMS(("param: Target_const = %s",Target_const));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    /* NDS: CQ1203904: start */
    /* send status code to application */
    ret = SearchByTarget( Hnd, Mx, Target, ( void * )Cookie_const );
    if(ret != UPNP_E_SUCCESS)
    {
        UPNP_LOG_ERROR(("client %d failed to search for device, return code is %d", Hnd, ret));
    }
    /* NDS: CQ1203904: end */

    UPNP_LOG_FN_EXIT(ret);
    return ret;

}
#endif /* INCLUDE_CLIENT_APIS */
#endif


/*******************************************************************************
 *
 *                                  GENA interface
 *
 ******************************************************************************/


#if EXCLUDE_GENA == 0
#ifdef INCLUDE_DEVICE_APIS
int UpnpSetMaxSubscriptions(UpnpDevice_Handle Hnd, int MaxSubscriptions)
{
    struct Handle_Info *SInfo = NULL;

     DIAG_DECLARE_FUNCTION("UpnpSetMaxSubscriptions");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: MaxSubscriptions = %d",MaxSubscriptions));
#endif


        HandleWriteLock(  );
    if( ( ( MaxSubscriptions != UPNP_INFINITE )
          && ( MaxSubscriptions < 0 ) )
        || ( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    SInfo->MaxSubscriptions = MaxSubscriptions;
    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;

}
#endif /* INCLUDE_DEVICE_APIS */


#ifdef INCLUDE_DEVICE_APIS
int UpnpSetMaxSubscriptionTimeOut(UpnpDevice_Handle Hnd, int MaxSubscriptionTimeOut)
{
    struct Handle_Info *SInfo = NULL;

     DIAG_DECLARE_FUNCTION("UpnpSetMaxSubscriptionTimeOut");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: MaxSubscriptionTimeOut = %d",MaxSubscriptionTimeOut));
#endif

        HandleWriteLock(  );

    if( ( ( MaxSubscriptionTimeOut != UPNP_INFINITE )
          && ( MaxSubscriptionTimeOut < 0 ) )
        || ( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }

    SInfo->MaxSubscriptionTimeOut = MaxSubscriptionTimeOut;
    HandleUnlock(  );

    UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                         "Exiting UpnpSetMaxSubscriptionTimeOut \n" );

    return UPNP_E_SUCCESS;

}
#endif /* INCLUDE_DEVICE_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpSubscribeAsync(
    UpnpClient_Handle Hnd,
    const char *EvtUrl_const,
    int TimeOut,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;
    char *EvtUrl = ( char * )EvtUrl_const;
    ThreadPoolJob job;
    int l_ret = UPNP_E_SUCCESS;

     DIAG_DECLARE_FUNCTION("UpnpSubscribeAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

        HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( EvtUrl == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( TimeOut != UPNP_INFINITE && TimeOut < 1 ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( Fun == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    HandleUnlock(  );

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: EvtUrl_const = %s",EvtUrl_const));
    UPNP_LOG_PARAMS(("param: TimeOut = %d",TimeOut));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif



    Param = ( struct UpnpNonblockParam * )
        calloc(1, sizeof (struct UpnpNonblockParam));
    if( Param == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }
    
    Param->FunName = UPNP_FUNCNAME_SUBSCRIBE;
    Param->Handle = Hnd;
    strncpy( Param->Url, EvtUrl, sizeof(Param->Url) - 1 );
    Param->TimeOut = TimeOut;
    Param->Fun = Fun;
    Param->Cookie = ( void * )Cookie_const;

    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );
    TPJobSetPriority( &job, MED_PRIORITY );

    /* NDS: CQ947543: start */
    l_ret = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(l_ret != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        l_ret = UPNP_E_OUTOF_MEMORY;
        free(Param);
    }

    UPNP_LOG_FN_EXIT(l_ret);
    return l_ret;
    /* NDS: CQ947543: end */
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpSubscribe(
    UpnpClient_Handle Hnd,
    const char *EvtUrl_const,
    int *TimeOut,
    Upnp_SID SubsId)
{
    int retVal;
    struct Handle_Info *SInfo = NULL;
    UpnpString *EvtUrl = NULL;
    UpnpString *SubsIdTmp = NULL;

     DIAG_DECLARE_FUNCTION("UpnpSubscribe");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    if (EvtUrl_const == NULL || SubsId == NULL || TimeOut == NULL) {
        return UPNP_E_INVALID_PARAM;
    }

    EvtUrl = UpnpString_new();
    if (EvtUrl == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    UpnpString_set_String(EvtUrl, EvtUrl_const);

    SubsIdTmp = UpnpString_new();
    if (SubsIdTmp == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    UpnpString_set_String(SubsIdTmp, SubsId);

    HandleReadLock();
    if (GetHandleInfo(Hnd, &SInfo) != HND_CLIENT) {
        HandleUnlock();
        retVal = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: EvtUrl_const = %s",EvtUrl_const));
    UPNP_LOG_PARAMS(("param: TimeOut = %d",*TimeOut));
#endif

    retVal = genaSubscribe(Hnd, EvtUrl, TimeOut, SubsIdTmp);
    strncpy(SubsId, UpnpString_get_String(SubsIdTmp), sizeof(Upnp_SID) - 1 );

exit_function:

    UpnpString_delete(SubsIdTmp);
    UpnpString_delete(EvtUrl);

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpUnSubscribe(UpnpClient_Handle Hnd, const Upnp_SID SubsId)
{
    struct Handle_Info *SInfo = NULL;
    int retVal;
    UpnpString *SubsIdTmp;

     DIAG_DECLARE_FUNCTION("UpnpUnSubscribe");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    if (SubsId == NULL) {
        return UPNP_E_INVALID_PARAM;
    }

    SubsIdTmp = UpnpString_new();

    if (SubsIdTmp == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    UpnpString_set_String(SubsIdTmp, SubsId);

    HandleReadLock();
    if (GetHandleInfo(Hnd, &SInfo) != HND_CLIENT) {
        HandleUnlock();
        retVal = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: SubsId = %x",SubsId));
#endif


    retVal = genaUnSubscribe(Hnd, SubsIdTmp);

exit_function:

    UpnpString_delete(SubsIdTmp);

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpUnSubscribeAsync(
    UpnpClient_Handle Hnd,
    Upnp_SID SubsId,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    int retVal = UPNP_E_SUCCESS;
    ThreadPoolJob job;
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;

     DIAG_DECLARE_FUNCTION("UpnpUnSubscribeAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    if (SubsId == NULL) {
        retVal = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    if (Fun == NULL) {
        retVal = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }

    HandleReadLock();
    if (GetHandleInfo(Hnd, &SInfo) != HND_CLIENT) {
        HandleUnlock();
        retVal = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: SubsId = %s",SubsId));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    Param = (struct UpnpNonblockParam *)calloc(1, sizeof(struct UpnpNonblockParam));
    if (Param == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    Param->FunName = UPNP_FUNCNAME_UNSUBSCRIBE;
    Param->Handle = Hnd;
    strncpy( Param->SubsId, SubsId, sizeof(Param->SubsId) - 1 );
    Param->Fun = Fun;
    Param->Cookie = ( void * )Cookie_const;
    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );
    TPJobSetPriority( &job, MED_PRIORITY );
    /* NDS: CQ947543: start */
    retVal = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(retVal != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        retVal = UPNP_E_OUTOF_MEMORY;
        free(Param);
    }
    /* NDS: CQ947543: end */

exit_function:
    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpRenewSubscription(
    UpnpClient_Handle Hnd,
    int *TimeOut,
    const Upnp_SID SubsId)
{
    struct Handle_Info *SInfo = NULL;
    int retVal;
    UpnpString *SubsIdTmp;

     DIAG_DECLARE_FUNCTION("UpnpRenewSubscription");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    if (SubsId == NULL) {
        return UPNP_E_INVALID_PARAM;
    }

    SubsIdTmp = UpnpString_new();

    if (SubsIdTmp == NULL) {
        retVal = UPNP_E_OUTOF_MEMORY;
        goto exit_function;
    }

    UpnpString_set_String(SubsIdTmp, SubsId);

    if (TimeOut == NULL) {
        retVal = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }

    HandleReadLock();
    if (GetHandleInfo(Hnd, &SInfo) != HND_CLIENT) {
        HandleUnlock();
        retVal = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: TimeOut = %d",*TimeOut));
    UPNP_LOG_PARAMS(("param: SubsId = %x",SubsId));
#endif

    retVal = genaRenewSubscription(Hnd, SubsIdTmp, TimeOut);

exit_function:

    UpnpString_delete(SubsIdTmp);
    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_CLIENT_APIS
int UpnpRenewSubscriptionAsync(
    UpnpClient_Handle Hnd,
    int TimeOut,
    Upnp_SID SubsId,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    ThreadPoolJob job;
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;
    int l_ret = UPNP_E_SUCCESS;

     DIAG_DECLARE_FUNCTION("UpnpRenewSubscriptionAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( TimeOut != UPNP_INFINITE && TimeOut < 1 ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( SubsId == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( Fun == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    HandleUnlock(  );

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: TimeOut = %d",TimeOut));
    UPNP_LOG_PARAMS(("param: SubsId = %x",SubsId));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    Param =
        ( struct UpnpNonblockParam * )
        calloc( 1, sizeof( struct UpnpNonblockParam ) );
    if( Param == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    Param->FunName = UPNP_FUNCNAME_RENEW_SUBS;
    Param->Handle = Hnd;
    strncpy( Param->SubsId, SubsId, sizeof(Param->SubsId) - 1 );
    Param->Fun = Fun;
    Param->Cookie = ( void * )Cookie_const;
    Param->TimeOut = TimeOut;

    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );
    TPJobSetPriority( &job, MED_PRIORITY );
    /* NDS: CQ947543: start */
    l_ret = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(l_ret != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        l_ret = UPNP_E_OUTOF_MEMORY;
        free(Param);
    }

    UPNP_LOG_FN_EXIT(l_ret);
    return l_ret;
    /* NDS: CQ947543: end */
}
#endif /* INCLUDE_CLIENT_APIS */


#ifdef INCLUDE_DEVICE_APIS
int UpnpNotify(
    UpnpDevice_Handle Hnd,
    const char *DevID_const,
    const char *ServName_const,
    const char **VarName_const,
    const char **NewVal_const,
    int cVariables)
{
    struct Handle_Info *SInfo = NULL;
    int retVal;
    char *DevID = ( char * )DevID_const;
    char *ServName = ( char * )ServName_const;
    char **VarName = ( char ** )VarName_const;
    char **NewVal = ( char ** )NewVal_const;

     DIAG_DECLARE_FUNCTION("UpnpNotify");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


        HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( DevID == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( ServName == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( VarName == NULL || NewVal == NULL || cVariables < 0 ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }

    HandleUnlock(  );

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: DevID_const = %s",DevID_const));
    UPNP_LOG_PARAMS(("param: ServName_const = %s",ServName_const));
    UPNP_LOG_PARAMS(("param: VarName_const = %s",*VarName_const));
    UPNP_LOG_PARAMS(("param: NewVal_const = %s",*NewVal_const));
    UPNP_LOG_PARAMS(("param: cVariables = %d",cVariables));
#endif

    retVal =
        genaNotifyAll( Hnd, DevID, ServName, VarName, NewVal, cVariables );

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}


int UpnpNotifyExt(
    UpnpDevice_Handle Hnd,
    const char *DevID_const,
    const char *ServName_const,
    SYSTEMUTIL_XML_Document_t PropSet)
{
    struct Handle_Info *SInfo = NULL;
    int retVal;
    char *DevID = ( char * )DevID_const;
    char *ServName = ( char * )ServName_const;

     DIAG_DECLARE_FUNCTION("UpnpNotifyExt");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


        HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_DEVICE ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    if( DevID == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }
    if( ServName == NULL ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_PARAM;
    }

    HandleUnlock(  );

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: DevID_const = %s",DevID_const));
    UPNP_LOG_PARAMS(("param: ServName_const = %s",ServName_const));
    UPNP_LOG_PARAMS(("param: PropSet = %x",PropSet));
#endif

    retVal = genaNotifyAllExt( Hnd, DevID, ServName, PropSet );

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_DEVICE_APIS */


#ifdef INCLUDE_DEVICE_APIS
int UpnpAcceptSubscription(
    UpnpDevice_Handle Hnd,
    const char *DevID_const,
    const char *ServName_const,
    const char **VarName_const,
    const char **NewVal_const,
                        int cVariables,
    const Upnp_SID SubsId)
{
    int ret = 0;
    int line = 0;
    struct Handle_Info *SInfo = NULL;
    char *DevID = ( char * )DevID_const;
    char *ServName = ( char * )ServName_const;
    char **VarName = ( char ** )VarName_const;
    char **NewVal = ( char ** )NewVal_const;

     DIAG_DECLARE_FUNCTION("UpnpAcceptSubscription");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock();

    if (GetHandleInfo(Hnd, &SInfo) != HND_DEVICE) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    if (DevID == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    if (ServName == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    if (SubsId == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    /* Now accepts an empty state list, so the code below is commented out */
#if 0
    if (VarName == NULL || NewVal == NULL || cVariables < 0) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
#endif

    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: DevID_const = %s",DevID_const));
    UPNP_LOG_PARAMS(("param: ServName_const = %s",ServName_const));
    UPNP_LOG_PARAMS(("param: VarName_const = %s",*VarName_const));
    UPNP_LOG_PARAMS(("param: NewVal_const = %s",*NewVal_const));
    UPNP_LOG_PARAMS(("param: cVariables = %d",cVariables));
    UPNP_LOG_PARAMS(("param: SubsId = %x",SubsId));
#endif

    line = __LINE__;
    ret = genaInitNotify(
        Hnd, DevID, ServName, VarName, NewVal, cVariables, SubsId);

exit_function:
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpAcceptSubscriptionExt(
    UpnpDevice_Handle Hnd,
    const char *DevID_const,
    const char *ServName_const,
    SYSTEMUTIL_XML_Document_t PropSet,
    Upnp_SID SubsId)
{
    int ret = 0;
    int line = 0;
    struct Handle_Info *SInfo = NULL;
    char *DevID = ( char * )DevID_const;
    char *ServName = ( char * )ServName_const;

     DIAG_DECLARE_FUNCTION("UpnpAcceptSubscriptionExt");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock();

    if (GetHandleInfo(Hnd, &SInfo) != HND_DEVICE) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_HANDLE;
        goto exit_function;
    }
    if (DevID == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    if (ServName == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    if (SubsId == NULL) {
        HandleUnlock();
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
    /* Now accepts an empty state list, so the code below is commented out */
#if 0
    if( PropSet == NULL ) {
        HandleUnlock(  );
        line = __LINE__;
        ret = UPNP_E_INVALID_PARAM;
        goto exit_function;
    }
#endif

    HandleUnlock();

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: DevID_const = %s",DevID_const));
    UPNP_LOG_PARAMS(("param: ServName_const = %s",ServName_const));
    UPNP_LOG_PARAMS(("param: PropSet = %x",PropSet));
    UPNP_LOG_PARAMS(("param: SubsId = %x",SubsId));
#endif

    line = __LINE__;
    ret = genaInitNotifyExt(Hnd, DevID, ServName, PropSet, SubsId);

exit_function:
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}
#endif /* INCLUDE_DEVICE_APIS */
#endif /* EXCLUDE_GENA == 0 */


/*******************************************************************************
 *
 *                                  SOAP interface
 *
 ******************************************************************************/


#if EXCLUDE_SOAP == 0
#ifdef INCLUDE_CLIENT_APIS
int UpnpSendAction(
    UpnpClient_Handle Hnd,
    int SecTimeout,
    const char *ActionURL_const,
    const char *ServiceType_const,
    const char *DevUDN_const,
    SYSTEMUTIL_XML_Document_t Action,
    SYSTEMUTIL_XML_Document_t *RespNodePtr)
{
    struct Handle_Info *SInfo = NULL;
    int retVal = 0;
    char *ActionURL = (char *)ActionURL_const;
    char *ServiceType = (char *)ServiceType_const;
    /* udn not used? */
    /*char *DevUDN = (char *)DevUDN_const;*/

     DIAG_DECLARE_FUNCTION("UpnpSendAction");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock(  );

    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

    /* NDS: CQ733228: start */
    /* DevUDN can be used when choosing between two devices presenting the same service on the same IP address */
    if( (ServiceType == NULL) || (Action == NULL) || (RespNodePtr == NULL) || (ActionURL) == NULL || (SecTimeout <= 0) )
    {
        return UPNP_E_INVALID_PARAM;
    }
    /* NDS: CQ733228: end */

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %s",ActionURL_const));
    UPNP_LOG_PARAMS(("param: ServiceType_const = %s",ServiceType_const));
    UPNP_LOG_PARAMS(("param: DevUDN_const = %s",DevUDN_const));
    UPNP_LOG_PARAMS(("param: Action = %x",Action));
    UPNP_LOG_PARAMS(("param: RespNodePtr = %x",RespNodePtr));
#endif

    retVal = SoapSendAction( ActionURL, ServiceType, SecTimeout, Action, RespNodePtr );

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}


int UpnpSendActionEx(
    UpnpClient_Handle Hnd,
    int SecTimeout,
    const char *ActionURL_const,
    const char *ServiceType_const,
    const char *DevUDN_const,
    SYSTEMUTIL_XML_Document_t Header,
    SYSTEMUTIL_XML_Document_t Action,
    SYSTEMUTIL_XML_Document_t *RespNodePtr)
{
    struct Handle_Info *SInfo = NULL;
    int retVal = 0;
    char *ActionURL = (char *)ActionURL_const;
    char *ServiceType = (char *)ServiceType_const;


     DIAG_DECLARE_FUNCTION("UpnpSendActionEx");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    if( Header == NULL ) {
        retVal = UpnpSendAction( Hnd, SecTimeout, ActionURL_const, ServiceType_const,
                                 DevUDN_const, Action, RespNodePtr );
        return retVal;
    }

    HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

    if( ActionURL == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }
    if( ServiceType == NULL || Action == NULL || RespNodePtr == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %s",ActionURL_const));
    UPNP_LOG_PARAMS(("param: ServiceType_const = %s",ServiceType_const));
    UPNP_LOG_PARAMS(("param: DevUDN_const = %s",DevUDN_const));
    UPNP_LOG_PARAMS(("param: Header = %x",Header));
    UPNP_LOG_PARAMS(("param: Action = %x",Action));
#endif

    retVal = SoapSendActionEx( ActionURL, ServiceType, SecTimeout, Header,
                               Action, RespNodePtr );


    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}


int UpnpSendActionAsync(
    UpnpClient_Handle Hnd,
    int SecTimeout,
    const char *ActionURL_const,
    const char *ServiceType_const,
    const char *DevUDN_const,
    SYSTEMUTIL_XML_Document_t Act,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    SYSTEM_STATUS l_ret;
    int ret = UPNP_E_SUCCESS;
    ThreadPoolJob job;
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;
    DOMString tmpStr;
    char *ActionURL = (char *)ActionURL_const;
    char *ServiceType = (char *)ServiceType_const;

     DIAG_DECLARE_FUNCTION("UpnpSendActionAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

        HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

    /* NDS: CQ733228: start */
    /* DevUDN can be used when choosing between two devices presenting the same service on the same IP address */
    if( (ActionURL == NULL) || (ServiceType == NULL) ||
                (Act == NULL) || (Fun == NULL) || (SecTimeout <= 0) )
    {
        return UPNP_E_INVALID_PARAM;
    }
    /* NDS: CQ733228: end */

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %s",ActionURL_const));
    UPNP_LOG_PARAMS(("param: ServiceType_const = %s",ServiceType_const));
    UPNP_LOG_PARAMS(("param: Act = %x",Act));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    tmpStr = UpnpNodetoString( ( SYSTEMUTIL_XML_Node_t  ) Act );
    if( tmpStr == NULL ) {
        return UPNP_E_INVALID_ACTION;
    }

    Param =
        ( struct UpnpNonblockParam * )
        calloc( 1, sizeof( struct UpnpNonblockParam ) );

    if( Param == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    Param->FunName = UPNP_FUNCNAME_ACTION;
    Param->Handle = Hnd;

    /* NDS: WP1327: start: add timeouts for action functions */
    Param->TimeOut = SecTimeout;
    /* NDS: WP1327: stop */

    strncpy( Param->Url, ActionURL, sizeof(Param->Url) - 1 );
    strncpy( Param->ServiceType, ServiceType, sizeof(Param->ServiceType) - 1 );

    l_ret = SYSTEMUTIL_XML_ParseBuffer( tmpStr, &( Param->Act ), g_UPNP_context );
    if( l_ret != SYSTEMUTIL_STATUS_OK ) {
        free( Param );
        SYSTEMUTIL_XML_FreeDOMString( tmpStr, g_UPNP_context );
        if( l_ret == SYSTEMUTIL_STATUS_NO_MEMORY ) {
            return UPNP_E_OUTOF_MEMORY;
        } else {
            return UPNP_E_INVALID_ACTION;
        }
    }
    SYSTEMUTIL_XML_FreeDOMString( tmpStr, g_UPNP_context );
    Param->Cookie = ( void * )Cookie_const;
    Param->Fun = Fun;

    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );

    TPJobSetPriority( &job, MED_PRIORITY );
    /* NDS: CQ947543: start */
    ret = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(ret != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        ret = UPNP_E_OUTOF_MEMORY;
        free(Param);
    }

    UPNP_LOG_FN_EXIT(ret);
    return ret;
    /* NDS: CQ947543: end */
}


int UpnpSendActionExAsync(
    UpnpClient_Handle Hnd,
    int SecTimeout,
    const char *ActionURL_const,
    const char *ServiceType_const,
    const char *DevUDN_const,
    SYSTEMUTIL_XML_Document_t Header,
    SYSTEMUTIL_XML_Document_t Act,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;
    DOMString tmpStr = NULL;
    DOMString headerStr = NULL;
    char *ActionURL = ( char * )ActionURL_const;
    char *ServiceType = ( char * )ServiceType_const;
    ThreadPoolJob job;
    int retVal = UPNP_E_SUCCESS;
    SYSTEM_STATUS l_ret;

     DIAG_DECLARE_FUNCTION("UpnpSendActionExAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %x",ActionURL_const));
    UPNP_LOG_PARAMS(("param: ServiceType_const = %x",ServiceType_const));
    UPNP_LOG_PARAMS(("param: DevUDN_const = %x",DevUDN_const));
    UPNP_LOG_PARAMS(("param: Header = %x",Header));
    UPNP_LOG_PARAMS(("param: Act = %x",Act));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    if( Header == NULL ) {
        retVal = UpnpSendActionAsync( Hnd, SecTimeout, ActionURL_const,
                                      ServiceType_const, DevUDN_const, Act,
                                      Fun, Cookie_const );
        return retVal;
    }

    HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

    if( (ActionURL == NULL) || (ServiceType == NULL)
            || (Act == NULL) || (Fun == NULL) || (SecTimeout <= 0) )
    {
        return UPNP_E_INVALID_PARAM;
    }

    headerStr = UpnpNodetoString( ( SYSTEMUTIL_XML_Node_t  ) Header );

    tmpStr = UpnpNodetoString( ( SYSTEMUTIL_XML_Node_t  ) Act );
    if( tmpStr == NULL ) {
        /* NDS: CQ947543: start */
        retVal = UPNP_E_INVALID_ACTION;
        goto Exit;
        /* NDS: CQ947543: end */
    }

    Param = ( struct UpnpNonblockParam * )calloc( 1, sizeof( struct UpnpNonblockParam ) );
    if( Param == NULL )
    {
        /* NDS: CQ947543: start */
        retVal = UPNP_E_OUTOF_MEMORY;
        goto Exit;
        /* NDS: CQ947543: end */
    }

    Param->FunName = UPNP_FUNCNAME_ACTION;
    Param->Handle = Hnd;
    strncpy( Param->Url, ActionURL, sizeof(Param->Url) - 1 );
    strncpy( Param->ServiceType, ServiceType, sizeof(Param->ServiceType) - 1 );
    l_ret = SYSTEMUTIL_XML_ParseBuffer( headerStr, &( Param->Header ), g_UPNP_context );
    if( l_ret != SYSTEMUTIL_STATUS_OK ) {
        /* NDS: CQ947543: start */
        if( l_ret == SYSTEMUTIL_STATUS_NO_MEMORY ) {
            retVal = UPNP_E_OUTOF_MEMORY;
        } else {
            retVal = UPNP_E_INVALID_ACTION;
        }
        goto Exit;
        /* NDS: CQ947543: end */
    }

    l_ret = SYSTEMUTIL_XML_ParseBuffer( tmpStr, &( Param->Act ), g_UPNP_context );
    if( l_ret != SYSTEMUTIL_STATUS_OK ) {
        /* NDS: CQ947543: start */
        if( l_ret == SYSTEMUTIL_STATUS_NO_MEMORY ) {
            retVal = UPNP_E_OUTOF_MEMORY;
        } else {
            retVal = UPNP_E_INVALID_ACTION;
        }
        goto Exit;
        /* NDS: CQ947543: end */
    }


    Param->Cookie = ( void * )Cookie_const;
    Param->Fun = Fun;

    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );

    TPJobSetPriority( &job, MED_PRIORITY );

    /* NDS: CQ947543: start */
    retVal = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(retVal != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        retVal = UPNP_E_OUTOF_MEMORY;

    }

Exit:
    if(retVal != UPNP_E_SUCCESS)
    {
        if(Param->Header != NULL)
        {
            SYSTEMUTIL_XML_Document_free( Param->Header );
        }
        if(tmpStr != NULL)
        {
            SYSTEMUTIL_XML_FreeDOMString( tmpStr, g_UPNP_context );
        }
        if(headerStr != NULL)
        {
            SYSTEMUTIL_XML_FreeDOMString( headerStr, g_UPNP_context );
        }
        if(Param != NULL)
        {
            free(Param);
        }
    }

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
    /* NDS: CQ947543: end */
}


int UpnpGetServiceVarStatusAsync(
    UpnpClient_Handle Hnd,
    const char *ActionURL_const,
    const char *VarName_const,
    Upnp_FunPtr Fun,
    const void *Cookie_const)
{
    ThreadPoolJob job;
    struct Handle_Info *SInfo = NULL;
    struct UpnpNonblockParam *Param;
    char *ActionURL = ( char * )ActionURL_const;
    char *VarName = ( char * )VarName_const;
    int l_ret = UPNP_E_SUCCESS;

     DIAG_DECLARE_FUNCTION("UpnpGetServiceVarStatusAsync");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

    HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }
    HandleUnlock(  );

    if( ActionURL == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }
    if( VarName == NULL || Fun == NULL )
        return UPNP_E_INVALID_PARAM;

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %s",ActionURL_const));
    UPNP_LOG_PARAMS(("param: VarName_const = %s",VarName_const));
    UPNP_LOG_PARAMS(("param: Fun = %x",Fun));
    UPNP_LOG_PARAMS(("param: Cookie_const = %x",Cookie_const));
#endif

    Param =
        ( struct UpnpNonblockParam * )
        calloc( 1,  sizeof( struct UpnpNonblockParam ) );
    if( Param == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    /* NDS: CQ1017805: start */
    Param->FunName = UPNP_FUNCNAME_STATUS;
    /* NDS: CQ1017805: end */

    Param->Handle = Hnd;
    strncpy( Param->Url, ActionURL, sizeof(Param->Url) - 1 );
    strncpy( Param->VarName, VarName, sizeof(Param->VarName) - 1 );
    Param->Fun = Fun;
    Param->Cookie = ( void * )Cookie_const;

    TPJobInit( &job, ( start_routine ) UpnpThreadDistribution, Param );
    TPJobSetFreeFunction( &job, ( free_routine ) free );

    TPJobSetPriority( &job, MED_PRIORITY );

    /* NDS: CQ947543: start */
    l_ret = ThreadPoolAdd( &gSendThreadPool, &job, NULL );
    if(l_ret != UPNP_E_SUCCESS)
    {
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        l_ret = UPNP_E_OUTOF_MEMORY;
        free(Param);
    }

    UPNP_LOG_FN_EXIT(l_ret);
    return l_ret;
    /* NDS: CQ947543: end */
}

int UpnpGetServiceVarStatus(
    UpnpClient_Handle Hnd,
    const char *ActionURL_const,
    const char *VarName_const,
    DOMString *StVar)
{
    struct Handle_Info *SInfo = NULL;
    int retVal = 0;
    char *StVarPtr;
    char *ActionURL = ( char * )ActionURL_const;
    char *VarName = ( char * )VarName_const;

     DIAG_DECLARE_FUNCTION("UpnpGetServiceVarStatus");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

        HandleReadLock(  );
    if( GetHandleInfo( Hnd, &SInfo ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INVALID_HANDLE;
    }

    HandleUnlock(  );

    if( ActionURL == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }
    if( VarName == NULL || StVar == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: ActionURL_const = %s",ActionURL_const));
    UPNP_LOG_PARAMS(("param: VarName_const = %s",VarName_const));
#endif

    retVal = SoapGetServiceVarStatus( ActionURL, VarName, &StVarPtr );
    *StVar = StVarPtr;

    UPNP_LOG_FN_EXIT(retVal);
    return retVal;
}
#endif /* INCLUDE_CLIENT_APIS */
#endif /* EXCLUDE_SOAP */


/*******************************************************************************
 *
 *                             Client API
 *
 ******************************************************************************/

/* NDS: CQ1012768: start */

/* following functions are mappings of HTTP functions which are redundant with the HTTP component */

#ifdef UNUSED_UPNP_CODE

/*!
 * \brief Makes an HTTP POST request message, opens a connection to the server
 * and sends the POST request to the server if the connection to the server
 * succeeds.
 *
 * The SDK allocates the memory for \b handle and \b contentType, the
 * application is responsible for freeing this memory.
 *
 *  \return An integer representing one of the following:
 *      \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *      \li \c UPNP_E_INVALID_PARAM: Either \b url, \b handle
 *              or \b contentType is not a valid pointer.
 *      \li \c UPNP_E_INVALID_URL: The \b url is not a valid
 *              URL.
 *      \li \c UPNP_E_OUTOF_MEMORY: Insufficient resources exist to
 *              download this file.
 *      \li \c UPNP_E_SOCKET_ERROR: Error occured allocating a socket and
 *        resources or an error occurred binding a socket.
 *      \li \c UPNP_E_SOCKET_WRITE: An error or timeout occurred writing
 *              to a socket.
 *      \li \c UPNP_E_SOCKET_CONNECT: An error occurred connecting a
 *              socket.
 *      \li \c UPNP_E_OUTOF_SOCKET: Too many sockets are currently
 *              allocated.
 */

int UpnpOpenHttpPost(
    const char *url,
    void **handle,
    const char *contentType,
    int contentLength,
    int timeout)
{
    return http_OpenHttpPost(
        url, handle, contentType, contentLength, timeout);
}

/*!
 * \brief Sends a request to a server to copy the contents of a buffer to the
 * URI specified in the \b UpnpOpenHttpPost call.
 *
 *  \return An integer representing one of the following:
 *      \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *      \li \c UPNP_E_INVALID_PARAM: Either \b handle, \b buf
 *              or \b size is not a valid pointer.
 *      \li \c UPNP_E_SOCKET_WRITE: An error or timeout occurred writing
 *              to a socket.
 *      \li \c UPNP_E_OUTOF_SOCKET: Too many sockets are currently
 *              allocated.
 */

int UpnpWriteHttpPost(
    void *handle,
    char *buf,
    size_t *size,
    int timeout)
{
    return http_WriteHttpPost(handle, buf, size, timeout);
}

/*!
 * \brief Sends and receives any pending data, closes the connection with the
 * server, and frees memory allocated during the \b UpnpOpenHttpPost call.
 *
 * \return An integer representing one of the following:
 *     \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *     \li \c UPNP_E_INVALID_PARAM: Either \b handle, or
 *                 \b httpStatus is not a valid pointer.
 *     \li \c UPNP_E_SOCKET_READ: An error or timeout occurred reading
 *              from a socket.
 *     \li \c UPNP_E_OUTOF_SOCKET: Too many sockets are currently
 *              allocated.
 */
int UpnpCloseHttpPost(
    void *handle,
    int *httpStatus,
    int timeout)
{
    return http_CloseHttpPost(handle, httpStatus, timeout);
}

/** {\bf UpnpOpenHttpGet} gets a file specified in a URL.
 *  The SDK allocates the memory for {\bf handle} and
 *  {\bf contentType}, the application is responsible for freeing this memory.
 *
 *  @return [int] An integer representing one of the following:
 *    \begin{itemize}
 *      \item {\tt UPNP_E_SUCCESS}: The operation completed successfully.
 *      \item {\tt UPNP_E_INVALID_PARAM}: Either {\bf url}, {\bf handle},
 *              {\bf contentType}, {\bf contentLength} or {\bf httpStatus}
 *        is not a valid pointer.
 *      \item {\tt UPNP_E_INVALID_URL}: The {\bf url} is not a valid
 *              URL.
 *      \item {\tt UPNP_E_OUTOF_MEMORY}: Insufficient resources exist to
 *              download this file.
 *      \item {\tt UPNP_E_NETWORK_ERROR}: A network error occurred.
 *      \item {\tt UPNP_E_SOCKET_WRITE}: An error or timeout occurred writing
 *              to a socket.
 *      \item {\tt UPNP_E_SOCKET_READ}: An error or timeout occurred reading
 *              from a socket.
 *      \item {\tt UPNP_E_SOCKET_BIND}: An error occurred binding a socket.
 *      \item {\tt UPNP_E_SOCKET_CONNECT}: An error occurred connecting a
 *              socket.
 *      \item {\tt UPNP_E_OUTOF_SOCKET}: Too many sockets are currently
 *              allocated.
 *    \item {\tt UPNP_E_BAD_RESPONSE}: A bad response was received from the
 *            remote server.
 *    \end{itemize}
 */
int UpnpOpenHttpGet(
    const char *url_str,
    void **Handle,
    char **contentType,
    int *contentLength,
    int *httpStatus,
    int timeout)
{
    return http_OpenHttpGet(
        url_str, Handle, contentType, contentLength, httpStatus, timeout);
}

/*!
 * \brief Gets a file specified in a URL through the specified proxy.
 *
 * The SDK allocates the memory for \b handle and \b contentType, the
 * application is responsible for freeing this memory.
 *
 * \return An integer representing one of the following:
 *     \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *     \li \c UPNP_E_INVALID_PARAM: Either \b url, \b handle,
 *             \b contentType, \b contentLength or \b httpStatus
 *        is not a valid pointer.
 *     \li \c UPNP_E_INVALID_URL: The \b url is not a valid
 *              URL.
 *     \li \c UPNP_E_OUTOF_MEMORY: Insufficient resources exist to
 *              download this file.
 *     \li \c UPNP_E_NETWORK_ERROR: A network error occurred.
 *     \li \c UPNP_E_SOCKET_WRITE: An error or timeout occurred writing
 *              to a socket.
 *     \li \c UPNP_E_SOCKET_READ: An error or timeout occurred reading
 *              from a socket.
 *     \li \c UPNP_E_SOCKET_BIND: An error occurred binding a socket.
 *     \li \c UPNP_E_SOCKET_CONNECT: An error occurred connecting a
 *              socket.
 *     \li \c UPNP_E_OUTOF_SOCKET: Too many sockets are currently
 *              allocated.
 *     \li \c UPNP_E_BAD_RESPONSE: A bad response was received from the
 *            remote server.
 */
int UpnpOpenHttpGetProxy(
    const char *url_str,
    const char *proxy_str,
    void **Handle,
    char **contentType,
    int *contentLength,
    int *httpStatus,
    int timeout)
{
    return http_OpenHttpGetProxy(
        url_str, proxy_str, Handle, contentType, contentLength,
        httpStatus, timeout);
}

/*!
 * \brief Gets specified number of bytes from a file specified in the URL.
 *
 * The number of bytes is specified through a low count and a high count which
 * are passed as a range of bytes for the request. The SDK allocates the memory
 * for \b handle and \b contentType, the application is responsible for freeing
 * this memory.
 *
 *  \return An integer representing one of the following:
 *      \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *      \li \c UPNP_E_INVALID_PARAM: Either \b url, \b handle,
 *              \b contentType, \b contentLength or \b httpStatus
 *        is not a valid pointer.
 *      \li \c UPNP_E_INVALID_URL: The \b url is not a valid
 *              URL.
 *      \li \c UPNP_E_OUTOF_MEMORY: Insufficient resources exist to
 *              download this file.
 *      \li \c UPNP_E_NETWORK_ERROR: A network error occurred.
 *      \li \c UPNP_E_SOCKET_WRITE: An error or timeout occurred writing
 *              to a socket.
 *      \li \c UPNP_E_SOCKET_READ: An error or timeout occurred reading
 *              from a socket.
 *      \li \c UPNP_E_SOCKET_BIND: An error occurred binding a socket.
 *      \li \c UPNP_E_SOCKET_CONNECT: An error occurred connecting a
 *              socket.
 *      \li \c UPNP_E_OUTOF_SOCKET: Too many sockets are currently
 *              allocated.
 *    \li \c UPNP_E_BAD_RESPONSE: A bad response was received from the
 *            remote server.
 */
int UpnpOpenHttpGetEx(
    const char *url_str,
    void **Handle,
    char **contentType,
    int *contentLength,
    int *httpStatus,
    int lowRange,
    int highRange,
    int timeout)
{
    return http_OpenHttpGetEx(
        url_str, Handle, contentType, contentLength, httpStatus,
        lowRange, highRange, timeout);
}

/*!
 * \brief Set the cancel flag of the \b handle parameter.
 *
 * \return An integer representing one of the following:
 *      \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *      \li \c UPNP_E_INVALID_PARAM: \b handle is not a valid pointer.
 */
int UpnpCancelHttpGet(void *Handle)
{
    return http_CancelHttpGet(Handle);
}

/*!
 * \brief Closes the connection and frees memory that was allocated for the
 * \b handle parameter.
 *
 * \return An integer representing one of the following:
 *      \li \c UPNP_E_SUCCESS: The operation completed successfully.
 *      \li \c UPNP_E_INVALID_PARAM: \b handle is not a valid pointer.
 */
int UpnpCloseHttpGet(void *Handle)
{
    return http_CloseHttpGet(Handle);
}

/************************************************************************
*    Function :    http_ReadHttpGet
*
*    Parameters :
*        IN void *Handle :            Handle to the HTTP get object
*        IN OUT char *buf :            Buffer to get the read and parsed data
*        IN OUT unsigned int *size :    Size of tge buffer passed
*        IN int timeout :            time out value
*
*    Description :    Parses already existing data, then gets new data.
*        Parses and extracts information from the new data.
*
*    Return : int ;
*        UPNP_E_SUCCESS - On Sucess ;
*        UPNP_E_INVALID_PARAM  - Invalid Parameter;
*        UPNP_E_BAD_RESPONSE ;
*        UPNP_E_BAD_HTTPMSG ;
*
*    Note :
************************************************************************/
int UpnpReadHttpGet(void *Handle, char *buf, size_t *size, int timeout)
{
    return http_ReadHttpGet(Handle, buf, size, timeout);
}

/************************************************************************
*   Function :  http_HttpGetProgress
*
*   Parameters :
*       IN void *Handle :           Handle to the HTTP get object
*       OUT unsigned int *length :  Buffer to get the read and parsed data
*       OUT unsigned int *total :   Size of tge buffer passed
*
*   Description :   Extracts information from the Handle to the HTTP get
*                   object.
*
*   Return : int ;
*       UPNP_E_SUCCESS - On Sucess ;
*       UPNP_E_INVALID_PARAM  - Invalid Parameter;
*
*   Note :
************************************************************************/
int UpnpHttpGetProgress(void *Handle, size_t *length, size_t *total)
{
    return http_HttpGetProgress(Handle, length, total);
}

#endif /* NDS: CQ1012768: end */

/* NDS: WP1384: start */
int UpnpDownloadUrlItemAsync( IN const char *url,
                          IN SYSTEMUTIL_CTX_Context client_context,
                          IN UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb,
                          IN void *cookie)
{
    ThreadPoolJob job;
    int ret_code = UPNP_E_SUCCESS;
    AsyncDownloadItem * downloadItem = NULL;

    DIAG_DECLARE_FUNCTION("UpnpDownloadUrlItemAsync");
    DIAG_LOG_FN_ENTRY(diag_upnp);


    if (url == NULL || client_context == NULL || cli_xml_cb == NULL){
        UPNP_LOG_ERROR(("entry parameters invalid"));
        return UPNP_E_INVALID_PARAM;
    }

    downloadItem = (AsyncDownloadItem *)calloc(1, sizeof(AsyncDownloadItem));
    if(downloadItem == NULL){
        UPNP_LOG_ERROR(("cannot allocate memory in UPNP"));
        return UPNP_E_OUTOF_MEMORY;
    }

    downloadItem->cli_xml_cb = cli_xml_cb;
    downloadItem->client_context = client_context;
    downloadItem->cookie = cookie;

    downloadItem->url = strdup(url);

    TPJobInit(&job, (start_routine) http_download_async, (void *) downloadItem);
    TPJobSetFreeFunction( &job, ( free_routine ) free_AsyncDownloadItem );
    TPJobSetPriority( &job, MED_PRIORITY );

    /* Schedule the job */
    if( ThreadPoolAdd( &gSendThreadPool, &job, NULL ) != 0 )
    {
        free_AsyncDownloadItem(downloadItem);
        UPNP_LOG_WARN(("can't add job in pool %s\n", gSendThreadPool.name));
        ret_code = UPNP_E_OUTOF_MEMORY;
    }

    UPNP_LOG_FN_EXIT(ret_code);
    return ret_code;

}
/* NDS: WP1384: end */


/* NDS: WP1384: start */
void free_AsyncDownloadItem(AsyncDownloadItem * downloadItem)
{
    if(downloadItem == NULL)
        return;

    if(downloadItem->url != NULL)
        free(downloadItem->url);

    free(downloadItem);
}
/* NDS: WP1384: end */



int UpnpDownloadUrlItem(const char *url, char **outBuf, char *contentType)
{
    int ret_code;
    size_t dummy;

    if (url == NULL || outBuf == NULL || contentType == NULL)
        return UPNP_E_INVALID_PARAM;

    /* NDS: WP1384: start */
    ret_code = http_Download( url, HTTP_DEFAULT_TIMEOUT, g_UPNP_context, outBuf, &dummy,
                            contentType );
    /* NDS: WP1384: end */

    if (ret_code > 0)
        /* error reply was received */
        ret_code = UPNP_E_INVALID_URL;

    return ret_code;
}


int UpnpDownloadXmlDoc(const char *url, SYSTEMUTIL_XML_Document_t *xmlDoc)
{
    int ret_code;
    char *xml_buf;
    char content_type[LINE_SIZE]="";
    SYSTEM_STATUS l_ret;

    UPNP_LOG_FN_ENTRY("UpnpDownloadXmlDoc");

    if( url == NULL || xmlDoc == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

    ret_code = UpnpDownloadUrlItem( url, &xml_buf, content_type );
    if( ret_code != UPNP_E_SUCCESS ) {
          UPNP_LOG_ERROR(("Error downloading document, returned: %d", ret_code));
            return ret_code;
    }

    if( strncasecmp( content_type, "text/xml", strlen( "text/xml" ) ) ) {
            UpnpPrintf( UPNP_INFO, API, __FILE__, __LINE__, "Not text/xml\n" );
        /* Linksys WRT54G router returns
         * "CONTENT-TYPE: application/octet-stream".
         * Let's be nice to Linksys and try to parse document anyway.
         * If the data sended is not a xml file, ixmlParseBufferEx
         * will fail and the function will return UPNP_E_INVALID_DESC too. */
#if 0
        free( xml_buf );
        return UPNP_E_INVALID_DESC;
#endif
    }

    l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) xml_buf, xmlDoc, g_UPNP_context );
    free( xml_buf );
    if( l_ret != SYSTEMUTIL_STATUS_OK ) {
        UPNP_LOG_WARN(("Invalid desc at url %s", url));
            if( l_ret == SYSTEMUTIL_STATUS_NO_MEMORY ) {
            return UPNP_E_OUTOF_MEMORY;
        } else {
            return UPNP_E_INVALID_DESC;
        }
    } else {
#ifdef DEBUG
            xml_buf = (char *) UpnpNodetoString( ( SYSTEMUTIL_XML_Node_t  ) * xmlDoc );
            UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                             "Printing the Parsed xml document \n %s\n",
                             xml_buf );
            UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                             "****************** END OF Parsed XML Doc *****************\n" );
            SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) xml_buf, g_UPNP_context );
            UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                             "Exiting UpnpDownloadXmlDoc\n" );
#endif

            UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
            return UPNP_E_SUCCESS;
    }
}

#ifdef UPNP_ENABLE_IPV6
int UpnpGetIfInfo(const char *IfName)
{
#ifndef STBS

#ifdef WIN32_OLD
    /* ---------------------------------------------------- */
    /* WIN32 implementation will use the IpHlpAPI library. */
    /* ---------------------------------------------------- */
    PIP_ADAPTER_ADDRESSES adapts = NULL;
    PIP_ADAPTER_ADDRESSES adapts_item;
    PIP_ADAPTER_UNICAST_ADDRESS uni_addr;
    SOCKADDR *ip_addr;
    struct in_addr v4_addr;
    struct in6_addr v6_addr;
    ULONG adapts_sz = 0;
    ULONG ret;
    int ifname_found = 0;
    int valid_addr_found = 0;

    /* Get Adapters addresses required size. */
    ret = GetAdaptersAddresses(AF_UNSPEC,
                   GAA_FLAG_SKIP_ANYCAST |
                   GAA_FLAG_SKIP_DNS_SERVER, NULL, adapts,
                   &adapts_sz);
    if (ret != ERROR_BUFFER_OVERFLOW) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "GetAdaptersAddresses failed to find list of adapters\n");
        return UPNP_E_INIT;
    }
    /* Allocate enough memory. */
    adapts = (PIP_ADAPTER_ADDRESSES) malloc(adapts_sz);
    if (adapts == NULL) {
        return UPNP_E_OUTOF_MEMORY;
    }
    /* Do the call that will actually return the info. */
    ret = GetAdaptersAddresses(AF_UNSPEC,
                   GAA_FLAG_SKIP_ANYCAST |
                   GAA_FLAG_SKIP_DNS_SERVER, NULL, adapts,
                   &adapts_sz);
    if (ret != ERROR_SUCCESS) {
        free(adapts);
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "GetAdaptersAddresses failed to find list of adapters\n");
        return UPNP_E_INIT;
    }
    /* Copy interface name, if it was provided. */
    if (IfName != NULL) {
        if (strlen(IfName) > sizeof(gIF_NAME))
            return UPNP_E_INVALID_INTERFACE;

        strncpy(gIF_NAME, IfName, sizeof(gIF_NAME) - 1 );
        ifname_found = 1;
    }
    adapts_item = adapts;
    while (adapts_item != NULL) {
        if (adapts_item->Flags & IP_ADAPTER_NO_MULTICAST) {
            continue;
        }
        if (ifname_found == 0) {
            /* We have found a valid interface name. Keep it. */
            strncpy(gIF_NAME, adapts_item->FriendlyName,
                sizeof(gIF_NAME) - 1 );
            ifname_found = 1;
        } else {
            if (strncmp
                (gIF_NAME, adapts_item->FriendlyName,
                 sizeof(gIF_NAME)) != 0) {
                /* This is not the interface we're looking for. */
                continue;
            }
        }
        /* Loop thru this adapter's unicast IP addresses. */
        uni_addr = adapts_item->FirstUnicastAddress;
        while (uni_addr) {
            ip_addr = uni_addr->Address.lpSockaddr;
            switch (ip_addr->sa_family) {
            case AF_INET:
                memcpy(&v4_addr,
                       &((struct sockaddr_in *)ip_addr)->
                       sin_addr, sizeof(v4_addr));
                valid_addr_found = 1;
                break;
            case AF_INET6:
                /* Only keep IPv6 link-local addresses. */
                if (IN6_IS_ADDR_LINKLOCAL
                    (&((struct sockaddr_in6 *)ip_addr)->
                     sin6_addr)) {
                    memcpy(&v6_addr,
                           &((struct sockaddr_in6 *)
                         ip_addr)->sin6_addr,
                           sizeof(v6_addr));
                    valid_addr_found = 1;
                }
                break;
            default:
                if (valid_addr_found == 0) {
                    /* Address is not IPv4 or IPv6 and no valid address has  */
                    /* yet been found for this interface. Discard interface name. */
                    ifname_found = 0;
                }
                break;
            }
            /* Next address. */
            uni_addr = uni_addr->Next;
        }
        if (valid_addr_found == 1) {
            gIF_INDEX = adapts_item->IfIndex;
            break;
        }
        /* Next adapter. */
        adapts_item = adapts_item->Next;
    }
    /* Failed to find a valid interface, or valid address. */
    if (ifname_found == 0 || valid_addr_found == 0) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "Failed to find an adapter with valid IP addresses for use.\n");
        return UPNP_E_INVALID_INTERFACE;
    }
    inet_ntop(AF_INET, &v4_addr, gIF_IPV4, sizeof(gIF_IPV4));
    inet_ntop(AF_INET6, &v6_addr, gIF_IPV6, sizeof(gIF_IPV6));
#elif (defined(BSD) && BSD >= 199306) || defined(__FreeBSD_kernel__)
    struct ifaddrs *ifap, *ifa;
    struct in_addr v4_addr;
    struct in6_addr v6_addr;
    int ifname_found = 0;
    int valid_addr_found = 0;

    /* Copy interface name, if it was provided. */
    if (IfName != NULL) {
        if (strlen(IfName) > sizeof(gIF_NAME))
            return UPNP_E_INVALID_INTERFACE;

        strncpy(gIF_NAME, IfName, sizeof(gIF_NAME) - 1 );
        ifname_found = 1;
    }
    /* Get system interface addresses. */
    if (getifaddrs(&ifap) != 0) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "getifaddrs failed to find list of addresses\n");
        return UPNP_E_INIT;
    }
    /* cycle through available interfaces and their addresses. */
    for (ifa = ifap; ifa != NULL; ifa = ifa->ifa_next) {
        /* Skip LOOPBACK interfaces, DOWN interfaces and interfaces that  */
        /* don't support MULTICAST. */
        if ((ifa->ifa_flags & IFF_LOOPBACK)
            || (!(ifa->ifa_flags & IFF_UP))
            || (!(ifa->ifa_flags & IFF_MULTICAST))) {
            continue;
        }
        if (ifname_found == 0) {
            /* We have found a valid interface name. Keep it. */
            strncpy(gIF_NAME, ifa->ifa_name, sizeof(gIF_NAME) - 1 );
            ifname_found = 1;
        } else {
            if (strncmp(gIF_NAME, ifa->ifa_name, sizeof(gIF_NAME))
                != 0) {
                /* This is not the interface we're looking for. */
                continue;
            }
        }
        /* Keep interface addresses for later. */
        switch (ifa->ifa_addr->sa_family) {
        case AF_INET:
            memcpy(&v4_addr,
                   &((struct sockaddr_in *)(ifa->ifa_addr))->
                   sin_addr, sizeof(v4_addr));
            valid_addr_found = 1;
            break;
        case AF_INET6:
            /* Only keep IPv6 link-local addresses. */
            if (IN6_IS_ADDR_LINKLOCAL
                (&((struct sockaddr_in6 *)(ifa->ifa_addr))->
                 sin6_addr)) {
                memcpy(&v6_addr,
                       &((struct sockaddr_in6 *)(ifa->
                                 ifa_addr))->
                       sin6_addr, sizeof(v6_addr));
                valid_addr_found = 1;
            }
            break;
        default:
            if (valid_addr_found == 0) {
                /* Address is not IPv4 or IPv6 and no valid address has  */
                /* yet been found for this interface. Discard interface name. */
                ifname_found = 0;
            }
            break;
        }
    }
    freeifaddrs(ifap);
    /* Failed to find a valid interface, or valid address. */
    if (ifname_found == 0 || valid_addr_found == 0) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "Failed to find an adapter with valid IP addresses for use.\n");
        return UPNP_E_INVALID_INTERFACE;
    }
    inet_ntop(AF_INET, &v4_addr, gIF_IPV4, sizeof(gIF_IPV4));
    inet_ntop(AF_INET6, &v6_addr, gIF_IPV6, sizeof(gIF_IPV6));
    gIF_INDEX = if_nametoindex(gIF_NAME);
#else
    char szBuffer[MAX_INTERFACES * sizeof(struct ifreq)];
    struct ifconf ifConf;
    struct ifreq ifReq;
    FILE *inet6_procfd;
    size_t i;
    int LocalSock;
    struct in6_addr v6_addr;
    unsigned if_idx;
    char addr6[8][5];
    char buf[65];       /* INET6_ADDRSTRLEN */
    int ifname_found = 0;
    int valid_addr_found = 0;

    /* Copy interface name, if it was provided. */
    if (IfName != NULL) {
        if (strlen(IfName) > sizeof(gIF_NAME))
            return UPNP_E_INVALID_INTERFACE;

        strncpy(gIF_NAME, IfName, sizeof(gIF_NAME) - 1 );
        ifname_found = 1;
    }
    /* Create an unbound datagram socket to do the SIOCGIFADDR ioctl on.  */
    if ((LocalSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
               "Can't create addrlist socket\n");
        return UPNP_E_INIT;
    }
    /* Get the interface configuration information...  */
    ifConf.ifc_len = sizeof szBuffer;
    ifConf.ifc_ifcu.ifcu_buf = (caddr_t) szBuffer;

    if (ioctl(LocalSock, SIOCGIFCONF, &ifConf) < 0) {
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
               "DiscoverInterfaces: SIOCGIFCONF returned error\n");
        return UPNP_E_INIT;
    }
    /* Cycle through the list of interfaces looking for IP addresses.  */
    for (i = 0; i < (size_t)ifConf.ifc_len;) {
        struct ifreq *pifReq =
            (struct ifreq *)((caddr_t) ifConf.ifc_req + i);
        i += sizeof *pifReq;
        /* See if this is the sort of interface we want to deal with. */
        strcpy(ifReq.ifr_name, pifReq->ifr_name);
        if (ioctl(LocalSock, SIOCGIFFLAGS, &ifReq) < 0) {
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                   "Can't get interface flags for %s:\n",
                   ifReq.ifr_name);
        }
        /* Skip LOOPBACK interfaces, DOWN interfaces and interfaces that  */
        /* don't support MULTICAST. */
        if ((ifReq.ifr_flags & IFF_LOOPBACK)
            || (!(ifReq.ifr_flags & IFF_UP))
            || (!(ifReq.ifr_flags & IFF_MULTICAST))) {
            continue;
        }
        if (ifname_found == 0) {
            /* We have found a valid interface name. Keep it. */
            strncpy(gIF_NAME, pifReq->ifr_name, sizeof(gIF_NAME) - 1 );
            ifname_found = 1;
        } else {
            if (strncmp
                (gIF_NAME, pifReq->ifr_name,
                 sizeof(gIF_NAME)) != 0) {
                /* This is not the interface we're looking for. */
                continue;
            }
        }
        /* Check address family. */
        if (pifReq->ifr_addr.sa_family == AF_INET) {
            /* Copy interface name, IPv4 address and interface index. */
            strncpy(gIF_NAME, pifReq->ifr_name, sizeof(gIF_NAME) - 1 );
            inet_ntop(AF_INET,
                  &((struct sockaddr_in *)&pifReq->ifr_addr)->
                  sin_addr, gIF_IPV4, sizeof(gIF_IPV4));
            gIF_INDEX = if_nametoindex(gIF_NAME);
            valid_addr_found = 1;
            break;
        } else {
            /* Address is not IPv4 */
            ifname_found = 0;
        }
    }
    close(LocalSock);
    /* Failed to find a valid interface, or valid address. */
    if (ifname_found == 0 || valid_addr_found == 0) {
        UpnpPrintf(UPNP_CRITICAL, API, __FILE__, __LINE__,
               "Failed to find an adapter with valid IP addresses for use.\n");

        return UPNP_E_INVALID_INTERFACE;
    }
    /* Try to get the IPv6 address for the same interface  */
    /* from "/proc/net/if_inet6", if possible. */
    inet6_procfd = fopen("/proc/net/if_inet6", "r");
    if (inet6_procfd) {
        while (fscanf(inet6_procfd,
                  "%4s%4s%4s%4s%4s%4s%4s%4s %02x %*02x %*02x %*02x %*20s\n",
                  addr6[0], addr6[1], addr6[2], addr6[3],
                  addr6[4], addr6[5], addr6[6], addr6[7],
                  &if_idx) != EOF) {
            /* Get same interface as IPv4 address retrieved. */
            if (gIF_INDEX == if_idx) {
                snprintf(buf, sizeof(buf),
                     "%s:%s:%s:%s:%s:%s:%s:%s", addr6[0],
                     addr6[1], addr6[2], addr6[3], addr6[4],
                     addr6[5], addr6[6], addr6[7]);
                /* Validate formed address and check for link-local. */
                if (inet_pton(AF_INET6, buf, &v6_addr) > 0) {
                    if (IN6_IS_ADDR_ULA(&v6_addr)) {
                        /* Got valid IPv6 ula. */
                        strncpy(gIF_IPV6_ULA_GUA, buf,
                            sizeof
                            (gIF_IPV6_ULA_GUA) - 1);
                    } else if (IN6_IS_ADDR_GLOBAL(&v6_addr)
#if 0 /* NDS */
                           && strlen(gIF_IPV6_ULA_GUA)
                           == 0) {
#else
                           && ('\0' == gIF_IPV6_ULA_GUA[0])) {
#endif
                        /* got a GUA, should store it while no ULA is found */
                        strncpy(gIF_IPV6_ULA_GUA, buf,
                            sizeof
                            (gIF_IPV6_ULA_GUA) - 1 );
                    } else
                        if (IN6_IS_ADDR_LINKLOCAL(&v6_addr)
#if 0 /* NDS */
                        && strlen(gIF_IPV6) == 0) {
#else
                        && ('\0' == gIF_IPV6[0])) {
#endif
                        /* got a Link local IPv6 address. */
                        strncpy(gIF_IPV6, buf,
                            sizeof(gIF_IPV6) - 1 );
                    }
                }
            }
        }
        fclose(inet6_procfd);
    }
#endif
    UpnpPrintf(UPNP_INFO, API, __FILE__, __LINE__,
           "Interface name=%s, index=%d, v4=%s, v6=%s, ULA or GUA v6=%s\n",
           gIF_NAME, gIF_INDEX, gIF_IPV4, gIF_IPV6, gIF_IPV6_ULA_GUA);

#endif /* STBS */

    return UPNP_E_SUCCESS;
}
#endif /* UPNP_ENABLE_IPV6 */

/*!
 * \brief Schedule async functions in threadpool.
 */
#ifdef INCLUDE_CLIENT_APIS
void UpnpThreadDistribution(struct UpnpNonblockParam *Param)
{
    /*int errCode = 0;*/
     DIAG_DECLARE_FUNCTION("UpnpThreadDistribution");

    UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
        "Inside UpnpThreadDistribution \n" );

    switch ( Param->FunName ) {
#if EXCLUDE_GENA == 0
        case UPNP_FUNCNAME_SUBSCRIBE: {
            struct Upnp_Event_Subscribe Evt;
            /* Cast away constness */
            /*UpnpString *Sid = (UpnpString *)UpnpEventSubscribe_get_SID(evt);*/
            UpnpString *Sid = UpnpString_new();
            UpnpString *Url = UpnpString_new();
            UpnpString_set_String(Url, Param->Url);
            memset(Evt.PublisherUrl, 0, sizeof(Evt.PublisherUrl));

            Evt.ErrCode = genaSubscribe(
                    Param->Handle,
                    Url,
                    (int *)&Param->TimeOut,
                    Sid);

            strncpy(Evt.PublisherUrl, Param->Url, sizeof(Evt.PublisherUrl) - 1 );
            Evt.TimeOut = Param->TimeOut;
            memset(Evt.Sid, 0, sizeof(Evt.Sid));
            strncpy((char *)Evt.Sid, UpnpString_get_String(Sid), sizeof(Evt.Sid) - 1 );
            Param->Fun( UPNP_EVENT_SUBSCRIBE_COMPLETE, &Evt, Param->Cookie );
            UpnpString_delete(Sid);
            UpnpString_delete(Url);
            free( Param );
            break;
        }
        case UPNP_FUNCNAME_UNSUBSCRIBE: {
            struct Upnp_Event_Subscribe Evt;
            UpnpString *Sid = UpnpString_new();
            UpnpString_set_String(Sid, Param->SubsId);
            memset(Evt.Sid, 0, sizeof(Evt.Sid));
            memset(Evt.PublisherUrl, 0, sizeof(Evt.PublisherUrl));

            Evt.ErrCode = genaUnSubscribe(
                    Param->Handle,
                    Sid);
            strncpy((char *)Evt.Sid, UpnpString_get_String(Sid), sizeof(Evt.Sid) - 1 );
            strncpy(Evt.PublisherUrl, "", sizeof(Evt.Sid) - 1 );
            Evt.TimeOut = 0;
            Param->Fun(UPNP_EVENT_UNSUBSCRIBE_COMPLETE, &Evt, Param->Cookie);
            UpnpString_delete(Sid);
            free( Param );
            break;
        }
        case UPNP_FUNCNAME_RENEW_SUBS: {
            struct Upnp_Event_Subscribe Evt;
            UpnpString *Sid = UpnpString_new();
            UpnpString_set_String(Sid, Param->SubsId);
            memset(Evt.Sid, 0, sizeof(Evt.Sid));

            Evt.ErrCode = genaRenewSubscription(
                    Param->Handle,
                    Sid,
                    &Param->TimeOut);
            Evt.TimeOut = Param->TimeOut;
            strncpy((char *)Evt.Sid, UpnpString_get_String(Sid), sizeof(Evt.Sid) - 1 );
            Param->Fun(UPNP_EVENT_RENEWAL_COMPLETE, &Evt, Param->Cookie);
            UpnpString_delete(Sid);
            free(Param);
            break;
    }
#endif /* EXCLUDE_GENA == 0 */
#if EXCLUDE_SOAP == 0
        case UPNP_FUNCNAME_ACTION: {
            struct Upnp_Action_Complete Evt;
            /* NDS: WP1327: start */
            memset( &Evt, 0, sizeof(struct Upnp_Action_Complete));
            /* NDS: WP1327: end */
            if( Param->Header == SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE )
            {
                Evt.ErrCode = SoapSendAction(
                        Param->Url,
                        Param->ServiceType,
                        Param->TimeOut,
                        Param->Act, &Evt.ActionResult );
            }
            else
            {
                Evt.ErrCode = SoapSendActionEx(
                        Param->Url,
                        Param->ServiceType,
                        Param->TimeOut,
                        Param->Header,
                        Param->Act, &Evt.ActionResult );
            }

            Evt.ActionRequest = Param->Act;
            strncpy(Evt.CtrlUrl, Param->Url, sizeof(Evt.CtrlUrl) - 1 );
            Param->Fun(UPNP_CONTROL_ACTION_COMPLETE, &Evt, Param->Cookie);
            /* NDS: WP1996: caller needs to free ActionResult and ActionRequest DOM documents !! */

            /* SYSTEMUTIL_XML_Document_free( Evt.ActionRequest );
            SYSTEMUTIL_XML_Document_free( Evt.ActionResult ); */

            /* NDS: WP1996: end */

            free( Param );
            break;
        }
        /* NDS: CQ1017805: start */
        case UPNP_FUNCNAME_STATUS: {
            /* NDS: CQ1017805: end */
            struct Upnp_State_Var_Complete Evt;
            memset(Evt.StateVarName, 0, sizeof(Evt.StateVarName));
            memset(Evt.CtrlUrl, 0, sizeof(Evt.CtrlUrl));

            Evt.ErrCode = SoapGetServiceVarStatus(
                    Param->Url,
                    Param->VarName,
                    &Evt.CurrentVal);

            strncpy(Evt.StateVarName, Param->VarName, sizeof(Evt.StateVarName) - 1 );
            strncpy(Evt.CtrlUrl, Param->Url, sizeof(Evt.CtrlUrl) - 1 );
            Param->Fun(UPNP_CONTROL_GET_VAR_COMPLETE, &Evt, Param->Cookie);
            free( Evt.CurrentVal );
            free( Param );
            break;
            }
#endif /* EXCLUDE_SOAP == 0 */
        default:
            break;
    }

    UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
        "Exiting UpnpThreadDistribution \n" );
}
#endif /* INCLUDE_CLIENT_APIS */


/*!
 * \brief Get callback function ptr from a handle.
 *
 * \return Upnp_FunPtr
 */
Upnp_FunPtr GetCallBackFn(UpnpClient_Handle Hnd)
{
    return ( ( struct Handle_Info * )HandleTable[Hnd] )->Callback;
}


/* Assumes at most one client */
Upnp_Handle_Type GetClientHandleInfo(
    UpnpClient_Handle *client_handle_out,
    struct Handle_Info **HndInfo)
{
    Upnp_Handle_Type ret = HND_CLIENT;
    UpnpClient_Handle client;

    if (GetHandleInfo(1, HndInfo) == HND_CLIENT) {
        client = 1;
    } else if (GetHandleInfo(2, HndInfo) == HND_CLIENT) {
        client = 2;
    } else {
        client = -1;
        ret = HND_INVALID;
    }

    *client_handle_out = client;
    return ret;
}

/* NDS: WP1706: start */
Upnp_Handle_Type GetDeviceHandleInfoBis(
    const int AddressFamily,
    UpnpDevice_Handle device_handle_in,
    struct Handle_Info **HndInfo)
{

    /* Find it. */
    if (GetHandleInfo(device_handle_in, HndInfo) == HND_DEVICE) {
        if ((*HndInfo)->DeviceAf == AddressFamily) {
            return HND_DEVICE;
        }
    }
    return HND_INVALID;
}
/* NDS: WP1706: end */

#if 0 /* not used anymore for multidevice purpose */
Upnp_Handle_Type GetDeviceHandleInfo(
    const int AddressFamily,
    UpnpDevice_Handle *device_handle_out,
    struct Handle_Info **HndInfo)
{

    /* Find it. */
    for (*device_handle_out=1; *device_handle_out < NUM_HANDLE; (*device_handle_out)++) {
        if (GetHandleInfo(*device_handle_out, HndInfo) == HND_DEVICE) {
            if ((*HndInfo)->DeviceAf == AddressFamily) {
                return HND_DEVICE;
            }
        }
    }

    *device_handle_out = -1;
    return HND_INVALID;
}
#endif

Upnp_Handle_Type GetHandleInfo(
    UpnpClient_Handle Hnd,
    struct Handle_Info **HndInfo)
{
    Upnp_Handle_Type ret = UPNP_E_INVALID_HANDLE;

    DIAG_DECLARE_FUNCTION("GetHandleInfo");

    /* NDS: CQ232060 (UPNP_F46.5.REL): start */

    if( Hnd < 1 || Hnd >= NUM_HANDLE ) {
        UPNP_LOG_WARN(("Handle %d out of range", Hnd));
    } else if (HandleTable[Hnd] != NULL) {
        UPNP_LOG_INFO(("Found Handle %d", Hnd));
        *HndInfo = ( struct Handle_Info * )HandleTable[Hnd];
        ret = ((struct Handle_Info *)*HndInfo)->HType;
    }

    /* NDS: CQ232060 (UPNP_F46.5.REL): end */

    return ret;
}


int PrintHandleInfo(UpnpClient_Handle Hnd)
{
    struct Handle_Info * HndInfo;
    if (HandleTable[Hnd] != NULL) {
        HndInfo = HandleTable[Hnd];
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "Printing information for Handle_%d\n", Hnd);
        UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
            "HType_%d\n", HndInfo->HType);
#ifdef INCLUDE_DEVICE_APIS
            if(HndInfo->HType != HND_CLIENT)
                UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                    "DescURL_%s\n", HndInfo->DescURL );
#endif /* INCLUDE_DEVICE_APIS */
    } else {
        return UPNP_E_INVALID_HANDLE;
    }

    return UPNP_E_SUCCESS;
}


int getlocalhostname(char *out, size_t out_len)
{
    int ret = UPNP_E_SUCCESS;
    char tempstr[16]="";
    const char *p = NULL;

#ifdef STBS
      struct hostent *h=NULL;
    struct sockaddr_in LocalAddr;

    DIAG_DECLARE_FUNCTION("getlocalhostname");

#ifndef STBS
    gethostname(out, out_len);
#endif
         h=gethostbyname(out);
         if (h!=NULL){
             memcpy(&LocalAddr.sin_addr,h->h_addr_list[0],4);
        p = inet_ntop(AF_INET, &LocalAddr.sin_addr, tempstr, sizeof(tempstr));
        if (p) {
            strncpy(out, p, out_len);
        } else {
            UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
                "getlocalhostname: inet_ntop returned error\n" );
            ret = UPNP_E_INIT;
        }
    } else {
        UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
            "getlocalhostname: gethostbyname returned error\n" );
        ret = UPNP_E_INIT;
    }

#elif (defined(BSD) && BSD >= 199306) || defined(__FreeBSD_kernel__)
    struct ifaddrs *ifap, *ifa;

    if (getifaddrs(&ifap) != 0) {
        UpnpPrintf( UPNP_ALL, API, __FILE__, __LINE__,
            "DiscoverInterfaces: getifaddrs() returned error\n" );
        return UPNP_E_INIT;
    }

    /* cycle through available interfaces */
    for (ifa = ifap; ifa != NULL; ifa = ifa->ifa_next) {
        /* Skip loopback, point-to-point and down interfaces,
         * except don't skip down interfaces
         * if we're trying to get a list of configurable interfaces. */
        if ((ifa->ifa_flags & IFF_LOOPBACK) ||
            (!( ifa->ifa_flags & IFF_UP))) {
            continue;
        }
        if( ifa->ifa_addr->sa_family == AF_INET ) {
            /* We don't want the loopback interface. */
            if( ((struct sockaddr_in *)(ifa->ifa_addr))->sin_addr.s_addr ==
                htonl( INADDR_LOOPBACK ) ) {
                continue;
            }
            p = inet_ntop(AF_INET,
                &((struct sockaddr_in *)(ifa->ifa_addr))->sin_addr,
                tempstr, sizeof(tempstr));
            if (p) {
                strncpy(out, p, out_len);
            } else {
                UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                    "getlocalhostname: inet_ntop returned error\n");
                ret = UPNP_E_INIT;
            }
            UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
                "Inside getlocalhostname: after strncpy %s\n", out);
            break;
        }
    }
    freeifaddrs(ifap);

    ret = ifa ? UPNP_E_SUCCESS : UPNP_E_INIT;
#else
    char szBuffer[MAX_INTERFACES * sizeof( struct ifreq )];
    struct ifconf ifConf;
    struct ifreq ifReq;
    int nResult;
    long unsigned int i;
    int LocalSock;
    struct sockaddr_in LocalAddr;
    int j = 0;

    DIAG_DECLARE_FUNCTION("getlocalhostname");

    /* purify */
    memset(&ifConf,  0, sizeof(ifConf));
    memset(&ifReq,   0, sizeof(ifReq));
    memset(szBuffer, 0, sizeof(szBuffer));

    /* Create an unbound datagram socket to do the SIOCGIFADDR ioctl on.  */
    LocalSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (LocalSock < 0) {
        /* NDS: CQ169607: start */
        UPNP_LOG_FATAL(( "Can't create addrlist socket\n"));
        /* NDS: CQ169607: end */
        return UPNP_E_INIT;
    }
    /* Get the interface configuration information... */
    ifConf.ifc_len = sizeof szBuffer;
    ifConf.ifc_ifcu.ifcu_buf = ( caddr_t ) szBuffer;
    nResult = ioctl( LocalSock, SIOCGIFCONF, &ifConf );
    if( nResult < 0 ) {
        /* NDS: CQ169607: start */
        UPNP_LOG_FATAL(("DiscoverInterfaces: SIOCGIFCONF returned error\n"));
        /* NDS: CQ169607: end */
        close(LocalSock);
        return UPNP_E_INIT;
    }

    /* Cycle through the list of interfaces looking for IP addresses. */
    for (i = 0; i < (long unsigned int)ifConf.ifc_len && j < DEFAULT_INTERFACE; ) {
        struct ifreq *pifReq =
            ( struct ifreq * )( ( caddr_t ) ifConf.ifc_req + i );
        i += sizeof *pifReq;
        /* See if this is the sort of interface we want to deal with. */
        strcpy( ifReq.ifr_name, pifReq->ifr_name );
        if( ioctl( LocalSock, SIOCGIFFLAGS, &ifReq ) < 0 )
        {
            /* NDS: CQ169607: start */
            UPNP_LOG_ERROR(("Can't get interface flags for %s:\n", ifReq.ifr_name));
            /* NDS: CQ169607: end */
        }
        /* Skip loopback, point-to-point and down interfaces,
         * except don't skip down interfaces
         * if we're trying to get a list of configurable interfaces. */
        if ((ifReq.ifr_flags & IFF_LOOPBACK) ||
            (!(ifReq.ifr_flags & IFF_UP))) {
            continue;
        }
        if (pifReq->ifr_addr.sa_family == AF_INET) {
            /* Get a pointer to the address...*/
            memcpy( &LocalAddr, &pifReq->ifr_addr,
                    sizeof pifReq->ifr_addr );
            /* We don't want the loopback interface. */
            if (LocalAddr.sin_addr.s_addr ==
                htonl(INADDR_LOOPBACK)) {
                continue;
            }
        }
        /* increment j if we found an address which is not loopback
         * and is up */
        j++;
    }
    close(LocalSock);

    p = inet_ntop(AF_INET, &LocalAddr.sin_addr, tempstr, sizeof(tempstr));
    if (p) {
        strncpy(out, p, out_len);
    } else {
        UPNP_LOG_FATAL(("getlocalhostname: inet_ntop returned error\n"));
        ret = UPNP_E_INIT;
    }
    UpnpPrintf(UPNP_ALL, API, __FILE__, __LINE__,
        "Inside getlocalhostname: after strncpy %s\n", out);
#endif
    return ret;
}


#ifdef INCLUDE_DEVICE_APIS
#if EXCLUDE_SSDP == 0
void AutoAdvertise(void *input)
{
    upnp_timeout *event = ( upnp_timeout * ) input;

    UpnpSendAdvertisement( event->handle, *( ( int * )event->Event ) );
    free_upnp_timeout( event );
}
#endif /* EXCLUDE_SSDP == 0 */
#endif /* INCLUDE_DEVICE_APIS */


#ifdef INTERNAL_WEB_SERVER
int UpnpSetWebServerRootDir(const char *rootDir)
{
     DIAG_DECLARE_FUNCTION("UpnpSetWebServerRootDir");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
     DIAG_LOG_FN_ENTRY(diag_upnp);

    if( ( rootDir == NULL ) || ( strlen( rootDir ) == 0 ) ) {
        return UPNP_E_INVALID_PARAM;
    }

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: rootDir = %s",rootDir));
#endif

    membuffer_destroy( &gDocumentRootDir );

    return web_server_set_root_dir(rootDir);
}
#endif /* INTERNAL_WEB_SERVER */


int UpnpAddVirtualDir(const char *newDirName)
{
    virtualDirList *pNewVirtualDir;
    virtualDirList *pLast;
    virtualDirList *pCurVirtualDir;
    char dirName[NAME_SIZE]="";

     DIAG_DECLARE_FUNCTION("UpnpAddVirtualDir");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
     DIAG_LOG_FN_ENTRY(diag_upnp);

    if( ( newDirName == NULL ) || ( strlen( newDirName ) == 0 ) ) {
        return UPNP_E_INVALID_PARAM;
    }

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: newDirName = %s",newDirName));
#endif

    if( *newDirName != '/' ) {
        dirName[0] = '/';
        strncpy( dirName + 1, newDirName, sizeof(dirName) - 2 );
    } else {
        strncpy( dirName, newDirName, sizeof(dirName) - 1 );
    }

    pCurVirtualDir = pVirtualDirList;
    while( pCurVirtualDir != NULL ) {
        /* already has this entry */
        if( strcmp( pCurVirtualDir->dirName, dirName ) == 0 ) {
            return UPNP_E_SUCCESS;
        }

        pCurVirtualDir = pCurVirtualDir->next;
    }

    pNewVirtualDir =
        ( virtualDirList * ) calloc( 1, sizeof( virtualDirList ) );
    if( pNewVirtualDir == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }
    pNewVirtualDir->next = NULL;
    strncpy( pNewVirtualDir->dirName, dirName, sizeof(pNewVirtualDir->dirName) - 1 );
    *( pNewVirtualDir->dirName + strlen( dirName ) ) = 0;

    if( pVirtualDirList == NULL ) { /* first virtual dir */
        pVirtualDirList = pNewVirtualDir;
    } else {
        pLast = pVirtualDirList;
        while( pLast->next != NULL ) {
            pLast = pLast->next;
        }
        pLast->next = pNewVirtualDir;
    }

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}


int UpnpRemoveVirtualDir(const char *dirName)
{
    virtualDirList *pPrev;
    virtualDirList *pCur;
    int found = 0;

     DIAG_DECLARE_FUNCTION("UpnpRemoveVirtualDir");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
     DIAG_LOG_FN_ENTRY(diag_upnp);

    if( dirName == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

    if( pVirtualDirList == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: dirName = %s",dirName));
#endif

    /* Handle the special case where the directory that we are */
    /* removing is the first and only one in the list. */
    if( ( pVirtualDirList->next == NULL ) &&
        ( strcmp( pVirtualDirList->dirName, dirName ) == 0 ) ) {
        free( pVirtualDirList );
        pVirtualDirList = NULL;
        return UPNP_E_SUCCESS;
    }

    pCur = pVirtualDirList;
    pPrev = pCur;

    while( pCur != NULL ) {
        if( strcmp( pCur->dirName, dirName ) == 0 ) {
            pPrev->next = pCur->next;
            free( pCur );
            found = 1;
            break;
        } else {
            pPrev = pCur;
            pCur = pCur->next;
        }
    }

    if( found == 1 )
        return UPNP_E_SUCCESS;
    else
        return UPNP_E_INVALID_PARAM;
}


void UpnpRemoveAllVirtualDirs(void)
{
    virtualDirList *pCur;
    virtualDirList *pNext;

    DIAG_DECLARE_FUNCTION("UpnpRemoveAllVirtualDirs");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return ;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


    pCur = pVirtualDirList;

    while( pCur != NULL ) {
        pNext = pCur->next;
        free( pCur );

        pCur = pNext;
    }

    pVirtualDirList = NULL;
}


int UpnpEnableWebserver(int enable)
{
    int retVal;

     DIAG_DECLARE_FUNCTION("UpnpEnableWebserver");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
        return UPNP_E_FINISH;
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: enable = %d",enable));
#endif

    switch ( enable ) {
#ifdef INTERNAL_WEB_SERVER
        case TRUE:
            if( ( retVal = web_server_init(  ) ) != UPNP_E_SUCCESS ) {
                return retVal;
            }
            bWebServerState = WEB_SERVER_ENABLED;
            SetHTTPGetCallback( web_server_callback );
            break;

        case FALSE:
            web_server_destroy(  );
            bWebServerState = WEB_SERVER_DISABLED;
            SetHTTPGetCallback( NULL );
            break;
#endif /* INTERNAL_WEB_SERVER */
        default:
            return UPNP_E_INVALID_PARAM;
    }

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);
    return UPNP_E_SUCCESS;
}


/*!
 * \brief Checks if the webserver is enabled or disabled.
 *
 * \return 1, if webserver is enabled or 0, if webserver is disabled.
 */
int UpnpIsWebserverEnabled(void)
{
    if (UpnpSdkInit != 1) {
        return 0;
    }

    return bWebServerState == WEB_SERVER_ENABLED;
}


int UpnpVirtualDir_set_GetInfoCallback(VDCallback_GetInfo callback)
{
    int ret = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_GetInfoCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.get_info = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpVirtualDir_set_OpenCallback(VDCallback_Open callback)
{
    int ret = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_OpenCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.open = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpVirtualDir_set_ReadCallback(VDCallback_Read callback)
{
    int ret = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_ReadCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.read = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpVirtualDir_set_WriteCallback(VDCallback_Write callback)
{
    int ret = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_WriteCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.write = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpVirtualDir_set_SeekCallback(VDCallback_Seek callback)
{
    int ret = UPNP_E_SUCCESS;
    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_SeekCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.seek = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


int UpnpVirtualDir_set_CloseCallback(VDCallback_Close callback)
{
    int ret = UPNP_E_SUCCESS;
    UPNP_LOG_FN_ENTRY("UpnpVirtualDir_set_CloseCallback");

    if (!callback) {
            ret = UPNP_E_INVALID_PARAM;
    } else {
        virtualDirCallback.close = callback;
    }
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}

/* NDS: CQ1012768: start */
/* function is redundant with UpnpSetMaxContentLength, so not necessary */

#ifdef UNUSED_UPNP_CODE

int UpnpSetContentLength(UpnpClient_Handle Hnd, size_t contentLength)
{
    int errCode = UPNP_E_SUCCESS;
    struct Handle_Info *HInfo = NULL;

    UPNP_LOG_FN_ENTRY("UpnpSetContentLength");

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: Hnd = %x",Hnd));
    UPNP_LOG_PARAMS(("param: contentLength = %lu",contentLength));
#endif

    do {
        if (UpnpSdkInit != 1) {
            errCode = UPNP_E_FINISH;
            break;
        }

        HandleWriteLock(  );

        errCode = GetHandleInfo( Hnd, &HInfo );
        if( errCode != HND_DEVICE ) {
            errCode = UPNP_E_INVALID_HANDLE;
            break;
        }
        if( contentLength > MAX_SOAP_CONTENT_LENGTH ) {
            errCode = UPNP_E_OUTOF_BOUNDS;
            break;
        }
        g_maxContentLength = contentLength;
    } while (0);

    HandleUnlock();

    UPNP_LOG_FN_EXIT(errCode);
    return errCode;
}
#endif /* NDS: CQ1012768: end */


int UpnpSetMaxContentLength(size_t contentLength)
{
    int errCode = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("UpnpSetContentLength");

#ifdef _DEBUG_LOG_PARAMS
    UPNP_LOG_PARAMS(("param: contentLength = %lu",contentLength));
#endif

    do {
        if (UpnpSdkInit != 1) {
            errCode = UPNP_E_FINISH;
            break;
        }
        g_maxContentLength = contentLength;
    } while(0);


    UPNP_LOG_FN_EXIT(errCode);
    return errCode;
}

/**************************************************************************
 * Function: UpnpNodetoString
 *
 * Parameters:
 *    IN SYSTEMUTIL_XML_Node_t doc: doc passed by the user
 *
 * Description:
 *    This function converts the doc into a string chain
 *    and copies the string in UPnP context
 *
 * Return Values: DOMString
 *
 ***************************************************************************/

DOMString UpnpNodetoString(SYSTEMUTIL_XML_Node_t doc)
{
    return SYSTEMUTIL_XML_NodetoString(doc, g_UPNP_context);

}

/*
 * Function: ResetFilterStrings
 *
 * Parameters: void
 *
 * Description:
 *     free filter string items if necessary and sets all to NULL
 *
 * Return: void
 * */
static void ResetFilterStrings(char *Filter[])
{
    int i;
    for(i = 0; i < FILTER_MAX; i++)
    {
        if(Filter[i] != NULL)
        {
            free(Filter[i]);
            Filter[i] = NULL;
        }
    }
}

/* NDS: WP1784: changes in the way UPNP gets the User Agent, device filter and Accept-Language */

/**************************************************************************
 * Function: UPnPSetClientProperty
 *
 * Parameters:
 *    IN UPNP_ClientPropertyType property: property type that the application will set
 *    IN int NumOfParams: number of params to be passed
 *    IN char ** string: string array
 *
 * Description:
 *    This function stores the properties that will be applied for all the UPNP clients
 *
 * Return Values: int
 *
 ***************************************************************************/
int UPnPSetClientProperty(UPNP_ClientPropertyType property,
                                                int NumOfParams,
                                                char** string)
{
    int ret = UPNP_E_INVALID_PARAM;
    int i = 0;

    DIAG_DECLARE_FUNCTION("UPnPSetClientProperty");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
    {
        return UPNP_E_FINISH;
    }
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


    UPNP_LOG_INFO(("input params property = [%d] NumOfParams = [%d]", property, NumOfParams));

    /* Client likes to unset a property */
    if((NumOfParams == 0) && (string == NULL))
    {
        switch(property)
        {
        case UPNP_ClientPropertyType_Device_filter:
            ResetFilterStrings( (char **)&gRegisteredProperties.deviceFilter);
            gRegisteredProperties.NbDeviceFilterStrings = 0;
            break;
        case UPNP_ClientPropertyType_Domain_Id:
            ResetFilterStrings( (char **)&gRegisteredProperties.deviceDomainIDFilter);
            gRegisteredProperties.NbDeviceDomainIDFilterStrings = 0;
            break;
        case UPNP_ClientPropertyType_User_agent:
            gRegisteredProperties.cli_user_agent = NULL;
            break;
        case UPNP_ClientPropertyType_Accept_language:
            gRegisteredProperties.accept_language = NULL;
            break;
        default:
            break;
        }
    
        if((UPNP_ClientPropertyType_None < property) && (property < UPNP_ClientPropertyType_Lastvalue))
        {
            ret = UPNP_E_SUCCESS;
            goto end;
        }
    }

    if( (property <= UPNP_ClientPropertyType_None) || (property >= UPNP_ClientPropertyType_Lastvalue)
        || (string == NULL) || (NumOfParams <= 0) )
    {
        UPNP_LOG_WARN(("one or more invalid parameter"));
        goto end;
    }

    UPNP_LOG_INFO(("ade: testing input params"));

    /* check that number of params > 1 corresponds to the Filter option */
    if( ( ((property == UPNP_ClientPropertyType_User_agent) || (property == UPNP_ClientPropertyType_Accept_language))
        && (NumOfParams != 1)) || ( (property == UPNP_ClientPropertyType_Device_filter) && (NumOfParams > FILTER_MAX) ) 
        || ( (property == UPNP_ClientPropertyType_Domain_Id) && (NumOfParams > FILTER_MAX) ))
    {
        UPNP_LOG_WARN(("invalid number of params %d for option",NumOfParams));
        goto end;
    }

    /* TODO: max User agent length shouldn't be more than 200-1 */

    UPNP_LOG_INFO(("ade: check for input array"));

    for(i = 0; i < NumOfParams; i++)
    {
        if(string[i] == NULL)
        {
            UPNP_LOG_WARN(("NULL pointer in the array"));
            goto end;
        }
    }

    LOCK_PROP_MUTEX();

    /* TODO: max http header length ?? Need to check for overloads !! */
    if(property == UPNP_ClientPropertyType_User_agent)
    {
        gRegisteredProperties.cli_user_agent = strdup(string[0]);
        UPNP_LOG_INFO(("gRegisteredProperties.cli_user_agent = [%s]", gRegisteredProperties.cli_user_agent));
    }
    if(property == UPNP_ClientPropertyType_Accept_language)
    {
        gRegisteredProperties.accept_language = strdup(string[0]);
        UPNP_LOG_INFO(("gRegisteredProperties.accept_language = [%s]", gRegisteredProperties.accept_language));
    }
    if(property == UPNP_ClientPropertyType_Device_filter)
    {
        for(i = 0; i < NumOfParams; i++)
        {
            gRegisteredProperties.deviceFilter[i] = strdup(string[i]);
            UPNP_LOG_INFO(("gRegisteredProperties.deviceFilter[%d] = [%s]", i, gRegisteredProperties.deviceFilter[i]));
        }
        gRegisteredProperties.NbDeviceFilterStrings = NumOfParams;
        UPNP_LOG_INFO(("gRegisteredProperties.NbDeviceFilterStrings = [%d]", gRegisteredProperties.NbDeviceFilterStrings));
    }
    if(property == UPNP_ClientPropertyType_Domain_Id)
    {
        for(i = 0; i < NumOfParams; i++)
        {
            gRegisteredProperties.deviceDomainIDFilter[i] = strdup(string[i]);
            UPNP_LOG_INFO(("gRegisteredProperties.deviceDomainIDFilter[%d] = [%s]", i, gRegisteredProperties.deviceDomainIDFilter[i]));
        }
        gRegisteredProperties.NbDeviceDomainIDFilterStrings = NumOfParams;
        UPNP_LOG_INFO(("gRegisteredProperties.NbDeviceDomainIDFilterStrings = [%d]", gRegisteredProperties.NbDeviceDomainIDFilterStrings));
    }

    UNLOCK_PROP_MUTEX();

    ret = UPNP_E_SUCCESS;

end:
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}

/**************************************************************************
 * Function: UPnPSetDeviceProperty
 *
 * Parameters:
 *    IN UPNP_DevicePropertyType property: property type that the application will set
 *    IN int NumOfParams: number of params to be passed
 *    IN char ** string: string array
 *
 * Description:
 *    This function stores the properties that will be applied for all the UPNP devices
 *
 * Return Values: int
 *
 ***************************************************************************/
int UPnPSetDeviceProperty(UPNP_DevicePropertyType property,
                                                int NumOfParams,
                                                char** string)
{
    int ret = UPNP_E_SUCCESS;
    int i = 0;

    DIAG_DECLARE_FUNCTION("UPnPSetDeviceProperty");
#ifdef DEBUG
    if (UpnpSdkInit != 1)
    {
        return UPNP_E_FINISH;
    }
#endif
    DIAG_LOG_FN_ENTRY(diag_upnp);


    UPNP_LOG_INFO(("input params property = [%d] NumOfParams = [%d]", property, NumOfParams));

    /* Client likes to unset a property */
    if((NumOfParams == 0) && (string == NULL))
    {
        switch(property)
        {
        case UPNP_DevicePropertyType_Server_header:
            gRegisteredProperties.server_header = NULL;
            break;
        case UPNP_DevicePropertyType_Client_filter:
            ResetFilterStrings( (char **)&gRegisteredProperties.clientFilter);
            gRegisteredProperties.NbClientFilterStrings = 0;
            break;
        case UPNP_DevicePropertyType_Domain_Id:
            ResetFilterStrings( (char **)&gRegisteredProperties.clientDomainIDFilter);
            gRegisteredProperties.NbClientDomainIDFilterStrings = 0;            
            break;
        default:
            ret = UPNP_E_INVALID_PARAM;
            goto end;
            break;
        }

        if((UPNP_DevicePropertyType_None < property) && (property < UPNP_DevicePropertyType_Lastvalue))
        {
            goto end;
        }
    }

    if( (property <= UPNP_DevicePropertyType_None) || (property >= UPNP_DevicePropertyType_Lastvalue)
            || (string == NULL) || (NumOfParams <= 0) )
    {
        UPNP_LOG_WARN(("one or more invalid parameter"));
        ret = UPNP_E_INVALID_PARAM;
        goto end;
    }

    UPNP_LOG_INFO(("ade: check for input array"));

    for(i = 0; i < NumOfParams; i++)
    {
        if(string[i] == NULL)
        {
            UPNP_LOG_WARN(("NULL pointer in the array"));
            ret = UPNP_E_INVALID_PARAM;
            goto end;
        }
    }

    LOCK_PROP_MUTEX();

    switch(property)
    {
    case UPNP_DevicePropertyType_Server_header:
        gRegisteredProperties.server_header = strdup(string[0]);
        UPNP_LOG_INFO(("gRegisteredProperties.server_header = [%s]", gRegisteredProperties.server_header));
        break;
    case UPNP_DevicePropertyType_Client_filter:
        for(i = 0; i < NumOfParams; i++)
        {
            gRegisteredProperties.clientFilter[i] = strdup(string[i]);
            UPNP_LOG_INFO(("gRegisteredProperties.clientFilter[%d] = [%s]", i, gRegisteredProperties.clientFilter[i]));
        }
        gRegisteredProperties.NbClientFilterStrings = NumOfParams;
        UPNP_LOG_INFO(("gRegisteredProperties.NbClientFilterStrings = [%d]", gRegisteredProperties.NbClientFilterStrings));
        break;
    case UPNP_DevicePropertyType_Domain_Id:
        for(i = 0; i < NumOfParams; i++)
        {
            gRegisteredProperties.clientDomainIDFilter[i] = strdup(string[i]);
            UPNP_LOG_INFO(("gRegisteredProperties.clientDomainIDFilter[%d] = [%s]", i, gRegisteredProperties.clientDomainIDFilter[i]));
        }
        gRegisteredProperties.NbClientDomainIDFilterStrings = NumOfParams;
        UPNP_LOG_INFO(("gRegisteredProperties.NbClientDomainIDFilterStrings = [%d]", gRegisteredProperties.NbClientDomainIDFilterStrings));
        break;        
    default:
        ret = UPNP_E_INVALID_PARAM;
        UNLOCK_PROP_MUTEX();
        goto end;
        break;
    }

    UNLOCK_PROP_MUTEX();

end:
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}

void UpnpFreePropStructure(void)
{

    UPNP_LOG_FN_ENTRY("UpnpFreePropStructure");

    osport_rwlock_destroy(&gRegisteredProperties.lock);
    UPNP_LOG_INFO(("clear all filters applied"));

#ifdef INCLUDE_CLIENT_APIS
    if(gRegisteredProperties.cli_user_agent != NULL)
    {
        free(gRegisteredProperties.cli_user_agent);
        gRegisteredProperties.cli_user_agent = NULL;
    }
    if(gRegisteredProperties.accept_language != NULL)
    {
        free(gRegisteredProperties.accept_language);
        gRegisteredProperties.accept_language = NULL;
    }
    ResetFilterStrings((char **)&gRegisteredProperties.deviceFilter);
    ResetFilterStrings((char **)&gRegisteredProperties.deviceDomainIDFilter);
#endif

#ifdef INCLUDE_DEVICE_APIS
    if(gRegisteredProperties.server_header != NULL)
    {
        free(gRegisteredProperties.server_header);
        gRegisteredProperties.server_header = NULL;
    }
    ResetFilterStrings((char **)&gRegisteredProperties.clientFilter);
    ResetFilterStrings((char **)&gRegisteredProperties.clientDomainIDFilter);
#endif
    
    (void)memset(&gRegisteredProperties, 0, sizeof(RegisteredProperties));
}

char * GetInternalUserAgent(void)
{
    char *u_agent = NULL;

    UPNP_LOG_FN_ENTRY("GetInternalUserAgent");

    LOCK_PROP_MUTEX();

    if(gRegisteredProperties.cli_user_agent != NULL)
    {
        UPNP_LOG_INFO(("UAgent: %s!!", gRegisteredProperties.cli_user_agent));
        u_agent = strdup(gRegisteredProperties.cli_user_agent);
    }

    UNLOCK_PROP_MUTEX();
    return u_agent;
}

char * GetServerHeader(void)
{
    char *server_header = NULL;

    UPNP_LOG_FN_ENTRY("GetServerHeader");

    LOCK_PROP_MUTEX();

    if(gRegisteredProperties.server_header != NULL)
    {
        UPNP_LOG_INFO(("server-header: %s!!", gRegisteredProperties.server_header));
        server_header = strdup(gRegisteredProperties.server_header);
    }

    UNLOCK_PROP_MUTEX();
    return server_header;
}

char **GetDeviceFilterStrings(int *NbStrings)
{
    char ** filter_strings = NULL;
    int i = 0;

    UPNP_LOG_FN_ENTRY("GetDeviceFilterStrings");

    LOCK_PROP_MUTEX();

    filter_strings = malloc(sizeof(char *) * gRegisteredProperties.NbDeviceFilterStrings);

    *NbStrings = gRegisteredProperties.NbDeviceFilterStrings;

    for(i = 0; i < gRegisteredProperties.NbDeviceFilterStrings; i++)
    {
        UPNP_LOG_INFO(("gRegisteredProperties.deviceFilter[%d] = [%s]", i, gRegisteredProperties.deviceFilter[i]));
        filter_strings[i] = strdup(gRegisteredProperties.deviceFilter[i]);
    }

    UNLOCK_PROP_MUTEX();

    UPNP_LOG_FN_EXIT(filter_strings);

    return filter_strings;
}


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

char **GetDomain_IdStrings(int *NbStrings)
{
    char ** filter_strings = NULL;
    int i = 0;

    UPNP_LOG_FN_ENTRY("GetDeviceFilterStrings");

    LOCK_PROP_MUTEX();

    filter_strings = malloc(sizeof(char *) * gRegisteredProperties.NbDeviceDomainIDFilterStrings);
    UPNP_LOG_INFO(("gRegisteredProperties.NbDeviceDomainIDFilterStrings = [%d]", gRegisteredProperties.NbDeviceDomainIDFilterStrings));

    *NbStrings = gRegisteredProperties.NbDeviceDomainIDFilterStrings;

    for(i = 0; i < gRegisteredProperties.NbDeviceDomainIDFilterStrings; i++)
    {
        UPNP_LOG_INFO(("gRegisteredProperties.deviceDomainIDFilter[%d] = [%s]", i, gRegisteredProperties.deviceDomainIDFilter[i]));
        filter_strings[i] = strdup(gRegisteredProperties.deviceDomainIDFilter[i]);
    }

    UNLOCK_PROP_MUTEX();

    UPNP_LOG_FN_EXIT(filter_strings);

    return filter_strings;
}

/*
*    This function convert MainString and matchString to same case and find a match string in mainString.
*    returns TRUE if match found else returns FALSE
*/
static bool checkMatchingFilterString(char *mainString, char *matchFilter[], int NbMatchFilters)
{
    int i;
    UPNP_LOG_FN_ENTRY("checkMatchingFilterString");
    for(i = 0; i < NbMatchFilters; i++)
    {
        if(no_posix_strcasestr(mainString, matchFilter[i]) != NULL)
        {
            UPNP_LOG_INFO(("match found ==> ![%s]! in ![%s]!\n", mainString, matchFilter[i]));
            return TRUE;
        }
    }
    return FALSE;
}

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

int CheckObjectFiltering(const char *header, Upnp_Handle_Type type)
{
    bool found = FALSE, foundFilter = TRUE, foundDomain = TRUE;
    int nbstrings = 0;

    UPNP_LOG_FN_ENTRY("CheckObjectFiltering");

    UPNP_LOG_PARAMS(("header = [%s]\n type = [%d]", header, type));

    LOCK_PROP_MUTEX();

#ifdef INCLUDE_DEVICE_APIS
    if(type == HND_DEVICE)
    {
        nbstrings = gRegisteredProperties.NbClientFilterStrings;
        
        if(gRegisteredProperties.NbClientFilterStrings > 0)
        {
            foundFilter = FALSE;
            UPNP_LOG_INFO(("clientFiltering enabled on device"));
            if(checkMatchingFilterString((char *)header, (char **)&gRegisteredProperties.clientFilter, gRegisteredProperties.NbClientFilterStrings) == TRUE)
            {
                foundFilter = TRUE;
            }                
        }
        if (gRegisteredProperties.NbClientDomainIDFilterStrings > 0)
        {
            foundDomain = FALSE;
            UPNP_LOG_INFO(("client-domainID filtering is enabled on device"));
            if(checkMatchingFilterString((char *)header, (char **)&gRegisteredProperties.clientDomainIDFilter, gRegisteredProperties.NbClientDomainIDFilterStrings)==TRUE)
            {
                foundDomain = TRUE;
            }
        }
    }
#endif
#ifdef INCLUDE_CLIENT_APIS
    if(type == HND_CLIENT)
    {
        nbstrings = gRegisteredProperties.NbDeviceFilterStrings;

        if(gRegisteredProperties.NbDeviceFilterStrings > 0)
        {
            foundFilter = FALSE;
            UPNP_LOG_INFO(("deviceFiltering enabled on client"));
            if(checkMatchingFilterString((char *)header, (char **)&gRegisteredProperties.deviceFilter, gRegisteredProperties.NbDeviceFilterStrings) == TRUE)
            {
                foundFilter = TRUE;
            }                
        }
        if (gRegisteredProperties.NbDeviceDomainIDFilterStrings > 0)
        {
            foundDomain = FALSE;
            UPNP_LOG_INFO(("devive-domainID filtering is enabled on client"));
            if(checkMatchingFilterString((char *)header, (char **)&gRegisteredProperties.deviceDomainIDFilter, gRegisteredProperties.NbDeviceDomainIDFilterStrings)==TRUE)
            {
                foundDomain = TRUE;
            }
        }
    }
#endif

    UNLOCK_PROP_MUTEX();

    /* If Device Filtering is OFF we should check config file settings
     * Else if product name (user-agent) is found in device filter list, check is also validated
     */

    if(nbstrings == 0) /* Device filter is not set by API */
    {
        if(gConfFileData.filter_params.enabled)
        {
            if(no_posix_strcasestr(header, gConfFileData.filter_params.filter_name) != NULL)
            {
                found = TRUE;
                UPNP_LOG_INFO(("Device found\n"));
            }
            return found;/*return FALSE if default filter match is not found*/
        }
        else
        {
            UPNP_LOG_INFO(("NO filtering option is enabled"));
            return TRUE;
        }
    }

    found = foundFilter & foundDomain ;

    return (int)((found) || (nbstrings == 0));
}

/*
 * Description: Checks if server description contains one of the device filters set by the client/control point
 *
 * @param:
 *         [IN] char *server_desc:    buffer address or null-terminated string
 *         [IN] int length:        if server_desc is a buffer address, length should be given
 *                                 if server_desc is a null-terminated string, length can be set to -1 to avoid extra memcpy
 * */
bool CheckServerDescription(const char *server_desc, int length)
{
    UPNP_LOG_FN_ENTRY("CheckServerDescription");

    if(length > 0)
    {
        char *server_desc_string = NULL; // null-terminated string
        bool ret = false;

        server_desc_string = (char*)malloc((size_t)length + 1U);
        if(server_desc_string != NULL)
        {
            (void)memcpy(server_desc_string, server_desc, (size_t)length);
            server_desc_string[length] = 0;
            ret = CheckObjectFiltering(server_desc_string, HND_CLIENT);
            free(server_desc_string);
            return ret;
        }
        else
            return false;
    }
    else
    {
        /* If length == -1, server_desc is already a null-terminated string */
        return CheckObjectFiltering(server_desc, HND_CLIENT);
    }
}

int GetDeviceFilterNumber(void)
{
    int nb = 0;

    UPNP_LOG_FN_ENTRY("GetDeviceFilterNumber");

    LOCK_PROP_MUTEX();

    nb = gRegisteredProperties.NbDeviceFilterStrings;

    UNLOCK_PROP_MUTEX();
    return nb;
}

int GetClientFilterNumber(void)
{
    int nb = 0;

    UPNP_LOG_FN_ENTRY("GetDeviceFilterNumber");

    LOCK_PROP_MUTEX();

    nb = gRegisteredProperties.NbClientFilterStrings;

    UNLOCK_PROP_MUTEX();
    return nb;
}


/* NDS: WP1784: end */


/* @} UPnPAPI */
