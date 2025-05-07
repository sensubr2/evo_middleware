/* ***************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : Davinci
*  File Name           : davincidriver_proc.h
*  Description         : This file would be used to maintain prototypes 
*                        for blitter interface APIs.
*  Author              : MHCGRAPHICS
******************************************************************************/

#ifndef DAVINCIDRIVER_PROC_H_INCLUDED
#define DAVINCIDRIVER_PROC_H_INCLUDED

extern int32_t CDISurface_new( CDISurface *THIS, int32_t w, int32_t h, int sid );

extern DRIVER_PROC_REGISTER_PALETTE CDISurface_proc_RegisterPalette( CDISurface *THIS );

extern DRIVER_PROC_TODRIVERCOLOR CDISurface_proc_ToDriverColor( CDISurface *THIS );

extern DRIVER_PROC_FROMDRIVERCOLOR  CDISurface_proc_FromDriverColor( CDISurface *THIS );

extern DRIVER_PROC_FILL2D  CDISurface_proc_Fill2D( CDISurface *THIS );

extern DRIVER_PROC_WRITE_8BPP_SCANLINE CDISurface_proc_Write8BPPScanline( CDISurface *THIS );

extern DRIVER_PROC_ADJUSTBRIGHTNESS CDISurface_proc_AdjustBrightness( CDISurface *THIS );

extern DRIVER_PROC_GETPOINTER CDISurface_proc_GetPointer( CDISurface *THIS );

extern DRIVER_PROC_RELEASEPOINTER CDISurface_proc_ReleasePointer( CDISurface *THIS );

extern DRIVER_PROC_WRITEBACKPOINTER CDISurface_proc_WriteBackPointer( CDISurface *THIS );

extern DRIVER_PROC_WRITEIMAGELINE CDISurface_proc_WriteImageLine( CDISurface *THIS );

extern DRIVER_PROC_WRITEIMAGELINEVERT CDISurface_proc_WriteImageLineVert( CDISurface *THIS );

extern DRIVER_PROC_WRITEIMAGELINEREVERSE CDISurface_proc_WriteImageLineReverse( CDISurface *THIS );

extern DRIVER_PROC_WRITEIMAGELINEVERTREVERSE CDISurface_proc_WriteImageLineVertReverse( CDISurface *THIS );

extern DRIVER_PROC_BLIT CDISurface_proc_Blit(CDISurface *THIS);

extern DRIVER_PROC_SHADEAREA CDISurface_proc_ShadeRect(CDISurface *THIS);

extern DRIVER_PROC_BLENDIMAGE CDISurface_proc_WriteImage(CDISurface *THIS);

extern int32_t CDISurface_generic_syncLine(CDISurface *source, CDISurface *dest,uint32_t row, uint32_t x, uint32_t w);

#endif
