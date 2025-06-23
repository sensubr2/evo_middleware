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
*  File Name           	:  Nateventselfpost.c                                       					    *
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

/* System common headers */
#include <time.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apidld.h"
#include "apidev.h"
#include "apievent.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* CASM specific headers */
#include "apicagen.h"
#include "apicaprv.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appevent.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "storage.h"
#include "blocked.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvpluggabledevice.h"

/* VMEngine specific headers */
#include "nat.h"
#include "vm_defs.h"
#include "jni.h"
#include "natutil.h"
#include "natlocator.h"
#include "natvideoguard.h"
#include "nds_comm.h"
#include "nateventselfpost.h"

#ifdef FEATURE_GIRGIT_MANAGER
static STATUS createGirgitEmmPayload(void *env, JNI_DU_EMM* du_emm,UBYTE* emm_payload,UBYTE* payload_size);
#endif


NATEXPORT void NATCALL NATEVENTSELFPOST_natSelfPost(NatEnv* env, jclass thisClass, jint jEventId, jobject jObjdroidSelfPostEventPayload)
	{
		STATUS 					status 			= ERROR;
		PL_CA_CARD_STATUS		app_payload;
		PL_CA_OSD_MSG 			ca_msg_payload	= {0, 0, 0, 0};
		PL_DLD_CONFIRM_DOWNLOAD sw_dwld_payload	= {0};
		PL_CA_EVENT_PURCHASE_STATUS     purchase_payload = {0,0,0};
		PL_CA_EXTENDED_CONFIG	extended_config={0};
		PL_CA_PERSONAL_BIT		personal_bit={0};
#ifdef FEATURE_GIRGIT_MANAGER
		JNI_DU_EMM				*du_emm = NULL;
		UBYTE				    emm_payload[255];
		UBYTE					payload_size = 255;
#endif
#ifdef FEATURE_USB_XTVLITE
		PL_XTV_PVR_STATUS		xtv_payload		= {0};
		ENG_PLUGGABLE_DEVICE	plug_device 	= {0};
		XNOTIFY_PAYLOAD			payload			= {0};
		USHORT 					device_index	= 0;
#endif /* FEATURE_USB_XTVLITE */

		PL_SUB_TABLE_INFO sub_table_info = {0};


		  if(jObjdroidSelfPostEventPayload == 0)
		  {
			  switch(jEventId)
			 {
			 	case SELF_POST_CA_CLEAR:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_READY;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

			 	case SELF_POST_CA_INSERT_CARD:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_REMOVED;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_CA_CARD_INVALID:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_FAILURE;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_CA_SECURITY_PROBLEM:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_CLOSED;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_CA_WRONG_CARD_TYPE:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_INVALID;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_CA_CHAINING_IN_PROGRESS:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_IN_TRANSITION;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_CA_CARD_INITIALISING:
					  app_payload.card_type	=	CA_VIEWING_CARD;
					  app_payload.card_status	=	CA_CARD_INSERTED;
					  APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
					  break;

				case SELF_POST_EVENT_START:
					  ca_msg_payload.msg_number = CA_MSG_CLEAR_SCREEN;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_INVALID_VIEWING_CA_PACKET:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_INVALID_VIEWING_CA_PACKET;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_CARD_NOT_AUTHORISED:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_CARD_NOT_AUTHORISED;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_HARDWARE_FAILURE:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_HARDWARE_FAILURE;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_VIEWING_NOT_ALLOWED:
					  ca_msg_payload.msg_number = CA_MSG_CLEAR_MODE_NOT_ALLOWED;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_SERVICE_EXPIRED:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_SERVICE_EXPIRED;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_NO_ACCOUNT_SLOTS:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_NO_ACCOUNT_SLOTS;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_INSUFFICIENT_CREDIT:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_INSUFFICIENT_CREDIT;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_WRONG_VIEWING_CARD:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_WRONG_VIEWING_CARD;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_NO_CALLBACK_ABILITY:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_NO_CALLBACK_ABILITY;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_USE_NEW_CARD:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_USE_NEW_CARD;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_NO_PPV_CAPABILITY:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_NO_PPV_CAPABILITY;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_STANDARD_OSD_19:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OSD_19;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_STANDARD_OSD_20:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OSD_20;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_BAD_IPPV_PACKET:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_BAD_IPPV_PACKET;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_SPECIAL:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_SPECIAL;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_STANDARD_OSD_23:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OSD_23;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_STANDARD_OSD_24:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OSD_24;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_STANDARD_OSD_27:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OSD_27;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_WAITING_FOR_APROVAL:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_WAITING_FOR_APROVAL;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_NO_MASTER_STB_AUTH:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_NO_MASTER_STB_AUTH;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_MASTER_STB_NOT_DEFINED:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_MASTER_STB_NOT_DEFINED;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_OFFER_ISU:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_OFFER_ISU;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_OVER_AIR_OSD:
					  ca_msg_payload.msg_number = CA_MSG_OVER_AIR_OSD;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

                case SELF_POST_SW_DWLD_FORCED_DOWNLODAD_1:
                    sw_dwld_payload.current_version = 01;
                    sw_dwld_payload.download_type = SW_DWLD_PRIMARY;
                    sw_dwld_payload.download_mode = SW_DWLD_FORCED;
                    sw_dwld_payload.new_version = 02;
                    APISendSelfEvent(EV_USER_CONFIRM_DOWNLOAD, &sw_dwld_payload, sizeof(PL_DLD_CONFIRM_DOWNLOAD));
                    break;
                case SELF_POST_SW_DWLD_FORCED_DOWNLODAD_2:
                    sw_dwld_payload.current_version = 02;
                    sw_dwld_payload.download_type = SW_DWLD_PRIMARY;
                    sw_dwld_payload.download_mode = SW_DWLD_FORCED;
                    sw_dwld_payload.new_version = 03;
                    APISendSelfEvent(EV_USER_CONFIRM_DOWNLOAD, &sw_dwld_payload, sizeof(PL_DLD_CONFIRM_DOWNLOAD));
                    break;
                case SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_1:
                    sw_dwld_payload.current_version = 03;
                    sw_dwld_payload.download_type = SW_DWLD_PRIMARY_ON_STANDBY;
                    sw_dwld_payload.download_mode = SW_DWLD_NORMAL;
                    sw_dwld_payload.new_version = 04;
                    APISendSelfEvent(EV_USER_CONFIRM_DOWNLOAD, &sw_dwld_payload, sizeof(PL_DLD_CONFIRM_DOWNLOAD));
                    break;
                case SELF_POST_SW_DWLD_NORMAL_DOWNLODAD_2:
                    sw_dwld_payload.current_version = 04;
                    sw_dwld_payload.download_type = SW_DWLD_PRIMARY_ON_STANDBY;
                    sw_dwld_payload.download_mode = SW_DWLD_NORMAL;
                    sw_dwld_payload.new_version = 05;
                    APISendSelfEvent(EV_USER_CONFIRM_DOWNLOAD, &sw_dwld_payload, sizeof(PL_DLD_CONFIRM_DOWNLOAD));
                    break;

#ifdef FEATURE_USB_XTVLITE
				case SELF_POST_DVR_LITE_EVENT_DISK_NOT_COMPATIBLE:
					status = ENGAPIPluggableDeviceGetDeviceFromIndex(device_index, &plug_device);

					if(status == OK)
					{
						xtv_payload.pvr_status= E_XINIT_PVR_STATUS_NON_PVR_DISK;
						xtv_payload.payload = plug_device.device_handle;
						APISendSelfEvent(AP_EV_MISC_NOTIFY_PVR_STATUS, &xtv_payload, sizeof(PL_XTV_PVR_STATUS));
					}
					break;

				case SELF_POST_DVR_LITE_EVENT_PVR_STATUS_ACTIVE:
					status = ENGAPIPluggableDeviceGetDeviceFromIndex(device_index, &plug_device);

					if(status == OK)
					{
						xtv_payload.pvr_status= E_XINIT_PVR_STATUS_ACTIVE;
						xtv_payload.payload = plug_device.device_handle;
						APISendSelfEvent(AP_EV_MISC_NOTIFY_PVR_STATUS, &xtv_payload, sizeof(PL_XTV_PVR_STATUS));
					}
					break;

				case SELF_POST_DVR_LITE_EVENT_FORMAT_ERROR_OCCURED:
					status = ENGAPIPluggableDeviceGetDeviceFromIndex(device_index, &plug_device);

					if(status == OK)
					{
						payload.identifier = plug_device.device_handle;
						payload.result.signed_short_val[0] = ENG_DEVICE_HANDLE_TYPE_LOGICAL;
						payload.result.signed_short_val[1] = E_XDEVMAN_ACTIVITY_TYPE_DEVICE_ERROR_OCCURED;
						APISendSelfEvent(AP_EV_XDEVMAN_NOTIFY_DEVICE_ACTIVITY, &payload, sizeof(XNOTIFY_PAYLOAD));
					}
					break;
#endif /* FEATURE_USB_XTVLITE */

				case SELF_POST_CA_SERVICE_BLACKED_OUT:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_SERVICE_BLACKED_OUT;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_CA_END_OF_PURCHASE_WINDOW:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_END_OF_PURCHASE_WINDOW;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));

					  break;

				case SELF_POST_CA_NO_PURCHASE_INFO:
					  purchase_payload.purchasable = (UBYTE) CA_EVENT_STATUS_NO_PURCHASE_INFO;
					  APISendSelfEvent(EV_CA_EVENT_PURCHASE_STATUS, &purchase_payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
					  break;


  				/* clear after a purchase problem */
				case SELF_POST_CA_CLEAR_PURCHASE_STATUS:
					  purchase_payload.purchasable = (UBYTE) 0x00000000;
					  APISendSelfEvent(EV_CA_EVENT_PURCHASE_STATUS, &purchase_payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
					  break;

				case SELF_POST_CA_SERVICE_BLOCKED:
					  ca_msg_payload.msg_number = STANDARD_OSD_MSG_SERVICE_BLOCKED;
					  APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
					  break;

				case SELF_POST_SERVICE_LIST_EVENT_STATUS_TIME_OUT:
					  sub_table_info.type= BAT;
					  APISendSelfEvent(EV_SUB_TABLE_TIMED_OUT, &sub_table_info, sizeof(PL_SUB_TABLE_INFO));
					  break;

				case SELF_POST_CA_XTV_SUBSCRIPTION_BIT_MODIFIED:
					  extended_config.info = (UBYTE) 0x00000001;
					  APISendSelfEvent(EV_CA_EXTENDED_CONFIG, &extended_config, sizeof(PL_CA_EXTENDED_CONFIG));
					  break;

				case SELF_POST_CA_PERSONAL_BIT_MODIFIED:
					  personal_bit.reserved = (UBYTE) 0x00000001;
					  APISendSelfEvent(EV_CA_PERSONAL_BIT_MODIFIED, &personal_bit, sizeof(PL_CA_PERSONAL_BIT));
					  break;

				default:
					break;
			  }
		  }
		  else
		  {
#ifdef FEATURE_GIRGIT_MANAGER
			  if(jEventId == EV_CA_RAW_DATA_TO_IRD)
			  {
				du_emm = (JNI_DU_EMM*)GET_OBJPTR(env, jObjdroidSelfPostEventPayload);
				if(du_emm != NULL)
				{
					if(createGirgitEmmPayload(env,du_emm,emm_payload,&payload_size) == OK)
					{
						APISendSelfEvent(jEventId, emm_payload, payload_size);
					}
				}
			  }
#endif
		  }
	}

#ifdef FEATURE_GIRGIT_MANAGER
static STATUS createGirgitEmmPayload(void *env, JNI_DU_EMM *du_emm,UBYTE* emm_payload,UBYTE* payload_size)
{
	STATUS status = ERROR;
    UBYTE offset = 0;

	if(du_emm != NULL && emm_payload!= NULL && payload_size != NULL)
	{
        *(emm_payload+offset) = 0x93;
		offset += sizeof(UBYTE);

		offset += sizeof(UBYTE);

        *(emm_payload+offset) = (du_emm->type & 0xFF);
		offset += sizeof(UBYTE);

        *(emm_payload+offset) = (du_emm->syntax_version& 0xFF);
		offset += sizeof(UBYTE);

		GiMUtil_GetLongFromByteArray(&(du_emm->fileversion),emm_payload+offset);
		offset += sizeof(ULONG);

		*(emm_payload+offset) = (du_emm->girgit_action & 0xFF);
		offset += sizeof(UBYTE);

		*(emm_payload+offset) = (du_emm->update_mode & 0xFF);
		offset += sizeof(UBYTE);

		GiMUtil_GetLongFromByteArray(&(du_emm->cfg_version),emm_payload+offset);
		offset += sizeof(ULONG);

        *(emm_payload+offset) = (du_emm->project_info_syntax & 0xFF);
		offset += sizeof(UBYTE);

		*(emm_payload+offset) = (du_emm->project_type & 0xFF);
		offset += sizeof(UBYTE);

		GiMUtil_GetLongFromByteArray(&(du_emm->project_id),emm_payload+offset);
		offset += sizeof(ULONG);

		GiMUtil_GetLongFromByteArray(&(du_emm->project_ver),emm_payload+offset);
		offset += sizeof(ULONG);

		GiMUtil_GetLongFromByteArray(&(du_emm->skin_id),emm_payload+offset);
		offset += sizeof(ULONG);

		GiMUtil_GetShortFromByteArray(&(du_emm->resolution_modified),emm_payload+offset);
		offset += sizeof(USHORT);

		GiMUtil_GetLongFromByteArray(&(du_emm->start_date),emm_payload+offset);
		offset += sizeof(ULONG);

		GiMUtil_GetLongFromByteArray(&(du_emm->end_date),emm_payload+offset);
		offset += sizeof(ULONG);

        *(emm_payload+offset) = (du_emm->girgit_loc_syntax & 0xFF);
		offset += sizeof(UBYTE);

		*(emm_payload+offset) = (du_emm->locate_mode & 0xFF);
		offset += sizeof(UBYTE);

        switch(du_emm->locate_mode)
		{
			case 0:
			case 1:
				GiMUtil_GetLongFromByteArray(&(du_emm->linkage_id),emm_payload+offset);
				offset += sizeof(ULONG);
				break;

			case 2:
				GiMUtil_GetShortFromByteArray(&(du_emm->original_network_id),emm_payload+offset);
				offset += sizeof(USHORT);
				GiMUtil_GetShortFromByteArray(&(du_emm->transport_stream_id),emm_payload+offset);
				offset += sizeof(USHORT);
				GiMUtil_GetShortFromByteArray(&(du_emm->service_id),emm_payload+offset);
				offset += sizeof(USHORT);
				break;

			case 3:
				*(emm_payload+offset) = (du_emm->uriLen & 0xFF);
				offset += sizeof(UBYTE);
                JavaStringToCDataArray(env,du_emm->URI,emm_payload+offset,(USHORT)du_emm->uriLen);
                offset += (UBYTE)du_emm->uriLen;
				break;
		}
	}

	if(offset <= *payload_size)
	{
		*payload_size = offset;
		emm_payload[1] = offset;
		status = OK;
	}
	return status;
}

#endif



