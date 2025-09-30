/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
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
#include "asm_debug.h"
#include "asm_mpl_internal.h"
#include "vgc_api.h"
#include "asm_mpl_vgv.h"
#include "asmlib_mpl_api.h"
#include "asm_common_internal.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASM_CONFIG_SECTION_VGV_SUBSCRIPTION ("ASM_CONFIG_SECTION_VGV_SUBSCRIPTION")

#define ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY "ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER"

#define ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_DEFAULT (1U)

#define ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY "ASM_VGV_SUBSCRIPTION_BIT_NUMBER"

#define ASM_VGV_SUBSCRIPTION_BIT_NUMBER_DEFAULT (48U)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static bool AsmMplVgvInitialized = false;

static ASMLIB_SUBSCRIPTION_STATUS AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

static VGC_API_Handle AsmSubscriberInfoHandle;

static VGC_API_Handle AsmRegionBlocksHandle;

static uint32_t AsmMplVgvSubscriptionBlockNum = 0U;

static uint32_t AsmMplVgvSubscriptionBitNum = 0U;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASM_MPL_VGV_SubscriptionStatusUpdate(void);

static VGC_API_STATUS ASM_MPL_VGV_SubscriberInfoCallback( VGC_API_Handle obj_handle);

static VGC_API_STATUS ASM_MPL_VGV_RegionBlocksNotifyCallback(VGC_API_Handle	obj_handle);

static SYSTEM_STATUS ASMLIB_MPL_GetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);

extern SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS ASM_MPL_VGV_Init(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	SYSTEM_STATUS fileStat = ASM_COMMON_STATUS_FAILURE;
	SYSTEMCONFIG_HANDLE	fileHandle = SYSTEMCONFIG_HANDLE_INVALID;

	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Init");

	if(AsmMplVgvInitialized == false)
	{
		AsmMplVgvSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

		AsmMplVgvSubscriptionBlockNum = 0U;

		AsmMplVgvSubscriptionBitNum = 0U;

		status = VGC_API_Init();
		ASM_ERR_OK_GO(status);

		status = VGC_API_SubscriberInfo_CreateObject(&AsmSubscriberInfoHandle);
		ASM_ERR_OK_GO(status);

		status = VGC_API_SubscriberConfig_CreateObject(&AsmRegionBlocksHandle);
		ASM_ERR_OK_GO(status);

		status = VGC_API_SubscriberConfig_SetClientNotify(AsmRegionBlocksHandle, ASM_MPL_VGV_RegionBlocksNotifyCallback);
		ASM_ERR_OK_GO(status);

		fileStat = SYSTEMCONFIG_OpenFile(ASM_CONFIG_FILENAME, &fileHandle);
		if (!SYSTEM_STATUS_IS_OK(fileStat))
		{
			ASM_LOG_WARNING_2("Unable to open file %s, 0x%x",	ASM_CONFIG_FILENAME, fileStat);
		}

		if (SYSTEM_STATUS_IS_OK(fileStat))
		{
			status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASM_CONFIG_SECTION_VGV_SUBSCRIPTION, 
											ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY,
											&AsmMplVgvSubscriptionBlockNum);

			if (!SYSTEM_STATUS_IS_OK(status))
			{
				ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
					ASM_CONFIG_SECTION_VGV_SUBSCRIPTION, ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_KEY, status);

				AsmMplVgvSubscriptionBlockNum = ASM_VGV_SUBSCRIPTION_BLOCK_NUMBER_DEFAULT;
				status = ASM_COMMON_STATUS_OK;
			}

		}

		if (SYSTEM_STATUS_IS_OK(fileStat))
		{
			status = SYSTEMCONFIG_GetIntegerValue(fileHandle, ASM_CONFIG_SECTION_VGV_SUBSCRIPTION, 
											ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY,
											&AsmMplVgvSubscriptionBitNum);

			if (!SYSTEM_STATUS_IS_OK(status))
			{
				ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default",
					ASM_CONFIG_SECTION_VGV_SUBSCRIPTION, ASM_VGV_SUBSCRIPTION_BIT_NUMBER_KEY, status);

				AsmMplVgvSubscriptionBitNum = ASM_VGV_SUBSCRIPTION_BIT_NUMBER_DEFAULT;
				status = ASM_COMMON_STATUS_OK;
			}

		}
		AsmMplVgvInitialized = true;
	}

ASM_EXIT_POINT

	if ((SYSTEM_STATUS_IS_OK(fileStat)) && (fileHandle != SYSTEMCONFIG_HANDLE_INVALID))
	{
        (void)SYSTEMCONFIG_CloseFile(fileHandle);
	}

	return status;
}

SYSTEM_STATUS ASM_MPL_VGV_Term(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_Term");

	if(AsmMplVgvInitialized == true)
	{
		status = VGC_API_SubscriberConfig_DestroyObject(AsmRegionBlocksHandle);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = VGC_API_SubscriberInfo_DestroyObject(AsmSubscriberInfoHandle);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		status = VGC_API_Term();
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		AsmMplVgvInitialized = false;
	}

	return status;
}

SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetCurrentSubscriptionStatus");

	if(peSubscriptionStatus == NULL)
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);
	
	*peSubscriptionStatus = AsmMplVgvSubscriptionStatus;

ASM_EXIT_POINT
	return status;
}

SYSTEM_STATUS ASM_MPL_VGV_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
										 const uint32_t* payload, 
										 uint32_t payload_size)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	
	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_ReceiveMessage");
	ASM_LOG_FN_ENTRY();
	switch (eEventType)
	{
	case E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE:
	case E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE:
		status = ASM_MPL_VGV_SubscriptionStatusUpdate();
		break;
	default:
		break;
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

static SYSTEM_STATUS ASMLIB_MPL_GetSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	uint32_t num_blocks = 0U;
	uint8_t nDynamicSubscriptionBit = 0U;
	uint8_t bIsPaired = 0U;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_GetSubscriptionStatus");

	if(peSubscriptionStatus == NULL)
	{
		status = ASM_COMMON_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

	status = VGC_API_SubscriberInfo_IsCardPaired(AsmSubscriberInfoHandle, &bIsPaired);
	ASM_ERR_OK_GO(status);

	if(bIsPaired == 0U)
	{
		/* We want to avoid handling every subscriber info update, so set the call back ONLY if the smart card is not paired */
		status = VGC_API_SubscriberInfo_SetClientNotify(AsmSubscriberInfoHandle, ASM_MPL_VGV_SubscriberInfoCallback);
		ASM_ERR_OK_GO(status);

		/* check an edge case when is paired was changed between previous is paired call and set client notify */
		status = VGC_API_SubscriberInfo_IsCardPaired(AsmSubscriberInfoHandle, &bIsPaired);
		ASM_ERR_OK_GO(status);
	}

	if(bIsPaired == 1U)
	{
		/* unregister monitoring for paired status */
		status = VGC_API_SubscriberInfo_SetClientNotify(AsmSubscriberInfoHandle, NULL);
		ASM_ERR_OK_GO(status);

		status = VGC_API_SubscriberConfig_GetNumberOfRegionBlocks(AsmRegionBlocksHandle, &num_blocks);
		ASM_ERR_OK_GO(status);

		if(num_blocks > AsmMplVgvSubscriptionBlockNum)
		{
			status = VGC_API_SubscriberConfig_GetRegionBit(AsmRegionBlocksHandle, AsmMplVgvSubscriptionBlockNum, 
				AsmMplVgvSubscriptionBitNum, &nDynamicSubscriptionBit); /* 1 – represents Zone B (second block) */
			ASM_ERR_OK_GO(status);

			if( nDynamicSubscriptionBit == 1U)
			{
				*peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED;
			}
			else
			{
				*peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED;
			}
		}
		else
		{
			status = ASM_COMMON_STATUS_NOT_SUPPORTED;
			ASM_LOG_ERROR_2("Number of smart card blocks = %d, expected block = %d", 
				num_blocks, AsmMplVgvSubscriptionBlockNum);
			ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
	}
ASM_EXIT_POINT
	/* also if there is an error in the work with VGV we do not want the ASM will fail 
	due to SC removal or any other problem with SC. So In the case of error just return 
	unknown subscription status and change the return status to OK */
	if((!SYSTEM_STATUS_IS_OK(status)) && (peSubscriptionStatus != NULL))
	{
		*peSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
		status = ASM_COMMON_STATUS_OK;
	}

	return status;
}

static SYSTEM_STATUS ASM_MPL_VGV_SubscriptionStatusUpdate(void)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	ASMLIB_SUBSCRIPTION_STATUS eNewStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

	DIAG_DECLARE_FUNCTION("ASM_MPL_VGV_SubscriptionStatusUpdate");

	status = ASMLIB_MPL_GetSubscriptionStatus(&eNewStatus);
	ASM_ERR_OK_GO(status);

	if((eNewStatus != E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN) && (AsmMplVgvSubscriptionStatus != eNewStatus))
	{
		ASM_LOG_MIL_2("Dynamic subscription status changed, old = %d, new = %d", AsmMplVgvSubscriptionStatus, eNewStatus);
		AsmMplVgvSubscriptionStatus = eNewStatus;
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED, 
			(void*)(&AsmMplVgvSubscriptionStatus), sizeof(AsmMplVgvSubscriptionStatus));
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	return status;
}


static VGC_API_STATUS ASM_MPL_VGV_SubscriberInfoCallback( VGC_API_Handle obj_handle)
{
	return ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE, NULL, 0U);
}

static VGC_API_STATUS ASM_MPL_VGV_RegionBlocksNotifyCallback(VGC_API_Handle	obj_handle)
{
	return ASM_SendMessage(E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE, NULL, 0U);
}

