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
*  File Name       : hdi.h
*  Description     : It contains HDI Platform Dependent Interfaces
*                    (Implemented in respective platform specific code, eg., cdi_hd.c, hdi.c)
*  Author          :  Sanjeev M
*  Module/Component: Graphics
*  Date            : 28-07-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef HDI_H_INCLUDED
#define HDI_H_INCLUDED

extern int32_t hdi_blit_ex(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode);
extern int32_t hdi_Fill2DEx(DavinciCanvas *canvas, int32_t x, int32_t y,uint32_t w, uint32_t h, uint32_t color);

#endif

