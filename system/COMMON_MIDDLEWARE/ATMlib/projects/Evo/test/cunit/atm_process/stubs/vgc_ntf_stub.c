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
#include "stdint.h"
#include "stdbool.h"

/* project include files */
#include "Basic.h"
#include <CUnit.h>
#include "atm_debug.h"
#include "vgc_ntf.h"
#include "vgc_ntf_stub.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ILLEGAL_HANDLE		0
#define MAX_NUM_OF_VGC_CLIENTS	2

typedef struct VGC_STUB_CLIENT_INFO
{	
	VGC_NTF_Handle Handle;
	VGC_NTF_ClientNotify *NotifyCallback;
	uint8_t filter[2];
}VGC_STUB_CLIENT_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* Declare DPE Component id for debug logs */
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static VGC_STUB_CLIENT_INFO	VgcClient[MAX_NUM_OF_VGC_CLIENTS]; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int32_t FindClientByHandle(VGC_NTF_Handle obj_handle);
int32_t FindClientByAction(uint8_t action);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Init(void)
{
	uint32_t i_ind;
	for(i_ind = 0; i_ind < MAX_NUM_OF_VGC_CLIENTS; i_ind++)
	{
		VgcClient[i_ind].Handle = ILLEGAL_HANDLE;
		VgcClient[i_ind].NotifyCallback = NULL;
		VgcClient[i_ind].filter[0] = 0;
		VgcClient[i_ind].filter[1] = 0;
	}
	return(VGC_NTF_STATUS_OK);
}

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Term(void)
{
	uint32_t i_ind;

	for(i_ind = 0; i_ind < MAX_NUM_OF_VGC_CLIENTS; i_ind++)
	{
		CU_ASSERT_FATAL(VgcClient[i_ind].Handle == ILLEGAL_HANDLE);
	}

	return(VGC_NTF_STATUS_OK);
}

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Filter_CreateObject (VGC_NTF_Handle *pObjHandle)
{
	static VGC_NTF_Handle handle = 0;
	VGC_NTF_STATUS vgc_status = VGC_NTF_STATUS_OUT_OF_RESOURCES;
	uint32_t i_ind;

	handle++;
	for(i_ind = 0; i_ind < MAX_NUM_OF_VGC_CLIENTS; i_ind++)
	{
		if (VgcClient[i_ind].Handle == ILLEGAL_HANDLE)
		{
			VgcClient[i_ind].Handle = handle;
			(*pObjHandle) = handle;
			vgc_status = VGC_NTF_STATUS_OK;
			break;

		}
	}

	return(vgc_status);
}

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Filter_DestroyObject (VGC_NTF_Handle obj_handle)
{
	int32_t clientIndex;

	clientIndex = FindClientByHandle(obj_handle);
	CU_ASSERT_FATAL(clientIndex != -1);
	if (clientIndex != -1)
	{
		VgcClient[clientIndex].Handle = ILLEGAL_HANDLE;
	}

	return(VGC_NTF_STATUS_OK);
}

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Filter_Configure (VGC_NTF_Handle obj_handle, uint32_t type, uint8_t *filter, uint32_t filter_length)
{
	int32_t clientIndex;

	CU_ASSERT_FATAL(type == VGC_NTF_MW_NOTIFICATION_TYPE);
	CU_ASSERT_FATAL(filter[0] == VGC_NTF_ACTION_ARRAY_FILTER_TYPE);
	CU_ASSERT_FATAL( ((filter[1] == VGC_NTF_MW_NOTIFICATION_DYNAMIC_UPDATE_ACTION) || (filter[1] == VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION)) );
	CU_ASSERT_FATAL(filter_length == 2);

	clientIndex = FindClientByHandle(obj_handle);
	CU_ASSERT_FATAL(clientIndex != -1);
	if (clientIndex != -1)
	{
		VgcClient[clientIndex].filter[0] = filter[0];
		VgcClient[clientIndex].filter[1] = filter[1];
	}


	return(VGC_NTF_STATUS_OK);
}

/*===========================================================================*/
VGC_NTF_STATUS VGC_NTF_Filter_SetClientNotify (VGC_NTF_Handle obj_handle, VGC_NTF_ClientNotify *pNotify)
{
	int32_t clientIndex;

	clientIndex = FindClientByHandle(obj_handle);
	CU_ASSERT_FATAL(clientIndex != -1);
	if (clientIndex != -1)
	{
		VgcClient[clientIndex].NotifyCallback = pNotify;
	}

	return(VGC_NTF_STATUS_OK);
}

/*****************************************************************************/
/***********************		test functions	 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void VGC_NTF_STUB_DPE_SendPam(uint8_t *data, uint32_t length)
{
	int32_t clientIndex;

	clientIndex = FindClientByAction(VGC_NTF_MW_NOTIFICATION_DYNAMIC_UPDATE_ACTION);
	CU_ASSERT_FATAL(clientIndex != -1);
	if (clientIndex != -1)
	{
		VgcClient[clientIndex].NotifyCallback(VgcClient[clientIndex].Handle, data, length);
	}
}

/*===========================================================================*/
void VGC_NTF_STUB_DPE_SendBlacklist(uint8_t *data, uint32_t length)
{
	int32_t clientIndex;

	clientIndex = FindClientByAction(VGC_NTF_MW_NOTIFICATION_CAMPAIGN_ACTION);

	//don't assert cause it can happen (in launch1)
	//CU_ASSERT_FATAL(clientIndex != -1);

	if (clientIndex != -1)
	{
		VgcClient[clientIndex].NotifyCallback(VgcClient[clientIndex].Handle, data, length);
	}

}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

int32_t FindClientByHandle(VGC_NTF_Handle obj_handle)
{
	int32_t i_ind;
	for(i_ind = 0; i_ind < MAX_NUM_OF_VGC_CLIENTS; i_ind++)
	{
		if (VgcClient[i_ind].Handle == obj_handle)
		{
			break;
		}
	}

	if (i_ind == MAX_NUM_OF_VGC_CLIENTS)
	{
		i_ind = -1;
	}

	return(i_ind);
}

int32_t FindClientByAction(uint8_t action)
{
	int32_t i_ind;

	for(i_ind = 0; i_ind < MAX_NUM_OF_VGC_CLIENTS; i_ind++)
	{
		if (VgcClient[i_ind].filter[1] == action)
		{
			break;
		}
	}

	if (i_ind == MAX_NUM_OF_VGC_CLIENTS)
	{
		i_ind = -1;
	}

	return(i_ind);
}
