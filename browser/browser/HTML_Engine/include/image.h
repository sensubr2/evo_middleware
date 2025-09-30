/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Image Handler header file
*  File Name           :  image.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.40  $$Author:   nishanthcv  $$Date:   Feb 01 2007 22:15:38  $
*
******************************************************************************/

#ifndef _IMAGE_H
#define _IMAGE_H

/* ST - filenames are always lower case */
#define SRC_IS_MPEG_FILE(filename)  (strstr((char *)filename, ".mpg"))

/* Added type JPEG  */
typedef enum {BM_UNKNOWN, BM_PNG, BM_GIF, BM_MPEGIFRAME, BM_JPEG} BITMAP_TYPE;

typedef struct image_tag_t
{
    TAG tagObj;
    UBYTE *szSrc; /* Dynamically allocated string */
    JSObject *jsobjImage;
    struct image_tag_t *next;
    struct image_tag_t *prev;
} IMAGE;

typedef struct tagNAMEDIMAGELIST
{
    FRAME *frame;
    TAG area;
	TAG img_obj;
    JSObject *jsobjImage;
    USHORT flags;
	USHORT x,y;
	USHORT width,height;
    USHORT border;
	UBYTE *szSrc;
    struct tagNAMEDIMAGELIST *next;
} NAMEDIMAGELIST;


extern BOOLEAN g_RenderingIFrameImage;
extern BOOLEAN g_bLoadingImage;

/* functions in IMAGE.C */
extern BOOLEAN Image_LoadingImage(FRAME *frame);
extern STATUS Image_HandleDecodeStatus(ULONG event, void *payload);
extern void Image_ClearFrame(FRAME *frame);
extern void Image_ClearAll(void);
extern void Image_ClearRequest(UBYTE *szSrc);
extern STATUS Image_TriggerImage(FRAME *frame, struct content_obj_t *content_obj);

extern STATUS Image_AddBitmap(FRAME *frame, UBYTE *src_name, UBYTE *lowres_src_name, UBYTE *alt_text, UBYTE *js_name,
                              USHORT width, USHORT height, USHORT border, IMAGE_ALIGN align, BOOLEAN form_item, JSObject *jsobjImage );

extern void Image_DisplayBitmap( FRAME *frame, struct content_obj_t *content_obj );
extern void Image_ClearSrc(FRAME *frame);
extern BITMAP_TYPE Image_GetBitmapType(struct content_obj_t *imgobj);
extern STATUS Image_DrawBitmap(TAG area, struct content_obj_t *imgobj, USHORT x, USHORT y, USHORT width, USHORT height, USHORT border);

extern STATUS Image_ChangeNamedImageObjectSrc(FRAME *frame, JSObject *jsobjImage, UBYTE *szNewSrc);
extern STATUS Image_CreateNewNamedImage(USHORT width, USHORT height, FRAME *frame, JSObject *jsobjImage, UBYTE *szNewSrc);
extern void Image_ClearNamedImage(FRAME *frame, JSObject *jsobjImage);
extern NAMEDIMAGELIST *GetNamedImageForJsObject(JSObject *obj);

#ifdef VIDEOPLANE_SUPPORTED
extern STATUS Image_AddVideoObject(USHORT width, USHORT height, USHORT border, IMAGE_ALIGN align);
#endif

#endif /* _IMAGE_H */

