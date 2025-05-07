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
*  File Name       : graphicsstub.c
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
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "graphicsstub.h"

void set_fullscreen_status(uint8_t fullscreen_running)
{

}

int32_t stub_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t w, uint32_t h, uint32_t amount )
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_FromDriverColor() invoked\n"));
    return ERR_DAVINCI_FAILED;
}

uint32_t stub_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_FromDriverColor() invoked\n"));
    for(;;);
    return 0;
}

uint32_t stub_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_FromDriverColor() invoked\n"));
    for(;;);
    return 0;
}

int32_t stub_Fill2D(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_Fill2D() invoked\n"));
    for(;;);
    return 0;
}

int32_t stub_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void *data, uint32_t dataLen,
                                uint8_t *translationTable,
                                uint32_t *palette )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stubWrite8BPPScanline invoked\n"));
    for(;;);
    return 0;
}

int32_t stub_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        void **result, DavinciCanvas *destCanvas )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_GetPointer invoked\n"));
    for(;;);
    return 0;
}

int32_t stub_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t len, void *data, int32_t copyZeros,
                            uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_WriteImageLine\n"));
    for(;;);
    return 0;
}

int32_t stub_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t copyZeros,
                                    uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_WriteImageLineVertical\n"));
    for(;;);
    return 0;
}

int32_t stub_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                   uint32_t len, void *data, int32_t copyZeros,
                                   uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_WriteImageLineReverse\n"));
    for(;;);
    return 0;
}

int32_t stub_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x,
                                           uint32_t y, uint32_t len, void *data,
                                           int32_t copyZeros, uint32_t replaceZeroColor )
{
    DBG((CVR_FTL, MOD_DAL, "CRASH&BURN: stub_WriteImageLineVerticalReverse\n"));
    for(;;);
    return 0;
}

void CDISurface_LockOSD(void)
{

}

void CDISurface_UnLockOSD(void)
{

}

