/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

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
#include <stdio.h>
#include <string.h>

/* project include files */
#include "atm_debug.h"
#include "atm_common.h"
#include "dpe_api.h"
#include "attribute_table.h"

#include "systemconfig.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus
extern          "C" {
#endif
ATM_DEFINE_LOGGING_ID
#ifdef __cplusplus
}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*  Constructors                           */
/*===========================================================================*/
AttributeTable::AttributeTable(const char *keyword) : pAttributesArray(NULL)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::AttributeTable)
	SYSTEM_STATUS			status;
	SYSTEM_STATUS			file_status;
	SYSTEMCONFIG_HANDLE		file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start constructor with parameter ");

	Version = DPE_TABLE_ILLEGAL_VERSION;
	NumRows = 0U;
	pAttrAllocator = NULL;
	MaxNumRows = DEFAULT_MAX_ATTRIBUTES_NUM;

	/* get MaxNumRows value from config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
		ATM_LOG_WARNING_1("Cannot open file:[%s]", ATMLIB_CONFIG_FILE_NAME);
	}
	else
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  DPE_CONFIG_FILE_SECTION_NAME,
										      keyword,
										      &MaxNumRows);
	}

	if ((!SYSTEM_STATUS_IS_OK(file_status)) || (!SYSTEM_STATUS_IS_OK(status)))
	{
		MaxNumRows = DEFAULT_MAX_ATTRIBUTES_NUM;
		ATM_LOG_ERROR_1("failed to read max NUM rows from config, using default:[%d]", MaxNumRows);
	}

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: MaxNumRows %d", MaxNumRows);

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		(void)SYSTEMCONFIG_CloseFile(file_handle);
	}
}

/*===========================================================================*/
/*  Destructor                           */
/*===========================================================================*/
AttributeTable::~AttributeTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::~AttributeTable)
	SYSTEM_STATUS	status;
	uint32_t		i;

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: NumRows %d", NumRows);

	/* free an array of pointers */
	for ( i = 0U; i < NumRows; i++)
	{
		status = MEMMAN_API_FreeElementP(DPE_GetMemPool(), pAttrAllocator, pAttributesArray[i]);
	    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	}

	status = MEMMAN_API_DestroyAllocatorP(DPE_GetMemPool(), pAttrAllocator);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), pAttributesArray);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT
	return;
}

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
uint32_t AttributeTable::GetTableVersion(void)
{
	return(Version);
}

/*===========================================================================*/
void AttributeTable::SetTableVersion(uint32_t table_version)
{
	Version = table_version;
}

/*===========================================================================*/
SYSTEM_STATUS AttributeTable::GetAttributeType(uint16_t attribute_id, DPE_ATTRIBUTE_TYPE *attribute_type)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::GetAttributeType)
	BaseAttribute	*attribute;
	SYSTEM_STATUS	 status = DPE_STATUS_ATTRIBUTE_NOT_FOUND;

	attribute = FindAttribute(attribute_id);
	if (attribute == NULL)
	{
		ATM_LOG_LOW_REPORT_1("Can not find attribute_id:[%d]", attribute_id );
		ATM_XJMP_GO_S(0);
	}

	*attribute_type = attribute->GetType();
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS AttributeTable::GetAttributeValue(uint16_t attribute_id, uint32_t *val)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::GetAttributeValue)
	BaseAttribute	*attribute;
	SYSTEM_STATUS	status = DPE_STATUS_ATTRIBUTE_NOT_FOUND;

	attribute = FindAttribute(attribute_id);
	if (attribute == NULL)
	{
		ATM_LOG_LOW_REPORT_1("Can not find attribute_id:[%d]", attribute_id);
		ATM_XJMP_GO_S(0);
	}

	*val = attribute->GetValue();
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void AttributeTable::ClearTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::ClearTable)
	uint32_t  i;
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_1("Start, 0x%x", this);

	for (i = 0U; i < NumRows ; i++)
	{
		ATM_LOG_LOW_REPORT_0("Releasing");
		status = MEMMAN_API_FreeElementP(DPE_GetMemPool(), pAttrAllocator, pAttributesArray[i]);
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	Version = DPE_TABLE_ILLEGAL_VERSION;
	NumRows = 0U;
}

/*===========================================================================*/
void AttributeTable::SortTable(void)
{	/* TDB - sort - might not need this!!! */
	int i;

	i=0;
}

/*===========================================================================*/
void AttributeTable::operator delete(void* ptr)
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::operator delete)
	SYSTEM_STATUS status;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: delete table object");

    status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), ptr);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*===========================================================================*/
void AttributeTable::PrintTable(void)
{
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] attribute_id		The attribute unique id
    @return pointer to the Attribute object
*/
BaseAttribute* AttributeTable::FindAttribute(uint16_t attribute_id)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(AttributeTable::FindAttribute)
	BaseAttribute *attribute;
	uint32_t	i = 0U;

	ATM_LOG_HIGH_REPORT_3("MaxNumRows:[%d], NumRows:[%d], attribute_id:[%d]", MaxNumRows, NumRows, attribute_id);

	 while(i < NumRows)
	 {
		if (pAttributesArray[i]->GetId() != attribute_id)
		{
			i++;
		}
		else
		{
			break;
		}
	 }

	attribute = (i >= NumRows) ? NULL : pAttributesArray[i];
	return(attribute);
}

