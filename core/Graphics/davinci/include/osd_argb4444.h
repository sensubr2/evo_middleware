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
*  File Name       : osd_argb4444.h
*  Description     : prototypes for osd_argb4444 functions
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
#ifndef OSD_ARGB4444_H_INCLUDED
#define OSD_ARGB4444_H_INCLUDED

extern int32_t argb4444_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette );
extern uint32_t argb4444_ToDriverColor( DavinciCanvas *canvas, uint32_t argb );
extern uint32_t argb4444_FromDriverColor( DavinciCanvas *canvas, uint32_t s );
extern int32_t argb4444_Fill2D(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor );
extern int32_t map_argb4444_Fill2D(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor );                        
extern int32_t map_argb4444_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                        uint32_t *palette ); 
extern int32_t map_argb4444_GetPointer(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void **result, DavinciCanvas *destCanvas );
extern int32_t argb4444_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas );
extern int32_t map_argb4444_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t mode,
                                    uint32_t replaceZeroColor );
                                    
extern int32_t argb4444_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t len, void *data, int32_t mode,
                                uint32_t replaceZeroColor );                                        
extern int32_t argb4444_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t len, void *data, int32_t mode,
                                        uint32_t replaceZeroColor );                                
extern int32_t map_argb4444_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                            uint32_t len, void *data, int32_t mode,
                                            uint32_t replaceZeroColor );                                        
extern int32_t argb4444_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                       uint32_t len, void *data, int32_t mode,
                                       uint32_t replaceZeroColor );
extern int32_t map_argb4444_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                           uint32_t len, void *data, int32_t mode,
                                           uint32_t replaceZeroColor );   
extern int32_t argb4444_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                               uint32_t len, void *data, int32_t mode,
                                               uint32_t replaceZeroColor );
extern int32_t map_argb4444_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                   uint32_t len, void *data, int32_t mode,
                                                   uint32_t replaceZeroColor ); 
#endif                                                   
