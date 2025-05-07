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
*  File Name       : osd_yuv32.h
*  Description     : OnScreen Display argb32 function prototypes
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
#ifndef OSD_YUV32_H_INCLUDED
#define OSD_YUV32_H_INCLUDED

extern int32_t map_ayuv32_AdjustBrightness(DavinciCanvas *canvas, uint32_t x,
uint32_t y,uint32_t w, uint32_t h, uint32_t amount);

#endif

