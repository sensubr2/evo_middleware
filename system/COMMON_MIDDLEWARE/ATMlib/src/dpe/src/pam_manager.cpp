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
#include <string.h>

/* project include files */
#include "dpe_common.h"
#include "pam_manager.h"
#include "atmlib_mpl_profile_message.h"
#include "atmlib_mpl_profile_storage.h"
#include "profile_holder.h"

#include "fusionsafec.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_ldai_manifest_changes_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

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

#define E_DPE_PAM_MSG_TYPE_ARRIVE_NEW_PAM 1

#define PAM_MIN_LENGTH				3U			/*  1) syntax version 2) version + reserved 3) numAttributes    */
#define PAM_SYNTAX_VERSION			0x02U  		/*  syntax version as defined in the ICD */

#define PAM_POS_SYNTAX_VERSION		0U
#define PAM_POS_PAM_VERSION			1U
#define PAM_POS_NUM_ATTRIBUTES		2U
#define PAM_POS_FIRST_ATTRIBUTE		3U

#define GET_PAM_VERSION(var)		((var) >> 5U)
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* singleton object definition */
PamManager* PamManager::pObj = NULL;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PamManager* PamManager::GetInstance()
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::GetInstance)

	if (pObj == NULL)
	{
		ATM_LOG_HIGH_REPORT_0("OBJ_DBG: create pam singleton instance");
		pObj = new PamManager;
	}

	return pObj;
}

/*****************************************************************************/
/***********************	Public functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PamManager::PamManager(void): lengthCachedPAM(0U), cachedPamVersion(0U)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::PamManager)
	SYSTEM_STATUS			status;
	SYSTEM_STATUS			file_status;
	SYSTEMCONFIG_HANDLE		file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: constructor start");

    MaxPamSize = DEFAULT_MAX_PAM_SIZE;

	/* read MaxPamSize value from config file */
	file_status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);

	if (!SYSTEM_STATUS_IS_OK(file_status))
	{
		ATM_LOG_WARNING_1("Cannot open file:[%s]", ATMLIB_CONFIG_FILE_NAME);
	}
	else
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  "ATM_MPL_PROFILE_MESSAGE_CONFIGURATION",
											  "MAX_PAM_SIZE",
										      &MaxPamSize);
	}

	if ((!SYSTEM_STATUS_IS_OK(file_status)) || (!SYSTEM_STATUS_IS_OK(status)))
	{
		MaxPamSize = DEFAULT_MAX_PAM_SIZE;
		ATM_LOG_ERROR_1("failed to read max PAM size from config, using default:[%d]", MaxPamSize);
	}

	ATM_LOG_LOW_REPORT_1("MaxPamSize:[%d]", MaxPamSize);

	GotPAMFromStorage = false;

	/* allocate PAM buffer */
	pCachedPAM = NULL;
	pCachedPAM = (uint8_t *)MEMMAN_API_AllocStaticP(DPE_GetMemPool(), MaxPamSize);
	ATM_XERR_GO(pCachedPAM != NULL);

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		(void)SYSTEMCONFIG_CloseFile(file_handle);
	}

	return;
}

/*===========================================================================*/
PamManager::~PamManager(void)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::~PamManager)
	SYSTEM_STATUS	status;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: destructor start");

	status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), pCachedPAM);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
void* PamManager::operator new(size_t size)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::new)
	PamManager *tmp = NULL;

	ATM_LOG_HIGH_REPORT_0("OBJ_DBG: allocate object on DPE pool");

    tmp = (PamManager*) MEMMAN_API_AllocStaticP(DPE_GetMemPool(), sizeof(PamManager));
	ATM_ASSERT(tmp != NULL);

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: allocated object 0x%x ", tmp);

	return (void*)tmp;
}

/*===========================================================================*/
void PamManager::operator delete(void* ptr)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::delete)
	SYSTEM_STATUS status;

	ATM_LOG_HIGH_REPORT_1("OBJ_DBG: delete object 0x%x from DPE pool ", ptr);

    status = MEMMAN_API_FreeStaticP(DPE_GetMemPool(), ptr);
	ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*===========================================================================*/
void PamManager::HandleIncomingPamMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint32_t msg_handle)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::HandleIncomingPamMessage)
	ATMLIB_MSG		msg;
	SYSTEM_STATUS 	status;

	ATM_LOG_LOW_REPORT_0("Incoming PAM message");

	msg.msg_class = E_DPE_MSG_CLASS_PAM_MANAGER;
	msg.type = E_DPE_PAM_MSG_TYPE_ARRIVE_NEW_PAM;
	msg.info.l[0] = (uint32_t)pm_handle;
	msg.info.l[1] = msg_handle;

	status = DPE_SendMsg(&msg);
	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);
}

/*===========================================================================*/
void PamManager::HandleMessage(const ATMLIB_MSG	*msg)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::HandleMessage)
	SYSTEM_STATUS	mpl_status = DPE_STATUS_OK;
	ATMLIB_MPL_PM_HANDLE pm_handle;

	ATM_XERR_AB_P(msg->msg_class, E_DPE_MSG_CLASS_PAM_MANAGER);

	switch (msg->type)
	{
		case E_DPE_PAM_MSG_TYPE_ARRIVE_NEW_PAM:
			pm_handle = (ATMLIB_MPL_PM_HANDLE)(msg->info.l[0]);
			if (pm_handle != ATMLIB_MPL_PM_H_ILLEGAL)
			{
				this->HandleNewPam(pm_handle);
			}
			else
			{
				/* if PAM messages buffer is full then pm_handle is illegal, and message handle should be released */
				mpl_status = ATMLIB_MPL_PM_ReleaseMessageHandle(msg->info.l[1]/* message handle */);
				ATM_XJMP_GO(mpl_status == ATMLIB_MPL_PM_STATUS_OK);
			}
			break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	return;
}

/*===========================================================================*/
bool PamManager::GetStoredPAM(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::GetStoredPAM)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	bool is_stored = false;

	/*avoid calling this function twice*/
	ATM_XERR_CHECK_RAISE_P(GotPAMFromStorage, false, status, DPE_STATUS_ERROR);

	status = ATMLIB_MPL_PS_GetByteArray(&pCachedPAM, &lengthCachedPAM);
	ATM_XERR_CHECK_RAISE((status==ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND || status == ATMLIB_MPL_PS_STATUS_OK),
						 status, DPE_STATUS_ERROR);

	/*make sure the size we get is smaller than the max*/
	ATM_XERR_CHECK_RAISE(lengthCachedPAM <= MaxPamSize, status, DPE_STATUS_ERROR);

	/*set cached version*/
	if (lengthCachedPAM > 0)
	{
		cachedPamVersion = GET_PAM_VERSION(pCachedPAM[PAM_POS_PAM_VERSION]);
	}

	ATM_LOG_HIGH_REPORT_2("Stored PAM size:[%d], version:[%d]", lengthCachedPAM, cachedPamVersion);

	is_stored = (lengthCachedPAM == 0)? false : true;

	status = DPE_STATUS_OK;
	ATM_EXIT_POINT

	ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);

	/*indicates that the PAM was retrieved from the storage */
	GotPAMFromStorage = true;
	if(GotPAMFromStorage)
	{
		ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_READ_FAIL(pCachedPAM[PAM_POS_PAM_VERSION]);
	}

	return is_stored;
}
/*===========================================================================*/
SYSTEM_STATUS PamManager::ProcessPam(HeAttributeTable *table)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::ProcessPam)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	ATM_XERR_CHECK_RAISE(this->pCachedPAM != NULL, status, DPE_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE(this->lengthCachedPAM > 0, status, DPE_STATUS_ERROR);

	status = ParsePam(table, pCachedPAM, lengthCachedPAM);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
void PamManager::DeletePAM(void)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::DeletePAM)
	SYSTEM_STATUS	status = DPE_STATUS_OK;

	/*clear cached PAM*/
	lengthCachedPAM  = 0;
	cachedPamVersion = 0;

	/*delete PAM from PREFS*/
	status = ATMLIB_MPL_PS_ClearStorage();
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_PS_STATUS_OK);

	GotPAMFromStorage = false;
}

/*===========================================================================*/
void PamManager::FreeInstance(void)
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::FreeInstance)

	if (pObj != NULL)
	{
		ATM_LOG_HIGH_REPORT_0("OBJ_DBG: delete pam singleton instance");
		delete pObj;
		pObj = NULL;
	}
}

/*******************************************************************************/
/***********************	  Private functions 	  ************************/
/******************************************************************************/
/*---------------------------------------------------------------------------*/
/** @brief Store the new PAM.
	@retval None
*/
SYSTEM_STATUS PamManager::SetStoredPAM(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::SetStoredPAM)
	SYSTEM_STATUS	status;

	status = ATMLIB_MPL_PS_StoreByteArray(pCachedPAM, lengthCachedPAM);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_PS_STATUS_OK, status, DPE_STATUS_ERROR);

	ATM_LOG_HIGH_REPORT_0("PAM stored in PREFS");

	status = DPE_STATUS_OK;
	ATM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Check whether the PAM is valid.
	@retval None
*/
bool PamManager::CheckPAMValidity(const uint8_t* data, uint32_t length)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::CheckPAMValidity)
	bool is_valid = true;

	/*length*/
	ATM_XERR_CHECK_RAISE(((length >= PAM_MIN_LENGTH) && (length <= MaxPamSize)), is_valid, false);

	/*check syntax version*/
	ATM_XERR_CHECK_RAISE((data[PAM_POS_SYNTAX_VERSION] == PAM_SYNTAX_VERSION), is_valid, false);

	ATM_EXIT_POINT
	return is_valid;
}

/*---------------------------------------------------------------------------*/
/** @brief Compare the new PAM version with the cached PAM.
	@retval None
*/
bool PamManager::CompareVersions(const uint8_t* pam_data, uint32_t length)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::CompareVersions)
	bool is_same = false;
	uint8_t pam_version;
	int mem_cmp_result = (-1);
	errno_t rc;

	pam_version = GET_PAM_VERSION(pam_data[PAM_POS_PAM_VERSION]);

	ATM_LOG_HIGH_REPORT_2("New PAM version:[%d], Cached PAM version:[%d]", pam_version, cachedPamVersion);
	ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_VERSION_COMPARISON(pam_version,cachedPamVersion);

	/*check diff, because the version is cyclic*/
	if (pam_version != cachedPamVersion)
	{
		is_same = false;
	}
	else
	{
		/*if same version, check compare size*/
		if (length != lengthCachedPAM)
		{
			is_same = false;
		}
		else
		{
			/*can be due to missed-out PAMs, in this case memcmp*/
			if (pCachedPAM != NULL)
			{
				rc = memcmp_s(pam_data, MaxPamSize, pCachedPAM, lengthCachedPAM, &mem_cmp_result);
				if(rc != EOK)
				{
				    ATM_LOG_ERROR_0("memcmp_s failed");
				}
			}

			is_same = (mem_cmp_result == 0) ? true : false;
		}
	}
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if ( (false == is_same) && ( true == EMS_SRV_LDAI_IS_ManifestVersionChangeRequested()))
    {
       EMS_SRV_MSG     msg;

       msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_MANIFEST_VERSION_CHANGES;
       msg.info.ems_manifest_version_info.manifest_data = EMS_SRV_LDAI_MANIFEST_DATA_PAM;
       msg.info.ems_manifest_version_info.New_Version = (uint32_t)pam_version;
       msg.info.ems_manifest_version_info.Old_Version = (uint32_t)cachedPamVersion;
       EMS_SRV_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    return is_same;
}

/*---------------------------------------------------------------------------*/
/** @brief Store the new PAM.
	@retval None
*/
void PamManager::HandleNewPam(ATMLIB_MPL_PM_HANDLE pm_handle)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::HandleNewPam)
	SYSTEM_STATUS	status = DPE_STATUS_OK;
	SYSTEM_STATUS	mpl_status = DPE_STATUS_OK;
	uint8_t	* pam_data  = NULL;
	uint32_t pam_length = 0;
	bool comp = true;
	bool is_pam_valid = false;
	errno_t rc;

	ATM_LOG_LOW_REPORT_0("Start");

	mpl_status = ATMLIB_MPL_PM_GetProfileMessage(pm_handle, &pam_data, &pam_length);
	ATM_XERR_CHECK_RAISE_S((mpl_status == ATMLIB_MPL_PM_STATUS_OK), status, DPE_STATUS_ERROR);
	ATM_XERR_GO(pam_data != NULL);
	ATM_LOG_LOW_REPORT_0(" Got PAM data ");
	ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSING_START(pam_length);

	/* check PAM validity */
	is_pam_valid = CheckPAMValidity(pam_data, pam_length);
	ATM_XERR_GO_P(is_pam_valid, true);

	/* check if version of the new PAM is different to what we have stored */
	comp = CompareVersions(pam_data, pam_length);
	ATM_XJMP_GO_S(comp == false);

	/*override cached PAM*/
	ATM_LOG_LOW_REPORT_0("New PAM, override cached PAM");
	rc = memcpy_s(pCachedPAM, MaxPamSize,pam_data, pam_length);
	ATM_XERR_GO(rc == EOK);

	lengthCachedPAM  = pam_length;
	cachedPamVersion = GET_PAM_VERSION(pam_data[PAM_POS_PAM_VERSION]);

	/*store in PREFS*/
	status = SetStoredPAM();
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_NVRAM_WRITE_FAIL(*(pCachedPAM));
	}
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT

	if (mpl_status == ATMLIB_MPL_PM_STATUS_OK)
	{
		mpl_status = ATMLIB_MPL_PM_ReleaseProfileHandle(pm_handle);
		ATM_XDEBUG_CHECK_P(mpl_status, ATMLIB_MPL_PM_STATUS_OK);
	}

	/*notify DPE that there is a new PAM available*/
	if ((comp == false) && (is_pam_valid == true))
	{
		ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_RECEIVED(cachedPamVersion);
		/*notify DPE that we have a new PAM*/
		DPE_NotifyEvent(E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM);
	}
}

/*---------------------------------------------------------------------------*/
/** @brief .
	@param[out] table
	@param[in] data		Pointer to a uint8_t array that contains the PAM.
	@param[in] length	The size of the byte array
	@retval DPE_STATUS_OK on Success
*/
SYSTEM_STATUS PamManager::ParsePam(HeAttributeTable *table, const uint8_t *data, uint32_t length)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PamManager::ParsePam)
	ProfileHolder	*profile_holder;
	SYSTEM_STATUS	status = DPE_STATUS_PARAM_ERROR;
	uint8_t		num_attributes;
	uint32_t	pos = PAM_POS_FIRST_ATTRIBUTE;
	uint32_t	bit_pos = 7U;
	uint8_t		i;
	uint16_t	attribute_id;
	uint32_t	num;
	uint8_t		pam_version = 0;


	ATM_LOG_HIGH_REPORT_1("start, length = %d", length);
	ATM_XERR_AB(length >= PAM_MIN_LENGTH);

	profile_holder = ProfileHolder::GetInstance();
	ATM_XERR_GO(profile_holder != NULL);

	/*TDB - set pam version at the end, only if there are no errors*/
	pam_version = GET_PAM_VERSION(data[PAM_POS_PAM_VERSION]);
	profile_holder->SetTableVersion(E_DPE_PROFILE_HOLDER_TABLE_TYPE_HE_ATTRIBUTES, pam_version);

	/*num_attributes is a legal case, it means use default values for all HE attributes, (nothing to parse)*/
	num_attributes = data[PAM_POS_NUM_ATTRIBUTES];

	ATM_LOG_HIGH_REPORT_2("PAM version:[%d], num_attributes:[%d]", pam_version, num_attributes);

	if (num_attributes > 0)
	{
		/* Get first attribute */
		attribute_id = (uint16_t)DecryptEliasDeltaCode(data, &pos, &bit_pos);
		ATM_XERR_AB( (pos < length) || ((pos==length)&&(bit_pos==7U)) );

		num = DecryptEliasDeltaCode(data, &pos, &bit_pos);
		ATM_XERR_AB( (pos < length) || ((pos==length)&&(bit_pos==7)) );
		num--;

		/* Update the first attribute */
		status = table->SetAttributeValue(pam_version, attribute_id, num);
		ATM_XERR_GO((status == DPE_STATUS_OK) || (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND));

		for (i=1; i<num_attributes; i++)
		{
			/* Get attribute id */
			num = DecryptEliasDeltaCode(data, &pos, &bit_pos);
			ATM_XERR_AB( (pos < length) || ((pos==length)&&(bit_pos==7)) );
			attribute_id += (uint16_t)num;

			/* Get attribute value */
			num = DecryptEliasDeltaCode(data, &pos, &bit_pos);
			ATM_XERR_AB( (pos < length) || ((pos==length)&&(bit_pos==7)) );
			num--;

			status = table->SetAttributeValue(pam_version, attribute_id, num);
			ATM_XERR_GO((status == DPE_STATUS_OK) || (status == DPE_STATUS_ATTRIBUTE_NOT_FOUND));
		}
	}
	ATM_LOG_MIL_DYNAMIC_PROFILE_PAM_PROCESSED(pam_version, num_attributes);
	status = DPE_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief Encode a number using the Elias Delta Coding from a data buffer,
			and increment the position in the buffer.
    @param[in] data				The Data buffer
    @param[in, out] pos			The position in the data array
    @param[in, out] bit_pos		The bit position inside a sertion cell
    @return The number
*/
uint32_t PamManager::DecryptEliasDeltaCode(const uint8_t	*data,
										  uint32_t	*pos,
										  uint32_t	*bit_pos)
/*---------------------------------------------------------------------------*/

{
	int		 num_zeros;
	uint8_t	 power;
	uint32_t val = 1;
	int		 i;

	/* Count the number of zeroes until the first one (call it L) */
	num_zeros = 0;
	power = GetBit(data, pos, bit_pos);
	while (power == 0)
	{
		num_zeros++;
		power = GetBit(data, pos, bit_pos);
	}

	/* Find the number by reading the remaining L digits (call it N) */
	for (i=0; i<num_zeros; i++)
	{
		power = (uint8_t)(power << 1) + GetBit(data, pos, bit_pos);
	}

	/* Put a one in the first place of our final output, representing the value 2^(N-1). Read and append the following N-1 digits.  */
	power--;
	for (i=0; i<power; i++)
	{
		val = (val << 1) + GetBit(data, pos, bit_pos);
	}
	return(val);
}

/*---------------------------------------------------------------------------*/
/** @brief Return a bit from a data buffer, and increment the position in the buffer.
    @param[in] data				The Data buffer
    @param[in, out] pos			The position in the data array
    @param[in, out] bit_pos		The bit position insade a sertion cell
    @return The bit
*/
uint8_t PamManager::GetBit(const uint8_t	*data,
						  uint32_t	*pos,
						  uint32_t	*bit_pos)
/*---------------------------------------------------------------------------*/
{
	uint8_t bit;

	bit = (uint8_t)((data[(*pos)] >> (*bit_pos)) & 0x01U);
	if (*bit_pos <= 0)
	{
		*bit_pos = 7;
		(*pos)++;
	}
	else
	{
		(*bit_pos)--;
	}

	return(bit);
}





