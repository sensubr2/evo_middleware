/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

  Project:			DaVinci III
  Component:		Bitmap Font Engine Interface
  CVS Module		newdavinci

  $Id: BitmapFontEngine.h,v 1.1 2004/06/14 14:00:49 steve Exp $

*************************************************************************** */

#ifndef COREFONT_H
#define COREFONT_H

#include <type.h>
#include "davinciapi.h"
#include "davinci2d.h" 
#include "davincifm.h"
#include "fontengine.h"

typedef struct corefont_data {
    char magic[8];
    void *font;
    int pages;
    int pointsize;
    int charset;
} corefont_data;

#define COREFONT_MAGIC "COREFONT"

/* BORAZONE-Balaguru : added for representing borazone type of font */
typedef struct borazonefont_data{
    char magic[8];
    void *font;
    int pointsize;
    unsigned char charset;
    unsigned char fonttype;
}borazonefont_data;

#define BORAZONE_MAGIC "BORAZONE"

/* Sinotype : added for representing sinotype type of font */
typedef struct sinotype_data{
    char magic[8];
    void *font;
    int pointsize;
    unsigned char charset;
    unsigned char fonttype;
}sinotypefont_data;

#define SINOTYPE_MAGIC "SINOTYPE"

typedef struct _panoramafont_data{
    char magic[8];
    void *font;
    int pointsize;
    unsigned char charset;
    unsigned char fonttype;
    void *preData;
}panoramafont_data;

#define PANORAMA_MAGIC "PANORAMA"

typedef struct _wtlefont_data{
    char magic[8];
    void *font;
    int pointsize;
    unsigned char charset;
    unsigned char fonttype;
    void *preData;
}wtlefont_data;

#define WTLE_MAGIC "MONOTYPE"

typedef struct _schimafont_data{
    char magic[8];
    void *font;
    int pointsize;
    unsigned char charset;
    unsigned char fonttype;
    void *preData;
}schimafont_data;

#define SCHIMA_MAGIC "SCHIMA"


extern int32_t
corefont_initialise(FontManagerMemoryInterface *memoryInterface,
                    DavinciFontEngineInterface *fontEngineInterface);

/* Balaguru - enabled the bitmap & bitstream Font engines */
extern int32_t bitmapFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                                    DavinciFontEngineInterface *fontEngineInterface);

extern int32_t bitstreamFontFusion_initialise(FontManagerMemoryInterface *memoryInterface,
                                    DavinciFontEngineInterface *fontEngineInterface);

/* BORAZONE-Balaguru  - enabled the borazone font engine */
extern int32_t borazoneFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);

/* Sinotype  - enabled the Sinotype font engine */
extern int32_t sinotypeFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);
#ifdef PANORAMAFONT_USED
/* Panorama - enabled panorama font engine */
extern int32_t panoramaFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);
#endif
#ifdef SCHIMA_SIMPLESCRIPT_FONT_USED

extern int32_t schimaSimpleScript_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);
#endif


#ifdef WTLE_FONT_ENGINE_USED
/* WTLE - enabled WTLE font engine */
extern int32_t WTLE_FontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);
#endif

#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
extern int32_t schimaComplexScript_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);
#endif


#endif
