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

#include "config.h"
#ifdef INCLUDE_CLIENT_APIS
#if EXCLUDE_SOAP == 0

#include <assert.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

#include "upnpapi.h"
#include "miniserver.h"
#include "membuffer.h"
#include "httpparser.h"
#include "httpreadwrite.h"
#include "statcodes.h"
#include "parsetools.h"
#include "soaplib.h"
#include "uri.h"
#include "upnp.h"

#include "unixutil.h"

#define SOAP_ACTION_RESP	1
#define SOAP_VAR_RESP		2
/*#define SOAP_ERROR_RESP       3*/
#define SOAP_ACTION_RESP_ERROR  3
#define SOAP_VAR_RESP_ERROR   4

/*!
 * \brief Compares 'name' and node's name.
*
 * \return 0 if both are equal; 1 if not equal, and UPNP_E_OUTOF_MEMORY.
 */
static int dom_cmp_name(
	/* [in] lookup name. */
	const char *name,
	/* [in] xml node. */
	SYSTEMUTIL_XML_Node_t node)
{
    const DOMString node_name = NULL;
	memptr nameptr;
	memptr dummy;
    int ret_code;

    assert( name );
    assert( node );

    node_name = SYSTEMUTIL_XML_Node_getNodeName( node );
    if( node_name == NULL )
        return UPNP_E_OUTOF_MEMORY;
	if (strcmp(name, node_name) == 0)
        ret_code = 0;
	else if (matchstr((char *)node_name, strlen(node_name),
                         "%s:%s%0", &dummy, &nameptr ) == PARSE_OK &&
		 strcmp(nameptr.buf, name) == 0)
        ret_code = 0;
	else
		/* names are not the same */
		ret_code = 1;

    return ret_code;
}

/*!
 * \brief Goes thru each child of 'start_node' looking for a node having
 * the name 'node_name'.
*
 * \return UPNP_E_SUCCESS if successful else returns appropriate error.
 */
static int dom_find_node( 
	       /* [in] name of the node. */
	const char *node_name,
 	       /* [in] complete xml node. */
               IN SYSTEMUTIL_XML_Node_t start_node,
 	       /* [out] matched node. */
               OUT SYSTEMUTIL_XML_Node_t * matching_node )
{
    SYSTEMUTIL_XML_Node_t node;

	/* invalid args */
	if (!node_name || !start_node)
        return UPNP_E_NOT_FOUND;

    node = SYSTEMUTIL_XML_Node_getFirstChild( start_node );
    while( node != NULL ) {
		/* match name */
        if( dom_cmp_name( node_name, node ) == 0 ) {
            *matching_node = node;
            return UPNP_E_SUCCESS;
        }
        // free and next node
        node = SYSTEMUTIL_XML_Node_getNextSibling( node ); // next node
    }

    return UPNP_E_NOT_FOUND;
}

/****************************************************************************
*	Function :	dom_find_deep_node
*
*	Parameters :
*			IN char* names[] : array of names
*			IN int num_names :	size of array
*			IN SYSTEMUTIL_XML_Node_t start_node : Node from where it should should be
*										searched	
*			OUT SYSTEMUTIL_XML_Node_t * matching_node : Node that matches the last name
*											of the array
*
*	Description :	This function searches for the node specifed by the last 
*		name in the 'name' array.
*
*	Return : int
*		return UPNP_E_SUCCESS if successful else returns appropriate error
*	Note :
****************************************************************************/
static int
dom_find_deep_node( IN const char *names[],
                    IN int num_names,
                    IN SYSTEMUTIL_XML_Node_t  start_node,
                    OUT SYSTEMUTIL_XML_Node_t * matching_node )
{
    int i;
    SYSTEMUTIL_XML_Node_t node;
    SYSTEMUTIL_XML_Node_t match_node;

    assert( num_names > 0 );

    node = start_node;
    if( dom_cmp_name( names[0], start_node ) == 0 ) {
        if( num_names == 1 ) {
            *matching_node = start_node;
            return UPNP_E_SUCCESS;
        }
    }

    for( i = 1; i < num_names; i++ ) {
        if( dom_find_node( names[i], node, &match_node ) != UPNP_E_SUCCESS ) {
            return UPNP_E_NOT_FOUND;
        }

        if( i == num_names - 1 ) {
            *matching_node = match_node;
            return UPNP_E_SUCCESS;
        }

        node = match_node;      // try again
    }

    return UPNP_E_NOT_FOUND;    // this line not reached
}

/****************************************************************************
*	Function :	get_node_value
*
*	Parameters :
*			IN SYSTEMUTIL_XML_Node_t node : input node
*
*	Description :	This function returns the value of the text node
*
*	Return : DOMString
*		string containing the node value
*
*	Note :The given node must have a text node as its first child
****************************************************************************/
static const DOMString
get_node_value( IN SYSTEMUTIL_XML_Node_t node )
{
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const DOMString text_value = NULL;

    text_node = SYSTEMUTIL_XML_Node_getFirstChild( node );
    if( text_node == NULL ) {
        return NULL;
    }

    text_value = SYSTEMUTIL_XML_Node_getNodeValue( text_node );
    return text_value;
}

/****************************************************************************
*	Function :	get_host_and_path
*
*	Parameters :
*			IN char *ctrl_url :	URL 
*			OUT memptr *host :	host string
*			OUT memptr *path :	path string
*			OUT uri_type* url :	URL type
*
*	Description :	This function retrives the host and path from the 
*		control URL
*
*	Return : int
*		returns 0 on sucess; -1 on error
*
*	Note :
****************************************************************************/
static UPNP_INLINE int
get_host_and_path( IN char *ctrl_url,
                   OUT const memptr *host,
                   OUT const memptr *path,
                   OUT uri_type * url )
{
    if( parse_uri( ctrl_url, strlen( ctrl_url ), url ) != HTTP_SUCCESS ) {
        return -1;
    }
    // This is done to ensure that the buffer is kept const
    ((memptr *)host)->buf = (char *)url->hostport.text.buff;
    ((memptr *)host)->length = url->hostport.text.size;

    ((memptr *)path)->buf = (char *)url->pathquery.buff;
    ((memptr *)path)->length = url->pathquery.size;

    return 0;
}

/****************************************************************************
*	Function :	get_action_name
*
*	Parameters :
*			IN char* action :	string containing action name
*			OUT memptr* name : name of the action	
*
*	Description :	This functions retirves the action name in the buffer
*
*	Return : int
*		returns 0 on success; -1 on error
*
*	Note :
****************************************************************************/
static UPNP_INLINE int
get_action_name( IN char *action,
                 OUT memptr * name )
{
    memptr dummy;
    int ret_code;

    ret_code =
        matchstr( action, strlen( action ), " <%s:%s", &dummy, name );

    return ret_code == PARSE_OK ? 0 : -1;
}

/****************************************************************************
*	Function :	add_man_header
*
*	Parameters :
*			INOUT membuffer* headers :	HTTP header
*
*	Description :	This function adds "MAN" field in the HTTP header
*
*	Return : int
*		returns 0 on success; UPNP_E_OUTOFMEMORY on error
*
*	Note :
****************************************************************************/
static UPNP_INLINE int
add_man_header( INOUT membuffer * headers )
{
	size_t n;
    char *soap_action_hdr;
	const char *man_hdr =
		"MAN: \"http://schemas.xmlsoap.org/soap/envelope/\"; ns=01\r\n01-";

    // change POST to M-POST
    if( membuffer_insert( headers, "M-", 2, 0 ) != 0 ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    soap_action_hdr = strstr( headers->buf, "SOAPACTION:" );
    assert( soap_action_hdr != NULL );  // can't fail

    // insert MAN header
	n = (size_t)(soap_action_hdr - headers->buf);
    if( membuffer_insert( headers, man_hdr, strlen( man_hdr ), n) != 0 ) {
        return UPNP_E_OUTOF_MEMORY;
    }

    return 0;
}

/****************************************************************************
*	Function :	soap_request_and_response
*
*	Parameters :
*		IN membuffer* request :	request that will be sent to the device
*		IN uri_type* destination_url :	destination address string
*		IN int sec_timeout : timeout in seconds
*		OUT http_parser_t *response :	response from the device
*
*	Description :	This function sends the control point's request to the 
*		device and receives a response from it.
*		Parameter suite changed linked to WP1327: adding timeouts to action functions.
*
*	Return : int
*
*	Note :
****************************************************************************/
static int
soap_request_and_response( IN membuffer * request,
                           IN uri_type * destination_url,
                           IN int sec_timeout,
                           OUT http_parser_t * response )
{
    int ret_code;
    DIAG_DECLARE_FUNCTION("soap_request_and_response");

    ret_code = http_RequestAndResponse( destination_url, request->buf,
                                        request->length,
                                        SOAPMETHOD_POST,
                                        sec_timeout, response );
    if( ret_code != 0 ) {
        httpmsg_destroy( &response->msg );
        return ret_code;
    }
    // method-not-allowed error
    if( response->msg.status_code == HTTP_METHOD_NOT_ALLOWED ) {
        ret_code = add_man_header( request );   // change to M-POST msg
        if( ret_code != 0 ) {
            return ret_code;
        }

        httpmsg_destroy( &response->msg );  // about to reuse response

        // try again
        ret_code = http_RequestAndResponse( destination_url, request->buf,
                                            request->length,
                                            HTTPMETHOD_MPOST, sec_timeout,
                                            response );
        if( ret_code != 0 ) {
            httpmsg_destroy( &response->msg );
        }

    }

	UPNP_LOG_FN_EXIT(ret_code);
    return ret_code;
}

/****************************************************************************
*	Function :	get_response_value
*
*	Parameters :
*			IN http_message_t* hmsg :	HTTP response message
*			IN int code :	return code in the HTTP response
*			IN char*name :	name of the action
*			OUT int *upnp_error_code :	UPnP error code
*			OUT SYSTEMUTIL_XML_Node_t * action_value :	SOAP response node
*			OUT DOMString * str_value : state varible value ( in the case of 
*							querry state variable request)	
*
*	Description :	This function handles the response coming back from the 
*		device. This function parses the response and gives back the SOAP 
*		response node.
*
*	Return : int
*		return the type of the SOAP message if successful else returns 
*	appropriate error.
*
*	Note :
****************************************************************************/
static int
get_response_value( IN http_message_t * hmsg,
                    IN int code,
                    IN char *name,
                    OUT int *upnp_error_code,
                    OUT SYSTEMUTIL_XML_Node_t * action_value,
                    OUT DOMString * str_value )
{
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Node_t root_node = NULL;
    SYSTEMUTIL_XML_Node_t error_node = NULL;
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEM_STATUS l_ret;
    const char *temp_str = NULL;
    DOMString error_node_str = NULL;
    int err_code = UPNP_E_BAD_RESPONSE; /* default error */
    int done = FALSE;
    const char *names[5];
    const DOMString nodeValue;

    DIAG_DECLARE_FUNCTION("get_response_value");

    // only 200 and 500 status codes are relevant
    if( ( hmsg->status_code != HTTP_OK &&
          hmsg->status_code != HTTP_INTERNAL_SERVER_ERROR ) ||
        !has_xml_content_type( hmsg ) ) {

        goto error_handler;
    }

    if( SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) hmsg->entity.buf, &doc, g_UPNP_context ) != SYSTEMUTIL_STATUS_OK ) {

        goto error_handler;
    }

    root_node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) doc );
    if( root_node == NULL ) {

        goto error_handler;
    }

    if( code == SOAP_ACTION_RESP ) {
        //
        // try reading soap action response
        //
        assert( action_value != NULL );

        *action_value = NULL;

        names[0] = "Envelope";
        names[1] = "Body";
        names[2] = name;
        if( dom_find_deep_node( names, 3, root_node, &node ) == UPNP_E_SUCCESS )
        {
            /* NDS: WP1996: performance optimisation WP */
        	BufferLock();

        	(void)memset(gSoapRespBufferStruct.buffer, 0, gSoapRespBufferStruct.size);

            l_ret = SYSTEMUTIL_XML_NodetoStringInBuffer((SYSTEMUTIL_XML_Node_t)node,
            		gSoapRespBufferStruct.buffer, gSoapRespBufferStruct.size );

            if( l_ret != SYSTEMUTIL_STATUS_OK )
            {
                err_code = UPNP_E_OUTOF_MEMORY;
            	BufferUnlock();
                goto error_handler;
            }

            l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) gSoapRespBufferStruct.buffer,
							( SYSTEMUTIL_XML_Document_t * ) action_value, g_UPNP_context );
            if( l_ret != SYSTEMUTIL_STATUS_OK )
            {
                err_code = UPNP_E_BAD_RESPONSE;
            	BufferUnlock();
                goto error_handler;
            }
            BufferUnlock();
        	/* NDS: WP1996: end */


            err_code = SOAP_ACTION_RESP;
            done = TRUE;
        }
    } else if( code == SOAP_VAR_RESP ) {
        // try reading var response
        assert( str_value != NULL );
        *str_value = NULL;

        names[0] = "Envelope";
        names[1] = "Body";
        names[2] = "QueryStateVariableResponse";
        names[3] = "return";
        if( dom_find_deep_node( names, 4, root_node, &node )
            == UPNP_E_SUCCESS ) {
            nodeValue = get_node_value( node );
            if( nodeValue == NULL ) {
                goto error_handler;
            }

            *str_value = SYSTEMUTIL_XML_CloneDOMString( nodeValue, g_UPNP_context );
            err_code = SOAP_VAR_RESP;
            done = TRUE;
        }
    }

    if( !done ) {
        // not action or var resp; read error code and description
        *str_value = NULL;

        names[0] = "Envelope";
        names[1] = "Body";
        names[2] = "Fault";
        names[3] = "detail";
        names[4] = "UPnPError";
        if( dom_find_deep_node( names, 5, root_node, &error_node )
            != UPNP_E_SUCCESS ) {
            goto error_handler;
        }

        if( dom_find_node( "errorCode", error_node, &node )
            != UPNP_E_SUCCESS ) {
            goto error_handler;
        }

        temp_str = (char *) get_node_value( node );
        if( temp_str == NULL ) {
            goto error_handler;
        }

        *upnp_error_code = atoi( temp_str );
        if( *upnp_error_code < 400 ) {
            err_code = *upnp_error_code;
            goto error_handler; // bad SOAP error code
        }

        if( code == SOAP_VAR_RESP ) {
            if( dom_find_node( "errorDescription", error_node, &node )
                != UPNP_E_SUCCESS ) {
                goto error_handler;
            }

            nodeValue = get_node_value( node );
            if( nodeValue == NULL ) {
                goto error_handler;
            }
            *str_value = SYSTEMUTIL_XML_CloneDOMString( nodeValue, g_UPNP_context );
            if( *str_value == NULL ) {
                goto error_handler;
            }
            err_code = SOAP_VAR_RESP_ERROR;
        }

        else if( code == SOAP_ACTION_RESP ) {
            error_node_str = SYSTEMUTIL_XML_NodetoString( error_node, g_UPNP_context);
            if( error_node_str == NULL ) {
                err_code = UPNP_E_OUTOF_MEMORY;
                goto error_handler;
            }

            if( SYSTEMUTIL_XML_ParseBuffer( error_node_str,
                                   ( SYSTEMUTIL_XML_Document_t * ) action_value, g_UPNP_context ) !=
                SYSTEMUTIL_STATUS_OK ) {
                err_code = UPNP_E_BAD_RESPONSE;

                goto error_handler;
            }
            err_code = SOAP_ACTION_RESP_ERROR;
        }
    }

  error_handler:

    SYSTEMUTIL_XML_Document_free( doc );
    SYSTEMUTIL_XML_FreeDOMString( error_node_str, g_UPNP_context );

	UPNP_LOG_FN_EXIT(err_code);
    return err_code;
}

/****************************************************************************
*	Function :	SoapSendAction
*
*	Parameters :
*		IN char* action_url :	device contrl URL 
*		IN char *service_type :	device service type
*		IN int sec_timeout : timeout in seconds
*		IN SYSTEMUTIL_XML_Document_t action_node : SOAP action node
*		OUT SYSTEMUTIL_XML_Document_t *response_node :	SOAP response node
*
*	Description :	This function is called by UPnP API to send the SOAP 
*		action request and waits till it gets the response from the device
*		pass the response to the API layer
*
*	Return :	int
*		returns UPNP_E_SUCCESS if successful else returns appropriate error
*	Note :
****************************************************************************/


int
SoapSendAction( IN char *action_url,
                IN char *service_type,
                IN int sec_timeout,
                IN SYSTEMUTIL_XML_Document_t action_node,
                OUT SYSTEMUTIL_XML_Document_t * response_node )
{
    char *action_str = NULL;
    memptr name;
    membuffer request;
    membuffer responsename;
    int err_code;
    int ret_code;
    http_parser_t response;
    uri_type url;
    int upnp_error_code;
    char *upnp_error_str;
    int got_response = FALSE;

    off_t content_length;
    const char *xml_start =
        "<s:Envelope "
        "xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n"
        "<s:Body>";
    const char *xml_end =
        "</s:Body>\r\n"
        "</s:Envelope>\r\n\r\n";
    size_t xml_start_len;
    size_t xml_end_len;
    size_t action_str_len;

    UPNP_LOG_FN_ENTRY("SoapSendAction");

    *response_node = NULL;      // init

    err_code = UPNP_E_OUTOF_MEMORY; // default error

    // init
    membuffer_init( &request );
    membuffer_init( &responsename );

    // print action
    action_str = (char *) SYSTEMUTIL_XML_NodetoString( ( SYSTEMUTIL_XML_Node_t  ) action_node, g_UPNP_context);
    if( action_str == NULL ) {
        goto error_handler;
    }
    // get action name
    if( get_action_name( action_str, &name ) != 0 ) {
        err_code = UPNP_E_INVALID_ACTION;
        goto error_handler;
    }
    // parse url
    if( http_FixStrUrl( action_url, strlen( action_url ), &url ) != 0 ) {
        err_code = UPNP_E_INVALID_URL;
        goto error_handler;
    }

    UpnpPrintf( UPNP_INFO, SOAP, __FILE__, __LINE__,
                         "path=%.*s, hostport=%.*s\n",
                         url.pathquery.size, url.pathquery.buff,
                         url.hostport.text.size,
                         url.hostport.text.buff );

    xml_start_len = strlen( xml_start );
    xml_end_len = strlen( xml_end );
    action_str_len = strlen( action_str );

    // make request msg
    request.size_inc = 50;
    content_length = (off_t) (xml_start_len + action_str_len + xml_end_len);

#ifdef CQ1460797 /* [UPNP CMC]To Support Configurable behaviour for Evolution/Fusion */
    if(gRegisteredProperties.accept_language != NULL)
    {
    	if (http_MakeMessage(
    			&request, 1, 1,
    			"q" "N" "s" "ssc" "sssbsc" "Uc" "b" "b" "b",
    			SOAPMETHOD_POST, &url,
    			content_length,
    			ContentTypeHeader,
    			"ACCEPT-LANGUAGE:", gRegisteredProperties.accept_language,
    			"SOAPACTION: \"", service_type, "#", name.buf, name.length, "\"",
    			xml_start, xml_start_len,
    			action_str, action_str_len,
    			xml_end, xml_end_len ) != 0 ) {
    		goto error_handler;
    	}
    }
    else
    {
#endif /* CQ1460797 */
    	if (http_MakeMessage(
    			&request, 1, 1,
    			"q" "N" "s" "sssbsc" "Uc" "b" "b" "b",
    			SOAPMETHOD_POST, &url,
    			content_length,
    			ContentTypeHeader,
    			"SOAPACTION: \"", service_type, "#", name.buf, name.length, "\"",
    			xml_start, xml_start_len,
    			action_str, action_str_len,
    			xml_end, xml_end_len ) != 0 ) {
    		goto error_handler;
    	}
#ifdef CQ1460797 /* [UPNP CMC]To Support Configurable behaviour for Evolution/Fusion */
    }
#endif /* CQ1460797 */

    ret_code = soap_request_and_response( &request, &url, sec_timeout, &response );
    got_response = TRUE;
    if( ret_code != UPNP_E_SUCCESS ) {
        err_code = ret_code;
        goto error_handler;
    }

    if( membuffer_append( &responsename, name.buf, name.length ) != 0 ||
        membuffer_append_str( &responsename, "Response" ) != 0 ) {
        goto error_handler;
    }
    // get action node from the response
    ret_code = get_response_value( &response.msg, SOAP_ACTION_RESP,
                                   responsename.buf, &upnp_error_code,
                                   ( SYSTEMUTIL_XML_Node_t * ) response_node,
                                   (uint8_t **) &upnp_error_str );

    if( ret_code == SOAP_ACTION_RESP ) {
        err_code = UPNP_E_SUCCESS;
    } else if( ret_code == SOAP_ACTION_RESP_ERROR ) {
        err_code = upnp_error_code;
    } else {
        err_code = ret_code;
    }

error_handler:
    SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) action_str, g_UPNP_context );
    membuffer_destroy( &request );
    membuffer_destroy( &responsename );
    if( got_response ) {
        httpmsg_destroy( &response.msg );
    }

    UPNP_LOG_FN_EXIT(err_code);
    return err_code;
}

/****************************************************************************
*	Function :	SoapSendActionEx
*
*	Parameters :
*		IN char* action_url :	device contrl URL 
*		IN char *service_type :	device service type
*		IN int sec_timeout : timeout in seconds
		IN SYSTEMUTIL_XML_Document_t Header: Soap header
*		IN SYSTEMUTIL_XML_Document_t action_node : SOAP action node ( SOAP body)
*		OUT SYSTEMUTIL_XML_Document_t *response_node :	SOAP response node
*
*	Description :	This function is called by UPnP API to send the SOAP 
*		action request and waits till it gets the response from the device
*		pass the response to the API layer. This action is similar to the 
*		the SoapSendAction with only difference that it allows users to 
*		pass the SOAP header along the SOAP body ( soap action request)
*
*	Return :	int
*		returns UPNP_E_SUCCESS if successful else returns appropriate error
*	Note :
****************************************************************************/
int
SoapSendActionEx( IN char *action_url,
                  IN char *service_type,
                  IN int sec_timeout,
                  IN SYSTEMUTIL_XML_Document_t header,
                  IN SYSTEMUTIL_XML_Document_t action_node,
                  OUT SYSTEMUTIL_XML_Document_t * response_node )
{
    char *xml_header_str = NULL;
    char *action_str = NULL;
    memptr name;
    membuffer request;
    membuffer responsename;
    int err_code = UPNP_E_OUTOF_MEMORY; // default error
    int ret_code;
    http_parser_t response;
    uri_type url;
    int upnp_error_code;
    char *upnp_error_str;
    int got_response = FALSE;

    const char *xml_start =
        "<s:Envelope "
        "xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n";
    const char *xml_header_start =
        "<s:Header>\r\n";
    const char *xml_header_end =
        "</s:Header>\r\n";
    const char *xml_body_start =
        "<s:Body>";
    const char *xml_end =
        "</s:Body>\r\n"
        "</s:Envelope>\r\n";
    size_t xml_start_len;
    size_t xml_header_start_len;
    size_t xml_header_str_len;
    size_t xml_header_end_len;
    size_t xml_body_start_len;
    size_t action_str_len;
    size_t xml_end_len;
    off_t content_length;

    UPNP_LOG_FN_ENTRY("SoapSendActionEx");

    *response_node = NULL;      // init

    // init
    membuffer_init( &request );
    membuffer_init( &responsename );

    // header string
    xml_header_str = (char *) SYSTEMUTIL_XML_NodetoString( ( SYSTEMUTIL_XML_Node_t  ) header, g_UPNP_context);
    if( xml_header_str == NULL ) {
        goto error_handler;
    }
    // print action
    action_str = (char *) SYSTEMUTIL_XML_NodetoString( ( SYSTEMUTIL_XML_Node_t  ) action_node, g_UPNP_context);
    if( action_str == NULL ) {
        goto error_handler;
    }
    // get action name
    if( get_action_name( action_str, &name ) != 0 ) {
        err_code = UPNP_E_INVALID_ACTION;
        goto error_handler;
    }
    // parse url
    if( http_FixStrUrl( action_url, strlen( action_url ), &url ) != 0 ) {
        err_code = UPNP_E_INVALID_URL;
        goto error_handler;
    }

    UpnpPrintf( UPNP_INFO, SOAP, __FILE__, __LINE__,
                         "path=%.*s, hostport=%.*s\n",
                         url.pathquery.size, url.pathquery.buff,
                         url.hostport.text.size,
                         url.hostport.text.buff );

    xml_start_len = strlen( xml_start );
    xml_body_start_len = strlen( xml_body_start );
    xml_end_len = strlen( xml_end );
    action_str_len = strlen( action_str );

    xml_header_start_len = strlen( xml_header_start );
    xml_header_end_len = strlen( xml_header_end );
    xml_header_str_len = strlen( xml_header_str );

    // make request msg
    request.size_inc = 50;
    content_length = (off_t) (xml_start_len + xml_header_start_len + 
        xml_header_str_len + xml_header_end_len +
        xml_body_start_len + action_str_len + xml_end_len);

#ifdef CQ1460797 /* [UPNP CMC]To Support Configurable behaviour for Evolution/Fusion */
    if(gRegisteredProperties.accept_language != NULL)
    {
    	if (http_MakeMessage(
    			&request, 1, 1,
    			"q" "N" "s" "ssc" "sssbsc" "Uc" "b" "b" "b" "b" "b" "b" "b",
    			SOAPMETHOD_POST, &url,
    			content_length,
    			ContentTypeHeader,
    			"ACCEPT-LANGUAGE:", gRegisteredProperties.accept_language,
    			"SOAPACTION: \"", service_type, "#", name.buf, name.length, "\"",
    			xml_start, xml_start_len,
    			xml_header_start, xml_header_start_len,
    			xml_header_str, xml_header_str_len,
    			xml_header_end, xml_header_end_len,
    			xml_body_start, xml_body_start_len,
    			action_str, action_str_len,
    			xml_end, xml_end_len ) != 0 ) {
    		goto error_handler;
    	}
    }
    else
    {
#endif /* CQ1460797 */
    	if (http_MakeMessage(
    			&request, 1, 1,
    			"q" "N" "s" "sssbsc" "Uc" "b" "b" "b" "b" "b" "b" "b",
    			SOAPMETHOD_POST, &url,
    			content_length,
    			ContentTypeHeader,
    			"SOAPACTION: \"", service_type, "#", name.buf, name.length, "\"",
    			xml_start, xml_start_len,
    			xml_header_start, xml_header_start_len,
    			xml_header_str, xml_header_str_len,
    			xml_header_end, xml_header_end_len,
    			xml_body_start, xml_body_start_len,
    			action_str, action_str_len,
    			xml_end, xml_end_len ) != 0 ) {
    		goto error_handler;
    	}
#ifdef CQ1460797 /* [UPNP CMC]To Support Configurable behaviour for Evolution/Fusion */
    }
#endif /* CQ1460797 */

    ret_code = soap_request_and_response( &request, &url, sec_timeout, &response );
    got_response = TRUE;
    if( ret_code != UPNP_E_SUCCESS ) {
        err_code = ret_code;
        goto error_handler;
    }

    if( membuffer_append( &responsename, name.buf, name.length ) != 0 ||
        membuffer_append_str( &responsename, "Response" ) != 0 ) {
        goto error_handler;
    }
    // get action node from the response
    ret_code = get_response_value( &response.msg, SOAP_ACTION_RESP,
                                   responsename.buf, &upnp_error_code,
                                   ( SYSTEMUTIL_XML_Node_t * ) response_node,
                                   (uint8_t **) &upnp_error_str );

    if( ret_code == SOAP_ACTION_RESP ) {
        err_code = UPNP_E_SUCCESS;
    } else if( ret_code == SOAP_ACTION_RESP_ERROR ) {
        err_code = upnp_error_code;
    } else {
        err_code = ret_code;
    }

error_handler:

    SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) action_str, g_UPNP_context );
    SYSTEMUTIL_XML_FreeDOMString( (uint8_t *) xml_header_str, g_UPNP_context );
    membuffer_destroy( &request );
    membuffer_destroy( &responsename );
    if( got_response ) {
        httpmsg_destroy( &response.msg );
    }

    UPNP_LOG_FN_EXIT(err_code);
    return err_code;
}

/****************************************************************************
*	Function :	SoapGetServiceVarStatus
*
*	Parameters :
*			IN  char * action_url :	Address to send this variable 
*									query message.
*			IN  char *var_name : Name of the variable.
*			OUT char **var_value :	Output value.
*
*	Description :	This function creates a status variable query message 
*		send it to the specified URL. It also collect the response.
*
*	Return :	int
*
*	Note :
****************************************************************************/
int
SoapGetServiceVarStatus( IN char *action_url,
                         IN DOMString var_name,
                         OUT DOMString *var_value )
{
    const memptr host;                /* value for HOST header */
    const memptr path;                /* ctrl path in first line in msg */
    uri_type url;
    membuffer request;
    int ret_code;
    http_parser_t response;
    int upnp_error_code;
    off_t content_length;
    const char *xml_start =
        "<s:Envelope "
        "xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n"
        "<s:Body>\r\n"
        "<u:QueryStateVariable xmlns:u=\"urn:schemas-upnp-org:control-1-0\">\r\n"
        "<u:varName>";
    const char *xml_end =
        "</u:varName>\r\n"
        "</u:QueryStateVariable>\r\n"
        "</s:Body>\r\n"
        "</s:Envelope>\r\n";

    *var_value = NULL;          /* return NULL in case of an error */
    membuffer_init( &request );
    /* get host hdr and url path */
    if( get_host_and_path( action_url, &host, &path, &url ) == -1 ) {
        return UPNP_E_INVALID_URL;
    }
    /* make headers */
    request.size_inc = 50;
    content_length = (off_t)strlen( xml_start ) + strlen( (char *) var_name ) + strlen( xml_end );
    if (http_MakeMessage(
	&request, 1, 1,
	"Q" "sbc" "N" "s" "sc" "Uc" "sss", /* NDS WP1784 (CQ1316586) */
	SOAPMETHOD_POST, path.buf, path.length,
	"HOST: ", host.buf, host.length,
	content_length,
	ContentTypeHeader,
	"SOAPACTION: \"urn:schemas-upnp-org:control-1-0#QueryStateVariable\"",
	xml_start, var_name, xml_end ) != 0 ) {
        return UPNP_E_OUTOF_MEMORY;
    }
    /* send msg and get reply */
    ret_code = soap_request_and_response( &request, &url, UPNP_TIMEOUT, &response );
    membuffer_destroy( &request );
    if( ret_code != UPNP_E_SUCCESS ) {
        return ret_code;
    }
    /* get variable value from the response */
    ret_code = get_response_value( &response.msg, SOAP_VAR_RESP, NULL,
                                   &upnp_error_code, NULL, var_value );
    httpmsg_destroy( &response.msg );
    if( ret_code == SOAP_VAR_RESP ) {
        return UPNP_E_SUCCESS;
    } else if( ret_code == SOAP_VAR_RESP_ERROR ) {
        return upnp_error_code;
    } else {
        return ret_code;
    }
}

#endif // EXCLUDE_SOAP
#endif // INCLUDE_CLIENT_APIS

static int unless_soap_ctrlpt(){
	/* do nothing just to compile under stbs */
	int i=0;
	return i;
}

