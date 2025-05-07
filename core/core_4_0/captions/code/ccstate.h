/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC State
*  File Name           :    ccstate.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Wed 06 April 2005
*
*  Description         :    Closed Captioning State Machine
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.15  $$Author:   parsonsn  $$Date:   Sep 21 2007 11:02:22  $
*
******************************************************************************/

#ifndef CC_STATE_H_INCLUDED
#define CC_STATE_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/************************
 *
 *   Defines/Macros
 *
 ************************/

/* Number of supported windows */
#define CC_MAX_WINDOWS                      8

/**< maximum length of text segment support by CC GFX */
#define CCGFX_TEXT_SEGMENT_LEN              64 

/**< maximum number of text segments supported by CC GFX */
#define CCGFX_NUM_TEXT_SEGMENTS             20 

/* Makes a valid pen_size value (0, 1 or 2).
 * This macro is used on CC_PEN_STYLE::PenSize member which is 2 bit and may
 * exceed 2.  If 3 is defined, it is changed to 2 (Large)
 * see CEA CEB-10-A, section 9.2.2.2.
 */
#define CC_GET_SAFE_FONT_SIZE(pen_size)     (((pen_size) > 2) ? 2 : (pen_size))
#define CC_GET_SAFE_FONT_STYLE(font_style)     (((font_style) > 7) ? 0 : (font_style))


/* Milliseconds idle time before a caption window is automatically deleted. */
#ifdef CAPTIONS_DTVLA_USED
/* Specification Of Subtitling for Galaxy Latin America Project Version 2.2 October 5, 1997 */
/* Section 2.7 Constraints Of Sub-title Bitstreams 11) There is a 6 second time-out on subtitles.. */
#define CC_AUTO_DELETE_TIMEOUT_MS           6000
#else
#define CC_AUTO_DELETE_TIMEOUT_MS           30000
#endif

/***************************************
 * Typedef:        CC_COLOR
 *
 * Holds a RGBO colour for closed captions
 * The format is:
 *
 * Bit  76543210
 *      oorrggbb
 *
 ***************************************/
typedef UBYTE                   CC_COLOR;

#define CC_MAKE_COLOR(r, g, b, o)   (((UBYTE)(o) << 6) | ((UBYTE)(r) << 4) | ((UBYTE)(g) << 2) | (UBYTE)(b))
#define CC_GET_O(color)             (((UBYTE)(color) >> 6) & 0x03)
#define CC_GET_R(color)             (((UBYTE)(color) >> 4) & 0x03)
#define CC_GET_G(color)             (((UBYTE)(color) >> 2) & 0x03)
#define CC_GET_B(color)             ((UBYTE)(color) & 0x03)
#define CC_COLOR_TRANSPARENT        CC_MAKE_COLOR(0, 0, 0, oTransparent)
#define CC_COLOR_WHITE              CC_MAKE_COLOR(2, 2, 2, oSolid)
#define CC_COLOR_BLACK              CC_MAKE_COLOR(0, 0, 0, oSolid)
#define CC_COLOR_RED                CC_MAKE_COLOR(2, 0, 0, oSolid)
#define CC_COLOR_GREEN              CC_MAKE_COLOR(0, 2, 0, oSolid)
#define CC_COLOR_BLUE               CC_MAKE_COLOR(0, 0, 2, oSolid)
#define CC_COLOR_YELLOW             CC_MAKE_COLOR(2, 2, 0, oSolid)
#define CC_COLOR_MAGENTA            CC_MAKE_COLOR(2, 0, 2, oSolid)
#define CC_COLOR_CYAN               CC_MAKE_COLOR(0, 2, 2, oSolid)


/***************************************
 * Typedef:        CC_DRAW_FLAGS
 *
 * Bitwise flags for drawing updates.
 *
 ***************************************/
typedef enum
{
    /* The window state has changed
     *  On DefineWindow
     *  On DeleteWindow */
    CC_DRAW_WINDOW_STATE = 1,

    /* One or more display rows must be rendered.  Each row must be checked
     * for .fRenderNeeded flag set TRUE.
     *  On DefineWindow 
     *  On Rendered character */
    CC_DRAW_ROW = 2,

    /* The window dimensions must be recalculated
     *  On DefineWindow 
     *  On SetPenAttributes - font size change */
    CC_DRAW_WINDOW_DIMENSIONS = 4,

    /* The window background has changed - colour, border, etc.
     *  On DefineWindow 
     *  On SetWindowAttributes */
    CC_DRAW_WINDOW_BACKGROUND = 8,
    
    /* The window visiblity has changed - show or hide.
     *  On DefineWindow
     *  On HideWindow
     *  On ShowWindow
     *  On ToggleWindow */
    CC_DRAW_WINDOW_VISIBLE = 16,
    
    /* The window priority has changed
     * On DefineWindow */
    CC_DRAW_WINDOW_PRIORITY = 32

} CC_DRAW_FLAGS;


/***************************************
 * Enum:        eCCGFX_YESNO
 *
 * Boolean enum.
 *
 ***************************************/
typedef enum
{
    No      = 0,
    Yes     = 1
} eCCGFX_YESNO ;


/***************************************
 * Enum:        eCCGFX_JUSTIFY
 *
 * Justify is a window attribute.
 *
 ***************************************/
 /** CC GFX text justification attribute */
typedef enum
{
    jLeft   = 0, /**< left justification */
    jRight  = 1, /**< right justification */
    jCenter = 2, /**< center justification */
    jFull   = 3 /**< full justification */
} eCCGFX_JUSTIFY;


/***************************************
 * Enum:        eCCGFX_DIRECTION
 *
 * This enum specifies the possible
 * directions for PrintDirection and
 * ScrollDirection, both of which
 * are window attributes.
 *
 ***************************************/
typedef enum
{
    dLeftToRight    = 0,
    dRightToLeft    = 1,
    dTopToBottom    = 2,
    dBottomToTop    = 3
} eCCGFX_DIRECTION ;


/***************************************
 * Enum:        eCCGFX_EFFECT
 *
 * This enum specifies the possible
 * effect types which govern how
 * windows are to be shown/hidden.
 *
 ***************************************/
typedef enum
{
    fxSnap  = 0,
    fxFade  = 1,
    fxWipe  = 2
} eCCGFX_EFFECT ;


/***************************************
 * Enum:        eCCGFX_OPACITY
 *
 * Pen and window colors have an
 * associated opacity, enum'ed here.
 * The oTranslucent opacity is alpha
 * blending with some unspecified
 * alpha value.
 *
 ***************************************/
typedef enum
{
    oSolid          = 0,
    oFlash          = 1,
    oTranslucent    = 2,
    oTransparent    = 3
} eCCGFX_OPACITY;


/***************************************
 * Enum:        eCCGFX_EDGE
 *
 * This enum specifies the pen edge 
 * types, also known as font outlines.
 *
 ***************************************/
typedef enum
{
    eNone               = 0,
    eRaised             = 1,
    eDepressed          = 2,
    eUniform            = 3,
    eLeftDropShadow     = 4,
    eRightDropShadow    = 5
} eCCGFX_EDGE ;


/***************************************
 * Enum:        eCCGFX_PENSIZE
 *
 * Pens come in three sizes.
 *
 ***************************************/
typedef enum
{
    psSmall     = 0,
    psStandard  = 1,
    psLarge     = 2
} eCCGFX_PENSIZE ;


/***************************************
 * Enum:        eCCGFX_FONTSTYLE
 *
 * Pens come in 8 loosely defined
 * font styles.
 *
 ***************************************/
typedef enum
{
    fs0_Default         = 0,
    fs1_MonoSerifs      = 1,
    fs2_PropSerifs      = 2,
    fs3_Mono            = 3,
    fs4_Prop            = 4,
    fs5_Casual          = 5,
    fs6_Cursive         = 6,
    fs7_SmallCaps       = 7
} eCCGFX_FONTSTYLE ;


/***************************************
 * Enum:        eCCGFX_OFFSET
 *
 * This enum specifies the vertical
 * offset of a character.
 *
 ***************************************/
typedef enum
{
    osSubscript     = 0,
    osNormal        = 1,
    osSuperscript   = 2
} eCCGFX_OFFSET ;


/***************************************
 * Enum:        CCGFX_ANCHOR_PT
 *
 * A window's anchor point is declared
 * to be one of the following 9
 * locations.
 *
 ***************************************/
typedef enum
{
    ap_0_UpperLeft      ,
    ap_1_UpperCenter    ,
    ap_2_UpperRight     ,
    ap_3_MidLeft        ,
    ap_4_MidCenter      ,
    ap_5_MidRight       ,
    ap_6_LowerLeft      ,
    ap_7_LowerCenter    ,
    ap_8_LowerRight
} CCGFX_ANCHOR_PT;


/***************************************
 * Typedef:        CC_TEXT_TAG
 *
 * A window's attributes.
 *
 ***************************************/
typedef enum
{
    eTEXT_TAG_0_DIALOG,                 /* 0 - Dialog */
    eTEXT_TAG_1_SOURCE_SPEAKER_ID,      /* 1 - Source or speaker ID */
    eTEXT_TAG_2_ELECTRONIC_VOICE,       /* 2 - Electronically reproduced voice */
    eTEXT_TAG_3_ALTERNATE_LANGUAGE,     /* 3 - Dialog in language other than primary */
    eTEXT_TAG_4_VOICEOVER,              /* 4 - Voiceover */
    eTEXT_TAG_5_AUDIBLE_TRANSLATION,    /* 5 - Audible Translation */
    eTEXT_TAG_6_SUBTITLE_TRANSLATION,   /* 6 - Subtitle Translation */
    eTEXT_TAG_7_VOICE_QUALITY,          /* 7 - Voice quality description */
    eTEXT_TAG_8_SONG_LYRICS,            /* 8 - Song Lyrics */
    eTEXT_TAG_9_SOUND_EFFECT,           /* 9 - Sound effect description */
    eTEXT_TAG_10_MUSICAL_SCORE,         /* 10 - Musical score description */
    eTEXT_TAG_11_EXPLETIVE,             /* 11 - Expletive */
    eTEXT_TAG_12_UNDEFINED,             /* 12 - (undefined) */
    eTEXT_TAG_13_UNDEFINED,             /* 13 - (undefined) */
    eTEXT_TAG_14_UNDEFINED,             /* 14 - (undefined) */
    eTEXT_TAG_15_HIDDEN                 /* 15 - Text not to be displayed */

} CC_TEXT_TAG;


/***************************************
 * Typedef:        CC_WINDOW_ATTR
 *
 * A window's attributes.
 *
 ***************************************/
typedef struct         
{      
    unsigned Justify           : 2;
    unsigned PrintDirection    : 2;  
    unsigned ScrollDirection   : 2;      
    unsigned WordWrap          : 1;               
    unsigned DisplayEffect     : 2;            
    unsigned EffectDirection   : 2;         
    unsigned EffectSpeed       : 4;     
    unsigned BorderType        : 3;  
    CC_COLOR FillColor;
    CC_COLOR BorderColor;     

} CC_WINDOW_ATTR;


/***************************************
 * Typedef:        CC_PEN_STYLE
 *
 * A pen's colour and attributes.
 *
 ***************************************/
typedef struct  
{     
    /* Attributes */
    unsigned PenSize    : 2;
    unsigned FontStyle  : 3;    
    unsigned TextTag    : 4;         
    unsigned Offset     : 2;     
    unsigned Italics    : 1;                  
    unsigned Underline  : 1;  
    unsigned EdgeType   : 3;  

    /* Colour settings */
    CC_COLOR FgColor;
    CC_COLOR BgColor;
    CC_COLOR EdgeColor;

} CC_PEN_STYLE;
                  

/***************************************
 * Typedef:        CCGFX_TS_ELEMENT
 *
 * A single character element.
 *
 ***************************************/
typedef struct
{
    USHORT ch;
    CC_PEN_STYLE pen_style;
    
} CCGFX_TS_ELEMENT;


/***************************************
 * Typedef:        CCGFX_TEXT_SEGMENT
 *
 * A text segment.
 *
 ***************************************/
typedef struct
{
    int                 fRenderNeeded ;
    USHORT                 iBeyondLastChar ;
    CCGFX_TS_ELEMENT    aCharInfo[CCGFX_TEXT_SEGMENT_LEN];
    
} CCGFX_TEXT_SEGMENT;


/***************************************
 * Typedef:        CCGFX_WND_BUF
 *
 * A window text buffer.
 *
 ***************************************/
typedef struct
{
    UBYTE                 TsRowScrollAdj ;
    CCGFX_TEXT_SEGMENT  aTextSeg[CCGFX_NUM_TEXT_SEGMENTS];
    
} CCGFX_WND_BUF;

typedef enum
{
    CC_NOT_VISIBLE = 0,
    CC_VISIBLE = 1,
    CC_NEWLY_VISIBLE = 2
} CC_VISIBLE_STATE;

/***************************************
 * Typedef:        CC_WINDOW
 *
 * Holds the current state for a
 * display window.
 *
 ***************************************/
 
typedef struct cc_window
{
    unsigned priority              : 3;
    unsigned relative_positioning  : 1;
    unsigned anchor_point          : 4;
    unsigned anchor_vertical       : 7;
    unsigned anchor_horizontal     : 8;
    unsigned row_count             : 4;
    unsigned column_count          : 6;
    unsigned row_lock              : 1;
    unsigned column_lock           : 1;
    unsigned visible               : 2;
    unsigned is_defined            : 1;

    CC_WINDOW_ATTR window_attr;     /* Current window attributes */
    CC_PEN_STYLE pen_style;         /* Current pen style */
    UBYTE pen_row;                  /* Current pen row */
    UBYTE pen_col;                  /* Current pen column */

    CCGFX_WND_BUF WndBuf;           /* Window text buffer */

    USHORT line_scroll_counter;     /* Number of lines scrolled in window */

    UBYTE draw_flags;               /* Bitwise drawing update flags */

    UBYTE auto_delete_timerid;      /* Timer ID for auto-delete */

    ULONG serial;                   /* Serial number to track creation time */

} CC_WINDOW;



/***************************************
 * Typedef:        CC_STATE
 *
 * Holds an entire state of the
 * CC display.
 *
 ***************************************/
typedef struct cc_state
{
    CC_WINDOW windows[CC_MAX_WINDOWS];  /* Array of screen windows */
    UBYTE current_window;               /* Index of the current window */
    CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT aspect_ratio;  /* Current aspect ratio */
    UBYTE update_flag_request_count;    /* Current number of outstanding
                                         * update requests. */
} CC_STATE;




/****************************************************************************
 *
 *  Function Name : ccStateInit
 *  Description   : Initialises the decoding state (background state).
 *                  Can be called repeatedly to re-initialise the state.
 *
 *  Arguments In  : 
 *                   
 *  Modifies      :
 *  Returns       : OK      Initialisation successful.
 *                  ERROR   Unspecified error occured.
 *
 ******************************************************************************/
extern STATUS ccStateInit(void);


/****************************************************************************
 *
 *  Function Name : ccStateGet
 *  Description   : Locks a mutex on the CC state cache and returns
 *                  a pointer to the state structure.  While the mutex is 
 *                  locked no other thread can gain access to it.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
extern CC_STATE *ccStateGet(void);

 
/****************************************************************************
 *
 *  Function Name : ccStateGetUnlocked
 *  Description   : Retrieves a pointer to the internal CC state structure.
 *                  No lock is made on the CC_STATE as the caller must
 *                  assume the state has already been locked.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
extern CC_STATE *ccStateGetUnlocked(void);

 
 /****************************************************************************
 *
 *  Function Name : ccStateRelease
 *  Description   : Unlocks the mutex on the CC state cache, allowing
 *                  other tasks access to it.
 *
 *  Arguments In  : 
 *                  
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 ******************************************************************************/
extern void ccStateRelease(void);


/****************************************************************************
 *
 *  Function Name : ccStateSetAspectRatio
 *  Description   : Sets the aspect ratio for the background state.
 *
 *  Arguments In  : aspect_ratio    Enum value for the aspect ratio:
 *                                  eIntendedDisplayAspectRatio_4_3  
 *                                  eIntendedDisplayAspectRatio_16_9 
 *                                  eIntendedDisplayAspectRatio_NONE
 *                   
 *  Modifies      :
 *  Returns       : CC_STATE pointer
 *    
 *****************************************************************************/
extern void ccStateSetAspectRatio(CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT aspect_ratio);

#ifdef __cplusplus
};
#endif

#endif /* CC_STATE_H_INCLUDED */
