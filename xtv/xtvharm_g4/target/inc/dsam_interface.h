#ifndef DSAM_INTERFACE_H
#define DSAM_INTERFACE_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "vgc_dsam.h"
//#include "vgc_cfg.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "vgc_drm_status.h"
#include "vgc_drm.h"
#include "llt_vgc.h"

#ifdef __cplusplus
extern "C"
{
#endif


#define MAX_HOST_LENGTH			64
#define MAX_MESSAGE_LENGTH             2048

#define MAX_SERVER_PORT_LENGTH	64

#define MAX_SERVER_HOST_LEN				64
#define MAX_DEVICE_PROPRTIES_LEN			256

#define MAX_CALBACK_NOTIFICATION	3
#define NO_TIME_OUT			0
#define VGC_DRM_RTT_STATUS_VALID                        0U
#define VGC_DRM_RTT_STATUS_INVALID                      1U
#define VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR  2U
#define VGC_DRM_SESSION_STATUS_FLAGS_OK_PROXIMITY_TIMEOUT 0x101


/*Activation Structure for LLT*/

typedef struct
{
	uint32_t llt_activation_handle;
	OS_EVENT* LLT_activation_sem;
	
	struct
	{ 
		uint32_t status;
		SYSTEMTIME_TIMEDATE datetime;
		uint32_t type;
	}llt_activation_status;

	struct
	{
		uint32_t active_services;
	}llt_activation_services;

	struct
	{
		uint32_t status;
		uint32_t error;
		uint32_t extended_error;
	}llt_activation_Sac_status;
	
	struct
	{
		uint32_t error_code;
	}llt_activation_errorcode;

	struct
	{
		VGC_DSAM_Activation_NotifyStatus *activation_callback;
                unsigned long cookie;
	}llt_activation_notify;

	struct
	{
		uint32_t url_type;
		uint8_t server_host[MAX_HOST_LENGTH];
		uint16_t  server_port;
		uint8_t server_target[MAX_SERVER_PORT_LENGTH];	
	}llt_activation_target_attr;

}LLT_Activation_Object;

LLT_Activation_Object llt_activation_obj;


/******************************************BEGIN of the New APIs defined *************************************************/

XSTATUS LLT_DSAM_Activation(LLT_DSAM_Activation_Object *pLltDsamActivationData);
XSTATUS LLT_DSAM_Init(LLT_DSAM_Activation_Object *pLltDsamActivationData);
XSTATUS LLT_DSAM_CreateActivation_SetupSAC(LLT_DSAM_Activation_Object * pLltDsamActivationData);
XSTATUS LLT_DSAM_Activation_SAC_Status(LLT_DSAM_Activation_Object * pLltDsamActivationData);
void DSAM_Activation_Calback(uint32_t handle, uint32_t notify_type,unsigned long client_cookie);
XSTATUS LLT_DSAM_Deactivation(LLT_DSAM_Activation_Object *pLltDsamActivationData);


/******************************************END of the New APIs defined *************************************************/





/*********************** Old DSAM Interfaces to be exposed to the LLT **********************************/

void ActivationCalback(unsigned int handle,unsigned int notify_type,unsigned long client_cookie);
void VGC_DSAM_Interface_Activationstatus(unsigned int activationstatus);
void VGC_DSAM_Interface_Checkactiveservices(unsigned int activeservices);
void VGC_DSAM_Interface_Checksacerror(unsigned int sacerror);
int VGC_DSAM_Interface_Init();
int VGC_DSAM_Interface_CreateActivation_SetupSAC(unsigned char* DRM_HOST,unsigned int SERVER_PORT,unsigned char* DRM_TARGET);
int VGC_DSAM_Interface_Activation_SAC_Status();
int VGC_DSAM_Interface_Geterrorcodes();
int VGC_DSAM_Interface_Term();

#ifdef __cplusplus
}
#endif


#endif
