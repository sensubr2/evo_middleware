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
*  File Name       : osd_argb32premult.h
*  Description     : prototypes for osd_argb32premult functions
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
#ifndef OSD_ARGB32PREMULT_H_INCLUDED
#define OSD_ARGB32PREMULT_H_INCLUDED

extern int32_t mapARGB32PremultAdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t amount);
extern int32_t mapARGB32PremultWrite8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen, uint8_t *translationTable, uint32_t *palette );                                                                                            
extern int32_t argb32PremultWrite8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette );
extern int32_t mapARGB32PremultWriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                  uint32_t len, void *data, int32_t mode, uint32_t color );                                   
extern int32_t argb32PremultWriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t len, void *data, int32_t mode,
                              uint32_t replaceZeroColor ); 
extern int32_t argb32PremultWriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                      uint32_t len, void *data, int32_t mode,
                                      uint32_t replaceZeroColor );                              
extern int32_t mapARGB32PremultWriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                          uint32_t len, void *data, int32_t mode,
                                          uint32_t Color );                                      
extern int32_t argb32PremultWriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                     uint32_t len, void *data, int32_t mode,
                                     uint32_t replaceZeroColor ); 
extern int32_t mapARGB32PremultWriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t Color ); 
extern  int32_t argb32PremultWriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                             uint32_t len, void *data, int32_t mode,
                                             uint32_t replaceZeroColor ); 
extern  int32_t mapARGB32PremultWriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                 uint32_t len, void *data, int32_t mode,
                                                 uint32_t Color );

#endif
                                           
                                         
