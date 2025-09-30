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
#include "profile_holder.h"
#include "atmlib_mpl_ca_data.h"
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
/* singleton object definition */
ProfileHolder* ProfileHolder::pObj = NULL; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
ProfileHolder* ProfileHolder::GetInstance()
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::GetInstance)

	if (pObj == NULL)
	{
		ATM_LOG_HIGH_REPORT_0("OBJ_DBG: create singleton instance");
		pObj = new ProfileHolder;
	}

	return pObj;
}

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
ProfileHolder::ProfileHolder(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::ProfileHolder)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: constructor start");

	HeAttributeTableMaster  = new HeAttributeTable;
	HeAttributeTableTest    = new HeAttributeTable;

	CaAttributeTableMaster  = new CaAttributeTable;
	CaAttributeTableTest    = new CaAttributeTable;

	TPTableMaster 			= new TargetProfileTable;
	TPTableTest 			= new TargetProfileTable;
}

/*===========================================================================*/
ProfileHolder::~ProfileHolder(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::~ProfileHolder)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: destructor start");

	delete HeAttributeTableMaster;
	delete HeAttributeTableTest;

	delete CaAttributeTableMaster;
	delete CaAttributeTableTest;

	delete TPTableMaster;
	delete TPTableTest;
}

/*===========================================================================*/
void* ProfileHolder::operator new(size_t size){
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::operator new)
	ProfileHolder *tmp = NULL;

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: allocate object on DPE pool 0x%x", DPE_GetMemPool());

    tmp = (ProfileHolder*) MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(ProfileHolder));
	ATM_ASSERT(tmp != NULL);

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: allocated object 0x%x ", tmp);

	return (void*)tmp;
}

/*===========================================================================*/
void ProfileHolder::operator delete(void* ptr)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::operator delete)
	SYSTEM_STATUS status;

	ATM_LOG_HIGH_REPORT_2("OBJ_DBG: delete object 0x%x from DPE pool 0x%x", ptr, DPE_GetMemPool());

    status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), ptr);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*===========================================================================*/
uint32_t ProfileHolder::GetTableVersion(DPE_PROFILE_HOLDER_TABLE_TYPE table_type)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::GetTableVersion)
	uint32_t version;

	switch (table_type)
	{
		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_ADT:
		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_CA_ATTRIBUTES:
			version = ((AttributeTable*)CaAttributeTableMaster)->GetTableVersion();
			break;

		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_HE_ATTRIBUTES:
			version = ((AttributeTable*)HeAttributeTableMaster)->GetTableVersion();
			break;

		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_TPT:
			version = TPTableMaster->GetTableVersion();
			break;

		default :
			ATM_LOG_WARNING_1("Unknown table_type : 0x%x", table_type);
			version = DPE_TABLE_ILLEGAL_VERSION;
			break;
	}

	return(version);
}

/*===========================================================================*/
TargetProfileTable * ProfileHolder::GetTptTable(void)
{
	return TPTableMaster;
}


/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::EvaluateTargetProfile(uint16_t target_profile_id, bool *is_fulfilled)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::EvaluateTargetProfile)
	SYSTEM_STATUS	 status;

	status = TPTableMaster->EvaluateTargetProfileExpression(target_profile_id, is_fulfilled);
	ATM_LOG_LOW_REPORT_2("target_profile_id = %d, is_fulfilled = %d", target_profile_id, *is_fulfilled);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	
	return(status);
}

/*===========================================================================*/
void ProfileHolder::StartProcess(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::StartProcess)

	ATM_LOG_LOW_REPORT_0("Start");
	
	/*clear all test tables*/
	HeAttributeTableTest->ClearTable();
	CaAttributeTableTest->ClearTable();
	TPTableTest->ClearTable();
}	

/*===========================================================================*/
void ProfileHolder::SetAttributeTables(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::SetAttributeTables)
	CaAttributeTable	*temp_ca_attribute_table;
	HeAttributeTable	*temp_he_attribute_table;
	uint32_t			version;
	uint32_t			ca_master_version;

	/*swap CA attributes tables*/
	version = ((AttributeTable*)CaAttributeTableTest)->GetTableVersion();
	if (version != DPE_TABLE_ILLEGAL_VERSION)
	{	
		/* New Ca Attribute Table */
		((AttributeTable*)CaAttributeTableTest)->SortTable(); 
		
		/*for debug*/
		ca_master_version = CaAttributeTableMaster->GetTableVersion();

		/* Swap master and test */
		temp_ca_attribute_table = CaAttributeTableMaster;
		CaAttributeTableMaster  = CaAttributeTableTest;
		CaAttributeTableTest    = temp_ca_attribute_table;
		
		ATM_LOG_HIGH_REPORT_1("CA table swapped to:[%d]", version);

		/*debug*/
		if (version != ca_master_version)
		{
			CaAttributeTableMaster->PrintTable();
		}
	}
	
	version = HeAttributeTableTest->GetTableVersion();
	if ( version != DPE_TABLE_ILLEGAL_VERSION)
	{	/* New He Attribute Table */
		((AttributeTable*)HeAttributeTableTest)->SortTable();
		/* Swap master and test */
		temp_he_attribute_table = HeAttributeTableMaster;
		HeAttributeTableMaster  = HeAttributeTableTest;
		HeAttributeTableTest    = temp_he_attribute_table;
		
		ATM_LOG_HIGH_REPORT_1("HE table swapped to:[%d]", version);

		HeAttributeTableMaster->PrintTable();
	}
}

/*===========================================================================*/
void ProfileHolder::SetProfileTable(bool *is_new_profile)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::SetProfileTable)
	TargetProfileTable	*temp_tpt;
	uint32_t			version;
	
	*is_new_profile = false;

	version = TPTableTest->GetTableVersion();
	if ((version != DPE_TABLE_ILLEGAL_VERSION) && (*TPTableMaster != *TPTableTest))
	{	/* New TPT */
		/* Swap master and test */
		temp_tpt 	  = TPTableMaster;
		TPTableMaster = TPTableTest;
		TPTableTest   = temp_tpt;
		
		/*if the test & master TPT are different - profile has changed*/
		*is_new_profile = true;	
		
		ATM_LOG_HIGH_REPORT_1("TPT table swapped to:[%d]", version);
	}
}

/*===========================================================================*/
void ProfileHolder::ClearProfile(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::ClearProfile)
	
	ATM_LOG_HIGH_REPORT_0("Start");
	
	/*clear all master tables*/
	HeAttributeTableMaster->ClearTable();
	CaAttributeTableMaster->ClearTable();
	TPTableMaster->ClearTable();
	
	/*clear all test tables*/
	HeAttributeTableTest->ClearTable();
	CaAttributeTableTest->ClearTable();
	TPTableTest->ClearTable();	
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::GetAttributeType(uint16_t attribute_id, DPE_ATTRIBUTE_TYPE *attribute_type)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::GetAttributeType)
	SYSTEM_STATUS	 status;

	/* Search the attribute_id in the CA table */
	status = ((AttributeTable*)CaAttributeTableMaster)->GetAttributeType(attribute_id, attribute_type);
	
	if (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND)
	{	/* Search the attribute_id in the HE table */
		status = ((AttributeTable*)HeAttributeTableMaster)->GetAttributeType(attribute_id, attribute_type);
	}

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::GetAttributeValue(uint16_t attribute_id, uint32_t *val)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::GetAttributeValue)
	SYSTEM_STATUS	status;
	bool			is_cached_available;

	/* Search the attribute_id in the CA table */
	status = ((AttributeTable*)CaAttributeTableMaster)->GetAttributeValue(attribute_id, val);
	if (status == DPE_STATUS_OK)
	{
		is_cached_available = CaAttributeTableMaster->IsCachedDataAvailable();
		ATM_XERR_CHECK_RAISE_P(is_cached_available, true, status, DPE_STATUS_DATA_NOT_AVAILABLE);
	}
	else
	{	/* Search the attribute_id in the HE table */
		ATM_XERR_GO_P(status, DPE_STATUS_ATTRIBUTE_NOT_FOUND);
		status = ((AttributeTable*)HeAttributeTableMaster)->GetAttributeValue(attribute_id, val);
	}

	if (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND)
	{	
		ATM_LOG_WARNING_1("attribute_id:[%d] NOT found", attribute_id);
	}
	
	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void ProfileHolder::RecalcAllCaAttributes(bool *is_changed)
{
	SYSTEM_STATUS	status;
	bool validCaData = false;
	
	*is_changed = false;

	/* check if the change is of a valid paired card */
	status = ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable(&validCaData);
		
	if (SYSTEM_STATUS_IS_OK(status) &&(validCaData == true))
	{
		CaAttributeTableTest->CalcCachedData(is_changed);
	}
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::RecalcAllHeAttributes(void)
{	
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::RecalcAllHeAttributes)
	SYSTEM_STATUS		status = DPE_STATUS_OK;
		
	if (DPE_GetPamProcessEnabledState() == true)
	{
		status = HeAttributeTableTest->CalcAllAttributes();
	}

	return(status);
}

/*===========================================================================*/
void ProfileHolder::RecalcCaAttributesSetCaTable(bool *is_changed)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::RecalcCaAttributesSetCaTable)
	CaAttributeTable	*temp_ca_attribute_table;
	
	/*test now points to master*/
	temp_ca_attribute_table = CaAttributeTableTest;
	CaAttributeTableTest  	= CaAttributeTableMaster;
	CaAttributeTableMaster  = temp_ca_attribute_table;
	
	this->RecalcAllCaAttributes(is_changed);	
	
	/*switch back to original state*/
	CaAttributeTableMaster  = CaAttributeTableTest;
	CaAttributeTableTest    = temp_ca_attribute_table;	
	
	ATM_LOG_HIGH_REPORT_1("is_changed:[%d]",*is_changed);
	
}
	
/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::RecalcHeAttributesSetHeTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::RecalcHeAttributesSetHeTable)
	HeAttributeTable	*temp_he_attribute_table;
	SYSTEM_STATUS	 status = DPE_STATUS_OK;
	
	/*test now points to master*/
	temp_he_attribute_table = HeAttributeTableTest;
	HeAttributeTableTest  	= HeAttributeTableMaster;
	HeAttributeTableMaster  = temp_he_attribute_table;
	
	/*reset all he attributes  back to default values*/
	HeAttributeTableTest->ResetToDefault();
	
	/*recalc PAM*/
	status = this->RecalcAllHeAttributes();
	
	/*switch back to original state*/
	HeAttributeTableMaster  = HeAttributeTableTest;
	HeAttributeTableTest    = temp_he_attribute_table;

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::AddRecord(NumericAttribute *record)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::AddRecord_HeAttribute)
	SYSTEM_STATUS	 status;

	status = HeAttributeTableTest->AddRecord(record);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::AddRecord(CaAttribute *record)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::AddRecord_CaAttribute)
	SYSTEM_STATUS	 status;

	status = CaAttributeTableTest->AddRecord(record);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ProfileHolder::AddRecord(uint16_t	target_profile_id,
									   uint8_t	bit_offset,
									   uint8_t	length, 
									   uint8_t	*expression)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::AddRecord_target_profile)
	SYSTEM_STATUS	 status;

	status = TPTableTest->AddTargetProfile(target_profile_id, bit_offset, length, expression);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
	return(status);
}

/*===========================================================================*/
void ProfileHolder::SetTableVersion(DPE_PROFILE_HOLDER_TABLE_TYPE table_type, uint32_t table_version)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::SetTableVersion)

	switch (table_type)
	{
		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_ADT:
		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_CA_ATTRIBUTES:
			((AttributeTable*)CaAttributeTableTest)->SetTableVersion(table_version);
			break;

		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_HE_ATTRIBUTES:
			((AttributeTable*)HeAttributeTableTest)->SetTableVersion(table_version);
			break;

		case E_DPE_PROFILE_HOLDER_TABLE_TYPE_TPT:
			TPTableTest->SetTableVersion(table_version);
			break;

		default :
			ATM_LOG_WARNING_1("Unknown table_type : 0x%x", table_type);
			break;
	}
}

/*===========================================================================*/
void ProfileHolder::FreeInstance(void)
{
	ATM_DEBUG_DEFINE_FUNC(ProfileHolder::FreeInstance)

	if (pObj != NULL)
	{
		ATM_LOG_HIGH_REPORT_0("OBJ_DBG: delete singleton instance");
		delete pObj;
		pObj = NULL;
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


