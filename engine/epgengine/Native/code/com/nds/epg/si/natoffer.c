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
*  Task/Module Name    :  Native part of Jni offer Module                 *
*  File Name           :  natoffer.c                                         *
*  Author              :  amitg                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with PPV Offer                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   $$Author:     $$Date:     $ *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_MULTI_OFFER
/* System common headers */

#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apirtc.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#ifndef FEATURE_STANDARD_JNI
/* VMEngine specific headers */
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"

#include "com_nds.h"
#include "natdata.h"
#include "natutil.h"
#include "natlocator.h"
#include "offer.h"
#include "natoffer.h"
#include "natsi.h"
#include "nds_comm.h"
#include "natxtvsi.h"
#include "natdvbstringutil.h"

static UBYTE f_event_name[EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST][MAX_EVENT_NAME_LENGTH+1];

static GENRE_SCH_GRID_LIST  f_event_list[EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST];

static PPV_MULTIOFFER_INFO f_package_offer_info[EPGE_PPV_MAX_NUMBER_OF_OFFERS];

static PPV_MULTIOFFER_INFO f_program_offer_info[EPGE_PROGRAM_OFFER_PAGE_SIZE];

static STATUS
    PopulateJavaOfferObjArray(void *env, jobjectArray jObjArrayOfferList, jint jStartIdx,
        jint jNumOffers,  PPV_MULTIOFFER_INFO *multi_offer_info);
static STATUS
    PopulateJavaOfferEventObjArray(void *env, jobjectArray jEventList, jint jStartIndex,
    jint jNumEvents);
static STATUS
    DeSerialiseOfferFilterImplObj(void *env, jobject jObjOfferFilterImpl,PPV_OFFER_FILTER* offer_filter);


/*************** JNI Function definitions exposed to Java App ***********************/

NATEXPORT jint NATCALL NATOFFER_natGetNumberOfOffers(NatEnv* env, jclass thisClass, jobject jObjOfferFilter)
    {
        jint                ret             = JNI_ERROR;
        STATUS              status          = ERROR;
	    PPV_OFFER_FILTER    offer_filter    = {0};
	    USHORT              num_of_offers   = EPGE_PROGRAM_OFFER_PAGE_SIZE;

	    status = DeSerialiseOfferFilterImplObj(env, jObjOfferFilter, &offer_filter);

	    if( OK == status )
	    {
            switch (offer_filter.offer_filter_type)
            {
                case OFFER_FILTER_EVENT:
        		    status = ENGAPIOfferGetNumberOfOffers(&offer_filter, &num_of_offers);
                    break;
                case OFFER_FILTER_PROGRAM:
                    status = ENGAPIGetProgramOffers(EPGE_PROGRAM_OFFER_PAGE_SIZE, offer_filter.page_num, offer_filter.genre_id, &num_of_offers, f_program_offer_info);
                    break;
                case OFFER_FILTER_PACKAGE:
                    num_of_offers = EPGE_PPV_MAX_NUMBER_OF_OFFERS;
                    status = ENGAPIGetPackageOffers(offer_filter.offer_id, &num_of_offers, f_package_offer_info);
                    break;
                default:
                    status = ERROR;
                    break;
            }

            if(status == OK)
            {
                ret = num_of_offers;
            }
		}
        return ret;
    }


NATEXPORT jint NATCALL NATOFFER_natGetOfferList(NatEnv* env, jclass thisClass, jobject jObjOfferFilter,
        jobjectArray jObjArrayOfferList, jint jStartIdx, jint jNumOffers)
    {
	    jint                ret                 = JNI_ERROR     ;
        STATUS              status              = ERROR    ;
	    PPV_OFFER_FILTER    offer_filter        = {0};
	    USHORT              num_of_offers       = (USHORT)jNumOffers;
	    PPV_MULTIOFFER_INFO multi_offer_info[EPGE_PPV_MAX_NUMBER_OF_OFFERS];

	    status = DeSerialiseOfferFilterImplObj(env, jObjOfferFilter, &offer_filter);

	    if( OK == status )
	    {
            switch(offer_filter.offer_filter_type)
            {
                case OFFER_FILTER_EVENT:
                    status = ENGAPIOfferGetOfferList(&offer_filter, &num_of_offers, multi_offer_info);
                    if(OK == status)
    		        {
    			        status = PopulateJavaOfferObjArray(env,jObjArrayOfferList,jStartIdx,num_of_offers,multi_offer_info);
                    }
                    break;
                case OFFER_FILTER_PROGRAM:
                    status = PopulateJavaOfferObjArray(env,jObjArrayOfferList,jStartIdx,num_of_offers,f_program_offer_info);
                    break;
                case OFFER_FILTER_PACKAGE:
                    status = PopulateJavaOfferObjArray(env,jObjArrayOfferList,jStartIdx,num_of_offers,f_package_offer_info);
                    break;
                default:
                    break;
            }

        	if(status == OK)
			{
				ret = JNI_OK;
			}

    	}
	    return status;
    }

NATEXPORT jint NATCALL NATOFFER_natGetProgramOffersInPackage(NatEnv* env, jclass thisClass,
        jobjectArray jObjArrayOfferList, jint jofferId, jint jNumOffers)
    {
	    jint                  ret                 = JNI_ERROR     ;
        STATUS                status              = ERROR    ;
	    USHORT                num_of_offers       = (USHORT)jNumOffers;
	    USHORT                offer_id            = (USHORT)jofferId;
	    PPV_MULTIOFFER_INFO   multi_offer_info[EPGE_PPV_MAX_NUMBER_OF_OFFERS];

	    status = ENGAPIOfferGetProgramOffersInPackage(offer_id, &num_of_offers, multi_offer_info);

	    if(OK == status)
	    {
	    	status = PopulateJavaOfferObjArray(env,jObjArrayOfferList,0,num_of_offers,multi_offer_info);
	    	if(status == OK)
	      	{
	    		ret = JNI_OK;
	    	}
	    }
    	return ret;
    }

NATEXPORT jstring NATCALL NATOFFER_natGetMultiofferSiQueryResponse(NatEnv *env, jclass thisClass, jint tag)
    {
    	STATUS          status = ERROR;
    	EVENT_INFO_RES  event_info_res = {0};
    	UBYTE*          tmp;
    	jstring         response = 0;
    	UBYTE           extended_info[1024];
    	ULONG           temp_tag  = (ULONG)tag;

		event_info_res.res_type = RES_MULTIOFFER_EXT_INFO;
		event_info_res.event_info_res_data.multioffer_ext_info_res.offer_id = 0;
		event_info_res.event_info_res_data.multioffer_ext_info_res.ext_info_length= 1024;
		event_info_res.event_info_res_data.multioffer_ext_info_res.offer_ext_info= extended_info;

		status = ENGAPIDvbSimGetSIQueryResponse(temp_tag, &event_info_res);
		if(status == STATUS_SYNC)
		{
            extended_info[event_info_res.event_info_res_data.multioffer_ext_info_res.ext_info_length] = '\0';
		    tmp = event_info_res.event_info_res_data.multioffer_ext_info_res.offer_ext_info;
			response = JavaStringFromCByteArray(env,tmp);
		}
    	return response;
    }


NATEXPORT jbyteArray NATCALL NATOFFER_natGetMultiOfferSiQueryResponseCharset(NatEnv *env, jclass thisClass, jint tag,jobject jCharSet)
    {
    	STATUS			status				= ERROR;
	EVENT_INFO_RES	event_info_res		= {0};
	UBYTE			extended_info[1024]	= {0};
	ULONG			temp_tag			= (ULONG)tag;
	NAT_INT_OBJREF     jni_char_set             = 0;
	jbyteArray		jResponse			= 0;
	USHORT			ext_info_len			= 0;

	event_info_res.res_type = RES_MULTIOFFER_EXT_INFO;
	event_info_res.event_info_res_data.multioffer_ext_info_res.offer_id = 0;
	event_info_res.event_info_res_data.multioffer_ext_info_res.ext_info_length= 1024;
	event_info_res.event_info_res_data.multioffer_ext_info_res.offer_ext_info= extended_info;
	status = ENGAPIDvbSimGetSIQueryResponse(temp_tag, &event_info_res);

	if(status == STATUS_SYNC)
	{
		ext_info_len				= event_info_res.event_info_res_data.multioffer_ext_info_res.ext_info_length;
		extended_info[ext_info_len]	= '\0';
		jni_char_set	= (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jCharSet);
		NAT_SET_INT(env, jni_char_set, value, determineUnicodePageEx((UBYTE *)extended_info));
		jResponse	= JavaByteArrayFromCDataArray(env,(UBYTE *)extended_info,ext_info_len);
	}
	return jResponse;
}

NATEXPORT jint NATCALL NATOFFER_natGetNumberOfItemsInThisOffer(NatEnv *env, jclass thisClass, jint jOfferId, jint jStartIndex, jint jNumEvents)
{
	STATUS status = ERROR;
	USHORT num_of_events = (USHORT)jNumEvents;
	jint retVal = JNI_ERROR;
    int event_index = 0;

	memset(f_event_name, 0,(sizeof(UBYTE)* EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST * (MAX_EVENT_NAME_LENGTH+1)));

    for (event_index = 0; event_index < EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST; event_index++)
    {
        f_event_list[event_index].event_name = f_event_name[event_index];

    }

	status = ENGAPIGetNumberOfItemsInThisOffer((USHORT)jOfferId, (USHORT)jStartIndex, &num_of_events, f_event_list);
    if(status == OK)
    {
        retVal = (jint)num_of_events;
    }
    return retVal;
}

NATEXPORT jint NATCALL NATOFFER_natGetEventListInThisOffer(NatEnv *env, jclass thisClass, jobjectArray jEventList, jint jStartIndex, jint jNumEvents)
{
	STATUS status = ERROR;
    jint retVal = JNI_ERROR;

    status = PopulateJavaOfferEventObjArray(env, jEventList, jStartIndex, jNumEvents);

    if(status == OK)
    {
        retVal = JNI_OK;
    }
    return retVal;
}

static STATUS
    PopulateJavaOfferObjArray(void *env, jobjectArray jObjArrayOfferList, jint jStartIdx,
        jint jNumOffers,  PPV_MULTIOFFER_INFO *multi_offer_info)
    {
        STATUS                  status                              = ERROR;
        USHORT                  offer_index                         = 0;
        JNI_PPV_OFFER_IMPL_REF jni_ppv_offer_impl;
        BOOLEAN                 flag                                = FALSE;
        UBYTE                   offer_name[MAX_OFFER_NAME_LENGTH]   = {0};
        USHORT                  offer_name_size                     = MAX_OFFER_NAME_LENGTH;
        UBYTE                   offer_ref[MAX_OFFER_REF_LENGTH]     = {0};
        USHORT                  offer_ref_size                      = MAX_OFFER_REF_LENGTH;
        UBYTE                   offer_fecm[MAX_OFFER_FECM_LENGTH]   = {0};
        USHORT                  offer_fecm_size                     = MAX_OFFER_FECM_LENGTH;
        UBYTE                   offer_price[MAX_OFFER_PRICE_LENGTH] = {0};
        USHORT                  offer_price_size                    = MAX_OFFER_PRICE_LENGTH;
        jbyteArray              jtempArray                          = 0;
        jstring                 jtempOfferName                      = 0;
        jstring                 jtempOfferRef                       = 0;
        jstring                 jtempOfferPrice                     = 0;
        jstring                 jLocalOfferName                     = 0;
        jstring                 jLocalOfferRef                      = 0;
        jstring                 jLocalOfferPrice                    = 0;


        jobject offerlist_element = 0;

        if(jObjArrayOfferList != 0)
        {
            for(offer_index = 0; offer_index < jNumOffers; offer_index++)
            {
                offerlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayOfferList, offer_index);
                if(offerlist_element != 0)
                {
                    memset(offer_name, 0, MAX_OFFER_NAME_LENGTH);
                    memset(offer_ref, 0, MAX_OFFER_REF_LENGTH);
                    memset(offer_fecm, 0, MAX_OFFER_FECM_LENGTH);
                    memset(offer_price, 0, MAX_OFFER_PRICE_LENGTH);

                    offer_name_size = multi_offer_info[offer_index].offer_name[0];
                    offer_ref_size = multi_offer_info[offer_index].offer_reference[0];
                    offer_fecm_size = multi_offer_info[offer_index].purchase_bundle[0];
                    offer_price_size = multi_offer_info[offer_index].offer_price_length;

                    memcpy(offer_name, &multi_offer_info[offer_index].offer_name[1], offer_name_size);
                    memcpy(offer_ref, &multi_offer_info[offer_index].offer_reference[1], offer_ref_size);
                    memcpy(offer_fecm, &multi_offer_info[offer_index].purchase_bundle[1], offer_fecm_size);
                    memcpy(offer_price, &multi_offer_info[offer_index].offer_price[0], offer_price_size);

                    jtempOfferName = JavaStringFromCByteArray(env, offer_name);
                    jLocalOfferName = NAT_SET_PERSIST_OBJECT(env, jtempOfferName);
                    
                    jtempOfferRef = JavaStringFromCByteArray(env, offer_ref);
                    jLocalOfferRef = NAT_SET_PERSIST_OBJECT(env, jtempOfferRef);
                    
                    jtempOfferPrice = JavaStringFromCByteArray(env, offer_price);
                    jLocalOfferPrice = NAT_SET_PERSIST_OBJECT(env, jtempOfferPrice);
                    
                    jtempArray = JavaByteArrayFromCDataArray(env,offer_fecm,(ULONG)offer_fecm_size);
                    
                    jni_ppv_offer_impl = (JNI_PPV_OFFER_IMPL_REF)NAT_GET_OBJREF(env, offerlist_element);

                    if(jni_ppv_offer_impl != NULLVAL)
                    {
                        NAT_SET_OBJECT(env, jni_ppv_offer_impl, offerName, "Ljava/lang/String;", jtempOfferName);
                        NAT_SET_OBJECT(env, jni_ppv_offer_impl, offerReference, "Ljava/lang/String;", jtempOfferRef);
                        NAT_SET_OBJECT(env, jni_ppv_offer_impl, offerFecm, "Ljava/lang/String;", jtempArray);
                        NAT_SET_OBJECT(env, jni_ppv_offer_impl, offerPrice, "[B", jtempOfferPrice);

                        NAT_SET_INT(env, jni_ppv_offer_impl, offerId, multi_offer_info[offer_index].offer_id);
                        NAT_SET_INT(env, jni_ppv_offer_impl, offerType, multi_offer_info[offer_index].program_package_flag);
                        NAT_SET_INT(env, jni_ppv_offer_impl, numOfItemsInThisOffer, multi_offer_info[offer_index].NumOfItemsInThisOffer);
                        NAT_SET_INT(env, jni_ppv_offer_impl, copyProtectionFlag, multi_offer_info[offer_index].copy_protection_flag);
                        NAT_SET_INT(env, jni_ppv_offer_impl, genreCode, multi_offer_info[offer_index].genre_code);
                        NAT_SET_INT(env, jni_ppv_offer_impl, lastBroadcastDay, multi_offer_info[offer_index].last_broadcast_day);
                        NAT_SET_INT(env, jni_ppv_offer_impl, lastBroadcastTime, multi_offer_info[offer_index].last_broadcast_time);
                        NAT_SET_INT(env, jni_ppv_offer_impl, offerNameCharSet, (jint)determineUnicodePageEx(offer_name));

                        flag = TRUE;
                    }
                    else
                    {
                        flag = FALSE;
                        break;
                    }
                    NAT_CLEAR_PERSIST_OBJECT(env, jLocalOfferName);
                    NAT_CLEAR_PERSIST_OBJECT(env, jLocalOfferRef);
                    NAT_CLEAR_PERSIST_OBJECT(env, jLocalOfferPrice);
                }
                else
                {
                    break;
                }
            }
            if(flag)
            {
                status = OK;
            }
        }
        return status;
    }


static STATUS
    PopulateJavaOfferEventObjArray(void *env, jobjectArray jEventList, jint jStartIndex, jint jNumEvents)
    {
        STATUS status = ERROR;
        USHORT                   start_index             = 0;
        JNI_DVB_EVENT_IMPL_REF jni_dvb_event_impl = NULLVAL;
        USHORT                   num_events              = EPGE_MAX_NUMBER_OF_EVENTS_IN_OFFER_EVENT_LIST;
        LOCATOR                 locator;
        NDS_TIME                nds_time        = {0};
        jobject					jtempObjEvtName = 0;
		jint                    tempEvtStartTime = 0;
        start_index = (USHORT)jStartIndex;
        num_events  = (USHORT)jNumEvents;

        if(jEventList != 0)
        {
            for( start_index = 0; start_index < num_events; start_index++)
            {
            	jni_dvb_event_impl = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jEventList, start_index));
                if(jni_dvb_event_impl != NULLVAL)
                {

					jtempObjEvtName = JavaStringFromCByteArray(env, f_event_list[start_index].event_name);
                    jni_dvb_event_impl = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jEventList, start_index));

                    NAT_SET_OBJECT(env, jni_dvb_event_impl, evtName, "Ljava/lang/String;", jtempObjEvtName);
                    NAT_SET_INT(env, jni_dvb_event_impl, evtContent, (jint)(f_event_list[start_index].event_content));
                    NAT_SET_INT(env, jni_dvb_event_impl, evtDuration, (jint)((f_event_list[start_index].event_duration) * NUMBER_OF_MILLISECONDS_PER_SEC));
                    NAT_SET_INT(env, jni_dvb_event_impl, evtRating, (jint)(f_event_list[start_index].event_rating));
                    nds_time.mjd    = f_event_list[start_index].event_start_day;
                	nds_time.mutc   = f_event_list[start_index].event_start_time;
                    APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&tempEvtStartTime);
                    NAT_SET_INT(env, jni_dvb_event_impl, evtStratTime, tempEvtStartTime);

                    locator.loc_type = LOCATOR_TYPE_DVB_EVENT;
                    locator.loc.evt_ref.event_id = (f_event_list[start_index].event_id);
                    locator.loc.evt_ref.service_id = (f_event_list[start_index].service_ref.service_id);
                    locator.loc.evt_ref.transport_stream_id = (f_event_list[start_index].service_ref.transport_stream_id);
                    locator.loc.evt_ref.original_network_id = (f_event_list[start_index].service_ref.original_network_id);

                    NATSI_SerialiseGenericEventCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_event_impl, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                 &(f_event_list[start_index].event_genre));

                    NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &locator);

                    status = OK;
                }
                else
                {
                    status = ERROR;
                    break;
                }
            }

        }

        return status;
    }

static STATUS
    DeSerialiseOfferFilterImplObj(void *env, jobject jObjOfferFilterImpl,
        PPV_OFFER_FILTER* offer_filter)
    {
        STATUS                          status                  = ERROR ;
        JNI_PPV_OFFER_FILTER_IMPL_REF jni_ppv_offer_filter    = NULLVAL;
    	LOCATOR                         loc                     = {0} ;


        jni_ppv_offer_filter = (JNI_PPV_OFFER_FILTER_IMPL_REF)NAT_GET_OBJREF(env, jObjOfferFilterImpl);
        if(jni_ppv_offer_filter != NULLVAL)
        {
            offer_filter->offer_filter_type = (USHORT)NAT_GET_INT(env, jni_ppv_offer_filter, offerFilterType);

		    if(offer_filter->offer_filter_type == OFFER_FILTER_EVENT)
		    {
                status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_ppv_offer_filter, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
                offer_filter->loc = loc;
                status = OK;
		    }
            else if(offer_filter->offer_filter_type == OFFER_FILTER_PACKAGE)
            {
                offer_filter->offer_id = (USHORT)NAT_GET_INT(env, jni_ppv_offer_filter, offerId);
                status = OK;
            }
            else if(offer_filter->offer_filter_type == OFFER_FILTER_PROGRAM)
            {
                offer_filter->page_num = (USHORT)NAT_GET_INT(env, jni_ppv_offer_filter, pageNumber);
                offer_filter->genre_id = (UBYTE)NAT_GET_INT(env, jni_ppv_offer_filter, genreId);
                status = OK;
            }
            else
            {
                /* No Offer Filter Specified */
                /* A warning should be logged as this case should never happen */
            }
        }
        return status;
    }


#endif /* FEATURE_MULTI_OFFER */

