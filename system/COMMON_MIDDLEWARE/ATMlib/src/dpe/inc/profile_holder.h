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

#ifndef PROFILE_HOLDER_H
#define PROFILE_HOLDER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "attribute_table.h"
#include "he_attribute_table.h"
#include "ca_attribute_table.h"
#include "target_profile_table.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _DPE_PROFILE_HOLDER_TABLE_TYPE 
{
    E_DPE_PROFILE_HOLDER_TABLE_TYPE_ILLEGAL = 0,
    E_DPE_PROFILE_HOLDER_TABLE_TYPE_ADT,
    E_DPE_PROFILE_HOLDER_TABLE_TYPE_CA_ATTRIBUTES,
    E_DPE_PROFILE_HOLDER_TABLE_TYPE_HE_ATTRIBUTES,
    E_DPE_PROFILE_HOLDER_TABLE_TYPE_TPT,
	E_DPE_PROFILE_HOLDER_TABLE_TYPE_LAST
} DPE_PROFILE_HOLDER_TABLE_TYPE;


/*****************************************************************************\
  \Class
\*****************************************************************************/

class ProfileHolder
{
public:

	/** @brief Get a pointer to the ProfileHolder singleton object
	  * @retval pointer to the ProfileHolder */
	static ProfileHolder* GetInstance();

	/** @brief Set the table version (test)
	  * @param[in] table_type		The table type ADT or TPT.
	  * @param[in] table_version	The table version.
	  * @retval none */
	void SetTableVersion(DPE_PROFILE_HOLDER_TABLE_TYPE table_type, uint32_t table_version);
	
	/** @brief Return the table version (master)
	  * @param[in] table_type		The table type ADT or TPT.
	  * @retval The table version */
	uint32_t GetTableVersion(DPE_PROFILE_HOLDER_TABLE_TYPE table_type);

	/** @brief Return the master TPT Table 
	  * @retval The TPT Master Table */
	TargetProfileTable * GetTptTable(void);


	/** @brief Evaluate a target profile.
	  * @param[in] target_profile_id	The target profile id 
	  * @param[out] result				The target profile expression result
	  * @retval DPE_STATUS_OK if ok, 
				DPE_STATUS_TARGET_PROFILE_NOT_FOUND if the target_profile_id is not in the TPT
				DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS EvaluateTargetProfile(uint16_t target_profile_id, bool *is_fulfilled);

	SYSTEM_STATUS GetAttributeType (uint16_t attribute_id, DPE_ATTRIBUTE_TYPE *attribute_type);
	SYSTEM_STATUS GetAttributeValue(uint16_t attribute_id, uint32_t	*val);

	/** @brief Recalculate the value of all the ca attributes.
	  * @param[out] is_changed	True if one or more attributes changed
	  * @retval none */
	void RecalcAllCaAttributes(bool *is_changed);

	/** @brief Recalculate the value of all the he attributes.
	  * @retval DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS RecalcAllHeAttributes(void);

	/** @brief Recalculate the value of all the ca attributes(on test), and swap to master if table has changed
	  * @param[out] is_changed	True if one or more attributes changed
	  * @retval none */
	void RecalcCaAttributesSetCaTable(bool *is_changed);
	
	/** @brief Recalculate the value of all the he attributes, (on test), and swap to master if table has changed
	  * @retval DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS RecalcHeAttributesSetHeTable(void);
	
	/** @brief Start Profile calcuation process.
	  * @retval none */
	void StartProcess(void);  
	
	/** @brief Swap test and master attributes tables
	  * @retval none */
	void SetAttributeTables(void);
		
	/** @brief End Profile calcuation process
	  * @param[out] is_new_profile 	True if the TPT has changed
	  * @retval none */
	void SetProfileTable(bool *is_new_profile);	

	/** @brief Clear the Profile tables (both test & master)
	  * @retval none */
	void ClearProfile(void);
	
	/** @brief Add new Record to the HE Attribute Table.
	  * @param[in] record	The new Numeric Attribute.
	  * @retval DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS AddRecord(NumericAttribute *record);

	/** @brief Add new Record to the CA Attribute Table.
	  * @param[in] record	The new CA Attribute.
	  * @retval DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS AddRecord(CaAttribute *record);

	/** @brief Add new Profile to TPT.
	  * @param[in] target_profile_id	TP id
	    * @param[in] length	                   length
        	    * @param[in] expression	target profile expression	  
	  * @retval DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS AddRecord(uint16_t	target_profile_id, 
							uint8_t		bit_offset,
						    uint8_t		length, 
						    uint8_t		*expression);

	

	void* operator new(size_t);
	void  operator delete(void* ptr);
	
	static void FreeInstance(void); /* required for shutdown since this class is static singleton */


private:

	static ProfileHolder *pObj; /* singleton object declaration*/ 

	HeAttributeTable	*HeAttributeTableMaster;
	HeAttributeTable	*HeAttributeTableTest;

	CaAttributeTable	*CaAttributeTableMaster;
	CaAttributeTable	*CaAttributeTableTest;

	TargetProfileTable	*TPTableMaster;
	TargetProfileTable	*TPTableTest;

	/** @brief Private Constractor. ProfileHolder is a singleton 
	  * @retval None	*/
	ProfileHolder();
	~ProfileHolder();
};

#endif /* PROFILE_HOLDER_H */


