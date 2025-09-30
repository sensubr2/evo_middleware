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
#include "asm_common.h"
#include "asm_test_debug.h"
#include "asm_test_common.h"
#include "asm_test_utils.h"
#include "asm_test_mfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ASM_TEST_STUBS_MSM_MFS_TEST_STATUS AsmTestMFSStubsFunc;
static ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS AsmTestMFSStubsParams;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



SYSTEM_STATUS MSM_MFS_Init(void)
{
	return AsmTestMFSStubsFunc.MSM_MFS_Init_Status;
}

SYSTEM_STATUS MSM_MFS_Term(void)
{
	return AsmTestMFSStubsFunc.MSM_MFS_Terminate_Status;
}

SYSTEM_STATUS	MSM_MFS_Vfile_Open (SYSTEMLOCATOR_Handle				vfile_locator,
                                    MSM_MFS_FILE_PERMISSION             file_permission,
									MSM_MFS_VFILE_HANDLE	*pVFile_handle)
{
	if (pVFile_handle==NULL)
	{
		return MSM_MFS_STATUS_ERROR;
	}
	if (*pVFile_handle!=MSM_MFS_VFILE_HANDLE_ILLEGAL)
	{
		return MSM_MFS_STATUS_ERROR;
	}
	*pVFile_handle=1;
	return AsmTestMFSStubsFunc.MSM_MFS_VfileOpen_Status;
}

SYSTEM_STATUS MSM_MFS_Vfile_Close (MSM_MFS_VFILE_HANDLE vfile_handle)
{
	if (vfile_handle==MSM_MFS_VFILE_HANDLE_ILLEGAL)
	{
		return MSM_MFS_STATUS_ERROR;
	}
	return AsmTestMFSStubsFunc.MSM_MFS_VfileClose_Status;
}

SYSTEM_STATUS MSM_MFS_Vfile_GetStart (MSM_MFS_VFILE_HANDLE	vfile_handle, 
									  MSM_REF_POINT			relative_to,
									  MSM_VFILE_POSITION   *pVfile_start)
{
	if ((vfile_handle==MSM_MFS_VFILE_HANDLE_ILLEGAL) || (pVfile_start==NULL)) 
	{
		return MSM_MFS_STATUS_ERROR;
	}
	pVfile_start->offset = AsmTestMFSStubsParams.vfile_start_offset;
	return AsmTestMFSStubsFunc.MSM_MFS_VfileGetStart_Status;

}

SYSTEM_STATUS MSM_MFS_Vfile_GetEnd (MSM_MFS_VFILE_HANDLE	vfile_handle, 
									MSM_REF_POINT			relative_to,
									MSM_VFILE_POSITION     *pVfile_end)
{
	if ((vfile_handle==MSM_MFS_VFILE_HANDLE_ILLEGAL) || (pVfile_end==NULL)) 
	{
		return MSM_MFS_STATUS_ERROR;
	}
	/* put something different from bof */
	pVfile_end->offset = AsmTestMFSStubsParams.vfile_end_offset;
	return AsmTestMFSStubsFunc.MSM_MFS_VfileGetEnd_Status;

}


void ASM_MFS_STUBS_Init(void)
{
	AsmTestMFSStubsFunc.MSM_MFS_Init_Status = MSM_MFS_STATUS_OK;
	AsmTestMFSStubsFunc.MSM_MFS_Terminate_Status = MSM_MFS_STATUS_OK;
	AsmTestMFSStubsFunc.MSM_MFS_VfileClose_Status = MSM_MFS_STATUS_OK;
	AsmTestMFSStubsFunc.MSM_MFS_VfileOpen_Status = MSM_MFS_STATUS_OK;
	AsmTestMFSStubsFunc.MSM_MFS_VfileGetStart_Status = MSM_MFS_STATUS_OK;
	AsmTestMFSStubsFunc.MSM_MFS_VfileGetEnd_Status = MSM_MFS_STATUS_OK;

	memset(&AsmTestMFSStubsParams, 0, sizeof(ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS));
}

ASM_TEST_STUBS_MSM_MFS_TEST_STATUS* ASM_MSM_MFS_STUBS_GetFuncStatuses(void)
{
	return &AsmTestMFSStubsFunc;
}

ASM_TEST_STUBS_MSM_MFS_TEST_PARAMS* ASM_MSM_MFS_STUBS_GetFuncParams(void)
{
	return &AsmTestMFSStubsParams;
}

void AsmMsmMfsStubsSetVfileData(xint64_t vfile_start_offset,
								xint64_t vfile_end_offset,
								SYSTEM_STATUS start_return_status,
								SYSTEM_STATUS end_return_status)
{
	AsmTestMFSStubsParams.vfile_start_offset=vfile_start_offset;
	AsmTestMFSStubsParams.vfile_end_offset=vfile_end_offset;
	AsmTestMFSStubsFunc.MSM_MFS_VfileGetStart_Status = start_return_status;
	AsmTestMFSStubsFunc.MSM_MFS_VfileGetEnd_Status = end_return_status;
}

void AsmMsmMfsStubsClearVfileData(void)
{
	AsmTestMFSStubsParams.vfile_end_offset=i64zero;
	AsmTestMFSStubsParams.vfile_start_offset=i64zero;
}












