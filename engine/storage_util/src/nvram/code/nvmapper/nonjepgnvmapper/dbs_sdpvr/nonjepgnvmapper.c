/******************************************************************************
*			Copyright (c) 2009		 : NDS - News Digital Systems			  *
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
*  Author			   :  Venkata G									  			*
*  Originated		   :													  		*
*																			 *
*  Description		   :  Interface to deal with Application nvram mapping    				*
*							for DBS SD PVR cepg.								  *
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

/**********************static Functions****************************************************/
static STATUS	MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGFavorites(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGBlockedChannels(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGEntryPoints(_in_out_ NVRAM_MAPPER_INFO *mapinfo );
static STATUS	MapCEPGXTVGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGDolbyDigitalSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGCallerIdSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGBookedProgramHistory(_in_out_ NVRAM_MAPPER_INFO *mapinfo);
static STATUS	MapCEPGScartSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo);

static STATUS	BufferToCEPGGeneralStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL *general);
static STATUS	BufferToCEPGGeneralExtraStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_GENERAL_EXTRA *cgeneral_extra);
static STATUS	BufferToCEPGFavoriteStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_FAVORITE_CHANNEL *favorite);
static STATUS	BufferToCEPGBlockedChannelStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_BLOCKED_CHANNEL*blocked);
static STATUS	BufferToCEPGEntryPointStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_ENTRY_POINT *entry);
static STATUS	BufferToCEPGXTVSettingsStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_XSETUP_RELATED *cxtv_settings);
static STATUS	BufferToCEPGBookedProgramStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_BOOKED_PROGRAM *cbooked_settings);

static STATUS	JavaGeneralSettingsStructToBuffer (_out_ UBYTE *data,_in_ const NVRAM_GENERAL_SETTINGS_8 *general_settings);
static STATUS	JavaFavoriteStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_FAVORITE_LIST_16_2 *favorite_list,_in_ USHORT max);
static STATUS	JavaBlockedChannelStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_BLOCKED_CHANNEL_8 *blocked);
static STATUS	JavaXTVGeneralStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_XTV_GENERAL_SETTINGS_8  *jxtv_general);
static STATUS	JavaDolbyDigitalSettingsStructToBuffer (_out_ UBYTE *data,_in_ NVRAM_DOLBY_DIGITAL_SETTINGS_8 *jddSettings);
static STATUS	JavaCallerIDSettingsStructToBuffer(_out_ UBYTE *data, _in_ NVRAM_CALLER_ID_SETTINGS_14 *jcallerIDSettings);
static STATUS	JavaEntryPointStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_ENTRY_POINT_8 *entry);
static STATUS	JavaBookedProgramHistoryToBuffer(_out_ UBYTE *data,_in_ NVRAM_BOOKED_PROGRAM_HISTORY_16_2  *jbooked_history);
static STATUS	JavaScartSettingsStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_SCART_SETTINGS_8 *jscart_settings);

static void	AddResetItemtoMapperConfiguration(_in_ _out_ NVRAM_RESET_SETTINGS *reset_items,_in_ NVRAM_ITEM_ID id);

/*****************************************************************************************/

/************************************************************************************
 *                                                                                  *
 *  Function Name   : MapCEPGGeneralSettings                                        *
 *                                                                                  *
 *  Description     : Map CEPG general settings structure to JEPG General           *
 *                    settings structure                                            *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
{
    NVRAM_GENERAL_SETTINGS_8 nvm_j_general = {0};
    CEPG_NVRAM_GENERAL nvm_c_general = {0};
    CEPG_NVRAM_GENERAL_EXTRA cgeneral_extra={0};
    USHORT pre_desc_index=0;
    USHORT cur_desc_index=0;
    TV_ASPECT_RATIOS display_type =0;
    STATUS status = ERROR;
    ISO639 sub_lang_pref = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_CEPG_GENERAL"));

    mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL, mapinfo->pre_nvdesc, &pre_desc_index );   
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));

    /* Move the new nvram buffer offset to favourites, as we are going to map it now*/
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_GENERAL_SETTINGS_8"));
    mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS_8, mapinfo->cur_nvdesc, &cur_desc_index );     
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

    BufferToCEPGGeneralStruct((mapinfo->old_nvram_start + mapinfo->old_offset), &nvm_c_general);

    /* Copying all the data from old NVRAM structure to new nvram structure*/       
    nvm_j_general.startup_entry_point_index     = nvm_c_general.startup_entry_point;
    nvm_j_general.banner_timeout                = nvm_c_general.banner_timeout;
    nvm_j_general.booked_program_alert_time     = nvm_c_general.booked_program_banner_time;
    nvm_j_general.box_language.lang[0]          = nvm_c_general.box_language.lang[0];
    nvm_j_general.box_language.lang[1]          = nvm_c_general.box_language.lang[1];
    nvm_j_general.box_language.lang[2]          = nvm_c_general.box_language.lang[2];
    nvm_j_general.no_subtitles_on_same_audio    = nvm_c_general.nosubtitles_when_same;
    nvm_j_general.urgent_mail_on                = nvm_c_general.show_urgent_email;
    nvm_j_general.PPV_password_on               = (nvm_c_general.nvram_format_version_and_ippv_password & CEPG_IPPV_PASSWORD_MASK) >> 7;
    nvm_j_general.current_currency_format_num   = nvm_c_general.current_currency_format_num;

    /*This information needs to be taken from the general extra settings in CEPG*/
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
    mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d]descriptor index [%d]",mapinfo->old_offset,pre_desc_index));

    BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);

    if (GET_INUSE(&cgeneral_extra) != 0 && (GET_CHECKSUM(&cgeneral_extra) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
    {
        nvm_j_general.display_type = (cgeneral_extra.tvtype_display_mode & CEPG_DISPLAY_MODE_MASK);
        nvm_j_general.auto_tune_option = (cgeneral_extra.personal_options_byte & CEPG_AUTO_TUNE_OPTION_MASK);
        APIGetDisplayType(&display_type);
        if (display_type == TV_ALL_RATIOS)
        {
            APISetDisplayType(TV_16_9);
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings : !!!!!CHECKSUM FAILED for NV_CEPG_GENERAL_EXTRA !!!!!  "));
        nvm_j_general.display_type = CLIENT_GetDefaultVideoDisplayMode();
    }

    SET_INUSE(&nvm_j_general._inuse_and_checksum, 1);
    SET_CHECKSUM(&nvm_j_general._inuse_and_checksum, CheckSum(&nvm_j_general,sizeof(NVRAM_GENERAL_SETTINGS_8)));

    /* Put the mapped structure into the new nvram buffer */
    JavaGeneralSettingsStructToBuffer((mapinfo->new_nvram_start + mapinfo->new_offset), &nvm_j_general);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general        _inuse_and_checksum [%d]",nvm_j_general._inuse_and_checksum));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general  startup_entry_point_index [%d]",nvm_j_general.startup_entry_point_index));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general          local_time_offset [%d]",nvm_j_general.local_time_offset));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general             banner_timeout [%d]",nvm_j_general.banner_timeout));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general  booked_program_alert_time [%d]",nvm_j_general.booked_program_alert_time));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general               box_language [%c%c%c]",nvm_j_general.box_language.lang[0],nvm_j_general.box_language.lang[1],nvm_j_general.box_language.lang[2]));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general           auto_tune_option [%d]",nvm_j_general.auto_tune_option));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general no_subtitles_on_same_audio [%d]",nvm_j_general.no_subtitles_on_same_audio));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general             urgent_mail_on [%d]",nvm_j_general.urgent_mail_on));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general                  region_id [%d]",nvm_j_general.region_id));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general     broadcaster_network_id [%d]",nvm_j_general.broadcaster_network_id));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general            PPV_password_on [%d]",nvm_j_general.PPV_password_on));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general current_currency_format_num[%d]",nvm_j_general.current_currency_format_num));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general               display_type [%d]",nvm_j_general.display_type));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general                bouquet_id  [%d]",nvm_j_general.bouquet_id));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general                satcr_mode  [%d]",nvm_j_general.satcr_mode));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general         num_of_lnb_config  [%d]",nvm_j_general.num_of_lnb_config));       
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general             active_ir_unit [%d]",nvm_j_general.active_ir_unit));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general          remote_tv_enabled [%d]",nvm_j_general.remote_tv_enabled));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," nvm_j_general       ffs_list_start_index [%d]",nvm_j_general.ffs_list_start_index));        

    /* Needs to reset Subtitle language with client.h value on roll forward */
    CLIENT_getDefaultSubtitlePrefLang((ISO639*)&sub_lang_pref);
	
    status = APISetSubtitlePreferenceLanguage(PREF3_LANG, sub_lang_pref[2]);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," APISetSubtitlePreferenceLanguage Status = [%d]",status));
    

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
		NVRAM_FAVORITE_LIST_16_2	jfavourite_list 	= {0};
		CEPG_NVRAM_FAVORITE_CHANNEL cfavourite_channel 	= {0};
		USHORT						cur_desc_index 		= 0;
		USHORT						pre_desc_index 		= 0;
		USHORT						fav_count			= 0;

		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGFavorites","Entry"));
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Getting Offset for NV_CEPG_FAVORITE_CHANNEL"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_FAVORITE_CHANNEL, mapinfo->pre_nvdesc, &pre_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Getting Offset for NV_FAVORITE_CHANNEL_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_FAVORITE_CHANNEL_8, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Max Number of Favorite channels in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Max Number of Favorite channels in JEPG [%d]",CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2));		

		if ( mapinfo->pre_nvdesc[pre_desc_index].num_elements < CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2)
		{
			fav_count = mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}
		else
		{
			fav_count = CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Number of Favorite channels selected for mapping [%d]",fav_count));		
		
		for (fav_loop = 0; fav_loop < fav_count; fav_loop++)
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
		for (fav_loop = fav_count;fav_loop < CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2; fav_loop++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Resetting Favourite channels at index [%d]",fav_loop));
			jfavourite_list.fav_channel[fav_loop].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
			jfavourite_list.fav_channel[fav_loop].user_id	= ILLEGAL_USER_ID;
		}

		SET_INUSE(&jfavourite_list._inuse_and_checksum, 1);
		SET_CHECKSUM(&jfavourite_list._inuse_and_checksum, CheckSum(&jfavourite_list,sizeof(NVRAM_FAVORITE_LIST_16_2)));

		JavaFavoriteStructToBuffer((mapinfo->new_nvram_start + mapinfo->new_offset), &jfavourite_list, CLIENT_MAX_FAV_SERVICES_DBSSDPVR_16_2);
		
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
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints : Getting Offset for NV_CEPG_ENTRY_POINT"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_ENTRY_POINT, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to Entrypoints, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Getting Offset for NV_ENTRY_POINT_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ENTRY_POINT_8, mapinfo->cur_nvdesc, &cur_desc_index );	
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
			if (GET_INUSE(&centry_pt) != 0 && \
					(GET_CHECKSUM(&centry_pt) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
			{	
				APIStrnCpy((UBYTE*)jentry_pt.satellite_name, (const UBYTE*)centry_pt.satellite_name, CEPG_NVRAM_MAX_SATELLITE_NAME);
				jentry_pt.tuning_data = centry_pt.tuning_data;				
				/* centry_pt.filled => This field is left, as its not there in the latest structure */ 
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," EntryPt: index[%d] name[%s] fr[0x%x],sr=[0x%x],orb= [0x%x], Mod= [0x%x],FECin[0x%x],W/E Flag=[0x%x],Polar=[0x%x]", 
							entrypt_loop, 
							centry_pt.satellite_name,
							centry_pt.tuning_data.network.satellite.frequency,
							centry_pt.tuning_data.network.satellite.symbol_rate,
							centry_pt.tuning_data.network.satellite.orbital_position,
							centry_pt.tuning_data.network.satellite.modulation,
							centry_pt.tuning_data.network.satellite.FEC_inner,
							centry_pt.tuning_data.network.satellite.west_east_flag,
							centry_pt.tuning_data.network.satellite.polarisation));
			}
			else
			{
				jentry_pt.tuning_data.tag = CLIENT_EntryPointType();
				STORAGECONFIG_GetDefTuningParams(entrypt_loop, &def_st_entry_point);
				jentry_pt.tuning_data = def_st_entry_point.tuning_data;  
				APIStrnCpy((UBYTE*)jentry_pt.satellite_name, (const UBYTE*)def_st_entry_point.satellite_name, CEPG_NVRAM_MAX_SATELLITE_NAME);
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," !!!!!CHECKSUM FAILED!!!!! index[%d ] name[%s] fr[0x%x]",
										entrypt_loop,
										jentry_pt.satellite_name,
										jentry_pt.tuning_data.network.satellite.frequency ));
			}

			SET_INUSE(&jentry_pt._inuse_and_checksum, 1);
			SET_CHECKSUM(&jentry_pt._inuse_and_checksum, CheckSum(&jentry_pt,sizeof(NVRAM_ENTRY_POINT_8)));

			JavaEntryPointStructToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &jentry_pt);
			mapinfo->old_offset += mapinfo->pre_nvdesc[pre_desc_index].size;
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
		USHORT blocked_count = 0;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels","Entry"));

		/* Move the old nvram buffer offset to Blocked channels, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Getting Offset for NV_CEPG_BLOCKED_CHANNEL"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_BLOCKED_CHANNEL, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		/* Move the new nvram buffer offset to Blocked channels, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Getting Offset for NV_BLOCKED_CHANNEL_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_BLOCKED_CHANNEL_8, mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Max Number of Blocked Channels in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Max Number of Blocked Channels in JEPG [%d]",mapinfo->cur_nvdesc[cur_desc_index].num_elements));		
		if(mapinfo->cur_nvdesc[cur_desc_index].num_elements > mapinfo->pre_nvdesc[pre_desc_index].num_elements)
		{
			blocked_count= mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}
		else
		{
			blocked_count= mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		}		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Number of Blocked Channels selected for mapping [%d]",blocked_count));		
		
		for(num_blocked=0;num_blocked <blocked_count;num_blocked++)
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

			SET_INUSE(&jblocked_ch._inuse_and_checksum, 1);
			SET_CHECKSUM(&jblocked_ch._inuse_and_checksum, CheckSum(&jblocked_ch,sizeof(NVRAM_BLOCKED_CHANNEL_8)));

			JavaBlockedChannelStructToBuffer(mapinfo->new_nvram_start+ mapinfo->new_offset, &jblocked_ch);
			mapinfo->old_offset = mapinfo->old_offset + mapinfo->pre_nvdesc[pre_desc_index].size;
			mapinfo->new_offset = mapinfo->new_offset + mapinfo->cur_nvdesc[cur_desc_index].size;			
		}
		/*If more blocked channels in current descriptor, reset them */
		for(num_blocked = blocked_count;num_blocked<mapinfo->cur_nvdesc[cur_desc_index].num_elements; num_blocked++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels "," Resetting Blocked channels at index [%d]",num_blocked));
			jblocked_ch.pseudo_channel =ILLEGAL_CHANNEL_NUMBER;

			SET_INUSE(&jblocked_ch._inuse_and_checksum, 1);
			SET_CHECKSUM(&jblocked_ch._inuse_and_checksum, CheckSum(&jblocked_ch,sizeof(NVRAM_BLOCKED_CHANNEL_8)));
			
			JavaBlockedChannelStructToBuffer(mapinfo->new_nvram_start+ mapinfo->new_offset, &jblocked_ch);
			mapinfo->new_offset = mapinfo->new_offset + mapinfo->cur_nvdesc[cur_desc_index].size;						
		}
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGBlockedChannels","Exit"));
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
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings"),"Entry");	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," Getting Offset for NV_DOLBY_DIGITAL_SETTINGS_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_DOLBY_DIGITAL_SETTINGS_8, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);
		if (GET_INUSE(&cgeneral_extra) != 0 && (GET_CHECKSUM(&cgeneral_extra) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," CEPG audio_pref_settings[%d]",cgeneral_extra.audio_pref_settings));
			jdolby_digital.dolbyDigitalEnableStatus = (cgeneral_extra.audio_pref_settings & CEPG_DD_PREF_MASK);
			jdolby_digital.dolbyDigitalOperationalMode= ((cgeneral_extra.audio_pref_settings & CEPG_DD_OPMODE_MASK)>>0x03);
			jdolby_digital.iec958OutputPreference= ((cgeneral_extra.audio_pref_settings & CEPG_IEC_958_PREF_MASK)>>0x02);	
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," DDEnableStatus[%d],DDOPMode[%d],iec958OP[%d]",jdolby_digital.dolbyDigitalEnableStatus,jdolby_digital.dolbyDigitalOperationalMode,jdolby_digital.iec958OutputPreference));
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings "," !!!!!CHECKSUM FAILED!!!!!"));
			AddResetItemtoMapperConfiguration(mapinfo->mapper->reset_items,NV_DOLBY_DIGITAL_SETTINGS);						
		}

		SET_INUSE(&jdolby_digital._inuse_and_checksum, 1);
		SET_CHECKSUM(&jdolby_digital._inuse_and_checksum, CheckSum(&jdolby_digital,sizeof(NVRAM_DOLBY_DIGITAL_SETTINGS_8)));
		JavaDolbyDigitalSettingsStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jdolby_digital);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGDolbyDigitalSettings","Exit"));
		return OK;
	}


/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGCallerIdSettings											*
 *																					*
 *  Description   	: Map CEPG caller ID settings  to JEPG caller ID settings						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGCallerIdSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		CEPG_NVRAM_GENERAL_EXTRA cgeneral_extra={0};
		NVRAM_CALLER_ID_SETTINGS_14 jcaller_id = {0};
		USHORT pre_desc_index=0;
		USHORT cur_desc_index=0;
		CALLERID_STATUS caller_id_status = CALLER_ID_DISABLE;
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings","Entry"));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," Getting Offset for NV_CEPG_GENERAL_EXTRA"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL_EXTRA, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," Getting Offset for NV_CALLER_ID_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CALLER_ID_14, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);
		if (GET_INUSE(&cgeneral_extra) != 0 && (GET_CHECKSUM(&cgeneral_extra) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
		{
			caller_id_status = (cgeneral_extra.caller_id_settings & 0x03);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," CEPG caller_id_status[%d]",caller_id_status));

			/* ULive00694314 */
			/* In CEPG code if caller_id_status is not CALLER_ID_DISABLE then 
			 * it is considered that caller id is enabled */
			if(caller_id_status == CALLER_ID_DISABLE)
			{
				jcaller_id.display_duration = 0;
			}
			else
			{
				jcaller_id.display_duration= CLIENT_GetDefaultCallerIDDisplayDuration();
			}

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings "," JEPG display_duration[%d]",jcaller_id.display_duration));
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings !!!!!CHECKSUM FAILED!!!!!"));
			AddResetItemtoMapperConfiguration(mapinfo->mapper->reset_items,NV_CALLER_ID);	
		}
		
		SET_INUSE(&jcaller_id._inuse_and_checksum, 1);
		SET_CHECKSUM(&jcaller_id._inuse_and_checksum, CheckSum(&jcaller_id,sizeof(NVRAM_CALLER_ID_SETTINGS_14)));

		JavaCallerIDSettingsStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jcaller_id);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGCallerIdSettings","Exit"));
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
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Getting Offset for NV_XTV_GENERAL_SETTINGS_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_XTV_GENERAL_SETTINGS_8, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
				
		/*This field alone needs to be retrieved from CEPG general extra settings*/
		BufferToCEPGGeneralExtraStruct(mapinfo->old_nvram_start+mapinfo->old_offset,&cgeneral_extra);
		if (GET_INUSE(&cgeneral_extra) != 0 && (GET_CHECKSUM(&cgeneral_extra) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
		{
			jxtv_general.disk_event_deletion_mode = cgeneral_extra.disk_space_management_mode;
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," !!!!!CHECKSUM FAILED!!!!! for NV_CEPG_GENERAL_EXTRA"));
			jxtv_general.disk_event_deletion_mode = CLIENT_GetDeletionMode();
		}
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Getting Offset for NV_CEPG_XSETUP_RELATED"));		
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_XSETUP_RELATED, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		BufferToCEPGXTVSettingsStruct(mapinfo->old_nvram_start + mapinfo->old_offset,&cxtv_general);
		
		if (GET_INUSE(&cxtv_general) != 0 && (GET_CHECKSUM(&cxtv_general) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))		
		{
			jxtv_general.review_buffer_duration	= cxtv_general.rb_depth;
			jxtv_general.start_guard_time		= cxtv_general.start_record_guard_time;
			jxtv_general.end_guard_time 		= cxtv_general.end_record_guard_time;
			jxtv_general.rb_start_time			= CLIENT_GetRBStartTime();
			jxtv_general.record_latency_duration    = CLIENT_GetRecordAllowedLatency();
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," !!!!!CHECKSUM FAILED!!!!! for NV_CEPG_XSETUP_RELATED"));
			AddResetItemtoMapperConfiguration(mapinfo->mapper->reset_items,NV_XTV_GENERAL_SETTINGS);						
		}

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," Deletion Mode [%d]",jxtv_general.disk_event_deletion_mode));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RBduration    [%d]",jxtv_general.review_buffer_duration));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," StartGaurdTime[%d]",jxtv_general.start_guard_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," EndGaurdTime  [%d]",jxtv_general.end_guard_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RB startTime  [%d]",jxtv_general.rb_start_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings "," RecoedLatencyDur  [%d]",jxtv_general.record_latency_duration));

		SET_INUSE(&jxtv_general._inuse_and_checksum, 1);
		SET_CHECKSUM(&jxtv_general._inuse_and_checksum, CheckSum(&jxtv_general,sizeof(NVRAM_XTV_GENERAL_SETTINGS_8)));

		JavaXTVGeneralStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jxtv_general);
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGXTVGeneralSettings","Exit"));
		return OK;

	}

/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGBookedProgramHistory											*
 *																					*
 *  Description   	: Map CEPG Booked Program settings  to JEPG XBookedProgramHistory					*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS 
	MapCEPGBookedProgramHistory(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		CEPG_NVRAM_BOOKED_PROGRAM cbooked_prog={0};
		NVRAM_BOOKED_PROGRAM_HISTORY_16_2 jbooked_history = {0};
		USHORT pre_desc_index=0;
		USHORT cur_desc_index=0;
		UBYTE	loop_index;
		USHORT	bookedprog_count;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory","Entry"));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Getting Offset for NV_CEPG_BOOKED_PROGRAM_P1"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_CEPG_BOOKED_PROGRAM_P1, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Getting Offset for NV_BOOKED_PROGRAM_HISTORY_14"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_BOOKED_PROGRAM_HISTORY_14, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));

		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Max Number of Booked Programs(P1) in CEPG [%d]",mapinfo->pre_nvdesc[pre_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Max Number of Booked Programs     in JEPG [%d]",mapinfo->cur_nvdesc[cur_desc_index].num_elements));		
		if ( mapinfo->cur_nvdesc[cur_desc_index].num_elements < mapinfo->pre_nvdesc[pre_desc_index].num_elements)
		{
			bookedprog_count = mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		}
		else
		{
			bookedprog_count = mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}		

		for ( loop_index = 0; loop_index < bookedprog_count; loop_index++)
		{ 
			BufferToCEPGBookedProgramStruct(mapinfo->old_nvram_start + mapinfo->old_offset, &cbooked_prog);
			if (GET_INUSE(&cbooked_prog) != 0 && \
					(GET_CHECKSUM(&cbooked_prog) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
			{
				memset(&jbooked_history,0,sizeof(NVRAM_BOOKED_PROGRAM_HISTORY_16_2));
				APIStrnCpy((UBYTE*)jbooked_history.event_name, (const UBYTE*)cbooked_prog.event_name_and_price, CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2);								
				jbooked_history.content_type = PPV_HISTORY_CONTENT_TYPE_PPV;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," index [%d] Event Name[%s]",loop_index,jbooked_history.event_name));						
			}
			else
			{				
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," !!!!!CHECKSUM FAILED!!!!! index [%d]",loop_index));
	            jbooked_history._inuse_and_checksum 	= (UBYTE) 0 ;
			    memset(jbooked_history.event_name,0,CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2);
	    		jbooked_history.price_value			= NVRAM_ILLEGAL_PRICE_VALUE;
	    		jbooked_history.currency_format_num = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
	    		jbooked_history.content_type 		= NVRAM_ILLEGAL_CONTENT;
	    		jbooked_history.program_id			= NVRAM_ILLEGAL_PROGRAM_ID;
	    		jbooked_history.catalog_id 			= NVRAM_ILLEGAL_CATALOG_ID;
	    		memset(jbooked_history.ex_purchase_data,0,CLIENT_EXTENDED_PURCHASE_BUFFER_SIZE_DBSSDPVR_16_2);	    		
    		}

			SET_INUSE(&jbooked_history._inuse_and_checksum, 1);
			SET_CHECKSUM(&jbooked_history._inuse_and_checksum, CheckSum(&jbooked_history,sizeof(NVRAM_BOOKED_PROGRAM_HISTORY_16_2)));
			
			JavaBookedProgramHistoryToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &jbooked_history);
			mapinfo->old_offset += mapinfo->pre_nvdesc[pre_desc_index].size;
			mapinfo->new_offset +=mapinfo->cur_nvdesc[cur_desc_index].size;
		}

		/* Move the new nvram buffer offset to Entrypoints, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Getting Offset for NV_CEPG_BOOKED_PROGRAM_P2"));
		mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_BOOKED_PROGRAM_P2, mapinfo->pre_nvdesc, &pre_desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," offset [%d] descriptor index [%d]",mapinfo->old_offset,pre_desc_index));

		if ( mapinfo->cur_nvdesc[cur_desc_index].num_elements < (bookedprog_count + mapinfo->pre_nvdesc[pre_desc_index].num_elements))
		{
			bookedprog_count = mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		}
		else
		{
			bookedprog_count += mapinfo->pre_nvdesc[pre_desc_index].num_elements;
		}

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," Total Number of Booked Programs selected for mapping [%d]",bookedprog_count));		
		
		for (; loop_index < bookedprog_count; loop_index++)
		{ 
			BufferToCEPGBookedProgramStruct(mapinfo->old_nvram_start + mapinfo->old_offset, &cbooked_prog);
			if (GET_INUSE(&cbooked_prog) != 0 && \
					(GET_CHECKSUM(&cbooked_prog) == CheckSum((mapinfo->old_nvram_start + mapinfo->old_offset), mapinfo->pre_nvdesc[pre_desc_index].size)))
			{
				memset(&jbooked_history,0,sizeof(NVRAM_BOOKED_PROGRAM_HISTORY_16_2));			
				APIStrnCpy((UBYTE*)jbooked_history.event_name, (const UBYTE*)cbooked_prog.event_name_and_price, CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2);								
				jbooked_history.content_type = PPV_HISTORY_CONTENT_TYPE_PPV;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," index [%d] Event Name[%s]",loop_index,jbooked_history.event_name));						
			}
			else
			{				
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory "," !!!!!CHECKSUM FAILED!!!!! index [%d]",loop_index));
	            jbooked_history._inuse_and_checksum 	= (UBYTE) 0 ;
			    memset(jbooked_history.event_name,0,CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2);
	    		jbooked_history.price_value			= NVRAM_ILLEGAL_PRICE_VALUE;
	    		jbooked_history.currency_format_num = NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM;
	    		jbooked_history.content_type 		= NVRAM_ILLEGAL_CONTENT;
	    		jbooked_history.program_id			= NVRAM_ILLEGAL_PROGRAM_ID;
	    		jbooked_history.catalog_id 			= NVRAM_ILLEGAL_CATALOG_ID;
	    		memset(jbooked_history.ex_purchase_data,0,CLIENT_EXTENDED_PURCHASE_BUFFER_SIZE_DBSSDPVR_16_2);	    		
    		}
			SET_INUSE(&jbooked_history._inuse_and_checksum, 1);
			SET_CHECKSUM(&jbooked_history._inuse_and_checksum, CheckSum(&jbooked_history,sizeof(NVRAM_BOOKED_PROGRAM_HISTORY_16_2)));

			JavaBookedProgramHistoryToBuffer(mapinfo->new_nvram_start + mapinfo->new_offset, &jbooked_history);
			mapinfo->old_offset += mapinfo->pre_nvdesc[pre_desc_index].size;
			mapinfo->new_offset +=mapinfo->cur_nvdesc[cur_desc_index].size;
		}
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGBookedProgramHistory","Exit"));

		return OK;

	}
/************************************************************************************
 *																					*
 *  Function Name 	: MapCEPGScartSettings											*
 *																					*
 *  Description   	: Map CEPG scart settings  to JEPG scart settings						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS 
	MapCEPGScartSettings(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		STATUS status = ERROR;
		NVRAM_SCART_SETTINGS_8 jscart_settings = {0};
		NVRAM_SCART_SETTINGS nv_scart_settings = {0};
		SCART_VIDEO_FORMATS vcr_video_format,tv_video_format;
		SCART_PIN8_LEVELS vcr_pin8_level,tv_pin8_level;
		USHORT pre_desc_index=0;
		USHORT cur_desc_index=0;
			
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGScartSettings","Entry"));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGScartSettings "," Getting Offset for NV_SCART_SETTINGS_8"));
		mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_SCART_SETTINGS_8, mapinfo->cur_nvdesc, &cur_desc_index );	
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGScartSettings "," offset [%d] descriptor index [%d]",mapinfo->new_offset,cur_desc_index));
		
		status = APIGetScartVideoFormat(&vcr_video_format,&tv_video_format);
		if(status == OK)
		{
			STORAGECONFIG_GetNvramScartSettings (&nv_scart_settings);
			
			jscart_settings.vcr_video_format = (UBYTE)vcr_video_format;
			jscart_settings.tv_video_format = (UBYTE)tv_video_format;
			jscart_settings.vcr_pin8_level = (UBYTE)nv_scart_settings->vcr_pin8_level;
			jscart_settings.tv_pin8_level = (UBYTE)nv_scart_settings->tv_pin8_level;
			
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGScartSettings "," vcr_video_format [%d] tv_video_format [%d]",jscart_settings.vcr_video_format,jscart_settings.tv_video_format));
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGScartSettings "," vcr_pin8_level[%d] tv_pin8_level[%d]",jscart_settings.vcr_pin8_level,jscart_settings.tv_pin8_level));
			
			SET_INUSE(&jscart_settings._inuse_and_checksum, 1);
			SET_CHECKSUM(&jscart_settings._inuse_and_checksum, CheckSum(&jscart_settings,sizeof(NVRAM_SCART_SETTINGS_8)));

			JavaScartSettingsStructToBuffer(mapinfo->new_nvram_start+mapinfo->new_offset,&jscart_settings);
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGScartSettings "," !!!!!Getting Values from CORE FAILED!!!!! for NV_SCART_SETTINGS_8"));
			AddResetItemtoMapperConfiguration(mapinfo->mapper->reset_items,NV_SCART_SETTINGS);						
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGScartSettings","Exit"));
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
	    NVRAM_COPY(	&(general->current_currency_format_num),data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(general->banner_timeout),data+nvram_offset, nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	&(general->show_urgent_email),data+nvram_offset, nvram_offset,NVRAM_BOOL);
	    NVRAM_COPY(	&(general->booked_program_banner_time),data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(general->horizontal_skew), data+nvram_offset,nvram_offset,NVRAM_CHAR);
	    NVRAM_COPY(	general->box_language.lang ,data+nvram_offset, nvram_offset,(3*NVRAM_BYTE));
   	    NVRAM_COPY(	&(general->dummy),data+nvram_offset, nvram_offset,NVRAM_BOOL);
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
 *  Description   	: Copy the data from NVRAM_FAVORITE_LIST_16_2 struct to Buffer 				*
 *																					*
 *  Parameters    	: data - Byte buffer, where to copy the favorite channels						*
 *				  NVRAM_FAVORITE_LIST_16_2 - Copy the favorite channels from this structure 	*
 *				  max - maximum no of favorite channels to be copied						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/

static STATUS
	JavaFavoriteStructToBuffer(_out_ UBYTE *data,_in_ const NVRAM_FAVORITE_LIST_16_2 *favorite_list,_in_ USHORT max)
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

            NVRAM_COPY( &(entry->tuning_data.network.satellite.frequency),data+nvram_offset, nvram_offset,NVRAM_LONG);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.symbol_rate),data+nvram_offset, nvram_offset,NVRAM_LONG);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.orbital_position),data+nvram_offset, nvram_offset,NVRAM_SHORT);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.modulation),data+nvram_offset, nvram_offset,NVRAM_BYTE);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.FEC_inner),data+nvram_offset, nvram_offset,NVRAM_BYTE);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.west_east_flag),data+nvram_offset, nvram_offset,NVRAM_BYTE);
            NVRAM_COPY( &(entry->tuning_data.network.satellite.polarisation),data+nvram_offset, nvram_offset,NVRAM_BYTE);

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


		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.frequency), nvram_offset, NVRAM_LONG);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.symbol_rate), nvram_offset, NVRAM_LONG);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.orbital_position), nvram_offset, NVRAM_SHORT);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.modulation), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.FEC_inner), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.west_east_flag), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY( data+nvram_offset,&(entry->tuning_data.network.satellite.polarisation), nvram_offset, NVRAM_BYTE);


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
		NVRAM_COPY(&(cgeneral_extra->caller_id_settings),data+nvram_offset, nvram_offset,NVRAM_CHAR);		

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

/*java caller ID settings to Buffer*/
static STATUS 
	JavaCallerIDSettingsStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_CALLER_ID_SETTINGS_14 *jcallerIDSettings)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(jcallerIDSettings->_inuse_and_checksum),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jcallerIDSettings->display_duration),    nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jcallerIDSettings->reserved),nvram_offset, (NVRAM_BYTE*EPGE_NV_CALLER_ID_BUFFER_SIZE));

		return OK;
	}

static STATUS	
	JavaBookedProgramHistoryToBuffer(_out_ UBYTE *data,_in_ NVRAM_BOOKED_PROGRAM_HISTORY_16_2  *jbooked_history)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(jbooked_history->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset,	(jbooked_history->event_name),		   nvram_offset, (NVRAM_BYTE*CLIENT_MAX_EVENT_NAME_SIZE_DBSSDPVR_16_2));
		NVRAM_COPY (data+nvram_offset, &(jbooked_history->price_value),		   nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jbooked_history->currency_format_num), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jbooked_history->content_type),		   nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jbooked_history->program_id),	       nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(jbooked_history->catalog_id),		   nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset,	(jbooked_history->ex_purchase_data),	   nvram_offset, (NVRAM_BYTE*CLIENT_EXTENDED_PURCHASE_BUFFER_SIZE_DBSSDPVR_16_2));	
	}

/*java Scart settings to Buffer*/
static STATUS 
	JavaScartSettingsStructToBuffer(_out_ UBYTE *data,_in_ NVRAM_SCART_SETTINGS_8 *jscart_settings)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(jscart_settings->_inuse_and_checksum),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jscart_settings->vcr_pin8_level),    nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jscart_settings->tv_pin8_level),nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jscart_settings->vcr_video_format),    nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(jscart_settings->tv_video_format),nvram_offset, NVRAM_BYTE);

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
	
/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGBookedProgramStruct											*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_BOOKED_PROGRAM structure		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the booked program							*
 *				  CEPG_NVRAM_BOOKED_PROGRAM - Copy the booked program in this structure 	*
 *																					*
 *  Returns       	: Status as OK 														*
 *																					*
 ************************************************************************************/

static STATUS 
	BufferToCEPGBookedProgramStruct(_in_ UBYTE *data,_out_ CEPG_NVRAM_BOOKED_PROGRAM *cbooked_settings)
	{
		USHORT nvram_offset=0;

		NVRAM_COPY( &(cbooked_settings->_inuse_and_checksum),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
		NVRAM_COPY( &(cbooked_settings->content_flags),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
		NVRAM_COPY( &(cbooked_settings->booking_type_flags),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
		NVRAM_COPY( &(cbooked_settings->start_time),	data+nvram_offset, nvram_offset,NVRAM_LONG);
		NVRAM_COPY( &(cbooked_settings->account_tag),	data+nvram_offset, nvram_offset,NVRAM_LONG);
		NVRAM_COPY( &(cbooked_settings->start_date),	data+nvram_offset, nvram_offset,NVRAM_SHORT);
		NVRAM_COPY( &(cbooked_settings->duration),	data+nvram_offset, nvram_offset,NVRAM_SHORT);
		NVRAM_COPY( &(cbooked_settings->event_ref),	data+nvram_offset, nvram_offset,NVRAM_DVB_EVENT_REF_SZ);
		NVRAM_COPY( &(cbooked_settings->nvod_ref_event),	data+nvram_offset, nvram_offset,NVRAM_DVB_EVENT_REF_SZ);
		NVRAM_COPY( &(cbooked_settings->event_name_and_price),	data+nvram_offset, nvram_offset,(NVRAM_BYTE*CEPG_NVRAM_MAX_EVENT_NAME_AND_PRICE));

		return OK;
	}

static void 
	AddResetItemtoMapperConfiguration(_in_ _out_ NVRAM_RESET_SETTINGS *reset_items,_in_ NVRAM_ITEM_ID id)
{
	USHORT item_index = 0;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"AddResetItemtoMapperConfiguration","Entry"));
	
	for(item_index=0;item_index<NV_MAX_ITEM;item_index++)
	{
	  NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"AddResetItemtoMapperConfiguration "," item_index [%d] reset_item_id [%d]",item_index,reset_items[item_index].reset_item_id));
	  if(reset_items[item_index].reset_item_id == 0) /* last item in reset item list*/
			break;
	}
	if(item_index < NV_MAX_ITEM)
	{
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"AddResetItemtoMapperConfiguration ","Adding Reset Item at index [%d] reset_item_id [%d]",item_index,id));
		reset_items[item_index].reset_item_id = id;
		reset_items[item_index].field_reset_mask= NV_ALL_FIELD_MASK;
	}
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"AddResetItemtoMapperConfiguration","Exit"));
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
			status |= MapCEPGBookedProgramHistory(mapinfo);
			status |= MapCEPGDolbyDigitalSettings(mapinfo);
			status |= MapCEPGCallerIdSettings(mapinfo);
			status |= MapCEPGXTVGeneralSettings(mapinfo);
			status |= MapCEPGScartSettings(mapinfo);
		}
		else
		{
			NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NONJEPGNVMAPPER_DoMapping"," Failed memory allocation for sixe [%d]",new_nvram_size));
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
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping"),"Exit");	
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
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG APIReadNVRAM"," success for size[%d]",CEPG_NVRAM_GENERAL_SZ));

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
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG APIReadNVRAM()",
			    "FAILED for size[%d]",CEPG_NVRAM_GENERAL_SZ));
		}
	}	
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG ","status [%d]",status));	
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG","Exit");	
	return is_cepg;
} 

#endif/*FEATURE_EPGE_NONJEPG_NVRAM_MAPPER*/

