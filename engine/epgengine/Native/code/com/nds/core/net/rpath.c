/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VmEngine
*  Task/Module Name    :  VM native methods
*  File Name           :  rpath.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.net.* return path
*					   :  native methods
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   mardella  $$Date:   Jun 14 2005 13:58:58  $
*
******************************************************************************/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "natdata.h"
#include "nds_comm.h"

#include "hditype.h"
#include "apitype.h"
#include "apievent.h"

#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "nat.h"
#include "applog.h"
#include "api_ieng.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apimodem.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_RETURNPATH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


#ifdef RETURN_PATH_SUPPORTED

static jobject f_callbackObj = 0;
static NAT_METHOD f_callbackMeth = NULLVAL;
static UBYTE f_ppp_password_buffer[PAP_USER_PASSWORD_MAXSIZE+1];
static NatEnv * gJEnv = NULL;

enum ReturnPath
{
	RETURNPATH_BOTH_UNAVAILABLE = -1,
	RETURNPATH_RS232 = 0,
	RETURNPATH_CABLE =1,
	RETURNPATH_PSTN = 3,
	RETURNPATH_ETHERNET = 4,
	RETURNPATH_ANY = 0XFF
};

#ifdef ITVE_HYBRID_RETURNPATH
/* Initially we assume ethernet Returnpath available */
static int fEthernetRP_unavailable = 0;
#endif

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_registerCallbackObject
 *  Description   : Implements Java method
 *                  private static native void registerCallbackObject( Object o );
 *
 *  Arguments     : env			JVM Context handle.
 *					jCallback	Java Object reference for callback object.
 *
 *  Returns       : Nothing.
 *
 ******************************************************************************/
NATEXPORT void NATCALL Java_com_nds_core_net_ReturnPathConnection_registerCallbackObject(NatEnv* env, jclass thisClass,
																	   jobject jCallback)
{
	i16 firstMethodIndx = 0;
	NAT_CLASSREF clsp = NULL;

    EPGE_ENTRY_DBG((" ReturnPathConnection_registerCallbackObject "));
    EPGE_DBG(("ReturnPathConnection_registerCallbackObject jCallback = %d ",jCallback));
    if (jCallback != 0)
    {
		clsp = NAT_GET_OBJCLASSREF(env, jCallback);
		if(clsp != NULLVAL)
		{
		    f_callbackObj   = jCallback;
#ifndef FEATURE_STANDARD_JNI
		    firstMethodIndx = clsp->first_method_index;
#endif
		    f_callbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "returnStatusEvent", "(ZBB)V");
			f_callbackObj = NAT_SET_PERSIST_OBJECT(env, f_callbackObj);
			gJEnv = env;
		    EPGE_DBG(("Got registerCallbackObject -> jCallback %ld ",jCallback));
		}
    }
    else
    {
        /* ULive00795758 - Validate of callback object to avoid crash */
        if (f_callbackObj != 0)
        {
	        NAT_CLEAR_PERSIST_OBJECT(env, f_callbackObj);
        }
        f_callbackObj = 0;
        f_callbackMeth = NULLVAL;
        gJEnv = NULL;
    }
    EPGE_EXIT_DBG((" ReturnPathConnection_registerCallbackObject "));
}


/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_setDialNumber
 *  Description   : Implements Java method
 *					private static native int setDialNumber( String phone );
 *
 *  Arguments     : env			JVM Context handle.
 *					jNumber		Java String object containing phone number.
 *
 *  Returns       : 0 for OK, +ve on Error (Code code) and -1 if connection is
 *					active.
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_setDialNumber(NatEnv *env, jclass thisClass,
															  jstring jNumber)
{
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ReturnPathConnection_setDialNumber "));

	if (jNumber == 0)
	{
        EPGE_ERROR_DBG(("setDialNumber -> jNumber == 0 "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "setDialNumber -> jNumber == 0", 0);
	} else {
		CollapseJavaStringToANSI(env, jNumber);
		status = APIOfsSetRemoteDialNumber(tempStringBuffer);
        EPGE_DBG(("setDialNumber -> called APIOfsSetRemoteDialNumber status = %d", status));
		if (status == OK)
		{
			rc = 0;
		} else if (status == RETURN_PATH_CONNECTED)
		{
			rc = (jint) -1;
		} else {
			rc = (jint)status;
		}
        EPGE_DBG(("setDialNumber -> tempStringBuffer = 0x%x , rc = %d ", tempStringBuffer, rc));
    }

    EPGE_EXIT_DBG((" ReturnPathConnection_setDialNumber "));
	return rc;
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_setPPP
 *  Description   : Implements Java method
 *					private static native int setPPP( String name, String password );
 *
 *  Arguments     : env			JVM Context handle.
 *					jName		Java String object containing PPP name.
 *					jPassword	Java String object containing PPP password.
 *
 *  Returns       : 0 for OK, +ve on Error (Code code) and -1 if connection is
 *					active.
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_setPPP(NatEnv *env, jclass thisClass, jstring jName,
													   jstring jPassword)
{
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ReturnPathConnection_setPPP"));

	if ((jName == 0) || (jPassword == 0))
	{
        EPGE_ERROR_DBG(("setPPP -> jName = 0x%x , jPassword = 0x%x ", jName, jPassword));
       	NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "setPPP -> invalid name or password", 0);
	} else {
		CollapseJavaStringToANSI(env, jPassword);
		APIStrCpy(f_ppp_password_buffer, tempStringBuffer);
		CollapseJavaStringToANSI(env, jName);
		status = APIOfsSetRemoteLoginDetails(tempStringBuffer,f_ppp_password_buffer);
        EPGE_DBG(("setPPP -> called APIOfsSetRemoteLoginDetails status = %d", status));
		if (status == OK)
		{
			rc = 0;
		} else if (status == RETURN_PATH_CONNECTED)
		{
			rc = (jint) -1;
		} else {
			rc = (jint)status;
		}
        EPGE_DBG(("setPPP -> tempStringBuffer = 0x%x , f_ppp_password_buffer = 0x%x, rc = %d ",
            tempStringBuffer, f_ppp_password_buffer, rc));

    }

    EPGE_EXIT_DBG((" ReturnPathConnection_setPPP "));

	return rc;
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_setProxy
 *  Description   : Implements Java method
 *					private static native int setProxy( String name, short nonsecure, short secure );
 *
 *  Arguments     : env			JVM Context handle.
 *					jName		Java String object containing proxy name.
 *					jNonSecure	Java short : non-secure port number.
 *					jSecure		Java short : secure port number.
 *
 *  Returns       : 0 for OK, +ve on Error (Code code) and -1 if connection is
 *					active.
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_setProxy(NatEnv *env, jclass thisClass, jstring jName,
														 jshort jNonSecure,
														 jshort jSecure)
{
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;
	PROXY_SERVER proxy_server;
	USHORT namelen;

    EPGE_ENTRY_DBG((" ReturnPathConnection_setProxy "));

	if (jName == 0)
	{
        EPGE_ERROR_DBG(("setProxy -> jName == 0 "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "setProxy -> jName == 0 ", 0);
	} else {
		CollapseJavaStringToANSI(env, jName);
		APIStrLen(tempStringBuffer,&namelen);
		if (namelen > PROXY_SERVER_DOMAIN_STRING_MAXSIZE)
		{
            EPGE_ERROR_DBG(("setProxy -> namelen > PROXY_SERVER_DOMAIN_STRING_MAXSIZE "));
			/* name too long */
			rc = (jint)ERROR;
		} else {
			APIStrCpy(proxy_server.server_domain, tempStringBuffer);
			proxy_server.port = (USHORT)jNonSecure;
			proxy_server.secure_port = (USHORT)jSecure;

			status = APIOfsConfigProxyServer(&proxy_server);
            EPGE_DBG(("setProxy -> called APIOfsConfigProxyServer status = %d", status));
			if (status == OK)
			{
				rc = 0;
			} else if (status == RETURN_PATH_CONNECTED)
			{
				rc = (jint) -1;
			} else {
				rc = (jint)status;
			}
            EPGE_DBG(("setProxy -> tempStringBuffer = 0x%x , proxy_server.port = %d, proxy_server.secure_port = %d, rc = %d ",
                tempStringBuffer, proxy_server.port,
                proxy_server.secure_port, rc));

        }
    }

    EPGE_EXIT_DBG((" ReturnPathConnection_setProxy "));

	return rc;
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_startConnection
 *  Description   : Implements Java method
 *					private static native int startConnection();
 *
 *  Arguments     : env			JVM Context handle.
 *
 *  Returns       : 0 for OK, +ve on Error (Code code) and -1 if connection is
 *					active.
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_startConnection(NatEnv* env, jclass thisClass)
{
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;
	APP_RETURN_PATH_STATUS appstate;

    EPGE_ENTRY_DBG((" ReturnPathConnection_startConnection "));

    status = APIOfsGetApplicationReturnPathStatus( &appstate );
    EPGE_DBG(("startConnection -> called APIOfsGetApplicationReturnPathStatus, status = %d, appstate = %d",
            status, appstate));
    if (status==OK)
    {
        if (appstate==APP_RETURN_PATH_ACTIVE)
        {
            rc = (jint) -1; /* return path is already active */
        } else {
            status = APIOfsEstablishConnection();
            EPGE_DBG(("startConnection -> called APIOfsEstablishConnection, status = %d", status));
            if (status == OK)
            {
				APISetPSTNConnectionStatus(FALSE);
                rc = 0;
            } else {
                rc = (jint)status;
            }
        }
    } else {
        /* failed to get return path status */
        rc = (jint)status;
    }

    EPGE_EXIT_DBG((" ReturnPathConnection_startConnection "));

	return rc;
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_dropConnection
 *  Description   : Implements Java method
 *					private static native int dropConnection();
 *
 *  Arguments     : env			JVM Context handle.
 *
 *  Returns       : 0 for OK, +ve on Error (Code code)
 *
 ******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_dropConnection(NatEnv* env, jclass thisClass)
{
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ReturnPathConnection_dropConnection "));

	if(APIGetPSTNConnectionStatus() || APIGetPSTNRequestStatus())/*Close PSTN connection only*/
	{
	status = APIOfsCloseConnection();
	if (status == OK)
	{
		rc = 0;
		}
		else
		{
		rc = (jint)status;
	}
    EPGE_DBG(("dropConnection -> called APIOfsCloseConnection, status = %d, rc = %d", status, rc));

    APISetPSTNConnectionStatus(FALSE);
		APISetPSTNRequestStatus(FALSE);
    EPGE_EXIT_DBG((" ReturnPathConnection_dropConnection "));
	}
	else
	{
		EPGE_DBG(("dropConnection-->Not closing return  path"));
	}

	return rc;
}

/****************************************************************************
 *
 *  Function Name : CommLinkStatusHandler
 *  Description   : Event handler for OFS COMM_LINK_STATUS event.
 *
 *  Arguments     : event	Event.
 *				    payload	Event Payload.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS CommLinkStatusHandler(ULONG event, void *payload)
{
    jboolean jstatus;
	jbyte jarea = 0;
	jbyte jfault = 0;
    PL_OFS_COMM_LINK_STATUS *pl = (PL_OFS_COMM_LINK_STATUS*)payload;

    EPGE_ENTRY_DBG((" CommLinkStatusHandler "));

	if (f_callbackMeth != NULLVAL)
	{
		UBYTE area;
		UBYTE fault;
		if (pl->conx_state==MODEM_IS_CONNECTED)
		{
			if( APIGetPSTNRequestStatus()) /*Cehck whether the request is for PSTN*/
			{
				APISetPSTNConnectionStatus(TRUE);
			}
			jstatus = (jboolean)1;
		}
		else if (pl->conx_state==MODEM_NOT_CONNECTED)
		{
			APISetPSTNConnectionStatus(FALSE);/*Unplugging cable also can cause this event. In that case PSTNConnection status will be TRUE. So set it to FALSE*/
			jstatus = (jboolean)0;
		} else {
			/* ERROR */
			jstatus = (jboolean)0;

			APIOfsGetHttpExtendedError(&area,&fault);
			jarea = (jbyte)area;
			jfault = (jbyte)fault;
			APISetPSTNConnectionStatus(FALSE);
		}

        EPGE_DBG(("CommLinkStatusHandler -> pl->conx_state = %d, jstatus = %d, jarea = %d, jfault = %d",
                pl->conx_state, jstatus,
                jarea, jfault ));

		APISetPSTNRequestStatus(FALSE);
             CALL_VOID_METHOD_NPARAMS(gJEnv, f_callbackMeth, f_callbackObj, 0, 3, jstatus, jarea, jfault);

	}
    else
    {
        EPGE_DBG(("CommLinkStatusHandler event =0x%x, No Listener registered",event));
    }

    if (NULL != pl)
    {
        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_IP_ETH, pl->conx_state);
    }

    EPGE_EXIT_DBG((" CommLinkStatusHandler "));

        /* Return STATUS_DEFER_DEFAULT, so default handler i.e. appstate handler
           can also process it, as needed for starting/stopping of BG discovery. */
	return STATUS_DEFER_DEFAULT;
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_setSecMode
 *  Description   : Java Native - set the security mode
 *
 *  Arguments     : env		Java Context
 *                  string  mode
 *
 *  Returns       : Java:TRUE if the security mode is successfully set,
 *                  otherwise FALSE
 *
 ******************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_net_ReturnPathConnection_setSecMode(NatEnv* env, jclass thisClass, jstring mode)
{
	jboolean rc	= NAT_FALSE;
	STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ReturnPathConnection_setSecMode "));

	if (mode == 0)
	{
        EPGE_ERROR_DBG(("setSecMode -> mode == 0 "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "setSecMode -> mode == 0", 0);
	}
    else
    {
		CollapseJavaStringToANSI(env, mode);
		status = APIOfsSetSecurityMode(tempStringBuffer);
		if (status == OK)
		{
            rc = NAT_TRUE;
		}

        EPGE_DBG(("setSecMode -> called APIOfsSetSecurityMode,tempStringBuffer = 0x%x, status = %d, rc = %d",
                tempStringBuffer, status, rc ));

    }

    EPGE_EXIT_DBG((" ReturnPathConnection_setSecMode "));

	return rc;
}
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_natisReturnPathAvailable
 *  Description   : Java Native - checks the returnpath availability for specified return path type
 *
 *  Arguments     : env		Java Context
 *                  int  returnpathType
 *
 *  Returns       : Java:TRUE if the return path available for specified type,
 *                  otherwise FALSE
 *
 ******************************************************************************/

NATEXPORT jboolean NATCALL Java_com_nds_core_net_ReturnPathConnection_natisReturnPathAvailable(NatEnv* env, jclass thisClass, jint returnpathType)
{
	BOOLEAN IsAvailable = 0;
	STATUS status = ERROR;

	switch(returnpathType)
	{
		case RETURNPATH_RS232:
		case RETURNPATH_PSTN:
		case RETURNPATH_CABLE:
		case RETURNPATH_ETHERNET:
		/*Can be implemented in future. Currently false is returned*/
		IsAvailable =0;
		break;

		case RETURNPATH_ANY:
		{
		status = APPMGRInvokeOperation(APPMGR_CB_GET_RETURNPATH_AVAILABILITY,&IsAvailable);
		EPGE_DBG(("natisReturnPathAvailable -> called APPMGRInvokeOperation(APPMGR_CB_GET_RETURNPATH_AVAILABILITY), IsAvailable= %d, status = %d",
	                  IsAvailable, status ));
		break;
		}
	}

	return IsAvailable;
}
void com_nds_core_rpath_shutdown(void)
{
    EPGE_ENTRY_DBG((" rpath_shutdown "));
    f_callbackObj = 0;
    f_callbackMeth = NULLVAL;
    gJEnv = NULL;

    EPGE_EXIT_DBG((" rpath_shutdown "));
}


/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_natSetIPReturnPath
 *  Description   : Java Native - set IP is the preffered Return Path
 *
 *  Arguments     : env		Java Context
 *
 *
 *  Returns       : 0 if OK, -1 or +ve errorcodes on error
 *
******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_natConnectIPReturnPath(NatEnv* env, jclass thisClass)
{
#ifdef ITVE_HYBRID_RETURNPATH
	jint   rc	=	(jint) -1;
	STATUS retstatus = ERROR;
	BOOLEAN IsAvailable = 0;
	ULONG RetAccessState;

    EPGE_ENTRY_DBG((" ReturnPathConnection_natConnectIPReturnPath "));

	/* Check if Return path is already alive/non useable state */

	retstatus = APIOfsGetInterfaceAvailability(IP_IF_ETHERNET,&IsAvailable,&RetAccessState);

    EPGE_DBG(("natConnectIPReturnPath -> called APIOfsGetInterfaceAvailability (IP_IF_ETHERNET), retstatus = %d, IsAvailable = %d, RetAccessState = %d",
                retstatus, IsAvailable, RetAccessState));

	if(retstatus != OK)
		rc =(jint) -1;
	else
	{
		if(IsAvailable)
		{
			switch(RetAccessState)
			{
				case OFS_IF_AVAILABLE:
					retstatus = APIOfsEstablishConnectionEx(IP_IF_ETHERNET);
                    EPGE_DBG(("natConnectIPReturnPath called APIOfsEstablishConnectionEx (IP_IF_ETHERNET), retstatus = %d", retstatus));
					if(retstatus != OK)
						rc =(jint) -1;
					else
					{
						rc = (jint)retstatus;
					}
				break;

				case OFS_IF_IN_USE:
					rc = OFS_IF_IN_USE;
					break;

				case OFS_IF_NOT_CONFIGURED:
				    {
				    	IP_NETWK_IFACE netwk_if_config = {IP_IF_ETHERNET};
					    rc = APIOfsConfigReturnPath(&netwk_if_config);

                        EPGE_DBG(("natConnectIPReturnPath -> called APIOfsConfigReturnPath (IP_IF_ETHERNET), rc = %d", rc));

						if(rc == ERR_OFS_CONFIG_INPROGRESS)
						{
						  rc = ERR_OFS_CONFIG_INPROGRESS;
						}
						else if(rc == NOT_OK)
						{
						  rc = -1;
						}
						else
						{
						  rc = OK;
						}

                        EPGE_DBG(("natConnectIPReturnPath -> called APIOfsConfigReturnPathEx for HTTP_Callback"));

                        APIOfsConfigReturnPathEx(&netwk_if_config, OFSFunction_Callback );
					}
					break;

				case OFS_IF_NOT_CONNECTED:
					rc = OFS_IF_NOT_CONNECTED;
					break;

				default:
					break;
			}
		}
		else
		{
			rc = (jint) ERR_MISSING_HARDWARE;
		}
	}

    EPGE_DBG(("natConnectIPReturnPath rc = %d", rc));

    EPGE_EXIT_DBG((" ReturnPathConnection_natConnectIPReturnPath "));
	APISetPSTNRequestStatus(FALSE);
    return rc;
#else
	APISetPSTNRequestStatus(FALSE);
    EPGE_DBG(("natConnectIPReturnPath rc = -1"));
	return (jint) -1;
#endif


}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_natConnectPSTNReturnPath
 *  Description   : Java Native - set PSTN is the preffered Return Path
 *
 *  Arguments     : env		Java Context
 *
 *
 *  Returns       : 0 if OK, -1 or +ve errorcodes on error
 *
******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_natConnectPSTNReturnPath(NatEnv* env, jclass thisClass)
{
	BOOLEAN IsAvailable = 0;
	ULONG RetAccessState = 0;

#ifdef ITVE_HYBRID_RETURNPATH
	STATUS retstatus = ERROR;
	jint   rc	=	(jint) -1;

	IP_IF_TYPE cfg = -1;

    EPGE_ENTRY_DBG((" ReturnPathConnection_natConnectPSTNReturnPath "));

	APISetPSTNRequestStatus(FALSE);
/* Check if Return path is alive */
#ifdef USE_INT_PSTN
	cfg = IP_IF_INT_PSTN;
	retstatus = APIOfsGetInterfaceAvailability(IP_IF_INT_PSTN,&IsAvailable,&RetAccessState);
#endif  /* USE_INT_PSTN */

#ifdef USE_EXT_PSTN
	cfg = IP_IF_EXT_PSTN;
	retstatus = APIOfsGetInterfaceAvailability(IP_IF_EXT_PSTN,&IsAvailable,&RetAccessState);
#endif  /* USE_EXT_PSTN */

    EPGE_DBG(("natConnectPSTNReturnPath -> called APIOfsGetInterfaceAvailability(%d), retstatus = %d, IsAvailable = %d, RetAccessState = %d",
            cfg, retstatus, IsAvailable, RetAccessState));

	if(retstatus != OK)
		rc =(jint) -1;
	else
	{
		if(IsAvailable)
		{
			switch(RetAccessState)
			{
				case OFS_IF_AVAILABLE:
					retstatus = APIOfsEstablishConnectionEx(cfg);
                    EPGE_DBG(("natConnectPSTNReturnPath -> called APIOfsEstablishConnectionEx (%d), retstatus = %d", cfg, retstatus));

					if(retstatus != OK)
						rc =(jint) -1;
					else
					{
						APISetPSTNConnectionStatus(FALSE);
						APISetPSTNRequestStatus(TRUE);
						rc = (jint)retstatus;
					}
				break;

				case OFS_IF_IN_USE:
					rc = OFS_IF_IN_USE;
					break;

				case OFS_IF_NOT_CONFIGURED:
					rc = OFS_IF_NOT_CONFIGURED;
					break;

				case OFS_IF_NOT_CONNECTED:
					rc = OFS_IF_NOT_CONNECTED;
					break;

				default:
					break;
			}
		}
		else
		{
			rc = (jint) ERR_MISSING_HARDWARE;
		}

        EPGE_DBG(("natConnectPSTNReturnPath rc = %d", rc));

	}
#else
	jint   rc	=	(jint)ERROR;
	STATUS status = ERROR;
	APP_RETURN_PATH_STATUS appstate;

    EPGE_ENTRY_DBG((" ReturnPathConnection_natConnectPSTNReturnPath "));

	APISetPSTNRequestStatus(FALSE);
    status = APIOfsGetApplicationReturnPathStatus( &appstate );

    EPGE_DBG(("natConnectPSTNReturnPath -> called APIOfsGetApplicationReturnPathStatus, status = %d, appstate = %d ", status, appstate));
#if 0 /*Should not return error if return path is already active*/
    if (status==OK)
    {
        if (appstate==APP_RETURN_PATH_ACTIVE)
        {
            rc = (jint) -1; /* return path is already active */
        } else {
	#endif
			status = APIOfsGetInterfaceAvailability(IP_IF_ETHERNET,&IsAvailable,&RetAccessState);
			EPGE_DBG(("natConnectPSTNReturnPath -> called APIOfsGetInterfaceAvailability(IP_IF_ETHERNET), status = %d IsAvailable = %d RetAccessState = %d\n", status, IsAvailable, RetAccessState));
		  	if(status != OK)
			{
				rc =(jint) -1;
			}
			else
			{
            status = APIOfsEstablishConnection();
            EPGE_DBG(("natConnectPSTNReturnPath -> called APIOfsEstablishConnection, status = %d", status));

            if (status == OK)
            {
				APISetPSTNConnectionStatus(FALSE);
					if( !(IsAvailable) || (RetAccessState != OFS_IF_AVAILABLE))
					{
						APISetPSTNRequestStatus(TRUE);
					}
					else
					{
						EPGE_DBG(("natConnectPSTNReturnPath-->ethernet is avilable ..Connecting thru IP \n"));
					}
                rc = 0;
            	}
				else
	            {
                rc = (jint)status;
            }
        }
#if 0
    } else {
        /* failed to get return path status */
        rc = (jint)status;
    }

#endif

    EPGE_DBG(("natConnectPSTNReturnPath  -> status = %d, rc = %d", status, rc));

#endif
    EPGE_EXIT_DBG((" ReturnPathConnection_natConnectPSTNReturnPath "));

	return rc;

}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_natGetAvailbleReturnPath
 *  Description   : Java Native - Get the available return path
 *
 *  Arguments     : env		Java Context
 *
 *
 *  Returns       : RETURNPATH_ETHERNET if ethernet available
 					RETURNPATH_PSTN if modem available
 					-1 on error
 *
******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_natGetAvailableReturnPath(NatEnv* env, jclass thisClass)
{
#ifdef ITVE_HYBRID_RETURNPATH
	jint   rc	=	(jint)ERROR;
	STATUS retstatus = 0;
	BOOLEAN IsAvailable = 0;
	ULONG RetAccessState = 0;

    EPGE_ENTRY_DBG((" ReturnPathConnection_natGetAvailableReturnPath "));

    retstatus = APIOfsGetInterfaceAvailability(IP_IF_ETHERNET,&IsAvailable,&RetAccessState);
    EPGE_DBG(("natGetAvailableReturnPath -> called APIOfsGetInterfaceAvailability(IP_IF_ETHERNET), retstatus = %d, IsAvailable = %d, RetAccessState = %d",
            retstatus, IsAvailable, RetAccessState));

	if(retstatus != OK)
		rc = (jint) -1 ;
	else
	{
		if(IsAvailable)
		{
			/* Ethernet if INUSE/NOT CONFIGURED -- throw exception
						if NOT CONNECTED -- try for PSTN
	*/
			if((RetAccessState == OFS_IF_AVAILABLE)||
				(RetAccessState == OFS_IF_NOT_CONFIGURED)||
				(RetAccessState == OFS_IF_IN_USE)
				)
			{
				rc =  (jint) RETURNPATH_ETHERNET ;
				return rc;
			}
		}
		else
		{
			fEthernetRP_unavailable = 1;
		}
	}

#ifdef USE_INT_PSTN
	retstatus = APIOfsGetInterfaceAvailability(IP_IF_INT_PSTN,&IsAvailable,&RetAccessState);

    EPGE_DBG(("natGetAvailableReturnPath -> called APIOfsGetInterfaceAvailability(IP_IF_INT_PSTN), retstatus = %d, IsAvailable = %d, RetAccessState = %d",
        retstatus, IsAvailable, RetAccessState));

#endif  /* USE_INT_PSTN */

#ifdef USE_EXT_PSTN
    retstatus = APIOfsGetInterfaceAvailability(IP_IF_EXT_PSTN,&IsAvailable,&RetAccessState);

    EPGE_DBG(("natGetAvailableReturnPath -> called APIOfsGetInterfaceAvailability(IP_IF_EXT_PSTN), retstatus = %d, IsAvailable = %d, RetAccessState = %d",
        retstatus, IsAvailable, RetAccessState));

#endif  /* USE_EXT_PSTN */

	if(retstatus != OK)
		rc = (jint) -1 ;
	else
	{
		if(IsAvailable)
		{
			/* For PSTN - ANY state should be reflected to the application */
			if((RetAccessState == OFS_IF_AVAILABLE)||
				(RetAccessState == OFS_IF_NOT_CONFIGURED)||
				(RetAccessState == OFS_IF_NOT_CONNECTED) ||
				(RetAccessState == OFS_IF_IN_USE)
				)
			{
				rc =  (jint) RETURNPATH_PSTN ;
				return rc;
			}
		}
		else
		{
			/* Both the returnpath interfaces are not availabel, flag the application about it */
			if(fEthernetRP_unavailable)
			{
				/* Clear the condition */
				fEthernetRP_unavailable = 0;
				rc =  (jint) RETURNPATH_BOTH_UNAVAILABLE ;
			}
		}
	}

    EPGE_DBG(("natGetAvailableReturnPath -> fEthernetRP_unavailable = %d, rc = %d",
                fEthernetRP_unavailable, rc));

#else

    jint   rc   =   (jint)ERROR;

	EPGE_ENTRY_DBG((" ReturnPathConnection_natGetAvailableReturnPath "));

    rc = (jint) RETURNPATH_PSTN ;

    EPGE_DBG(("natGetAvailableReturnPath -> rc = %d", rc));

#endif

    EPGE_EXIT_DBG((" ReturnPathConnection_natGetAvailableReturnPath "));

	return rc ;

}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_natgetCommLinkState
 *  Description   : Java Native - Get the communication link status
 *
 *  Arguments     : env		Java Context
 *			    	: interfaceType : COMM_LINK_IF_TYPE
 * 			    	: deviceType : DEVICE_TYPE
 *
 *  Returns       : COMM_LINK_STATE {CONNECTED/NOT_CONNECTED/ERROR}
 *
******************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_net_ReturnPathConnection_natgetCommLinkState(NatEnv* env, jclass thisClass,jint interfaceType,jint deviceType)
{
	STATUS retstatus 			= ERROR;
	jint   rc					= (jint)ERROR;
	COMM_LINK_STATE link_state 	= COMM_LINK_ERROR;
	COMM_LINK_IF_TYPE comm_link_type = RETURNPATH_BOTH_UNAVAILABLE;

    EPGE_ENTRY_DBG((" ReturnPathConnection_natgetCommLinkState "));

	switch((int)interfaceType)
	{
		case RETURNPATH_RS232:
			comm_link_type = IP_IF_RS232;
			break;
		case RETURNPATH_CABLE:
			comm_link_type = IP_IF_CABLE;
			break;
		case RETURNPATH_PSTN:
		#ifdef USE_INT_PSTN
			comm_link_type = IP_IF_INT_PSTN;
		#endif  /* USE_INT_PSTN */
		#ifdef USE_EXT_PSTN
			comm_link_type = IP_IF_EXT_PSTN;
		#endif  /* USE_EXT_PSTN */
			break;
		case RETURNPATH_ETHERNET:
			comm_link_type = IP_IF_ETHERNET;
			break;
	}
	retstatus = APIOfsGetCommLinkState(comm_link_type,(UBYTE)deviceType,&link_state);
	if(retstatus == OK)
		rc = (jint)link_state ;

    EPGE_DBG(("natgetCommLinkState -> called APIOfsGetCommLinkState -> retstatus = %d, comm_link_type = %d, deviceType = %d, link_state = %d",
                retstatus, comm_link_type, deviceType, link_state));

    EPGE_EXIT_DBG((" ReturnPathConnection_natgetCommLinkState "));
    return rc;
}
#endif/*RETURN_PATH_SUPPORTED*/

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_net_ReturnPathConnection_isActive
 *  Description   : Java Native - check if the return path is active
 *
 *  Arguments     : env		Java Context
 *
 *  Returns       : Java:TRUE if the return path is up, or FALSE
 *
 ******************************************************************************/

NATEXPORT jboolean NATCALL Java_com_nds_core_net_ReturnPathConnection_isActive(NatEnv* env, jclass thisClass)
{
#if defined (RETURN_PATH_SUPPORTED)
	jboolean rc = (jboolean)0;
	STATUS status = ERROR;
	APP_RETURN_PATH_STATUS appstate;

    EPGE_ENTRY_DBG((" ReturnPathConnection_isActive "));

    status = APIOfsGetApplicationReturnPathStatus( &appstate );

    EPGE_DBG(("isActive -> called APIOfsGetApplicationReturnPathStatus  appstate = %d, status = %d",
            appstate, status ));

	if (status==OK)
	{
		if (appstate==APP_RETURN_PATH_ACTIVE)
		{
			rc = (jboolean)1;
		}
	}

    EPGE_EXIT_DBG((" ReturnPathConnection_isActive "));

	return rc;
#else
	return NAT_FALSE;
#endif
}


