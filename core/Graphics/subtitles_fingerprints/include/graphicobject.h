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
 * File Name       :       graphicObject.h
 * Author          :       Sanjeev
 * Creation Date   :       08/10/2010
 *
 * Description     :       This file includes all function prototypes of 
 *                         subtitle feature
 *
 ************************************************************************** */
#ifndef GRAPHIC_OBJECT_H_INCLUDED
#define GRAPHIC_OBJECT_H_INCLUDED

/*Includes*/


/* Defines */
#define FOUR_COLORS (4) 
#define SIXTEEN_COLORS (16)
#define TWO_FIVE_SIX_COLOURS (256)
#define MAX_GRAPHIC_OBJECTS_ALLOWED (8)
#define FREE_SLOT_IDENTIFIER (0)
#define INVALID_GRAPHIC_OBJECT 0xFF
#define INVALID_GO_TAG          (0)

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
typedef enum tag_GRAPHIC_OBJECT_RENDER_MODE
{
    GRAPHIC_OBJECT_RENDER_MODE_MANUAL=1, /* Subtitles are owened by Application */
    GRAPHIC_OBJECT_RENDER_MODE_AUTO, /* Subtitles are owened by Graphics */
} GRAPHIC_OBJECT_RENDER_MODE;

typedef enum tag_GRAPHIC_OBJECT_STATE
{
    GRAPHIC_OBJECT_MANUAL_DISPLAYED = 1,/* Subtitles are owened by Application */
    GRAPHIC_OBJECT_AUTO_DISPLAYED, /* Subtitles are owened by Graphics */
    GRAPHIC_OBJECT_CREATED, /* Subtitles are owened by None */
    GRAPHIC_OBJECT_DESTROYED,
    GRAPHIC_OBJECT_HIDDEN
} GRAPHIC_OBJECT_STATE;

typedef enum tag_GRAPHIC_OBJECT_OWENER
{
    GRAPHIC_OBJECT_OWENER_APP=1,
    GRAPHIC_OBJECT_OWENER_GRAPHICS
}GRAPHIC_OBJECT_OWENER;    

typedef struct graphic_object
{ 
   GRAPHIC_OBJ_TYPE type; /* subtitle or FP object */
   ObjectData data; /* object details provided by client */
   GRAPHIC_OBJ_PROPS properties; /* colour depth, num colours, num bitmaps */

#ifdef ENABLE_LP64_SUPPORT
   uintptr_t graphicObjectTag; /* Object Tag */
   uintptr_t canvas; /* Canvas on which subtitle or FP is rendered */
#else
   uint32_t graphicObjectTag; /* Object Tag */
   uint32_t canvas; /* Canvas on which subtitle or FP is rendered */
#endif /* ENABLE_LP64_SUPPORT */
   BOOLEAN objectOccupied; /* slot occupied by Graphic object */
   GRAPHIC_OBJECT_OWENER owner;
   GRAPHIC_OBJECT_STATE state;
   int8_t zOrder;
   void *planeID; 
}GraphicObject;

/* Global variables */
extern GraphicObject graphicObjectList[MAX_GRAPHIC_OBJECTS_ALLOWED];
#ifdef ENABLE_LP64_SUPPORT
extern uintptr_t tagCounter;
#else
extern uint32_t tagCounter;
#endif /* ENABLE_LP64_SUPPORT */
extern GRAPHIC_OBJECT_RENDER_MODE graphicObjectRenderMode;
extern OS_EVENT *graphicObjectLock; 
extern BOOLEAN graphicObjectShow;

/* Function prototype for Graphic object factory */
int32_t createSubtitleGraphicObject(SubtitleObject *subtitleObjectData, TAG *goTag);
int32_t destroyGraphicObject(TAG goTag);
int32_t destroyAllGraphicObject(void);
int32_t getGraphicObjectData(TAG goTag,GRAPHIC_OBJ_DATA *goData);
int32_t getSubtitleGraphicObjectBPP(TAG goTag, BPP *bitsPerPixel);
GraphicObject* getGraphicObject(TAG goTag);
int32_t arrangeSubtitleObjectInZOrder(TAG goTag, int8_t zOrder);
int32_t alignSubtitleToVideoWindow(void);

/* Function prototype for Graphic object renderer */
int32_t decodeBitmapRowOnSubtitleGraphicObject(TAG goTag, USHORT x, USHORT y, UBYTE *bitmapData, USHORT width);
int32_t decodeImageSubtitleGraphicObject(TAG goTag,USHORT x,USHORT y,UBYTE *imageData,ULONG imageDatalength);
int32_t drawTextOnSubtitleGraphicObject(TAG goTag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT_TRUECOLOUR *fontFormat);
int32_t readDimensionFromImageHeader( UBYTE* imageData, ULONG imageDataSize, USHORT *width, USHORT *height);

/* Function prototype for Graphic object display proxy */
int32_t displaySubtitleGraphicObject(TAG goTag);
int32_t fillSubtitleGraphicObject(TAG goTag, uint32_t colour);
int32_t clearAndDestroySubtitleGraphicObject(GraphicObject *graphicObject);
void clearAllGraphicObjects(void);


/* Function prototype for Graphic Object Plane System */
int32_t GOPS_RenderGraphicObject(GraphicObject *graphicObject);
void GOPS_ClearGraphicObject(GraphicObject *graphicObject);
void acquireRefreshLockIfRequired(GraphicObject *graphicObject);
void releaseRefreshLockIfAcquired(GraphicObject *graphicObject);
int32_t GOPS_MoveBlockWithInObjectAndFillColor(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, int16_t dx, int16_t dy, uint32_t color);
int32_t GOPS_FillRectInGraphicObject(TAG goTag, int16_t sx, int16_t sy, uint16_t sw, uint16_t sh, uint32_t color);
int32_t GOPS_HideSutitleObject(TAG goTag);
int32_t GOPS_RePositionGraphicObject(TAG goTag, uint16_t dx, uint16_t dy);
/* prototypes from subtitle_fingerprint interface */
void daVinciGraphicObjectLock(void);
void daVinciGraphicObjectUnLock(void);

#endif
