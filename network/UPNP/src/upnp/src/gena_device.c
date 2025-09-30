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
 * \file
 */

#include "config.h"

#if EXCLUDE_GENA == 0
#ifdef INCLUDE_DEVICE_APIS

#include "gena.h"
#include "gena_device.h"
#include "sysdep.h"
#include "uuid.h"
#include "upnpapi.h"
#include "parsetools.h"
#include "statcodes.h"
#include "httpparser.h"
#include "httpreadwrite.h"
#include "ssdplib.h"
#include "UpnpGlobal.h"

#include "unixutil.h"

static void NDS_CleanGenaNotifyStructs(int *ref_count, DOMString propertySet, char *headers, char *servId, char *UDN, notify_thread_struct *thread_struct );

/*!
 * \brief Unregisters a device.
*																	
 * \return UPNP_E_SUCCESS on success, GENA_E_BAD_HANDLE on failure.
 */
int genaUnregisterDevice(
	/*! [in] Device handle. */
	UpnpDevice_Handle device_handle)
{
	int ret = 0;
    struct Handle_Info *handle_info;

    DIAG_DECLARE_FUNCTION("genaUnregisterDevice");

    HandleWriteLock(  );
    if( GetHandleInfo( device_handle, &handle_info ) != HND_DEVICE ) {
    	/* NDS: CQ169607: start */
        UPNP_LOG_ERROR(("bad handle provided : %d\n", device_handle ));
    	/* NDS: CQ169607: end */
		ret = GENA_E_BAD_HANDLE;
	} else {
		freeServiceTable(&handle_info->ServiceTable);
		ret = UPNP_E_SUCCESS;
	}
	HandleUnlock();

	return ret;
}

/*!
 * \brief Generates XML property set for notifications.
*
 * \return UPNP_E_SUCCESS if successful else returns GENA_E_BAD_HANDLE.
*
 * \note The XML_VERSION comment is NOT sent due to interoperability issues
 * 	with other UPnP vendors.
 */
static int GeneratePropertySet(
	/*! [in] Array of variable names (go in the event notify). */
	char **names,
	/*! [in] Array of variable values (go in the event notify). */
	char **values,
	/*! [in] number of variables. */
	int count,
	/*! [out] PropertySet node in the string format. */
	DOMString *out)
{
#ifndef NDS_NO_CODE_SPECIFIC
    /* We want to escape automatically the values.
     * Values are inserted in an XML document as text nodes.
     * During the printing, text nodes are escaped.
     */
	SYSTEM_STATUS l_ret;
	SYSTEMUTIL_XML_Document_t doc;
	SYSTEMUTIL_XML_Element_t el_set;
    int counter;
    int result = GENA_E_BAD_HANDLE;

    l_ret = SYSTEMUTIL_XML_Document_createDocument( &doc, g_UPNP_context);
    if ( SYSTEM_STATUS_IS_OK(l_ret) )
    {
    	l_ret = SYSTEMUTIL_XML_Document_createElementNS(doc,
								(uint8_t *) "urn:schemas-upnp-org:event-1-0",
								(uint8_t *) "e:propertyset",
                                &el_set);

        if ( SYSTEM_STATUS_IS_OK(l_ret) )
        {
        	(void)SYSTEMUTIL_XML_Element_setAttributeNS(el_set,
								(uint8_t *) "http://www.w3.org/2000/xmlns/",
								(uint8_t *) "xmlns:e",
								(uint8_t *) "urn:schemas-upnp-org:event-1-0");


        	(void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t ) doc, (SYSTEMUTIL_XML_Node_t) el_set);
            for (counter = 0; counter < count; counter++)
            {
            	SYSTEMUTIL_XML_Element_t el;
            	SYSTEMUTIL_XML_Element_t var;
            	SYSTEMUTIL_XML_Node_t text;

            	l_ret = SYSTEMUTIL_XML_Document_createElementNS(doc,
								(uint8_t *) "urn:schemas-upnp-org:event-1-0",
								(uint8_t *) "e:property",
                                &el);

                if (SYSTEM_STATUS_IS_OK(l_ret))
                {
                    l_ret = SYSTEMUTIL_XML_Document_createElement(doc, (uint8_t *) names[counter], &var);
                    if (SYSTEM_STATUS_IS_OK(l_ret))
                    {
                    	l_ret = SYSTEMUTIL_XML_Document_createTextNode(doc, (uint8_t *) values[counter], &text);
                        if (SYSTEM_STATUS_IS_OK(l_ret))
                        {
                        	(void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t ) var, text);
                        }
                        else
                        {
                            break;
                        }
                        (void)SYSTEMUTIL_XML_Node_appendChild( (SYSTEMUTIL_XML_Node_t) el, (SYSTEMUTIL_XML_Node_t) var);
                    }
                    else
                    {
                        break;
                    }
                    (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t ) el_set, (SYSTEMUTIL_XML_Node_t) el);
                }
                else
                {
                    break;
                }
            }
            if (counter >= count)
            {
                *out = SYSTEMUTIL_XML_NodetoString( (SYSTEMUTIL_XML_Node_t) el_set, g_UPNP_context);
                result = UPNP_E_SUCCESS;
            }
        }

        SYSTEMUTIL_XML_Document_free(doc);
    }

    return result;
#else
    char *buffer;
    int counter = 0;
	size_t size = 0;
    int temp_counter = 0;

	/*size += strlen(XML_VERSION);*/
    size += strlen( XML_PROPERTYSET_HEADER );
    size += strlen( "</e:propertyset>\n\n" );
    for( temp_counter = 0, counter = 0; counter < count; counter++ ) {
        size += strlen( "<e:property>\n</e:property>\n" );
		size += 2 * strlen(names[counter]) +
			strlen(values[counter]) +
			strlen("<></>\n");
	}

    buffer = ( char * )calloc( 1, size + 1 );
	if (buffer == NULL)
        return UPNP_E_OUTOF_MEMORY;
    memset( buffer, 0, size + 1 );
	/*
	strcpy(buffer,XML_VERSION);
	strcat(buffer, XML_PROPERTYSET_HEADER);
	*/
    strncpy( buffer, XML_PROPERTYSET_HEADER, size );
    for( counter = 0; counter < count; counter++ ) {
        strcat( buffer, "<e:property>\n" );
        sprintf( &buffer[strlen( buffer )],
			"<%s>%s</%s>\n</e:property>\n",
			names[counter],
			values[counter],
			names[counter]);
    }
    strcat( buffer, "</e:propertyset>\n\n" );
    ( *out ) = SYSTEMUTIL_XML_CloneDOMString( buffer, g_UPNP_context );
    free( buffer );

    return XML_SUCCESS;
#endif
}

/*!
 * \brief Frees memory used in notify_threads if the reference count is 0,
 * otherwise decrements the refrence count.
 */
static void free_notify_struct(
	/*! [in] Notify structure. */
	notify_thread_struct *input)
{
    ( *input->reference_count )--;
	if (*input->reference_count == 0) {
        free( input->headers );
        SYSTEMUTIL_XML_FreeDOMString( input->propertySet, g_UPNP_context );
        free( input->servId );
        free( input->UDN );
        free( input->reference_count );
    }
    free( input );
}

/*!
 * \brief Sends the notify message and returns a reply.
*
 * \return on success returns UPNP_E_SUCCESS, otherwise returns a UPNP error.
*
 * \note called by genaNotify
 */
static UPNP_INLINE int notify_send_and_recv(
	/*! [in] subscription callback URL (URL of the control point). */
	uri_type *destination_url,
	/*! [in] Common HTTP headers. */
	membuffer *mid_msg,
	/*! [in] The evented XML. */
	char *propertySet,
	/*! [out] The response from the control point. */
	http_parser_t *response)
{
    uri_type url;
	SOCKET conn_fd;
    membuffer start_msg;
    int ret_code;
    int err_code;
    int timeout;
    SOCKINFO info;
    /* NDS: CQ577874: start */
	const char *CRLF = "\n";
	/* NDS: CQ577874: end */


	/* connect */
    UpnpPrintf( UPNP_ALL, GENA, __FILE__, __LINE__,
                         "gena notify to: %.*s\n",
                         (int)destination_url->hostport.text.size,
                         destination_url->hostport.text.buff );

        conn_fd = http_Connect( destination_url, &url );
	if (conn_fd < 0)
		/* return UPNP error */
		return UPNP_E_SOCKET_CONNECT;
	ret_code = sock_init(&info, conn_fd);
	if (ret_code) {
        sock_destroy( &info, SD_BOTH );
        return ret_code;
    }
	/* make start line and HOST header */
    membuffer_init( &start_msg );
    if (http_MakeMessage(
        &start_msg, 1, 1,
        "q" "s",
        HTTPMETHOD_NOTIFY, &url,
        mid_msg->buf ) != 0 ) {
        membuffer_destroy( &start_msg );
        sock_destroy( &info, SD_BOTH );
        return UPNP_E_OUTOF_MEMORY;
    }
	timeout = GENA_NOTIFICATION_SENDING_TIMEOUT;
	/* send msg (note: end of notification will contain "\r\n" twice) */
	ret_code = http_SendMessage(&info, &timeout, TRUE,
		"bbb",
                                       start_msg.buf, start_msg.length,
		propertySet, strlen(propertySet),
		CRLF,
		/* NDS: CQ577874: start */
		strlen(CRLF)
		/* NDS: CQ577874: end */);
	if (ret_code) {
        membuffer_destroy( &start_msg );
        sock_destroy( &info, SD_BOTH );
        return ret_code;
    }

    if( ( ret_code = http_RecvMessage( &info, response,
                                       HTTPMETHOD_NOTIFY, &timeout,
                                       &err_code ) ) != 0 ) {
        membuffer_destroy( &start_msg );
        sock_destroy( &info, SD_BOTH );
        httpmsg_destroy( &response->msg );
        return ret_code;
    }
	/* should shutdown completely when closing socket */
	sock_destroy(&info, SD_BOTH);
    membuffer_destroy( &start_msg );

    return UPNP_E_SUCCESS;
}

/*!
 * \brief Function to Notify a particular subscription of a particular event.
*
 * In general the service should NOT be blocked around this call (this may
 * cause deadlock with a client).
*
 * NOTIFY http request is sent and the reply is processed.
*
 * \return GENA_SUCCESS if the event was delivered, otherwise returns the
 * 	appropriate error code.
 */
static int genaNotify(
	/*! [in] Null terminated, includes all headers (including \\r\\n) except SID and SEQ. */
	char *headers,
	/*! [in] The evented XML. */
	char *propertySet,
	/*! [in] subscription to be Notified, assumes this is valid for life of function. */
	subscription *sub)
{
	size_t i;
    membuffer mid_msg;
    membuffer endmsg;
    uri_type *url;
    http_parser_t response;
    int return_code = -1;

#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_FN_ENTRY("genaNotify");
#endif

    membuffer_init( &mid_msg );
	/* make 'end' msg (the part that won't vary with the destination) */
    endmsg.size_inc = 30;
    if( http_MakeMessage( &mid_msg, 1, 1,
        "s" "ssc" "sdcc",
        headers,
        "SID: ", sub->sid,
        "SEQ: ", sub->ToSendEventKey ) != 0 ) {
        membuffer_destroy( &mid_msg );
        return UPNP_E_OUTOF_MEMORY;
    }
	/* send a notify to each url until one goes thru */
    for( i = 0; i < sub->DeliveryURLs.size; i++ ) {
        url = &sub->DeliveryURLs.parsedURLs[i];
		return_code = notify_send_and_recv(
			url, &mid_msg, propertySet, &response);
		if (return_code == UPNP_E_SUCCESS)
            break;
        }
    membuffer_destroy( &mid_msg );
    if( return_code == UPNP_E_SUCCESS ) {
		if (response.msg.status_code == HTTP_OK)
            return_code = GENA_SUCCESS;
		else {
			if (response.msg.status_code == HTTP_PRECONDITION_FAILED)
				/*Invalid SID gets removed */
                return_code = GENA_E_NOTIFY_UNACCEPTED_REMOVE_SUB;
			else
                return_code = GENA_E_NOTIFY_UNACCEPTED;
            }
        httpmsg_destroy( &response.msg );
    }
	/* NDS - MSCQ1178212 BEGIN */
    else
    {
    	/* on connection failure, remove subscription. */
    	return_code = GENA_E_NOTIFY_UNACCEPTED_REMOVE_SUB;
    }
	/* NDS - MSCQ1178212 END */

#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- genaNotify"));
#endif

    return return_code;
}


/*!
 * \brief Thread job to Notify a control point.
*
 * It validates the subscription and copies the subscription. Also make sure
 * that events are sent in order.
*
 * \note calls the genaNotify to do the actual work.
 */
static void genaNotifyThread(
	/*! [in] notify thread structure containing all the headers and property set info. */
	void *input)
{
    subscription *sub = NULL;
    service_info *l_service = NULL;
    subscription sub_copy;
    notify_thread_struct *in = ( notify_thread_struct * ) input;
    int return_code;
    struct Handle_Info *handle_info;
    ThreadPoolJob job;

    DIAG_DECLARE_FUNCTION("genaNotifyThread");
#ifdef _DEBUG_LOG_FULL
    DIAG_LOG_FN_ENTRY(diag_upnp);
#endif

    /* start NDS */
    (void)memset(&sub_copy,0,sizeof(subscription));
    /* end NDS */

	/* This should be a HandleLock and not a HandleReadLock otherwise if there
	 * is a lot of notifications, then multiple threads will acquire a read
	 * lock and the thread which sends the notification will be blocked forever
	 * on the HandleLock at the end of this function. */
	/*HandleReadLock(); */
    HandleWriteLock( );
    //validate context

    if( GetHandleInfo( in->device_handle, &handle_info ) != HND_DEVICE ) {
        free_notify_struct( in );
        HandleUnlock(  );
        return;
    }

    /* NDS: CQ734697 (validate context) : start */
    l_service = FindServiceId(&handle_info->ServiceTable, in->servId, in->UDN);
    /* NDS: CQ734697 (validate context) : end */

	if (!(l_service) || !l_service->active || !(sub = GetSubscriptionSID(in->sid, l_service)) ||
	    copy_subscription(sub, &sub_copy) != HTTP_SUCCESS)
	{
        free_notify_struct( in );
        HandleUnlock(  );
        return;
    }

	/* NDS: libUPNP 1.6.13: start */
	/* this flag was enabled in 1.6.13, meaning that whatever the eventKey is, we send the notification */
	/* potential issue of this: send an older notification before a new one will let the client with
	 * non valid set of parameters */

#ifndef UPNP_ENABLE_NOTIFICATION_REORDERING
	//If the event is out of order push it back to the job queue
    if( in->eventKey != sub->ToSendEventKey ) {

        TPJobInit( &job, ( start_routine ) genaNotifyThread, input );
        TPJobSetFreeFunction( &job, ( free_function ) free_notify_struct );
        TPJobSetPriority( &job, MED_PRIORITY );
		/* Sleep a little before creating another thread otherwise if there is
		 * a lot of notifications to send, the device will take 100% of the CPU
		 * to create threads and push them back to the job queue. */
        /* NDS: CQ167190 move HandleUnlock() : start */
        HandleUnlock(  );
        usleep(1000U);

        /* NDS: CQ947543: start */
        if( ThreadPoolAdd( &gSendThreadPool, &job, NULL ) != 0)
        {
        	UPNP_LOG_WARN(("%s overloaded, can't notify for servID: %s and SID: %s", gSendThreadPool.name, l_service->serviceId, in->sid ));
        	free_notify_struct(( notify_thread_struct * ) input);
        }
        /* NDS: CQ947543: end */

        freeSubscription( &sub_copy );
        /* NDS: CQ167190 move HandleUnlock() : end */
        return;
    }
#endif
	/* NDS: libUPNP 1.6.13: end */

    HandleUnlock(  );

	/* send the notify */
    return_code = genaNotify( in->headers, (char*) in->propertySet, &sub_copy );

    freeSubscription( &sub_copy );

    HandleWriteLock(  );

    if( GetHandleInfo( in->device_handle, &handle_info ) != HND_DEVICE ) {
        free_notify_struct( in );
        HandleUnlock(  );
        return;
    }

    /* NDS: CQ734697 (validate context) : start */
    l_service = FindServiceId(&handle_info->ServiceTable, in->servId, in->UDN);
    /* NDS: CQ734697 (validate context) : end */

    if ( (l_service == NULL) || !l_service->active ||
	    !(sub = GetSubscriptionSID(in->sid, l_service))) {
        free_notify_struct( in );
        HandleUnlock(  );
        return;
    }
    /* NDS: CQ734697 : end */

    sub->ToSendEventKey++;
	if (sub->ToSendEventKey < 0)
		/* wrap to 1 for overflow */
        sub->ToSendEventKey = 1;
	if (return_code == GENA_E_NOTIFY_UNACCEPTED_REMOVE_SUB)
        RemoveSubscriptionSID( in->sid, l_service );
	free_notify_struct(in);

    HandleUnlock(  );

#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- genaNotifyThread"));
#endif
    return;
}


/*!
 * \brief Allocates the GENA header.
 *
 * \note The header must be destroyed after with a call to free(), otherwise
 * there will be a memory leak.
 *
 * \return The constructed header.
 */
static char *AllocGenaHeaders(
	/*! [in] The property set string. */
	const DOMString propertySet)
{
	static const char *HEADER_LINE_1 =
		"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n";
	static const char *HEADER_LINE_2A =
		"CONTENT-LENGTH: ";
	static const char *HEADER_LINE_2B =
		"\r\n";
	static const char *HEADER_LINE_3 =
		"NT: upnp:event\r\n";
	static const char *HEADER_LINE_4 =
		"NTS: upnp:propchange\r\n";
	char *headers = NULL;
	size_t headers_size = 0;
	int line = 0;

	DIAG_DECLARE_FUNCTION("AllocGenaHeaders");

	headers_size =
		strlen(HEADER_LINE_1 ) +
		strlen(HEADER_LINE_2A) + MAX_CONTENT_LENGTH +
		strlen(HEADER_LINE_2B) +
		strlen(HEADER_LINE_3 ) +
		strlen(HEADER_LINE_4 ) + 1;
	headers = (char *)malloc(headers_size);
	if (headers == NULL) {
		line = __LINE__;
		goto ExitFunction;
	}
	sprintf(headers, "%s%s%"PRIzu"%s%s%s",
		HEADER_LINE_1,
		HEADER_LINE_2A,
		strlen(propertySet) + 1U,
		HEADER_LINE_2B,
		HEADER_LINE_3,
		HEADER_LINE_4);

ExitFunction:
	if (headers == NULL)
	{
    	/* NDS: CQ169607: start */
        UPNP_LOG_ERROR(("Can't allocate any memory in the pool !" ));
    	/* NDS: CQ169607: end */
	}
	return headers;
}


int genaInitNotify(
	UpnpDevice_Handle device_handle,
	char *UDN,
	char *servId,
	char **VarNames,
	char **VarValues,
	int var_count,
	const Upnp_SID sid)
{
	int ret = GENA_SUCCESS;
	int line = 0;

	int *reference_count = NULL;
    char *UDN_copy = NULL;
    char *servId_copy = NULL;
	DOMString propertySet = NULL;
    char *headers = NULL;
	notify_thread_struct *thread_struct = NULL;

    subscription *sub = NULL;
    service_info *service = NULL;
    struct Handle_Info *handle_info;
    ThreadPoolJob job;

    UPNP_LOG_FN_ENTRY("genaInitNotify");

    /* NDS: CQ167597: start */
	if (var_count <= 0)
	{
		return GENA_SUCCESS;
	}
    reference_count = ( int * )malloc( sizeof( int ) );
	if (reference_count == NULL) {
		return UPNP_E_OUTOF_MEMORY;
	}

	*reference_count = 1;
	/* NDS: CQ167597: end */

    UDN_copy = ( char * )malloc( strlen( UDN ) + 1 );
    if( UDN_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    servId_copy = ( char * )malloc( strlen( servId ) + 1 );
    if( servId_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    strncpy( UDN_copy, UDN, strlen(UDN) + 1 );
    strncpy( servId_copy, servId, strlen(servId) + 1 );

    HandleWriteLock(  );

    if( GetHandleInfo( device_handle, &handle_info ) != HND_DEVICE ) {
		line = __LINE__;
		ret = GENA_E_BAD_HANDLE;
		goto ExitFunction;
    }

	service = FindServiceId(&handle_info->ServiceTable, servId, UDN);
	if (service == NULL) {
		line = __LINE__;
		ret = GENA_E_BAD_SERVICE;
		goto ExitFunction;
    }

	UPNP_LOG_INFO(("found service: UDN %s, ServID: %s ",UDN, servId ));

	sub = GetSubscriptionSID(sid, service);
	if (sub == NULL || sub->active) {
		line = __LINE__;
		ret = GENA_E_BAD_SID;
		goto ExitFunction;
    }

	UPNP_LOG_INFO(("found subs: SID %s", sid ));

    sub->active = 1;

    ret = GeneratePropertySet( VarNames, VarValues, var_count,(uint8_t **) &propertySet );

    if( ret != XML_SUCCESS ) {
		line = __LINE__;
		goto ExitFunction;
    }

	UPNP_LOG_INFO(("generated propertySet: %s", propertySet ));

	headers = AllocGenaHeaders(propertySet);
    if( headers == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

	/* schedule thread for initial notification */

	thread_struct = (notify_thread_struct *)calloc(1, sizeof(notify_thread_struct));
    if( thread_struct == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
    } else {
        thread_struct->servId = servId_copy;
        thread_struct->UDN = UDN_copy;
        thread_struct->headers = headers;
        thread_struct->propertySet = (uint8_t *) propertySet;
        strncpy( thread_struct->sid, sid, sizeof(Upnp_SID) - 1 );
        thread_struct->eventKey = sub->eventKey++;
        thread_struct->reference_count = reference_count;
        thread_struct->device_handle = device_handle;

		TPJobInit(&job, (start_routine)genaNotifyThread, thread_struct);
        TPJobSetFreeFunction( &job, ( free_routine ) free_notify_struct );
        TPJobSetPriority( &job, MED_PRIORITY );

		ret = ThreadPoolAdd(&gSendThreadPool, &job, NULL);
		if (ret != 0)
		{
			UPNP_LOG_WARN(("%s overloaded, can't init notify for servID: %s and SID: %s",
					gSendThreadPool.name, servId_copy, sid));

			if (ret == EOUTOFMEM) {
				line = __LINE__;
				ret = UPNP_E_OUTOF_MEMORY;
            }
        } else {
			line = __LINE__;
			ret = GENA_SUCCESS;
        }
    }

ExitFunction:
	/* NDS: CQ167597: start */
#ifdef NDS_OPEN_SRC_CODE
	if (ret != GENA_SUCCESS || var_count <= 0) {
        free( thread_struct );
        free( headers );
        free( servId_copy );
        SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) propertySet, g_UPNP_context );
        free( UDN_copy );
        free( reference_count );
    }
#else
	NDS_CHECK_AND_CLEAN_GENA_INIT_STRUCTS( ret, reference_count, propertySet, headers, servId_copy, UDN_copy, thread_struct);
#endif /* NDS: CQ167597: end */

    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(ret);
	return ret;
}


int genaInitNotifyExt( 
                   IN UpnpDevice_Handle device_handle,
                   IN char *UDN,
                   IN char *servId,
                   IN SYSTEMUTIL_XML_Document_t PropSet,
                   IN const Upnp_SID sid )
{
	int ret = GENA_SUCCESS;
	int line = 0;

	int *reference_count = NULL;
    char *UDN_copy = NULL;
    char *servId_copy = NULL;
	DOMString propertySet = NULL;
    char *headers = NULL;
	notify_thread_struct *thread_struct = NULL;

    subscription *sub = NULL;
    service_info *service = NULL;
    struct Handle_Info *handle_info;
    ThreadPoolJob job;

    UPNP_LOG_FN_ENTRY("genaInitNotifyExt");

	
	/* NDS: CQ167597: start */
	if (PropSet == 0) {
		return GENA_SUCCESS;
	}
    reference_count = ( int * )malloc( sizeof( int ) );
    if( reference_count == NULL ) {
		return UPNP_E_OUTOF_MEMORY;
    }

	*reference_count = 1;
	/* NDS: CQ167597: end */

    UDN_copy = ( char * )calloc( 1, strlen( UDN ) + 1 );
    if( UDN_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    servId_copy = ( char * )calloc( 1, strlen( servId ) + 1 );
    if( servId_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    strncpy( UDN_copy, UDN, strlen( UDN ) + 1 );
    strncpy( servId_copy, servId, strlen( servId ) + 1 );


    HandleWriteLock(  );

    if( GetHandleInfo( device_handle, &handle_info ) != HND_DEVICE ) {
		line = __LINE__;
		ret = GENA_E_BAD_HANDLE;
		goto ExitFunction;
    }

	service = FindServiceId(&handle_info->ServiceTable, servId, UDN);
	if (service == NULL) {
		line = __LINE__;
		ret = GENA_E_BAD_SERVICE;
		goto ExitFunction;
    }
	UPNP_LOG_INFO(("found service: UDN %s, ServID: %s ",UDN, servId ));


	sub = GetSubscriptionSID(sid, service);
	if (sub == NULL || sub->active) {
		line = __LINE__;
		ret = GENA_E_BAD_SID;
		goto ExitFunction;
    }
	UPNP_LOG_INFO(("found subs: SID %s", sid ));

	sub->active = 1;

    propertySet = SYSTEMUTIL_XML_NodetoString( ( SYSTEMUTIL_XML_Node_t ) PropSet, g_UPNP_context);
    if( propertySet == NULL ) {
		line = __LINE__;
		ret = UPNP_E_INVALID_PARAM;
		goto ExitFunction;
    }
	UPNP_LOG_INFO(("generated propertySet: %s", propertySet ));

	headers = AllocGenaHeaders(propertySet);
    if( headers == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

	/* schedule thread for initial notification */

	thread_struct = (notify_thread_struct *)calloc(1, sizeof (notify_thread_struct));
    if( thread_struct == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
    } else {
        thread_struct->servId = servId_copy;
        thread_struct->UDN = UDN_copy;
        thread_struct->headers = headers;
        thread_struct->propertySet = propertySet;
        strncpy( thread_struct->sid, sid, sizeof(Upnp_SID) - 1 );
        thread_struct->eventKey = sub->eventKey++;
        thread_struct->reference_count = reference_count;
        thread_struct->device_handle = device_handle;

		TPJobInit(&job, (start_routine)genaNotifyThread, thread_struct);
        TPJobSetFreeFunction( &job, ( free_routine ) free_notify_struct );
        TPJobSetPriority( &job, MED_PRIORITY );

		ret = ThreadPoolAdd(&gSendThreadPool, &job, NULL);
		if (ret != 0) {
			UPNP_LOG_WARN(("%s overloaded, can't init notify for servID: %s and SID: %s",
					gSendThreadPool.name, servId_copy, sid));
			if (ret == EOUTOFMEM) {
				line = __LINE__;
				ret = UPNP_E_OUTOF_MEMORY;
            }
        } else {
			line = __LINE__;
			ret = GENA_SUCCESS;
        }
    }

ExitFunction:
	/* NDS: CQ167597: start */
#ifdef NDS_OPEN_SRC_CODE
    if( ret != GENA_SUCCESS || PropSet == 0 ) {
        free( thread_struct );
        free( headers );
    	SYSTEMUTIL_XML_FreeDOMString( propertySet, g_UPNP_context );
        free( servId_copy );
        free( UDN_copy );
        free( reference_count );
	}
#else
	NDS_CHECK_AND_CLEAN_GENA_INIT_STRUCTS( ret, reference_count, propertySet, headers, servId_copy, UDN_copy, thread_struct);
#endif /* NDS: CQ167597: end */

    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(ret);
	return ret;
}


int genaNotifyAllExt(
	UpnpDevice_Handle device_handle,
	char *UDN,
	char *servId,
	SYSTEMUTIL_XML_Document_t PropSet)
{
	int ret = GENA_SUCCESS;
	int line = 0;

	int *reference_count = NULL;
    char *UDN_copy = NULL;
    char *servId_copy = NULL;
    DOMString propertySet = NULL;
	char *headers = NULL;
    notify_thread_struct *thread_struct = NULL;

	subscription *finger = NULL;
    service_info *service = NULL;
	struct Handle_Info *handle_info;
	ThreadPoolJob job;

    UPNP_LOG_FN_ENTRY("genaNotifyAllExt");


    reference_count = ( int * )malloc( sizeof( int ) );
	if (reference_count == NULL) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
	}
	/* NDS: CQ167597: start */
	*reference_count = 0;
	/* NDS: CQ167597: end */

    UDN_copy = ( char * )malloc( strlen( UDN ) + 1 );
    if( UDN_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    servId_copy = ( char * )malloc( strlen( servId ) + 1 );
    if( servId_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    strncpy( UDN_copy, UDN, strlen(UDN) + 1 );
    strncpy( servId_copy, servId, strlen(servId) + 1 );

    propertySet = SYSTEMUTIL_XML_NodetoString( ( SYSTEMUTIL_XML_Node_t ) PropSet, g_UPNP_context);
    if( propertySet == NULL ) {
		line = __LINE__;
		ret = UPNP_E_INVALID_PARAM;
		goto ExitFunction;
    }

	headers = AllocGenaHeaders(propertySet);
    if( headers == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    HandleWriteLock(  );

	if (GetHandleInfo(device_handle, &handle_info) != HND_DEVICE) {
		line = __LINE__;
		ret = GENA_E_BAD_HANDLE;
	} else {
		service = FindServiceId(&handle_info->ServiceTable, servId, UDN);
		if (service != NULL) {
            finger = GetFirstSubscription( service );
            while( finger ) {
				thread_struct = (notify_thread_struct *)calloc(1, sizeof (notify_thread_struct));
                if( thread_struct == NULL ) {
					line = __LINE__;
					ret = UPNP_E_OUTOF_MEMORY;
                    break;
                }

                thread_struct->reference_count = reference_count;
                thread_struct->UDN = UDN_copy;
                thread_struct->servId = servId_copy;
                thread_struct->headers = headers;
                thread_struct->propertySet = propertySet;
                strncpy( thread_struct->sid, finger->sid, sizeof(Upnp_SID) - 1 );
                thread_struct->eventKey = finger->eventKey++;
                thread_struct->device_handle = device_handle;
				/* if overflow, wrap to 1 */
                if( finger->eventKey < 0 ) {
                    finger->eventKey = 1;
                }

				TPJobInit(&job, (start_routine)genaNotifyThread, thread_struct);
				TPJobSetFreeFunction(&job, (free_routine)free_notify_struct);
                TPJobSetPriority( &job, MED_PRIORITY );
				ret = ThreadPoolAdd(&gSendThreadPool, &job, NULL);
				if (ret != 0) {
					UPNP_LOG_WARN(("%s overloaded, can't init notify for servID: %s and SID: %s",
							gSendThreadPool.name, servId_copy, finger->sid));
					line = __LINE__;
					if (ret == EOUTOFMEM) {
						line = __LINE__;
						ret = UPNP_E_OUTOF_MEMORY;
                    }
                    break;
                }

                finger = GetNextSubscription( service, finger );

            	/* NDS: CQ167597: start: moving down this line */
                ( *reference_count )++;
            	/* NDS: CQ167597: end */
            }
		} else {
			line = __LINE__;
			ret = GENA_E_BAD_SERVICE;
		}
    }

ExitFunction:

	/* NDS: CQ167597: start */
#ifdef NDS_OPEN_SRC_CODE
	if (ret != GENA_SUCCESS || *reference_count == 0) {
        free( headers );
        SYSTEMUTIL_XML_FreeDOMString( propertySet, g_UPNP_context );
        free( servId_copy );
        free( UDN_copy );
        free( reference_count );
    }
#else
	NDS_CHECK_AND_CLEAN_GENA_STRUCTS( ret, reference_count, propertySet, headers, servId_copy, UDN_copy, thread_struct);
#endif /* NDS: CQ167597: end */

    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(ret);
	return ret;
}


int genaNotifyAll(
	UpnpDevice_Handle device_handle,
	char *UDN,
	char *servId,
	char **VarNames,
	char **VarValues,
	int var_count)
{
	int ret = GENA_SUCCESS;
	int line = 0;

	int *reference_count = NULL;
    char *UDN_copy = NULL;
    char *servId_copy = NULL;
	DOMString propertySet = NULL;
	char *headers = NULL;
	notify_thread_struct *thread_struct = NULL;

	subscription *finger = NULL;
	service_info *service = NULL;
    struct Handle_Info *handle_info;
    ThreadPoolJob job;

    UPNP_LOG_FN_ENTRY("genaNotifyAll");


    reference_count = ( int * )malloc( sizeof( int ) );
    if( reference_count == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

	/* NDS: CQ167597: start */
	*reference_count = 0;
	/* NDS: CQ167597: end */

    UDN_copy = ( char * )malloc( strlen( UDN ) + 1 );
    if( UDN_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    servId_copy = ( char * )malloc( strlen( servId ) + 1 );
    if( servId_copy == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    strncpy( UDN_copy, UDN, strlen(UDN) + 1 );
    strncpy( servId_copy, servId, strlen(servId) + 1 );

    ret = GeneratePropertySet( VarNames, VarValues, var_count, (uint8_t **) &propertySet );

    if( ret != XML_SUCCESS ) {
		line = __LINE__;
		goto ExitFunction;
    }

	headers = AllocGenaHeaders(propertySet);
    if( headers == NULL ) {
		line = __LINE__;
		ret = UPNP_E_OUTOF_MEMORY;
		goto ExitFunction;
    }

    HandleWriteLock(  );

    if( GetHandleInfo( device_handle, &handle_info ) != HND_DEVICE ) {
		line = __LINE__;
		ret = GENA_E_BAD_HANDLE;
    } else {
		service = FindServiceId(&handle_info->ServiceTable, servId, UDN);
		if (service != NULL) {
            finger = GetFirstSubscription( service );
            while( finger ) {

				thread_struct = (notify_thread_struct *)calloc(1, sizeof (notify_thread_struct));
                if( thread_struct == NULL ) {
					line = __LINE__;
					ret = UPNP_E_OUTOF_MEMORY;
                    break;
                }

                thread_struct->reference_count = reference_count;
                thread_struct->UDN = UDN_copy;
                thread_struct->servId = servId_copy;
                thread_struct->headers = headers;
                thread_struct->propertySet = (uint8_t *) propertySet;
                strncpy( thread_struct->sid, finger->sid, sizeof(Upnp_SID) - 1 );
                thread_struct->eventKey = finger->eventKey++;
                thread_struct->device_handle = device_handle;
				/* if overflow, wrap to 1 */
                if( finger->eventKey < 0 ) {
                    finger->eventKey = 1;
                }


				TPJobInit(&job, (start_routine)genaNotifyThread, thread_struct);
				TPJobSetFreeFunction(&job, (free_routine)free_notify_struct);
                TPJobSetPriority( &job, MED_PRIORITY );
				ret = ThreadPoolAdd(&gSendThreadPool, &job, NULL);
				if (ret != 0)
				{
					UPNP_LOG_WARN(("%s overloaded, can't init notify for servID: %s and SID: %s",
							gSendThreadPool.name, servId_copy, finger->sid));
					line = __LINE__;
					if (ret == EOUTOFMEM)
					{
						line = __LINE__;
						ret = UPNP_E_OUTOF_MEMORY;
					}
                    break;
                }

                finger = GetNextSubscription( service, finger );

            	/* NDS: CQ167597: start: moving down this line */
                ( *reference_count )++;
            	/* NDS: CQ167597: end */
            }
        } else {
			line = __LINE__;
			ret = GENA_E_BAD_SERVICE;
        }
    }

ExitFunction:

/* NDS: CQ167597: start */
#ifdef NDS_OPEN_SRC_CODE
	if (ret != GENA_SUCCESS || *reference_count == 0) {
		free( headers );
		SYSTEMUTIL_XML_FreeDOMString( propertySet, g_UPNP_context );
		free( servId_copy );
		free( UDN_copy );
		free( reference_count );
	}
#else
	NDS_CHECK_AND_CLEAN_GENA_STRUCTS( ret, reference_count, propertySet, headers, servId_copy, UDN_copy, thread_struct);
#endif /* NDS: CQ167597: end */


    HandleUnlock(  );

    UPNP_LOG_FN_EXIT(ret);
	return ret;
}


/*!
 * \brief Returns OK message in the case of a subscription request.
*
 * \return UPNP_E_SUCCESS if successful, otherwise the appropriate error code.
 */
static int respond_ok(
	/*! [in] Socket connection of request. */
	SOCKINFO *info,
	/*! [in] Accepted duration. */
	int time_out,
	/*! [in] Accepted subscription. */
	subscription *sub,
	/*! [in] Http request. */
	http_message_t *request)
{
    int major;
    int minor;
    membuffer response;
    int return_code;
    char timeout_str[100]="";
    int upnp_timeout = UPNP_TIMEOUT;

    http_CalcResponseVersion( request->major_version,
                              request->minor_version, &major, &minor );

    if( time_out >= 0 ) {
        sprintf( timeout_str, "TIMEOUT: Second-%d", time_out );
    } else {
        strncpy( timeout_str, "TIMEOUT: Second-infinite", sizeof(timeout_str) - 1 );
    }

    membuffer_init( &response );
    response.size_inc = 30;
    if( http_MakeMessage(
        &response, major, minor,
        "R" "D" "S" "N" "C" "Xc" "ssc" "scc",
        HTTP_OK,
        (off_t)0,
        X_USER_AGENT,
        "SID: ", sub->sid,
        timeout_str ) != 0 ) {
        membuffer_destroy( &response );
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        return UPNP_E_OUTOF_MEMORY;
    }

    return_code = http_SendMessage( info, &upnp_timeout, FALSE, "b",
                                    response.buf, response.length );

    membuffer_destroy( &response );

    return return_code;
}


/*!
 * \brief Function to parse the Callback header value in subscription requests.
*
 * Takes in a buffer containing URLS delimited by '<' and '>'. The entire buffer
 * is copied into dynamic memory and stored in the URL_list. Pointers to the
 * individual urls within this buffer are allocated and stored in the URL_list.
 * Only URLs with network addresses are considered (i.e. host:port or domain name).
*
 * \return The number of URLs parsed if successful, otherwise UPNP_E_OUTOF_MEMORY.
 */
static int create_url_list(
	/*! [in] . */
	memptr *url_list,
	/*! [out] . */
	URL_list *out)
{
    size_t URLcount = 0;
    size_t URLcount2 = 0;
    size_t i;
    int return_code = 0;
    uri_type temp;
    token urls;
    token *URLS;

    urls.buff = url_list->buf;
    urls.size = url_list->length;
    URLS = &urls;

    out->size = 0;
    out->URLs = NULL;
    out->parsedURLs = NULL;

    for( i = 0; i < URLS->size; i++ ) {
        if( ( URLS->buff[i] == '<' ) && ( i + 1 < URLS->size ) ) {
            if( ( ( return_code = parse_uri( &URLS->buff[i + 1],
                                             URLS->size - i + 1,
                                             &temp ) ) == HTTP_SUCCESS )
                && ( temp.hostport.text.size != 0 ) ) {
                URLcount++;
            } else {
                if( return_code == UPNP_E_OUTOF_MEMORY ) {
                    return return_code;
                }
            }
        }
    }

    if( URLcount > 0 ) {
        out->URLs = ( char * )malloc( URLS->size + 1 );
        out->parsedURLs = ( uri_type * ) malloc( sizeof( uri_type ) * URLcount );
        if( ( out->URLs == NULL ) || ( out->parsedURLs == NULL ) ) {
            free( out->URLs );
            free( out->parsedURLs );
            out->URLs = NULL;
            out->parsedURLs = NULL;
            return UPNP_E_OUTOF_MEMORY;
        }
        memcpy( out->URLs, URLS->buff, URLS->size );
        out->URLs[URLS->size] = 0;
        URLcount2 = 0;
        for( i = 0; (i < URLS->size) && (URLcount2 < URLcount); i++ ) {
            if( ( URLS->buff[i] == '<' ) && ( i + 1 < URLS->size ) ) {
                if( ( ( return_code =
                        parse_uri( &out->URLs[i + 1], URLS->size - i + 1,
                                   &out->parsedURLs[URLcount2] ) ) ==
                      HTTP_SUCCESS )
                    && ( out->parsedURLs[URLcount2].hostport.text.size !=
                         0 ) ) {
                    URLcount2++;
                } else {
                    if( return_code == UPNP_E_OUTOF_MEMORY ) {
                        free( out->URLs );
                        free( out->parsedURLs );
                        out->URLs = NULL;
                        out->parsedURLs = NULL;
                        return return_code;
                    }
                }
            }
        }
    }
    out->size = URLcount2;

    return (int)URLcount2;
}


void gena_process_subscription_request(
	SOCKINFO *info,
	http_message_t *request)
{
	struct Upnp_Subscription_Request request_struct;
    Upnp_SID temp_sid;
    int return_code = 1;
    int time_out = 1801;
    service_info *service;
    subscription *sub;
    uuid_upnp uid;
    struct Handle_Info *handle_info;
    void *cookie;
    Upnp_FunPtr callback_fun;
	UpnpDevice_Handle device_handle = 0;
    memptr nt_hdr;
    char *event_url_path = NULL;
    memptr callback_hdr;
    memptr timeout_hdr;
    struct timeval tv;
    int flag = 0;

    UpnpPrintf( UPNP_INFO, GENA, __FILE__, __LINE__,
                         "Subscription Request Received:\n" );

    /* clean memory of SID */
    memset(request_struct.Sid, 0, sizeof(request_struct.Sid));

    if( httpmsg_find_hdr( request, HDR_NT, &nt_hdr ) == NULL ) {
        error_respond( info, HTTP_BAD_REQUEST, request );
		goto exit_function;
    }

	/* check NT header */
	/* Windows Millenium Interoperability: */
	/* we accept either upnp:event, or upnp:propchange for the NT header */
    if( memptr_cmp_nocase( &nt_hdr, "upnp:event" ) != 0 ) {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
		goto exit_function;
    }

	/* if a SID is present then the we have a bad request "incompatible headers" */
    if( httpmsg_find_hdr( request, HDR_SID, NULL ) != NULL ) {
        error_respond( info, HTTP_BAD_REQUEST, request );
		goto exit_function;
    }
	/* look up service by eventURL */
	event_url_path = str_alloc(request->uri.pathquery.buff, request->uri.pathquery.size);
	if (event_url_path == NULL) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
		goto exit_function;
    }

    UpnpPrintf( UPNP_INFO, GENA, __FILE__, __LINE__,
                         "SubscriptionRequest for event URL path: %s\n",
                         event_url_path );

    HandleWriteLock(  );

    /* NDS: WP1706: start */

	/* retrieves the concerned device */
	while ( (flag == 0) && (++device_handle < NUM_HANDLE) )
	{

		if( GetHandleInfo( device_handle, &handle_info ) == HND_DEVICE )
		{
    		/* this is a TRUST CLIENT method to retrieve the concerned device */
    		/* we consider the event URL to be unique */
			service = FindServiceEventURLPath( &handle_info->ServiceTable, event_url_path );
			/* "URL for eventing MUST be unique within the device */
			if( service != NULL )
			{
				flag = 1;
			}
		}

	}

    free( event_url_path );

    if( flag == 0 )
    {
        error_respond( info, HTTP_NOT_FOUND, request );
        HandleUnlock(  );
		goto exit_function;
    }

    /* NDS: WP1706: end */

    UpnpPrintf( UPNP_INFO, GENA, __FILE__, __LINE__,
                         "Subscription Request: Number of Subscriptions already %d\n "
                         "Max Subscriptions allowed: %d\n",
                         service->TotalSubscriptions,
                         handle_info->MaxSubscriptions );

	/* too many subscriptions */
    if( handle_info->MaxSubscriptions != -1 &&
        service->TotalSubscriptions >= handle_info->MaxSubscriptions ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        HandleUnlock(  );
		goto exit_function;
    }
	/* generate new subscription */
    sub = ( subscription * ) malloc( sizeof( subscription ) );
    if( sub == NULL ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        HandleUnlock(  );
		goto exit_function;
    }
    sub->eventKey = 0;
    sub->ToSendEventKey = 0;
    sub->active = 0;
    sub->next = NULL;
    sub->DeliveryURLs.size = 0;
    sub->DeliveryURLs.URLs = NULL;
    sub->DeliveryURLs.parsedURLs = NULL;

	/* check for valid callbacks */
	if (httpmsg_find_hdr( request, HDR_CALLBACK, &callback_hdr) == NULL) {
		error_respond(info, HTTP_PRECONDITION_FAILED, request);
		freeSubscriptionList(sub);
		HandleUnlock();
		goto exit_function;
	}
	return_code = create_url_list(&callback_hdr, &sub->DeliveryURLs);
	if (return_code == 0) {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
        freeSubscriptionList( sub );
        HandleUnlock(  );
		goto exit_function;
    }
    if( return_code == UPNP_E_OUTOF_MEMORY ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        freeSubscriptionList( sub );
        HandleUnlock(  );
		goto exit_function;
    }
	/* set the timeout */
    if( httpmsg_find_hdr( request, HDR_TIMEOUT, &timeout_hdr ) != NULL ) {
        if( matchstr( timeout_hdr.buf, timeout_hdr.length,
                      "%iSecond-%d%0", &time_out ) == PARSE_OK ) {
			/* nothing */
		} else if(memptr_cmp_nocase(&timeout_hdr, "Second-infinite") == 0) {
			/* infinite timeout */
			time_out = -1;
        } else {
			/* default is > 1800 seconds */
			time_out = DEFAULT_TIMEOUT;
        }
    }
	/* replace infinite timeout with max timeout, if possible */
    if( handle_info->MaxSubscriptionTimeOut != -1 ) {
        if( time_out == -1 ||
            time_out > handle_info->MaxSubscriptionTimeOut ) {
            time_out = handle_info->MaxSubscriptionTimeOut;
        }
    }
    if( time_out >= 0 ) {
        gettimeofday(&tv, NULL);
        sub->expireTime = tv.tv_sec + time_out;
    } else {
		/* infinite time */
		sub->expireTime = 0;
    }

	/* generate SID */
    uuid_create( &uid );
    uuid_unpack( &uid, temp_sid );
#if 0 /* NDS */
    sprintf( sub->sid, "uuid:%s", temp_sid );
#else
    snprintf( sub->sid, sizeof(sub->sid), "uuid:%s", temp_sid );
#endif

	/* respond OK */
    if( respond_ok( info, time_out, sub, request ) != UPNP_E_SUCCESS ) {
        freeSubscriptionList( sub );
        HandleUnlock(  );
		goto exit_function;
    }
	/* add to subscription list */
    sub->next = service->subscriptionList;
    service->subscriptionList = sub;
    service->TotalSubscriptions++;

    /* finally generate callback for init table dump */
    request_struct.ServiceId = (char *) service->serviceId;
    request_struct.UDN = (char *) service->UDN;
    strncpy( ( char * )request_struct.Sid, sub->sid, sizeof(Upnp_SID) - 1 );

	/* copy callback */
    callback_fun = handle_info->Callback;
    cookie = handle_info->Cookie;

    HandleUnlock(  );

    /* NDS CQ1182993 START */
    /* Wait up to 200ms for the remote client to close the socket, before
     * proceeding with the notification. This should ensure that the client has
     * received the HTTP OK message that contains the subscription ID, before we
     * use that ID to send the first update */
    if (sock_await_close(info, 0, 200000) < 0)
    {
    	UpnpPrintf( UPNP_WARN, GENA, __FILE__, __LINE__,
    			"Subscription request socket not closed after 200ms, proceeding "
    			"with update.");
    }
    /* NDS CQ1182993 END */

	/* make call back with request struct */
	/* in the future should find a way of mainting that the handle */
	/* is not unregistered in the middle of a callback */
	callback_fun(UPNP_EVENT_SUBSCRIPTION_REQUEST, &request_struct, cookie);

exit_function:
	return;
}


void gena_process_subscription_renewal_request(
	SOCKINFO *info,
	http_message_t *request)
{
    Upnp_SID sid;
    subscription *sub;
    int time_out = 1801;
    service_info *service;
    struct Handle_Info *handle_info;
    UpnpDevice_Handle device_handle = 0;
    memptr temp_hdr;
    membuffer event_url_path;
    struct timeval tv;
    memptr timeout_hdr;
    int flag = 0;

    /* NDS: CQ232060 (UPNP_F46.5.REL): start */
#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_FN_ENTRY("gena_process_subscription_renewal_request");
#endif
    /* NDS: CQ232060 (UPNP_F46.5.REL): end */

    /* if a CALLBACK or NT header is present, then it is an error */
    if( httpmsg_find_hdr( request, HDR_CALLBACK, NULL ) != NULL ||
        httpmsg_find_hdr( request, HDR_NT, NULL ) != NULL ) {
        error_respond( info, HTTP_BAD_REQUEST, request );
        return;
    }
    /* get SID */
    if( httpmsg_find_hdr( request, HDR_SID, &temp_hdr ) == NULL ||
        temp_hdr.length > SID_SIZE ) {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
        return;
    }
    memcpy( sid, temp_hdr.buf, temp_hdr.length );
    sid[temp_hdr.length] = '\0';

    /* lookup service by eventURL */
    membuffer_init( &event_url_path );
    if( membuffer_append( &event_url_path, request->uri.pathquery.buff,
                          request->uri.pathquery.size ) != 0 ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        return;
    }

    HandleWriteLock(  );

    /* NDS: WP1706: start */

    /* retrieves the concerned device */
    while ( (flag == 0) && (++device_handle < NUM_HANDLE) )
    {

        if( GetHandleInfo( device_handle, &handle_info ) == HND_DEVICE )
        {
        	/* retrieve service IDs */
        	service = FindServiceEventURLPath( &handle_info->ServiceTable, event_url_path.buf );
        	/* retrieve Subscription ID */
        	if((service != NULL) && (service->active != 0))
        	{
				sub = GetSubscriptionSID( sid, service );
				if( sub != NULL )
				{
					flag = 1;
				}
        	}
        }

    }

    membuffer_destroy( &event_url_path );

    /* did not found the device or service */
    if ( flag == 0 )
    {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
        HandleUnlock(  );
        return;
    }

    /* NDS: WP1706: end */

    UpnpPrintf( UPNP_INFO, GENA, __FILE__, __LINE__,
                         "Renew request: Number of subscriptions already: %d\n "
                         "Max Subscriptions allowed:%d\n",
                         service->TotalSubscriptions,
                         handle_info->MaxSubscriptions );
    /* too many subscriptions */
        if( handle_info->MaxSubscriptions != -1 &&
            service->TotalSubscriptions > handle_info->MaxSubscriptions ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        RemoveSubscriptionSID( sub->sid, service );
        HandleUnlock(  );
        return;
    }
    /* set the timeout */
    if( httpmsg_find_hdr( request, HDR_TIMEOUT, &timeout_hdr ) != NULL ) {
        if( matchstr( timeout_hdr.buf, timeout_hdr.length,
                      "%iSecond-%d%0", &time_out ) == PARSE_OK ) {

            /*nothing */

        } else if( memptr_cmp_nocase( &timeout_hdr, "Second-infinite" ) ==
                   0 ) {

            time_out = -1;      /* inifinite timeout */

        } else {
            time_out = DEFAULT_TIMEOUT; /* default is > 1800 seconds */

        }
    }

    /* replace infinite timeout with max timeout, if possible */
    if( handle_info->MaxSubscriptionTimeOut != -1 ) {
        if( time_out == -1 ||
            time_out > handle_info->MaxSubscriptionTimeOut ) {
            time_out = handle_info->MaxSubscriptionTimeOut;
        }
    }

    if( time_out == -1 ) {
        sub->expireTime = 0;
    } else {
        gettimeofday(&tv, NULL);
        sub->expireTime = tv.tv_sec + time_out;
    }

    if( respond_ok( info, time_out, sub, request ) != UPNP_E_SUCCESS ) {
        RemoveSubscriptionSID( sub->sid, service );
    }

    HandleUnlock(  );

    /* NDS: CQ232060 (UPNP_F46.5.REL): start */
#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- gena_process_subscription_renewal_request"));
#endif
    /* NDS: CQ232060 (UPNP_F46.5.REL): end */

}


void gena_process_unsubscribe_request(
	SOCKINFO *info,
	http_message_t *request)
{
    Upnp_SID sid;
    service_info *service = NULL;
    struct Handle_Info *handle_info = NULL;
    UpnpDevice_Handle device_handle = 0;
    subscription *sub = NULL;

    memptr temp_hdr;
    membuffer event_url_path;
    int flag = 0;

    /* NDS: CQ232060 (UPNP_F46.5.REL): start */
#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_FN_ENTRY("gena_process_unsubscribe_request");
#endif
    /* NDS: CQ232060 (UPNP_F46.5.REL): end */

    /* if a CALLBACK or NT header is present, then it is an error */
    if( httpmsg_find_hdr( request, HDR_CALLBACK, NULL ) != NULL ||
        httpmsg_find_hdr( request, HDR_NT, NULL ) != NULL ) {
        error_respond( info, HTTP_BAD_REQUEST, request );
        return;
    }
    /* get SID */
    if( httpmsg_find_hdr( request, HDR_SID, &temp_hdr ) == NULL ||
        temp_hdr.length > SID_SIZE ) {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
        return;
    }
    memcpy( sid, temp_hdr.buf, temp_hdr.length );
    sid[temp_hdr.length] = '\0';

    /* lookup service by eventURL */
    membuffer_init( &event_url_path );
    if( membuffer_append( &event_url_path, request->uri.pathquery.buff,
                          request->uri.pathquery.size ) != 0 ) {
        error_respond( info, HTTP_INTERNAL_SERVER_ERROR, request );
        return;
    }

    HandleWriteLock(  );

    /* NDS: WP1706: start */

    /* retrieves the concerned device */
    while ( (flag == 0) && (++device_handle < NUM_HANDLE) )
    {

        if( GetHandleInfo( device_handle, &handle_info ) == HND_DEVICE )
        {
        	/* retrieve service IDs */
        	service = FindServiceEventURLPath( &handle_info->ServiceTable, event_url_path.buf );
        	/* retrieve Subscription ID */
        	if( (service != NULL) && (service->active != 0))
        	{
            	sub = GetSubscriptionSID( sid, service );
            	if( sub != NULL )
            	{
            		flag = 1;
            	}
        	}
        }
    }

    /* NDS: WP1706: end */

    membuffer_destroy( &event_url_path );

    /* did not found the device or service */
    if ( flag == 0 )
    {
        error_respond( info, HTTP_PRECONDITION_FAILED, request );
        HandleUnlock(  );
        return;
    }

    RemoveSubscriptionSID( sid, service );
    error_respond(info, HTTP_OK, request);    /* success */

    HandleUnlock(  );

    /* NDS: CQ232060 (UPNP_F46.5.REL): start */
#ifdef _DEBUG_LOG_FULL
    UPNP_LOG_RETURN(("<- gena_process_unsubscribe_request"));
#endif
    /* NDS: CQ232060 (UPNP_F46.5.REL): end */
}


static int unless_gena_device(){
	/* do nothing just to compile under stbs */
	int i=0;
	return i;
}

static void NDS_CleanGenaNotifyStructs( int *ref_count, DOMString propertySet, char *headers, char *servId, char *UDN, notify_thread_struct *thread_struct )
{

	if(thread_struct != NULL)
	{
		free(thread_struct);
	}
	if(headers != NULL)
	{
		free( headers );
	}
	if( propertySet != NULL)
	{
		SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) propertySet, g_UPNP_context );
	}
	if( servId != NULL)
	{
		free( servId );
	}
	if( UDN != NULL)
	{
		free( UDN );
	}
	if( ref_count != NULL)
	{
		free( ref_count );
	}

}


#endif /* INCLUDE_DEVICE_APIS */
#endif /* EXCLUDE_GENA */


