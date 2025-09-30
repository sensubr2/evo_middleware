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

#ifndef SBM_STUB_H
#define SBM_STUB_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "stdint.h"
#include "stdbool.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum SBM_USERBOOKING_Init_Stub_
{
	SBM_USERBOOKING_Init_Stub_OK,
	SBM_USERBOOKING_Init_Stub_Error
}SBM_USERBOOKING_Init_Stub;

typedef enum SBM_USERBOOKING_Term_Stub_
{
	SBM_USERBOOKING_Term_Stub_OK,
	SBM_USERBOOKING_Term_Stub_Error
}SBM_USERBOOKING_Term_Stub;

typedef enum SBM_USERBOOKING_CreateClient_Stub_
{
	SBM_USERBOOKING_CreateClient_Stub_OK,
	SBM_USERBOOKING_CreateClient_Stub_Error
}SBM_USERBOOKING_CreateClient_Stub;

typedef enum SBM_USERBOOKING_DeleteClient_Stub_
{
	SBM_USERBOOKING_DeleteClient_Stub_OK,
	SBM_USERBOOKING_DeleteClient_Stub_Error
}SBM_USERBOOKING_DeleteClient_Stub;

typedef enum SBM_USERBOOKING_GetCurrentReadyState_Stub_
{
	SBM_USERBOOKING_GetCurrentReadyState_Stub_OK,
	SBM_USERBOOKING_GetCurrentReadyState_Stub_Error
}SBM_USERBOOKING_GetCurrentReadyState_Stub;

typedef enum SBM_USERBOOKING_RegisterReadyStateListener_Stub_
{
	SBM_USERBOOKING_RegisterReadyStateListener_Stub_OK,
	SBM_USERBOOKING_RegisterReadyStateListener_Stub_Error
}SBM_USERBOOKING_RegisterReadyStateListener_Stub;

typedef enum SBM_JOB_Init_Stub_
{
	SBM_JOB_Init_Stub_OK,
	SBM_JOB_Init_Stub_Error
}SBM_JOB_Init_Stub;

typedef enum SBM_JOB_Term_Stub_
{
	SBM_JOB_Term_Stub_OK,
	SBM_JOB_Term_Stub_Error
}SBM_JOB_Term_Stub;

typedef enum SBM_JOB_CreateClient_Stub_
{
	SBM_JOB_CreateClient_Stub_OK,
	SBM_JOB_CreateClient_Stub_Error
}SBM_JOB_CreateClient_Stub;

typedef enum SBM_JOB_DestroyClient_Stub_
{
	SBM_JOB_DestroyClient_Stub_OK,
	SBM_JOB_DestroyClient_Stub_Error
}SBM_JOB_DestroyClient_Stub;

typedef enum SBM_JOB_AssetAcquisition_InitSession_Stub_
{
	SBM_JOB_AssetAcquisition_InitSession_Stub_OK,
	SBM_JOB_AssetAcquisition_InitSession_Stub_Error
}SBM_JOB_AssetAcquisition_InitSession_Stub;

typedef enum SBM_JOB_AssetAcquisition_TermSession_Stub_
{
	SBM_JOB_AssetAcquisition_TermSession_Stub_OK,
	SBM_JOB_AssetAcquisition_TermSession_Stub_Error
}SBM_JOB_AssetAcquisition_TermSession_Stub;

typedef enum SBM_JOB_AssetAcquisition_Request_Stub_
{
	SBM_JOB_AssetAcquisition_Request_Stub_OK,
	SBM_JOB_AssetAcquisition_Request_Stub_Error
}SBM_JOB_AssetAcquisition_Request_Stub;
				   
typedef enum SBM_JOB_AssetAcquisition_Cancel_Stub_
{
	SBM_JOB_AssetAcquisition_Cancel_Stub_OK,
	SBM_JOB_AssetAcquisition_Cancel_Stub_Error
}SBM_JOB_AssetAcquisition_Cancel_Stub;

typedef enum SBM_JOB_AssetAcquisition_CreateParams_Stub_
{
	SBM_JOB_AssetAcquisition_CreateParams_Stub_OK,
	SBM_JOB_AssetAcquisition_CreateParams_Stub_Error
}SBM_JOB_AssetAcquisition_CreateParams_Stub;

typedef enum SBM_JOB_AssetAcquisition_DestroyParams_Stub_
{
	SBM_JOB_AssetAcquisition_DestroyParams_Stub_OK,
	SBM_JOB_AssetAcquisition_DestroyParams_Stub_Error
}SBM_JOB_AssetAcquisition_DestroyParams_Stub;

typedef enum SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_
{
	SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_OK,
	SBM_JOB_AssetAcquisition_SetIntegerParam_Stub_Error
}SBM_JOB_AssetAcquisition_SetIntegerParam_Stub;

typedef enum SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_
{
	SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_OK,
	SBM_JOB_AssetAcquisition_SetBooleanParam_Stub_Error
}SBM_JOB_AssetAcquisition_SetBooleanParam_Stub;

typedef enum SBM_JOB_AssetAcquisition_SetStringParam_Stub_
{
	SBM_JOB_AssetAcquisition_SetStringParam_Stub_OK,
	SBM_JOB_AssetAcquisition_SetStringParam_Stub_Error
}SBM_JOB_AssetAcquisition_SetStringParam_Stub;

/*****************************************************************************\
 \Functions prototypes
\*****************************************************************************/

void SBM_STUB_register_ResetStub(void);

/*SBM_USERBOOKING */
void SBM_STUB_register_SBM_USERBOOKING_Init(SBM_USERBOOKING_Init_Stub stub_to_use);

void SBM_STUB_register_SBM_USERBOOKING_Term(SBM_USERBOOKING_Term_Stub stub_to_use);

void SBM_STUB_register_SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CreateClient_Stub stub_to_use);

void SBM_STUB_register_SBM_USERBOOKING_DeleteClient(SBM_USERBOOKING_DeleteClient_Stub stub_to_use);

void SBM_STUB_register_SBM_USERBOOKING_GetCurrentReadyState(SBM_USERBOOKING_GetCurrentReadyState_Stub stub_to_use);

void SBM_STUB_register_SBM_USERBOOKING_RegisterReadyStateListener(SBM_USERBOOKING_RegisterReadyStateListener_Stub stub_to_use);

/*SBM_JOB*/

void SBM_STUB_register_SBM_JOB_Init(SBM_JOB_Init_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_Term(SBM_JOB_Term_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_CreateClient_Stub(SBM_JOB_CreateClient_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_DestroyClient_Stub(SBM_JOB_DestroyClient_Stub stub_to_use);

/*SBM_ASSET_ACQUISITION*/	

void SBM_STUB_register_SBM_JOB_AssetAcquisition_InitSession(SBM_JOB_AssetAcquisition_InitSession_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_TermSession(SBM_JOB_AssetAcquisition_TermSession_Stub stub_to_use);
											  
void SBM_STUB_register_SBM_JOB_AssetAcquisition_Request(SBM_JOB_AssetAcquisition_Request_Stub stub_to_use);
				   
void SBM_STUB_register_SBM_JOB_AssetAcquisition_Cancel(SBM_JOB_AssetAcquisition_Cancel_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_CreateParams(SBM_JOB_AssetAcquisition_CreateParams_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_DestroyParams(SBM_JOB_AssetAcquisition_DestroyParams_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetIntegerParam(SBM_JOB_AssetAcquisition_SetIntegerParam_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetBooleanParam(SBM_JOB_AssetAcquisition_SetBooleanParam_Stub stub_to_use);

void SBM_STUB_register_SBM_JOB_AssetAcquisition_SetStringParam(SBM_JOB_AssetAcquisition_SetStringParam_Stub stub_to_use);

#endif /* SBM_STUB_H */

