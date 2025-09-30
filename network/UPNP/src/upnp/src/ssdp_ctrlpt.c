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

#include "upnpapi.h"
#include "upnputil.h"

#ifdef INCLUDE_CLIENT_APIS
#if EXCLUDE_SSDP == 0

#include "ssdplib.h"
#include <stdio.h>
#include "ThreadPool.h"

#include "httpparser.h"
#include "httpreadwrite.h"
#include "statcodes.h"

#include "unixutil.h"

#ifdef WIN32_OLD
 #include <ws2tcpip.h>
 #include <winsock2.h>
 #ifndef imillisleep
 #define imillisleep Sleep
 #endif
#endif


/************************************************************************
* Function : send_search_result											
*																	
* Parameters:														
*	IN void *data: Search reply from the device
*																	
* Description:														
*	This function sends a callback to the control point application with 
*	a SEARCH result
*
* Returns: void
*
***************************************************************************/
static void send_search_result( IN void *data )
{
    ResultData *temp = ( ResultData * ) data;

    temp->ctrlpt_callback( UPNP_DISCOVERY_SEARCH_RESULT,
                           &temp->param, temp->cookie );
    free( temp );
}

/************************************************************************
* Function : ssdp_handle_ctrlpt_msg
*
* Parameters:
*	IN http_message_t* hmsg: SSDP message from the device
*	IN struct sockaddr_in* dest_addr: Address of the device
*	IN xboolean timeout: timeout kept by the control point while
*		sending search message
*	IN void* cookie: Cookie stored by the control point application. 
*		This cookie will be returned to the control point
*		in the callback 
*
* Description:
*	This function handles the ssdp messages from the devices. These 
*	messages includes the search replies, advertisement of device coming 
*	alive and bye byes.
*
* Returns: void
*
***************************************************************************/
void ssdp_handle_ctrlpt_msg( IN http_message_t * hmsg,
                        IN struct sockaddr_storage *dest_addr,
                        IN int timeout,    // only in search reply

                        IN void *cookie )   // only in search reply
{
    int handle = 0, flag = 0;
    struct Handle_Info *ctrlpt_info = NULL;
    memptr hdr_value;
    int is_byebye;         // byebye or alive
    struct Upnp_Discovery param;
    SsdpEvent event;
    int nt_found,
      usn_found,
      st_found;
    char save_char;
    Upnp_EventType event_type;
    Upnp_FunPtr ctrlpt_callback;
    void *ctrlpt_cookie;
    ListNode *node = NULL;
    SsdpSearchArg *searchArg = NULL;
    int matched = 0;
    /* NDS: WP1706: start */
    ResultData *threadData;
    /* NDS: WP1706: end */
    ThreadPoolJob job;
#ifdef _DEBUG_LOG_FULL
    ThreadPoolStats l_stats;
#endif

    DIAG_DECLARE_FUNCTION("ssdp_handle_ctrlpt_msg");
#ifdef _DEBUG_LOG_FULL
    DIAG_LOG_FN_ENTRY(diag_upnp);
#endif

    /* NDS: WP1706: start */
    HandleReadLock(  );
    /* searching for, at least, one client */
    while( (++handle < NUM_HANDLE) && (flag == 0) )
    {
    	if( GetHandleInfo( handle, &ctrlpt_info ) == HND_CLIENT )
    	{
			/* we found at least one client */
			flag++;
    	}
    }
	HandleUnlock(  );

	/* no client : return */
    if(flag == 0)
    {
        UPNP_LOG_WARN(("No Clients found\n" ));
        return;
    }
    /* NDS: WP1706: end */

    param.ErrCode = UPNP_E_SUCCESS;

    // MAX-AGE
    param.Expires = -1;         // assume error
    if( httpmsg_find_hdr( hmsg, HDR_CACHE_CONTROL, &hdr_value ) != NULL ) {
        if( matchstr( hdr_value.buf, hdr_value.length,
                      "%imax-age = %d%0", &param.Expires ) != PARSE_OK )
        {
            return;
        }
    }

    // DATE
    param.Date[0] = '\0';
    if( httpmsg_find_hdr( hmsg, HDR_DATE, &hdr_value ) != NULL ) {
        linecopylen( param.Date, hdr_value.buf, hdr_value.length );
    }

    // dest addr
    memcpy(&param.DestAddr, dest_addr, sizeof(struct sockaddr_in) );

    // EXT
    param.Ext[0] = '\0';
    if( httpmsg_find_hdr( hmsg, HDR_EXT, &hdr_value ) != NULL ) {
        linecopylen( param.Ext, hdr_value.buf, hdr_value.length );
    }
    // LOCATION
    param.Location[0] = '\0';
    if( httpmsg_find_hdr( hmsg, HDR_LOCATION, &hdr_value ) != NULL ) {
        linecopylen( param.Location, hdr_value.buf, hdr_value.length );
    }
    // SERVER / USER-AGENT
    param.Os[0] = '\0';
    if( httpmsg_find_hdr( hmsg, HDR_SERVER, &hdr_value ) != NULL ||
        httpmsg_find_hdr( hmsg, HDR_USER_AGENT, &hdr_value ) != NULL ) {
        linecopylen( param.Os, hdr_value.buf, hdr_value.length );
    }

    /* Begin: NDS WP1784 */
    /* Device-Filtering: filter out device which its server header-field value does not matches at least one of the filter strings */
    if(httpmsg_find_hdr( hmsg, HDR_SERVER, &hdr_value ) != NULL)
    {
    	if(!CheckServerDescription(hdr_value.buf, (int)(hdr_value.length)))
    	{
    		return;
    	}
    }
    /* End  : NDS WP1784 */

    // clear everything
    param.DeviceId[0] = '\0';
    param.DeviceType[0] = '\0';
    param.ServiceType[0] = '\0';

    param.ServiceVer[0] = '\0'; // not used; version is in ServiceType

    event.UDN[0] = '\0';
    event.DeviceType[0] = '\0';
    event.ServiceType[0] = '\0';

    nt_found = FALSE;

    if( httpmsg_find_hdr( hmsg, HDR_NT, &hdr_value ) != NULL ) {
        save_char = hdr_value.buf[hdr_value.length];
        hdr_value.buf[hdr_value.length] = '\0';

        nt_found = ( ssdp_request_type( hdr_value.buf, &event ) == 0 );

        hdr_value.buf[hdr_value.length] = save_char;
    }

    usn_found = FALSE;
    if( httpmsg_find_hdr( hmsg, HDR_USN, &hdr_value ) != NULL ) {
        save_char = hdr_value.buf[hdr_value.length];
        hdr_value.buf[hdr_value.length] = '\0';

        usn_found = ( unique_service_name( hdr_value.buf, &event ) == 0 );

        hdr_value.buf[hdr_value.length] = save_char;
    }

    if( nt_found || usn_found ) {
        strncpy( param.DeviceId, event.UDN, LINE_SIZE - 1 );
        strncpy( param.DeviceType, event.DeviceType, LINE_SIZE - 1 );
        strncpy( param.ServiceType, event.ServiceType, LINE_SIZE - 1 );
    }

    /* multicast packets, need to be displayed to all clients (no restriction) */
    // ADVERT. OR BYEBYE
    if( hmsg->is_request ) {
        // use NTS hdr to determine advert., or byebye
        //
        if( httpmsg_find_hdr( hmsg, HDR_NTS, &hdr_value ) == NULL ) 
        {
            return;             // error; NTS header not found
        }
        if( memptr_cmp( &hdr_value, "ssdp:alive" ) == 0 ) {
            is_byebye = FALSE;
        } else if( memptr_cmp( &hdr_value, "ssdp:byebye" ) == 0 ) {
            is_byebye = TRUE;
        } else {
            return;             // bad value
        }

        if( is_byebye ) {
            // check device byebye
            if( !nt_found || !usn_found ) 
            {
                return;         // bad byebye
            }
            event_type = UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE;
            UpnpPrintf( UPNP_INFO, SSDP, __FILE__, __LINE__, "SSDP_LIB: call callback with UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE \n" );

        } else {
            // check advertisement      
            // .Expires is valid if positive. This is for testing
            //  only. Expires should be greater than 1800 (30 mins)
            if( !nt_found ||
                !usn_found ||
                strlen( param.Location ) == 0 || param.Expires <= 0 ) {
                return;         // bad advertisement
            }

            event_type = UPNP_DISCOVERY_ADVERTISEMENT_ALIVE;
        }

        /* NDS: WP1706: start */

        /* call ctrlpt callback for UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE or UPNP_DISCOVERY_ADVERTISEMENT_ALIVE */
        handle = 0;
        while( ++handle < NUM_HANDLE )
        {
        	Upnp_Handle_Type tempHdl;

            HandleReadLock(  );
            tempHdl = GetHandleInfo( handle, &ctrlpt_info );
            /* retrieve all informations */
    		ctrlpt_callback = ctrlpt_info->Callback;
    		ctrlpt_cookie = ctrlpt_info->Cookie;

    		HandleUnlock();

    	    /* NDS: WP1706: end */

        	if( tempHdl == HND_CLIENT )
        	{
#ifdef _DEBUG_LOG_FULL
        	    UPNP_LOG_INFO(("calling client CB with Alive or Bybye event\n"));
#endif
        		/* a client was found, need to call its callback */
                ctrlpt_callback( event_type, &param, ctrlpt_cookie );
        	}
        }

    } else                      // reply (to a SEARCH)
    {
        // only checking to see if there is a valid ST header
        st_found = FALSE;
        if( httpmsg_find_hdr( hmsg, HDR_ST, &hdr_value ) != NULL ) {
            save_char = hdr_value.buf[hdr_value.length];
            hdr_value.buf[hdr_value.length] = '\0';
            st_found = ssdp_request_type( hdr_value.buf, &event ) == 0;
            hdr_value.buf[hdr_value.length] = save_char;
        }
        if( hmsg->status_code != HTTP_OK ||
            param.Expires <= 0 ||
            strlen( param.Location ) == 0 || !usn_found || !st_found ) 
        {    
            return;             // bad reply
        }

        /* search replies are UNICAST, so are more restrictive */
        /* but we can't avoid this scenario :
         * two clients on the same instance of UPnP that search for the same deviceType/UDN/serviceType or
         * at least one that is searching for all devices (SSDP_ALL). This will call the callback of both of them
         * instead of calling the callback of the one that actually made the MSEARCH request.
         * This scenario can happen but is LIMITED to the time set when calling UpnpSearchAsync !
         */

        /* NDS: WP1706: start */
        handle = 0;
        while( ++handle < NUM_HANDLE )
        {
            //check each current search
            Upnp_Handle_Type Hdl_Type;
            int event_reported = 0;

            HandleWriteLock(  );

            if( GetHandleInfo( handle, &ctrlpt_info ) == HND_CLIENT )
            {
                /* NDS: WP1706: end */

    			node = ListHead( &ctrlpt_info->SsdpSearchList );

    			//temporary add null termination
    			//save_char = hdr_value.buf[ hdr_value.length ];
    			//hdr_value.buf[ hdr_value.length ] = '\0';

                UpnpPrintf( UPNP_INFO, SSDP, __FILE__, __LINE__,
                            " found the client with the proper cookie ! \n" );

    			while( node != NULL ) 
                {
    				searchArg = node->item;
    				matched = 0;
    				//check for match of ST header and search target
    				switch ( searchArg->requestType ) {
    					case SSDP_ALL:
    						{
    							matched = 1;
    							break;
    						}
    					case SSDP_ROOTDEVICE:
    						{
    							matched = ( event.RequestType == SSDP_ROOTDEVICE );
    							break;
    						}
    					case SSDP_DEVICEUDN:
    						{
    							matched = !( strncmp( searchArg->searchTarget,
    												  hdr_value.buf,
    												  hdr_value.length ) );
    							break;
    						}
    					case SSDP_DEVICETYPE:
    						{
    							size_t m = min( hdr_value.length,
    										 strlen( searchArg->searchTarget ) );

    							matched = !( strncmp( searchArg->searchTarget,
    												  hdr_value.buf, m ) );
    							break;
    						}
    					case SSDP_SERVICE:
    						{
    							size_t m = min( hdr_value.length,
    										 strlen( searchArg->searchTarget ) );

    							matched = !( strncmp( searchArg->searchTarget,
    												  hdr_value.buf, m ) );
    							break;
    						}
    					default:
    						{
    							matched = 0;
    							break;
    						}
    				}

    			    if( matched ) 
					{
    	                 UpnpPrintf( UPNP_INFO, SSDP, __FILE__, __LINE__,
    	                             " found the device from the device list that match criteria \n" );

    	                 /* NDS: WP1706: start */

    					//schedule call back
    					threadData =
    						( ResultData * ) malloc( sizeof( ResultData ) );
    					if( threadData != NULL ) 
                        {
    						threadData->param = param;
    						threadData->cookie = searchArg->cookie;
                            threadData->ctrlpt_callback = ctrlpt_info->Callback;
    						TPJobInit( &job, ( start_routine ) send_search_result,
    								   threadData );

    						/* NDS: WP1706: end */

    						TPJobSetPriority( &job, MED_PRIORITY );
    						TPJobSetFreeFunction( &job, ( free_routine ) free );
    						/* NDS: CQ947543: start */
    						if( ThreadPoolAdd( &gRecvThreadPool, &job, NULL ) != 0)
    						{
                                UPNP_LOG_WARN(("%d overloaded, can't give search result for target %s to client %d\n",gRecvThreadPool.name, searchArg->searchTarget, handle ));
                                free(threadData);
    						}
                            else
                            {
                                event_reported =1;
                            }
    						/* NDS: CQ947543: end */
#ifdef _DEBUG_LOG_FULL
    						ThreadPoolGetStats( &gRecvThreadPool, &l_stats);
    						ThreadPoolPrintStats(&l_stats);
                            UPNP_LOG_INFO(("calling client CB with Search_Result event\n"));
#endif
    					}
    				}
    				node = ListNext( &ctrlpt_info->SsdpSearchList, node );
    			}
                
                if (event_reported == 0)
                {
                    /* always report an M-Search response, even if we can't match it */
                    threadData =
                        ( ResultData * ) malloc( sizeof( ResultData ) );
                    if( threadData != NULL ) 
                    {
                        threadData->param = param;
                        threadData->cookie = ctrlpt_info->Cookie;  
                        threadData->ctrlpt_callback = ctrlpt_info->Callback;
                        TPJobInit( &job, ( start_routine ) send_search_result,
                                   threadData );

                        TPJobSetPriority( &job, MED_PRIORITY );
                        TPJobSetFreeFunction( &job, ( free_routine ) free );

                        if( ThreadPoolAdd( &gRecvThreadPool, &job, NULL ) != 0)
                        {

			  if (NULL!= searchArg)
			  {
                              UPNP_LOG_WARN(("%d overloaded, can't give search result for target %s to client %d\n",gRecvThreadPool.name, searchArg->searchTarget, handle ));
                          }
                          else
   			  {
                              UPNP_LOG_WARN(("%d overloaded, no target to client %d\n",gRecvThreadPool.name, handle ));
                          } 
                            free(threadData);
                        }
                     }
                }
            }
        HandleUnlock(  );
		}
        //ctrlpt_callback( UPNP_DISCOVERY_SEARCH_RESULT, &param, cookie );
    }

#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- ssdp_handle_ctrlpt_msg"));
#endif

}


/************************************************************************
* Function : CreateClientRequestPacket											
*																	
* Parameters:														
*		IN char * RqstBuf:Output string in HTTP format.
*		IN char *SearchTarget:Search Target
*	    IN int Mx dest_addr: Number of seconds to wait to 
*							collect all the responses
*
* Description:														
*	This function creates a HTTP search request packet 
* depending on the input parameter.
*
* Returns: void
*
***************************************************************************/
static void
CreateClientRequestPacket( IN char *RqstBuf,
                           IN int Mx,
                           IN char *SearchTarget,
	                   IN int AddressFamily)
{
    char TempBuf[COMMAND_LEN];
    char *user_agent = NULL;

    strncpy( RqstBuf, "M-SEARCH * HTTP/1.1\r\n", BUFSIZE - 1 );

    if (AddressFamily == AF_INET) {
        sprintf( TempBuf, "HOST: %s:%d\r\n", SSDP_IP, SSDP_PORT );
    } else if (AddressFamily == AF_INET6) {
	sprintf(TempBuf, "HOST: [%s]:%d\r\n", SSDP_IPV6_LINKLOCAL,
		SSDP_PORT);
    }
    strcat( RqstBuf, TempBuf );
    strcat( RqstBuf, "MAN: \"ssdp:discover\"\r\n" );

    if( Mx > 0 ) {
        sprintf( TempBuf, "MX: %d\r\n", Mx );
        strcat( RqstBuf, TempBuf );
    }

    if( SearchTarget != NULL ) {
        sprintf( TempBuf, "ST: %s\r\n", SearchTarget );
        strcat( RqstBuf, TempBuf );
    }

    /* NDS: CQ944700: start: UPNP product name filtering */
    user_agent = get_sdk_info(TRUE);
    if(user_agent != NULL)
    {
    	strcat( RqstBuf, "USER-AGENT: ");
    	strcat( RqstBuf, user_agent);
    	strcat( RqstBuf, "\r\n" );

    	free(user_agent);
    }
    /* NDS: CQ944700: end */

    strcat( RqstBuf, "\r\n" );

}

/*!
 * \brief
 */
static void CreateClientRequestPacketUlaGua(
	/*! [in] . */
	char *RqstBuf,
	/*! [in] . */
	int Mx,
	/*! [in] . */
	char *SearchTarget,
	/*! [in] . */
	int AddressFamily)
{
	char TempBuf[COMMAND_LEN];
	char *user_agent = NULL;

	strncpy(RqstBuf, "M-SEARCH * HTTP/1.1\r\n", BUFSIZE - 1);
	if (AddressFamily == AF_INET) {
		sprintf(TempBuf, "HOST: %s:%d\r\n", SSDP_IP, SSDP_PORT);
	} else if (AddressFamily == AF_INET6) {
		sprintf(TempBuf, "HOST: [%s]:%d\r\n", SSDP_IPV6_SITELOCAL,
			SSDP_PORT);
	}
	strcat(RqstBuf, TempBuf);
	strcat(RqstBuf, "MAN: \"ssdp:discover\"\r\n");
	if (Mx > 0) {
		sprintf(TempBuf, "MX: %d\r\n", Mx);
		strcat(RqstBuf, TempBuf);
	}
	if (SearchTarget) {
		sprintf(TempBuf, "ST: %s\r\n", SearchTarget);
		strcat(RqstBuf, TempBuf);
	}

    /* NDS: CQ944700: start: UPNP product name filtering */

    user_agent = get_sdk_info( TRUE);
    if(user_agent != NULL)
    {
    	strcat( RqstBuf, "USER-AGENT: ");
    	strcat( RqstBuf, TempBuf );
    	strcat(RqstBuf, "\r\n");

    	free(user_agent);
    }
    /* NDS: CQ944700: end */

	strcat(RqstBuf, "\r\n");
}

/************************************************************************
* Function : searchExpired											
*																	
* Parameters:														
*		IN void * arg:
*
* Description:														
*	This function 
*
* Returns: void
*
***************************************************************************/
static void
searchExpired( void *arg )
{

    searchExpiredArgs *args = (searchExpiredArgs *) arg;
    int handle = -1;

    struct Handle_Info *ctrlpt_info = NULL;

    //remove search Target from list and call client back
    ListNode *node = NULL;
    SsdpSearchArg *item;
    Upnp_FunPtr ctrlpt_callback;
    void *cookie = NULL;
    int found = 0;

    HandleWriteLock(  );

    //remove search target from search list

#ifdef _DEBUG_LOG_FULL
    UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
           "Inside searchExpired\n");
    UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
           "client handle = %d\t id = %d\n", args->client_handle, args->id);
#endif

    if( GetHandleInfo( args->client_handle, &ctrlpt_info ) != HND_CLIENT ) {
        free( args );
        HandleUnlock(  );
        return;
    }

    ctrlpt_callback = ctrlpt_info->Callback;

    node = ListHead( &ctrlpt_info->SsdpSearchList );

    while( node != NULL ) {
        item = ( SsdpSearchArg * ) node->item;
        if( item->timeoutEventId == ( args->id) ) {
            free( item->searchTarget );
            cookie = item->cookie;
            found = 1;
            item->searchTarget = NULL;
            free( item );
            ListDelNode( &ctrlpt_info->SsdpSearchList, node, 0 );
            break;
        }
        node = ListNext( &ctrlpt_info->SsdpSearchList, node );
    }
    HandleUnlock(  );

    if( found ) {
        ctrlpt_callback( UPNP_DISCOVERY_SEARCH_TIMEOUT, NULL, cookie );
    }

    free( args );

}


/************************************************************************
* Function : SearchByTarget
*
* Parameters:
* 	IN UpnpClient_Handle client_handle_in: Handle of the client that is
* 	concerned by the action
*	IN int Mx:Number of seconds to wait, to collect all the	responses.
*	IN char *St: Search target.
*	IN void *Cookie: cookie provided by control point application.
*		This cokie will be returned to application in the callback.
*
* Description:
*	This function creates and send the search request for a specific URL.
*
* Returns: int
*	UPNP_E_SUCCESS if successful else appropriate error
***************************************************************************/
int
SearchByTarget( IN UpnpClient_Handle client_handle_in,
                IN int Mx,
                IN char *St,
                IN void *Cookie )
{
    char errorBuffer[ERROR_BUFFER_LEN];
    int *id = NULL;
    searchExpiredArgs * args;
    int ret = 0;
    char ReqBufv4[BUFSIZE]="";
    char ReqBufv6[BUFSIZE]="";
    char ReqBufv6UlaGua[BUFSIZE]="";
    struct sockaddr_storage __ss_v4;
    struct sockaddr_storage __ss_v6;
    struct sockaddr_in *destAddr4 = (struct sockaddr_in *)&__ss_v4;
    struct sockaddr_in6 *destAddr6 = (struct sockaddr_in6 *)&__ss_v6;
    fd_set wrSet;
    SsdpSearchArg *newArg = NULL;
    int timeTillRead = 0;
    struct Handle_Info *ctrlpt_info = NULL;
    enum SsdpSearchType requestType;
    /* NDS: CQ739114: start */
    struct in_addr addrv4;
    /* NDS: CQ739114: end */
    int max_fd = 0;

    //ThreadData *ThData;
    ThreadPoolJob job;

    requestType = ssdp_request_type1( St );
    if( requestType == SSDP_SERROR ) {
        return UPNP_E_INVALID_PARAM;
    }
    UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
		   "Inside SearchByTarget\n");
        timeTillRead = Mx;

    if( timeTillRead < MIN_SEARCH_TIME ) {
        timeTillRead = MIN_SEARCH_TIME;
    } else if( timeTillRead > MAX_SEARCH_TIME ) {
        timeTillRead = MAX_SEARCH_TIME;
    }

    CreateClientRequestPacket(ReqBufv4, timeTillRead, St, AF_INET);
    CreateClientRequestPacket(ReqBufv6, timeTillRead, St, AF_INET6);
    CreateClientRequestPacketUlaGua(ReqBufv6UlaGua, timeTillRead, St, AF_INET6);

    memset(&__ss_v4, 0, sizeof(__ss_v4));
    destAddr4->sin_family = AF_INET;
    inet_pton(AF_INET, SSDP_IP, &destAddr4->sin_addr);
    destAddr4->sin_port = htons( SSDP_PORT );

    memset(&__ss_v6, 0, sizeof(__ss_v6));
    destAddr6->sin6_family = AF_INET6;
    inet_pton(AF_INET6, SSDP_IPV6_SITELOCAL, &destAddr6->sin6_addr);
    destAddr6->sin6_port = htons(SSDP_PORT);
    destAddr6->sin6_scope_id = gIF_INDEX;

    //add search criteria to list
    HandleWriteLock(  );
    if( GetHandleInfo( client_handle_in, &ctrlpt_info ) != HND_CLIENT ) {
        HandleUnlock(  );
        return UPNP_E_INTERNAL_ERROR;
    }
    newArg = ( SsdpSearchArg * ) malloc( sizeof( SsdpSearchArg ) );
    newArg->searchTarget = strdup( St );
    newArg->cookie = Cookie;
    newArg->requestType = requestType;

    args = ( searchExpiredArgs * )malloc( sizeof( searchExpiredArgs ) );
    args->client_handle = client_handle_in;

    TPJobInit( &job, ( start_routine ) searchExpired, args );
    TPJobSetPriority( &job, MED_PRIORITY );
    TPJobSetFreeFunction( &job, ( free_routine ) free );

    //Schdule a timeout event to remove search Arg

    /* NDS: CQ1203904: start */
    /* memory trouble or alarm list full ? */
    ret = TimerThreadSchedule( &gTimerThread, timeTillRead,
                         REL_SEC, &job, SHORT_TERM, &args->id );
    if(ret != 0)
    {
        free(args);
        free(newArg->searchTarget);
        free(newArg);
        return ret;
    }
    /* NDS: CQ1203904: end */


    newArg->timeoutEventId = args->id;

    UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
           "client handle = %d\t id = %d\n", args->client_handle, args->id);

    ListAddTail( &ctrlpt_info->SsdpSearchList, newArg );
    HandleUnlock(  );

    FD_ZERO( &wrSet );
    if (gSsdpReqSocket4 != INVALID_SOCKET) {

    /* NDS: CQ739114: start */
    addrv4.s_addr = inet_addr( gIF_IPV4 );
    (void)xnet_ipv4_mcast_set_outgoing_interface( gSsdpReqSocket4, addrv4);
	/* NDS: CQ739114: end */

	FD_SET(gSsdpReqSocket4, &wrSet);
	max_fd = max(max_fd, gSsdpReqSocket4);
    }
#ifdef UPNP_ENABLE_IPV6
     if (gSsdpReqSocket6 != INVALID_SOCKET) {
	setsockopt(gSsdpReqSocket6, IPPROTO_IPV6, IPV6_MULTICAST_IF,
		(char *)&gIF_INDEX, sizeof(gIF_INDEX));
	FD_SET(gSsdpReqSocket6, &wrSet);
	max_fd = max(max_fd, gSsdpReqSocket6);
    }
#endif
    ret = select( max_fd + 1, NULL, &wrSet, NULL, NULL );
    if( ret == SOCKET_ERROR ) {
	strerror_r(errno, errorBuffer, ERROR_BUFFER_LEN);
	UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
		   "SSDP_LIB: Error in select(): %s\n", errorBuffer);
	shutdown(gSsdpReqSocket4, SD_BOTH);
	UpnpCloseSocket(gSsdpReqSocket4);
#ifdef UPNP_ENABLE_IPV6
	shutdown(gSsdpReqSocket6, SD_BOTH);
	UpnpCloseSocket(gSsdpReqSocket6);
#endif
	return UPNP_E_INTERNAL_ERROR;
    }
#ifdef UPNP_ENABLE_IPV6
	if (gSsdpReqSocket6 != INVALID_SOCKET &&
	    FD_ISSET(gSsdpReqSocket6, &wrSet)) {
		int NumCopy = 0;

		while (NumCopy < NUM_SSDP_COPY) {
			sendto(gSsdpReqSocket6,
			       ReqBufv6UlaGua, strlen(ReqBufv6UlaGua), 0,
			       (struct sockaddr *)&__ss_v6,
			       sizeof(struct sockaddr_in));
			NumCopy++;
			usleep( (uint32_t) (1000 * SSDP_PAUSE) );
		}
		NumCopy = 0;
		inet_pton(AF_INET6, SSDP_IPV6_LINKLOCAL, &destAddr6->sin6_addr);
		while (NumCopy < NUM_SSDP_COPY) {
			UpnpPrintf(UPNP_INFO, SSDP, __FILE__, __LINE__,
				   ">>> SSDP SEND M-SEARCH >>>\n%s\n",
				   ReqBufv6);
			sendto(gSsdpReqSocket6,
			       ReqBufv6, strlen(ReqBufv6), 0,
			       (struct sockaddr *)&__ss_v6,
			       sizeof(struct sockaddr_in6));
			NumCopy++;
			/* NDS: CQ740229: start */
			if(NumCopy < NUM_SSDP_COPY)
			{
				usleep( (uint32_t) (1000 * SSDP_PAUSE) );
			}
			/* NDS: CQ740229: end */
		}
	}
#endif /* IPv6 */
	if (gSsdpReqSocket4 != INVALID_SOCKET &&
	    FD_ISSET(gSsdpReqSocket4, &wrSet)) {
        int NumCopy = 0;
		while (NumCopy < NUM_SSDP_COPY) {
        UpnpPrintf( UPNP_INFO, SSDP, __FILE__, __LINE__,
				   ">>> SSDP SEND M-SEARCH >>>\n%s\n",
				   ReqBufv4);
			sendto(gSsdpReqSocket4,
			       ReqBufv4, strlen(ReqBufv4), 0,
			       (struct sockaddr *)&__ss_v4,
			       sizeof(struct sockaddr_in));
            NumCopy++;
			/* NDS: CQ740229: start */
			if(NumCopy < NUM_SSDP_COPY)
			{
				usleep( (uint32_t) (1000 * SSDP_PAUSE) );
			}
			/* NDS: CQ740229: end */
        }
    }

    return UPNP_E_SUCCESS;
}
#endif // EXCLUDE_SSDP
#endif // INCLUDE_CLIENT_APIS
