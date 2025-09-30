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



#ifndef _ASM_TEST_MFS_H_
#define _ASM_TEST_MFS_H_

#include "nds/xstd.h"

#include "msm_mfs.h"


typedef struct _ASM_TEST_STUBS_MSM_MFS_TEST_STATUS
{
	SYSTEM_STATUS MSM_MFS_Init_Status;
	SYSTEM_STATUS MSM_MFS_Terminate_Status;
	SYSTEM_STATUS MSM_MFS_VfileOpen_Status;
	SYSTEM_STATUS MSM_MFS_VfileClose_Status;
	SYSTEM_STATUS MSM_MFS_VfileGetStart_Status;
	SYSTEM_STATUS MSM_MFS_VfileGetEnd_Status;
}ASM_TEST_STUBS_MSM_MFS_TEST_STATUS;

typedef struct _ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS
{
	xint64_t vfile_start_offset;
	xint64_t vfile_end_offset;
}ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS;

void ASM_MFS_STUBS_Init(void);

ASM_TEST_STUBS_MSM_MFS_TEST_STATUS* ASM_MSM_MFS_STUBS_GetFuncStatuses(void);

ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS* ASM_MSM_MFS_STUBS_GetFuncParams(void);

void AsmMsmMfsStubsSetVfileData(xint64_t vfile_start_offset,
								xint64_t vfile_end_offset,
								SYSTEM_STATUS start_return_status,
								SYSTEM_STATUS end_return_status);

void AsmMsmMfsStubsClearVfileData(void);

#endif  /* _ASM_TEST_MFS_H_ */

