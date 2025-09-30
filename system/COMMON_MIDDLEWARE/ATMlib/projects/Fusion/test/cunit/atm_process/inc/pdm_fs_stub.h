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

#ifndef PDM_FS_STUB_H
#define PDM_FS_STUB_H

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
typedef enum PDM_FS_Init_Stub_
{
	PDM_FS_Init_Stub_OK,
	PDM_FS_Init_Stub_Error
} PDM_FS_Init_Stub;

typedef enum PDM_FS_Term_Stub_
{
	PDM_FS_Term_Stub_OK,
	PDM_FS_Term_Stub_Error
} PDM_FS_Term_Stub;

typedef enum PDM_FS_RegisterStateListener_Stub_
{
	PDM_FS_RegisterStateListener_Stub_OK,
	PDM_FS_RegisterStateListener_Stub_Error
} PDM_FS_RegisterStateListener_Stub;

typedef enum PDM_FS_UnregisterStateListener_Stub_
{
	PDM_FS_UnregisterStateListener_Stub_OK,
	PDM_FS_UnregisterStateListener_Stub_Error
} PDM_FS_UnregisterStateListener_Stub;

typedef enum PDM_FS_SetForcedRequest_Stub_
{
	PDM_FS_SetForcedRequest_Stub_OK,
	PDM_FS_SetForcedRequest_Stub_Error
} PDM_FS_SetForcedRequest_Stub;

typedef enum PDM_FS_GetCurrentState_Stub_
{
	PDM_FS_GetCurrentState_Stub_OK,
	PDM_FS_GetCurrentState_Stub_Error
} PDM_FS_GetCurrentState_Stub;

typedef enum PDM_FS_AcknowledgeStateChange_Stub_
{
	PDM_FS_AcknowledgeStateChange_Stub_OK,
	PDM_FS_AcknowledgeStateChange_Stub_Error
} PDM_FS_AcknowledgeStateChange_Stub;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  
    @return None 
*/
void PDM_FS_STUB_ResetStub(void);

void PDM_FS_STUB_register_PDM_FS_Init(PDM_FS_Init_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_Term(PDM_FS_Term_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_RegisterStateListener(PDM_FS_RegisterStateListener_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_UnregisterStateListener(PDM_FS_UnregisterStateListener_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_SetForcedRequest(PDM_FS_SetForcedRequest_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_GetCurrentState(PDM_FS_GetCurrentState_Stub stub_to_use);

void PDM_FS_STUB_register_PDM_FS_AcknowledgeStateChange(PDM_FS_AcknowledgeStateChange_Stub stub_to_use);
/*===========================================================================*/

#endif /* PDM_FS_STUB_H */

