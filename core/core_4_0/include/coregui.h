/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :      Phase One API
*  Task/Module Name    :      GUI
*  File Name           :
*  Author              :      Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   umeshns  $$Date:   Oct 19 2005 15:47:04  $
*
******************************************************************************/

#ifndef COREGUI_HEADER
#define COREGUI_HEADER

/* This File contains the public interface to the GUI */

/* screen size */
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH    (720)
#endif

#define SCREEN_HEIGHT   576

#define MAX_NUM_GRAPHIC_OBJECTS  (6)


/* Call this once to configure the GUI code */
STATUS InitGUI(void);

/* in gui\code\textdraw.c */
STATUS GuiDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const TEXTFORMAT *format);

/* in gui\code\draw.c */
STATUS GuiDrawRow(TAG area, USHORT x, USHORT y, UBYTE *l_buf, USHORT width);

STATUS DrawMultiRow(TAG hw_area, USHORT x, USHORT y_base, USHORT width, USHORT height, UBYTE *l_buf);

/* Used in the initialisation of the GUI but called from Service Monitor */
void InitialiseOSDLanguage(void);

/* Colour Conversion Functions */
STATUS Rgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv);
STATUS Yuv2Rgb(const OSDYUVCOLOUR *yuv, OSDRGBCOLOUR *rgb);
UBYTE NearestColourRgb(OSDRGBCOLOUR *rgb, OSDRGBCOLOUR *rgb_palette, USHORT cols, USHORT exclude);
UBYTE NearestColourYuv(OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv_palette, USHORT cols, USHORT exclude);

/* Buffer Filling Functions */
void PixelsToBuffer(USHORT x_start, USHORT width, UBYTE colour, BPP bpp, UBYTE *p_line_buf);

/* Line buffer and semaphore access routines to be used arround HDIDrawOSDRow */
extern UBYTE line_buf[];
extern void AccessLineBuf(void);
extern void ReleaseLineBuf(void);

/* in gui\code\textdraw.c : Rendering text to a BITMAP image */
STATUS TextRender(const UBYTE *text, const FONT_FORMAT *ff, USHORT maxWidth, BITMAP *text_bitmap);
STATUS TextRenderWithSuffix(const UBYTE *text, const FONT_FORMAT *ff, USHORT maxWidth, BITMAP *text_bitmap, const UBYTE *suffix);

/* CQ18945 - Need to provide a way for Iengine to release bitmap rendered by TextRender */
void ReleaseTextBitmap(void *bitmap_data);

/* Graphic object routines for use in sending subtitles and fingerprints to EPG OSD */
STATUS GuiClearGraphicObjectPool(void);
STATUS GuiCreateGraphicObject(const OSDAREA *osdarea, TAG *go_tag, 
                           USHORT num_colours, GRAPHIC_OBJ_TYPE go_type);
STATUS GuiClearGraphicObject(TAG go_tag, UBYTE bg_colour);
STATUS GuiDisplayGraphicObject(TAG go_tag);
STATUS GuiDrawGraphicObjectRow(TAG go_tag, USHORT x, USHORT y, UBYTE *indata, USHORT width);
STATUS GuiDrawGraphicObjectBlock(TAG go_tag, USHORT x, USHORT y, const BITMAP *bm);
STATUS GuiRemoveGraphicObject(TAG go_tag);
STATUS GuiGetGraphicObjectBPP(TAG go_tag, BPP *bits_per_pixel);
STATUS GuiResetCompositeGraphicObject(void);
STATUS GuiPopulateCompositeGraphicObject(TAG area_tag, USHORT tag_index);
STATUS GuiDisplayCompositeGraphicObject(void);
STATUS GuiCreateGraphicObjectEx ( const GraphicObjectV2 *graphicObject, TAG *goTag);
STATUS GuiIsNativeRenderSupported (void);
STATUS GuiClearGraphicObjectTrueColor(TAG go_tag, ULONG colourInARGB);
STATUS GuiReadDimensionFromImageData( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height);
STATUS GuiDrawGraphicObjectImage(TAG go_tag, USHORT x, USHORT y, UBYTE *imageData, ULONG imageDataLength);

#endif

