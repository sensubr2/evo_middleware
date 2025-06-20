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
*  Task/Module Name    :  Native part of other network service Module         *
*  File Name           :  natOtherNetwork.c                                   *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.3  $$Author:   ramarajb  $$Date:   11 Dec 2006 17:39:18  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apimodem.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "cablescan.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natsi.h"
#include "natothernetwork.h"
#include "natlocator.h"

NATEXPORT jint NATCALL NATOTHERNETWORK_natCreateOtherNetworkServiceListCache(NatEnv* env, jclass thisClass, jint jListType,
        														jobject jObjServiceFilter, jint jUserServiceListType)
	{
		jint                jRet                 = JNI_ERROR     ;
		STATUS              status              = ERROR         ;
		DVB_SERVICE_FILTER  srv_filter          = {0}           ;
        ULONG               list_size           = 0             ;

		status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

		if(status == OK)
		{
		    status = ENGAPIOnSimCreateServiceListCache((USHORT)jListType, &srv_filter,
													(USHORT)jUserServiceListType, &list_size);
		}

		jRet = (status == OK)? list_size : JNI_ERROR;
		return jRet;
	}

NATEXPORT jint NATCALL NATOTHERNETWORK_natRemoveAll(NatEnv* env, jclass thisClass, jint user_list_type,  jobject jObjServiceFilter)
	{
		jint		jRet		=	JNI_ERROR;
		STATUS	status	=	ERROR;
		DVB_SERVICE_FILTER  srv_filter      = {0} ;

		status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);
        if (status == OK)
        {
            status = ENGAPIOnSimRemoveAllServices(user_list_type, &srv_filter);
        }

		jRet = (status == OK)? JNI_OK : JNI_ERROR;
		return jRet;
	}


/* Gets the other network service at the given index */
NATEXPORT jint NATCALL NATOTHERNETWORK_natSetOtherNetworkServiceAtIndex (NatEnv* env, jclass thisClass , jobject jObjOtherNetworkServiceLocator,
								jint jIndex, jint  user_list_type, jobject jObjServiceFilter)
	{
        jint                        jRet        = JNI_ERROR ;
        STATUS                      status      = ERROR     ;
        LOCATOR                     loc         = {0}       ;
		LOCATOR						empty_loc	= {0};
		BOOLEAN						is_empty	= FALSE;
		 DVB_SERVICE_FILTER  			srv_filter      = {0};

		 /* Check for error condition */
		 if(jObjOtherNetworkServiceLocator != 0 && jObjServiceFilter != 0)
		 {
			 status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

		        status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjOtherNetworkServiceLocator, &loc);

		        if(status == OK)
		        {
				is_empty = APPBASE_CompareDVBServiceRef((SERVICE_REF*)&(loc.loc.srv_ref),  (SERVICE_REF*)&(empty_loc.loc.srv_ref));

				if(!is_empty)
				{
					status = ENGAPIOnSimSetOtherNetworkServiceAtIndex(&loc, (USHORT)jIndex, user_list_type, &srv_filter);
				}
				else
				{
					status = ENGAPIOnSimRemoveServiceAtIndex((USHORT)jIndex, user_list_type, &srv_filter);
				}
		        }
		 }

		 jRet = (status == OK)? JNI_OK : JNI_ERROR;
	        return jRet;
	}

/* Gets the other network service at the given index */
NATEXPORT jint NATCALL NATOTHERNETWORK_natGetOtherNetworkServiceAtIndex (NatEnv* env, jclass thisClass , jint jIndex, jint jListType,
		jobject jObjDVBServiceLocator, jobject jObjFilter, jint jUserServiceListType)
	{
		jint		jRet		= JNI_ERROR;
        STATUS              status          = ERROR;
        DVB_SERVICE_FILTER  srv_filter      = {0};
		LOCATOR				locator			= {0};

        status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjFilter, &srv_filter);
		status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator (env, jObjDVBServiceLocator, &locator);

        if(status == OK)
        {
			status = ENGAPIOnSimGetServiceAtIndex((USHORT)jIndex, (USHORT) jListType, &srv_filter,
													(USHORT)jUserServiceListType, &locator);
			if(status == OK)
			{
				status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjDVBServiceLocator, &locator);
			}
        }

		jRet = (status == OK)? JNI_OK : JNI_ERROR;
		return jRet;
	}

/* Is other network service Added */
NATEXPORT jboolean NATCALL NATOTHERNETWORK_natIsOtherNetworkServiceAdded(NatEnv* env, jclass thisClass , jobject jObjServiceLocator,
																	jint jServiceType)
	{
		jboolean	jRet	= NAT_FALSE;
		BOOLEAN		is_stored	= FALSE;
		STATUS		status		= ERROR;
		LOCATOR     locator	= {0};
		USHORT		slot	= 0;

		if(jObjServiceLocator != 0)
		{
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &locator);
			if(status == OK)
			{
				is_stored = ENGAPIOnSimIsOtherNetworkServiceStored(&locator, (UBYTE)jServiceType, &slot);
			}
		}

		jRet = (is_stored == TRUE)? NAT_TRUE : NAT_FALSE;
		return jRet;
	}

NATEXPORT jint NATCALL NATOTHERNETWORK_natFindService(NatEnv* env, jclass thisClass , jobject jObjServiceLocator, jint user_list_type,
												jobject jObjServiceFilter)
	{
		jint		jRet		=	JNI_ERROR;
		STATUS		status		=	ERROR;
		LOCATOR     locator		=	{0};
		BOOLEAN		is_stored	=	FALSE;
		USHORT		list_index		=	ERROR;

		DVB_SERVICE_FILTER  srv_filter      = {0}       ;

		if(jObjServiceLocator != 0 && jObjServiceFilter != 0)
		{
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &locator);

			status |= NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

			if(status == OK)
			{
				is_stored = ENGAPIOnSimFindServiceInList(&locator, user_list_type, &srv_filter, &list_index);
			}
		}
		jRet = (is_stored == TRUE)? list_index : JNI_ERROR;
		return jRet;
	}

NATEXPORT jint NATCALL NATOTHERNETWORK_natRemoveOtherNetworkService (NatEnv* env, jclass thisClass, jint svc_index,  jint user_list_type,
																	jobject jObjServiceFilter)
	{
		jint		jRet		= JNI_ERROR ;
		STATUS	status	= ERROR ;
		DVB_SERVICE_FILTER  srv_filter      = {0} ;

		status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

		status |= ENGAPIOnSimRemoveServiceAtIndex((USHORT)svc_index, user_list_type, &srv_filter);

		jRet = (status == OK)? JNI_OK : JNI_ERROR;
		return jRet;
	}

NATEXPORT jint NATCALL NATOTHERNETWORK_natMoveServiceAt(NatEnv* env, jclass thisClass, jint svc_index, jint to_index, jint user_list_type,
													jobject jObjServiceFilter)
	{
		jint		jRet		=	JNI_ERROR;
		STATUS	status		= ERROR;
		DVB_SERVICE_FILTER  srv_filter      = {0} ;

		status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

		status |= ENGAPIOnSimMoveServiceAtIndex((USHORT)svc_index, (USHORT) to_index, user_list_type, &srv_filter);

		jRet = (status == OK)? JNI_OK : JNI_ERROR;
		return jRet;
	}


NATEXPORT jint NATCALL NATOTHERNETWORK_natSwapServicesAt(NatEnv* env, jclass thisClass, jint index1, jint index2, jint user_list_type,
													jobject jObjServiceFilter)
	{
		jint		jRet		=	JNI_ERROR;
		STATUS	status		= ERROR;

		DVB_SERVICE_FILTER  srv_filter      = {0} ;

		status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);

		status |= ENGAPIOnSimSwapServicesAt((USHORT)index1, (USHORT)index2, user_list_type, &srv_filter);

		jRet = (status == OK)? JNI_OK : JNI_ERROR;
		return jRet;
	}

