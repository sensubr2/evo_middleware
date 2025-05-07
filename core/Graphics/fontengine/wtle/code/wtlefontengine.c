/*****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       wtlefontengine.c
 * Author          :       Vamsi
 * Creation Date   :       01/01/2018
 * Description     :       This is a abstraction layer between davinci font manager and WTLE font engine.
 *                                WTLE font engine is a Monotype company's font engine.
 *                              WTLE contains both rendering engine(iType) and a Layout engine.
 ************************************************************************** */
#ifdef WTLE_FONT_ENGINE_USED
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "tsapi.h"
#include "davinciconfig.h"
#include "davinciapi.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "corefont.h"
#include "davinci2d.h"
#include "wtlefontengine.h"
#include "tsimgbufCisco.h"
#include "wtlefontenginealloc.h"

#ifdef WTLE_DEBUG_LOCAL
#define DBG_WTLE(x) printf x
#else
#define DBG_WTLE(x)
#endif

/*************************      Static Global Variables         *************************/
    static TsDC *f_dc;
    static TsTextContainer *f_textContainer;
    static TsFontEngineMgr *f_fontEngineMgr;
    static TsFontMgr *f_fontMgr;
    static TsFontStyleMgr *f_fontStyleMgr;
    static TsImageBufferCisco f_image;
    static TsLayout *f_layout;
    static TsLayoutControl *f_layoutControl;
    static TsLayoutOptions *f_layoutOptions;
    static TsMemMgr *f_memMgr;
    static uint16_t f_scratchBufferWidth = 0, f_scratchBufferHeight = 0;
    static TsPoint f_containerOrigin;
    static TsInt32 f_containerID;
    static TsFallbackList *f_fallbackList = NULL;
    static unsigned int f_previousPixelHeight = 0;
    static unsigned int f_previousPixelWidth = 0;
    static FontsList f_totalRegisteredFontList;
    static ScripttoFontMapListData f_scriptToFontMapListData;
    static int32_t f_currentAliasing = GLYPH_MASK_8;
/*******************************************************************************/
extern TsDC *TsImageBufferCiscoDC_new(TsMemMgr *f_memMgr, TsImageBufferCisco *buf);

/*******************************************************************************
 *
 *  Function Name : WTLE_IF_LoadFontEngine
 *  Description   : This is going to create/init the WTLE font engine
 *
 ******************************************************************************/
static void WTLE_IF_LoadFontEngine( void );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_canRenderFont
 *  Description   : Identifies whether the this font can be 'used by' or 'compatible with' WTLE font engine
 *  Parameters    :  fontData = has signature of the fonts '.C' files, added at bottom of the file(corefont) and
 *                          font engine specific string.
 *                           fontDataLen = size of the fontData
 *  Returns       : Returns the binary status, whether this fontdata could be used by WTLE fontengine or not
 *
 ******************************************************************************/
static int32_t WTLE_IF_canRenderFont(void *fontData, uint32_t fontDataLen);
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_addFont
 *  Description   : Creates a WTLE's font(TsFont) from the given font data(ttf in .C file)
 *                        Add the font to the list font fonts
 *  Parameters    :  fontName = Name of the font, as mentioned in the font file (".C" file)
 *                          fontData = has signature of the fonts '.C' files, added at bottom of the file(corefont) and
 *                          font engine specific string.
 *                           fontDataLen = size of the fontData
 *  Returns       : Returns Davinci error code and
 *                      Returns the WTLE's Abtraction layer's FONTTAG, so that Graphics(Davinci) can
 *                      communicate with this FONTTAG for further requests like rendering, getting string metrics, etc...
 *
 ******************************************************************************/
static int32_t WTLE_IF_addFont( uint16_t *fontName, uint16_t *fontFamily,
                                      void *fontData, uint32_t fontDataLen,
                                      int32_t isFlashFileData, FontTag *rTag,
                                      GlyphEncoding *rEncoding,
                                      uint32_t *pointSize);
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_releaseFont
 *  Description   : This is to release the resource(memory) allocated while creating the WTLE's TsFont
 *                      from the ttf font file(.C file)
 *  Parameters    :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *  Returns       : Returns Davinci error code basedon the result
 *                      At present, we never release the font, this has to be implemented if it is really required.
 *
 ******************************************************************************/
static int32_t WTLE_IF_releaseFont( FontTag tag );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getScriptID
 *  Description   : returns the SCRIPT ID assosiated with the font
 *  Parameters    : FontTag tag = WTLE adaption layer font tag
 *  Returns       : SCRIPT ID assosiated with the font (SCRIPT means 'Lipi' in Hindi)
 *
 ******************************************************************************/
static int32_t WTLE_IF_getScriptID(FontTag tag);
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringGlyph
 *  Description   : This is going to render the given 16-bit sting into a 8-bit(256) grey level bitmap
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG, 
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds rendered 8-bit gery level bitmap.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringGlyph( FontTag tag, uint16_t *string,
                                      uint32_t pointSize, uint32_t fitWidth, uint16_t *suffix, FontStyleFlags style,
                                      ULONG textColor, ULONG textBackColor,
                                      Glyph *rGlyph );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringMetrics
 *  Description   : This is going to get metrics like string width, height, etc..of the given 16-bit sting.
 *  Parameters   :   FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          string = is 16-bit unicode string.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode string.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringMetrics( FontTag tag, uint16_t *string,
                                              FontFormatProperties *fontFormatProperties,
                                              ULONG textColor, ULONG textBackColor,
                                              Glyph *rGlyph );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringGlyphToDraw
 *  Description   : This is going to render the given 16-bit sting into a 8-bit(256) grey level bitmap and
 *                       also handles short ellipsis (. , .. , ...) when fit width is very small(only when ENABLE_ELLIPSIS_ON_WTLE_FONT_ENGINE is enabled (Bharti Airtel))
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          string = is 16-bit unicode string.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode string.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringGlyphToDraw( FontTag tag, uint16_t *string,
                                              FontFormatProperties *fontFormatProperties, uint32_t fitWidth, uint16_t *suffix,
                                              ULONG textColor, ULONG textBackColor,
                                              Glyph *rGlyph );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getGlyph
 *  Description   : This is going to render the given 16-bit unicode character into a 8-bit(256) grey level bitmap and
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          character = is 16-bit unicode character.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode character.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getGlyph( FontTag tag, uint16_t character,
                                                      FontFormatProperties *fontFormatProperties,
                                                      ULONG textColor, ULONG textBackColor,
                                                      Glyph *rGlyph );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_releaseGlyph
 *  Description   : This is going to release the resources(mostly memory)which are acllocated while WTLE_IF_getGlyph
 *                        is called.
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          Glyph *g = holds the details like string metrics only.
 *                                          it won't hold any memory that is allocated either WTLE font engine or
 *                                          this WTLE abstraction layer.
 *                                          so no need to free any memory.
 *  Returns       : Returns Davinci error code based on the result
 *                      At present, as mentioned in the header, no need to release any resources here.
 *                      just return 'OK'. This function has been written since Davinci layer demands this function.
 *                      and other fontengines need to do some cleanup for release glyph
 *
 ******************************************************************************/
static int32_t WTLE_IF_releaseGlyph( FontTag tag, Glyph *g );
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getFontMetrics
 *  Description   : This is going to get font metrics like maxAscent, maxDescent, etc...for the given 'pointSize'
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fontMetrics = output, holds font metrics for the given pointSize.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics);
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_mapFontToScripts
 *  Description   : This is going to maintain the list of scripts and the corresponding fonts.
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG, 
 *                          scriptList = holds the list of SCRIPTS, where the given font could be used.
 *                                          At present, only one script is going to be given from Application side.
 *                          so updating font to multiple scripts is not supported in WTLE font engine
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_mapFontToScripts(FontTag tag,DavinciFontScript* scriptList);
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_shutDown
 *  Description   : This is going to free the all the resource which are used since the WTLE initialisation
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_shutDown( void );

/************************      Internal function declarations     **********************/
static void createImageBuffer(int width, int height, TsUInt8 bkgColor,
                                            TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor);
static void updateScriptToFontMapList(FONTTAG *fontTag);
static ScriptToFontMapLinkedList* createAFontLinkedListNode(FONTTAG *fontTag);
static void updateFontFallBackList(void);
static unsigned int getStringLength(void *string, uint8_t encoding);
static int32_t getCurrentAnatialiasingMode(void);
static void setContainerWidth(uint32_t fitWidth, TsInt32 *containerWidth);
static LLMScriptName ConvertCoreLangaugeIdToScript( ULONG core_lang_id );
static int32_t handleErorOngetStringGlyph(TsResult result, TsFontStyle *fontStyle,
                                                TsText *text, TsLayout *layout, TsTextContainer *textContainer);
static int32_t getMappedErrorCodeFromWTLEErrorCode(TsResult tsResult);
#ifdef WTLE_DEBUG_LOCAL
static char* getScriptName(LLMScriptName scriptId);
static void printChar16(uint16_t *string);
static void printfontTagList(void);
#endif/*WTLE_DEBUG_LOCAL*/
/********************************************************************************/

/*******************************************************************************
 *  Function Name : WTLE_FontEngine_initialise
 *  Description   : This is going to initilase the DavinciFontEngineInterface with Davinci Font Manager and
 *                          Loads WTLE font engine.
 *  Parameters   :  DavinciFontEngineInterface is updated with WTLE API's,
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
int32_t WTLE_FontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface)
{
    DBG_WTLE(("\nWTLE:ADL:I am WTLE_FontEngine_initialise()!!!!!!!!!!\n"));
    fontEngineInterface->pfCanRenderFont = WTLE_IF_canRenderFont;
    fontEngineInterface->pfRegisterFont = WTLE_IF_addFont;
    fontEngineInterface->pfUnregisterFont = WTLE_IF_releaseFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = WTLE_IF_getGlyph;
    fontEngineInterface->pfReleaseGlyph = WTLE_IF_releaseGlyph;
    fontEngineInterface->pfShutDown = WTLE_IF_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
    fontEngineInterface->pfGetStringGlyph = WTLE_IF_getStringGlyphToDraw;
    fontEngineInterface->pfGetStringMetrics = WTLE_IF_getStringMetrics;
    fontEngineInterface->pfGetFontMetrics = WTLE_IF_getFontMetrics;
    fontEngineInterface->pfMapFontToScripts = WTLE_IF_mapFontToScripts;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = WTLE_IF_getScriptID;
    fontEngineInterface->pfGetMaxAscentAndDecent = NULL;
    /* Load WTLE font engine */
    WTLE_MEM_MONITOR_START_MARKER();
    WTLE_IF_LoadFontEngine( );
    WTLE_MEM_MONITOR_END_MARKER_NO_TAG();
    return ( ERR_DAVINCI_OK );
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_LoadFontEngine
 *  Description   : This is going to create/init required componets for WTLE font engine
 *
 ******************************************************************************/
static void WTLE_IF_LoadFontEngine( void )
{
    TsResult result;
    /* Creating a buffer, where WTLE is going to wite the 8-bit glyph data*/
    createImageBuffer(WTLE_IF_SCRATCH_BUFFER_WIDTH, WTLE_IF_SCRATCH_BUFFER_HEIGHT, 0, NULL, 0, 0);
    /* create a font engine manager object */
    f_fontEngineMgr = TsFontEngineMgr_newex(f_memMgr);
    do
    {
        CHECK_POINTER(f_fontEngineMgr);
        /* add the default list of font engines to the manager */
        result = TsFontEngineMgr_addDefaultList(f_fontEngineMgr);
        CHECK_RESULT(result);
        /* create a font manager object */
        f_fontMgr = TsFontMgr_newex(f_memMgr, f_fontEngineMgr);
        CHECK_POINTER(f_fontMgr);
        /* create a font style manager object */
        f_fontStyleMgr = TsFontStyleMgr_newex(f_memMgr);
        CHECK_POINTER(f_fontStyleMgr);
        /* create a f_layout control object */
        f_layoutControl = TsLayoutControl_newex(f_memMgr);
        CHECK_POINTER(f_layoutControl);
        /* create a f_layout options object  */
        /* (it is created with the default options) */
        f_layoutOptions = TsLayoutOptions_newex(f_memMgr);
        CHECK_POINTER(f_layoutOptions);
        TsLayoutOptions_set(f_layoutOptions, TS_ENABLE_EXACT_BOUNDING_BOX, TRUE);
        TsLayoutOptions_set(f_layoutOptions, TS_INSERT_TRUNCATION_CHAR_IF_CONTAINER_OVERFLOW, TRUE);
        TsLayoutOptions_setTruncationChar(f_layoutOptions, WTLE_IF_FONT_TRUNCATION_CHARACTER);
        TsLayoutOptions_setLineBreakModel(f_layoutOptions, TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME);
        result = TsLayoutOptions_set(f_layoutOptions, TS_ENABLE_FONT_FALLBACK, TRUE);
        TsLayoutOptions_setBaseChar(f_layoutOptions, WTLE_IF_FONT_BASE_CHARACTER);
        f_fallbackList = TsFallbackList_new(f_memMgr);
        CHECK_POINTER(f_fallbackList);
        /* Creating Container based f_layout */
        f_currentAliasing = getCurrentAnatialiasingMode();
    }while(0);
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_canRenderFont
 *  Description   : Identifies whether the this font can be 'used by' or 'compatible with' WTLE font engine
 *  Parameters    :  fontData = has signature of the fonts '.C' files, added at bottom of the file(corefont) and
 *                          font engine specific string.
 *                           fontDataLen = size of the fontData
 *  Returns       : Returns the binary status, whether this fontdata could be used by WTLE fontengine or not
 *
 ******************************************************************************/
static int32_t WTLE_IF_canRenderFont(void *fontData, uint32_t fontDataLen)
{
    int32_t ret = TRUE;
    if (fontDataLen == sizeof(wtlefont_data))
    {
        wtlefont_data *mfd = (wtlefont_data *)fontData;
        if (memcmp(mfd->magic, WTLE_MAGIC, sizeof(mfd->magic)) == 0)
        {
            DBG_WTLE(("\nWTLE:ADL:  WTLE_IF_canRenderFont(): yes !!!\n"));
            ret = FALSE;
        }
        else
        {
            DBG_WTLE(("\nWTLE:ADL:  WTLE_IF_canRenderFont(): NO !!!\n"));
        }
    }
    return ret;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_addFont
 *  Description   : Creates a WTLE's font(TsFont) from the given font data(ttf in .C file)
 *                        Add the font to the list font fonts
 *  Parameters    :  fontName = Name of the font, as mentioned in the font file (".C" file)
 *                          fontData = has signature of the fonts '.C' files, added at bottom of the file(corefont) and 
 *                          font engine specific string.
 *                           fontDataLen = size of the fontData
 *  Returns       : Returns Davinci error code based on result and
 *                      Returns the WTLE's Abtraction layer's FONTTAG, so that Graphics(Davinci) can
 *                      communicate with this FONTTAG for further requests like rendering, getting string metrics, etc
 *
 ******************************************************************************/
static int32_t WTLE_IF_addFont( uint16_t *fontName, uint16_t *fontFamily,
                                              void *fontData, uint32_t fontDataLen,
                                              int32_t isFlashFileData, FontTag *rTag,
                                              GlyphEncoding *rEncoding,
                                              uint32_t *pointSize)
{
    TsFont *font = NULL;
    TsResult result = TS_OK;
    TsFontSpec fontSpec;
    wtlefont_data *mfd = (wtlefont_data *)fontData;
    MONOTYPE_FONT *monotype_font = mfd->font;

    WTLE_MEM_MONITOR_START_MARKER();
    memset(&fontSpec, 0, sizeof(TsFontSpec));
    result = TsResource_initMem(&fontSpec.resource, (void *)monotype_font->font, monotype_font->font_size);
    if(result == TS_OK)
    {
        /* get a pointer to a TsFont object from the list of managed fonts      */
        /* -- this is a single-font file, so index is zero                      */
        fontSpec.index = 0;
        font = TsFontMgr_getFont(f_fontMgr, fontSpec);
        if(font != NULL)
        {
            FONTTAG *fontTag = (FONTTAG *) WTLE_CLIENT_MALLOC(sizeof(FONTTAG));
            /* we're done with the font resource now, so free its memory            */
            TsResource_done(&fontSpec.resource);
            fontTag->tsFont = font;
            fontTag->scriptId = (int32_t)ConvertCoreLangaugeIdToScript(monotype_font->language_id);
            *rTag = (FontTag )fontTag;
            *pointSize = mfd->pointsize;
            if(f_totalRegisteredFontList.count == 0)
            {
                f_scriptToFontMapListData.baseFont = font;
                f_scriptToFontMapListData.baseFontScriptId = fontTag->scriptId;
            }
            f_totalRegisteredFontList.fontTagArray[f_totalRegisteredFontList.count].tsFont = fontTag->tsFont;
            f_totalRegisteredFontList.fontTagArray[f_totalRegisteredFontList.count].scriptId = fontTag->scriptId ;
            updateScriptToFontMapList(fontTag);
            f_totalRegisteredFontList.count++;
        }
        else
        {
            result = TS_ERR_ARGUMENT_IS_NULL_PTR;
            DBG_WTLE(("\nWTLE:ADL: WTLE_IF_addFont(): TsFontMgr_getFont() failed!!!, font=NULL"));
        }
    }
    else
    {
        DBG_WTLE(("\nWTLE:ADL: WTLE_IF_addFont(): TsResource_initMem() failed!!!, result=%d", result));
    }
    WTLE_MEM_MONITOR_END_MARKER(fontName);
    return (getMappedErrorCodeFromWTLEErrorCode(result));
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_releaseFont
 *  Description   : This is to release the resource(memory) allocated while creating the WTLE's TsFont
 *                      from the ttf font file(.C file)
 *  Parameters    :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *  Returns       : Returns Davinci error code based on the result
 *                      At present, we never release the font, this has to be implemented if it is really required.
 *
 ******************************************************************************/
static int32_t WTLE_IF_releaseFont( FontTag tag )
{
    /*TODO:: At present, once the STB is up, no font is released, so
        release the font if required*/
    return ERR_DAVINCI_OK;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getScriptID
 *  Description   : returns the SCRIPT ID assosiated with the font
 *  Parameters    : FontTag tag = WTLE adaption layer font tag
 *  Returns       : SCRIPT ID assosiated with the font (SCRIPT means 'Lipi' in Hindi)
 *
 ******************************************************************************/
static int32_t WTLE_IF_getScriptID(FontTag tag)
{
    FONTTAG *fontTag = (FONTTAG *)tag;
    return fontTag->scriptId;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringGlyph
 *  Description   : This is going to render the given 16-bit sting into a 8-bit(256) grey level bitmap
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          string = is 16-bit unicode string.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds rendered 8-bit gery level bitmap.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringGlyph( FontTag tag, uint16_t *string,
                                  uint32_t pointSize, uint32_t fitWidth, uint16_t *suffix, FontStyleFlags style,
                                  ULONG textColor, ULONG textBackColor,
                                  Glyph *rGlyph )
{
    TsResult result = TS_OK;
    int32_t status = 0;
    TsLineInfo info;
    TsFontParam fontParams = {0};
    TsDrawGlyphParams drawGlyphParams = {0};
    TsFontStyle *fontStyle = NULL;
    unsigned int stringLength = 0;
    TsInt32 containerWidth = 0;
    TsText *text = NULL;

    TsFontParam_defaults(&fontParams);/*mandatory to set default params*/
    /* set the render style to grayscale                                    */
    /* if you would like to use gasp table (iType 4.2 and later) auto-      */
    /* detection for low ppem, comment out the following line               */
    fontParams.render = TS_RENDER_GRAYSCALE8;
    fontParams.size = TsFixed_init((int32_t)pointSize);

    /* get a pointer to a TsFontStyle object, from the list of managed objects */
    fontStyle = TsFontStyleMgr_getFontStyle(f_fontStyleMgr, f_scriptToFontMapListData.baseFont, &fontParams);
    do
    {
        CHECK_POINTER(fontStyle);
        stringLength = getStringLength(string, TS_UTF16);
        if(fontParams.render == TS_RENDER_GRAYSCALE8)
            drawGlyphParams.textColor = 0xFF000000;/*WTLE supports 32bit bitmap data, but we want in 8-bit, so supply alpha to WTLE*/
        else
            drawGlyphParams.textColor = textColor;
        /*Clearing previous bitmap(8-bit) buffer data to avoid , since WTLE is going to
            render the current string into this bitmap buffer*/
        if(f_previousPixelWidth && f_previousPixelHeight)
        {
            TsByte *byteArray = f_image.rows[0];
            uint8_t  i = 0;
            for(i = 0; i < f_previousPixelHeight; i++)
            {
                memset(byteArray, 0, f_previousPixelWidth);
                byteArray += f_scratchBufferWidth;
            }
        }
        /*reset the f_image buffer, since it has the previous glyph(s) data*/
        text = TsRichText_new(f_memMgr);
        CHECK_POINTER(text);
        result = TsRichText_insertText(text, (void *)string,
                                                        stringLength, TS_UTF16,
                                                       TS_END_OF_TEXT);
        CHECK_RESULT(result);
        result = TsText_setFontStyle(text, fontStyle, TS_START_OF_TEXT, TS_END_OF_TEXT);
        CHECK_RESULT(result);
        updateFontFallBackList();
        if(f_fallbackList)
        {
            result = TsText_setFallbackList(text, f_fallbackList);
            CHECK_RESULT(result);
        }
        f_layout = TsLayout_newex(f_memMgr, text, f_layoutControl, f_layoutOptions);
        CHECK_POINTER(f_layout);
        /* create a TsTextContainer object                                      */
        f_textContainer = TsTextContainer_newex(f_memMgr);
        CHECK_POINTER(f_textContainer);
        TsTextContainer_setMaxLines(f_textContainer, 1);
        /* set the size of the TsTextContainer object*/
        setContainerWidth(fitWidth, &containerWidth);
        result = TsTextContainer_setSize(f_textContainer, containerWidth, WTLE_IF_SCRATCH_BUFFER_HEIGHT);
        CHECK_RESULT(result);
        f_containerID = 1234; f_containerOrigin.x = 0; f_containerOrigin.y = 0;
        result = TsLayout_addTextContainer(f_layout, f_textContainer, f_containerID, f_containerOrigin);
        CHECK_RESULT(result);
        result = TsLayout_composeContainers(f_layout, NULL);
        CHECK_RESULT(result);
        /* display the entire container-based f_layout                            */
        result = TsLayout_displayContainers(f_layout, f_dc, 0, 0);
        CHECK_RESULT(result);
        result = TsLayout_getLineInfo(f_layout,0, &info); /*get 1st line glyph(s) info*/
        rGlyph->bitmapData = *(f_image.rows); /* ponits to the glyph(s) data with stride as f_scratchBufferWidth*/
        rGlyph->pixelWidth = info.advanceBox.x2;/*x2 points to the end of the string glyph and since only one line of glyphs rendred,x2 + 1 is the string glyph width */
        rGlyph->pixelHeight = info.advanceBox.y2;/* above comment applies here also*/
        f_previousPixelWidth =  info.boundingBox.x2 + 1;
        f_previousPixelHeight = info.boundingBox.y2 + 1;
        rGlyph->bytesPerScanline = f_scratchBufferWidth;/*the number of bytes in scratch buffer width(imagebuffer)*/
        if(rGlyph->bytesPerScanline <rGlyph->pixelWidth)
            rGlyph->pixelWidth = rGlyph->bytesPerScanline;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = TsFontStyle_getAscender(fontStyle)>>16;/*WTLE always coverts the data into 16.16 so the data has to be again shit back to 16*/
        rGlyph->yDescent = TsFontStyle_getDescender(fontStyle)>>16;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = TsFontStyle_getLeading(fontStyle)>>16;
        rGlyph->xAdvance = rGlyph->pixelWidth;
        rGlyph->encoding = f_currentAliasing;
        rGlyph->pointSize = pointSize;
        rGlyph->character = string[0];        //character;
    }while(0);
    status = handleErorOngetStringGlyph(result, fontStyle, text, f_layout, f_textContainer);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringMetrics
 *  Description   : This is going to get string metrics like string width, height, etc..of the given 16-bit sting.
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          string = is 16-bit unicode string.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode string.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringMetrics( FontTag tag, uint16_t *string,
                                              FontFormatProperties *fontFormatProperties,
                                              ULONG textColor, ULONG textBackColor,
                                              Glyph *rGlyph )
{
    TsResult result;
    TsLineInfo info;
    TsFontParam fontParams = {0};
    TsDrawGlyphParams drawGlyphParams = {0};
    TsFontStyle *fontStyle = NULL;
    unsigned int stringLength = 0;
    TsInt32 containerWidth = 0;
    TsText *text = NULL;
    int32_t status = 0;
    uint32_t fitWidth = 0;
    uint32_t pointSize = 0;
    FontStyleFlags style = 0;

    WTLE_MEM_MONITOR_START_MARKER();

    if(NULL == fontFormatProperties)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    pointSize = fontFormatProperties->pointSize;
    style = fontFormatProperties->style;

    TsFontParam_defaults(&fontParams);/*mandatory to set default params*/

    /* set the render style to grayscale                                    */
    /* if you would like to use gasp table (iType 4.2 and later) auto-      */
    /* detection for low ppem, comment out the following line               */
    fontParams.render = TS_RENDER_GRAYSCALE8;
    fontParams.size = TsFixed_init((int32_t)pointSize);

    /* get a pointer to a TsFontStyle object                                */
    /* from the list of managed objects                                     */
    fontStyle = TsFontStyleMgr_getFontStyle(f_fontStyleMgr, (TsFont *)f_scriptToFontMapListData.baseFont, &fontParams);
    do
    {
        CHECK_POINTER(fontStyle);
        stringLength = getStringLength(string, TS_UTF16);
        if(fontParams.render == TS_RENDER_GRAYSCALE8)
            drawGlyphParams.textColor = 0xFF000000;
        else
            drawGlyphParams.textColor = textColor;

        /*reset the f_image buffer, since it has the previous glyph(s) data*/
        text = TsRichText_new(f_memMgr);
        CHECK_POINTER(text);
        result = TsRichText_insertText(text, (void *)string, stringLength, TS_UTF16, TS_END_OF_TEXT);
        CHECK_RESULT(result);
        result = TsText_setFontStyle(text, fontStyle, TS_START_OF_TEXT, TS_END_OF_TEXT);
        CHECK_RESULT(result);
        updateFontFallBackList();
        if(f_fallbackList)
        {
            result = TsText_setFallbackList(text, f_fallbackList);
            CHECK_RESULT(result);
        }
        f_layout = TsLayout_newex(f_memMgr, text, f_layoutControl, f_layoutOptions);
        CHECK_POINTER(f_layout);
        /* create a TsTextContainer object                                      */
        f_textContainer = TsTextContainer_newex(f_memMgr);
        CHECK_POINTER(f_textContainer);
        TsTextContainer_setMaxLines(f_textContainer, 1);
        /* set the size of the TsTextContainer object*/
        setContainerWidth(fitWidth, &containerWidth);
        result = TsTextContainer_setSize(f_textContainer, containerWidth, WTLE_IF_SCRATCH_BUFFER_HEIGHT);
        CHECK_RESULT(result);
        f_containerID = 1234; f_containerOrigin.x = 0; f_containerOrigin.y = 0;
        result = TsLayout_addTextContainer(f_layout, f_textContainer, f_containerID, f_containerOrigin);
        CHECK_RESULT(result);
        result = TsLayout_composeContainers(f_layout, NULL);
        CHECK_RESULT(result);
        result = TsLayout_getLineInfo(f_layout,0, &info); /*get 1st line glyph(s) info*/
        CHECK_RESULT(result);
        rGlyph->pixelWidth = info.advanceBox.x2;/*x2 points to the end of the string glyph and since only one line of glyphs rendred,x2 + 1 is the string glyph width */
        rGlyph->pixelHeight = info.advanceBox.y2;/* above comment applies here also*/
        rGlyph->bytesPerScanline = f_scratchBufferWidth;/*the number of bytes in scratch buffer width(imagebuffer)*/
        if(rGlyph->bytesPerScanline <rGlyph->pixelWidth)
            rGlyph->pixelWidth = rGlyph->bytesPerScanline;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = TsFontStyle_getAscender(fontStyle)>>16;/*WTLE always coverts the data into 16.16 so the data has to be again shit back to 16*/
        rGlyph->yDescent = TsFontStyle_getDescender(fontStyle)>>16;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = TsFontStyle_getLeading(fontStyle)>>16;
        rGlyph->xAdvance = rGlyph->pixelWidth;
        rGlyph->encoding = f_currentAliasing;
        rGlyph->pointSize = pointSize;
    }while(0);
    status = handleErorOngetStringGlyph(result, fontStyle, text, f_layout, f_textContainer);
    WTLE_MEM_MONITOR_END_MARKER(string);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getStringGlyphToDraw
 *  Description   : This is going to render the given 16-bit sting into a 8-bit(256) grey level bitmap and
 *                       also handles short ellipsis (. , .. , ...) when fit width is very small(only when ENABLE_ELLIPSIS_ON_WTLE_FONT_ENGINE is enabled (Bharti Airtel))
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          string = is 16-bit unicode string.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode string.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getStringGlyphToDraw( FontTag tag, uint16_t *string,
                                              FontFormatProperties *fontFormatProperties, uint32_t fitWidth, uint16_t *suffix,
                                              ULONG textColor, ULONG textBackColor,
                                              Glyph *rGlyph )
{
    int32_t daVinciStatus = ERR_DAVINCI_OK;
    uint32_t pointSize = 0;
    FontStyleFlags style = 0;
#ifdef ENABLE_ELLIPSIS_ON_WTLE_FONT_ENGINE
    int32_t suffix_index = 0;
#endif
    WTLE_MEM_MONITOR_START_MARKER();

    if(NULL == fontFormatProperties)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    pointSize = fontFormatProperties->pointSize;
    style = fontFormatProperties->style;

    daVinciStatus = WTLE_IF_getStringGlyph(tag, string, pointSize, fitWidth, suffix, style, textColor, textBackColor, rGlyph );
#ifdef ENABLE_ELLIPSIS_ON_WTLE_FONT_ENGINE
    if ((daVinciStatus == ERR_DAVINCI_GLYPH_TOO_BIG) && (suffix != NULL)) /*error check will modified with new error mapping*/
    {
        DBG_WTLE(("\nWTLE:ADL:  WTLE_IF_getStringGlyphToDraw : going for ellipsis\n"));
        while(suffix[suffix_index] != 0)
        {
            WTLE_IF_getStringMetrics(tag, &suffix[suffix_index], fontFormatProperties, 0, 0, rGlyph );

            if (rGlyph->xAdvance <= (fitWidth + 1)) /* +1 to match with exact width */
            {
                break;
            }
            suffix_index++;
        }
        if (rGlyph->xAdvance <= (fitWidth + 1)) /* +1 to match with exact width */
        {
            daVinciStatus = WTLE_IF_getStringGlyph(tag, &suffix[suffix_index], pointSize, fitWidth, suffix, style, textColor, textBackColor, rGlyph );
            DBG_WTLE(("\nWTLE:ADL:  WTLE_IF_getStringGlyphToDraw : drawing ellipsis daVinciStatus 0x%x\n", daVinciStatus));
        }
    }
#endif
    WTLE_MEM_MONITOR_END_MARKER(string);
    return daVinciStatus;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getGlyph
 *  Description   : This is going to render the given 16-bit unicode character into a 8-bit(256) grey level bitmap and
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          character = is 16-bit unicode character.
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fitWidth = informing to WTLE font engine to render the text till the witdth mentioned in 'fitWidth',
 *                                        if exceeds, Font engine keeps trucation character ellipses at the end.
 *                          At present, there is no requirement to have styles in text, so 'FontStyleFlags' are not used
 *                          Applying 'textColor', and 'textBackColor' to text is done at Davinci layer, so these are not used.
 *                          rGlyph = output, holds metrics of the given 16-bit unicode character.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getGlyph( FontTag tag, uint16_t character,
                                                      FontFormatProperties *fontFormatProperties,
                                                      ULONG textColor, ULONG textBackColor,
                                                      Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    uint16_t string[2];
    WTLE_MEM_MONITOR_START_MARKER();
    string[0]  = character;
    string[1]  = 0;
    ret = WTLE_IF_getStringGlyph( tag, string,fontFormatProperties->pointSize,0,
                                                        NULL , (FontStyleFlags)fontFormatProperties->style,
                                                        0xFF, 0x00,
                                                        rGlyph );
    WTLE_MEM_MONITOR_END_MARKER(string);
    return ret;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_releaseGlyph
 *  Description   : This is going to release the resources(mostly memory)which are acllocated while WTLE_IF_getGlyph
 *                        is called.
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          Glyph *g = holds the details like string metrics only.
 *                                          it won't hold any memory that is allocated either WTLE font engine or
 *                                          this WTLE abstraction layer.
 *                                          so no need to free any memory.
 *  Returns       : Returns Davinci error code based on the result
 *                      At present, as mentioned in the header, no need to release any resources here.
 *                      just return 'OK'. This function has been written since Davinci layer demands this function.
 *                      and other fontengines need to do some cleanup for release glyph
 *
 ******************************************************************************/
static int32_t WTLE_IF_releaseGlyph( FontTag tag, Glyph *g )
{
    /*At present, glyphs are not cached so no need to release it
        Given input text(string/character) is drawn on to one buffer(f_image), this buffer is reused
        for every draw text.
    */
    return ( ERR_DAVINCI_OK );
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_getFontMetrics
 *  Description   : This is going to get font metrics like maxAscent, maxDescent, etc...for the given 'pointSize'
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          pointSize = is implicite, indicates the size of the font.
 *                          fontMetrics = output, holds font metrics for the given pointSize.
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics)
{
    int32_t ret = ERR_DAVINCI_OK;
    TsFontParam fontParams = {0};
    TsFontStyle *fontStyle = NULL;
    FONTTAG *fontTag = (FONTTAG *)tag;

    WTLE_MEM_MONITOR_START_MARKER();
    TsFontParam_defaults(&fontParams);
    /* set the render style to grayscale                                    */
    /* if you would like to use gasp table (iType 4.2 and later) auto-      */
    /* detection for low ppem, comment out the following line               */
    fontParams.render = TS_RENDER_GRAYSCALE;
    fontParams.size = TsFixed_init((int32_t)pointSize);
    /* get a pointer to a TsFontStyle object                                */
    /* from the list of managed objects                                     */
    fontStyle = TsFontStyleMgr_getFontStyle(f_fontStyleMgr, fontTag->tsFont, &fontParams);
    if(fontStyle != NULL)
    {
        fontMetrics->maxAscent = TsFontStyle_getAscender(fontStyle);
        fontMetrics->maxDescent = TsFontStyle_getDescender(fontStyle);
        fontMetrics->pointSize = pointSize;
        TsFontStyle_delete(fontStyle);
    }
    else
    {
        DBG_WTLE(("\nWTLE:ADL:  WTLE_IF_getFontMetrics(): TsFontStyleMgr_getFontStyle(): failed!!!, fontStyle=NULL\n"));
        ret = ERR_DAVINCI_NULLPTR;
    }
    WTLE_MEM_MONITOR_END_MARKER_NO_TAG();
    return ret;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_mapFontToScripts
 *  Description   : This is going to maintain the list of scripts and the corresponding fonts.
 *  Parameters   :  FontTag tag  = is the WTLE abstraction layer's FONTTAG,
 *                          scriptList = holds the list of SCRIPTS, where the given font could be used.
 *                                          At present, only one script is going to be given from Application side.
 *                          so updating font to multiple scripts is not supported in WTLE font engine
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_mapFontToScripts(FontTag tag,DavinciFontScript* scriptList)
{
    uint32_t listSize = scriptList->listSize;

    WTLE_MEM_MONITOR_START_MARKER();
    DBG_WTLE(("\nWTLE:ADL: WTLE_IF_mapFontToScripts():listSize %d,  scriptID %d [%s], tsFont %X\n",listSize,
                                                            scriptList->scriptIDList[0],
                                                            getScriptName(scriptList->scriptIDList[0]),
                                                            ((FONTTAG *)tag)->tsFont));
    if(listSize)
    {
        FONTTAG fontTag;
        fontTag.tsFont = ((FONTTAG *)tag)->tsFont;
        fontTag.scriptId = scriptList->scriptIDList[0];
        updateScriptToFontMapList(&fontTag);
    }
    WTLE_MEM_MONITOR_END_MARKER_NO_TAG();
    return ERR_DAVINCI_OK;
}
/*******************************************************************************
 *
 *  Function Name : WTLE_IF_shutDown
 *  Description   : This is going to free the all the resource which are used since the WTLE initialisation
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
static int32_t WTLE_IF_shutDown( void )
{
    WTLE_MEM_MONITOR_START_MARKER();
/*
    free fonts, font styles

    1.get list of fontstyles from fontManager
    2. loop and get font from font styles and free it
    3. free font style.
*/
    TsLayout_delete(f_layout);
    TsLayoutOptions_delete(f_layoutOptions);
    TsLayoutControl_delete(f_layoutControl);

    TsFontStyleMgr_delete(f_fontStyleMgr);
    TsFontMgr_delete(f_fontMgr);
    TsFontEngineMgr_delete(f_fontEngineMgr);

    TsImageBufferDC_delete(f_dc);
    TsImageBufferCisco_done(&f_image);
    WTLE_MEM_MONITOR_END_MARKER_NO_TAG();
    return ( ERR_DAVINCI_OK );
}
/***************************************************************************************************************************/
static void createImageBuffer(int width, int height, TsUInt8 bkgColor, TsByte *buffer, TsUInt32 bufferSize, TsBool applyBkgColor)
{
    TsResult result;
    /* initialize an f_image buffer                                           */
    result = TsImageBufferCisco_init(&f_image, width, height, 0, NULL, 0, 0);
    if(result == TS_OK)
    {
        f_scratchBufferWidth = width;
        f_scratchBufferHeight  = height;

        /* creates and initialize a new TsDC object                             */
        f_dc = TsImageBufferCiscoDC_new(f_memMgr, &f_image);
        if(f_dc == NULL)
        {
            DBG_WTLE(("\nWTLE:ADL:  createImageBuffer(): TsImageBufferCiscoDC_new(): failed!!!, f_dc=NULL\n"));
        }
    }
    else
    {
        DBG_WTLE(("\nWTLE:ADL:  createImageBuffer(): TsImageBufferCisco_init(): failed!!!, result=%d\n", result));
    }
}
static void updateScriptToFontMapList(FONTTAG *fontTag)
{
    ScriptToFontMapLinkedList *tempList = f_scriptToFontMapListData.scripToFontMapListHead;
    ScriptToFontMapLinkedList *previousNode = NULL;
    for(;tempList; )
    {
        FONTTAG *currentFontTag = tempList->fontTag;
        DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList():script [%s] tsFont %X -- start --\n", getScriptName(fontTag->scriptId), fontTag->tsFont));
        if(currentFontTag->scriptId == fontTag->scriptId)/*Found!!! the matching script ID*/
        {
            if(currentFontTag->tsFont != fontTag->tsFont)/*oh..given font needs to be set for this ScripID, since it is new,
                                                                                then set it*/
            {
                DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList(): script %d [%s] %X -> %X\n", fontTag->scriptId, getScriptName(fontTag->scriptId),
                                                                                                            currentFontTag->tsFont,
                                                                                                            fontTag->tsFont));
                currentFontTag->tsFont = fontTag->tsFont;
                f_scriptToFontMapListData.isUpdated = TRUE;
            }
            else
            {
                DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList(): script %d [%s] tsFont %X is already set!!!\n", fontTag->scriptId, getScriptName(fontTag->scriptId), fontTag->tsFont));
            }
            break;
        }
        previousNode = tempList;
        tempList = tempList->next;
    }
    /*if the updated font is a base font then update the base font also, along with font fallback list of fonts*/
    if(fontTag->scriptId == f_scriptToFontMapListData.baseFontScriptId)
    {
        DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList():f_scriptToFontMapListData.baseFontScriptId = [%s]", getScriptName(fontTag->scriptId)));
        f_scriptToFontMapListData.baseFont = fontTag->tsFont;
    }
    if(tempList == NULL)
    {
        ScriptToFontMapLinkedList* newNode = createAFontLinkedListNode(fontTag);
        newNode->next = f_scriptToFontMapListData.scripToFontMapListHead;
        f_scriptToFontMapListData.scripToFontMapListHead = newNode;
        f_scriptToFontMapListData.isUpdated = TRUE;
        f_scriptToFontMapListData.count++;
        DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList(): add new node script %d [%s], tsFont %X\n", fontTag->scriptId, getScriptName(fontTag->scriptId), fontTag->tsFont));
    }
    DBG_WTLE(("\nWTLE:ADL: updateScriptToFontMapList():script [%s] tsFont %X -- END --\n", getScriptName(fontTag->scriptId), fontTag->tsFont));
}
static ScriptToFontMapLinkedList* createAFontLinkedListNode(FONTTAG *fontTag)
{
    ScriptToFontMapLinkedList* newNode = (ScriptToFontMapLinkedList*)WTLE_CLIENT_MALLOC(sizeof(ScriptToFontMapLinkedList));
    if(newNode)
    {
        newNode->fontTag = (FONTTAG*)WTLE_CLIENT_MALLOC(sizeof(FONTTAG));
        newNode->next = NULL;
        if(newNode->fontTag)
        {
            newNode->fontTag->tsFont = fontTag->tsFont;
            newNode->fontTag->scriptId = fontTag->scriptId;
        }
    }
    return newNode;
}
static void updateFontFallBackList(void)
{
    TsResult result;
    ScriptToFontMapLinkedList *tempList = f_scriptToFontMapListData.scripToFontMapListHead;

    if(f_scriptToFontMapListData.isUpdated == TRUE )/* is there any update in font list(add/remove)*/
    {
        uint8_t i = 0;
        if(f_fallbackList) /*reset the font fallback list*/
        {
            TsFallbackList_delete(f_fallbackList);
            f_fallbackList = NULL;
        }
        if(tempList == NULL || f_scriptToFontMapListData.count < 1)/* is there any fonts in the list, if yes, then update font fall back list*/
            return;

        f_fallbackList = TsFallbackList_new(f_memMgr);
        if(f_fallbackList ==  NULL)
            return;
        for( i = 0; tempList; i++)
        {
            result = TsFallbackList_addFont(f_fallbackList, 0, tempList->fontTag->tsFont);
            DBG_WTLE(("\nWTLE:ADL: updateFontFallBackList(): scriptId %s, fontTag %X\n",
                                                    getScriptName(tempList->fontTag->scriptId),
                                                    tempList->fontTag->tsFont));
            tempList =  tempList->next;
            CHECK_RESULT(result);
        }
        f_scriptToFontMapListData.isUpdated = FALSE;/*this avoids updating font fall back list unnecessarily*/
    }
}
static unsigned int getStringLength(void *string, uint8_t encoding)
{
    unsigned int length = 0;
    if(encoding == TS_UTF8)
    {
        uint8_t *data8 = (uint8_t *)string;
        for(;data8[length];length++);
    }
    if(encoding == TS_UTF16)
    {
        uint16_t *data16 = (uint16_t *)string;
        for(;data16[length];length++);
    }
    return length;
}
static int32_t getCurrentAnatialiasingMode(void)
{
    uint32_t osdFormat = DAVINCI_PIXEL_FORMAT_CLUT8 ;

    daVinci2D_GetOSDFormat(&osdFormat);

    if (osdFormat != DAVINCI_PIXEL_FORMAT_CLUT8)
    {
        return GLYPH_WEIGHT_8;
    }
    else
    {
        return GLYPH_MASK_8;
    }
}
static void setContainerWidth(uint32_t fitWidth, TsInt32 *containerWidth)
{
    if(fitWidth == 0)
        *containerWidth = WTLE_IF_SCRATCH_BUFFER_WIDTH;
    else
        *containerWidth = fitWidth;
}
static LLMScriptName ConvertCoreLangaugeIdToScript( ULONG core_lang_id )
{
    LLMScriptName script_id = LLM_SCR_DEFAULT;
    switch(core_lang_id)
    {
        case ASSAMESE: script_id = LLM_SCR_BENGALI;
            break;
        case BENGALI: script_id = LLM_SCR_BENGALI;
            break;
        case MANIPURI: script_id = LLM_SCR_BENGALI;
            break;
        case HINDI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case KASHMIRI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case KONKANI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case MARATHI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case NEPALI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case SANSKRIT: script_id = LLM_SCR_DEVANAGARI;
            break;
        case SINDHI: script_id = LLM_SCR_DEVANAGARI;
            break;
        case GUJARATI: script_id = LLM_SCR_GUJARATI;
            break;
        case GURMUKHI: script_id = LLM_SCR_GURMUKHI;
            break;
        case KANNADA: script_id = LLM_SCR_KANNADA;
            break;
        case MALAYALAM_OLD: script_id = LLM_SCR_MALAYALAM;
            break;
        case MALAYALAM_NEW: script_id = LLM_SCR_MALAYALAM;
            break;
        case ORIYA: script_id = LLM_SCR_ORIYA;
            break;
        case TAMIL: script_id = LLM_SCR_TAMIL;
            break;
        case TELUGU: script_id = LLM_SCR_TELUGU;
                break;
        case ARABIC: script_id = LLM_SCR_ARABIC;
            break;
        case ENGLISH: script_id = LLM_SCR_LATIN;
            break;
        case HEBREW: script_id = LLM_SCR_HEBREW;
            break;
        case RUSSIAN: script_id = LLM_SCR_CYRILLIC;
            break;
        case CHINESE: script_id = LLM_SCR_CJK;
            break;
        default: script_id = LLM_SCR_DEFAULT;
    }
        return script_id;
}
static int32_t handleErorOngetStringGlyph(TsResult result, TsFontStyle *fontStyle,
                    TsText *text, TsLayout *layout, TsTextContainer *textContainer)
{
    if(fontStyle)
        TsFontStyle_delete(fontStyle);
    if(text)
        TsText_delete(text);
    if(layout)
        TsLayout_delete(layout);
    if(textContainer)
        TsTextContainer_delete(textContainer);

    return (getMappedErrorCodeFromWTLEErrorCode(result));
}
static int32_t getMappedErrorCodeFromWTLEErrorCode(TsResult tsResult)
{
    int32_t mappedErrorCode = ERR_DAVINCI_OK;
    /*Map error codes*/
    switch(tsResult)
    {
        case TS_OK:
                                mappedErrorCode = ERR_WTLE_OK;
                                break;
        case TS_ERR:
        case TS_ERR_DATA_HAS_NULL_PTR:
        case TS_ERR_FM_INIT_FONT_ENGINE_FAILED:
        case TS_ERR_DC:
        case TS_ERR_FM_INIT_STYLE_FAILED:
                                    mappedErrorCode = ERR_WTLE_FAILED;
                                    break;
        case TS_ERR_ARGUMENT_IS_NULL_PTR:
        case TS_ERR_ARGUMENT_OUT_OF_RANGE:
        case TS_ERR_DATA_SIZE_INVALID:
        case TS_ERR_INVALID_MODE:
        case TS_ERR_INVALID_RESOURCE:
        case TS_ERR_FONT_STYLE_NOT_SET:
                                    mappedErrorCode = ERR_WTLE_BADPARAM;
                                    break;
        case TS_ERR_FREE_FAIL:
        case TS_ERR_FREE_BAD_PTR:
                                    DBG_WTLE(("\nWTLE:ADL: getMappedErrorCodeFromWTLEErrorCode(): memory Leak!!! it leads to nomem eventually, so considering this as Nomem\n"));
        case TS_ERR_MALLOC_FAIL:
        case TS_ERR_REALLOC_FAIL:
        case TS_ERR_REALLOC_BAD_PTR:
        case TS_ERR_RESIZE_FAIL:
                                    mappedErrorCode = ERR_WTLE_NOMEM;
                                    break;
        case TS_ERR_INVALID_TAG_ARGUMENT:
        case TS_ERR_RETURNED_STRING_WAS_TRUNCATED :
        case TS_ERR_POINT_NOT_IN_LAYOUT:
        case TS_ERR_LINE_EXCEEDED_ASCENDER_LIMIT:
        case TS_ERR_LINE_EXCEEDED_DESCENDER_LIMIT:
        case TS_ERR_INVALID_INLINE_IMAGE_INDEX:
        case TS_ERR_COULD_NOT_FIT_WIDTH:
        case TS_ERR_NO_CHARACTERS_LEFT_TO_COMPOSE:
        case TS_ERR_INVALID_BYTE_ORDER_MARK:
        case TS_ERR_INVALID_RESOURCE_VERSION:
        case TS_ERR_INVALID_RESOURCE_TAG:
        case TS_ERR_INVALID_CONTAINER_ID:
        case TS_ERR_NO_CONTAINERS_SPECIFIED:
        case TS_ERR_INVALID_LAYOUT_MODE:
        case TS_ERR_INVALID_SHAPE_ID:
        case TS_ERR_UNSUPPORTED_GLYPHS_FLOW:
        case TS_ERR_UNSUPPORTED_LINE_FLOW:
        case TS_ERR_INVALID_CARET:
        case TS_ERR_LINE_SPACING_ATTRIBUTES_CHANGED:
        case TS_ERR_INVALID_INLINE_IMAGE_HANDLE:
        case TS_ERR_INLINE_IMAGE:
        case TS_ERR_INLINE_IMAGE_CALLBACKS_NOT_SET:
        case TS_ERR_FALLBACKLIST_DUPLICATE_FONT:
        case TS_ERR_FALLBACKLIST_FONT_NOT_FOUND:
        case TS_ERR_FALLBACKLIST_NOT_SET:
        case TS_ERR_GLYPHMAP_NOT_FOUND:
        default:
            mappedErrorCode = ERR_WTLE_INTERNAL_ERROR;
            break;
    }
    return mappedErrorCode;
}
#ifdef WTLE_DEBUG_LOCAL
static char* getScriptName(LLMScriptName scriptId)
{
    switch(scriptId)
    {
        case LLM_SCR_NONE : return "LLM_SCR_NONE";
        case LLM_SCR_ARABIC : return "LLM_SCR_ARABIC";
        case LLM_SCR_ARMENIAN : return "LLM_SCR_ARMENIAN";
        case LLM_SCR_BALINESE : return "LLM_SCR_BALINESE";
        case LLM_SCR_BENGALI : return "LLM_SCR_BENGALI";
        case LLM_SCR_BOPOMOFO : return "LLM_SCR_BOPOMOFO";
        case LLM_SCR_BRAILLE : return "LLM_SCR_BRAILLE";
        case LLM_SCR_BUGINESE : return "LLM_SCR_BUGINESE";
        case LLM_SCR_BUHID : return "LLM_SCR_BUHID";
        case LLM_SCR_BYZANTINE_MUSIC : return "LLM_SCR_BYZANTINE_MUSIC";
        case LLM_SCR_CANADIAN : return "LLM_SCR_CANADIAN";
        case LLM_SCR_CHEROKEE : return "LLM_SCR_CHEROKEE";
        case LLM_SCR_CJK : return "LLM_SCR_CJK";
        case LLM_SCR_COPTIC : return "LLM_SCR_COPTIC";
        case LLM_SCR_CYRILLIC : return "LLM_SCR_CYRILLIC";
        case LLM_SCR_DEFAULT : return "LLM_SCR_DEFAULT";
        case LLM_SCR_DEVANAGARI : return "LLM_SCR_DEVANAGARI";
        case LLM_SCR_ETHIOPIC : return "LLM_SCR_ETHIOPIC";
        case LLM_SCR_GEORGIAN : return "LLM_SCR_GEORGIAN";
        case LLM_SCR_GLAGOLITIC : return "LLM_SCR_GLAGOLITIC";
        case LLM_SCR_GREEK : return "LLM_SCR_GREEK";
        case LLM_SCR_GUJARATI : return "LLM_SCR_GUJARATI";
        case LLM_SCR_GURMUKHI : return "LLM_SCR_GURMUKHI";
        case LLM_SCR_JAMO : return "LLM_SCR_JAMO";
        case LLM_SCR_HANGUL : return "LLM_SCR_HANGUL";
        case LLM_SCR_HANUNOO : return "LLM_SCR_HANUNOO";
        case LLM_SCR_HEBREW : return "LLM_SCR_HEBREW";
        case LLM_SCR_HIRAGANA : return "LLM_SCR_HIRAGANA" ;
        case LLM_SCR_KANNADA : return "LLM_SCR_KANNADA" ;
        case LLM_SCR_KATAKANA : return "LLM_SCR_KATAKANA" ;
        case LLM_SCR_KHMER : return "LLM_SCR_KHMER" ;
        case LLM_SCR_LAO : return "LLM_SCR_LAO" ;
        case LLM_SCR_LATIN : return "LLM_SCR_LATIN" ;
        case LLM_SCR_LIMBU : return "LLM_SCR_LIMBU" ;
        case LLM_SCR_MALAYALAM : return "LLM_SCR_MALAYALAM" ;
        case LLM_SCR_MONGOLIAN : return "LLM_SCR_MONGOLIAN" ;
        case LLM_SCR_MYANMAR : return "LLM_SCR_MYANMAR" ;
        case LLM_SCR_NKO : return "LLM_SCR_NKO" ;
        case LLM_SCR_OGHAM : return "LLM_SCR_OGHAM" ;
        case LLM_SCR_ORIYA : return "LLM_SCR_ORIYA" ;
        case LLM_SCR_PHAG : return "LLM_SCR_PHAG" ;
        case LLM_SCR_PHOENICIAN : return "LLM_SCR_PHOENICIAN" ;
        case LLM_SCR_PRIVATE : return "LLM_SCR_PRIVATE" ;
        case LLM_SCR_RUNIC : return "LLM_SCR_RUNIC" ;
        case LLM_SCR_SINHALA : return "LLM_SCR_SINHALA" ;
        case LLM_SCR_SYLOTI : return "LLM_SCR_SYLOTI" ;
        case LLM_SCR_SYRIAC : return "LLM_SCR_SYRIAC" ;
        case LLM_SCR_TAGALOG : return "LLM_SCR_TAGALOG" ;
        case LLM_SCR_TAGBANWA : return "LLM_SCR_TAGBANWA" ;
        case LLM_SCR_TAILE : return "LLM_SCR_TAILE" ;
        case LLM_SCR_TAILU : return "LLM_SCR_TAILU" ;
        case LLM_SCR_TAMIL : return "LLM_SCR_TAMIL" ;
        case LLM_SCR_TELUGU : return "LLM_SCR_TELUGU" ;
        case LLM_SCR_THAANA : return "LLM_SCR_THAANA" ;
        case LLM_SCR_THAI : return "LLM_SCR_THAI" ;
        case LLM_SCR_TIBETAN : return "LLM_SCR_TIBETAN" ;
        case LLM_SCR_TIFINAGH : return "LLM_SCR_TIFINAGH" ;
        case LLM_SCR_YI: return "LLM_SCR_YI" ;
        default:  return "--- no script id ---" ;
    }
}
static void printChar16(uint16_t *string)
{
    int i = 0;
    for (;string[i]; i++)
    {
        char ch = string[i] & 0xFF;
        DBG_WTLE(("%c", ch));
    }
}
static void printfontTagList(void)
{
    ScriptToFontMapLinkedList * tempList = f_scriptToFontMapListData.scripToFontMapListHead;

        if(tempList && f_scriptToFontMapListData.count)
        {
            unsigned char i = 0;
            for( i = 1 ; tempList ; i++)
            {
                DBG_WTLE(("\nWTLE:ADL:  %d. script %d [%s]font %X\n", i,
                                                                    tempList->fontTag->scriptId, getScriptName(tempList->fontTag->scriptId),
                                                                    tempList->fontTag->tsFont));
                tempList =  tempList->next;
            }
        }
}
#endif /*WTLE_DEBUG_LOCAL*/
#endif/*WTLE_FONT_ENGINE_USED*/

