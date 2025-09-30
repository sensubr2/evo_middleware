/**************************************************************************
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
 **************************************************************************/

/*!
 * \addtogroup SSDPlib
 *
 * @{
 * 
 * \file
 */

#include "config.h"

#ifdef INCLUDE_DEVICE_APIS
#if EXCLUDE_SSDP == 0
#include <assert.h>
#include <stdio.h>
#include "ssdplib.h"
#include "upnpapi.h"
#include "ThreadPool.h"
#include "httpparser.h"
#include "httpreadwrite.h"
#include "statcodes.h"
#include "unixutil.h"

#ifdef NDS_CHANGE
 #include <ws2tcpip.h>
 #include <winsock2.h>
 #include <cygwin/in.h>
#else
#include <netinet/in.h>
#endif

#define MSGTYPE_SHUTDOWN		0
#define MSGTYPE_ADVERTISEMENT	1
#define MSGTYPE_REPLY			2

void *advertiseAndReplyThread(void *data)
{
    SsdpSearchReply *arg = ( SsdpSearchReply * ) data;

    AdvertiseAndReply( 0, arg->handle,
                       arg->event.RequestType,
                       (struct sockaddr *)&arg->dest_addr,
                       arg->event.DeviceType,
			  arg->event.UDN, arg->event.ServiceType, arg->MaxAge);
    free( arg );

    return NULL;
}

#ifdef INCLUDE_DEVICE_APIS
void ssdp_handle_device_request(http_message_t *hmsg, struct sockaddr_storage *dest_addr)
{
#define MX_FUDGE_FACTOR 10
    int handle = 1;
    struct Handle_Info *dev_info = NULL;
    memptr hdr_value;
    int mx;
    char save_char;
    SsdpEvent event;
    int ret_code;
    /* NDS: WP1706: start */
    SsdpSearchReply *threadArg;
    /* NDS: WP1706: end */
    ThreadPoolJob job;
    int replyTime;
    int maxAge;

    UPNP_LOG_FN_ENTRY("ssdp_handle_device_request");

	/* check man hdr. */
    if( httpmsg_find_hdr( hmsg, HDR_MAN, &hdr_value ) == NULL ||
        memptr_cmp( &hdr_value, "\"ssdp:discover\"" ) != 0 ) {
        return;                 // bad or missing hdr
    }
    // MX header
    if( httpmsg_find_hdr( hmsg, HDR_MX, &hdr_value ) == NULL ||
        ( mx = raw_to_int( &hdr_value, 10 ) ) < 0 ) {
        return;
    }
    // ST header
    if( httpmsg_find_hdr( hmsg, HDR_ST, &hdr_value ) == NULL ) {
        return;
    }
    save_char = hdr_value.buf[hdr_value.length];
    hdr_value.buf[hdr_value.length] = '\0';
    ret_code = ssdp_request_type( hdr_value.buf, &event );
	/* restore. */
	hdr_value.buf[hdr_value.length] = save_char;
	if (ret_code == -1)
		/* bad ST header. */
		return;

#ifdef _DEBUG_LOG_FULL
     UPNP_LOG_INFO(("got an SSDP search message with MX =%d\n", mx ));
     UPNP_LOG_INFO(("DeviceType = %s\n", event.DeviceType));
     UPNP_LOG_INFO(("DeviceUuid = %s\n", event.UDN));
     UPNP_LOG_INFO(("ServiceType = %s\n", event.ServiceType));
#endif

	 /* NDS: WP1706: start */

	 /* need to check if ctrlpt request matches each device */
    for (handle = 1; handle < NUM_HANDLE; ++handle )
    {
    	HandleWriteLock(  );
		/* searching for device handle */
    	if( GetDeviceHandleInfoBis(dest_addr->ss_family, handle, &dev_info ) != HND_DEVICE ) {
			HandleUnlock(  ); // no info found

			/* NDS: WP1706: end */
    	}
		else {

            maxAge = dev_info->MaxAge;
            HandleUnlock(  );
            /* NDS: WP1706: start */
            threadArg = ( SsdpSearchReply * ) malloc( sizeof( SsdpSearchReply ) );

            threadArg->handle = handle;
            memcpy(&threadArg->dest_addr, dest_addr, sizeof(threadArg->dest_addr));
            threadArg->event = event;
            threadArg->MaxAge = maxAge;

            TPJobInit( &job, advertiseAndReplyThread, threadArg );
                    /* NDS: WP1706: end */

            TPJobSetFreeFunction( &job, ( free_routine ) free );

            /* NDS: CQ947543: start (missing in the open source code) */
            TPJobSetPriority( &job, MED_PRIORITY );
            /* NDS: CQ947543: end */

            //Subtract a percentage from the mx
            //to allow for network and processing delays
            // (i.e. if search is for 30 seconds,
            //       respond withing 0 - 27 seconds)

            if( mx >= 2 ) {
                mx -= MAXVAL( 1, mx / MX_FUDGE_FACTOR );
            }

            if( mx < 1 ) {
                mx = 1;
            }

            replyTime = rand(  ) % mx;

            /* NDS: CQ740229: start */
            /* let's have a 1 second minimum timeout when responding to M-SEARCH */
            if(replyTime == 0)
            {
                replyTime = 1;
            }
            /* NDS: CQ740229: end */

            /* NDS: CQ1203904: start */
            (void)TPJobSetPriority(&job, LOW_PRIORITY);

            /* memory trouble or alarm list full ? */
            ret_code = TimerThreadSchedule( &gTimerThread, replyTime, REL_SEC, &job,
                                 SHORT_TERM, NULL );
            if(ret_code != UPNP_E_SUCCESS)
            {
                UPNP_LOG_WARN(("about to discard following SSDP search message \n%s\n",hmsg->msg.buf ));
                free(threadArg);
            }
            /* NDS: CQ1203904: end */

		}

    }
#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- ssdp_handle_device_request"));
#endif

}
#endif


/************************************************************************
* Function : NewRequestHandler									
*																	
* Parameters:														
*		IN struct sockaddr_in * DestAddr: Ip address, to send the reply.
*		IN int NumPacket: Number of packet to be sent.
*		IN char **RqPacket:Number of packet to be sent.
*
* Description:														
*	This function works as a request handler which passes the HTTP 
*	request string to multicast channel then
*
* Returns: void *
*	1 if successful else appropriate error
***************************************************************************/
static int NewRequestHandler( IN struct sockaddr *DestAddr,
                   IN int NumPacket,
                   IN char **RqPacket )
{
    char errorBuffer[ERROR_BUFFER_LEN];
    SOCKET ReplySock;
    socklen_t socklen = sizeof( struct sockaddr_storage );
    int Index, l_error_flag = 0;
	/* NDS: CQ739114: start */
    struct in_addr replyAddr;
    uint8_t ttl = 4U;                //a/c to UPNP Spec
	/* NDS: CQ739114: end */
    /* a/c to UPNP Spec */
    struct sockaddr_in sourceAddr4;
    struct sockaddr_in6 sourceAddr6;
    int hops = 1;
    char buf_ntop[64];
    char preferInterfaceBuffer[16]={'\0'};
    int ret = UPNP_E_SUCCESS;

	DIAG_DECLARE_FUNCTION("NewRequestHandler");

    ReplySock = socket( DestAddr->sa_family, SOCK_DGRAM, 0 );
    if( ReplySock == INVALID_SOCKET ) {
		strerror_r(errno, errorBuffer, ERROR_BUFFER_LEN);
		UPNP_LOG_ERROR(("Error in socket(): %s\n", errorBuffer));
		return UPNP_E_OUTOF_SOCKET;
    }
    /* ADE */
    memset( ( void * )&sourceAddr4, 0, sizeof( struct sockaddr_in) );
    memset( ( void * )&sourceAddr6, 0, sizeof( struct sockaddr_in6) );

    switch(DestAddr->sa_family)
    {
        case (AF_INET):
            /*For projects where coexistence of Ethernet and WIFI is present, socket property is set on interface name required */ 
            (void)UpnpGetPreferredIfaceName(preferInterfaceBuffer);
            if(strlen(preferInterfaceBuffer) != 0)
            {
                if (setsockopt(ReplySock, SOL_SOCKET, SO_BINDTODEVICE,
                            (void *)preferInterfaceBuffer, sizeof(preferInterfaceBuffer)) < 0) 
                {
                    UPNP_LOG_ERROR(("socket setsockopt  SO_BINDTODEVICE failed\n"));
                }
            }
           sourceAddr4.sin_family = AF_INET;
           sourceAddr4.sin_addr.s_addr = inet_addr(gIF_IPV4);
           if( sourceAddr4.sin_addr.s_addr == INADDR_NONE)
           {
        	   l_error_flag = 1;
           }
           else
           {
               if( bind( ReplySock, (struct sockaddr *)&sourceAddr4, sizeof( sourceAddr4 ) ) != 0 )
               {
            	   UPNP_LOG_ERROR(("Error when binding socket to local address ! "));
            	   l_error_flag = 1;
               }
           }
           break;
        case (AF_INET6):

           sourceAddr6.sin6_family = AF_INET6;
           (void)inet_pton(sourceAddr6.sin6_family, gIF_IPV6, sourceAddr6.sin6_addr.s6_addr);
           /* see a better check */
           if( sourceAddr6.sin6_addr.s6_addr == NULL)
           {
        	   l_error_flag = 1;
           }
           else
           {
               if( bind( ReplySock, (struct sockaddr *)&sourceAddr6, sizeof( sourceAddr6 ) ) != 0 )
               {
            	   UPNP_LOG_ERROR(("Error when binding socket to local address ! "));
            	   l_error_flag = 1;
               }
           }
           break;
        default:
        	UPNP_LOG_ERROR(("unknown family type: %d\n", DestAddr->sa_family));
           break;
    }

    if( l_error_flag == 1 )
    {
        UpnpCloseSocket( ReplySock );
        return UPNP_E_SOCKET_BIND;
    }
    /* EDA */


     if (DestAddr->sa_family == AF_INET) {
	inet_ntop(AF_INET, &((struct sockaddr_in *)DestAddr)->sin_addr,
		 buf_ntop, sizeof(buf_ntop));

	/* NDS: CQ739114: start */
    replyAddr.s_addr = inet_addr( gIF_IPV4 );
    (void)xnet_ipv4_mcast_set_outgoing_interface(ReplySock, replyAddr );
    (void)xnet_ipv4_mcast_set_ttl( ReplySock, ttl);
	/* NDS: CQ739114: end */

	 socklen = sizeof(struct sockaddr_in);
      } else if(DestAddr->sa_family == AF_INET6) {
		inet_ntop(AF_INET6,
			  &((struct sockaddr_in6 *)DestAddr)->sin6_addr,
			  buf_ntop, sizeof(buf_ntop));
		/* NDS: CQ739114: start */
		setsockopt(ReplySock, IPPROTO_IPV6, IPV6_MULTICAST_IF,
			   (char *)&gIF_INDEX, sizeof(gIF_INDEX));
		setsockopt(ReplySock, IPPROTO_IPV6, IPV6_MULTICAST_HOPS,
			   (char *)&hops, sizeof(hops));
		/* NDS: CQ739114: end */
	} else {
		UPNP_LOG_ERROR(("Invalid destination address specified."));
		ret = UPNP_E_NETWORK_ERROR;
		goto end_NewRequestHandler;
	}


    for( Index = 0; Index < NumPacket; Index++ ) {
		ssize_t rc;
		UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
			   ">>> SSDP SEND to %s >>>\n%s\n",
			   buf_ntop, *(RqPacket + Index));
                rc = sendto( ReplySock, *( RqPacket + Index ),
			    strlen(*(RqPacket + Index)), 0, DestAddr, socklen);
		if (rc == -1) {
			strerror_r(errno, errorBuffer, ERROR_BUFFER_LEN);
			UPNP_LOG_ERROR(("Error in socket(): %s\n", errorBuffer));
			ret = UPNP_E_SOCKET_WRITE;
			goto end_NewRequestHandler;
		}
	}

 end_NewRequestHandler:
    shutdown( ReplySock, SD_BOTH );
    UpnpCloseSocket( ReplySock );
    return UPNP_E_SUCCESS;
}

/*!
 * \brief
*																	
 * \return 1 if an inet6 @ has been found.
 */
static int extractIPv6address(char *url, char *address)
{
	int i = 0;
	int j = 0;
	int ret = 0;

	while (url[i] != '[' && url[i] != '\0') {
		i++;
	}
	if (url[i] == '\0') {
		goto exit_function;
	}

	/* bracket has been found, we deal with an IPv6 address */
	i++;
	while (url[i] != '\0' && url[i] != ']') {
		address[j] = url[i];
		i++;
		j++;
	}
	if (url[i] == '\0') {
		goto exit_function;
	}

	if (url[i] == ']') {
		address[j] = '\0';
		ret = 1;
	}

 exit_function:
	return ret;
}

/*!
 * \brief
 *
 * \return 1 if the Url contains an ULA or GUA IPv6 address, 0 otherwise.
 */
static int isUrlV6UlaGua(char *descdocUrl)
{
	char address[INET6_ADDRSTRLEN];
	struct in6_addr v6_addr;

	if (extractIPv6address(descdocUrl, address)) {
		inet_pton(AF_INET6, address, &v6_addr);

		/* NDS: CQ739114: start */
		return !IN6_IS_ADDR_LINKLOCAL(&v6_addr);
		/* NDS: CQ739114: end */
	}

	return 0;
}

/*!
 * \brief Creates a HTTP request packet. Depending on the input parameter,
 * it either creates a service advertisement request or service shutdown
 * request etc.
 */
static void CreateServicePacket(
	/*! [in] type of the message (Search Reply, Advertisement
	 * or Shutdown). */
	int msg_type,
	/*! [in] ssdp type. */
	const char *nt,
	/*! [in] unique service name ( go in the HTTP Header). */
	char *usn,
	/*! [in] Location URL. */
	char *location,
	/*! [in] Service duration in sec. */
	int duration,
	/*! [out] Output buffer filled with HTTP statement. */
	char **packet,
	/*! [in] Address family of the HTTP request. */
	int AddressFamily)
{
    int ret_code;
    const char *nts;
    membuffer buf;

	/* Notf == 0 means service shutdown,
	 * Notf == 1 means service advertisement,
	 * Notf == 2 means reply */
    membuffer_init( &buf );
    buf.size_inc = 30;

    *packet = NULL;

    if( msg_type == MSGTYPE_REPLY ) {
        ret_code = http_MakeMessage( &buf, 1, 1,
	     "R" "sdc" "D" "sc" "ssc" "ssc" "ssc"
             "S" "Xc" "ssc" "sscc", HTTP_OK,
            "CACHE-CONTROL: max-age=", duration,
	    "EXT:", "LOCATION: ", location,
            "OPT: ", 
	    "\"http://schemas.upnp.org/upnp/1/0/\"; ns=01",
	    "01-NLS: ", gUpnpSdkNLSuuid, 
            X_USER_AGENT,
            "ST: ", nt,
            "USN: ", usn);
        if( ret_code != 0 ) {
            return;
        }
    } else if( msg_type == MSGTYPE_ADVERTISEMENT ||
               msg_type == MSGTYPE_SHUTDOWN ) {
        const char *host = NULL;

        if( msg_type == MSGTYPE_ADVERTISEMENT ) {
            nts = "ssdp:alive";
        } else                  // shutdown
        {
            nts = "ssdp:byebye";
        }

	/* NOTE: The CACHE-CONTROL and LOCATION headers are not present in
	* a shutdown msg, but are present here for MS WinMe interop. */
	if (AddressFamily == AF_INET)
		host = SSDP_IP;
	else {
		if (isUrlV6UlaGua(location))
			host = "[" SSDP_IPV6_SITELOCAL "]";
		else
			host = "[" SSDP_IPV6_LINKLOCAL "]";
	}

        ret_code = http_MakeMessage( &buf, 1, 1,
            "Q" "sssdc" "sdc" "ssc" "ssc" "ssc" 
            "ssc" "ssc" "S" "Xc" "sscc",
            HTTPMETHOD_NOTIFY, "*",(size_t) 1,
            "HOST: ", host, ":", SSDP_PORT,
            "CACHE-CONTROL: max-age=", duration,
            "LOCATION: ", location, "OPT: ",
	    "\"http://schemas.upnp.org/upnp/1/0/\"; ns=01",
	    "01-NLS: ", gUpnpSdkNLSuuid,
            "NT: ", nt,
            "NTS: ", nts,
            X_USER_AGENT,
            "USN: ", usn );
        if( ret_code != 0 ) {
            return;
        }

    } else {
        assert( 0 );            // unknown msg
    }

    *packet = membuffer_detach( &buf ); // return msg

    membuffer_destroy( &buf );

    return;
}

/************************************************************************
* Function : DeviceAdvertisement									
*																	
* Parameters:														
*	IN char * DevType : type of the device
*	IN int RootDev: flag to indicate if the device is root device
*	IN char * nt : ssdp type
*	IN char * usn : unique service name
*	IN char * location :Location URL.
*	IN int  duration :Service duration in sec.
*
* Description:														
*	This function creates the device advertisement request based on 
*	the input parameter, and send it to the multicast channel.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int DeviceAdvertisement( IN char *DevType,
                     int RootDev,
                     char *Udn,
                     IN char *Location,
                     IN int Duration,
                     IN int AddressFamily )
{
    struct sockaddr_storage __ss;
    struct sockaddr_in *DestAddr4 = (struct sockaddr_in *)&__ss;
    struct sockaddr_in6 *DestAddr6 = (struct sockaddr_in6 *)&__ss;

    //char Mil_Nt[LINE_SIZE]
    char Mil_Usn[LINE_SIZE];
    char *msgs[3];
    int ret_code = UPNP_E_SUCCESS;

    DIAG_DECLARE_FUNCTION("DeviceAdvertisement");
#ifdef _DEBUG_LOG_FULL
    DIAG_LOG_FN_ENTRY(diag_upnp);
#endif


    memset(&__ss, 0, sizeof(__ss));
    if (AddressFamily == AF_INET) {
		DestAddr4->sin_family = AF_INET;
		inet_pton(AF_INET, SSDP_IP, &DestAddr4->sin_addr);
		DestAddr4->sin_port = htons(SSDP_PORT);
    } else if (AddressFamily == AF_INET6) {
		DestAddr6->sin6_family = AF_INET6;
		inet_pton(AF_INET6,
			  (isUrlV6UlaGua(Location)) ? SSDP_IPV6_SITELOCAL :
			  SSDP_IPV6_LINKLOCAL, &DestAddr6->sin6_addr);
		DestAddr6->sin6_port = htons(SSDP_PORT);
		DestAddr6->sin6_scope_id = gIF_INDEX;
    } else {
		UPNP_LOG_WARN(("Invalid device address family"));
    }

    msgs[0] = NULL;
    msgs[1] = NULL;
    msgs[2] = NULL;
    /* If deviceis a root device , here we need to send 3 advertisement
     * or reply */
    if( RootDev ) {
        sprintf( Mil_Usn, "%s::upnp:rootdevice", Udn );
        CreateServicePacket( MSGTYPE_ADVERTISEMENT, "upnp:rootdevice",
                             Mil_Usn, Location, Duration, &msgs[0],
                             AddressFamily );
    }
    /* both root and sub-devices need to send these two messages */
    CreateServicePacket( MSGTYPE_ADVERTISEMENT, Udn, Udn,
                         Location, Duration, &msgs[1], AddressFamily );

    sprintf( Mil_Usn, "%s::%s", Udn, DevType );
    CreateServicePacket( MSGTYPE_ADVERTISEMENT, DevType, Mil_Usn,
                         Location, Duration, &msgs[2], AddressFamily );

    // check error
    if( ( RootDev && msgs[0] == NULL ) ||
        msgs[1] == NULL || msgs[2] == NULL ) {
        free( msgs[0] );
        free( msgs[1] );
        free( msgs[2] );
        return UPNP_E_OUTOF_MEMORY;
    }
    /* send packets */
    if( RootDev ) {
        // send 3 msg types
        ret_code = NewRequestHandler((struct sockaddr *)&__ss, 3, &msgs[0] );
    } else                      // sub-device
    {
	/* send 2 msg types */
        ret_code = NewRequestHandler( (struct sockaddr *)&__ss, 2, &msgs[1] );
    }

    // free msgs
    free( msgs[0] );
    free( msgs[1] );
    free( msgs[2] );

#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- DeviceAdvertisement"));
#endif

    return ret_code;
}

/************************************************************************
* Function : SendReply									
*																	
* Parameters:	
*	IN struct sockaddr_in * DestAddr:destination IP address.
*	IN char *DevType: Device type
*	IN int RootDev: 1 means root device 0 means embedded device.
*	IN char * Udn: Device UDN
*	IN char * Location: Location of Device description document.
*	IN int  Duration :Life time of this device.
*	IN int ByType:
*
* Description:														
*	This function creates the reply packet based on the input parameter, 
*	and send it to the client addesss given in its input parameter DestAddr.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
SendReply( IN struct sockaddr *DestAddr,
           IN char *DevType,
           IN int RootDev,
           IN char *Udn,
           IN char *Location,
           IN int Duration,
           IN int ByType )
{
    int ret_code;
    char *msgs[2];
    int num_msgs;
    char Mil_Usn[LINE_SIZE];
    int i;

    msgs[0] = NULL;
    msgs[1] = NULL;

    if( RootDev ) {
        // one msg for root device
        num_msgs = 1;

        sprintf( Mil_Usn, "%s::upnp:rootdevice", Udn );
        CreateServicePacket( MSGTYPE_REPLY, "upnp:rootdevice",
                             Mil_Usn, Location, Duration, &msgs[0],
                             DestAddr->sa_family );
    } else {
        // two msgs for embedded devices
        num_msgs = 1;

        //NK: FIX for extra response when someone searches by udn
        if( !ByType ) {
            CreateServicePacket( MSGTYPE_REPLY, Udn, Udn, Location,
                                 Duration, &msgs[0],
                                 DestAddr->sa_family );
        } else {
            sprintf( Mil_Usn, "%s::%s", Udn, DevType );
            CreateServicePacket( MSGTYPE_REPLY, DevType, Mil_Usn,
                                 Location, Duration, &msgs[0],
                                 DestAddr->sa_family );
        }
    }

    // check error
    for( i = 0; i < num_msgs; i++ ) {
        if( msgs[i] == NULL ) {
            free( msgs[0] );
            return UPNP_E_OUTOF_MEMORY;
        }
    }

    // send msgs
    ret_code = NewRequestHandler( DestAddr, num_msgs, msgs );
    for( i = 0; i < num_msgs; i++ ) {
        if( msgs[i] != NULL )
            free( msgs[i] );
    }

    return ret_code;
}

/************************************************************************
* Function : DeviceReply									
*																	
* Parameters:	
*	IN struct sockaddr_in * DestAddr:destination IP address.
*	IN char *DevType: Device type
*	IN int RootDev: 1 means root device 0 means embedded device.
*	IN char * Udn: Device UDN
*	IN char * Location: Location of Device description document.
*	IN int  Duration :Life time of this device.

* Description:														
*	This function creates the reply packet based on the input parameter, 
*	and send it to the client address given in its input parameter DestAddr.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
DeviceReply( IN struct sockaddr *DestAddr,
             IN char *DevType,
             IN int RootDev,
             IN char *Udn,
             IN char *Location,
             IN int Duration )
{
    char *szReq[3], Mil_Nt[LINE_SIZE]="", Mil_Usn[LINE_SIZE]="";
    int RetVal;

    szReq[0] = NULL;
    szReq[1] = NULL;
    szReq[2] = NULL;

    // create 2 or 3 msgs

    if( RootDev ) {
        // 3 replies for root device
        strncpy( Mil_Nt, "upnp:rootdevice", sizeof(Mil_Nt) - 1 );
        sprintf( Mil_Usn, "%s::upnp:rootdevice", Udn );
        CreateServicePacket( MSGTYPE_REPLY, Mil_Nt, Mil_Usn,
                             Location, Duration, &szReq[0],
                             DestAddr->sa_family );
    }

    sprintf( Mil_Nt, "%s", Udn );
    sprintf( Mil_Usn, "%s", Udn );
    CreateServicePacket( MSGTYPE_REPLY, Mil_Nt, Mil_Usn,
                         Location, Duration, &szReq[1], DestAddr->sa_family);

    sprintf( Mil_Nt, "%s", DevType );
    sprintf( Mil_Usn, "%s::%s", Udn, DevType );
    CreateServicePacket( MSGTYPE_REPLY, Mil_Nt, Mil_Usn,
                         Location, Duration, &szReq[2], DestAddr->sa_family);

    // check error

    if( ( RootDev && szReq[0] == NULL ) ||
        szReq[1] == NULL || szReq[2] == NULL ) {
        free( szReq[0] );
        free( szReq[1] );
        free( szReq[2] );
        return UPNP_E_OUTOF_MEMORY;
    }
    // send replies
    if( RootDev ) {
        RetVal = NewRequestHandler( DestAddr, 3, szReq );
    } else {
        RetVal = NewRequestHandler( DestAddr, 2, &szReq[1] );
    }

    // free
    free( szReq[0] );
    free( szReq[1] );
    free( szReq[2] );

    return RetVal;
}

/************************************************************************
* Function : ServiceAdvertisement									
*																	
* Parameters:	
*	IN char * Udn: Device UDN
*	IN char *ServType: Service Type.
*	IN char * Location: Location of Device description document.
*	IN int  Duration :Life time of this device.

* Description:														
*	This function creates the advertisement packet based 
*	on the input parameter, and send it to the multicast channel.

*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int ServiceAdvertisement( IN char *Udn,
                      IN char *ServType,
                      IN char *Location,
                      IN int Duration, 
                      IN int AddressFamily )
{
    char Mil_Usn[LINE_SIZE];
    char *szReq[1];
    int RetVal = UPNP_E_SUCCESS;
    struct sockaddr_storage __ss;
    struct sockaddr_in *DestAddr4 = (struct sockaddr_in *)&__ss;
    struct sockaddr_in6 *DestAddr6 = (struct sockaddr_in6 *)&__ss;

	memset(&__ss, 0, sizeof(__ss));
	if (AddressFamily == AF_INET) {
		DestAddr4->sin_family = AF_INET;
		inet_pton(AF_INET, SSDP_IP, &DestAddr4->sin_addr);
		DestAddr4->sin_port = htons(SSDP_PORT);
	} else if (AddressFamily == AF_INET6) {
		DestAddr6->sin6_family = AF_INET6;
		inet_pton(AF_INET6,
			  (isUrlV6UlaGua(Location)) ? SSDP_IPV6_SITELOCAL :
			  SSDP_IPV6_LINKLOCAL, &DestAddr6->sin6_addr);
		DestAddr6->sin6_port = htons(SSDP_PORT);
		DestAddr6->sin6_scope_id = gIF_INDEX;
	} else {
		UpnpPrintf(UPNP_CRITICAL, SSDP, __FILE__, __LINE__,
			   "Invalid device address family.\n");
	}
	sprintf(Mil_Usn, "%s::%s", Udn, ServType);
	/* CreateServiceRequestPacket(1,szReq[0],Mil_Nt,Mil_Usn,
	 * Server,Location,Duration); */
    CreateServicePacket( MSGTYPE_ADVERTISEMENT, ServType, Mil_Usn,
                         Location, Duration, &szReq[0], AddressFamily);
    if( szReq[0] == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    RetVal = NewRequestHandler( (struct sockaddr *)&__ss, 1, szReq );
    free( szReq[0] );

    return RetVal;
}

/************************************************************************
* Function : ServiceReply									
*																	
* Parameters:	
*	IN struct sockaddr_in *DestAddr:
*	IN char * Udn: Device UDN
*	IN char *ServType: Service Type.
*	IN char * Location: Location of Device description document.
*	IN int  Duration :Life time of this device.

* Description:														
*	This function creates the advertisement packet based 
*	on the input parameter, and send it to the multicast channel.

*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
ServiceReply( IN struct sockaddr *DestAddr,
              IN char *ServType,
              IN char *Udn,
              IN char *Location,
              IN int Duration )
{
    char Mil_Usn[LINE_SIZE];
    char *szReq[1];
    int RetVal;

    szReq[0] = NULL;
    sprintf( Mil_Usn, "%s::%s", Udn, ServType );
    CreateServicePacket( MSGTYPE_REPLY, ServType, Mil_Usn,
                         Location, Duration, &szReq[0], DestAddr->sa_family);
    if( szReq[0] == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    RetVal = NewRequestHandler( DestAddr, 1, szReq );
    free( szReq[0] );

    return RetVal;
}

/************************************************************************
* Function : ServiceShutdown									
*																	
* Parameters:	
*	IN char * Udn: Device UDN
*	IN char *ServType: Service Type.
*	IN char * Location: Location of Device description document.
*	IN int  Duration :Service duration in sec.

* Description:														
*	This function creates a HTTP service shutdown request packet 
*	and sent it to the multicast channel through RequestHandler.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
ServiceShutdown( IN char *Udn,
                 IN char *ServType,
                 IN char *Location,
                 IN int Duration,
                 IN int AddressFamily )
{
    char Mil_Usn[LINE_SIZE];
    char *szReq[1];
    struct sockaddr_storage __ss;
    struct sockaddr_in *DestAddr4 = (struct sockaddr_in *)&__ss;
    struct sockaddr_in6 *DestAddr6 = (struct sockaddr_in6 *)&__ss;
    int RetVal = UPNP_E_SUCCESS;

	memset(&__ss, 0, sizeof(__ss));
	if (AddressFamily == AF_INET) {
		DestAddr4->sin_family = AF_INET;
		inet_pton(AF_INET, SSDP_IP, &DestAddr4->sin_addr);
		DestAddr4->sin_port = htons(SSDP_PORT);
	} else if (AddressFamily == AF_INET6) {
		DestAddr6->sin6_family = AF_INET6;
		inet_pton(AF_INET6,
			  (isUrlV6UlaGua(Location)) ? SSDP_IPV6_SITELOCAL :
			  SSDP_IPV6_LINKLOCAL, &DestAddr6->sin6_addr);
		DestAddr6->sin6_port = htons(SSDP_PORT);
		DestAddr6->sin6_scope_id = gIF_INDEX;
	} else {
		UpnpPrintf(UPNP_CRITICAL, SSDP, __FILE__, __LINE__,
			   "Invalid device address family.\n");
	}
    //sprintf(Mil_Nt,"%s",ServType);
    sprintf( Mil_Usn, "%s::%s", Udn, ServType );
    //CreateServiceRequestPacket(0,szReq[0],Mil_Nt,Mil_Usn,
    //Server,Location,Duration);
    CreateServicePacket( MSGTYPE_SHUTDOWN, ServType, Mil_Usn,
                         Location, Duration, &szReq[0], AddressFamily );
    if( szReq[0] == NULL ) {
        return UPNP_E_OUTOF_MEMORY;
    }
    RetVal = NewRequestHandler((struct sockaddr *)&__ss, 1, szReq );
    free( szReq[0] );

    return RetVal;
}

/************************************************************************
* Function : DeviceShutdown									
*																	
* Parameters:	
*	IN char *DevType: Device Type.
*	IN int RootDev:1 means root device.
*	IN char * Udn: Device UDN
*	IN char * Location: Location URL
*	IN int  Duration :Device duration in sec.
*
* Description:														
*	This function creates a HTTP device shutdown request packet 
*	and sent it to the multicast channel through RequestHandler.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
DeviceShutdown( IN char *DevType,
                IN int RootDev,
                IN char *Udn,
                IN char *_Server,
                IN char *Location,
                IN int Duration,
                IN int AddressFamily )
{
    struct sockaddr_storage __ss;
    struct sockaddr_in *DestAddr4 = (struct sockaddr_in *)&__ss;
    struct sockaddr_in6 *DestAddr6 = (struct sockaddr_in6 *)&__ss;
    char *msgs[3];
    char Mil_Usn[LINE_SIZE];
    int ret_code = UPNP_E_SUCCESS;

    UPNP_LOG_FN_ENTRY("DeviceShutdown");

    msgs[0] = NULL;
    msgs[1] = NULL;
    msgs[2] = NULL;
	memset(&__ss, 0, sizeof(__ss));
	if (AddressFamily == AF_INET) {
		DestAddr4->sin_family = AF_INET;
		inet_pton(AF_INET, SSDP_IP, &DestAddr4->sin_addr);
		DestAddr4->sin_port = htons(SSDP_PORT);
	} else if (AddressFamily == AF_INET6) {
		DestAddr6->sin6_family = AF_INET6;
		inet_pton(AF_INET6,
			  (isUrlV6UlaGua(Location)) ? SSDP_IPV6_SITELOCAL :
			  SSDP_IPV6_LINKLOCAL, &DestAddr6->sin6_addr);
		DestAddr6->sin6_port = htons(SSDP_PORT);
		DestAddr6->sin6_scope_id = gIF_INDEX;
	} else {
		UpnpPrintf(UPNP_CRITICAL, SSDP, __FILE__, __LINE__,
			   "Invalid device address family.\n");
	}
    // root device has one extra msg
    if( RootDev ) {
        sprintf( Mil_Usn, "%s::upnp:rootdevice", Udn );
        CreateServicePacket( MSGTYPE_SHUTDOWN, "upnp:rootdevice",
                             Mil_Usn, Location, Duration, &msgs[0],
                             AddressFamily );
    }

	// both root and sub-devices need to send these two messages
	CreateServicePacket( MSGTYPE_SHUTDOWN, Udn, Udn,
						 Location, Duration, &msgs[1], AddressFamily);

    sprintf( Mil_Usn, "%s::%s", Udn, DevType );
    CreateServicePacket( MSGTYPE_SHUTDOWN, DevType, Mil_Usn,
                         Location, Duration, &msgs[2], AddressFamily );

    // check error
    if( ( RootDev && msgs[0] == NULL ) ||
        msgs[1] == NULL || msgs[2] == NULL ) {
        free( msgs[0] );
        free( msgs[1] );
        free( msgs[2] );
        return UPNP_E_OUTOF_MEMORY;
    }
    // send packets
    if( RootDev ) {
        // send 3 msg types
        ret_code = NewRequestHandler((struct sockaddr *)&__ss, 3, &msgs[0] );
    } else                      // sub-device
    {
        // send 2 msg types
        ret_code = NewRequestHandler( (struct sockaddr *)&__ss, 2, &msgs[1] );
    }

    // free msgs
    free( msgs[0] );
    free( msgs[1] );
    free( msgs[2] );

    UPNP_LOG_FN_EXIT(ret_code);
    return ret_code;
    _Server = _Server;
}

#endif // EXCLUDE_SSDP
#endif // INCLUDE_DEVICE_APIS

static int unless_ssdp_device(){
	/* do nothing just to compile under stbs */
	int i=0;
	return i;
}

