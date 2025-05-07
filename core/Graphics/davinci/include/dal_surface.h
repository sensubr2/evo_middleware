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
*  File Name       : dal_surface.h
*  Description     : prototypes for dal_surface functions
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
#ifndef DAL_SURFACE_H_INCLUDED
#define DAL_SURFACE_H_INCLUDED

extern int32_t CDISurface_finalize(CDISurface *THIS); 
extern int32_t CDISurface_generic_getDimensions( CDISurface *THIS, int32_t *pw, int32_t *ph );
extern int32_t CDISurface_generic_getOutputWindow( CDISurface *THIS,
                  int32_t *px, int32_t *py, int32_t *pw, int32_t *ph );
extern int32_t CDISurface_generic_setOutputWindow( CDISurface *THIS,
                  int32_t x, int32_t y, int32_t w, int32_t h );
extern int32_t CDISurface_generic_getInputWindow( CDISurface *THIS,
                  int32_t *px, int32_t *py, int32_t *pw, int32_t *ph );
extern int32_t CDISurface_generic_setInputWindow( CDISurface *THIS,
                   int32_t x, int32_t y, int32_t w, int32_t h );
extern int32_t CDISurface_generic_getMixWeight( CDISurface *THIS, uint8_t *res );
extern int32_t CDISurface_generic_setMixWeight( CDISurface *THIS, uint8_t alpha );
extern int32_t CDISurface_generic_getEnableStatus( CDISurface *THIS, BOOLEAN *res );
extern int32_t CDISurface_generic_enable( CDISurface *THIS, BOOLEAN flag );
extern int32_t CDISurface_generic_updated( CDISurface *THIS );

#endif
