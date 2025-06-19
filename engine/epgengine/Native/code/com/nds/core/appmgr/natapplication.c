/* ****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGEngine
*  Task/Module Name    :  Application Native implementation
*  File Name           :  natapplication.c
*  Author              :  harish Golla
*  Originated          :  harish Golla
*
*******************************************************************************/
#include "type.h"
#include "string.h"

#if API >= 40
    #include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_ieng.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#include "startup.h"
#endif
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "nat.h"
#include "natutil.h"
#include "appmgr.h"
#include "natapplication.h"

/* AppEngine */
#include "appbase.h"
#include "storage.h"
#include "system.h"
#ifdef FEATURE_APPSTORE
#include "appinfo.h"
#endif
/*For Logger*/
#include "applog.h"
#include "appmgrintent.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPMGR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* The type of bootjava "A_"pplication currently running */
typedef enum
{
    A_NONE  = 0,
    A_EPG   = 1,
    A_ITV   = 2
} APPLICATION_TYPE;


typedef enum _APPENGINETYPE
{
    LEGACY_HTML_ENGINE = 0,
    ADVANCED_HTML_ENGINE = 1,
    VM_ENGINE = 2
}APPENGINETYPE;

#ifdef FEATURE_OVERLAY_APP

/* For application state change callbacks */
static jobject      f_AppStateCallbackObj            = 0;
static  NAT_METHOD f_AppStateCallbackMeth = NULLVAL;

/* For application message callbacks */
static jobject		f_AppMessageCallbackObj     = 0;
static NAT_METHOD f_AppMessageCallbackMeth=NULLVAL;

/* For application property callbacks */
static jobject      f_AppPropertyCallbackObj            = 0;
static NAT_METHOD     f_AppPropertyCallbackMeth          = NULLVAL;

/* Java callback function for the message sent notifications */
static void NotifyJava_AppMessageHandler(APPMGR_APP_MESSAGE_DATA* message_data);

/* Java callback function for the message sent notifications */
static void NotifyJava_AppPropertyHandler(APPMGR_APPLICATION_HANDLE handle_id, APPMGR_OVERLAY_PROPERTY_TYPE property_type);
/* Serialising the Application info into java application object */
static  STATUS SerialiseApplicationInfoObj(NatEnv * env, jobject jApp, APPMGR_APPLICATION_INFO* app_info);
#ifdef FEATURE_APPSTORE
/* Getting the control field from PAIT */
static USHORT GetApplicationControlInfo(void* env, jstring jCurrServiceURL, ApplicationInfo* appInfo);
#endif
static NatEnv* gEnv = NULL;
/* deserialising from the graphic input and output window objects */
static STATUS DeSerialiseRectangleObj(_in_ NatEnv *env, _in_ jobject jObjInputWindow, _in_ jobject jObjOutputWindow, _out_ APPMGR_CB_OVERLAY_PROPERTIES* appmgr_overlay_properties);
#ifdef FEATURE_CMAF
static APPMGR_WI_STATUS WebIntentResponseListener(UBYTE *jsonstring, INTENT_STATUS status, void *extradata);
static APPMGR_WI_STATUS WebIntentRequestListener(UBYTE *jsonstring, ULONG length);
#endif
NATEXPORT void NATCALL NATAPPMGR_natSetApplicationStateChangeHandlerCallback(NatEnv* env, jclass thisClass, jobject jObjAppCallBack)
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
	gEnv=env;

    if ((env == NULL) || (jObjAppCallBack == 0))
    {
        if( f_AppStateCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT((Envcast)env,f_AppStateCallbackObj);
        }
        f_AppStateCallbackObj             = 0;
	 f_AppStateCallbackMeth            = NULLVAL;
    }
    else
    {
		clsp=NAT_GET_OBJCLASSREF(env, jObjAppCallBack);
		if(clsp != NULL)
		{
			f_AppStateCallbackObj     = jObjAppCallBack;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_AppStateCallbackMeth = NAT_GET_METHOD(env, clsp,meth_index, "notifyAppStateChange", "(III)V");
			if(f_AppStateCallbackObj != (jobject)0)
			{
				f_AppStateCallbackObj = NAT_SET_PERSIST_OBJECT((Envcast)env, f_AppStateCallbackObj);
			}
			gEnv=env;
		}
		else
		{
			if( f_AppStateCallbackObj != 0)
			{
				NAT_CLEAR_PERSIST_OBJECT((Envcast)env,f_AppStateCallbackObj);
			}
			f_AppStateCallbackObj             = 0;
			f_AppStateCallbackMeth            = NULLVAL;
		}
	}
}

NATEXPORT void NATCALL NATAPPMGR_natSetApplicationMessageHandlerCallback(NatEnv* env, jclass thisClass, jobject jObjMessageAppCallBack)
{
	int meth_index =0;
	NAT_CLASSREF clsp=NULLVAL;
	APP_TAG    microchai_app_tag    =  MicroChai_GetApplicationEngineTag();

	if ((env == NULL) || (jObjMessageAppCallBack == 0))
	{
		if( f_AppMessageCallbackObj != 0)
		{
			NAT_CLEAR_PERSIST_OBJECT(env,f_AppMessageCallbackObj);
		}
		f_AppMessageCallbackObj					= 0;
		f_AppMessageCallbackMeth				= NULLVAL;

		APPMGRRegisterApplicationMessageHandler(microchai_app_tag, NULL);
	}
	else
	{
		clsp=NAT_GET_OBJCLASSREF(env,jObjMessageAppCallBack);
		if(clsp != NULL)
		{
			f_AppMessageCallbackObj     = jObjMessageAppCallBack;
			gEnv=env;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_AppMessageCallbackMeth = NAT_GET_METHOD(env, clsp,meth_index, "notifyAppMessage", "(ILjava/lang/String;III)V");
			if(f_AppMessageCallbackObj != (jobject)0)
			{
				f_AppMessageCallbackObj	 = NAT_SET_PERSIST_OBJECT(env,f_AppMessageCallbackObj);
			}
			APPMGRRegisterApplicationMessageHandler(microchai_app_tag, (APPENG_MESSAGE_NOTIFY_HANDLER)NotifyJava_AppMessageHandler);
#ifdef FEATURE_CMAF
			APPMGRRegisterWebIntentListenerForVMEngine(WebIntentRequestListener);
#endif
		}
		else
		{
			if( f_AppMessageCallbackObj != 0)
			{
				NAT_CLEAR_PERSIST_OBJECT(env,f_AppMessageCallbackObj);
			}
			f_AppMessageCallbackObj					= 0;
			f_AppMessageCallbackMeth				= NULLVAL;
			APPMGRRegisterApplicationMessageHandler(microchai_app_tag, NULL);
		}
	}
}

NATEXPORT void NATCALL NATAPPMGR_natSetApplicationPropertyUpdateHandlerCallback(NatEnv* env, jclass thisClass, jobject jObjAppPropertyCallBack)
{
    int meth_index =0;
    NAT_CLASSREF   clsp       = NULLVAL;
    APP_TAG    microchai_app_tag =  MicroChai_GetApplicationEngineTag();

    if ((env == NULL) || (jObjAppPropertyCallBack == 0))
    {
        if( f_AppPropertyCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_AppPropertyCallbackObj);
        }
        f_AppPropertyCallbackObj             = 0;
        f_AppPropertyCallbackMeth            = NULLVAL;
    }
    else
    {
        clsp                 = 		NAT_GET_OBJCLASSREF(env, jObjAppPropertyCallBack);
	if(clsp != NULLVAL)
	{
	        f_AppPropertyCallbackObj     = jObjAppPropertyCallBack;
		gEnv=env;
#ifndef FEATURE_STANDARD_JNI
		meth_index = clsp->first_method_index;
#endif
	        f_AppPropertyCallbackMeth    = NAT_GET_METHOD(env, clsp, meth_index,"notifyAppPropertyUpdate","(II)V");
	        f_AppPropertyCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_AppPropertyCallbackObj);
	}
    }
    APPMGRRegisterApplicationPropertyChangeHandler(microchai_app_tag, (APPMGR_PROPERTY_CHANGE_HANDLER) NotifyJava_AppPropertyHandler);
}
/* Called by platform code on shutdown */
void     com_nds_core_appmgr_shutdown( void )
{
    APP_TAG    microchai_app_tag =  MicroChai_GetApplicationEngineTag();

    f_AppStateCallbackObj             = 0;
    f_AppStateCallbackMeth            = NULLVAL;
    APPMGRRegisterApplicationStateChangeHandler(microchai_app_tag, NULL);

    f_AppMessageCallbackObj					= 0;
    f_AppMessageCallbackMeth				= NULLVAL;
	gEnv = NULL;
    APPMGRRegisterApplicationMessageHandler(microchai_app_tag, NULL);

    f_AppPropertyCallbackObj                = 0;
    f_AppPropertyCallbackMeth               = NULLVAL;
    APPMGRRegisterApplicationPropertyChangeHandler(microchai_app_tag, NULL);
}

NATEXPORT jboolean NATCALL NATAPPMGR_natGetApplicationObject(NatEnv* env, jclass thisClass, jobject jObjApplication)
{
    STATUS status								= ERROR;
    APPMGR_APPLICATION_INFO app_info			= {{0}, 0};
    JNI_APPMGR_APPLICATION_INFO_OBJREF jni_app_info	= NULLVAL;
    if (jObjApplication != 0)
    {

	 jni_app_info =(JNI_APPMGR_APPLICATION_INFO_OBJREF) NAT_GET_OBJREF(env, jObjApplication);


        if (jni_app_info != NULLVAL)
        {
	     status=APPMGRGetApplicationInfo(NAT_GET_INT(env, jni_app_info, handleID), &app_info);
            if (status == OK)
            {
                 status = SerialiseApplicationInfoObj(env, jObjApplication, &app_info);
            }
        }
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jint NATCALL NATAPPMGR_natGetApplicationState(NatEnv* env, jclass thisClass, jint jHandleID)
{
    STATUS status						= ERROR;
    APPMGR_APPLICATION_INFO app_info	= {{0}, 0};
    jint ret				= -1;

    status = APPMGRGetApplicationInfo(jHandleID, &app_info);
    if (status == OK)
    {
        ret = app_info.current_state;
    }

    return ret;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natSetApplicationFocus(NatEnv *env, jclass thisClass, jint jHandleID)
{
    STATUS status = ERROR;

    status = APPMGRApplicationSetFocus(jHandleID, TRUE);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natHideApplication(NatEnv *env, jclass thisClass, jint jHandleID, jint jFlags)
{
    STATUS status = ERROR;

    status = APPMGRMinimizeApplication(jHandleID);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natShowApplication(NatEnv *env, jclass thisClass,  jint jHandleID, jboolean jIsFocus)
{
    STATUS status = ERROR;

    status = APPMGRRestoreApplication(jHandleID, (BOOLEAN)jIsFocus);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natStartApplication(NatEnv *env, jclass thisClass, jint jHandleID, jboolean jIsFocus)
{
    STATUS status						= ERROR;
    APPMGR_APPLICATION_INFO   app_info	= {{0}, 0};

    status = APPMGRGetApplicationInfo(jHandleID, &app_info);
    if (status == OK)
    {
        status = APPMGRShowOverlayApplication(app_info.url, app_info.engine_type, jIsFocus);
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natTerminateApplication(NatEnv *env, jclass thisClass, jint jHandleID)
{
    STATUS status = ERROR;

    status = APPMGRExitApplication(jHandleID);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natTerminateApplicationProcess(NatEnv *env, jclass thisClass, jint jHandleID, jboolean jExitFlag)
{
    STATUS status = ERROR;

    status = APPMGRExitApplicationProcess(jHandleID,jExitFlag);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}


NATEXPORT jboolean NATCALL NATAPPMGR_natGetApplicationList(NatEnv* env, jclass thisClass,
                        jobjectArray jObjApplicationList, jint jStartIndex, jint jEndIndex,  jobject jObjFilter)
{
    STATUS status						= ERROR;
    jint appIndex						= 0;
    USHORT count						= 0;
    APPMGR_APPLICATION_INFO app_info	= {{0}, 0};
    APPMGR_APPLICATION_HANDLE app_handle_list[MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS] = {0};
    APPMGR_APPLICATION_FILTER app_filter = {0};

	JNI_APPMGR_APPLICATION_FILTER_OBJREF jni_app_filter   = NULLVAL ;
    if (jObjFilter != 0 && jObjApplicationList != 0)
    {

	 jni_app_filter = (JNI_APPMGR_APPLICATION_FILTER_OBJREF)NAT_GET_OBJREF(env, jObjFilter);

        if (jni_app_filter != NULLVAL)
        {

	        app_filter.filter_mask          = NAT_GET_INT(env, jni_app_filter, applicationFilterMask);
            app_filter.state_mask           = NAT_GET_INT(env, jni_app_filter, state);
            app_filter.type_mask            = NAT_GET_INT(env, jni_app_filter, type);
            app_filter.execution_mode_mask  = NAT_GET_INT(env, jni_app_filter,mode);

            status = APPMGRGetApplicationList(&app_filter, &count, app_handle_list);
        }
        if (status == OK)
        {
            for (appIndex = jStartIndex ; appIndex < jEndIndex ; appIndex++)
            {
                /* This should be inside loop because the jObjApplication reference will
                   refresh after every SerialiseApplicationInfoObj function call */
                status = APPMGRGetApplicationInfo(app_handle_list[appIndex], &app_info);
                if(status == OK && jObjApplicationList != 0)
                {
			  SerialiseApplicationInfoObj(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jObjApplicationList, appIndex), &app_info);
                }
            }
        }
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jint NATCALL NATAPPMGR_natGetApplicationListSize(NatEnv* env, jclass thisClass, jobject jObjFilter )
{
    USHORT count = 0;
    APPMGR_APPLICATION_HANDLE app_handle_list[MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS] = {0};
    APPMGR_APPLICATION_FILTER app_filter = {0};

    JNI_APPMGR_APPLICATION_FILTER_OBJREF jni_app_filter   = NULLVAL ;
    if (jObjFilter != 0)
    {

	 jni_app_filter = (JNI_APPMGR_APPLICATION_FILTER_OBJREF)NAT_GET_OBJREF(env, jObjFilter);

	  if (jni_app_filter != NULLVAL)
        {
            app_filter.filter_mask          		= NAT_GET_INT(env, jni_app_filter, applicationFilterMask);
            app_filter.state_mask           		= NAT_GET_INT(env, jni_app_filter, state);
            app_filter.type_mask            		= NAT_GET_INT(env, jni_app_filter, type);
            app_filter.execution_mode_mask  	= NAT_GET_INT(env, jni_app_filter,mode);

            APPMGRGetApplicationList(&app_filter, &count, app_handle_list);
        }
    }

    return (jint)count;
}

#ifdef FEATURE_APPSTORE
NATEXPORT jboolean NATCALL NATAPPMGR_natCreateApplicationFromAppInfo(NatEnv* env, jclass thisClass, jstring jURL, jstring jCurrServiceURL, jobject jInputWindow, jobject jOutputWindow, jboolean jForceCreate, jobject jAppDataObj, jobject jAppInfo, jboolean considerAppInfo, jint jEngineType)
{
    STATUS status		    = ERROR;
    UBYTE *application_url	= NULL;
    USHORT 	length			=	0;
    APPMGR_CB_OVERLAY_PROPERTIES overlay_application_data = {0};

    if (CollapseJavaStringToANSI(env, jURL) != -1)
    {
        if (APIStrLen (tempStringBuffer, &length) == OK)
        {
            application_url = PDalloc((u32)length+1);
            if (application_url != NULL)
            {
                if (APIStrCpy(application_url, tempStringBuffer) == OK)
                {
                    overlay_application_data.url = application_url;

                    if(DeSerialiseRectangleObj(env, jInputWindow, jOutputWindow, &overlay_application_data) != OK)
                    {
                    	    EPGE_DBG(("NATAPPMGR_natCreateApplication -> DeSerialiseRectangleObj failed"));
                    }

                      overlay_application_data.overlay_properties.engine_type = (APPMGR_ENGINE_TYPE)jEngineType;
                      overlay_application_data.overlay_properties.appData = (void *)jAppDataObj;

		      if ( considerAppInfo == (jboolean)0 )
                    {
                        overlay_application_data.valid_overlay_properties = FALSE;
                    }
                    else
                    {
                        ApplicationInfo** appInfo = (ApplicationInfo**)NAT_GET_OBJREF(env,jAppInfo);
                        overlay_application_data.valid_overlay_properties = TRUE;
                        overlay_application_data.overlay_properties.application_id = (*appInfo)->appID;
                        overlay_application_data.overlay_properties.provider_id = (*appInfo)->providerID;
                        overlay_application_data.overlay_properties.is_service_bound = (BOOLEAN)(*appInfo)->signallingData.servicebound;

			            if(GetApplicationControlInfo(env, jCurrServiceURL, *appInfo) == CONTROL_AUTO_START)
			            {
			   	            EPGE_DBG(("full screen FALSE"));
			   	            overlay_application_data.overlay_properties.is_full_screen = FALSE;
			            }
			            else
			            {
			   	            EPGE_DBG(("full screen TRUE"));
			   	            overlay_application_data.overlay_properties.is_full_screen = TRUE;
			            }
                    }
					/*Protect jAppDataObj before it is accosiated to java application layer*/
					if(jAppDataObj != 0)
					{
						jAppDataObj = NAT_SET_PERSIST_OBJECT(env, jAppDataObj);
					}
					status = APPMGRLaunchOverlayApplication(&overlay_application_data, jForceCreate);
                }
                /* Freeing the url memory */
                PDfree(application_url);
            }
        }
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}
#endif

NATEXPORT jboolean NATCALL NATAPPMGR_natCreateApplication(NatEnv* env, jclass thisClass, jstring jURL,  jobject jInputWindow, jobject jOutputWindow, jboolean jForceCreate, jobject jAppDataObj, jint jEngineType)
{
    STATUS status		    = ERROR;
    UBYTE *application_url	= NULL;
    USHORT 	length			=	0;
    APPMGR_CB_OVERLAY_PROPERTIES overlay_application_data = {0};

    if (CollapseJavaStringToANSI(env, jURL) != -1)
    {
        if (APIStrLen (tempStringBuffer, &length) == OK)
        {
            application_url = PDalloc((u32)length+1);
            if (application_url != NULL)
            {
                if (APIStrCpy(application_url, tempStringBuffer) == OK)
                {

                    if(DeSerialiseRectangleObj(env, jInputWindow, jOutputWindow, &overlay_application_data) != OK)
                    {
                    	    EPGE_DBG(("NATAPPMGR_natCreateApplication -> DeSerialiseRectangleObj failed"));
                    }

                    overlay_application_data.url = application_url;
                    overlay_application_data.overlay_properties.appData = (void *)jAppDataObj;
                    overlay_application_data.valid_overlay_properties = FALSE;
                    overlay_application_data.overlay_properties.engine_type = (APPMGR_ENGINE_TYPE)jEngineType;
                    /*Protect jAppDataObj before it is accosiated to java application layer*/
                    if(jAppDataObj != 0)
                    {
						jAppDataObj = NAT_SET_PERSIST_OBJECT(env, jAppDataObj);
                    }
                    status = APPMGRLaunchOverlayApplication(&overlay_application_data, jForceCreate);
                }
                /* Freeing the url memory */
                PDfree(application_url);
            }
        }
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

#ifdef FEATURE_CMAF

static APPMGR_WI_STATUS WebIntentResponseListener(UBYTE *jsonstring, INTENT_STATUS status, void *extradata)
{
	jstring messagePayload  = 0;

	EPGE_DBG(("WebIntentResponseListener : json = %s ", jsonstring));
	if ( f_AppMessageCallbackMeth != NULLVAL )
	{
		EPGE_DBG(("WebIntentResponseListener : Making java callback"));
		messagePayload = JavaStringFromCByteArray(gEnv, jsonstring);
		CALL_VOID_METHOD_NPARAMS(gEnv, f_AppMessageCallbackMeth, f_AppMessageCallbackObj, 0x04, 6,
				APPLICATION_MESSAGE_TYPE_WEBINTENT_RESPONSE,
				extradata, messagePayload, 0, 0, 0);
	}
	return APPMGR_WI_STATUS_OK;
}


static APPMGR_WI_STATUS WebIntentRequestListener(UBYTE *jsonstring, ULONG length)
{
	jstring messagePayload  = 0;

	EPGE_DBG(("WebIntentRequestListener : json = %s ", jsonstring));
	if ( f_AppMessageCallbackMeth != NULLVAL )
	{
		messagePayload = JavaStringFromCByteArray(gEnv, jsonstring);
		EPGE_DBG(("WebIntentRequestListener : Making java call back"));
		CALL_VOID_METHOD_NPARAMS(gEnv, f_AppMessageCallbackMeth, f_AppMessageCallbackObj, 0x04, 6,
				APPLICATION_MESSAGE_TYPE_WEBINTENT_REQUEST,
				0, messagePayload, 0, 0, 0);
	}
	return APPMGR_WI_STATUS_OK;
}
#endif

NATEXPORT jboolean NATCALL Java_com_nds_core_appmgr_Application_natSendMessage(NatEnv * env, jclass cls, jobject msg)
{
	jboolean ret = NAT_FALSE;
#ifdef FEATURE_CMAF
	JNI_APPMGR_MESSAGE_INFO_OBJREF jni_msg = NULLVAL;
	Intent *intent = NULL;
	ULONG handle = 0;
	UBYTE *response = NULL;
	INTENT_STATUS status;

	do{
		if((jni_msg = (JNI_APPMGR_MESSAGE_INFO_OBJREF) NAT_GET_OBJREF(env, msg)) == NULLVAL)
        {
			EPGE_DBG(("natSendMessage : Object reference is NULL"));
			break;
        }
		if(CollapseJavaStringToANSI(env, jni_msg->messagePayload) == -1)
		{
			EPGE_DBG(("natSendMessage : message is NULL"));
			break;
		}
		if(jni_msg->messageType == APPLICATION_MESSAGE_TYPE_WEBINTENT_REQUEST)
		{
			EPGE_DBG(("natSendMessage : Its a webIntent request"));
			if(APPMGRConvertApplicationMessageToWIRequest(tempStringBuffer, &intent) != APPMGR_WI_STATUS_OK)
			{
				EPGE_DBG(("natSendMessage : parsing WebIntent request failed "));
			break;
			}
			if(APPMGRSendWebIntent(intent,(ULONG *) (&jni_msg->messageID), WebIntentResponseListener) == APPMGR_WI_STATUS_OK )
			{
				EPGE_DBG(("natSendMessage : Sending Web Intent Success..!!"));
				ret = NAT_TRUE;
			}
			APPMGRDeleteIntent(intent);
		}
		else
		{
			if(APPMGRConvertApplicationMessageToWIResponse( tempStringBuffer, &handle , &response, &status) != APPMGR_WI_STATUS_OK)
			{
				EPGE_DBG(("natSendMessage : parsing web intent response failed"));
				break;
			}
			if(APPMGRSendWebIntentResponse(response, handle, status) == APPMGR_WI_STATUS_OK)
			{
				EPGE_DBG(("natSendMessage : Sending Web Intent Response Success..!!"));
				ret = NAT_TRUE;
			}
			if(response)
			{
				APIFree(response);
			}
		}
	}while(0);
#endif
	return ret;
}






NATEXPORT jboolean NATCALL NATAPPMGR_natSendApplicationMessage(NatEnv* env, jclass thisClass, jint jReceiverHandleID, jbyteArray jMessagePayload )
{
    STATUS status		= ERROR;
    jsize message_size	= (jsize)NAT_GET_ARRAY_LEN(env, jMessagePayload );
    UBYTE *message		= APIMalloc(message_size);
    if (jMessagePayload != 0 && message != NULL)
    {
        JavaByteArrayToCUBYTEArray(env, jMessagePayload, message, message_size);
        /* The sender application identifcation should be handled by application Engine */
        status = APPMGRApplicationSendMessage(jReceiverHandleID, APPMGR_DEFAULT_EPG_APPLICATION_HANDLE, message, message_size);
        APIFree(message);
    }

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natDestroyMessage(NatEnv* env, jclass thisClass, jint jMessageID )
{
    STATUS status = ERROR;

    status = APPMGRApplicationDestroyMessage((ULONG)jMessageID);

    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natIsEngineAvailableForURL (NatEnv* env, jclass thisClass, jstring jURL, jint jEngineType)
{
    STATUS status		    = ERROR;
    UBYTE *application_url	= NULL;
    USHORT 	length			=	0;

    if (CollapseJavaStringToANSI(env, jURL) != -1)
    {
        if (APIStrLen (tempStringBuffer, &length) == OK)
        {
            application_url = PDalloc((u32)length+1);
            if (application_url != NULL)
            {
                if (APIStrCpy(application_url, tempStringBuffer) == OK)
                {
                    if (APPMGRIsEngineAvailableForURL(application_url, jEngineType) == TRUE)
                    {
                        status = OK;
                    }
                }
                PDfree(application_url);
            }
        }
    }
    return (status == OK) ? NAT_TRUE : NAT_FALSE;
}

/* ****************************************************************************
*  getting the callback method (The first method of app handler)
*  and calling the call back method
******************************************************************************
*/

static void NotifyJava_AppMessageHandler(APPMGR_APP_MESSAGE_DATA* message_data)
{
    jstring     	messagePayload 	= 0;

    /* make sure there are listeners */
    if ( f_AppMessageCallbackMeth != NULLVAL )
    {
        messagePayload = JavaStringFromCByteArray(gEnv, message_data->message_payload);
        /* Call the callback method of the object registered earlier */

	 CALL_VOID_METHOD_NPARAMS(gEnv, f_AppMessageCallbackMeth, f_AppMessageCallbackObj, 0x04, 6,
							   APPLICATION_MESSAGE_TYPE_NORMAL,
                                                           message_data->message_id,
                                                           messagePayload,
                                                           message_data->message_size,
                                                           message_data->sender_application_id,
                                                           message_data->sender_provider_id);

    }
    else
    {
        /*if there are no listeners registerd destroy the message in message queue*/
        APPMGRApplicationDestroyMessage(message_data->message_id);
    }

}

/* ****************************************************************************
*  Calls the respectvie first method of the app handler
*******************************************************************************/
void NotifyJava_AppStateChangeHandler(APPMGR_APPLICATION_HANDLE handle_id, APPMGR_APP_STATE previous_state, APPMGR_APP_STATE current_state)
{

    APPMGR_APPLICATION_INFO app_info = {{0}};
    STATUS status = ERROR;

    if (f_AppStateCallbackMeth != NULLVAL)
    {
        /* Call the callback method of the object registered earlier */
	 CALL_VOID_METHOD_NPARAMS(gEnv, f_AppStateCallbackMeth, f_AppStateCallbackObj, 0, 3, handle_id, previous_state, current_state);
    }

	if((current_state == APPMGR_APP_STATE_DESTROYED) || (current_state == APPMGR_APP_STATE_FAILED))
	{
		/*clear the persistent flag now - The application is destroyed/failed */
		status = APPMGRGetApplicationInfo(handle_id, &app_info);
		if (status == OK)
		{
			if(app_info.appData != NULL)
			{
				NAT_CLEAR_PERSIST_OBJECT(gEnv, (jobject)app_info.appData);
			}
		}
	}

}

static void NotifyJava_AppPropertyHandler(APPMGR_APPLICATION_HANDLE handle_id, APPMGR_OVERLAY_PROPERTY_TYPE property_type)
{
    /* make sure there are listeners */
    if ( f_AppPropertyCallbackMeth != NULLVAL )
    {
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS( gEnv, f_AppPropertyCallbackMeth,
                                        f_AppPropertyCallbackObj,
                                        0,   /* refs mask */
                                        2,   /* num params */
                                        handle_id,
                                        property_type);
    }
}

/* Serialising the Application info into java application object */
static STATUS SerialiseApplicationInfoObj(NatEnv* env, jobject jObjApplication, APPMGR_APPLICATION_INFO *app_info)
{
   JNI_APPMGR_APPLICATION_INFO_OBJREF jni_app_info = NULLVAL;
    STATUS status		= ERROR;
    jstring tempUri 	= 0;

    tempUri    = 	JavaStringFromCByteArray(env, app_info->url);
    jni_app_info = (JNI_APPMGR_APPLICATION_INFO_OBJREF)NAT_GET_OBJREF(env, jObjApplication);

    if (jni_app_info != NULLVAL)
    {
	NAT_SET_OBJECT(env, jni_app_info, appData, "Ljava/lang/Object;", (jobject)app_info->appData);
	NAT_SET_OBJECT(env, jni_app_info, uri,"Ljava/lang/String;",tempUri );
	NAT_SET_INT(env,jni_app_info,excutionMode,app_info->default_application);
	NAT_SET_INT(env,jni_app_info,applicationType,app_info->is_service_bound);
	NAT_SET_INT(env,jni_app_info,handleID,app_info->application_handle);
	NAT_SET_INT(env,jni_app_info,x,app_info->overlay_rect.x);
	NAT_SET_INT(env,jni_app_info,y,app_info->overlay_rect.y);
	NAT_SET_INT(env,jni_app_info,width,app_info->overlay_rect.width);
	NAT_SET_INT(env,jni_app_info,height,app_info->overlay_rect.height);
	NAT_SET_INT(env,jni_app_info,applicationID,app_info->application_id);
	NAT_SET_INT(env,jni_app_info,providerID,app_info->provider_id);
	NAT_SET_BOOLEAN(env, jni_app_info, isFullScreen,app_info->is_full_screen);

        status  = OK;
    }

    return status;
}

static STATUS DeSerialiseRectangleObj(_in_ NatEnv *env, _in_ jobject jObjInputWindow, _in_ jobject jObjOutputWindow, _out_ APPMGR_CB_OVERLAY_PROPERTIES* appmgr_overlay_properties)
{
	STATUS status = OK;

	JNI_APPMGR_APPWINDOW_OBJREF appmgr_inputrect = NULLVAL;
	JNI_APPMGR_APPWINDOW_OBJREF appmgr_outputrect = NULLVAL;

	if(jObjOutputWindow != 0)
	{
		appmgr_outputrect = (JNI_APPMGR_APPWINDOW_OBJREF)NAT_GET_OBJREF(env, jObjOutputWindow);

		if(appmgr_outputrect != NULLVAL)
		{
			appmgr_overlay_properties->overlay_properties.overlay_output_rect.x 		= (USHORT)NAT_GET_INT(env, appmgr_outputrect, x);
			appmgr_overlay_properties->overlay_properties.overlay_output_rect.y 		= (USHORT)NAT_GET_INT(env, appmgr_outputrect, y);
			appmgr_overlay_properties->overlay_properties.overlay_output_rect.width 	= (USHORT)NAT_GET_INT(env, appmgr_outputrect, width);
			appmgr_overlay_properties->overlay_properties.overlay_output_rect.height 	= (USHORT)NAT_GET_INT(env, appmgr_outputrect, height);
		}
		else
		{
			EPGE_DBG(("NATAPPMGR_natCreateApplication -> invalid output rect obj pointer"));
		}

		EPGE_DBG(("NATAPPMGR_natCreateApplication -> OutputWindow passed by EPG (%d, %d, %d, %d)\n", \
							   appmgr_overlay_properties->overlay_properties.overlay_output_rect.x,\
							   appmgr_overlay_properties->overlay_properties.overlay_output_rect.y,\
							   appmgr_overlay_properties->overlay_properties.overlay_output_rect.width,\
							   appmgr_overlay_properties->overlay_properties.overlay_output_rect.height));
	}
	else
	{
		EPGE_DBG(("NATAPPMGR_natCreateApplication -> OutputWindow NOT passed by EPG"));
	}

	if(jObjInputWindow != 0)
	{
		appmgr_inputrect = (JNI_APPMGR_APPWINDOW*)GET_OBJPTR(env, jObjInputWindow);

		if(appmgr_inputrect != NULL)
		{
			appmgr_overlay_properties->overlay_properties.overlay_input_rect.x 		= (USHORT)NAT_GET_INT(env, appmgr_inputrect, x);
			appmgr_overlay_properties->overlay_properties.overlay_input_rect.y 		= (USHORT)NAT_GET_INT(env, appmgr_inputrect, y);
			appmgr_overlay_properties->overlay_properties.overlay_input_rect.width 	= (USHORT)NAT_GET_INT(env, appmgr_inputrect, width);
			appmgr_overlay_properties->overlay_properties.overlay_input_rect.height = (USHORT)NAT_GET_INT(env, appmgr_inputrect, height);
		}
		else
		{
			EPGE_DBG(("NATAPPMGR_natCreateApplication -> invalid input rect obj pointer"));
		}

		EPGE_DBG(("NATAPPMGR_natCreateApplication -> InputWindow passed by EPG (%d, %d, %d, %d)\n", \
							   appmgr_overlay_properties->overlay_properties.overlay_input_rect.x,\
							   appmgr_overlay_properties->overlay_properties.overlay_input_rect.y,\
							   appmgr_overlay_properties->overlay_properties.overlay_input_rect.width,\
							   appmgr_overlay_properties->overlay_properties.overlay_input_rect.height));
	}
	else
	{
		EPGE_DBG(("NATAPPMGR_natCreateApplication -> InputWindow NOT passed by EPG"));
	}

	return status;
}
#ifdef FEATURE_APPSTORE
/* Getting the control field from PAIT */
static USHORT GetApplicationControlInfo(void* env, jstring jCurrServiceURL, ApplicationInfo* appInfo)
{
    UBYTE* service_url = NULL;
      USHORT length = 0;
   USHORT count= 0;
   USHORT control = 0;

      if(jCurrServiceURL != 0)
      {
	   if(CollapseJavaStringToANSI(env, jCurrServiceURL) != -1)
	   {
	   	 if (APIStrLen (tempStringBuffer, &length) == OK)
	   	 {
		 	service_url = PDalloc((u32)length+1);
	   	 }
		 if(service_url != NULL)
		 {
		 	if (APIStrnCpy(service_url, tempStringBuffer, length) == OK)
		 	{
				service_url[length-1] = '\0';

				for(count= 0; count < appInfo->signallingData.numServiceSpecificData; count++)
				{
					if(0 == strcmp((const char*)service_url, (const char*)appInfo->signallingData.serviceSpecificData[count].URI))
					{
						control = appInfo->signallingData.serviceSpecificData->control; /* assumption - this value will not be zero (either 1 or 2). */
						EPGE_DBG(("GetApplicationControlInfo -> taking service specific control field: %d", control));
						break;
					}
				}

				if(!control)
				{
					control = appInfo->signallingData.control; /* taking default control info */
					EPGE_DBG(("GetApplicationControlInfo -> taking default control field: %d", control));
				}
		 	}
		 }
	   }
      }
      else
      {
	   control = appInfo->signallingData.control; /* taking default control info */
	   EPGE_DBG(("GetApplicationControlInfo -> service url not specified. taking default control field: %d", control));
      }

      return control;
}
#endif /* FEATURE_APPSTORE */
#endif /*FEATURE_OVERLAY_APP */

NATEXPORT void NATCALL NATAPPMGR_natFillSenderId(NatEnv* env, jobject jThis )
{
    STATUS status = ERROR;
    APPLICATION_TYPE apptype = A_NONE;
    JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF jni_message_header;
    if(jThis != (jobject)0)
    {
	    jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, jThis);
	    EPGE_ENTRY_DBG(("NATAPPMGR_natFillSenderId"));

	    status = APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, &apptype);
	    if(status == OK)
	    {
	        if(apptype == A_EPG)
	        {
	            EPGE_DBG(("Message sender applications is EPG"));
		     NAT_SET_INT(env, jni_message_header, senderId, APP_ID_EPG);
	        }
	        else if(apptype == A_ITV)
	        {
	            EPGE_DBG(("Message sender applications is interactive application"));
		     NAT_SET_INT(env, jni_message_header, senderId, APP_ID_ITV);
	        }
	        else
	        {
	            EPGE_DBG(("Message sender applications is invalid application"));
		     NAT_SET_INT(env, jni_message_header, senderId, APP_ID_INVALID);
	        }
	    }
	    else
	    {
	        EPGE_DBG(("APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE) returned [%d], setting sender application id as invalid", status));
		 NAT_SET_INT(env, jni_message_header, senderId, APP_ID_INVALID);
	    }
    }
    EPGE_EXIT_DBG(("NATAPPMGR_natFillSenderId"));
}

static STATUS DeSerializeMessageHeaderObj(void* env, jobject jMsgHederObj, OFFLINE_MSG_HEADER *offline_message_header)
{
	STATUS status = ERROR;
	STATUS temp_status = OK;
	JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF jni_message_header;
	jstring temp_string_name = 0;
	jbyteArray temp_senderdata = 0;
	if(jMsgHederObj != (jobject)0)
	{
		jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, jMsgHederObj);
		if((jni_message_header != NULLVAL) && (offline_message_header != NULL))
		{
			temp_string_name = NAT_GET_OBJECT(env, jni_message_header, senderAppName, "Ljava/lang/String;");
			if( temp_string_name != (jobject)0)
			{
				JavaStringToCUBYTEArray(env, temp_string_name, offline_message_header->sender_app_name, MAX_NAME_STR_LEN);
			}
			temp_string_name = NAT_GET_OBJECT(env, jni_message_header, recieverAppName, "Ljava/lang/String;");
			if( temp_string_name!= (jobject)0)
			{
				JavaStringToCUBYTEArray(env, temp_string_name, offline_message_header->receiver_app_name, MAX_NAME_STR_LEN);
			}
			temp_string_name = NAT_GET_OBJECT(env, jni_message_header, messageName, "Ljava/lang/String;");
			if(temp_string_name != (jobject)0)
			{
				JavaStringToCUBYTEArray(env, temp_string_name, offline_message_header->msg_name, MAX_NAME_STR_LEN);
			}
			temp_senderdata = NAT_GET_OBJECT(env, jni_message_header, senderdata, "[B");
			if(temp_senderdata != (jobject)0)
			{

			    offline_message_header->sender_data_size = NAT_GET_ARRAY_LEN(env, temp_senderdata);

			    offline_message_header->sender_data = APIMalloc(offline_message_header->sender_data_size);
			    if(offline_message_header->sender_data != NULL)
			    {
			    		JavaByteArrayToCUBYTEArray(env, temp_senderdata, offline_message_header->sender_data,offline_message_header->sender_data_size);
			    }
			    else
			    {
			    		temp_status = ERROR;
					EPGE_DBG(("Failed to allocate memory for Sender's data"));
			    }
			}
			else
			{
			    offline_message_header->sender_data_size = 0;
			}

			offline_message_header->msg_priority		= 	NAT_GET_INT(env, jni_message_header, priority);
			offline_message_header->sender_id		= 	NAT_GET_INT(env, jni_message_header, senderId);
			offline_message_header->receiver_id		= 	NAT_GET_INT(env, jni_message_header, receiverId);
			offline_message_header->msg_size 		= 	(USHORT)NAT_GET_INT(env, jni_message_header, messageSize);

			if(temp_status == OK)
			{
				status = OK;
			}
		}
	}
	return status;
}

NATEXPORT jint NATCALL NATAPPMGR_natSendOffllineMessage(NatEnv* env, jclass thisClass, jobject jMessageHeader, jbyteArray payload )
{
    STATUS status = ERROR;
    STATUS temp_status = OK;

    OFFLINE_MSG_HEADER offline_message_header = {0};
    UBYTE *payloadCPtr = NULL;
    jsize payload_len = 0;
    EPGE_ENTRY_DBG(("NATAPPMGR_natSendOfllineMessage"));
    if(payload != (jobject)0)
    {
    	payload_len = NAT_GET_ARRAY_LEN(env, payload);
    }
    else
    {
    	payload_len = 0;
    }
    temp_status = DeSerializeMessageHeaderObj(env, jMessageHeader, &offline_message_header);
    if(temp_status == OK)
    {
	    if(payload != 0)
	    {
	         payloadCPtr = APIMalloc(NAT_GET_ARRAY_LEN(env, payload));
	         if(payloadCPtr != NULL)
	         {
	         	JavaByteArrayToCUBYTEArray(env, payload, payloadCPtr, payload_len);
	         }
	         else
	         {
	         	temp_status = ERROR;
	         	EPGE_DBG(("Failed to allocate memory for payload"));
	         }
	         offline_message_header.msg_size = payload_len;
	    }
	    else
	    {
		   offline_message_header.msg_size = 0;
	    }
	    if(temp_status == OK)
	    {
		    status = APISendOfflineMessage(&offline_message_header, payloadCPtr);
	    }
    }
    if(payloadCPtr != NULL) APIFree(payloadCPtr);
    if(offline_message_header.sender_data != NULL) APIFree(offline_message_header.sender_data);

    EPGE_EXIT_DBG(("NATAPPMGR_natSendOfllineMessage"));
    return status;
}

NATEXPORT jintArray NATCALL NATAPPMGR_natReadFilteredOfflineApplications(NatEnv* env, jclass thisClass, jobject jmessageFilter )
{
    STATUS status = ERROR;
    STATUS temp_status = OK;
    jintArray retIntArray = 0;
    USHORT msg_Ids[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    USHORT totalMsg = 0;
    UBYTE *senderAppNameCPtr = NULL;
    UBYTE *recieverAppNameCPtr = NULL;
    UBYTE *messageNameCPtr = NULL;
    jstring temp_string_name = 0;
    jint temp_string_len = 0;
    jint temp_filter_type = 0;
    JNI_APPMGR_MESSAGE_FILTER_OBJREF jni_message_filter = NULLVAL;
    EPGE_ENTRY_DBG(("NATAPPMGR_natReadFilteredOfflineApplications"));

	if(jmessageFilter != (jobject)0)
	{
	    jni_message_filter = (JNI_APPMGR_MESSAGE_FILTER_OBJREF)NAT_GET_OBJREF(env, jmessageFilter);
	    if(jni_message_filter != NULLVAL)
	    {
	    	 temp_filter_type = NAT_GET_INT(env, jni_message_filter, filterType);
	        switch(temp_filter_type)
	        {
	            case ALL_MSGS:
	            case MSG_PRIORITY:
	            case SENDER_ID:
	            case RECEIVER_ID:
	                status = APIReadOfflineMessages(temp_filter_type, (USHORT)NAT_GET_INT(env, jni_message_filter, filterValue), &(msg_Ids[0]), &totalMsg);
	                break;
	            case SENDER_APP_NAME:
			  temp_string_name = NAT_GET_OBJECT(env, jni_message_filter, senderAppName, "Ljava/lang/String;");
			  temp_string_len = NAT_GET_STRING_LEN(env, temp_string_name);
	                if(temp_string_name != (jstring)0)
	                {
	                     senderAppNameCPtr = APIMalloc(temp_string_len + 1);
				if(senderAppNameCPtr != NULL)
				{
		                    JavaStringToCUBYTEArray(env, temp_string_name, senderAppNameCPtr, temp_string_len);
				}
				else
				{
					 temp_status = ERROR;
					 EPGE_DBG(("Failed to allocate memory for sender app name"));
				}
	                }
	                else
	                {
	                    EPGE_DBG(("Sender Application name not specified"));
	                }
			  if(temp_status == OK)
			  {
	                	status = APIReadOfflineMessagesWithNames(temp_filter_type, senderAppNameCPtr, &(msg_Ids[0]), &totalMsg);
			  }
	                break;
	            case RECEIVER_APP_NAME:
			  temp_string_name = NAT_GET_OBJECT(env, jni_message_filter, recieverAppName, "Ljava/lang/String;");
			  temp_string_len = NAT_GET_STRING_LEN(env, temp_string_name);
	                if(temp_string_name != (jstring)0)
	                {
	                    recieverAppNameCPtr = APIMalloc(temp_string_len + 1);
			      if(recieverAppNameCPtr != NULL)
			      {
				    	 JavaStringToCUBYTEArray(env, temp_string_name, recieverAppNameCPtr, temp_string_len);
			      }
			      else
			      {
					 temp_status = ERROR;
					 EPGE_DBG(("Failed to allocate memory for receiver app name"));
			      }
	                }
	                else
	                {
	                    EPGE_DBG(("Receiver Application name not specified"));
	                }
			  if(temp_status == OK)
			  {
	                	status = APIReadOfflineMessagesWithNames(temp_filter_type, recieverAppNameCPtr, &(msg_Ids[0]), &totalMsg);
			  }
	                break;
	            case MESSAGE_NAME:
			  temp_string_name = NAT_GET_OBJECT(env, jni_message_filter, messageName, "Ljava/lang/String;");
			  temp_string_len = NAT_GET_STRING_LEN(env, temp_string_name);

	                if(temp_string_name != (jstring)0)
	                {
	                    messageNameCPtr = APIMalloc(temp_string_len + 1);
			      if(messageNameCPtr != NULL)
			      {
	                    		JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_message_filter, messageName,  "Ljava/lang/String;"), messageNameCPtr, temp_string_len);
			      }
			      else
			      {
					 temp_status = ERROR;
					 EPGE_DBG(("Failed to allocate memory for message name"));
			      }
	                }
	                else
	                {
	                    EPGE_DBG(("Message name not specified"));
	                }
			  if(temp_status == OK)
			  {
	                	status = APIReadOfflineMessagesWithNames(temp_filter_type, messageNameCPtr, &(msg_Ids[0]), &totalMsg);
			  }
	                break;
	            default:
	                EPGE_DBG(("UnSupported Filter Type [%d]", temp_filter_type));
	                break;
	        }
	    }
	}

    if(senderAppNameCPtr != NULL) APIFree(senderAppNameCPtr);
    if(recieverAppNameCPtr != NULL) APIFree(recieverAppNameCPtr);
    if(messageNameCPtr != NULL) APIFree(messageNameCPtr);
    if((status == OK) && (totalMsg != 0))
    {
        retIntArray = JavaIntArrayFromCShortArray(env, &(msg_Ids[0]), totalMsg);
    }
    else
    {
        EPGE_DBG(("No messages found!!!! status[%d] totalMsg[%d]", status, totalMsg));
    }

    EPGE_EXIT_DBG(("NATAPPMGR_natReadFilteredOfflineApplications"));
    return retIntArray;
}

#define ALLOCATE_AND_FILL_JAVA_STRING(a, b) \
{\
	if(strlen((const char*)offline_message_header.a) > 0)\
	{\
		jTempStr = allocateJavaStringFromDVBString(env, offline_message_header.a);\
		jni_offline_message = (JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, offlineMessageArray, i));\
		jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_offline_message, offlineApplicationMessageHeaderObj, "Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;"));\
		NAT_SET_OBJECT(env, jni_message_header, b,"Ljava/lang/String;",jTempStr);\
	}\
}\

NATEXPORT jint NATCALL NATAPPMGR_natFillOfflineApplicationMessages(NatEnv* env, jclass thisClass, jobjectArray offlineMessageArray)
{
    STATUS status = ERROR;
    STATUS temp_status = OK;
    UBYTE *payLoadCptr = NULL;
    ULONG payLoadSize = 0, senderdataSize = 0;
    USHORT numberOfOfflineMessages = 0,i = 0;
    OFFLINE_MSG_HEADER offline_message_header = {0};
    jstring jTempStr = 0;
    jbyteArray jtempByteArray = 0;
    jint jtempint = 0;
    EPGE_ENTRY_DBG(("NATAPPMGR_natFillOfflineApplicationMessages"));

    if(offlineMessageArray != 0)
    {
        numberOfOfflineMessages = NAT_GET_ARRAY_LEN(env, offlineMessageArray);
        for(i = 0; i < numberOfOfflineMessages; i++)
        {
            JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF jni_offline_message = (JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, offlineMessageArray, i));
            JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_offline_message, offlineApplicationMessageHeaderObj, "Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;"));
	     jtempint = NAT_GET_INT(env, jni_message_header, messageId);
            APIGetMsgPayloadSize((USHORT)jtempint, &payLoadSize);
            if(payLoadSize > 0)
            {
                payLoadCptr = APIMalloc(payLoadSize);
		  if(payLoadCptr == NULL)
		  {
			temp_status = ERROR;
			EPGE_DBG(("Failed to allocate memory for payLoadCptr"));
		  }
            }
            APIGetClientAdditionalHeaderData((USHORT)jtempint, &senderdataSize);
            if(senderdataSize > 0)
            {
                offline_message_header.sender_data = APIMalloc(senderdataSize);
		  if(offline_message_header.sender_data == NULL)
		  {
			temp_status = ERROR;
			EPGE_DBG(("Failed to allocate memory for sender data"));
		  }
            }
	     if(temp_status == OK)
	     {
            	  status = APIReadOfflineMessage((USHORT)jtempint , payLoadCptr, &offline_message_header);
	     }
            if(status == OK)
            {
                if(offline_message_header.msg_size > 0)
                {
                    jtempByteArray = JavaByteArrayFromCDataArray(env, payLoadCptr, offline_message_header.msg_size);
                    jni_offline_message = (JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, offlineMessageArray, i));
                    NAT_SET_OBJECT(env, jni_offline_message, messagePayload, "[B", jtempByteArray);
                }

                ALLOCATE_AND_FILL_JAVA_STRING(sender_app_name, senderAppName);
                ALLOCATE_AND_FILL_JAVA_STRING(receiver_app_name, recieverAppName);
                ALLOCATE_AND_FILL_JAVA_STRING(msg_name, messageName);
                if(offline_message_header.sender_data_size > 0)
                {
                    jtempByteArray = JavaByteArrayFromCDataArray(env, offline_message_header.sender_data, offline_message_header.sender_data_size);
                    jni_offline_message = (JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, offlineMessageArray, i));
                    jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_offline_message, offlineApplicationMessageHeaderObj, "Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;"));
		      NAT_SET_OBJECT(env, jni_message_header, senderdata,"[B", jtempByteArray);
                }

		  NAT_SET_INT(env, jni_message_header, senderId, offline_message_header.sender_id);
		  NAT_SET_INT(env, jni_message_header, receiverId, offline_message_header.receiver_id);
		  NAT_SET_INT(env, jni_message_header, priority, offline_message_header.msg_priority);
		  NAT_SET_INT(env, jni_message_header, messageSize, offline_message_header.msg_size);
            }
            else
            {
                EPGE_ERROR_DBG(("Error in fetching message data !!!!!"));
				if(payLoadCptr != NULL) APIFree(payLoadCptr);
				if(offline_message_header.sender_data != NULL) APIFree(offline_message_header.sender_data);
                break;
            }
			if(payLoadCptr != NULL) APIFree(payLoadCptr);
			if(offline_message_header.sender_data != NULL) APIFree(offline_message_header.sender_data);
			memset(&offline_message_header, 0, sizeof(OFFLINE_MSG_HEADER));
        }
    }
    else
    {
        EPGE_DBG(("Null object array"));
    }

    EPGE_EXIT_DBG(("NATAPPMGR_natFillOfflineApplicationMessages"));
    return status;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natDestroyOfflineMessage(NatEnv* env, jobject jThis, jint messageId)
{
    STATUS status = ERROR;
    jboolean rc = NAT_FALSE;
    EPGE_ENTRY_DBG(("NATAPPMGR_natDestroyMessage"));

    status = APIDeleteOfflineMessage((USHORT)messageId);
    if(status == OK)
    {
        rc = NAT_TRUE;
    }

    EPGE_EXIT_DBG(("NATAPPMGR_natDestroyMessage"));
    return rc;
}

NATEXPORT jboolean NATCALL NATAPPMGR_natReplaceMessageContent(NatEnv* env, jobject jThis, jbyteArray newContent)
{
    STATUS status = ERROR;
    STATUS temp_status = OK;
    jboolean rc = NAT_FALSE;
    UBYTE *newContentCPtr = NULL;
    USHORT payLoadSize = 0;
    JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF jni_offline_message = (JNI_APPMGR_OFFLINE_MESSAGE_INFO_OBJREF)NAT_GET_OBJREF(env, jThis);
    JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_offline_message, offlineApplicationMessageHeaderObj, "Lcom/nds/core/appmgr/OfflineApplicationMessageHeader;"));
    EPGE_ENTRY_DBG(("NATAPPMGR_natreplaceMessageContent"));


    if(newContent != 0)
    {
	 payLoadSize = NAT_GET_ARRAY_LEN(env, newContent);
        newContentCPtr = APIMalloc(payLoadSize);
	 if(newContentCPtr != NULL)
	 {
	       JavaByteArrayToCUBYTEArray(env, newContent, newContentCPtr, payLoadSize);
	 }
	 else
	 {
		temp_status = ERROR;
		EPGE_DBG(("Failed to allocate memory for newContentCPtr"));
	 }
    }

    if(temp_status == OK)
    {
    	 status = APIResetPayload((USHORT)NAT_GET_INT(env, jni_message_header, messageId) , newContentCPtr, payLoadSize);
    }
    if(status == OK)
    {
	if(newContent != (jobject)0)
	{
		NAT_SET_INT(env, jni_message_header, messageSize, (jint)payLoadSize);
	}
	else
	{
		NAT_SET_INT(env, jni_message_header, messageSize, 0);
	}

        rc = NAT_TRUE;
    }
    if(newContentCPtr) APIFree(newContentCPtr);

    EPGE_EXIT_DBG(("NATAPPMGR_natreplaceMessageContent"));
    return rc;
}

NATEXPORT void NATCALL NATAPPMGR_natReplaceheader(NatEnv* env, jobject jThis)
{
    OFFLINE_MSG_HEADER offline_message_header = {0};
    JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF jni_message_header = NULL;
    EPGE_ENTRY_DBG(("NATAPPMGR_natReplaceheader"));
    DeSerializeMessageHeaderObj(env, jThis, &offline_message_header);
    jni_message_header = (JNI_APPMGR_OFFLINE_MESSAGE_HEADER_OBJREF)NAT_GET_OBJREF(env, jThis);
    APIResetHeader((USHORT)NAT_GET_INT(env, jni_message_header, messageId), &offline_message_header);
    if(offline_message_header.sender_data != NULL) APIFree(offline_message_header.sender_data);

    EPGE_EXIT_DBG(("NATAPPMGR_natReplaceheader"));
}

NATEXPORT jint NATCALL NATAPPMGR_natGetApplicationEngineListSize(NatEnv* env, jclass thisClass)
{
    jint size = 0;

    EPGE_ENTRY_DBG(("NATAPPMGR_natGetApplicationEngineListSize"));

    // get number of registered engines from AppMgr
    size = APPMGRGetNumOfRegisteredEngines();
    EPGE_DBG(("NATAPPMGR_natGetApplicationEngineListSize -> size = %d", size));

    EPGE_EXIT_DBG(("NATAPPMGR_natGetApplicationEngineListSize"));

    return size;
}

/* NATAPPMGR_natGetApplicationEngineList */
NATEXPORT jboolean NATAPPMGR_natGetApplicationEngineList (NatEnv* env, jclass thisClass, jobjectArray jObjAppEngineList)
{
    jboolean rc = NAT_TRUE;
    jobject appengineObj = 0;
    USHORT size = 0;
    USHORT engineIdx = 0;
    JNI_APPMGR_APPENGINE_OBJREF appengine_objref = NULLVAL;
    APPMGR_REGISTERED_ENGINE enginelist[MAX_REGISTERED_ENGINES] = {{0,},{0,},{0,},{0,}};

    if(jObjAppEngineList)
    {
        // get registered engines from appmgr
        size = APPMGRGetRegisteredEngines(enginelist);
        EPGE_DBG(("NATAPPMGR_natGetApplicationEngineList -> size = %d", size));

        for(engineIdx = 0; engineIdx< size; engineIdx++)
        {
            appengineObj = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjAppEngineList, engineIdx);

            appengine_objref = (JNI_APPMGR_APPENGINE_OBJREF)NAT_GET_OBJREF(env, appengineObj);
            if(appengine_objref != NULLVAL)
            {
                if((enginelist[engineIdx].contentType == APPMGR_CONTENT_TYPE_HTML) &&
                    (enginelist[engineIdx].engineType == APPMGR_ENGINE_TYPE_LEGACY))
                {
                    NAT_SET_INT(env, appengine_objref, appEngineType, LEGACY_HTML_ENGINE);
                }
                else if((enginelist[engineIdx].contentType == APPMGR_CONTENT_TYPE_HTML) &&
                            (enginelist[engineIdx].engineType == APPMGR_ENGINE_TYPE_ADVANCED))
                {
                    NAT_SET_INT(env, appengine_objref, appEngineType, ADVANCED_HTML_ENGINE);
                }
                else if((enginelist[engineIdx].contentType == APPMGR_CONTENT_TYPE_JAVA) &&
                            (enginelist[engineIdx].engineType == APPMGR_ENGINE_TYPE_LEGACY))
                {
                    NAT_SET_INT(env, appengine_objref, appEngineType, VM_ENGINE);
                }

                EPGE_DBG(("NATAPPMGR_natGetApplicationEngineList -> appEngineType = %d", NAT_GET_INT(env, appengine_objref, appEngineType)));
            }
            else
            {
                EPGE_DBG(("NATAPPMGR_natGetApplicationEngineList -> appengine_objref invalid"));
                rc = NAT_FALSE;
            }

        }
    }
    else
    {
        EPGE_DBG(("NATAPPMGR_natGetApplicationEngineList -> invalid input"));
        rc = NAT_FALSE;
    }

    return rc;
}

/* this method checks if a request is made to launch an html app on NF browser. If so, check if NF is enabled
   for the user. If enabled, this method returns true, else returns false.
   For java apps, this method always returns true.
   For html apps to be launched on legacy brower also the method always returns true.
   If engineType is not specified in input params, default brower to be used is determined based on project config */

NATEXPORT jboolean NATCALL NATAPPMGR_natIsAppLaunchAllowed(NatEnv *env , jclass thisClass, jstring jURL, jint engineType)
 {
    UBYTE *itv_url = NULL;
    jboolean is_allowed = FALSE;
    USHORT   url_length     = (USHORT)NAT_GET_STRING_LEN(env, jURL);

    EPGE_ENTRY_DBG(("NATAPPMGR_natIsAppLaunchAllowed"));

    itv_url = (UBYTE*)PDalloc(url_length+1);
    if (itv_url != NULL)
    {
        memset(itv_url, 0, (url_length+1));
        JavaStringToCUBYTEArray(env, jURL, itv_url, url_length);

        is_allowed = APPMGRIsAppLaunchAllowed(itv_url, engineType);
        PDfree((void*)itv_url);
    }
    else
    {
        EPGE_ERROR_DBG(("NATAPPMGR_natIsAppLaunchAllowed - failed to allocate memory for %d bytes", url_length));
    }

    EPGE_DBG(("NATAPPMGR_natIsAppLaunchAllowed - is_allowed = %d", is_allowed));

    EPGE_EXIT_DBG(("NATAPPMGR_natIsAppLaunchAllowed"));

    return is_allowed;

 }


