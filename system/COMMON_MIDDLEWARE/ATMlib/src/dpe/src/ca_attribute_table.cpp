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
#include "ca_attribute_table.h"
#include "atmlib_mpl_ca_data.h"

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
/*  Constructor (destructor is in the abstract base)                         */
/*===========================================================================*/
CaAttributeTable::CaAttributeTable(void):AttributeTable("MAX_NUM_OF_CA_ATTRIBUTES")
{
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::CaAttributeTable)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start constructor");

	IsCached = false;

	/* allocate an array of pointers */	
	pAttributesArray = (BaseAttribute **)MEMMAN_API_CallocStaticP(DPE_GetMemPool(),
																MaxNumRows,
																sizeof(CaAttribute*));
	ATM_XERR_GO(pAttributesArray != NULL);

    pAttrAllocator = MEMMAN_API_CreateAllocatorP(DPE_GetMemPool(),
                                                   sizeof(CaAttribute),
                                                   MaxNumRows, 0U);
	ATM_XERR_GO(pAttrAllocator != NULL);

	ATM_LOG_LOW_REPORT_1("now DPE memory pool 0x%x", DPE_GetMemPool());
	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
CaAttributeTable::~CaAttributeTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::~CaAttributeTable)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start destructor");
}

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
bool CaAttributeTable::IsCachedDataAvailable(void)
{
	return(IsCached);
}

/*===========================================================================*/
void CaAttributeTable::CalcCachedData(bool *is_changed)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::CalcCachedData)
	bool		is_value_changed;
	uint16_t	i;
	CaAttribute	*pCaAttrb = NULL;

	ATM_LOG_LOW_REPORT_1("Start %d", NumRows);
	*is_changed = false;

	/* Recalc all Attributes */
	for (i=0; i<NumRows; i++)
	{
		pCaAttrb = (CaAttribute*)pAttributesArray[i];
		pCaAttrb->SetValue(&is_value_changed);
		*is_changed = (is_value_changed == true) ? true : *is_changed;
	}

	if (*is_changed == true)
	{
		ATM_LOG_MIL_DYNAMIC_PROFILE_CA_ATRIB_REGION_BIT_UPDATE();
	}
	IsCached = true;
}

/*===========================================================================*/
void CaAttributeTable::ClearTable(void)
{	
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::ClearTable)

	ATM_LOG_LOW_REPORT_0("Start");
	
	IsCached = false;

	AttributeTable::ClearTable();

	Version = DPE_TABLE_ILLEGAL_VERSION;
}

/*===========================================================================*/
SYSTEM_STATUS CaAttributeTable::AddRecord(BaseAttribute *record)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::AddRecord)
	SYSTEM_STATUS	 status = DPE_STATUS_OK;
	CaAttribute		*pCaAttrb1;
	CaAttribute		*pCaAttrb2;

	ATM_LOG_LOW_REPORT_0("Adding");

	ATM_XERR_CHECK_RAISE(record != NULL, status, DPE_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(NumRows < MaxNumRows, status, DPE_STATUS_ERROR);

	pCaAttrb1 = new (pAttrAllocator)CaAttribute;
	pCaAttrb2 = (CaAttribute*)record;

	/* Copy CaAttribute object */
	*pCaAttrb1 = *pCaAttrb2;

	pAttributesArray[NumRows] = (BaseAttribute*)pCaAttrb1;
	NumRows++;

	ATM_LOG_LOW_REPORT_1("NumRows %d", NumRows);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void* CaAttributeTable::operator new(size_t size)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttributeTable::operator new)
	CaAttributeTable *tmp = NULL;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: allocate table obj");

    tmp = (CaAttributeTable*) MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(CaAttributeTable));
	ATM_ASSERT(tmp != NULL);

	return (void*)tmp;
}

/*===========================================================================*/
void CaAttributeTable::PrintTable(void)
{
#ifdef ATM_CONFIG_DEBUG_ON

	ATM_DEBUG_DEFINE_FUNC(Print)

	uint16_t	i;

	ATM_LOG_LOW_REPORT_1("*****CA Attribute table[%d]:start*****", Version);
	ATM_LOG_LOW_REPORT_0("#\tID\ttype\tstart\tlen\tval");

	for (i=0; i<NumRows; i++)
	{
		pAttributesArray[i]->PrintAttribute(i);
	}

	ATM_LOG_LOW_REPORT_0("*****CA Attribute table:end*****");
#endif
}


