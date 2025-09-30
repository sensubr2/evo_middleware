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

#ifndef PREFS_STUB_H
#define PREFS_STUB_H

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
typedef enum PREFS_API_Init_Stub_
{
	PREFS_API_Init_Stub_OK,
	PREFS_API_Init_Stub_Error
} PREFS_API_Init_Stub;

typedef enum PREFS_API_Term_Stub_
{
	PREFS_API_Term_Stub_OK,
	PREFS_API_Term_Stub_Error
} PREFS_API_Term_Stub;

typedef enum PREFS_API_CreateSession_Stub_
{
	PREFS_API_CreateSession_Stub_OK,
	PREFS_API_CreateSession_Stub_Error
} PREFS_API_CreateSession_Stub;

typedef enum PREFS_API_DestroySession_Stub_
{
	PREFS_API_DestroySession_Stub_OK,
	PREFS_API_DestroySession_Stub_Error
} PREFS_API_DestroySession_Stub;

typedef enum PREFS_API_Session_GetMap_Stub_
{
	PREFS_API_Session_GetMap_Stub_OK,
	PREFS_API_Session_GetMap_Stub_NoMap,
	PREFS_API_Session_GetMap_Stub_Error
} PREFS_API_Session_GetMap_Stub;

typedef enum PREFS_API_Session_CreateMap_Stub_
{
	PREFS_API_Session_CreateMap_Stub_OK,
	PREFS_API_Session_CreateMap_Stub_Error
} PREFS_API_Session_CreateMap_Stub;

typedef enum PREFS_API_Session_CommitPermanent_Stub_
{
	PREFS_API_Session_CommitPermanent_Stub_OK,
	PREFS_API_Session_CommitPermanent_Stub_Error
} PREFS_API_Session_CommitPermanent_Stub;

typedef enum PREFS_API_Map_SetByteArray_Stub_
{
	PREFS_API_Map_SetByteArray_Stub_OK,
	PREFS_API_Map_SetByteArray_Stub_Error
} PREFS_API_Map_SetByteArray_Stub;

typedef enum PREFS_API_Map_GetByteArray_Stub_
{
	PREFS_API_Map_GetByteArray_Stub_OK,
	PREFS_API_Map_GetByteArray_Stub_Error
} PREFS_API_Map_GetByteArray_Stub;

typedef enum PREFS_API_Map_SetUint32_Stub_
{
	PREFS_API_Map_SetUint32_Stub_OK,
	PREFS_API_Map_SetUint32_Stub_Error
} PREFS_API_Map_SetUint32_Stub;

typedef enum PREFS_API_Map_GetUint32_Stub_
{
	PREFS_API_Map_GetUint32_Stub_OK,
	PREFS_API_Map_GetUint32_Stub_Error
} PREFS_API_Map_GetUint32_Stub;

typedef enum PREFS_API_Map_Remove_Stub_
{
	PREFS_API_Map_Remove_Stub_OK,
	PREFS_API_Map_Remove_Stub_Error
} PREFS_API_Map_Remove_Stub;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  
    @return None 
*/
void PREFS_STUB_ResetStub(void);

void PREFS_STUB_register_PREFS_API_Init(PREFS_API_Init_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Term(PREFS_API_Term_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_CreateSession (PREFS_API_CreateSession_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_DestroySession (PREFS_API_DestroySession_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Session_GetMap (PREFS_API_Session_GetMap_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Session_CreateMap (PREFS_API_Session_CreateMap_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Session_CommitPermanent (PREFS_API_Session_CommitPermanent_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Map_SetByteArray (PREFS_API_Map_SetByteArray_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Map_GetByteArray (PREFS_API_Map_GetByteArray_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Map_SetUint32 (PREFS_API_Map_SetUint32_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Map_GetUint32 (PREFS_API_Map_GetUint32_Stub stub_to_use);

void PREFS_STUB_register_PREFS_API_Map_Remove (PREFS_API_Map_Remove_Stub stub_to_use);

/*===========================================================================*/

#endif /* PREFS_STUB_H */

