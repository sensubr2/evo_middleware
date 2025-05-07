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
 * File Name       :       shapecache.h
 * Author          :       Sindhura
 * Creation Date   :       23/12/2014
 *
 * Description     :       This file includes all function prototypes and structuresof 
 *                         shape cache implementation
 *
 ************************************************************************** */
#ifndef SHAPE_CACHE_H_INCLUDED
#define SHAPE_CACHE_H_INCLUDED

#define SCHIMA_SHAPE_CACHE_MAX_SIZE (256)
#define SCHIMA_SHAPE_CACHE_MAX_STRING_LENGTH (150)

 typedef struct tagShapeItem
 {
     uint16_t string[SCHIMA_SHAPE_CACHE_MAX_STRING_LENGTH]; /*input string*/
     int32_t itemLen; /*string length*/
     int32_t fontId; 
     int32_t pointsize;
     int32_t glyphCount;
     GlyphInfo *glyphInfo;
     struct tagShapeItem *next;
 }ShapeItem;

    
int32_t Schima_FindItemInShapeCache(int32_t pointsize,TextItem *item);
int32_t Schima_AddToShapeCache(TextItem *item,int32_t pointsize);
void Schima_PurgeShapeCache(void);
void Schima_InitShapeCacheList(void);

#endif

