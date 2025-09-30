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

#ifndef ATTRIBUTE_TABLE_H
#define ATTRIBUTE_TABLE_H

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
#define DEFAULT_MAX_ATTRIBUTES_NUM  (100U)

/*****************************************************************************\
  \Class
\*****************************************************************************/

class AttributeTable
{
public:

	AttributeTable(const char *keyword);

	virtual ~AttributeTable(void);

	uint32_t GetTableVersion(void);
	void	 SetTableVersion(uint32_t table_version);

	SYSTEM_STATUS	GetAttributeType(uint16_t attribute_id, DPE_ATTRIBUTE_TYPE *attribute_type);
	SYSTEM_STATUS	GetAttributeValue(uint16_t attribute_id, uint32_t	*val);

	void	SortTable(void);
	void    ClearTable(void);

	virtual void PrintTable(void);

	void  operator delete(void* ptr);

	/*virtual SYSTEM_STATUS AddRecord(BaseAttribute *record)=0; pure virtual not yet supported by STBS */


protected:

	uint32_t				Version;
	uint32_t				NumRows;
	uint32_t				MaxNumRows;
	MEMMAN_API_Allocator	*pAttrAllocator;
	BaseAttribute			**pAttributesArray;

	BaseAttribute* FindAttribute(uint16_t attribute_id);
};

#endif /* ATTRIBUTE_TABLE_H */

