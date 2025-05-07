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
*  File Name       : osd_clut8.h
*  Description     : prototypes for osd_clut8 functions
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
#ifndef OSD_CLUT8_H_INCLUDED
#define OSD_CLUT8_H_INCLUDED

extern int32_t
map_clut8_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           uint32_t w, uint32_t h, uint32_t amount);
extern uint32_t clut8_FromDriverColor(DavinciCanvas *canvas, uint32_t argb); 
extern int32_t clut8_Fill2D(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor );
extern int32_t map_clut8_Fill2D(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t driverColor );                        
extern int32_t map_clut8_Write8BPPScanline(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                        uint32_t *palette ); 
extern int32_t clut8_Write8BPPScanline(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette );                                        
extern int32_t map_clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void **result, DavinciCanvas *destCanvas );
extern int32_t clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas );
extern int32_t map_clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t replaceZeroColor ); 
extern int32_t clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             uint32_t len, void *data, int32_t mode,
                             uint32_t replaceZeroColor );                                 
extern int32_t map_clut8_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t replaceZeroColor ); 
extern int32_t clut8_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                     uint32_t len, void *data, int32_t mode,
                                     uint32_t replaceZeroColor );                                        
extern int32_t map_clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t len, void *data, int32_t mode,
                                        uint32_t replaceZeroColor );
extern int32_t clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t mode,
                                    uint32_t replaceZeroColor );    
extern int32_t map_clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                uint32_t len, void *data, int32_t mode,
                                                uint32_t replaceZeroColor ); 
extern int32_t clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                            uint32_t len, void *data, int32_t mode,
                                            uint32_t replaceZeroColor );
extern uint32_t clut8_ToDriverColor( DavinciCanvas *canvas, uint32_t argb );                                            

#endif
                                                
