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
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  Application/NVRAMMAPPER 							  *
*  File Name		   :  NvramMapper.c 									  *
*  Author			   :  Sujal Nalawade									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with Application NVRAM			  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.2  $$Author:   raghug  $$Date:   Jul 06 2007 17:09:34  $  *
*																			  *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_EPGE_NVRAM_MAPPER

/* System includes */
#include <string.h>
#include <stdio.h>

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_ffs.h"
#include "apinvram.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "memcfg.h"
#include "locator.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvrammapper.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "storage_config.h"
#include "storage_debug.h"

/*************************************************************EXTERNS**************************************************/

extern NVRAM_ITEM_DESCR f_nvram_description[];

#ifdef FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER
extern STATUS
	LEGACYJNVMAPPER_DoMapping(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo );
#endif /* FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER */

/*****************************************************STATIC GLOBAL VARIABLE DECLARATION********************************************/

/* should be flled by mapper array got from client on mapperinit*/
static MAPPER *f_mapper = NULL;

static NVRAM_MAPPER_INFO 	f_cmi	= { 0 }; /* f_cmi => current mapper info */

/********************************************STATIC FUNCTIONS DECALARATION**************************************************/

#ifdef EPGE_DEBUG_NVRAM
static
	void PrintBufferData( UBYTE *pstDump, USHORT size);
#endif /*EPGE_DEBUG_NVRAM*/

static STATUS EnhancedFavouriteMapper(_in_ NVRAM_MAPPER_INFO *pst_mapinfo);

static USHORT GetUserMaxNumOfFavServices(_in_ NVRAM_ITEM_DESCR *nv_desc_array);

static
	STATUS ReadEPGEAreaNVRAM (_out_ const void *data, _in_ USHORT offset, _in_ USHORT size);

static
	STATUS DoNvramMapping(_in_ USHORT mapper_index);

static
	STATUS DoNvramMappingForJavaEPG(void);

static
	STATUS DoNvramMappingForLegacyJavaEPG(_in_out_ NVRAM_MAPPER_INFO *mapinf0);

static
	STATUS UpdateNvram(void);

static
	STATUS ChangeInStructureArraySize( void );

static
	STATUS ChangeInStructureSize(void);

static
	STATUS DoNvramMappingForNonJEPG( NVRAM_MAPPER_INFO *mapinfo );

static
	USHORT GetNumOfElementsInDescriptor(_in_ NVRAM_ITEM_DESCR *prev_nvram_descriptor);

static
	USHORT GetPreviousArraySize(NVRAM_ITEM_DESCR *nv_desc);

static
	STATUS ChangeInStructureOrganisation(_in_out_  NVRAM_MAPPER_INFO *mapinf0);
static
	STATUS GetMapperStartIndex(_out_ UBYTE *mapper_index, _in_ USHORT elements_in_mapper_array, _in_ NVRAM_VERSION* version);

static
	void InitializeMapperInfoForIndex(_in_ USHORT mapper_index);

static
	void SkipMapper(_in_ UBYTE start_map_index, _out_ BOOLEAN *skip_mapper);

static
	BOOLEAN ConfirmNONJEPG ( _in_ NVRAM_VERSION *nv_version );

static
	STATUS MapAndUpdateNVRAM(_in_ UBYTE start_map_index) ;

static
	void MapperTerm( void );

static
	STATUS MapperInit( _in_ NVRAM_VERSION* nv_version, _out_ UBYTE *start_mapper_index);

static
	STATUS ValidateMapperCfg( _in_ UBYTE start_mapper_index, _in_ UBYTE max_mappers, _in_ MAPPER *mapper);

static
	void UpdateClientNvramResetItems( _out_ NVRAM_RESET_SETTINGS *cum_rstlist, _in_ NVRAM_RESET_SETTINGS *client_rstlist);

static
	STATUS InitialiseDefaultValue(void);

static
	STATUS GetStructureInitInfo( _in_	USHORT item_id, _out_ MAPPER_STRUCT_INIT_INFO **struct_init_info );

static
	STATUS SetStructureInitInfo(_in_ USHORT item_id,_in_ MAPPER_STRUCT_INIT_INFO	*struct_init_info);

static
	STATUS InitialiseStructureInitInfo(void);

static
	STATUS NewStructureAppend(void);

static
	STATUS UnusedStructureAppend(void);

static
	STATUS UpdateCheckSum (void);

static
	BOOLEAN CheckSumValidation(_in_ NVRAM_MAPPER_INFO *mapper_info);

static
	void UpdateChecksumforNewElements(_in_ NVRAM_MAPPER_INFO *mapper_info, _in_ USHORT old_array_size);

static
	BOOLEAN IsSingleChecksumForAllElements(_in_ USHORT	item_id);

static
	void WriteChecksumInBuffer(_in_out_ void *data, _in_ USHORT len);

static void RefreshEntryPointItemList(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **refresh_list,
    _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *inseart_list);

static void InsertNewEntryPoints(_in_out_ UBYTE *new_entry_point_start,
    _in_ NVRAM_ITEM_DESCR *cur_itemid_desc, _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *inseart_list);

static void SortEntryPointItems(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **item_list);

static BOOLEAN IsIndexAlreadyInList(_in_ USHORT index_value,
    _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *item_list);

static void UpdateEntryPointItemList(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **update_list,
    _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *entry_point_list);

static STATUS RefreshStartupEntryPointIndex(void);

/*static
	STATUS SortMapperArrayForNvramId(void);*/


/********************************************Functions Internal To AppEngine *****************************************************/

/****************************************************************************************************************************
 *																			 											       *
 *  Function Name : NVRAMMAPPER_StartProcess																					*
 *																															*
 *  Description   : Function used to initialize the mapping parameters and	  																*
 *					start the	mapping process																					*
 * Parameters	  :
 *				1>  NVRAM_VERSION* nv_version : Current Box NVRAM version													*
 *				2>  check_for_non_jepg  :  If not able to read the nvram version, check whether it has know non-jepg 		*																								*
 *	  																														*
 *  Returns       : On status OK, NVRAM is updated with the mapper version 										  			*
 *					On status ERROR, NVRAM is not touched at all															*
 *																			  												*
 ****************************************************************************************************************************/

STATUS
	NVRAMMAPPER_StartProcess(_in_ NVRAM_VERSION* nv_version, _in_ UBYTE check_for_non_jepg)
	{
		STATUS			status				= ERROR;
		UBYTE			start_map_index		= 0;
		BOOLEAN 		skip_mapper			= FALSE;
		UBYTE			reset_type			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess()","Entry"));

		if ( nv_version != NULL )
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," format_version[%d] update_version[%d] setup_done[%d] check_for_non_jepg[%d]",
						nv_version->format_version,
						nv_version->update_version,
						nv_version->setup_done,
						check_for_non_jepg));

			/* get the mapper details from client and initialize */
			status = MapperInit( nv_version, &start_map_index);

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," <Before Mapping> cur_fv=[%d] cur_up=[%d] start_map_index=[%d] max_mappers=[%d] status=[%d]",
						f_cmi.new_nvram_version.format_version,
						f_cmi.new_nvram_version.update_version,
						start_map_index,
						f_cmi.max_mappers,
						status));

			if(status == OK )
			{
				if((check_for_non_jepg == TRUE) && (ConfirmNONJEPG(nv_version) == FALSE))
					{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," NVRAM may be new/cleared/corrupted  "));
					status = ERROR;
					}
				else
				{
					/* check with the map event, whether to skip mapper or not */
					SkipMapper(start_map_index, &skip_mapper);

					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," skip_mapper=[%d] max_mappers=[%d] start_map_index=[%d]",
								skip_mapper,
								f_cmi.max_mappers,
								start_map_index));

					if(skip_mapper == FALSE) /* if skip mapper is false, then run the actual mapper*/
					{
						status = MapAndUpdateNVRAM(start_map_index);
					}

					if (status == OK )
					{
						nv_version->format_version = f_cmi.new_nvram_version.format_version;
						nv_version->update_version = f_cmi.new_nvram_version.update_version;

						NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," <After Mapping> format_version=[%d] update_version=[%d]",
									nv_version->format_version,
									nv_version->update_version));

							if ( (nv_version->update_version == CLIENT_GetNvramUpdateParamsVersion())
									&& (nv_version->format_version == EPGE_NVRAM_VERSION))
							{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," Update the client reset items"));
							STORAGE_API_ResetSettings(f_cmi.client_reset_items);

							/* if the specified cummulative mapper reset item array doesnt have NV_ALL_ITEM,
							 * then we need to update the nvram version here
							 */
							reset_type = NvReset_FindNvramResetType(f_cmi.client_reset_items);
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," reset_type=[%d]", reset_type));
							if ((reset_type != NV_ALL_USER_SETTINGS) && (reset_type != NV_ALL_ITEM))
							{
								NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," Update nvram version"));
								NVRAM_PutVersion (nv_version);
							}
								#ifdef EPGE_DEBUG_NVRAM
								{
									USHORT current_nvram_size = 0;
									NVRAM_InitaliseAndGetLength (&current_nvram_size);
								NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," current_nvram_size=[%d]", current_nvram_size));
									NVRAM_DoNVRAMDump(current_nvram_size);
								}
								#endif /* EPGE_DEBUG_NVRAM */
							}
							else
							{
								status = ERROR;
								NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess"," Not mapped to client nvram version-status=[%d]", status));
							}
						}
					}
				}
			MapperTerm();
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess()","ERROR: nv_version is NULL"));
		}

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess status=[%d]", status ));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAMMAPPER_StartProcess()","Exit"));
		return status;
	}

/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : NVRAMMAPPER_GetNvramTotalSize																							  *
 *																															  *
 *  Description   : Get the total nvram size needed for the given descriptor		  														  *
 *																															  *
 *  Parameters    : NVRAM_ITEM_DESCR *nvram_descriptor																			  *
 *																															  *
 *  Returns       : total size of nvram										 														  *
 *																			 												  *
 *****************************************************************************************************************************/
ULONG
	NVRAMMAPPER_GetNvramTotalSize(_in_ NVRAM_ITEM_DESCR *nvram_descriptor)
	{
		USHORT		nvram_index					= 0;
		ULONG		size						= 0;
		USHORT		item_ids_in_nvram			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize()","Entry"));

		if (NULL != nvram_descriptor)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize","id=[%d] size=[%d] num_eleemnts=[%d]",
						nvram_descriptor->id,
						nvram_descriptor->size,
						nvram_descriptor->num_elements));

		/*Calculate the required size according to the old NVRAM Descriptor*/
		item_ids_in_nvram = GetNumOfElementsInDescriptor(nvram_descriptor);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize"," item_ids_in_nvram=[%d]", item_ids_in_nvram));

		for(nvram_index = 0; nvram_index < item_ids_in_nvram; nvram_index++)
		{
			size += ((ULONG) nvram_descriptor[nvram_index].size * (ULONG) nvram_descriptor[nvram_index].num_elements);
		}

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize"," size=[%d]", size));
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize()","ERROR: nvram_descriptor is NULL"));
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetNvramTotalSize()","Exit"));
		return size;
	}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : NVRAMMAPPER_CopyOldNvramDataToLocalCache																				*
 *																															*
 *  Description   : Gets old nvram size and allocates local cache memory for the same					   									*
 *																			   												*								   													*
 *  Returns       : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

STATUS
	NVRAMMAPPER_CopyOldNvramDataToLocalCache(void)
	{
		STATUS 				status					= ERROR;
		ULONG				old_nvram_size			= 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache()","Entry"));

		old_nvram_size  = NVRAM_GetOldEPGEAreaNVRAMSize();
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache"," old_nvram_size=[%d]", old_nvram_size));
		if(old_nvram_size != 0)
		{
			/* It will be already allocated, if the old nvram size greater than the current,
			 * hence make a check before allocation.
			 */
			if ( f_cmi.old_nvram_start == NULL )
			{
				f_cmi.old_nvram_start = (UBYTE *)APIMalloc((size_t)old_nvram_size); /* need to free this memory */

				if (f_cmi.old_nvram_start != NULL)
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache"," Malloc succes for size=[%d] address=[0x%x]", old_nvram_size, f_cmi.old_nvram_start));

					status = ReadEPGEAreaNVRAM(f_cmi.old_nvram_start, (USHORT)0, (USHORT)old_nvram_size);
				}
				else
				{
					NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NVRAMMAPPER_CopyOldNvramDataToLocalCache() Malloc failed for size=[%d]", old_nvram_size,""));
				}
			}
			else
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache"," Memory allocated already, because the old nvram size is greater than the current"));
				status = OK;
			}

		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache"," status=[%d]", status));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAMMAPPER_CopyOldNvramDataToLocalCache()","Exit"));

		return status;
	}

ULONG
	NVRAMMAPPER_GetMapOffsetForItemId(_in_ NVRAM_ITEM_ID item_id, _in_ NVRAM_ITEM_DESCR *nvram_descriptor, _in_out_ USHORT *nvram_index)
	{

		USHORT size = 0;
		USHORT length = 0;

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAMMAPPER_GetMapOffsetForItemId() ","Entry"));

		if( (nvram_index != NULL) && (nvram_descriptor != NULL) )
		{
			*nvram_index = 0;
			length = GetNumOfElementsInDescriptor(nvram_descriptor);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetMapOffsetForItemId"," length=[%d]", length));

			while((item_id != nvram_descriptor[*nvram_index].id) && (*nvram_index < length) )
			{
				size += (nvram_descriptor[*nvram_index].size * nvram_descriptor[*nvram_index].num_elements);
				(*nvram_index)++;
			}
			NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAMMAPPER_GetMapOffsetForItemId() size=[%d] nvram_index=[%d]", size, *nvram_index,"Exit"));
		}
		else
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetMapOffsetForItemId"," nvram_index=[0x%x] OR nvram_descriptor=[0x%x] is NULL",
						nvram_index,
						nvram_descriptor));
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAMMAPPER_GetMapOffsetForItemId() ","Exit"));
		return size;
	}

STATUS NVRAMMAPPER_GetDescriptorByItemID(_in_ NVRAM_ITEM_ID item_id,
        _in_ NVRAM_ITEM_DESCR *nvram_descriptor_array, _out_ NVRAM_ITEM_DESCR **nvram_descriptor)
{
	STATUS status 		= ERROR;
	USHORT nvram_index 	= 0;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAMMAPPER_GetDescriptorByItemID() ","Entry"));

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetDescriptorByItemID"," item_id=[%d]", item_id));

	if ( (nvram_descriptor_array != NULL) && (nvram_descriptor != NULL ))
	{
		while(NV_LAST_ITEM_ID != nvram_descriptor_array[nvram_index].id)
		{
			if (item_id == nvram_descriptor_array[nvram_index].id)
			{
				*nvram_descriptor = (NVRAM_ITEM_DESCR *)(nvram_descriptor_array + nvram_index);
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetDescriptorByItemID"," Found Descriptor on index=[%d]", nvram_index));
				status = OK;
				break;
			}
			nvram_index++;
		}
	}
	else
	{
		NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAMMAPPER_GetDescriptorByItemID()","nvram_descriptor_array=[0x%x] OR nvram_descriptor=[0x%x] is NULL",
				nvram_descriptor_array,
				nvram_descriptor));
	}

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_GetDescriptorByItemID"," status=[%d]", status));

	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAMMAPPER_GetDescriptorByItemID() ","Exit"));

	return status;

}

/***********************************************STATIC FUNCTIONS DEFINITION******************************************************/

/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : MapperInit																			  *
 *																															  *
 *  Description   : Intialize the mapper info, if mapper available,return the start mapper index.  							  *
 *  Parameters    : 																			  *
 *				1>  nv_version.																			  					  *
 *				2>  start_map_index : Start point of the mapper 															  *																															  *
 *  Returns       : OK on mapper available else ERROR.											 														  *
 *																			 												  *
 *****************************************************************************************************************************/

static STATUS MapperInit( _in_ NVRAM_VERSION* nv_version, _out_ UBYTE *start_mapper_index)
{
    STATUS          status              = ERROR;
    MAPPER          *mapper             = NULL;
    STORAGE_NVRAM_MAPPER_INFO mapper_info = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperInit","  format_version=[%d] update_version=[%d] setup_done=[%d]",
                nv_version->format_version,
                nv_version->update_version,
                nv_version->setup_done ));

    if((start_mapper_index != NULL) && ( nv_version != NULL))
    {
        CLIENT_GetNVRAMMapperDetails(&mapper_info.max_mappers, (void**)&mapper_info.mapper_info);
        f_cmi.max_mappers = mapper_info.max_mappers;
        mapper = mapper_info.mapper_info;

        if(mapper != NULL)
        {
            f_mapper = mapper;

            status = GetMapperStartIndex(start_mapper_index, f_cmi.max_mappers, nv_version);
            if ( status == OK )
            {
                status = ValidateMapperCfg(*start_mapper_index, f_cmi.max_mappers, mapper);
                if ( status == OK )
                {
                    f_cmi.mapper = &f_mapper[*start_mapper_index];
                    /* update the current version which is to be mapped, for non-jepg still current version will be 0's */
                    f_cmi.new_nvram_version = *nv_version;
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperInit","  start_mapper_index=[%d]", *start_mapper_index));
                }
            }
        }
        else
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperInit"," mapper is NULL"));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"MapperInit()"," start_mapper_index=[0x%x] OR nv_version=[0x%x] is NULL", start_mapper_index, nv_version));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperInit"," status=[%d]", status));
    return status;
}
/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : ValidateMapperCfg																			  				*
 *																															*
 *  Description   : Validate the mapper configuration.										  							  				*
 *  Parameters   : 																			 									*
 *				1>  start_mapper_index : Start point of the mapper.																	*
 *				2>  max_mappers : Total number of mapper present																	*
 *				3>  mapper																									*
 *  Returns       : OK on correct configuration else ERROR.											 									*
 *																			 												  *
 *****************************************************************************************************************************/

static
	STATUS ValidateMapperCfg( _in_ UBYTE start_mapper_index, _in_ UBYTE max_mappers, _in_ MAPPER *mapper)
	{
		STATUS	status 					= ERROR;
		USHORT	local_index 			= 0;
		UBYTE	client_format_version	= 0;
		UBYTE	client_update_version	= 0;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ValidateMapperCfg"," start_mapper_index=[%d] max_mappers=[%d]", start_mapper_index, max_mappers));

		client_format_version = EPGE_NVRAM_VERSION;
		client_update_version = CLIENT_GetNvramUpdateParamsVersion();

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ValidateMapperCfg"," client_format_version=[%d] client_update_version=[%d]", client_format_version, client_update_version));

		for(local_index = start_mapper_index; local_index < max_mappers; local_index++)
		{
			if( (client_format_version == mapper[local_index].nvram_to_format_version) \
					&& (client_update_version == mapper[local_index].nvram_to_update_version))
			{
				status = OK;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ValidateMapperCfg"," The Mapper configuration is valid "));
				break;
			}
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ValidateMapperCfg"," status=[%d]", status));
		return status;
	}

/********************************************************************************************************************************
 *																																 *
 *  Function Name 	: MapAndUpdateNVRAM																									 *
 *																																 *
 *  Description   	: It runs the mapper one bye one and on success updates the NVRAM											 *
 *																																 *
 *  Parameters    	: UBYTE start_map_index																								 *
 *																																 *
 *  Returns       	: Status as OK or ERROR																							 *
 *																																 *
 *********************************************************************************************************************************/
static STATUS MapAndUpdateNVRAM(_in_ UBYTE start_map_index)
{
    STATUS  status = ERROR;
    UBYTE   local_index = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," start_map_index=[%d]", start_map_index));

    /*Get Size of old Nvram and Allocate local cache memory for the same*/
    status = NVRAMMAPPER_CopyOldNvramDataToLocalCache();
    if(status == OK)
    {
        /* Initialise the struct initialise parameter */
        status = InitialiseStructureInitInfo();
        if(status == OK)
        {
            for(local_index = start_map_index; local_index < f_cmi.max_mappers; local_index++)
            {
                /*Do the nvram mapping for the current mapper index*/
                status = DoNvramMapping(local_index);
                if(status == OK)
                {
                    /* as mapping is succesfully done, lets update the current nvram version */
                    f_cmi.new_nvram_version.format_version = f_cmi.mapper->nvram_to_format_version;
                    f_cmi.new_nvram_version.update_version = f_cmi.mapper->nvram_to_update_version;
                }
                else
                {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," nvram mapping fail for Mapper Index=[%d]", local_index));
                    break;
                }
            }
        }
    }

    if (status == OK)
    {
        status = InitialiseDefaultValue( );
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," Buffer Initialisation status=[%d]",status));
    }

    if (status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," Updating checksum "));
        status = UpdateCheckSum( );
    }

    if (status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," after mapping fv=[%d] up=[%d]", f_cmi.new_nvram_version.format_version, f_cmi.new_nvram_version.update_version));
        /*Copy from RAM to NVRAM*/
        status = UpdateNvram();
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM","=> UpdateNvram() status=[%d]",status));
    }

    if(status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," <RefreshStartupEntryPointIndex> "));
        status = RefreshStartupEntryPointIndex();
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapAndUpdateNVRAM"," status=[%d]",status));

    return status;
}

/********************************************************************************************************************************
 *																																 *
 *  Function Name 	: doNvramMapping																									 *
 *																																 *
 *  Description   	: Checks the Map Type and makes respective call for mapping																 *
 *																																 *
 *  Parameters    	: mapping index																								 *
 *																																 *
 *  Returns       	: Status as OK or ERROR																							 *
 *																																 *
 *********************************************************************************************************************************/
static
	STATUS DoNvramMapping(_in_ USHORT mapper_index)
	{
		STATUS	status					= OK	;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," MAPPER nvram_from_format_version=[%d] nvram_from_update_version=[%d]\n nvram_to_format_version=[%d] nvram_to_update_version=[%d]",
						f_cmi.mapper->nvram_from_format_version,
						f_cmi.mapper->nvram_from_update_version,
						f_cmi.mapper->nvram_to_format_version,
						f_cmi.mapper->nvram_to_update_version ));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," MAPPER map_event=[%d] nvram_item_id=[%d] new_array_size=[%d] nvram_map_type=[%d]",
						f_cmi.mapper->map_event,
						f_cmi.mapper->nvram_item_id,
						f_cmi.mapper->new_array_size,
						f_cmi.mapper->nvram_map_type));

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," MAPPER_info before mapping  mapper_index=[%d]",mapper_index));

		/* check whether the mapper is for the current version */
		if( (f_cmi.new_nvram_version.format_version == f_mapper[mapper_index].nvram_from_format_version) &&
			(f_cmi.new_nvram_version.update_version == f_mapper[mapper_index].nvram_from_update_version) )
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," mapper_index=[%d] f_mapper[mapper_index].nvram_map_type=[%d]",
					mapper_index,
					f_mapper[mapper_index].nvram_map_type));
			switch (f_mapper[mapper_index].nvram_map_type)
			{
				case JAVA_TO_JAVA_MAPPER:
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," JAVA_TO_JAVA_MAPPER"));
					/* Skip this map event, as no mapping it needed for this event and only we need to update the reset mask */
					if(f_mapper[mapper_index].map_event != MAP_EVENT_RESET_TO_DEFAULT)
					{
						InitializeMapperInfoForIndex(mapper_index);
						status = DoNvramMappingForJavaEPG();
					}
					else
					{
						f_cmi.mapper = &f_mapper[mapper_index];
					}
				}
					break;


				case LEGACYJAVA_TO_JAVA_MAPPER:
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," LEGACYJAVA_TO_JAVA_MAPPER"));
					InitializeMapperInfoForIndex(mapper_index);
					status = DoNvramMappingForLegacyJavaEPG(&f_cmi);
				}
					break;

				case NONJEPG_TO_JAVA_MAPPER:
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMapping"," NONJEPG_TO_JAVA_MAPPER"));
					InitializeMapperInfoForIndex(mapper_index);
					status = DoNvramMappingForNonJEPG( &f_cmi );
				}
					break;

				default:
					break;
			}
			if (status == OK )
			{
				/* need to update the client reset items, only if mapper runs*/
				UpdateClientNvramResetItems(f_cmi.client_reset_items,f_mapper[mapper_index].reset_items);
			}
		}
		return status;
	}

/********************************************************************************************************************************
 *																																*
 *  Function Name : BufferPrevNVRAMForCEPG																							*
 *																																*
 *  Description   : Buffers the previous nvram structure and does the mapping from															*
 *					C-EPG to Java EPG for predetermined structures only.																*
 *																																*
 *  Returns       : Status as OK or ERROR																								*
 *																																*
 ********************************************************************************************************************************/

static
	STATUS DoNvramMappingForNonJEPG( NVRAM_MAPPER_INFO *mapinfo )
	{
		STATUS status = ERROR;

#ifdef FEATURE_EPGE_NONJEPG_NVRAM_MAPPER
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForNonJEPG"," Calling NONJEPGNVMAPPER_DoMapping()"));
		status = NONJEPGNVMAPPER_DoMapping (mapinfo);
#endif /* FEATURE_EPGE_NONJEPG_NVRAM_MAPPER */

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForNonJEPG"," status=[%d]", status));
		return status;
	}

/********************************************************************************************************************************
 *																																*
 *  Function Name : DoNvramMappingForLegacyJavaEPG																				*
 *																																*
 *  Description   : Does mapping for Legacy JAVAEPG to JAVAEPG																	*
 *																																*
 *  Parameters    : 1>NVRAM_MAPPER_INFO    : Current mapper info for which Mapping is to be done															*
 *																																*
 *  Returns       : Status as OK, mapping is done succesfully and the updated RAM copy can be wirrten in NVRAM or ERROR 		*
 *																																*
 ********************************************************************************************************************************/
static
	STATUS DoNvramMappingForLegacyJavaEPG(_in_out_ NVRAM_MAPPER_INFO *mapinfo)
	{
		STATUS		status = ERROR;

#ifdef FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForLegacyJavaEPG"," Calling LEGACYJNVMAPPER_DoMapping()"));
		status = LEGACYJNVMAPPER_DoMapping(mapinfo);
#endif /* FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER */

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForLegacyJavaEPG"," status=[%d]", status));
		return status;
	}

/********************************************************************************************************************************
 *																																*
 *  Function Name : DoNvramMappingForJavaEPG																					*
 *																																*
 *  Description   : Does mapping for JAVAEPG to JAVAEPG . 																		*
 *																																*
 *  Parameters    :void															*
 *																																*
 *  Returns       : Status as OK( mapping is done succesfully and the updated RAM copy can be wirrten in NVRAM) or ERROR 		*
 *																																*
 ********************************************************************************************************************************/
static
	STATUS DoNvramMappingForJavaEPG(void)
	{
			STATUS		status					= ERROR;
			ULONG		map_offset				= 0;
			ULONG		total_nv_size			= 0;
			ULONG		new_nvram_size          = 0;
			USHORT		nv_item_id				= 0;
			USHORT		desc_index				= 0;

			/*Calculate the required buffer size for mapping */
			new_nvram_size = NVRAMMAPPER_GetNvramTotalSize(f_cmi.cur_nvdesc);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," new_nvram_size=[%d]", new_nvram_size));

			if(new_nvram_size != 0)
			{
				/*Allocate the heap memory according to the required NVRAM size for mapping*/
				f_cmi.new_nvram_start = (UBYTE *)APIMalloc((size_t)new_nvram_size);
				if (f_cmi.new_nvram_start != NULL)
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," malloc size=[%d] address=[0x%x]", new_nvram_size, f_cmi.new_nvram_start));
					nv_item_id = f_cmi.mapper->nvram_item_id;

					/*Calculate the offset of the map id in the NVRAM */
					map_offset = NVRAMMAPPER_GetMapOffsetForItemId(nv_item_id, f_cmi.pre_nvdesc, &desc_index);
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," map_offset=[%ld] desc_index=[%d]", map_offset, desc_index));

					f_cmi.new_offset = map_offset;
					f_cmi.old_offset = map_offset;

					/*Copy the data as it is in from old nvram cache to new nvram cache till nvram_map_id*/
					memcpy(f_cmi.new_nvram_start,f_cmi.old_nvram_start, (size_t)f_cmi.old_offset);
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," before map memcpy size=[%d]", f_cmi.old_offset));

					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," <before mapping> MapEvent=[%d] old_offset=[%d] new_offset=[%d]",
								f_cmi.mapper->map_event,
								f_cmi.old_offset,
								f_cmi.new_offset));

					/*Add the switch according to updated nvram structure.Depends on the changed NVRAM map Event*/
					switch(f_cmi.mapper->map_event)
					{
					    case MAP_EVENT_CHANGE_IN_ARRAY_SIZE_AND_REORDER:
					    case MAP_EVENT_CHANGE_IN_ARRAY_SIZE:
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," MAP_EVENT_CHANGE_IN_ARRAY_SIZE"));
							status = ChangeInStructureArraySize();
						}
							break;

						case MAP_EVENT_CHANGE_IN_STRUCTURE:
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," MAP_EVENT_CHANGE_IN_STRUCTURE"));
							status = ChangeInStructureOrganisation(&f_cmi);
						}
							break;

						case MAP_EVENT_NEW_STRUCTURE_APPENDED:
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," MAP_EVENT_NEW_STRUCTURE_APPENDED"));
							status = NewStructureAppend( );
						}
							break;

						case MAP_EVENT_UNUSED_STRUCTURE_APPENDED:
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," MAP_EVENT_UNUSED_STRUCTURE_APPENDED"));
							status = UnusedStructureAppend( );
						}
							break;

						case MAP_EVENT_STRUCT_RESIZE:
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," MAP_EVENT_STRUCT_RESIZE"));
							status = ChangeInStructureSize();
						}
							break;

						default:
							break;
					}
				}
				else
				{
					NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"DoNvramMappingForJavaEPG() malloc FAILED size=[%d]", new_nvram_size,""));
				}
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," status=[%d]", status));
				if(status == OK)
				{
					total_nv_size = NVRAMMAPPER_GetNvramTotalSize(f_cmi.pre_nvdesc);
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," after map total_nv_size=[%d] new_offset=[%d] old_offset=[%d]",
										total_nv_size,
										f_cmi.new_offset,
										f_cmi.old_offset));

					if((total_nv_size - f_cmi.old_offset) != 0)
					{
						/*Copy rest of data to new nvram cache as it is, after mapping is done*/
						memcpy((f_cmi.new_nvram_start + f_cmi.new_offset), (f_cmi.old_nvram_start + f_cmi.old_offset), (size_t)(total_nv_size - f_cmi.old_offset));
						NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," after map memcpy size=[%d]", (total_nv_size - f_cmi.old_offset)));
					}

					if ( f_cmi.old_nvram_start != NULL )
					{
						NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," APIFree Address=[0x%x]", f_cmi.old_nvram_start));
						APIFree(f_cmi.old_nvram_start);
						f_cmi.old_nvram_start = NULL;
					}

					/* Make new nvram cache as old nvram cache for next mapping.
					 * As the old_nvram_start pointer is freed and assigned with new_nvram_start here, after update nvram,
					 * we need to free old_nvram_start, as it contains the new_nvram_start now  \
					 */
					f_cmi.old_nvram_start = f_cmi.new_nvram_start;
				}
				else
				{
					if(f_cmi.new_nvram_start != NULL)
					{
						NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," APIFree Address=[0x%x]", f_cmi.new_nvram_start));
						APIFree(f_cmi.new_nvram_start);
						f_cmi.new_nvram_start = NULL;
					}
				}
			}
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"DoNvramMappingForJavaEPG"," status=[%d]",status));
			return status;
	}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : ChangeInStructureArraySize                                                                                      *
 *  Description   : Does the mapping for given Nvram_Item_id for change in structure's                                                          *
 *                  array size.Mapping can be for increase or decrease of the array                                                         *
 *                  size. Insertion can be done only for entry points, not for others.
 *                  Deletion is not allowed in entry points.
 *                  It also handles the logic for change in array of structures(ex: blk channels)
 *                  or structure contains array (ex: fav channels)                                                                                                          *
 *  Parameters    : VOID
 *                                                                                                                              *
 *  Returns       : Status as OK or ERROR                                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

static STATUS ChangeInStructureArraySize( void )
{
    STATUS              status                  = ERROR;
    USHORT              new_ele_size            = 0;
    USHORT              new_num_of_elements     = 0;
    USHORT              old_ele_size            = 0;
    USHORT              old_num_of_elements     = 0;
    USHORT              prev_struct_size        = 0;
    NVRAM_ITEM_DESCR    *prev_itemid_desc       = NULL;
    NVRAM_ITEM_DESCR    *cur_itemid_desc        = NULL;
    USHORT              nv_itemid               = 0;
    ULONG               item_offset             =0;
    MAPPER_STRUCT_INIT_INFO struct_init_info    = {0};

    nv_itemid = f_cmi.mapper->nvram_item_id;
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," nv_itemid=[%d]", nv_itemid));

    status = NVRAMMAPPER_GetDescriptorByItemID(nv_itemid, f_cmi.pre_nvdesc, &prev_itemid_desc);
    status = NVRAMMAPPER_GetDescriptorByItemID(nv_itemid, f_cmi.cur_nvdesc, &cur_itemid_desc);

    prev_struct_size = GetPreviousArraySize(prev_itemid_desc);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," prev_struct_size=[%d] newarraysize=[%d]", prev_struct_size, f_cmi.mapper->new_array_size ));

    old_ele_size = prev_itemid_desc->size;
    old_num_of_elements = prev_itemid_desc->num_elements;

    if ((nv_itemid == NV_ENTRY_POINT) &&
        (f_cmi.mapper->array_change_info != NULL) &&
        (f_cmi.mapper->array_change_info->list_array != NULL))
    {
        /*Handled only increase in Entry points as there will not be any case when we will be deleting entry point*/
        if (old_num_of_elements < f_cmi.mapper->new_array_size)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," NV_ENTRY_POINT new_array_size= %d",f_cmi.mapper->new_array_size));

            /*sort the list first and then proceed */
            SortEntryPointItems(&(f_cmi.mapper->array_change_info));

            InsertNewEntryPoints((f_cmi.new_nvram_start + f_cmi.new_offset),
                cur_itemid_desc,
                f_cmi.mapper->array_change_info);

            /* recalculate the index of reset items */
            RefreshEntryPointItemList(
                &(f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list),
                f_cmi.mapper->array_change_info);

            /* recalculate the index of new items */
        }
        else
        {
            status = ERROR;
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"ChangeInStructureArraySize()"," NV_ENTRY_POINT new_array_size= %d",f_cmi.mapper->new_array_size));
        }
    }
    else
    {
    /* increase use case of array size either within structure or the structure array size*/
    if(f_cmi.mapper->new_array_size > prev_struct_size)
    {
        if(old_ele_size * old_num_of_elements != 0)
        {
            /*Copy Old Required Data to new nvram cache*/
            memcpy((f_cmi.new_nvram_start + f_cmi.new_offset), (f_cmi.old_nvram_start+ f_cmi.old_offset), (old_ele_size * old_num_of_elements));

            f_cmi.old_offset += ((ULONG)old_ele_size * (ULONG)old_num_of_elements);
            f_cmi.new_offset += ((ULONG)old_ele_size * (ULONG)old_num_of_elements);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," old_offset=[%d] new_offset=[%d]", f_cmi.old_offset, f_cmi.new_offset ));
        }

        status = NVRAMMAPPER_FindNvramBufferOffset( nv_itemid,
                                                    f_cmi.cur_nvdesc,
                                                    f_cmi.mapper->new_array_size,
                                                    &item_offset);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," status=[%d] item_offset=[%d]", status, item_offset));
        if(status == OK)
        {
            /*
             * This memset is mandatory. In enhanced favourite mapper, we are referring
             * the 0x00 as default values.
             */
            memset((f_cmi.new_nvram_start + f_cmi.new_offset),
                    0x00, (item_offset - f_cmi.new_offset));

            f_cmi.new_offset = item_offset;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," <AfterInsertBuffer> old_offset=[%d] new_offset=[%d]", f_cmi.old_offset, f_cmi.new_offset ));
        }
    }
    else /* decrease use case of array size either within structure or the structure araqay size*/
    {
        /*if the requested array size is less than existing one.*/
        new_ele_size = cur_itemid_desc->size;
        new_num_of_elements = cur_itemid_desc->num_elements;
        old_ele_size = prev_itemid_desc->size;
        old_num_of_elements = prev_itemid_desc->num_elements;

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," new_ele_size=[%d] new_num_of_elements=[%d]", new_ele_size, new_num_of_elements ));
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," old_ele_size=[%d] old_num_of_elements=[%d]", old_ele_size, old_num_of_elements ));
        if(new_ele_size * new_num_of_elements != 0)
        {
            memcpy((f_cmi.new_nvram_start + f_cmi.new_offset), (f_cmi.old_nvram_start + f_cmi.old_offset), (new_ele_size * new_num_of_elements));
            f_cmi.new_offset += ((ULONG)new_ele_size *(ULONG) new_num_of_elements);
            f_cmi.old_offset += ((ULONG)old_ele_size * (ULONG)old_num_of_elements);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," old_offset=[%d] new_offset=[%d]", f_cmi.old_offset, f_cmi.new_offset ));
        }
        else
        {
            f_cmi.old_offset += ((ULONG)old_ele_size * (ULONG)old_num_of_elements);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," old old_offset=[%d] new_offset=[%d]", f_cmi.old_offset, f_cmi.new_offset ));
        }
        status = OK;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," old_offset=[%d] new_offset=[%d]", f_cmi.old_offset, f_cmi.new_offset ));
    }
    }

    if(status == OK)
    {
        struct_init_info.new_array_size     = f_cmi.mapper->new_array_size;
        struct_init_info.old_array_size     = prev_struct_size;
        struct_init_info.checksum_valid     = CheckSumValidation(&f_cmi);
        struct_init_info.struct_resize_flag = FALSE;

        status = SetStructureInitInfo(nv_itemid,&struct_init_info);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," Calling UpdateChecksumforNewElements()"));

        if (NV_FAVORITE_CHANNEL == f_cmi.mapper->nvram_item_id)
        {
            if ((TRUE == CLIENT_IsFavouriteLCNSupportEnabled()) ||
                (f_cmi.mapper->map_event == MAP_EVENT_CHANGE_IN_ARRAY_SIZE_AND_REORDER))
                {
                    /* Favourite mapper is not supported to decrease the favourite array size */
                    if (struct_init_info.old_array_size < struct_init_info.new_array_size)
                    {
                        status = EnhancedFavouriteMapper(&f_cmi);
                    }
                    else
                    {
                        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"ChangeInStructureArraySize: Fav Enhanced "
                            "mapper not supported for decreasing array size"));
                    }
                }
        }

        /* recalculate the check-sum only for new added elements */
        UpdateChecksumforNewElements(&f_cmi,prev_struct_size);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureArraySize"," status=[%d]", status));
    return status;
}

/*******************************************************************************************************************************
 *																															     *
 *  Function Name : UpdateNvram													 												     *
 *																															     *
 *  Description   : Write to NVRAM.Calculate the checksum for the items, which	 														     *
 *					has a nvram structure has changed from the map id to the mapping_len											            *
 *																	 														     *
 *  Returns       : Status as OK or ERROR										 													     *
 *																				 											     *
 *******************************************************************************************************************************/
static
	STATUS UpdateNvram(void)
	{
		STATUS		status							= OK;
		USHORT		nvram_index						= 0;
		USHORT		elements_in_current_nvram		= 0;
		ULONG		offset							= 0;
		UBYTE		*data							= NULL;
		USHORT		item_size						= 0;

		/* At end of the each mapping process, we will free the old data and new data is assigned to old, lets use ol_nvram_start pointer here*/
		data = f_cmi.old_nvram_start;

		if(data != NULL)
		{
		elements_in_current_nvram = GetNumOfElementsInDescriptor(f_nvram_description);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram"," elements_in_current_nvram=[%d]", elements_in_current_nvram));

			for(nvram_index=0; nvram_index < elements_in_current_nvram; ++nvram_index)
				{
				item_size = (f_nvram_description[nvram_index].size * f_nvram_description[nvram_index].num_elements);

				if(item_size != 0)
					{
					status = APIWriteNVRAM (EPG_AREA_NVRAM,(USHORT)offset, item_size, data);

					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateNvram"," item_id=[%d] num=[%d] size=[%d] offset=[%d] status=[%d]",
							f_nvram_description[nvram_index].id,
							f_nvram_description[nvram_index].num_elements,
							f_nvram_description[nvram_index].size,
							offset,
							status ));

					offset	+= item_size;
					data	+= item_size;
			}
		}
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"UpdateNvram()","data is NULL"));
		}
		return status;
	}

/********************************************************************************************************************************
 *																				 												*
 *  Function Name : ReadEPGEAreaNVRAM												 													*
 *																																*
 *  Description   : Copies the EPG NVRAM content in the buffer																				*
 *																																*
 *  Parameters    : 1>	data	 :  pointer to the buffer which stores the data														                     *
 *									 																							*
 *				2>	offset : Offset in the NVRAM																				              *
 *																																*
 *				3>	size	  : no of bytes to be read from the offset																              *
 *										 																						*
 *  Returns       : Status as OK or ERROR																								*
 *																				 												*
 ********************************************************************************************************************************/
static
	STATUS ReadEPGEAreaNVRAM (_out_ const void *data, _in_ USHORT offset, _in_ USHORT size)
	{
		STATUS status = OK;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ReadEPGEAreaNVRAM"," offset=[%d] size=[%d]", offset, size));

		status = APIReadNVRAM (EPG_AREA_NVRAM,offset, size, (void *)data);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ReadEPGEAreaNVRAM"," status=[%d]", status));

		return status;
	}




/********************************************************************************************************************************
 *																																*
 *  Function Name : GetPreviousArraySize																								*
 *																																*
 *  Description   : Gets the Num of Elements in Previous structure Array. Since we are maintains integrate check sum for fav, remote and biss, we have	*
 * 				to minus one byte for check sum storage and then divide by single array element size.											*
 *																																*
 *  Returns       : Num of Elements																									*
 *																																*
 ********************************************************************************************************************************/
static USHORT GetPreviousArraySize(NVRAM_ITEM_DESCR *nv_desc)
{
    USHORT num_elements = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetPreviousArraySize"," nv_desc->id=[%d]", nv_desc->id));

    switch (nv_desc->id)
    {
        case NV_FAVORITE_CHANNEL:
        {
            num_elements = ((nv_desc->size - NVRAM_BYTE) / (NVRAM_FAVORITE_CHANNEL_STRUCT_SZ));
        }
        break;

        case NV_REMOTE_BOOKING:
        {
            num_elements = ((nv_desc->size - NVRAM_BYTE) / (NVRAM_REMOTE_BOOK_CONFIG_STRUCT_SZ));
        }
        break;

        case NV_BISS_CONFIG:
        {
            num_elements = ((nv_desc->size - NVRAM_BYTE) / (BISS_CONFIG_STRUCT_SZ));
        }
        break;

        case NV_AUTOFAV_SUPPRESSED_SVCS:
        {
            num_elements = ((nv_desc->size - NVRAM_BYTE) / (NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_STRUCT_SZ));
        }
        break;

        default:
        {
            num_elements = nv_desc->num_elements;
        }
        break;
    }

    return num_elements;
}


/********************************************************************************************************************************
 *																																*
 *	Function Name : GetNumOfElementsInDescriptor																						*
 *																																*
 *	Description   : Calculates the Num of Elements in Descriptor Array																		*
 *																																*
 *	Returns 	  : Num of Elements in Descriptor Array																					*
 *																																*
 ********************************************************************************************************************************/

static
	USHORT GetNumOfElementsInDescriptor(_in_ NVRAM_ITEM_DESCR *prev_nvram_descriptor)
	{
		USHORT 				num_elements_descriptor 		= 0;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetNumOfElementsInDescriptor"," prev_nvram_descriptor=[0x%x]", prev_nvram_descriptor));

		while(prev_nvram_descriptor[num_elements_descriptor].id != NV_LAST_ITEM_ID)
		{
			num_elements_descriptor++;
		}

		return num_elements_descriptor;
	}


/********************************************************************************************************************************
 *																																*
 *	Function Name : ChangeInStructureOrganisation																						*
 *																																*
 *  Parameters    : 1>mapper_index,													   												*
 *					2>old_offset(offset of old nvram local cache)						   												*
 *					3>new_offset(offset of new nvram local cache)																		*
 *																																*
 *	Description   : The existing structure organization undergoes a change i.e. new member may be added, previous member removed, 				*
 				re ordered, or the usage of spare bytes is changed																		*
 *																																*
 *	Returns 	  : Status as OK or ERROR																								*
 *																																*
 ********************************************************************************************************************************/
static
	STATUS ChangeInStructureOrganisation(_in_out_ NVRAM_MAPPER_INFO *mapinfo )
	{
		STATUS 		status 				= ERROR;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureOrganisation"," mapinfo=[0x%x]", mapinfo));

/*		status = JEPGNVMAP_MapStructure(&f_cmi);*/

		return status;
	}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : GetMapperStartIndex																							*
 *																															*
 *  Description   : Gives the index from which mapping needs to start,especially for multiple mapping		   									*
 *																			   												*
 *  Parameters    : 1>mapper_index																								*
 *				2>elements_in_mapper_array																					*
 *				3>NVRAM_VERSION version									   													*
 *																															*
 *  Returns       : Start index for mapping									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS GetMapperStartIndex(_out_ UBYTE *mapper_index, _in_ USHORT elements_in_mapper_array, _in_ NVRAM_VERSION* version)
{
    STATUS          status                      = ERROR;
    UBYTE           mapper_array_index          = 0;

    for(mapper_array_index = 0; mapper_array_index < elements_in_mapper_array; mapper_array_index++)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetMapperStartIndex"," index=[%d] cfv=[%d] cup=[%d] mfv=[%d] mup=[%d] mtfv=[%d] mtup=[%d]",
                    mapper_array_index,
                    f_cmi.new_nvram_version.format_version,
                    f_cmi.new_nvram_version.update_version,
                    f_mapper[mapper_array_index].nvram_from_format_version,
                    f_mapper[mapper_array_index].nvram_from_update_version,
                    f_mapper[mapper_array_index].nvram_to_format_version,
                    f_mapper[mapper_array_index].nvram_to_update_version));

        if(version->update_version == f_mapper[mapper_array_index].nvram_from_update_version &&
           version->format_version == f_mapper[mapper_array_index].nvram_from_format_version)
        {
            *mapper_index = mapper_array_index;
            status = OK;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetMapperStartIndex"," mapper found index=[%d] status=[%d]", mapper_array_index, status));
            break;
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetMapperStartIndex"," status=[%d]",status ));
    return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : SkipMapper																							*
 *																															*
 *  Parameters    : 1>start_map_index																								*
 *					2>skip_mapper														   									*
 *																													*
 *  Description   : Decides whether to run mapper or not.				   									*
 *			On skipmapper case, update the f_cmi new_nvram_version with TO_VERSION 									*
 * 			and client_reset_items with cummulative reset value present mappers						*
 *																			   												*								   													*
 *  Returns       : void									   														*
 *																			   												*
 ****************************************************************************************************************************/

static
	void SkipMapper(_in_ UBYTE start_map_index,  _out_ BOOLEAN *skip_mapper)
	{
		UBYTE 			local_index  = 0;
		NVRAM_RESET_SETTINGS client_reset_items[NV_MAX_ITEM] = {{0}};
		NVRAM_VERSION 	temp_nvramversion = {0};
		BOOLEAN			is_mapper_required = FALSE;
		UBYTE			reset_type			= 0;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," start_map_index=[%d] f_mapper[start_map_index].map_event=[%d] f_cmi.max_mappers=[%d]",
					start_map_index,
					f_mapper[start_map_index].map_event,
					f_cmi.max_mappers));

		if ( ((f_cmi.max_mappers - 1 ) == start_map_index) /* when only 1 mapper to run */  &&
				( (f_mapper[start_map_index].map_event == MAP_EVENT_NEW_STRUCTURE_APPENDED) ||
				  (f_mapper[start_map_index].map_event == MAP_EVENT_UNUSED_STRUCTURE_APPENDED) ||
				  (f_mapper[start_map_index].map_event == MAP_EVENT_RESET_TO_DEFAULT) ) )
		{
			*skip_mapper = TRUE;

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," Single Mapper. Mapper is skiped"));

			UpdateClientNvramResetItems(f_cmi.client_reset_items,f_cmi.mapper->reset_items);

			temp_nvramversion.format_version = f_mapper[start_map_index].nvram_to_format_version;
			temp_nvramversion.update_version =  f_mapper[start_map_index].nvram_to_update_version;
		}
		else if ((f_cmi.max_mappers - 1 ) > start_map_index)/* if multiple mappers */
		{
			temp_nvramversion.format_version = f_cmi.new_nvram_version.format_version ;
			temp_nvramversion.update_version = f_cmi.new_nvram_version.update_version;

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," Multiple Mapper"));

			for(local_index = start_map_index; local_index < f_cmi.max_mappers; local_index++)
			{
				/* Traverse the mapper using from and to version, since in-between we might find some un-used
				 * mappers which is not needed for ur build
				 */
				if( (temp_nvramversion.format_version == f_mapper[local_index].nvram_from_format_version) &&
					(temp_nvramversion.update_version == f_mapper[local_index].nvram_from_update_version) )
				{

					UpdateClientNvramResetItems(client_reset_items,f_mapper[local_index].reset_items);



					/* Even in multiple mapper case, we try to skip actual mapping.
					 * only below map_events needs actual mapping,
					 * if found then mark mapper_required flag as TRUE, else FALSE
					 */
					if ((f_mapper[local_index].map_event == MAP_EVENT_CHANGE_IN_ARRAY_SIZE)
							|| (f_mapper[local_index].map_event == MAP_EVENT_CHANGE_IN_STRUCTURE)
							|| (f_mapper[local_index].map_event == MAP_EVENT_STRUCT_RESIZE))
					{
						is_mapper_required = TRUE;
						NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," Mapper is required"));
					}

					temp_nvramversion.format_version = f_mapper[local_index].nvram_to_format_version;
					temp_nvramversion.update_version = f_mapper[local_index].nvram_to_update_version;
				}
			}

			reset_type = NvReset_FindNvramResetType(client_reset_items);
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," reset_type=[%d]", reset_type));
			if((NV_ALL_USER_SETTINGS == reset_type) || (NV_ALL_ITEM == reset_type) || ( FALSE == is_mapper_required))
			{
				*skip_mapper = TRUE;
				UpdateClientNvramResetItems(f_cmi.client_reset_items,client_reset_items);
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," Mapper is skiped"));
			}
		}

		if( *skip_mapper == TRUE )
		{
            /* update the final nvram version to be written*/
			f_cmi.new_nvram_version.format_version = temp_nvramversion.format_version ;
			f_cmi.new_nvram_version.update_version = temp_nvramversion.update_version ;
		}

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SkipMapper"," format_version=[%d] update_version=[%d]",
					temp_nvramversion.format_version,
					temp_nvramversion.update_version));
	}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : UpdateClientNvramResetItems																				*
 *																															*
 *  Parameters    : 1>_out_ NVRAM_RESET_SETTINGS *cum_rstlist -> cummulative reset items list														*
 *					2>_in_ NVRAM_RESET_SETTINGS *client_rstlist														   	*
 *																															*
 *  Description   : Updates the coomon reset items with the input reset items array.										*
 *					Since mapper can have multiple reset items array.														*
 *																			   												*								   													*
 *  Returns       : void									   																*
 *																			   												*
 ****************************************************************************************************************************/

static void UpdateClientNvramResetItems( _out_ NVRAM_RESET_SETTINGS *cum_rstlist, _in_ NVRAM_RESET_SETTINGS *client_rstlist)
{
    UBYTE   rstval= 0;
    ULONG item_id = 0;
    USHORT  entry_point_count = 0;
    MAPPER_STRUCT_ITEM_ARRAY_INFO entry_point_rslist    = {0};
    USHORT entry_point_rsitem[EPGE_NV_MAX_ENTRY_POINTS] = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateClientNvramResetItems",""));

    if ((cum_rstlist != NULL)&&(client_rstlist != NULL))
    {
        for (rstval = 0; rstval < NV_MAX_ITEM; rstval++)
        {
            item_id = client_rstlist[rstval].reset_item_id;
            /* Since reset_item_id is used as index to cum_rstlist array, if reset_item_id >= NV_CORE_GENERAL_SETTINGS,
               The indexing for that reset_iteam_id should follow below logic. */
            if (item_id >= NV_CORE_GENERAL_SETTINGS)
            {
                cum_rstlist[NV_ALL_ITEM + (item_id - NV_CORE_GENERAL_SETTINGS)].reset_item_id = item_id;
                cum_rstlist[NV_ALL_ITEM + (item_id - NV_CORE_GENERAL_SETTINGS)].field_reset_mask |= client_rstlist[rstval].field_reset_mask;
            }
            else
            {
                cum_rstlist[item_id].reset_item_id = item_id;
                cum_rstlist[item_id].field_reset_mask |= client_rstlist[rstval].field_reset_mask;

                if (NV_ENTRY_POINT == item_id)
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateClientNvramResetItems"," <fro NV_ENTRY_POINT> "));

                    entry_point_rslist.list_array = entry_point_rsitem;

                    if ((NV_ALL_FIELD_MASK == client_rstlist[rstval].field_reset_mask)
                        && (NULL == client_rstlist[rstval].reset_item_list))
                    {
                        /* construct reset itrem list for all the entry points */
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateClientNvramResetItems"," <construct reset itrem list for all the entry points> "));

                        for (entry_point_count = 0; entry_point_count<EPGE_NV_MAX_ENTRY_POINTS; entry_point_count++)
                        {
                            entry_point_rslist.list_array[entry_point_count] = entry_point_count;
                        }
                        entry_point_rslist.list_size = EPGE_NV_MAX_ENTRY_POINTS;
                    }
                    else if ((NULL != client_rstlist[rstval].reset_item_list) &&
                        (NULL != client_rstlist[rstval].reset_item_list->list_array))
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateClientNvramResetItems"," <construct reset itrem list for input array> "));
                        for (entry_point_count = 0; entry_point_count < client_rstlist[rstval].reset_item_list->list_size; entry_point_count++)
                        {
                            entry_point_rslist.list_array[entry_point_count] = client_rstlist[rstval].reset_item_list->list_array[entry_point_count];
                        }
                        entry_point_rslist.list_size = client_rstlist[rstval].reset_item_list->list_size;
                    }
                    UpdateEntryPointItemList(
                        &(f_cmi.client_reset_items[item_id].reset_item_list),
                        &entry_point_rslist);
                }
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"UpdateClientNvramResetItems()"," cum_rstlist=[0x%x] OR client_rstlist=[0x%x] is NULL",
                    cum_rstlist, client_rstlist));
    }
}


/****************************************************************************************************************************
 *																			   												*
 *  Function Name : ConfirmNONJEPG																							*
 *																															*
 *  Parameters    : 1>NVRAM_VERSION																								*
 *																													*
											   													*																															*
 *  Description   : Decides whether to the box has non-jepg or not*
 *																			   												*								   													*
 *  Returns       : BOLEAN. True if non-jepg, else FALSE									   														*
 *																			   												*
 ****************************************************************************************************************************/

static
	BOOLEAN ConfirmNONJEPG ( NVRAM_VERSION *nv_version )
	{
		BOOLEAN is_non_jepg  = FALSE;

#ifdef FEATURE_EPGE_NONJEPG_NVRAM_MAPPER
		if ( nv_version != NULL )
		{
			is_non_jepg = NONJEPGNVMAPPER_ConfirmNONJEPG(nv_version);
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"ConfirmNONJEPG()"," nv_version is NULL"));
		}
#endif /*FEATURE_EPGE_NONJEPG_NVRAM_MAPPER*/
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ConfirmNONJEPG"," is_non_jepg=[%d]", is_non_jepg));

		return is_non_jepg;
	}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : InitializeMapperInfoForIndex																						*
 *																															*
 *  Parameters    : 																							*
 *				1>mapper_index - for which, we are initializing the current mapper info 									*
 *					assigns the previous and current descriptor according the usecase										*
 *																															*
 *  Description   : Initialize mapper info wrt to mapper_index given before starting the mapper process						*
 *																															*
 ****************************************************************************************************************************/
static void
	InitializeMapperInfoForIndex(_in_ USHORT mapper_index)
	{
		USHORT	local_index 		= 0;
		UBYTE	to_format_version	= 0;
		UBYTE	to_update_version	= 0;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," mapper_index=[%d]", mapper_index));

		to_format_version = f_mapper[mapper_index].nvram_to_format_version;
		to_update_version = f_mapper[mapper_index].nvram_to_update_version;

		/* Check for  mapper_index==0 or cur_nvdesc == NULL (when first mapper is skipped), so that to ensure its the first mapper to run*/
		if ((mapper_index == 0) || (f_cmi.cur_nvdesc == NULL))
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," f_cmi.cur_nvdesc=[0x%x]", f_cmi.cur_nvdesc));
			f_cmi.pre_nvdesc = f_mapper[mapper_index].nvram_description;
		}
		else
		{
			f_cmi.pre_nvdesc = f_cmi.cur_nvdesc;
		}

		/*
		 * The cur_nvdesc may not be always the next mapper's descriptor.
		 * Need to assign the nvram descriptor as cur_nvdesc, in which mapper's nvram_from_format_version
		 * and nvram_from_update_version maches with to_format_version and to_update_version respectively.
		 * If not mached with any mapper, then assign EPG Area nvram descriptor.
		 */
		for(local_index = mapper_index; local_index < (f_cmi.max_mappers - 1); local_index++)
		{
			if( (to_format_version == f_mapper[local_index + 1].nvram_from_format_version) \
					&& (to_update_version == f_mapper[local_index + 1].nvram_from_update_version))
			{
				f_cmi.cur_nvdesc = f_mapper[local_index + 1].nvram_description;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," f_cmi.cur_nvdesc=[0x%x]", f_cmi.cur_nvdesc));
				break;
			}
		}

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," f_cmi.max_mappers=[%d] local_index=[%d]", f_cmi.max_mappers, local_index));
		if(local_index == (f_cmi.max_mappers - 1))
		{
			f_cmi.cur_nvdesc = f_nvram_description;
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," Last Mapper description"));
		}

		f_cmi.mapper = &f_mapper[mapper_index];

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeMapperInfoForIndex"," mapper_index=[%d] pre_desc =[0x%x] cur_desc=[0x%x] mapper=[0x%x]",
		mapper_index,
		f_cmi.pre_nvdesc,
		f_cmi.cur_nvdesc,
		f_cmi.mapper ));

#ifdef EPGE_DEBUG_NVRAM
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Previous PreviousNvramDesc"," "));
		NVRAM_PrintNVRAMDescriptors( f_cmi.pre_nvdesc);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"Printing CurrentNvramDesc"," "));
		NVRAM_PrintNVRAMDescriptors( f_cmi.cur_nvdesc);
#endif /* EPGE_DEBUG_NVRAM */
	}



/****************************************************************************************************************************
 *																			   												*
 *  Function Name : MapperTerm( void )																							*
 *																															*
 *  Parameters    : void																								*
 *																												*
 *																			   													*																															*
 *  Description   : Resets the mapper variable to invalid values						*
 *																			   												*								   													*
 *  Returns       : void									   														*
 *																			   												*
 ****************************************************************************************************************************/
static void MapperTerm( void )
{
    f_cmi.cur_nvdesc        = NULL;
    f_cmi.mapper            = NULL;
    f_cmi.new_offset        = 0;
    f_cmi.old_offset        = 0;
    f_cmi.pre_nvdesc        = NULL;
    f_mapper                = NULL;
    f_cmi.new_nvram_start   = NULL;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm",""));

    /*Free the heap memory*/
    if(f_cmi.old_nvram_start != NULL)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for old addres=[0x%x]",f_cmi.old_nvram_start));
        APIFree(f_cmi.old_nvram_start);

        f_cmi.old_nvram_start = NULL;
    }

    /* Free the heap memory for struct initialisation*/
    if(f_cmi.struct_init_info != NULL)
    {
        if (NULL != f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info)
        {
            if (NULL != f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info->list_array)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for inseart list_array=[0x%x]",
                    f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info->list_array));

                APIFree(f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info->list_array);
                f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info->list_array = NULL;
            }
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for inseart array_change_info=[0x%x]",
                f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info));

            APIFree(f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info);
            f_cmi.struct_init_info[NV_ENTRY_POINT].array_change_info = NULL;
        }
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for struct init=[0x%x]",f_cmi.struct_init_info));
        APIFree(f_cmi.struct_init_info);
        f_cmi.struct_init_info = NULL;
    }

    if (NULL != f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list)
    {
        if (NULL != f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list->list_array)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for reset list_array=[0x%x]",
                f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list->list_array));
            APIFree(f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list->list_array);
            f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list->list_array =  NULL;
        }
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapperTerm","=> APIFree for reset array_change_info =[0x%x]",
            f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list));
        APIFree(f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list);
        f_cmi.client_reset_items[NV_ENTRY_POINT].reset_item_list = NULL;
    }
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : ChangeInStructureSize( void )																							*
 *																															*
 *  Parameters    : void																								*
 *																												*
 *																			   													*																															*
 *  Description   : This function reads the item id, starting offset and number of bytes required to insert/delete from the mapper structure and it'll
 				modify the item's components according with given inputs.					*
 *																			   												*								   													*
 *  Returns       : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/
static STATUS
	ChangeInStructureSize(void)
{
	STATUS				status							= ERROR;
	USHORT				item_instance_loop_cnt		= 0;
	USHORT				raw_elements_loop_cnt		= 0;
	NVRAM_ITEM_DESCR	*prev_item_id_desc			= NULL;
	NVRAM_ITEM_DESCR	*cur_item_id_desc			= NULL;
	USHORT				nv_item_id					= 0;
	MAPPER_STRUCT_RESIZE_INFO	*struct_resize_info			= NULL;
	MAPPER_STRUCT_INIT_INFO		struct_init_info = {0};

	nv_item_id = f_cmi.mapper->nvram_item_id;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," nv_item_id=[%d]", nv_item_id));

	if( NVRAMMAPPER_GetDescriptorByItemID(nv_item_id, f_cmi.pre_nvdesc, &prev_item_id_desc) != ERROR &&\
		NVRAMMAPPER_GetDescriptorByItemID(nv_item_id, f_cmi.cur_nvdesc, &cur_item_id_desc) != ERROR )
	{
		struct_resize_info = f_cmi.mapper->struct_resize_info;

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," Description -> item_id=[%d:%d] size=[%d:%d] num=[%d:%d]",
			cur_item_id_desc->id,
			prev_item_id_desc->id,
			cur_item_id_desc->size,
			prev_item_id_desc->size,
			cur_item_id_desc->num_elements,
			prev_item_id_desc->num_elements ));

		if( prev_item_id_desc->num_elements == cur_item_id_desc->num_elements &&\
			NULL != struct_resize_info &&\
			struct_resize_info->num_elements_required != 0 &&\
			struct_resize_info->raw_element_size > 0)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," MAPPER_STRUCT_RESIZE_INFO: s_offset=[%d] num_bytes=[%d] ES=[%d] default=[0x%x]",
				struct_resize_info->start_offset,
				struct_resize_info->num_elements_required,
				struct_resize_info->raw_element_size,
				struct_resize_info->default_value));

			for(item_instance_loop_cnt = 0; item_instance_loop_cnt < cur_item_id_desc->num_elements; ++item_instance_loop_cnt)
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," new_offset=[%d] old_offset=[%d]",
						f_cmi.new_offset,
						f_cmi.old_offset ));

#ifdef EPGE_DEBUG_NVRAM
				PrintBufferData((UBYTE *)(f_cmi.old_nvram_start+ f_cmi.old_offset),
								prev_item_id_desc->size);
#endif /* EPGE_DEBUG_NVRAM */

				/* copy the unchanged data from source to destination buffer */
				memcpy(	(f_cmi.new_nvram_start + f_cmi.new_offset),
						(f_cmi.old_nvram_start+ f_cmi.old_offset),
						struct_resize_info->start_offset );

				f_cmi.new_offset += struct_resize_info->start_offset;
				f_cmi.old_offset += struct_resize_info->start_offset;

				if(struct_resize_info->num_elements_required > 0)
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," Insert buffer"));

					/* to insert the data and fill with default values */
					for(raw_elements_loop_cnt = 0; raw_elements_loop_cnt < struct_resize_info->num_elements_required; ++raw_elements_loop_cnt)
						{
							NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," new_offset=[%d] default=[0x%x] ES=[%d]",
								f_cmi.new_offset,
							struct_resize_info->default_value,
							struct_resize_info->raw_element_size ));
							/* fill the each element with default values */
							NVRAM_COPY((f_cmi.new_nvram_start + f_cmi.new_offset),
									&struct_resize_info->default_value,
										f_cmi.new_offset,
									struct_resize_info->raw_element_size);

						}
					}
				else
				{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," Delete buffer"));
					/* to delete the data from existing nvram */
					f_cmi.new_offset += ((ULONG)struct_resize_info->num_elements_required * (ULONG)struct_resize_info->raw_element_size);
				}

				/* copy the remaining unchanged data from source to destination */
				memcpy((f_cmi.new_nvram_start + f_cmi.new_offset),
						(f_cmi.old_nvram_start+ f_cmi.old_offset),
						prev_item_id_desc->size - struct_resize_info->start_offset );

				f_cmi.new_offset += ((ULONG)prev_item_id_desc->size - (ULONG)struct_resize_info->start_offset);
				f_cmi.old_offset += ((ULONG)prev_item_id_desc->size - (ULONG)struct_resize_info->start_offset);

#ifdef EPGE_DEBUG_NVRAM
				PrintBufferData((UBYTE *)(f_cmi.new_nvram_start + ( f_cmi.new_offset - cur_item_id_desc->size)),
								cur_item_id_desc->size);
#endif /* EPGE_DEBUG_NVRAM */

			}

			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," <@quit>: new_offset=[%d] old_offset=[%d]",
					f_cmi.new_offset,
					f_cmi.old_offset ));

			struct_init_info.new_array_size		= cur_item_id_desc->num_elements;
			struct_init_info.old_array_size		= prev_item_id_desc->num_elements;
			struct_init_info.checksum_valid		= CheckSumValidation(&f_cmi);
			struct_init_info.struct_resize_flag = TRUE;

			status = SetStructureInitInfo(nv_item_id,&struct_init_info);

			if (TRUE == struct_init_info.checksum_valid )
			{
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," Calling UpdateChecksumforNewElements",""));
				/* Since this mapper will modify the structure element array size, we need to recalculate the for all the elements */
				UpdateChecksumforNewElements(&f_cmi,0);
			}
		}
		else
		{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"ChangeInStructureSize"," <ERROR> INVALID MAPPER_STRUCT_RESIZE_INFO",""));
		}
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ChangeInStructureSize"," status=[%d]",
			status ));
	return status;
}

#ifdef EPGE_DEBUG_NVRAM
/****************************************************************************************************************************
 *																			   												*
 *  Function Name : PrintBufferData																							*
 *																															*
 *  Parameters    : 1>buffer 2> size																								*
 *																												*
 *																			   													*																															*
 *  Description   : Prints the buffer data upto given size. Used only for debugging purpose*
 *																			   												*								   													*
 *  Returns       : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/
static void
	PrintBufferData( UBYTE *buffer, USHORT size)
{
	USHORT loopcnt = 0;

	if(buffer!=NULL)
	{
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"PrintBufferData",""));
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));
		for(loopcnt = 0;loopcnt< size;++loopcnt)
		{
			NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"0x%x",buffer[loopcnt]));
		}
		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));
	}
}
#endif /* EPGE_DEBUG_NVRAM */

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : InitialiseDefaultValue																							*
 *																															*
 *  Parameters    : void																											*
 *																															*
 *  Description   :  1. This API used to initialise the default value in newly extended/appended nvram item buffer.								*
 *				2. This API only call after successful completion of all the map events.													*
 *			      3. We should not use this API for each map event.																	*
 *																			   												*
 *  Returns       : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS InitialiseDefaultValue(void)
{
    STATUS                  status                  = OK;
    UBYTE                   *new_nvram_buffer       = NULL;
    USHORT                  old_item_array_size     = 0;
    USHORT                  new_item_array_size     = 0;
    USHORT                  item_count              = 0;
    USHORT                  loop_cnt                = 0;
    USHORT                  nvram_item_id           = 0;
    ULONG                   item_instance_offset    = 0;
    MAPPER_STRUCT_INIT_INFO *struct_init_info_list  = NULL;
    MAPPER_STRUCT_INIT_INFO *struct_init_info       = NULL;
    NVRAM_ITEM_DESCR        *nvram_description      = NULL;

    struct_init_info_list   = f_cmi.struct_init_info;
    nvram_description       = f_nvram_description;
    new_nvram_buffer        = f_cmi.old_nvram_start;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <start> "));

    if( struct_init_info_list != NULL &&\
        nvram_description != NULL &&\
        new_nvram_buffer != NULL )
    {
        for(item_count = 0;
            (struct_init_info_list[item_count].nvram_item_id != NV_LAST_ITEM_ID) && (status == OK);
            ++item_count)
        {
            nvram_item_id = struct_init_info_list[item_count].nvram_item_id;

            status = GetStructureInitInfo(nvram_item_id,&struct_init_info);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <nvram_item_id =[%d] item_changed =[%d]>",
                nvram_item_id, struct_init_info->item_changed));

            if ((status == OK) && (struct_init_info->item_changed == TRUE))
            {
                old_item_array_size = struct_init_info->old_array_size;
                new_item_array_size = struct_init_info->new_array_size;

                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," Changed Item =[%d] old=[%d] New=[%d]",
                        nvram_item_id,
                        old_item_array_size,
                        new_item_array_size));

                if(new_item_array_size > old_item_array_size)
                {
                    if ((NV_ENTRY_POINT == nvram_item_id) &&
                        (NULL != struct_init_info->array_change_info) &&
                        (NULL != struct_init_info->array_change_info->list_array))
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <do for NV_ENTRY_POINT> "));
                        for (loop_cnt = 0;
                            (loop_cnt < struct_init_info->array_change_info->list_size) && (OK == status);
                            loop_cnt++)
                        {
                           NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <find offset for %d>", struct_init_info->array_change_info->list_array[loop_cnt] ));

                            status = NVRAMMAPPER_FindNvramBufferOffset(
                                        nvram_item_id, nvram_description,
                                        struct_init_info->array_change_info->list_array[loop_cnt],
                                        &item_instance_offset);

                            status |= NVRAM_InitializeDefaultValuesInBuffer(nvram_item_id,
                                        struct_init_info->array_change_info->list_array[loop_cnt],
                                        new_nvram_buffer, &item_instance_offset);

                            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <AfterInitialization>item_id=[%d] Index=[%d] Offset=[%d]",
                                nvram_item_id, struct_init_info->array_change_info->list_array[loop_cnt], item_instance_offset));
                        }
                    }
                    else
                    {
                        status = NVRAMMAPPER_FindNvramBufferOffset( nvram_item_id,
                                    nvram_description, old_item_array_size,
                                    &item_instance_offset);
                        for (;old_item_array_size < new_item_array_size && (status == OK) ;++old_item_array_size)
                        {
                            status = NVRAM_InitializeDefaultValuesInBuffer( nvram_item_id,
                                        old_item_array_size, new_nvram_buffer,
                                        &item_instance_offset);

                            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <AfterInitialization>item_id=[%d] Index=[%d] Offset=[%d]",
                                        nvram_item_id, old_item_array_size,item_instance_offset));
                        }
                    }
                }
            }
        }
    }
    else
    {
        status = ERROR;
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"InitialiseDefaultValue"," <Invalid Parameters>"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseDefaultValue"," status=[%d]", status ));

    return status;
}

/* Update the checksum only for newly added elements after reset with the client values */
static STATUS UpdateCheckSum (void)
{
    STATUS                  status                  = OK;
    UBYTE                   *new_nvram_buffer       = NULL;
    USHORT                  old_item_array_size     = 0;
    USHORT                  new_item_array_size     = 0;
    USHORT                  item_array_index        = 0;
    USHORT                  item_count              = 0;
    USHORT                  nvram_item_id           = 0;
    USHORT                  nvram_index             = 0;
    ULONG                   item_instance_offset    = 0;
    ULONG                   item_offset             = 0;
    MAPPER_STRUCT_INIT_INFO *struct_init_info_list  = NULL;
    MAPPER_STRUCT_INIT_INFO *struct_init_info       = NULL;
    NVRAM_ITEM_DESCR        *nvram_description  = NULL;
    NVRAM_ITEM_DESCR        nvram_item_description = {0};

    struct_init_info_list   = f_cmi.struct_init_info;
    nvram_description       = f_nvram_description;
    new_nvram_buffer        = f_cmi.old_nvram_start;

    if( struct_init_info_list != NULL &&\
        nvram_description != NULL &&\
        new_nvram_buffer != NULL )
    {
        for(item_count = 0;
            (struct_init_info_list[item_count].nvram_item_id != NV_LAST_ITEM_ID);
            ++item_count)
        {
            nvram_item_id = struct_init_info_list[item_count].nvram_item_id;

            status = GetStructureInitInfo(nvram_item_id,&struct_init_info);
            if(status == OK)
            {
                /* we should not calculate the check over corrupted data
                 * Disaster Recovery will handle the corrupted data.
                 */
                if((TRUE == struct_init_info->item_changed) && (TRUE == struct_init_info->checksum_valid))
                {
                    item_offset = NVRAMMAPPER_GetMapOffsetForItemId(nvram_item_id,
                                                                    nvram_description,
                                                                    &nvram_index);

                    nvram_item_description = nvram_description[nvram_index];

                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," item id=[%d] offset=[%d] num=[%d] size=[%d]",
                        nvram_item_id,
                        item_offset,
                        nvram_item_description.num_elements,
                        nvram_item_description.size));

                    if (TRUE == IsSingleChecksumForAllElements(nvram_item_id))
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," item_id=[%d]", nvram_item_id));
                        WriteChecksumInBuffer((void*)(new_nvram_buffer+item_offset), nvram_item_description.size);
                    }
                    else
                    {
                        old_item_array_size = struct_init_info->old_array_size;
                        new_item_array_size = struct_init_info->new_array_size;

                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," Item_id =[%d] Old_array=[%d] New_array=[%d]",
                                        nvram_item_id,
                                        old_item_array_size,
                                        new_item_array_size));

                        if(new_item_array_size > old_item_array_size ||
                            struct_init_info->struct_resize_flag == TRUE)
                        {
                            item_instance_offset = 0;

                            /*when we write the mapper for change the array size, the both old and new array size will remain same*/
                            if(struct_init_info->struct_resize_flag == TRUE)
                            {
                                old_item_array_size = 0;
                                new_item_array_size = nvram_item_description.num_elements;
                            }

                            GetStructureInitInfo(nvram_item_id, &struct_init_info);
                            if ((NV_ENTRY_POINT == nvram_item_id)
                                && (NULL != struct_init_info->array_change_info)
                                && (TRUE != struct_init_info->struct_resize_flag))
                            {
                                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," <NV_ENTRY_POINT> "));

                                for (item_array_index = 0;
                                    (item_array_index < struct_init_info->array_change_info->list_size) && (OK == status);
                                    item_array_index++)
                                {
                                    status = NVRAMMAPPER_FindNvramBufferOffset(
                                                nvram_item_id,
                                                nvram_description,
                                                struct_init_info->array_change_info->list_array[item_array_index],
                                                &item_offset);

                                    WriteChecksumInBuffer((void*)(new_nvram_buffer+item_offset), nvram_item_description.size);
                                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," <WriteChecksumInBuffer for %d>", struct_init_info->array_change_info->list_array[item_array_index]));
                                }
                            }
                            else
                            {
                                status = NVRAMMAPPER_FindNvramBufferOffset (\
                                            nvram_item_id,
                                            nvram_description,
                                            old_item_array_size,
                                            &item_instance_offset);

                                    if(status == OK)
                                    {
                                        for(item_array_index = old_item_array_size;
                                            item_array_index < new_item_array_size;
                                            ++item_array_index)
                                        {
                                            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," Item_id =[%d] index=[%d] offset=[%d]",
                                                                nvram_item_id,
                                                            item_array_index,
                                                            item_instance_offset ));

                                            WriteChecksumInBuffer((void*)(new_nvram_buffer+item_instance_offset), nvram_item_description.size);
                                                item_instance_offset += nvram_item_description.size;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    else
    {
        status = ERROR;
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"UpdateCheckSum()"," <Invalid Parameters>"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateCheckSum"," status=[%d]",
    status ));

    return status;
}

static
	BOOLEAN CheckSumValidation(_in_ NVRAM_MAPPER_INFO *mapper_info)
{
	BOOLEAN 			is_valid_checksum		= TRUE;
	USHORT 				item_id					= 0;
	ULONG				item_offset				= 0;
	USHORT				item_index				= 0;
	USHORT				item_loop_cnt 			= 0;
	UBYTE  				*old_nvram_buffer		= NULL;
	NVRAM_ITEM_DESCR	prev_item_descriptor	= {0};


	if(NULL != mapper_info)
	{
		item_id 		 = mapper_info->mapper->nvram_item_id;
		old_nvram_buffer = mapper_info->old_nvram_start;

		item_offset = NVRAMMAPPER_GetMapOffsetForItemId(item_id,mapper_info->pre_nvdesc,&item_index);

		prev_item_descriptor = mapper_info->pre_nvdesc[item_index];

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckSumValidation"," Item_id=[%d] old_buffer=[0x%x] item_offset=[%ld] num=[%d] size=[%d]",
				item_id,
				old_nvram_buffer,
				item_offset,
				prev_item_descriptor.num_elements,
				prev_item_descriptor.size));

		if (TRUE == IsSingleChecksumForAllElements(item_id))
		{
			if(GET_CHECKSUM ((old_nvram_buffer+item_offset)) != CheckSum ((old_nvram_buffer+item_offset), prev_item_descriptor.size))
			{
				is_valid_checksum = FALSE;
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckSumValidation"," check_sum Failed item=[%d] offset=[%d] size=[%d]",
						item_id,
						item_offset,
						prev_item_descriptor.size ));
			}
		}
		else
		{
			for(item_loop_cnt=0; item_loop_cnt < prev_item_descriptor.num_elements; ++item_loop_cnt)
			{
				if(GET_CHECKSUM ((old_nvram_buffer+item_offset)) != CheckSum ((old_nvram_buffer+item_offset), prev_item_descriptor.size))
				{
					is_valid_checksum = FALSE;
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckSumValidation"," check_sum Failed item=[%d] index=[%d] offset=[%d] size=[%d]",
							item_id,
							item_loop_cnt,
							item_offset,
							prev_item_descriptor.size ));

					break;
				}
				item_offset += prev_item_descriptor.size;
			}
		}
	}
	else
	{
		is_valid_checksum = FALSE;
	}

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"CheckSumValidation"," <@quit> item=[%d] is_valid_checksum=[%d]",
				item_id,
				is_valid_checksum ));
	return is_valid_checksum;
}

/* Update the checksum only for newly added elements.
 * Mapper calculates the checksum for the new elements before reset with client the values.
 * i.e Mapper calculates the checksum for the junk value presented in the newly added elements.
 * Here the idea is Mapper should not refer the client value before mapper completes.
 */
static void UpdateChecksumforNewElements(_in_ NVRAM_MAPPER_INFO *mapper_info, _in_ USHORT old_array_size)
{
    STATUS              status                  = OK;
    USHORT              item_id                 = 0;
    ULONG               item_offset             = 0;
    USHORT              item_index              = 0;
    USHORT              item_loop_cnt           = 0;
    UBYTE               *new_nvram_buffer       = NULL;
    NVRAM_ITEM_DESCR    curr_item_descriptor    = {0};
    MAPPER_STRUCT_INIT_INFO *struct_init_info   = NULL;


    if(NULL != mapper_info)
    {
        item_id          = mapper_info->mapper->nvram_item_id;
        new_nvram_buffer = mapper_info->new_nvram_start;

        item_offset = NVRAMMAPPER_GetMapOffsetForItemId(item_id,mapper_info->cur_nvdesc,&item_index);

        curr_item_descriptor = mapper_info->cur_nvdesc[item_index];

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," Item_id=[%d] new_buffer=[0x%x] item_offset=[%d] num=[%d] size=[%d]",
                item_id,
                new_nvram_buffer,
                item_offset,
                curr_item_descriptor.num_elements,
                curr_item_descriptor.size));

        if (TRUE == IsSingleChecksumForAllElements(item_id))
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," item_id=[%d]", item_id));

            WriteChecksumInBuffer((void*)(new_nvram_buffer+item_offset), curr_item_descriptor.size);
        }
        else
        {
            GetStructureInitInfo(item_id, &struct_init_info);
            if ((NV_ENTRY_POINT == item_id)
                && (NULL != struct_init_info->array_change_info))
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," <NV_ENTRY_POINT> "));

                for (item_loop_cnt = 0;
                    (item_loop_cnt < struct_init_info->array_change_info->list_size) && (OK == status);
                    item_loop_cnt++)
                {
                    status = NVRAMMAPPER_FindNvramBufferOffset(\
                                        item_id,
                                        mapper_info->cur_nvdesc,
                                        struct_init_info->array_change_info->list_array[item_loop_cnt],
                                        &item_offset);

                    WriteChecksumInBuffer((void*)(new_nvram_buffer+item_offset), curr_item_descriptor.size);
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," <WriteChecksumInBuffer for %d>", struct_init_info->array_change_info->list_array[item_loop_cnt]));
                }
            }
            else
            {
                item_loop_cnt = old_array_size;

                status = NVRAMMAPPER_FindNvramBufferOffset(\
                                    item_id,
                                    mapper_info->cur_nvdesc,
                                    item_loop_cnt,
                                    &item_offset);

                if(status != ERROR)
                {
                    for(;item_loop_cnt < curr_item_descriptor.num_elements; ++item_loop_cnt)
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," Item_id =[%d] index=[%d] offset=[%d]",
                                        item_id,
                                        item_loop_cnt,
                                        item_offset));

                        WriteChecksumInBuffer((void*)(new_nvram_buffer+item_offset), curr_item_descriptor.size);
                        item_offset += curr_item_descriptor.size;
                    }
                }
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"UpdateChecksumforNewElements()"," mapper_info is NULL"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateChecksumforNewElements"," <@quit> item=[%d] ",item_id));
}

static void WriteChecksumInBuffer(_in_out_ void *data, _in_ USHORT len)
{
	UBYTE		check_sum	= 0;
	UBYTE		ch			= 0;

	/*calculate the check-sum*/
	check_sum = CheckSum(data, len);

	SET_INUSE	 (&ch, 1);
	SET_CHECKSUM (&ch, check_sum);

	/*copy the check-sum and inuse byte */
	memcpy(data, &ch, sizeof(UBYTE));

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"WriteChecksumInBuffer"," integrity check-sum inuse=[%d] check_sum=[%d]",
			ch,
			check_sum));
}

static BOOLEAN IsSingleChecksumForAllElements(_in_ USHORT	item_id)
{
	BOOLEAN	is_single_checksum	= FALSE;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"IsSingleChecksumForAllElements"," item_id=[%d]", item_id));

	if((item_id == NV_FAVORITE_CHANNEL) || \
		(item_id == NV_REMOTE_BOOKING) || \
		(item_id == NV_BISS_CONFIG) || \
		(item_id == NV_AUTOFAV_SUPPRESSED_SVCS))
		{
			is_single_checksum = TRUE;
		}

	return is_single_checksum;
}
/****************************************************************************************************************************
 *																			   												*
 *  Function Name : NVRAMMAPPER_FindNvramBufferOffset																			*
 *																															*
 *  Parameters    : 1> item_id 			- to identify which item offset																*
 *				2> nvram_description	-  																						*
 *				3> item_instance_index - to specify the element index of above specified item_id											*
 *				4> item_offset 		- 																						*
 *																			   												*
 *  Description   : We can use this function as utility for find the nvram buffer offset for specific nvram item index. 							*
 *																			   												*
 *  Returns       : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

STATUS
	NVRAMMAPPER_FindNvramBufferOffset(
					_in_ NVRAM_ITEM_ID item_id,
					_in_ NVRAM_ITEM_DESCR *nvram_descriptor,
					_in_ USHORT	item_instance_index,
					_in_out_ ULONG 	*item_offset )
{
	STATUS status = ERROR;
	USHORT element_loop_cnt = 0;

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAMMAPPER_FindNvramBufferOffset() ","Entry"));

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_FindNvramBufferOffse"," item_id=[%d] item_instance_index=[%d]",item_id, item_instance_index));

	if(NULL != nvram_descriptor && NULL != item_offset)
	{
		*item_offset = 0;

        for(element_loop_cnt = 0; nvram_descriptor[element_loop_cnt].id != NV_LAST_ITEM_ID; ++element_loop_cnt)
        {
            if(nvram_descriptor[element_loop_cnt].id == item_id)
            {
                switch (nvram_descriptor[element_loop_cnt].id)
                {
                    case NV_FAVORITE_CHANNEL:
                    {
                        *item_offset += (NVRAM_BYTE + ((ULONG)item_instance_index * (NVRAM_FAVORITE_CHANNEL_STRUCT_SZ)));
                    }
                    break;

                    case NV_REMOTE_BOOKING:
                    {
                        *item_offset += (NVRAM_BYTE + ((ULONG)item_instance_index * (NVRAM_REMOTE_BOOK_CONFIG_STRUCT_SZ)));
                    }
                    break;

                    case NV_BISS_CONFIG:
                    {
                        *item_offset += (NVRAM_BYTE + ((ULONG)item_instance_index * (BISS_CONFIG_STRUCT_SZ)));
                    }
                    break;

                    case NV_AUTOFAV_SUPPRESSED_SVCS:
                    {
                        *item_offset += (NVRAM_BYTE + ((ULONG)item_instance_index * (NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_STRUCT_SZ)));
                    }
                    break;

                    default:
                    {
                        *item_offset += ((ULONG)nvram_descriptor[element_loop_cnt].size * (ULONG)item_instance_index);
                    }
                    break;
                }
                status = OK;
                break;
            }
			*item_offset += ((ULONG)nvram_descriptor[element_loop_cnt].size * (ULONG)nvram_descriptor[element_loop_cnt].num_elements);
		}
	}
	else
	{
		NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAMMAPPER_FindNvramBufferOffset()"," nvram_descriptor=[0x%x] or item_offset=[0x%x]is NULL", nvram_descriptor, item_offset));
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAMMAPPER_FindNvramBufferOffset"," <@quit> status=[%d] item_id=[%d] index=[%d] offset=[%d]",status,item_id,item_instance_index,*item_offset));

	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAMMAPPER_FindNvramBufferOffset()","Exit"));

	return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : InitialiseStructureInitInfo																						*
 *																															*
 *  Parameters   : VOID 																										*
 *																			   												*
 *  Description   : 	To allocate the memory for "MAPPER_STRUCT_INIT_INFO" and initialise that memory with default.					*																											*
 *																			   												*
 *  Returns        : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS
	InitialiseStructureInitInfo(void)
{
	STATUS	status 				= ERROR;
	USHORT	struct_init_index	= 0;

	NVRAM_ITEM_DESCR 		*nvram_description 	= NULL;
	MAPPER_STRUCT_INIT_INFO	*struct_init_info	= NULL;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseStructureInitInfo"," "));

	f_cmi.struct_init_info 	= (MAPPER_STRUCT_INIT_INFO*)APIMalloc(sizeof(MAPPER_STRUCT_INIT_INFO) * NV_MAX_ITEM);
	if (f_cmi.struct_init_info != NULL)
	{
	nvram_description		= f_nvram_description;

	if(nvram_description != NULL && f_cmi.struct_init_info != NULL)
	{
		struct_init_info		= f_cmi.struct_init_info;

		for(struct_init_index=0; struct_init_index < NV_MAX_ITEM; ++struct_init_index)
		{
			struct_init_info[struct_init_index].nvram_item_id		= nvram_description[struct_init_index].id;
			struct_init_info[struct_init_index].item_changed		= FALSE;
			struct_init_info[struct_init_index].new_array_size		= 0;
			struct_init_info[struct_init_index].old_array_size		= 0;
			struct_init_info[struct_init_index].checksum_valid		= TRUE;
			struct_init_info[struct_init_index].struct_resize_flag	= FALSE;
            struct_init_info[struct_init_index].array_change_info = NULL;

			if(struct_init_info[struct_init_index].nvram_item_id == NV_LAST_ITEM_ID)
			{
					NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseStructureInitInfo"," Reached Last Item on index=[%d]", struct_init_index));
				status = OK;
				break;
			}
		}
	}
	else
	{
			NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"InitialiseStructureInitInfo()"," <Invalid Source> "));
	}
	}
	else
	{
		NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"InitialiseStructureInitInfo()  malloc FAILED size=[%d] ", sizeof(MAPPER_STRUCT_INIT_INFO) * NV_MAX_ITEM,""));
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitialiseStructureInitInfo"," status=[%d]",status));

	return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : SetStructureInitInfo																							*
 *																															*
 *  Parameters   : 1>  item_id		- to specify the nvram item.  																	*
 *				2> new_array_size - to specify the modified item array size.															*
 				3> old_array_size   - to specify the existing item array size.															*
 *																			   												*
 *  Description   : 																												*
 *																			   												*
 *  Returns        : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS SetStructureInitInfo(_in_ USHORT item_id,_in_ MAPPER_STRUCT_INIT_INFO	*struct_init_info)
{
    STATUS status = ERROR;
    MAPPER_STRUCT_INIT_INFO *item_struct_init_info      = NULL;

    if(struct_init_info != NULL)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," item_id=[%d] nvram_item_id=[%d] old_array_size=[%d] new_array_size=[%d]",
                    item_id,
                    struct_init_info->nvram_item_id,
                    struct_init_info->old_array_size,
                    struct_init_info->new_array_size));

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo","item_changed=[%d] struct_resize_flag=[%d] checksum_valid=[%d]",
                    struct_init_info->item_changed,
                    struct_init_info->struct_resize_flag,
                    struct_init_info->checksum_valid));

        status = GetStructureInitInfo(item_id,&item_struct_init_info);
        if(status == OK)
        {
            if ((item_id == NV_ENTRY_POINT) &&
                (NULL != f_cmi.mapper->array_change_info) &&
                (NULL != f_cmi.mapper->array_change_info->list_array) &&
                (MAP_EVENT_CHANGE_IN_ARRAY_SIZE == f_cmi.mapper->map_event))
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," <update the MAPPER_STRUCT_INIT_INFO> "));

                if (NULL != item_struct_init_info->array_change_info)
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," <RefreshEntryPointItemList> "));

                    RefreshEntryPointItemList(
                        &(item_struct_init_info->array_change_info),
                        f_cmi.mapper->array_change_info);
                }
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," <UpdateEntryPointItemList> "));
                UpdateEntryPointItemList(&(item_struct_init_info->array_change_info), f_cmi.mapper->array_change_info);
            }

            /*If the item is already changed, then don't update the old_array_size */
            if(item_struct_init_info->item_changed == FALSE)
            {
                item_struct_init_info->old_array_size       = struct_init_info->old_array_size;
                item_struct_init_info->item_changed     = TRUE;
            }

            item_struct_init_info->new_array_size       = struct_init_info->new_array_size;
            item_struct_init_info->checksum_valid       = struct_init_info->checksum_valid;
            item_struct_init_info->struct_resize_flag   = struct_init_info->struct_resize_flag;

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," <Init_Info>Item_id=[%d] old_array=[%d] item_changed=[%d]",
                    item_id,
                    item_struct_init_info->old_array_size,
                    item_struct_init_info->item_changed));
        }
        else
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SetStructureInitInfo"," Structure init info browsing Failed..."));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"SSetStructureInitInfo()"," SetStructureInitInfo: <Invalid Parameter>"));
    }
    return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : GetStructureInitInfo																							*
 *																															*
 *  Parameters   : 1>  item_id		- to specify the nvram item.  																	*
 *				2> struct_init_info - This is call by reference for struct_init information.													*
 *																			   												*
 *  Description   : 																												*
 *																			   												*
 *  Returns        : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS
	GetStructureInitInfo( _in_	USHORT item_id, _out_ MAPPER_STRUCT_INIT_INFO **struct_init_info )
{
	STATUS	status = ERROR;
	USHORT	struct_init_index = 0;
	MAPPER_STRUCT_INIT_INFO *struct_init_info_list = NULL;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStructureInitInfo"," item_id=[%d]", item_id));

	struct_init_info_list		= f_cmi.struct_init_info;

	if(struct_init_info != NULL && struct_init_info_list != NULL)
	{
		*struct_init_info = NULL;

		for(struct_init_index=0;
			struct_init_info_list[struct_init_index].nvram_item_id != NV_LAST_ITEM_ID;
			++struct_init_index)
		{
			if(struct_init_info_list[struct_init_index].nvram_item_id == item_id)
			{
				*struct_init_info = &struct_init_info_list[struct_init_index];
				NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStructureInitInfo"," List Found"));
				status = OK;
				break;
			}
		}
	}
	else
	{
		NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"GetStructureInitInfo()",
		    " <Invalid Parameter/Source> struct_init_info=[0x%x] struct_init_info_list=[0x%x]",
			struct_init_info,struct_init_info_list));
	}

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetStructureInitInfo"," status=[%d]", status));
	return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : NewStructureAppend																							*
 *																															*
 *  Parameters   : VOID 																										*
 *																			   												*
 *  Description   : The new structure should be append at end of the EPGE-NVRAM area. Otherwise the mapper will fail to append the new structure	*
 *				in EPGE-NVRAM area. This api only call for "MAP_EVENT_NEW_STRUCTURE_APPENDED" map event.							*
 *																			   												*
 *  Returns        : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS
	NewStructureAppend(void)
{
	USHORT				nv_item_id	= 0;
	STATUS 				status		= OK;
	NVRAM_ITEM_DESCR	*tempdesc = NULL;
	MAPPER_STRUCT_INIT_INFO	struct_init_info = {0};

	nv_item_id = f_cmi.mapper->nvram_item_id;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NewStructureAppend"," nv_item_id=[%d]", nv_item_id));

	status = NVRAMMAPPER_GetDescriptorByItemID( nv_item_id, f_cmi.cur_nvdesc, &tempdesc );

	if ((tempdesc != NULL) && (status == OK))
	{
		f_cmi.new_offset += ((ULONG)tempdesc->num_elements * (ULONG)tempdesc->size);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NewStructureAppend"," new_array_size=[%d]", tempdesc->num_elements));

		struct_init_info.new_array_size 	= tempdesc->num_elements;
		struct_init_info.old_array_size 	= 0;
		struct_init_info.checksum_valid		= TRUE;
		struct_init_info.struct_resize_flag = FALSE;

		status = SetStructureInitInfo(nv_item_id,&struct_init_info);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NewStructureAppend"," Calling UpdateChecksumforNewElements"));
		/* recalculate the check-sum */
		UpdateChecksumforNewElements(&f_cmi,0);
	}

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NewStructureAppend"," status=[%d] tempdesc=[0x%x]", status, tempdesc));

	return status;
}

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : UnusedStructureAppend																						*
 *																															*
 *  Parameters   : VOID 																										*
 *																			   												*
 *  Description   : To append the unused nvram structure at end of the EPGE-NVRAM area. This API only call for 								*
 * 				"MAP_EVENT_UNUSED_STRUCTURE_APPENDED" map event. 															*
 *																			   												*
 *  Returns        : Status as OK or ERROR									   														*
 *																			   												*
 ****************************************************************************************************************************/

static STATUS
	UnusedStructureAppend(void)
{
	USHORT				nv_item_id	= 0;
	USHORT				desc_index	= 0;
	ULONG				map_offset	= 0;
	STATUS 				status		= OK;
	NVRAM_ITEM_DESCR	*tempdesc = NULL;
	MAPPER_STRUCT_INIT_INFO	struct_init_info = {0};

	nv_item_id = f_cmi.mapper->nvram_item_id;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," nv_item_id=[%d]", nv_item_id));

	map_offset = NVRAMMAPPER_GetMapOffsetForItemId(nv_item_id, f_cmi.cur_nvdesc,&desc_index);

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," map_offset=[%d] desc_index=[%d]", map_offset, desc_index));

	memcpy((f_cmi.new_nvram_start + f_cmi.new_offset), (f_cmi.old_nvram_start + f_cmi.old_offset), (size_t)(map_offset - f_cmi.new_offset));

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," memcpy new_offset=[%d] old_offset=[%d] size=[%d]",
				f_cmi.new_offset,
				f_cmi.old_offset,
				map_offset - f_cmi.new_offset));

	f_cmi.new_offset = map_offset;
	f_cmi.old_offset += map_offset - f_cmi.new_offset;

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," MAP_EVENT_UNUSED_STRUCTURE_APPENDED new_offset=[%d] old_offset=[%d]",
				f_cmi.new_offset,
				f_cmi.old_offset));

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," new_array_size=[%d]", f_cmi.mapper->new_array_size));

	struct_init_info.new_array_size 	= f_cmi.mapper->new_array_size;
	struct_init_info.old_array_size 	= 0;
	struct_init_info.checksum_valid		= TRUE;
	struct_init_info.struct_resize_flag = FALSE;

	status = SetStructureInitInfo(nv_item_id,&struct_init_info);

	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," Calling UpdateChecksumforNewElements()"));
	/* Since this mapper will modify the structure element array size, we need to recalculate the for all the elements */
	UpdateChecksumforNewElements(&f_cmi,0);

	if(status != ERROR)
	{
		status = NVRAMMAPPER_GetDescriptorByItemID(nv_item_id, f_cmi.cur_nvdesc, &tempdesc);

		if(NULL != tempdesc && status == OK)
		{
			f_cmi.new_offset +=((ULONG)tempdesc->num_elements * (ULONG)tempdesc->size);
		}
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UnusedStructureAppend"," new_offset=[%d] old_offset=[%d] status=[%d]",
				f_cmi.new_offset,
				f_cmi.old_offset,
				status));

	return status;
}

static void RefreshEntryPointItemList(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **refresh_list, _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *inseart_list)
{
    USHORT iterate          = 0;
    USHORT refresh_count    = 0;
    USHORT insert_count     = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RefreshEntryPointItemList"," <start> "));

    if ((NULL != refresh_list)&& (NULL != *refresh_list) && (NULL != (*refresh_list)->list_array))
    {
        for (insert_count = 0; insert_count < inseart_list->list_size; insert_count++)
        {
            for (/*do not initialize*/; refresh_count < (*refresh_list)->list_size; refresh_count++)
            {
                if ((*refresh_list)->list_array[refresh_count] >= inseart_list->list_array[insert_count])
                {
                    for (iterate = refresh_count; iterate<(*refresh_list)->list_size; iterate++)
                    {
                        (*refresh_list)->list_array[iterate] += 1;
                    }
                    break;
                }
            }
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RefreshEntryPointItemList"," <no items to refresh>"));
    }
}

static void InsertNewEntryPoints(_in_out_ UBYTE *new_entry_point_start, _in_ NVRAM_ITEM_DESCR *cur_itemid_desc, _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *inseart_list)
{
    USHORT iterator             = 0;
    USHORT append_index         = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," <start> "));
    for (iterator = 0; iterator < cur_itemid_desc->num_elements; iterator++)
    {
        if (inseart_list->list_array[append_index] != iterator)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," <Not match so copy the old ep of %d in new buffer>", iterator));

            memcpy((new_entry_point_start + (cur_itemid_desc->size * iterator)),
                (f_cmi.old_nvram_start+ f_cmi.old_offset), cur_itemid_desc->size);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," new_list_entry = %u,old_list_entry = %u",(new_entry_point_start + (cur_itemid_desc->size*iterator)),(f_cmi.old_nvram_start+ f_cmi.old_offset)));
            f_cmi.old_offset += cur_itemid_desc->size;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," f_cmi.old_offset = %u",f_cmi.old_offset));
        }
        else if (append_index < inseart_list->list_size)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," <Matched so don't copy at %d>", iterator));
            append_index++;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InsertNewEntryPoints"," append_index = %d", append_index));
        }
        f_cmi.new_offset += cur_itemid_desc->size;
    }
}

static void SortEntryPointItems(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **item_list)
{
    USHORT start_index = 0;
    USHORT next_index = 0;
    USHORT temp = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"SortEntryPointItems"," <sort entry point list>"));

    for (start_index = 0; start_index < ((*item_list)->list_size - 1); start_index++ )
    {
        for (next_index = start_index; next_index < ((*item_list)->list_size - 1); next_index++)
        {
            if ((*item_list)->list_array[next_index] > (*item_list)->list_array[next_index + 1])
            {
                temp = (*item_list)->list_array[next_index];
                (*item_list)->list_array[next_index] = (*item_list)->list_array[next_index + 1];
                (*item_list)->list_array[next_index + 1] = temp;
            }
        }
    }
}

static BOOLEAN IsIndexAlreadyInList(_in_ USHORT index_value, _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *item_list)
{
    USHORT  list_index = 0;
    BOOLEAN is_in_list = FALSE;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"IsIndexAlreadyInList"," <index_value =%d list_size =%d>", index_value, item_list->list_size));

    for (list_index = 0; (list_index < item_list->list_size) && (is_in_list == FALSE); list_index++)
    {
        if (item_list->list_array[list_index] == index_value)
        {
            is_in_list = TRUE;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," IsIndexAlreadyInList is_in_list =%d", is_in_list));
    return is_in_list;
}

/* Hold the newly added entry point indexes/client reset items to reset */
static void UpdateEntryPointItemList(_in_out_ MAPPER_STRUCT_ITEM_ARRAY_INFO **update_list, _in_ MAPPER_STRUCT_ITEM_ARRAY_INFO *entry_point_list)
{
    USHORT  list_index                  = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateEntryPointResetItems"," <update NV_ENTRY_POINT> list_size =[%d] list_array =[0x%x]",
        entry_point_list->list_size, entry_point_list->list_array));
    /* allocate memory */
    if (NULL == *update_list)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateEntryPointItemList"," <allocate memory for Item array info> "));
        *update_list = (MAPPER_STRUCT_ITEM_ARRAY_INFO*) APIMalloc(sizeof(MAPPER_STRUCT_ITEM_ARRAY_INFO));
        if (NULL != *update_list)
        {
            memset(*update_list, 0, sizeof(MAPPER_STRUCT_ITEM_ARRAY_INFO));
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"UpdateEntryPointResetItems()",
                " <memory allocated failed for the size %d>", sizeof(MAPPER_STRUCT_ITEM_ARRAY_INFO)));
        }
    }

    if (*update_list!= NULL)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EPM: UpdateEntryPointResetItems"," <Reallocate memory> "));

        (*update_list)->list_array = (USHORT*) APIRealloc((*update_list)->list_array, sizeof(USHORT)* entry_point_list->list_size);
        if (NULL == (*update_list)->list_array)
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"EPM: UpdateEntryPointResetItems()"," <memory allocated failed for the size %d>", sizeof(USHORT)* entry_point_list->list_size));
        }
    }

    if ((NULL != *update_list) && (NULL != (*update_list)->list_array))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EPM: UpdateEntryPointResetItems"," <memory allocated not NULL>"));

        for (list_index = 0; list_index < entry_point_list->list_size; list_index++)
        {
            if (FALSE == IsIndexAlreadyInList(entry_point_list->list_array[list_index], *update_list))
            {
                (*update_list)->list_array[(*update_list)->list_size] = entry_point_list->list_array[list_index];
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateEntryPointResetItems list[index] = %d ",entry_point_list->list_array[list_index]));
                (*update_list)->list_size++;
            }
        }
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateEntryPointResetItems list_size = %d ",(*update_list)->list_size));

        SortEntryPointItems(update_list);
    }
}

static STATUS RefreshStartupEntryPointIndex(void)
{
    STATUS status = OK;
    USHORT startup_index                        = 0;
    MAPPER_STRUCT_INIT_INFO *struct_init_info   = NULL;
    MAPPER_STRUCT_ITEM_ARRAY_INFO *refresh_list = NULL;
    MAPPER_STRUCT_ITEM_ARRAY_INFO startup_eplist= {0};
    NVRAM_GENERAL_SETTINGS general_settings     = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RefreshStartupEntryPointIndex"," <start> "));

    GetStructureInitInfo(NV_ENTRY_POINT, &struct_init_info);

    if (NULL != struct_init_info->array_change_info)
    {
        status = NVRAM_GetGeneralSettings(&general_settings);
        if (OK == status)
        {
            startup_index               = general_settings.startup_entry_point_index;

            refresh_list                = &startup_eplist;
            refresh_list->list_array    = &startup_index;
            refresh_list->list_size     = 1;

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RefreshStartupEntryPointIndex"," <startup_entry_point_index = [%d]>", general_settings.startup_entry_point_index));

            RefreshEntryPointItemList(&refresh_list, struct_init_info->array_change_info);

            general_settings.startup_entry_point_index = (UBYTE) refresh_list->list_array[0];
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RefreshStartupEntryPointIndex"," <after fresh startup_entry_point_index = [%d]>", general_settings.startup_entry_point_index));
            status = NVRAM_PutGeneralSettings(&general_settings);
        }
    }
    return status;
}

static STATUS EnhancedFavouriteMapper(_in_ NVRAM_MAPPER_INFO *pst_mapinfo)
{
    STATUS status = OK;
    USHORT fav_index = 0;
    USHORT user_index = 0;
    USHORT fav_new_index = 0;
    USHORT *user_fav_cnt = NULL;
    USHORT user_max_fav = 0;
    NVRAM_FAVORITE_CHANNEL nv_fav_ch = {0};
    UBYTE *enh_fav_buffer = NULL;
    UBYTE *new_nv_fav_ch = NULL;
    USHORT src_offset = 0;
    USHORT dest_offset = 0;
    USHORT max_fav_supported = 0;
    USHORT user_id = 0;
    NVRAM_ITEM_DESCR *user_nv_desc = NULL;
    NVRAM_ITEM_DESCR *new_fav_nv_desc = NULL;

    ULONG fav_item_offset = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper"));

    NVRAMMAPPER_GetDescriptorByItemID(NV_USER,pst_mapinfo->cur_nvdesc,&user_nv_desc);
    NVRAMMAPPER_GetDescriptorByItemID(NV_FAVORITE_CHANNEL, pst_mapinfo->cur_nvdesc, &new_fav_nv_desc);

    user_fav_cnt = (USHORT *)APIMalloc((size_t)((user_nv_desc->num_elements + 1)*sizeof(USHORT)));

    /*
     * Allocate the memory only for favourite structure size. since that, exclude the
     * check-sum bye in memory allocation.
     */
    enh_fav_buffer = (UBYTE*)APIMalloc((size_t)(new_fav_nv_desc->size - 1));

    if (NULL != user_fav_cnt && NULL != enh_fav_buffer)
    {
        memset((void*)user_fav_cnt,
            0x00, ((user_nv_desc->num_elements + 1)*sizeof(USHORT)));
        memset((void*)enh_fav_buffer,0x00, (new_fav_nv_desc->size - 1));

        fav_item_offset = NVRAMMAPPER_GetMapOffsetForItemId(NV_FAVORITE_CHANNEL,
                            pst_mapinfo->cur_nvdesc, &fav_index);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper: fav_offset[%d]",
            fav_item_offset));

        /* Jump to new favouite channels starting pointer */
        new_nv_fav_ch = (pst_mapinfo->new_nvram_start + (fav_item_offset + 1));

        /*Calculate max num favourite supported*/
        max_fav_supported = (new_fav_nv_desc->size - NVRAM_BYTE)/NVRAM_FAVORITE_CHANNEL_STRUCT_SZ;
        user_max_fav = GetUserMaxNumOfFavServices(pst_mapinfo->cur_nvdesc);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper: new_offset[%d] max_fav_supported[%d] user_max_fav[%d]",
            fav_item_offset, max_fav_supported, user_max_fav));

        for (fav_index = 0; fav_index < max_fav_supported; ++fav_index)
        {
            NVRAM_COPY (&(nv_fav_ch.pseudo_ch), (new_nv_fav_ch+src_offset), src_offset, NVRAM_SHORT);
            NVRAM_COPY (&(nv_fav_ch.user_id), (new_nv_fav_ch+src_offset), src_offset, NVRAM_BYTE);

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper: fav_index[%d] user_id[%d] chan_num[%d]",
                fav_index, nv_fav_ch.user_id, nv_fav_ch.pseudo_ch));

            if (nv_fav_ch.user_id != ILLEGAL_USER_ID &&
                nv_fav_ch.pseudo_ch != 0)
            {
                if (nv_fav_ch.user_id == ALL_USER_ID)
                {
                    if (user_fav_cnt[user_id] < user_max_fav)
                    {
                        nv_fav_ch.user_id = user_id;
                    }
                    else
                    {
                       /*
                        * As per the enhanced favourite, all user should not be used.so, existing
                        * data need to be map with user0,user1..etc.
                        */
                        ++user_id;
                        nv_fav_ch.user_id = user_id;
                    }
                }
                fav_new_index = (nv_fav_ch.user_id * user_max_fav) + user_fav_cnt[nv_fav_ch.user_id];
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper: new_fav_index[%d]",
                    fav_new_index));
                dest_offset = (NVRAM_FAVORITE_CHANNEL_STRUCT_SZ * fav_new_index);
                NVRAM_COPY (enh_fav_buffer+dest_offset, &(nv_fav_ch.pseudo_ch), dest_offset, NVRAM_SHORT);
                NVRAM_COPY (enh_fav_buffer+dest_offset, &(nv_fav_ch.user_id), dest_offset, NVRAM_BYTE);
                ++user_fav_cnt[nv_fav_ch.user_id];
            }
        }

        /* To reset the default values in empty slot*/
        nv_fav_ch.pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
        nv_fav_ch.user_id = (UBYTE)ILLEGAL_USER_ID;

        for (user_index = 0; user_index < user_nv_desc->num_elements; ++user_index)
        {
            fav_new_index = (user_index * user_max_fav) + user_fav_cnt[user_index];
            dest_offset = (NVRAM_FAVORITE_CHANNEL_STRUCT_SZ * fav_new_index);

            for (fav_index = user_fav_cnt[user_index]; fav_index < user_max_fav; ++fav_index)
            {
                NVRAM_COPY (enh_fav_buffer+dest_offset, &(nv_fav_ch.pseudo_ch), dest_offset, NVRAM_SHORT);
                NVRAM_COPY (enh_fav_buffer+dest_offset, &(nv_fav_ch.user_id), dest_offset, NVRAM_BYTE);
            }
        }
        /* copy the modified favourite data into new buffer */
        memcpy((void*)new_nv_fav_ch, (void*)enh_fav_buffer, (new_fav_nv_desc->size - 1));

    }
    else
    {
        status = ERROR;
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"EnhancedFavouriteMapper"," <memory allocated failed>"));
    }

    if (NULL != user_fav_cnt)
        APIFree((void*)user_fav_cnt);

    if (NULL != enh_fav_buffer)
        APIFree((void*)enh_fav_buffer);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"EnhancedFavouriteMapper@return status[%d]", status));

    return status;
}

/* Get user maximum favourite supported */
static USHORT GetUserMaxNumOfFavServices(_in_ NVRAM_ITEM_DESCR *nv_desc_array)
{
    USHORT max_user_fav = 0;
    NVRAM_ITEM_DESCR *user_nv_desc = NULL;
    NVRAM_ITEM_DESCR *fav_nv_desc = NULL;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetUserMaxNumOfFavServices"));

    NVRAMMAPPER_GetDescriptorByItemID(NV_USER,nv_desc_array,&user_nv_desc);
    NVRAMMAPPER_GetDescriptorByItemID(NV_FAVORITE_CHANNEL,nv_desc_array,&fav_nv_desc);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetUserMaxNumOfFavServices: user_cnt[%d] fav_cnt[%d]",
        user_nv_desc->num_elements, (fav_nv_desc->size - 1)/(NVRAM_FAVORITE_CHANNEL_STRUCT_SZ)));

    max_user_fav = ((fav_nv_desc->size - NVRAM_BYTE) / NVRAM_FAVORITE_CHANNEL_STRUCT_SZ) / user_nv_desc->num_elements;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetUserMaxNumOfFavServices: max_fav_user[%d]",
        max_user_fav));

    return max_user_fav;
}

#endif /* FEATURE_EPGE_NVRAM_MAPPER */

