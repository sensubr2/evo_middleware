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
#include "he_attribute_table.h"
#include "atm_debug.h" 
#include "pam_manager.h"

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

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/


/*===========================================================================*/
HeAttributeTable::HeAttributeTable(void):AttributeTable("MAX_NUM_OF_HE_ATTRIBUTES")
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::HeAttributeTable)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start constructor");
	
	/* allocate an array of pointers */
	pAttributesArray = (BaseAttribute **)MEMMAN_API_CallocStaticP(
												DPE_GetMemPool(),
												MaxNumRows,
												sizeof(NumericAttribute*));
	ATM_XERR_GO(pAttributesArray != NULL);

	pAttrAllocator = MEMMAN_API_CreateAllocatorP(
											DPE_GetMemPool(),
                                            sizeof(NumericAttribute),
                                            MaxNumRows, 0U);
	ATM_XERR_GO(pAttrAllocator != NULL);

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
/*  Destructor                           */
/*===========================================================================*/
HeAttributeTable::~HeAttributeTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::~HeAttributeTable)
	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start destructor");
}

/*===========================================================================*/
SYSTEM_STATUS HeAttributeTable::SetAttributeValue(uint8_t pam_version, uint16_t attribute_id, uint32_t	val)
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::SetAttributeValue)
	NumericAttribute *attribute;
	SYSTEM_STATUS	 status = DPE_STATUS_ATTRIBUTE_NOT_FOUND;

	attribute = (NumericAttribute *)FindAttribute(attribute_id);
	ATM_XERR_GO_STR(attribute != NULL, "Can not find attribute_id: ", attribute_id);

	attribute->SetValue(val);
	status = DPE_STATUS_OK;
	
	ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_STORE_ATRIB(pam_version, attribute_id, val);

	ATM_LOG_HIGH_REPORT_2("id:[%d], val:[%d]", attribute_id, val);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS HeAttributeTable::CalcAllAttributes(void)
{
	SYSTEM_STATUS	status;
	PamManager		*pam_manager = NULL;
	
	pam_manager = PamManager::GetInstance();
	status = pam_manager->ProcessPam(this);

	return(status);
}

/*===========================================================================*/
void HeAttributeTable::ResetToDefault(void)
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::ResetToDefault)
	uint32_t i =0;
	
	ATM_LOG_LOW_REPORT_0("Start");
	
	for(i=0; i<NumRows; i++)
	{
		pAttributesArray[i]->ResetToDefault();
	}
}

/*===========================================================================*/
SYSTEM_STATUS HeAttributeTable::AddRecord(BaseAttribute *record)
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::AddRecord)
	SYSTEM_STATUS		status = DPE_STATUS_OK;
	NumericAttribute	*pHeAttrb1;
	NumericAttribute	*pHeAttrb2;

	ATM_LOG_LOW_REPORT_0("Adding");

	ATM_XERR_CHECK_RAISE(record != NULL, status, DPE_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(NumRows < MaxNumRows, status, DPE_STATUS_ERROR);

	pHeAttrb1 = new(pAttrAllocator)NumericAttribute;
	pHeAttrb2 = (NumericAttribute*)record;

	/* Copy NumericAttribute object */
	*pHeAttrb1 = *pHeAttrb2; 

	pAttributesArray[NumRows] =(BaseAttribute*)pHeAttrb1;
	NumRows++;

	ATM_LOG_LOW_REPORT_1("NumRows %d", NumRows);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void* HeAttributeTable::operator new(size_t size)
{
	ATM_DEBUG_DEFINE_FUNC(HeAttributeTable::operator new)
	HeAttributeTable *tmp = NULL;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: allocate table obj");

    tmp = (HeAttributeTable*) MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(HeAttributeTable));
	ATM_ASSERT(tmp != NULL);

	return (void*)tmp;
}

/*===========================================================================*/
void HeAttributeTable::PrintTable(void)
{
#ifdef ATM_CONFIG_DEBUG_ON
	ATM_DEBUG_DEFINE_FUNC(Print)

	uint16_t	i;
	ATM_LOG_LOW_REPORT_1("*****HE Attribute table[%d]:start*****", Version);


	if (NumRows == 0)
	{
		ATM_LOG_LOW_REPORT_0("Empty HE table");
	}
	else
	{
		ATM_LOG_LOW_REPORT_0("#\tID\tdef\tval\tis_set\t");
		for (i=0; i<NumRows; i++)
		{
			pAttributesArray[i]->PrintAttribute(i);
		}
	}
	ATM_LOG_LOW_REPORT_0("*****HE Attribute table:end*****");
#endif
}


