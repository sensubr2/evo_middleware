/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    legacygraphics.h
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Legacygraphics internal declarations
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.17  $$Author:   janakiramr  $$Date:   Jun 12 2007 14:19:30  $
*
******************************************************************************/

#ifndef LEGACYGRAPHICS_H
#define LEGACYGRAPHICS_H

#include <stdarg.h>
/*#include <stdio.h>*/
#include "hditype.h"  /* rjr:  For unit testing */
#include "davinciconfig.h"
#include "apiscrmn.h"
#include "apigui32.h"

/*
typedef enum _tag_AREA_PRIORITY
{
    AREA_PRIORITY_MIN =0,
    AREA_PRIORITY_SUBTITLE=1,
    AREA_PRIORITY_APPLICATION=2,
    AREA_PRIORITY_FINGERPRINT=3,
    AREA_PRIORITY_FULLSCREEN=4,
    AREA_PRIORITY_MAX=5
}AREA_PRIORITY; 
*/

typedef enum tagOSDAreaType
{
    AREA_TYPE_OSD1=0,
    AREA_TYPE_OFFSCREEN,
    AREA_TYPE_DYNAMIC_MEMORY,   /* For dynamic memory area support (DV3 related) */
	AREA_TYPE_DYNAMIC_SURFACE
} LG_AREA_TYPE;

typedef struct tag_LGDavinciArea {
    hDavinciCanvas canvas;      /* osd1 canvas */
    int32_t area_id; /* Unique ID for each area*/
    int32_t x, y, w, h;         
    OSD_FORMATS osd_formats;    /* Not used */
/*    AREA_PRIORITY area_priority; */
    BOOLEAN     fullscreen;     /* To avoid and/or simplify some calculations */
    USHORT task_id;             /* Task ID of the creator of the Area */
    LG_AREA_TYPE lg_area_type;  /* memory, osd1 or offscreen */
    hDavinciCanvas mem_canvas;  /* stores the contents of the osd1 in case the area is hidden */
    BOOLEAN   hidden;           /* will be set if the area is hidden */
    void *planeID;                 /* used to hold onscreen and offscreen plane reference in cdi platform */
    struct tag_LGDavinciArea * next;  /* Points to the next area in the area_list */
} LGDavinciArea;

typedef struct LGDavinciFont {
    struct LGDavinciFont *next;
    void *data;
    hDavinciFontFile ffile;
    hDavinciFont font;
    int pointsize;
    uint8_t dynamic;            
    uint16_t *name;          
    uint16_t *fontFamily;           
} LGDavinciFont;

extern WINDOW_MANAGER_CLIENT_ID LGClientID;
extern const OSDYUVCOLOUR *osd_palette;
extern uint32_t argb_palette[256];
extern unsigned int noop_index;

extern BOOLEAN LGValidAreaTag(TAG area_tag);

#define DAVINCI_DECL int32_t davinci_rc = ERR_DAVINCI_OK; \
                     USHORT  core_status     = OK
/* It is recommended that daVinci error codes (ie., ERR_DAVINCI_XXX) are used with SET_STATUS */
#define SET_STATUS(x)  core_status = ((x==OK)? OK:ERROR); davinci_rc = x
#define SET_DAVINCI_STATUS(x) davinci_rc = x
#define SET_CORE_STATUS(x) core_status = x
#define DAVINCI_IF if (davinci_rc == ERR_DAVINCI_OK && core_status == OK)
#define DAVINCI_RETURN_IF_FAILED if(core_status != OK || davinci_rc!= OK){ return CORE_STATUS; }
#define DAVINCI_CHECK(x) do {                                       \
        DAVINCI_IF {                                                \
            davinci_rc = (x)? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED;  \
        }                                                           \
    } while(0)
#define DAVINCI_CHECK_POINTER(x) do {                               \
        DAVINCI_IF {                                                \
            if (NULL == x)                                          \
            {                                                       \
                davinci_rc = ERR_DAVINCI_BADPARAM;                  \
            }                                                       \
        }                                                           \
    } while(0)
#define DAVINCI_CHECK_AREA_TAG(x) do {              \
        if(!LGValidAreaTag(x))                      \
        {                                           \
            davinci_rc = ERR_DAVINCI_BADPARAM;      \
            core_status = ILLEGAL_AREA_TAG;         \
        }                                           \
    } while(0)

#define DAVINCI(x) do {                         \
        DAVINCI_IF {                            \
            davinci_rc = x;                     \
        }                                       \
    } while(0)
#define CORE_STATUS ( (core_status!= OK)?core_status:((davinci_rc != ERR_DAVINCI_OK) ?davinci_rc: OK))
#define DAVINCI_STATUS ( (davinci_rc!= ERR_DAVINCI_OK)?davinci_rc:((core_status != OK) ?ERR_DAVINCI_FAILED: ERR_DAVINCI_OK))


#if defined(LG_BREAK_ON_ERROR) && defined(__mips__) && defined(__GNUC__)
#define LG_ASSERT(x) do { if(!(x)) asm("sdbbp"); } while(0)
#else
#define LG_ASSERT(x) do {                                       \
        if(!(x))                                                \
            DBG((CVR_MJR, MOD_LGC, "Assertion " #x " failed at %s:%d", \
                            __FILE__, __LINE__));                \
    } while(0)
#endif


/* decode a bitmap into a full 8bpp image */
extern STATUS LGDecodeBitmap(const BITMAP *bm, const UBYTE *cm, uint8_t **data);

/* find the davinci font corresponding to this core font and set the
   pointsize */
extern LGDavinciFont *LGFindFont(CORE_FONT *cf, int pointsize);

/* Link/UnLink the font */
STATUS LGLinkFont(CORE_FONT *font);
STATUS LGUnLinkFont(CORE_FONT *font);

/* expand a text string to 16-bit chars allocated with APIMalloc */
uint16_t *LGExpandText(const UBYTE *s);
/* Can some of these fun's be moved to C-file itself - Nalini*/

void AreaListReleaseSemaphore(void);
void AreaListWaitOnSemaphore(void);

STATUS RequestOSDAreaXt(const OSDAREA *area, TAG *area_tag, LG_AREA_TYPE lg_area_type);
STATUS RequestOSDArea(const OSDAREA *area, TAG *area_tag);

STATUS LGRequestOSDArea(const OSDAREA *area, TAG *area_tag, LG_AREA_TYPE area_type, uint8_t *name);
STATUS FreeOSDArea(TAG area_tag);
STATUS FreeOSDAreaXt(TAG area_tag);
STATUS FreeAllOSDAreas(void);
STATUS LGFreeAllOSDAreas(void);
TAG    LGGetOffScreenAreaTag(void);
HDI_STATUS OSD_HDIOSDDisplay(BOOLEAN enable);


void LGFullScreenOSDRunning(uint8_t fullscreen);
STATUS SMSendMessage(TAG area_tag);
void SMReleaseSemaphore(void);
void SMWaitOnSemaphore(void);
BOOLEAN LGDoAreasOverlap(TAG area_tag,OSDAREA *epg_area);
BOOLEAN DeleteFromAreaList(TAG area_tag);

STATUS ClearArea(TAG area_tag, UBYTE bg_colour);
STATUS LGClearArea(TAG area_tag, UBYTE bg_colour);
STATUS ClearAreaTrueColour(TAG area_tag, ULONG bg_colour);
STATUS LGClearAreaTrueColour(TAG area_tag, ULONG bg_colour);

STATUS LGDrawFillRect(hDavinciCanvas canvas , USHORT x1, USHORT y1, USHORT w, USHORT h, ULONG argb);
STATUS LGDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);
STATUS LGDrawFingerprintImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data, ULONG length);
STATUS LGDrawRow(TAG area_tag, USHORT x, USHORT y, USHORT width, UBYTE *l_buf, BPP bpp, UBYTE * clut);
STATUS LGDrawRowExt(TAG area_tag, USHORT x, USHORT y, USHORT width, UBYTE *buffer, BPP bpp, ULONG mode );
STATUS LGDrawBlock(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, UBYTE *buffer, BPP bpp, ULONG mode );
STATUS LGReadBlock(TAG area_tag, USHORT area_x, USHORT area_y, USHORT width, USHORT height, UBYTE *read_buffer, USHORT num_pixels);                    
STATUS LGDrawRowOnCanvas(hDavinciCanvas canvas, USHORT x, USHORT y, USHORT width, UBYTE *bitmapBuffer, BPP bpp, UBYTE *clut);                   


TAG GetCanvas(TAG area_tag);
TAG LGGetCanvas(TAG area_tag);
TAG GetAreaPointer(TAG area_tag);
TAG LGGetAreaPointer(TAG area_tag);
STATUS ResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2);
STATUS LGResizeArea(TAG area_tag, USHORT x1, USHORT y1, USHORT  x2, USHORT y2);
STATUS ShowArea(TAG area_tag, BOOLEAN show);
STATUS LGShowArea(TAG area_tag, BOOLEAN show);

/* Registering fonts with graphics */
ULONG LGRegisterFont(UBYTE * name, CORE_FONT * cf, UBYTE c_pointsize, UBYTE bDynamic, ULONG fontStyle, UBYTE * fontFamily);
/* Unregistering all dynamics fonts with graphics */
ULONG LGUnregisterAllDynamicFonts(void);
/*Unregister only required fonts with Graphics*/
ULONG LGUnregisterFont( CORE_FONT * coreFont);

void ANSIToUnicode(UBYTE *str, int max_size);
BOOLEAN isGraphicObjectArea( LGDavinciArea *da );
STATUS drawMultiTextFontTrueColour(hDavinciCanvas hcanvas, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT_TRUECOLOUR *f_format,
                                    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string);
STATUS drawTextFontSingleLineTrueColour(hDavinciCanvas hcanvas, USHORT x, USHORT y, USHORT width,
                       USHORT height, const UBYTE *string,
                       const FONT_FORMAT_TRUECOLOUR *format);
extern TAG LGGetCanvas(TAG area_tag);

extern STATUS FreeOSDArea(TAG area_tag);


#endif
