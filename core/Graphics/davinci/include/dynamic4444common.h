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
*  File Name       : dynamicdriver4444common.h
*  Description     : It contains prototypes for dynamicdriver4444 Common functions.
*          
*  Author          :  
*  Module/Component: Graphics
*  Date            : 25-10-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef DYNAMIC4444COMMON_H_INCLUDED

#define DYNAMIC4444COMMON_H_INCLUDED

extern int32_t getPointer4444(DavinciCanvas *canvas, uint32_t x, uint32_t y, void **result, DavinciCanvas *target);
extern int32_t create4444(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height);
extern int32_t destroy4444(DavinciCanvas *canvas);
extern int32_t releasePointer4444(DavinciCanvas *canvas);
extern int32_t bytesPerPixel4444(void);
extern int32_t swFill2D4444(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t color);
extern int32_t writeBackPointer4444(DavinciCanvas *canvas);

#endif

