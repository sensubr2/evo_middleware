#ifndef DRM_INTERFACE_LLT
#define DRM_INTERFACE_LLT

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "drmagent.h"
#include "drmstatus.h"
#include "ucos.h"

//#define MAX_CABR_SESSIONS	5
#define LLT_SAC_OPENED				0
#define LLT_MAX_SAC_HEADER_LENGTH		2048
#define MAX_SAC_HEADER				2048
#define URL_MAX_LENGTH				256
#define NO_TIME_OUT				0
#define LLT_DRM_DEBUG_PRINT printf
#define MAX_HTTP_HEADER_LENGTH			2048
#define MAX_BODY_LENGTH				2048


typedef struct LLT_SAC_CONTAINER 
{ 
        unsigned long   status; 
	unsigned long   sac_obj_handle; 
	char            host[URL_MAX_LENGTH]; 
	unsigned short  port; 
	char            header_data[LLT_MAX_SAC_HEADER_LENGTH]; 
	unsigned long   header_data_length; 
	OS_EVENT            *LLT_sac_sem; 
}LLT_SAC_CONTAINER;


 LLT_SAC_CONTAINER g_lltSession_sac_data;
 LLT_SAC_CONTAINER g_lltMaintain_sac_data;

typedef struct LLT_DRM_HTTP
{
	unsigned long con_handle;
	unsigned long header_size;
	unsigned char p_header[MAX_HTTP_HEADER_LENGTH];
	unsigned long data_size;
	unsigned char body[MAX_BODY_LENGTH];
}LLT_DRM_HTTP;

LLT_DRM_HTTP g_lltHttp_var;

int DRM_InterfaceInit(void);
int DRM_CreateSac(char * host,long port,char * target);
int DRM_EncryptMessgae(char * message,char * target_url);
int DRM_HttpSendAndReceiveMsg(char * host,long port,char * message_target );
int DRM_DecryptMessage(void);
void DRM_DestroyObjects(void);

#endif
