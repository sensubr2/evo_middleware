/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       subtitleManager.h
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 *
 * Description     :       This file includes all function prototypes of
 *                         subtitle feature
 *
 ************************************************************************** */
#ifndef SUBTITLE_MANAGER_H_INCLUDED
#define SUBTITLE_MANAGER_H_INCLUDED

/* Function prototype of subtitle manager */
int32_t Subtitle_CreateObject(SubtitleObject *subtitleObject, TAG *soTag);
int32_t Subtitle_DestroyObject(TAG soTag);
int32_t Subtitle_DestroyAllObjects(void);
int32_t Subtitle_DecodeBitmapRow(TAG soTag, USHORT x, USHORT y, UBYTE *bitmapData, USHORT width);
int32_t Subtitle_DecodeImage(TAG go_tag, USHORT x, USHORT y, UBYTE *indata, ULONG len);
int32_t Subtitle_DrawText(TAG soTag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *fontFormat);
int32_t Subtitle_DisplayObject(TAG soTag);
int32_t Subtitle_FillObject(TAG soTag, uint32_t colour);
int32_t Subtitle_GetObjectData(TAG soTag, GRAPHIC_OBJ_DATA *soData);
int32_t Subtitle_GetObjectBPP(TAG soTag, BPP *bitsPerPixel);
int32_t Subtitle_MoveBlockWithInObjectAndFillColor(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy, uint32_t color);
int32_t Subtitle_FillRectInObject(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, uint32_t color);
int32_t Subtitle_GetStringWidth(FONT_FORMAT_TRUECOLOUR *fontFormat, uint8_t* string , uint16_t *width);
int32_t Subtitle_GetFontHeight(FONT_FORMAT_TRUECOLOUR *fontFormat, uint16_t *height);
int32_t Subtitle_HideObject(TAG goTag);
int32_t Subtitle_SetZOrder(TAG goTag, int8_t zOrder);
int32_t Subtitle_AlignToVideoWindow(void);
int32_t Subtitle_ReadDimensionFromImageHeader( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height);
int32_t Subtitle_RePositionGraphicObject(TAG goTag, uint16_t dx, uint16_t dy);
#endif

