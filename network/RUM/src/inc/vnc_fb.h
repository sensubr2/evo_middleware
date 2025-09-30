
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_fb.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Macros, structures and function declaration for handling the 
*                             frame buffer related requests
******************************************************************************/
#ifndef __VNC_FB_H__
#define __VNC_FB_H__


/* FB Update request from VNC Server */
typedef struct VNC_FBUpdateRequestInfo_t
{
	uint32_t fb_update_request_id; /* Unique identifier for the FB Update request */
	VNC_IF_SessionID session_d;  /* Session id associated with the request */
	VNC_IF_ScreenInfo *vnc_fb;   /* FB associated with the request */
}VNC_FBUpdateRequestInfo;


/*
VNC_FBUpdateRequest
The information regarding FB updates from clients are stored using this type
*/
typedef struct VNC_FBUpdateRequest_t
{
	uint32_t           time;         /* time in units of ticks */
	VNC_IF_Rectangle   rect;         /* rectangle */
}VNC_FBUpdateRequest;

/* Status of the FB Updation */
typedef struct VNC_FBUpdateStatus_t
{
    uint32_t fb_update_request_id;  /* Unique identifier given for FB Update request */
    uint32_t fb_update_status;   /* Status of the completion of FB Update request */
}VNC_FBUpdateStatus;


#endif
