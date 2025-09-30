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
#include "attribute.h"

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
uint32_t NumericAttribute::MaxLength = DEFAULT_MAX_HE_ATTRIBUTE_LENGTH;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/*****************	BaseAttribute Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
BaseAttribute::BaseAttribute(void)
{
	ATM_DEBUG_DEFINE_FUNC(BaseAttribute::BaseAttribute)

	ATM_LOG_LOW_REPORT_0("start constr");

	AttributeId = 0U;
	AttributeType = E_DPE_ATTRIBUTE_TYPE_ILLEGAL;
	Value = 0U;
	IsSet = false;
}

/*===========================================================================*/
BaseAttribute::BaseAttribute(uint16_t			    attribute_id,
							 DPE_ATTRIBUTE_TYPE		attribute_type)
{
	ATM_DEBUG_DEFINE_FUNC(BaseAttribute::BaseAttribute)

	ATM_LOG_LOW_REPORT_0("start constr with parameters");

	AttributeId = attribute_id;
	AttributeType = attribute_type;
	
	IsSet = false;
	Value = 0U;
}


/*===========================================================================*/
void BaseAttribute::ResetToDefault(void)
{
	Value = 0U;
	IsSet = false;	
}

/*===========================================================================*/
uint16_t BaseAttribute::GetId(void)
{
	return(AttributeId);
}

/*===========================================================================*/
DPE_ATTRIBUTE_TYPE BaseAttribute::GetType(void)
{
	return(AttributeType);
}

/*===========================================================================*/
uint32_t BaseAttribute::GetValue(void)
{
	ATM_DEBUG_DEFINE_FUNC(BaseAttribute::GetValue)

	ATM_LOG_ERROR_0("NOT GOOD");
	return Value;
}

void BaseAttribute::PrintAttribute(int num_row)
{
	/*do nothing*/
}

/*****************************************************************************/
/*****************	NumericAttribute Public functions  ***********************/
/*****************************************************************************/

/*===========================================================================*/
NumericAttribute::NumericAttribute(void)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::NumericAttribute)

	ATM_LOG_LOW_REPORT_0("start");
	DefaultValue = 0U;
}


/*===========================================================================*/
NumericAttribute::NumericAttribute(uint16_t				attribute_id,
								   DPE_ATTRIBUTE_TYPE	attribute_type,
								   uint32_t				default_value):BaseAttribute(attribute_id, attribute_type)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::NumericAttribute)

	ATM_LOG_LOW_REPORT_0("start, with values");

	DefaultValue = default_value;
}


/*===========================================================================*/
void NumericAttribute::SetValue(uint32_t value)
{
	IsSet = true;
	Value = value;
}
/*===========================================================================*/
uint32_t NumericAttribute::GetValue(void)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::GetValue)
	uint32_t ret_val;
	
	ret_val = (IsSet == true) ? Value : DefaultValue;
	
	return ret_val;
}

/*===========================================================================*/
void NumericAttribute::SetMaxLength(void)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::SetMaxLength)
	SYSTEM_STATUS			status;
	SYSTEM_STATUS			file_status;
	SYSTEMCONFIG_HANDLE		file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("set HE attribute max len");

	/* get HE attribute max length from config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
		ATM_LOG_WARNING_1("Cannot open file:[%s]", ATMLIB_CONFIG_FILE_NAME);
	}		
	else
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  DPE_CONFIG_FILE_SECTION_NAME, 
											  "MAX_HE_ATTRIBUTE_LENGTH",
											  &(NumericAttribute::MaxLength));
	}
	
	if ((!SYSTEM_STATUS_IS_OK(file_status)) || (!SYSTEM_STATUS_IS_OK(status)))
	{
		NumericAttribute::MaxLength = DEFAULT_MAX_HE_ATTRIBUTE_LENGTH;
		ATM_LOG_ERROR_1("failed to read max HE attribute from config, using default:[%d]", NumericAttribute::MaxLength);
	}

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		(void)SYSTEMCONFIG_CloseFile(file_handle);
	}
}

/*===========================================================================*/
uint32_t NumericAttribute::GetMaxLength(void)
{
	return NumericAttribute::MaxLength;
}

/*===========================================================================*/
void NumericAttribute::InitAttribute(uint16_t			attribute_id, 
									DPE_ATTRIBUTE_TYPE	attribute_type, 
									uint32_t			default_value)
{
	AttributeId		= attribute_id;
	AttributeType	= attribute_type;
	Value			= 0;
	DefaultValue	= default_value;
	IsSet			= false;
}


/*===========================================================================*/
void* NumericAttribute::operator new(size_t size, MEMMAN_API_Allocator *allocator)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::operator new)

	ATM_LOG_LOW_REPORT_0("new overload");

	/* allocate memory from pool allocator */

    return MEMMAN_API_AllocElementP(DPE_GetMemPool(), allocator);
}


/*===========================================================================*/
NumericAttribute & NumericAttribute::operator=(const NumericAttribute &rhs)
{
	ATM_DEBUG_DEFINE_FUNC(NumericAttribute::operator=)

	ATM_LOG_LOW_REPORT_0("assignment from object");

	if (this != &rhs)
	{
		this->AttributeId		= rhs.AttributeId;
		this->AttributeType		= rhs.AttributeType;
		this->Value				= rhs.Value;
		this->DefaultValue		= rhs.DefaultValue;
		this->IsSet				= rhs.IsSet;
	}

	return (*this);
}
/*===========================================================================*/
void NumericAttribute::PrintAttribute(int num_row)
{
	ATM_DEBUG_DEFINE_FUNC(Print)

	ATM_LOG_LOW_REPORT_5("         %d\t %d\t %d\t %d\t %d", num_row, this->AttributeId, this->DefaultValue, this->Value, this->IsSet);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/



