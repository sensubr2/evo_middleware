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
*  Task/Module Name    :  NVRAM Module										  *
*  File Name		   :  NvramMapper.h										  *
*  Author			   :  Sujal Nalawade  									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with Nvram						  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.0  $$Author:   surendras  $$Date:   Jul 02 2007 17:46:38  $ *
*																			  *
******************************************************************************/

#ifndef _NVRAMMAPPER_H_
#define _NVRAMMAPPER_H_

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
#if 0
/******** NVRAM related configs needed for NVRAM Mapper *********/
/* Defines */

typedef enum
    _NM_MAP_TYPE
    {
        NONJEPG_TO_JAVA_MAPPER=0,	/* 0 */
        JAVA_TO_JAVA_MAPPER,		/* 1 */
		LEGACYJAVA_TO_JAVA_MAPPER	/* 2 */ /* say Legacy JAVA (could be Engine2.5 or Engine3.1)*/
    } NM_MAP_TYPE;

typedef enum
    _NM_MAP_EVENT
    {
		MAP_EVENT_CHANGE_IN_ARRAY_SIZE = 0,         /* 0 */
		MAP_EVENT_CHANGE_IN_STRUCTURE,              /* 1 */
		MAP_EVENT_NEW_STRUCTURE_APPENDED,           /* 2 */
		MAP_EVENT_RESET_TO_DEFAULT,                 /* 3 */
		MAP_EVENT_UNUSED_STRUCTURE_APPENDED,        /* 4 */
		MAP_EVENT_STRUCT_RESIZE,                    /* 5 */
		MAP_EVENT_CHANGE_IN_ARRAY_SIZE_AND_REORDER  /* 6 */
	} NM_MAP_EVENT;
#endif

/* Mapper version defines */
typedef enum _GENERIC_MAPPE_VALUES
{
    GENERIC_MAPPER_VALUE_INITIAL = 6000,
    GENERIC_MAPPER_VALUE_1,     /* Mapper for re-writing NVRAM ONS checksum */
    GENERIC_MAPPER_VALUE_2,     /* Mapper for setting aspect ratio in display_type */
    GENERIC_MAPPER_VALUE_3,     /* Mapper for setting front_end_type */
    GENERIC_MAPPER_VALUE_4,     /* Mapper for setting startup_entry_point_index */
    GENERIC_MAPPER_VALUE_5,     /* Mapper for system settings */
    GENERIC_MAPPER_VALUE_6,     /* Mapper for copying PPV history from PVR nvram area to DVRLITE nvram area */
    GENERIC_MAPPER_VALUE_7,     /* Mapper for converting the GROUP source mask, if set in GlobalSearch history to the new
                                   member. */

    GENERIC_MAPPER_VALUE_MAX    /* Add all enums above MAX value */
} GENERIC_MAPPE_VALUES;

/* Add new value above and change the current value to the new macro defined */
#define GENERIC_MAPPER_VALUE_CURRENT (GENERIC_MAPPER_VALUE_MAX - 1)

/* To retain the hacks done in previous legacy nvrammapper */
#define PREV_CLIENT_UPDATE_NVRAM_AUDIO_CONTROL_VERSION	(1)
#define PREV_CLIENT_UPDATE_NVRAM_PARAMS_VERSION			(5)
#define PREV_CLIENT_UPDATE_NVRAM_PARAMS_VERSION_COSHIP  (4)


#define NVRAM_FAVORITE_CHANNEL_STRUCT_SZ      				 (NVRAM_SHORT + NVRAM_BYTE)
/*
 * Important notes:
 *	We have assumed that the BISS word length won't change. If it's require to changes the BISS word length, then the mapper won't work.
 */
#define BISS_CONFIG_STRUCT_SZ							((NVRAM_SHORT * 3) \
													+ (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH))
#define NVRAM_REMOTE_BOOK_CONFIG_STRUCT_SZ				((NVRAM_LONG) + (NVRAM_SHORT))

#define NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_STRUCT_SZ       (NVRAM_SHORT * 3)

/*****************************Struture typedef***********************************/

/*
 * 1. start_offset (with respect to the structure)
 *		- from which points the mapper wants to insert/delete the data from epg_nvram.
 * 2. raw_element_size
 *		- array element size[to identify the datatype of the elements].
 * 3. num_elements_required
 *		- how many elements wants to insert/delete from above specified points.
 *			-Positive number (+) represent to insert the data
 *			- Negative number (-) represent to delete the data Ex: -10
 * 4. default_value
 *		- inserted bytes filled with this default value.
 *-----------------------------------------------------------------------------------
 * Example Data:
 *
 * typedef struct
 *  	_NVRAM_BOOKED_PROGRAM
 *	{
 *		UBYTE		  _inuse_and_checksum;
 *		USHORT		  booking_status;
 *		UBYTE		  event_name[32];
 *	} NVRAM_BOOKED_PROGRAM;
 *
 * If you like to extend the event_name length from 32 to 65,
 *  		the "MAPPER_STRUCT_RESIZE_INFO BookedProgramEditData={35,1,33,0x00}"

 * If you like to modify the event_name length from 32 to 20,
 *  		the "MAPPER_STRUCT_RESIZE_INFO BookedProgramEditData={35,1,-12,0x00}"
 *
 */

typedef struct _MAPPER_STRUCT_INIT_INFO
{
	USHORT	nvram_item_id;		/* Nvram item ID */
	USHORT	old_array_size;		/* Old array size of nvram_item_id */
	USHORT	new_array_size;		/* New array size of nvram_item_id */
	BOOLEAN	item_changed;		/* item_changed is set to TRUE, when the same nvram_item_id is used in multiple mapper */
	BOOLEAN	struct_resize_flag;	/* struct_resize_flag is set to TRUE on MAP_EVENT_STRUCT_RESIZE event in mapper */
	BOOLEAN checksum_valid;		/* Hold the check_sum status of nvram_item_id */
    MAPPER_STRUCT_ITEM_ARRAY_INFO *array_change_info; /* inseart itme index of ENTRY_POINT */
}MAPPER_STRUCT_INIT_INFO;

/* structure for current nvram mapper information */
typedef struct _NVRAM_MAPPER_INFO
{
    UBYTE   				*old_nvram_start;
	UBYTE   				*new_nvram_start;
	MAPPER				*mapper;
	NVRAM_ITEM_DESCR 	*cur_nvdesc;
	NVRAM_ITEM_DESCR 	*pre_nvdesc;
	ULONG 				old_offset;
	ULONG 				new_offset;
	UBYTE				max_mappers;
	NVRAM_VERSION 		new_nvram_version; /* which is present is RAM as of now*/
	NVRAM_RESET_SETTINGS	client_reset_items[NV_MAX_ITEM];
	MAPPER_STRUCT_INIT_INFO	*struct_init_info;
} NVRAM_MAPPER_INFO;


/****************Functions Internal To AppEngine ******************************/

BOOLEAN NONJEPGNVMAPPER_ConfirmNONJEPG (_in_out_ NVRAM_VERSION* pst_nv_version);

/****************************************************************************************************************************
 *																			 											    *
 *  Function Name : NVRAMMAPPER_StartProcess																				*
 *																															*
 *  Description   : Function used to initialize the mapping parameters and	  												*
 *					start the	mapping process																				*
 * Parameters	  : 	1>  nv_version : Current box verion of nnvram														*
 *						2>  check_for_non_jepg  :  input for nvrammapper to chek for non jepg mapper						*
 *																															*
 *	  																														*
 *  Returns       : On Status OK, nvram is mapped to current client version
 *					else ERROR, if mapper not found.
 *																			  												*
 ****************************************************************************************************************************/

STATUS
	NVRAMMAPPER_StartProcess(_in_ NVRAM_VERSION* nv_version, _in_ UBYTE check_for_non_jepg);

/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : NVRAMMAPPER_CopyOldNvramDataToLocalCache																			  *
 *																															  *
 *  Description   : Copies the old nvram data into RAM locattion for mapping
 *
 *  Parameters    : void
 *																															  *
 *  Returns       : On successful copy return OK, else ERROR
 *																			 												  *
 *****************************************************************************************************************************/

STATUS NVRAMMAPPER_CopyOldNvramDataToLocalCache(void);

/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : NONJEPGNVMAPPER_DoMapping																			  *
 *																															  *
 *  Description   : Does mapping for Non-JEPG(could be cepg or 3rd party)
 *  Parameters    : NVRAM_MAPPER_INFO - which has all the info about mapper
 *																															  *
 *  Returns       : Return Ok on succesful mapping else ERROR.											 														  *
 *																			 												  *
 *****************************************************************************************************************************/

STATUS
	NONJEPGNVMAPPER_DoMapping (_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);

/*****************************************************************************************************************************
 *																			  												  *
 *  Function Name : NVRAMMAPPER_GetMapOffsetForItemId																			  *
 *																															  *
 *  Description   : Give u the offset and index of the nvram_decriptor for given item id
 *  Parameters    : 	1>  item_id : For which u want descriptor and offset																		  *
 *				2>  nvram_descriptor  :  nvram_descriptor array from which exact decripto is retuned by matching the item id																			  *
 *				3>  nvram_index - index of the current descripto array.																			  					  *
 *																															  *
 *  Returns       : Return offset on success, else 0
 *																			 												  *
 *****************************************************************************************************************************/

ULONG
	NVRAMMAPPER_GetMapOffsetForItemId(_in_ NVRAM_ITEM_ID item_id, _in_ NVRAM_ITEM_DESCR *nvram_descriptor, _in_out_ USHORT *nvram_index);


/****************************************************************************************************************************
 *																			   												*
 *  Function Name : NVRAMMAPPER_GetNvramTotalSize																							*
 *																															*
 *  Parameters    : 1>NVRAM_ITEM_DESCR - for which we need the total size																								*
 *																												*
 *																			   													*																															*
 *  Description   : Calculates the total size of the given descriptor *
 *																			   												*								   													*
 *  Returns       : returns total size									   														*
 *																			   												*
 ****************************************************************************************************************************/

ULONG
	NVRAMMAPPER_GetNvramTotalSize(_in_ NVRAM_ITEM_DESCR *nvram_descriptor);

/****************************************************************************************************************************
 *																			   												*
 *  Function Name : NVRAMMAPPER_FindNvramBufferOffset																			*
 *																															*
 *  Parameters    : 1> item_id 			- to identify which item offset																				*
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
					_in_out_ ULONG 	*item_offset );

/****************************************************************************************************
 *																			   						*
 *  Function Name : NVRAMMAPPER_GetDescriptorByItemID                                               *
 *                                                                                                  *
 *  Description   : Get the specific nvram item description                                         *
 *                                                                                                  *
 *  Parameters    : 1> item_id 			- to identify which item offset								*
 *				    2> nvram_descriptor_array	- Nvram items description array.                    *
 *				    3> nvram_descriptor    - Item description.                                      *
 *																			   						*
 *  Returns       : Status as OK or ERROR									   						*
 ****************************************************************************************************/

STATUS NVRAMMAPPER_GetDescriptorByItemID(_in_ NVRAM_ITEM_ID item_id,
    _in_ NVRAM_ITEM_DESCR *nvram_descriptor_array, _out_ NVRAM_ITEM_DESCR **nvram_descriptor);


/*****************************************************************************
* Function Name :   ENGNVMAPPER_Run
* Description   :   Runs the generic NVRAM mapper which will be common across
*                   multiple projects.
*
* Parameters    :   BOOLEAN - first_time_boot
*                           TRUE if box is booting very first time
*                           FALSE otherwise
*
* Returns       :   STATUS - if not OK, Error in running mapper
*****************************************************************************/
STATUS ENGNVMAPPER_Run(BOOLEAN first_time_boot);

#endif
#endif  /* _NVRAMMAPPER_H_ */

