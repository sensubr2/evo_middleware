/***************************************************************************
* Copyright (c) 2005, Broadcom Corporation
* All Rights Reserved
* Confidential Property of Broadcom Corporation
*
* THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
* AGREEMENT BETWEEN THE USER AND BROADCOM. YOU HAVE NO RIGHT TO USE OR
* EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: glblvar_num.h $
* $brcm_Revision: $
* $brcm_Date: $
*
* Module Description:
*
* Revision History:
*
* $brcm_Log: glblvar_num.h $
*
*
***************************************************************************/


#ifndef GLBLVAR_NUM__
#define GLBLVAR_NUM__

enum glblvar_num { 
	AUDIO_DECODER_INTERMOD, 
	VIDEO_DECODER_INTERMOD,
	FE_LNB_ATTACH_INTERMOD,
	FE_DMX_ATTACH_INTERMOD,
	BLENDER_DENC_ATTACH_INTERMOD,
    GRAPHIC_SURFACE_ATTACH_INTERMOD,
    CLOCK_SYNC_INTERMOD,
	GLBLVAR_LAST
};

int glblvar_register(int num, void* var);
int glblvar_unregister(int num);
void* glblvar_get(int num);
int glblvar_put(int num);

#endif
