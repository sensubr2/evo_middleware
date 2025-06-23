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
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  coreapp.c
*  Author              :  Simon King
*  Originated          :
*
*  Description         :  Native method implementation for com.nds.core.CoreApp class
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   kings  $$Date:   Apr 02 2003 16:36:38  $
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "device.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidld.h"
#include "appmgr.h"
#include "natdata.h"
#include "nds_comm.h"
#include "nat.h"
#include "api_ieng.h"
#include "applog.h"

#include "natutil.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_COREAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define COREAPP_ERROR	(jint)(-1)
#define COREAPP_OK		(jint)(0)

static UBYTE *f_nextApplicationURL = NULL;
static UBYTE f_engine_type = APPMGR_ENGINE_TYPE_LEGACY;
static UBYTE f_application_type 		= APPMGR_CONTENT_TYPE_UNKNOWN;
static UBYTE *f_nextApplicationName = NULL;

typedef struct _JNI_APP_START_CONFIG_
{
	jobject url;
	jstring nat_string_url;
	jstring appName;
	jint applicationType;
}JNI_APP_START_CONFIG;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_APP_START_CONFIG* JNI_APP_START_CONFIG_REF;
#else
	typedef jobject JNI_APP_START_CONFIG_REF;
#endif


/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_CoreApp_showDocument
 *  Description   : Native method implementation for CoreApp::showDocument
 *
 *  Arguments     : env					Java context
 *					jURL				Java String giving target URL
 *					jStatus				Java Integer object available for returning a status
 *
 ******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_CoreApp_natShowDocument(NatEnv *env , jclass thisClass, jstring jURL)
{
    jint jRet = COREAPP_ERROR;
    USHORT length;

    EPGE_ENTRY_DBG(("CoreApp_natShowDocument"));

    EPGE_DBG(("CoreApp_natShowDocument -> Target url - 0x%x", jURL));
    #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
        if (CollapseJavaStringToANSI( env, jURL ) != -1)
        {
                if(ENGAPIReplaceApplication() == ERROR)
                {
                    EPGE_ERROR_DBG(("CoreApp_natShowDocument -> ENGAPIReplaceApplication FAILED !"));
                }
                else
                {
                    if (APPMGRHandleDVBURL(tempStringBuffer, FALSE, FALSE) == APPMGR_ERROR_NONE)
                    {
                        jRet = COREAPP_OK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("CoreApp_natShowDocument -> APPMGRHandleDVBURL FAILED !"));
                    }
                }
        }
        else
        {
            EPGE_ERROR_DBG(("CoreApp_natShowDocument -> CollapseJavaStringToANSI failed !"));
        }
    #else
    if (APPMGRSpaceOnApplicationStack())
    {
        if (CollapseJavaStringToANSI( env, jURL ) != -1)
        {
            if (APIStrLen (tempStringBuffer, &length) == OK)
            {
                f_nextApplicationURL = PDalloc((u32)length+1);
                if (f_nextApplicationURL != NULL)
                {
                    if (APIStrCpy(f_nextApplicationURL, tempStringBuffer) == OK)
                    {
                        jRet = COREAPP_OK;
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CoreApp_natShowDocument -> CollapseJavaStringToANSI failed !"));
            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "natShowDocument failed", 0);
        }
    }

    #endif
    EPGE_EXIT_DBG(("CoreApp_natShowDocument"));

    return(jRet);
}
/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_CoreApp_natShowDocumentNew
 *  Description   : Native method implementation for CoreApp::showDocument
 *
 *  Arguments     : env					Java context
 *					jURL				Java String giving target URL
 *					jStatus				Java Integer object available for returning a status
 *                  jEngineType         Java Integer giving engine type
 *
 ******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_CoreApp_natShowDocumentNew(NatEnv *env , jclass thisClass, jstring jURL,jint jEngineType)
{
    jint jRet = COREAPP_ERROR;
    USHORT length;

    EPGE_ENTRY_DBG(("CoreApp_natShowDocumentNew"));

    EPGE_DBG(("CoreApp_natShowDocumentNew -> Target url - 0x%x EngineType = %d", jURL, jEngineType));

    if (APPMGRSpaceOnApplicationStack())
    {
        if (CollapseJavaStringToANSI( env, jURL ) != -1)
        {
           if (APIStrLen (tempStringBuffer, &length) == OK)
            {
                if (APPMGRIsEngineAvailableForURL(tempStringBuffer,jEngineType) == TRUE)
                {
                    f_nextApplicationURL = PDalloc((u32)length+1);
                    if (f_nextApplicationURL != NULL)
                    {
                        if (APIStrCpy(f_nextApplicationURL,tempStringBuffer) == OK)
                        {
                            f_engine_type = (UBYTE)jEngineType;
                            jRet = COREAPP_OK;
                        }
                        
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CoreApp_natShowDocumentNew -> CollapseJavaStringToANSI failed !"));
  		    NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "natShowDocumentNew failed", 0);
        }
    }

    EPGE_EXIT_DBG(("CoreApp_natShowDocumentNew"));

    return(jRet);
}

/****************************************************************************
 *
 *  Function Name : Java_com_nds_core_CoreApp_natShowDocumentNew2
 *  Description   : Native method implementation for CoreApp::showDocument
 *
 *  Arguments     : env					Java context
 *					jURL				Java String giving target URL
 *					jStatus				Java Integer object available for returning a status
 *                  jEngineType         Java Integer giving engine type
 *
 ******************************************************************************/

NATEXPORT jint NATCALL Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj(NatEnv *env , jclass thisClass, jobject jAppStartConfigObj, jint jEngineType)
{
	jint jRet = COREAPP_ERROR;
	JNI_APP_START_CONFIG_REF jni_AppStartConfig = (JNI_APP_START_CONFIG_REF)NAT_GET_OBJREF(env,jAppStartConfigObj);
	USHORT length;
	jstring string_url = 0;
	jstring app_name = 0;

	EPGE_ENTRY_DBG(("Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj"));

	EPGE_DBG(("Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj -> Target url - 0x%x EngineType = %d", jni_AppStartConfig->nat_string_url , jEngineType));

	if(jni_AppStartConfig != NULLVAL)
	{
		if (APPMGRSpaceOnApplicationStack())
		{
			string_url = NAT_GET_OBJECT(env, jni_AppStartConfig, nat_string_url, "Ljava/lang/String;");
			
			if (CollapseJavaStringToANSI( env, string_url ) != -1)
			{
				if (APIStrLen (tempStringBuffer, &length) == OK)
				{
					f_nextApplicationURL = PDalloc((u32)length+1);
					if (f_nextApplicationURL != NULL)
					{
						if(APPMGRIsEngineAvailableForApp((UBYTE)NAT_GET_INT(env,jni_AppStartConfig, applicationType),jEngineType))
						{
						if (APIStrCpy(f_nextApplicationURL,tempStringBuffer) == OK)
						{
							f_engine_type = (UBYTE)jEngineType;
							f_application_type = (UBYTE)NAT_GET_INT(env,jni_AppStartConfig, applicationType);

							if(f_application_type == APPMGR_CONTENT_TYPE_JAVA)
							{
								app_name = NAT_GET_OBJECT(env, jni_AppStartConfig, appName, "Ljava/lang/String;");
								if (CollapseJavaStringToANSI( env, app_name ) != -1)
								{
									if (APIStrLen (tempStringBuffer, &length) == OK)
									{
										f_nextApplicationName = PDalloc((u32)length+1);
										if(f_nextApplicationName != NULL)
										{
											APIStrCpy(f_nextApplicationName,tempStringBuffer);
										}
									}
								}
							}
							jRet = COREAPP_OK;
						}
						}
					}
				}
			}
			else
			{
				EPGE_ERROR_DBG(("Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj -> CollapseJavaStringToANSI failed !"));
				jRet = COREAPP_ERROR;
			}
		}
	}

	EPGE_EXIT_DBG(("Java_com_nds_core_CoreApp_natShowDocumentWithStartConfigObj"));

	return(jRet);
}

/* this method checks if a request is made to launch an html app on NF browser. If so, check if NF is enabled
   for the user. If enabled, this method returns true, else returns false.
   For java apps, this method always returns true.
   For html apps to be launched on legacy brower also the method always returns true.
   If engineType is not specified in input params, default brower to be used is determined based on project config */ 
 NATEXPORT jboolean NATCALL Java_com_nds_core_CoreApp_natIsAppLaunchAllowed(NatEnv *env , jclass thisClass, jstring jURL, jint engineType)
 {
    UBYTE *itv_url = NULL;
    jboolean is_allowed = FALSE;
    USHORT   url_length     = (USHORT)NAT_GET_STRING_LEN(env, jURL);

    EPGE_ENTRY_DBG(("Java_com_nds_core_CoreApp_natIsAppLaunchAllowed"));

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
        EPGE_ERROR_DBG(("Java_com_nds_core_CoreApp_natIsAppLaunchAllowed - Memory allocation failed for %d bytes", url_length));
    }

    EPGE_DBG(("Java_com_nds_core_CoreApp_natIsAppLaunchAllowed - is_allowed = %d", is_allowed));

    EPGE_EXIT_DBG(("Java_com_nds_core_CoreApp_natIsAppLaunchAllowed"));

    return is_allowed;
 }

UBYTE *getNextApplicationURL( void )
{
    return f_nextApplicationURL;
}

void resetNextApplicationURLandParams( void )
{
	EPGE_ENTRY_DBG(("resetNextApplicationURLandParams"));

	if (f_nextApplicationURL != NULL)
	{
		EPGE_DBG(("resetNextApplicationURLandParams -> Freeing application url"));
		PDfree(f_nextApplicationURL);
		f_nextApplicationURL = NULL;
	}

	if (f_nextApplicationName != NULL)
	{
		EPGE_DBG(("resetNextApplicationURLandParams -> Freeing application name"));
		PDfree(f_nextApplicationName);
		f_nextApplicationName = NULL;
	}

	f_engine_type  	= APPMGR_ENGINE_TYPE_LEGACY;
	f_application_type = APPMGR_CONTENT_TYPE_UNKNOWN;

	EPGE_EXIT_DBG(("resetNextApplicationURLandParams"));
}

UBYTE getEngineType(void)
{
    return f_engine_type;
}

UBYTE getApplicationType(void)
{
    return f_application_type;
}

UBYTE* getApplicationName(void)
{
    return f_nextApplicationName;
}

