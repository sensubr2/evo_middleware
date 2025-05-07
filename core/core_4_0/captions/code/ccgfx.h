/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       ccGfx.h
Purpose:    Declaration of types and interfaces for NDS GFX.

---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.1  $$Author:   powerd  $$Date:   Sep 19 2006 17:32:58  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

/****************************************************************************
 *                CCGFX (Closed Captioning Graphics) Interface
 *
 * Scope
 *
 * This Closed Captioning Graphics Library is used to glue EIA-708 DTVCC
 * aware code to device specific graphics code.  Therefore, this library
 * is aware of both 708 constructs and device specific constructs.
 *
 * Windows
 *
 * The primary construct of this graphics library is a window.  The library
 * manages 8 windows.  These windows are not to be confused with the myriad
 * of meanings for 'window' already prevalent; rather, 'window' here refers
 * to the DTVCC EIA-708 notion of a Closed Captioning window.  Moreover,
 * this interface does not impose any device implementation scheme.  That is,
 * when porting this interface to a particular device/system, one is free
 * to choose whatever scheme makes sense for the given architecture.  For
 * example, for a device with overlay capabilities, the implementor may
 * use 1 overlay surface the size of the screen, or 8 smaller ones, one for
 * each window.
 *
 * Window Identification
 *
 * Windows are identified by an integer in the range of 0 to 7.  There are
 * always 8 windows and the client of this API manages when to display and
 * hide these windows.  Most functions in the API operate on a particular
 * window, and therefore, the window ID is passed in as the first argument.
 *
 * Print Direction/Scroll Direction/Primary Direction
 *
 * This graphics library is capable of printing and scrolling in all
 * four directions as enumerated by the eCCGFX_DIRECTION enum.  The term
 * Primary Direction refers to the print direction.
 *
 * Color and Opacity
 *
 * The color and opacity arguments to these API functions are in EIA-708 DTVCC
 * terms.  This means that color is a 6-bit quantity; 2 bits each of red, green
 * and blue.  Opacity is defined by the enum eCCGFX_OPACITY and is one of:
 * oSolid, oFlash, oTransparent and oTranslucent.
 *
 * Coordinates
 *
 * All coordinate argments to these functions are in terms of rows and
 * columns.  The safe title area of the screen is divided into 15 rows
 * and either 32 or 42 columns, depending on 4:3 or 16:9 aspect ratios.
 *
 * Translucent and Transparent Opacities
 *
 * The oTranslucent opacity is some level of alpha blending that is specifed
 * by the ccgfxSetTranslucentLevel() function.
 *
 ***************************************************************************/

#ifndef CCGFX_H
#define CCGFX_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/**
 * \defgroup CCGraphics Closed Captions Graphics Module
 */

/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/*==========================================================================
Public macros.
=========================================================================*/

/* Flag to enable or disable closed caption graphics debug - should be off for release */
/* #define CC_GFX_DEBUG_ENABLED */

#define MAX(a, b) (((a) > (b)) ? (a) : (b)) /**< macro to return largest of two args */
#define MIN(a, b) (((a) < (b)) ? (a) : (b)) /**< macro to return smallest of two args */

#define CCGFX_NUM_WINDOWS     8

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/************************
 *
 *   Defines
 *
 ************************/

#define CC_AUTO_TIMER   1

/* CCGFX error codes */
#define CCGFX_NO_ERROR              0 /**< NO ERROR */
#define CCGFX_BAD_PARAMETER         1 /**< bad parameter */
#define CCGFX_COMMAND_NOT_DONE      2 /**< command not done */
#define CCGFX_WINDOW_CREATE_FAILED  3 /**< Window creation failed */
#define CCGFX_WINDOW_DELETE_FAILED  4 /**< window deletion failed */

#define CCGFX_MAX_WINDOWS 8 /**< maximum number of windows supported by CC GFX is 8 */

#ifdef CC_4BPP
#define PIXELS_TO_BYTES(pixels)     ((pixels) / 2) /**< macro defining pixels to bytes ratio */
#else
#define PIXELS_TO_BYTES(pixels)     (pixels) /**< macro defining pixels to bytes ratio */
#endif

#define CCGFX_MAX_NUM_SURFACES 1 /**< maximum number of surfaces per window */

#define CCGFX_TEXT_SEGMENT_LEN          64 /**< maximum length of text segment support by CC GFX */
#define CCGFX_NUM_TEXT_SEGMENTS         20 /**< maximum number of text segments supported by CC GFX */

#define EDGE_EFFECT_WEIGHT 2 /**< 'Thickness' of edge effects in pixels */

#define EMBOSS_CONTRAST 60 /**< How much birghter/darker on RGB scale highlight/lowloghts should be than base colour */

#define FLASH_PERIOD_MS 750 /**< Spec state 1 to 2 flashes per second */

/* defines for override mask. */
#define UPM_NONE                0x00000000 /**< no override mask bits sets */
#define UPM_ANCHOR              0x00000001 /**< set anchor override mask bit */
#define UPM_BORDER              0x00000002 /**< set border override mask bit */
#define UPM_CLEARWINDOW     0x00000004 /**< set clear window override mask bit */
#define UPM_DEFINED_CLR     0x00000008 /**< set defined clear override mask bit */
#define UPM_DEFINED_SET     0x00000010 /**< set defined set override mask bit */
#define UPM_EDGECOLOR           0x00000020 /**< set edge colour override mask bit */
#define UPM_EDGETYPE            0x00000040 /**< set edge type override mask bit */
#define UPM_EFFECT              0x00000080 /**< set effect override mask bit */
#define UPM_FILL                       0x00000100 /**< set fill override mask bit */
#define UPM_FONTSTYLE           0x00000200 /**< set font style override mask bit */
#define UPM_ITALICS             0x00000400 /**< set italics override mask bit */
#define UPM_JUSTIFY             0x00000800 /**< set justify override mask bit */
#define UPM_LOCK                0x00001000 /**< set lock override mask bit */
#define UPM_PENBG_COLOR     0x00002000 /**< set pen bg colour override mask bit */
#define UPM_PENFG_COLOR     0x00004000 /**< set pen fg colour override mask bit */
#define UPM_PENLOC              0x00008000 /**< set pen location override mask bit */
#define UPM_PENSIZE             0x00010000 /**< set pen size override mask bit */
#define UPM_PENSTYLEID          0x00020000 /**< set pen style id override mask bit */
#define UPM_PRINTDIR            0x00040000 /**< set print direction override mask bit */
#define UPM_RCCOUNT         0x00080000 /**< set anchor row/column count mask bit */
#define UPM_SCROLLDIR           0x00100000 /**< set scroll direction override mask bit */
#define UPM_UNDERLINE           0x00200000 /**< set underline override mask bit */
#define UPM_VISIBLE             0x00400000 /**< set visible override mask bit */
#define UPM_WNDSTYLEID          0x00800000 /**< set window style id override mask bit */
#define UPM_WORDWRAP            0x01000000 /**< set word wrapping override mask bit */
#define UPM_PENBG_OPACITY       0x02000000 /**< set pen bg opacity override mask bit */
#define UPM_PENFG_OPACITY       0x04000000 /**< set pen fg opacity override mask bit */

#define X_CELLS_4_3 160  /**< Number of cells in x direction in 4:3 mode */
#define X_CELLS_16_9 210 /**< Number of cells in x direction in 16:9 mode */
#define Y_CELLS 75 /**< number of cells in y direction */
#define CC_MAX_ROWS 15

#define CCGFX_MAX_STRING_LEN 8

/* Pen Override Mask */
#define CCGFX_PEN_OVERRIDE_PENSIZE_MASK 0x1
#define CCGFX_PEN_OVERRIDE_FONTSTYLE_MASK 0x2
#define CCGFX_PEN_OVERRIDE_FGCOLOR_MASK 0x4
#define CCGFX_PEN_OVERRIDE_BGCOLOR_MASK 0x8
#define CCGFX_PEN_OVERRIDE_FG_OPACITY_MASK 0x10
#define CCGFX_PEN_OVERRIDE_BG_OPACITY_MASK 0x20

/* Window Override Mask */
#define CCGFX_WND_OVERRIDE_EDGETYPE_MASK 0x40
#define CCGFX_WND_OVERRIDE_WNDCOLOR_MASK 0x80
#define CCGFX_WND_OVERRIDE_WNDOPACITY_MASK 0x100

#define CCGFX_MAKE_COLOR222(Red,Green,Blue) (((Red) << 4) |((Green) << 2) |(Blue))

/* Override color's */
#define OVERRIDE_COLOR_BLACK   CCGFX_MAKE_COLOR222(0, 0, 0) /**< black */
#define OVERRIDE_COLOR_RED     CCGFX_MAKE_COLOR222(3, 0, 0) /**< red */
#define OVERRIDE_COLOR_GREEN   CCGFX_MAKE_COLOR222(0, 3, 0) /**< green */
#define OVERRIDE_COLOR_BLUE    CCGFX_MAKE_COLOR222(0, 0, 3) /**< blue */
#define OVERRIDE_COLOR_YELLOW  CCGFX_MAKE_COLOR222(3, 3, 0) /**< yellow */
#define OVERRIDE_COLOR_MAGENTA CCGFX_MAKE_COLOR222(3, 0, 3) /**< magenta */
#define OVERRIDE_COLOR_CYAN    CCGFX_MAKE_COLOR222(0, 3, 3) /**< cyan */
#define OVERRIDE_COLOR_WHITE   CCGFX_MAKE_COLOR222(3, 3, 3) /**< white */

/************************
 *
 *   Types
 *
 ************************/
/***************************************
 * Enum:        eCC_GFX_AspectRatioT
 *
 * CC GFX aspect ratio.
 *
 ***************************************/
typedef enum
{
    eCC_GFX_ASPECT_RATIO_4_3, /**< 4:3 aspect ratio */
    eCC_GFX_ASPECT_RATIO_16_9 /**< 16:9 aspect ratio */
} eCC_GFX_AspectRatioT;

/***************************************
 * Enum:        eCCGFX_SHOWSTATE
 *
 * Show state to be applied to given window.
 *
 ***************************************/
typedef enum
{
    eHide   = 0, /**< window hidden */
    eShow   = 1 /**< window visible */
} eCCGFX_SHOWSTATE;

/***************************************
 * Enum:        eCCGFX_JUSTIFY
 *
 * Justify is a text justification attribute.
 *
 ***************************************/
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
    oTransparent    = 3,
    eOpacityDefault          = 4
} eCCGFX_OPACITY ;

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
    eRightDropShadow    = 5,
    eEdgeTypeDefault                  = 6
} eCCGFX_EDGE ;

/***************************************
 * Enum:        eCCGFX_PENSIZE
 *
 * Pens come in three sizes.
 *
 ***************************************/
typedef enum
{
    eSmall     = 0,
    eStandard  = 1,
    eLarge     = 2,
    ePenSizeDefault     = 3
} eCCGFX_PENSIZE ;

/***************************************
 * Enum:        eCCGFX_PENSIZE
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
    fs7_SmallCaps       = 7,
    eFontStyleDefault               = 8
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
} CCGFX_ANCHOR_PT ;

/***************************************
 * Enum:        eCCGFX_TEXT_TAG
 *
 * Gives the type of the Closed Caption text.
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
}eCCGFX_TEXT_TAG;

typedef struct
{
    eCCGFX_PENSIZE      PenSize ;
    eCCGFX_FONTSTYLE    FontStyle ;
    eCCGFX_OPACITY      FgOpacity;
    eCCGFX_OPACITY      BgOpacity;
    UBYTE               FgColor;
    UBYTE               BgColor;
} CCGFX_PEN_OVERRIDE_ATTR ;

typedef struct
{
    eCCGFX_EDGE         EdgeType ;
    eCCGFX_OPACITY      WndOpacity;
    UBYTE               WndColor;
} CCGFX_WND_OVERRIDE_ATTR ;

typedef struct
{
    eCCGFX_PENSIZE      PenSize ;
    eCCGFX_FONTSTYLE    FontStyle ;
    eCCGFX_TEXT_TAG     TextTag ;
    eCCGFX_OFFSET       Offset ;
    eCCGFX_YESNO        Italics ;
    eCCGFX_YESNO        Underline ;
    eCCGFX_EDGE         EdgeType ;

    /* PenCmd1 comprises (from top) 3 bits pen size, 1 bit italic, 1 bit underline, 3 bits font style */
    UBYTE               PenCmd1;
    /* PenCmd2 comprises (from top) 5 unused bits, 3 bits edge type */
    UBYTE               PenCmd2;

} CCGFX_PEN_ATTR ;

typedef struct
{
    UBYTE               FgColor;
    eCCGFX_OPACITY      FgOpacity;
    UBYTE               BgColor;
    eCCGFX_OPACITY      BgOpacity;
    UBYTE               EdgeColor;

    /* foreground byte comprises top two bits for opacity, lower 6 bits for rgb colour */
    UBYTE               Foreground;
    /* background byte comprises top two bits for opacity, lower 6 bits for rgb colour */
    UBYTE               Background;
    /* edge byte comprises lowest 6 bits for rgb colour */
    UBYTE               Edge;

} CCGFX_PEN_COLOR ;



typedef struct
{
    /* attributes */
    CCGFX_PEN_ATTR      Attr ;

    /* color */
    CCGFX_PEN_COLOR     Color ;

    int                 Row ;
    int                 Col ;
    int                 LocationChanged;
} CCGFX_PEN ;

typedef struct
{
    ULONG               RowLock ;
    ULONG               ColLock ;
    ULONG               Priority ;
    ULONG               RelativePos ;
    ULONG               AnchorVert ;
    ULONG               AnchorHorz ;
    CCGFX_ANCHOR_PT     AnchorPoint ;
    int                 RowCount ;
    int                 ColCount ;
    USHORT              width;
    USHORT              height;
    USHORT              row_height;
    USHORT              col_width;
    ULONG               x_pos;
    ULONG               y_pos;

    /* the following are ignored by ccgfxCreateWindow */
    ULONG               Visible ;
    ULONG               WndStyleID ;
    ULONG               PenStyleID ;
} CCGFX_WINDOW_DEF ;

typedef struct
{
    eCCGFX_JUSTIFY      Justify ;
    eCCGFX_DIRECTION    PrintDirection ;
    eCCGFX_DIRECTION    ScrollDirection ;
    eCCGFX_YESNO        WordWrap ;
    eCCGFX_EFFECT       DisplayEffect ;
    eCCGFX_DIRECTION    EffectDirection ;
    ULONG               EffectSpeed ;
    ULONG               FillColor ;
    eCCGFX_OPACITY      FillOpacity ;
    eCCGFX_EDGE         BorderType ;
    ULONG               BorderColor ;
} CCGFX_WINDOW_ATTR ;

typedef struct
{
    USHORT      ch ;
    UBYTE       PenCmd1;
    UBYTE       PenCmd2;
    UBYTE       FgColorByte;
    UBYTE       BgColorByte;
    UBYTE       EdgeColorByte;

} CCGFX_TS_ELEMENT ;

typedef struct
{
    int                 fRenderNeeded ;
    int                 iBeyondLastChar ;
    int                 fContainsFlash ;
    CCGFX_TS_ELEMENT    aCharInfo[CCGFX_TEXT_SEGMENT_LEN] ;

} CCGFX_TEXT_SEGMENT ;

typedef struct
{
    int                 TsRowScrollAdj ;
    CCGFX_TEXT_SEGMENT  aTextSeg[CCGFX_NUM_TEXT_SEGMENTS] ;

} CCGFX_WND_BUF ;

typedef struct
{
    UBYTE                   WndId;

    /* Define Window */
    CCGFX_WINDOW_DEF        WindowDef ;

    /* Window Attributes */
    CCGFX_WINDOW_ATTR       WindowAttr ;

    /* Pen */
    CCGFX_PEN               Pen ;

    CCGFX_WND_BUF           WndBuf ;
    UBYTE                   ccgfxCreated ;
    int                     rWindow ;
    int                     cWindow ;

    UBYTE                   flash_cycle_state;

    UBYTE                   num_surfaces;

    USHORT                  row_render_x;
    USHORT                  win_render_y;
    MEMORY_TAG              win_render_buff[CCGFX_MAX_NUM_SURFACES];
#ifdef CC_AUTO_TIMER
    UBYTE auto_delete_timerid;      /* Timer ID for auto-delete */
#endif

} CCGFX_WINDOW ;

typedef struct
{
    USHORT      x;
    USHORT      y;
    USHORT      width;
    USHORT      height;
    USHORT      video_width;
    USHORT      video_height;
}CCGFX_WINDOW_SAFE_AREA;

typedef struct stCC_GFX_Params_tag
{
    eCC_GFX_AspectRatioT    tAspectRatio;
    CCGFX_WINDOW_SAFE_AREA  safe_area;
} stCC_GFX_ParamsT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/****************************************************************
 *
 * Function:        ccgfxInit
 *
 * Input: None
 *
 * Output: None
 *
 * Returns:
 *
 * Description:
 *
 * Initialises this module.
 *
 *****************************************************************/
STATUS CCGFX_Init(void);

/************************
 *
 *   Window Commands
 *
 ************************/
/****************************************************************
 *
 * Function:        CCGFX_CreateWindow
 *
 * Input:            WndId              window identifier
 *                      pstWindowDef   Window definition structure
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function creates a window with the Wnd Definition parameters.
 *
 *****************************************************************/
STATUS CCGFX_CreateWindow(UBYTE wnd_id, CCGFX_WINDOW_DEF * pstWindowDef);

/****************************************************************
 *
 * Function:        CCGFX_DeleteWindow
 *
 * Input:            pstWindow   Window instance
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function deletes the window 
 *
 *****************************************************************/
STATUS CCGFX_DeleteWindow(CCGFX_WINDOW * pstWindow);

/****************************************************************
 *
 * Function:        CCGFX_ClearWindow
 *
 * Input:            pstWindow   Window instance
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function clears the window 
 *
 *****************************************************************/
STATUS CCGFX_ClearWindow(CCGFX_WINDOW * pstWindow);

/****************************************************************
 *
 * Function:        CCGFX_SetPenColor
 *
 * Input:            pstCGWindow   Window instance
 *                      pstPenColor     Pen color attributes to be set to the window
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the Pen Color attributes to the window 
 *
 *****************************************************************/
STATUS CCGFX_SetPenColor(CCGFX_WINDOW* pstCGWindow, CCGFX_PEN_COLOR * pstPenColor);

/****************************************************************
 *
 * Function:        CCGFX_SetPenLocation
 *
 * Input:            pstWindow   Window instance
 *                      row             Pen Row position
 *                      column        Pen Column position
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the Current Pen Location to the window 
 *
 *****************************************************************/
STATUS CCGFX_SetPenLocation(CCGFX_WINDOW * pstWindow, UBYTE row, UBYTE column);

/****************************************************************
 *
 * Function:        ccgfxSetWindowAttributes
 *
 * Input:            pstCGWindow       Window instance
 *                      pstCGWindowAttr  Window attributes to be set to the window
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the given window's attributes
 *
 *****************************************************************/
STATUS CCGFX_SetWindowAttributes(CCGFX_WINDOW* pstCGWindow, CCGFX_WINDOW_ATTR * pstCGWindowAttr);

/****************************************************************
 *
 * Function:        CCGFX_SetPenAttributes
 *
 * Input:            pstWindow      Window instance
 *                      pstCGPenAttr  Pen attributes to be set to the window
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the given Pen attributes to the window.
 *
 *****************************************************************/
STATUS CCGFX_SetPenAttributes(CCGFX_WINDOW * pstCGWindow, CCGFX_PEN_ATTR * pstCGPenAttr);

/****************************************************************
 *
 * Function:        CCGFX_SetActiveWindow
 *
 * Input:            WndId              window identifier
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function sets the window with the window id as the active window.
 *
 *****************************************************************/
STATUS CCGFX_SetActiveWindow(UBYTE wnd_id);

/****************************************************************
 *
 * Function:        CCGFX_RENDER_AccumulateChar
 *
 * Input:            pstWindow      Window instance
 *                      ch                  Character which need to be accumulated
 *
 * Output:
 *
 * Returns:         <none>
 *
 * Description:
 *
 * This function accumulates the characters, which needs to be displayed in the window.
 *
 *****************************************************************/
void CCGFX_RENDER_AccumulateChar(CCGFX_WINDOW * pstWindow, USHORT ch);

/****************************************************************
 *
 * Function:        CCGFX_ShowWindow
 *
 * Input:            pstWindow   Window instance
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function Displays the window 
 *
 *****************************************************************/
STATUS CCGFX_ShowWindow(CCGFX_WINDOW * pstWindow);

/****************************************************************
 *
 * Function:        CCGFX_ShowWindow
 *
 * Input:            pstWindow   Window instance
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function Hide's the window 
 *
 *****************************************************************/
STATUS CCGFX_HideWindow(CCGFX_WINDOW * pstWindow);

/****************************************************************
 *
 * Function:        CCFGX_ToggleWindow
 *
 * Input:            pstWindow   Window instance
 *
 * Output:
 *
 * Returns:         STATUS
 *
 * Description:
 *
 * This function toggles the window display state.
 *
 *****************************************************************/
STATUS CCFGX_ToggleWindow(CCGFX_WINDOW * pstWindow);

/************************
 *
 *   Functionalities corresponding to Window commands
 *
 ************************/
STATUS ccgfxWndDestroy(CCGFX_WINDOW * pstWindow);

STATUS ccgfxWndShow(CCGFX_WINDOW * pstWindow, eCCGFX_SHOWSTATE stShowState);

void ccgfxWndClear(CCGFX_WINDOW * pstWindow);

/************************
 *
 *   Scrolling
 *
 ************************/
void ccgfxScroll(CCGFX_WINDOW * pstWindow);

void ccgfxFillRow(CCGFX_WINDOW * pstWindow, int row);

/************************
 *
 *   Rendering
 *
 ************************/
void ccgfxRenderBegin(CCGFX_WINDOW * pstWindow, int row, int ts);

void ccgfxRenderChar(CCGFX_WINDOW * pstWnd, USHORT ch);

void ccgfxRenderEnd(CCGFX_WINDOW * pstWindow);

/************************
 *
 *   Pen Attributes
 *
 ************************/
void ccgfxSetPenFgColor(CCGFX_WINDOW * pstWindow, UBYTE ubColour);

void ccgfxSetPenFgOpacity(CCGFX_WINDOW * pstWindow, eCCGFX_OPACITY Opacity);

void ccgfxSetPenBgColor(CCGFX_WINDOW * pstWindow, UBYTE ubColour);

void ccgfxSetPenBgOpacity(CCGFX_WINDOW * pstWindow, eCCGFX_OPACITY Opacity);

void ccgfxSetPenSize(CCGFX_WINDOW * pstWindow, eCCGFX_PENSIZE PenSize) ;

void ccgfxSetPenFontStyle(CCGFX_WINDOW * pstWindow, eCCGFX_FONTSTYLE FontStyle) ;

void ccgfxSetPenItalics(CCGFX_WINDOW * pstWindow, BOOLEAN bItalics) ;

void ccgfxSetPenUnderline(CCGFX_WINDOW * pstWindow, BOOLEAN bUnderline) ;

void ccgfxSetPenEdge(CCGFX_WINDOW * pstWindow, eCCGFX_EDGE EdgeType, UBYTE ubEdgeColor) ;

STATUS CCGFX_SetColorBits(UBYTE * pubByte, UBYTE ubColor);

STATUS CCGFX_SetOpacityBits(UBYTE * pubByte, UBYTE ubColor);

UBYTE CCGFX_GetColor(UBYTE * pubByte);

UBYTE CCGFX_GetOpacity(UBYTE * pubByte);

STATUS CCGFX_SetUnderlineCmd(UBYTE * pubByte, BOOLEAN bUnderline);

BOOLEAN CCGFX_GetUnderlineCmd(UBYTE * pubByte);

STATUS CCGFX_SetItalicCmd(UBYTE * pubByte, BOOLEAN bItalic);

BOOLEAN CCGFX_GetItalicCmd(UBYTE * pubByte);

STATUS CCGFX_SetPenSizeCmd(UBYTE * pubByte, UBYTE ubPenSize);

STATUS CCGFX_SetEdgeTypeBits(UBYTE * pubByte, UBYTE edge_type);

UBYTE CCGFX_GetPenSizeCmd(UBYTE * pubByte);

STATUS CCGFX_SetPenFontStyleCmd(UBYTE * pubByte, UBYTE ubPenSize);

UBYTE CCGFX_GetPenFontStyleCmd(UBYTE * pubByte);

/************************
 *
 *   Character Dimensions
 *
 ************************/
USHORT ccgfxGetCharWidth(CCGFX_WINDOW * pstWnd, USHORT ch);

void ccgfxGetMaxCharSize(USHORT *width, USHORT *height, USHORT font_style,USHORT pen_size);

/************************
 *
 *   Window Attributes
 *
 ************************/
UBYTE ccgfxGetActiveWindow(void);

CCGFX_WINDOW* CCGFX_GetWindowInstance(UBYTE wnd_id);

ULONG ccgfxGetWndFillColour(CCGFX_WINDOW *this_window, BOOLEAN flash);

/************************
 *
 *   Window Render/Display
 *
 ************************/
void ccgfxUpdateWindow(CCGFX_WINDOW *this_window);

void CCGFX_RENDER_RenderWnd(CCGFX_WINDOW * pw);

void CCGFX_RENDER_RenderRow(CCGFX_WINDOW * pw, int Row, int ts, BOOLEAN fForce, BOOLEAN fDrawChar);

void CCGFX_ClearAllTextSegments(CCGFX_WINDOW * pw);

void CCGFX_ClearTextSegment(CCGFX_WINDOW * pw, int ts);

void CCGFX_GetFontInfo(eCCGFX_PENSIZE *size, eCCGFX_FONTSTYLE *style);

/************************
 *
 *   Output onScreen Display
 *
 ************************/
STATUS CCGFX_RENDER_SetOverrides(APICC_CONFIG_PARAMS * pstDisplayAttr);

USHORT CCGFX_RENDER_GetPenOverrides(CCGFX_PEN_OVERRIDE_ATTR * pstDisplayAttr);

USHORT CCGFX_RENDER_GetWndOverrides(CCGFX_WND_OVERRIDE_ATTR * pstDisplayAttr);

UBYTE ccgfxConvertOverrideColor(APICC_COLOUR eColor);

eCCGFX_EDGE ccgfxConvertOverrideEdgeType(APICC_BORDER_STYLE eBorderStyle);

eCCGFX_FONTSTYLE ccgfxConvertOverrideFontStyle(APICC_FONT eFontStyle);

eCCGFX_OPACITY ccgfxConvertOverrideOpacity(APICC_OPACITY eOpaciy);

eCCGFX_PENSIZE ccgfxConvertOverridePenSize(APICC_PEN_SIZE ePenSize);

STATUS CCGFX_SetAspectRatio(eCC_GFX_AspectRatioT eAspectRatio);

eCC_GFX_AspectRatioT CCGFX_GetAspectRatio(void);

STATUS CCGFX_SetWindowSafeArea(void);

void CCGFX_GetWindowSafeArea(CCGFX_WINDOW_SAFE_AREA * safe_area);

STATUS ccgfxPrepareStringBasedOnFontType(
                            UBYTE font_type,
                            USHORT ch,
                            UBYTE *string_out);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* CCGFX_H */

/*==========================================================================
End of File.
=========================================================================*/

