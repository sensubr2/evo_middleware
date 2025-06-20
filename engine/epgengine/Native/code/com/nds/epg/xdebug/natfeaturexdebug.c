/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  natfeaturexdebug.c                                         *
*  Author              :  RiteshG                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XDebug                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.25  $$Author:   satisha  $$Date:   July 26 2013 14:31:24  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apiprov.h"
#include "apioig.h"
#include "apierror.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "device.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apimodem.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "project_xdebug.h"
#include "runtimedebug.h"
#include "dvbsim.h"
#include "cablescan.h"
#include "stream.h"
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appvod.h"
#endif
/*Interactive Header Includes*/
#include "appip.h"

/* VMEngine specific headers */
#include "nat.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "natlocator.h"

#include "natdata.h"
#include "natutil.h"
#include "natfeaturexdebug.h"
#include "applog.h"

#define EPGE_DBG(params)

/* Static functions header declarations */
static STATUS NATXDEBUG_SerializeDebugFeatureConfig(_in_ NatEnv *env, 
					_in_ FEATURE_INFO_XDEBUG_OBJECT *featureConfig, _out_ jobject jDebugConfigObj);


/* Native Function to create the Xdebug Feature Config List */
NATEXPORT jint NATCALL NATXDEBUG_natCreateDebugFeatureConfigList(_in_ NatEnv* env, _in_ jclass thisClass,
																			_out_ jobject  jDebugConfigListImpl)
{
	STATUS							status			= ERROR;
	jint        							jRet        		= JNI_ERROR;
	USHORT							list_size			= 0;
	JNI_DEBUG_CONFIG_LIST_IMPL_OBJREF        jni_debug_config_list	= NULLVAL;

	jni_debug_config_list = (JNI_DEBUG_CONFIG_LIST_IMPL_OBJREF)NAT_GET_OBJREF(env, jDebugConfigListImpl);

	if((env != NULL )&& (jni_debug_config_list != NULLVAL))
	{
		status = ENGAPIEnableDebugFeatureList();

		if (status == OK)
		{
			list_size = ENGAPIGetDebugListSize();

			NAT_SET_INT(env, jni_debug_config_list, listSize, list_size);
			jRet = JNI_OK;
		}			
	}
	return jRet;
}

/* Native Function to get the Xdebug Feature Config at particular index in list */
NATEXPORT jint NATCALL NATXDEBUG_natGetDebugFeatureConfig(_in_ NatEnv* env, 
						_in_ jclass thisClass, _in_ jint jIndex, _in_out_ jobject jDebugConfigObj)
{
	STATUS					status		= ERROR;
	FEATURE_INFO_XDEBUG_OBJECT featureConfig = {0};

	if(env != NULL)
	{
		status = ENGAPIGetDebugFeatureConfigFromIndex((USHORT) jIndex, &featureConfig);

		if(status == OK)
		{
			status = NATXDEBUG_SerializeDebugFeatureConfig(env, &featureConfig, jDebugConfigObj);
		}
	}
	return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Native Function to set the Xdebug Feature Config at particular index in list */
NATEXPORT jint NATCALL NATXDEBUG_natSetDebugFeatureConfig(NatEnv *env, jclass thisClass,
    									jint jIndex, jobject jInDebugConfigObj, jobject jOutDebugConfigObj)
{
	jint jRet = JNI_ERROR;
	STATUS status = ERROR;
	BOOLEAN state;
	LOCATOR loc = {0};
	JNI_FEATURE_XDEBUG_CONFIG_OBJREF jni_in_debug_config = NULLVAL;
	FEATURE_INFO_XDEBUG_OBJECT featureConfig = {0};

	if((jInDebugConfigObj != 0 ) && (env != NULL))
	{
		jni_in_debug_config = (JNI_FEATURE_XDEBUG_CONFIG_OBJREF)NAT_GET_OBJREF(env, jInDebugConfigObj);

		if (NULLVAL != jni_in_debug_config )
		{			
			state = NAT_GET_BOOLEAN(env, jni_in_debug_config, feature_state);
			status = ENGAPISetDebugFeatureState(jIndex, state);

			if(status == OK)
			{
				status = ENGAPIGetDebugFeatureConfigFromIndex((USHORT) jIndex, &featureConfig);

				if(status == OK)
				{
					status = NATXDEBUG_SerializeDebugFeatureConfig(env, &featureConfig, jOutDebugConfigObj);
				}
			}

			(status == OK) ? (jRet = JNI_OK) : (jRet = JNI_ERROR);
		}
	}

	return jRet;
}


/****************************************************************************************
									STATIC FUNCTIONS
 ****************************************************************************************/

/* Native Function to serialise xdebug feature config object */
static STATUS NATXDEBUG_SerializeDebugFeatureConfig(_in_ NatEnv *env, 
					_in_ FEATURE_INFO_XDEBUG_OBJECT *featureConfig, _out_ jobject jDebugConfigObj)
{
	STATUS                      status              = ERROR;
	JNI_FEATURE_XDEBUG_CONFIG_OBJREF   jni_debug_config  = NULLVAL;
	jstring                     jTempString         = 0;

	if ( (jDebugConfigObj!= 0) && ( env != NULL) )
	{
		jTempString = JavaStringFromCByteArray(env, featureConfig->feature_name);
		
		jni_debug_config = (JNI_FEATURE_XDEBUG_CONFIG_OBJREF)NAT_GET_OBJREF(env, jDebugConfigObj);

		if (NULLVAL != jni_debug_config)
		{		
			NAT_SET_OBJECT(env, jni_debug_config, feature_name, "Ljava/lang/String;", jTempString);
			NAT_SET_BOOLEAN(env, jni_debug_config, feature_state, (jboolean)featureConfig->feature_state);

			status = OK;
		}
	}
	return status;
}

