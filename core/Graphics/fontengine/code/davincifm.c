/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciFM.c,v 1.6 2005/05/05 16:54:41 steve Exp $

*************************************************************************** */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apigui.h"

#include "davinciconfig.h"
#include "davinciapi.h"
#include "davincifm.h"
#include "davinciglob.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "fontengineconfig.h"
#include "corefont.h"
#include "davinci2d.h"
#include "inline.h" /* defines how the keyword 'inline' should be treated */

/*#define COUNT_CACHE_HITS*/

#ifdef COUNT_CACHE_HITS
/*This is to identify cached bitmap hits and misses*/
int32_t glyph_cache_hits = 0, glyph_cache_misses = 0;
#endif


#define CALC_HASH_INDEX(character) (character % FONT_CACHE_HASH_SIZE)

/* Fonts are selected by scanning through the list of registered fonts
   and assigning a score for each entry based on which font properties are
   matched against those specified in a required font format.  Properties
   that have a greater influence on font selection cause a higher score to
   be assigned when matched.  These scores are defined below. */

/* This is the sum of all scores for a set of matches that constitute a
   perfect font match i.e. a font face name match; character set match
   and pointsize match. */
#define FONT_PERFECT_MATCH   (FONT_MATCH_NAME_EXACT)
#define FONT_MINIMUM_MATCH   (FONT_MATCH_NAME_PARTIAL + FONT_MATCH_CLOSE_CHARSET)
/* Scores for individual matches (ordered most important first).  Each
   score should be greater than the sum of all scores specified below its
   entry in the list below.  It is important to note that for each font
   either a character set match; an ANSI character set match or a close
   character set match may occur i.e. not more than one of these matches*/


#define FONT_MATCH_NAME_EXACT        64    /* Full font face name match */
#define FONT_MATCH_NAME_PARTIAL      32    /* Partial font face name match */
#define FONT_MATCH_CHARSET           16    /* Character set match */
#define FONT_MATCH_ANSI_CHARSET      8     /* ANSI character set match */
#define FONT_MATCH_CLOSE_CHARSET     4     /* Close character set match */
#define FONT_MATCH_POINTSIZE         2     /* Font point size match */
#define FONT_MATCH_SCALABLE          2     /* Font match for scalable*/
#define FONT_MATCH_FONTSTYLE         1
/*might need to increase the list on the need basis*/
static FontScript scriptTagArray[] =
{
	{ DV3MakeTag('e','n','g','\0'),DV3_SCR_LATIN},
	{ DV3MakeTag('h','i','n','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('t','a','m','\0'),DV3_SCR_TAMIL},
	{ DV3MakeTag('a','r','a','\0'), DV3_SCR_ARABIC	},
	{ DV3MakeTag('t','e','l','\0'),DV3_SCR_TELUGU},
	{ DV3MakeTag('t','h','a','\0'),DV3_SCR_THAI},
	{ DV3MakeTag('a','s','s','\0'),DV3_SCR_BENGALI},
	{ DV3MakeTag('b','e','n','\0'),DV3_SCR_BENGALI},
	{ DV3MakeTag('m','a','n','\0'),DV3_SCR_BENGALI},
	{ DV3MakeTag('k','a','s','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('k','o','n','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('m','a','r','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('n','e','p','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('s','a','n','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('s','i','n','\0'),DV3_SCR_DEVANAGARI},
	{ DV3MakeTag('g','u','j','\0'),DV3_SCR_GUJARATI},
	{ DV3MakeTag('g','u','r','\0'),DV3_SCR_GURMUKHI},
	{ DV3MakeTag('k','a','n','\0'),DV3_SCR_KANNADA},
	{ DV3MakeTag('m','a','l','\0'),DV3_SCR_MALAYALAM},
	{ DV3MakeTag('o','r','i','\0'),DV3_SCR_ORIYA},
};

/* ============================================= */


static BOOLEAN IsCharsetUnicode(UBYTE charset)
{
    BOOLEAN ret;

    switch(charset)
    {
        case CHARSET_UNICODE:
            ret = TRUE;
            break;
        case CHARSET_ANSI:
        case CHARSET_8859:
        default:
            ret = FALSE;
            break;
    }
    return(ret);
}

static BOOLEAN IsCharset8Bit(UBYTE charset)
{
    BOOLEAN ret;

    switch(charset)
    {
        case CHARSET_ANSI:
        case CHARSET_CYRILLIC:
        case CHARSET_ARABIC:
        case CHARSET_GREEK:
        case CHARSET_HEBREW:
        case CHARSET_LATIN5:
        case CHARSET_8859:
        case CHARSET_REVERSED_HEBREW:
            ret = TRUE;
            break;
        case CHARSET_UNICODE:
        case CHARSET_GB2312:
        default:
            ret = FALSE;
            break;
    }
    return(ret);
}

static FontManagerMemoryInterface *fontManagerMemoryInterface = NULL;

typedef struct tagRegisteredFontEngine
{
    FONTENGINE_PROC_INITIALISE pfFontEngineInitialise;
    DavinciFontEngineInterface fontEngine;
    struct tagRegisteredFontEngine *next;
} RegisteredFontEngine;

static RegisteredFontEngine *fontEngineList = NULL;

typedef struct tagFont
{
    FontTag                     tag;
    struct tagFont              *next; /* for linked list of fonts */
    GlyphEncoding               encoding;
    WINDOW_MANAGER_CLIENT_ID    clientID; /* which app owns this font */

    uint16_t                    *fontName; /* dynamic copy of supplied font name */
    uint16_t                    *fontFamily; /* dynamic copy of supplied font family */

    int32_t                     isFlashFileData;

    void                        *fontData;
    uint32_t                    fontDataLen;

    uint32_t                    pointSize;

    RegisteredFontEngine        *registeredFontEngine;
     uint8_t                     char_set; /* Balaguru - added char_set parameter */
     uint32_t                   fontType;
    uint32_t                    fontStyle;
    uint8_t                    isUnLinked;
} Font;

static Font *fontList = NULL;

/* Simple glyph cache */
typedef struct tagGlyphCacheEntry
{
    Glyph                       glyph; /* must be first */
    FM_MEM_TAG                  bitmap;
    uint32_t                    refCount;
    struct tagGlyphCacheEntry   *prev;
    struct tagGlyphCacheEntry   *next;
} GlyphCacheEntry;


/* Simple glyph cache */
typedef struct tagRenderedGlyphCacheEntry
{
    uint32_t    textColor;
    uint32_t    textBackColor;
    uint32_t    pointSize;
    FontTag     tag;
    uint16_t    character;
    void     *rendered_bitmap;
	FontStyleFlags style;
    int32_t fontId ;
} RenderedGlyphCacheEntry;

static GlyphCacheEntry  *glyphCacheFree;
static GlyphCacheEntry  *glyphCacheHead;
static GlyphCacheEntry  *glyphCacheTail;
static GlyphCacheEntry  glyphCacheEntries[MAX_FONT_CACHE_ENTRIES];
static GlyphCacheEntry  *fastCache[FONT_CACHE_HASH_SIZE];
static int32_t          numCacheEntries = 0;
static int32_t          sizeOfCache = 0;

#ifdef GRAPHICS_GLYPH_CACHE_L1
/* For glyph-bitmap caching */
static RenderedGlyphCacheEntry renderedGlyphLevelOneCache[MAX_FONT_GLYPH_BITMAP_CACHE_SIZE] = {{0}};
#endif

/* Enable COUNT_CACHE_HITS along with GRAPHICS_GLYPH_CACHE_L1 */
#ifdef COUNT_CACHE_HITS
static int32_t cacheHits = 0;
static int32_t cacheMisses = 0;
extern int alloc_count , free_count, cached_count; /* used in davinci2d.c to print debugs */
#endif

typedef struct dv3_script_to_font_map
{
    Font *font;
    int32_t scriptId;
}DV3_SCRIPT_TO_FONT_MAP;

DV3_SCRIPT_TO_FONT_MAP dv3ScriptToFontMap[GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS] = {{0}};


/* ===FORWARD REFERENCES======================== */

static int32_t removeFont( FontTag tag, Font *font );
static int32_t purgeFontFromCache(Font *font);
static int32_t reduceCache(int32_t cacheCharSize);
static int32_t freeCacheEntry(GlyphCacheEntry *gc);
static void insertCacheEntry(GlyphCacheEntry *gc);
static uint16_t *copyUniString(uint16_t *orig_string);
static uint8_t getFontCharSet(FontTag fonttag);
static int32_t updateDV3ScriptToFontMap(Font* font, int32_t scriptId);
static int32_t removeFontFromDV3ScriptFontMap(Font* font);

uint32_t getFontType(FontTag fonttag);
void *GUIMalloc(size_t size);
void *GUIRealloc(void *ptr, size_t size);
void GUIFree(void *ptr);

#ifdef GRAPHICS_GLYPH_CACHE_L1

#ifdef COUNT_CACHE_HITS
void print_hash()
{
    int i = 0;
    DBG((CVR_FRQ, MOD_FON, "GLYPH BITMAP CACHED HASH INDICES :\n"));
    for(i = 0; i< MAX_FONT_GLYPH_BITMAP_CACHE_SIZE; i++)
    {
        if(renderedGlyphLevelOneCache[i].rendered_bitmap != NULL )
        {
            DBG((CVR_FRQ, MOD_FON, "%d\n",i));
        }
    }
}
#endif

static void* getFontDataPointer(FontTag fontTag)
{
    Font *font = (Font *)fontTag;

    if (font == NULL)
        return NULL;

    return font->fontData;
}
int32_t findCachedBitmapGlyph(FontTag tag, uint16_t character, uint32_t pointSize,
                            FontStyleFlags style,
                            uint32_t textColor,
                            uint32_t  textBackColor,
                            void ** rendered_bitmap,int32_t fontId)
{

    uint16_t hash_index;
    int32_t err  = ERR_DAVINCI;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t fontdata = tag;
#else
    uint32_t fontdata = tag;
#endif /* ENABLE_LP64_SUPPORT */


    if( rendered_bitmap == NULL)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    *rendered_bitmap = NULL;
    if(getFontType(tag) == TYPE_SCHIMA_COMPLEX_FONT)
    {
#ifdef ENABLE_LP64_SUPPORT
        fontdata = (uintptr_t)getFontDataPointer(tag);
#else
        fontdata = (uint32_t)getFontDataPointer(tag);
#endif /* ENABLE_LP64_SUPPORT */

        hash_index = CALC_L1_CACHE_HASH_INDEX(character,textColor);
    }
    else
    {
        hash_index = (uint8_t)( (character + (textColor)%131 )%MAX_FONT_GLYPH_BITMAP_CACHE_SIZE);   /* 131 is a prime number chosen for the hash function */
    }
        if(renderedGlyphLevelOneCache[hash_index].rendered_bitmap != NULL &&
           renderedGlyphLevelOneCache[hash_index].character == character &&
           renderedGlyphLevelOneCache[hash_index].pointSize == pointSize &&
           renderedGlyphLevelOneCache[hash_index].tag       == fontdata       &&
           renderedGlyphLevelOneCache[hash_index].textColor == textColor &&
           renderedGlyphLevelOneCache[hash_index].textBackColor == textBackColor &&
           renderedGlyphLevelOneCache[hash_index].style == style &&
           renderedGlyphLevelOneCache[hash_index].fontId == fontId )
        {
#ifdef COUNT_CACHE_HITS
            /* Cache hit */
            glyph_cache_hits++;
#endif
            *rendered_bitmap = renderedGlyphLevelOneCache[hash_index].rendered_bitmap;
            err = ERR_DAVINCI_OK;
        }
        else
        {
#ifdef COUNT_CACHE_HITS
            glyph_cache_misses++;
#endif
        }

    return err;
}

int32_t addCachedBitmapGlyph(FontTag tag, uint16_t character, uint32_t pointSize,
                            FontStyleFlags style,
                            uint32_t textColor,
                            uint32_t  textBackColor,
                            void * rendered_bitmap,int32_t fontId)
{

    uint16_t hash_index=0;
    int32_t err  = ERR_DAVINCI_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t fontData = tag;
#else
    uint32_t fontData = tag;
#endif /* ENABLE_LP64_SUPPORT */


    if( rendered_bitmap == NULL)
        return ERR_DAVINCI_BADPARAM;

#ifdef COUNT_CACHE_HITS
    cached_count++;
#endif
    if(getFontType(tag) == TYPE_SCHIMA_COMPLEX_FONT)
    {
#ifdef ENABLE_LP64_SUPPORT
        fontData = (uintptr_t)getFontDataPointer(tag);
#else
        fontData = (uint32_t)getFontDataPointer(tag);
#endif /* ENABLE_LP64_SUPPORT */

        hash_index = CALC_L1_CACHE_HASH_INDEX(character,textColor);
    }
    else
    {
        hash_index = (uint8_t)( (character + (textColor)%131 )%MAX_FONT_GLYPH_BITMAP_CACHE_SIZE);  /* 131 is a prime number chosen for the hash function */
    }
    if( renderedGlyphLevelOneCache[hash_index].rendered_bitmap != NULL)
    {
        /* Unresolved collision : remove old one, and add new one */
#ifdef COUNT_CACHE_HITS
        cached_count --;
        free_count++;
#endif
        daVinciHEAP_free(renderedGlyphLevelOneCache[hash_index].rendered_bitmap);
    }


    /* Cache the glyph bitmap */
    renderedGlyphLevelOneCache[hash_index].rendered_bitmap = rendered_bitmap;
    renderedGlyphLevelOneCache[hash_index].character = character ;
    renderedGlyphLevelOneCache[hash_index].pointSize = pointSize ;
    renderedGlyphLevelOneCache[hash_index].tag       = fontData       ;
    renderedGlyphLevelOneCache[hash_index].textColor = textColor ;
    renderedGlyphLevelOneCache[hash_index].textBackColor = textBackColor;
	renderedGlyphLevelOneCache[hash_index].style = style;
    renderedGlyphLevelOneCache[hash_index].fontId = fontId;

    return err;
}
#endif


static uint8_t getFontCharSet(FontTag fonttag) /* Balaguru - added for getting the char_set associated with a given Font*/
{
    Font *font = (Font*)fonttag;

    return font->char_set;
}

uint32_t getFontType(FontTag fonttag)
{
    Font *font = (Font*)fonttag;
    return font->fontType;
}


static int32_t registerFontEngine(FontManagerMemoryInterface *memoryInterface,
                                  FONTENGINE_PROC_INITIALISE pfFontEngineInitialise)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    RegisteredFontEngine *registeredFontEngine;

    /* check to see whether this font engine has already been registered */
    registeredFontEngine = fontEngineList;
    while (registeredFontEngine)
    {
        if (registeredFontEngine->pfFontEngineInitialise == pfFontEngineInitialise)
            break;

        registeredFontEngine = registeredFontEngine->next;
    }

    if (registeredFontEngine)
    {
        /* already registered */
        return ERR_DAVINCI_OK;
    }

    registeredFontEngine = (RegisteredFontEngine *)fontManagerMemoryInterface->pfAllocateStatic(sizeof(RegisteredFontEngine));
    if (!registeredFontEngine)
    {
        return ERR_DAVINCI_NOMEM;
    }
    else
    {
        ret = pfFontEngineInitialise(memoryInterface, &registeredFontEngine->fontEngine);
        if (ret == ERR_DAVINCI_OK)
        {
            registeredFontEngine->pfFontEngineInitialise = pfFontEngineInitialise;
            registeredFontEngine->next = fontEngineList;
            fontEngineList = registeredFontEngine;
        }
        else
        {
            fontManagerMemoryInterface->pfFreeStatic(registeredFontEngine);
        }
    }

    return(ret);
}

/**
 * Initialise the font manager, will only be called once on startup by the davinci2D
 * graphics manager.
 *
 * Parameters are to be decided later. Since the font manager requires the
 * use of some dynamic memory (preferably as dynamic as possible), it may be a good
 * idea to pass malloc/free/lock/unlock functions here for use through-out, these
 * memory functions would of been defined and implemented by davinci2D.
 *
 * @param   memoryInterface instance of the font memory manager interface for use in
 *                          this instance - the font subsystem should use this memory
 *                          rather than the global heap, or the daVinci heap.
 *                          Whereever possible, moveable memory should be used.
 * @return  Some status codes, yet to be defined.
 */
int32_t daVinciFM_initialise( FontManagerMemoryInterface *memoryInterface )
{
    int i;

    /* Remember where the memory routines are */
    fontManagerMemoryInterface = memoryInterface;

    memset(&fastCache, 0, sizeof(fastCache));

    glyphCacheFree = &glyphCacheEntries[0];
    for(i = 0; i < MAX_FONT_CACHE_ENTRIES - 1; i++)
    {
        glyphCacheEntries[i].next = &glyphCacheEntries[i+1];
        glyphCacheEntries[i].prev = NULL;
    }

    return ( ERR_DAVINCI_OK );
}

/**
 * Install a font for use.
 *
 * @param       fontName        Name of the font in UNICODE form.
 * @param       fontFamily      Family name the font belongs to.
 * @param       fontData        Base address of font data. ( See 'isFlashFileData' ).
 * @param       fontDataLen     Length of data file presented in 'fontData'
 * @param       isFlashFileData If TRUE, the image is in flash, no copy is
 *                              performed, and the engine is allowed, internally,
 *                              to store direct pointers into the flash.
 *                              If FALSE, the image is in RAM - the engine will
 *                              copy the font data (possibly converting to an
 *                              internal representation ). The caller is then
 *                              free to release the passed memory. When a font
 *                              is successfully unregistered - any such allocated
 *                              memory is released.
 * @param       rTag            Pointer to return result. On success this value
 *                              will uniquely identify the font/family.
 *
 *                              N.B. registering the same font more than once
 *                              is not an error - and will get back a unique id.
 *                              This is to allow registration of multiple instances
 *                              of the same font/family which have different point
 *                              sizes for non-scalable font formats.
 *
 * @return  Status code of some description, at least OK / ERROR.
 */
int32_t daVinciFM_registerFont( uint16_t *fontName, uint16_t *fontFamily,
                               void *fontData, uint32_t fontDataLen,
                               int32_t isFlashFileData, FontTag *rTag, uint8_t char_set, uint32_t font_type, uint32_t fontStyle)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *newFont = NULL;
    RegisteredFontEngine *registeredFontEngine = fontEngineList;

    while (registeredFontEngine)
    {
        if ((registeredFontEngine->fontEngine.pfCanRenderFont)(fontData, fontDataLen) == 0)
            break; /* out of the while loop */

        registeredFontEngine = registeredFontEngine->next;
    }

    if (registeredFontEngine == NULL)
    {
        DBG((CVR_ERR, MOD_FON, "no suitable font engine found"));
        return ERR_DAVINCI_FAILED;
    }

    newFont = (Font *)fontManagerMemoryInterface->pfAllocateStatic(sizeof(Font));
    if (newFont)
    {
#if 1
        newFont->clientID = daVinciGLOB_CurrentClient();
#else
        newFont->clientID = SYSTEM_CLIENT_ID;
#endif

        newFont->char_set = char_set;
        newFont->fontType = font_type;
        newFont->fontStyle = fontStyle;
        newFont->isFlashFileData = isFlashFileData;

        newFont->isUnLinked = FALSE;
        /* if is flash file data, then can keep a copy to the pointer*/
        if (isFlashFileData)
        {
            newFont->fontData = fontData;
        }
        else
        {
            newFont->fontData = fontManagerMemoryInterface->pfAllocateStatic(fontDataLen);
            if (newFont->fontData)
            {
                memcpy(newFont->fontData, fontData, fontDataLen);
            }
            else
            {
                ret = ERR_DAVINCI_NOMEM;
            }
        }

        if (ret == ERR_DAVINCI_OK)
        {
            GlyphEncoding encoding;
            uint32_t pointSize;
            /* register the font with the chosen font engine */
            ret = (registeredFontEngine->fontEngine.pfRegisterFont)(    fontName, fontFamily,
                                                                        newFont->fontData, fontDataLen,
                                                                        isFlashFileData, rTag, &encoding, &pointSize );

            if (ret == ERR_DAVINCI_OK )
            {
                /* TODO - decide what to do if no memory for copy of font name/family */
                newFont->fontName = copyUniString(fontName);
                newFont->encoding = encoding;
                newFont->fontFamily = copyUniString(fontFamily);
                newFont->registeredFontEngine = registeredFontEngine;

                newFont->fontDataLen = fontDataLen;
                newFont->tag = *rTag;
                newFont->pointSize = pointSize;

                /* Insert the font at the front of the registered fonts list */
                newFont->next = fontList;
                fontList = newFont;
				
                if(IS_COMPLEX_SCRIPT_FONT_TYPE(newFont->fontType))
                    daVinciFM_updateDV3ScriptToFontMap((FontTag)newFont);
            }
            else
            {
                DBG((CVR_ERR, MOD_FON, "failed to register font"));
            }
        }
    }
    else
    {
        ret = ERR_DAVINCI_NOMEM;
    }

    if (ret != ERR_DAVINCI_OK)
    {
        /* Free up any previously allocated memory */
        if (newFont != NULL)
        {
            if (!isFlashFileData && (newFont->fontData != NULL))
            {
                fontManagerMemoryInterface->pfFreeStatic(newFont->fontData);
            }

            fontManagerMemoryInterface->pfFreeStatic(newFont);
        }
    }

    return ( ret );
}

static uint16_t *copyUniString(uint16_t *orig_string)
{
    uint16_t *p, *q;
    uint16_t *ret;

    if (orig_string == NULL)
        return NULL;

    p = orig_string;

    while (*p++ != '\0')
        ; /* find the length of the Unicode string */

    ret = (uint16_t *)fontManagerMemoryInterface->pfAllocateStatic((p - orig_string) * sizeof(uint16_t));

    p = orig_string;
    q = ret;

    /* copy original string into new copied string memory */
    while (*p != '\0')
        *q++ = *p++;
    *q = 0; /* trailing NULL */

    return ret;
}

/**
 * Mark a font to be removed.
 *
 * If there are no active references to the font in the glyph cache the font
 * is removed immediately, and any RAM based font data released.
 *
 * If there are active references, the font is marked for removal. When the
 * last cache entry relating to this font is flushed, the font will then
 * be removed.
 *
 * @param       tag     Font tag to remove.
 *
 * @return  Status code, OK/ERROR  - possibly a new code DEFERRED or something
 *          to indicate potential success, but action to be taken later (IE
 *          a font has been flagged for removal when nobody references it )
 */
int32_t daVinciFM_unRegisterFont( FontTag tag )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    Font *font = fontList;
    Font *prev = NULL;

    while (font)
    {
        /* only unregister fonts owned by the current client */
        if ((font->tag == tag) && (font->clientID == daVinciGLOB_CurrentClient()))
        {
            /* unlink font from the registered fonts list */
            if (fontList == font)
            {
                fontList = font->next;
            }
            if (prev)
            {
                prev->next = font->next;
            }

            ret = removeFont( tag, font );
            break; /* out of the while loop */
        }
        else
        {
            prev = font;
            font = font->next;
        }
    }

    return ( ret );
}

static int32_t removeFont( FontTag tag, Font *font )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
#ifdef SCHIMA_ENABLE_CACHE_SHAPE_ITEM
    Schima_PurgeShapeCache();
#endif
    /* try and remove any references to the font in the cache (fail if active references remain) */
    ret = purgeFontFromCache(font);
    if (ret == ERR_DAVINCI_OK)
    {
        removeFontFromDV3ScriptFontMap(font);
        /* TODO - sanity check fontEngine reference */
        ret = (font->registeredFontEngine->fontEngine.pfUnregisterFont)( tag );
        if (ret == ERR_DAVINCI_OK)
        {
            /* kill the local font reference */
            if (!font->isFlashFileData)
            {
                fontManagerMemoryInterface->pfFreeStatic(font->fontData);
            }
            if (font->fontName != NULL)
            {
                fontManagerMemoryInterface->pfFreeStatic(font->fontName);
            }
            if (font->fontFamily != NULL)
            {
                fontManagerMemoryInterface->pfFreeStatic(font->fontFamily);
            }
            fontManagerMemoryInterface->pfFreeStatic(font);
        }
    }

    return( ret );
}

/* ============================================= */

static int compareFontName( uint16_t *name1, uint16_t *name2 )
{
    int match = 0;
    if(( name1 == NULL) || (name2 == NULL))
    {
        return match;
    }
    for(;;)
    {
        if ( tolower(*name1) != tolower(*name2) ) return match;
        if ( *name1 == 0 ) return FONT_MATCH_NAME_EXACT;
        name1++;
        name2++;
        match++;
    }
}


/**
 * Obtain a reference to a font.
 *
 * This performs a lookup in an implementation defined manner, of the registered
 * fonts to find the one which best matches the given name, family and point size.
 *
 * A succesful call, will also increase the reference count of a font beyond that
 * performed by the glyph-cache - stopping the font from being removed later.
 *
 * It is neccesary to balance calls to this with the releaseFontReference call
 * below.
 *
 * @param   fontName        Unicode string representing font name to match.
 * @param   fontFamily      Unicode string representing font family name to match.
 * @param   pointSize       Font pointsize
 * @param   rTag            Pointer to return result for font reference type.
 * @param   rEncoding       Pointer to return result for glyph encoding for matched font.
 *
 * @return  status code.
 */
int32_t daVinciFM_getFontReference( uint16_t *fontName, uint16_t *fontFamily, uint32_t pointSize,
                                    FontTag *rTag, GlyphEncoding *rEncoding )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    Font *font = fontList;
    Font *bestfitfont = NULL;
    int bestfitscore = 0;

    DBG((CVR_API, MOD_FON, ">>> ENTER daVinciFM_getFontReference "));

    DBG((CVR_FRQ, MOD_FON,"Find reference for font point size  %d", pointSize));
    DBG((CVR_FRQ, MOD_FON,"Find reference for font"));

#ifdef GRAPHICS_DEBUG
    davinciDebug_printUnicodeString(fontName);
    DBG((CVR_FRQ, MOD_FON,"Find reference for font Family"));
    davinciDebug_printUnicodeString(fontFamily);
#endif


    while (font)
    {
#ifdef GRAPHICS_DEBUG
        DBG((CVR_FRQ, MOD_FON,"Traversing font list"));
        davinciDebug_printUnicodeString(font->fontName);
#endif
        /* only match fonts owned by current client (or SYSTEM_CLIENT_ID) */
        if ((font->clientID == daVinciGLOB_CurrentClient() ||
            font->clientID == SYSTEM_CLIENT_ID) && (font->isUnLinked == FALSE))
        {
            int score = compareFontName(fontName, font->fontName);

            if ( pointSize == font->pointSize )
            {
                if(score == FONT_MATCH_NAME_EXACT) /* perfect match */
                    break;
                score += FONT_MATCH_POINTSIZE;
            }
            else if ( font->pointSize == 0 )
            {
                score += FONT_MATCH_SCALABLE;
            }
            else
            {
                int dps = pointSize - font->pointSize;
                if(dps < 0)
                    dps = -dps + 1;
                score -= dps;
            }

            if (bestfitfont == NULL || score > bestfitscore)
            {
                bestfitfont = font;
                bestfitscore = score;
            }
        }

        font = font->next;
    }

    /* default to first font in the list if there was no match! */
    if (!font)
    {
        if (bestfitfont)
        {
            font = bestfitfont;
        }
        else
        {
            font = fontList;
        }
    }

    if (font)
    {
        *rTag = (FontTag)font;
        *rEncoding = font->encoding;
#ifdef GRAPHICS_DEBUG
        DBG((CVR_FRQ, MOD_FON,"Font returned "));
        davinciDebug_printUnicodeString(font->fontName);
#endif
        DBG((CVR_FRQ, MOD_FON, "pointSize %d Encoding is %d", font->pointSize, *rEncoding));
        ret = ERR_DAVINCI_OK;
    }
    else
    {
        DBG((CVR_ERR, MOD_FON, " No Font found "));
        ret = ERR_DAVINCI_NOFONT;
    }

    DBG((CVR_API, MOD_FON, "<<< daVinciFM_getFontReference with status 0x%0X", ret));
    return ret;
}

/**
 * Decrease reference count on a font.
 *
 * Called in balance to daVinciFM_getFontReference() when the calling module no longer
 * wants to keep this font alive.
 *
 * @param   tag     Font tag no longer bound against by caller.
 * @return  a status code.
 */
int32_t daVinciFM_releaseFontReference( FontTag tag )
{
    /*TODO - all fonts currently in ROM so no need to release! */
    return ERR_DAVINCI_OK;
}

/* ============================================= */

/**
 *
 *  Function Name : daVinciFM_GetFontCharacterEncoding
 *
 *  Description   : API to get Character Encoding type of the font
 *
 *  @param 	fonttag 	Font to match against.
 *
 *  @param    result 	Pointer to return result that holds 1 byte character encoding value.
 *
 *  @return	Returns appropriate Davinci Error Code
 *			ERR_DAVINCI_BADPARAM /ERR_DAVINCI_OK
 *
 * @status   OK if successful or ERR_DAVINCI_BADPARAM otherwise.
 */

int32_t daVinciFM_GetFontCharacterEncoding(FontTag fonttag, uint8_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_FON,"ENTER daVinciFM_GetFontCharacterEncoding"));

    if(result != NULL && (void *)fonttag != NULL)
    {
        *result = getFontCharSet(fonttag);
        DBG((CVR_MJR, MOD_FON, "Characrer Encoding for font tag[%d] is %d",fonttag, *result));
        rc = ERR_DAVINCI_OK;
    }

    DBG((CVR_API, MOD_FON,"EXIT with status 0x%0X",rc));
    return rc;
}

int32_t daVinciFM_GetFontEngineType(FontTag fonttag, uint32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    Font *font = NULL;

    DBG((CVR_API, MOD_FON,"ENTER daVinciFM_GetFontEngineType"));

    if(result != NULL && (void *)fonttag != NULL)
    {
        font = (Font*)fonttag;
        *result = font->fontType;
        DBG((CVR_MJR, MOD_FON, "Font Engine Type font tag[%d] is %d",fonttag, *result));

        rc = ERR_DAVINCI_OK;
    }

    DBG((CVR_API, MOD_FON,"EXIT with status 0x%0X",rc));

    return rc;
}

static GlyphCacheEntry *getGlyphCacheEntry(size_t size)
{
    GlyphCacheEntry *gc = glyphCacheFree;

    if(gc != NULL)
    {
        glyphCacheFree = gc->next;
        gc->next = NULL;
        if(size > 0)
        {
            /* gc->bitmap = fontManagerMemoryInterface->pfAllocateMoveable(size); */
            /* CQ 244446 Avoid CMM Usage for Glyph Cache */
            gc->bitmap = fontManagerMemoryInterface->pfAllocateStatic(size);
            if(gc->bitmap == INVALID_FM_MEM_TAG)
            {
                DBG((CVR_ERR, MOD_FON, "failed to allocate bitmap for glyph cache"));
                gc->next = glyphCacheFree;
                glyphCacheFree = gc;
                gc = NULL;
            }
        }
        else
        {
            gc->bitmap = INVALID_FM_MEM_TAG;
        }
    }

    return gc;
}

static int32_t addGlyphToCache( FontTag tag, uint16_t character, uint32_t pointSize,
                                FontStyleFlags style,
                                Glyph *localGlyph, Glyph **rGlyph )
{
    int32_t ret;
#ifdef WTLE_FONT_ENGINE_USED
    int32_t cacheCharSize = (localGlyph->pixelWidth * localGlyph->pixelHeight);
#else
    int32_t cacheCharSize = (localGlyph->pixelHeight * localGlyph->bytesPerScanline);

    if(localGlyph->encoding == GLYPH_WEIGHT_32)
    {
        /* if GLYPH weight is 32, then cacheCharSize should be (localGlyph.pixelHeight * localGlyph.bytesPerScanline * sizeof(uint32_t)) */
        cacheCharSize = cacheCharSize * sizeof(uint32_t);
    }
#endif

    /* limit font cache to entry and size limit - reduce if not */
    ret = reduceCache(cacheCharSize);

    if (ret == ERR_DAVINCI_OK)
    {
        GlyphCacheEntry *gc = getGlyphCacheEntry(cacheCharSize);

        if (gc != NULL)
        {
            uint8_t *bitmapData = NULL;

            /* bitmapData might be NULL (usually for a space character) */
            if (gc->bitmap != INVALID_FM_MEM_TAG)
            {
                /* bitmapData = fontManagerMemoryInterface->pfLockMoveable(gc->bitmap); */
                /* CQ 244446 Avoid CMM Usage for Glyph Cache */
                bitmapData = gc->bitmap;
            }

            gc->refCount = 1;

            gc->next = NULL;
            gc->prev = NULL;

            memcpy(&gc->glyph, localGlyph, sizeof(Glyph));

            if ((cacheCharSize != 0) && (bitmapData != NULL))
            {
#ifdef WTLE_FONT_ENGINE_USED
                unsigned short int i =0;
                unsigned char *inputByteArray = localGlyph->bitmapData;
                unsigned char *outputByteArray = bitmapData;
                for(i = 0; i < localGlyph->pixelHeight; i++)
                {
                    memcpy(outputByteArray, inputByteArray, localGlyph->pixelWidth);
                    inputByteArray += localGlyph->bytesPerScanline;
                    outputByteArray += localGlyph->pixelWidth;
                }
                gc->glyph.bitmapData = bitmapData;
                gc->glyph.bytesPerScanline = localGlyph->pixelWidth;
#else
                gc->glyph.bitmapData = bitmapData;
                memcpy(gc->glyph.bitmapData, localGlyph->bitmapData, cacheCharSize);
#endif
            }
            else
            {
                gc->glyph.bitmapData = NULL;
            }

            /* cache it */
            insertCacheEntry(gc);

            *rGlyph = &gc->glyph;

            numCacheEntries++;
            sizeOfCache += cacheCharSize;

#ifdef COUNT_CACHE_HITS
            cacheMisses++;
#endif
        }
        else
        {
            /* still couldn't cache even after removing cache entries! */
            ret = ERR_DAVINCI_NOMEM;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_FON, "glyph cache is full"));
    }

    if (ret != ERR_DAVINCI_OK)
    {
        *rGlyph = NULL;
    }
    return (ret);
}

static int32_t releaseGlyphInCache(Glyph *g)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    GlyphCacheEntry *gc = (GlyphCacheEntry*)g;

    if (gc != NULL)
    {
        if(gc->bitmap != INVALID_FM_MEM_TAG)
        {

            /* CQ 244446 Avoid CMM Usage for Glyph Cache
                        fontManagerMemoryInterface->pfUnLockMoveable(gc->bitmap); */
            gc->glyph.bitmapData = NULL;
        }
        /* decrement reference count - can remove from cache in the future if no longer required */
        if (gc->refCount > 0)
            gc->refCount--;

        ret = ERR_DAVINCI_OK;
    }

    return (ret);
}

static int32_t purgeFontFromCache(Font *font)
{
    /* only fail if can't remove font from cache (font not existing is fine here) */
    int32_t ret = ERR_DAVINCI_OK;
    GlyphCacheEntry *gc;

    if (numCacheEntries==0)
        return ERR_DAVINCI_OK;

    if (font)
    {
        gc = glyphCacheHead;
        while (gc)
        {
            GlyphCacheEntry *next = gc->next;

            if (gc->glyph.font == (FontTag)font)
            {
                if (gc->refCount == 0)
                {
                    freeCacheEntry(gc);
                }
                else
                {
                    /* can't free all font chars from cache, so mark
                       this as a failure */
                    ret = ERR_DAVINCI_FAILED;
                }
            }

            gc = next;
        }
    }

    return ( ret );
}

static void insertCacheEntry(GlyphCacheEntry *gc)
{
    if(glyphCacheHead != NULL)
    {
        glyphCacheHead->prev = gc;
    }
    if(glyphCacheTail == NULL)
    {
        glyphCacheTail = gc;
    }
    gc->next = glyphCacheHead;
    gc->prev = NULL;
    glyphCacheHead = gc;
    fastCache[CALC_HASH_INDEX(gc->glyph.character)] = gc;
}

static void unlinkCacheEntry(GlyphCacheEntry *gc)
{
    if (gc == glyphCacheHead)
        glyphCacheHead = gc->next;
    if (gc == glyphCacheTail)
        glyphCacheTail = gc->prev;
    if (gc->prev)
        gc->prev->next = gc->next;
    if (gc->next)
        gc->next->prev = gc->prev;
}

static int32_t freeCacheEntry(GlyphCacheEntry *gc)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    int hash_index = CALC_HASH_INDEX(gc->glyph.character);

    numCacheEntries--;
    sizeOfCache -= (gc->glyph.pixelHeight * gc->glyph.bytesPerScanline);

    unlinkCacheEntry(gc);

    if(fastCache[hash_index] == gc)
    {
        fastCache[hash_index] = NULL;
    }

    if(gc->bitmap != INVALID_FM_MEM_TAG)
    {
        /* fontManagerMemoryInterface->pfFreeMoveable(gc->bitmap); */
        /* CQ 244446 Avoid CMM Usage for Glyph Cache */
        fontManagerMemoryInterface->pfFreeStatic(gc->bitmap);
    }

    gc->next = glyphCacheFree;
    gc->prev = NULL;
    glyphCacheFree = gc;

    return ( ret );
}

static int32_t reduceCache(int32_t cacheCharSize)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    GlyphCacheEntry *gc = glyphCacheTail;

    while((sizeOfCache + cacheCharSize > MAX_FONT_CACHE_SIZE ||
           numCacheEntries >= MAX_FONT_CACHE_ENTRIES) &&
          gc != NULL)
    {
        GlyphCacheEntry *prev = gc->prev;
        if(gc->refCount == 0)
        {
            freeCacheEntry(gc);
        }
        gc = prev;
    }

    if(((sizeOfCache + cacheCharSize) <= MAX_FONT_CACHE_SIZE) &&
       (numCacheEntries < MAX_FONT_CACHE_ENTRIES))
    {
        ret = ERR_DAVINCI_OK;
    }

    return (ret);
}

static inline int matchCache(GlyphCacheEntry *gc, FontTag tag, uint16_t character,
                      FontFormatProperties *fontFormatProperties, uint32_t textColor, uint32_t textBackColor)
{
    Glyph *g = &gc->glyph;
    return g->character == character &&
        g->pointSize == fontFormatProperties->pointSize&&
        g->font == tag&&
        g->fontId == fontFormatProperties->fontId&&
        g->style == fontFormatProperties->style&&
        ((g->font_type != TYPE_SINOTYPE_FONT)? 1:(g->textColor == textColor && g->textBackColor == textBackColor)) &&
        ((g->edgeEffect.type == fontFormatProperties->edgeEffect.type) && (fontFormatProperties->edgeEffect.type?((g->textColor == textColor) &&
        (g->edgeEffect.boarderColor1 == fontFormatProperties->edgeEffect.boarderColor1) &&
        (g->edgeEffect.boarderColor2 == fontFormatProperties->edgeEffect.boarderColor2) &&
        (g->edgeEffect.boarderThickness_x == fontFormatProperties->edgeEffect.boarderThickness_x) &&
        (g->edgeEffect.boarderThickness_y == fontFormatProperties->edgeEffect.boarderThickness_y)) : 1)) ;
}

static int32_t findCachedGlyph(FontTag tag, uint16_t character,
                               FontFormatProperties *fontFormatProperties,
                               Glyph **rGlyph ,uint32_t textColor, uint32_t textBackColor)
{
    GlyphCacheEntry *gc = fastCache[CALC_HASH_INDEX(character)];
    int32_t ret;

    if(gc == NULL || !matchCache(gc, tag, character, fontFormatProperties, textColor, textBackColor))
    {
        gc = glyphCacheHead;
        while (gc)
        {
            if (matchCache(gc, tag, character, fontFormatProperties, textColor, textBackColor))
            {
                break;
            }
            gc = gc->next;
        }
    }

    if (gc)
    {
#ifdef COUNT_CACHE_HITS
        cacheHits++;
#endif
        if (gc != glyphCacheHead)
        {
            /* move found glyph to head of list to give an LRU style
               lookup cache */
            unlinkCacheEntry(gc);
            insertCacheEntry(gc);
        }

        gc->refCount++;

        if(gc->bitmap != INVALID_FM_MEM_TAG)
        {
            /* gc->glyph.bitmapData = fontManagerMemoryInterface->pfLockMoveable(gc->bitmap); */
            /* CQ 244446 Avoid CMM Usage for Glyph Cache */
            gc->glyph.bitmapData = gc->bitmap;
        }
        *rGlyph = &gc->glyph;

        ret = ERR_DAVINCI_OK;
    }
    else
    {
        ret = ERR_DAVINCI_FAILED;
    }

    return (ret);
}

int32_t daVinciFM_preProcess(FontTag tag, ULONG textColor, ULONG textBackColor, ULONG textMode)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *f = (Font*)tag;
    if(f->registeredFontEngine->fontEngine.pfPreprocess != NULL)
    {
        FONT_PREPROCESSING_DATA pd;
        pd.fontTag = (TAG) f->tag;
        pd.textColor = textColor;
        pd.textBackColor = textBackColor;
        pd.render_mode = (UBYTE)textMode;
    /*  purgeFontFromCache(f);*/
        ret = (f->registeredFontEngine->fontEngine.pfPreprocess)((void*)(&pd));
    }
    return ret;
}

/**
 * Find ( or create ) cache entry for a character and return in memory-locked form
 * to the caller.
 *
 * @param   tag         Font to match against.
 * @param   character   Unicode character to find. If the given character cannot
 *                      be found in the font a default "not-a-character" character
 *                      will be returned.
 * @param   pointSize   Point size to match. If the given font is non-scalable, the
 *                      implentation can perform one of 3 actions.
 *
 *                      1.  return match based on the point size of the given font.
 *                      2.  attempt to match with other installed font of the same
 *                          name/family as the given one.
 *                      3.  Generate a pseduo cache entry by getting the character
 *                          from the given font and scaling the bitmap.
 *                          Such dummy cache entries are bound against the originating
 *                          font.
 *
 * @param   style       Requested style flags for the glyph. If the underlying engine
 *                      for the given font is not vector based, or does not support
 *                      any of the styles requested, the engine can perform one
 *                      of the following actions.
 *
 *                      1. find/create a cache entry for the closest match ( the
 *                         definition of "closest" is implementation dependant.
 *                      2. Generate a pseduo cache entry and post process the bitmap
 *                         as much as possible.
 *
 * @param   rGlyph      Pointer to return result for matched glyph entry from the
 *                      internal cache. This structure, and it's related bitmap are
 *                      fixed in memory, and are persistant whilst there are any
 *                      references to it.
 *
 * @param   next        Next character.
 *
 * @param   xadv        Pointer to returned x advancement with kerning with
 *                      'next' character applied.
 *
 * @return  a status code I guess.
 */
int32_t daVinciFM_getGlyph(FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
                           ULONG textColor,
                           ULONG textBackColor,
                           Glyph **rGlyph,
                           uint16_t next,
                           int32_t *xadv )
{
    Font *f = (Font*)tag;
    int32_t ret = 0;
    int32_t cacheCharSize = 0;

    if( ( f == NULL ) || (fontFormatProperties == NULL)) return ERR_DAVINCI_BADPARAM;
    if ( rGlyph == NULL ) return ERR_DAVINCI_BADPARAM;

    DBG((CVR_FRQ, MOD_FON, "Get glyph fontFormatProperties->fontId=%d ",fontFormatProperties->fontId));
    ret = findCachedGlyph(tag, character, fontFormatProperties, rGlyph,textColor,textBackColor);

    if (ret != ERR_DAVINCI_OK)
    {
        /* CQ-245437 */
        Glyph localGlyph = { 0 };
        localGlyph.font_type = 0;/* Reset */
         DBG((CVR_FRQ, MOD_FON, "GLYPH is not cached"));
        ret = (f->registeredFontEngine->fontEngine.pfGetGlyph)( f->tag, character, fontFormatProperties, textColor, textBackColor, &localGlyph);
        if (ret == ERR_DAVINCI_OK)
        {
            localGlyph.font = tag;
            localGlyph.fontId = fontFormatProperties->fontId;

            if((localGlyph.encoding == GLYPH_WEIGHT_32) && (fontFormatProperties->edgeEffect.type == BORDER))
            {
                /*  Avoid caching for Truecolor Glyphs. */
                cacheCharSize = (localGlyph.pixelHeight * localGlyph.bytesPerScanline) * sizeof(uint32_t);

                *rGlyph= fontManagerMemoryInterface->pfAllocateStatic(sizeof(Glyph));
                if(*rGlyph !=NULL)
                {
                    memcpy((uint8_t *)*rGlyph, (uint8_t*)&localGlyph,sizeof(Glyph));

                    /* usually for space char, localGlyph.bitmapData will be NULL and cacheCharSize will be zero */
                    if(cacheCharSize > 0)
                    {

                        (*rGlyph)->bitmapData = fontManagerMemoryInterface->pfAllocateStatic(cacheCharSize);
                        if((*rGlyph)->bitmapData !=NULL)
                        {
                            memcpy( (uint8_t *)(*rGlyph)->bitmapData, (uint8_t *)localGlyph.bitmapData, cacheCharSize);
                        }
                        else
                        {
                             /* Memory for Bitmap is not allocated,hence free the Glyph */
                             fontManagerMemoryInterface->pfFreeStatic(*rGlyph );
                             ret = ERR_DAVINCI_NOMEM;
                        }
                    }
                }
                else
                    ret = ERR_DAVINCI_NOMEM;


                /* free the memory allocated for bordered char. */
                if((cacheCharSize > 0) && (NULL != localGlyph.bitmapData))
                {
                    free(localGlyph.bitmapData);
                    localGlyph.bitmapData = NULL;
                }
            }
            else
            {
                ret = addGlyphToCache(tag, character, fontFormatProperties->pointSize, fontFormatProperties->style, &localGlyph, rGlyph);
            }
        }

        if(ret != ERR_DAVINCI_OK || (*rGlyph) == NULL)
            return ERR_DAVINCI_GLYPH_NOT_FOUND;

        (*rGlyph)->rendered_bitmap = NULL;

    }

#if defined (GRAPHICS_GLYPH_CACHE_L1) && !defined (SCHIMA_COMPLEXSCRIPT_FONT_USED)
       else
        {
           findCachedBitmapGlyph(tag, character, fontFormatProperties->pointSize,  fontFormatProperties->style,
                                 textColor, textBackColor, &((*rGlyph)->rendered_bitmap),fontFormatProperties->fontId);
        }
#endif


    if(ret == ERR_DAVINCI_OK && xadv != NULL)
    {
        int32_t xkern = 0;
        if(f->registeredFontEngine->fontEngine.pfGetKerning != NULL && next != 0)
        {
            xkern = f->registeredFontEngine->fontEngine.pfGetKerning(f->tag, character, next);
        }

        /* TODO: Xadvance is not being updated properly by fontengine, When text edge effects are applied
        */
#if !defined (SCHIMA_COMPLEXSCRIPT_FONT_USED)
        if((*rGlyph)->edgeEffect.type)
        {
            *xadv = (*rGlyph)->pixelWidth + (*rGlyph)->xLeading + xkern;
        }
        else
#endif
        {
            *xadv = (*rGlyph)->xAdvance + xkern;
        }
    }
     DBG((CVR_FRQ, MOD_FON, "Get glyph (*rGlyph)->fontId=%d ",(*rGlyph)->fontId));
     DBG((CVR_FRQ, MOD_FON, "daVinciFM_getGlyph character=%x(*rGlyph)->xAdvance=%d *xadv=%d (*rGlyph)->xLeading=%d (*rGlyph)->edgeEffect.type=%d ret=%d",character,(*rGlyph)->xAdvance,*xadv,(*rGlyph)->xLeading,(*rGlyph)->edgeEffect.type,ret));

    return ( ret );
}

int32_t daVinciFM_getStringMetrics(FontTag tag, uint16_t *string, FontFormatProperties *fontFormatProperties,
                                                           uint32_t textColor,
                                                           uint32_t textBackColor,Glyph *stringGlyph)
{
    Font *f =   (Font*)tag;
    int32_t ret = ERR_DAVINCI_BADPARAM; /* error */

    if(f->registeredFontEngine->fontEngine.pfGetStringMetrics != NULL)
    {
        stringGlyph->font = tag;
        ret = (f->registeredFontEngine->fontEngine.pfGetStringMetrics)( f->tag, string,
                                                                      fontFormatProperties, textColor, textBackColor, stringGlyph);
    }
    else
    {
        ret = ERR_DAVINCI_NOT_SUPPORTED;
    }

    return ( ret );
}

int32_t daVinciFM_getStringGlyph(FontTag tag, uint16_t *string, FontFormatProperties *fontFormatProperties,
                                                      uint32_t fitWidth, uint16_t *suffix,
                                                      ULONG textColor,
                                                      ULONG textBackColor, Glyph **rGlyph,
                                                      uint16_t next, int32_t *xadv)
{
    Font *f                 =   (Font*)tag;
    int32_t ret = 0xff; /* error */
    int32_t cacheCharSize = 0;

    if ( f == NULL ) return ERR_DAVINCI_BADPARAM;
    if ( rGlyph == NULL ) return ERR_DAVINCI_BADPARAM;

    if (ret != ERR_DAVINCI_OK)
    {
        Glyph localGlyph ={0};
        if(f->registeredFontEngine->fontEngine.pfGetStringGlyph != NULL)
            ret = (f->registeredFontEngine->fontEngine.pfGetStringGlyph)( f->tag, string, fontFormatProperties, fitWidth, suffix, textColor, textBackColor, &localGlyph );
        if (ret == ERR_DAVINCI_OK)
        {
            localGlyph.font = tag;
            /*  This is bypassed for Panorama Font and memory is allocated here because no caching is possible */
            /*ret = addGlyphToCache(tag, string[0], pointSize, style, &localGlyph, rGlyph); This will be released in daVinciFM_releaseGlyph(Glyph * g) */
#ifdef WTLE_FONT_ENGINE_USED
            cacheCharSize = (localGlyph.pixelHeight * localGlyph.pixelWidth);
#else
            cacheCharSize = (localGlyph.pixelHeight * localGlyph.bytesPerScanline);

            if(localGlyph.encoding == GLYPH_WEIGHT_32)
            {
                cacheCharSize =  cacheCharSize * sizeof(uint32_t);
            }
#endif

            *rGlyph= fontManagerMemoryInterface->pfAllocateStatic(sizeof(Glyph));
            if(*rGlyph !=NULL)
            {
                memcpy((uint8_t *)*rGlyph, (uint8_t*)&localGlyph,sizeof(Glyph));
                if(cacheCharSize == 0)
                    return ERR_DAVINCI_OK;
                (*rGlyph)->bitmapData = fontManagerMemoryInterface->pfAllocateStatic(cacheCharSize);
                if((*rGlyph)->bitmapData !=NULL)
                {
#ifdef WTLE_FONT_ENGINE_USED
                unsigned short int i =0;
                unsigned char *inputByteArray = localGlyph.bitmapData;
                unsigned char *outputByteArray = (*rGlyph)->bitmapData;
                for(i = 0; i < (*rGlyph)->pixelHeight; i++)
                {
                    memcpy(outputByteArray, inputByteArray, (*rGlyph)->pixelWidth);
                    inputByteArray += (*rGlyph)->bytesPerScanline;
                    outputByteArray += (*rGlyph)->pixelWidth;
                }
                (*rGlyph)->bytesPerScanline = (*rGlyph)->pixelWidth;
#else
                    memcpy( (uint8_t *)(*rGlyph)->bitmapData, (uint8_t *)localGlyph.bitmapData, cacheCharSize);
#endif
                }
                else
                {
                     /* Memory for Bitmap is not allocated,hence free the Glyph */
                     fontManagerMemoryInterface->pfFreeStatic(*rGlyph );
                     ret = ERR_DAVINCI_NOMEM;
                }
                *xadv = (*rGlyph)->xAdvance;
            }
            else
                ret = ERR_DAVINCI_NOMEM;
        }
    }
    return ( ret );
}

int32_t daVinciFM_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontGlobalMetrics)
{
    Font *f = (Font*)tag;
    int32_t ret = ERR_DAVINCI_NOT_SUPPORTED;

    if(f->registeredFontEngine->fontEngine.pfGetFontMetrics != NULL)
    {
        ret = (f->registeredFontEngine->fontEngine.pfGetFontMetrics)(f->tag, pointSize, fontGlobalMetrics);
    }

    return ret;
}


/**
 * Release a reference to a glyph obtained by daVinciFM_getGlyph(), until all such references
 * have to be balanced by a release operation, the glyph will be locked in memory/cache.
 *
 * When there are no longer any references, the engine is free to move/flush the cache
 * entry.
 *
 * @param   g       Pointer to glyph structure returned by daVinciFM_getGlyph.
 *
 */
int32_t daVinciFM_releaseGlyph( Glyph *g )
{
    int32_t ret = ERR_DAVINCI_FAILED;

    if (g)
    {
        /* deference glyph->font to enable us to release the glyph from the fontengine */
        if (g->font)
        {
            Font *f = (Font *)g->font;

            if (f->registeredFontEngine)
            {
                ret = (f->registeredFontEngine->fontEngine.pfReleaseGlyph)( f->tag, g );
            }
        }

        if( (g->encoding == GLYPH_WEIGHT_32) && (g->edgeEffect.type == BORDER))
        {
            if(g->bitmapData != NULL)
            {
                    fontManagerMemoryInterface->pfFreeStatic(g->bitmapData);
            }
                fontManagerMemoryInterface->pfFreeStatic(g);
        }
        else
        {
            releaseGlyphInCache(g);
        }

    }

    return ( ret );
}

int32_t daVinciFM_releaseStringGlyph( Glyph *g )
{
    int32_t ret = ERR_DAVINCI_FAILED;


    if (g)
    {
        /* deference glyph->font to enable us to release the glyph from the fontengine */
        if (g->font)
        {
            Font *f = (Font *)g->font;

            if (f->registeredFontEngine)
            {


                ret = (f->registeredFontEngine->fontEngine.pfReleaseGlyph)( f->tag, g );

                if(g->bitmapData != NULL)
                {
                    fontManagerMemoryInterface->pfFreeStatic(g->bitmapData);
                }
                fontManagerMemoryInterface->pfFreeStatic(g);
            }
        }
    }

    return ( ret );
}

/**
 * Set up whilst a client connects to daVinciFM
 *
 * Register any font engines not already registered
 *
 * @return  Status code, OK/ERROR
 */
 extern int32_t WTLE_FontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);

int32_t daVinciFM_connectClient(void)
{
    int32_t ret=0;

    /* Register the known font engines (may be already registered, but that is OK) */


#ifdef WTLE_FONT_ENGINE_USED
    ret |= registerFontEngine(fontManagerMemoryInterface, WTLE_FontEngine_initialise);
#endif
#ifdef PANORAMAFONT_USED
    ret |= registerFontEngine(fontManagerMemoryInterface,  panoramaFontEngine_initialise);
#endif

    ret = registerFontEngine(fontManagerMemoryInterface, bitmapFontEngine_initialise);
#ifdef FONTFUSION_USED
    ret |= registerFontEngine(fontManagerMemoryInterface, bitstreamFontFusion_initialise);
#endif
    ret |= registerFontEngine(fontManagerMemoryInterface, corefont_initialise);
#ifdef BORAZONEFONT_USED
    /* BORAZONE-Balaguru - register the borazone font engine with DV3 */
    ret |= registerFontEngine(fontManagerMemoryInterface, borazoneFontEngine_initialise);
#endif
#ifdef  SINOTYPEFONT_USED
    ret |= registerFontEngine(fontManagerMemoryInterface, sinotypeFontEngine_initialise);
#endif
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
        ret |= registerFontEngine(fontManagerMemoryInterface,  schimaComplexScript_initialise);
#endif

#ifdef SCHIMA_SIMPLESCRIPT_FONT_USED
        ret |= registerFontEngine(fontManagerMemoryInterface,  schimaSimpleScript_initialise);
#endif




    return ( ret );
}

/**
 * Clear up after a client has disconnected from daVinciFM
 *
 * Remove all references to fonts registered by the current client, along with any
 * glyphs in the glyph cache created by the current client.
 *
 * @return  Status code, OK/ERROR  - possibly a new code DEFERRED or something
 *          to indicate potential success, but action to be taken later (IE
 *          a font has been flagged for removal when nobody references it )
 */
int32_t daVinciFM_disconnectClient(void)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *font = fontList;
    Font *tmpfont = NULL;
    Font *prev = NULL;
    RegisteredFontEngine *fe = fontEngineList;
    RegisteredFontEngine *tmp;
    RegisteredFontEngine *prev_fe = NULL;
    int32_t bEngineInUse;

    /* unregister fonts owned by the current client */
    while (font)
    {
        if (font->clientID == daVinciGLOB_CurrentClient())
        {
            tmpfont = font->next;

            /* unlink font from the registered fonts list */
            if (fontList == font)
            {
                fontList = font->next;
            }
            if (prev)
            {
                prev->next = font->next;
            }

            ret = removeFont( font->tag, font );

            font = tmpfont;
        }
        else
        {
            prev = font;
            font = font->next;
        }
    }

    /* unregister any font engines not referenced by fonts remaining in the cache */
    while (fe)
    {
        bEngineInUse = 0;
        /* If we have remaining registered fonts, don't free the font engine that can render them! */
        if (fontList)
        {
            font = fontList;
            while (font)
            {
                if (font->registeredFontEngine == fe)
                {
                    bEngineInUse = -1;
                    break;
                }
                font = font->next;
            }
        }
        if (bEngineInUse != -1)
        {
            if  (fe->fontEngine.pfShutDown() == ERR_DAVINCI_OK)
            {
                tmp = fe->next;
                if (prev_fe)
                {
                    prev_fe->next = fe->next;
                }
                if (fontEngineList == fe)
                {
                    fontEngineList = fe->next;
                }

                fontManagerMemoryInterface->pfFreeStatic(fe);

                fe = tmp;
            }
            else
            {
                prev_fe = fe;
                fe = fe->next;
            }
        }
        else
        {
            prev_fe = fe;
            fe = fe->next;
        }
    }

    return ( ret );
}

void *GUIMalloc(size_t size)
{
    return daVinciHEAP_allocate(size, DAVINCI_HEAP_USER_FONT_ENGINE);
}
void *GUIRealloc(void *ptr, size_t size)
{
    return daVinciHEAP_reallocate(ptr, size);
}
void GUIFree(void *ptr)
{
    daVinciHEAP_free(ptr);
}
/**
 * Obtain a reference to a font.
 *
 * This performs a lookup in an implementation defined manner, of the registered
 * fonts to find the one which best matches the given name, family and point size.
 *
 * A succesful call, will also increase the reference count of a font beyond that
 * performed by the glyph-cache - stopping the font from being removed later.
 *
 * It is neccesary to balance calls to this with the releaseFontReference call
 * below.
 *
 * @param   fontName        Unicode string representing font name to match.
 * @param   fontFamily      Unicode string representing font family name to match.
 * @param   pointSize       Font pointsize
 * @param   rTag            Pointer to return result for font reference type.
 * @param   rEncoding       Pointer to return result for glyph encoding for matched font.
 *
 * @return  status code.
 */

int32_t daVinciFM_getFontReferenceEx( uint16_t *fontName,  uint16_t *fontFamily, uint32_t pointSize,
                                    FontTag *rTag, GlyphEncoding *rEncoding,int8_t *fontMatchScore, uint8_t fontCharset, uint32_t fontStyle)
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    Font *font = fontList;
    Font *bestfitfont = NULL;
    int8_t  i=0;
    int8_t bestFitScore = 0;
    size_t storedLength = 0;
    size_t inLength = 0;
    int8_t score = 0;
    DBG((CVR_API, MOD_FON, "daVinciFM_getFontReferenceEx"));
    if(fontName != NULL)
    {
        while (font)
        {
            /* only match fonts owned by current client (or SYSTEM_CLIENT_ID) */
            if (font->clientID == daVinciGLOB_CurrentClient() ||
                font->clientID == SYSTEM_CLIENT_ID)
            {
                /*Look for the exact font Name match*/

                    score = compareFontName(fontName, font->fontName);

                    if(score != FONT_MATCH_NAME_EXACT)
                    {
                        /*Look for the partial font Name match*/
                        while (fontName[i] != 0x00)
                        {
                            i += 1;
                        }
                        inLength = i;
                        i = 0;

                        while (font->fontName[i] != 0x00)
                        {
                            i += 1;
                        }
                        storedLength =  i;
                        i = 0;

                        if ((score == inLength) || (score == storedLength))
                        {
                            score += FONT_MATCH_NAME_PARTIAL;
                        }
                    }

                 if (font->char_set == fontCharset)
                {
                    score += FONT_MATCH_CHARSET;
                }
                /* Looking for a non unicode font and we have a ANSI character set match */
                else if (!IsCharsetUnicode(fontCharset) && (font->char_set == CHARSET_ANSI))
                {
                    score += FONT_MATCH_ANSI_CHARSET;
                }
                /* Close character set match */
                else if ((IsCharset8Bit(font->char_set) && IsCharset8Bit(fontCharset))
                       ||(IsCharsetUnicode(font->char_set) && IsCharsetUnicode(fontCharset))
                        )
                {
                    score += FONT_MATCH_CLOSE_CHARSET;
                }
                /*Look for exact pointSize match*/
                if ( pointSize == font->pointSize )
                {
                    score += FONT_MATCH_POINTSIZE;
                }
                /*Look for scalable match if the pointSize dont match*/
                else if ( font->pointSize == 0 )
                {
                    score += FONT_MATCH_SCALABLE;
                }
                /*if both scalable font and exact pointSize font are not match check for nearest pointSize match */
                else
                {
                    int dps = pointSize - font->pointSize;
                    if(dps < 0)
                        dps = -dps + 1;
                    score -= dps;
                }
                /*Check for fontStyle match*/
                if ( fontStyle == font->fontStyle)
                {
                    score += FONT_MATCH_FONTSTYLE;
                }

                /* Stop looking if we have a perfect match */
                if (score >= FONT_PERFECT_MATCH)
                {
                   bestFitScore = score;
                   bestfitfont = font;
                   break;
                }
               /* Set this font as the best fit font if it has a higher score or if the score
                  matches the last best fit score but we have a closer point size match or if
                  we have not yet found a best fit font */
               else if (bestfitfont == NULL ||score > bestFitScore)
               {
                   bestfitfont = font;
                   bestFitScore = score;
               }
            }
            font = font->next;
        }

        if (!font)
        {
           if (bestfitfont)
           {
               font = bestfitfont;
           }
        }

        if (font)
        {
            *fontMatchScore = bestFitScore;
            *rTag = (FontTag)font;
            *rEncoding = font->encoding;
            ret = ERR_DAVINCI_OK;
        }
        else
        {
            ret = ERR_DAVINCI_NOFONT;
            DBG((CVR_ERR, MOD_FON, "<<daVinciFM_getFontReferenceEx failed:No fonts registered in the System to find the match"));
        }
    }
    else
    {
        ret = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_FON, "<<daVinciFM_getFontReferenceEx"));
    return ret;
}

int32_t daVinciFM_getExactMatchFontReference( FontData *fontData, FontTag *rTag,
                          GlyphEncoding *rEncoding, uint16_t **matchFontName)
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    Font *font = NULL;
    FONT_NAME_LIST *fontNameList = fontData->fontNames;
    uint16_t *fontName = NULL;
    DBG((CVR_API, MOD_FON, "daVinciFM_getExactMatchFontReference"));
    *matchFontName = NULL;
    *rTag = (FontTag)NULL;
    *rEncoding = NO_GLYPH;
    while(fontNameList != NULL)
    {
        fontName = daVinciHEAP_copyUnicodeString((uint16_t *)fontNameList->name);
        if(fontName == NULL)
        {
            DBG((CVR_API, MOD_FON, "daVinciHEAP_copyUnicodeString Failed No-Memory"));
            ret = ERR_DAVINCI_NOMEM;
            break;
        }
        for (font = fontList ; font != NULL ; font = font->next)
        {
            if (font->clientID == daVinciGLOB_CurrentClient() ||
                font->clientID == SYSTEM_CLIENT_ID)
            {
                if(compareFontName(fontName, font->fontName) != FONT_MATCH_NAME_EXACT)
                {
                    DBG((CVR_ERR, MOD_FON, "daVinciFM_getExactMatchFontReference-NameMissMatch"));
                    ret = ERR_DAVINCI_NOFONT;
                    continue;
                }
                if (font->char_set != fontData->charSet)
                {
                    DBG((CVR_ERR, MOD_FON, "daVinciFM_getExactMatchFontReference-charSetMissMatch"));
                    ret = ERR_DAVINCI_NOFONT;
                    continue;
                }
                if((fontData->pointSize != font->pointSize) && (font->pointSize != 0))
                {
                    DBG((CVR_ERR, MOD_FON, "daVinciFM_getExactMatchFontReference-pointSizeMissMatch"));
                    ret = ERR_DAVINCI_NOFONT;
                    continue;
                }
                *matchFontName = fontName ;
                *rEncoding = font->encoding;
                *rTag = (FontTag)font;
                ret = ERR_DAVINCI_OK;
                break;
            }
        }
        if (*matchFontName == NULL)
        {
            daVinciHEAP_free(fontName);
            fontNameList = fontNameList->next;
        }
        else
        {
            DBG((CVR_FRQ, MOD_FON," daVinciFM_getExactMatchFontReference:: Exact match found \n"));
            break;
        }
    }
    DBG((CVR_API, MOD_FON, "daVinciFM_getExactMatchFontReference-Exit ret =%x\n",ret));
    return ret;
}
/*To update the canvas font scriptlist with the scriptlist given by application*/
int32_t daVinciFM_mapScripts(DavinciFont* font, int32_t* scriptList, int32_t size)
{
    int32_t rc = ERR_DAVINCI_OK;
    if( size != font->scriptList.listSize)
    {
        if(font->scriptList.scriptIDList != NULL)
        {
            daVinciHEAP_free(font->scriptList.scriptIDList);
            font->scriptList.scriptIDList = NULL;
        }
        font->scriptList.scriptIDList = (int32_t *)daVinciHEAP_allocate(sizeof(int32_t)*size, DAVINCI_HEAP_USER_STRUCT_FONT);
    }
    if(font->scriptList.scriptIDList != NULL)
    {
        font->scriptList.listSize = size;
        memcpy(font->scriptList.scriptIDList, scriptList, size*(sizeof(int32_t)));
    }
    else
    {
        DBG((CVR_ERR, MOD_FON,  "daVinciFM_mapScripts(), font->scriptList.scriptIDList is NULL for size[%d]", sizeof(int32_t)*size));
        rc = ERR_DAVINCI_NOMEM;
    }
    return rc;
}

/*Max number of scalable fonts supported in Panorama*/
uint16_t daVinciFM_getMaxNumberOfScalableFonts(void)
{
    return GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS;
}

/*To get the script ID for the given isostring*/
int32_t daVinciFM_getScriptId(uint8_t* isoString, uint32_t *scriptId)
{
    int32_t tag = 0, scriptIndex = 0;
    tag = DV3MakeTag(isoString[0],isoString[1],isoString[2],isoString[3]);
    DBG((CVR_MJR, MOD_FON,  "daVinciFM_getScriptId(), isoString =%c%c%c",isoString[0],isoString[1],isoString[2]));
    while(scriptIndex < (sizeof(scriptTagArray)/sizeof(FontScript)))
    {
        if(scriptTagArray[scriptIndex].tag == tag)
        {
             *scriptId = scriptTagArray[scriptIndex].scriptId;
             break;
        }
        scriptIndex++;
        *scriptId = DV3_SCR_DEFAULT;
    }
    DBG((CVR_MJR, MOD_FON,  "daVinciFM_getScriptId(), *scriptId =%d",*scriptId));
    return ERR_DAVINCI_OK;
}

/*To update fontengine scriptlist with the canvas font scriptlist*/
int32_t  daVinciFM_mapScriptsToFonts(DavinciFontList dvFontList)
{
    int32_t ret = ERR_DAVINCI_OK;
    int32_t fontIndex = 0;
    DavinciFontList davinciFontList = dvFontList;
    Font *nativefontTag = NULL;
    if(davinciFontList.fonts[0] != NULL && davinciFontList.listSize != 0)
    {
        nativefontTag = (Font*)davinciFontList.fonts[0]->nativeFont;
        /*clear the previous mapped script list to fonts*/
        if(nativefontTag->registeredFontEngine->fontEngine.pfClearFontScriptMaps != NULL)
        {
            ret = (nativefontTag->registeredFontEngine->fontEngine.pfClearFontScriptMaps)( );
        }
        for(fontIndex=0; fontIndex < davinciFontList.listSize; fontIndex++)
        {
            if(davinciFontList.fonts[fontIndex] != NULL)
            {
                nativefontTag = (Font*)davinciFontList.fonts[fontIndex]->nativeFont;
                if(nativefontTag->registeredFontEngine->fontEngine.pfMapFontToScripts != NULL)
                {
                    /*map the new font script list to fontengine*/
                    ret = (nativefontTag->registeredFontEngine->fontEngine.pfMapFontToScripts)(nativefontTag->tag,&(davinciFontList.fonts[fontIndex]->scriptList));
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_FON,  "daVinciFM_mapScriptsToFonts(), davinciFontList->fonts[fontIndex]  is NULL"));
                ret = ERR_DAVINCI_BADPARAM;
            }
        }
    }
    return ret;
}

/*if application doesn't map the scripts to font,map the default script id to the font*/
int32_t daVinciFM_updateDefaultFontScriptIDList(DavinciFont *font)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *nativefontTag = (Font*)font->nativeFont;
    if(font->scriptList.listSize == 0)
    {
        if(font->scriptList.scriptIDList == NULL)
        {
            font->scriptList.scriptIDList = (int32_t *)daVinciHEAP_allocate(sizeof(int32_t), DAVINCI_HEAP_USER_STRUCT_FONT);
        }

        if(font->scriptList.scriptIDList != NULL)
        {
            if(nativefontTag->registeredFontEngine->fontEngine.pfDefGetScriptID != NULL)
            {
                font->scriptList.scriptIDList[0] = nativefontTag->registeredFontEngine->fontEngine.pfDefGetScriptID(nativefontTag->tag);
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_FON,  "daVinciFM_updateDefaultFontScriptIDList(), font->scriptList.scriptIDList is NULL"));
            ret = ERR_DAVINCI_BADPARAM;
        }
        font->scriptList.listSize = 1;
    }
    return ret;
}

/*To clear the previous mapped script list in fontengine*/
int32_t daVinciFM_clearFontScriptMaps(DavinciFontList dvFontList)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *nativefontTag = NULL;
    if(dvFontList.fonts != NULL && dvFontList.fonts[0] != NULL)
    {
        nativefontTag = (Font*)dvFontList.fonts[0]->nativeFont;
    }
    else
    {
        DBG((CVR_ERR, MOD_FON,  "daVinciFM_clearFontScriptMaps input parameter is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }
    if(nativefontTag->registeredFontEngine->fontEngine.pfClearFontScriptMaps != NULL)
    {
        ret = (nativefontTag->registeredFontEngine->fontEngine.pfClearFontScriptMaps)( );
    }
    return ret;
}

/* ============================================= */

int32_t daVinciFM_getMaxAscentAndDecent(FontTag tag, uint16_t pointSize, uint32_t *ascender, uint32_t *decender)
{
    Font *f =   (Font*)tag;
    int32_t ret = ERR_DAVINCI_BADPARAM;

    if ( f == NULL ) return ERR_DAVINCI_BADPARAM;
    if(f->registeredFontEngine->fontEngine.pfGetMaxAscentAndDecent != NULL)
    {
        ret = (f->registeredFontEngine->fontEngine.pfGetMaxAscentAndDecent)( f->tag,
                                                                             pointSize,
                                                                             ascender,
                                                                             decender);
    }
    return ret;
}


int32_t daVinciFM_setFontProperties(FontTag tag, FontFormatProperties *fontFormatProperties)
{
    Font *f =   (Font*)tag;
    int32_t ret = ERR_DAVINCI_OK;

    if ( f == NULL || fontFormatProperties == NULL)
    {
        DBG((CVR_ERR, MOD_FON, "daVinciFM_setFontProperties tag or fontFormatProperties is null"));
        return ERR_DAVINCI_BADPARAM;
    }
    if(f->registeredFontEngine->fontEngine.pfSetFontProperties != NULL)
    {
        ret = (f->registeredFontEngine->fontEngine.pfSetFontProperties)( f->tag, fontFormatProperties);
        DBG((CVR_FRQ, MOD_FON, "daVinciFM_setFontProperties ret=%d", ret));
    }
    return ret;
}

/* Update the Font to Script Map using the nativeFont reference*/
int32_t daVinciFM_updateDV3ScriptToFontMap(FontTag nativeFont)
{
    int32_t ret = ERR_DAVINCI_OK;
    int32_t scriptId = 0;
    Font *font = NULL;
    font = (Font*)nativeFont;
    DBG((CVR_API, MOD_FON, "daVinciFM_updateDV3ScriptToFontMap-Entry"));
    if(font == NULL)
    {
        DBG((CVR_ERR, MOD_FON,  "daVinciFM_updateDV3ScriptToFontMap input parameter is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }
    if(font->registeredFontEngine->fontEngine.pfDefGetScriptID != NULL)
    {
        scriptId = font->registeredFontEngine->fontEngine.pfDefGetScriptID(font->tag);
        updateDV3ScriptToFontMap(font,scriptId);
    }
    else
    {
        DBG((CVR_ERR, MOD_FON,  "pfDefGetScriptID is NULL"));
        ret = ERR_DAVINCI_NOT_SUPPORTED;
    }
    DBG((CVR_API, MOD_FON, "daVinciFM_updateDV3ScriptToFontMap-Exit ret =%x\n",ret));
    return ret;
}

/* Update the Font to Script Map with the given Font reference and script Id*/
static int32_t updateDV3ScriptToFontMap(Font* font, int32_t scriptId)
{
    int32_t indx=0;
    int32_t ret = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_FON, "updateDV3ScriptToFontMap-Entry"));
    /*Check for the matching script Id in the existing list. If match is found, replace the existing font with new font*/
    do
    {
        if(indx ==0 && dv3ScriptToFontMap[indx].font == NULL)
        {
            dv3ScriptToFontMap[indx].font = font;
            dv3ScriptToFontMap[indx].scriptId = scriptId;
            return ret;
        }
        else
        {
            if(dv3ScriptToFontMap[indx].scriptId == scriptId)
            {
                dv3ScriptToFontMap[indx].font = font;
                DBG((CVR_API, MOD_FON, "updateDV3ScriptToFontMap-Exit ret =%x\n",ret));
                return ret;
            }
            indx++;
            if(indx == GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS)
            {
                DBG((CVR_ERR, MOD_FON, "updateDV3ScriptToFontMap: Max number of fonts exceeded-Exit ret =%x\n",ret));
                return ERR_DAVINCI_FAILED;
            }
        }
    }while(dv3ScriptToFontMap[indx].font != NULL);
    dv3ScriptToFontMap[indx].font = font;
    dv3ScriptToFontMap[indx].scriptId = scriptId;
    DBG((CVR_API, MOD_FON, "updateDV3ScriptToFontMap-Exit ret =%x\n",ret));
    return ret;
}

/* Update Panorama Font To Script Map with the Graphics List*/
int32_t  daVinciFM_mapScriptsToFontsFromDV3List(void)
{
    int32_t ret = ERR_DAVINCI_OK;
    int32_t indx=0;
    DavinciFontScript dummyScriptList = {0};
    DBG((CVR_API, MOD_FON, "daVinciFM_mapScriptsToFontsFromDV3List-Entry"));
    dummyScriptList.listSize=1;
    while(indx < GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS && dv3ScriptToFontMap[indx].font != NULL)
    {
        dummyScriptList.scriptIDList = &(dv3ScriptToFontMap[indx].scriptId); /*Creating a dummy DavinciFontScript structure in order to use the existing interface*/
        if(dv3ScriptToFontMap[indx].font->registeredFontEngine->fontEngine.pfMapFontToScripts != NULL)
        {
            ret = (dv3ScriptToFontMap[indx].font->registeredFontEngine->fontEngine.pfMapFontToScripts)(dv3ScriptToFontMap[indx].font->tag,&dummyScriptList);
        }
        indx++;
    }
    DBG((CVR_API, MOD_FON, "daVinciFM_mapScriptsToFontsFromDV3List-Exit ret =%x\n",ret));
    return ret;
}

/* Remove the Font reference from the Graphics Font to Script Map, while unregistering*/
static int32_t removeFontFromDV3ScriptFontMap(Font* font)
{
    int32_t ret = ERR_DAVINCI_OK;
    int32_t indx=0;
    int32_t shiftArrayContentsFlag = 0;
    DBG((CVR_API, MOD_FON, "removeFontFromDV3ScriptFontMap-Entry"));
    /* Search for the font to be removed. When found, remove the font and shift the array contents up*/
    while(indx < (GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS - 1) && dv3ScriptToFontMap[indx].font != NULL)
    {
        if(dv3ScriptToFontMap[indx].font == font || shiftArrayContentsFlag == 1)
        {
            dv3ScriptToFontMap[indx].font = dv3ScriptToFontMap[indx+1].font;
            dv3ScriptToFontMap[indx].scriptId = dv3ScriptToFontMap[indx+1].scriptId;
            shiftArrayContentsFlag=1;
        }
        indx++;
    }

    if(indx == (GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS -1) && dv3ScriptToFontMap[indx].font != NULL)
    {
        if(dv3ScriptToFontMap[indx].font == font)
        {
            dv3ScriptToFontMap[indx].font = 0;
            dv3ScriptToFontMap[indx].scriptId = 0;
        }
    }
    DBG((CVR_API, MOD_FON, "removeFontFromDV3ScriptFontMap-Exit ret =%x\n",ret));
    return ret;
}

int32_t davinciFM_setUnicodeRange(DavinciFont * font, DavinciFontUnicodeRangeInfo unicodeRangeInfo)
{
    int32_t ret = ERR_DAVINCI_OK;
    Font *nativefontTag = NULL;
    DBG((CVR_API, MOD_FON, "davinciFM_setUnicodeRange-Entry"));
    if(font != NULL )
    {
        nativefontTag = (Font*)font->nativeFont;
        if(nativefontTag->registeredFontEngine->fontEngine.pfSetUnicodeRangeFont != NULL)
        {
            ret = (nativefontTag->registeredFontEngine->fontEngine.pfSetUnicodeRangeFont)(nativefontTag->tag, unicodeRangeInfo);
        }
    }
    DBG((CVR_API, MOD_FON, "davinciFM_setUnicodeRange-Exit ret =%x\n",ret));
    return ret;
}



int32_t daVinciFM_GetGlyphIndexesForItem(FontTag tag,TextItemTag item,int32_t pointsize)
{
	int32_t ret = ERR_DAVINCI_OK;
	Font *nativefontTag = (Font*)tag;
	if(nativefontTag != NULL)
	{
        if(nativefontTag->registeredFontEngine->fontEngine.pfGetGlyphIndexes != NULL)
        {
            ret = (nativefontTag->registeredFontEngine->fontEngine.pfGetGlyphIndexes)(nativefontTag->tag,item,pointsize);
        }
	}
    else
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, "daVinciFM_GetGlyphIndexesForItem invalid input params"));
    }
    return ret;
}

int32_t daVinciFM_getFontId(FontTag tag, int32_t*fontId)
{
    Font *nativefontTag = (Font*)tag;
    int32_t ret =ERR_DAVINCI_OK;
    if(nativefontTag != NULL && fontId != NULL)
    {
        *fontId=0x7f;/*initialising with unused value*/
        if(nativefontTag->registeredFontEngine->fontEngine.pfGetFontId != NULL)
		ret = (nativefontTag->registeredFontEngine->fontEngine.pfGetFontId)(nativefontTag->tag,fontId);
    }
    else
    {
        ret = ERR_DAVINCI_BADPARAM;
    }
    return ret;
}

static Font* getFont(FontTag tag)
{
    Font *temp = fontList;
    Font *retFont = NULL;

    while (temp)
    {
        if ((temp->tag == tag) && (temp->clientID == daVinciGLOB_CurrentClient()))
        {
            retFont = temp;

            break; /* out of the while loop */
        }
        else
        {
            temp = temp->next;
        }
    }

    return retFont;
}

int32_t daVinciFM_LinkUnlinkFont(FontTag tag, BOOLEAN unLinkFlag)
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    Font * font = NULL;

    DBG((CVR_API, MOD_FON, "ENTRY daVinciFM_LinkUnlinkFont"));

    font = getFont(tag);

    if(NULL != font)
    {
        font->isUnLinked = unLinkFlag;
        DBG((CVR_MJR, MOD_FON, "daVinciFM_LinkUnlinkFont font[0x%X] isUnLinked[%d]\n", font, font->isUnLinked));

        ret = ERR_DAVINCI_OK;
    }
    else
    {
        DBG((CVR_ERR, MOD_FON, "daVinciFM_LinkUnlinkFont tag[%x] is not available\n", tag));
        ret = ERR_DAVINCI_NOFONT;
    }

    DBG((CVR_API, MOD_FON, "EXIT daVinciFM_LinkUnlinkFont ret =%x\n",ret));
    return ret;
}

/**
 * Updates the mapping scripts to fonts in fontengine.
 *
 * Function Name : daVinciFM_UpdateFontScriptList
 * Description      : It updates the mapping scripts to fonts in DV3 and the same is updated in fontengine also for the given list of fontnames.
 *
 * @param   fontNameList      list of fontnames
 *
 * @return  status code.
*/
int32_t daVinciFM_UpdateFontScriptList(FONT_NAME_LIST * fontNameList)
{
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_FON, "ENTRY daVinciFM_UpdateFontScriptList: "));
    if(fontNameList)
   {
        int8_t index = 0;
        uint8_t totalNumberOfFontsMapped = 0;
        for(; fontNameList ; index++ )
        {
            if(fontNameList->name != NULL)
            {
                uint16_t fontFamily[1] = {0};
                uint32_t pointSize = 0; /* only Scalable fonts*/
                FontTag fontTag = 0;
                GlyphEncoding rEncoding = 0;
                uint32_t fontType = 0;

                status = daVinciFM_getFontReference( fontNameList->name, fontFamily, pointSize, &fontTag, &rEncoding );
                if(status == ERR_DAVINCI_OK)
                {
                    fontType = getFontType(fontTag);
                    if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
                    {
                        /*Updating font with scripts in DV3*/
                        int32_t status = daVinciFM_updateDV3ScriptToFontMap(fontTag);
                        if(status == ERR_DAVINCI_OK)
                        {
                            totalNumberOfFontsMapped++;
                            DBG((CVR_MJR, MOD_FON,"daVinciFM:  index %d. fontType %d   mapped to DV3", index, fontType));
                        }
                        else
                        {
                            DBG((CVR_WRN, MOD_FON,"daVinciFM:  index %d. fontType %d   mapping to DV3 Falied!!!, status 0X%X ", index, fontType, status));
                        }
                    }
                    else
                    {
                        DBG((CVR_WRN, MOD_FON,"daVinciFM:  index %d. fontType %d   Not mapped!!!, since it is not a complex script font type ", index, fontType));
                    }
                }
                else
                {
                    DBG((CVR_WRN, MOD_FON,"daVinciFM:  index %d.    Not mapped!!!, since could not find a font reference, status 0X%X", index, status));
                }
            }
            fontNameList = fontNameList->next;
        }
        if(totalNumberOfFontsMapped)
        {
            /*Updating font with scripts in fontengine*/
            daVinciFM_mapScriptsToFontsFromDV3List();
            status = ERR_DAVINCI_OK;
            DBG((CVR_MJR, MOD_FON,"daVinciFM: Total Number of fonts mapped with fontengine %d: status = %d", totalNumberOfFontsMapped, status));
        }
        else
        {
            status = ERR_DAVINCI_NO_ACTION;
            DBG((CVR_MJR, MOD_FON,"daVinciFM:  No need to map fonts with fontengine: status = %d", status));
        }
    }
    else
    {
        status = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON,	"Invalid fontNameList  status %d",  status));
    }
    DBG((CVR_API, MOD_FON, "EXIT daVinciFM_UpdateFontScriptList status =0X%X\n",status));
    return status;
}


