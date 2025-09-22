#ifndef LLT_VGC_H
#define LLT_VGC_H

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "vgc_drm.h"
#include "vgc_dsam.h"
#include "ucos.h"



#if defined LLT_NEWCO_DRM_PLATFORM

#if defined LLT_NEWCO_PLATFORM_SGW
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "NEWCO_SGW_SIMULATOR")
#else
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "NEWCO_E2E_HEAD_END")
#endif

#endif

#if defined LLT_OTT_DRM_PLATFORM
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "OTT_DRM_E2E_VOD")
#endif


#if defined LLT_MGW_PLATFORM  || defined LLT_IP_CLIENT_PLATFORM
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "EVO_GW_LIVE")
#endif

#if defined MGW_SERVER  || defined MGW_CLIENT
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "EVO_GW_LIVE")
#endif


#if defined LLT_VOD_DRM_PLATFORM
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "NEWCO_SGW_SIMULATOR")
#endif


#if defined LLT_MS_SMOOTH_STREAMING_PLATFORM
#define LLT_DRM_GET_PLATFORM(platform)    strcpy (platform, "OTT_PLAYREADY")
#endif


#define MAX_HOST_LENGTH			64
#define MAX_MESSAGE_LENGTH             2048

#define MAX_SERVER_HOST_LEN				64
#define MAX_DEVICE_PROPRTIES_LEN			256
#define LLT_MAX_SAC4_MESSAGE_LENGTH            2048
#define LLT_MAX_SAC_HEADER_LENGTH                 256


#define SAC4HDLRPRIO						130
#define SAC4_HANDLER_STACK_SIZE			2048
#define MAX_SAC4_QUEUE_SIZE				64

#define NO_TIME_OUT				                           0
#define MAX_NUM_PEER						10

#define MAX_LINE_LENGTH                        300

#define INVALID_HANDLE        -1

#define   NO 1
#define   YES 2

#define VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT 0x101


typedef struct LLT_SAC_Object {
	VGC_DRM_HANDLE  sacHandle; 
	VGC_DRM_ClientNotify *sacNotify;	
	uint32_t sacStatus;
	uint32_t reserved;	
	uint32_t urlType;
	uint8_t   serverHost[MAX_HOST_LENGTH];
	uint16_t   serverPort;
	uint8_t   serverTarget[MAX_HOST_LENGTH];
	uint8_t   message[MAX_MESSAGE_LENGTH];
	uint8_t   messageTarget[MAX_HOST_LENGTH];		
	OS_EVENT  *lltSacSem; 
}LLT_SAC_Object;


typedef struct LLT_DSAM_Activation_Object {

	LLT_SAC_Object sacData;
	
	uint32_t dsamActivationHandle;
	VGC_DSAM_Activation_NotifyStatus *dsamNotify;
    unsigned long cookie;		
	OS_EVENT* lltDsamSemSac; 
	OS_EVENT* lltDsamSemActivation; 
	
	

	uint32_t activationStatus;
	SYSTEMTIME_TIMEDATE activationDateTime;
	uint32_t activationType;
	uint32_t activeServices;

	uint32_t dsamSacStatus;
	uint32_t dsamSacError;
	uint32_t dsamSacExtendedError;
	uint32_t errorCode;
}LLT_DSAM_Activation_Object;


typedef struct LLT_SAC4_Client_Object { 
	LLT_SAC_Object sacData;
	uint32_t   sessionId;
	uint32_t   pLastTryTime;
	uint32_t   pRttStatus;
	uint32_t   pLastRtt;
	uint8_t     propertiesStr[MAX_DEVICE_PROPRTIES_LEN];	
	uint32_t   callbackNotifyNumber;
	char         headerData[LLT_MAX_SAC_HEADER_LENGTH]; 
	uint32_t   headerDataLength; 
	uint8_t     clearMessage[LLT_MAX_SAC4_MESSAGE_LENGTH]; 
	uint8_t     protectedMessage[LLT_MAX_SAC4_MESSAGE_LENGTH]; 
	uint32_t   messageLength; 
}LLT_SAC4_Client_Object;

typedef struct LLT_SAC4_Server_Object { 
	VGC_DRM_HANDLE  sacHandle[MAX_NUM_PEER]; 
	uint32_t   sessionId[MAX_NUM_PEER];
	uint8_t   localServerListeningIP[MAX_HOST_LENGTH];
	uint16_t   localServerListeningPort;	
	OS_EVENT*	lltSac4ServerSem;
}LLT_SAC4_Server_Object;

typedef struct LLT_SAC4_Struct { 
	LLT_SAC4_Client_Object lltSac4Clients[MAX_NUM_PEER];
	LLT_SAC4_Server_Object lltSac4Server;
	uint32_t  isSac4ServerRole;
	uint32_t  isSac4ClientRole;
	uint32_t totalNoOfPeers;
	uint32_t isProximityCheckNeeded;
	uint32_t lltSac4ClientSuccessStatus;
	uint32_t lltSac4ClientFailureStatus;
	uint32_t lltSac4ClientSuccessCriteria;
	OS_EVENT *lltSac4ClientSem;
	OS_EVENT* lltSac4ClientMsgQ;	
}LLT_SAC4_Struct;


typedef enum {
	DSAM_ERROR_STATUS,
	DSAM_SAC_STATUS,  
	DSAM_ACTIVATION_STATUS,
	DSAM_SERVICES_STATUS,
	VGC_DRM_ERROR_STATUS,
	VGC_DRM_SESSION_STATUS,
	VGC_DRM_PROXIMITY_STATUS
}DRM_STATUS_TYPE;



typedef enum {
	LLT_CREATE_INTERNAL_SAC,
	LLT_CHECK_EXTERNAL_PROXIMITY,  
	LLT_DESTROY_INTERNAL_SAC
}LLT_DRM_HN_OPERATION_TYPE;

typedef enum {
	LLT_DRM_OK,
	LLT_DRM_SAC_HEADEND_FAIL,  
	LLT_DRM_INTERNAL_SAC_FAIL,  
	LLT_DRM_INTERNAL_PROXIMITY_FAIL,	
	LLT_DRM_EXTERNAL_PROXIMITY_FAIL,	
	LLT_DRM_DEACTIVATION_FAIL,  
	LLT_DRM_INVALID_PARAM,	
	LLT_DRM_UNDEFINED_ERROR
}LLT_DRM_STATUS;

typedef enum
{
                LLT_DRM_STATUS_OK,
                LLT_DRM_INVALID_PARAM_STATUS,
                LLT_DRM_OBJECT_NOT_FOUND,
                LLT_DRM_INSUFFICIENT_BUFFER_SIZE,
                LLT_DRM_SESSION_OUT_OF_RESOURCE,
                LLT_DRM_JOIN_STATUS_FAIL
}LLT_DRM_OPERATION_STATUS;

typedef enum
{
                LLT_DRM_LICENSE_GET_IDENTIFIER,
                LLT_DRM_LICENSE_GET_LICENSE,
                LLT_DRM_LICENSE_DESTROY_OBJECT
}LLT_DRM_LICENSE_OPERATION_TYPE;

typedef struct LLT_DRM_LicenseData
{
                uint32_t licenseObject;
                uint32_t License_length;
                uint32_t IdentifierLength;
                uint32_t subLicenseIndexLength;
                uint32_t status_flags;
                uint32_t reserved;
                uint8_t local_license[VGC_DRM_MAX_LICENSE_BODY_LEN];
                uint8_t License_identifier[VGC_DRM_LICENSE_IDENTIFIER_LEN];
                uint8_t subLicense_Index[VGC_DRM_SUBLICENSE_INDEX_LEN];

}LLT_DRM_LicenseData;

uint32_t LLT_DRM_GetLicenseIdentifier(LLT_DRM_LicenseData * LLT_DRM_licenseData);
uint32_t LLT_DRM_GetLicense(LLT_DRM_LicenseData *LLT_DRM_licenseData);

/*===========================================================================*/
/**  @brief LLT_DRM_Activate method
This method activates the DRM and returns the session handle for SAC with Headend.

@param[out]  *headendSessionHandle - this  will contain the session handle for SAC with Headend.

@retval #LLT_DRM_OK if the operation completed successfully
@retval #LLT_DRM_SAC_HEADEND_FAIL if SAC with headend fails , No DRM operation can take place with this failure
@retval #LLT_DRM_INVALID_PARAM if platform details are not proper.
*/
LLT_DRM_STATUS	 LLT_DRM_Activate(int32_t  * headendSessionHandle );

/** @}
* End of LLT_DRM_Activate group belonging
*/

/*===========================================================================*/



/*===========================================================================*/
/**  @brief LLT_DRM_Deactivate method
This method deactivates the session handle for SAC with Headend and session id for Internal SAC.

@param[in]  headendSessionHandle - proper SAC handle returned earlier from LLT_DRM_Activate

@retval #LLT_DRM_OK if the operation completed successfully
@retval #LLT_DRM_DEACTIVATION_FAIL if SAC Deactivation fails
@retval #LLT_DRM_INVALID_PARAM if headendSessionHandle is Invalid


*/
	LLT_DRM_STATUS	LLT_DRM_Deactivate(int32_t	headendSessionHandle ) ;


/** @}
* End of LLT_DRM_Deactivate  group belonging
*/

/*===========================================================================*/


/*===========================================================================*/
/**  @brief LLT_DRM_HN_Operation method
This method creates the internal SAC with the headend and return the session ID for the internal SAC.

@param[in]  operationType - type of the Home Networking operation. Check LLT_DRM_HN_OPERATION_TYPE
@param[in/out]  internalSessionId - used as output variable which contains the session ID when the operationType is LLT_CREATE_INTERNAL_SAC.
                        used as input when operationType is 	LLT_CHECK_EXTERNAL_PROXIMITY or 	LLT_DESTROY_INTERNAL_SAC.

@retval #LLT_DRM_OK if the operation completed successfully
@retval #LLT_DRM_INVALID_PARAM if operationType is anythin other than of type LLT_DRM_HN_OPERATION_TYPE or internalSessionId is
              Invalid when the operationType is  LLT_CHECK_EXTERNAL_PROXIMITY or LLT_DESTROY_INTERNAL_SAC.
@retval #LLT_DRM_INTERNAL_PROXIMITY_FAIL if internal SAC is OK but proximity time out occurs
@retval #LLT_DRM_INTERNAL_SAC_FAIL if internal SAC creation is failed.
@retval #LLT_DRM_DEACTIVATION_FAIL if internal SAC destroy is failed.
@retval #LLT_DRM_EXTERNAL_PROXIMITY_FAIL if external SAC creation is failed.
@retval #LLT_DRM_UNDEFINED_ERROR if unknown error occurs.


*/
LLT_DRM_STATUS	LLT_DRM_HN_Operation(LLT_DRM_HN_OPERATION_TYPE operationType, int32_t *internalSessionId );



/** @}
* End of LLT_DRM_HN_Operation  group belonging
*/

/*===========================================================================*/
/*===========================================================================*/
/**  @brief LLT_DRM_HN_Operation method
This method is used from both HN gateway and IPC. This is used to establish a SAC. The client gets a session ID.
GW should pass a dummy session ID and not expect the value to be updated.

*/

void LLT_MGW_Proximity_GetSessionId(int32_t * SesId);

uint32_t LLT_DRM_JoinRunningSessionById(uint8_t connection_type,uint32_t session_id,uint32_t *sessionHandle);

XSTATUS readDrmConfigData(char * platform, LLT_SAC_Object * pSacData);
XSTATUS LLT_SAC4_Common_Init(LLT_SAC4_Struct *  lltSac4Data);
XSTATUS LLT_SAC4_Read_Config_File(LLT_SAC4_Struct *  lltSac4Data) ;
XSTATUS LLT_DRM_Validate_Status(DRM_STATUS_TYPE status_type, uint32_t status, char * func, uint32_t handle);
void LLT_SAC4_Client_Handler(void* args) ;
void LLT_DRM_Get_Platform(char * platform);
XSTATUS LLT_MGW_GetGWIpFromSac4Cfg(char * gwIp);


#endif
