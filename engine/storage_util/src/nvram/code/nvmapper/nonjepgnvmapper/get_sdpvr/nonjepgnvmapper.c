/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*****************************************************************************
*																			*
*  Project Name 	   :  AppEngine 										  		*
*  Task/Module Name    :  Application/NVRAMMAPPER 							  	*
*  File Name		   :  Nonjepgnvmapper.c 								  		*
*  Author			   :  Barathi Raja B									  			*
*  Originated		   :													  		*
*																			 *
*  Description		   :  Interface to deal with Application nvram mapping    				*
*							for GET SD PVR cepg.								  *
*					   														  *
*																			  *
*******************************************************************************/

#ifdef FEATURE_EPGE_NONJEPG_NVRAM_MAPPER
/* System includes */
#include <string.h>
#include <stdlib.h>
/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apinvram.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apievent.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisienq.h"

/*Nvram Includes*/
#include "memcfg.h"
#include "locator.h"
#include "storage_ffs.h"
#include "psclite_nvram.h"
#include "storage_debug.h"
#include "storage_api.h"
#include "nvram.h"
#include "storage_config.h"
#include "nvutil.h"
#include "nvrecover.h"
#include "nvmap.h"
#include "client_cfg.h"

/***************************************************** Defines *************************************************************/

/*****************************defines**************************************************/
#define CLIENT_MAX_FAV_SERVICES_GETSDPVR		100

/*The structure may change between versions. So defining here according to the version we are going to map*/
typedef struct
	_NVRAM_FAVORITE_LIST_14
	{
		UBYTE					_inuse_and_checksum;
		NVRAM_FAVORITE_CHANNEL	fav_channel[CLIENT_MAX_FAV_SERVICES_GETSDPVR];
	} NVRAM_FAVORITE_LIST_14;


/**********************static Functions****************************************************/
static STATUS	MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGFavorites(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGEntryPoints(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGBlockedChannels(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGXTVGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGDolbyDigitalSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);

static STATUS	BufferToCEPGGeneralStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL *general);
static STATUS	BufferToCEPGEntryPointStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_ENTRY_POINT *entry);
static STATUS	BufferToCEPGFavoriteStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_FAVORITE_CHANNEL *favorite);
static STATUS	BufferToCEPGBlockedChannelStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_BLOCKED_CHANNEL*blocked);
static STATUS	BufferToCEPGGeneralExtraStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL_EXTRA *cgeneral_extra);
static STATUS	BufferToCEPGXTVSettingsStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_XSETUP_RELATED *cxtv_settings);

static STATUS	JavaGeneralSettingsStructToBuffer (_out_ UBYTE *data,_in_ const NVRAM_GENERAL_SETTINGS_8 *general_settings);
static STATUS	JavaFavoriteStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_FAVORITE_LIST_14 *favorite_list,_in_ USHORT max);
static STATUS	JavaBlockedChannelStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_BLOCKED_CHANNEL_8 *blocked);
static STATUS	JavaXTVGeneralStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_XTV_GENERAL_SETTINGS_8  *jxtv_general);
static STATUS	JavaDolbyDigitalSettingsStructToBuffer (_out_ UBYTE *data,_in_ NVRAM_DOLBY_DIGITAL_SETTINGS_8 *jddSettings);
static STATUS	JavaEntryPointStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_ENTRY_POINT_8 *entry);
static STATUS	JavaActiveUserStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_ACTIVE_USER_8 *active_user);
static STATUS	JavaUserStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_USER_8 *user);


static STATUS	JavaResetUser(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	JavaResetActiveUser(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	JavaResetEPGBuffer(_in_out_  NVRAM_MAPPER_INFO *mapinfo);
static STATUS	JavaResetLastTunedChannel(_in_out_ NVRAM_MAPPER_INFO *mapinfo );

/*****************************************************************************************/

/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGGeneralSettings												*
 *																					*
 *  Description   	: Map CEPG general settings structure to JEPG General settings structure			*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
	{
		NVRAM_GENERAL_SETTINGS_8  nvm_j_general = {0};
		CEPG_NVRAM_GENERAL 		nvm_c_general = {0};
		CEPG_NVRAM_GENERAL_EXTRA cgeneral_extra={0};
		USHORT		pre_desc_index=0;
		USHORT		cur_desc_index=0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings","Entry"));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_CEPG_GENERAL"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL, mapinfo->pre_nvdesc, &pre_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_GENERAL_SETTINGS_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS_14, mapinfo->cur_nvdesc, &cur_desc_index );		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		BufferToCEPGGeneralStruct((mapinfo->old_nvram_start + mapinfo->old_offset), &nvm_c_general);
		/* Copying all the data from old NVRAM structure to new nvram structure*/		
		nvm_j_general.startup_entry_point_index 		= nvm_c_general.startup_entry_point;
		nvm_j_general.current_currency_format_num 	= nvm_c_general.current_currency_format_num;
		nvm_j_general.banner_timeout 			  	= nvm_c_general.banner_timeout;
		nvm_j_general.booked_program_alert_time  	= nvm_c_general.booked_program_banner_time;
		nvm_j_general.box_language.lang[0] 	  		= nvm_c_general.box_language.lang[0];
		nvm_j_general.box_language.lang[1]	 	  	= nvm_c_general.box_language.lang[1];
		nvm_j_general.box_language.lang[2] 	  		= nvm_c_general.box_language.lang[2];
		nvm_j_general.no_subtitles_on_same_audio 	= nvm_c_general.nosubtitles_when_same;
		nvm_j_general.urgent_mail_on			  	= nvm_c_general.show_urgent_email;
		nvm_j_general.region_id				  	= (nvm_c_general.region_id+1); /*index+1 is passed to core from CEPG*/
		nvm_j_general.broadcaster_network_id		       = CLIENT_GetPrimaryBroadcasterNetworkId();
		nvm_j_general.PPV_password_on			  	= (nvm_c_general.nvram_format_version_and_ippv_password & PPV_PASSWORD_MASK);
		nvm_j_general.active_ir_unit					= CLIENT_GetDefaultIRUnitProtocol();
		nvm_j_general.remote_tv_enabled			       = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();


		/*This information needs to be taken from the general extra settings in CEPG*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d]descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);

		nvm_j_general.display_type = cgeneral_extra.tvtype_display_mode;
		nvm_j_general.auto_tune_option				= (cgeneral_extra.personal_options_byte & NVRAM_AUTO_TUNE_MODE_FLAG);

		/* Put the mapped structure into the new nvram buffer */
		JavaGeneralSettingsStructToBuffer((mapinfo->new_nvram_start + mapinfo->new_offset), &nvm_j_general);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 		 _inuse_and_checksum [%d]",nvm_j_general._inuse_and_checksum));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general  startup_entry_point_index [%d]",nvm_j_general.startup_entry_point_index));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general          local_time_offset [%d]",nvm_j_general.local_time_offset));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general             banner_timeout [%d]",nvm_j_general.banner_timeout));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general  booked_program_alert_time [%d]",nvm_j_general.booked_program_alert_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general  				box_language [%c%c%c]",nvm_j_general.box_language.lang[0],nvm_j_general.box_language.lang[1],nvm_j_general.box_language.lang[2]));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 		    auto_tune_option [%d]",nvm_j_general.auto_tune_option));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general no_subtitles_on_same_audio [%d]",nvm_j_general.no_subtitles_on_same_audio));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 			  urgent_mail_on [%d]",nvm_j_general.urgent_mail_on));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 				   region_id [%d]",nvm_j_general.region_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 	  broadcaster_network_id [%d]",nvm_j_general.broadcaster_network_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 			 PPV_password_on [%d]",nvm_j_general.PPV_password_on));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general current_currency_format_num[%d]",nvm_j_general.current_currency_format_num));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 			    display_type [%d]",nvm_j_general.display_type));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 				 bouquet_id  [%d]",nvm_j_general.bouquet_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 				 satcr_mode  [%d]",nvm_j_general.satcr_mode));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 		  num_of_lnb_config  [%d]",nvm_j_general.num_of_lnb_config));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 			  active_ir_unit [%d]",nvm_j_general.active_ir_unit));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 		   remote_tv_enabled [%d]",nvm_j_general.remote_tv_enabled));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general 	    ffs_list_start_index [%d]",nvm_j_general.ffs_list_start_index));		

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings","Exit"));
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGFavorites													*
 *																					*
 *  Description   	: Map CEPG favourites to JEPG favourites									*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS
	MapCEPGFavorites(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
	{
		UBYTE 						fav_loop;
		NVRAM_FAVORITE_LIST_14		jfavourite_list 	= {0};
		CEPG_NVRAM_FAVORITE_CHANNEL cfavourite_channel 	= {0};
		USHORT						cur_desc_index 		= 0;
		USHORT						pre_desc_index 		= 0;
		USHORT						min_no				= 0;

		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGFavorites","Entry"));
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Getting Offset for NV_CEPG_FAVORITE_CHANNEL"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_FAVORITE_CHANNEL, mapinfo->pre_nvdesc, &pre_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Getting Offset for NV_FAVORITE_CHANNEL_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_FAVORITE_CHANNEL_14, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Max Number of Favorite channels in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Max Number of Favorite channels in JEPG [%d]",CLIENT_MAX_FAV_SERVICES_GETSDPVR));		
		if ( mapinfo->pre_nvdesc[pre_desc_index].num_elements < CLIENT_MAX_FAV_SERVICES_GETSDPVR)
		{
			min_no = mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}
		else
		{
			min_no = CLIENT_MAX_FAV_SERVICES_GETSDPVR;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Number of Favorite channels selected for mapping [%d]",min_no));		
		
		for (fav_loop = 0; fav_loop < min_no; fav_loop++)
		{
			BufferToCEPGFavoriteStruct((mapinfo->old_nvram_start + mapinfo->old_offset), &cfavourite_channel);
	
			if (GET_INUSE(&cfavourite_channel) != 0 && (GET_CHECKSUM(&cfavourite_channel) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
			{
				jfavourite_list.fav_channel[fav_loop].pseudo_ch = cfavourite_channel.pseudo_ch;
				jfavourite_list.fav_channel[fav_loop].user_id	= 0 ;			
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," index[%d] !!!!!CHECKSUM FAILED!!!!!",fav_loop));
				jfavourite_list.fav_channel[fav_loop].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
				jfavourite_list.fav_channel[fav_loop].user_id	= ILLEGAL_USER_ID;
			}
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," index[%d] pseudo_ch[%d] user_id[%d]", 
							fav_loop, 
							jfavourite_list.fav_channel[fav_loop].pseudo_ch, 
							jfavourite_list.fav_channel[fav_loop].user_id));
			
			mapinfo->old_offset += mapinfo->pre_nvdesc[pre_desc_index].size;	/* size of Favourite old structure */
		}

		/* Reset the rest of the entries */
		for (fav_loop = min_no;fav_loop < CLIENT_MAX_FAV_SERVICES_GETSDPVR; fav_loop++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Resetting Favourite channels at index [%d]",fav_loop));
			jfavourite_list.fav_channel[fav_loop].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
			jfavourite_list.fav_channel[fav_loop].user_id	= ILLEGAL_USER_ID;
		}		
		JavaFavoriteStructToBuffer((mapinfo->new_nvram_start + mapinfo->new_offset), &jfavourite_list, CLIENT_MAX_FAV_SERVICES_GETSDPVR);
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGFavorites","Exit"));
			
		return OK;		
	}

/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGEntryPoints													*
 *																					*
 *  Description   	: Map CEPG Entry Points  to JEPG Entry Point 								*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGEntryPoints(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
	{
		CEPG_NVRAM_ENTRY_POINT	centry_pt = {0};
		NVRAM_ENTRY_POINT_8		jentry_pt={0};
		NVRAM_ENTRY_POINT		def_st_entry_point = {{0}};
		UBYTE					entrypt_loop;
		USHORT					max_num_jentrypoints;
		USHORT					cur_desc_index = 0;
		USHORT					pre_desc_index = 0;


		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGEntryPoints")),"Entry";		
		
		/* Move the new nvram buffer offset to Entrypoints, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Getting Offset for NV_CEPG_ENTRY_POINT"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_ENTRY_POINT, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to Entrypoints, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Getting Offset for NV_ENTRY_POINT_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ENTRY_POINT_14, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Max Number of Entry Points in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Max Number of Entry Points in JEPG [%d]",mapinfo->cur_nvdesc[cur_desc_index].num_elements));				
		if ( mapinfo->cur_nvdesc[cur_desc_index].num_elements < mapinfo->pre_nvdesc[pre_desc_index].num_elements)
		{
			max_num_jentrypoints = mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		}
		else
		{
			max_num_jentrypoints = mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Number of Entry points selected for mapping [%d]",max_num_jentrypoints));		

		for ( entrypt_loop = 0; entrypt_loop < max_num_jentrypoints; entrypt_loop++)
		{ 
				BufferToCEPGEntryPointStruct(mapinfo->old_nvram_start + mapinfo->old_offset, &centry_pt);
				APIStrnCpy((UBYTE*)jentry_pt.satellite_name, (const UBYTE*)centry_pt.satellite_name, CEPG_NVRAM_MAX_SATELLITE_NAME);
				jentry_pt.tuning_data = centry_pt.tuning_data;				
				/* centry_pt.filled => This field is left, as its not there in the latest structure */ 
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," EntryPt: index[%d] name[%s] fr[0x%x],sr=[0x%x],mod= [0x%x], FECin[0x%x],FECout=[0x%x]", 
							entrypt_loop, 
							centry_pt.satellite_name,
							centry_pt.tuning_data.network.cable.frequency,
							centry_pt.tuning_data.network.cable.symbol_rate,
							centry_pt.tuning_data.network.cable.modulation,
							centry_pt.tuning_data.network.cable.FEC_inner,
							centry_pt.tuning_data.network.cable.FEC_outer));

				JavaEntryPointStructToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &jentry_pt);
				mapinfo->old_offset += mapinfo->pre_nvdesc[pre_desc_index].size;
				mapinfo->new_offset +=mapinfo->cur_nvdesc[cur_desc_index].size;
		}
		/*Reset the remaining Entry points in current descriptor*/
		for (entrypt_loop = max_num_jentrypoints; entrypt_loop < mapinfo->cur_nvdesc[cur_desc_index].num_elements ;entrypt_loop++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Resetting Entry point at index [%d]",entrypt_loop));		
			jentry_pt.tuning_data.tag = CLIENT_EntryPointType();
			STORAGECONFIG_GetDefTuningParams(entrypt_loop, &def_st_entry_point);
			jentry_pt.tuning_data = def_st_entry_point.tuning_data;
			APIStrnCpy((UBYTE*)jentry_pt.satellite_name, (const UBYTE*)def_st_entry_point.satellite_name, CEPG_NVRAM_MAX_SATELLITE_NAME);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," EntryPt: index[%d] name[%s] fr[0x%x],sr=[0x%x],mod= [0x%x], FECin[0x%x],FECout=[0x%x]", 
					entrypt_loop, 
					centry_pt.satellite_name,
					centry_pt.tuning_data.network.cable.frequency,
					centry_pt.tuning_data.network.cable.symbol_rate,
					centry_pt.tuning_data.network.cable.modulation,
					centry_pt.tuning_data.network.cable.FEC_inner,
					centry_pt.tuning_data.network.cable.FEC_outer));

			JavaEntryPointStructToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &jentry_pt);
			mapinfo->new_offset += mapinfo->cur_nvdesc[cur_desc_index].size;
		}
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints","Exit"));
		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGBlockedChannels												*
 *																					*
 *  Description   	: Map CEPG Blocked channels  to JEPG blocked channels						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS	
	MapCEPGBlockedChannels(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		USHORT					cur_desc_index = 0;
		USHORT					pre_desc_index = 0;
		CEPG_NVRAM_BLOCKED_CHANNEL cblocked_ch={0};
		NVRAM_BLOCKED_CHANNEL_8 jblocked_ch={0};
		USHORT num_blocked =0;
		USHORT min_no = 0;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels","Entry"));

		/* Move the old nvram buffer offset to Blocked channels, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Getting Offset for NV_CEPG_BLOCKED_CHANNEL"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_BLOCKED_CHANNEL, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to Blocked channels, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Getting Offset for NV_BLOCKED_CHANNEL_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_BLOCKED_CHANNEL_14, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Max Number of Blocked Channels in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Max Number of Blocked Channels in JEPG [%d]",mapinfo->cur_nvdesc[cur_desc_index].num_elements));		
		if(mapinfo->cur_nvdesc[cur_desc_index].num_elements > mapinfo->pre_nvdesc[pre_desc_index].num_elements)
		{
			min_no= mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}
		else
		{
			min_no= mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		}		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Number of Blocked Channels selected for mapping [%d]",min_no));		
		
		for(num_blocked=0;num_blocked <min_no;num_blocked++)
		{
			BufferToCEPGBlockedChannelStruct((mapinfo->old_nvram_start+mapinfo->old_offset), &cblocked_ch);
			if (GET_INUSE(&cblocked_ch) != 0 && (GET_CHECKSUM(&cblocked_ch) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
			{
				jblocked_ch.pseudo_channel =cblocked_ch.pseudo_ch;
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," index[%d] !!!!!CHECKSUM FAILED!!!!!",num_blocked));			
				jblocked_ch.pseudo_channel =ILLEGAL_CHANNEL_NUMBER;
			}
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," index[%d] pseudo_ch[%d]", 
												num_blocked, 
												jblocked_ch.pseudo_channel));

			JavaBlockedChannelStructToBuffer(mapinfo->new_nvram_start+ mapinfo->new_offset, &jblocked_ch);
			mapinfo->old_offset = mapinfo->old_offset + mapinfo->pre_nvdesc[pre_desc_index].size;
			mapinfo->new_offset = mapinfo->new_offset + mapinfo->cur_nvdesc[cur_desc_index].size;			
		}
		/*If more blocked channels in current descriptor, reset them */
		for(num_blocked = min_no;num_blocked<mapinfo->cur_nvdesc[cur_desc_index].num_elements; num_blocked++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Resetting Blocked channels at index [%d]",num_blocked));		
			jblocked_ch.pseudo_channel =ILLEGAL_CHANNEL_NUMBER;
			JavaBlockedChannelStructToBuffer(mapinfo->new_nvram_start+ mapinfo->new_offset, &jblocked_ch);
			mapinfo->new_offset = mapinfo->new_offset + mapinfo->cur_nvdesc[cur_desc_index].size;						
		}
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels"," Mapping Done","Exit"));
		return OK;
	}



/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGDolbyDigitalSettings											*
 *																					*
 *  Description   	: Map CEPG Dolby digital settings  to JEPG Dolby settings						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGDolbyDigitalSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		CEPG_NVRAM_GENERAL_EXTRA cgeneral_extra={0};
		NVRAM_DOLBY_DIGITAL_SETTINGS_8 jdolby_digital = {0};
		USHORT pre_desc_index=0;
		USHORT cur_desc_index=0;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings")),"Entry";		
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
				
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," Getting Offset for NV_DOLBY_DIGITAL_SETTINGS_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_DOLBY_DIGITAL_SETTINGS_14, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," CEPG audio_pref_settings[%d]",cgeneral_extra.audio_pref_settings));
		jdolby_digital.dolbyDigitalEnableStatus = (cgeneral_extra.audio_pref_settings & CEPG_DD_PREF_MASK);
		jdolby_digital.dolbyDigitalOperationalMode= ((cgeneral_extra.audio_pref_settings & CEPG_DD_OPMODE_MASK)>>3);
		jdolby_digital.iec958OutputPreference= ((cgeneral_extra.audio_pref_settings & CEPG_IEC_958_PREF_MASK)>>2);	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," DDEnableStatus[%d],DDOPMode[%d],iec958OP[%d]",jdolby_digital.dolbyDigitalEnableStatus,jdolby_digital.dolbyDigitalOperationalMode,jdolby_digital.iec958OutputPreference));
		JavaDolbyDigitalSettingsStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jdolby_digital);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings","Exit"));
		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGXTVGeneralSettings											*
 *																					*
 *  Description   	: Map CEPG XTV general settings  to JEPG XTV general settings					*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGXTVGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		CEPG_NVRAM_GENERAL_EXTRA cgeneral_extra={0};
		NVRAM_XTV_GENERAL_SETTINGS_8 jxtv_general = {0};
		CEPG_NVRAM_XSETUP_RELATED cxtv_general={0};
		USHORT pre_desc_index=0;
		USHORT cur_desc_index=0;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings","Entry"));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Getting Offset for NV_XTV_GENERAL_SETTINGS_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_XTV_GENERAL_SETTINGS_14, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		

		/*This field alone needs to be retrieved from CEPG general extra settings*/
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);
		jxtv_general.disk_event_deletion_mode = cgeneral_extra.disk_space_management_mode;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Getting Offset for NV_CEPG_XSETUP_RELATED"));		
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_XSETUP_RELATED, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));

		BufferToCEPGXTVSettingsStruct(mapinfo->old_nvram_start + mapinfo->old_offset,&cxtv_general);
		jxtv_general.review_buffer_duration=cxtv_general.rb_depth;
		jxtv_general.start_guard_time=cxtv_general.start_record_guard_time;
		jxtv_general.end_guard_time = cxtv_general.end_record_guard_time;
		jxtv_general.record_latency_duration 	=CLIENT_GetRecordAllowedLatency();

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Deletion Mode [%d]",jxtv_general.disk_event_deletion_mode));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RBduration    [%d]",jxtv_general.review_buffer_duration));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," StartGaurdTime[%d]",jxtv_general.start_guard_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," EndGaurdTime  [%d]",jxtv_general.end_guard_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RB startTime  [%d]",jxtv_general.rb_start_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RecoedLatencyDur  [%d]",jxtv_general.record_latency_duration));


		JavaXTVGeneralStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jxtv_general);
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings","Exit"));
		return OK;

	}


/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGGenStructure												*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_GENERAL structure				*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the General settings						*
 *				  CEPG_NVRAM_GENERAL - Copy the General settings in this structure 			*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGGeneralStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL *general)
	{
	    USHORT nvram_offset	=	0;

	    NVRAM_COPY(	&(general->_inuse_and_checksum), data+nvram_offset,nvram_offset,NVRAM_CHAR );
	    NVRAM_COPY(	&(general->nvram_format_version_and_ippv_password),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	&(general->update_version_and_after_setup),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	&(general->startup_entry_point),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	&(general->nosubtitles_when_same),data+nvram_offset, nvram_offset,NVRAM_BOOL);
	    NVRAM_COPY(	&(general->region_id),data+nvram_offset, nvram_offset,NVRAM_CHAR); 
	    NVRAM_COPY(	&(general->current_currency_format_num),data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(general->banner_timeout),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	&(general->show_urgent_email),data+nvram_offset, nvram_offset,NVRAM_BOOL);
	    NVRAM_COPY(	&(general->booked_program_banner_time),data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(general->horizontal_skew), data+nvram_offset,nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	general->box_language.lang ,data+nvram_offset, nvram_offset,(3*NVRAM_BYTE));
	    return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaGeneralSettingsStructToBuffer										*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_GENERAL_SETTINGS_8 struct  			*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the general settings						*
 *				  NVRAM_GENERAL_SETTINGS_8 - Copy the general settings from this structure 	*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS
	JavaGeneralSettingsStructToBuffer (_out_ UBYTE *data,_in_ const NVRAM_GENERAL_SETTINGS_8 *general_settings) 
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(general_settings->_inuse_and_checksum),		nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->startup_entry_point_index),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->local_time_offset),			nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(general_settings->banner_timeout), 			nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(general_settings->booked_program_alert_time),	nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset,	(general_settings->box_language.lang),			nvram_offset, (NVRAM_BYTE*3));
		NVRAM_COPY (data+nvram_offset, &(general_settings->auto_tune_option),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->no_subtitles_on_same_audio), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->urgent_mail_on), 			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->region_id),					nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(general_settings->broadcaster_network_id),		nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(general_settings->PPV_password_on),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->current_currency_format_num),nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->display_type),				nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->bouquet_id),				nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(general_settings->satcr_mode),				nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->num_of_lnb_config),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->active_ir_unit),				nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->remote_tv_enabled),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(general_settings->ffs_list_start_index),			nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset,	(general_settings->spare_bytes),				nvram_offset, (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_8));

		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGFavoriteStruct											*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_FAVORITE_CHANNEL structure		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the favorite channels						*
 *				  CEPG_NVRAM_FAVORITE_CHANNEL - Copy the General settings in this structure 	*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGFavoriteStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_FAVORITE_CHANNEL *favorite)
	{
	    USHORT nvram_offset=0;

	    NVRAM_COPY( &(favorite->_inuse_and_checksum),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY( &(favorite->pseudo_ch),data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    return OK;
	}

	
/************************************************************************************
 *																					*
 *  Function Name 	: JavaFavoriteStructToBuffer												*
 *																					*
 *  Description   	: Copy the data from NVRAM_FAVORITE_LIST_14 struct to Buffer 				*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the favorite channels						*
 *				  NVRAM_FAVORITE_LIST_14 - Copy the favorite channels from this structure 	*
 *				  max - maximum no of favorite channels to be copied						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS
	JavaFavoriteStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_FAVORITE_LIST_14 *favorite_list,_in_ USHORT max)
	{
		USHORT i			= 0;
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(favorite_list->_inuse_and_checksum), nvram_offset, NVRAM_BYTE); 
		for(i = 0; i < max; i++)
		{
			NVRAM_COPY (data+nvram_offset, &(favorite_list->fav_channel[i].pseudo_ch),	nvram_offset, NVRAM_SHORT);
			NVRAM_COPY (data+nvram_offset, &(favorite_list->fav_channel[i].user_id),	nvram_offset, NVRAM_BYTE);
		}

		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: JavaActiveUserStructToBuffer											*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_ACTIVE_USER_8 struct  				*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the active users							*
 *				  NVRAM_ACTIVE_USER_8 - Copy the active users from this structure 			*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS
	JavaActiveUserStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_ACTIVE_USER_8 *active_user)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset,	&(active_user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset,	&(active_user->user_id),			 nvram_offset, NVRAM_SHORT);

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaUserStructToBuffer												*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_USER_8 struct  						*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the users								*
 *				  NVRAM_USER_8 - Copy the users from this structure 						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	JavaUserStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_USER_8 *user)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(user->user_name), nvram_offset, (NVRAM_BYTE*EPGE_NV_MAX_USER_NAME));
		return OK;
	}

	
/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGBlockedChannelStruct										*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_BLOCKED_CHANNEL structure		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the blocked channels						*
 *				  CEPG_NVRAM_BLOCKED_CHANNEL - Copy the General settings in this structure 	*
 *																					*
 *  Returns       	: Status as OK 														*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGBlockedChannelStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_BLOCKED_CHANNEL*cblocked)
	{
		USHORT nvram_offset=0;
		
		NVRAM_COPY( &(cblocked->_inuse_and_checksum),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY( &(cblocked->pseudo_ch),data+nvram_offset, nvram_offset,NVRAM_SHORT);
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaBlockedChannelStructToBuffer										*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_BLOCKED_CHANNEL_8 struct  			*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the Blocked channels						*
 *				  NVRAM_BLOCKED_CHANNEL_8 - Copy Blocked channels from this structure 	*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS	
	JavaBlockedChannelStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_BLOCKED_CHANNEL_8 *blocked)
	{
		USHORT nvram_offset=0;

		NVRAM_COPY(data+nvram_offset,&(blocked->_inuse_and_checksum),nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(data+nvram_offset,&(blocked->pseudo_channel),nvram_offset, NVRAM_SHORT);
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGEntryPointStruct											*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_ENTRY_POINT structure			*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the Entry point							*
 *				  CEPG_NVRAM_ENTRY_POINT - Copy the General settings in this structure 		*
 *																					*
 *  Returns       	: Status as OK 														*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGEntryPointStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_ENTRY_POINT *entry)
	{
	    USHORT  nvram_offset=0;
	    BOOLEAN do_copy = TRUE;
	    BOOLEAN filled;


	    NVRAM_COPY( &(entry->_inuse_and_checksum),data+nvram_offset, nvram_offset, NVRAM_CHAR);
	    NVRAM_COPY( entry->satellite_name,data+nvram_offset, nvram_offset,(NVRAM_CHAR*CEPG_NVRAM_MAX_SATELLITE_NAME));
	    NVRAM_COPY( &(entry->tuning_data.tag),data+nvram_offset, nvram_offset,NVRAM_BYTE);

	    /* skip over padding byte */
	    nvram_offset += NVRAM_BYTE;

            NVRAM_COPY( &(entry->tuning_data.network.cable.frequency),data+nvram_offset, nvram_offset,NVRAM_LONG);
            NVRAM_COPY( &(entry->tuning_data.network.cable.symbol_rate),data+nvram_offset, nvram_offset,NVRAM_LONG);
            NVRAM_COPY( &(entry->tuning_data.network.cable.modulation),data+nvram_offset, nvram_offset,NVRAM_BYTE);
            NVRAM_COPY( &(entry->tuning_data.network.cable.FEC_inner),data+nvram_offset, nvram_offset,NVRAM_BYTE);
            NVRAM_COPY( &(entry->tuning_data.network.cable.FEC_outer),data+nvram_offset, nvram_offset,NVRAM_BYTE);

	    if (do_copy)
	    {
	        NVRAM_COPY( &filled, data+nvram_offset, nvram_offset, NVRAM_BOOL);
	        entry->filled=(UBYTE)filled;
	    }
	    
	    return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaEntryPointStructToBuffer											*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_ENTRY_POINT_8 struct  				*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the Entry points							*
 *				  NVRAM_ENTRY_POINT_8 - Copy Entry points from this structure 				*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	JavaEntryPointStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_ENTRY_POINT_8 *entry)
	{
		USHORT  nvram_offset=0;

		NVRAM_COPY( data+nvram_offset,&(entry->_inuse_and_checksum),nvram_offset, NVRAM_CHAR);
		NVRAM_COPY( data+nvram_offset,entry->satellite_name,nvram_offset, (NVRAM_CHAR*CLIENT_MAX_SATELLITE_NAME_8));
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.tag),nvram_offset, NVRAM_BYTE);


		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.cable.frequency), nvram_offset, NVRAM_LONG);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.cable.symbol_rate), nvram_offset, NVRAM_LONG);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.cable.modulation), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.cable.FEC_inner), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.cable.FEC_outer), nvram_offset, NVRAM_BYTE);
	
		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGGeneralExtraStruct										*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_GENERAL_EXTRA structure			*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the general extra settings					*
 *				  CEPG_NVRAM_GENERAL_EXTRA - Copy the General settings in this structure 	*
 *																					*
 *  Returns       	: Status as OK 														*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGGeneralExtraStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL_EXTRA *cgeneral_extra)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY(&(cgeneral_extra->horizontal_skew),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->vertical_skew),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->h_and_v_rotors_locked),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->disk_space_management_mode),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->low_power_rcu_timer_1),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->low_power_rcu_timer_2),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->low_power_rcu_timer_3),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->personal_options_byte),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->low_power_rcu_timer_4),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->current_currency_format_num),data+nvram_offset, nvram_offset,NVRAM_CHAR);

		NVRAM_COPY(&(cgeneral_extra->audio_pref_settings),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->dummy_1),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->dummy_2),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->spare_general_extra_byte_10),data+nvram_offset, nvram_offset,NVRAM_CHAR);
		NVRAM_COPY(&(cgeneral_extra->tvtype_display_mode),data+nvram_offset, nvram_offset,NVRAM_CHAR);	
		NVRAM_COPY(&(cgeneral_extra->spare_general_extra_byte_12),data+nvram_offset, nvram_offset,NVRAM_CHAR);		

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaXTVGeneralStructToBuffer											*
 *																					*
 *  Description   	: Copy the data from Buffer to NVRAM_XTV_GENERAL_SETTINGS_8 struct  		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the XTV general settings					*
 *				  NVRAM_XTV_GENERAL_SETTINGS_8 - Copy Entry points from this structure 	*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	JavaXTVGeneralStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_XTV_GENERAL_SETTINGS_8  *jxtv_general)
	{
		USHORT nvram_offset=0;

		NVRAM_COPY (data+nvram_offset, &(jxtv_general->_inuse_and_checksum),        nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->disk_event_deletion_mode),   nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->review_buffer_duration),     nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->start_guard_time),           nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->end_guard_time),             nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->rb_start_time),              nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(jxtv_general->record_latency_duration),    nvram_offset, NVRAM_LONG);

		return OK;

	}
/*java Dolbydigital settings to Buffer*/
static STATUS 
	JavaDolbyDigitalSettingsStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_DOLBY_DIGITAL_SETTINGS_8 *jddSettings)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(jddSettings->_inuse_and_checksum),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jddSettings->dolbyDigitalEnableStatus),    nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jddSettings->dolbyDigitalOperationalMode), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jddSettings->iec958OutputPreference),	   nvram_offset, NVRAM_BYTE);

		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGXTVSettingsStruct											*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_XSETUP_RELATED structure		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the XTV settings							*
 *				  CEPG_NVRAM_XSETUP_RELATED - Copy the General settings in this structure 	*
 *																					*
 *  Returns       	: Status as OK 														*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGXTVSettingsStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_XSETUP_RELATED *cxtv_settings)
	{
		USHORT nvram_offset=0;

		NVRAM_COPY( &(cxtv_settings->_inuse_and_checksum),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
		NVRAM_COPY( &(cxtv_settings->rb_depth),				data+nvram_offset, nvram_offset,NVRAM_LONG);
		NVRAM_COPY( &(cxtv_settings->start_record_guard_time),	data+nvram_offset, nvram_offset,NVRAM_LONG);
		NVRAM_COPY( &(cxtv_settings->end_record_guard_time),	data+nvram_offset, nvram_offset,NVRAM_LONG);
		NVRAM_COPY( &(cxtv_settings->max_number_of_series),	data+nvram_offset, nvram_offset,NVRAM_LONG);

		return OK;
	}

/* Reset User info to default */
static STATUS 
	JavaResetUser(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		NVRAM_USER_8	favuser 	= { 0 };
		USHORT			desc_index 	= 0;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetUser","Entry"));
		/*Write default NV_USER_14 to buffer*/
		APIStrnCpy ((UBYTE*) favuser.user_name, (const UBYTE*)"USER", EPGE_NV_MAX_USER_NAME);
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," Getting Offset for NV_USER_14"));		
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_USER_14, mapinfo->cur_nvdesc, &desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," offset [%d] descriptor index [%d]",mapinfo->new_offset,desc_index));
		
		JavaUserStructToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &favuser);
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetUser","Exit"));
		return OK;
	}	

/* Reset Active User info to default */
static STATUS 
	JavaResetActiveUser(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		NVRAM_ACTIVE_USER_8 		active_user 		= {0};
		USHORT						desc_index			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetActiveUser","Entry"));
		
		/*Write default NV_ACTIVE_USER_14 to buffer*/
		active_user.user_id = 0;
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," Getting Offset for NV_ACTIVE_USER_14"));		
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ACTIVE_USER_14, mapinfo->cur_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," offset [%d] descriptor index [%d]",mapinfo->new_offset,desc_index));
		
		JavaActiveUserStructToBuffer( mapinfo->new_nvram_start + mapinfo->new_offset, &active_user);
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetActiveUser","Exit"));
		return OK;
	}

/* This function converts NV_LAST_TUNED_CHANNEL_14 structure to packed buffer	*/
static STATUS 
	JavaResetLastTunedChannel(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
	{
		USHORT 	nvram_offset 		= 0;
		USHORT	cur_desc_index 		= 0;
		NVRAM_LAST_TUNED_CHANNEL 	last_tuned_channel	= {0};
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel","Entry"));
		last_tuned_channel.last_tuned_ch 						= 0xFFFE;
		last_tuned_channel.last_tuned_broadcaster_network_ch    = 0xFFFE;

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel "," Getting Offset for NV_LAST_TUNED_CHANNEL_14"));		
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_LAST_TUNED_CHANNEL_14, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		NVRAM_COPY ((mapinfo->new_nvram_start+mapinfo->new_offset)+nvram_offset, &(last_tuned_channel._inuse_and_checksum),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY ((mapinfo->new_nvram_start+mapinfo->new_offset)+nvram_offset, &(last_tuned_channel.last_tuned_ch), nvram_offset, NVRAM_SHORT);
		NVRAM_COPY ((mapinfo->new_nvram_start+mapinfo->new_offset)+nvram_offset, &(last_tuned_channel.last_tuned_broadcaster_network_ch), nvram_offset, NVRAM_SHORT);
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel","Exit"));
		return OK;
	}


/* Reset this field as this does not exist in the CEPG*/
static STATUS
	JavaResetEPGBuffer( NVRAM_MAPPER_INFO *mapinfo)
	{
 		UBYTE 				*client_buffer	= NULL ;
		NVRAM_EPG_BUFFER_8	nv_epg_buffer 	= {0};
		USHORT 				nvram_offset 	= 0;
		USHORT 				cur_desc_index 	= 0;
		USHORT 				client_epg_buf_size;
		USHORT 				buf_loop;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Entry"));
		client_epg_buf_size = EPGE_NV_MAX_EPG_BUFFER_SIZE;		
		client_buffer = CLIENT_GetDefaultEpgBuffer();
		
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer "," Getting Offset for NV_EPG_BUFFER_14"));		
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_EPG_BUFFER_14, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer ","EPG buffer Size [%d]",client_epg_buf_size));
		for(buf_loop=0; buf_loop<client_epg_buf_size; buf_loop++)
		{
			  nv_epg_buffer.epg_buff = client_buffer[buf_loop];
			  
			  NVRAM_COPY ((mapinfo->new_nvram_start+mapinfo->new_offset)+nvram_offset, &(nv_epg_buffer._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
			  NVRAM_COPY ((mapinfo->new_nvram_start+mapinfo->new_offset)+nvram_offset, &(nv_epg_buffer.epg_buff),			  nvram_offset, NVRAM_BYTE);
		}
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Exit"));		
        return OK;
    }

		
/* Does the nvram mapping from cepg to jepg */
STATUS
	NONJEPGNVMAPPER_DoMapping (_in_ NVRAM_MAPPER_INFO *mapinfo )
{
	STATUS		status = OK;
	USHORT 		new_nvram_size;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping","Entry"));
	if(( mapinfo != NULL ) && (mapinfo->old_nvram_start != NULL))
	{
		/*Calculate the required buffer size for mapping */
		new_nvram_size = NVRAMMAPPER_GetNvramTotalSize(mapinfo->cur_nvdesc);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," DoNvramMapping For new nvram size[%d]", new_nvram_size));

		/*Allocate the heap memory according to the required NVRAM size for mapping*/
		mapinfo->new_nvram_start = (UBYTE *)APIMalloc(new_nvram_size);

		if(mapinfo->new_nvram_start != NULL)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," new nvram Address[%x]", mapinfo->new_nvram_start));		
			status  = MapCEPGGeneralSettings(mapinfo); 
			status |= MapCEPGFavorites(mapinfo); 
			status |= MapCEPGBlockedChannels(mapinfo);
			status |= MapCEPGEntryPoints(mapinfo);
			status |= MapCEPGDolbyDigitalSettings(mapinfo);
			status |= MapCEPGXTVGeneralSettings(mapinfo);			

			status |=JavaResetUser(mapinfo);
			status |=JavaResetActiveUser(mapinfo);
			status |=JavaResetEPGBuffer(mapinfo);
			status |=JavaResetLastTunedChannel(mapinfo);
		}
		else
		{
			NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NONJEPGNVMAPPER_DoMapping"," Failed memory allocation for sixe [%d]"));
			status = ERROR;
		}

		if ( mapinfo->old_nvram_start != NULL)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," APIFree old nvram Address[%x]", mapinfo->old_nvram_start));
			APIFree(mapinfo->old_nvram_start);
			mapinfo->old_nvram_start = NULL;
		}

		/* Make new nvram cache as old nvram cache for next mapping.
		 * As the old_nvram_start pointer is freed and assigned with new_nvram_start here, after update nvram, 
		 * we need to free old_nvram_start, as it contains the new_nvram_start now  \
		 */
		mapinfo->old_nvram_start = mapinfo->new_nvram_start;
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," status [%d]",status));		
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping")),"Exit";		
	return status;
}

/* Confirms whether the box contains cepg or not */
BOOLEAN NONJEPGNVMAPPER_ConfirmNONJEPG (_in_ NVRAM_VERSION* nv_version)
{
	STATUS				status 			= ERROR;
	CEPG_NVRAM_GENERAL 	nvm_c_general 	= {0};
	UBYTE				*tempbuf 		= NULL;
	BOOLEAN 			is_cepg 		= FALSE;
	UBYTE				c_gensetbuf[CEPG_NVRAM_GENERAL_SZ] = {0};
	
	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG"),"Entry");	
	if ( nv_version != NULL )
	{
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," APIReadNVRAM AreaType [%d] start [0] size [%d]",EPG_AREA_NVRAM,CEPG_NVRAM_GENERAL_SZ));		
		status = APIReadNVRAM(EPG_AREA_NVRAM,
						 0,
						 CEPG_NVRAM_GENERAL_SZ,
						 c_gensetbuf);

		if(status == OK)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG APIReadNVRAM() success for size[%d]",CEPG_NVRAM_GENERAL_SZ));

			tempbuf = (UBYTE*)c_gensetbuf;			
			BufferToCEPGGeneralStruct(tempbuf, &nvm_c_general);

			if (GET_INUSE(&nvm_c_general) != 0 && (GET_CHECKSUM(&nvm_c_general) == CheckSum(tempbuf, CEPG_NVRAM_GENERAL_SZ)))
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," !!!!!!!!!!!!!!!!TRUE!!!!!!!!!!!!!!!!!!!")); 
				nv_version->setup_done = nvm_c_general.update_version_and_after_setup & 1; /* AFTER_SETUP_FLAG -> CEPG mask for setup done*/;
				is_cepg = TRUE;
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," !!!!!!!!!!!!!!!FALSE!!!!!!!!!!")); 
			}
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG APIReadNVRAM()","FAILED size[%d]",CEPG_NVRAM_GENERAL_SZ));
		}
	}	
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG status [%d]",status));	
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG"),"Exit");	
	return is_cepg;
} 
#endif/*FEATURE_EPGE_NONJEPG_NVRAM_MAPPER*/



