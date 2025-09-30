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

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/



#ifndef _ASM_TEST_VGV_H_
#define _ASM_TEST_VGV_H_

#include "nds/xstd.h"

typedef struct _ASM_TEST_STUBS_VGV_TEST_STATUS
{
	SYSTEM_STATUS VGC_API_Init_Status;
	SYSTEM_STATUS VGC_API_SubscriberInfo_CreateObject_Status;
	SYSTEM_STATUS VGC_API_SubscriberConfig_CreateObject_Status;
	SYSTEM_STATUS VGC_API_SubscriberConfig_SetClientNotify_Status;
	SYSTEM_STATUS VGC_API_SubscriberConfig_DestroyObject_Status;
	SYSTEM_STATUS VGC_API_SubscriberInfo_DestroyObject_Status;
	SYSTEM_STATUS VGC_API_SubscriberInfo_SetClientNotify_Status;
	SYSTEM_STATUS VGC_API_Term_Status;
	SYSTEM_STATUS VGC_API_SubscriberInfo_IsCardPaired_Status;
	SYSTEM_STATUS VGC_API_SubscriberConfig_GetNumberOfRegionBlocks_Status;
	SYSTEM_STATUS VGC_API_SubscriberConfig_GetRegionBit_Status;
}ASM_TEST_STUBS_VGV_TEST_STATUS;

typedef struct _ASM_TEST_STUBS_VGV_TEST_PARAMS
{
	uint32_t SubscriberInfoHandle;
	uint32_t SubscriberConfigHandle;
	uint32_t SubscriberConfig_NumberOfRegionBlocks;
	uint8_t SubscriberInfo_IsCardPaired;
	uint8_t SubscriberConfig_RegionBit;
}ASM_TEST_STUBS_VGV_TEST_PARAMS;

void ASM_VGV_STUBS_Init(void);

ASM_TEST_STUBS_VGV_TEST_STATUS* ASM_VGV_STUBS_GetFuncStatuses(void);

ASM_TEST_STUBS_VGV_TEST_PARAMS* ASM_VGV_STUBS_GetFuncParams(void);

void ASM_VGV_STUBS_NotifySubscriberConfigUpdate(void);

void ASM_VGV_STUBS_NotifySubscriberInfoUpdate(void);


#endif  /* _ASM_TEST_VGV_H_ */

