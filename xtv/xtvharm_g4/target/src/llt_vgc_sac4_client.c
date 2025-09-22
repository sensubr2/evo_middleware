#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "llt_vgc_sac4_client.h"
#include "systemconfig_common.h"



XDEBUG_DEFINE_FILE(__FILE__, LLT);


extern LLT_SAC4_Struct  * gpLltSac4Data;
 

XSTATUS LLT_SAC4_Client_CreateSac (LLT_SAC4_Struct *  pLltSac4Data) {

	unsigned int peerCount = 0;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_CreateSac);

	for(peerCount=0; peerCount < pLltSac4Data->totalNoOfPeers; peerCount++) {

			pLltSac4Data->lltSac4Clients[peerCount].callbackNotifyNumber = 0;
			pLltSac4Data->lltSac4Clients[peerCount].sacData.urlType =  VGC_HOME_NETWORK_URL_TYPE;
			pLltSac4Data->lltSac4Clients[peerCount].sacData.sacNotify = &LLT_SAC4_Client_Notify;

			if( XSTATUS_OK != LLT_VGC_DRM_CreateSac(& (pLltSac4Data->lltSac4Clients[peerCount].sacData) ))  {
				XDEBUG_ERROR_0(0u," LLT_SAC4_Client_CreateSac : LLT_VGC_DRM_CreateSac failed");
				return XSTATUS_ERROR;
			}
   	 }

				
    return XSTATUS_OK;
}
	

VGC_DRM_STATUS LLT_SAC4_Client_Notify(VGC_DRM_HANDLE obj_handle) {
	OSMsg *mesg;
	UBYTE err;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_Notify);

		XDEBUG_MILESTONE_1(0u,"LLT_SAC4_Client_Notify is called for Handle %d", obj_handle);
	
		mesg = OSGetMsgBuffer(MSG_Q_PARAM, &err);  
		if (mesg == NULL) {
			XDEBUG_ERROR_2(0u," LLT_SAC4_Client_Notify : OSGetMsgBuffer failed with Error 0x%x for Session Handle %d", err, obj_handle);
			return VGC_DRM_STATUS_FAIL;
		}

	         if (OSQPost(gpLltSac4Data->lltSac4ClientMsgQ, mesg,0,0,obj_handle) != OS_NO_ERR) {
				 OSFreeMsgBuffer(mesg);
				 XDEBUG_ERROR_1(0u," LLT_SAC4_Client_Notify : OSQPost for Session Handle %d failed", obj_handle);
				 return VGC_DRM_STATUS_FAIL;
	         }
	
		return VGC_DRM_STATUS_OK;
}


void LLT_SAC4_Client_Handler(void* args) {
	OSMsg *msg;
	UBYTE err;
	VGC_DRM_HANDLE sac4Handle;
	VGC_DRM_STATUS status;
	uint32_t  reserved, peerCount, informSac4ClientStatus=NO;
	


	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_Handler);

	while(1) { 

		msg = OSQPend(gpLltSac4Data->lltSac4ClientMsgQ, OS_NO_TIMEOUT, &err);
		if (msg == NULL) {
			XDEBUG_ERROR_1(0u," LLT_SAC4_Client_Handler : OSQPend failed with Error %d", err);
			return;
		}

		sac4Handle = msg->msg_ev;
		OSFreeMsgBuffer(msg);

		for(peerCount=0;peerCount < gpLltSac4Data->totalNoOfPeers; peerCount++) {
			if (gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle==sac4Handle) 
				  break;
		}		
		if (peerCount == gpLltSac4Data->totalNoOfPeers) {
			XDEBUG_ERROR_1(0u," LLT_SAC4_Client_Handler :  callback  came with Handle %d for Unknown Peer. FAILED", sac4Handle);
			return;
		}

		 gpLltSac4Data->lltSac4Clients[peerCount].callbackNotifyNumber++;

		XDEBUG_MILESTONE_3(0u,"LLT_SAC4_Client_Handler : callbackNotifyNumber %d came for Peer %d with Handle %d",  gpLltSac4Data->lltSac4Clients[peerCount].callbackNotifyNumber, peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);

			status = VGC_DRM_Session_GetStatus(gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle,&gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacStatus,&gpLltSac4Data->lltSac4Clients[peerCount].sacData.reserved);
			if(VGC_DRM_STATUS_OK != status)  	{
				LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_GetStatus", gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);
				gpLltSac4Data->lltSac4ClientFailureStatus   |=  (1 << peerCount);
				XDEBUG_ERROR_3(0u," LLT_SAC4_Client_Handler : VGC_DRM_Session_GetStatus  for Peer %d Handle %d sac4_test_failure_criteria=%x failed",peerCount,  gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle,  gpLltSac4Data->lltSac4ClientFailureStatus);
				OSSemPost(gpLltSac4Data->lltSac4ClientSem);	
				return ;
			}
			XDEBUG_MILESTONE_2(0u,"LLT_SAC4_Client_Handler : VGC_DRM_Session_GetStatus  for Peer %d Handle %d passed",peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);
				
			if (XSTATUS_OK ==  LLT_DRM_Validate_Status(VGC_DRM_SESSION_STATUS, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacStatus, "VGC_DRM_Session_GetStatus", gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle) ) {
				gpLltSac4Data->lltSac4ClientSuccessStatus   |=  (1 << peerCount);
				XDEBUG_MILESTONE_4(0u,"LLT_SAC4_Client_Handler : LLT_DRM_Validate_Status OK  for Peer %d Handle %d  status_flags=%x sac4_test_success_status=%x passed",peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacStatus, gpLltSac4Data->lltSac4ClientSuccessStatus);
				if (gpLltSac4Data->lltSac4ClientSuccessStatus == gpLltSac4Data->lltSac4ClientSuccessCriteria)
					informSac4ClientStatus = YES;
			}
			else {
				gpLltSac4Data->lltSac4ClientFailureStatus |=  (1 << peerCount);
				XDEBUG_MILESTONE_4(0u,"LLT_SAC4_Client_Handler : LLT_DRM_Validate_Status FAIL  for Peer %d Handle %d  status_flags=%x sac4_test_failure_criteria=%x failed",peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacStatus, gpLltSac4Data->lltSac4ClientFailureStatus);		
				informSac4ClientStatus = YES;				
			}
		
			status = VGC_DRM_Session_GetProximityInfo(gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, &gpLltSac4Data->lltSac4Clients[peerCount].pLastTryTime, &gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, &gpLltSac4Data->lltSac4Clients[peerCount].pLastRtt);
			if(VGC_DRM_STATUS_OK != status) 	{
				LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_GetProximityInfo", gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);			
				gpLltSac4Data->lltSac4ClientFailureStatus   |=  (1 << peerCount);
				XDEBUG_ERROR_6(0u," LLT_SAC4_Client_Handler : VGC_DRM_Session_GetProximityInfo  for Peer %d Handle %d failed lltSac4ClientFailureStatus=0x%x  pLastTryTime=0x%x pRttStatus=0x%x pLastRtt=%d ms", peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, gpLltSac4Data->lltSac4ClientFailureStatus, gpLltSac4Data->lltSac4Clients[peerCount].pLastTryTime, gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, &gpLltSac4Data->lltSac4Clients[peerCount].pLastRtt);		
				OSSemPost(gpLltSac4Data->lltSac4ClientSem);					
				return ;
			}
			XDEBUG_MILESTONE_5(0u,"LLT_SAC4_Client_Handler : VGC_DRM_Session_GetProximityInfo  for Peer %d Handle %d passed pLastTryTime=0x%x pRttStatus=0x%x pLastRtt=%d ms",peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle,   gpLltSac4Data->lltSac4Clients[peerCount].pLastTryTime, gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, &gpLltSac4Data->lltSac4Clients[peerCount].pLastRtt);

			if (XSTATUS_OK == LLT_DRM_Validate_Status(VGC_DRM_PROXIMITY_STATUS, gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, "VGC_DRM_Session_GetProximityInfo", gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle)) {
				gpLltSac4Data->lltSac4ClientSuccessStatus   |=  (1 << peerCount);
				XDEBUG_MILESTONE_6(0u,"LLT_SAC4_Client_Handler : LLT_DRM_Validate_Status OK  for Peer %d Handle %d passed lltSac4ClientSuccessStatus =0x%x pLastTryTime=0x%x pRttStatus=0x%x pLastRtt=%d ms",peerCount, gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, gpLltSac4Data->lltSac4ClientSuccessStatus, gpLltSac4Data->lltSac4Clients[peerCount].pLastTryTime, gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, &gpLltSac4Data->lltSac4Clients[peerCount].pLastRtt);				
				if (gpLltSac4Data->lltSac4ClientSuccessStatus == gpLltSac4Data->lltSac4ClientSuccessCriteria)
					informSac4ClientStatus = YES;	 
			}
			else {
				gpLltSac4Data->lltSac4ClientFailureStatus  |=  (1 << peerCount);
				XDEBUG_MILESTONE_6(0u,"LLT_SAC4_Client_Handler : LLT_DRM_Validate_Status FAIL  for Peer %d Handle %d failed lltSac4ClientFailureStatus=0x%x  pLastTryTime=0x%x pRttStatus=0x%x pLastRtt=%d ms",peerCount,  gpLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, gpLltSac4Data->lltSac4ClientFailureStatus, gpLltSac4Data->lltSac4Clients[peerCount].pLastTryTime, gpLltSac4Data->lltSac4Clients[peerCount].pRttStatus, &gpLltSac4Data->lltSac4Clients[peerCount].pLastRtt);				
				informSac4ClientStatus = YES;								
			}

		if (informSac4ClientStatus == YES)
			OSSemPost(gpLltSac4Data->lltSac4ClientSem);	
			
	}
}


XSTATUS LLT_SAC4_Client_CheckSacStatus(LLT_SAC4_Struct *  pLltSac4Data)  {
	
	unsigned char       os_err;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_CheckSacStatus);
			

		XDEBUG_MILESTONE_0(0u,"LLT_SAC4_Client_CheckSacStatus : Blocking for the response on the lltSac4ClientSem");
		OSSemPend(gpLltSac4Data->lltSac4ClientSem,NO_TIME_OUT,&os_err);
		XDEBUG_MILESTONE_0(0u,"LLT_SAC4_Client_CheckSacStatus : Unblocking after receiving the response on the lltSac4ClientSem");		
				
		  if (gpLltSac4Data->lltSac4ClientFailureStatus) {
			 XDEBUG_ERROR_1(0u,"LLT_SAC4_Client_CheckSacStatus : lltSac4ClientFailureStatus = 0x%x SAC4 Client  Failed", gpLltSac4Data->lltSac4ClientFailureStatus);
			 return XSTATUS_ERROR;
		  }		 
			  	
		 if (gpLltSac4Data->lltSac4ClientSuccessStatus == gpLltSac4Data->lltSac4ClientSuccessCriteria) {
			XDEBUG_ERROR_1(0u,"LLT_SAC4_Client_CheckSacStatus : lltSac4ClientSuccessCriteria = 0x%x SAC4 Client  passed", gpLltSac4Data->lltSac4ClientSuccessStatus);
			 return XSTATUS_OK;
		 }	   

}



XSTATUS LLT_SAC4_Client_GetSessionIDs(LLT_SAC4_Struct *  pLltSac4Data) {

	VGC_DRM_STATUS status;
	uint32_t  peerCount;
	
	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_GetSessionIDs);

	for(peerCount=0;peerCount < pLltSac4Data->totalNoOfPeers; peerCount++)  {
		
		status = VGC_DRM_Session_GetId(pLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle,&pLltSac4Data->lltSac4Clients[peerCount].sessionId);
		if(VGC_DRM_STATUS_OK != status) 	{
			LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_GetId", pLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);
			return XSTATUS_ERROR;
		}
		XDEBUG_MILESTONE_2(0u," LLT_SAC4_Client_GetSessionIDs : VGC_DRM_Session_GetId passed : Handle =%d Session Id = 0x%x", pLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle, pLltSac4Data->lltSac4Clients[peerCount].sessionId);		
		
	}	

}

XSTATUS LLT_SAC4_Client_Proximity_Check(LLT_SAC4_Struct *  pLltSac4Data) {
	VGC_DRM_STATUS status;
	unsigned peerCount;
	
	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_Proximity_Check);

	for(peerCount=0; peerCount < pLltSac4Data->totalNoOfPeers; peerCount++) {
		status = VGC_DRM_Session_PerformProximityCheck(pLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);
		if(status != VGC_DRM_STATUS_OK) 	{
			LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_PerformProximityCheck", pLltSac4Data->lltSac4Clients[peerCount].sacData.sacHandle);
			XDEBUG_ERROR_1(0u," LLT_SAC4_Client_Proximity_Check : VGC_DRM_Session_PerformProximityCheck  for Peer %d failed", peerCount);
			return XSTATUS_ERROR;
		}
		XDEBUG_MILESTONE_1(0u,"LLT_SAC4_Client_Proximity_Check : VGC_DRM_Session_PerformProximityCheck  for Peer %d passed", peerCount);
	}

	return XSTATUS_OK;
}


XSTATUS LLT_SAC4_Client_DestroySac(LLT_SAC4_Struct *  pLltSac4Data) {

	unsigned int peerCount ;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Client_DestroySac);

	for(peerCount=0; peerCount < pLltSac4Data->totalNoOfPeers; peerCount++) {

			if(XSTATUS_OK != LLT_VGC_DRM_Deactivation(&pLltSac4Data->lltSac4Clients[peerCount].sacData))	{
				XDEBUG_ERROR_0(0u," LLT_SAC4_Client_DestroySac : LLT_DSAM_Deactivation failed");
				return XSTATUS_ERROR;
			}
			XDEBUG_ERROR_0(0u," LLT_SAC4_Client_DestroySac : LLT_VGC_DRM_Deactivation passed"); 		
   	 }
				
          return XSTATUS_OK;
}




