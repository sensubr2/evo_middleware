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
*  File Name       : cdi_init.h
*  Description     : prototypes for cdi_init functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef CDI_INIT_H_INCLUDED
#define CDI_INIT_H_INCLUDED

#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
#define CONTIG_MEMORY_PADDING_PER_SURFACE (128)
#else
#define CONTIG_MEMORY_PADDING_PER_SURFACE (100)
#endif


extern BlitterBufferEx* init_getPointerToBackbuffEx(void);
extern uint8_t* init_getBackbuffExMemPointer(void);
extern SurfaceCLUT* init_getPointerToDefaultSurfaceClut(void);
extern uint8_t* init_getOnscreenMemPointer(void);
extern uint8_t* init_getOffscreenMemPointer(void);
extern OS_EVENT* init_getPointerToBlitterLockEvent(void);
extern uint32_t init_getDavinciIFrameCachePartitionSize(void);
extern uint8_t* init_getDavinciIframeCachePartition(void);
extern uint8_t* init_getStillplaneBuffMemPointer(void);
extern int8_t init_getPrimarySDSurfaceID(void);
extern int8_t init_getPrimaryHD0SurfaceID(void);
extern void init_setPrimaryHD0SurfaceID(int8_t surfaceID);
extern int8_t init_getPrimaryHD1SurfaceID(void);
extern void init_setPrimaryHD1SurfaceID(int8_t surfaceID);

#ifdef FEATURE_ANIMAGIK
extern uint8_t* init_getAnimtionBuffExContigmemPointer(void);
#endif

#ifdef ENABLE_LP64_SUPPORT
int32_t graphicsDevicesInit(void);
int32_t graphicsContigMemInit(void);
int32_t CDIGraphicsCalculateAndOpenContigMemoryDevice(uint8_t **contigmem);
#endif
#endif

