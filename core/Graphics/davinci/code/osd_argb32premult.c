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
*  File Name       : osd_argb32premult.c
*  Description     : OnScreen Display argb32premult functions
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
#include "osd_argb32premult.h"
#include "davincidebug.h"
#include "cdi.h"
#include "softwarerender.h"

int32_t mapARGB32PremultAdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint32_t *data = NULL;
    uint32_t rc = ERR_DAVINCI;
    DBG((CVR_API, MOD_DAL, "map_argb32Premult_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    data = (uint32_t*)cdi->mem[y] + x;
    rc = daVinci2D_argb32Premult_adjust(data, w, h, cdi->stride, amount);
    DBG((CVR_API, MOD_DAL, "map_argb32Premult_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

int32_t mapARGB32PremultWrite8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen, uint8_t *translationTable, uint32_t *palette )
{
    uint32_t *dest = NULL;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *d = (uint8_t*)data;
    uint8_t *ed = d + dataLen;
    uint32_t pix = 0;

	x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint32_t*)((uint8_t*)(((uint8_t*)cdi->mem[0]) + (cdi->pixWidth * cdi->bytes_per_pixel * y)));
    dest += x;
    if (1 /*palette != NULL*/)/*This function is not tested as currently nobody is using it.Doing crash and burn as it will save debugging time fi somebody start using it*/
    {
        DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: mapARGB32Write8BPPScanline cannot deal with custom palette\n"));
        for(;;);
    }

    if (translationTable == NULL)
    {
        while (d != ed)
        {
            pix = daVinci2D_DriverHook_getColorFromIndex(*d++);
            pix = canvas->driver->pfToDriverColor(canvas, pix);
            if (pix & 0xFF000000)
                *dest++ = pix;
            else
                dest++;
        }
    }
    else
    {
        while (d != ed)
        {
            pix = daVinci2D_DriverHook_getColorFromIndex(translationTable[*d++]);
            pix = canvas->driver->pfToDriverColor(canvas, pix);
            if (pix & 0xFF000000)
                *dest++ = pix;
            else
                dest++;
        }
    }
    return ERR_DAVINCI_OK;
}

int32_t argb32PremultWrite8BPPScanline(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    void *data, uint32_t dataLen,
                                    uint8_t *translationTable,
                                    uint32_t *palette )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32PremultWrite8BPPScanline() invoked\n"));
    for(;;);
    return 0;
}

int32_t mapARGB32PremultWriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                  uint32_t len, void *data, int32_t mode, uint32_t color )
{   
    int32_t rc = ERR_DAVINCI_BADPARAM;
    int32_t stride = 1;

	rc = axxx32PremultCanvasWriteline(canvas, x, y, len, data, mode, color, stride);
    return rc;
}

int32_t argb32PremultWriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t len, void *data, int32_t mode,
                              uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32PremultWriteImageLine() invoked\n"));
    for(;;);
    return 0;
}

int32_t argb32PremultWriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                      uint32_t len, void *data, int32_t mode,
                                      uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32PremultWriteImageLineVertical() invoked\n"));
    for(;;);
    return 0;
}

int32_t mapARGB32PremultWriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                          uint32_t len, void *data, int32_t mode,
                                          uint32_t Color )
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineVertical"));
    cdi = canvas->driverData->implementationData;
    rc = axxx32PremultCanvasWriteline(canvas, x, y, len, data, mode, Color, cdi->stride);
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

int32_t argb32PremultWriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                     uint32_t len, void *data, int32_t mode,
                                     uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: argb32PremultWriteImageLineReverse() invoked\n"));
    for(;;);
    return 0;
}

int32_t mapARGB32PremultWriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t Color )
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineReverse"));
    rc = axxx32PremultCanvasWriteline(canvas, x, y, len, data, mode, Color, -1);
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

int32_t argb32PremultWriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                             uint32_t len, void *data, int32_t mode,
                                             uint32_t replaceZeroColor )
{
    DBG((CVR_FRQ, MOD_DAL, "CRASH&BURN: argb32PremultWriteImageLineVerticalReverse() invoked\n"));
    for(;;);
    return 0;
}

int32_t mapARGB32PremultWriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                                 uint32_t len, void *data, int32_t mode,
                                                 uint32_t Color )
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineVerticalReverse"));
    cdi = canvas->driverData->implementationData;
    rc = axxx32PremultCanvasWriteline( canvas, x, y, len, data, mode, Color, -cdi->stride );
    DBG((CVR_API, MOD_DAL, "mapARGB32PremultWriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

