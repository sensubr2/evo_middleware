/********************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  			*
*																			  	*
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  				*
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  					*
* without whose prior written permission its contents must not be published,  					*
* adapted or reproduced in any form or disclosed or issued to any third party.				*
*********************************************************************************
*																			  	*
*  Project Name 	   :  AppEngine 										  			*
*  Task/Module Name    :  Application/NVRAMMAPPER 							  		*
*  File Name		   :  Nonjepgnvmapper.c 								  			*
*  Author			   :  Barathi Raja B									  				*
*  Originated		   :													  			*
*																			  	*
*  Description		   :  Interface to deal with Application nvram mapping    					*
*							for hathway cepg.								  		*
*					   														  	*
*																			  	*
*********************************************************************************/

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
/* Number of favourite services has been defined here.
 * The structure will change according to the number of favourite services.
 */
#define CLIENT_MAX_FAV_SERVICES_8_0		(20)
#define CLIENT_NUM_USER_ENTRY_POINTS_8_0	(3)

/*********************************************** Structures **********************************************************/
typedef struct
	_NVRAM_FAVORITE_LIST_8_0
	{
		UBYTE					_inuse_and_checksum;
		NVRAM_FAVORITE_CHANNEL	fav_channel[CLIENT_MAX_FAV_SERVICES_8_0];
	} NVRAM_FAVORITE_LIST_8_0;

/*********************************************** Private Function Prototypes **********************************************************/

/* These functions are used to copy the data from Buffer to CEPG structure */
static STATUS BufferToCEPGGenStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_GENERAL *pst_general);
static STATUS BufferToCEPGFavStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_FAVORITE_CHANNEL *pst_favorite);
static STATUS BufferToCEPGEntryPointStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_ENTRY_POINT *pst_entry);

/* These functions are used to copy the data from JEPG6.0 structure to Buffer */
static STATUS JavaGenStructureToBuffer(_in_ const NVRAM_GENERAL_SETTINGS_8 *pst_general_settings, _out_ UBYTE *data);
static STATUS JavaFavStructureToBuffer(_in_ const NVRAM_FAVORITE_LIST_8_0 *pst_favorite_list, _out_ UBYTE *data);
static STATUS JavaActiveUserStructureToBuffer(_in_ const NVRAM_ACTIVE_USER_8 *pst_active_user, _out_ UBYTE *data);
static STATUS JavaEntryPointStructureToBuffer(_in_ const NVRAM_ENTRY_POINT_8 *pst_entrypt,_out_ UBYTE *data);
static STATUS JavaUserStructureToBuffer(_in_ const NVRAM_USER_8 *pst_user,_out_ UBYTE *data);
static STATUS JavaBlockedStructureToBuffer(_in_ const NVRAM_BLOCKED_CHANNEL_8 *pst_blocked, _in_ USHORT maxsize, _out_ UBYTE *data);

/* These functions are used to reset the settings */
static STATUS JavaResetLastTunedChannel(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetEPGBuffer(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetBlockedToDefault(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);

static STATUS GetStartUpEntryPointIndex(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _out_ UBYTE *pentry_point_index);
static STATUS CheckIntegrityOfEntryPoint(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);

/* These functions are used to map the data from CEPG to JEPG6.0 */
static STATUS MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ UBYTE entry_point_index);
static STATUS MapCEPGFavorites(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS MapCEPGEntryPoints(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ UBYTE* pentry_point_index);

/****************************************************** Private Function Definitions ************************************************************/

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
	BufferToCEPGGenStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_GENERAL *pst_general)
	{
	    USHORT nvram_offset	=	0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"BufferToCEPGGenStructure","Entry"));

	    NVRAM_COPY(	&(pst_general->_inuse_and_checksum), 					data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY(	&(pst_general->nvram_format_version_and_ippv_password),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY(	&(pst_general->update_version_and_after_setup),			data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY(	&(pst_general->startup_entry_point),					data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY(	&(pst_general->nosubtitles_when_same),					data+nvram_offset, nvram_offset,NVRAM_BOOL);
	    NVRAM_COPY(	&(pst_general->tz_offset_minutes),						data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(pst_general->banner_timeout),							data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY(	&(pst_general->show_urgent_email),						data+nvram_offset, nvram_offset,NVRAM_BOOL);
	    NVRAM_COPY(	&(pst_general->booked_program_banner_time),				data+nvram_offset, nvram_offset,NVRAM_SHORT);
	    NVRAM_COPY(	&(pst_general->horizontal_skew), 						data+nvram_offset, nvram_offset,NVRAM_BYTE);
	   	NVRAM_COPY(	&(pst_general->box_language), 							data+nvram_offset, nvram_offset,(3*NVRAM_BYTE));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"BufferToCEPGGenStructure","Exit"));

	    return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaGenStructureToBuffer												*
 *																					*
 *  Description   	: Copy the general Setting Data from NVRAM_GENERAL_SETTINGS_8 			*
 * 				  structure to Buffer													*
 *																					*
 *  Parameters    	: NVRAM_GENERAL_SETTINGS_8	 - copy this General settings into the buffer		*
 *				  data - Byte buffer, where to copy the given general settings					*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaGenStructureToBuffer(_in_ const NVRAM_GENERAL_SETTINGS_8 *pst_general_settings, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaGenStructureToBuffer","Entry"));

		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->_inuse_and_checksum),		nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->startup_entry_point_index),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->local_time_offset),			nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->banner_timeout), 			nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->booked_program_alert_time),	nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->box_language),				nvram_offset, (NVRAM_BYTE*3));
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->auto_tune_option),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->no_subtitles_on_same_audio), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->urgent_mail_on), 			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->region_id),					nvram_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nvram_offset, &(pst_general_settings->broadcaster_network_id),		nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->PPV_password_on),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->current_currency_format_num),nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->display_type),				nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->bouquet_id),					nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->satcr_mode),					nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->num_of_lnb_config),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->active_ir_unit),				nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->remote_tv_enabled),			nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->ffs_list_start_index),		nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset,	(pst_general_settings->spare_bytes),				nvram_offset, (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_8));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaGenStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGFavStructure												*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_FAVORITE_CHANNEL structure		*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the favorite channels						*
 *				  CEPG_NVRAM_FAVORITE_CHANNEL - Copy the fav channel in this structure 	*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	BufferToCEPGFavStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_FAVORITE_CHANNEL *pst_favorite)
	{
	    USHORT nvram_offset	=	0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"BufferToCEPGFavStructure","Entry"));

	    NVRAM_COPY( &(pst_favorite->_inuse_and_checksum),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY( &(pst_favorite->pseudo_ch),				data+nvram_offset, nvram_offset,NVRAM_SHORT);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"BufferToCEPGFavStructure","Exit"));

	    return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaFavStructureToBuffer												*
 *																					*
 *  Description   	: Copy the Data from NVRAM_FAVORITE_LIST_8_0 structure to Buffer			*
 *																					*
 *  Parameters    	: NVRAM_FAVORITE_LIST_8_0 - copy this favorite channels into the buffer		*
 *				  data - Byte buffer, where to copy the given favorite channels					*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaFavStructureToBuffer(_in_ const NVRAM_FAVORITE_LIST_8_0 *pst_favorite_list, _out_ UBYTE *data)
	{
		USHORT fav_loop		= 0;
		USHORT nvram_offset = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaFavStructureToBuffer","Entry"));

		NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		for(fav_loop = 0; fav_loop < CLIENT_MAX_FAV_SERVICES_8_0; fav_loop++)
		{
			NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->fav_channel[fav_loop].pseudo_ch),	nvram_offset, NVRAM_SHORT);
			NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->fav_channel[fav_loop].user_id),	nvram_offset, NVRAM_BYTE);
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaFavStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaActiveUserStructureToBuffer										*
 *																					*
 *  Description   	: Copy the Data from NVRAM_ACTIVE_USER_8 structure to Buffer 				*
 *																					*
 *  Parameters    	: NVRAM_ACTIVE_USER_8 - copy this active user into the buffer				*
 *				  data - Byte buffer, where to copy the given active user						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaActiveUserStructureToBuffer(_in_ const NVRAM_ACTIVE_USER_8 *pst_active_user, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaActiveUserStructureToBuffer","Entry"));

		NVRAM_COPY (data+nvram_offset,	&(pst_active_user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset,	&(pst_active_user->user_id),			 nvram_offset, NVRAM_SHORT);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaActiveUserStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: BufferToCEPGEntryPointStructure										*
 *																					*
 *  Description   	: Copy the data from Buffer to CEPG_NVRAM_ENTRY_POINT structure			*
 *																					*
 *  Parameters    	: data - Byte buffer, where to get the entry point details						*
 *				  CEPG_NVRAM_ENTRY_POINT - Copy the entry point details in this structure 		*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	BufferToCEPGEntryPointStructure(_in_ UBYTE *data, _out_ CEPG_NVRAM_ENTRY_POINT *pst_entry)
	{
	    USHORT  nvram_offset	=	0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"BufferToCEPGEntryPointStructure","Entry"));

	    NVRAM_COPY( &(pst_entry->_inuse_and_checksum), data+nvram_offset, nvram_offset, NVRAM_BYTE);
	    NVRAM_COPY( pst_entry->satellite_name,		   data+nvram_offset, nvram_offset, (NVRAM_BYTE * CEPG_NVRAM_MAX_SATELLITE_NAME));
	    NVRAM_COPY( &(pst_entry->tuning_data.tag),	   data+nvram_offset, nvram_offset, NVRAM_BYTE);

		/* skip over padding byte present in CEPG entry point structure */
	    nvram_offset += NVRAM_BYTE;

	    NVRAM_COPY( &(pst_entry->tuning_data.network.cable.frequency),	data+nvram_offset, nvram_offset,NVRAM_LONG);
	    NVRAM_COPY( &(pst_entry->tuning_data.network.cable.symbol_rate),data+nvram_offset, nvram_offset,NVRAM_LONG);
	    NVRAM_COPY( &(pst_entry->tuning_data.network.cable.modulation),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY( &(pst_entry->tuning_data.network.cable.FEC_inner),	data+nvram_offset, nvram_offset,NVRAM_BYTE);
	    NVRAM_COPY( &(pst_entry->tuning_data.network.cable.FEC_outer),	data+nvram_offset, nvram_offset,NVRAM_BYTE);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"BufferToCEPGEntryPointStructure","Exit"));

	    return (OK);
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaEntryPointStructureToBuffer											*
 *																					*
 *  Description   	: Copy the Data from NVRAM_ENTRY_POINT_8 structure to Buffer				*
 *																					*
 *  Parameters    	: NVRAM_ENTRY_POINT_8 - copy this entry points into the buffer				*
 *				  data - Byte buffer, where to copy the given entry point						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaEntryPointStructureToBuffer(_in_ const NVRAM_ENTRY_POINT_8 *entrypt, _out_ UBYTE *data)
	{
		USHORT	nvram_offset = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaEntryPointStructureToBuffer","Entry"));

		NVRAM_COPY (data+nvram_offset, &(entrypt->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, (entrypt->satellite_name), 	  	nvram_offset, (NVRAM_BYTE*CLIENT_MAX_SATELLITE_NAME_8));
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.tag),	  	nvram_offset, NVRAM_BYTE);

		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.cable.frequency),		nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.cable.symbol_rate),	nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.cable.modulation),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.cable.FEC_inner),		nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.cable.FEC_outer),		nvram_offset, NVRAM_BYTE);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaEntryPointStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaUserStructureToBuffer												*
 *																					*
 *  Description   	: Copy the Data from NVRAM_USER_8 structure to Buffer						*
 *																					*
 *  Parameters    	: NVRAM_USER_8 - copy this user details into the buffer						*
 *				  data - Byte buffer, where to copy the given user details						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaUserStructureToBuffer(_in_ const NVRAM_USER_8 *user, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaUserStructureToBuffer","Entry"));

		NVRAM_COPY (data+nvram_offset, &(user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(user->user_name), 		  	 nvram_offset, (NVRAM_BYTE*CLIENT_MAX_USER_NAME_8));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaUserStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaBlockedStructureToBuffer											*
 *																					*
 *  Description   	: Copy the Data from NVRAM_BLOCKED_CHANNEL_8 structure to Buffer			*
 *																					*
 *  Parameters    	: NVRAM_BLOCKED_CHANNEL_8 - copy this blocked channels into the buffer		*
 *				  maxsize - Maximum number of blocked channel							*
 *				  data - Byte buffer, where to copy the given blocked channels					*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaBlockedStructureToBuffer(_in_ const NVRAM_BLOCKED_CHANNEL_8 *blocked, _in_ USHORT maxsize, _out_ UBYTE *data)
	{
		USHORT	nvram_offset	= 0;
		USHORT	counter			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaBlockedStructureToBuffer","Entry"));

		for(counter = 0; counter < maxsize ; counter++)
		{
			NVRAM_COPY (data+nvram_offset, &(blocked[counter]._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
			NVRAM_COPY (data+nvram_offset, &(blocked[counter].pseudo_channel),		nvram_offset, NVRAM_SHORT);
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaBlockedStructureToBuffer","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetLastTunedChannel											*
 *																					*
 *  Description   	: Reset Last Tuned Channel to default										*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	JavaResetLastTunedChannel(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		USHORT 	nvram_offset 		= 0;
		USHORT	cur_desc_index 		= 0;
		NVRAM_LAST_TUNED_CHANNEL_8 	st_last_tuned_channel	= {0};

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel","Entry"));

		st_last_tuned_channel.last_tuned_ch 						= ILLEGAL_CHANNEL_NUMBER;
		st_last_tuned_channel.last_tuned_broadcaster_network_ch    = ILLEGAL_CHANNEL_NUMBER;

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel "," Getting Offset for NV_LAST_TUNED_CHANNEL_8"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_LAST_TUNED_CHANNEL_8, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));
		
		NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_last_tuned_channel._inuse_and_checksum),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_last_tuned_channel.last_tuned_ch), nvram_offset, NVRAM_SHORT);
		NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_last_tuned_channel.last_tuned_broadcaster_network_ch), nvram_offset, NVRAM_SHORT);

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetLastTunedChannel","Exit"));

        return OK;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetUser														*
 *																					*
 *  Description   	: Reset User info to default												*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static
    STATUS JavaResetUser(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
        NVRAM_USER  st_favuser  = {{0}};
        USHORT         desc_index      = 0;
        STATUS          status          = OK;
        USHORT         client_index    = 0; 

        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetUser","Entry"));
        
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," Getting Offset for NV_USER_8"));
        pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_USER_8, pst_mapinfo->cur_nvdesc, &desc_index );
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));
        
        /*Write default NV_USER_8 to buffer*/
        CLIENT_GetDefaultFavUserName(client_index, st_favuser.user_name);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," default user name [%s]",st_favuser[client_index].user_name));
        
        SET_INUSE(&st_favuser._inuse_and_checksum, 1);
        SET_CHECKSUM(&st_favuser._inuse_and_checksum, CheckSum(&st_favuser,sizeof(NVRAM_USER_8)));

        JavaUserStructureToBuffer(&st_favuser, pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset);
    
        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetUser","Exit"));

        return OK;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetActiveUser													*
 *																					*
 *  Description   	: Reset Active user Channel to default										*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static
	STATUS JavaResetActiveUser(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		NVRAM_ACTIVE_USER_8 		st_active_user	= {0};
		USHORT						desc_index		= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetActiveUser","Entry"));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," Getting Offset for NV_ACTIVE_USER_8"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ACTIVE_USER_8, pst_mapinfo->cur_nvdesc, &desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));
		
		/*Write default NV_ACTIVE_USER_8 to buffer*/
		st_active_user.user_id = 0;

		JavaActiveUserStructureToBuffer(&st_active_user, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetActiveUser","Exit"));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetEPGBuffer													*
 *																					*
 *  Description   	: Reset EPG Buffer to default												*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static
	STATUS JavaResetEPGBuffer(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
 		UBYTE 				*client_buffer		= NULL ;
		NVRAM_EPG_BUFFER_8	st_epg_buffer_jepg 	= {0};
		USHORT 				nvram_offset 		= 0;
		USHORT 				cur_desc_index 		= 0;
		USHORT 				client_epg_buf_size = 0;
		USHORT 				buf_loop			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Entry"));

		client_epg_buf_size = EPGE_NV_MAX_EPG_BUFFER_SIZE;
		client_buffer = CLIENT_GetDefaultEpgBuffer();
		
		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer "," Getting Offset for NV_EPG_BUFFER_8"));		
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_EPG_BUFFER_8, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer ","offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer ","EPG buffer Size [%d]",client_epg_buf_size));
		for(buf_loop=0; buf_loop<client_epg_buf_size; buf_loop++)
		{
			  st_epg_buffer_jepg.epg_buff = client_buffer[buf_loop];

		  	NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_epg_buffer_jepg._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		  	NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_epg_buffer_jepg.epg_buff),			  nvram_offset, NVRAM_BYTE);
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Exit"));

        return OK;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetBlockedToDefault												*
 *																					*
 *  Description   	: Set all the elements of blocked channel array of NVRAM						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
    JavaResetBlockedToDefault(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
    	STATUS					status						= ERROR;
        USHORT                  blocked_index               = 0;
        USHORT			   		client_max_blocked_services = 0;
       	USHORT					cur_desc_index 				= 0;
       	NVRAM_BLOCKED_CHANNEL_8	*pst_blocked_channel		= NULL;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault","Entry"));

		client_max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault : Max Number of Blocked Channels [%d]",client_max_blocked_services));		

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault "," Getting Offset for NV_BLOCKED_CHANNEL_8"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_BLOCKED_CHANNEL_8, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));
		
		pst_blocked_channel = APIMalloc(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_BLOCKED_CHANNEL));
		if ( pst_blocked_channel!= NULL )
		{
	        for(blocked_index = 0; blocked_index < client_max_blocked_services; blocked_index++)
	        {
		        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault "," Resetting Blocked channels at index [%d]",blocked_index));		
	            pst_blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
	        }

			/* Reset the RAM buffer for blocked channels */
			JavaBlockedStructureToBuffer(pst_blocked_channel, pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

			APIFree(pst_blocked_channel);
			status = OK;
		}
		else
		{
			NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"JavaResetBlockedToDefault ","Malloc failed for size[%d]",(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_BLOCKED_CHANNEL) )));
			status = ERROR;
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetBlockedToDefault","Exit"));

        return status;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: GetStartUpEntryPointIndex												*
 *																					*
 *  Description   	: Get the default Entry point index stored in general settings 					*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO		- mapper details								*
 *				  pentry_point_index		- Default entry point index						*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	GetStartUpEntryPointIndex(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _out_ UBYTE *pentry_point_index)
	{
		STATUS					status			= OK;
		USHORT					desc_index		= 0;
		CEPG_NVRAM_GENERAL		st_general_cepg	= {0};

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"GetStartUpEntryPointIndex","Entry"));

		/* Move the nvram buffer offset to General Settings, as we are going to get the entry point index from general settings */
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStartUpEntryPointIndex "," Getting Offset for NV_CEPG_GENERAL"));		
		pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL, pst_mapinfo->pre_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStartUpEntryPointIndex "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));

		BufferToCEPGGenStructure((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), &st_general_cepg);

		/* Copy the default entry point index from old NVRAM Map */
		*pentry_point_index = st_general_cepg.startup_entry_point;
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStartUpEntryPointIndex "," default Entry Point Index[%d ]",*pentry_point_index));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"GetStartUpEntryPointIndex","Exit"));

		return status;
}


/************************************************************************************
 *																					*
 *  Function Name 	: CheckIntegrityOfEntryPoint												*
 *																					*
 *  Description   	: Check the integrity of Entry points data 				 					*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO		- mapper details								*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
static STATUS
	CheckIntegrityOfEntryPoint(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{

		STATUS						status				= OK;
		CEPG_NVRAM_ENTRY_POINT		st_entry_pt_cepg	= {0};
		UBYTE						entrypt_loop			= 0;
		USHORT						desc_index 			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint","Entry"));

		/* Move the nvram buffer offset to Entry Point, as we are going to check the integrity of the entry point stored in old nvram map */
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint "," Getting Offset for NV_CEPG_ENTRY_POINT"));		
		pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_ENTRY_POINT, pst_mapinfo->pre_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));

		for ( entrypt_loop = 0; entrypt_loop < pst_mapinfo->pre_nvdesc[desc_index].num_elements;entrypt_loop++)
		{
			BufferToCEPGEntryPointStructure(pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset, &st_entry_pt_cepg);

			if (GET_INUSE(&st_entry_pt_cepg) != 0 && \
					(GET_CHECKSUM(&st_entry_pt_cepg) == CheckSum((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), pst_mapinfo->pre_nvdesc[desc_index].size)))
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint "," CHECKSUM passed at index[%d ]",entrypt_loop));
			}
			else
			{
				status = ERROR;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint "," !!!!!CHECKSUM FAILED!!!!! at index[%d ]", entrypt_loop ));
				break;
			}
			pst_mapinfo->old_offset += pst_mapinfo->pre_nvdesc[desc_index].size;
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"CheckIntegrityOfEntryPoint","Exit"));

		return status;
	}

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
	MapCEPGGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ UBYTE entry_point_index)
	{
		NVRAM_GENERAL_SETTINGS_8  	st_general_jepg	= {0};
		CEPG_NVRAM_GENERAL			st_general_cepg	= {0}; 
		USHORT						desc_index		= 0;
		STORAGE_DEF_BOX_LANG           def_box_lang	= {0};
		STATUS						status			= OK;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings","Entry"));

		/* Move the nvram buffer offset to General Settings, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_CEPG_GENERAL"));		
		pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_GENERAL, pst_mapinfo->pre_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",pst_mapinfo->old_offset,desc_index));
		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_GENERAL_SETTINGS_8"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS_8, pst_mapinfo->cur_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));

		BufferToCEPGGenStructure((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), &st_general_cepg);

		/* Copying all the data from old NVRAM Map to new nvram Map */
		if(entry_point_index < EPGE_NV_MAX_ENTRY_POINTS)
		{
			st_general_jepg.startup_entry_point_index  = entry_point_index;
		}
		else
		{
			status = ERROR;
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapCEPGGeneralSettings :  Invalid entry point index", "entry_point_index[%d]",entry_point_index));
		}

		if (st_general_cepg.banner_timeout <= 60)
		{
		st_general_jepg.banner_timeout 				= st_general_cepg.banner_timeout;
		}
		else
		{
			status = ERROR;
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapCEPGGeneralSettings :  Invalid banner timeout","banner_timeout[%d]",st_general_cepg.banner_timeout));
		}
		def_box_lang.status = CLIENT_getDefaultBoxLang (&def_box_lang.box_lang);

		if (0 == memcmp((void*)&st_general_cepg.box_language, (void*)&def_box_lang->box_lang, sizeof(ISO639)))
		{
			memcpy((void*)&st_general_jepg.box_language, (void*)&def_box_lang->box_lang, sizeof(ISO639));
		}
		else
		{
			status = ERROR;
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapCEPGGeneralSettings :  Invalid Box Language",""));
		}

		if(st_general_cepg.nosubtitles_when_same == TRUE || st_general_cepg.nosubtitles_when_same == FALSE)
		{
		st_general_jepg.no_subtitles_on_same_audio	= st_general_cepg.nosubtitles_when_same;
		}
		else
		{
			status = ERROR;
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapCEPGGeneralSettings :  Invalid nosubtitles_when_same",""));
		}
		if(st_general_cepg.show_urgent_email == TRUE || st_general_cepg.show_urgent_email == FALSE)
		{
		st_general_jepg.urgent_mail_on			  	= st_general_cepg.show_urgent_email;
		}
		else
		{
			status = ERROR;
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapCEPGGeneralSettings :  Invalid show_urgent_email",""));
		}

		if(status == OK)
		{
		st_general_jepg.auto_tune_option			= CLIENT_DefaultAutoTuneOption ();
		st_general_jepg.region_id				  	= CLIENT_DefaultRegionId ();
		st_general_jepg.broadcaster_network_id		= CLIENT_GetPrimaryBroadcasterNetworkId();
		st_general_jepg.active_ir_unit				= CLIENT_GetDefaultIRUnitProtocol();
		st_general_jepg.remote_tv_enabled			= (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();

			st_general_jepg.local_time_offset          		= st_general_cepg.tz_offset_minutes;
			st_general_jepg.booked_program_alert_time  	= st_general_cepg.booked_program_banner_time;
			st_general_jepg.PPV_password_on			= st_general_cepg.nvram_format_version_and_ippv_password;
		/* The remaining general setting are filled with zeor, since the general structure is initialized to zero */

		SET_INUSE(&st_general_jepg._inuse_and_checksum, 1);
		SET_CHECKSUM(&st_general_jepg._inuse_and_checksum,CheckSum(&st_general_jepg,sizeof(NVRAM_GENERAL_SETTINGS_8)));

		/* Put the mapped structure into the new nvram buffer */
		JavaGenStructureToBuffer(&st_general_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 		 _inuse_and_checksum [%d]",st_general_jepg._inuse_and_checksum));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg    startup_entry_point_index [%d]",st_general_jepg.startup_entry_point_index));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg            local_time_offset [%d]",st_general_jepg.local_time_offset));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg               banner_timeout [%d]",st_general_jepg.banner_timeout));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg    booked_program_alert_time [%d]",st_general_jepg.booked_program_alert_time));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg  				box_language [%c%c%c]",st_general_jepg.box_language.lang[0],st_general_jepg.box_language.lang[1],st_general_jepg.box_language.lang[2]));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 		    auto_tune_option [%d]",st_general_jepg.auto_tune_option));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg   no_subtitles_on_same_audio [%d]",st_general_jepg.no_subtitles_on_same_audio));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 			  urgent_mail_on [%d]",st_general_jepg.urgent_mail_on));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 				   region_id [%d]",st_general_jepg.region_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 	  broadcaster_network_id [%d]",st_general_jepg.broadcaster_network_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 			 PPV_password_on [%d]",st_general_jepg.PPV_password_on));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg current_currency_format_num  [%d]",st_general_jepg.current_currency_format_num));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 			    display_type [%d]",st_general_jepg.display_type));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 				 bouquet_id  [%d]",st_general_jepg.bouquet_id));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 				 satcr_mode  [%d]",st_general_jepg.satcr_mode));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 		  num_of_lnb_config  [%d]",st_general_jepg.num_of_lnb_config));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 			  active_ir_unit [%d]",st_general_jepg.active_ir_unit));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 		   remote_tv_enabled [%d]",st_general_jepg.remote_tv_enabled));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," st_general_jepg 	    ffs_list_start_index [%d]",st_general_jepg.ffs_list_start_index));		

		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings","Exit"));

		return status;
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
	MapCEPGFavorites(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo )
	{
		UBYTE 						fav_loop;
		NVRAM_FAVORITE_LIST_8_0		st_favourite_list_jpeg 		= {0};
		CEPG_NVRAM_FAVORITE_CHANNEL st_favourite_channel_cepg 	= {0};
		USHORT						cur_desc_index 				= 0;
		USHORT						prev_desc_index 			= 0;
		USHORT						num_of_favorites			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGFavorites","Entry"));

		/* Move the nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Getting Offset for NV_CEPG_FAVORITE_CHANNEL"));		
		pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_FAVORITE_CHANNEL, pst_mapinfo->pre_nvdesc, &prev_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites ",": offset [%d] descriptor index [%d]",pst_mapinfo->old_offset,prev_desc_index));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites ",": Getting Offset for NV_FAVORITE_CHANNEL_8"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_FAVORITE_CHANNEL_8, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites ",": offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites ",": Max Number of Favorite channels in CEPG [%d]",pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements));		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites ",": Max Number of Favorite channels in JEPG [%d]",CLIENT_MAX_FAV_SERVICES_8_0));		
		if ( pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements < CLIENT_MAX_FAV_SERVICES_8_0)
		{
			num_of_favorites = pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements;
		}
		else
		{
			num_of_favorites = CLIENT_MAX_FAV_SERVICES_8_0;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Number of Favorite channels selected for mapping [%d]",num_of_favorites));		
		
		for (fav_loop = 0; fav_loop < num_of_favorites; fav_loop++)
		{
			BufferToCEPGFavStructure((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), &st_favourite_channel_cepg);

			if (GET_INUSE(&st_favourite_channel_cepg) != 0 && (GET_CHECKSUM(&st_favourite_channel_cepg) == CheckSum((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), pst_mapinfo->pre_nvdesc[prev_desc_index].size)))
			{
				st_favourite_list_jpeg.fav_channel[fav_loop].pseudo_ch = st_favourite_channel_cepg.pseudo_ch;
				st_favourite_list_jpeg.fav_channel[fav_loop].user_id	= 0 ;
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," index[%d] !!!!!CHECKSUM FAILED!!!!!",fav_loop));
				st_favourite_list_jpeg.fav_channel[fav_loop].pseudo_ch	= ILLEGAL_CHANNEL_NUMBER;
				st_favourite_list_jpeg.fav_channel[fav_loop].user_id	= ILLEGAL_USER_ID;
			}
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," index[%d] pseudo_ch[%d] user_id[%d]", 
							fav_loop, 
							st_favourite_list_jpeg.fav_channel[fav_loop].pseudo_ch, 
							st_favourite_list_jpeg.fav_channel[fav_loop].user_id));
			
			pst_mapinfo->old_offset += pst_mapinfo->pre_nvdesc[prev_desc_index].size;	/* size of Favourite old structure */
		}

		/* Reset the rest of the favorites service */
		for (fav_loop = num_of_favorites;fav_loop < CLIENT_MAX_FAV_SERVICES_8_0; fav_loop++)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGFavorites "," Resetting Favourite channels at index [%d]",fav_loop));
			st_favourite_list_jpeg.fav_channel[fav_loop].pseudo_ch	= ILLEGAL_CHANNEL_NUMBER;
			st_favourite_list_jpeg.fav_channel[fav_loop].user_id	= ILLEGAL_USER_ID;
		}

		SET_INUSE(&st_favourite_list_jpeg._inuse_and_checksum, 1);
		SET_CHECKSUM(&st_favourite_list_jpeg._inuse_and_checksum, CheckSum(&st_favourite_list_jpeg, sizeof(NVRAM_FAVORITE_LIST_8_0)));

		JavaFavStructureToBuffer(&st_favourite_list_jpeg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGFavorites","Exit"));

		return OK;
	}

/* Map CEPG Entry Points  to JEPG Entry Point */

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
static
	STATUS MapCEPGEntryPoints(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _out_ UBYTE* pentry_point_index)
	{
		STATUS					status = OK;
		CEPG_NVRAM_ENTRY_POINT	st_entry_pt_cepg = {0};
		NVRAM_ENTRY_POINT_8		st_entry_pt_jepg = {0};
		UBYTE					entrypt_loop			= 0;
		USHORT					cur_desc_index = 0;
		USHORT					prev_desc_index = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapCEPGEntryPoints","Entry"));

		status = CheckIntegrityOfEntryPoint(pst_mapinfo);
		if (status == OK)
		{
			/* Move the nvram buffer offset to Entry Points, as we are going to map it now*/
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Getting Offset for NV_CEPG_ENTRY_POINT"));
			pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_CEPG_ENTRY_POINT, pst_mapinfo->pre_nvdesc, &prev_desc_index );
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," offset [%d] descriptor index [%d]",pst_mapinfo->old_offset,prev_desc_index));			

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Getting Offset for NV_ENTRY_POINT_8"));
			pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ENTRY_POINT_8, pst_mapinfo->cur_nvdesc, &cur_desc_index );
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Max Number of Entry Points in CEPG [%d]",pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements));		
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," Max Number of Entry Points in JEPG [%d]",pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements));				

			/* Subtract the 4 secret entry points presented in CEPG */
			pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements -= 4;

			/* Move the nvram buffer offset to the start of user editable entry point to map*/
			pst_mapinfo->new_offset += ( pst_mapinfo->cur_nvdesc[cur_desc_index].size *(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements - CLIENT_NUM_USER_ENTRY_POINTS_8_0));
			pst_mapinfo->old_offset += (pst_mapinfo->pre_nvdesc[prev_desc_index].size * (pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements - CEPG_NUM_USER_ENTRY_POINTS));
			
			/* Map the user editable entry points from old nvram map to new nvram map */
			for(entrypt_loop = 0; \
				(entrypt_loop < CEPG_NUM_USER_ENTRY_POINTS && entrypt_loop < CLIENT_NUM_USER_ENTRY_POINTS_8_0); \
				entrypt_loop++)
			{
				BufferToCEPGEntryPointStructure(pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset, &st_entry_pt_cepg);
				APIStrnCpy((UBYTE*)st_entry_pt_jepg.satellite_name, (const UBYTE*)st_entry_pt_cepg.satellite_name, CEPG_NVRAM_MAX_SATELLITE_NAME);

				st_entry_pt_jepg.tuning_data = st_entry_pt_cepg.tuning_data;

				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," EntryPt: index[%d] name[%s] fr[0x%x],sr=[0x%x],mod= [0x%x], FECin[0x%x],FECout=[0x%x]", 
							entrypt_loop, 
							st_entry_pt_jepg.satellite_name,
							st_entry_pt_jepg.tuning_data.network.cable.frequency,
							st_entry_pt_jepg.tuning_data.network.cable.symbol_rate,
							st_entry_pt_jepg.tuning_data.network.cable.modulation,
							st_entry_pt_jepg.tuning_data.network.cable.FEC_inner,
							st_entry_pt_jepg.tuning_data.network.cable.FEC_outer));

				SET_INUSE(&st_entry_pt_jepg._inuse_and_checksum,1);
				SET_CHECKSUM(&st_entry_pt_jepg._inuse_and_checksum, CheckSum(&st_entry_pt_jepg, sizeof(NVRAM_ENTRY_POINT_8)));

				JavaEntryPointStructureToBuffer(&st_entry_pt_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));
				pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;
				pst_mapinfo->old_offset += pst_mapinfo->pre_nvdesc[prev_desc_index].size;
			}

			/* Update the Default entry point index. This need to be update in general settings */
			if((*pentry_point_index < pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements) && \
				(*pentry_point_index >= pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements - CLIENT_NUM_USER_ENTRY_POINTS_8_0))
			{
				*pentry_point_index += (pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements - CLIENT_NUM_USER_ENTRY_POINTS_8_0) \
									- (pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements - CEPG_NUM_USER_ENTRY_POINTS);
			}
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints","Exit"));

		return status;
	}

/************************Function Definitions Internal to Appengine************************/

/************************************************************************************
 *																					*
 *  Function Name 	: NONJEPGNVMAPPER_DoMapping											*
 *																					*
 *  Description   	: Does the nvram mapping from cepg to jepg								*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details									*
 *																					*
 *  Returns       	: Status as OK or ERROR												*
 *																					*
 ************************************************************************************/
 STATUS
	NONJEPGNVMAPPER_DoMapping (_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		STATUS		status = ERROR;
		ULONG 		new_nvram_size			= 0;
		UBYTE		entry_point_index		= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping","Entry"));

		if(( pst_mapinfo != NULL ) && (pst_mapinfo->old_nvram_start != NULL))
		{
			/*Calculate the required buffer size for mapping */
			new_nvram_size = NVRAMMAPPER_GetNvramTotalSize(pst_mapinfo->cur_nvdesc);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," DoNvramMapping For new nvram size[%d]", new_nvram_size));

			pst_mapinfo->new_nvram_start = (UBYTE *)APIMalloc((size_t)new_nvram_size);

			if(pst_mapinfo->new_nvram_start != NULL)
			{
  				 NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," new nvram Address[%x]", pst_mapinfo->new_nvram_start));		
				 status = GetStartUpEntryPointIndex(pst_mapinfo, &entry_point_index);
				if (status == OK )
				{
				/* Map the needed CEPG nvram to JEPG format */
					status = MapCEPGEntryPoints(pst_mapinfo, &entry_point_index);
					status |= MapCEPGGeneralSettings(pst_mapinfo, entry_point_index);
					status |= MapCEPGFavorites(pst_mapinfo);

					/* Reset the settings which are not used. These reset function are not need if reset mask is set in mapper descriptor  */
					status |= JavaResetUser(pst_mapinfo);
					status |= JavaResetActiveUser(pst_mapinfo);
					status |= JavaResetEPGBuffer(pst_mapinfo);
					status |= JavaResetLastTunedChannel(pst_mapinfo);
					status |= JavaResetBlockedToDefault(pst_mapinfo);
				}
			}
			else
			{
				NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NONJEPGNVMAPPER_DoMapping"," Failed memory allocation for sixe [%d]",new_nvram_size));
				status = ERROR;
			}

			if ( pst_mapinfo->old_nvram_start != NULL )
			{
			 	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," APIFree old nvram Address[%x]", pst_mapinfo->old_nvram_start));
				APIFree(pst_mapinfo->old_nvram_start);
				pst_mapinfo->old_nvram_start = NULL;
			}

			/* Make new nvram cache as old nvram cache for next mapping.
			 * As the old_nvram_start pointer is freed and assigned with new_nvram_start here,
			 * after UpdateNvram() call with in MapAndUpdateNVRAM() API,
			 * we need to free old_nvram_start, as it contains the new_nvram_start now
			 */
			pst_mapinfo->old_nvram_start = pst_mapinfo->new_nvram_start;
			pst_mapinfo->new_nvram_start = NULL;
		}		
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," status [%d]",status));		
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping","Exit"));

		return status;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: NONJEPGNVMAPPER_ConfirmNONJEPG									*
 *																					*
 *  Description   	: Confirms whether the box contains cepg or not								*
 *																					*
 *  Parameters    	: NVRAM_VERSION - Contains the Nvram Version details						*
 *																					*
 *  Returns       	: TRUE if the box contains cepg else FALSE									*
 *																					*
 ************************************************************************************/
BOOLEAN NONJEPGNVMAPPER_ConfirmNONJEPG (_in_out_ NVRAM_VERSION* pst_nv_version)
{
	STATUS				status 			= ERROR;
	CEPG_NVRAM_GENERAL 	st_general_cepg = {0};
	UBYTE				*tempbuf 		= NULL;
	BOOLEAN 			is_cepg 		= FALSE;
	UBYTE				gensetbuf_cepg[CEPG_NVRAM_GENERAL_SZ+CEPG_NVRAM_DUMMY] = {0};

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG","Entry"));

	if ( pst_nv_version != NULL )
	{
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," APIReadNVRAM AreaType [%d] start [0] size [%d]",EPG_AREA_NVRAM,(CEPG_NVRAM_GENERAL_SZ + CEPG_NVRAM_DUMMY)));		
		status = APIReadNVRAM(EPG_AREA_NVRAM,
						 0,
						 CEPG_NVRAM_GENERAL_SZ+CEPG_NVRAM_DUMMY,
						 gensetbuf_cepg);

		if(status == OK)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG APIReadNVRAM"," success for size[%d]",(CEPG_NVRAM_GENERAL_SZ + CEPG_NVRAM_DUMMY)));

			tempbuf = (UBYTE*)gensetbuf_cepg;
			tempbuf += CEPG_NVRAM_DUMMY; /* As CEPG has 1(NVRAM_DUMMY) dummy byte, so move the offset */

			BufferToCEPGGenStructure(tempbuf, &st_general_cepg);

			if (GET_INUSE(&st_general_cepg) != 0 && (GET_CHECKSUM(&st_general_cepg) == CheckSum(tempbuf, CEPG_NVRAM_GENERAL_SZ)))
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," !!!!!!!!!!!!!!!!TRUE!!!!!!!!!!!!!!!!!!!")); 
				pst_nv_version->setup_done = st_general_cepg.update_version_and_after_setup & 1; /* AFTER_SETUP_FLAG -> CEPG mask for setup done*/;
				is_cepg = TRUE;
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG ","!!!!!!!!!!!!!!!FALSE!!!!!!!!!!")); 
			}
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," APIReadNVRAM() FAILED for size[%d]",CEPG_NVRAM_GENERAL_SZ," "));
		}
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," status [%d]",status));	
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG()","Exit"));

	return is_cepg;
}
#endif /*FEATURE_EPGE_NONJEPG_NVRAM_MAPPER*/

