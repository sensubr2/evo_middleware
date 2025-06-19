/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Catalog management unit test
*  File Name           :  appcatalog_stubs.c
*  Author              :  Anil Chatty, Anusha Raykar
*  Originated          :
*
*  Description         :  stubs to functions accessed by appcatalog.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>

#include "type.h"
#include "apitype.h"
#include "appinfo.h"
#include "string.h"

#include "apiofs.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "xtvtypes.h"
#include "apicontext.h"



static UBYTE f_uri[40] = "http://10.201.73.4/";

/* These are the flags used to cover different scenarios of the API */
int malloc_flag = 0;
int generic_flag = 0;
/*
generic_flag = 1 - Uri flag
generic_flag = 2 - Object Number flag
generic_flag = 3 - ofsObject flag
generic_flag = 4 - ofsgetObjectAttribute flag
*/

int objName_flag = 0;
int ofsGetObjAttri_flag	= 0;

void set_valid_uri(void);
void set_invalid_uri(void);


typedef enum{
	DM_STATE_IDLE,
	DM_STATE_TUNING,
	DM_STATE_ACQUIRING_DSMCC_FILELIST,
	DM_STATE_ACQUIRING_DSMCC_FILE,
	DM_STATE_ACQUIRING_HTTP_FILE,
	DM_STATE_ZOMBIE
}DownloadManagerState;



void AcquireDSMCCFile(void);
STATUS ENGAPISystemGetClientValidURI(UBYTE** uri);
STATUS APISendSelfEvent (unsigned long event, void *payload, int payload_length);
STATUS AppDownloadStatusHandler(ULONG event, void* payload);
STATUS DownloadManager_HandleDSMCCTimeOut(void);
STATUS ENGAPIStreamStateLiveTune(void *locator, ULONG  *conflict_handle, BOOLEAN force_tune,USHORT *tune_state, BOOLEAN is_conversion_required);
STATUS APPMGRHandleDVBURL(UBYTE *szURL);
STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id);

DsmccDSState DSMCCDataSource_getCurentState();
DownloadManagerState DownloadManager_getCurrentState();




/* ---------------------- Stubbed methods ------------------ */
void* APIMalloc(size_t size)
{
	void *ptr = NULL;
	
	if(malloc_flag == 0)
	{
		ptr = malloc(size);
		printf("\nstub:: allocated 0x%x\n",ptr);
		return ptr;
	}
	else
	{
		return NULL;
	}	
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing 0x%x\n",ptr);
	free(ptr);
}

void set_valid_uri(void)
{
	memcpy(f_uri, "http://10.201.73.4/", 40);
}

void set_invalid_uri(void)
{
	memcpy(f_uri, "http://10.20.33.44", 40);
}

STATUS ENGAPISystemGetClientValidURI(UBYTE** uri)
{
	if(generic_flag == 1)
	{
		return NOT_OK;
	}
	else 
	{
		*uri = f_uri;
		return OK;
	}
}

STATUS APISendSelfEvent (unsigned long event, void *payload, int payload_length)
{
	return OK;
}

STATUS HTTPDataSource_HandleSALReply(SalReplyData* respData)
{
	return OK;
}

STATUS DownloadManager_SalReplyHandler(SalReplyData* repData)
{
	return OK;
}

STATUS APIOfsGetNoOfObjects(UBYTE *ofs_url,
                    UBYTE *obj_path,
                    USHORT *no_of_objects)
{
	if(generic_flag == 2)
	{
		*no_of_objects = 1;
		return OK;
	}
	else
	{
		return ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE;
	}

}

STATUS APIOfsGetObjectNameList(UBYTE *ofs_url,
                               USHORT *no_of_objects,
                               OBJECT_REQUEST *object_request,
                               OBJ_NAME_LIST *obj_name_list)
{
	if(objName_flag == 1)
	{
		return ERROR;
	}
	return OK;
}

void CloneString(char** dst,char* src)
{
	return;
}

STATUS DSMCCDATASOurce_GetDelayAcquisitionStatus(BOOLEAN *delayStatus)
{
	*delayStatus = TRUE;
	return OK;
}

void AcquireDSMCCFile(void)
{
	return;
}

STATUS AppCatalog_PageEventHandler(ULONG event, void* payload)
{
	return OK;
}

STATUS DSMCCDataSource_HandleSALReply(SalReplyData* respData)
{
	return OK;
}

STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag)
{
	if(generic_flag == 3)
	{
		return ERROR;
	}
	else
	{
		return OK;
	}
}

STATUS APIOfsObjectClose (OBJ_TAG object_tag)
{
	return OK;
}

STATUS AppDownloadStatusHandler(ULONG event, void* payload)
{
	return OK;
}

STATUS DSMCCDataSource_HandleDSMCCTimeOut()
{
	return OK;
}

STATUS DSMCCDATASOurce_SetDelayeAcquisitionStatus(BOOLEAN status)
{
	return OK;
}

STATUS DownloadManager_HandleDSMCCTimeOut(void)
{
	return OK;
}

STATUS ENGAPIStreamStateLiveTune(void *locator,
    ULONG  *conflict_handle, BOOLEAN force_tune,
    USHORT *tune_state, BOOLEAN is_conversion_required)
{
	return OK;
}

STATUS APPMGRHandleDVBURL(UBYTE *szURL)
{
	return OK;
}


STATUS APIOfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
	if(generic_flag == 4)
	{
		memset(pobjectattr,0,sizeof(OFS_OBJECT_ATTRIBUTES));
		pobjectattr->object_size.data[0] = 2;
	}
	return OK;
}


STATUS APIOfsObjectReadData(OBJ_TAG object_tag,UBYTE *buffer,ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read)
{
	return OK;
}

STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id)
{
	return OK;
}

DsmccDSState DSMCCDataSource_getCurentState()
{
    return DSMCC_DS_STATE_TUNING;
}

DownloadManagerState DownloadManager_getCurrentState()
{
    return DM_STATE_TUNING;
}


