/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "vgc_api.h"
#include "asm_common.h"
#include "asm_test_debug.h"
#include "asm_test_utils.h"
#include "asm_test_vgv.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ASM_TEST_STUBS_VGV_TEST_STATUS AsmVgvStubsFuncStatuses;

static ASM_TEST_STUBS_VGV_TEST_PARAMS AsmVgvStubsFuncParams;

static VGC_API_ClientNotify* pSubscriberConfigNotify = NULL;

static VGC_API_ClientNotify* pSubscriberInfoNotify = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
VGC_API_STATUS VGC_API_Init(void)
{
	return AsmVgvStubsFuncStatuses.VGC_API_Init_Status;
}

VGC_API_STATUS VGC_API_SubscriberInfo_CreateObject (VGC_API_Handle *obj_handle)
{
	AsmVgvStubsFuncParams.SubscriberInfoHandle = 100U;
	*obj_handle = AsmVgvStubsFuncParams.SubscriberInfoHandle;
	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_CreateObject_Status;
}

VGC_API_STATUS VGC_API_SubscriberConfig_CreateObject (VGC_API_Handle *obj_handle)
{
	AsmVgvStubsFuncParams.SubscriberConfigHandle = 200U;
	*obj_handle = AsmVgvStubsFuncParams.SubscriberConfigHandle;
	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_CreateObject_Status;
}

VGC_API_STATUS VGC_API_SubscriberConfig_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify)
{
	if(AsmVgvStubsFuncParams.SubscriberConfigHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	pSubscriberConfigNotify = pNotify;

	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_SetClientNotify_Status;
}

VGC_API_STATUS VGC_API_SubscriberConfig_DestroyObject (VGC_API_Handle obj_handle)
{
	if(AsmVgvStubsFuncParams.SubscriberConfigHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	AsmVgvStubsFuncParams.SubscriberConfigHandle = 0xFFFFFFFFU;

	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_DestroyObject_Status;
}

VGC_API_STATUS VGC_API_SubscriberInfo_DestroyObject (VGC_API_Handle obj_handle)
{
	if(AsmVgvStubsFuncParams.SubscriberInfoHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	AsmVgvStubsFuncParams.SubscriberInfoHandle = 0xFFFFFFFFU;

	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_DestroyObject_Status;
}

VGC_API_STATUS VGC_API_SubscriberInfo_SetClientNotify (VGC_API_Handle obj_handle, VGC_API_ClientNotify *pNotify)
{
	if(AsmVgvStubsFuncParams.SubscriberInfoHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	pSubscriberInfoNotify = pNotify;

	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_SetClientNotify_Status;
}

VGC_API_STATUS VGC_API_Term(void)
{
	return AsmVgvStubsFuncStatuses.VGC_API_Term_Status;
}

VGC_API_STATUS VGC_API_SubscriberInfo_IsCardPaired (VGC_API_Handle obj_handle, uint8_t *paired)
{
	if(AsmVgvStubsFuncParams.SubscriberInfoHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	*paired = AsmVgvStubsFuncParams.SubscriberInfo_IsCardPaired;
	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_IsCardPaired_Status;
}

VGC_API_STATUS VGC_API_SubscriberConfig_GetNumberOfRegionBlocks (VGC_API_Handle obj_handle, uint32_t *num_blocks)
{
	if(AsmVgvStubsFuncParams.SubscriberConfigHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	*num_blocks = AsmVgvStubsFuncParams.SubscriberConfig_NumberOfRegionBlocks;
	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status;
}

VGC_API_STATUS VGC_API_SubscriberConfig_GetRegionBit (VGC_API_Handle obj_handle, uint32_t block_num, uint32_t bit_num, uint8_t *bit)
{
	if(AsmVgvStubsFuncParams.SubscriberConfigHandle != obj_handle)
	{
		return VGC_API_STATUS_OBJECT_NOT_FOUND;
	}

	*bit = AsmVgvStubsFuncParams.SubscriberConfig_RegionBit;
	return AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_GetRegionBit_Status;
}

void ASM_VGV_STUBS_Init(void)
{
	AsmVgvStubsFuncStatuses.VGC_API_Init_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_CreateObject_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_CreateObject_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_SetClientNotify_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_DestroyObject_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_DestroyObject_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_SetClientNotify_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_Term_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberInfo_IsCardPaired_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status = VGC_API_STATUS_OK;
	AsmVgvStubsFuncStatuses.VGC_API_SubscriberConfig_GetRegionBit_Status = VGC_API_STATUS_OK;

	AsmVgvStubsFuncParams.SubscriberInfoHandle = 0xFFFFFFFFU;
	AsmVgvStubsFuncParams.SubscriberConfigHandle = 0xFFFFFFFFU;
	AsmVgvStubsFuncParams.SubscriberConfig_NumberOfRegionBlocks = 2;
	AsmVgvStubsFuncParams.SubscriberInfo_IsCardPaired = 1U;
	AsmVgvStubsFuncParams.SubscriberConfig_RegionBit = 1U;
}

ASM_TEST_STUBS_VGV_TEST_STATUS* ASM_VGV_STUBS_GetFuncStatuses(void)
{
	return &AsmVgvStubsFuncStatuses;
}

ASM_TEST_STUBS_VGV_TEST_PARAMS* ASM_VGV_STUBS_GetFuncParams(void)
{
	return &AsmVgvStubsFuncParams;
}

void ASM_VGV_STUBS_NotifySubscriberConfigUpdate(void)
{
	if(pSubscriberConfigNotify != NULL)
	{
		pSubscriberConfigNotify(AsmVgvStubsFuncParams.SubscriberConfigHandle);
	}
}

void ASM_VGV_STUBS_NotifySubscriberInfoUpdate(void)
{
	if(pSubscriberInfoNotify != NULL)
	{
		pSubscriberInfoNotify(AsmVgvStubsFuncParams.SubscriberInfoHandle);
	}
}
