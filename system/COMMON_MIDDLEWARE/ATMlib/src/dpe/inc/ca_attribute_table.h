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

#ifndef CA_ATTRIBUTE_TABLE_H
#define CA_ATTRIBUTE_TABLE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "ca_attribute.h"
#include "attribute_table.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/

class CaAttributeTable : public AttributeTable
{
public:
	CaAttributeTable();	
	
	virtual ~CaAttributeTable();	

	bool IsCachedDataAvailable(void);

	/** @brief Calculate the cached values of all the attributes in the table.
	  * @param[out] is_changed	True if one or more attributes cached values changed
	  * @retval none */
	void CalcCachedData(bool *is_changed);

	void ClearTable(void);

	SYSTEM_STATUS AddRecord(BaseAttribute *record);
	
	void* operator new(size_t);
	
	CaAttributeTable& operator=(const CaAttributeTable &ca_table);

	void PrintTable(void);

private:

	bool					IsCached;

};

#endif /* CA_ATTRIBUTE_TABLE_H */

