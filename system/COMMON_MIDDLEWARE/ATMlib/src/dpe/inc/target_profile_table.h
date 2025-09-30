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

#ifndef TARGET_PROFILE_TABLE_H
#define TARGET_PROFILE_TABLE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFAULT_MAX_EXPRESSION_LENGTH		240U

#define MAX_TARGET_PROFILE_ID 0xFFFF

/*target profile id is uint16_t, max value of tp_id  = 2^16 = 64k. 
    For each tp we need one bit (true or false). 
    Allocate an 8k array for all possible TP_ids*/
#define TARGET_PROFILE_RESULT_ARRAY_SIZE	8192U

/*****************************************************************************\
  \Class
\*****************************************************************************/

class TargetProfileTable
{
public:
	
	/** Constructor and destructor */
	TargetProfileTable();	
	~TargetProfileTable();	

	/** @brief Get the table version
	  * @retval The table version	*/
	uint32_t GetTableVersion(void);

	/** @brief Set the table version
	  * @param[in] table_version the new table version 
	  * @retval None */
	void SetTableVersion(uint32_t table_version);

	/** @brief 
	  * @param[in] target_profile_id	The target profile id 
	  * @param[out] result				The target profile expression result
	  * @retval DPE_STATUS_OK if ok, 
				DPE_STATUS_TARGET_PROFILE_NOT_FOUND if the target_profile_id in to in the TPT
				DPE_STATUS_ERROR otherwise */
	SYSTEM_STATUS EvaluateTargetProfileExpression(uint16_t	target_profile_id, bool *result);

	/** @brief Clear the table.
	  * @retval None */
	void ClearTable(void);

	/** @brief Add a new target profile & calculate it's value 
	  * @param[in] target_profile_id	The target profile id
	  * @param[in] Length			The length of the expression 
	  * @param[in] expression		The expression rule 
	  * @retval  */
	SYSTEM_STATUS AddTargetProfile(uint16_t	target_profile_id, 
							uint8_t		bit_offset,
								   uint8_t		length, 
								   uint8_t		*expression);

	uint32_t GetSize(void);

	SYSTEM_STATUS GetNextSetRecord(uint16_t	*target_profile_id,
								uint8_t		*bit_offset,
								bool		*expression_value);

							
	void* operator new(size_t);
	void  operator delete(void* ptr);
	
	bool operator!=(const TargetProfileTable& tpt);
	
private:

	uint32_t				Version;
	uint32_t				NumRows;
	uint8_t					*pTargetProfileResultArray; /*array of target profile table results*/

	/* CanalD Only */
	uint8_t					*pTargetProfileBitoffsetArray; /* CanalD Only ! array of target profile table bit offsets */
	uint8_t					*pTargetProfileIdSetArray; /* CanalD Only ! array of Set target profile table IDs*/
	bool				    IsBitOffsetSupported;

	bool CalcTargetProfileExpressionResult(uint8_t * expression, uint8_t length);
	bool GetTargetProfileResult(uint16_t target_profile_id);
	void SetTargetProfileResult(uint16_t target_profile_id, bool result);

	/* CanalD Only */
	void SetTargetProfileId(uint16_t target_profile_id);
	bool IsTargetProfileIdSet(uint16_t target_profile_id);
	void SetTargetProfileBitoffset(uint16_t target_profile_id, uint8_t bit_offset);
	uint8_t GetTargetProfileBitoffset(uint16_t target_profile_id);
	
};

#endif /* TARGET_PROFILE_TABLE_H */

