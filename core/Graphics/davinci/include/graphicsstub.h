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
*  File Name       : graphicsstub.h
*  Description     : graphicsstub function prototypes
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
#ifndef GRAPHICSSTUB_H_INCLUDED
#define GRAPHICSSTUB_H_INCLUDED

extern void set_fullscreen_status(uint8_t fullscreen_running);
extern void CDISurface_LockOSD(void);
extern void CDISurface_UnLockOSD(void);
extern void set_fullscreen_status(uint8_t fullscreen_running);
extern int32_t stub_Fill2D(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor );
extern uint32_t stub_ToDriverColor(DavinciCanvas *canvas, uint32_t argb );
extern int32_t stub_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t w, uint32_t h, uint32_t amount );
extern uint32_t stub_FromDriverColor(DavinciCanvas *canvas, uint32_t argb );  
extern int32_t stub_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void *data, uint32_t dataLen,
                                uint8_t *translationTable,
                                uint32_t *palette);
extern int32_t stub_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        void **result, DavinciCanvas *destCanvas);
extern int32_t stub_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t len, void *data, int32_t copyZeros,
                            uint32_t replaceZeroColor);

extern int32_t stub_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t copyZeros,
                                    uint32_t replaceZeroColor);  
extern int32_t stub_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                   uint32_t len, void *data, int32_t copyZeros,
                                   uint32_t replaceZeroColor);
                                   
extern int32_t stub_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x,
                                           uint32_t y, uint32_t len, void *data,
                                           int32_t copyZeros, uint32_t replaceZeroColor);
#endif

