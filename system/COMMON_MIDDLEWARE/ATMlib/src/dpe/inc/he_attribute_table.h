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

#ifndef HE_ATTRIBUTE_TABLE_H
#define HE_ATTRIBUTE_TABLE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "attribute_table.h"
#include "attribute.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/

class HeAttributeTable : public AttributeTable
{
public:
	HeAttributeTable();	

	virtual ~HeAttributeTable();	

	SYSTEM_STATUS SetAttributeValue(uint8_t pam_version, uint16_t attribute_id, uint32_t	val);

	/** @brief Calculate the values of all the attributes in the table.
	  * @retval  DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS CalcAllAttributes(void);
	
	/** @brief Reset all attributes in table to default values
	  * @retval   */
	void ResetToDefault(void);

	SYSTEM_STATUS AddRecord(BaseAttribute *record);

	void* operator new(size_t);

	void PrintTable(void);
};

#endif /* HE_ATTRIBUTE_TABLE_H */

