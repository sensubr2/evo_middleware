
#define CHECK_RESULT_DBG(x, funcName, lineNo)\
    if(x != TS_OK){      \
        DBG_WTLE(("\n %s(): lineNo %d status %d\n", funcName, lineNo, x));\
        break; \
    }
#define CHECK_RESULT(x) CHECK_RESULT_DBG(x, __func__, __LINE__)

#define CHECK_POINTER_DBG(x, funcName, lineNo)\
    if(x == NULL){        \
        DBG_WTLE(("\n %s(): lineNo %d status %d\n", funcName, lineNo, x));\
        result = TS_ERR_DATA_HAS_NULL_PTR; \
        break; \
    }
#define CHECK_POINTER(x) CHECK_POINTER_DBG(x, __func__, __LINE__)

#define WTLE_IF_SCRATCH_BUFFER_WIDTH 1280
#define WTLE_IF_SCRATCH_BUFFER_HEIGHT 300
/*At present Keeping Latin(English) as base font*/
/*Better to put the basefont as 1st font in client.h */
#define WTLE_IF_DEFAULT_BASE_FONT_SCRIPT_NAME LLM_SCR_LATIN
#define WTLE_IF_FONT_BASE_CHARACTER 0X25CC /*DOTTED CIRCLE, mostly used in Indic languages when there is a missing glyph*/
#define WTLE_IF_FONT_TRUNCATION_CHARACTER 0X2026 /* unicode of ellipsis (...), ellipsis as truncation*/

/*Following are the WTLE Adaption layer error codes, WTLE font engine error codes have prefix as either 'TS' or 'FS' */
#define ERR_WTLE_OK ERR_DAVINCI_OK
#define ERR_WTLE_FAILED ERR_DAVINCI_FAILED
#define ERR_WTLE_BADPARAM ERR_DAVINCI_BADPARAM
#define ERR_WTLE_NOFONT ERR_DAVINCI_NOFONT
#define ERR_WTLE_NOMEM ERR_DAVINCI_NOMEM
/*internal error would cause either glyph-not-found character or
    blank is expected, and  it shouldn't affect the Application flow, so internal error is treated as OK w.r.t. Application*/
#define ERR_WTLE_INTERNAL_ERROR ERR_DAVINCI_OK

typedef struct _fonttag{
    TsFont *tsFont;
    int32_t scriptId;
}FONTTAG;

typedef struct _scripttofontmaplinkedlist{
    FONTTAG* fontTag;
    struct _scripttofontmaplinkedlist *next;
}ScriptToFontMapLinkedList;


typedef enum {
    LLM_SCR_NONE   = 0xFF,
    LLM_SCR_ARABIC =  0,
    LLM_SCR_ARMENIAN,
    LLM_SCR_BALINESE,
    LLM_SCR_BENGALI,
    LLM_SCR_BOPOMOFO,
    LLM_SCR_BRAILLE,
    LLM_SCR_BUGINESE,
    LLM_SCR_BUHID,
    LLM_SCR_BYZANTINE_MUSIC,
    LLM_SCR_CANADIAN,
    LLM_SCR_CHEROKEE,
    LLM_SCR_CJK,
    LLM_SCR_COPTIC,
    LLM_SCR_CYRILLIC,
    LLM_SCR_DEFAULT,
    LLM_SCR_DEVANAGARI,
    LLM_SCR_ETHIOPIC,
    LLM_SCR_GEORGIAN,
    LLM_SCR_GLAGOLITIC,
    LLM_SCR_GREEK,
    LLM_SCR_GUJARATI,
    LLM_SCR_GURMUKHI,
    LLM_SCR_JAMO,
    LLM_SCR_HANGUL,
    LLM_SCR_HANUNOO,
    LLM_SCR_HEBREW,
    LLM_SCR_HIRAGANA,
    LLM_SCR_KANNADA,
    LLM_SCR_KATAKANA,
    LLM_SCR_KHMER,
    LLM_SCR_LAO,
    LLM_SCR_LATIN,
    LLM_SCR_LIMBU,
    LLM_SCR_MALAYALAM,
    LLM_SCR_MONGOLIAN,
    LLM_SCR_MYANMAR,
    LLM_SCR_NKO,
    LLM_SCR_OGHAM,
    LLM_SCR_ORIYA,
    LLM_SCR_PHAG,
    LLM_SCR_PHOENICIAN,
    LLM_SCR_PRIVATE,
    LLM_SCR_RUNIC,
    LLM_SCR_SINHALA,
    LLM_SCR_SYLOTI,
    LLM_SCR_SYRIAC,
    LLM_SCR_TAGALOG,
    LLM_SCR_TAGBANWA,
    LLM_SCR_TAILE,
    LLM_SCR_TAILU,
    LLM_SCR_TAMIL,
    LLM_SCR_TELUGU,
    LLM_SCR_THAANA,
    LLM_SCR_THAI,
    LLM_SCR_TIBETAN,
    LLM_SCR_TIFINAGH,
    LLM_SCR_YI,
}LLMScriptName;

typedef struct _scripttofontmaplistdata{
    ScriptToFontMapLinkedList *scripToFontMapListHead;
    TsFont *baseFont;
    LLMScriptName baseFontScriptId;
    uint8_t count;
    uint8_t  isUpdated;
}ScripttoFontMapListData;
typedef struct _fontslist{
    FONTTAG fontTagArray[GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS];
    TsUInt16 count;
}FontsList;
/*******************************************************************************
 *
 *  Function Name : WTLE_FontEngine_initialise
 *  Description   : This is going to initilase the  DavinciFontEngineInterface with Davinci Font Manager and
 *                          Loads WTLE font engine
 *  Parameters   :  DavinciFontEngineInterface tag  = Davinci Font Manager interface,
 *  Returns       : Returns Davinci error code based on the result
 *
 ******************************************************************************/
int32_t WTLE_FontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface);


