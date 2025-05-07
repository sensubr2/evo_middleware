/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       graphic_object_renderer.c
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 * Description     :       It is responsible for decding bitmap/text subtitles 
 *                          on Graphic objects
 *
 ************************************************************************** */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "ucos.h"
#include "graphicobject.h"
#include "legacygraphics.h"
#include "api_dvci.h"

static UBYTE *getColourTable(USHORT noOfColors, const OSDYUVCOLOUR *palette, uint32_t *trueColor, UBYTE *clut);
static BPP getBitsPerPixel(USHORT noOfColors);

/* Rendering functons */
int32_t decodeBitmapRowOnSubtitleGraphicObject(TAG goTag,USHORT x,USHORT y,UBYTE *bitmapData,USHORT width)
{
    GraphicObject *graphicObject = NULL;  
    BPP bitsPerpixel = 0;
    UBYTE *colourTable = NULL;
    int32_t errorCode = ERR_DAVINCI_BADPARAM;    
    UBYTE clut[TWO_FIVE_SIX_COLOURS] = {0}; 
    uint32_t trueColor[TWO_FIVE_SIX_COLOURS] = {0};

    DBG((CVR_FRQ, MOD_STT,  "decodeBitmapRowOnSubtitleGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag); 
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  "decodeBitmapRowOnSubtitleGraphicObject Exit_1 errorCode = %x\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM ;
    }
    DBG((CVR_FRQ, MOD_STT,  "decode :: graphicObject =%x canvas =%x \n",graphicObject ,graphicObject->canvas));    
    bitsPerpixel = getBitsPerPixel(graphicObject->data.st.num_colours);
    /* Can be optimized by storing color table at the cost of memory per object */
    colourTable = getColourTable(graphicObject->data.st.num_colours, graphicObject->data.st.palette, trueColor, clut);
    errorCode = LGDrawRowOnCanvas((hDavinciCanvas)graphicObject->canvas, x, y, width, bitmapData, bitsPerpixel, colourTable);
    DBG((CVR_FRQ, MOD_STT,  "decodeBitmapRowOnSubtitleGraphicObject Exit_2 errorCode = %x\n",errorCode));    
    return errorCode;
}
/* Rendering functon for image */
/*
* funcname: decodeImageSubtitleGraphicObject
* description: This function decodes given compressed image(PNG/JPEG/..) to a temporary
*               canvas and cpoies to the dest canvas assosiated to "goTag".
*
* Reason - Why temporary canvas is required?
* It is complex, be patient.
* In subtitles, the parameters cleint would provide are
*           1. input data - subtitle data, in this case it is PNG image, which will have a defined width and height as in it's image header
*           2. Display area - area(point + dimension) the client intented to show this subtitle w.r.t to the resolution he has created it.
*                               Width and height mentioned in this "display area" not neccessarily equal to the actual input image dimension(as in point1).
*
* While creating Graphics object, we can either create it with dispay area or with actual input PNG area.
* At present, this subtitle frame work takes diplay area and updates the output display area with respect to the current EPG resolution.
* That's why while preparing image subtitle, a temp buffer is used to decode the image data and copy it into input dispaly area, 
* so that the refresh task will take care of resizing it properly to output dispay area.
*
* If a graphics object is created with actual PNG image dimension, there is a good change requied to display it.
* why?
* Because,
*   1. need to introduce a filed to identify whether it is image sub or not, just to create GO with actual PNG image instead of display area.
        and accordingly update output display area.
*   2. decode the PNG data onto the GO(new interface requied from Graphics).
*/
int32_t decodeImageSubtitleGraphicObject(TAG goTag,USHORT x,USHORT y,UBYTE *imageData,ULONG imageDatalength)
{
    GraphicObject *graphicObject = NULL;
    hDavinciCanvas imageCanvas = NULL;
    int32_t errorCode = ERR_DAVINCI_OK;
    int32_t srcWdith = 0, srcHeight = 0, dstWidth = 0, dstHeight = 0;

    DBG((CVR_FRQ, MOD_STT,  "decodeImageSubtitleGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag);
    if ( graphicObject == NULL )
    {
        DBG((CVR_ERR, MOD_STT,  "decodeImageSubtitleGraphicObject Exit_1 errorCode = %x[ERR_DAVINCI_BADPARAM]\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM ;
    }
    DBG((CVR_FRQ, MOD_STT,  "decode :: graphicObject =%x canvas =%x \n",graphicObject ,graphicObject->canvas));
    daVinci3_GetRealCanvasDimensions(LGClientID, (hDavinciCanvas)graphicObject->canvas, &dstWidth, &dstHeight);
    errorCode = daVinci3_CreateCanvasFromImageData(LGClientID ,"DYNAMIC_MEMORY",imageData, (int32_t)imageDatalength, &imageCanvas);
    if(errorCode == ERR_DAVINCI_OK)
    {
        daVinci3_GetRealCanvasDimensions(LGClientID, imageCanvas, &srcWdith, &srcHeight);
        DBG((CVR_FRQ, MOD_STT,"\ndecodeImageSubtitleGraphicObject(): goTag %X srcWdith %d, srcHeight %d\n", goTag, srcWdith, srcHeight));
        daVinci3_Blit(LGClientID, (hDavinciCanvas)graphicObject->canvas, 0, 0, dstWidth, dstHeight,
                        imageCanvas, 0, 0, srcWdith, srcHeight, 0, BLITMODE_NO_TRANSPARENT);
        daVinci3_DestroyCanvas(LGClientID, &imageCanvas);
    }
    else
    {
        DBG((CVR_ERR, MOD_STT,  "decodeImageSubtitleGraphicObject  decode failed!!! errorCode = %x\n",errorCode));
    }
    DBG((CVR_FRQ, MOD_STT,  "decodeImageSubtitleGraphicObject Exit_2 errorCode = %x\n",errorCode));
    return errorCode;
}
static BPP getBitsPerPixel ( USHORT noOfColors )
{
    BPP bitsPerpixel = BPP8;
    DBG((CVR_FRQ, MOD_STT,  " getBitsPerPixel Enter \n"));
    switch (noOfColors)
    {
        case FOUR_COLORS:
        bitsPerpixel = BPP2;
        break;
        case SIXTEEN_COLORS:
        bitsPerpixel = BPP4;
        break;
        case TWO_FIVE_SIX_COLOURS:
        bitsPerpixel = BPP8;
        break;
        default:
        bitsPerpixel = BPP8;
        break;
    }
    DBG((CVR_FRQ, MOD_STT,  "getBitsPerPixel Exit bitsPerpixel = %x \n",bitsPerpixel));
    return bitsPerpixel;
}

static UBYTE *getColourTable(USHORT noOfColors , const OSDYUVCOLOUR *palette , uint32_t *trueColor , UBYTE *clut)
{
    USHORT colourCount = 0 ;
    uint32_t argb=0, paletteIndex=0 ;
    UBYTE *colourTable = NULL;
    COLOUR_DEPTH colourDepth ;
    OSDRGBCOLOUR rgba= {0,0,0,0};

    DBG((CVR_FRQ, MOD_STT,  " getColourTable Enter \n"));
    APIDavinci_GetColourDepth(&colourDepth);
    for(colourCount=0; colourCount<noOfColors; colourCount++)
    {
        if (palette[colourCount].transp == 0)
        {  
            argb = 0x00000000;
        }
        else
        {
            APIYuv2Rgb(&palette[colourCount], &rgba);
            argb = ((palette[colourCount].transp)<<24) | ((rgba.r)<<16) | ((rgba.g)<<8) | (rgba.b);
        }         
        if ((colourDepth == SIXTEEN_BIT_COLOURS) || (colourDepth == THIRTYTWO_BIT_COLOURS))
        {
                /* Platform supports TRUE Color , hence do not refer to System/Custom pallet */
                trueColor[colourCount] = argb; 
        }
        else
        {
            daVinci3_GetGlobalPaletteIndexForColor(LGClientID, argb, &paletteIndex);
            clut[colourCount] = (UBYTE)paletteIndex;
        }
    }
    if ((colourDepth == SIXTEEN_BIT_COLOURS) || (colourDepth == THIRTYTWO_BIT_COLOURS))
    {
        colourTable = (UBYTE*)trueColor;
    }                
    else 
    {
        colourTable = clut;
    }   
    DBG((CVR_FRQ, MOD_STT,  "getColourTable Exit colourTable = %x \n",colourTable));
    return colourTable;
}

int32_t drawTextOnSubtitleGraphicObject(TAG goTag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *fontFormat)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM; 
    GraphicObject *graphicObject = NULL;
    int32_t canvasWidth = 0;
    int32_t canvasHeight = 0;
    DBG((CVR_FRQ, MOD_STT,  "drawTextOnSubtitleGraphicObject Enter \n"));
    graphicObject = getGraphicObject(goTag);

    if ((graphicObject == NULL) || (width == 0) || (height == 0) || (string == NULL ) || string[0] == 0 )
    {
        DBG((CVR_ERR, MOD_STT,  "drawTextOnSubtitleGraphicObject Exit_1 errorCode = %x\n",ERR_DAVINCI_BADPARAM));
        return ERR_DAVINCI_BADPARAM;
    }
    daVinci3_GetRealCanvasDimensions(LGClientID, (hDavinciCanvas)graphicObject->canvas, &canvasWidth, &canvasHeight);            
    if(((x + width) > canvasWidth) || ((y + height) > canvasHeight))
    {
        DBG((CVR_ERR, MOD_STT,  "drawTextOnSubtitleGraphicObject Exit_2 errorCode = %x\n",ERR_DAVINCI_BADPARAM ));
        return ERR_DAVINCI_BADPARAM;
    }
    if(fontFormat->line_spacing)
    {
        /* TODO: fontFormatProperties are not applied in this flow. Do it if requird. */
        errorCode = drawMultiTextFontTrueColour((hDavinciCanvas)graphicObject->canvas, x, y, height, width, fontFormat, (USHORT)0, (USHORT)0, (USHORT)0, (USHORT)0, string);
    }
    else
    {
        LGDavinciFont *lgFont = NULL;
        FontFormatProperties currentfontFormatProperties = {0} , applyfontFormatProperties = {0};
        lgFont = LGFindFont(fontFormat->core_font, fontFormat->point_size);
        if(lgFont == NULL)
        {
            DBG((CVR_ERR, MOD_STT,  "drawTextOnSubtitleGraphicObject Exit_3 errorCode = %x\n", ERR_DAVINCI_BADPARAM));
            return  ERR_DAVINCI_BADPARAM;
        }
        DBG((CVR_ERR, MOD_STT,  "drawTextOnSubtitleGraphicObject lgFont = %p\n", (uint32_t*)lgFont));
        daVinci3_GetFontFormatProperties( LGClientID, lgFont->font, &currentfontFormatProperties );
        daVinci3_ModifyFontStyle(LGClientID, lgFont->font, fontFormat->font_style,
                                    FONTSTYLE_BOLD | FONTSTYLE_ITALIC | FONTSTYLE_UNDERLINE | FONTSTYLE_STRIKE | FONTSTYLE_BORDERED,
                                    fontFormat->point_size);
        applyfontFormatProperties.style = fontFormat->font_style;
        applyfontFormatProperties.pointSize = fontFormat->point_size;
        applyfontFormatProperties.edgeEffect = fontFormat->edgeEffect;
        daVinci3_ApplyFontStyle(LGClientID, lgFont->font, &applyfontFormatProperties);

        errorCode = drawTextFontSingleLineTrueColour((hDavinciCanvas)graphicObject->canvas, x, y, width, height, string, fontFormat);
        daVinci3_ApplyFontStyle(LGClientID, lgFont->font, &currentfontFormatProperties);

    }

    DBG((CVR_FRQ, MOD_STT,  "drawTextOnSubtitleGraphicObject Exit_4 errorCode = %x \n", errorCode));
    return errorCode;
}
int32_t readDimensionFromImageHeader( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height)
{
    int32_t errorCode;
    int32_t w = 0, h = 0;

    errorCode = daVinci3_GetImageSize(LGClientID, imageData, (int32_t)imageDataSize, &w, &h);
    if(errorCode)
    {
        DBG((CVR_ERR, MOD_STT,  "readDimensionFromImageHeader(): failed!!! status = %X\n", errorCode));
    }
    else
    {
        *width = (USHORT)w;
        *height = (USHORT)h;
    }
    DBG((CVR_FRQ, MOD_STT,  "readDimensionFromImageHeader() width = %d, height = %d, errorCode = %X\n", *width, *height, errorCode));
    return errorCode;
}

