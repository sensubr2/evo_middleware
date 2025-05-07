/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciFM.h,v 1.2 2004/12/15 12:33:18 steve Exp $

*************************************************************************** */

#ifndef __daVinciFM_h__
#define __daVinciFM_h__

#include "davinci2d.h"
/* ***************************************************************************

  Font Manager Memory Interface

*************************************************************************** */

/**
 * Type representing a moveable block of memory.
 */
typedef void *FM_MEM_TAG;

/**
 * Value for a FM_MEM_TAG which is invalid.
 */
#define INVALID_FM_MEM_TAG      ((void*)0)

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Allocate a block of fixed memory.
 *
 * @param   size        Size of block to allocate (in bytes).
 * @return  pointer to static block or NULL on error.
 */
typedef void *(*FM_MEM_ALLOCATE_STATIC)( int32_t size );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      ReAllocate a block of fixed memory to a new size
 *
 * @param   base        Original block to resize (or NULL)
 * @param   newsize     byte size requested
 * @return  pointer to new-static block or NULL on error.
 */
typedef void *(*FM_MEM_REALLOCATE_STATIC)( void *base, int32_t size );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Free a static memory block.
 *
 * @param   base        block to remove.
 * @return  Nothing
 */
typedef void (*FM_MEM_FREE_STATIC)( void *base );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Allocate a moveable memory block. These blocks are referenced
 *      by a unique, persistant tag. The manager may move memory around
 *      to reduce fragmentation. When using a block it must be locked,
 *      edited, then unlocked.
 * @param   size        Byte size of new block.
 * @return  Either a unique tag for the new block, or INVALID_FM_MEM_TAG
 *          on error.
 */
typedef FM_MEM_TAG(*FM_MEM_ALLOCATE_MOVEABLE)( int32_t size );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Release a dynamic memory block. If the block is currently locked
 *      it will not be released.
 * @param   t       mem block handle to release.
 * @return  nothing.
 */
typedef void(*FM_MEM_FREE_MOVEABLE)( FM_MEM_TAG t );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Lock a dynamic memory block in place and return the absolute
 *      memory pointer.
 *
 *      Memory will not be moved until unlocked. The lock/unlock cycle
 *      is reference counted so calls to unlock must balance lock.
 *
 * @param   t       mem block handle to lock
 * @return  Pointer to data, or NULL on error.
 */
typedef void*(*FM_MEM_LOCK_MOVEABLE)( FM_MEM_TAG t );

/**
 * Function prototype for the FontManagerMemoryInterface (below):
 *
 *      Undo a lock operation,
 *
 *      Memory will not be moved until unlocked. The lock/unlock cycle
 *      is reference counted so calls to unlock must balance lock.
 *
 * @param   t       mem block handle to unlock
 * @return  nothing.
 */
typedef void(*FM_MEM_UNLOCK_MOVEABLE)( FM_MEM_TAG t );


/**
 * An  reference to a particular TextItem.
 */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t    TextItemTag;
#else
typedef uint32_t    TextItemTag;
#endif /* ENABLE_LP64_SUPPORT */


/**
 * Structure defining the memory interface used by the font manager.
 */
typedef struct tagFontManagerMemoryInterface
{
    FM_MEM_ALLOCATE_STATIC      pfAllocateStatic;
    FM_MEM_REALLOCATE_STATIC    pfReAllocateStatic;
    FM_MEM_FREE_STATIC          pfFreeStatic;
    FM_MEM_ALLOCATE_MOVEABLE    pfAllocateMoveable;
    FM_MEM_FREE_MOVEABLE        pfFreeMoveable;
    FM_MEM_LOCK_MOVEABLE        pfLockMoveable;
    FM_MEM_UNLOCK_MOVEABLE      pfUnLockMoveable;
} FontManagerMemoryInterface;

/* ***************************************************************************

  Font Engine

*************************************************************************** */

/**
 * FONT_STYLE_xxx constants, logically OR'd together to describe look of glyphs
 */


/*make tag using isostring*/
#define DV3MakeTag(t1, t2, t3, t4) ( (((int32_t)t1 & 0xff) << 24) | \
                                    (((int32_t)t2 & 0xff) << 16) | \
                                    (((int32_t)t3 & 0xff) << 8) | \
                                    (((int32_t)t4 & 0xff) ))


/*DV3 Script id values are in sync with panorama Script id values*/
typedef enum {
     DV3_SCR_NONE   = 0xFF	,
     DV3_SCR_ARABIC =  0	,
     DV3_SCR_ARMENIAN		,
     DV3_SCR_BALINESE		,
     DV3_SCR_BENGALI		,
     DV3_SCR_BOPOMOFO		,
     DV3_SCR_BRAILLE		,
     DV3_SCR_BUGINESE		,
     DV3_SCR_BUHID			,
     DV3_SCR_BYZANTINE_MUSIC,
     DV3_SCR_CANADIAN		,
     DV3_SCR_CHEROKEE		,
     DV3_SCR_CJK			,
     DV3_SCR_COPTIC			,
     DV3_SCR_CYRILLIC		,
     DV3_SCR_DEFAULT		,
     DV3_SCR_DEVANAGARI		,
     DV3_SCR_ETHIOPIC		,
     DV3_SCR_GEORGIAN		,
     DV3_SCR_GLAGOLITIC		,
     DV3_SCR_GREEK			,
     DV3_SCR_GUJARATI		,
     DV3_SCR_GURMUKHI		,
     DV3_SCR_JAMO			,
     DV3_SCR_HANGUL			,
     DV3_SCR_HANUNOO		,
     DV3_SCR_HEBREW			,
     DV3_SCR_HIRAGANA		,
     DV3_SCR_KANNADA		,
     DV3_SCR_KATAKANA		,
     DV3_SCR_KHMER			,
     DV3_SCR_LAO			,
     DV3_SCR_LATIN			,
     DV3_SCR_LIMBU			,
     DV3_SCR_MALAYALAM		,
     DV3_SCR_MONGOLIAN		,
     DV3_SCR_MYANMAR		,
     DV3_SCR_NKO			,
     DV3_SCR_OGHAM			,
     DV3_SCR_ORIYA			,
     DV3_SCR_PHAG			,
     DV3_SCR_PHOENICIAN		,
     DV3_SCR_PRIVATE		,
     DV3_SCR_RUNIC			,
     DV3_SCR_SINHALA		,
     DV3_SCR_SYLOTI			,
     DV3_SCR_SYRIAC			,
     DV3_SCR_TAGALOG		,
     DV3_SCR_TAGBANWA		,
     DV3_SCR_TAILE			,
     DV3_SCR_TAILU			,
     DV3_SCR_TAMIL			,
     DV3_SCR_TELUGU			,
     DV3_SCR_THAANA			,
     DV3_SCR_THAI			,
     DV3_SCR_TIBETAN		,
     DV3_SCR_TIFINAGH		,
     DV3_SCR_YI				,

     DV3_MAX_OTF_SCRIPT_ID

}DV3ScriptName;



/**
 * A "Glyph" entry describes a character from a font. This structure is used within
 * the font cache - and passed out to the caller. Internally, usages above the API
 * are reference counted, when the count hits 0, the entry may be flushed from the
 * cache.
 */
typedef struct tagGlyph
{
    /* internal data - reference counting etc - not documented yet */

    /* public */
    FontTag         font;                   /* Tag of the font which actually generated this glyph */
    uint16_t        character;              /* unicode character being represented */
    GlyphEncoding   encoding;               /* encoding of glyph data */
    FontStyleFlags  style;                  /* style of glyph */
    uint32_t        pointSize;              /* point size of font */
    int32_t         yLeading;               /* pixel Y leading ( number of blank Ypixels before text line - not included in the glyph bitmap ) */
    int32_t         yAscent;                /* y ascent ( number of Y scanlines in the Bitmap which are above the "baseline" ) */
    int32_t         yDescent;               /* y descent ( number of Y scanlines in the Bitmap which are below the baseline ) */
    int32_t         yTrailing;              /* y trailing ( number of blank Y pixels after a line of text, not included in the glyph bitmap ) */
    int32_t         xLeading;               /* x leading ( number of blank X pixels before a glyph, not included in the glyph bitmap ) */
    int32_t         xAdvance;               /* x displacement for character not necessarily the same as pixel width of the bitmap */
    int32_t         pixelWidth;             /* width in pixels of the stored bitmap */
    int32_t         pixelHeight;            /* height in pixels of the stored bitmap */
    int32_t         bytesPerScanline;       /* bytes per scanline in bitmap data */
    uint8_t         *bitmapData;            /* pointer to bitmap data (depends on encoding) */
    uint8_t         antialiasingMode;       /* If engine supports antialising internally.*/
    uint32_t        textColor;
    uint32_t        textBackColor;
    uint32_t        font_type;
    void * rendered_bitmap;
    TextEdgeEffectProperties edgeEffect;
	int32_t fontId;
} Glyph;

typedef struct tagFontScript
{
    int32_t  tag;
    int32_t  scriptId;
}FontScript;

#define PI_SCALED 314 /* 3.141 x 100, for accuracy*/
#define SCALE_FACTOR 100




/* ************************************************************************ */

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
extern int32_t daVinciFM_initialise( FontManagerMemoryInterface *memoryInterface );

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
extern int32_t daVinciFM_registerFont(  uint16_t *fontName, uint16_t *fontFamily,
                                        void *fontData, uint32_t fontDataLen,
                                        int32_t isFlashFileData, FontTag *rTag ,uint8_t char_set, uint32_t font_type, uint32_t fontStyle);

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
extern int32_t daVinciFM_unRegisterFont( FontTag tag );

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
 * @param   rEncoding       Pointer to return result for glyph encoding used by matched font
 *
 * @return  status code.
 */
extern int32_t daVinciFM_getFontReference(uint16_t *fontName, uint16_t *fontFamily, uint32_t pointSize,
                                          FontTag *rTag, GlyphEncoding *rEncoding );

/**
 * Decrease reference count on a font.
 *
 * Called in balance to daVinciFM_getFontReference() when the calling module no longer
 * wants to keep this font alive.
 *
 * @param   tag     Font tag no longer bound against by caller.
 * @return  a status code.
 */
extern int32_t daVinciFM_releaseFontReference( FontTag tag );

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
 *                      'next' character applied (optional).
 *
 * @return  a status code I guess.
 */
extern int32_t daVinciFM_getGlyph(FontTag tag, uint16_t character,
                                  FontFormatProperties *fontFormatProperties,
                                  ULONG textColor,
                                  ULONG textBackColor,
                                  Glyph **rGlyph, uint16_t next, int32_t *xadv);

extern int32_t daVinciFM_getStringMetrics(FontTag tag, uint16_t *string,
                                                           FontFormatProperties *fontFormatProperties, uint32_t textColor,
                                                           uint32_t textBackColor,Glyph *stringGlyph);


extern int32_t daVinciFM_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontGlobalMetrics);

/**
 * Release a reference to a glyph obtained by daVinciFM_getGlyph(), until all such references
 * have be balanced by a release operation, the glyph will be locked in memory/cache.
 *
 * When there are no longer any references, the engine is free to move/flush the cache
 * entry.
 *
 * @param   g       Pointer to glyph structure returned by daVinciFM_getGlyph.
 *
 */
extern int32_t daVinciFM_releaseGlyph( Glyph *g );

/**
 * Set up whilst a client connects to daVinciFM
 *
 * Register any font engines not already registered
 *
 * @return  Status code, OK/ERROR
 */
extern int32_t daVinciFM_connectClient(void);
extern int32_t daVinciFM_getStringGlyph(FontTag tag, uint16_t *string, FontFormatProperties *fontFormatProperties,
							uint32_t fitWidth,
							uint16_t *suffix,
							ULONG textColor,
							ULONG textBackColor,
							Glyph **rGlyph,
							uint16_t next,
							int32_t *xadv);
extern int32_t daVinciFM_releaseStringGlyph( Glyph *g );
extern int32_t daVinciFM_preProcess(FontTag tag, ULONG textColor, ULONG textBackColor,
                            ULONG textMode);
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
extern int32_t daVinciFM_disconnectClient(void);


/**
 *
 *  Function Name : daVinciFM_GetFontCharacterEncoding
 *
 *  Description   : API to get Character Encoding type of the font
 *
 *  @param 	font 		Pointer to DavinciFont
 *
 *  @param    result 	Pointer to return result that holds 1 byte character encoding value.
 *
 *  @return	Returns appropriate Davinci Error Code
 *			ERR_DAVINCI_BADPARAM/ERR_DAVINCI_OK
 *
 */

extern int32_t daVinciFM_GetFontCharacterEncoding(FontTag fonttag, uint8_t *result);

/* Structure FontEngineInterfaceGlyph is used to communicate with Sinotype Font Engine */
typedef struct tag_FontEngineInterfaceGlyph
{
      uint16_t                character;        /* I/P unicode character being represented */
      uint32_t                pixelSizeW;       /* I/P width in pixel of font */
      uint32_t                pixelSizeH;       /* I/P height in pixel of font */
      int32_t                 asciiID;          /* I/P which set of English characters used */
      int32_t                 cacheChar;        /* I/P if the character cache is cached (1, use cache; 0, don't use cache) */
      int32_t                 charEffect;       /* I/P character effect parameter (usually set to 1) */
      int32_t                 yLeading;         /* O/P pixel Y leading ( number of blank Ypixels before text line - not included in the glyph bitmap ) */
      int32_t                 yAscent;          /* O/P y ascent ( number of Y scanlines in the Bitmap which are above the "baseline" ) */
      int32_t                 yDescent;         /* O/P y descent ( number of Y scanlines in the Bitmap which are below the baseline ) */
      int32_t                 yTrailing;        /* O/P y trailing ( number of blank Y pixels after a line of text, not included in the glyph bitmap ) */
      int32_t                 xLeading;         /* O/P x leading ( number of blank X pixels before a glyph, not included in the glyph bitmap ) */
      int32_t                 xAdvance;         /* O/P x displacement for character not necessarily the same as pixel width of the bitmap */
      int32_t                 pixelRectW;       /* O/P width in pixels of the drawing rectangle */
      int32_t                 pixelRectH;       /* O/P height in pixels of the drawing rectangle */
      uint8_t                 * bitmapData;     /* O/P pointer to bitmap data */
      uint8_t                 antialiasingMode; /* O/P for future use*/
} FontEngineInterfaceGlyph;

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
 * @param   rEncoding       Pointer to return result for glyph encoding used by matched font
 *
 * @return  status code.
 */
extern int32_t daVinciFM_getFontReferenceEx(uint16_t *fontName, uint16_t *fontFamily, uint32_t pointSize,
                                          FontTag *rTag, GlyphEncoding *rEncoding, int8_t *fontMatchScore, uint8_t fontCharSet, uint32_t fontStyle );
extern uint16_t daVinciFM_getMaxNumberOfScalableFonts(void);
extern int32_t daVinciFM_getScriptId(uint8_t* isoString, uint32_t *scriptId);
extern int32_t daVinciFM_GetFontEngineType(FontTag fonttag, uint32_t *result);
int32_t daVinciFM_getMaxAscentAndDecent(FontTag tag, uint16_t pointSize, uint32_t *ascender, uint32_t *decender);
extern int32_t daVinciFM_mapScripts(DavinciFont* font, int32_t *scriptList, int32_t size);
extern int32_t  daVinciFM_mapScriptsToFonts(DavinciFontList fontlist);
extern int32_t daVinciFM_updateDefaultFontScriptIDList(DavinciFont *font);
extern int32_t daVinciFM_clearFontScriptMaps(DavinciFontList fontList);
int32_t daVinciFM_getExactMatchFontReference( FontData *fontData, FontTag *rTag,
                          GlyphEncoding *rEncoding, uint16_t **matchFontName);
#ifdef GRAPHICS_GLYPH_CACHE_L1

extern int32_t findCachedBitmapGlyph(FontTag tag, uint16_t character, uint32_t pointSize,
                            FontStyleFlags style, uint32_t textColor,
                            uint32_t  textBackColor, void ** rendered_bitmap,int32_t fontId);

extern int32_t addCachedBitmapGlyph(FontTag tag, uint16_t character, uint32_t pointSize,
                            FontStyleFlags style, uint32_t textColor,
                            uint32_t  textBackColor, void * rendered_bitmap,int32_t fontId);
#endif
#ifdef COUNT_CACHE_HITS
extern void print_hash(void);
#endif

/*This function sets font properties to font engine. This has to be called before any text operation*/
extern int32_t daVinciFM_setFontProperties(FontTag tag, FontFormatProperties *fontFormatProperties);
/* Update the Font to Script Map using the nativeFont reference*/
extern int32_t daVinciFM_updateDV3ScriptToFontMap(FontTag nativeFont);
/* Update Panorama Font To Script Map with the Graphics List*/
extern int32_t daVinciFM_mapScriptsToFontsFromDV3List(void);
/*Api to set the unicode ranges */
int32_t davinciFM_setUnicodeRange(DavinciFont * font, DavinciFontUnicodeRangeInfo unicodeRangeInfo);



extern int32_t daVinciFM_GetGlyphIndexesForItem(FontTag tag,TextItemTag item,int32_t pointsize);
extern int32_t daVinciFM_getFontId(FontTag tag, int32_t*fontId);

extern int32_t daVinciFM_LinkUnlinkFont(FontTag tag, BOOLEAN unLinkFlag);


/**
 * Updates the mapping scripts to fonts in fontengine.
 *
 * Function Name : daVinciFM_UpdateFontScriptList
 * Description       : It updates the mapping scripts to fonts in DV3 and the same is updated in fontengine also for the given list of fontnames.
 *
 * @param   fontNameList[]      list of fontnames
 *
 * @return  status code.
*/
extern int32_t daVinciFM_UpdateFontScriptList(FONT_NAME_LIST * fontNameList);

/* ************************************************************************ */

#endif /* __daVinciFM_h__ */

