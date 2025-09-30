/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 
#include "systemconfig.h"
#include "atmlib_api.h"
#include <string.h>

/* project include files */
#include "dpg_clash_groups.h"
#include "dpg_parser.h"

#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_HANDLE_SEQ_NUM				0xffffffffU
#define BUNDLE_POOL_SIZE	2U

#define DEFAULT_MAX_CLASH_GROUPS_IN_BREAK		100U
#define DEFAULT_MAX_CLASH_GROUPS_OBJECTS		4U

typedef struct DPG_CLASH_GROUPS_BUNDLE_
{
	uint16_t	*pGroup_id_array;
	uint8_t		*pCount_array; 
	uint8_t		num_groups;
	uint16_t	break_id; 
}DPG_CLASH_GROUPS_BUNDLE; 

typedef struct DPG_CLASH_GROUPS_CLASS_ DPG_CLASH_GROUPS_CLASS;
struct DPG_CLASH_GROUPS_CLASS_
{
	DPG_CLASH_GROUPS_BUNDLE	bundle_pool[BUNDLE_POOL_SIZE];
	DPG_CLASH_GROUPS_BUNDLE	*master_bundle;
	DPG_CLASH_GROUPS_BUNDLE	*test_bundle;

	ATM_COMMON_HANDLE		clash_groups_handle; /* cursor */
	ATM_COMMON_HANDLE		context_handle;
	DPG_CLASH_GROUPS_CLASS	*relative_group;
	bool					is_in_the_same_break;
};


/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static DPG_CLASH_GROUPS_CLASS *pObjArray;
static uint32_t MaxClashGroupsInBreak = 0U;	
static uint32_t MaxClashGroupsObjects = 0U;	
/* memman allocators */
static MEMMAN_API_Allocator *pClashGroupIdAllocator = NULL;
static MEMMAN_API_Allocator *pClashGroupCountAllocator = NULL;
static MEMMAN_API_Allocator *pClashGroupObjectAllocator = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static DPG_CLASH_GROUPS_CLASS* FindClashGroupsObject(ATM_COMMON_HANDLE	clash_groups_handle);
static DPG_CLASH_GROUPS_CLASS* GetNewClashGroupsObject(void);
static DPG_CLASH_GROUPS_CLASS* FindRelativeClashGroupsObject(const DPG_CLASH_GROUPS_CLASS	*obj);


static bool FindGroup(const DPG_CLASH_GROUPS_BUNDLE	*bundle, 
					  uint16_t					group_id, 
					  uint8_t					max_index, 
					  uint8_t					*group_index);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void DPG_CLASH_GROUPS_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_Init)
	uint8_t i;
	SYSTEM_STATUS	status = DPG_STATUS_OK;
	SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start open file");

	/* read values from config */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	
	
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_CLASH_GROUPS_OBJECTS",
										  &MaxClashGroupsObjects);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_CLASH_GROUPS_OBJECTS from config, using default ");
		MaxClashGroupsObjects = DEFAULT_MAX_CLASH_GROUPS_OBJECTS;
	}	
	
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_CLASH_GROUPS_IN_BREAK",
										  &MaxClashGroupsInBreak);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_CLASH_GROUPS_IN_BREAK from config, using default ");
		MaxClashGroupsInBreak = DEFAULT_MAX_CLASH_GROUPS_IN_BREAK;
	}	
	
	ATM_LOG_LOW_REPORT_0("set dpg clash group memory");
	pClashGroupObjectAllocator = MEMMAN_API_CreateAllocatorP(

										ATMLIB_GetMemPool(),

										( (uint32_t)sizeof(DPG_CLASH_GROUPS_CLASS)*MaxClashGroupsObjects),

										1U, 0U);	
	
	ATM_XERR_CHECK_RAISE(pClashGroupObjectAllocator != NULL, status, ATM_STATUS_ERROR);											
	
	pClashGroupIdAllocator = MEMMAN_API_CreateAllocatorP(

										ATMLIB_GetMemPool(),

										( (uint32_t)sizeof(uint16_t) * MaxClashGroupsInBreak ),

										MaxClashGroupsObjects * BUNDLE_POOL_SIZE, 0U);

	ATM_XERR_CHECK_RAISE(pClashGroupIdAllocator != NULL, status, ATM_STATUS_ERROR);	

	pClashGroupCountAllocator = MEMMAN_API_CreateAllocatorP(

										ATMLIB_GetMemPool(),

										(sizeof(uint8_t) * MaxClashGroupsInBreak ),

										MaxClashGroupsObjects * BUNDLE_POOL_SIZE, 0U);

	ATM_XERR_CHECK_RAISE(pClashGroupCountAllocator != NULL, status, ATM_STATUS_ERROR);		
	
	pObjArray = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pClashGroupObjectAllocator);
	ATM_XERR_CHECK_RAISE(pObjArray != NULL, status, ATM_STATUS_ERROR);
	
	for (i=0u; i<MaxClashGroupsObjects; i++)
	{
		pObjArray[i].clash_groups_handle = ATM_COMMON_HANDLE_INVALID;
		pObjArray[i].bundle_pool[0].pGroup_id_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pClashGroupIdAllocator);
		ATM_XERR_CHECK_RAISE(pObjArray[i].bundle_pool[0].pGroup_id_array != NULL, status, ATM_STATUS_ERROR);
		pObjArray[i].bundle_pool[0].pCount_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pClashGroupCountAllocator);
		ATM_XERR_CHECK_RAISE(pObjArray[i].bundle_pool[0].pCount_array != NULL, status, ATM_STATUS_ERROR);
		pObjArray[i].bundle_pool[1].pGroup_id_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pClashGroupIdAllocator);
		ATM_XERR_CHECK_RAISE(pObjArray[i].bundle_pool[1].pGroup_id_array != NULL, status, ATM_STATUS_ERROR);
		pObjArray[i].bundle_pool[1].pCount_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pClashGroupCountAllocator);		
		ATM_XERR_CHECK_RAISE(pObjArray[i].bundle_pool[1].pCount_array != NULL, status, ATM_STATUS_ERROR);
	}

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
        (void)SYSTEMCONFIG_CloseFile(file_handle);
	}
	return;		
}
/*===========================================================================*/
void DPG_CLASH_GROUPS_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_Term)
    uint32_t i;

	ATM_LOG_LOW_REPORT_0("Enter");	
	
	for (i=0u; i<MaxClashGroupsObjects; i++) 
	{
		if ( pObjArray[i].bundle_pool[0].pGroup_id_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pClashGroupIdAllocator, (void*)(pObjArray[i].bundle_pool[0].pGroup_id_array));	
		}	
		if ( pObjArray[i].bundle_pool[0].pCount_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pClashGroupCountAllocator, (void*)(pObjArray[i].bundle_pool[0].pCount_array));	
		}	
		if ( pObjArray[i].bundle_pool[1].pGroup_id_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pClashGroupIdAllocator, (void*)(pObjArray[i].bundle_pool[0].pGroup_id_array));	
		}	
		if ( pObjArray[i].bundle_pool[1].pCount_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pClashGroupCountAllocator, (void*)(pObjArray[i].bundle_pool[0].pCount_array));	
		}			

	}
	
	if ( pObjArray != NULL )
	{
		(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pClashGroupObjectAllocator, (void*)(pObjArray));	
	}		
	if (pClashGroupIdAllocator != NULL)
	{
		(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pClashGroupIdAllocator);
		pClashGroupIdAllocator = NULL;
	}	
	if (pClashGroupCountAllocator != NULL)
	{
		(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pClashGroupCountAllocator);
		pClashGroupCountAllocator = NULL;
	}		
	if (pClashGroupObjectAllocator != NULL)
	{
		(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pClashGroupObjectAllocator);
		pClashGroupObjectAllocator = NULL;
	}	
	
	MaxClashGroupsInBreak = 0U;	
	MaxClashGroupsObjects = 0U;		
}
/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_CreateGroups(ATM_COMMON_HANDLE	*clash_groups_handle,
											ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_CreateGroups)
	static uint32_t			handle_seq_num = 1U; 
	DPG_CLASH_GROUPS_CLASS	*obj;
	SYSTEM_STATUS			status = DPG_STATUS_OK;

	obj = GetNewClashGroupsObject();
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_ERROR);

	if(handle_seq_num == MAX_HANDLE_SEQ_NUM)
	{	/*if we've reached the max seq num, reset the seq_nem*/
		handle_seq_num = 1U;
	}
	*clash_groups_handle = (ATM_COMMON_HANDLE)handle_seq_num;
	handle_seq_num++;	

	obj->clash_groups_handle = *clash_groups_handle;
	obj->context_handle		 = context_handle;
	obj->master_bundle		 = &(obj->bundle_pool[0]);
	obj->test_bundle		 = &(obj->bundle_pool[1]);

	obj->master_bundle->num_groups = 0U;
	obj->master_bundle->break_id  = 0U;

	obj->is_in_the_same_break = false;
	obj->relative_group = FindRelativeClashGroupsObject(obj);
	if (obj->relative_group != NULL)
	{
		obj->relative_group->relative_group = obj;
	}
		
	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_DestroyGroups(ATM_COMMON_HANDLE clash_groups_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_DestroyGroups)
	DPG_CLASH_GROUPS_CLASS *obj;
	uint8_t i;
    errno_t rc;
    SYSTEM_STATUS status = DPG_STATUS_OK;

	obj = FindClashGroupsObject(clash_groups_handle);
	if (obj != NULL)
	{
		ATM_LOG_LOW_REPORT_0("reset dpg clash group datastructure to default value");
		obj->clash_groups_handle 			= ATM_COMMON_HANDLE_INVALID;
		obj->context_handle 					= ATM_COMMON_HANDLE_INVALID;		

		for (i=0U; i<BUNDLE_POOL_SIZE; i++)
		{
			obj->bundle_pool[i].num_groups 	= 0U;
			obj->bundle_pool[i].break_id 		= 0U;		
            rc = memset_s (obj->bundle_pool[i].pGroup_id_array, (sizeof(uint16_t) * MaxClashGroupsInBreak ),
                           0U,(sizeof(uint16_t) * MaxClashGroupsInBreak ));
            ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);

            rc = memset_s (obj->bundle_pool[i].pCount_array, (sizeof(uint8_t) * MaxClashGroupsInBreak ),
                           0U,(sizeof(uint8_t) * MaxClashGroupsInBreak ));
            ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);
		}

		if (obj->relative_group != NULL)
		{
			obj->relative_group->is_in_the_same_break = false;
			obj->relative_group->relative_group = NULL;
		}
	}

    ATM_EXIT_POINT
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_BeginTransaction(ATM_COMMON_HANDLE clash_groups_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_BeginTransaction)
	SYSTEM_STATUS			status = DPG_STATUS_OK;
	DPG_CLASH_GROUPS_CLASS	*obj;
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("clash_groups_handle: 0x%x", clash_groups_handle);
	obj = FindClashGroupsObject(clash_groups_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
	/*copy master to test*/
	obj->test_bundle->num_groups = obj->master_bundle->num_groups;
	obj->test_bundle->break_id = obj->master_bundle->break_id;
    rc = memcpy_s(obj->test_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak, obj->master_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak);
    ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);
    rc = memcpy_s(obj->test_bundle->pCount_array, sizeof(uint8_t)*MaxClashGroupsInBreak, obj->master_bundle->pCount_array, sizeof(uint8_t)*MaxClashGroupsInBreak);
    ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);

	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_EndTransaction(ATM_COMMON_HANDLE	clash_groups_handle,
											  bool				to_commit)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_EndTransaction)
	SYSTEM_STATUS			status = DPG_STATUS_OK;
	DPG_CLASH_GROUPS_CLASS	*obj;
	DPG_CLASH_GROUPS_BUNDLE	*temp;
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("clash_groups_handle: 0x%x", clash_groups_handle);
	ATM_XJMP_GO_S(to_commit == true);
	obj = FindClashGroupsObject(clash_groups_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);

	/* swap master and test */
	temp = obj->test_bundle;
	obj->test_bundle = obj->master_bundle;
	obj->master_bundle = temp;

	if (obj->is_in_the_same_break == true)
	{	/* copy master to relative */
		obj->relative_group->master_bundle->num_groups = obj->master_bundle->num_groups;
		obj->relative_group->master_bundle->break_id = obj->master_bundle->break_id;
        rc = memcpy_s(obj->relative_group->master_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak,
                      obj->master_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak);
        ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);

        rc = memcpy_s(obj->relative_group->master_bundle->pCount_array, sizeof(uint16_t)*MaxClashGroupsInBreak,
                      obj->master_bundle->pCount_array, sizeof(uint8_t)*MaxClashGroupsInBreak);
        ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);
    }

	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_AddClashDescriptor(ATM_COMMON_HANDLE	clash_groups_handle,
												  uint16_t			break_id,
												  uint16_t			descriptor_length,
												  const uint8_t			*clash_descriptor)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_AddClashDescriptor)
	SYSTEM_STATUS			status = DPG_STATUS_OK;
	DPG_CLASH_GROUPS_CLASS	*obj;
	uint16_t				group_id;
	uint8_t					start_num_groups;
	bool					is_found;
	uint16_t				pos = 0U;
	uint16_t				single_descriptor_length;
	uint16_t				single_descriptor_pos = 0U;
	uint8_t					i;
    errno_t                 rc;

	ATM_LOG_LOW_REPORT_3("clash_groups_handle: 0x%x, break_id: %d, descriptor_length: %d", clash_groups_handle, break_id, descriptor_length);
	ATM_XJMP_GO_S(descriptor_length > 1u);
	
	obj = FindClashGroupsObject(clash_groups_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(clash_descriptor[0U], DPG_PARSER_CLASH_DESCRIPTOR_TAG, status, DPG_STATUS_INVALID_PARAMS);

	if (break_id != obj->test_bundle->break_id)
	{	/* new break */
		if ( (obj->relative_group != NULL) && 
			 (obj->relative_group->master_bundle->break_id == break_id) )
		{
			obj->test_bundle->num_groups = obj->relative_group->master_bundle->num_groups;
			obj->test_bundle->break_id = obj->relative_group->master_bundle->break_id;
            rc = memcpy_s(obj->test_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak,
                          obj->relative_group->master_bundle->pGroup_id_array, sizeof(uint16_t)*MaxClashGroupsInBreak);
            ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);

            rc = memcpy_s(obj->test_bundle->pCount_array, sizeof(uint8_t)*MaxClashGroupsInBreak,
                        obj->relative_group->master_bundle->pCount_array, sizeof(uint8_t)*MaxClashGroupsInBreak);		
            ATM_XERR_CHECK_RAISE(rc == EOK, status, DPG_STATUS_ERROR);

			obj->is_in_the_same_break = true;
			obj->relative_group->is_in_the_same_break = true;
		}
		else
		{
			if (obj->relative_group != NULL){
				obj->relative_group->is_in_the_same_break = false;
			}
			obj->is_in_the_same_break = false;
			obj->test_bundle->break_id = break_id;
			obj->test_bundle->num_groups = 0U;
		}
	}

	start_num_groups = obj->test_bundle->num_groups;
	while (pos < descriptor_length)
	{	
		pos+=2U;
		single_descriptor_pos = 0U;
		single_descriptor_length = clash_descriptor[pos-1U];
		while (single_descriptor_pos < single_descriptor_length)
		{
			/* read from descriptor */
			group_id = (uint16_t)(((uint16_t)clash_descriptor[pos]) << 4U) +
					   ((((uint16_t)clash_descriptor[pos+1u]) >> 4U) & 0x0fU);
			pos += 2U;
			single_descriptor_pos += 2U; 
			is_found = FindGroup(obj->test_bundle, group_id, start_num_groups, &i);
			if (is_found == true)
			{
				obj->test_bundle->pCount_array[i] += 1u;
			}
			else
			{	/* new grup */
				i = obj->test_bundle->num_groups;
				obj->test_bundle->pGroup_id_array[i] = group_id;
				obj->test_bundle->pCount_array[i] = 1U;
				obj->test_bundle->num_groups += 1U;
			}
		}
	}

	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CLASH_GROUPS_TestClashDescriptor(ATM_COMMON_HANDLE	clash_groups_handle,
												   uint16_t				break_id,
												   uint16_t				descriptor_length,
												   const uint8_t				*clash_descriptor,
												   bool					*is_clashed)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CLASH_GROUPS_TestClashDescriptor)
	SYSTEM_STATUS			status = DPG_STATUS_OK;
	DPG_CLASH_GROUPS_CLASS	*obj;
	uint16_t				group_id;
	uint8_t					max_count;
	bool					is_found;
	uint16_t				pos = 0U;
	uint16_t				single_descriptor_length;
	uint16_t				single_descriptor_pos = 0U;
	uint8_t					i;
	
	ATM_LOG_LOW_REPORT_3("clash_groups_handle: 0x%x, break_id: %d, descriptor_length: %d", clash_groups_handle, break_id, descriptor_length);
	*is_clashed = false;
	ATM_XJMP_GO_S(descriptor_length > 1u);

	obj = FindClashGroupsObject(clash_groups_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(clash_descriptor[0U], DPG_PARSER_CLASH_DESCRIPTOR_TAG, status, DPG_STATUS_INVALID_PARAMS);

	/* new break - exit*/
	ATM_XJMP_GO_S(break_id == obj->test_bundle->break_id);
	
	while ( (pos < descriptor_length) && ((*is_clashed) == false) )
	{		
		pos+=2U;
		single_descriptor_pos = 0U;
		single_descriptor_length = clash_descriptor[pos-1U];
		while ( (single_descriptor_pos < single_descriptor_length) && ((*is_clashed) == false))
		{
			/* read from descriptor  group_id and max_count*/
			group_id = (uint16_t)(((uint16_t)clash_descriptor[pos]) << 4U) +
					   ((((uint16_t)clash_descriptor[pos+1u]) >> 4U) & 0x0fU);
			max_count = (clash_descriptor[pos+1u] & 0x0fU);
			pos += 2U;
			single_descriptor_pos += 2U; 

			is_found = FindGroup(obj->test_bundle, group_id, obj->test_bundle->num_groups, &i);
			if (is_found == true) 
			{
				if (obj->test_bundle->pCount_array[i] >= max_count)
				{
					ATM_LOG_LOW_REPORT_2("campaign clashes on group %d, count %d", group_id, max_count);
					*is_clashed = true;
				}
			}
		}
	}

	ATM_EXIT_POINT
	return(status);	
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] clash_groups_handle
    @return 
*/
static DPG_CLASH_GROUPS_CLASS* FindClashGroupsObject(ATM_COMMON_HANDLE	clash_groups_handle)
/*---------------------------------------------------------------------------*/
{
	DPG_CLASH_GROUPS_CLASS	*obj = NULL;
	uint8_t					i=0U;

	while ( (i<MaxClashGroupsObjects) && (obj == NULL) )
	{
		obj = (pObjArray[i].clash_groups_handle == clash_groups_handle) ? &(pObjArray[i]) : NULL;
		i++;
	}

	return(obj);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return 
*/
static DPG_CLASH_GROUPS_CLASS* GetNewClashGroupsObject(void)
/*---------------------------------------------------------------------------*/
{
	DPG_CLASH_GROUPS_CLASS	*obj = NULL;
	uint8_t					i=0U;

	while ( (i<MaxClashGroupsObjects) && (obj == NULL) )
	{
		obj = (pObjArray[i].clash_groups_handle == ATM_COMMON_HANDLE_INVALID) ? &(pObjArray[i]) : NULL;
		i++;
	}

	return(obj);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj
    @return 
*/
static DPG_CLASH_GROUPS_CLASS* FindRelativeClashGroupsObject(const DPG_CLASH_GROUPS_CLASS	*obj)
/*---------------------------------------------------------------------------*/
{
	DPG_CLASH_GROUPS_CLASS	*relative_obj = NULL;
	uint8_t					i=0U;

	while ( (i<MaxClashGroupsObjects) && (relative_obj == NULL) )
	{
		if ( (pObjArray[i].clash_groups_handle != obj->clash_groups_handle) &&
			 (pObjArray[i].context_handle == obj->context_handle) )
		{
			relative_obj =  &(pObjArray[i]);
		}		
		i++;
	}
	return(relative_obj);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] bundle
    @param[in] group_id
    @param[in] max_index
    @param[out] group_index
    @return true if group found
*/
static bool FindGroup(const DPG_CLASH_GROUPS_BUNDLE	*bundle, 
					  uint16_t					group_id, 
					  uint8_t					max_index, 
					  uint8_t					*group_index)
/*---------------------------------------------------------------------------*/
{
	bool	if_found = false;
	uint8_t	i = 0U;

	*group_index = 0U;
	while ( (i<max_index) && (if_found == false) )
	{
		if (bundle->pGroup_id_array[i] == group_id)
		{
			*group_index = i;
			if_found = true;
		}
		i++;
	}

	return(if_found);	
}

/*EOF*/

