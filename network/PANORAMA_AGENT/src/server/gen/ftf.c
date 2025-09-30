/*
		Copyright (c) NDS Limited 2013

		P R O P R I E T A R Y & C O N F I D E N T I A L

		The copyright of this code and related documentation together with
		any other associated intellectual property rights are vested in
		NDS Limited and may not be used except in accordance with the terms
		of the licence that you have entered into with NDS Limited.
		Use of this material without an express licence from NDS Limited
		shall be an infringement of copyright and any other intellectual
		property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "libpan.h"
#include "ftf.h"
#include "pan_mt.h"

typedef struct PAN_FTHandler_tag {
	union{
	PAN_DownloadHandler down;
	PAN_UploadHandler up;
	} func;
	uint32_t userTag;
}PAN_FTHandler_t;

static PAN_FTHandler_t s_panFTHandlers[PAN_FT_FILETYPE_LAST]; /* for both */
static FTF_CompleteListener_t s_completeListener = NULL;
static uint32_t s_completeListenerTag = 0U;

static SYSTEM_STATUS FTF_FT_Restart(FTF_DATA_t* ftData);
static FTF_DATA_t* getFtfData(PAN_FT_TRANSFER_HANDLE ftHandle);
static SYSTEM_STATUS setFtfData(FTF_DATA_t* ftData);
static void FTF_FT_End(FTF_DATA_t* ftData);
static void FTF_FT_StartMw(void *data);
static void PAN_NotifyTransferStatus_panCtx(void * data);

/* temporary static solution */
#define MAX_FTF_DATA 16U
static FTF_DATA_t* ftf_data_storage[MAX_FTF_DATA];

/*###########################################*/
/*# helper functions #*/
/*###########################################*/

static FTF_DATA_t* getFtfData(PAN_FT_TRANSFER_HANDLE ftHandle)
{
	FTF_DATA_t* rv = ftf_data_storage[ftHandle];
	PANOS_DECLARE_FUNCTION("getFtfData");
	/* TEMP static solution */
	if (rv==NULL || rv->panFt.ftHandle != ftHandle)
	{
		rv=NULL;
		PANOS_LOG_INFO("FTF_DATA not found: %d",ftHandle);
	}
	return rv;
}


static SYSTEM_STATUS FTF_FT_Restart(FTF_DATA_t* ftData)
{
	/* TODO */
	return PAN_STATUS_OK;
}
static SYSTEM_STATUS setFtfData(FTF_DATA_t* ftData)
{
	/* TEMP static solution */
	ftf_data_storage[ftData->panFt.ftHandle]=ftData;
	return PAN_STATUS_OK;
}

static void FTF_FT_StartMw(void *data)
{
	PAN_FT_TRANSFER_HANDLE ftHandle = *((PAN_FT_TRANSFER_HANDLE*) data);
	FTF_DATA_t* t;
	PAN_STAT panStat = PAN_STATUS_OK;
	PAN_FTHandler_t h;
	PANOS_DECLARE_FUNCTION("FTF_FT_StartMw");

	t = getFtfData(ftHandle);	
	E_CND(t);
	t->delayHandle = PAN_MT_DELAYED_CALL_NULL;
	PAN_NotifyTransferStatus(ftHandle, PAN_FT_STATUS_REQUESTED, panStat, NULL);
	
	h = s_panFTHandlers[t->panFt.fileType];
	if (t->panFt.direction==PAN_FT_UPLOAD)
	{
		panStat = h.func.up(&t->panFt, h.userTag);
	}
	else
	{
		panStat = h.func.down(&t->panFt, h.userTag);
	}
	E(panStat);
E_EXIT:
	return;
}

/*###########################################*/
/*# external API implementation #*/
/*###########################################*/

FTF_DATA_t* FTF_DATA_alloc(void)
{	
	FTF_DATA_t* rv = (FTF_DATA_t*) PANOS_CAlloc(1U, sizeof(FTF_DATA_t));
	PANOS_DECLARE_FUNCTION("FTF_DATA_alloc");
	E_CND(rv!=NULL);
E_EXIT:
	return rv;
}
void FTF_DATA_free(FTF_DATA_t* ftData)
{
	FTF_DATA_t* f=ftData;
	if (f != NULL)
	{
		ftf_data_storage[f->panFt.ftHandle]=NULL;
		if (f->delayHandle != PAN_MT_DELAYED_CALL_NULL)
		{
			PAN_MT_DelayedCallCancel(f->delayHandle);
			f->delayHandle = PAN_MT_DELAYED_CALL_NULL;
		}
		PANOS_VZFree(f->panFt.uri);
		PANOS_VZFree(f->panFt.username);
		PANOS_VZFree(f->panFt.password);
		PANOS_VZFree(f->panFt.fileNameHint);
		PANOS_VZFree(f->commandKey);
		PANOS_VZFree(f->errorMessage);
		PANOS_VFree(f);
	}
}

SYSTEM_STATUS FTF_RegisterCompleteListener(FTF_CompleteListener_t listener, uint32_t user_tag)
{
	s_completeListener = listener;
	s_completeListenerTag = user_tag;
	/* TODO: update about finished FTs */
	return PAN_STATUS_OK;
}

void FTF_UnregisterCompleteListener(FTF_CompleteListener_t listener)
{
	if (listener==s_completeListener)
	{
		s_completeListener = NULL;
		s_completeListenerTag = 0U;
	}
}

SYSTEM_STATUS FTF_FT_Start(FTF_DATA_t** ftData, uint32_t delaySeconds)
{
	SYSTEM_STATUS sysStat = PAN_STATUS_FAILURE;
	bool isInStorage=false;
	uint32_t i;
	FTF_DATA_t* t=NULL;
	PANOS_DECLARE_FUNCTION("FTF_FT_Start");
	/* - Transfer ownership */
	E_CND(ftData);	
	t=*ftData;
	*ftData=NULL;
	/* - Check input */
	E_CND(t);
	t->transferStatus = PAN_FT_STATUS_NEW;
	t->started = t->plannedStartTime; /* will be used as a default in case DS does not report upon actual starting */
	E_CND(t->panFt.fileType < PAN_FT_FILETYPE_LAST && t->panFt.fileType > PAN_FT_FILETYPE_UNKNOWN);
	E_CND(s_panFTHandlers[t->panFt.fileType].func.up != NULL); /* up for now, as up & down are the same type */
	for (i=1;i<MAX_FTF_DATA;++i)
	{
		if(ftf_data_storage[i]==NULL)
		{
			break;
		}
	}
	E_CND(i<MAX_FTF_DATA);
	t->panFt.ftHandle = i;
	sysStat = setFtfData(t);	
	E(sysStat);
	isInStorage = true;
	if (delaySeconds==0)
	{
		FTF_FT_StartMw(&t->panFt.ftHandle);
	}
	else
	{
		sysStat = PAN_MT_DelayedCallByVal(FTF_FT_StartMw, &t->panFt.ftHandle, sizeof(t->panFt.ftHandle), delaySeconds*1000U, &t->delayHandle );
	}	
	E(sysStat);
E_EXIT:
	if (!IS_OK(sysStat))
	{		
		if (isInStorage)
		{
			ftf_data_storage[t->panFt.ftHandle] = NULL;
		}
		FTF_DATA_free(t);
	}
	return sysStat;
}
static void FTF_FT_End(FTF_DATA_t* ftData)
{
	PANOS_DECLARE_FUNCTION("FTF_FT_End");

	if (s_completeListener!=NULL)
	{
		s_completeListener(ftData,s_completeListenerTag);
		/* TODO: remove it from DB */
		FTF_DATA_free(ftData);
	}
	/* else - In case no listener, the listener will be called after registration */

	return;
}

SYSTEM_STATUS FTF_init(void)
{	
	/* TODO: run over all past FT, and restart/resolve them */
	(void) FTF_FT_Restart(NULL);
	return PAN_STATUS_OK;
}

void FTF_term(void)
{
	int i;

	for (i=0;i<MAX_FTF_DATA;++i)
	{
		if(ftf_data_storage[i]!=NULL)
		{
			FTF_DATA_free(ftf_data_storage[i]);
		}
	}
}

/*###########################################*/
/*# libpan.h's file transfer implementation #*/
/*###########################################*/

PAN_STAT PAN_RegisterDownloadHandler(PAN_DownloadHandler downloadHandler, PAN_FT_FILETYPE_t type, uint32_t user_tag)
{
	SYSTEM_STATUS sysStat = PAN_STAT_OK;
	PANOS_DECLARE_FUNCTION("PAN_RegisterDownloadHandler");
	switch (type)
	{
		case PAN_FT_FILETYPE_DOWN_1_FIRMWARE_UPGRADE_IMAGE:
		case PAN_FT_FILETYPE_DOWN_2_WEB_CONTENT:
		case PAN_FT_FILETYPE_DOWN_3_FIRMWARE_UPGRADE_IMAGE:
			s_panFTHandlers[type].func.down=downloadHandler;
			s_panFTHandlers[type].userTag=user_tag;
			break;
		default:
			sysStat = PAN_STAT_ERR;
			PANOS_LOG_FATAL("using the wrong function!");
			E_AB(sysStat);
			break;
	}
E_EXIT:
	return sysStat;
}
PAN_STAT PAN_RegisterUploadHandler(PAN_UploadHandler uploadHandler, PAN_FT_FILETYPE_t type, uint32_t user_tag)
{
	SYSTEM_STATUS sysStat = PAN_STAT_OK;
	PANOS_DECLARE_FUNCTION("PAN_RegisterDownloadHandler");	
	switch (type)
	{
		case PAN_FT_FILETYPE_UP_1_VENDOR_CONFIGURATION_FILE:
		case PAN_FT_FILETYPE_UP_2_VENDOR_LOG_FILE:
			s_panFTHandlers[type].func.up=uploadHandler;
			s_panFTHandlers[type].userTag=user_tag;
			break;
		default:
			sysStat = PAN_STAT_ERR;
			PANOS_LOG_FATAL("using the wrong function!");
			E_AB(sysStat);
			break;
	}
E_EXIT:
	return sysStat;
}


typedef struct FT_STATUS_CHANGE_TAG{
	PAN_FT_STATUS_t from;
	PAN_FT_STATUS_t to;
	PAN_FT_DIRECTION_t direction;
	bool notify;
} FT_STATUS_CHANGE_t;
static FT_STATUS_CHANGE_t allowedChanges[]=
{
	{PAN_FT_STATUS_NEW			, PAN_FT_STATUS_REQUESTED	, PAN_FT_DOWNLOAD, false},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_STARTED		, PAN_FT_DOWNLOAD, false},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_COMPLETED	, PAN_FT_DOWNLOAD, false},
	{PAN_FT_STATUS_STARTED		, PAN_FT_STATUS_COMPLETED	, PAN_FT_DOWNLOAD, false},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_APPLIED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_STARTED		, PAN_FT_STATUS_APPLIED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_COMPLETED	, PAN_FT_STATUS_APPLIED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_FAILED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_STARTED		, PAN_FT_STATUS_FAILED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_COMPLETED	, PAN_FT_STATUS_FAILED		, PAN_FT_DOWNLOAD, true},
	{PAN_FT_STATUS_NEW			, PAN_FT_STATUS_REQUESTED	, PAN_FT_UPLOAD, false},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_STARTED		, PAN_FT_UPLOAD, false},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_COMPLETED	, PAN_FT_UPLOAD, false},
	{PAN_FT_STATUS_STARTED		, PAN_FT_STATUS_COMPLETED	, PAN_FT_UPLOAD, true},
	{PAN_FT_STATUS_REQUESTED	, PAN_FT_STATUS_FAILED		, PAN_FT_UPLOAD, true},
	{PAN_FT_STATUS_STARTED		, PAN_FT_STATUS_FAILED		, PAN_FT_UPLOAD, true},
};

void PAN_NotifyTransferStatus(PAN_FT_TRANSFER_HANDLE ftHandle, PAN_FT_STATUS_t transferStatus, PAN_STAT status, const char* errorMessage)
{
	FTF_DATA_t* t = getFtfData(ftHandle);
	bool found=false;
	int i;
	PANOS_DECLARE_FUNCTION("PAN_NotifyTransferStatus");
	if (t==NULL)
	{
		PANOS_LOG_ERROR("Unknown ftHandle: %d",ftHandle);
		E_GO;
	}
	for (i=0;i<ARRAY_SIZE(allowedChanges);++i)
	{
		if(		(t->panFt.direction == allowedChanges[i].direction)
			&&	(t->transferStatus == allowedChanges[i].from)
			&&	(transferStatus == allowedChanges[i].to))
		{
			found=true;
			t->isToNotify=allowedChanges[i].notify;
		}
	}
	if (!found)
	{
		PANOS_LOG_ERROR("for %s ID %d, ignoring new status:%d, old staus was:%d",(t->panFt.direction == PAN_FT_UPLOAD)?"UPLOAD":"DOWNLOAD",ftHandle,transferStatus,t->transferStatus);
		E_GO;
	}
	switch(transferStatus)
	{
		case PAN_FT_STATUS_STARTED:
			t->started = PANOS_TIME_GetTime();
			break;
		case PAN_FT_STATUS_COMPLETED:
			t->ended = PANOS_TIME_GetTime();
			break;
		case PAN_FT_STATUS_APPLIED:
			t->ended = PANOS_TIME_GetTime();
			break;
		case PAN_FT_STATUS_FAILED:
			t->failureReason = status;
			PANOS_VZFree(t->errorMessage);
			t->errorMessage = PANOS_StrDup((errorMessage)?errorMessage:"");
			break;
	}
	t->transferStatus=transferStatus;
	if(t->isToNotify)
	{
		PAN_MT_CallByVal(PAN_NotifyTransferStatus_panCtx , (void*) &ftHandle, sizeof(ftHandle));
	}
E_EXIT:
	return;
}

static void PAN_NotifyTransferStatus_panCtx(void * data)
{
	FTF_DATA_t* t = getFtfData(*((PAN_FT_TRANSFER_HANDLE*)data));
	
	if(t->isToNotify)
	{
		FTF_FT_End(t);
	}	
}
