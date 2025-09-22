#ifndef LLT_SAC4_CLIENT_H
#define LLT_SAC4_CLIENT_H


#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "drmagent.h"
#include "drmstatus.h"
#include "ucos.h"
#include "new_drm_interface.h"
#include "dsam_interface.h"
#include "llt_vgc.h"


#define VGC_DRM_RTT_STATUS_VALID	    		0U 
#define VGC_DRM_RTT_STATUS_INVALID	    		1U 
#define VGC_DRM_RTT_STATUS_COMMUNICATION_ERROR	2U 
#define VGC_SAC4_STATUS_FAIL			-1
#define VGC_SAC4_STATUS_OK				0

#define MAX_HOST_LENGTH			64

#define MAX_SERVER_HOST_LEN				64
#define MAX_DEVICE_PROPRTIES_LEN			256
#define LLT_MAX_SAC4_MESSAGE_LENGTH            2048
#define MAX_NUM_PEER						10

#define   NO       1
#define   YES     2
#define MSG_Q_PARAM             16



XSTATUS LLT_SAC4_Client_SAC4_Create(void);

XSTATUS LLT_SAC4_Client_Proximity_Check(LLT_SAC4_Struct *  pLltSac4Data);


XSTATUS LLT_SAC4_Client_CreateSac(LLT_SAC4_Struct *  pLltSac4Data);
VGC_DRM_STATUS LLT_SAC4_Client_Notify(VGC_DRM_HANDLE obj_handle);
void LLT_SAC4_Client_Handler(void* args);
XSTATUS LLT_SAC4_Client_CheckSacStatus(LLT_SAC4_Struct *  pLltSac4Data);
XSTATUS LLT_SAC4_Client_GetSessionIDs(LLT_SAC4_Struct *  pLltSac4Data) ;
XSTATUS LLT_SAC4_Client_DestroySac(LLT_SAC4_Struct *  pLltSac4Data);


#endif

