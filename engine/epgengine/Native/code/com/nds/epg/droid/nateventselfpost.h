/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             					    *
*                                                                             								    *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						    *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				    *
* without whose prior written permission its contents must not be published,  				    *
* adapted or reproduced in any form or disclosed or issued to any third party.			    *
*******************************************************************************
*                                                                             								    *
*  Project Name        	:  EPGEngine                                            						    *
*  Task/Module Name   	:  Droid						                        				    *
*  File Name           	:  Nateventselfpost.h                                       					    *
*  Author              		:  TusharP                                        							    *
*  Originated          	:                                              								    *
*                                                                             								    *
*  Description         	:                                                      							    *
*                                                                           									    *
*                                                                             								    *
*******************************************************************************
*                                                                             								    *
*  Last Modification  (Ref. PVCS for Modification History)                    					    *
*  -------------------------------------------------------                    		    *
*  $Revision:   1.0  $$Author:   tusharp  $$Date:   Jul 13 2009 17:30:34  $ 				    *
*                                                                             								    *
******************************************************************************/

#ifndef _NAT_EVENTSELFPOST_H_
#define _NAT_EVENTSELFPOST_H_


#ifdef FEATURE_GIRGIT_MANAGER
typedef struct
	_JNI_DU_EMM
	{
		jstring 	URI;
		jint    type;
        jint    syntax_version;
		jint	fileversion;
		jint	girgit_action;
		jint	update_mode;
		jint    cfg_version;
        jint    project_info_syntax;
	   	jint	project_type;
		jint	project_id;
		jint	project_ver;
		jint	skin_id;
		jint	resolution_modified;
		jint	start_date;
		jint	end_date;
		jint    girgit_loc_syntax;
		jint	locate_mode;
		jint	linkage_id;
		jint	service_id;
		jint	transport_stream_id;
		jint	original_network_id;
		jint	uriLen;
	}JNI_DU_EMM;
#ifndef FEATURE_STANDARD_JNI
	JNI_DU_EMM* JNI_DU_EMM_OBJREF;
#else
	jobject JNI_DU_EMM_OBJREF;
#endif /* FEATURE_STANDARD_JNI */
#endif


typedef enum
	_SELF_POST_EVENT
	{
		SELF_POST_EVENT_START = 0,
		SELF_POST_CA_CLEAR,
		SELF_POST_CA_INSERT_CARD,
		SELF_POST_CA_CARD_INVALID,
		SELF_POST_CA_SERVICE_BLOCKED,
		SELF_POST_CA_INVALID_VIEWING_CA_PACKET,
		SELF_POST_CA_CARD_NOT_AUTHORISED,
		SELF_POST_CA_HARDWARE_FAILURE,
		SELF_POST_CA_VIEWING_NOT_ALLOWED,
		SELF_POST_CA_SERVICE_BLACKED_OUT,
		SELF_POST_CA_SERVICE_EXPIRED,
		SELF_POST_CA_SECURITY_PROBLEM,
		SELF_POST_CA_NO_ACCOUNT_SLOTS,
		SELF_POST_CA_INSUFFICIENT_CREDIT,
		SELF_POST_CA_WRONG_VIEWING_CARD,
		SELF_POST_CA_NO_CALLBACK_ABILITY,
		SELF_POST_CA_USE_NEW_CARD,
		SELF_POST_CA_END_OF_PURCHASE_WINDOW,
		SELF_POST_CA_NO_PPV_CAPABILITY,
		SELF_POST_CA_STANDARD_OSD_19,
		SELF_POST_CA_STANDARD_OSD_20,
		SELF_POST_CA_BAD_IPPV_PACKET,
		SELF_POST_CA_SPECIAL,
		SELF_POST_CA_STANDARD_OSD_23,
		SELF_POST_CA_STANDARD_OSD_24,
		SELF_POST_CA_WRONG_CARD_TYPE,
		SELF_POST_CA_CHAINING_IN_PROGRESS,
		SELF_POST_CA_STANDARD_OSD_27,
		SELF_POST_CA_CARD_INITIALISING,
		SELF_POST_CA_WAITING_FOR_APROVAL,
		SELF_POST_CA_TPPV_NOT_AUTHORISED,
		SELF_POST_CA_HDCP,
		SELF_POST_CA_NO_MASTER_STB_AUTH,
		SELF_POST_CA_MASTER_STB_NOT_DEFINED,
		SELF_POST_CA_PARENTAL_RATING_EXCEEDED,
		SELF_POST_CA_SPENDING_LIMIT_EXCEEDED,
		SELF_POST_CA_CHANNEL_BLOCKED,
		SELF_POST_CA_OFFER_PPV,
		SELF_POST_CA_OFFER_FREE_PREVIEW,
		SELF_POST_CA_OFFER_ISU,
		SELF_POST_CA_NO_PURCHASE_INFO,
		SELF_POST_CA_CARD_CHAIN_INITIATING,
		SELF_POST_CA_CARD_CHAIN_ONE_MOMENT,
		SELF_POST_CA_CARD_CHAIN_NEED_NEW_CARD,
		SELF_POST_CA_CARD_CHAIN_NEED_OLD_CARD,
		SELF_POST_CA_CARD_CHAIN_WRONG_CARD_NEED_NEW,
		SELF_POST_CA_CARD_CHAIN_WRONG_CARD_NEED_OLD,
		SELF_POST_CA_CARD_CHAIN_FAILED,
		SELF_POST_CA_CARD_CHAIN_COMPLETED,
		SELF_POST_CA_OVER_AIR_OSD,
		SELF_POST_CA_UNKNOWN,
		SELF_POST_SW_DWLD_FORCED_DOWNLODAD_1,
		SELF_POST_SW_DWLD_FORCED_DOWNLODAD_2,
		SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_1,
		SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_2,
		SELF_POST_CA_CLEAR_PURCHASE_STATUS = 61,
		SELF_POST_CA_XTV_SUBSCRIPTION_BIT_MODIFIED,
		SELF_POST_CA_PERSONAL_BIT_MODIFIED,
		SELF_POST_DVRLITE_START = 0x100,
		SELF_POST_DVR_LITE_EVENT_DISK_NOT_COMPATIBLE,
		SELF_POST_DVR_LITE_EVENT_PVR_STATUS_ACTIVE,
		SELF_POST_DVR_LITE_EVENT_FORMAT_ERROR_OCCURED,
		SELF_POST_OTT_SERVICE_LIST_UPDATE_START_OFFSET = 0x200,
		SELF_POST_SERVICE_LIST_EVENT_STATUS_TIME_OUT		
	}SELF_POST_EVENT;

#define NATEVENTSELFPOST_natSelfPost	\
        Java_com_nds_epg_droid_SelfEventPoster_natSelfPost

#endif /*_NAT_EVENTSELFPOST_H_*/

