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

#ifndef CA_ATTRIBUTE_H
#define CA_ATTRIBUTE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "attribute.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Class
\*****************************************************************************/

class CaAttribute: public BaseAttribute
{
public:
	/** @brief Empty Constructor
	  * @retval None */
	CaAttribute();

	/** @brief Constructor
	  * @retval None */
	CaAttribute(uint16_t			attribute_id,
				DPE_ATTRIBUTE_TYPE	attribute_type,
				uint16_t			crb_start_location,
				uint8_t				crb_length);
	
	/** @brief Set the attribute value from the CA MPL.
	  * @param[out] is_value_changed		True if the new value is deffrent from current value.
	  * @retval None */
	void 		SetValue(bool *is_value_changed);
	uint32_t	GetValue(void);
	/** @brief InitAttribute attribute. Set the attribute private data members.
	  * @param[in] attribute_id			The attribute id
	  * @param[in] attribute_type		The attribute type 
	  * @param[in] crb_start_location	Location of the first region bit of the attribute, starting from 
											bit 0 in first block.  Block calculated by diving by block size. 
											Offset in block is remained when dividing by block size. 
											(4 Blocks each 32 Bytes in size)
	  * @param[in] crb_length			Number of region bits. Bits can’t go across block boundary  
	  * @retval None */
	void InitAttribute(uint16_t				attribute_id, 
						DPE_ATTRIBUTE_TYPE	attribute_type, 
						uint16_t			crb_start_location,
						uint8_t				crb_length);

	/** @brief Assignment Operator =
	  * @param[in] the sources object 
	  * @retval the target object */
	CaAttribute & operator=(const CaAttribute &rhs);

	void PrintAttribute(int num_row);

	void*		operator new(size_t, MEMMAN_API_Allocator *allocator);

private:
	uint16_t			CrbStartLocation;	/* crb - CA Region Bits */
	uint8_t				CrbLength;
};


#endif /* CA_ATTRIBUTE_H */

