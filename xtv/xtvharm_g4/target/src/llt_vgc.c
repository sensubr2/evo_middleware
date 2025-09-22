#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "llt_vgc.h"
#include "dsam_interface.h"
#include "new_drm_interface.h"
#include "lowleveltests.h"
#include "systemconfig_common.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"

#ifdef EOF_NOTIFICATION_IS_SUPPORTED
	#include "shimmessageparser.h"
#endif


#define OTT_PLAYREADY			57
#define	MAX_ALLOWED_LENGTH  256


#define SAC4_CONFIG_FILE_NAME 		"sac4.cfg"

static void* SAC4_Client_MsqQ_Buffer[MAX_SAC4_QUEUE_SIZE];
ULONG SAC4HdlrStack[SAC4_HANDLER_STACK_SIZE];


typedef struct _STR_TEST_CONFIG {
	char streamName[MAX_ALLOWED_LENGTH];
	char channelName[MAX_ALLOWED_LENGTH];
}STR_TEST_CONFIG;


LLT_DSAM_Activation_Object lltDsamActivationData;
LLT_SAC4_Struct  lltSac4Data;
LLT_SAC4_Struct  * gpLltSac4Data;
extern STR_TEST_CONFIG testConfig[];
extern int DRM_VIDEO_TYPE;



char *dsam_error_status [] = {
	"VGC_DSAM_STATUS_OK",
	"VGC_DSAM_STATUS_FAIL",
	"VGC_DSAM_STATUS_INVALID_REQUEST", 	
	"VGC_DSAM_STATUS_NOT_IMPLEMENTED"
};


char *dsam_services_status [] = {
	"VGC_DSAM_ACTIVE_SERVICE_NONE :: No Service Available",
	"VGC_DSAM_ACTIVE_SERVICE_PVR :: PVR Service Available",
	"VGC_DSAM_ACTIVE_SERVICE_GW :: Gateway Service Available",
	"VGC_DSAM_ACTIVE_SERVICE_OTT :: OTT Service Available"
};

char *dsam_sac_status [] = {
	"VGC_DSAM_SAC_STATUS_OK",
	"VGC_DSAM_SAC_STATUS_FAILED",
	"VGC_DSAM_SAC_STATUS_IN_PROGRESS",
	"VGC_DSAM_SAC_STATUS_FAILED_IN_PROGRESS",
	"VGC_DSAM_SAC_STATUS_NOT_ESTABLISHED"
};

char *vgc_drm_status [] = {
	"VGC_DRM_STATUS_OK",  /* 0 */
	"VGC_DRM_STATUS_NOT_SUPPORTED", /* 1 */
	"VGC_DRM_STATUS_NOT_AVAILABLE", /* 2 */
	"VGC_DRM_STATUS_NOT_RUNNING", /* 3 */
	"VGC_DRM_STATUS_NOT_IMPLEMENTED", /* 4 */
	"VGC_DRM_STATUS_OBJECT_NOT_FOUND", /* 5 */
	"VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE", /* 6*/
	"VGC_DRM_STATUS_INVALID_REQUEST", /* 7 */
	"VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE", /* 8 */
	"VGC_DRM_STATUS_NOT_ALLOWED	", /* 9 */
	"VGC_DRM_STATUS_INVALID_CONFIGURATION", /* 10 */
	"VGC_DRM_STATUS_OUT_OF_RESOURCES", /* 30 */
	"VGC_DRM_STATUS_FAIL",	/* 100 */	
};

char *vgc_drm_proximity_status [] = {
	"VGC_DRM_RTT_STATUS_VALID",  /* 0 */
	"VGC_DRM_RTT_STATUS_INVALID", /* 1 */
	"VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR", /* 2 */
};


char *llt_drm_status [] = {
	"LLT_DRM_OK",
	"LLT_DRM_SAC_HEADEND_FAIL",  
	"LLT_DRM_INTERNAL_SAC_FAIL",
	"LLT_DRM_INTERNAL_PROXIMITY_FAIL",
	"LLT_DRM_EXTERNAL_PROXIMITY_FAIL",
	"LLT_DRM_DEACTIVATION_FAIL",
	"LLT_DRM_INVALID_PARAM",
	"LLT_DRM_UNDEFINED_ERROR"
};




char *llt_drm_hn_operation_type [] = {
	"LLT_CREATE_INTERNAL_SAC",  /* 0 */
	"LLT_CHECK_EXTERNAL_PROXIMITY", /* 1 */
	"LLT_DESTROY_INTERNAL_SAC", /* 2 */
};



XDEBUG_DEFINE_FILE(__FILE__, LLT);


void LLT_TEST_DRM_Activate(void)  {

	LLT_DRM_STATUS status;	
	int32_t   headendSessionHandle;	
	
	XDEBUG_DEFINE_FUNC(LLT_TEST_DRM_Activate);

	
	status = LLT_DRM_Activate(& headendSessionHandle );

	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_Activate : LLT_DRM_Activate output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_Activate : LLT_DRM_Activate output headendSessionHandle=%d ", headendSessionHandle);
	

	if (LLT_DRM_OK == status)
       		 LLT_SetTestResult(LLT_TEST_DRM_Activate, E_LLT_TEST_STATUS_PASSED);
	else 
		LLT_SetTestResult(LLT_TEST_DRM_Activate, E_LLT_TEST_STATUS_FAILED);	

	 if(XSTATUS_OK != LLT_DRM_Deactivate(headendSessionHandle))  
		 XDEBUG_ERROR_0(0u," LLT_TEST_DRM_Activate : LLT_DRM_Deactivate failed");	
	
}
 
void LLT_TEST_DRM_HN_INTERNAL_SAC(void)  {

	LLT_DRM_STATUS status;
	int32_t   headendSessionHandle=INVALID_HANDLE,	internalSessionId=INVALID_HANDLE;
	LLT_DRM_HN_OPERATION_TYPE operationType;	
	
	XDEBUG_DEFINE_FUNC(LLT_TEST_DRM_HN_INTERNAL_SAC);

	status = LLT_DRM_Activate(& headendSessionHandle );
	
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_INTERNAL_SAC : LLT_DRM_Activate output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_INTERNAL_SAC : LLT_DRM_Activate output headendSessionHandle=%d ", headendSessionHandle);

		
	operationType = LLT_CREATE_INTERNAL_SAC;
		
	status = LLT_DRM_HN_Operation(operationType,  &internalSessionId );

	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_INTERNAL_SAC : LLT_DRM_HN_Operation output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_INTERNAL_SAC : LLT_DRM_HN_Operation output internalSessionId=0x%x", internalSessionId);
	

	if (LLT_DRM_OK == status)
       		LLT_SetTestResult(LLT_TEST_DRM_HN_INTERNAL_SAC, E_LLT_TEST_STATUS_PASSED);
	else 
		LLT_SetTestResult(LLT_TEST_DRM_HN_INTERNAL_SAC, E_LLT_TEST_STATUS_FAILED);	

	 operationType = LLT_DESTROY_INTERNAL_SAC;
	 if(XSTATUS_OK != LLT_DRM_HN_Operation(operationType,  &internalSessionId ))  
		 XDEBUG_ERROR_0(0u," LLT_TEST_DRM_HN_INTERNAL_SAC : LLT_DRM_HN_Operation failed");
	 
	
}


void LLT_TEST_DRM_HN_Proximity(void)  {

	LLT_DRM_STATUS status;
	int32_t   headendSessionHandle=INVALID_HANDLE,	internalSessionId=INVALID_HANDLE;
	LLT_DRM_HN_OPERATION_TYPE operationType;
	
	XDEBUG_DEFINE_FUNC(LLT_TEST_DRM_HN_Proximity);

	status = LLT_DRM_Activate(& headendSessionHandle );
		
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_Proximity : LLT_DRM_Activate output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_Proximity : LLT_DRM_Activate output headendSessionHandle=%d ", headendSessionHandle);
	
			
	operationType = LLT_CHECK_EXTERNAL_PROXIMITY;
			
	status = LLT_DRM_HN_Operation(operationType,  &internalSessionId );
	
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_Proximity : LLT_DRM_HN_Operation output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_TEST_DRM_HN_Proximity : LLT_DRM_HN_Operation output internalSessionId=0x%x", internalSessionId);
		
	if (LLT_DRM_OK == status)
       		 LLT_SetTestResult(LLT_TEST_DRM_HN_Proximity, E_LLT_TEST_STATUS_PASSED);
	else 
		LLT_SetTestResult(LLT_TEST_DRM_HN_Proximity, E_LLT_TEST_STATUS_FAILED);	


	 operationType = LLT_DESTROY_INTERNAL_SAC;
	 
	 if(XSTATUS_OK != LLT_DRM_HN_Operation(operationType,  &internalSessionId ))  
		 XDEBUG_ERROR_0(0u," LLT_TEST_DRM_HN_Proximity : LLT_DRM_HN_Operation failed");

	
}

 
LLT_DRM_STATUS	 LLT_DRM_Activate(int32_t  * headendSessionHandle )  {

	char platform[MAX_HOST_LENGTH];
	LLT_DRM_STATUS status;

	XDEBUG_DEFINE_FUNC(LLT_DRM_Activate);

	LLT_DRM_GET_PLATFORM(platform);
		
	if (!platform) {   
		 XDEBUG_ERROR_0(0u," LLT_DRM_Activate : Platform is NULL. Please check command line target options");
		 return LLT_DRM_INVALID_PARAM;
	}

	if(  strncmp("NEWCO_SGW_SIMULATOR", platform, sizeof("NEWCO_SGW_SIMULATOR"))   &&
               strncmp("NEWCO_E2E_HEAD_END", platform, sizeof("NEWCO_E2E_HEAD_END"))   &&
               strncmp("ASTRO_SGW_SIMULATOR", platform, sizeof("ASTRO_SGW_SIMULATOR"))   &&
               strncmp("ASTRO_E2E_HEAD_END", platform, sizeof("ASTRO_E2E_HEAD_END"))   &&
               strncmp("YES_SGW_SIMULATOR", platform, sizeof("YES_SGW_SIMULATOR"))   &&
               strncmp("YES_E2E_HEAD_END", platform, sizeof("YES_E2E_HEAD_END"))   &&
               strncmp("OTT_DRM_E2E_POLARITY", platform, sizeof("OTT_DRM_E2E_POLARITY"))   &&
               strncmp("OTT_DRM_E2E_VOD", platform, sizeof("OTT_DRM_E2E_VOD"))   &&
               strncmp("OTT_PLAYREADY", platform, sizeof("OTT_PLAYREADY"))   &&
               strncmp("EVO_GW_LIVE", platform, sizeof("EVO_GW_LIVE"))   	) 	{
               
		XDEBUG_ERROR_1(0u," LLT_DRM_Activate : Invalid platform=%s", platform);
		return LLT_DRM_INVALID_PARAM;	
	}

	if(XSTATUS_OK != readDrmConfigData(platform, &lltDsamActivationData.sacData))  {
		XDEBUG_ERROR_0(0u," LLT_DRM_Activate : readDrmConfigData failed");
		return LLT_DRM_INVALID_PARAM;
	}

	if(XSTATUS_OK != LLT_DSAM_Activation(&lltDsamActivationData))  {
		XDEBUG_ERROR_0(0u," LLT_DRM_Activate : LLT_DSAM_Activation failed");
		return LLT_DRM_SAC_HEADEND_FAIL;
	}

	XDEBUG_MILESTONE_0(0u,"LLT_DRM_Activate : LLT_DSAM_Activation passed");

	if(XSTATUS_OK != LLT_VGC_DRM_Activation(&lltDsamActivationData.sacData))  {
		XDEBUG_ERROR_0(0u," LLT_DRM_Activate : LLT_VGC_DRM_Activation failed");
		return LLT_DRM_SAC_HEADEND_FAIL;
	}

	XDEBUG_MILESTONE_0(0u,"LLT_DRM_Activate : LLT_VGC_DRM_Activation passed");	

	*headendSessionHandle = lltDsamActivationData.sacData.sacHandle;

	if (lltDsamActivationData.sacData.sacStatus == VGC_DRM_SESSION_STATUS_FLAGS_OK)
		status = LLT_DRM_OK;
	else
		status = LLT_DRM_SAC_HEADEND_FAIL;

	return status;
	
}

LLT_DRM_STATUS  LLT_DRM_Deactivate(int32_t  headendSessionHandle )  {

	XDEBUG_DEFINE_FUNC(LLT_DRM_Deactivate);

	if (headendSessionHandle == INVALID_HANDLE) {
		 XDEBUG_ERROR_0(0u," LLT_DRM_Deactivate : Invalid headendSessionHandle");
		  return LLT_DRM_INVALID_PARAM;
	}
	
	if(XSTATUS_OK != LLT_DSAM_Deactivation(&lltDsamActivationData))  {
		XDEBUG_ERROR_0(0u," LLT_DRM_Deactivate : LLT_DSAM_Deactivation failed");
		return LLT_DRM_DEACTIVATION_FAIL;
	}
	XDEBUG_ERROR_0(0u," LLT_DRM_Deactivate : LLT_DSAM_Deactivation passed");	

	lltDsamActivationData.sacData.sacHandle = headendSessionHandle;
	if(XSTATUS_OK != LLT_VGC_DRM_Deactivation(&lltDsamActivationData.sacData))  {
		XDEBUG_ERROR_0(0u," LLT_DRM_Deactivate : LLT_DSAM_Deactivation failed");
		return LLT_DRM_DEACTIVATION_FAIL;
	}
	XDEBUG_ERROR_0(0u," LLT_DRM_Deactivate : LLT_VGC_DRM_Deactivation passed");	

	return LLT_DRM_OK;
	
}

LLT_DRM_STATUS	LLT_DRM_HN_Operation(LLT_DRM_HN_OPERATION_TYPE operationType, int32_t *internalSessionId )  {

	
	LLT_DRM_STATUS status;
	unsigned char       os_err;	

	XDEBUG_DEFINE_FUNC(LLT_DRM_HN_Operation);

	if (operationType != LLT_CREATE_INTERNAL_SAC && operationType != LLT_CHECK_EXTERNAL_PROXIMITY &&  operationType != LLT_DESTROY_INTERNAL_SAC) {	
		 XDEBUG_ERROR_1(0u," LLT_DRM_HN_Operation : Invalid operationType=0x%x", operationType);
		 return LLT_DRM_INVALID_PARAM;
	}	
	
        if (     (operationType ==  LLT_CREATE_INTERNAL_SAC) ||
	         (  (operationType == LLT_CHECK_EXTERNAL_PROXIMITY)  && (*internalSessionId ==  INVALID_HANDLE)  )      
	  ) {
	    
		if(XSTATUS_OK != LLT_SAC4_Common_Init(&lltSac4Data))  {
			XDEBUG_ERROR_0(0u," LLT_DRM_HN_Operation(%s) : LLT_SAC4_Common_Init failed");
			return LLT_DRM_INTERNAL_SAC_FAIL;
		}
		
		XDEBUG_MILESTONE_0(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Common_Init passed");


		if(lltSac4Data.isSac4ServerRole== YES) {

			if(XSTATUS_OK != LLT_SAC4_Server_ListenerForClients(&lltSac4Data.lltSac4Server))  {
				XDEBUG_ERROR_1(0u," LLT_DRM_HN_Operation(%s) : LLT_SAC4_Server_ListenerForClients failed", llt_drm_hn_operation_type[operationType]);
				return LLT_DRM_INTERNAL_SAC_FAIL;
			}
			
			XDEBUG_MILESTONE_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Server_ListenerForClients passed", llt_drm_hn_operation_type[operationType]);
			
			status = LLT_DRM_OK;

			// TBD on graceful exit for the SAC4 server
			XDEBUG_MILESTONE_1(0u,"LLT_DRM_HN_Operation(%s) : Blocking for the response on the SAC4 Server Sem", llt_drm_hn_operation_type[operationType]);
			OSSemPend(lltSac4Data.lltSac4Server.lltSac4ServerSem, NO_TIME_OUT, &os_err);
			XDEBUG_MILESTONE_1(0u,"LLT_DRM_HN_Operation(%s) : Unblocking after receiving the response on the SAC4 Server Sem", llt_drm_hn_operation_type[operationType]);		
		}

		if(lltSac4Data.isSac4ClientRole == YES)   {

			
			if(XSTATUS_OK != LLT_SAC4_Client_CreateSac(&lltSac4Data)) {
				XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CreateSac failed", llt_drm_hn_operation_type[operationType]);
				return LLT_DRM_INTERNAL_SAC_FAIL;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CreateSac passed", llt_drm_hn_operation_type[operationType]);
			
			if(XSTATUS_OK != LLT_SAC4_Client_CheckSacStatus(&lltSac4Data))  {
				XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CheckSacStatus failed", llt_drm_hn_operation_type[operationType]);
				return LLT_DRM_INTERNAL_SAC_FAIL;
			} 
			XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CheckSacStatus passed", llt_drm_hn_operation_type[operationType]);

			
			if (lltSac4Data.lltSac4ClientSuccessStatus == lltSac4Data.lltSac4ClientSuccessCriteria)  {

				status = LLT_DRM_OK;
				
				if (lltSac4Data.lltSac4Clients[0].sacData.sacStatus == VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT)
					status = LLT_DRM_INTERNAL_PROXIMITY_FAIL;
					
				if(XSTATUS_OK != LLT_SAC4_Client_GetSessionIDs(&lltSac4Data))  {
					XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_GetSessionIDs failed", llt_drm_hn_operation_type[operationType]);
					return LLT_DRM_OK;
				}
				*internalSessionId = lltSac4Data.lltSac4Clients[0].sessionId;
			}	
			else if (lltSac4Data.lltSac4ClientFailureStatus)
				status = LLT_DRM_INTERNAL_SAC_FAIL;
			else
				status = LLT_DRM_UNDEFINED_ERROR;
	
	        }
		

     	}


	if (operationType == LLT_CHECK_EXTERNAL_PROXIMITY) {

		if(lltSac4Data.isSac4ClientRole == YES)   {		
			
			 if (lltSac4Data.isProximityCheckNeeded == YES) {
   			         unsigned peerCount;
				// Resetting the success/failure variables so they can be used for proximity check
				lltSac4Data.lltSac4ClientSuccessStatus = 0;
				lltSac4Data.lltSac4ClientFailureStatus = 0;

				for(peerCount=0; peerCount < lltSac4Data.totalNoOfPeers; peerCount++) {
					if (*internalSessionId == lltSac4Data.lltSac4Clients[peerCount].sessionId )
						break;
				}				

				if(peerCount == lltSac4Data.totalNoOfPeers) {
					XDEBUG_ERROR_2(0u,"LLT_DRM_HN_Operation(%s) : session id 0x%x is Invalid", llt_drm_hn_operation_type[operationType], *internalSessionId);
					return LLT_DRM_INVALID_PARAM;
				}	
				
				if(XSTATUS_OK != LLT_SAC4_Client_Proximity_Check(&lltSac4Data)) {
					XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_Proximity_Check failed", llt_drm_hn_operation_type[operationType]);
					return LLT_DRM_EXTERNAL_PROXIMITY_FAIL;
				}
				XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_Proximity_Check passed", llt_drm_hn_operation_type[operationType]);		
				
				if(XSTATUS_OK != LLT_SAC4_Client_CheckSacStatus(&lltSac4Data)) {
					XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CheckSacStatus(Proximity) failed", llt_drm_hn_operation_type[operationType]);
					return LLT_DRM_EXTERNAL_PROXIMITY_FAIL;				
				}
				XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_CheckSacStatus(Proximity) passed", llt_drm_hn_operation_type[operationType]); 	

				
				if (lltSac4Data.lltSac4ClientSuccessStatus == lltSac4Data.lltSac4ClientSuccessCriteria)  {
					status = LLT_DRM_OK;
					if (lltSac4Data.lltSac4Clients[0].sacData.sacStatus == VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT)
						status = LLT_DRM_EXTERNAL_PROXIMITY_FAIL;
				}	
				else if (lltSac4Data.lltSac4ClientFailureStatus)
					status = LLT_DRM_EXTERNAL_PROXIMITY_FAIL;
				else
					status = LLT_DRM_UNDEFINED_ERROR;
			
			}	 else {
					 XDEBUG_ERROR_1(0u," LLT_DRM_HN_Operation(%s) : please make sure that  IS_PEERS_PROXIMITY_CHECK_NEEDED is set to YES in sac4.cfg. External Proximity Test didn't run", llt_drm_hn_operation_type[operationType]);
	  				 return LLT_DRM_INVALID_PARAM;								 
			}			  
		}
	}	


	if (operationType == LLT_DESTROY_INTERNAL_SAC) {
		
		if(lltSac4Data.isSac4ClientRole == YES)   {	
	  	         unsigned peerCount;
			for(peerCount=0; peerCount < lltSac4Data.totalNoOfPeers; peerCount++) {
				if (*internalSessionId == lltSac4Data.lltSac4Clients[peerCount].sessionId )
					break;
			}
			
			if(peerCount == lltSac4Data.totalNoOfPeers) {
				XDEBUG_ERROR_2(0u,"LLT_DRM_HN_Operation(%s) : session id 0x%x is Invalid", llt_drm_hn_operation_type[operationType], *internalSessionId);
				return LLT_DRM_INVALID_PARAM;
			}	
			
			if(XSTATUS_OK != LLT_SAC4_Client_DestroySac(&lltSac4Data)) {
				XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_DestroySac failed", llt_drm_hn_operation_type[operationType]);
				return LLT_DRM_DEACTIVATION_FAIL;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_DRM_HN_Operation(%s) : LLT_SAC4_Client_DestroySac passed", llt_drm_hn_operation_type[operationType]);
		}  else {
		    	XDEBUG_ERROR_1(0u,"LLT_DRM_HN_Operation(%s) :  LLT_DESTROY_INTERNAL_SAC on SERVER is now allowed", llt_drm_hn_operation_type[operationType]);
			return LLT_DRM_INVALID_PARAM;
		}
		
	}	

	return status;
}


XSTATUS readDrmConfigData(char * platform, LLT_SAC_Object * pSacData) {  

	   XDEBUG_DEFINE_FUNC(readDrmConfigData);

	   FILE * pFile;
	   char mystring [MAX_LINE_LENGTH];
	   char port[MAX_HOST_LENGTH]; 
	   char host[MAX_HOST_LENGTH]; 
	   char target[MAX_HOST_LENGTH]; 
	   char message[MAX_MESSAGE_LENGTH]; 
	   char message_target[MAX_HOST_LENGTH]; 
	   char  DRM_PORT_STRING[MAX_HOST_LENGTH];

	   XDEBUG_MILESTONE_1(0u,"readDrmConfigData for platform %s", platform);	   

//	   memset(pSacData->serverPort,0,MAX_HOST_LENGTH);	
	   memset(pSacData->serverHost,0,MAX_HOST_LENGTH);	
	   memset(pSacData->serverTarget,0,MAX_HOST_LENGTH);	
	   memset(pSacData->message,0,MAX_MESSAGE_LENGTH);	
	   memset(pSacData->messageTarget,0,MAX_HOST_LENGTH);	
	   
	  strcpy (port,platform); 
	  strcat (port,"_PORT=");
	  strcpy (host,platform);
	  strcat (host,"_HOST=");
	  strcpy (target,platform);
	  strcat (target,"_TARGET=");
	  strcpy (message,platform);
	  strcat (message,"_MESSAGE=");
	  strcpy (message_target,platform);
	  strcat (message_target,"_MESSAGE_TARGET=");
	  
	   
	   pFile = fopen ("/NDS/bin/LLT_DRM.cfg" , "r");
	   if (pFile == NULL) 
	   	return XSTATUS_ERROR;
	   
	   while (!feof(pFile))    {
	   	
		     memset(mystring,0,MAX_LINE_LENGTH);		 
		     if ( fgets (mystring , MAX_LINE_LENGTH , pFile) != NULL )         {
			 	
			  char * pch;
			  int i=strlen(mystring)-1;
			   while (isspace(mystring[i]))       {
					   mystring[i]='\0';
					    i-=1;    
			    }
			    pch = strstr (mystring,port); 
				
			    if (pch !=NULL)  {
				  strcpy(DRM_PORT_STRING,  pch+strlen(port));
				  continue;
	 		   } 

	 		  pch = strstr (mystring,host); 
			   if (pch !=NULL) 	{
			           strcpy(pSacData->serverHost,  pch+strlen(host));
				  continue;
			   }
		            pch = strstr (mystring,target); 
			    if (pch !=NULL) 	{
				  strcpy(pSacData->serverTarget,  pch+strlen(target));
				  continue;
			    }
			   pch = strstr (mystring,message); 
			    if (pch !=NULL) 	{
				  strcpy(pSacData->message,  pch+strlen(message));
				  continue;
			    } 
			    pch = strstr (mystring,message_target); 
			    if (pch !=NULL) 	{
				  strcpy(pSacData->messageTarget,  pch+strlen(message_target));
				  continue;
			    } 	 
		}		 
	}
			
	     fclose (pFile);

	   pSacData->serverPort = (uint16_t) atoi(DRM_PORT_STRING);
	   
	    XDEBUG_MILESTONE_1(0u,"readDrmConfigData : DRM_PORT %d", pSacData->serverPort);
	    XDEBUG_MILESTONE_1(0u,"readDrmConfigData : DRM_HOST %s", pSacData->serverHost);
	    XDEBUG_MILESTONE_1(0u,"readDrmConfigData : DRM_TARGET %s", pSacData->serverTarget);
	    XDEBUG_MILESTONE_1(0u,"readDrmConfigData : DRM_MESSAGE %s", pSacData->message);
	    XDEBUG_MILESTONE_1(0u,"readDrmConfigData : DRM_MESSAGE_TARGET %s", pSacData->messageTarget);
			  
	   return XSTATUS_OK;

}




XSTATUS LLT_SAC4_Common_Init(LLT_SAC4_Struct *  pLltSac4Data)  {

	int i;

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Common_Init);

	pLltSac4Data->isSac4ClientRole = NO;
	pLltSac4Data->isSac4ServerRole = NO;
	pLltSac4Data->isProximityCheckNeeded= NO;
	pLltSac4Data->totalNoOfPeers = 0;
	pLltSac4Data->lltSac4ClientSuccessCriteria=1;

	gpLltSac4Data = pLltSac4Data;
	
	if(XSTATUS_OK != LLT_SAC4_Read_Config_File(pLltSac4Data))  {
		XDEBUG_ERROR_0(0u," LLT_SAC4_Common_Init : LLT_SAC4_Read_Config_File failed");
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_SAC4_Common_Init : LLT_SAC4_Read_Config_File passed");
	
	if(pLltSac4Data->isSac4ClientRole  == YES)   {
	 
	        pLltSac4Data->lltSac4ClientMsgQ = OSQCreate(SAC4_Client_MsqQ_Buffer,MAX_SAC4_QUEUE_SIZE);
		if(NULL == pLltSac4Data->lltSac4ClientMsgQ) {
			XDEBUG_ERROR_0(0u," LLT_SAC4_Common_Init : lltSac4ClientMsgQ creation failed");	
			return XSTATUS_ERROR;
		}

	       pLltSac4Data->lltSac4ClientSem= OSSemCreate(0);
		if(NULL ==  pLltSac4Data->lltSac4ClientSem) {
			XDEBUG_ERROR_0(0u," LLT_SAC4_Common_Init : OSSemCreate for lltSac4ClientSem failed");	
			return XSTATUS_ERROR;
		}

				/* Create the thread for event handling */
		OSAddTask(LLT_SAC4_Client_Handler, SAC4HDLRPRIO, SAC4HdlrStack ,SAC4_HANDLER_STACK_SIZE);

		for (i=0;i<pLltSac4Data->totalNoOfPeers;i++)
			pLltSac4Data->lltSac4ClientSuccessCriteria *=  2;
		

		pLltSac4Data->lltSac4ClientSuccessCriteria   -=   1;
		
	}

	if(pLltSac4Data->isSac4ServerRole  == YES)   {

		pLltSac4Data->lltSac4Server.lltSac4ServerSem= OSSemCreate(0);
		if(NULL ==  pLltSac4Data->lltSac4Server.lltSac4ServerSem) {
			XDEBUG_ERROR_0(0u," LLT_SAC4_Common_Init : OSSemCreate for lltSac4ServerSem failed");	
			return XSTATUS_ERROR;
		}
		
	}
	
	return XSTATUS_OK;	
}


XSTATUS LLT_SAC4_Read_Config_File(LLT_SAC4_Struct *  pLltSac4Data)  {
	
	SYSTEMCONFIG_HANDLE fileHandle;
	unsigned int stringBufferLen;
	char  stringBuffer[MAX_SERVER_HOST_LEN];
	unsigned int peerCount =0;
	unsigned char Section[MAX_SERVER_HOST_LEN];
	unsigned char subPeerStr[MAX_SERVER_HOST_LEN];
	

	XDEBUG_DEFINE_FUNC(LLT_SAC4_Read_Config_File);

	if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_OpenFile(SAC4_CONFIG_FILE_NAME,&fileHandle)) 	{

		stringBufferLen = MAX_SERVER_HOST_LEN;
		if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, "SAC4_DRM_CONFIG", "SAC4_SERVER_ROLE",&stringBufferLen ,stringBuffer)) {
			XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_SERVER_ROLE  value from sac4.cfg");
			return XSTATUS_ERROR;
		}

		XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: SAC4_SERVER_ROLE %s",stringBuffer);			 

		if(!strncmp("YES",stringBuffer,sizeof("YES"))) 	{
 
			
			pLltSac4Data->isSac4ServerRole = YES;
			
			stringBufferLen = MAX_SERVER_HOST_LEN;
			if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, "LOCAL_SERVER", "LOCAL_SERVER_LISTENING_IP",&stringBufferLen , pLltSac4Data->lltSac4Server.localServerListeningIP)) {
				XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  LOCAL_SERVER_LISTENING_IP value from sac4.cfg");
				return XSTATUS_ERROR;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: LOCAL_SERVER_LISTENING_IP %s", pLltSac4Data->lltSac4Server.localServerListeningIP);

			if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(fileHandle, "LOCAL_SERVER", "LOCAL_SERVER_LISTENING_PORT",  &pLltSac4Data->lltSac4Server.localServerListeningPort))	{
				XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  LOCAL_SERVER_LISTENING_PORT value from sac4.cfg");
				return XSTATUS_ERROR;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: LOCAL_SERVER_LISTENING_PORT %d", pLltSac4Data->lltSac4Server.localServerListeningPort);
			
		}
		
		stringBufferLen = MAX_SERVER_HOST_LEN;
		if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, "SAC4_DRM_CONFIG", "SAC4_CLIENT_ROLE",&stringBufferLen ,stringBuffer)) {
				XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_CLIENT_ROLE value from sac4.cfg");
				return XSTATUS_ERROR;
		}
		XDEBUG_MILESTONE_1(0u,"L	LT_Read_SAC4_ConfigFile: SAC4_CLIENT_ROLE %s",stringBuffer);		
		
		if(!strncmp("YES",stringBuffer,sizeof("YES")))	{
			
			pLltSac4Data->isSac4ClientRole= YES;

			if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(fileHandle, "SAC4_DRM_CONFIG", "TOTAL_NUMBER_OF_PEERS", &pLltSac4Data->totalNoOfPeers)) 	{
				XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  TOTAL_NUMBER_OF_PEERS value from sac4.cfg");
				return XSTATUS_ERROR;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: TOTAL_NUMBER_OF_PEERS %d",  pLltSac4Data->totalNoOfPeers);

			stringBufferLen = MAX_SERVER_HOST_LEN;
			if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, "SAC4_DRM_CONFIG", "IS_PEERS_PROXIMITY_CHECK_NEEDED",&stringBufferLen, stringBuffer)) {
				XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  IS_PEERS_PROXIMITY_CHECK_NEEDED  value from sac4.cfg");
				return XSTATUS_ERROR;
			}
			XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: IS_PEERS_PROXIMITY_CHECK_NEEDED %s",stringBuffer);				
			
			if(!strncmp("YES",stringBuffer,sizeof("YES"))) 	{
				pLltSac4Data->isProximityCheckNeeded= YES;
			}

			for(peerCount = 0; peerCount <  pLltSac4Data->totalNoOfPeers; peerCount++) {
		
				sprintf(subPeerStr,"%d",peerCount+1);
				strncpy(Section,"PEER_",sizeof("PEER_"));
				strncat(Section, subPeerStr, sizeof(subPeerStr));
	
				stringBufferLen = MAX_SERVER_HOST_LEN;
				if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, Section, "SAC4_PEER_IP", &stringBufferLen, pLltSac4Data->lltSac4Clients[peerCount].sacData.serverHost)) {
					XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_PEER_IP value from sac4.cfg");
					return XSTATUS_ERROR;
				}
				XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: SAC4_PEER_IP %s", pLltSac4Data->lltSac4Clients[peerCount].sacData.serverHost);	

				if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(fileHandle, Section, "SAC4_PEER_PORT",  &pLltSac4Data->lltSac4Clients[peerCount].sacData.serverPort)) {
					XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_PEER_PORT value from sac4.cfg");
					return XSTATUS_ERROR;
				}
				XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: SAC4_PEER_PORT %d", pLltSac4Data->lltSac4Clients[peerCount].sacData.serverPort);	

				stringBufferLen = MAX_SERVER_HOST_LEN;
				if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, Section, "SAC4_PEER_TARGET",&stringBufferLen, pLltSac4Data->lltSac4Clients[peerCount].sacData.serverTarget)) {
					XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_PEER_TARGET value from sac4.cfg");
				}			
				XDEBUG_MILESTONE_1(0u,"LLT_Read_SAC4_ConfigFile: SAC4_PEER_TARGET %s", pLltSac4Data->lltSac4Clients[peerCount].sacData.serverTarget);
			
}				
		}
	}else {
		XDEBUG_ERROR_0(0u, " Failed in Opening the file sac4.cfg");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}



XSTATUS LLT_MGW_GetGWIpFromSac4Cfg(char * gwIp)
{
	SYSTEMCONFIG_HANDLE fileHandle;
	int readBufferLen = 32;
	
	XDEBUG_DEFINE_FUNC(LLT_MGW_GetGWIpFromSac4Cfg);

	if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_OpenFile(SAC4_CONFIG_FILE_NAME,&fileHandle)) 	{

		if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(fileHandle, "PEER_1", "SAC4_PEER_IP",&readBufferLen ,gwIp)) {
			XDEBUG_ERROR_0(0u, "LLT_Read_SAC4_ConfigFile : Failed in reading  SAC4_PEER_IP  value from sac4.cfg");
			return XSTATUS_ERROR;
		}
	}
}

void LLT_MGW_Proximity_GetSessionId(int32_t * SesId)  
{
	static int isactivated = 0;
	static int savedSesId;
	LLT_DRM_STATUS status;
	int32_t   headendSessionHandle=INVALID_HANDLE,	internalSessionId=INVALID_HANDLE;
	LLT_DRM_HN_OPERATION_TYPE operationType;
	if(isactivated)
	{
		*SesId = savedSesId;
		return;
	}
	XDEBUG_DEFINE_FUNC(LLT_MGW_Proximity_GetSessionId);

	status = LLT_DRM_Activate(& headendSessionHandle );

	if(status != LLT_DRM_OK) {
		XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_Activate failed. Activation status is %s", llt_drm_status[status]);
		return XSTATUS_ERROR;
	}	
		
	XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_Activate output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_Activate output headendSessionHandle=%d ", headendSessionHandle);
	
			
	operationType = LLT_CREATE_INTERNAL_SAC;
			
	status = LLT_DRM_HN_Operation(operationType,  SesId );
	if(status != LLT_DRM_OK) {
		XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_HN_Operation failed. Activation status is %s", llt_drm_status[status]);
		return XSTATUS_ERROR;
	}
	
	XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_HN_Operation output status is %s", llt_drm_status[status]);
	XDEBUG_MILESTONE_1(0u,"LLT_MGW_Proximity_GetSessionId : LLT_DRM_HN_Operation output internalSessionId=0x%x", *SesId);
	isactivated = 1;
	savedSesId = *SesId;
}


uint32_t LLT_CheckJoinRunningSessionsError(uint32_t status)
{
                uint32_t ret;
                switch(status)
                {
                                case VGC_DRM_STATUS_OBJECT_NOT_FOUND:
                                                ret = LLT_DRM_OBJECT_NOT_FOUND;
                                                break;
                                case VGC_DRM_STATUS_INVALID_REQUEST:
                                                ret =  LLT_DRM_INVALID_PARAM_STATUS;
                                                break;
                                default:
                                                ret = VGC_DRM_STATUS_FAIL;
                                                break;                                   
                }
                return ret;
}



uint32_t LLT_CheckDrmError(uint32_t status)
{
	uint32_t ret;
	switch(status)
	{
		case VGC_DRM_STATUS_OBJECT_NOT_FOUND:
			ret = LLT_DRM_OBJECT_NOT_FOUND;
			break;
		case VGC_DRM_STATUS_INVALID_REQUEST:
			ret =  LLT_DRM_INVALID_PARAM_STATUS;
			break;
		case VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE:
			ret = LLT_DRM_INSUFFICIENT_BUFFER_SIZE;
			break;
		default:
			ret = VGC_DRM_STATUS_FAIL;
			break;			
	}
	return ret;
}


uint32_t LLT_DRM_JoinRunningSessionById(uint8_t connection_type,uint32_t session_id,uint32_t *sessionHandle) {
	uint32_t status = XSTATUS_ERROR;
	XDEBUG_DEFINE_FUNC(LLT_DRM_JoinRunningSessionById);

	if(XSTATUS_ERROR == session_id) 	{
		XDEBUG_ERROR_0(0u,"Invalid Session ID");
		return LLT_DRM_INVALID_PARAM_STATUS;
	}
	
	status = VGC_DRM_Session_CreateObject(sessionHandle);
	if(VGC_DRM_STATUS_OUT_OF_RESOURCES == status) 	{
		XDEBUG_ERROR_0(0u,"Invalid Session ID");
		return LLT_DRM_SESSION_OUT_OF_RESOURCE;
	}
	
	status = VGC_DRM_Session_JoinRunningSessionById(*sessionHandle,connection_type,session_id);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_Session_JoinRunningSessionById Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_JoinRunningSessionById", *sessionHandle);						
		return status;
	}
	return LLT_DRM_STATUS_OK;
}

uint32_t LLT_DRM_DestroyObjectByIdentifier(LLT_DRM_LicenseData * LLT_DRM_lData) {
	uint32_t status;
	XDEBUG_DEFINE_FUNC(LLT_DRM_DestroyObjectByIdentifier);
	
	status = VGC_DRM_License_DestroyObject(LLT_DRM_lData->licenseObject);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_DestroyObject Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_DestroyObject", LLT_DRM_lData->licenseObject);				
		return status;
	}
	return VGC_DRM_STATUS_OK;		
}

uint32_t LLT_DRM_LicenseOperation(uint32_t LicenseOperationType, LLT_DRM_LicenseData * LLT_DRM_lData) {
	uint32_t status;
	
	XDEBUG_DEFINE_FUNC(LLT_DRM_LicenseOperation);

	XDEBUG_MILESTONE_1(0u,"LLT_DRM_LicenseOperation : LicenseOperationType =%d", LicenseOperationType);
	
	switch(LicenseOperationType)
		{
		case LLT_DRM_LICENSE_GET_LICENSE:
			status = LLT_DRM_GetLicense(LLT_DRM_lData);
			break;
		case LLT_DRM_LICENSE_GET_IDENTIFIER:
			status = LLT_DRM_GetLicenseIdentifier(LLT_DRM_lData);
			break;
		case LLT_DRM_LICENSE_DESTROY_OBJECT:
			status = LLT_DRM_DestroyObjectByIdentifier(LLT_DRM_lData);
			break;
		default:
			XDEBUG_ERROR_0(0u,"Invalid License operation Type has been passed");
		status = VGC_DRM_STATUS_FAIL;
		break;
	}
	return status;
}

uint32_t LLT_DRM_GetLicense(LLT_DRM_LicenseData *LLT_DRM_licenseData) {
	
	uint32_t status;
	XDEBUG_DEFINE_FUNC(LLT_DRM_GetLicense);

	XDEBUG_MILESTONE_0(0u,"LLT_DRM_GetLicense ");
		
	status = VGC_DRM_License_CreateObjectByIdentifier(&LLT_DRM_licenseData->License_identifier,
		LLT_DRM_licenseData->IdentifierLength,
		&LLT_DRM_licenseData->licenseObject);
	
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_CreateObjectByIdentifier Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_CreateObjectByIdentifier", LLT_DRM_licenseData->licenseObject);		
		return status;
	}
	status = VGC_DRM_License_GetStatus(LLT_DRM_licenseData->licenseObject,
		&LLT_DRM_licenseData->status_flags,
		&LLT_DRM_licenseData->reserved);
	
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetStatus Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_GetStatus", LLT_DRM_licenseData->licenseObject);				
		return status;
	}
	
	if(VGC_DRM_LICENSE_STATUS_FLAGS_OK != LLT_DRM_licenseData->status_flags) 	{
		XDEBUG_ERROR_1(0u,"License object status  Failed with status %d",LLT_DRM_licenseData->status_flags);
		return VGC_DRM_STATUS_FAIL;
	}
	
	LLT_DRM_licenseData->subLicenseIndexLength = VGC_DRM_SUBLICENSE_INDEX_LEN;
	status = VGC_DRM_License_GetSublicenseIndex(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->subLicense_Index,&LLT_DRM_licenseData->subLicenseIndexLength);
	
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetSublicenseIndex Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_GetSublicenseIndex", LLT_DRM_licenseData->licenseObject);				
		return status;
	}
	
	status = VGC_DRM_License_GetClientLicenseLength(LLT_DRM_licenseData->licenseObject,&LLT_DRM_licenseData->License_length);

	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetClientLicenseLength Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_GetClientLicenseLength", LLT_DRM_licenseData->licenseObject);						
		return status;
	}
	
	status = VGC_DRM_License_GetClientLicense(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->local_license,LLT_DRM_licenseData->License_length);
	if(VGC_DRM_STATUS_OK != status) 		{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetClientLicense Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_GetClientLicense", LLT_DRM_licenseData->licenseObject);
		return status;
	}

	
	/*status = VGC_DRM_License_GetLocalLicenseLength(LLT_DRM_licenseData->licenseObject,&LLT_DRM_licenseData->License_length);
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetLocalLicenseLength Failed with status %d",status);
		status = LLT_CheckDrmError(status);	
		return status;
	}
	status = VGC_DRM_License_GetLocalLicense(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->local_license,LLT_DRM_licenseData->License_length);
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetLocalLicense Failed with status %d",status);
		status = LLT_CheckDrmError(status);	
		return status;
	}*/
	
	return VGC_DRM_STATUS_OK;
}

uint32_t LLT_DRM_GetLicenseIdentifier(LLT_DRM_LicenseData * LLT_DRM_licenseData) {
	uint32_t status;
	XDEBUG_DEFINE_FUNC(LLT_DRM_GetLicenseIdentifier);

        XDEBUG_MILESTONE_0(0u,"LLT_DRM_GetLicenseIdentifier");
	 
		
	status = VGC_DRM_License_CreateObject(&LLT_DRM_licenseData->licenseObject);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_CreateObjectByIdentifier Failed with status %d",status);
//		status = LLT_CheckDrmError(status);		
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_CreateObject", LLT_DRM_licenseData->licenseObject);		
			
		return status;
	}
	status = VGC_DRM_License_SetLocalLicense(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->local_license,LLT_DRM_licenseData->License_length);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_SetLocalLicense Failed with status %d",status);		
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_SetLocalLicense", LLT_DRM_licenseData->licenseObject);			
		return status;
	}
	#if 0 //Needs to check this API
	status = VGC_DRM_License_GetSublicenseIndex(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->subLicense_Index,&LLT_DRM_licenseData->subLicenseIndexLength);
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetSublicenseIndex Failed with status %d",status);
		status = LLT_CheckDrmError(status);		
		return status;
	}
	#endif
	
	status = VGC_DRM_License_SetSublicenseIndex(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->subLicense_Index,LLT_DRM_licenseData->subLicenseIndexLength);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetSublicenseIndex Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_SetSublicenseIndex", LLT_DRM_licenseData->licenseObject);					
		return status;
	}
	LLT_DRM_licenseData->IdentifierLength = VGC_DRM_LICENSE_IDENTIFIER_LEN;
	
	status = VGC_DRM_License_GetIdentifier(LLT_DRM_licenseData->licenseObject,LLT_DRM_licenseData->License_identifier,&LLT_DRM_licenseData->IdentifierLength);
	if(VGC_DRM_STATUS_OK != status) 	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_License_GetSublicenseIndex Failed with status %d",status);
              LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_License_GetIdentifier", LLT_DRM_licenseData->licenseObject);							
		return status;
	}
	return VGC_DRM_STATUS_OK;
}

XSTATUS LLT_DRM_Validate_Status (DRM_STATUS_TYPE status_type, uint32_t status, char * func, uint32_t handle) {

	XDEBUG_DEFINE_FUNC(LLT_DRM_Validate_Status);

	switch (status_type) {
	
		case  DSAM_ERROR_STATUS :
			switch (status) {
				case VGC_DSAM_STATUS_FAIL:	
				case VGC_DSAM_STATUS_INVALID_REQUEST:
				case VGC_DSAM_STATUS_NOT_IMPLEMENTED:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, dsam_error_status[status & 0xFFF]);										
					return  XSTATUS_ERROR;
				default:
					XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");	 
					return  XSTATUS_ERROR;					
			}
				 
		case  DSAM_SAC_STATUS:
			switch (status) {
				case VGC_DSAM_SAC_STATUS_OK:		
				case VGC_DSAM_SAC_STATUS_IN_PROGRESS:					
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, dsam_sac_status[status]);	
					return XSTATUS_OK;
				case VGC_DSAM_SAC_STATUS_FAILED:
				case VGC_DSAM_SAC_STATUS_FAILED_IN_PROGRESS:
				case VGC_DSAM_SAC_STATUS_NOT_ESTABLISHED:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, dsam_sac_status[status]);	 
					return  XSTATUS_ERROR;
				default:
					XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");	 
					return XSTATUS_ERROR;					
			}
			
		 case  VGC_DRM_SESSION_STATUS:

			switch (status) {
				case VGC_DRM_SESSION_STATUS_FLAGS_OK:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_OK");	 					
					return  XSTATUS_OK;
				case VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT");	 					
					return  XSTATUS_OK;					
				case VGC_DRM_SESSION_STATUS_FLAGS_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_ERROR");	 					
					return XSTATUS_ERROR;
				case VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR");	 					
					return XSTATUS_ERROR;
				case VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR");	 					
					return XSTATUS_ERROR;
				case VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR");	 					
					return XSTATUS_ERROR;

				case VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR");	 					
					return XSTATUS_ERROR;

				case VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM:
 					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM");	 					
					return XSTATUS_ERROR;

				case VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED");	 					
					return XSTATUS_ERROR;

				case VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR");	 					
					return XSTATUS_ERROR;

				case VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR");	 					
					return XSTATUS_ERROR;
					
				case VGC_DRM_SESSION_STATUS_SERVER_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_SERVER_ERROR");	 					
					return XSTATUS_ERROR;
				case VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES");	 					
					return XSTATUS_ERROR;
				case VGC_DRM_SESSION_STATUS_SERVER_BUSY:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DRM_SESSION_STATUS_SERVER_BUSY");	 					
					return XSTATUS_ERROR;
				default:
					XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");	
					return XSTATUS_ERROR;			
					break;					
			} 

				
		case DSAM_ACTIVATION_STATUS :
			switch (status) {
				case VGC_DSAM_ACTIVATION_STATUS_ACTIVE:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DSAM_ACTIVATION_STATUS_ACTIVE - DSAM supports all the services in the config file"); 
					return XSTATUS_OK;					
				case VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, "VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE -DSAM doesn not support all the services in the config file"); 
					return XSTATUS_ERROR;
				 default:
					 XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");   
					return XSTATUS_ERROR;
			}

		case DSAM_SERVICES_STATUS :			
			switch (status) {
				case VGC_DSAM_ACTIVE_SERVICE_NONE:				
				case VGC_DSAM_ACTIVE_SERVICE_PVR:
				case VGC_DSAM_ACTIVE_SERVICE_GW:
				case VGC_DSAM_ACTIVE_SERVICE_OTT:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, dsam_services_status[status]);
					return XSTATUS_OK;
				default:
					 XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");   					
					return XSTATUS_ERROR;					
			}

		case VGC_DRM_ERROR_STATUS : 		
			switch (status) {
				case VGC_DRM_STATUS_NOT_SUPPORTED:
				case VGC_DRM_STATUS_NOT_AVAILABLE:
				case VGC_DRM_STATUS_NOT_RUNNING:
				case VGC_DRM_STATUS_NOT_IMPLEMENTED:
				case VGC_DRM_STATUS_OBJECT_NOT_FOUND:			
				case VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE:
				case VGC_DRM_STATUS_INVALID_REQUEST:
				case VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE:
				case VGC_DRM_STATUS_NOT_ALLOWED:				
				case VGC_DRM_STATUS_INVALID_CONFIGURATION:						
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, vgc_drm_status[status & 0xFFF]);
					return XSTATUS_ERROR;
				case VGC_DRM_STATUS_OUT_OF_RESOURCES:		
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, vgc_drm_status[11]);
					return XSTATUS_ERROR;
				case VGC_DRM_STATUS_FAIL:	
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, vgc_drm_status[12]);
					return XSTATUS_ERROR;
				default:
					 XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN"); 					
					return XSTATUS_ERROR;					
			}	
		case VGC_DRM_PROXIMITY_STATUS :
			switch (status) {
				case VGC_DRM_RTT_STATUS_VALID:	
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, vgc_drm_proximity_status[status]);				
					return XSTATUS_OK;				
				case VGC_DRM_RTT_STATUS_INVALID:
				case VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR:
					XDEBUG_ERROR_3(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status %s", func, handle, vgc_drm_proximity_status[status]);
					return XSTATUS_ERROR;
				default:
					 XDEBUG_ERROR_4(0u,"LLT_DRM_Validate_Status(for %s,  handle 0x%x) : status 0x%x %s", func, handle, status, "UNKNOWN");   					
					return XSTATUS_ERROR;					
			}			
	}
}

#ifdef LLT_DRM_OTT

XSTATUS LLT_STR_OTT_VOD_PLAYREADY(char * Platform,int streamType,char * asset_id)  {
  
	char target_url[100];
	XSTATUS passed_drm_sac_creation = XSTATUS_ERROR;
   
	XBOOL testStatus = XTRUE;
	LLT_DRM_STATUS llt_drm_status_value;	

	XH_PROGRAM_DESCRIPTOR programDescriptor ;
	XL_STREAM_CONFIG	  		streamConfig;
         char             url[MAX_ALLOWED_LENGTH];

	struct xconDevices {

		XCONNECTION 	xcon ;
		XULONG			demux;
		XULONG			decoder;
		XULONG			tuner ;
	};
	struct xconDevices http_play;

	ULONG timeTickPerSecond = X_NDS_OS_Time_Tick_Per_Sec();
	ULONG testStartTime = X_NDS_OS_Get_Time_In_Ticks();

	XBOOL notificationImplementation = XFALSE;

	int iterator = 0;
	ULONG speedArray[] = {1000};//TBD for more speeds...
	XULONG expectedPosition = 0;
	int maxAllowedTolerance[sizeof(speedArray)/sizeof(speedArray[0])];
	int speed = 1000;
	int TimeAfterjump=30*1;//sec
	int PlayTime=(60*5);//sec
	
	
	XULONG	get_position_0 = 0,
			get_position_1 = 0,
			get_position_2 = 0;
	int speeds = 0 ;
	
	XDEBUG_DEFINE_FUNC(LLT_STR_OTT_VOD_PLAYREADY);
	
	XDEBUG_MILESTONE_0(0u, "==================================================================================" );
	XDEBUG_MILESTONE_2(0u, "Test LLT_STR_OTT_VOD_PLAYREADY(%s,%s) starting...",Platform,StrTestConfigToString(streamType,XTRUE));
	XDEBUG_MILESTONE_0(0u, "==================================================================================" );

	//int status=VGC_DRM_STATUS_FAIL;
	VGC_DRM_STATUS status;


	int32_t   headendSessionHandle;	

	
	llt_drm_status_value = LLT_DRM_Activate(& headendSessionHandle );

	if(llt_drm_status_value != LLT_DRM_OK) {
		XDEBUG_MILESTONE_1(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_DRM_Activate failed. Activation status is %s", llt_drm_status[llt_drm_status_value]);
		return XSTATUS_ERROR;
	}

	XDEBUG_MILESTONE_1(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_DRM_Activate output status is %s", llt_drm_status[llt_drm_status_value]);
	XDEBUG_MILESTONE_1(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_DRM_Activate output headendSessionHandle=%d ", headendSessionHandle);
	
   
	passed_drm_sac_creation=XSTATUS_OK;

	status = VGC_DRM_Maintenance_SetPRBaseCustomData(VGC_DRM_INVALID_OBJECT_HANDLE,"0~0~NOR4265516~0",16);
	if(VGC_DRM_STATUS_OK != status)  {
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Maintenance_SetPRBaseCustomData", VGC_DRM_INVALID_OBJECT_HANDLE);
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : VGC_DRM_Maintenance_SetPRBaseCustomData passed");

	if (XSTATUS_OK != LLT_GetDevices(LLT_CONNECTION_TYPE_SMOOTH_STREAMING_VOD, 0, &http_play.xcon, &http_play.tuner, &http_play.demux, &http_play.decoder)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetDevices  Failed");
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetDevices passed");	
	 
	HandleShimMessages(XTRUE);

	if (XSTATUS_OK != CreateMessageQueue(http_play.xcon)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : CreateMessageQueue  Failed");
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : CreateMessageQueue passed");

	if (XSTATUS_OK != LLT_GetStreamConfig(testConfig[streamType].streamName, &streamConfig)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetStreamConfig  Failed");
		CleanMessageQueue(http_play.xcon);
		FreeMessageQueue(http_play.xcon);
		CleanUpConnection(http_play.xcon,LLT_CONNECTION_TYPE_OTT_DRM);			
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetStreamConfig passed");

	if (XSTATUS_OK != LLT_GetProgramDescriptor(testConfig[streamType].streamName, testConfig[streamType].channelName, &programDescriptor)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetProgramDescriptor  Failed");
		CleanMessageQueue(http_play.xcon);
		FreeMessageQueue(http_play.xcon);
		CleanUpConnection(http_play.xcon,LLT_CONNECTION_TYPE_OTT_DRM);					
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_GetProgramDescriptor passed");
	
	
	strcpy(url,testConfig[streamType].channelName);

	XDEBUG_MILESTONE_3(0u, "Start HTTP Stream of file: %s. speed = %d start point = (XH_SEEK_START,0), Time = %d",  url, speed ,X_NDS_OS_Get_Time_In_Ticks());

	if (XSTATUS_OK != LLT_StartLive_OTT_DRM(http_play.xcon, &programDescriptor, http_play.demux, http_play.decoder, &streamConfig, url,asset_id, 0,XH_SEEK_START,speed)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_StartLive_OTT_DRM  Failed");
		CleanMessageQueue(http_play.xcon);
		FreeMessageQueue(http_play.xcon);
		CleanUpConnection(http_play.xcon,LLT_CONNECTION_TYPE_OTT_DRM);					
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_StartLive_OTT_DRM passed");

	//verification for the CI:	
	if (XSTATUS_OK != PollForMessage(http_play.xcon,LLT_FIRST_FRAME,40,2000,60000,&notificationImplementation)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : PollForMessage  Failed. waited 60 seconds and LLT_FIRST_FRAME - NOTIFICATION did not arrive !!!!");
		return XSTATUS_ERROR;		
	}
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : PollForMessage passed. LLT_FIRST_FRAME - NOTIFICATION arrived !!!!!");


	XDEBUG_MILESTONE_1(0u, "continuing streaming for  %lu seconds",PlayTime);
         My_X_NDS_OS_Time_Delay(PlayTime);XDEBUG_MILESTONE_1(0u, "continuing streaming for  %lu seconds",PlayTime);
         My_X_NDS_OS_Time_Delay(PlayTime);


	if (XSTATUS_OK != LLT_StopLive_OTT_DRM(http_play.xcon)) {
		XDEBUG_ERROR_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_StopLive_OTT_DRM  Failed");
		CleanMessageQueue(http_play.xcon);
		FreeMessageQueue(http_play.xcon);
		CleanUpConnection(http_play.xcon,LLT_CONNECTION_TYPE_OTT_DRM);		
		return XSTATUS_ERROR;		
	}
	
	XDEBUG_MILESTONE_0(0u,"LLT_STR_OTT_VOD_PLAYREADY : LLT_StopLive_OTT_DRM passed");

 
	return XSTATUS_OK;

}

void LLT_STR_VOD_PLAYREADY(void)  {
	XSTATUS status = XSTATUS_ERROR;
	
	DRM_VIDEO_TYPE = 1;

	status = LLT_STR_OTT_VOD_PLAYREADY("OTT_PLAYREADY",OTT_PLAYREADY,"201");

	if (status == XSTATUS_OK)
		LLT_SetTestResult(LLT_STR_VOD_PLAYREADY, E_LLT_TEST_STATUS_PASSED);
	else
		LLT_SetTestResult(LLT_STR_VOD_PLAYREADY, E_LLT_TEST_STATUS_FAILED);

}
 
#endif //LLT_DRM_OTT

