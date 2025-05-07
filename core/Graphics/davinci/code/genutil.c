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
*  File Name       : genutil.c
*  Description     : It contains utility functions
*  Author          : MHCGraphics@nds.com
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
#include <string.h>
#include <time.h>

#include "type.h"
#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#ifdef CDI_IMPLEMENTATION
#include "cdi_blender.h"
#endif
#include "davinciheap.h"
#include "genutil.h"

/*Array index is 15% faster than shifting at run time operation */
uint16_t shiftLeft8Bits[ ]=
{
    0x0000,0x0100,0x0200,0x0300,0x0400,0x0500,0x0600,0x0700,0x0800,0x0900,0x0A00,
    0x0B00,0x0C00,0x0D00,0x0E00,0x0F00,0x1000,0x1100,0x1200,0x1300,0x1400,0x1500,
    0x1600,0x1700,0x1800,0x1900,0x1A00,0x1B00,0x1C00,0x1D00,0x1E00,0x1F00,0x2000,
    0x2100,0x2200,0x2300,0x2400,0x2500,0x2600,0x2700,0x2800,0x2900,0x2A00,0x2B00,
    0x2C00,0x2D00,0x2E00,0x2F00,0x3000,0x3100,0x3200,0x3300,0x3400,0x3500,0x3600,
    0x3700,0x3800,0x3900,0x3A00,0x3B00,0x3C00,0x3D00,0x3E00,0x3F00,0x4000,0x4100,
    0x4200,0x4300,0x4400,0x4500,0x4600,0x4700,0x4800,0x4900,0x4A00,0x4B00,0x4C00,
    0x4D00,0x4E00,0x4F00,0x5000,0x5100,0x5200,0x5300,0x5400,0x5500,0x5600,0x5700,
    0x5800,0x5900,0x5A00,0x5B00,0x5C00,0x5D00,0x5E00,0x5F00,0x6000,0x6100,0x6200,
    0x6300,0x6400,0x6500,0x6600,0x6700,0x6800,0x6900,0x6A00,0x6B00,0x6C00,0x6D00,
    0x6E00,0x6F00,0x7000,0x7100,0x7200,0x7300,0x7400,0x7500,0x7600,0x7700,0x7800,
    0x7900,0x7A00,0x7B00,0x7C00,0x7D00,0x7E00,0x7F00,0x8000,0x8100,0x8200,0x8300,
    0x8400,0x8500,0x8600,0x8700,0x8800,0x8900,0x8A00,0x8B00,0x8C00,0x8D00,0x8E00,
    0x8F00,0x9000,0x9100,0x9200,0x9300,0x9400,0x9500,0x9600,0x9700,0x9800,0x9900,
    0x9A00,0x9B00,0x9C00,0x9D00,0x9E00,0x9F00,0xA000,0xA100,0xA200,0xA300,0xA400,
    0xA500,0xA600,0xA700,0xA800,0xA900,0xAA00,0xAB00,0xAC00,0xAD00,0xAE00,0xAF00,
    0xB000,0xB100,0xB200,0xB300,0xB400,0xB500,0xB600,0xB700,0xB800,0xB900,0xBA00,
    0xBB00,0xBC00,0xBD00,0xBE00,0xBF00,0xC000,0xC100,0xC200,0xC300,0xC400,0xC500,
    0xC600,0xC700,0xC800,0xC900,0xCA00,0xCB00,0xCC00,0xCD00,0xCE00,0xCF00,0xD000,
    0xD100,0xD200,0xD300,0xD400,0xD500,0xD600,0xD700,0xD800,0xD900,0xDA00,0xDB00,
    0xDC00,0xDD00,0xDE00,0xDF00,0xE000,0xE100,0xE200,0xE300,0xE400,0xE500,0xE600,
    0xE700,0xE800,0xE900,0xEA00,0xEB00,0xEC00,0xED00,0xEE00,0xEF00,0xF000,0xF100,
    0xF200,0xF300,0xF400,0xF500,0xF600,0xF700,0xF800,0xF900,0xFA00,0xFB00,0xFC00,
    0xFD00,0xFE00,0xFF00
};

uint32_t shiftLeft16Bits[ ]=
{
    0x00000000,0x00010000,0x00020000,0x00030000,0x00040000,0x00050000,0x00060000,0x00070000,0x00080000,0x00090000,0x000A0000,
    0x000B0000,0x000C0000,0x000D0000,0x000E0000,0x000F0000,0x00100000,0x00110000,0x00120000,0x00130000,0x00140000,0x00150000,
    0x00160000,0x00170000,0x00180000,0x00190000,0x001A0000,0x001B0000,0x001C0000,0x001D0000,0x001E0000,0x001F0000,0x00200000,
    0x00210000,0x00220000,0x00230000,0x00240000,0x00250000,0x00260000,0x00270000,0x00280000,0x00290000,0x002A0000,0x002B0000,
    0x002C0000,0x002D0000,0x002E0000,0x002F0000,0x00300000,0x00310000,0x00320000,0x00330000,0x00340000,0x00350000,0x00360000,
    0x00370000,0x00380000,0x00390000,0x003A0000,0x003B0000,0x003C0000,0x003D0000,0x003E0000,0x003F0000,0x00400000,0x00410000,
    0x00420000,0x00430000,0x00440000,0x00450000,0x00460000,0x00470000,0x00480000,0x00490000,0x004A0000,0x004B0000,0x004C0000,
    0x004D0000,0x004E0000,0x004F0000,0x00500000,0x00510000,0x00520000,0x00530000,0x00540000,0x00550000,0x00560000,0x00570000,
    0x00580000,0x00590000,0x005A0000,0x005B0000,0x005C0000,0x005D0000,0x005E0000,0x005F0000,0x00600000,0x00610000,0x00620000,
    0x00630000,0x00640000,0x00650000,0x00660000,0x00670000,0x00680000,0x00690000,0x006A0000,0x006B0000,0x006C0000,0x006D0000,
    0x006E0000,0x006F0000,0x00700000,0x00710000,0x00720000,0x00730000,0x00740000,0x00750000,0x00760000,0x00770000,0x00780000,
    0x00790000,0x007A0000,0x007B0000,0x007C0000,0x007D0000,0x007E0000,0x007F0000,0x00800000,0x00810000,0x00820000,0x00830000,
    0x00840000,0x00850000,0x00860000,0x00870000,0x00880000,0x00890000,0x008A0000,0x008B0000,0x008C0000,0x008D0000,0x008E0000,
    0x008F0000,0x00900000,0x00910000,0x00920000,0x00930000,0x00940000,0x00950000,0x00960000,0x00970000,0x00980000,0x00990000,
    0x009A0000,0x009B0000,0x009C0000,0x009D0000,0x009E0000,0x009F0000,0x00A00000,0x00A10000,0x00A20000,0x00A30000,0x00A40000,
    0x00A50000,0x00A60000,0x00A70000,0x00A80000,0x00A90000,0x00AA0000,0x00AB0000,0x00AC0000,0x00AD0000,0x00AE0000,0x00AF0000,
    0x00B00000,0x00B10000,0x00B20000,0x00B30000,0x00B40000,0x00B50000,0x00B60000,0x00B70000,0x00B80000,0x00B90000,0x00BA0000,
    0x00BB0000,0x00BC0000,0x00BD0000,0x00BE0000,0x00BF0000,0x00C00000,0x00C10000,0x00C20000,0x00C30000,0x00C40000,0x00C50000,
    0x00C60000,0x00C70000,0x00C80000,0x00C90000,0x00CA0000,0x00CB0000,0x00CC0000,0x00CD0000,0x00CE0000,0x00CF0000,0x00D00000,
    0x00D10000,0x00D20000,0x00D30000,0x00D40000,0x00D50000,0x00D60000,0x00D70000,0x00D80000,0x00D90000,0x00DA0000,0x00DB0000,
    0x00DC0000,0x00DD0000,0x00DE0000,0x00DF0000,0x00E00000,0x00E10000,0x00E20000,0x00E30000,0x00E40000,0x00E50000,0x00E60000,
    0x00E70000,0x00E80000,0x00E90000,0x00EA0000,0x00EB0000,0x00EC0000,0x00ED0000,0x00EE0000,0x00EF0000,0x00F00000,0x00F10000,
    0x00F20000,0x00F30000,0x00F40000,0x00F50000,0x00F60000,0x00F70000,0x00F80000,0x00F90000,0x00FA0000,0x00FB0000,0x00FC0000,
    0x00FD0000,0x00FE0000,0x00FF0000
};

uint32_t shiftLeft24Bits[ ]=
{
    0x00000000,0x01000000,0x02000000,0x03000000,0x04000000,0x05000000,0x06000000,0x07000000,0x08000000,0x09000000,0x0A000000,
    0x0B000000,0x0C000000,0x0D000000,0x0E000000,0x0F000000,0x10000000,0x11000000,0x12000000,0x13000000,0x14000000,0x15000000,
    0x16000000,0x17000000,0x18000000,0x19000000,0x1A000000,0x1B000000,0x1C000000,0x1D000000,0x1E000000,0x1F000000,0x20000000,
    0x21000000,0x22000000,0x23000000,0x24000000,0x25000000,0x26000000,0x27000000,0x28000000,0x29000000,0x2A000000,0x2B000000,
    0x2C000000,0x2D000000,0x2E000000,0x2F000000,0x30000000,0x31000000,0x32000000,0x33000000,0x34000000,0x35000000,0x36000000,
    0x37000000,0x38000000,0x39000000,0x3A000000,0x3B000000,0x3C000000,0x3D000000,0x3E000000,0x3F000000,0x40000000,0x41000000,
    0x42000000,0x43000000,0x44000000,0x45000000,0x46000000,0x47000000,0x48000000,0x49000000,0x4A000000,0x4B000000,0x4C000000,
    0x4D000000,0x4E000000,0x4F000000,0x50000000,0x51000000,0x52000000,0x53000000,0x54000000,0x55000000,0x56000000,0x57000000,
    0x58000000,0x59000000,0x5A000000,0x5B000000,0x5C000000,0x5D000000,0x5E000000,0x5F000000,0x60000000,0x61000000,0x62000000,
    0x63000000,0x64000000,0x65000000,0x66000000,0x67000000,0x68000000,0x69000000,0x6A000000,0x6B000000,0x6C000000,0x6D000000,
    0x6E000000,0x6F000000,0x70000000,0x71000000,0x72000000,0x73000000,0x74000000,0x75000000,0x76000000,0x77000000,0x78000000,
    0x79000000,0x7A000000,0x7B000000,0x7C000000,0x7D000000,0x7E000000,0x7F000000,0x80000000,0x81000000,0x82000000,0x83000000,
    0x84000000,0x85000000,0x86000000,0x87000000,0x88000000,0x89000000,0x8A000000,0x8B000000,0x8C000000,0x8D000000,0x8E000000,
    0x8F000000,0x90000000,0x91000000,0x92000000,0x93000000,0x94000000,0x95000000,0x96000000,0x97000000,0x98000000,0x99000000,
    0x9A000000,0x9B000000,0x9C000000,0x9D000000,0x9E000000,0x9F000000,0xA0000000,0xA1000000,0xA2000000,0xA3000000,0xA4000000,
    0xA5000000,0xA6000000,0xA7000000,0xA8000000,0xA9000000,0xAA000000,0xAB000000,0xAC000000,0xAD000000,0xAE000000,0xAF000000,
    0xB0000000,0xB1000000,0xB2000000,0xB3000000,0xB4000000,0xB5000000,0xB6000000,0xB7000000,0xB8000000,0xB9000000,0xBA000000,
    0xBB000000,0xBC000000,0xBD000000,0xBE000000,0xBF000000,0xC0000000,0xC1000000,0xC2000000,0xC3000000,0xC4000000,0xC5000000,
    0xC6000000,0xC7000000,0xC8000000,0xC9000000,0xCA000000,0xCB000000,0xCC000000,0xCD000000,0xCE000000,0xCF000000,0xD0000000,
    0xD1000000,0xD2000000,0xD3000000,0xD4000000,0xD5000000,0xD6000000,0xD7000000,0xD8000000,0xD9000000,0xDA000000,0xDB000000,
    0xDC000000,0xDD000000,0xDE000000,0xDF000000,0xE0000000,0xE1000000,0xE2000000,0xE3000000,0xE4000000,0xE5000000,0xE6000000,
    0xE7000000,0xE8000000,0xE9000000,0xEA000000,0xEB000000,0xEC000000,0xED000000,0xEE000000,0xEF000000,0xF0000000,0xF1000000,
    0xF2000000,0xF3000000,0xF4000000,0xF5000000,0xF6000000,0xF7000000,0xF8000000,0xF9000000,0xFA000000,0xFB000000,0xFC000000,
    0xFD000000,0xFE000000,0xFF000000
};

/********************************STATIC VARIABLES DECL***************************************************/
static int32_t dirtyRect_UpdatedCount = 0;
static DavinciRect dirtyRect_Updated={0,0,0,0};
static uint8_t anisotropicFilteringRequiredstatus = TRUE;
static DavinciRect f_sdOutputArea = {0, 0, 0, 0}, f_hdSafeAreaApplied = {0, 0, 0, 0};
BOOLEAN f_isSDOutputAreaChanged = FALSE, f_isHDSafeAreaChanged = TRUE;
static uint16_t f_hdSafeAreaPercentage = 100, f_sdSafeAreaPercentage = 100;

/*********************************STATIC VARIABLES DECL END***********************************************/


/*This API shall be used to compute the rect for the given input and output resolution.*/
static int32_t GenUtil_GetProportionateRect( GenUtilProportionateRect *propRect );

/*********************************************************************************************************************************************/
#ifdef CDI_IMPLEMENTATION
DavinciRect genutil_getCurrentDirtyRect(void)
{
    return dirtyRect_Updated;
}

void genutil_setCurrentDirtyRect(DavinciRect dirtyRect)
{
    dirtyRect_Updated.x = dirtyRect.x;
    dirtyRect_Updated.y = dirtyRect.y;
    dirtyRect_Updated.height = dirtyRect.height;
    dirtyRect_Updated.width = dirtyRect.width;
}

int32_t genutil_getDirtyRectUpdatedCount(void)
{
    return dirtyRect_UpdatedCount;
}

void genutil_resetDirtyRect(void)
{
    dirtyRect_Updated.x = 0;
    dirtyRect_Updated.y = 0;
    dirtyRect_Updated.height = 0;
    dirtyRect_Updated.width = 0;
}

void genutil_setDirtyRectUpdatedCount(int32_t count)
{
   dirtyRect_UpdatedCount = count;
}
#endif

/* Function to find whether the two rectangles are intersecting */
BOOLEAN GenUtil_AreRectanglesIntersecting(DavinciRect a , DavinciRect b)
{
   int16_t ax1 = 0;
   int16_t ay1 = 0;
   int16_t ax2 = 0;
   int16_t ay2 = 0;
   int16_t bx1 = 0;
   int16_t by1 = 0;
   int16_t bx2 = 0;
   int16_t by2 = 0;

   if(a.width <= 0 || a.height <=0 || b.width <= 0 || b.height <= 0)
   {
        return FALSE;
   }

   ax1 = a.x;
   ax2 = a.x + a.width - 1;
   ay1 = a.y;
   ay2 = a.y + a.height - 1;

   bx1 = b.x;
   bx2 = b.x + b.width - 1;
   by1 = b.y;
   by2 = b.y + b.height - 1;

   if(ax2 < bx1 || ax1 > bx2) return FALSE;
   if(ay2 < by1 || ay1 > by2) return FALSE;

   return TRUE;
}



/* Return the common rectangle area of intersecting rectangles Note : This works only if
       the co-ordinate system (0,0) starts at left top */
void GenUtil_GetIntersectionRectangle(DavinciRect src1Rect,DavinciRect src2Rect,DavinciRect *intersectRect)
{
    if (intersectRect != NULL )
    {
        intersectRect->x = MAX_VAL ( src1Rect.x , src2Rect.x );
        intersectRect->y = MAX_VAL ( src1Rect.y , src2Rect.y );
        intersectRect->width = ( MIN_VAL ( src1Rect.x + src1Rect.width - 1, src2Rect.x + src2Rect.width - 1) ) - intersectRect->x + 1;
        intersectRect->height = ( MIN_VAL(src1Rect.y + src1Rect.height - 1, src2Rect.y + src2Rect.height - 1 ) ) - intersectRect->y + 1;
    }
}

int32_t GenUtil_AreRectangleIntersected(DavinciRect src1Rect, DavinciRect src2Rect, DavinciRect *intersectRect, BOOLEAN *areIntersected)
{
    int32_t errCode = ERR_DAVINCI_OK;

    if ((intersectRect != NULL ) && (areIntersected != NULL))
    {
        GenUtil_GetIntersectionRectangle(src1Rect,src2Rect,intersectRect);

        if((intersectRect->width > 0) && (intersectRect->height > 0))
        {
            *areIntersected = TRUE;
        }
        else /* provided two areas src1Rect and src2Rect  are not intersecting */
        {
            *areIntersected = FALSE;
            memset(intersectRect, 0, sizeof(*intersectRect));
        }
    }
    else
    {
        errCode = ERR_DAVINCI_BADPARAM;
    }
    return errCode;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : GenUtil_GetProportionateRect                                                                                *
 *                                                                                                                              *
 *  Description   : This API shall be used to compute the rect for the given input and output resolution.                       *
 *                  It gets the input screen width, input screen height, output screen width,                                   *
 *                  output screen height, and the input coordinates to be calculated.                                           *
 *                  The output coordinates will be calculated  proportionate to the above values.                               *
 *                  On proportional calculation, input coordinates may vary so output source                                *
 *                  rect will be updated in outputSrcRect. Output dest coordinates will be updated in outputDstRect             *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

static int32_t GenUtil_GetProportionateRect( GenUtilProportionateRect *propRect )
{
    int32_t errorcode = ERR_DAVINCI_BADPARAM;
    int32_t XMultiple = 0;
    int32_t YMultiple = 0;
    int32_t X1src = 0;
    int32_t X2src = 0;
    int32_t Y1src = 0;
    int32_t Y2src = 0;
    int32_t X1dst = 0;
    int32_t X2dst = 0;
    int32_t Y1dst = 0;
    int32_t Y2dst = 0;

    /*
     * ALGORITHM :
     *
     * STEP1: Calculate the XMultiple and YMultiple by using the GCD algrithm.
     * STEP2: Convert the input source coordinate in multiples XMultiple and Ymultiple
     * STEP3: Using the converted coordinates, calculate the destination coordinate.
     *        X-DstCoord = (X-SrcCoord * O/p Screen Width) / I/P Screen Width
     * STEP4: Return the coordinate
     */
    if (propRect != NULL)
    {
        XMultiple = propRect->inputScreenWidth  / GenUtil_GCD(propRect->inputScreenWidth, propRect->outputScreenWidth);
        YMultiple = propRect->inputScreenHeight / GenUtil_GCD(propRect->inputScreenHeight, propRect->outputScreenHeight);

        X1src = GenUtil_getLowerMultiple(propRect->inputSrcRect.x, XMultiple);
        Y1src = GenUtil_getLowerMultiple(propRect->inputSrcRect.y , YMultiple);
        X2src = GenUtil_getUpperMultiple(propRect->inputSrcRect.x + propRect->inputSrcRect.width, XMultiple);
        Y2src = GenUtil_getUpperMultiple(propRect->inputSrcRect.y + propRect->inputSrcRect.height, YMultiple);


        X1dst = (X1src * propRect->outputScreenWidth) / propRect->inputScreenWidth;
        Y1dst = (Y1src * propRect->outputScreenHeight) / propRect->inputScreenHeight;
        X2dst = (X2src * propRect->outputScreenWidth) / propRect->inputScreenWidth;
        Y2dst = (Y2src * propRect->outputScreenHeight) / propRect->inputScreenHeight;

        propRect->outputSrcRect.x = X1src;
        propRect->outputSrcRect.y = Y1src;
        propRect->outputSrcRect.width = X2src - X1src;
        propRect->outputSrcRect.height = Y2src - Y1src;

        propRect->outputDstRect.x = X1dst;
        propRect->outputDstRect.y = Y1dst;
        propRect->outputDstRect.width = X2dst - X1dst;
        propRect->outputDstRect.height = Y2dst - Y1dst;

        errorcode = ERR_DAVINCI_OK;
    }

    return errorcode;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : GenUtil_GetProportionateRectFromInputSrcRect                                                                                *
 *                                                                                                                              *
 *  Description   : This API shall be used to compute the rect for the given input and output resolution.                       *
 *                  It gets the input screen width, input screen height, output screen width,                                   *
 *                  output screen height, and the input coordinates to be calculated.                                           *
 *                  The output coordinates will be calculated  proportionate to the above values.                               *
 *                  On proportional calculation, input coordinates may vary so output source                                *
 *                  rect will be updated in outputSrcRect. Output dest coordinates will be updated in outputDstRect             *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t GenUtil_GetProportionateRectFromInputSrcRect(GenUtilProportionateRect *outPropRect, DavinciRect *inSrcRect, uint16_t inpW, uint16_t inpH, uint16_t outW, uint16_t outH)
{
    int32_t retVal = ERR_DAVINCI_BADPARAM;
    if(outPropRect != NULL && inSrcRect != NULL)
    {
        outPropRect->inputScreenWidth      = inpW;
        outPropRect->inputScreenHeight     = inpH;
        outPropRect->outputScreenWidth     = outW;
        outPropRect->outputScreenHeight    = outH;

        outPropRect->inputSrcRect.x = inSrcRect->x;
        outPropRect->inputSrcRect.y = inSrcRect->y;
        outPropRect->inputSrcRect.width = inSrcRect->width;
        outPropRect->inputSrcRect.height = inSrcRect->height;

        GenUtil_GetProportionateRect(outPropRect);

        retVal = ERR_DAVINCI_OK;
    }
    return retVal;
}




/* Calculates the Greatest Common Devisor (HCF) */
int32_t GenUtil_GCD(int32_t a, int32_t b)
{
    int32_t c = 0;
    int32_t gcdValue = 0;

    gcdValue = 1;

    if(a < b)
    {
        c = a;
        a = b;
        b = c;
    }

    while(1)
    {
        c = a % b;
        if(c == 0)
        {
            gcdValue = b;
            break;
        }

        a = b;
        b = c;
    }

    return gcdValue;
}

/* Returns the union of two src rectangles */
void GenUtil_GetUnionRectangle(DavinciRect src1Rect,DavinciRect src2Rect,DavinciRect *unionRect)
{

   if(unionRect!=NULL)
   {
        unionRect->x = MIN_VAL ( src1Rect.x , src2Rect.x );
        unionRect->y = MIN_VAL ( src1Rect.y , src2Rect.y );
        unionRect->width =  (MAX_VAL ( src1Rect.x + src1Rect.width - 1, src2Rect.x + src2Rect.width - 1)) - unionRect->x + 1;
        unionRect->height = (MAX_VAL(src1Rect.y + src1Rect.height - 1, src2Rect.y + src2Rect.height - 1 ) ) - unionRect->y + 1;
    }
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : GenUtil_getLowerMultiple                                                                                    *
 *                                                                                                                              *
 *  Description   : This API shall be used to compute and return the lower multiple value.                                      *
 *                                                                                                                              *
 *  Returns       : returns the lower multiple value                                                                            *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t GenUtil_getLowerMultiple (int32_t value, int32_t multiple)
{
    int32_t lowerMultiple = 0;

    if(value > 0 && multiple > 0)
    {
        lowerMultiple = (value / multiple) * multiple;
    }

	return lowerMultiple;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : GenUtil_getUpperMultiple                                                                                    *
 *                                                                                                                              *
 *  Description   : This API shall be used to compute and return the upper multiple value.                                      *
 *                                                                                                                              *
 *  Returns       : returns the lower multiple value                                                                            *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t GenUtil_getUpperMultiple (int32_t value, int32_t multiple)
{
    int32_t upperMultiple = 0;

    if(value > 0 && multiple > 0)
    {
        upperMultiple  = (value / multiple) * multiple;

        if((value % multiple) != 0)
        {
            upperMultiple += multiple;
        }
    }
    return upperMultiple;
}
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : GenUtil_getSDHeight                                                                                    *
 *                                                                                                                              *
 *  Description   : This API returns proper SD screen height by considering PAL and NTSC standards                                      *
 *                                                                                                                              *
 *  Returns       : returns height                                                                            *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t GenUtil_getSDHeight (void)
{
#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
    return SD_SCREEN_HEIGHT_NTSC480;
#else
    return SD_SCREEN_HEIGHT_PAL576;
#endif
}

BOOLEAN GenUtil_CheckBlitterThreshold (DavinciCanvas *canvas, int32_t operation, int32_t width, int32_t height)
{
    BOOLEAN useHWBlitter = FALSE;
    BOOLEAN isBeginStarted = FALSE;
    uint32_t thresholdLimit = 0;

    isBeginStarted = Blitter_IsBatchBlitBegin();

    if(isBeginStarted == FALSE)
    {
        switch (operation)
        {
            case WRITEIMAGELINEMODE_COPY:
            case WRITEIMAGELINEMODE_TRANSP_BLEND:
            case WRITEIMAGELINEMODE_ADJUST_ALPHA:
			case WRITEIMAGELINEMODE_COPY_MULTIPLES:
            {
#ifdef GRAPHICS_HW_BLITTER_THRESHOLD
                thresholdLimit = GRAPHICS_HW_BLITTER_THRESHOLD;
#endif /* GRAPHICS_HW_BLITTER_THRESHOLD */
            }
                break;

            case WRITEIMAGELINEMODE_FILL_COLOR:
            {
                thresholdLimit = GRAPHICS_HW_FILL_THRESHOLD;
            }
                break;

            default:
            {
                thresholdLimit = 0;
                 DBG((MOD_DAL, CVR_WRN, "Invalid Operation \n"));
            }
                break;
        }

        if ((canvas->driver->pfBytesPerPixel() * width * height) > thresholdLimit)
        {
            useHWBlitter = TRUE;
        }
    }
    else
    {
        useHWBlitter = TRUE;
    }

    return useHWBlitter;
}

/* ***********************************************************************************************************************************
 *  Function Name : genUtil_GetStride
 *  Description      : Gives offset for pointing rows 
 *  Parameters      : Canvas 
 *  Returns           : Offset 
 *********************************************************************************************************************************** */
 int32_t genUtil_GetStride(DavinciCanvas *canvas)
{
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        return (canvas->driverData->width);
    }
    else 
    {
        return (((CDISurface *)(canvas->driverData->implementationData))->pixWidth);
    }
}

#ifdef CDI_IMPLEMENTATION
void printtime(char* mystr)
{
    struct timespec currentTime = {0};
    clock_gettime(CLOCK_REALTIME,&currentTime);
    DBG((CVR_FRQ, MOD_DAL, "%s - %lu\n",mystr, currentTime.tv_nsec));
}

void CDI_Update_DirtyRect(DavinciRect rect)

{
    USHORT min_x = 0;
    USHORT min_y = 0;
    USHORT max_x = 0;
    USHORT max_y = 0;

    /*CQ250170 -
    A single line problem seen when popups are hidden - This is because of Anisotropic filtering
    done by drivers during resize operation. The clearing has to be done by graphics so approximating the dirty rectangle
    in height by 8 pixels. The width is not considered because drivers are not used to resize width
    The height calculated orgh = orgy2 -orgy1 + 1 where approxy2 = orgy2 + 4 and approxy1 = orgy1 - 4  where 4 is the approximation
    for filtering on one side therefore height is  approxh = orgy2 - orgy1 + 1 + 8 that is approxh = orgh + 8;
    */

    if(getDavinciAnisotropicFilteringStatus()== TRUE)
    {
    if(rect.y > 3)
    {
        rect.y = rect.y - 4;
    }
    else
        rect.y = 0;

    rect.height = rect.height + 8;
    }
    if(dirtyRect_UpdatedCount ==0)
    {
        dirtyRect_Updated.x = rect.x;
        dirtyRect_Updated.y = rect.y;
        dirtyRect_Updated.width = rect.width;
        dirtyRect_Updated.height = rect.height;

        /* x2, y2 should not cross the available screen area */
        if((dirtyRect_Updated.x + dirtyRect_Updated.width) > osdresolution_getInputScreenWidth())
            dirtyRect_Updated.width = (osdresolution_getInputScreenWidth() - dirtyRect_Updated.x);

        if((dirtyRect_Updated.y + dirtyRect_Updated.height) > osdresolution_getInputScreenHeight())
            dirtyRect_Updated.height = (osdresolution_getInputScreenHeight() - dirtyRect_Updated.y);

        dirtyRect_UpdatedCount++;
    }
    else
    {
        min_x = MIN_VAL(rect.x, dirtyRect_Updated.x);
        min_y = MIN_VAL(rect.y, dirtyRect_Updated.y);

        max_x = MAX_VAL(rect.x + rect.width - 1, dirtyRect_Updated.x + dirtyRect_Updated.width - 1);
        max_y = MAX_VAL(rect.y + rect.height - 1, dirtyRect_Updated.y + dirtyRect_Updated.height - 1);

        /* x2, y2 should not cross the available screen area */
        max_x = MIN_VAL(max_x, (osdresolution_getInputScreenWidth() - 1));
        max_y = MIN_VAL(max_y, (osdresolution_getInputScreenHeight() - 1));


        dirtyRect_Updated.x = min_x;
        dirtyRect_Updated.y = min_y;
        dirtyRect_Updated.width = max_x-min_x+1;
        dirtyRect_Updated.height = max_y-min_y+1;
        dirtyRect_UpdatedCount++;
    }   
 
}

int32_t genutil_checkScalingCapability(int32_t sw, int32_t sh, int32_t dw, int32_t dh,int32_t copymode)
{
    if((copymode == WRITEIMAGELINEMODE_TRANSP_BLEND ) || (copymode == WRITEIMAGELINEMODE_COPY ) || (copymode == WRITEIMAGELINEMODE_ADJUST_ALPHA ))
    {
        return ERR_DAVINCI_OK;
    }
    else
    {
        return ERR_DAVINCI_NOT_SUPPORTED;
    }
}

BOOLEAN genutil_isOperationSupported(int32_t operation)
{
    return ((operation == WRITEIMAGELINEMODE_TRANSP_BLEND ) || (operation == WRITEIMAGELINEMODE_COPY ) || (operation == WRITEIMAGELINEMODE_ADJUST_ALPHA )
		|| (operation == WRITEIMAGELINEMODE_COPY_MULTIPLES));
}

BOOLEAN genutil_isScalingSupported(int32_t operation)
{
    return ((operation == WRITEIMAGELINEMODE_TRANSP_BLEND ) || (operation == WRITEIMAGELINEMODE_COPY ) || (operation == WRITEIMAGELINEMODE_ADJUST_ALPHA ));
}

void setDavinciAnisotropicFilteringStatus(uint8_t enable)
{
    anisotropicFilteringRequiredstatus = enable;
}
uint8_t getDavinciAnisotropicFilteringStatus()
{
    return(anisotropicFilteringRequiredstatus);
}
#endif
/* ***********************************************************************************************************************************
*  Function Name : GenUtil_GetCanvasStride
*  Description      : Gives offset for pointing rows
 *  Parameters      : Canvas
 *  Returns           : Offset
 *********************************************************************************************************************************** */
uint32_t GenUtil_GetCanvasStride(DavinciCanvas *canvas)
{
    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        return (canvas->driverData->width);
    }
    else
    {
        return (((CDISurface *)(canvas->driverData->implementationData))->pixWidth);
    }
}

void setSDOutputArea(uint16_t  x, uint16_t y, uint16_t width, uint16_t height)
{
    f_sdOutputArea.x = x;
    f_sdOutputArea.y = y;
    f_sdOutputArea.width = width;
    f_sdOutputArea.height = height;
}

void getSDOutputArea(DavinciRect *sdOutputRect)
{
    sdOutputRect->x      = f_sdOutputArea.x;
    sdOutputRect->y      = f_sdOutputArea.y;
    sdOutputRect->width  = f_sdOutputArea.width;
    sdOutputRect->height = f_sdOutputArea.height;
}

void setSDOutputAreaChanged(BOOLEAN enable)
{
    f_isSDOutputAreaChanged = enable;
}

BOOLEAN getSDOutputAreaChanged(void)
{
    return f_isSDOutputAreaChanged;
}

void setAppliedHDSafeArea(uint16_t  x, uint16_t y, uint16_t width, uint16_t height)
{
    f_hdSafeAreaApplied.x = x;
    f_hdSafeAreaApplied.y = y;
    f_hdSafeAreaApplied.width = width;
    f_hdSafeAreaApplied.height = height;
    setHDSafeAreaChanged(TRUE);
}
void getAppliedHDSafeArea(DavinciRect *hdSafeArea)
{
    if(hdSafeArea != NULL)
    {
        hdSafeArea->x = f_hdSafeAreaApplied.x;
        hdSafeArea->y = f_hdSafeAreaApplied.y;
        hdSafeArea->width = f_hdSafeAreaApplied.width;
        hdSafeArea->height = f_hdSafeAreaApplied.height;
    }
}
void setHDSafeAreaChanged(BOOLEAN enable)
{
    f_isHDSafeAreaChanged = enable;
}

BOOLEAN isHDSafeAreaChanged(void)
{
    return f_isHDSafeAreaChanged;
}
int32_t setHDSafeArea(uint16_t hdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DAL, " setHDSafeArea hdSafeAreaPercentage %d", hdSafeAreaPercentage));
#ifdef CDI_IMPLEMENTATION
    if(cdiblender_isHDBlenderAvailable() == FALSE)
    {
        DBG((CVR_WRN, MOD_DAL, " setHDSafeArea HDBlender not Available, hdSafeAreaPercentage %d", hdSafeAreaPercentage));
        return ERR_DAVINCI_NOT_SUPPORTED;
    }
#endif /*CDI_IMPLEMENTATION*/
    if(hdSafeAreaPercentage >= PRIMARY_BUFFER_SAFE_AREA_PERCENTAGE_LIMIT &&
        hdSafeAreaPercentage <= PRIMARY_BUFFER_SAFE_AREA_100_PERCENT)/*if hdSafeAreaPercentage is 100%, then it means no scaling*/
    {
        uint16_t outputWidth = 0, outputHeight = 0;
        DavinciRect hdSafeArea = {0, 0, 0, 0};
        outputWidth = osdresolution_getOutputScreenWidth();
        outputHeight = osdresolution_getOutputScreenHeight();
        hdSafeArea.width = outputWidth * hdSafeAreaPercentage / 100;
        hdSafeArea.height = outputHeight * hdSafeAreaPercentage / 100;
        hdSafeArea.width = GenUtil_getLowerMultiple(hdSafeArea.width, ADJUST_PIXEL_MULTIPLE);
        hdSafeArea.height = GenUtil_getLowerMultiple(hdSafeArea.height, ADJUST_PIXEL_MULTIPLE);
        hdSafeArea.x = ( outputWidth - hdSafeArea.width ) / 2;
        hdSafeArea.y = ( outputHeight - hdSafeArea.height) / 2;
        if((hdSafeArea.width == 0) ||
                (hdSafeArea.height == 0) ||
                ((hdSafeArea.x < 0) || (hdSafeArea.y < 0) || ( hdSafeArea.x + hdSafeArea.width) > osdresolution_getOutputScreenWidth()) || (( hdSafeArea.y + hdSafeArea.height) > osdresolution_getOutputScreenHeight()))
        {/*Cropping is not supported*/
            DBG((CVR_ERR, MOD_DAL,"setHDSafeArea INVALID PARAMS [X Y W H] [%d %d %d %d]", hdSafeArea.x, hdSafeArea.y, hdSafeArea.width, hdSafeArea.height));
            status = ERR_DAVINCI_BADPARAM;
        }
        else
        {
            f_hdSafeAreaPercentage = hdSafeAreaPercentage;
            setAppliedHDSafeArea(hdSafeArea.x, hdSafeArea.y, hdSafeArea.width, hdSafeArea.height);/*store it, to calculate actual hd output area in refresh task*/
            surface_setOnscreenDirtyStatus(TRUE);/* Trigger OSD composition in Refresh task to apply this change*/
        }
    }
    else
    {
        DBG((CVR_FTL, MOD_DAL," setHDSafeArea(): INVALID PARAMS hdSafeAreaPercentage %d", hdSafeAreaPercentage));
        status = ERR_DAVINCI_BADPARAM;
    }
    return status;
}
int32_t setSDSafeArea(uint16_t sdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DAL, " setSDSafeArea sdSafeAreaPercentage %d", sdSafeAreaPercentage));
#ifdef CDI_IMPLEMENTATION
    if(cdiblender_isSDBlenderAvailable() == FALSE)
    {
        DBG((CVR_WRN, MOD_DAL, " setSDSafeArea SDBlender not Available,  sdSafeAreaPercentage %d", sdSafeAreaPercentage));
        return ERR_DAVINCI_NOT_SUPPORTED;
    }
#endif /*CDI_IMPLEMENTATION*/
    if(sdSafeAreaPercentage >= PRIMARY_BUFFER_SAFE_AREA_PERCENTAGE_LIMIT &&
        sdSafeAreaPercentage <= PRIMARY_BUFFER_SAFE_AREA_100_PERCENT)/*if sdSafeAreaPercentage is 100%, then it means no scaling*/
    {
        uint16_t outputWidth = 0, outputHeight = 0;
        DavinciRect sdSafeArea = {0, 0, 0, 0};
        outputWidth = VIDEO_HORIZONTAL_RESOLUTION_720;
        outputHeight = GenUtil_getSDHeight();
        sdSafeArea.width = outputWidth * sdSafeAreaPercentage / 100;
        sdSafeArea.height = outputHeight * sdSafeAreaPercentage / 100;
        sdSafeArea.width = GenUtil_getLowerMultiple(sdSafeArea.width, ADJUST_PIXEL_MULTIPLE);
        sdSafeArea.height = GenUtil_getLowerMultiple(sdSafeArea.height, ADJUST_PIXEL_MULTIPLE);
        sdSafeArea.x = ( outputWidth - sdSafeArea.width ) / 2;
        sdSafeArea.y = ( outputHeight - sdSafeArea.height) / 2;
        if((sdSafeArea.width == 0) ||
                (sdSafeArea.height == 0) ||
                ((sdSafeArea.x < 0) || (sdSafeArea.y < 0) || ( sdSafeArea.x + sdSafeArea.width) > VIDEO_HORIZONTAL_RESOLUTION_720) || (( sdSafeArea.y + sdSafeArea.height) > GenUtil_getSDHeight()))
        {/*Cropping is not supported*/
            DBG((CVR_ERR, MOD_DAL,"setsdSafeArea INVALID PARAMS [X Y W H] [%d %d %d %d]", sdSafeArea.x, sdSafeArea.y, sdSafeArea.width, sdSafeArea.height));
            status = ERR_DAVINCI_BADPARAM;
        }
        else
        {
            f_sdSafeAreaPercentage = sdSafeAreaPercentage;
            setSDOutputArea(sdSafeArea.x, sdSafeArea.y, sdSafeArea.width, sdSafeArea.height);/*store it, to calculate actual hd output area in refresh task*/
            setSDOutputAreaChanged(TRUE);
            surface_setOnscreenDirtyStatus(TRUE);/* Trigger OSD composition in Refresh task to apply this change*/
        }
    }
    else
    {
        DBG((CVR_FTL, MOD_DAL," setsdSafeArea(): INVALID PARAMS sdSafeAreaPercentage %d", sdSafeAreaPercentage));
        status = ERR_DAVINCI_BADPARAM;
    }
    return status;
}
int32_t resetHDSafeArea(void)
{
    DBG((CVR_API, MOD_DAL, " resetHDSafeArea hdSafeAreaPercentage %d", PRIMARY_BUFFER_SAFE_AREA_100_PERCENT));
    return setHDSafeArea(PRIMARY_BUFFER_SAFE_AREA_100_PERCENT);
}

int32_t updateHDSafeArea(void)
{
    DBG((CVR_API, MOD_DAL, " updateHDSafeArea hdSafeAreaPercentage %d", f_hdSafeAreaPercentage));
    return setHDSafeArea(f_hdSafeAreaPercentage);
}

uint16_t getHDSafeAreaPercentage(void)
{
    return f_hdSafeAreaPercentage;
}

uint16_t getSDSafeAreaPercentage(void)
{
    return f_sdSafeAreaPercentage;
}

