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
*  File Name       : osd_yuv32.c
*  Description     : osd_yuv32 functions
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

#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "osd_yuv32.h"
#include "softwarerender.h"

int32_t map_ayuv32_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint32_t *data = NULL;
    uint32_t rc = ERR_DAVINCI;
    DBG((CVR_API, MOD_DAL, "map_ayuv32_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    data = (uint32_t*)cdi->mem[y] + x;
    rc = daVinci2D_ayuv32_adjust(data, w, h, cdi->stride, amount);
    DBG((CVR_API, MOD_DAL, "map_ayuv32_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

