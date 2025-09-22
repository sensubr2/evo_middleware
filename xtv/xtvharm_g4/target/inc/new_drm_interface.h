#ifndef NEW_DRM_INTERFACE_LLT
#define NEW_DRM_INTERFACE_LLT

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "vgc_drm.h"
#include "ucos.h"
#include "llt_vgc.h"


//#define MAX_CABR_SESSIONS	5
#define MAX_HOST_LENGTH			64
#define MAX_DEVICE_PROPRTIES_LEN			256

#define LLT_SAC_OPENED				0
#define LLT_MAX_SAC_HEADER_LENGTH		2048
#define LLT_MAX_SAC4_MESSAGE_LENGTH		2048
#define MAX_SAC_HEADER				2048
#define URL_MAX_LENGTH				256
#define NO_TIME_OUT				0
#define LLT_DRM_DEBUG_PRINT printf
#define MAX_HTTP_HEADER_LENGTH			2048
#define MAX_BODY_LENGTH				2048
#define MAX_NUM_PEER						10


typedef struct NEW_LLT_SAC_CONTAINER 
{ 
    unsigned long   status; 
	VGC_DRM_HANDLE  obj_handle; 
	char            host[URL_MAX_LENGTH]; 
	unsigned short  port; 
	char            header_data[LLT_MAX_SAC_HEADER_LENGTH]; 
	uint32_t         header_data_length; 
	OS_EVENT         *LLT_sac_sem; 
}NEW_LLT_SAC_CONTAINER;


 NEW_LLT_SAC_CONTAINER new_lltSession_data;
 NEW_LLT_SAC_CONTAINER new_lltMaintain_data;

typedef struct NEW_LLT_DRM_HTTP
{
	unsigned long con_handle;
	unsigned long header_size;
	unsigned char p_header[MAX_HTTP_HEADER_LENGTH];
	unsigned long data_size;
	unsigned char body[MAX_BODY_LENGTH];
}NEW_LLT_DRM_HTTP;

NEW_LLT_DRM_HTTP new_lltHttp_var;

VGC_DRM_STATUS New_DRM_InterfaceInit(void);
VGC_DRM_STATUS New_DRM_CreateSac(char * host,long port,char * target);
VGC_DRM_STATUS New_DRM_EncryptMessgae(char * message,char * target_url);
VGC_DRM_STATUS New_DRM_HttpSendAndReceiveMsg(char * host,long port,char * message_target );
VGC_DRM_STATUS New_DRM_DecryptMessage(void);
void NEW_DRM_DestroyObjects(void);
VGC_DRM_STATUS NEW_DRM_Deactivation(void);
VGC_DRM_STATUS NEW_DRM_Terminate(void);

XSTATUS LLT_VGC_DRM_Activation(LLT_SAC_Object * pSacData);
XSTATUS LLT_VGC_DRM_Init(LLT_SAC_Object * pSacData) ;
XSTATUS LLT_VGC_DRM_CreateSac(LLT_SAC_Object * pSacData) ;
XSTATUS LLT_VGC_DRM_Check_SacStatus(LLT_SAC_Object * pSacData);
VGC_DRM_STATUS  LLT_VGC_DRM_Session_Callback(VGC_DRM_HANDLE  sessionObjHandle);


#endif
