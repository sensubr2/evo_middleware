/*****************************************************************************
*  Copyright (c) 2017 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  TTML - STB Decoding
*  File Name           :  ttml_sub_if.h
*  Author              :  Anjali
*  Originated          :  24/11/2017
*
*  Description         :  Header file for the Interfacing APIs of TTML Subtitle Player
*                      :
*
******************************************************************************/

#ifndef TTML_SUB_IF_INCLUDED
#define TTML_SUB_IF_INCLUDED

#include "apigui.h"
#include "stdbool.h"

typedef struct TTML_Page_tag
{
    USHORT originX;
    USHORT originY;
    USHORT regionWidth;
    USHORT regionHeight;

    bool isDefaultRegion;

    unsigned int FontColor;
    unsigned int BackgroundColor;
    unsigned char*  subtString;
    USHORT subtStringSize; /* Size of the UTF-8 ttml subtitle string */
    enum JFY textAlignment;
    USHORT StringXpos;
    USHORT RowStartYpos;
    USHORT StringWidth; /* Width of the ttml subtitle string/bitmap(of single style) on display screen */
    USHORT StringHeight; /* Height of the ttml subtitle string on display screen */

    bool isOutlined;
    uint32_t OutlineColor;
    UBYTE OutlineThickness;
    UBYTE OutlineBlurRadius;
    uint32_t fontSize;
} TTML_Page;

void TtmlPlayerStart ( void );
void TtmlPlayerStop ( void );
void TtmlCallbackFromPESTask(UBYTE*  aPes,ULONG data_len);
void TtmlPauseSubtitles(bool is_sub_paused);
void TtmlClearBuffer ( void );

STATUS CreateTtmlRegion(TTML_Page *pDisplayPage, TAG *out_area_tag, USHORT num_rows);
STATUS DrawTtmlRows(TAG area_tag, TTML_Page *pDisplayPage, USHORT row_no);
STATUS EraseTtmlDisplayPage(TAG area_tag);
STATUS RePositionTtmlDisplayRegion(TAG area_tag, USHORT x, USHORT y);
STATUS TtmlHandleAppExclusiveArea(OSD_WINDOW *app_exclusive_area);
STATUS GetSubStringWidth(unsigned char *UTF8SubString, USHORT UTF8SubStringLen, uint32_t fontSize, bool isOutlined, UBYTE OutlineThickness, USHORT* sub_string_width);
STATUS GetTTMLRowHeight(bool isOutlined, UBYTE OutlineThickness, uint32_t fontSize, USHORT *row_height);
STATUS DisplayTtmlImage(TAG *area_tag, uint8_t *imageData, uint32_t imageDataSize, uint32_t bg_colour);
STATUS ReadDimensionFromImageHeader(uint8_t *imageData, uint32_t imageDataLength, uint16_t *aWidth, uint16_t *aHeight);
#endif
