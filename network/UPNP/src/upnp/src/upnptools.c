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


#include "config.h"
#include "upnp_logs.h"

#if EXCLUDE_DOM == 0


#include "upnp.h"
#include "upnptools.h"


#include "uri.h"


#include <stdarg.h>
#include <stdio.h>


/*! Maximum action header buffer length. */
#define HEADER_LENGTH 2000


/*!
 * \brief Structure to maintain a error code and string associated with the
 * error code.
 */
struct ErrorString {
	/*! Error code. */
	int rc;
	/*! Error description. */
	const char *rcError;
};


/*!
 * \brief Array of error structures.
 */
struct ErrorString ErrorMessages[] = {
{UPNP_E_SUCCESS, "UPNP_E_SUCCESS"},
{UPNP_E_INVALID_HANDLE, "UPNP_E_INVALID_HANDLE"},
{UPNP_E_INVALID_PARAM, "UPNP_E_INVALID_PARAM"},
{UPNP_E_OUTOF_HANDLE, "UPNP_E_OUTOF_HANDLE"},
{UPNP_E_OUTOF_CONTEXT, "UPNP_E_OUTOF_CONTEXT"},
{UPNP_E_OUTOF_MEMORY, "UPNP_E_OUTOF_MEMORY"},
{UPNP_E_INIT, "UPNP_E_INIT"},
{UPNP_E_BUFFER_TOO_SMALL, "UPNP_E_BUFFER_TOO_SMALL"},
{UPNP_E_INVALID_DESC, "UPNP_E_INVALID_DESC"},
{UPNP_E_INVALID_URL, "UPNP_E_INVALID_URL"},
{UPNP_E_INVALID_SID, "UPNP_E_INVALID_SID"},
{UPNP_E_INVALID_DEVICE, "UPNP_E_INVALID_DEVICE"},
{UPNP_E_INVALID_SERVICE, "UPNP_E_INVALID_SERVICE"},
{UPNP_E_BAD_RESPONSE, "UPNP_E_BAD_RESPONSE"},
{UPNP_E_BAD_REQUEST, "UPNP_E_BAD_REQUEST"},
{UPNP_E_INVALID_ACTION, "UPNP_E_INVALID_ACTION"},
{UPNP_E_FINISH, "UPNP_E_FINISH"},
{UPNP_E_INIT_FAILED, "UPNP_E_INIT_FAILED"},
{UPNP_E_URL_TOO_BIG, "UPNP_E_URL_TOO_BIG"},
{UPNP_E_BAD_HTTPMSG, "UPNP_E_BAD_HTTPMSG"},
{UPNP_E_ALREADY_REGISTERED, "UPNP_E_ALREADY_REGISTERED"},
{UPNP_E_INVALID_INTERFACE, "UPNP_E_INVALID_INTERFACE"},
{UPNP_E_NETWORK_ERROR, "UPNP_E_NETWORK_ERROR"},
{UPNP_E_SOCKET_WRITE, "UPNP_E_SOCKET_WRITE"},
{UPNP_E_SOCKET_READ, "UPNP_E_SOCKET_READ"},
{UPNP_E_SOCKET_BIND, "UPNP_E_SOCKET_BIND"},
{UPNP_E_SOCKET_CONNECT, "UPNP_E_SOCKET_CONNECT"},
{UPNP_E_OUTOF_SOCKET, "UPNP_E_OUTOF_SOCKET"},
{UPNP_E_LISTEN, "UPNP_E_LISTEN"},
{UPNP_E_TIMEDOUT, "UPNP_E_TIMEDOUT"},
{UPNP_E_SOCKET_ERROR, "UPNP_E_SOCKET_ERROR"},
{UPNP_E_FILE_WRITE_ERROR, "UPNP_E_FILE_WRITE_ERROR"},
{UPNP_E_CANCELED, "UPNP_E_CANCELED"},
{UPNP_E_EVENT_PROTOCOL, "UPNP_E_EVENT_PROTOCOL"},
{UPNP_E_SUBSCRIBE_UNACCEPTED, "UPNP_E_SUBSCRIBE_UNACCEPTED"},
{UPNP_E_UNSUBSCRIBE_UNACCEPTED, "UPNP_E_UNSUBSCRIBE_UNACCEPTED"},
{UPNP_E_NOTIFY_UNACCEPTED, "UPNP_E_NOTIFY_UNACCEPTED"},
{UPNP_E_INVALID_ARGUMENT, "UPNP_E_INVALID_ARGUMENT"},
{UPNP_E_FILE_NOT_FOUND, "UPNP_E_FILE_NOT_FOUND"},
{UPNP_E_FILE_READ_ERROR, "UPNP_E_FILE_READ_ERROR"},
{UPNP_E_EXT_NOT_XML, "UPNP_E_EXT_NOT_XML"},
{UPNP_E_NO_WEB_SERVER, "UPNP_E_NO_WEB_SERVER"},
{UPNP_E_OUTOF_BOUNDS, "UPNP_E_OUTOF_BOUNDS"},
{UPNP_E_NOT_FOUND, "UPNP_E_NOT_FOUND"},
{UPNP_E_INTERNAL_ERROR, "UPNP_E_INTERNAL_ERROR"},
};

const char *UpnpGetErrorMessage(int rc)
{
    size_t i;

    UPNP_LOG_FN_ENTRY("UpnpGetErrorMessage");
    UPNP_LOG_PARAMS(("rc = %d",rc));

    for( i = 0; i < sizeof( ErrorMessages ) / sizeof( ErrorMessages[0] ); ++i ) {
		if (rc == ErrorMessages[i].rc) {
            return ErrorMessages[i].rcError;
		}
    }

	return "Unknown error code";
}

/*!
 * \todo There is some unnecessary allocation and deallocation going on here
 * because of the way resolve_rel_url() was originally written and used. In the
 * future it would be nice to clean this up.
 */
int UpnpResolveURL(
	const char *BaseURL,
	const char *RelURL,
	char *AbsURL)
{
    int ret = UPNP_E_SUCCESS;
    char *tempRel = NULL;

    UPNP_LOG_FN_ENTRY("UpnpResolveURL");

	if (!RelURL) {
		ret = UPNP_E_INVALID_PARAM;
		goto ExitFunction;
	}
	UPNP_LOG_PARAMS(("BaseURL = %x",BaseURL));
	UPNP_LOG_PARAMS(("RelURL = %s",RelURL));
    tempRel = resolve_rel_url((char*) BaseURL, (char*) RelURL );
    if( tempRel ) {
        strcpy( AbsURL, tempRel );
        free( tempRel );
	} else
        ret = UPNP_E_INVALID_URL;

ExitFunction:
	return ret;
}


int UpnpResolveURL2(
	const char *BaseURL,
	const char *RelURL,
	char **AbsURL)
{
	int ret = UPNP_E_SUCCESS;

	if (!RelURL) {
		ret = UPNP_E_INVALID_PARAM;
		goto ExitFunction;
	}
	*AbsURL = resolve_rel_url((char *)BaseURL, (char *)RelURL);
	if (!*AbsURL)
		ret = UPNP_E_INVALID_URL;

ExitFunction:
	return UPNP_E_SUCCESS;
}


/*!
 * \brief Adds the argument in the action request or response.
*																	
* This function creates the action request or response if it is a first
 * argument, otherwise it will add the argument in the document.
*
 * \returns UPNP_E_SUCCESS if successful, otherwise the appropriate error.
 */
static int addToAction(
	/*! [in] flag to tell if the ActionDoc is for response or request. */
	int response,
	/*! [in,out] Request or response document. */
	SYSTEMUTIL_XML_Document_t *ActionDoc,
	/*! [in] Name of the action request or response. */
	const char *ActionName,
	/*! [in] Service type. */
	const char *ServType,
	/*! [in] Name of the argument. */
	const char *ArgName,
	/*! [in] Value of the argument. */
	const char *ArgValue)
{
    char *ActBuff = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Element_t Ele = NULL;
    SYSTEMUTIL_XML_Node_t Txt = NULL;
    SYSTEM_STATUS l_ret;

    if( ActionName == NULL || ServType == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

    if( *ActionDoc == NULL ) {
        ActBuff = ( char * )malloc( HEADER_LENGTH );
        if( ActBuff == NULL ) {
            return UPNP_E_OUTOF_MEMORY;
        }

        if( response ) {
            sprintf( ActBuff,
                "<u:%sResponse xmlns:u=\"%s\">\r\n</u:%sResponse>",
                ActionName, ServType, ActionName );
        } else {
            sprintf( ActBuff,
                "<u:%s xmlns:u=\"%s\">\r\n</u:%s>",
                ActionName, ServType, ActionName );
        }

        l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) ActBuff, ActionDoc, g_UPNP_context );
        free( ActBuff );
        if( l_ret != SYSTEMUTIL_STATUS_OK ) {
            if( l_ret == SYSTEMUTIL_STATUS_NO_MEMORY ) {
                return UPNP_E_OUTOF_MEMORY;
            } else {
                return UPNP_E_INVALID_DESC;
            }
        }
    }

    if( ArgName != NULL /*&& ArgValue != NULL */  ) {
        node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) * ActionDoc );
        (void)SYSTEMUTIL_XML_Document_createElement( *ActionDoc, (uint8_t *) ArgName, &Ele );
        if( ArgValue ) {
            (void)SYSTEMUTIL_XML_Document_createTextNode( *ActionDoc, (uint8_t *) ArgValue, &Txt );
            (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele, Txt );
        }

        (void)SYSTEMUTIL_XML_Node_appendChild( node, ( SYSTEMUTIL_XML_Node_t  ) Ele );
    }

    return UPNP_E_SUCCESS;
}


/*!
 * \brief Creates the action request or response from the argument list.
 *
 * \return Action request or response document if successful, otherwise
 * 	returns NULL
 */
static SYSTEMUTIL_XML_Document_t makeAction(
	/*! [in] flag to tell if the ActionDoc is for response or request. */
	int response,
	/*! [in] Name of the action request or response. */
	const char *ActionName,
	/*! [in] Service type. */
	const char *ServType,
	/*! [in] Number of arguments in the action request or response. */
	int NumArg,
	/*! [in] pointer to the first argument. */
	const char *Arg,
	/*! [in] Argument list. */
	va_list ArgList)
{
    const char *ArgName;
    const char *ArgValue;
    char *ActBuff;
    int Idx = 0;
    SYSTEMUTIL_XML_Document_t ActionDoc;
    SYSTEMUTIL_XML_Node_t node;
    SYSTEMUTIL_XML_Element_t Ele;
    SYSTEMUTIL_XML_Node_t Txt = NULL;

    if( ActionName == NULL || ServType == NULL ) {
        return NULL;
    }

    ActBuff = ( char * )malloc( HEADER_LENGTH );
    if( ActBuff == NULL ) {
        return NULL;
    }

    if( response ) {
        sprintf( ActBuff,
            "<u:%sResponse xmlns:u=\"%s\">\r\n</u:%sResponse>",
            ActionName, ServType, ActionName );
    } else {
        sprintf( ActBuff,
            "<u:%s xmlns:u=\"%s\">\r\n</u:%s>",
            ActionName, ServType, ActionName );
    }

    if( SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) ActBuff, &ActionDoc, g_UPNP_context ) != SYSTEMUTIL_STATUS_OK ) {
        free( ActBuff );
        return NULL;
    }

    free( ActBuff );
    if( ActionDoc == NULL ) {
        return NULL;
    }

    if( NumArg > 0 ) {
		/*va_start(ArgList, Arg); */
        ArgName = Arg;
        for ( ; ; ) {
            ArgValue = va_arg( ArgList, const char * );
            if( ArgName != NULL ) {
                node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) ActionDoc );
                (void)SYSTEMUTIL_XML_Document_createElement( ActionDoc, (uint8_t *) ArgName, &Ele);
                if( ArgValue ) {
                    (void)SYSTEMUTIL_XML_Document_createTextNode( ActionDoc, (uint8_t *) ArgValue, &Txt );
                    (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele, Txt );
                }

                (void)SYSTEMUTIL_XML_Node_appendChild( node, ( SYSTEMUTIL_XML_Node_t  ) Ele );
            }
            if (++Idx < NumArg) {
                ArgName = va_arg( ArgList, const char * );
            } else {
                break;
            }
        }
		/*va_end(ArgList); */
    }

    return ActionDoc;
}


SYSTEMUTIL_XML_Document_t UpnpMakeAction( 
                const char *ActionName,
                const char *ServType,
                int NumArg,
                const char *Arg,
                ... )
{
    va_list ArgList;
    SYSTEMUTIL_XML_Document_t out = NULL;

    UPNP_LOG_FN_ENTRY("UpnpMakeAction");
    UPNP_LOG_PARAMS(("ActionName = %x",ActionName));
    UPNP_LOG_PARAMS(("ServType = %x",ServType));
    UPNP_LOG_PARAMS(("NumArg = %d",NumArg));
    UPNP_LOG_PARAMS(("Arg = %x",Arg));


    va_start( ArgList, Arg );
    out = makeAction( 0, ActionName, ServType, NumArg, Arg, ArgList );
    va_end( ArgList );

    UPNP_LOG_FN_EXIT(out);

    return out;
}


SYSTEMUTIL_XML_Document_t UpnpMakeActionResponse( 
                        const char *ActionName,
                        const char *ServType,
                        int NumArg,
                        const char *Arg,
                        ... )
{
    va_list ArgList;
    SYSTEMUTIL_XML_Document_t out = NULL;

    UPNP_LOG_FN_ENTRY("UpnpMakeActionResponse");
    UPNP_LOG_PARAMS(("ActionName = %x",ActionName));
    UPNP_LOG_PARAMS(("ServType = %x",ServType));
    UPNP_LOG_PARAMS(("NumArg = %d",NumArg));
    UPNP_LOG_PARAMS(("Arg = %x",Arg));

    va_start( ArgList, Arg );
    out = makeAction( 1, ActionName, ServType, NumArg, Arg, ArgList );
    va_end( ArgList );

    UPNP_LOG_FN_EXIT(out);
    return out;
}


int UpnpAddToAction( 
                 SYSTEMUTIL_XML_Document_t * ActionDoc,
                 const char *ActionName,
                 const char *ServType,
                 const char *ArgName,
                 const char *ArgValue )
{
	int ret = 0;
	UPNP_LOG_FN_ENTRY("UpnpAddToAction");

	UPNP_LOG_PARAMS(("ActionDoc = %x",ActionDoc));
	UPNP_LOG_PARAMS(("ActionName = %x",ActionName));
	UPNP_LOG_PARAMS(("ServType = %x",ServType));
	UPNP_LOG_PARAMS(("ArgName = %x",ArgName));
	UPNP_LOG_PARAMS(("ArgValue = %x",ArgValue));

	ret = addToAction( 0, ActionDoc, ActionName, ServType, ArgName,
            ArgValue );

    UPNP_LOG_FN_EXIT(ret);
    return ret;

}

int UpnpAddToActionResponse( 
                         INOUT SYSTEMUTIL_XML_Document_t * ActionResponse,
                         IN const char *ActionName,
                         IN const char *ServType,
                         IN const char *ArgName,
                         IN const char *ArgValue )
{
	int ret = 0;
	UPNP_LOG_FN_ENTRY("UpnpAddToActionResponse");

	UPNP_LOG_PARAMS(("ActionResponse = %x",ActionResponse));
	UPNP_LOG_PARAMS(("ActionName = %x",ActionName));
	UPNP_LOG_PARAMS(("ServType = %x",ServType));
	UPNP_LOG_PARAMS(("ArgName = %x",ArgName));
	UPNP_LOG_PARAMS(("ArgValue = %x",ArgValue));

	ret = addToAction( 1, ActionResponse, ActionName, ServType, ArgName,
	                        ArgValue );
    UPNP_LOG_FN_EXIT(ret);
    return ret;
}


SYSTEMUTIL_XML_Document_t UpnpCreatePropertySet( IN int NumArg,
                       IN const char *Arg,
                       ... )
{
    va_list ArgList;
    int Idx = 0;
	char BlankDoc[] =
		"<e:propertyset xmlns:e=\"urn:schemas-upnp-org:event-1-0\">"
		"</e:propertyset>";
    const char *ArgName,
     *ArgValue;
    SYSTEMUTIL_XML_Node_t node;
    SYSTEMUTIL_XML_Element_t Ele;
    SYSTEMUTIL_XML_Element_t Ele1;
    SYSTEMUTIL_XML_Node_t Txt;
    SYSTEMUTIL_XML_Document_t PropSet;

    UPNP_LOG_FN_ENTRY("UpnpCreatePropertySet");

    UPNP_LOG_PARAMS(("NumArg = %d",NumArg));
    UPNP_LOG_PARAMS(("Arg = %x",Arg));

    if( SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) BlankDoc, &PropSet, g_UPNP_context ) != SYSTEMUTIL_STATUS_OK ) {
        return NULL;
    }

    if( NumArg < 1 ) {
        return PropSet;
    }

    va_start( ArgList, Arg );
    ArgName = Arg;
    while( Idx++ != NumArg ) {
        ArgValue = va_arg( ArgList, const char * );
        if( ArgName != NULL /*&& ArgValue != NULL */  ) {
            node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) PropSet );
            (void)SYSTEMUTIL_XML_Document_createElement( PropSet, (uint8_t *) "e:property", &Ele1);
            (void)SYSTEMUTIL_XML_Document_createElement( PropSet, (uint8_t *) ArgName, &Ele );
            if( ArgValue ) {
                (void)SYSTEMUTIL_XML_Document_createTextNode( PropSet, (uint8_t *) ArgValue, &Txt );
                (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele, Txt );
            }

            (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele1, ( SYSTEMUTIL_XML_Node_t  ) Ele );
            (void)SYSTEMUTIL_XML_Node_appendChild( node, ( SYSTEMUTIL_XML_Node_t  ) Ele1 );
        }
        ArgName = va_arg( ArgList, const char * );
    }
    va_end( ArgList );

    UPNP_LOG_FN_EXIT(PropSet);
    return PropSet;
}

int UpnpAddToPropertySet( 
                      INOUT SYSTEMUTIL_XML_Document_t * PropSet,
                      IN const char *ArgName,
                      IN const char *ArgValue )
{
    char BlankDoc[] = 
		"<e:propertyset xmlns:e=\"urn:schemas-upnp-org:event-1-0\">"
		"</e:propertyset>";
    SYSTEMUTIL_XML_Node_t node;
    SYSTEMUTIL_XML_Element_t Ele;
    SYSTEMUTIL_XML_Element_t Ele1;
    SYSTEMUTIL_XML_Node_t Txt;
    SYSTEM_STATUS l_ret;

    UPNP_LOG_FN_ENTRY("UpnpAddToPropertySet");

    if( PropSet == NULL ) {
        return UPNP_E_INVALID_PARAM;
    }

    UPNP_LOG_PARAMS(("PropSet = %x",PropSet));
    UPNP_LOG_PARAMS(("ArgName = %s",ArgName));
    UPNP_LOG_PARAMS(("ArgValue = %x",ArgValue));

    if( *PropSet == NULL ) {
    	l_ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) BlankDoc, PropSet, g_UPNP_context );
        if( l_ret != SYSTEMUTIL_STATUS_OK ) {
            return UPNP_E_OUTOF_MEMORY;
        }
    }

    node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) * PropSet );

    (void)SYSTEMUTIL_XML_Document_createElement( *PropSet, (uint8_t *) "e:property", &Ele1);
    (void)SYSTEMUTIL_XML_Document_createElement( *PropSet, (uint8_t *) ArgName, &Ele);

    if( ArgValue ) {
        (void)SYSTEMUTIL_XML_Document_createTextNode( *PropSet, (uint8_t *) ArgValue, &Txt );
        (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele, Txt );
    }

    (void)SYSTEMUTIL_XML_Node_appendChild( ( SYSTEMUTIL_XML_Node_t  ) Ele1, ( SYSTEMUTIL_XML_Node_t  ) Ele );
    (void)SYSTEMUTIL_XML_Node_appendChild( node, ( SYSTEMUTIL_XML_Node_t  ) Ele1 );

    UPNP_LOG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}


#endif /* EXCLUDE_DOM == 0 */

