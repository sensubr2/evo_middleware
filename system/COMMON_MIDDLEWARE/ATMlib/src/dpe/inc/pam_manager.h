/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PAM - ProfileAttributesMessageParser

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef PAM_MANAGER_H
#define PAM_MANAGER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "dpe_common.h"
#include "he_attribute_table.h"
#include "atmlib_mpl_profile_message.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/

class PamManager
{
public:
	/** @brief Get a pointer to the PAM (Profile Attributes Message) Manager singleton object
	  * @retval pointer to the PamManager */
	static PamManager* GetInstance(void);

	/** @brief Send a message that a new Profile message should be handled
	  * @retval None */
	void HandleIncomingPamMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint32_t msg_handle);

	/** @brief Handle a message
	  * @param[in] msg		the message.
	  * @retval None */
	void HandleMessage(const ATMLIB_MSG	*msg);

	/** @brief Process the PAM and add attributes to table
	  * @param[out] table
	  * @retval DPE_STATUS_OK on Success */
	SYSTEM_STATUS ProcessPam(HeAttributeTable *table);

	/** @brief Get Stored PAM, first time only. To be called on init only.
		        Returns error if called more than once
	  * @param[out] is_stored
	  * @retval DPE_STATUS_OK on  */
	bool GetStoredPAM(void);

	/** @brief Clear cached PAM & delete from PREFS
	  * @retval DPE_STATUS_OK on Success */
	void DeletePAM(void);

	/** @brief Free the PAM (Profile Attributes Message) Manager singleton object (for shutdown)
	  * @retval pointer to the PamManager */
	static void FreeInstance(void);

private:
	static PamManager *pObj;     	/* singleton object declaration */

	uint8_t		*pCachedPAM;		/* cached PAM - should be same as what is stored in PREFS */
	uint32_t	lengthCachedPAM;	/* length of cached PAM */
	uint8_t		cachedPamVersion;	/* the current PAM version */

	uint32_t 	MaxPamSize;

	bool GotPAMFromStorage;		/* if got the PAM from PREFS */

	/** @brief Private Constructor - PamManager is a singleton
	  * @retval None	*/
	PamManager();
	~PamManager();

	void* operator new(size_t);

	void  operator delete(void* ptr);

	void HandleNewPam(ATMLIB_MPL_PM_HANDLE pm_handle);
	SYSTEM_STATUS SetStoredPAM(void);
	bool CheckPAMValidity(const uint8_t* data, uint32_t length);
	bool CompareVersions(const uint8_t* pam_data, uint32_t length);
	SYSTEM_STATUS ParsePam(HeAttributeTable *table, const uint8_t *data, uint32_t length);
	uint32_t DecryptEliasDeltaCode(const uint8_t *data, uint32_t *pos, uint32_t *bit_pos);
	uint8_t GetBit(const uint8_t *data, uint32_t	*pos, uint32_t *bit_pos);

};

#endif /* PAM_MANAGER_H */

