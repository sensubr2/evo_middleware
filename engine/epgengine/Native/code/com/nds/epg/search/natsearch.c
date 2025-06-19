/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of Search Module						  *
*  File Name		   :  natSearch.c										  *
*  Author			   :  Dipankar Dey										  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with Search 					  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.4  $$Author:   satisha  $$Date:   Apr 13 2007 21:09:48  $ *
*																			  *
******************************************************************************/

/* System common headers */
#include <stdio.h>
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apicdb.h"
#include "apirtc.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apicontext.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "advsearch.h"

/* interactive_headers specific headers */
#include "applog.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natlocator.h"
#include "natsi.h"
#include "natutil.h"
#include "natsearch.h"
#include "nds_comm.h"
#include "azlisting.h"
#include "extevtsearch.h"
#include "corestubs.h"
#include "com_nds.h"

#define EPGE_DBG(params)

void  com_nds_core_epg_search_shutdown(void);

static jobject	 SearchCallbackObj  = 0;
static NAT_METHOD SearchCallbackObjMeth = NULLVAL;

static jobject	 AdvanceSearchCallbackObj  = 0;
static NAT_METHOD AdvanceSearchCallbackObjMeth = NULLVAL;
static NatEnv *CallbackEnv = NULL;

#ifdef FEATURE_ADVANCE_SEARCH
static ADV_SEARCH_RESULT	f_adv_search_results={0};
#endif /*FEATURE_ADVANCE_SEARCH*/

/* To identify that which search, between AZ or Extended, application has initiated */
static UBYTE
	f_cache_search_type = SEARCH_TYPE_NONE;

static void
	NotifyJava_SearchManagerSearchSuccess(_in_ UBYTE search_status);

#ifdef FEATURE_ADVANCE_SEARCH
static void
	NotifyJava_SearchManagerAdvanceSearchSucess(_in_ USHORT status,_in_ USHORT resultCount);

static STATUS
	FillAdvanceSearchParamsStruct(_out_ CDB_SEARCH_PARAMS *advsearchparam,_in_ SEARCH_FILTER *search_filter );

static STATUS
	SerialiseAdvanceSearchResultList(void *env,CDB_SEARCH_RESULT *advSearchResultList, jobjectArray jObjArrayAdvSearchRes,jint jGetNElements);

/* Populates DVBEvent isSeries property.*/
static STATUS PopulateDVBEventIsSeriesProperty(void *env, jobjectArray jObjArrayAdvSearchRes, jint jGetNElements);
#endif /*FEATURE_ADVANCE_SEARCH*/

/*static STATUS
	PopulateJavaEventLocatorObjArray(void *env, jobjectArray jObjArrayEventList, jint jStartIdx,
		jint jNumEvent,  DVB_EVENT_LIST *evt_list);*/

static STATUS
	DeSerialiseSearchFilter(void *env, jobject jObjAzEventSearchFilter, SEARCH_FILTER *search_filter);

static USHORT
	CollapseJavaStringToSearchString(_in_ void *env,
									   _in_ jstring javaString,
									   _out_ USHORT *searchString,
									   _in_ UBYTE searchType);

#ifdef FEATURE_ADVANCE_SEARCH
static STATUS InitialiseAdvanceSearchListCache(USHORT max_results);

static void FreeAdvanceSearchListCache(void);
#endif

/* Search module shutdown function, it will be called from platform shutdown */
void
	com_nds_core_epg_search_shutdown(void)
	{
		SearchCallbackObj  = 0;
		SearchCallbackObjMeth = NULLVAL;
		AdvanceSearchCallbackObj =0;
		AdvanceSearchCallbackObjMeth = NULLVAL;
#ifdef FEATURE_AZ_SEARCH
		ENGAPIAZListingRegisterHandler(NULL);
#endif /* FEATURE_AZ_SEARCH */
		ENGAPIExtEvtSearchRegisterEventSearchHandler(NULL);
#ifdef FEATURE_ADVANCE_SEARCH
		ENGAPIAdvanceSearchRegisterListenerHandler(NULL);
#endif /*FEATURE_ADVANCE_SEARCH*/
              CallbackEnv = NULL;
	}

/*This method can be called to register caller object*/
/*First method of this object will receive event*/

/************************************************************************
	A-Z Feature Listing
 ************************************************************************/

/* Commences the AZ Event search */
NATEXPORT jint NATCALL NATSEARCH_natStartSearch(NatEnv *env, jclass thisClass,  jobject jObjAzEventSearchFilter)
	{
		jint						ret 					=	JNI_ERROR		;
		STATUS						status					=	ERROR			;
		SEARCH_FILTER 		        search_filter 		=	{0} 			;

#ifdef FEATURE_AZ_SEARCH
		static
		AZ_LIST_SEARCH_CRITERIA search_criteria 		=	{0};
#endif /*FEATURE_AZ_SEARCH*/
		USHORT search_string[MAX_ADV_SEARCH_STRING_LEN] =	{0};
#ifdef FEATURE_ADVANCE_SEARCH
		CDB_SEARCH_CRITERIA advance_search_criteria = {0};
		CDB_SEARCH_PARAMS advance_search_param = {0};
#endif /*FEATURE_ADVANCE_SEARCH*/

		if(jObjAzEventSearchFilter)
		{
			search_filter.search_string = search_string;
			status = DeSerialiseSearchFilter(env,
													jObjAzEventSearchFilter,
													&search_filter);

			if(status == OK)
			{
				switch(search_filter.search_type)
				{
					case SEARCH_TYPE_EVENT_GENRE:
					case SEARCH_TYPE_EPG_INFO:

					status = ENGAPIExtEvtSearchStartSearch(&search_filter, FALSE);
						break;
#ifdef FEATURE_AZ_SEARCH
					case SEARCH_TYPE_AZ:

					/*	for(index = 0; index < search_filter.search_criteria.no_of_chars; index++)
						{
							search_string[index] = search_filter.search_criteria.search_string[index];
						}*/
						search_criteria.search_string
							=  search_string;
						search_criteria.no_of_chars
							= search_filter.no_of_chars;
						search_criteria.event_genre
							= (UBYTE)search_filter.event_genre;
						search_criteria.service_genre
							= (UBYTE)search_filter.dvb_service_filter.service_genre_info.genre_list[0];
						search_criteria.event_genre_condition
							= search_filter.event_genre_condition ;
						search_criteria.epg_info_bit
							= search_filter.epg_info_bit;

						status = ENGAPIAZListingStartSearch(&(search_criteria));
						break;
#endif /* FEATURE_AZ_SEARCH */
#ifdef FEATURE_ADVANCE_SEARCH
					case SEARCH_TYPE_WORD:
					case SEARCH_TYPE_WILDCARD:
					case SEARCH_TYPE_START_WORD:
						advance_search_param.search_criteria = &advance_search_criteria;
						FillAdvanceSearchParamsStruct(&advance_search_param, &search_filter);
						status = ENGAPIAdvanceSearchStartSearch(&advance_search_param);
						break;
#endif /*FEATURE_ADVANCE_SEARCH*/

					default:
						status = ERROR;
				}

				if(status != ERROR)
				{
                    if(f_cache_search_type == SEARCH_TYPE_NONE)
                    {
                        ret = JNI_OK;
                        f_cache_search_type = search_filter.search_type;
                    }
                    else
                    {
                        ret = (jint)status;
                    }
				}
			}
        }

		return ret;
	}

/* Registers the application for the AZ Event search succesful notification */
NATEXPORT jint NATCALL NATSEARCH_natSetSearchCallback(NatEnv *env, jclass thisClass,  jobject jObjEventSearchCallback)
	{
        i16 firstMethodIndx = 0;
		if ((env == NULL) || (jObjEventSearchCallback == 0))
		{
			if (SearchCallbackObj)
			{
                NAT_CLEAR_PERSIST_OBJECT(env, SearchCallbackObj);
				SearchCallbackObj  = 0;
			}
            SearchCallbackObjMeth = NULLVAL;
#ifdef FEATURE_AZ_SEARCH
			ENGAPIAZListingRegisterHandler(NULL);
#endif /* FEATURE_AZ_SEARCH */
			ENGAPIExtEvtSearchRegisterEventSearchHandler(NULL);
		}
		else
		{
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjEventSearchCallback);
			if(clsp != NULLVAL)
			{
				SearchCallbackObj = jObjEventSearchCallback;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            SearchCallbackObjMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "eventSearchSuccess", "(B)V");
	            SearchCallbackObj = NAT_SET_PERSIST_OBJECT(env, SearchCallbackObj);
	            CallbackEnv = env;
#ifdef FEATURE_AZ_SEARCH
				ENGAPIAZListingRegisterHandler(NotifyJava_SearchManagerSearchSuccess);
#endif /* FEATURE_AZ_SEARCH */
				ENGAPIExtEvtSearchRegisterEventSearchHandler(NotifyJava_SearchManagerSearchSuccess);
			}
			else
			{
				EPGE_DBG(("NATSEARCH_natSetSearchCallback: Failed to set call back"));
			}
		}
		return JNI_OK;
	}

/* Stops the session searching the AZ Event */
NATEXPORT jint NATCALL NATSEARCH_natStopSearch(NatEnv *env, jclass thisClass )
	{
		jint	ret 	=	JNI_ERROR;
		STATUS	status	=	ERROR;

		if(f_cache_search_type != SEARCH_TYPE_NONE)
		{
		switch (f_cache_search_type)
			{
			case SEARCH_TYPE_EVENT_GENRE:
			case SEARCH_TYPE_EPG_INFO:
				status = ENGAPIExtEvtSearchStopSearch();
				break;
#ifdef FEATURE_AZ_SEARCH

			case SEARCH_TYPE_AZ:
				status = ENGAPIAZListingStopSearch();

				break;
#endif /*FEATURE_AZ_SEARCH*/
#ifdef FEATURE_ADVANCE_SEARCH
			case SEARCH_TYPE_WORD:
			case SEARCH_TYPE_WILDCARD:
			case SEARCH_TYPE_START_WORD:
				status = ENGAPIAdvanceSearchStopSearch();
				break;
#endif /*FEATURE_ADVANCE_SEARCH				*/
			default:
				break;
			}
			f_cache_search_type = SEARCH_TYPE_NONE;
			ret = JNI_OK;
		}
		return ret;
	}

#ifdef FEATURE_AZ_SEARCH
NATEXPORT jint NATCALL NATSEARCH_natGetAZEvent(NatEnv *env, jclass thisClass, jint jOffset, jint jNavigateDir,
			jobject jDVBEventLocator, jobject jMainCollapsedEventLocator, jboolean jIsCollapsedEventList)
	{
		jint				ret 		 =	JNI_ERROR;
		STATUS				status		 =	ERROR;
		SEARCHED_EVENT_TYPE event_type	 =	NORMAL_EVENT;
		LOCATOR 			locator 	 =	{0};
        LOCATOR             collapsed_evt_loc = {0};

		if(jDVBEventLocator)
		{
            if(jIsCollapsedEventList)
            {
                event_type = COLLAPSED_EVENT;
            }
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jMainCollapsedEventLocator, &collapsed_evt_loc);
            if(status == OK)
            {
                status = ENGAPIAZListingGetEventInfo((AZ_NAVIGATION_DIRECTION)jNavigateDir, (UBYTE)jOffset,
								&event_type, &locator, &collapsed_evt_loc);

			    if(status == OK)
			    {
				    status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env,
						    jDVBEventLocator, &locator);

				    if(status == OK)
				    {
					    ret = event_type;
				    }
			    }
            }
		}
		return ret;
	}

NATEXPORT jint NATCALL NATSEARCH_natGetEvenIndexFromList (NatEnv *env, jclass thisClass, jstring jJumpString)
{
	jint	jRet 				= JNI_ERROR;
	ULONG   event_index			= 0;
	UBYTE	jump_string [MAX_NUM_SEARCH_CHARACTERS] 	= {0};
	STATUS	status = ERROR;

	JavaStringToCUBYTEArray(env, jJumpString, jump_string, MAX_NUM_SEARCH_CHARACTERS);
	status = ENGAPIAZListingGetEventIndexFromList (jump_string, &event_index);
	if(status == OK)
	{
		jRet = event_index;
	}

	return jRet;
}

NATEXPORT jint NATCALL NATSEARCH_natGetAZEventAt(NatEnv *env, jclass thisClass, jint jOffset, jint jNavigateDir,
		jobject jDVBEventLocator, jobject jMainCollapsedEventLocator, jboolean jIsCollapsedEventList)
	{
		jint					ret 			=	JNI_ERROR;
		STATUS					status			=	OK;
		SEARCHED_EVENT_TYPE 	event_type		=  NORMAL_EVENT;
		LOCATOR 				locator 		=	{0};
	    LOCATOR                 collapsed_evt_loc = {0};

		if(jDVBEventLocator)
		{
            if(jIsCollapsedEventList)
            {
                event_type = COLLAPSED_EVENT;
            }

            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jMainCollapsedEventLocator, &collapsed_evt_loc);
            if(status == OK)
            {
			    status = ENGAPIAZListingGetEventInfoAtIndex((AZ_NAVIGATION_DIRECTION)jNavigateDir, (UBYTE)jOffset,
								    &event_type, &locator, &collapsed_evt_loc);


			    if(status == OK)
			    {
				    status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env,
								    jDVBEventLocator, &locator);
				    if(status == OK)
				    {
					    ret = event_type;
				    }
			    }
            }
		}
		return ret;
	}

NATEXPORT jint NATCALL NATSEARCH_natSetCurrentIndex(NatEnv *env, jclass thisClass,  jint jOffset, jint jNavigateDir, jboolean jIsCollapsedEventList)
	{
		jint				ret 	=	JNI_ERROR;
		STATUS				status	=	ERROR;

		SEARCHED_EVENT_TYPE 	event_type		=  NORMAL_EVENT;
		LOCATOR 				dummy_locator 	=	{0};

		status = ENGAPIAZListingGetEventInfo((AZ_NAVIGATION_DIRECTION)jNavigateDir, (UBYTE)jOffset,
								&event_type, &dummy_locator, &dummy_locator);

		if(status == OK)
		{
			ret = JNI_OK;
		}
		return ret;
	}

NATEXPORT jint NATCALL NATSEARCH_natGetCollapsedAZEventListSize(NatEnv *env, jclass thisClass,  jobject jParentDVBEventLocator)
	{
		STATUS	status	= ERROR;
		jint	ret 	= JNI_ERROR;
		USHORT	number_of_events	=	0;
		LOCATOR locator =	{0};

		if(jParentDVBEventLocator)
		{
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator (env,
							jParentDVBEventLocator, &locator);

			if(status == OK)
			{
				status = ENGAPIAZListingGetNumCollapsedEvents(&locator, &number_of_events);
			}
		}
		if(status == OK)
		{
			ret = number_of_events;
		}
		return ret;
	}

NATEXPORT jint NATCALL NATSEARCH_natGetNormalAZEventListSize(NatEnv *env, jclass thisClass)
	{
		STATUS	status	= ERROR;
		jint	ret 	= JNI_ERROR;
		USHORT	number_of_events	=	0;

		status = ENGAPIAZListingGetNumNormalEvents(&number_of_events);

		if(status == OK)
		{
			ret = number_of_events;
		}
		return ret;
	}
#endif /* FEATURE_AZ_SEARCH */

NATEXPORT jint NATCALL NATSEARCH_natGetExtendedEventListCacheSize(NatEnv *env, jclass thisClass)
	{
		return (jint)ENGAPIExtEvtSearchGetExtEventListCacheSize();
	}

NATEXPORT jint NATCALL NATSEARCH_natUpdateExtendedEventList(NatEnv *env, jclass thisClass,  jint jNumberOfEvents)
	{
        STATUS status               =   ERROR;
        SEARCH_FILTER search_filter = {0};

        search_filter.window_number_of_events = (USHORT)jNumberOfEvents;

        status = ENGAPIExtEvtSearchStartSearch(&search_filter, TRUE);

		return (jint)ENGAPIExtEvtSearchGetExtEventListCacheSize();
	}

NATEXPORT jint NATCALL NATSEARCH_natGetExtendedEvent(NatEnv *env, jclass thisClass,  jint jIndex, jobject jDvbEventLocator)
	{
		jint				jRet				= JNI_ERROR 	;
		STATUS				status				= ERROR 		;
		LOCATOR		        locator			    = {0}			;

		status = ENGAPIExtEvtSearchGetExtEvent((USHORT)jIndex, &locator);

		if(status == OK)
		{
             status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env,
								    jDvbEventLocator, &locator);
			if(status == OK)
			{
				jRet = JNI_OK;
			}
		}
		return jRet;
	}

NATEXPORT jboolean NATCALL NATSEARCH_natIsUpdatable(NatEnv *env, jclass thisClass)
	{
        	return (jboolean)ENGAPIExtEvtSearchHasMoreEventInQueue();
	}

/********************************************************************/
/****** 		static functions							   ******/
/********************************************************************/

/* Java callback function for the SI table aquition */
static void
	NotifyJava_SearchManagerSearchSuccess(_in_ UBYTE search_status)
	{

        if ( SearchCallbackObjMeth != NULLVAL)
		{

            CALL_VOID_METHOD_NPARAMS(CallbackEnv, SearchCallbackObjMeth,
                                                             SearchCallbackObj, 0, 1, search_status);

		}
	}

/*
static STATUS
	PopulateJavaEventLocatorObjArray(void *env, jobjectArray jObjArrayEventList, jint jStartIdx,
		jint jNumEvent,  DVB_EVENT_LIST *evt_list)
	{

		STATUS						status				= ERROR 		;
		USHORT						index				= 0 			;
		jobject 					*jObjDvbEventLocator= NULL			;
		LOCATOR 					loc 				= {0}			;
		SERVICE_TYPE				svc_type			= 0 			;
		LOCATOR 					loc_2				= {0}			;


		if(jObjArrayEventList != 0)
		{
			jObjDvbEventLocator = JARRAY_OBJREF_DATA(env, jObjArrayEventList);

			if(jObjDvbEventLocator != NULL)
			{
				status = OK;
			}

			for(index = 0; ((index < jNumEvent) && (jObjDvbEventLocator[index] != 0)); index++)
			{
				loc.loc.evt_ref = evt_list->evt_ref_list[index];

				loc_2.loc.srv_ref.original_network_id = loc.loc.evt_ref.original_network_id;
				loc_2.loc.srv_ref.transport_stream_id = loc.loc.evt_ref.transport_stream_id;
				loc_2.loc.srv_ref.service_id = loc.loc.evt_ref.service_id;

				ENGAPIDvbSimGetServiceType(&loc_2, &svc_type);

				if (svc_type == SRVC_TYPE_NVOD_REFERENCE)
				{
					loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
				}
				else if (svc_type == SRVC_TYPE_NVOD_TIME_SHIFT)
				{
					loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
				}
				else
				{
					loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
				}

				status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjDvbEventLocator[index], &loc);
			}
		}

		return status;
	}
*/
static USHORT
	CollapseJavaStringToSearchString(_in_ void *env,
									   _in_ jstring javaString,
									   _out_ USHORT *searchString,
									   _in_ UBYTE searchType)
	{
		USHORT	rc		= ERROR;
		USHORT	len 	= (int)NAT_GET_STRING_LEN(env, javaString);
		jchar	*chars	= NAT_GET_STRING_CHARS(env, javaString);
		USHORT max_len = (searchType==SEARCH_TYPE_AZ)?MAX_NUM_SEARCH_CHARACTERS: MAX_ADV_SEARCH_STRING_LEN;

		if(chars != NULL)
		{
			if(len > max_len)
			{
				len  = max_len;
			}
			if ( ( javaString != 0 ) && ( len <= MAX_STRING_BUFFER_SIZE ) && ( chars != NULL ) )
			{
				rc = 0;
				for ( rc = 0; rc < len; rc++)
				{
					searchString[rc] = (USHORT) chars[rc];
				}
			}
			NAT_RELEASE_STRING_CHARS(env, javaString, chars);
		}
		return len;

	}

static STATUS
	DeSerialiseSearchFilter(_in_ void *env,
								   _in_ jobject jObjAzEventSearchFilter,
								   _out_ SEARCH_FILTER *search_filter)
	{
        STATUS							status						=	ERROR;
        JNI_SEARCH_FILTER_IMPL_REF jni_event_search_filter        =   NULLVAL;
        JNI_DVB_SERVICE_CATEGORY_IMPL_REF jni_dvb_service_category   =   NULLVAL;
		GENERIC_EVENT_CATEGORY	event_category 	= {0};
        UBYTE                           epg_info_bytes_len           =   0;
        UBYTE                           *epg_info_bytes              =   NULL;
		UBYTE							evt_category_mask			= 0x00;
        jobject temp_serviceFilter = 0;
        jbyteArray temp_epgInfoBytes = 0;
        jchar                           *chars                      = 0;
        USHORT                          dvbCharset                  = CHARSET_ANSI;
	 jobject display_info = 0;


		jni_event_search_filter =
            (JNI_SEARCH_FILTER_IMPL_REF)NAT_GET_OBJREF(env, jObjAzEventSearchFilter);

        if(jni_event_search_filter != NULLVAL)
		{
            search_filter->event_start_time
                = NAT_GET_INT(env, jni_event_search_filter, eventStartTime);
            search_filter->table_type
                = NAT_GET_INT(env, jni_event_search_filter, tableType);
            search_filter->user_id
                = (USHORT)NAT_GET_INT(env, jni_event_search_filter, userId);
            search_filter->search_type
                = (UBYTE)NAT_GET_INT(env, jni_event_search_filter, searchType);


			search_filter->no_of_chars	= CollapseJavaStringToSearchString(env,
                    NAT_GET_OBJECT(env, jni_event_search_filter, searchString, "Ljava/lang/String;"), search_filter->search_string,search_filter->search_type);
            /* ULive01133400 - Convert Java String to DVB string */
            if (search_filter->search_type != SEARCH_TYPE_AZ)
            {
		  display_info = NAT_GET_OBJECT(env, jni_event_search_filter, searchString, "Ljava/lang/String;");
                JavaStringToDVBCUBYTEArray(env,
                                display_info,
                                (UBYTE *)search_filter->search_string,
                                MAX_ADV_SEARCH_STRING_LEN,
                                CHARSET_ANSI);

                /* In case of Non ANSI char set, not required to pass char set to Core as prefix */
                chars = NAT_GET_STRING_CHARS(env, display_info);
                if (chars != NULL)
                {
                    dvbCharset = determineDVBCharset(chars, search_filter->no_of_chars);
					/*CQ ULive02393784 : For 8859 character set, 2 more bytes are added after DVB prefix, so handling it while searching by skipping total 3 bytes
						including DVB prefix. This issue was observed on Skymexico boxes*/
					if(dvbCharset == CHARSET_8859)
					{
						search_filter->search_string = (USHORT *)(((UBYTE *)search_filter->search_string) + 3);
					}
                    else if ((dvbCharset != CHARSET_ANSI) && (dvbCharset != CHARSET_INVALID))
                    {
                        search_filter->search_string = (USHORT *)(((UBYTE *)search_filter->search_string) + 1);
                    }
			NAT_RELEASE_STRING_CHARS(env, display_info, chars);
                }
            }

            temp_epgInfoBytes = NAT_GET_OBJECT(env, jni_event_search_filter, epgInfoBytes, "[B");

            if(temp_epgInfoBytes!= 0)
            {

                epg_info_bytes_len   = (UBYTE)NAT_GET_ARRAY_LEN(env, temp_epgInfoBytes);
                epg_info_bytes       = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, temp_epgInfoBytes);
                if (epg_info_bytes != NULL)
                {
                    /* As now we are using only one byte so directly accessing 0th element  */
		            search_filter->epg_info_bit = (UBYTE)epg_info_bytes[0];
                    NAT_RELEASE_BYTEARRAY_ELEMENTS(env, temp_epgInfoBytes, epg_info_bytes);
                }
            }

            /*Deserialise the DVB service filter*/
            temp_serviceFilter = NAT_GET_OBJECT(env, jni_event_search_filter, serviceFilter, "Lcom/nds/core/epg/si/service/DVBServiceFilterImpl;");
            if( temp_serviceFilter != 0)
            {

                NATSI_DeSerialiseDVBServiceFilterImplObj(env, temp_serviceFilter ,
                                            &(search_filter->dvb_service_filter));
            }

            /*Deserialise the DVB service category filter*/
			jni_dvb_service_category =
                (JNI_DVB_SERVICE_CATEGORY_IMPL_REF)NAT_GET_OBJREF(env,
                                        (NAT_GET_OBJECT(env, jni_event_search_filter, serviceCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;")));
            if(jni_dvb_service_category != NULLVAL)
			{
                search_filter->dvb_service_filter.serv_type_mask |= DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY;
			}


            status = NATSI_DeSerialiseGenericEventCategoryImplObj(env, (NAT_GET_OBJECT(env, jni_event_search_filter, eventCategory, "Lcom/nds/epg/si/event/GenericEventCategory;")), &event_category);
			if(status == OK)
			{
				search_filter->event_genre 		=  event_category.EventCategory;

/*				search_filter->search_criteria.event_genre
					= (((UBYTE)(jni_dvb_event_category->jMainCategory)) & 0x0F) << 4;
				search_filter->search_criteria.event_genre
					|= ((UBYTE)(jni_dvb_event_category->jSubCategory)) & 0x0F;*/

				evt_category_mask = event_category.EventCategoryMask;
				search_filter->genre_mask = evt_category_mask;

				search_filter->event_genre_condition = (UBYTE)IGNORE_EVENTGENRE_IGNORE_SUBGENRE;

				if(evt_category_mask != 0x00)
				{
					if((evt_category_mask & 0x0F) == 0x00)
					{
					    search_filter->event_genre &= 0x00F0;/*nullify the subgenre*/
						search_filter->event_genre_condition = CHECK_EVENTGENRE_IGNORE_SUBGENRE;
					}
					else
					{
						search_filter->event_genre_condition = CHECK_EVENTGENRE_CHECK_SUBGENRE;
					}
				}
			}

            search_filter->window_number_of_events  = (USHORT)NAT_GET_INT(env, jni_event_search_filter, windowNumberOfEvents);
            search_filter->window_duration          = NAT_GET_INT(env, jni_event_search_filter, windowDuration);
            search_filter->window_filter_mask       =  NAT_GET_INT(env, jni_event_search_filter, windowEventFilterMaskId);
            search_filter->search_combo = (USHORT)NAT_GET_INT(env, jni_event_search_filter, searchField);
            search_filter->sort_field= NAT_GET_INT(env, jni_event_search_filter, sortField);
            search_filter->search_end_time= (USHORT)NAT_GET_INT(env, jni_event_search_filter, searchEndTime);
            search_filter->event_rating= NAT_GET_BYTE(env, jni_event_search_filter, eventRating);
            search_filter->event_content = NAT_GET_BYTE(env, jni_event_search_filter, eventContent);
            NDS_COMM_ConvertJavaTimeToNDSTime((ULONG)NAT_GET_INT(env, jni_event_search_filter, searchTime), &(search_filter->search_time));
			status = OK;
		}
		return status;
	}


#ifdef FEATURE_ADVANCE_SEARCH

static void
	NotifyJava_SearchManagerAdvanceSearchSucess(_in_ USHORT status,_in_ USHORT resultCount)
	{

        if ( AdvanceSearchCallbackObjMeth != NULLVAL)
		{

            CALL_VOID_METHOD_NPARAMS(CallbackEnv, AdvanceSearchCallbackObjMeth,
                                                             AdvanceSearchCallbackObj, 0, 2, status, resultCount);
		}
	}

/* Registers the application for the Advance search succesful notification */
NATEXPORT jint NATCALL NATSEARCH_natSetAdvanceSearchCallback(NatEnv *env, jclass thisClass, jobject jObjEventSearchCallback)
	{
        i16 firstMethodIndx = 0;
		if ((env == NULL) || (jObjEventSearchCallback == 0))
		{
			if (AdvanceSearchCallbackObj)
			{
                NAT_CLEAR_PERSIST_OBJECT(env, AdvanceSearchCallbackObj);
				AdvanceSearchCallbackObj  = 0;
			}
            AdvanceSearchCallbackObjMeth = NULLVAL;
			ENGAPIAdvanceSearchRegisterListenerHandler(NULL);
		}
		else
		{
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjEventSearchCallback);
			if(clsp != NULLVAL)
			{
				AdvanceSearchCallbackObj		= jObjEventSearchCallback;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            AdvanceSearchCallbackObjMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "advanceSearchSuccess", "(BI)V");
	            AdvanceSearchCallbackObj = NAT_SET_PERSIST_OBJECT(env, AdvanceSearchCallbackObj);
	            CallbackEnv = env;
				ENGAPIAdvanceSearchRegisterListenerHandler(NotifyJava_SearchManagerAdvanceSearchSucess);
			}
			else
			{
				EPGE_DBG(("NATSEARCH_natSetAdvanceSearchCallback: Failed to set the call back"));
			}
		}
		return JNI_OK;
	}

NATEXPORT jint NATCALL NATSEARCH_natCreateAdvanceSearchResListCache(NatEnv *env, jclass thisClass, jint jOffset)
{
    jint    jRet            = JNI_ERROR;
    USHORT  direction       = 0;
    USHORT  get_num_results = 0;
    STATUS  status          = ERROR;

    /* API will return the max number of results per page*/
    get_num_results = ENGAPIAdvanceSearchGetNumOfResults();

    status = InitialiseAdvanceSearchListCache(get_num_results);
    if (OK == status)
    {
        status = ENGAPIAdvanceSearchGetResultList((USHORT)jOffset, &get_num_results, direction, &f_adv_search_results);
        if ((OK != status) || (get_num_results == 0))
        {
            /* Free the allocated memory since no results were found in the search */
            FreeAdvanceSearchListCache();
        }
        else if (OK == status)
        {
            jRet =(jint) get_num_results;
        }
    }
    return jRet;
 }

NATEXPORT jint NATCALL NATSAERCH_natGetAdvanceSearchResList(NatEnv *env, jclass thisClass, jobjectArray jObjArrayAdvSearchRes,jint jGetNElements)
{
    jint    jRet = JNI_ERROR;

    if (jObjArrayAdvSearchRes !=0)
    {
        SerialiseAdvanceSearchResultList(env, f_adv_search_results.adv_search_result_list, jObjArrayAdvSearchRes,jGetNElements);
        PopulateDVBEventIsSeriesProperty(env, jObjArrayAdvSearchRes, jGetNElements);
        {
            jRet = JNI_OK;
        }
        /* Freeing the allocated memory after populating the object*/
        FreeAdvanceSearchListCache();

    }
    return jRet;
}

/*CQ:ULive00662995 - This is temporary fix.
  Once Core provides new CDB result structure with all DVB event properties then remove this fix */
static STATUS PopulateDVBEventIsSeriesProperty(void *env, jobjectArray jObjArrayAdvSearchRes, jint jGetNElements)
{
    STATUS status = ERROR;
    BOOLEAN is_series = 0;
    USHORT index = 0;
    USHORT no_of_elements = (USHORT)jGetNElements;
    JNI_DVB_EVENT_IMPL_REF jni_dvb_event_impl = NULLVAL;
    LOCATOR loc = {0};

    if (jObjArrayAdvSearchRes != 0)
    {
        for (index = 0; (index < no_of_elements); index++)
	    {
	     if(NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayAdvSearchRes, index) != 0)
	     {
                jni_dvb_event_impl = (JNI_DVB_EVENT_IMPL_REF) NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayAdvSearchRes, index));
	        if (jni_dvb_event_impl != NULLVAL)
	        {
	        	NATLOCATOR_DeSerialiseLocatorToEngineLocator (env, NAT_GET_OBJECT(env, jni_dvb_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
	            ENGAPIDvbEimIsSeriesEvent(&loc, &is_series);
	            NAT_SET_INT(env, jni_dvb_event_impl, isSeriesEvent, is_series ? JNI_TRUE : JNI_FALSE);
	        }
	        }
	    }
    }
    return status;
}

static STATUS
	FillAdvanceSearchParamsStruct(_out_ CDB_SEARCH_PARAMS *advsearchparam, _in_ SEARCH_FILTER *search_filter )
	{
		advsearchparam->start_time_of_search			= (USHORT) search_filter->event_start_time;
		advsearchparam->end_time_of_search			= (USHORT) search_filter->search_end_time;
		advsearchparam->search_criteria->search_combo	= (USHORT)search_filter->search_combo;
		advsearchparam->search_criteria->sort_field		= (USHORT)search_filter->sort_field;
		advsearchparam->search_criteria->event_rating	= (UBYTE) search_filter->event_rating;
		advsearchparam->search_criteria->event_content	= (UBYTE) search_filter->event_content;
		advsearchparam->search_criteria->event_genre	= (UBYTE) search_filter->event_genre;
              advsearchparam->event_time            =     search_filter->search_time;
        advsearchparam->search_criteria->input_string   = (char *)search_filter->search_string;

		switch (search_filter->search_type)
		{
			case SEARCH_TYPE_WORD:
				advsearchparam->search_criteria->type = CDB_WORD_MATCH;
				break;
			case SEARCH_TYPE_WILDCARD:
				advsearchparam->search_criteria->type = CDB_WILD_CARD;
				break;
			case SEARCH_TYPE_START_WORD:
				advsearchparam->search_criteria->type = CDB_STARTS_WITH;
				break;
		}

		return OK;
	}



static STATUS
	SerialiseAdvanceSearchResultList(void *env,CDB_SEARCH_RESULT *advSearchResultList, jobjectArray jObjArrayAdvSearchRes,jint jGetNElements)
	{
        JNI_DVB_EVENT_IMPL_REF jni_dvb_event_impl         = NULLVAL;
		CDB_SEARCH_RESULT 			*adv_search_result			= NULL;
		USHORT 						list_index					= 0;
		USHORT 						no_of_elements 				= 0;
		NDS_TIME 					nds_time 					= {0};
		LOCATOR						evt_loc						= {0};
		STATUS						status						= ERROR;
		jobject						jtempObjEvtName				= 0;
        UBYTE si_data = 0;
    	UBYTE si_content = 0;
    	UBYTE si_flags = 0;
        jint tempEvtStartTime = 0;
        jobject tempevtCategory = 0;

		no_of_elements 				= (USHORT)jGetNElements;
		for(list_index =0;list_index<no_of_elements;list_index++)
		{
		adv_search_result		= &(advSearchResultList[list_index]);
		jtempObjEvtName = JavaStringFromCByteArray(env,(UBYTE *)adv_search_result->event_name);
                jni_dvb_event_impl  = (JNI_DVB_EVENT_IMPL_REF) NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayAdvSearchRes, list_index));
                if(jni_dvb_event_impl != NULLVAL)
		 {
                NAT_SET_OBJECT(env, jni_dvb_event_impl, evtName, "Ljava/lang/String;", jtempObjEvtName);
                NAT_SET_INT(env, jni_dvb_event_impl, evtRating, (jint)adv_search_result->event_parental_rating);
                NAT_SET_INT(env, jni_dvb_event_impl, evtDuration, (jint)adv_search_result->event_duration * 1000);
				si_data = adv_search_result->event_content;

                ENGAPIDvbEimGetEventContent(&si_data, &si_content);
                ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

                NAT_SET_INT(env, jni_dvb_event_impl, evtUserNibble, (jint)si_data);
                NAT_SET_INT(env, jni_dvb_event_impl, evtContent, (jint)si_content);
                NAT_SET_INT(env, jni_dvb_event_impl, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
                NAT_SET_INT(env, jni_dvb_event_impl, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
                NAT_SET_INT(env, jni_dvb_event_impl, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);


		              nds_time.mjd    					= adv_search_result->event_start_day;
				nds_time.mutc   					= adv_search_result->event_start_time;
                APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&tempEvtStartTime);
                NAT_SET_INT(env, jni_dvb_event_impl, evtStratTime, tempEvtStartTime);

                tempevtCategory = NAT_GET_OBJECT(env, jni_dvb_event_impl, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;");
                NATSI_SerialiseGenericEventCategoryImplObj(env, tempevtCategory, &(adv_search_result->event_genre));

				evt_loc.loc_type						= LOCATOR_TYPE_DVB_EVENT;
				evt_loc.loc.evt_ref.event_id 			= adv_search_result->event_reference.event_id;
				evt_loc.loc.evt_ref.service_id 			= adv_search_result->event_reference.service_id;
				evt_loc.loc.evt_ref.transport_stream_id  = adv_search_result->event_reference.transport_stream_id;
				evt_loc.loc.evt_ref.original_network_id 	= adv_search_result->event_reference.original_network_id;

                status =    NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &evt_loc);
			}
		}
		return OK;
	}

static STATUS InitialiseAdvanceSearchListCache(USHORT max_results)
{
    STATUS status = ERROR;
    USHORT loop_index = 0;
    UBYTE *event_name = NULL;

    if (max_results > 0)
    {
        f_adv_search_results.adv_search_result_list = (CDB_SEARCH_RESULT *)APIMalloc(max_results * sizeof(CDB_SEARCH_RESULT));

        if (NULL != f_adv_search_results.adv_search_result_list)
        {
            event_name = (UBYTE*)APIMalloc(max_results * CDB_MAX_EVENT_NAME_LENGTH);

            if (NULL != event_name)
            {
                memset(event_name, 0x00, (max_results * CDB_MAX_EVENT_NAME_LENGTH));
                for (loop_index = 0; loop_index < max_results; loop_index++)
                {
                    f_adv_search_results.adv_search_result_list[loop_index].event_name = &(event_name[loop_index*CDB_MAX_EVENT_NAME_LENGTH]);
                }
                status = OK;
            }
            else
            {
                APIFree(f_adv_search_results.adv_search_result_list);
                f_adv_search_results.adv_search_result_list = NULL;
            }
        }
    }
    return status;
}

static void FreeAdvanceSearchListCache(void)
{
    APIFree(f_adv_search_results.adv_search_result_list->event_name);
    APIFree(f_adv_search_results.adv_search_result_list);
    f_adv_search_results.adv_search_result_list = NULL;
}

#endif /*FEATURE_ADVANCE_SEARCH*/

