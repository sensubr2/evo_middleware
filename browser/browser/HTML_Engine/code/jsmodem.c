/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine
*  Task/Module Name    :  JavaScript PSTN Callback Support Class : MODEM
*  File Name           :  JSModem.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  Methods for and construction of class
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   amits  $$Date:   Feb 13 2007 12:01:36  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef JSMODEM_SUPPORTED

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "api_ieng.h"
#include "jsapi.h"

#include "frame.h"
#include "contobj.h"
#include "browser.h"

#include "javascr.h"

#include "jsobj.h"
#include "jsmodem.h"

/* ***************************************************************************

  L O C A L   S O U R C E   C O N F I G U R A T I O N 

*************************************************************************** */

/* Define DEBUG_JS_MODEM to output trace from worker functions to DEBUG( ... ) */

#undef DEBUG_JS_MODEM

/* ***************************************************************************

  P R O T O T Y P E S 

*************************************************************************** */
static int modem_setnumber( const char *number );
static int modem_setusername( const char *name );
static int modem_setpassword( const char *password );
static int modem_setproxy( const char *proxy, USHORT port, USHORT securePort );
static int modem_disconnect( void );
static int modem_discard( void );
static int modem_connect( void );
static int modem_clearerror( void );
static void modem_updatestatus( void );
static BOOLEAN modem_AllowParameterChange( JSContext *cx, JSObject *obj, char *text );

/* ***************************************************************************

  D E B U G   O u t p u t

*************************************************************************** */

#ifdef DEBUG_JS_MODEM
	#ifdef WIN32 
		extern int Debug( const char *fmt, ... );
		#define DEBUGOUT	Debug
	#else
	    #define DEBUGOUT	printf
	#endif
#else
	static int DEBUGOUT( const char *fmt, ... )
	{
		return 0;
	}
#endif

/* ***************************************************************************

  M O D E M   I N T E R F A C E   C O N T R O L

*************************************************************************** */

static int f_connection_status = 0x000;		/* not connected and no params */

/* -- status codes 

   Bit 0 = Number defined
   Bit 1 = Proxy defined
   Bit 2 = Name defined
   Bit 3 = Password defined

   Bit 4 = Connected
   Bit 5 = Connect in progress
   Bit 6 = Modem Error

*/

/* These #DEFINEs set various status bits and query them to handle the 
   CONFIGURATION/CONNECTION state machine */

#define CLEAR_PARAMS	( f_connection_status &= 0x0F0 );
#define CLEAR_ALL       ( f_connection_status = 0x000 );

#define HAS_NUMBER		( f_connection_status |= 0x01 );	
#define HAS_PROXY		( f_connection_status |= 0x02 );	
#define HAS_NAME		( f_connection_status |= 0x04 );	
#define HAS_PASSWORD	( f_connection_status |= 0x08 );	

#define HAVE_NUMBER		( f_connection_status & 0x01 )
#define HAVE_PROXY		( f_connection_status & 0x02 )
#define HAVE_NAME		( f_connection_status & 0x04 )
#define HAVE_PASSWORD	( f_connection_status & 0x08 )

#define IS_CONNECTED	( f_connection_status & 0x010 ) 
#define NOT_CONNECTED	( !IS_CONNECTED )

#define IS_CONNECTING	( f_connection_status & 0x020 ) 
#define NOT_CONNECTING	( !IS_CONNECTING )

#define SET_CONNECTED	( f_connection_status |= 0x010 )
#define CLR_CONNECTED	( f_connection_status &= 0x0EF )

#define SET_CONNECTING	( f_connection_status |= 0x020 )
#define CLR_CONNECTING	( f_connection_status &= 0x0DF )	

#define SET_ERROR		( f_connection_status |= 0x040 )
#define CLR_ERROR		( f_connection_status &= 0x0BF )	

static UBYTE f_proxyname[ PROXY_SERVER_DOMAIN_STRING_MAXSIZE + 1 ];
static USHORT f_port = 0;
static USHORT f_securePort = 0;
static UBYTE f_username[ PAP_USER_NAME_MAXSIZE + 1 ];
static UBYTE f_password[ PAP_USER_PASSWORD_MAXSIZE + 1 ];
static UBYTE f_dialnumber[ PSTN_MODEM_DIAL_STRING_MAXSIZE + 1 ];


#ifdef DEBUG_JS_MODEM

#define MAX_CONNECT_STATUS_TEXT	((256)+	\
								PROXY_SERVER_DOMAIN_STRING_MAXSIZE+ \
								PAP_USER_NAME_MAXSIZE+ \
								PAP_USER_PASSWORD_MAXSIZE+ \
								PSTN_MODEM_DIAL_STRING_MAXSIZE)

static UBYTE f_connection_status_text[ MAX_CONNECT_STATUS_TEXT + 1 ];

#endif /* DEBUG_JS_MODEM */

/*****************************************************************************
*
* Function Name :   modem_UpdateConnectionStatusText
* Description   :   Generate a human readable status report to return to 
*					JavaScript
*					
*
* Parameters    :   
* Changes       :	Buffer at f_connection_status_text
* Returns       :   
*
*****************************************************************************/

#ifdef DEBUG_JS_MODEM

void modem_UpdateConnectionStatusText( void )
{
	sprintf((char *)f_connection_status_text,	"Proxy  %s:%d, "
												"Secure Proxy %d, "
												"Dial  %s, " 
												"User  %s, "
												"Password %s, "
												"Status %02X, ",
												HAVE_PROXY ? (char *)f_proxyname : "<none>",
												HAVE_PROXY ? (int)f_port : 0,
												HAVE_PROXY ? (int)f_securePort : 0,
												HAVE_NUMBER ? (char *)f_dialnumber : "<none>",
												HAVE_NAME ? (char *)f_username : "<none>",
												HAVE_PASSWORD ? (char *)f_password : "<none>",
												f_connection_status );
}

#endif /* DEBUG_JS_MODEM */

/*****************************************************************************
*
* Function Name :   modem_setnumber
* Description   :   Record dial out number for connection attempt
*					
*					
*
* Parameters    :	number		string representation of dial-up number
* Changes       :	Buffer at f_dialnumber
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_setnumber( const char *number )
{

	DEBUGOUT("MODEM: modem_setnumber()\n");

	if ( NOT_CONNECTED && NOT_CONNECTING )
	{
		DEBUGOUT("MODEM:   setting to %s\n", number );
		strncpy( (char *)f_dialnumber, number, PSTN_MODEM_DIAL_STRING_MAXSIZE );
		HAS_NUMBER;
	}
	return 0;
}

/*****************************************************************************
*
* Function Name :   modem_setusername
* Description   :   Record PPP login name for connection attempt
*					
*					
*
* Parameters    :	name		PPP user name string
* Changes       :	Buffer at f_username
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_setusername( const char *name )
{
	DEBUGOUT("MODEM: modem_setusername()\n");

	if ( NOT_CONNECTED && NOT_CONNECTING )
	{
		DEBUGOUT("MODEM:   setting to %s\n", name );
		strncpy( (char *)f_username, name, PAP_USER_NAME_MAXSIZE );
		HAS_NAME;
	}
	return 0;
}

/*****************************************************************************
*
* Function Name :   modem_setpassword
* Description   :   Record PPP password for connection attempt
*					
*					
*
* Parameters    :	password	PPP password string (un-encrypted ASCII)
* Changes       :	Buffer at f_password
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_setpassword( const char *password )
{
	DEBUGOUT("MODEM: modem_setpassword()\n");

	if ( NOT_CONNECTED && NOT_CONNECTING )
	{
		DEBUGOUT("MODEM:   setting to %s\n", password );
		strncpy( (char *)f_password, password, PAP_USER_PASSWORD_MAXSIZE );
		HAS_PASSWORD;
	}
	return 0;
}

/*****************************************************************************
*
* Function Name :   modem_setproxy
* Description   :   Record proxy server address details for connect attempt
*					
*					
*
* Parameters    :	proxy	string representation of proxy server address
*				:	port	integer proxy connection port id
*				:	securePort	port number to use for secure access.
* Changes       :	Buffer at f_proxy, and global f_port
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_setproxy( const char *proxy, USHORT port, USHORT securePort )
{
	STATUS status = ERROR;

    PROXY_SERVER	proxy_server;
	DEBUGOUT("MODEM: modem_setproxy()\n");
	DEBUGOUT("MODEM:   setting to %s:%d secure %d\n", proxy, port, securePort );
	
    strncpy( (char *)f_proxyname, proxy, PROXY_SERVER_DOMAIN_STRING_MAXSIZE );
	f_port       = port;
	f_securePort = securePort;
	HAS_PROXY;

    strncpy( (char *)proxy_server.server_domain, (char *)f_proxyname, PROXY_SERVER_DOMAIN_STRING_MAXSIZE );
	proxy_server.port        = f_port;
	proxy_server.secure_port = f_securePort;

	status = APIOfsConfigProxyServer( &proxy_server );
	
    return status;
}

/*****************************************************************************
*
* Function Name :   modem_connect
* Description   :   Attempt connection launch. Record ERROR if parameters are
*				:	not correct.
*					
*					
*
* Parameters    :	
* Changes       :	
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_connect( void )
{
	int rc = 1;
	PROXY_SERVER	proxy_server;

	SET_ERROR;
	
	DEBUGOUT("MODEM: modem_connect()\n");

	if ( NOT_CONNECTED && NOT_CONNECTING && HAVE_PROXY && HAVE_NAME && HAVE_PASSWORD && HAVE_NUMBER )
	{
		DEBUGOUT("MODEM:   Perform Connect\n");

		strncpy( (char *)proxy_server.server_domain, (char *)f_proxyname, PROXY_SERVER_DOMAIN_STRING_MAXSIZE );
		proxy_server.port = f_port;
		proxy_server.secure_port = f_securePort;

		if ( APIOfsSetRemoteLoginDetails( f_username, f_password ) == OK )
		{
			if ( APIOfsSetRemoteDialNumber( f_dialnumber ) == OK )
			{
				if ( APIOfsConfigProxyServer( &proxy_server ) == OK )
				{
					if ( APIOfsEstablishConnection() == OK )
					{
						DEBUGOUT("MODEM:     Enter CONNECTING state\n");
						SET_CONNECTING;
						CLR_ERROR;
						APISetPSTNConnectionStatus(FALSE);
						rc = 0;
					}
				}
			} 
		}
	}
	return rc;
}

/*****************************************************************************
*
* Function Name :   modem_disconnect
* Description   :   Attempt to abort either a pending connection or a currently
*				:	active connection.
*
* Parameters    :	
* Changes       :	
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_disconnect( void )
{
	DEBUGOUT("MODEM: modem_disconnect()\n");

	CLR_ERROR;	/* Never treated as an error */

	if ( IS_CONNECTED || IS_CONNECTING )
	{
		DEBUGOUT("MODEM:   Perform Disconnect\n");
		APIOfsCloseConnection();
		CLR_CONNECTED;
		CLR_CONNECTING;
		APISetPSTNConnectionStatus(FALSE);
	}
	return 0;
}

/*****************************************************************************
*
* Function Name :   modem_discard
* Description   :   If not connected, abandon current dial-up parameters.
*				:	active connection.
*
* Parameters    :	
* Changes       :	
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_discard( void )
{
	
	DEBUGOUT("MODEM: modem_discard()\n");

	if ( NOT_CONNECTING && NOT_CONNECTED )
	{
		DEBUGOUT("MODEM:   Perform discard of parameters\n");
		CLEAR_PARAMS;
	} else {
		SET_ERROR;
	}
	return 0;
}

/*****************************************************************************
*
* Function Name :   modem_clearerror
* Description   :   Reset error flag
*
* Parameters    :	
* Changes       :	
* Returns       :   0 on success
*
*****************************************************************************/

static int modem_clearerror( void )
{
	CLR_ERROR;
	return 0;
}

/*****************************************************************************
*
* Function Name :   update_modem_status
* Description   :   called on creating a modem object to ensure we know current
*                   state. Else modem could have been connected or dropped by Java or EPG
*                   and HTML Engine states would be incorrect.
*
* Parameters    :   -
* Changes       :   f_connection_status
* Returns       :   -
*
*****************************************************************************/
static void modem_updatestatus( void )
{
    APP_RETURN_PATH_STATUS rpStatus;

    CLEAR_ALL;  /* First initialise flags */

    if (APIOfsGetApplicationReturnPathStatus(&rpStatus) == OK)
    {
        if (rpStatus == APP_RETURN_PATH_ACTIVE)
        {
	        SET_CONNECTED;     /* flag if there is an existing link */
        }
    }
}

/*****************************************************************************
*
* Function Name :   modem_AllowParameterChange
* Description   :   Check that parameter changes are allowed, this is only true
*					if the caller of the modem object is in a frame whose source
*					URL is not from a remote web-source.
*
* Parameters    :	
* Changes       :	
* Returns       :   TRUE to allow change.
*
*****************************************************************************/

static BOOLEAN modem_AllowParameterChange( JSContext *cx, JSObject *obj, char *text )
{
	BOOLEAN rc = FALSE;	/* Assume failed */

	rc = CheckJSSecurityPrivilege(SP_MODEM_PARAM_CHANGE);
	/* Display Error Text on security violation */
#ifdef REPORT_WARNINGS
	if ( rc == FALSE )
	{
		Browser_ReportWarning( "The modem method %s cannot be invoked from a remote web-hosted page.\n", text );
	}
#endif

	return rc;
}

/* ***************************************************************************

  L I N K   S T A T U S   H O O K S 

  Called from within comms task in response to changes in the link status.
  These simply pass on that information to the above code for reading in
  JavaScript.

*************************************************************************** */

void JSModem_IsConnected( void )
{
	DEBUGOUT("MODEM: STATUS_HOOK IsConnected\n");
	CLR_CONNECTING;
	SET_CONNECTED;
	CLR_ERROR;
}

void JSModem_IsDisconnected( void )
{
	DEBUGOUT("MODEM: STATUS_HOOK IsDisconnected\n");

	if ( IS_CONNECTING )		/* If I was connecting and I'm disconnected, that's an error */
	{
		CLR_CONNECTING;
		CLR_CONNECTED;
		SET_ERROR;
	} else {					/* otherwise I wasn't attempting to connect. Either I already was or wasn't so no error */
		CLR_CONNECTING;
		CLR_CONNECTED;
		CLR_ERROR;
	}
}

void JSModem_ModemError( void )
{
	DEBUGOUT("MODEM: STATUS_HOOK ModemError\n");
	CLR_CONNECTING;
	CLR_CONNECTED;
	SET_ERROR;
}

/* ****************************************************************************

  J A V A S C R I P T   C L A S S   I M P L E M E N T A T I O N   :   M O D E M

**************************************************************************** */

static JSBool JSmodem_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSmodem_setNumber(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_setProxy(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_setPPPLoginDetails(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_dropLine(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_startCallback(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_discardParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_clearError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSmodem_setSecurityMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* ***************************************************************************
*************************************************************************** */

static JSFunctionSpec jsModemMethods[] = {    
	{"setNumber",				JSmodem_setNumber,			1, 0, 0},
	{"setProxy",				JSmodem_setProxy,			3, 0, 0},
	{"setPPPLoginDetails",		JSmodem_setPPPLoginDetails,	2, 0, 0},
	{"dropLine",				JSmodem_dropLine,			0, 0, 0},
	{"startCallback",			JSmodem_startCallback,		0, 0, 0},
	{"discardParams",			JSmodem_discardParams,		0, 0, 0},
	{"clearError",				JSmodem_clearError,			0, 0, 0},
	{"setSecurityMode",			JSmodem_setSecurityMode,	1, 0, 0},
    {0}
};

enum modem_tinyid 
{
#ifdef DEBUG_JS_MODEM
	MODEM_PROP_STATUS_TEXT	=	 -2,
#endif /* DEBUG_JS_MODEM */
	MODEM_PROP_EXTENDED_ERROR_AREA	=	-3,
	MODEM_PROP_EXTENDED_ERROR_FAULT	=	-4,
	MODEM_PROP_STATUS		=	 -1
};

static JSPropertySpec jsModemProperties[] = {
    {"status",				MODEM_PROP_STATUS,				JSPROP_PERMANENT | JSPROP_READONLY, JSmodem_getProperty,    NULL},
    {"errorArea",			MODEM_PROP_EXTENDED_ERROR_AREA,	JSPROP_PERMANENT | JSPROP_READONLY, JSmodem_getProperty,    NULL},
    {"errorFault",			MODEM_PROP_EXTENDED_ERROR_FAULT,JSPROP_PERMANENT | JSPROP_READONLY, JSmodem_getProperty,    NULL},
#ifdef DEBUG_JS_MODEM
    {"status_text",     MODEM_PROP_STATUS_TEXT,		JSPROP_PERMANENT | JSPROP_READONLY, JSmodem_getProperty,    NULL},
#endif /* DEBUG_JS_MODEM */
    {0}
};

static JSClass modem_class = {
    "MODEM", 
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   JSmodem_setnumber
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_setNumber(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    if ((argc>=1) && (JSVAL_IS_STRING( (ULONG)argv[0])))
    {
		if ( modem_AllowParameterChange( cx, obj, "setNumber" ) )
		{
			modem_setnumber(JS_GetStringBytes(JS_ValueToString(cx, argv[0])));
		} else {
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
		}
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_setproxy
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_setProxy(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	STATUS status = ERROR;
	USHORT		secure = 0;
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    if ((argc>=2) && (JSVAL_IS_STRING((ULONG)argv[0])) && (JSVAL_IS_INT(argv[1])) )
    {

		if ( argc == 3 )
		{
			secure = (USHORT)JSVAL_TO_INT( argv[2] );
		}

		if ( modem_AllowParameterChange( cx, obj, "setProxy" ) )
		{
			status = modem_setproxy(JS_GetStringBytes(JS_ValueToString(cx, argv[0])), (USHORT)JSVAL_TO_INT( argv[1] ), secure);
			
            if(status !=OK)
			{
				*rval = BOOLEAN_TO_JSVAL( JS_FALSE );
			}
		} else {
			*rval = BOOLEAN_TO_JSVAL( JS_FALSE );
		}
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_setPPPLoginDetails
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_setPPPLoginDetails(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    if ((argc>=2) && (JSVAL_IS_STRING((ULONG)argv[0])) && (JSVAL_IS_STRING((ULONG)argv[1])))
    {
		if ( modem_AllowParameterChange( cx, obj, "setPPPLoginDetails" ) )
		{
			modem_setusername(JS_GetStringBytes(JS_ValueToString(cx, argv[0])));
			modem_setpassword(JS_GetStringBytes(JS_ValueToString(cx, argv[1])));
		} else {
			*rval = BOOLEAN_TO_JSVAL( JS_FALSE );
		}
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_setSecurityMode
* Description   :   Passes ascii string from JS through to OFS 
*					(We do not care what the string means)
*
* Parameters    :   Ascii string 
* Changes       :   -
* Returns       :   OUT: rval =  TRUE = OK
*                   OUT: rval = FALSE = ERROR
*
*****************************************************************************/

static JSBool JSmodem_setSecurityMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status;
    *rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	if ((argc==1) && JSVAL_IS_STRING(argv[0]))
	{
		JSString *str = JS_ValueToString(cx, argv[0]);
		if (str != NULL)
		{
            status = APIOfsSetSecurityMode((UBYTE *)JS_GetStringBytes(str));
            if (status == OK)
            {
                *rval = BOOLEAN_TO_JSVAL(JS_TRUE);
            }
		}
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_dropLine
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_dropLine(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

	modem_disconnect();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_startCallback
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_startCallback(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

	modem_connect();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_discardParams
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_discardParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

	modem_discard();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_clearError
* Description   :   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_clearError(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

	modem_clearerror();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSmodem_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the modem object
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSmodem_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_TRUE;
	UBYTE	tempByte1;
	UBYTE	tempByte2;

#ifdef DEBUG_JS_MODEM
	JSString *jstring = NULL;
#endif /* DEBUG_JS_MODEM */

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot) 
        {
        case MODEM_PROP_STATUS:
			*vp = INT_TO_JSVAL(f_connection_status);
            jsbRetVal = JS_TRUE;
            break;
#ifdef DEBUG_JS_MODEM
		case MODEM_PROP_STATUS_TEXT:
			modem_UpdateConnectionStatusText();
			jstring = JS_NewStringCopyZ(g_JavascriptContext, (char *)f_connection_status_text);
			*vp = STRING_TO_JSVAL(jstring);
            jsbRetVal = JS_TRUE;
            break;
#endif /* DEBUG_JS_MODEM */
		case MODEM_PROP_EXTENDED_ERROR_AREA:
			if ( APIOfsGetHttpExtendedError( &tempByte1, &tempByte2 ) == OK )
			{
				*vp = INT_TO_JSVAL( (int)tempByte1 );
			} else {
				*vp = INT_TO_JSVAL( (int)FAULT_NONE );
			}
			jsbRetVal = JS_TRUE;
			break;
		case MODEM_PROP_EXTENDED_ERROR_FAULT:
			if ( APIOfsGetHttpExtendedError( &tempByte1, &tempByte2 ) == OK )
			{
				*vp = INT_TO_JSVAL( (int)tempByte2 );
			} else {
				*vp = INT_TO_JSVAL( (int)NO_ERROR );
			}
			jsbRetVal = JS_TRUE;
			break;
		default:
			break;
        }
    } else {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   CreateJSModemObject
* Description   :   Create the JavaScript Modem object
*
* Parameters    :   
* Changes       :
* Returns       :   JS Modem object or NULL on error
*
*****************************************************************************/

JSObject *CreateJSModemObject(JSContext *cx, JSObject *obj)
{
    JSObject *modem_obj;

    modem_obj = JS_DefineObject(cx, obj, "MODEM", &modem_class, NULL, 0);
    if (modem_obj)
    {
        JS_DefineProperties(cx, modem_obj, jsModemProperties);
        JS_DefineFunctions(cx, modem_obj, jsModemMethods);
    }

    modem_updatestatus();

    return modem_obj;
}


/* ***************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */

#endif /* JSMODEM_SUPPORTED */
