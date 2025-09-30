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
#include "ca_attribute.h"
#include "atmlib_mpl_ca_data.h"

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
CaAttribute::CaAttribute(void)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttribute::CaAttribute)

	ATM_LOG_LOW_REPORT_0("start");

    CrbStartLocation = 0U;
    CrbLength        = 0U;
}

/*===========================================================================*/
CaAttribute::CaAttribute(uint16_t			attribute_id,
						DPE_ATTRIBUTE_TYPE	attribute_type,
						uint16_t			crb_start_location,
						uint8_t				crb_length):BaseAttribute(attribute_id, attribute_type)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttribute::CaAttribute)

	ATM_LOG_LOW_REPORT_0("start, with values");
	CrbStartLocation = crb_start_location;
	CrbLength = crb_length;
}


/*===========================================================================*/
void CaAttribute::SetValue(bool *is_value_changed)
{	
	ATM_DEBUG_DEFINE_FUNC(CaAttribute::SetValue)
	SYSTEM_STATUS	status;
	uint32_t		new_value = 0U;

	ATM_LOG_LOW_REPORT_0("start");

	*is_value_changed = false;
	ATM_XERR_GO_S(AttributeType != E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID);

	status = ATMLIB_MPL_CA_DATA_GetCARegionBits(CrbStartLocation, CrbLength, &new_value);
	ATM_XERR_GO_STR(status!=ATM_STATUS_NON_PAIRED_CARD, "Non paired CA data ", Value);
	ATM_XERR_GO_P(status, ATM_STATUS_OK);
		
	if ((new_value != Value) || (IsSet==false))
	{
		Value = new_value;
		*is_value_changed = true;
		IsSet=true;
	}

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
uint32_t CaAttribute::GetValue(void)
{
	return(Value);
}

/*===========================================================================*/
void CaAttribute::InitAttribute(uint16_t			attribute_id, 
								DPE_ATTRIBUTE_TYPE	attribute_type, 
								uint16_t			crb_start_location,
								uint8_t				crb_length)
{
	AttributeId		 = attribute_id;
	AttributeType	 = attribute_type;
	CrbStartLocation = crb_start_location;
	CrbLength		 = crb_length;
	Value			 = 0;
	IsSet			 = false;
}

/*===========================================================================*/
void* CaAttribute::operator new(size_t size, MEMMAN_API_Allocator *allocator)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttribute::operator new)
	CaAttribute *pAttr = NULL;

	ATM_LOG_LOW_REPORT_0("new overload");
	ATM_LOG_LOW_REPORT_1("DPE memory pool handle 0x%x", DPE_GetMemPool());

	/* allocate memory from pool allocator */
	pAttr = (CaAttribute*)MEMMAN_API_AllocElementP(DPE_GetMemPool(), allocator);
	ATM_XERR_GO(pAttr != NULL);

	ATM_EXIT_POINT

    return (void*)pAttr;
}


/*===========================================================================*/
CaAttribute & CaAttribute::operator=(const CaAttribute &rhs)
{
	ATM_DEBUG_DEFINE_FUNC(CaAttribute::operator=)

	ATM_LOG_LOW_REPORT_0("assignment from object");

	if (this != &rhs)
	{
		this->AttributeId		= rhs.AttributeId;
		this->AttributeType		= rhs.AttributeType;
		this->CrbStartLocation	= rhs.CrbStartLocation;
		this->CrbLength			= rhs.CrbLength;
		this->Value				= rhs.Value;
		this->IsSet				= rhs.IsSet;
	}

	return (*this);
}

/*===========================================================================*/
void CaAttribute::PrintAttribute(int num_row)
{
	ATM_DEBUG_DEFINE_FUNC(Print)

	if (this->AttributeType == E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID)
	{
		ATM_LOG_LOW_REPORT_2("      %d\t%d\tsid\t-\t-\t-", num_row, this->AttributeId);
	}
	else
	{
		ATM_LOG_LOW_REPORT_5("      %d\t%d\tcrb\t%d\t%d\t%d", num_row, this->AttributeId, this->CrbStartLocation, this->CrbLength, this->Value);
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/



