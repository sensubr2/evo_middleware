/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : plane.h
*  Description     : It contains DavinciPlane Platform Dependent Interfaces 
*                    (Implemented in respective platform specific code, eg., cdi_hd.c, hdi.c)
*  Author          :  Toshibar
*  Module/Component: Graphics
*  Date            : 28-04-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef OSD_H_INCLUDED
#define OSD_H_INCLUDED

extern void SetOsdDirtyBit (void);
extern int32_t ConnectDynamicSurface(DavinciDriver *drv, CDISurface* surface, int32_t width, int32_t height, int32_t sidx, uint8_t*ansiName);
extern uint32_t GetPixelFormat1(void);
extern int32_t BytesPerPixel1(void);
extern int32_t   ScreenFlip( DavinciCanvas *list_head );
extern int32_t CreateCanvas(uint32_t ddsize, CDISurface *cdi, DavinciCanvas *canvas, 
                     int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t ConnectSurface(DavinciDriver *drv, CDISurface *cdi, int32_t w, int32_t h,
               int idx);
#endif

