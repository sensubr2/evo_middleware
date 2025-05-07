#include <framework/inc/PscClient.h>
#include <framework/inc/PscAdapter.h>
#include "amsDebug.h"
#include "string.h"


AMS_DEBUG_DEFINE_FILE_INFO("PscClient.cpp");

XCLIENT_ID PscClient::clientId_ = 0;
const int AMS_XCLIENT_MSG_GROUPS =	F_XCLIENT_MSG_GROUP_CATALOG_DELETE |
									F_XCLIENT_MSG_GROUP_CATALOG_RECORD |
									F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER |
									F_XCLIENT_MSG_GROUP_CATALOG_ADD |
									F_XCLIENT_MSG_GROUP_PVR_PLAY;

/****************************************************
*
****************************************************/
PscClient* PscClient::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscClient::GetInstance");

	static PscClient pscClient;
	return &pscClient;
}

/****************************************************
*
****************************************************/
void PscClient::Init(const int xclient_msg_group)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscClient::Init");

    XSTATUS     xstatus                             = XSTATUS_ERROR;
	XSTATUS     error_status                        = XSTATUS_OK;
	XUCHAR      data[XUTIL_MAX_FATAL_ERROR_STATUS]  = {0};
	XDATA       fatal_error                         = {0};
	
	AMS_DEBUG_TRACE(("start\n"));


	/*In case of degraded mode the client should not be registered if XTV sends error status*/
	fatal_error.data    = data       ;
	fatal_error.length  = XUTIL_MAX_FATAL_ERROR_STATUS   ;

	xstatus = XUTIL_GetFatalErrorStatus(&fatal_error);
	memcpy(&error_status, fatal_error.data,sizeof(XSTATUS));

	 if((XSTATUS_ERROR == xstatus) || (XSTATUS_DISK_FAIL == error_status))
	 {
	  		AMS_DEBUG_ERROR((" DISK FAIL ERROR \n"));

	 }
	 else
	 {
	 	AMS_DEBUG_TRACE(("Adding the client = %d\n", clientId_));

	if(XCLIENT_Add((unsigned char*)CLIENT_NAME, &clientId_) != 0){
		AMS_DEBUG_ERROR(("XCLIENT_Add failed\n"));
		return;
	}

	if (XCLIENT_Open(clientId_, E_XCLIENT_NOTIFY_TYPE_FUNCTION, PscClient::xclient_notify) != 0) {
		AMS_DEBUG_ERROR(("XCLIENT_Open failed\n"));
		return;
	}

	if(XCLIENT_SetPropNumber(clientId_, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, AMS_XCLIENT_MSG_GROUPS) !=0){

		AMS_DEBUG_ERROR(("XCLIENT_SetPropNumber failed\n"));
		return;
	}


	AMS_DEBUG_TRACE(("succeed clientId = %d\n", clientId_));
}
}

void PscClient::InitPvr()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscClient::InitPvr");
	
	AMS_DEBUG_TRACE(("start\n"));
	SendToObservers(INIT_PVR);
}


/****************************************************
*
****************************************************/
XSTATUS PscClient::xclient_notify(XCLIENT_ID client , XCLIENT_notifyParams *params)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscClient::xclient_notify");

	PscClient::GetInstance()->SendToObservers((unsigned short)client, (void*)params);
	return X_OK;
}


