/*******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			   *
*																			   *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			      *
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	      *
* without whose prior written permission its contents must not be published,                     *
* adapted or reproduced in any form or disclosed or issued to any third party.                           *
********************************************************************************
*																			   *
*  Project Name 	   :  AppEngine 										   *
*  Task/Module Name    :  Application/NVRAMMAPPER 							   *
*  File Name		   :  Nonjepgnvmapper.c 								   *
*  Author			   :  TusharP									  		   *
*  Originated		   :													   *
*																			   *
*  Description		   :  Interface to deal with Application nvram mapping     *
*						  for GTV Coship C-EPG. 						  	   *
*					   														   *
*																			   *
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
#define HEX_CONVERT_MASK (0x000F)
#define HEX_CONVERT_LEN (5)
#define SHIFT_FOUR_NIBBLE (16)
#define COSHIP_STARTUP_ENTRY_POINT_INDEX	(16)

/* These functions are used to copy the data from JEPG6.0 structure to Buffer */
static STATUS JavaEntryPointStructureToBuffer(_in_ const NVRAM_ENTRY_POINT_8 *pst_entrypt,_out_ UBYTE *data);
static STATUS JavaGenStructureToBuffer(_in_ const NVRAM_GENERAL_SETTINGS_8 *pst_general_settings, _out_ UBYTE *data);

/* These functions are used to reset the settings */
static STATUS JavaActiveUserStructureToBuffer(_in_ const NVRAM_ACTIVE_USER_8 *pst_active_user, _out_ UBYTE *data);
static STATUS JavaUserStructureToBuffer(_in_ const NVRAM_USER_8 *pst_user,_out_ UBYTE *data);
static STATUS JavaResetEPGBuffer(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetNetworkInfo(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaNetworkInfoToBuffer(_in_ const NVRAM_NETWORK_INFO_8 *serv_info, _in_ USHORT maxsize, _out_ UBYTE *data);

/* These functions are used to map the data from CEPG to JEPG6.0 */
static STATUS JavaResetGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetEntryPoints(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetLNBSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS JavaResetNetworkConfig(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);

/* Compare the frequency recovered from the Coship image with the list of
 * hard coded entry points in Client.h and mark as Start-up Entry Point Index.
 */
STATUS JavaGetStartupEntryPointIndex( _in_ UBYTE* entry_point_index)
{
	UBYTE					entrypt_loop;
	ULONG 					fRequ 				   = 0;
	STATUS					status 		   		   = ERROR;
	NVRAM_NETWORK_CONFIG	nw_config_jepg 		   = {0};
	NVRAM_ENTRY_POINT		st_entry_pt_jepg 	   = {{0}};

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex","Entry"));

	status = NVRAM_GetNetworkConfig(&nw_config_jepg, 0);
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex "," NVRAM_GetNetworkConfig status[%d]",status));				
	
	if (status == OK)
	{
		/*Frequency is not in client.h format, convert it*/
		JavaConvertDeliveryDesc(nw_config_jepg.tuning_data.network.satellite.frequency, &fRequ, HEX_CONVERT_LEN, 0);

		for( entrypt_loop = 0; entrypt_loop < COSHIP_STARTUP_ENTRY_POINT_INDEX ; entrypt_loop++)
		{
			STORAGECONFIG_GetDefTuningParams(entrypt_loop, &st_entry_pt_jepg);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex "," getDefaultTuningData entrypt_loop [%d] status[%d]",entrypt_loop,status));				
			
			if (status == OK)
			{
				if(fRequ == st_entry_pt_jepg.tuning_data.network.satellite.frequency)
				{
					*entry_point_index = entrypt_loop;
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex "," entry_point_index [%d]",*entry_point_index));
					status = OK;
					break;
				}
			}
			else
			{
				break;
			}
		}
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex status[%d]",status));
	
	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaGetStartupEntryPointIndex","Exit"));
	return status;
}

/* Utility to convert ULONG frequency data to BCD format data
 * as per DELIVERY DESC. It is required to convert coship tuning
 * data to client.h format.
 */
int JavaConvertDeliveryDesc(ULONG src_desc, ULONG* dest_desc, int len, int s_rate)
{
	int i = 0;
	char c;
	char str[HEX_CONVERT_LEN + 1];

	src_desc = src_desc >> SHIFT_FOUR_NIBBLE;

	/* converting string in decimal format to get BCD format */
	sprintf(str, "%05d", src_desc);

	for(i = 0; i < len; i++)
	{
	   /* read nibbles one by one */
	   c = str[i];

	   /* fetch data from LSB nibble and store in dest. */
	   *dest_desc |= (atoi(&c) & HEX_CONVERT_MASK);

		/* move one nibble up */
		*dest_desc= *dest_desc << NV_SHIFT_ONE_NIBBLE;
	}
	/* move one nibble up again so that
	 * the value will be in 10s of KHz */
	if(!s_rate)
	{
		*dest_desc= *dest_desc << NV_SHIFT_ONE_NIBBLE;
	}

	return OK;
}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaGenStructureToBuffer										*
 *																					*
 *  Description   	: Copy the general Setting Data from NVRAM_GENERAL_SETTINGS_8	*
 * 				  	 structure to Buffer											*
 *																					*
 *  Parameters    	: NVRAM_GENERAL_SETTINGS_8 - copy this General settings into	*
 *					 the buffer data												*
 *				  	 data - Byte buffer, where to copy the given general settings	*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaGenStructureToBuffer(_in_ const NVRAM_GENERAL_SETTINGS_8 *pst_general_settings, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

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
		NVRAM_COPY (data+nvram_offset, &(pst_general_settings->spare_bytes),				nvram_offset, (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES_8));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaActiveUserStructureToBuffer								*
 *																					*
 *  Description   	: Copy the Data from NVRAM_ACTIVE_USER_8 structure to Buffer 	*
 *																					*
 *  Parameters    	: NVRAM_ACTIVE_USER_8 - copy this active user into the buffer	*
 *				  	 data - Byte buffer, where to copy the given active user		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaActiveUserStructureToBuffer(_in_ const NVRAM_ACTIVE_USER_8 *pst_active_user, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(pst_active_user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(pst_active_user->user_id), nvram_offset, NVRAM_SHORT);

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaEntryPointStructureToBuffer								*
 *																					*
 *  Description   	: Copy the Data from NVRAM_ENTRY_POINT_8 structure to Buffer	*
 *																					*
 *  Parameters    	: NVRAM_ENTRY_POINT_8 - copy this entry points into the buffer	*
 *				     data - Byte buffer, where to copy the given entry point		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaEntryPointStructureToBuffer(_in_ const NVRAM_ENTRY_POINT_8 *entrypt, _out_ UBYTE *data)
	{
		USHORT	nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(entrypt->_inuse_and_checksum), 							nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->satellite_name), 	  	nvram_offset, (NVRAM_BYTE*CLIENT_MAX_SATELLITE_NAME_8));
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.tag),	  								nvram_offset, NVRAM_BYTE);

		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.frequency),	  		nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.symbol_rate), 		nvram_offset, NVRAM_LONG);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.orbital_position),  nvram_offset, NVRAM_SHORT);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.modulation),  		nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.FEC_inner), 		nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.west_east_flag),	nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(entrypt->tuning_data.network.satellite.polarisation),		nvram_offset, NVRAM_BYTE);

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaUserStructureToBuffer										*
 *																					*
 *  Description   	: Copy the Data from NVRAM_USER_8 structure to Buffer			*
 *																					*
 *  Parameters    	: NVRAM_USER_8 - copy this user details into the buffer			*
 *				  	 data - Byte buffer, where to copy the given user details		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaUserStructureToBuffer(_in_ const NVRAM_USER_8 *user, _out_ UBYTE *data)
	{
		USHORT nvram_offset = 0;

		NVRAM_COPY (data+nvram_offset, &(user->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
		NVRAM_COPY (data+nvram_offset, &(user->user_name), nvram_offset, (NVRAM_BYTE*CLIENT_MAX_USER_NAME_8));

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaNetworkInfoToBuffer										*
 *																					*
 *  Description   	: Copy the Data from NVRAM_NETWORK_INFO_8 structure to Buffer	*
 *																					*
 *  Parameters    	: NVRAM_NETWORK_INFO_8 - copy this network info into the buffer	*
 *				 	 maxsize - Maximum number of network info						*
 *				  	 data - Byte buffer, where to copy the given network info		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaNetworkInfoToBuffer(_in_ const NVRAM_NETWORK_INFO_8 *serv_info, _in_ USHORT maxsize, _out_ UBYTE *data)
	{
		USHORT	nvram_offset	= 0;
		USHORT	counter			= 0;

		for(counter = 0; counter < maxsize ; counter++)
		{
			NVRAM_COPY (data+nvram_offset, &(serv_info[counter]._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
			NVRAM_COPY (data+nvram_offset, &(serv_info[counter].index), nvram_offset, NVRAM_SHORT);
			NVRAM_COPY (data+nvram_offset, &(serv_info[counter].network_id), nvram_offset, NVRAM_SHORT);
        	NVRAM_COPY (data+nvram_offset, &(serv_info[counter].diseqc_mode), nvram_offset, NVRAM_LONG);
		}

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaLNBConfigToBuffer											*
 *																					*
 *  Description   	: Copy the Data from NVRAM_LNB_CONFIG_8 structure to Buffer		*
 *																					*
 *  Parameters    	: NVRAM_LNB_CONFIG_8 - copy this network info into the buffer	*
 *				 	 maxsize - Maximum number of network info						*
 *				  	 data - Byte buffer, where to copy the given network info		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaLNBConfigToBuffer(_in_ const NVRAM_LNB_CONFIG_8 *entry, _in_ USHORT maxsize, _out_ UBYTE *data)
	{
		USHORT	nvram_offset	= 0;
		USHORT	counter			= 1;

		for(counter = 1; counter < maxsize ; counter++)
		{
			NVRAM_COPY (data+nvram_offset,  &(entry[counter]._inuse_and_checksum),       nvram_offset, NVRAM_BYTE);
	        NVRAM_COPY (data+nvram_offset,  &(entry[counter].lnb.lo1),                   nvram_offset, NVRAM_SHORT);
	        NVRAM_COPY (data+nvram_offset,  &(entry[counter].lnb.lo2),                   nvram_offset, NVRAM_SHORT);
	        NVRAM_COPY (data+nvram_offset,  &(entry[counter].lnb.sw_point),              nvram_offset, NVRAM_SHORT);
	        NVRAM_COPY (data+nvram_offset,  &(entry[counter].lnb.invert),                nvram_offset, NVRAM_LONG);
	        NVRAM_COPY (data+nvram_offset,  &(entry[counter].lnb.polarisation_mode),     nvram_offset, NVRAM_LONG);
		}

		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaNetworkConfigToBuffer										*
 *																					*
 *  Description   	: Copy the Data from NVRAM_NETWORK_CONFIG_8 structure to Buffer	*
 *																					*
 *  Parameters    	: NVRAM_NETWORK_CONFIG_8 - copy this network info into the buffer           *
 *				 	 maxsize - Maximum number of network info						*
 *				  	 data - Byte buffer, where to copy the given network info		*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaNetworkConfigToBuffer(_in_ const NVRAM_NETWORK_CONFIG_8 *entry, _in_ USHORT maxsize, _out_ UBYTE *data)
	{
		USHORT	nvram_offset	= 0;
		USHORT	counter			= 1;

		for(counter = 1; counter < maxsize ; counter++)
		{
			 NVRAM_COPY (data+nvram_offset,  &(entry[counter]._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
	         NVRAM_COPY (data+nvram_offset,  &(entry[counter].tuning_data.tag), nvram_offset, NVRAM_BYTE);

			 if(entry[counter].tuning_data.tag == SATELLITE_DELIVERY_TAG)
			 {
				NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.frequency), nvram_offset, NVRAM_LONG);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.symbol_rate), nvram_offset, NVRAM_LONG);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.orbital_position), nvram_offset, NVRAM_SHORT);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.modulation), nvram_offset, NVRAM_BYTE);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.FEC_inner), nvram_offset, NVRAM_BYTE);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.west_east_flag), nvram_offset, NVRAM_BYTE);
                NVRAM_COPY (data+nvram_offset, &(entry[counter].tuning_data.network.satellite.polarisation), nvram_offset, NVRAM_BYTE);
			 }

	         NVRAM_COPY (data+nvram_offset,  &(entry[counter].network_id), nvram_offset, NVRAM_SHORT);
		}
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetUser													*
 *																					*
 *  Description   	: Reset User info to default									*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static
    STATUS JavaResetUser(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
        NVRAM_USER   nv_user     = {{0}};
        USHORT          desc_index   = 0;
        USHORT          client_index = 0;
        STATUS          status       = OK;
        
        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetUser","Entry"));

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser : Getting Offset for NV_USER"));
        pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_USER, pst_mapinfo->cur_nvdesc, &desc_index );
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));
        
        /*Write default NV_USER to buffer*/
        CLIENT_GetDefaultFavUserName(client_index, nv_user.user_name);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetUser "," default user name [%s]",nv_user->user_name));
        
        JavaUserStructureToBuffer(&nv_user, pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset);
                
        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetUser","Exit"));
        return OK;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetActiveUser											*
 *																					*
 *  Description   	: Reset Active user Channel to default							*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static
	STATUS JavaResetActiveUser(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		NVRAM_ACTIVE_USER_8			st_active_user	= {0};
		USHORT						desc_index		= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetActiveUser","Entry"));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," Getting Offset for NV_ACTIVE_USER"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ACTIVE_USER, pst_mapinfo->cur_nvdesc, &desc_index);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetActiveUser "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));
		
		/*Write default NV_ACTIVE_USER to buffer*/
		st_active_user.user_id = 0;

		JavaActiveUserStructureToBuffer(&st_active_user, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetActiveUser","Exit"));
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetEPGBuffer											*
 *																					*
 *  Description   	: Reset EPG Buffer to default									*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static
	STATUS JavaResetEPGBuffer(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
 		UBYTE 				*client_buffer		= NULL ;
		NVRAM_EPG_BUFFER_8	st_epg_buffer_jepg 	= {0};
		USHORT 				nvram_offset 		= 0;
		USHORT 				cur_desc_index 		= 0;
		USHORT 				client_epg_buf_size	= 0;
		USHORT 				buf_loop			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Entry"));
		
		client_epg_buf_size = EPGE_NV_MAX_EPG_BUFFER_SIZE;

		client_buffer = CLIENT_GetDefaultEpgBuffer();

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"JavaResetEPGBuffer : Getting Offset for NV_EPG_BUFFER"));
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_EPG_BUFFER, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"JavaResetEPGBuffer : offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"JavaResetEPGBuffer :EPG buffer Size [%d]",client_epg_buf_size));
		for(buf_loop = 0; buf_loop < client_epg_buf_size; buf_loop++)
		{
			  st_epg_buffer_jepg.epg_buff = client_buffer[buf_loop];

			NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_epg_buffer_jepg._inuse_and_checksum), nvram_offset, NVRAM_BYTE);
			NVRAM_COPY ((pst_mapinfo->new_nvram_start+pst_mapinfo->new_offset)+nvram_offset, &(st_epg_buffer_jepg.epg_buff), nvram_offset, NVRAM_BYTE);
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetEPGBuffer","Exit"));
		return OK;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetNetworkInfo											*
 *																					*
 *  Description   	: Set all the elements of Network Info array of NVRAM			*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
    JavaResetNetworkInfo(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
	    STATUS					status						= ERROR;
	    USHORT                  nw_info_index               = 0;
	    USHORT			   		client_max_network_info		= 0;
       	USHORT					cur_desc_index 				= 0;
       	NVRAM_NETWORK_INFO_8	*pst_network_info			= NULL;
       	
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetNetworkInfo","Entry"));

		client_max_network_info = EPGE_NV_MAX_NETWORK_INFO;

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo "," Getting Offset for NV_NETWORK_INFO"));				
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_NETWORK_INFO, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));

		pst_network_info = APIMalloc(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_NETWORK_INFO_8));
		if ( pst_network_info != NULL )
		{
			if(nw_info_index == 0)
			{
	            pst_network_info[nw_info_index].index		= nw_info_index;
	            pst_network_info[nw_info_index].diseqc_mode	= DISEQC_MODE_A;
			}

	        for(nw_info_index = 1; nw_info_index < client_max_network_info; nw_info_index++)
	        {
	            pst_network_info[nw_info_index].index		= nw_info_index;
            	pst_network_info[nw_info_index].diseqc_mode	= DISEQC_MODE_VALUE_NONE;
	        }

			/* Reset the RAM buffer for network info */
			JavaNetworkInfoToBuffer(pst_network_info, pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

			APIFree(pst_network_info);
			status = OK;
		}
		else
		{
			 NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"JavaResetNetworkInfo : Malloc failed for size[%d]", (pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_NETWORK_INFO_8)));
			 status = ERROR;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo "," status [%d]",status));
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo","Exit"));
        return status;
    }

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetLNBSettings											*
 *																					*
 *  Description   	: Set all the elements of LNB Settings array of NVRAM			*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
    JavaResetLNBSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
    	STATUS				status			= ERROR;
        USHORT              lnb_index       = 1;
        USHORT			   	client_max_lnb	= 0;
       	USHORT				cur_desc_index	= 0;
		LNB_CONFIG_EX       lnb_config		= {0};
       	NVRAM_LNB_CONFIG_8	*pst_lnb_cofig	= NULL;
       	
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetLNBSettings","Entry"));
		
		client_max_lnb = EPGE_NV_MAX_LNB_CONFIG;

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo "," Getting Offset for NV_LNB_CONFIG"));						
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_LNB_CONFIG, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkInfo "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));


		pst_lnb_cofig = APIMalloc(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_LNB_CONFIG_8));
		if ( pst_lnb_cofig != NULL )
		{
			/*Start loop index from 1, as the 1st lnb record should not be over-written, its already stored by Coship*/
	        for(lnb_index = 1; lnb_index < client_max_lnb; lnb_index++)
	        {
			   STORAGECONFIG_GetLnbConfig(lnb_index, &lnb_config);
                pst_lnb_cofig[lnb_index].lnb.lo1               = lnb_config.lo1;
                pst_lnb_cofig[lnb_index].lnb.lo2               = lnb_config.lo2;
                pst_lnb_cofig[lnb_index].lnb.sw_point          = lnb_config.sw_point;
                pst_lnb_cofig[lnb_index].lnb.invert            = lnb_config.invert;
                pst_lnb_cofig[lnb_index].lnb.polarisation_mode = lnb_config.polarisation_mode;
	        }

			/*Add size to new_offset as the 1st lnb record should not be over-written, its already stored by Coship*/
			pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;

			/* Reset the RAM buffer for network info */
			JavaLNBConfigToBuffer(pst_lnb_cofig, pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

			APIFree(pst_lnb_cofig);
			status = OK;
		}
		else
		{
			NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"JavaResetLNBSettings : Malloc failed for size[%d]", (pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_LNB_CONFIG_8))));
			status = ERROR;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBSettings "," status [%d]",status));
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetLNBSettings","Exit"));
        return status;
    }
/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetNetworkConfig										*
 *																					*
 *  Description   	: Set all the elements of Network Config array of NVRAM			*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
    JavaResetNetworkConfig(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
    {
    	STATUS				    status			     = ERROR;
        USHORT                  network_index        = 1;
        USHORT			   	    client_max_network   = 0;
       	USHORT				    cur_desc_index	     = 0;
       	NVRAM_NETWORK_CONFIG_8  temp_network_config  = {0};
       	NVRAM_NETWORK_CONFIG_8  *pst_network_cofig   = NULL;
		NVRAM_NETWORK_CONFIG 	nv_network_config   = {0};  

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetNetworkConfig","Entry"));
		
		client_max_network = EPGE_NV_MAX_NETWORK_CONFIG;

		/* Move the new nvram buffer offset to favourites, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkConfig "," Getting Offset for NV_NETWORK_CONFIG"));								
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_NETWORK_CONFIG, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkConfig "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));

		pst_network_cofig = APIMalloc(pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_NETWORK_CONFIG_8));
		if ( pst_network_cofig != NULL )
		{
			/*Start loop index from 1, as the 1st network config record should not be over-written, its already stored by Coship*/
	        for(network_index = 1; network_index < client_max_network; network_index++)
	        {
				pst_network_cofig[network_index].tuning_data = temp_network_config.tuning_data;
				STORAGECONFIG_GetNetworkConfig(network_index, &nv_network_config);
				pst_network_cofig[network_index].network_id  = nv_network_config->network_id;
	        }

			/*Add size to new_offset as the 1st network config record should not be over-written, its already stored by Coship*/
			pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;

			/* Reset the RAM buffer for network info */
			JavaNetworkConfigToBuffer(pst_network_cofig, pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

			APIFree(pst_network_cofig);
			status = OK;
		}
		else
		{
			NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"JavaResetNetworkConfig : Malloc failed for size[%d]", (pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements * sizeof(NVRAM_NETWORK_CONFIG_8))));
			status = ERROR;
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetNetworkConfig "," status [%d]",status));
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetNetworkConfig","Exit"));
        return status;
    }

/* Set the preference language for the given component */
static STATUS
	JavaSetPreferenceLanguage(LANG_TYPE langType, LANG_PREF pref, ISO639* lang)
	{
		STATUS	status = ERROR;
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage","Entry"));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage "," langType [%d] pref [%d]",langType,pref));
		if((pref >= PREF1_LANG) && (pref <= PREF3_LANG) && (lang != NULL))
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage ","language[%c%c%c]",lang->lang[0],lang->lang[1],lang->lang[2]));
			switch (langType)
			{
				case LANG_TYPE_AUDIO:
					status = APISetAudioPreferenceLanguage(pref, lang);
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage "," APISetAudioPreferenceLanguage status[%d]",status));
					break;

				case LANG_TYPE_SUBTITLE:
					status = APISetSubtitlePreferenceLanguage(pref, lang);
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage "," APISetSubtitlePreferenceLanguage status[%d]",status));					
					break;

				default:
					NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage","Invalid Language Type"));
					break;
			}
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," JavaSetPreferenceLanguage "," status = %d",status));
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaSetPreferenceLanguage","Exit"));
		return status;
	}


/*	Reset the general settings from client specific default values in Core NVRAM on new version */
static void
	JavaResetGeneralSettingsInCore()
	{
		STATUS				status									=	OK;
		ISO639				lang_pref[MAX_AUDIO_PREF_LANG]			=	{{{0}}};
		ISO639				sub_lang_pref[MAX_SUBTITLE_PREF_LANG]     =	{{{0}}};
		ISO639				lang_ca								=	{0};
		BYTE				min_level								=	0;
		BYTE				max_level								=	0;
		BOOLEAN 			balance 								=	FALSE;
		BYTE				volume									=	0;
		TV_ASPECT_RATIOS	aspect_ratio;
		DEF_LINE_STD		line_standard							=	(DEF_LINE_STD)0;
		VIDEO_STANDARDS		video_standard_type;
		UBYTE				ch										=	0;
		CHANNEL_MODE		mode;
		BOOLEAN				subtitle_supported 						=	FALSE;
        VIDEO_STOP_MODES 	video_stop_mode;
		UBYTE				ir_unit_protocol  						= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore","Entry"));
		
		/*Set the Default CA language*/
		CLIENT_getDefaultCALanguage(&lang_ca);

		APICaLanguageSetCurrent((CA_ISO639*)lang_ca);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore "," APICaLanguageSetCurrent language [%c%c%c]",lang_ca->lang[0],lang_ca->lang[1],lang_ca->lang[2]));
		
		/* Set the default audio and subtitle box language */
		CLIENT_getDefaultAudioPrefLang((ISO639*)&lang_pref);		
		JavaSetPreferenceLanguage(LANG_TYPE_AUDIO, PREF1_LANG, lang_pref[0]);
		JavaSetPreferenceLanguage(LANG_TYPE_AUDIO, PREF2_LANG, lang_pref[1]);
		JavaSetPreferenceLanguage(LANG_TYPE_AUDIO, PREF3_LANG, lang_pref[2]);
		

		CLIENT_getDefaultSubtitlePrefLang((ISO639*)&sub_lang_pref);

		JavaSetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF1_LANG, sub_lang_pref[0]);
		JavaSetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF2_LANG, sub_lang_pref[1]);
		JavaSetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF3_LANG, sub_lang_pref[2]);
		

		/* Set the default TV Aspect ratio */
		aspect_ratio = CLIENT_DefaultAspectRatio();

		status = APISetDisplayType(aspect_ratio);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISetDisplayType aspect_ratio [%d] status[%d]",aspect_ratio,status));			
		

		/* Set the default volume with core by getting max & min volume levels */
		status = APIEnquireAudioLimits(&min_level,&max_level,&balance);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APIEnquireAudioLimits min_level [%d] max_level [%d] balance [%d]",min_level,max_level,balance));
		
        /* Set the composite video output to default */
		ch	 = CLIENT_DefaultUHFChannel ();
		mode = CLIENT_DefaultUHFBandPlan ();
		APISetCompositeVideoOutput(mode, ch);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISetCompositeVideoOutput mode [%d] chanenl [%d]",mode,ch));
		
		if(status == OK)
		{
			/* Calculating exact volume w.r.t. min & max volume by volume_level
			   as CLIENT_DEFAULT_VOLUME_LEVEL is varied between 0-100 */
			volume = min_level + ((max_level - min_level)*(CLIENT_DefaultPercentageVolLevel())/100);

			/* Setting default volume when box boots up for first time */
			status = APISetDefaultVolume (volume,volume);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore "," APISetCompositeVideoOutput LeftVolume [%d] RightVolume [%d] status [%d]",volume,volume,status));			
		}

		line_standard = CLIENT_DefaultLineStd();

		video_standard_type = CLIENT_DefaultVideoStandardType();

        if (line_standard == dls_625_line)
        {
			APISet625LineCompStd(video_standard_type);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISet625LineCompStd video_standard_type [%d]",video_standard_type));
        }
		else
		{
			APISet525LineCompStd(video_standard_type);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISet525LineCompStd video_standard_type [%d]",video_standard_type));			
		}

		video_stop_mode = CLIENT_GetVideoStopMode();

		#if API==31
			APISetFreezeFrameMode(video_stop_mode);
		#else
			APISetDefaultFreezeFrameMode(video_stop_mode);
		#endif
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISetDefaultFreezeFrameMode video_stop_mode [%d]",video_stop_mode));			
		
		/* Set the default Active IR Unit Protocol from client file */
		ir_unit_protocol = CLIENT_GetDefaultIRUnitProtocol();
		status = APISetActiveIRUnit(ir_unit_protocol);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore ","APISetActiveIRUnit ir_unit_protocol [%d] status [%d]",ir_unit_protocol,status));
		
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetGeneralSettingsInCore","Exit"));
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetGeneralSettings										*
 *																					*
 *  Description   	: Reset general settings structure 								*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static STATUS
	JavaResetGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo )
	{
		NVRAM_GENERAL_SETTINGS_8  	st_general_jepg		= {0};
		USHORT						desc_index			= 0;
		UBYTE						PPV_password_on	    = 0;
		UBYTE						entry_point_index	= COSHIP_STARTUP_ENTRY_POINT_INDEX;
		STATUS						status				= ERROR;
		ISO639						def_lang			= {{0}};
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetGeneralSettings","Entry"));
		
		/* Move the nvram buffer offset to General Settings, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," Getting Offset for NV_GENERAL_SETTINGS"));		
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS, pst_mapinfo->cur_nvdesc, &desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGGeneralSettings "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,desc_index));
		
		/* Copying all the data from old NVRAM Map to new nvram Map */
		/* The retrieved tuning data is stored in the 1st editable entry point index in NVRAM, which is 16, so this index
		   should be set as the start up entry point index, if the matching frequency is not found from the hard-coded list.*/

		status = JavaGetStartupEntryPointIndex(&entry_point_index);

		st_general_jepg.startup_entry_point_index 	= entry_point_index;
		st_general_jepg.local_time_offset          	= CLIENT_DefaultLocalTimeOffsetMins ();
		st_general_jepg.banner_timeout 				= CLIENT_DefaultBannerTimeoutSecs ();
		st_general_jepg.booked_program_alert_time  	= CLIENT_DefaultBookedProgramAlertTime ();
              status = CLIENT_getDefaultBoxLang (&def_lang);
              if (status == OK)
              {
		    memcpy((void*)&st_general_jepg.box_language, (void*)&def_lang, sizeof(ISO639));
               }
		st_general_jepg.auto_tune_option			= CLIENT_DefaultAutoTuneOption ();
		st_general_jepg.no_subtitles_on_same_audio	= CLIENT_DefaultNoSubtitlesOnSameAudioOption ();
		st_general_jepg.urgent_mail_on			  	= CLIENT_DefaultUrgentMailOn ();
		st_general_jepg.region_id				  	= CLIENT_DefaultRegionId ();
		st_general_jepg.broadcaster_network_id		= CLIENT_GetPrimaryBroadcasterNetworkId();
              CLIENT_getPPVPasswordStatus(&st_general_jepg.PPV_password_on);
		st_general_jepg.num_of_lnb_config			= EPGE_NV_MAX_LNB_CONFIG;
		st_general_jepg.active_ir_unit				= CLIENT_GetDefaultIRUnitProtocol();
		st_general_jepg.remote_tv_enabled			= (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();

		/* The remaining general setting are filled with zeros, since the general structure is initialized to zero */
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

		/* Put the mapped structure into the new nvram buffer */","
		JavaGenStructureToBuffer(&st_general_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

		JavaResetGeneralSettingsInCore();
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetGeneralSettings","Exit"));
		
		return OK;
	}

/************************************************************************************
 *																					*
 *  Function Name 	: JavaResetEntryPoints											*
 *																					*
 *  Description   	: Reset JEPG Entry Points		 								*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
static
	STATUS JavaResetEntryPoints(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		NVRAM_ENTRY_POINT_8		st_entry_pt_jepg 	   = {0};
		NVRAM_ENTRY_POINT		def_entry_pt	 	          = {{0}};
		UBYTE					entrypt_loop;
		UBYTE					num_of_entrypoints;
		USHORT					cur_desc_index 		   = 0;
		USHORT					default_entry_point_index = 0;
		ULONG 					fRequ 				   = 0;
		ULONG 					sRate 				   = 0;
		STATUS					status 		   		   = ERROR;
		NVRAM_NETWORK_CONFIG	nw_config_jepg 		   = {0};
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetEntryPoints","Entry"));
		/* Move the nvram buffer offset to Entry Points, as we are going to map it now*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," Getting Offset for NV_ENTRY_POINT"));		
		pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_ENTRY_POINT, pst_mapinfo->cur_nvdesc, &cur_desc_index );
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," offset [%d] descriptor index [%d]",pst_mapinfo->new_offset,cur_desc_index));
		
		num_of_entrypoints = pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements;
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," Max Number of Entry Points in JEPG [%d]",pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements));				
		
		/* The retrieved tuning data is stored in the 1st editable entry point index in NVRAM, which is 16, so this index
	    should be set as the start up entry point index.*/
		default_entry_point_index = COSHIP_STARTUP_ENTRY_POINT_INDEX;
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," default_entry_point_index [%d]",default_entry_point_index));				

		status = NVRAM_GetNetworkConfig(&nw_config_jepg, 0);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," NVRAM_GetNetworkConfig status[%d]",status));				
		
		for( entrypt_loop = 0; entrypt_loop < num_of_entrypoints ; entrypt_loop++)
		{
			/*Store the Coship data in default entry point index*/
			if((entrypt_loop == default_entry_point_index) && (status == OK))
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," Mapping Default Entry point index"));				
				st_entry_pt_jepg.tuning_data = nw_config_jepg.tuning_data;

				/*Frequency is not in client.h format, convert it*/
				JavaConvertDeliveryDesc(nw_config_jepg.tuning_data.network.satellite.frequency, &fRequ, HEX_CONVERT_LEN, 0);
				st_entry_pt_jepg.tuning_data.network.satellite.frequency = fRequ;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPointsm "," frequency = %ld", st_entry_pt_jepg.tuning_data.network.satellite.frequency));

				/*Symbol rate is not in client.h format, convert it*/
				JavaConvertDeliveryDesc(nw_config_jepg.tuning_data.network.satellite.symbol_rate, &sRate, HEX_CONVERT_LEN, 1);
				st_entry_pt_jepg.tuning_data.network.satellite.symbol_rate = sRate;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetEntryPoints "," symbol_rate = %ld", st_entry_pt_jepg.tuning_data.network.satellite.symbol_rate));
			}
			else
			{				
				STORAGECONFIG_GetDefTuningParams(entrypt_loop, &def_entry_pt);
				st_entry_pt_jepg.tuning_data = def_entry_pt.tuning_data;				
			}
			APIStrnCpy((UBYTE*)st_entry_pt_jepg.satellite_name, (const UBYTE*)def_entry_pt.satellite_name, EPGE_NV_MAX_SATELLITE_NAME);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapCEPGEntryPoints "," EntryPt: index[%d] name[%s] fr[0x%x],sr=[0x%x],orb= [0x%x], Mod= [0x%x],FECin[0x%x],W/E Flag=[0x%x],Polar=[0x%x]", 
							entrypt_loop, 
							st_entry_pt_jepg.satellite_name,
							st_entry_pt_jepg.tuning_data.network.satellite.frequency,
							st_entry_pt_jepg.tuning_data.network.satellite.symbol_rate,
							st_entry_pt_jepg.tuning_data.network.satellite.orbital_position,
							st_entry_pt_jepg.tuning_data.network.satellite.modulation,
							st_entry_pt_jepg.tuning_data.network.satellite.FEC_inner,
							st_entry_pt_jepg.tuning_data.network.satellite.west_east_flag,
							st_entry_pt_jepg.tuning_data.network.satellite.polarisation));

			JavaEntryPointStructureToBuffer(&st_entry_pt_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

			pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;
		}

		return OK;
	}

/************************Function Definitions Internal to Appengine************************/
static void
	JavaResetLNBConfigParamsToDefault()
	{
		NVRAM_NETWORK_INFO		nv_network_info		 = {0};
		NVRAM_NETWORK_CONFIG	nv_network_config	 = {0};
		NVRAM_NETWORK_INFO       def_nv_network_info  = {0};
		NVRAM_LNB_CONFIG		nv_lnb_config		 = {0};
		CLIENT_NETWORK_INFO		data 				 = {{0}} ;
		CLIENT_NETWORK_CONFIG	default_nw_config 	 = {{0}} ;
		DISEQC_MODE				diseqc_mode			 = DISEQC_MODE_A;
		LNB_CONFIG				lnb_config			 = {0};
		UBYTE					dd_tag				 = 0;
		USHORT					nvram_index			 = 0;
		STATUS					status				 = ERROR;
		LNB_CONFIG_EX			lnb_config_extended  = {0};
		
		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault","Entry"));
		/* Check if its a satellite box, then perform the default LNB config */
		dd_tag  = (UBYTE) CLIENT_EntryPointType();

		if (dd_tag == SATELLITE_DELIVERY_TAG)
		{
			if(nvram_index == 0)
			{
				NVRAM_GetNetworkConfig(&nv_network_config, nvram_index);
				NVRAM_GetLNBConfig(&nv_lnb_config, nvram_index);
				STORAGECONFIG_GetNetworkInfo (nvram_index, &def_nv_network_info);

				lnb_config_extended.lo1 = nv_lnb_config.lnb.lo1;
				lnb_config_extended.lo2 = nv_lnb_config.lnb.lo2;
				lnb_config_extended.sw_point = nv_lnb_config.lnb.sw_point;
				lnb_config_extended.invert = nv_lnb_config.lnb.invert;
				lnb_config_extended.polarisation_mode = nv_lnb_config.lnb.polarisation_mode;

				lnb_config_extended.orbital_position = nv_network_config.tuning_data.network.satellite.orbital_position;
				lnb_config_extended.west_east_flag = nv_network_config.tuning_data.network.satellite.west_east_flag;
				lnb_config_extended.diseqc_port_mapped = def_nv_network_info->diseqc_mode;
				
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  			   lo1 [%d]",lnb_config_extended.lo1));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  			   lo2 [%d]",lnb_config_extended.lo2));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  		  sw_point [%d]",lnb_config_extended.sw_point));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  			invert [%d]",lnb_config_extended.invert));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended   polarisation_mode [%d]",lnb_config_extended.polarisation_mode));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended    orbital_position [%d]",lnb_config_extended.orbital_position));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  	west_east_flag [%d]",lnb_config_extended.west_east_flag));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","lnb_config_extended  diseqc_port_mapped [%d]",lnb_config_extended.diseqc_port_mapped));
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault ","nvram_index [%d]",nvram_index));				
				status = APISetConfigLNBEx(nvram_index, lnb_config_extended);
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault "," APISetConfigLNBEx status [%d]",status));
			}

		}
		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaResetLNBConfigParamsToDefault","Exit"));
	}

/************************************************************************************
 *																					*
 *  Function Name 	: NONJEPGNVMAPPER_DoMapping										*
 *																					*
 *  Description   	: Does the nvram mapping from cepg to jepg						*
 *																					*
 *  Parameters    	: NVRAM_MAPPER_INFO	 - mapper details							*
 *																					*
 *  Returns       	: Status as OK or ERROR											*
 *																					*
 ************************************************************************************/
 STATUS
	NONJEPGNVMAPPER_DoMapping (_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
	{
		STATUS		status = ERROR;
		ULONG 		new_nvram_size;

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
				/*Get the old nvram data and write it into new nvram*/
				memcpy((void*)(pst_mapinfo->new_nvram_start), (void*)(pst_mapinfo->old_nvram_start), new_nvram_size);

				/* Reset the settings which are not used. These reset function are not need if reset mask is set in mapper descriptor  */

				status = JavaResetUser(pst_mapinfo);
				status |= JavaResetActiveUser(pst_mapinfo);
				status |= JavaResetEPGBuffer(pst_mapinfo);
				status |= JavaResetNetworkInfo(pst_mapinfo);
				status |= JavaResetEntryPoints(pst_mapinfo);
				status |= JavaResetGeneralSettings(pst_mapinfo);
				status |= JavaResetLNBSettings(pst_mapinfo);
				status |= JavaResetNetworkConfig(pst_mapinfo);
				if(status == OK)
				{
					JavaResetLNBConfigParamsToDefault();
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_DoMapping "," status[%d]", status));
				}
			}
			else
			{
				NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NONJEPGNVMAPPER_DoMapping","Failed memory allocation for sixe [%d]",new_nvram_size));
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
 *  Function Name 	: NONJEPGNVMAPPER_ConfirmNONJEPG								*
 *																					*
 *  Description   	: Confirms whether the box contains cepg or not					*
 *																					*
 *  Parameters    	: NVRAM_VERSION - Contains the Nvram Version details			*
 *																					*
 *  Returns       	: TRUE if the box contains cepg else FALSE						*
 *																					*
 ************************************************************************************/
BOOLEAN NONJEPGNVMAPPER_ConfirmNONJEPG (_in_out_ NVRAM_VERSION* pst_nv_version)
{
	STATUS				status 			= ERROR;

	BOOLEAN 			is_cepg 		= FALSE;

	NVRAM_LAST_TUNED_CHANNEL nvram_data	= {0};

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG","Entry"));

	if ( pst_nv_version != NULL )
	{
		status = NVRAM_GetLastTunedChannel(&nvram_data);
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," NVRAM_GetLastTunedChannel status [%d]",status));
		if(status == OK)
		{
			pst_nv_version->setup_done = TRUE;
			is_cepg = TRUE;
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," !!!!!!!!!!!!!!!!TRUE!!!!!!!!!!!!!!!!!!!")); 
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG "," !!!!!!!!!!!!!!!FALSE!!!!!!!!!!")); 
		}
	}

	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NONJEPGNVMAPPER_ConfirmNONJEPG","Exit"));

	return is_cepg;
}
#endif /*FEATURE_EPGE_NONJEPG_NVRAM_MAPPER*/

