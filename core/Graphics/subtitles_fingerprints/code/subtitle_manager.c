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
 * File Name       :       subtitle_magaer.c
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 * Description     :       This file exposes the entire subtitle functionality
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
#include "subtitleManager.h"

 /* Function interacting with Graphic object Factory */
 int32_t Subtitle_CreateObject(SubtitleObject *subtitleObject, TAG *goTag)
 {
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_CreateObject Enter \n"));
     if ((subtitleObject != NULL) && (goTag != NULL))
     {
         /* Graphic object lock for single entry */
         daVinciGraphicObjectLock();
         errorCode = createSubtitleGraphicObject(subtitleObject, goTag);
         DBG((CVR_API, MOD_STT, "goTag %X, x=%d y=%d w=%d h=%d dw=%d dh=%d\n", *goTag, subtitleObject->x , subtitleObject->y,subtitleObject->width, subtitleObject->height,subtitleObject->display_width, subtitleObject->display_height));
         daVinciGraphicObjectUnLock();
         DBG((CVR_API, MOD_STT, " Subtitle_CreateObject Exit errorCode = %x \n", errorCode ));
    }
     return errorCode;
 }
 int32_t Subtitle_DestroyObject(TAG goTag)
 {
     int32_t errorCode = ERR_DAVINCI_OK;
     DBG((CVR_API, MOD_STT, "Subtitle_DestroyObject Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = destroyGraphicObject(goTag);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DestroyObject Exit \n"));
     return errorCode;
 }
 int32_t Subtitle_DestroyAllObjects (void)
 {
     int32_t errorCode = ERR_DAVINCI_OK;
     DBG((CVR_API, MOD_STT, "Subtitle_DestroyAllObjects Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = destroyAllGraphicObject();
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DestroyAllObjects Exit \n"));
     return ERR_DAVINCI_OK;
 }

 /* Function interacting for decoding subtitles */
 int32_t Subtitle_DecodeBitmapRow(TAG goTag, USHORT x, USHORT y, UBYTE *bitmapData, USHORT width)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_DecodeBitmapRow Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = decodeBitmapRowOnSubtitleGraphicObject(goTag,x,y,bitmapData,width);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DecodeBitmapRow Exit errorCode =%x \n",errorCode));
     return errorCode;
 }

 int32_t Subtitle_DecodeImage(TAG goTag, USHORT x, USHORT y, UBYTE *imageData, ULONG imageDatalength)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_DecodeImage Enter \n"));
     daVinciGraphicObjectLock();
    errorCode = decodeImageSubtitleGraphicObject(goTag,x,y,imageData,imageDatalength);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DecodeImage Exit errorCode =%x \n",errorCode));
     errorCode = ERR_DAVINCI_OK;
     return errorCode;
 }
 int32_t Subtitle_ReadDimensionFromImageHeader( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height)
 {
    int32_t errorCode = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_STT, "Subtitle_ReadDimensionFromImageHeaderEnter \n"));
    daVinciGraphicObjectLock();
    errorCode = readDimensionFromImageHeader( imageData, imageDataSize, width, height);
    daVinciGraphicObjectUnLock();
    DBG((CVR_API, MOD_STT, "Subtitle_ReadDimensionFromImageHeaderExit errorCode =%x \n",errorCode));
    return errorCode;
 }
 int32_t Subtitle_DrawText(TAG goTag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *fontFormat)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_DrawText Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = drawTextOnSubtitleGraphicObject(goTag,x,y,width,height,string,fontFormat);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DrawText Exit errorCode =%x \n",errorCode));
     return errorCode;
 }
 int32_t Subtitle_DisplayObject(TAG goTag)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_DisplayObject Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = displaySubtitleGraphicObject(goTag) ;
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_DisplayObject Exit errorCode =%x \n",errorCode));
     return errorCode;
 }

 int32_t Subtitle_FillObject(TAG goTag, uint32_t colour)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_FillObject Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = fillSubtitleGraphicObject(goTag,colour);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_FillObject Exit errorCode = %x \n",errorCode));
     return errorCode;
 }

 int32_t Subtitle_GetObjectData(TAG goTag, GRAPHIC_OBJ_DATA *soData)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_GetObjectData Enter \n"));

     if (soData == NULL)
        return ERR_DAVINCI_BADPARAM;
        
     daVinciGraphicObjectLock();
     errorCode = getGraphicObjectData(goTag,soData);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_GetObjectData Exit errorCode = %x \n",errorCode));
     return errorCode;
 }

 int32_t Subtitle_GetObjectBPP(TAG goTag, BPP *bitsPerPixel)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_GetObjectBPP Enter \n"));
     daVinciGraphicObjectLock();
     errorCode = getSubtitleGraphicObjectBPP(goTag, bitsPerPixel);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_GetObjectBPP Exit errorCode = %x \n",errorCode));
     return errorCode;
 }

 int32_t Subtitle_RePositionGraphicObject(TAG goTag, uint16_t dx, uint16_t dy)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_RePositionGraphicObject: Enter, goTag %X\n", goTag));
     daVinciGraphicObjectLock();
     errorCode = GOPS_RePositionGraphicObject(goTag, dx, dy);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_RePositionGraphicObject: Exit goTag %X, errorCode = %x \n", goTag, errorCode));
     return errorCode;
 }

 int32_t Subtitle_MoveBlockWithInObjectAndFillColor(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy, uint32_t color)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_MoveBlockWithInObjectAndFillColor: Enter, goTag %X\n", goTag));
     daVinciGraphicObjectLock();
     errorCode = GOPS_MoveBlockWithInObjectAndFillColor(goTag, sx, sy, sw, sh, dx, dy, color);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_MoveBlockWithInObjectAndFillColor: Exit goTag %X, errorCode = %x \n", goTag, errorCode));
     return errorCode;
 }

 int32_t Subtitle_FillRectInObject(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, uint32_t color)
 {
     int32_t errorCode = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_STT, "Subtitle_FillRectInObject Enter, goTag %X, goTag %X\n", goTag));
     daVinciGraphicObjectLock();
     errorCode = GOPS_FillRectInGraphicObject(goTag, sx, sy, sw, sh, color);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_FillRectInObject Exit, goTag %X, errorCode = %x \n",goTag, errorCode));
     return errorCode;
 }

 int32_t Subtitle_GetStringWidth(FONT_FORMAT_TRUECOLOUR *fontFormat, uint8_t* string , uint16_t *width)
 {
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_GetStringWidth: Enter\n"));
     if((fontFormat == NULL) || (string == NULL) || (width == NULL))
     {
        return errorCode;
     }
     daVinciGraphicObjectLock();
     errorCode = APIGetStringWidth(fontFormat, string, width);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_GetStringWidth: Exit errorCode = %X \n", errorCode));
     return errorCode;
 }
 
 int32_t Subtitle_GetFontHeight(FONT_FORMAT_TRUECOLOUR *fontFormat, uint16_t *height)
 {
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_GetFontHeight: Enter \n"));
     if((fontFormat == NULL) || (height == NULL))
     {
        return errorCode;
     }
     daVinciGraphicObjectLock();
     errorCode = APIGetFontHeight(fontFormat->core_font, fontFormat->point_size, height);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_GetFontHeight: Exit errorCode = %X \n", errorCode));
     return errorCode;
 }

 int32_t Subtitle_HideObject(TAG goTag)
 {
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_HideObject Enter goTag %X\n",goTag));
     daVinciGraphicObjectLock();
     errorCode = GOPS_HideSutitleObject(goTag);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_HideObject Exit errorCode %X\n",errorCode));
     return errorCode;
 }


 int32_t Subtitle_SetZOrder(TAG goTag, int8_t zOrder)
 {
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_SetZOrder Enter: goTag %X, zOrder %d \n", goTag, zOrder));
     daVinciGraphicObjectLock();
     errorCode = arrangeSubtitleObjectInZOrder(goTag, zOrder);
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_SetZOrder Exit errorCode %X\n", errorCode));
     return errorCode;
 }

int32_t Subtitle_AlignToVideoWindow(void)
{
     int32_t errorCode = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_STT, "Subtitle_AlignToVideoWindow Enter: \n"));
     daVinciGraphicObjectLock();
     errorCode = alignSubtitleToVideoWindow();
     daVinciGraphicObjectUnLock();
     DBG((CVR_API, MOD_STT, "Subtitle_AlignToVideoWindow Exit errorCode = %x\n",errorCode));
     return errorCode;    
}

int32_t Subtitle_GetCurrentStatus()
{
    uint32_t retStatus = 0;

    /* sem lock & unlock are required since we are accessing it from a different task */
    daVinciGraphicObjectLock(); 
    retStatus = Subtitle_getCurrentDisplayState();
    daVinciGraphicObjectUnLock();
	
	DBG((CVR_ERR,MOD_FP,"Subtitle_GetCurrentStatus: Exit - retState = %d ",retStatus));

    return retStatus;
}

