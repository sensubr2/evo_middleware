/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef ATTRIBUTE_H
#define ATTRIBUTE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
//not sure about this
#define DEFAULT_MAX_HE_ATTRIBUTE_LENGTH (4U)

/*****************************************************************************\
  \Class
\*****************************************************************************/
class BaseAttribute
{ 
public:
	
	BaseAttribute();
	BaseAttribute(uint16_t			    attribute_id,
				  DPE_ATTRIBUTE_TYPE	attribute_type);

	uint16_t			GetId(void);
	DPE_ATTRIBUTE_TYPE	GetType(void);
	virtual uint32_t	GetValue(void);
	
	/** @brief Reset to default.
	  * @param[in] value		The new value 
	  * @retval None */
	void ResetToDefault(void);

	virtual void PrintAttribute(int num_row);

protected:
	
	uint16_t			AttributeId;
	DPE_ATTRIBUTE_TYPE	AttributeType;
	uint32_t			Value;
	bool				IsSet;
};


/*****************************************************************************\
  \Class
\*****************************************************************************/
class NumericAttribute: public BaseAttribute 
{
public:

	NumericAttribute();

	/** @brief Constructor
	  * @retval None */
	NumericAttribute(uint16_t			attribute_id,
					 DPE_ATTRIBUTE_TYPE	attribute_type,
					 uint32_t			default_value);
	
	/** @brief Set the attribute value.
	  * @param[in] value		The new value 
	  * @retval None */
	void 			SetValue(uint32_t value);
	uint32_t		GetValue(void);
	
	static void     SetMaxLength();
	static uint32_t GetMaxLength();

	/** @brief InitAttribute attribute. Set the attribute private data members.
	  * @param[in] attribute_id			The attribute id
	  * @param[in] attribute_type		The attribute type 
	  * @param[in] attribute_group		The attributes group id.
										(E_DPE_ATTRIBUTE_GROUP_TYPE_HOUSEHOLD, E_DPE_ATTRIBUTE_GROUP_TYPE_CAMPAIGN) 
	  * @param[in] defult_value			The defult value 
	  * @retval None */
	void InitAttribute(uint16_t				attribute_id, 
						DPE_ATTRIBUTE_TYPE	attribute_type, 
					   uint32_t			    default_value);

	/** @brief Assignment Operator =
	  * @param[in] the sources object 
	  * @retval the target object */
	NumericAttribute & operator=(const NumericAttribute &rhs);

	void PrintAttribute(int num_row);

	void*		operator new(size_t, MEMMAN_API_Allocator *allocator);

private:
	uint32_t			DefaultValue;
	static uint32_t		MaxLength;

};
#endif /* ATTRIBUTE_H */

