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
*  Task/Module Name    :  Native part of SI Module                            *
*  File Name           :  natservicequery.c                                   *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.36  $$Author:   surendras  $$Date:   Jun 04 2007 23:22:48  $*
*                                                                             *
******************************************************************************/
#include "type.h"
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* System common headers */
#include <time.h>
#include "device.h"
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apimodem.h"
#include "apigui.h"
#include "apicontext.h"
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
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "mosaic.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natlocator.h"
#include "natutil.h"
#include "natsi.h"
#include "natdvbstringutil.h"
#include "natservicequery.h"

static STATUS
    DeSerialiseCompositeFilterImplObj(NatEnv *env, jobject jCompositeFilterImpl,
                                        EPG_SERVICE_LIST_FILTER *composite_filter, UBYTE *filter_count);

static STATUS
    DeSerialiseEPGServiceListFilterImplObj(NatEnv *env, jobject jObjEPGServiceListFilterImpl, EPG_SERVICE_LIST_FILTER *epg_serv_list_filter);

static STATUS DeSerialiseSortCriteriaImplObj(NatEnv *env, jobject jSortCriteria, LIST_SORT_CRITERIA *list_sort_criteria);

static STATUS DeSerialiseSearchString(NatEnv *env ,jobjectArray  jSearchStringList,EPG_SERVICE_LIST_FILTER *epg_serv_list_filter);

static STATUS DeSerialiseServiceExclusionfilterObj(NatEnv *env, jobject jObjServiceExclusion, SERVICE_EXCLUSION_CRIETERIA *service_exclusion_crieteria);

NATEXPORT jint NATCALL NATSERVICEQUERY_natGetEPGServiceList(NatEnv *env, jclass thisClass, jobject jCompositeFilterImpl,
    jobject jListProperty, jobject   jSortCriteria)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    EPG_SERVICE_LIST_STATUS list_status = 0;
    EPG_SERVICE_LIST epg_serv_list = {0};
	JNI_LIST_PROPERTY_OBJREF jni_list_query_status = NULLVAL;
    LIST_SORT_CRITERIA  list_sort_criteria = {0};

        status = DeSerialiseCompositeFilterImplObj(env, jCompositeFilterImpl,
                    epg_serv_list.service_filter, &epg_serv_list.filter_count);

        status |= DeSerialiseSortCriteriaImplObj(env, jSortCriteria, &list_sort_criteria);

        if (status == OK)
        {
            status = ENGAPIServiceQueryGetEPGServiceList(&epg_serv_list, &list_status, &list_sort_criteria);
            if (status == OK)
            {
		      jni_list_query_status = (JNI_LIST_PROPERTY_OBJREF)NAT_GET_OBJREF(env, jListProperty);

                if (NULLVAL != jni_list_query_status)
                {
			NAT_SET_INT(env, jni_list_query_status, listCategory, (jint)epg_serv_list.list_category);
			NAT_SET_INT(env, jni_list_query_status, listType,  (jint)epg_serv_list.list_type);
			NAT_SET_INT(env, jni_list_query_status, listSize, (jint)epg_serv_list.list_size);
			NAT_SET_INT(env, jni_list_query_status, listID, (jint)epg_serv_list.list_id);
			NAT_SET_INT(env, jni_list_query_status, listSubType, (jint)epg_serv_list.list_sub_type);
		  	NAT_SET_INT(env, jni_list_query_status, numOfValidServices,(jint)epg_serv_list.num_valid_service);
			NAT_SET_INT(env, jni_list_query_status, listAccessMode, (jint)epg_serv_list.list_access_mode);
                    jRet = JNI_OK;
                }
            }
            else if((status == ERROR) && (list_status == OK))
            {
                jRet = JNI_ERROR;
            }
            else
            {
                jRet = list_status;
            }
        }

    return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natGetServiceAtIndex(NatEnv *env, jclass thisClass, jint jIndex, jint jListID, jobject jObjDVBServiceImpl)
    {
        jint                    jRet            = JNI_ERROR;
        STATUS                  status          = ERROR;
        EPG_SERVICE_INFO        service_info    = {{0}};
        DVB_SERVICE_INFO_EXTN   service_info_extn = {0};

        if (jObjDVBServiceImpl != 0)
        {
            status = ENGAPIServiceQueryGetServiceInfoAtIndex ((UBYTE)jListID, (USHORT)jIndex, &service_info);
#ifdef FEATURE_EPG_COLOURING
            if (status == OK)
            {
                status = ENGAPIDvbSimGetServiceInfoExtn(&service_info.serv_locator, &service_info_extn);
            }
#endif
            if (status == OK)
            {
                status = NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jObjDVBServiceImpl, &service_info, &service_info_extn);

                jRet = (status == OK)? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natFindServiceByLocator(NatEnv *env, jclass thisClass, jobject jObjDVBServiceLocatorImpl, jint jListID)
    {
        jint        jRet            = JNI_ERROR;
        STATUS      status          = ERROR;
        BOOLEAN     is_found		= FALSE;
        USHORT      service_index   = 0;
        LOCATOR     locator         = {0};

        if(jObjDVBServiceLocatorImpl != 0 )
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjDVBServiceLocatorImpl, &locator);
            if(status == OK)
            {
                is_found = ENGAPIServiceQueryFindService(locator, (UBYTE)jListID, &service_index);
                jRet = (is_found == TRUE)? service_index : JNI_ERROR;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natFindServiceByChannelNumber(NatEnv *env, jclass thisClass, jint jChannelNumber, jint jListID, jboolean jInvalidService)
{
    jint jRet = JNI_ERROR;
    BOOLEAN is_found = FALSE;
    USHORT service_index = 0;

    is_found = ENGAPIServiceQueryFindServiceByChannelNumber((SERVICE_CHANNEL_NUM)jChannelNumber, (UBYTE)jListID, (BOOLEAN)jInvalidService, &service_index);
    jRet = (is_found == TRUE)? service_index : JNI_ERROR;
    return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natFindService(NatEnv *env, jclass thisClass, jobject jDVBService, jint jListID)
{
   jint jRet = JNI_ERROR;
   STATUS status = ERROR;
   BOOLEAN is_found = FALSE;
   USHORT service_index = 0;
   EPG_SERVICE_INFO service_info = {{0},} ; 
   DVB_SERVICE_INFO_EXTN service_info_extn = {0};

   status = NATSERVICEQUERY_DeSerialiseEPGServiceInfo(env,jDVBService,&service_info,&service_info_extn);
   if (status == OK)
   {
        is_found = ENGAPIServiceQueryFindServ(&service_info,(UBYTE)jListID, &service_index);
        jRet = (is_found == TRUE)? service_index : JNI_ERROR;
   }
   return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natDestroyEPGServiceList(NatEnv *env, jclass thisClass, jint jListID)
    {   jint    jRet        = JNI_ERROR;
        STATUS  status      = ERROR;

        status = ENGAPIServiceQueryDestroyEPGServiceList((UBYTE)jListID);
        if(status == OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natAddService(NatEnv *env, jclass thisClass,
    jint jListID, jint jIndex, jobject jDVBServiceImpl)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    LOCATOR loc = {0};
	 JNI_DVB_SERVICE_IMPL_REF jni_dvb_service= NULLVAL;

    if(jDVBServiceImpl != 0)
    {
	    jni_dvb_service = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jDVBServiceImpl);

        if (NULLVAL!= jni_dvb_service)
        {
		  status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_service, svcLoc, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"), &loc);
            if(status == OK)
            {
               status = ENGAPIServiceQueryAddService((UBYTE)jListID,(USHORT)jIndex,&loc, (SERVICE_CHANNEL_NUM)NAT_GET_INT(env, jni_dvb_service, actualChannelNumber));
            }
            jRet = (status == OK)? JNI_OK : JNI_ERROR;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natAddServiceByLocator(NatEnv *env, jclass thisClass,
    jint jListID, jint jIndex, jobject jDVBServiceLocatorImpl)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    LOCATOR loc = {0};

    if (jDVBServiceLocatorImpl != 0)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                jDVBServiceLocatorImpl, &loc);
        if (status == OK)
        {
           status = ENGAPIServiceQueryAddService((UBYTE)jListID, (USHORT)jIndex,
                                            &loc, ILLEGAL_CHANNEL_NUMBER);
        }
        jRet = (status == OK)? JNI_OK : JNI_ERROR;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natSetService(NatEnv *env, jclass thisClass,
    jint jListID, jint jIndex, jobject jInDVBServiceImpl, jobject jOutDVBServiceImpl)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    LOCATOR loc = {0};
    JNI_DVB_SERVICE_IMPL_REF jni_in_dvb_service= NULLVAL;
    DVB_SERVICE_INFO_EXTN service_info_extn = {0};
    EPG_SERVICE_INFO  serv_info = {{0}};

    if(jInDVBServiceImpl != 0 && jOutDVBServiceImpl != 0)
    {
        jni_in_dvb_service = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jInDVBServiceImpl);

        if (NULLVAL != jni_in_dvb_service && 0 != jOutDVBServiceImpl)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_in_dvb_service, svcLoc, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"), &loc);

            if(OK == status)
            {
               status = ENGAPIServiceQuerySetService((UBYTE)jListID,(USHORT)jIndex,&loc,
                            (SERVICE_CHANNEL_NUM)NAT_GET_INT(env, jni_in_dvb_service, actualChannelNumber), &serv_info);

                if (OK == status)
                {
#ifdef FEATURE_EPG_COLOURING
                    status = ENGAPIDvbSimGetServiceInfoExtn(&serv_info.serv_locator, &service_info_extn);
                    if (OK == status)
#endif
                    {
                        NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jOutDVBServiceImpl,
                                &serv_info, &service_info_extn);
                        jRet = JNI_OK;
                    }
                }
            }
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natRemoveServiceAtIndex(NatEnv *env, jclass thisClass, jint jListID, jint jIndex ,jobject jDVBServiceimpl)
    {
        jint        jRet        = JNI_ERROR;
        STATUS      status      = ERROR;
        EPG_SERVICE_INFO        service_info    = {{0}};
        DVB_SERVICE_INFO_EXTN   service_info_extn = {0};

        if (0 != jDVBServiceimpl)
        {
            status= ENGAPIServiceQueryRemoveServiceAtIndex((UBYTE)jListID,(USHORT)jIndex, &service_info);
#ifdef FEATURE_EPG_COLOURING
            if (status == OK)
            {
                status = ENGAPIDvbSimGetServiceInfoExtn(&service_info.serv_locator, &service_info_extn);
            }
#endif
            if (status == OK)
            {
                status = NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jDVBServiceimpl, &service_info, &service_info_extn);

                jRet = (status == OK)? JNI_OK : JNI_ERROR;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natRemoveAllService(NatEnv *env, jclass thisClass, jint jListID)
    {
        jint        jRet        = JNI_ERROR;
        STATUS      status      = ERROR;

        status = ENGAPIServiceQueryRemoveAllService((UBYTE)jListID);

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natMoveService(NatEnv *env, jclass thisClass, jint jListID, jint jFromIndex , jint jToIndex)
    {
        jint    jRet        = JNI_ERROR;
        STATUS  status      = ERROR;

        status = ENGAPIServiceQueryMoveService((UBYTE)jListID, (USHORT) jFromIndex, (USHORT) jToIndex);

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natDeFragment(NatEnv *env, jclass thisClass, jint jListID)
    {
        STATUS  status      = ERROR;

        status = ENGAPIServiceQueryDeFragmentServiceList((UBYTE)jListID);

        return (status == OK)? (jint)JNI_OK : (jint)JNI_ERROR;
    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natSwapService(NatEnv *env, jclass thisClass, jint jListID, jint jIndex1 , jint jIndex2)
    {
        jint        jRet        = JNI_ERROR;
        STATUS      status      = ERROR;

        status = ENGAPIServiceQuerySwapService((UBYTE)jListID, (USHORT) jIndex1, (USHORT) jIndex2);

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;

    }

NATEXPORT jint NATCALL NATSERVICEQUERY_natGetFirstFreeSlot(NatEnv *env, jclass thisClass, jint jListID)
{
    SHORT free_slot = 0;

    free_slot = ENGAPIServiceQueryGetFirstFreeSlot((UBYTE)jListID);

    return (jint)free_slot;
}

STATUS
    NATSERVICEQUERY_SerialiseEPGServiceInfo(NatEnv *env, jobject jObjDvbSrc, EPG_SERVICE_INFO *service_info, DVB_SERVICE_INFO_EXTN *service_info_extn)
    {
        STATUS	status	= ERROR ;
        JNI_DVB_SERVICE_IMPL_REF jni_dvb_service;

        jni_dvb_service = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbSrc);

		if(jni_dvb_service != NULLVAL)
        {
		NAT_SET_INT(env, jni_dvb_service, svcChannelNum, service_info->pseudo_ch);
		NAT_SET_INT(env, jni_dvb_service, svcType, service_info->serv_type);
		NAT_SET_INT(env, jni_dvb_service, userInfo, (service_info->serv_user_info) & USER_INFO_ALL_MASK);
		NAT_SET_INT(env, jni_dvb_service, eitPFFlag, (service_info->serv_info).eitpf_flag);
		NAT_SET_INT(env, jni_dvb_service, eitSchFlag,(service_info->serv_info).eitsc_flag);
		NAT_SET_INT(env, jni_dvb_service, freeCaMode, (service_info->serv_info).free_ca_mode);
		NAT_SET_BOOLEAN(env, jni_dvb_service, serviceEnabled, service_info_extn->service_enabled);
		NAT_SET_INT(env, jni_dvb_service, actualChannelNumber, service_info->actual_channel_num);
		NAT_SET_INT(env, jni_dvb_service, isServiceAvailable, ((service_info->serv_user_info & USER_INFO_SERVICE_AVAILABLE) >> BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO));
		NAT_SET_INT(env,jni_dvb_service, deliveryTypeMask, service_info->hybrid_serv_info.delivery_type_mask);
		NAT_SET_INT(env, jni_dvb_service, deliveryType, service_info->hybrid_serv_info.delivery_type);
		NAT_SET_INT(env, jni_dvb_service, deliverySubType, service_info->hybrid_serv_info.delivery_sub_type);
		NAT_SET_INT(env, jni_dvb_service, deliverySubTypeMode, service_info->hybrid_serv_info.delivery_sub_type_mode);

		NATSI_SerialiseDVBServiceCategoryImplObj(env,NAT_GET_OBJECT(env, jni_dvb_service, svcCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;"),
		                            &service_info->service_genre);

        jni_dvb_service = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbSrc);


		status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,NAT_GET_OBJECT(env, jni_dvb_service, svcLoc, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
		                                        &(service_info->serv_locator));
        }

        return status;
    }

STATUS
    NATSERVICEQUERY_DeSerialiseEPGServiceInfo(NatEnv *env, jobject jDVBService, EPG_SERVICE_INFO *service_info, DVB_SERVICE_INFO_EXTN *service_info_extn)
   {
       STATUS status = ERROR;
       JNI_DVB_SERVICE_IMPL_REF jni_dvb_service = NULLVAL;

       jni_dvb_service = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jDVBService);
       if (jni_dvb_service != NULLVAL)
       {
           service_info->pseudo_ch =  NAT_GET_INT(env, jni_dvb_service, svcChannelNum);
           service_info->serv_type =  NAT_GET_INT(env, jni_dvb_service, svcType);
           service_info->serv_user_info = NAT_GET_INT(env, jni_dvb_service, userInfo);
           (service_info->serv_info).eitpf_flag = NAT_GET_INT(env, jni_dvb_service, eitPFFlag);
           (service_info->serv_info).eitsc_flag = NAT_GET_INT(env, jni_dvb_service, eitSchFlag);
           (service_info->serv_info).free_ca_mode = NAT_GET_INT(env, jni_dvb_service,freeCaMode);
           service_info_extn->service_enabled = NAT_GET_BOOLEAN(env, jni_dvb_service, serviceEnabled);
           service_info->actual_channel_num = NAT_GET_INT(env, jni_dvb_service, actualChannelNumber);
           service_info->serv_user_info |= NAT_GET_INT(env, jni_dvb_service,isServiceAvailable << BIT_USED_FOR_SRV_AVAILABLE_IN_SRV_USER_INFO);

           service_info->hybrid_serv_info.delivery_type_mask = NAT_GET_INT(env, jni_dvb_service, deliveryTypeMask);
           service_info->hybrid_serv_info.delivery_type = NAT_GET_INT(env, jni_dvb_service, deliveryType);
           service_info->hybrid_serv_info.delivery_sub_type = NAT_GET_INT(env, jni_dvb_service, deliverySubType);
           service_info->hybrid_serv_info.delivery_sub_type_mode= NAT_GET_INT(env, jni_dvb_service, deliverySubTypeMode);
           status = NATSI_DeSerialiseDVBServiceCategoryImplObj(env,NAT_GET_OBJECT(env, jni_dvb_service, svcCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;"),
                                    &service_info->service_genre);

           if (status == OK)
           {
               status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_service, svcLoc, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                    &service_info->serv_locator);
           }
       }
       return status;
   }


static STATUS
    DeSerialiseCompositeFilterImplObj(NatEnv *env, jobject jCompositeFilterImpl, EPG_SERVICE_LIST_FILTER *composite_filter, UBYTE *filter_count)
    {
        STATUS                      status                      = ERROR;
        UBYTE                       idx                         = 0;
 		JNI_COMPOSITE_FILTER_IMPL_OBJREF jni_composite_filter_impl  = NULLVAL;
		jobjectArray jFilterArray = 0;

		jni_composite_filter_impl =( JNI_COMPOSITE_FILTER_IMPL_OBJREF)NAT_GET_OBJREF(env, jCompositeFilterImpl);
		if((jni_composite_filter_impl != NULLVAL) && (filter_count != NULL))
        {
      		*filter_count   = (UBYTE)NAT_GET_INT(env, jni_composite_filter_impl, filterCount);
		 	jFilterArray    =	NAT_GET_OBJECT(env, jni_composite_filter_impl, compositeFilter, "[Lcom/nds/core/epg/servicequery/EPGServiceListFilterImpl;");
            if (jFilterArray != 0)
            {
                for(idx = 0; idx < *filter_count; idx++)
                {
		      status = DeSerialiseEPGServiceListFilterImplObj(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jFilterArray, idx), &(composite_filter[idx]));
                    if(status != OK)
                    {
                        break;
                    }
                }
            }
        }
        return status;
    }

static STATUS
    DeSerialiseEPGServiceListFilterImplObj(NatEnv *env, jobject jObjEPGServiceListFilterImpl, EPG_SERVICE_LIST_FILTER *epg_serv_list_filter)
    {
        STATUS                          status                      = ERROR ;
        jobject                         jObjServiceCategory         = 0     ;
        jobject                         jObjServiceExclusion  = 0;
        JNI_EPG_SERVICE_LIST_FILTER_IMPL_OBJREF jni_epg_srv_list_filter   = NULLVAL;
        jint *jNwIdList = NULL;
        USHORT nw_idx = 0;
        UBYTE nw_id_filter_size = 0;
        jintArray  jTempArray = 0;

      	    jni_epg_srv_list_filter = (JNI_EPG_SERVICE_LIST_FILTER_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjEPGServiceListFilterImpl);
        if(jni_epg_srv_list_filter != NULLVAL)
        {
            epg_serv_list_filter->serv_type_mask =
				NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_epg_srv_list_filter, windowDvbServiceTypeMask));
            epg_serv_list_filter->start_chan_num =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowStartChannelNumber);
            epg_serv_list_filter->end_chan_num =
				NAT_GET_INT(env, jni_epg_srv_list_filter, windowEndChannelNumber);
            epg_serv_list_filter->num_required_serv =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowNumberOfService);
            epg_serv_list_filter->group_sort_id =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceGroupSortId);
            epg_serv_list_filter->net_type =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowNetworkTypeFilterMask);
            epg_serv_list_filter->fav_user_id_mask =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowFavouriteUserIDMask);
            epg_serv_list_filter->other_nw_source_mask =
				NAT_GET_INT(env, jni_epg_srv_list_filter, windowOtherNetworkServiceSourceMask);
            epg_serv_list_filter->filter_mask =
			    NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceFilterMaskId);
             epg_serv_list_filter->eit_info=
                (UBYTE)NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceFilterEITbit);
            epg_serv_list_filter->list_sort_type =
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowSortType);
            epg_serv_list_filter->list_type =
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowListTypeMask);
            epg_serv_list_filter->list_sub_type =
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowListSubTypeMask);
            epg_serv_list_filter->epg_info_bits =
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceEPGInfoBits);
            epg_serv_list_filter->nw_id_info.include_flag =
                (UBYTE)NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceFilterNetworkIdIncludeFlag);

            jTempArray = NAT_GET_OBJECT(env, jni_epg_srv_list_filter, windowServiceFilterNetworkId, NAT_SIG_JINT_ARR);

            if (0 != jTempArray)
            {
                nw_id_filter_size = (UBYTE)NAT_GET_ARRAY_LEN(env, jTempArray);

                jNwIdList = (jint*) NAT_GET_INTARRAY_ELEMENTS(env, jTempArray);

                if (NULL != jNwIdList)
                {
                    for (nw_idx = 0; nw_idx < nw_id_filter_size; nw_idx++)
                    {
                        epg_serv_list_filter->nw_id_info.nw_id_list[nw_idx] = jNwIdList[nw_idx];
                    }
                    epg_serv_list_filter->nw_id_info.nw_id_list_size = nw_id_filter_size;
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jTempArray, jNwIdList);
                }
            }

            epg_serv_list_filter->string_search_criteria=
                (USHORT)NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceFilterStringCriteria);
            epg_serv_list_filter->access_criteria_type=
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowAccessCriteriaType);
            epg_serv_list_filter->ca_type_mask =
                NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceCATypeMask);

            epg_serv_list_filter->user_list_source =
				NAT_GET_INT(env, jni_epg_srv_list_filter, windowServiceFilterUserListSource);

            epg_serv_list_filter->delivery_type_mask =
            	NAT_GET_INT(env,jni_epg_srv_list_filter,windowDeliveryType);

            epg_serv_list_filter->service_criteria_flags =
            	NAT_GET_INT(env, jni_epg_srv_list_filter, serviceCriteriaFlags);

            epg_serv_list_filter->service_subscription_flags =
                NAT_GET_INT(env, jni_epg_srv_list_filter, serviceSubscriptionFlags);

            epg_serv_list_filter->user_criteria_flags =
                NAT_GET_INT(env, jni_epg_srv_list_filter, userCriteriaFlags);

            status = DeSerialiseSearchString(env,
                    NAT_GET_OBJECT(env, jni_epg_srv_list_filter,
                        windowServiceFilterString, "[Ljava/lang/String;"),
                    epg_serv_list_filter);
            jObjServiceCategory  = NAT_GET_OBJECT(env, jni_epg_srv_list_filter,
                    windowServiceCategory,
                    "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;");
            NATSI_DeSerialiseDVBServiceCategoryImplObj(env, jObjServiceCategory,
                    &epg_serv_list_filter->service_genre_info);

            jObjServiceExclusion = NAT_GET_OBJECT(env, jni_epg_srv_list_filter,
                    serviceExclusionFilter,
                    "Lcom/nds/epg/servicequery/ServiceExclusionFilterCriteria;");

            DeSerialiseServiceExclusionfilterObj(env, jObjServiceExclusion,
                                    &epg_serv_list_filter->service_exclusion_crieteria);  // bnatikar
        }

        return status;
    }

static STATUS
    DeSerialiseSearchString(NatEnv *env ,jobjectArray  jSearchStringList,EPG_SERVICE_LIST_FILTER *epg_serv_list_filter)
    {
        STATUS      status                  = OK ;
 		jsize src_list_size = 0;
        jint        list_index              = 0;
        jobject searchstringlist_element = 0;

        if (jSearchStringList != 0 && epg_serv_list_filter != NULL )
        {
			src_list_size = NAT_GET_ARRAY_LEN(env, jSearchStringList);
	        if(src_list_size <= MAX_STRING_SEARCH )
            {
                /* Copy all event data in output object array   */
                for (list_index = 0; list_index < src_list_size ; list_index++)
                {
                    searchstringlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jSearchStringList, list_index);
                    if(searchstringlist_element != 0)
                    {
                    /* create c ubyte array from the java string */
                    JavaStringToDVBCUBYTEArray(env, searchstringlist_element, 
                        (UBYTE *)epg_serv_list_filter->search_string[list_index],
                        MAX_STRING_NAME_LEN, CHARSET_ANSI);
                    }
                }
            }
            else
            {
                status = ERROR;
            }
        }

        return status;
    }

static STATUS DeSerialiseSortCriteriaImplObj(NatEnv *env, jobject jSortCriteria,
    LIST_SORT_CRITERIA *list_sort_criteria)
{
    STATUS  status = ERROR;
 	JNI_LIST_SORT_CRITERIA_OBJREF jni_list_sort_criteria = NULLVAL;
 	 jni_list_sort_criteria = (JNI_LIST_SORT_CRITERIA_OBJREF)NAT_GET_OBJREF(env, jSortCriteria);


    if(jni_list_sort_criteria != NULLVAL)
    {
	 list_sort_criteria->type   = NAT_GET_INT(env, jni_list_sort_criteria, sortType);
        list_sort_criteria->order  = NAT_GET_INT(env, jni_list_sort_criteria, sortOrder);
        status = OK;
    }
    return status;
}

static STATUS DeSerialiseServiceExclusionfilterObj(NatEnv *env, jobject jObjServiceExclusion, SERVICE_EXCLUSION_CRIETERIA *service_exclusion_crieteria) //bnatikar
{
    STATUS status = ERROR;
    JNI_SERVICE_EXCLUSION_CRITERIA_REF jni_srv_excl_criteria = NULLVAL;

    jni_srv_excl_criteria = (JNI_SERVICE_EXCLUSION_CRITERIA_REF)NAT_GET_OBJREF(env, jObjServiceExclusion);

    if ((jni_srv_excl_criteria != NULLVAL) && (service_exclusion_crieteria != NULL))
    {
        service_exclusion_crieteria->exclusionCriteriMask = NAT_GET_INT(env, jni_srv_excl_criteria, exclusionCriteriMask);
        service_exclusion_crieteria->userIDMask =  NAT_GET_INT(env, jni_srv_excl_criteria, userIDMask);
        service_exclusion_crieteria->sourceMask =  NAT_GET_INT(env, jni_srv_excl_criteria, sourceMask);
        service_exclusion_crieteria->simulcastServiceLinkageId =  NAT_GET_INT(env, jni_srv_excl_criteria, simulcastServiceLinkageId);
        status = OK;
    }

    return status;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natMarkFirstNNonStoredItems(
    NatEnv *env, jclass thisClass, jint jListId, jint jSize)
{
    USHORT marked_services = 0;

    marked_services = ENGAPIServiceQueryMarkFirstNNonStoredItems((UBYTE)jListId, (USHORT)jSize);

    return (jint)marked_services;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natIsServiceMarked(
    NatEnv *env, jclass thisClass, jint jIndex, jint jListId)
{
    BOOLEAN is_service_marked = FALSE;

    is_service_marked = ENGAPIServiceQueryGetMarkedState((USHORT)jIndex, (UBYTE)jListId);

    return (jint)is_service_marked;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natMarkUnmarkServiceAtIndex(
    NatEnv *env, jclass thisClass, jint jIndex, jint jListId, jint jOpId)
{
    USHORT num_services = 0;

    num_services = ENGAPIServiceQueryMarkUnmarkServiceAtIndex((USHORT)jIndex,
        (UBYTE)jListId, (UBYTE)jOpId);

    return (jint)num_services;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natMarkUnmarkAllServices(
    NatEnv *env, jclass thisClass, jint jListId, jint jOpId)
{
    USHORT num_services = 0;

    num_services = ENGAPIServiceQueryMarkUnmarkAllServices((UBYTE)jListId,
        (UBYTE)jOpId);

    return (jint)num_services;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natRemoveAllMarkedServices(
    NatEnv *env, jclass thisClass, jint jListId)
{
    USHORT num_services = 0;

    num_services = ENGAPIServiceQueryRemoveAllMarkedServices((UBYTE)jListId);

    return (jint)num_services;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natCopyEPGServiceList(
    NatEnv *env, jclass thisClass, jint jListId, jint jOperation, jobject jSourceList)
{
    USHORT num_services = 0;
    JNI_EPG_SERVICE_LIST_IMPL_OBJREF jni_epg_srv_list = NULLVAL;

    if ( jSourceList != 0 )
    {
        jni_epg_srv_list = (JNI_EPG_SERVICE_LIST_IMPL_OBJREF)NAT_GET_OBJREF(env, jSourceList);

        if ( jni_epg_srv_list != NULLVAL )
        {
            num_services = ENGAPIServiceQueryCopyEPGServiceList((UBYTE)jListId,
                (UBYTE)NAT_GET_INT(env,jni_epg_srv_list,listID), (USHORT)jOperation);
        }
    }

    return num_services;
}

NATEXPORT jint NATCALL NATSERVICEQUERY_natGetMaxNetworkIDs (NatEnv *env, jclass thisClass)
{
    return MAX_NETWORK_ID;
}

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
NATEXPORT jint NATCALL NATSERVICEQUERY_natGetAssociatedDeliveryType (NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
{
    LOCATOR locator = {0};
    STATUS ret_status = ERROR;   
    UBYTE delivery_type = 0; /* Invalid delivery type */

    if(jObjServiceLocator != 0)
    {
        ret_status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,jObjServiceLocator,&locator);
        if((OK == ret_status) &&
           ((LOCATOR_TYPE_DVB_SERVICE == locator.loc_type) ||
            (LOCATOR_TYPE_DVB_REF_SERVICE == locator.loc_type) ||
            (LOCATOR_TYPE_DVB_TS_SERVICE == locator.loc_type)))
        {
             ret_status = ENGAPIDvbSimGetAssociatedDeliveryType(&locator.loc.srv_ref, &delivery_type);           
        }
      
    }

    return delivery_type;
}
#endif

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
