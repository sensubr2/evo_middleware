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
#include <stdio.h>
#include <string.h>
#include "atm_test_debug.h"

/* project include files */
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_map.h"
#include "prefs_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define MAX_KEY_SIZE		30
#define MAX_DATA_SIZE		256
#define MAX_BLACKLIST_SIZE	180
#define MAX_PROFILE_SIZE	164
#define MAX_PREFS_KEYS		3 
#define MAX_MAPS_NUM		2

typedef struct PREFS_STUB_ARRAY_INFO_
{
	char		key[MAX_KEY_SIZE];
	uint8_t		data[MAX_DATA_SIZE];
	union
	{
		uint32_t	data_length;	/*length of array*/
		uint32_t	var;			/*for uint32_t variable*/
	};
}PREFS_STUB_ARRAY_INFO;

typedef struct PREFS_STUB_MAP_INFO_
{
	char		mapName[MAX_KEY_SIZE];
	PREFS_API_MapHandle mapHandle;
	PREFS_STUB_ARRAY_INFO ArraysInfo[MAX_PREFS_KEYS];
}PREFS_STUB_MAP_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static PREFS_STUB_ARRAY_INFO* FindKey(PREFS_API_MapHandle mapHandle, const char* key);
static PREFS_STUB_ARRAY_INFO* AllocArrayInfo(PREFS_API_MapHandle mapHandle);
static void ClearGlobalVars(void);

/*OK stubs*/
SYSTEM_STATUS PREFS_API_Init_StubOK(void);
SYSTEM_STATUS PREFS_API_Term_StubOK(void);
SYSTEM_STATUS PREFS_API_CreateSession_StubOK(PREFS_API_SessionHandle *l_session_handle);
SYSTEM_STATUS PREFS_API_DestroySession_StubOK(PREFS_API_SessionHandle l_session_handle);
SYSTEM_STATUS PREFS_API_Session_GetMap_StubOK(PREFS_API_SessionHandle l_session_handle, 
											  const char* l_map_name, 
										      PREFS_API_MapHandle *l_map_handle);
SYSTEM_STATUS PREFS_API_Session_CreateMap_StubOK(PREFS_API_SessionHandle l_session_handle, 
											     const char* l_map_name, 
											     PREFS_API_MapHandle *pMapHandle);
SYSTEM_STATUS PREFS_API_Session_CommitPermanent_StubOK(PREFS_API_SessionHandle l_session_handle);
SYSTEM_STATUS PREFS_API_Map_SetByteArray_StubOK(PREFS_API_MapHandle mapHandle, 
											    const char* key, 
											    uint8_t *byte_array, 
											    uint32_t array_length);
SYSTEM_STATUS PREFS_API_Map_GetByteArray_StubOK(PREFS_API_MapHandle mapHandle, 
											    const char* key, 
											    uint8_t *byte_array, 
											    uint32_t *array_length);
SYSTEM_STATUS PREFS_API_Map_SetUint32_StubOK(PREFS_API_MapHandle mapHandle, 
										     const char* key, 
									         uint32_t uint32Value);
SYSTEM_STATUS PREFS_API_Map_GetUint32_StubOK(PREFS_API_MapHandle mapHandle, 
										     const char* key, 
										     uint32_t *uint32Value);
SYSTEM_STATUS PREFS_API_Map_Remove_StubOK(PREFS_API_MapHandle mapHandle, 
									      const char* key);

/*Error stubs*/
SYSTEM_STATUS PREFS_API_Init_StubError(void);
SYSTEM_STATUS PREFS_API_Term_StubError(void);
SYSTEM_STATUS PREFS_API_CreateSession_StubError(PREFS_API_SessionHandle *l_session_handle);
SYSTEM_STATUS PREFS_API_DestroySession_StubError(PREFS_API_SessionHandle l_session_handle);
SYSTEM_STATUS PREFS_API_Session_GetMap_StubError(PREFS_API_SessionHandle l_session_handle, 
												 const char* l_map_name, 
												 PREFS_API_MapHandle *l_map_handle);
SYSTEM_STATUS PREFS_API_Session_GetMap_StubNoMap(PREFS_API_SessionHandle l_session_handle, 
												 const char* l_map_name, 
												 PREFS_API_MapHandle *l_map_handle);
SYSTEM_STATUS PREFS_API_Session_CreateMap_StubError(PREFS_API_SessionHandle l_session_handle, 
													const char* l_map_name, 
													PREFS_API_MapHandle *pMapHandle);
SYSTEM_STATUS PREFS_API_Session_CommitPermanent_StubError(PREFS_API_SessionHandle l_session_handle);
SYSTEM_STATUS PREFS_API_Map_SetByteArray_StubError(PREFS_API_MapHandle mapHandle, 
											       const char* key, 
											       uint8_t *byte_array, 
											       uint32_t array_length);
SYSTEM_STATUS PREFS_API_Map_GetByteArray_StubError(PREFS_API_MapHandle mapHandle, 
												   const char* key, 
											       uint8_t *byte_array, 
											       uint32_t *array_length);
SYSTEM_STATUS PREFS_API_Map_SetUint32_StubError(PREFS_API_MapHandle mapHandle, 
												const char* key, 
												uint32_t uint32Value);
SYSTEM_STATUS PREFS_API_Map_GetUint32_StubError(PREFS_API_MapHandle mapHandle, 
												const char* key, 
												uint32_t *uint32Value);
SYSTEM_STATUS PREFS_API_Map_Remove_StubError(PREFS_API_MapHandle mapHandle, 
											 const char* key);
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static PREFS_STUB_MAP_INFO prefsMaps[MAX_MAPS_NUM];

SYSTEM_STATUS (*pPREFS_API_Init) (void)= PREFS_API_Init_StubOK;
SYSTEM_STATUS (*pPREFS_API_Term) (void)= PREFS_API_Term_StubOK;
SYSTEM_STATUS (*pPREFS_API_CreateSession) (PREFS_API_SessionHandle *l_session_handle)= PREFS_API_CreateSession_StubOK;
SYSTEM_STATUS (*pPREFS_API_DestroySession)(PREFS_API_SessionHandle l_session_handle) = PREFS_API_DestroySession_StubOK;
SYSTEM_STATUS (*pPREFS_API_Session_GetMap)(PREFS_API_SessionHandle l_session_handle, 
									       const char* l_map_name, 
										   PREFS_API_MapHandle *l_map_handle) = PREFS_API_Session_GetMap_StubOK;
SYSTEM_STATUS (*pPREFS_API_Session_CreateMap)(PREFS_API_SessionHandle l_session_handle, 
											  const char* l_map_name, 
											  PREFS_API_MapHandle *pMapHandle) = PREFS_API_Session_CreateMap_StubOK;
											  
SYSTEM_STATUS (*pPREFS_API_Session_CommitPermanent)(PREFS_API_SessionHandle l_session_handle) = PREFS_API_Session_CommitPermanent_StubOK;
SYSTEM_STATUS (*pPREFS_API_Map_SetByteArray)(PREFS_API_MapHandle mapHandle, 
											 const char* key, 
											 uint8_t *byte_array, 
											 uint32_t array_length) = PREFS_API_Map_SetByteArray_StubOK;
SYSTEM_STATUS (*pPREFS_API_Map_GetByteArray) (PREFS_API_MapHandle mapHandle, 
											 const char* key, 
											 uint8_t *byte_array, 
											 uint32_t *array_length) = PREFS_API_Map_GetByteArray_StubOK;
SYSTEM_STATUS (*pPREFS_API_Map_SetUint32) (PREFS_API_MapHandle mapHandle, 
										   const char* key, 
									       uint32_t uint32Value) = PREFS_API_Map_SetUint32_StubOK;
SYSTEM_STATUS (*pPREFS_API_Map_GetUint32) (PREFS_API_MapHandle mapHandle, 
										   const char* key, 
										   uint32_t *uint32Value) = PREFS_API_Map_GetUint32_StubOK;
SYSTEM_STATUS (*pPREFS_API_Map_Remove) (PREFS_API_MapHandle mapHandle, 
									    const char* key) = PREFS_API_Map_Remove_StubOK;
											  

													  
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Init(void)
{
	return pPREFS_API_Init();
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Term(void)
{
	ClearGlobalVars();
	return pPREFS_API_Term();
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_CreateSession(PREFS_API_SessionHandle *l_session_handle)
{
	return pPREFS_API_CreateSession(l_session_handle);
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_DestroySession(PREFS_API_SessionHandle l_session_handle)
{
	return pPREFS_API_DestroySession(l_session_handle);
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Session_GetMap(PREFS_API_SessionHandle l_session_handle, 
									   const char* l_map_name, 
									   PREFS_API_MapHandle *l_map_handle)
{
	return pPREFS_API_Session_GetMap(l_session_handle, l_map_name, l_map_handle);
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Session_CreateMap(PREFS_API_SessionHandle l_session_handle, 
										  const char* l_map_name, 
										  PREFS_API_MapHandle *pMapHandle)
{

	return pPREFS_API_Session_CreateMap(l_session_handle, l_map_name, pMapHandle);

	
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Session_CommitPermanent(PREFS_API_SessionHandle l_session_handle)
{
	return pPREFS_API_Session_CommitPermanent(l_session_handle);
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Map_SetByteArray(PREFS_API_MapHandle mapHandle, 
										 const char* key, 
										 uint8_t *byte_array, 
										 uint32_t array_length)
{
	return pPREFS_API_Map_SetByteArray(mapHandle, key, byte_array, array_length);
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Map_GetByteArray(PREFS_API_MapHandle mapHandle, 
										const char* key, 
										uint8_t *byte_array, 
										uint32_t *array_length)
{
	return pPREFS_API_Map_GetByteArray(mapHandle, key, byte_array, array_length);

	
}

/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Map_SetUint32(PREFS_API_MapHandle mapHandle, const char* key, uint32_t uint32Value)
{

	return pPREFS_API_Map_SetUint32(mapHandle, key, uint32Value);
}
/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Map_GetUint32(PREFS_API_MapHandle mapHandle, const char* key, uint32_t *uint32Value)
{
	return pPREFS_API_Map_GetUint32(mapHandle, key, uint32Value);
}
	
/*===========================================================================*/
SYSTEM_STATUS PREFS_API_Map_Remove(PREFS_API_MapHandle mapHandle, const char* key)
{
	return pPREFS_API_Map_Remove(mapHandle, key);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static PREFS_STUB_ARRAY_INFO* FindKey(PREFS_API_MapHandle mapHandle, const char* key)
{
	PREFS_STUB_ARRAY_INFO *data_info = NULL;
	int i_ind, j_ind;
	int maxKeyLen = strlen(key);

	for (i_ind=0; i_ind<MAX_MAPS_NUM; i_ind++)
	{
		if (prefsMaps[i_ind].mapHandle == mapHandle)
		{
			for (j_ind=0; j_ind<MAX_PREFS_KEYS; j_ind++)
			{
				if (strlen(prefsMaps[i_ind].ArraysInfo[j_ind].key) == maxKeyLen)
				{
					if (strncmp(prefsMaps[i_ind].ArraysInfo[j_ind].key, key, maxKeyLen) == 0)
					{
						data_info = &prefsMaps[i_ind].ArraysInfo[j_ind];
						return(data_info);
					}
				}
			}
		}
	}


	return(data_info);
}

/*---------------------------------------------------------------------------*/
static PREFS_STUB_ARRAY_INFO* AllocArrayInfo(PREFS_API_MapHandle mapHandle)
{
	PREFS_STUB_ARRAY_INFO *data_info = NULL;
	int i_ind, j_ind;

	for (i_ind=0; i_ind<MAX_MAPS_NUM; i_ind++)
	{
		if (prefsMaps[i_ind].mapHandle == mapHandle)
		{
			for (j_ind=0; j_ind<MAX_PREFS_KEYS; j_ind++)
			{
				if (prefsMaps[i_ind].ArraysInfo[j_ind].key[0] == '\0')
				{
					data_info = &prefsMaps[i_ind].ArraysInfo[j_ind];
					return(data_info);
				}
			}
		}
	}

	return(data_info);
}

/*---------------------------------------------------------------------------*/
static void ClearGlobalVars(void)
{
	int i_ind;
	for (i_ind=0; i_ind<MAX_MAPS_NUM; i_ind++)
	{
		prefsMaps[i_ind].mapHandle = 0;
		prefsMaps[i_ind].mapName[0] = '\0';
	}
}

/*****************************************************************************/
/***********************		Stub functions 	   ***********************/
/*****************************************************************************/
void PREFS_STUB_ResetStub(void)
{
	pPREFS_API_Init = PREFS_API_Init_StubOK;
	pPREFS_API_Term = PREFS_API_Term_StubOK;
	pPREFS_API_CreateSession = PREFS_API_CreateSession_StubOK;
	pPREFS_API_DestroySession = PREFS_API_DestroySession_StubOK;
	pPREFS_API_Session_GetMap = PREFS_API_Session_GetMap_StubOK;
	pPREFS_API_Session_CreateMap = PREFS_API_Session_CreateMap_StubOK;
	pPREFS_API_Session_CommitPermanent = PREFS_API_Session_CommitPermanent_StubOK;
	pPREFS_API_Map_SetByteArray = PREFS_API_Map_SetByteArray_StubOK;
	pPREFS_API_Map_GetByteArray = PREFS_API_Map_GetByteArray_StubOK;
	pPREFS_API_Map_SetUint32 = PREFS_API_Map_SetUint32_StubOK;
	pPREFS_API_Map_GetUint32 = PREFS_API_Map_GetUint32_StubOK;
	pPREFS_API_Map_Remove = PREFS_API_Map_Remove_StubOK;
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Init(PREFS_API_Init_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Init_Stub_OK:
			pPREFS_API_Init = PREFS_API_Init_StubOK;
			break;
		case PREFS_API_Init_Stub_Error:
			pPREFS_API_Init = PREFS_API_Init_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Term(PREFS_API_Term_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Term_Stub_OK:
			pPREFS_API_Term = PREFS_API_Term_StubOK;
			break;
		case PREFS_API_Term_Stub_Error:
			pPREFS_API_Term = PREFS_API_Term_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_CreateSession (PREFS_API_CreateSession_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_CreateSession_Stub_OK:
			pPREFS_API_CreateSession = PREFS_API_CreateSession_StubOK;
			break;
		case PREFS_API_CreateSession_Stub_Error:
			pPREFS_API_CreateSession = PREFS_API_CreateSession_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_DestroySession (PREFS_API_DestroySession_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_DestroySession_Stub_OK:
			pPREFS_API_DestroySession = PREFS_API_DestroySession_StubOK;
			break;
		case PREFS_API_DestroySession_Stub_Error:
			pPREFS_API_DestroySession = PREFS_API_DestroySession_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Session_GetMap (PREFS_API_Session_GetMap_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Session_GetMap_Stub_OK:
			pPREFS_API_Session_GetMap = PREFS_API_Session_GetMap_StubOK;
			break;
		case PREFS_API_Session_GetMap_Stub_NoMap:
			pPREFS_API_Session_GetMap = PREFS_API_Session_GetMap_StubNoMap;
			break;
		case PREFS_API_Session_GetMap_Stub_Error:
			pPREFS_API_Session_GetMap = PREFS_API_Session_GetMap_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Session_CreateMap (PREFS_API_Session_CreateMap_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Session_CreateMap_Stub_OK:
			pPREFS_API_Session_CreateMap = PREFS_API_Session_CreateMap_StubOK;
			break;
		case PREFS_API_Session_CreateMap_Stub_Error:
			pPREFS_API_Session_CreateMap = PREFS_API_Session_CreateMap_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Session_CommitPermanent (PREFS_API_Session_CommitPermanent_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Session_CommitPermanent_Stub_OK:
			pPREFS_API_Session_CommitPermanent = PREFS_API_Session_CommitPermanent_StubOK;
			break;
		case PREFS_API_Session_CommitPermanent_Stub_Error:
			pPREFS_API_Session_CommitPermanent = PREFS_API_Session_CommitPermanent_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Map_SetByteArray (PREFS_API_Map_SetByteArray_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Map_SetByteArray_Stub_OK:
			pPREFS_API_Map_SetByteArray = PREFS_API_Map_SetByteArray_StubOK;
			break;
		case PREFS_API_Map_SetByteArray_Stub_Error:
			pPREFS_API_Map_SetByteArray = PREFS_API_Map_SetByteArray_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Map_GetByteArray (PREFS_API_Map_GetByteArray_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Map_GetByteArray_Stub_OK:
			pPREFS_API_Map_GetByteArray = PREFS_API_Map_GetByteArray_StubOK;
			break;
		case PREFS_API_Map_GetByteArray_Stub_Error:
			pPREFS_API_Map_GetByteArray = PREFS_API_Map_GetByteArray_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Map_SetUint32 (PREFS_API_Map_SetUint32_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Map_SetUint32_Stub_OK:
			pPREFS_API_Map_SetUint32 = PREFS_API_Map_SetUint32_StubOK;
			break;
		case PREFS_API_Map_SetUint32_Stub_Error:
			pPREFS_API_Map_SetUint32 = PREFS_API_Map_SetUint32_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Map_GetUint32 (PREFS_API_Map_GetUint32_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Map_GetUint32_Stub_OK:
		    pPREFS_API_Map_GetUint32 = PREFS_API_Map_GetUint32_StubOK;
			break;
		case PREFS_API_Map_GetUint32_Stub_Error:
			pPREFS_API_Map_GetUint32 = PREFS_API_Map_GetUint32_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
void PREFS_STUB_register_PREFS_API_Map_Remove (PREFS_API_Map_Remove_Stub stub_to_use)
{
	switch (stub_to_use)
	{
		case PREFS_API_Map_Remove_Stub_OK:
			pPREFS_API_Map_Remove = PREFS_API_Map_Remove_StubOK;
			break;
		case PREFS_API_Map_Remove_Stub_Error:
			pPREFS_API_Map_Remove = PREFS_API_Map_Remove_StubError;
			break;
		default:
			break;
	}
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Init_StubOK(void)
{
	return(PREFS_API_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Term_StubOK(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Term_StubOK)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Term_StubOK");

	return(PREFS_API_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_CreateSession_StubOK(PREFS_API_SessionHandle *l_session_handle)
{
	/*TBD there is more than one session, so need to handle values*/ 
	*l_session_handle = 1;
	return(PREFS_API_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_DestroySession_StubOK(PREFS_API_SessionHandle l_session_handle)
{
	return(PREFS_API_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Session_GetMap_StubOK(PREFS_API_SessionHandle l_session_handle, 
											  const char* l_map_name, 
										      PREFS_API_MapHandle *l_map_handle)
{

	SYSTEM_STATUS status = PREFS_API_STATUS_NO_MAP;
	int mapNameLength = strlen(l_map_name);
	int i_ind;

	for (i_ind=0; i_ind<MAX_MAPS_NUM; i_ind++)
	{
		if (strlen(prefsMaps[i_ind].mapName) == mapNameLength)
		{
			if (strncmp(prefsMaps[i_ind].mapName,l_map_name,mapNameLength) == 0)
			{
				*l_map_handle = prefsMaps[i_ind].mapHandle;
				status = PREFS_API_STATUS_OK;
				break;
			}
		}
	}

	return(status);
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Session_CreateMap_StubOK(PREFS_API_SessionHandle l_session_handle, 
											     const char* l_map_name, 
											     PREFS_API_MapHandle *pMapHandle)
{
	SYSTEM_STATUS status = PREFS_API_STATUS_FAILURE;

	static PREFS_API_MapHandle mapHandle = 0;

	int i_ind, j_ind;

	for (i_ind=0; i_ind<MAX_MAPS_NUM; i_ind++)
	{
		if (prefsMaps[i_ind].mapHandle == 0)
		{
			mapHandle++;
			prefsMaps[i_ind].mapHandle = mapHandle;
			strncpy(prefsMaps[i_ind].mapName, l_map_name, strlen(l_map_name)); 
			*pMapHandle = mapHandle;
			for (j_ind=0; j_ind<MAX_PREFS_KEYS; j_ind++)
			{
				prefsMaps[i_ind].ArraysInfo[j_ind].key[0] = '\0';
				prefsMaps[i_ind].ArraysInfo[j_ind].data[0] = '\0';
				prefsMaps[i_ind].ArraysInfo[j_ind].data_length = 0;
			}
			status = PREFS_API_STATUS_OK;
			break;
		}
	}
	return(status);

}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Session_CommitPermanent_StubOK(PREFS_API_SessionHandle l_session_handle)
{
	return(PREFS_API_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Map_SetByteArray_StubOK(PREFS_API_MapHandle mapHandle, 
											    const char* key, 
											    uint8_t *byte_array, 
											    uint32_t array_length)
{
	PREFS_STUB_ARRAY_INFO *data_info;

	data_info = FindKey(mapHandle, key);
	if (data_info == NULL)
	{/* get new cell */
		data_info = AllocArrayInfo(mapHandle);
		if (data_info == NULL)
		{
			return(PREFS_API_STATUS_INVALID_PARAM);
		}
		
		strncpy(data_info->key, key, MAX_KEY_SIZE);
	}

	data_info->data_length = (array_length < MAX_DATA_SIZE) ? array_length : MAX_DATA_SIZE;
	memcpy(data_info->data, byte_array, MAX_DATA_SIZE);

	return(PREFS_API_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Map_GetByteArray_StubOK(PREFS_API_MapHandle mapHandle, 
											    const char* key, 
											    uint8_t *byte_array, 
											    uint32_t *array_length)
{
	PREFS_STUB_ARRAY_INFO *data_info;
	SYSTEM_STATUS status = PREFS_API_STATUS_INVALID_PARAM;
	int dataLength = 0;

	dataLength = ((*array_length) < MAX_DATA_SIZE) ? (*array_length) : MAX_DATA_SIZE;


	data_info = FindKey(mapHandle, key);
	if (data_info != NULL)
	{
		memcpy(byte_array, data_info->data, dataLength);
		*array_length = data_info->data_length;
		status = PREFS_API_STATUS_OK;
	}	

	return(status);
}

/*---------------------------------------------------------------------------*/													  
SYSTEM_STATUS PREFS_API_Map_SetUint32_StubOK(PREFS_API_MapHandle mapHandle, 
										     const char* key, 
									         uint32_t uint32Value)
{
	PREFS_STUB_ARRAY_INFO *data_info;

	data_info = FindKey(mapHandle, key);
	if (data_info == NULL)
	{/* get new cell */
		data_info = AllocArrayInfo(mapHandle);
		if (data_info == NULL)
		{
			return(PREFS_API_STATUS_INVALID_PARAM);
		}
		
		strncpy(data_info->key, key, MAX_KEY_SIZE);
	}

	data_info->var = uint32Value;

	return(PREFS_API_STATUS_OK);
}
/*---------------------------------------------------------------------------*/											 
SYSTEM_STATUS PREFS_API_Map_GetUint32_StubOK(PREFS_API_MapHandle mapHandle, 
										     const char* key, 
										     uint32_t *uint32Value)
{
	PREFS_STUB_ARRAY_INFO *data_info;
	SYSTEM_STATUS status = PREFS_API_STATUS_INVALID_PARAM;

	data_info = FindKey(mapHandle, key);
	if (data_info != NULL)
	{
		*uint32Value = data_info->var;
		status = PREFS_API_STATUS_OK;
	}	

	return(status);
}
/*---------------------------------------------------------------------------*/											 
SYSTEM_STATUS PREFS_API_Map_Remove_StubOK(PREFS_API_MapHandle mapHandle, 
									      const char* key)
{
	PREFS_STUB_ARRAY_INFO *data_info;
	SYSTEM_STATUS status = PREFS_API_STATUS_FAILURE;

	data_info = FindKey(mapHandle, key);
	if (data_info != NULL)
	{
		data_info->key[0] = '\0';
		data_info->data[0] = '\0';
		data_info->data_length = 0;
		status = PREFS_API_STATUS_OK;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Init_StubError(void)
{
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Term_StubError(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Term_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Term_StubError");

	return(PREFS_API_STATUS_FAILURE);
}


/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_CreateSession_StubError(PREFS_API_SessionHandle *l_session_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_CreateSession_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_CreateSession_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_DestroySession_StubError(PREFS_API_SessionHandle l_session_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_DestroySession_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_DestroySession_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Session_GetMap_StubError(PREFS_API_SessionHandle l_session_handle, 
												 const char* l_map_name, 
												 PREFS_API_MapHandle *l_map_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Session_GetMap_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Session_GetMap_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/												 
SYSTEM_STATUS PREFS_API_Session_GetMap_StubNoMap(PREFS_API_SessionHandle l_session_handle, 
												 const char* l_map_name, 
												 PREFS_API_MapHandle *l_map_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Session_GetMap_StubNoMap)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Session_GetMap_StubNoMap");
	return PREFS_API_STATUS_NO_MAP;
}

/*---------------------------------------------------------------------------*/												 
SYSTEM_STATUS PREFS_API_Session_CreateMap_StubError(PREFS_API_SessionHandle l_session_handle, 
													const char* l_map_name, 
													PREFS_API_MapHandle *pMapHandle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Session_CreateMap_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Session_CreateMap_StubError");
	return(PREFS_API_STATUS_FAILURE);
}
/*---------------------------------------------------------------------------*/				 
SYSTEM_STATUS PREFS_API_Session_CommitPermanent_StubError(PREFS_API_SessionHandle l_session_handle)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Session_CommitPermanent_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Session_CommitPermanent_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/
SYSTEM_STATUS PREFS_API_Map_SetByteArray_StubError(PREFS_API_MapHandle mapHandle, 
											       const char* key, 
											       uint8_t *byte_array, 
											       uint32_t array_length)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Map_SetByteArray_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Map_SetByteArray_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/												   
SYSTEM_STATUS PREFS_API_Map_GetByteArray_StubError(PREFS_API_MapHandle mapHandle, 
												   const char* key, 
											       uint8_t *byte_array, 
											       uint32_t *array_length)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Map_GetByteArray_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Map_GetByteArray_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/														 
SYSTEM_STATUS PREFS_API_Map_SetUint32_StubError(PREFS_API_MapHandle mapHandle, 
												const char* key, 
												uint32_t uint32Value)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Map_SetUint32_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Map_SetUint32_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/												
SYSTEM_STATUS PREFS_API_Map_GetUint32_StubError(PREFS_API_MapHandle mapHandle, 
												const char* key, 
												uint32_t *uint32Value)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Map_GetUint32_StubError)
	ATM_TEST_LOG_REPORT_0("PREFS_API_Map_GetUint32_StubError");
	return(PREFS_API_STATUS_FAILURE);
}

/*---------------------------------------------------------------------------*/												
SYSTEM_STATUS PREFS_API_Map_Remove_StubError(PREFS_API_MapHandle mapHandle, 
											 const char* key)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(PREFS_API_Map_Remove_StubError)
	static int counter = 0;
	
	ATM_TEST_LOG_REPORT_1("PREFS_API_Map_Remove_StubError, counter:[%d]", counter);

	/*since we call this more than once we want to return failure on the second & third call as well*/
	/*this func is called 3 times by the MPL. Failute should be 1)V  2)XV  3) XXV */
	
	if ((counter == 0) || (counter == 2) || (counter == 5))
	{
		counter++;
		return (PREFS_API_STATUS_FAILURE);
	}
	else
	{
		counter++;
		return (PREFS_API_STATUS_OK);
	}
	
		
}
/*---------------------------------------------------------------------------*/
