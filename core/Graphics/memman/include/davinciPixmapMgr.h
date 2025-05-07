/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  DV3D
*  Description	       :  Pixmap Manager
*  File Name           :  davinciPixmapMgr.h
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#ifndef _DAVINCIPIXMAPMGR_H
#define _DAVINCIPIXMAPMGR_H


#include "egladapter.h"


//1024, 720
#define BACKBUFFER_PIXMAP_WIDTH 2048
#define BACKBUFFER_PIXMAP_HEIGHT 720

#define OFFSCREEN_PIXMAP_WIDTH 2048
#define OFFSCREEN_PIXMAP_HEIGHT 720

#define ONSCREEN_PIXMAP_WIDTH 2048
#define ONSCREEN_PIXMAP_HEIGHT 720

void*  daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE pixmapId);
int32_t daVinciPixmapMgr_Init(void);
void * daVinciPixmapMgr_Allocate(uint16_t width, uint16_t height, uint32_t pixelFormat);
int32_t daVinciPixmapMgr_Destroy(void *pixmap);
void* daVinciPixmapMgr_Lock(void* pixmap);
int32_t daVinciPixmapMgr_Unlock(void);
int32_t daVinciPixmapMgr_Terminate(void);

#endif //_DAVINCIPIXMAPMGR_H