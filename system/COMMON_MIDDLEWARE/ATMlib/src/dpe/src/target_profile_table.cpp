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
#include "target_profile_table.h"
#include "evaluator.h"
#include "dpe_api.h"

#include "fusionsafec.h"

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
TargetProfileTable::TargetProfileTable()
: Version(DPE_TABLE_ILLEGAL_VERSION), NumRows(0U), pTargetProfileBitoffsetArray(NULL),
  pTargetProfileIdSetArray(NULL), IsBitOffsetSupported(false)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::TargetProfileTable)

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start constructor");

	/*allocate an 8K array for true/false results of TP's*/
	pTargetProfileResultArray = (uint8_t*)MEMMAN_API_CallocStaticP(DPE_GetMemPool(),
																TARGET_PROFILE_RESULT_ARRAY_SIZE,
																sizeof(uint8_t));
	ATM_XERR_GO(pTargetProfileResultArray != NULL);

	this->IsBitOffsetSupported = DPE_GetProfileBitoffsetEnabledState();
	if (this->IsBitOffsetSupported == true)
	{
		pTargetProfileIdSetArray = (uint8_t*)MEMMAN_API_CallocStaticP(DPE_GetMemPool(),
																      TARGET_PROFILE_RESULT_ARRAY_SIZE,
																      sizeof(uint8_t));
		ATM_XERR_GO(pTargetProfileIdSetArray != NULL);

		pTargetProfileBitoffsetArray = (uint8_t*)MEMMAN_API_CallocStaticP(DPE_GetMemPool(),
																          (MAX_TARGET_PROFILE_ID+1),
																          sizeof(uint8_t));
		ATM_XERR_GO(pTargetProfileBitoffsetArray != NULL);
	}


	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
TargetProfileTable::~TargetProfileTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::~TargetProfileTable)
	SYSTEM_STATUS	status;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: start destructor");

	ClearTable();

	status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), pTargetProfileResultArray);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	if (IsBitOffsetSupported == true)
	{
		status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), pTargetProfileIdSetArray);
	    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), pTargetProfileBitoffsetArray);
	    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	}


	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
void* TargetProfileTable::operator new(size_t)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::operator new)
	TargetProfileTable *tmp = NULL;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: allocate profile table ");

    tmp = (TargetProfileTable*) MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(TargetProfileTable));
	ATM_ASSERT(tmp != NULL);

	return (void*)tmp;
}

/*===========================================================================*/
void  TargetProfileTable::operator delete(void* ptr)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::operator delete)
	SYSTEM_STATUS status;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: delete profile table");

    status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), ptr);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*===========================================================================*/
bool TargetProfileTable::operator!=(const TargetProfileTable &tpt)
{
    ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::operator!=)
	int mem_cmp_result = 0;
	int additional_fields_result = 0;
	errno_t rc;

	if (this->NumRows != tpt.NumRows)
	{
		return true;
	}

	/*compare result_array*/
	rc = memcmp_s(this->pTargetProfileResultArray,
	                        TARGET_PROFILE_RESULT_ARRAY_SIZE,
							tpt.pTargetProfileResultArray,
							TARGET_PROFILE_RESULT_ARRAY_SIZE, &mem_cmp_result);

	if(rc != EOK)
	{
	   ATM_LOG_ERROR_0("memcmp_s failed");
	}

	if (IsBitOffsetSupported == true)
	{
		int mem_cmp_bitoffset = 0;
		int mem_cmp_set_ids = 0;

		/*compare Bitoffset array*/
		rc = memcmp_s(pTargetProfileBitoffsetArray,
		                           MAX_TARGET_PROFILE_ID+1,
								   tpt.pTargetProfileBitoffsetArray,
								   (MAX_TARGET_PROFILE_ID+1), &mem_cmp_bitoffset);

		if(rc != EOK)
	    {
	       ATM_LOG_ERROR_0("memcmp_s failed");
	    }

		/*compare Set Profile IDs array*/
		rc = memcmp_s(pTargetProfileIdSetArray,
		                           TARGET_PROFILE_RESULT_ARRAY_SIZE,
								   tpt.pTargetProfileBitoffsetArray,
								   TARGET_PROFILE_RESULT_ARRAY_SIZE, &mem_cmp_set_ids );

		if(rc != EOK)
      	{
    	   ATM_LOG_ERROR_0("memcmp_s failed");
    	}

		additional_fields_result = ( ((mem_cmp_set_ids == 0) && (mem_cmp_bitoffset == 0)) ? 0 : 1 );

	}


	return ( ((mem_cmp_result == 0) && (additional_fields_result == 0)) ? false : true);
}

/*===========================================================================*/
uint32_t TargetProfileTable::GetTableVersion(void)
{
	return(Version);
}

/*===========================================================================*/
void TargetProfileTable::SetTableVersion(uint32_t table_version)
{
	Version = table_version;
}

/*===========================================================================*/
SYSTEM_STATUS TargetProfileTable::EvaluateTargetProfileExpression(uint16_t	target_profile_id, bool *result)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::EvaluateTargetProfileExpression)

	*result = GetTargetProfileResult(target_profile_id);

	/*always return OK*/
	return(DPE_STATUS_OK);
}

/*===========================================================================*/
void TargetProfileTable::ClearTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::ClearTable)
	errno_t rc;

	ATM_LOG_LOW_REPORT_0("Start");

	rc = memset_s(pTargetProfileResultArray,TARGET_PROFILE_RESULT_ARRAY_SIZE, 0, TARGET_PROFILE_RESULT_ARRAY_SIZE);
	if(rc != EOK)
	{
	   ATM_LOG_ERROR_0("memset_s failed");
	}

	if (IsBitOffsetSupported == true)
	{
		rc = memset_s(pTargetProfileBitoffsetArray, MAX_TARGET_PROFILE_ID+1U, 0, (MAX_TARGET_PROFILE_ID+1U));
		if(rc != EOK)
	    {
	       ATM_LOG_ERROR_0("memset_s failed");
	    }

		rc = memset_s(pTargetProfileIdSetArray, TARGET_PROFILE_RESULT_ARRAY_SIZE, 0, TARGET_PROFILE_RESULT_ARRAY_SIZE);
		if(rc != EOK)
	    {
	       ATM_LOG_ERROR_0("memset_s failed");
	    }
	}

	Version = DPE_TABLE_ILLEGAL_VERSION;
	NumRows = 0U;

	return;
}

/*===========================================================================*/
SYSTEM_STATUS TargetProfileTable::AddTargetProfile(uint16_t	target_profile_id,
												   uint8_t		bit_offset,
												   uint8_t		length,
											       uint8_t		*expression)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::AddTargetProfile)
	SYSTEM_STATUS	 status = DPE_STATUS_OK;
	bool tp_result;

	ATM_LOG_LOW_REPORT_2("Add new profile:[%d], ID:[%d]", NumRows, target_profile_id);

	tp_result = CalcTargetProfileExpressionResult(expression, length);
	SetTargetProfileResult(target_profile_id, tp_result);

	if (IsBitOffsetSupported == true)
	{
		SetTargetProfileId(target_profile_id);
		SetTargetProfileBitoffset(target_profile_id, bit_offset);
	}

	NumRows++;

	ATM_LOG_HIGH_REPORT_2("Target ID:[%d], result:[%d]", target_profile_id, tp_result);

	return(status);
}

/*===========================================================================*/
uint32_t TargetProfileTable::GetSize(void)
{
	return NumRows;
}


/*===========================================================================*/
SYSTEM_STATUS TargetProfileTable::GetNextSetRecord(uint16_t	*target_profile_id,
												uint8_t		*bit_offset,
												bool		*expression_value)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfileTable::GetNextSetRecord)
	SYSTEM_STATUS	 status = DPE_STATUS_DATA_NOT_AVAILABLE;
	uint32_t i_ind;

	if (IsBitOffsetSupported == true)
	{
		for (i_ind = *target_profile_id; i_ind <= MAX_TARGET_PROFILE_ID; i_ind++)
		{
			if ( IsTargetProfileIdSet(i_ind) == true)
			{
				*target_profile_id = i_ind;
				(*bit_offset) = GetTargetProfileBitoffset(i_ind);
				(*expression_value) = GetTargetProfileResult(i_ind);
				status = DPE_STATUS_OK;
				break;
			}
		}
	}

	return(status);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
bool TargetProfileTable::CalcTargetProfileExpressionResult(uint8_t * expression, uint8_t length)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::CalcTargetProfileExpressionResult)
	SYSTEM_STATUS	status;
	Evaluator		*evaluator;
	bool tp_result = false;

	evaluator = Evaluator::GetInstance();
	status = evaluator->EvaluateRule((int)length, expression, &tp_result);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

	/*set result*/
	tp_result = (status == DPE_STATUS_OK) ? tp_result : false;

	return tp_result;
}
/*---------------------------------------------------------------------------*/
void TargetProfileTable::SetTargetProfileResult(uint16_t target_profile_id, bool result)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::SetTargetProfileResult)
	uint16_t indx;
	uint16_t bit_to_set;

	/*go to array and set bit by tp_id*/
	if (result == true)
	{
		indx 	   = target_profile_id/8U;
		bit_to_set = target_profile_id%8U;

		pTargetProfileResultArray[indx] = (uint8_t)((uint16_t)pTargetProfileResultArray[indx] | (uint16_t)(1U << bit_to_set));
	}
}
/*---------------------------------------------------------------------------*/
bool TargetProfileTable::GetTargetProfileResult(uint16_t target_profile_id)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::GetTargetProfileResult)
	/*go to array and get bit  by tp_id*/
	uint16_t indx;
	uint16_t bit_to_get;
	uint8_t bit_val;

	indx = target_profile_id/8U;
	bit_to_get = target_profile_id%8U;

	bit_val = (uint8_t)((uint16_t)pTargetProfileResultArray[indx] & (uint16_t)(1U << bit_to_get));

	return (bit_val == 0) ? false : true;
}

/*---------------------------------------------------------------------------*/
void TargetProfileTable::SetTargetProfileId(uint16_t target_profile_id)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::SetTargetProfileId)
	uint16_t indx;
	uint16_t bit_to_set;

	indx 	   = target_profile_id/8U;
	bit_to_set = target_profile_id%8U;

	pTargetProfileIdSetArray[indx] = (uint8_t)((uint16_t)pTargetProfileIdSetArray[indx] | (uint16_t)(1U << bit_to_set));
}
/*---------------------------------------------------------------------------*/
bool TargetProfileTable::IsTargetProfileIdSet(uint16_t target_profile_id)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::IsTargetProfileIdSet)
	/*go to array and get bit  by tp_id*/
	uint16_t indx;
	uint16_t bit_to_get;
	uint8_t bit_val;

	indx = target_profile_id >> 3; /* divide by 8 */
	bit_to_get = target_profile_id & 0x0007; /* Modulo 8 */

	bit_val = (uint8_t)((uint16_t)pTargetProfileIdSetArray[indx] & (uint16_t)(1U << bit_to_get));

	return (bit_val == 0) ? false : true;
}
/*---------------------------------------------------------------------------*/
void TargetProfileTable::SetTargetProfileBitoffset(uint16_t target_profile_id, uint8_t	bit_offset)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::SetTargetProfileBitoffset)

	pTargetProfileBitoffsetArray[target_profile_id] = bit_offset;
}
/*---------------------------------------------------------------------------*/
uint8_t TargetProfileTable::GetTargetProfileBitoffset(uint16_t target_profile_id)
{
	ATM_DEBUG_DEFINE_FUNC(TargetProfile::GetTargetProfileBitoffset)

	return pTargetProfileBitoffsetArray[target_profile_id];
}
