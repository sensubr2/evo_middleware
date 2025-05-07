/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       gfxwrap.h
Purpose:    Declaration of graphics types and interfaces utilised by the CC stack
            to render captions on the OSD. 
            
            These interfaces are implemented by the client.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   parryr  $$Date:   Feb 01 2007 17:27:52  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCS_CLIENTGRAPHICS_H
#define CCS_CLIENTGRAPHICS_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/**
 * \defgroup ClientGraphics Closed Captions Client Graphics
 * \ingroup Parser
 * \brief Closed captions client graphics module
 */

/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

#define CCS_FCC_MINIMUM_ENABLED                            0x0000 /** Set to 1 to enable FCC minimum implementtaion **/
#define CCS_OVERRIDE_ATTRIBUTES_ENABLED                    0x0001 /** Set to 1 to enable user overrides **/

/* Define for attributes mask */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_SIZE_MASK          0x0001 /**< pen size mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_FONT_STYLE_MASK    0x0002 /**< pen font style mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_OPACITY_MASK       0x0004 /**< pen opacity mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_EDGE_TYPE_MASK     0x0008 /**< pen edge type mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_FG_COLOR_MASK      0x0010 /**< pen foreground colour mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_PEN_EDGE_COLOR_MASK    0x0020 /**< pen edge colour mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_WINDOW_COLOR_MASK      0x0040 /**< window fill colour mask bit */
#define CCS_CLIENTGRAPHICS_OVERRIDE_WINDOW_OPACITY_MASK    0x0080 /**< window fill opacity mask bit */

/*==========================================================================
Public macros.
=========================================================================*/

/** macro to convert r,g,b colour to ubyte colour */
#define CCS_CLIENTGRAPHICS_MAKE_COLOR222(Red,Green,Blue) (((Red) << 4) |((Green) << 2) |(Blue))

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** Character offset type */
typedef enum CCS_CLIENTGRAPHICS_CharacterOffset_tag
{
    eCharacterOffset_Subscript = 0, /**< superscript */
    eCharacterOffset_Normal, /**< no offset, normal text */
    eCharacterOffset_Superscript /**< superscript */
} CCS_CLIENTGRAPHICS_CharacterOffsetT;

/** intended display aspect ratio */
typedef enum CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatio_tag
{
    eIntendedDisplayAspectRatio_4_3 = 0, /**< Intended for 4:3 aspect ratio display */
    eIntendedDisplayAspectRatio_16_9, /**< Intended for 16:9 aspect ratio display */
    eIntendedDisplayAspectRatio_NONE /**< no aspect ratio */
} CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT;

/** Window type definition */
typedef enum CCS_CLIENTGRAPHICS_WindowJustification_tag
{
    eWindowJustificationLeft = 0, /**< left justification */
    eWindowJustificationRight, /**< right justification */
    eWindowJustificationCenter, /**< center justification */
    eWindowJustificationFull /**< full justification */
} CCS_CLIENTGRAPHICS_WindowJustificationT;

/** window scroll direction */
typedef enum CCS_CLIENTGRAPHICS_WindowScrollDirection_tag
{
    eWindowScrollDirection_LeftToRight = 0, /**< left to right */
    eWindowScrollDirection_RightToLeft, /**< right to left */
    eWindowScrollDirection_TopToBottom, /**< top to bottom */
    eWindowScrollDirection_BottomToTop /**< bottom to top */
} CCS_CLIENTGRAPHICS_WindowScrollDirectionT;

/** window display effect */
typedef enum CCS_CLIENTGRAPHICS_WindowDisplayEffect_tag
{
    eWindowDisplayEffect_Snap = 0, /**< snap to window */
    eWindowDisplayEffect_Fade, /**< fade window */
    eWindowDisplayEffect_Wipe /**< wipe window */
} CCS_CLIENTGRAPHICS_WindowDisplayEffectT;

/** window opacity */
typedef enum CCS_CLIENTGRAPHICS_WindowOpacity_tag
{
    eWindowOpacity_Default, /**< default window opacity */
    eWindowOpacity_Solid, /**< solid background */
    eWindowOpacity_Translucent, /**< translucent background */
    eWindowOpacity_Transparent, /**< transparent background */
    eWindowOpacity_Flash /**< flashing background */
} CCS_CLIENTGRAPHICS_WindowOpacityT;

/** window border style */
typedef enum CCS_CLIENTGRAPHICS_WindowBorder_tag
{
    eWindowBorder_None = 0, /**< no border */
    eWindowBorder_Raised, /**< raised border */
    eWindowBorder_Depressed, /**< depressed border */
    eWindowBorder_Uniform, /**< uniform border */
    eWindowBorder_LeftDropShadow, /**< left drop shadow */
    eWindowBorder_RightDropShadow /**< right drop shadow */
} CCS_CLIENTGRAPHICS_WindowBorderT;

/** window anchor point */
typedef enum CCS_CLIENTGRAPHICS_WindowAnchorPoint_tag
{
    eWindowAnchorPoint_UpperLeft = 0, /**< upper left */
    eWindowAnchorPoint_UpperCenter, /**< upper center */
    eWindowAnchorPoint_UpperRight, /**< upper right */
    eWindowAnchorPoint_MidLeft, /**< mid left */
    eWindowAnchorPoint_MidCenter, /**< mid center */
    eWindowAnchorPoint_MidRight, /**< mid right */
    eWindowAnchorPoint_LowerLeft, /**< lower left */
    eWindowAnchorPoint_LowerCenter, /**< lower center */
    eWindowAnchorPoint_LowerRight /**< lower right */
} CCS_CLIENTGRAPHICS_WindowAnchorPointT;

/** window color */
typedef enum CCS_CLIENTGRAPHICS_WindowColor_tag
{
    eWindowColor_Black   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 0, 0), /**< black */
    eWindowColor_Red     = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 0, 0), /**< red */
    eWindowColor_Green   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 2, 0), /**< green */
    eWindowColor_Blue    = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 0, 2), /**< blue */
    eWindowColor_Yellow  = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 2, 0), /**< yellow */
    eWindowColor_Magenta = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 0, 2), /**< magenta */
    eWindowColor_Cyan    = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 2, 2), /**< cyan */
    eWindowColor_White   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 2, 2), /**< white */
    eWindowColor_Default = 0xff
} CCS_CLIENTGRAPHICS_WindowColorT;

/** Pen type definition.*/
typedef enum CCS_CLIENTGRAPHICS_PenOpacity_tag
{
    ePenOpacity_Default, /**< default pen opacity */
    ePenOpacity_Solid, /**< solid pen color */
    ePenOpacity_Translucent, /**< translucent pen color */
    ePenOpacity_Transparent, /**< transparent pen color */
    ePenOpacity_Flash             /**< flashing pen color */
} CCS_CLIENTGRAPHICS_PenOpacityT;

/** pen edge effect */
typedef enum CCS_CLIENTGRAPHICS_PenEdgeEffect_tag
{
    ePenEdgeEffect_Default = 0, /**< default edge effect */
    ePenEdgeEffect_None, /**< no edge effect */
    ePenEdgeEffect_Raised,    /**< raised edge effect */
    ePenEdgeEffect_Depressed, /**< depressed edge effect */
    ePenEdgeEffect_Uniform,     /**< uniform edge effect */
    ePenEdgeEffect_LeftDropShadow,  /**< left drop shadow edge effect */
    ePenEdgeEffect_RightDropShadow       /**< right drop shadow edge effect */
} CCS_CLIENTGRAPHICS_PenEdgeEffectT;

/** pen size */
typedef enum CCS_CLIENTGRAPHICS_PenSize_tag
{
    ePenSize_Default = 0,  /**< default pen size */
    ePenSize_Small,     /**< small pen size */
    ePenSize_Standard,     /**< standard pen size */
    ePenSize_Large           /**< large pen size */
} CCS_CLIENTGRAPHICS_PenSizeT;

/** Pen font style */
typedef enum CCS_CLIENTGRAPHICS_PenFontStyle_tag
{
    ePenFontStyle_Default = 0,  /**< default font style */
    ePenFontStyle_MonoSerifs, /**< mono serif font style */
    ePenFontStyle_PropSerifs, /**< proportional serif font style */
    ePenFontStyle_Mono,         /**< mono font style */
    ePenFontStyle_Prop,          /**< proprtional font style */
    ePenFontStyle_Casual,       /**< casual font style */
    ePenFontStyle_Cursive,     /**< cursive font style */
    ePenFontStyle_SmallCaps, /**< small caps font style */
    ePenFontStyle_Unset         /**< no setting, use default in captions */
} CCS_CLIENTGRAPHICS_PenFontStyleT;

/** Pen Colours */
typedef enum CCS_CLIENTGRAPHICS_PenColor_tag
{
    ePenColor_Black   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 0, 0),
    ePenColor_Red     = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 0, 0),
    ePenColor_Green   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 2, 0),
    ePenColor_Blue    = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 0, 2),
    ePenColor_Yellow  = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 2, 0),
    ePenColor_Magenta = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 0, 2),
    ePenColor_Cyan    = CCS_CLIENTGRAPHICS_MAKE_COLOR222(0, 2, 2),
    ePenColor_White   = CCS_CLIENTGRAPHICS_MAKE_COLOR222(2, 2, 2),
    ePenColor_Default = 0xff
} CCS_CLIENTGRAPHICS_PenColorT;

/** Render Options */
typedef enum eCCRENDEROPTIONS_tag 
{  
    eCC_SET_RENDOR_OSD,                          /**< Render OSD */
    eCC_SET_RENDOR_EPG,                          /**< Render EPG */
    eCC_GET_CURRENT_RENDER_SETTINGS /**< Get current render setting */
} eCCRENDEROPTIONS;

typedef struct stCCS_CG_WindowAttr_tag
{
    CCS_CLIENTGRAPHICS_WindowJustificationT stJustification;
    UBYTE   ubPrintDirection;
    UBYTE   ubScrollDirection;
    BOOLEAN bEnableWordWrapping;
    UBYTE   ubDisplayEffect;
    UBYTE   ubEffectDirection;
    UBYTE   ubEffectSpeed;
    UBYTE   ubPlaneColor;
    UBYTE   ubPlaneOpacity;
    UBYTE   ubBorderType;
    UBYTE   ubBorderColor;
} stCCS_CG_WindowAttrT;

/** define window structure */
typedef struct stCCS_CG_WindowDef_tag
{
    UBYTE   ubWindowIdentifier;
    UBYTE   ubPriority;
    UBYTE   ubAnchorPointId;
    BOOLEAN bUseRelativeCoordinates;
    UBYTE   ubAnchorVerticalPosition;
    UBYTE   ubAnchorHorizontalPosition;
    UBYTE   ubRowCount;
    UBYTE   ubColumnCount;
    BOOLEAN bRowLocked;
    BOOLEAN bColumnLocked;
    BOOLEAN bVisible;
    UBYTE   ubWindowStyleId;
    UBYTE   ubPenStyleId;
} stCCS_CG_WindowDefT;

typedef struct stCCS_CG_PenAttr_tag
{
    UBYTE   ubPenSize;
    UBYTE   ubFontStyle;
    UBYTE   ubCaptionTag;
    UBYTE   ubCharacterOffsetting;
    BOOLEAN bItalic;
    BOOLEAN bUnderlined;
    UBYTE   ubEdgeType;
} stCCS_CG_PenAttrT;

typedef struct stCCS_CG_PenColour_tag
{
    UBYTE ubForegroundColor;
    UBYTE ubForegroundOpacity;
    UBYTE ubBackgroundColor;
    UBYTE ubBackgroundOpacity;
    UBYTE ubEdgeColor;
} stCCS_CG_PenColourT;

typedef struct stCCS_CG_PenLocation_tag
{
    UBYTE ubRow;
    UBYTE ubColumn;
} stCCS_CG_PenLocationT;

typedef struct stCCS_CG_DisplayAttributes_tag
{
    CCS_CLIENTGRAPHICS_PenSizeT       tPenSize;
    CCS_CLIENTGRAPHICS_PenFontStyleT  tPenFontStyle;
    CCS_CLIENTGRAPHICS_PenOpacityT    tPenOpacity;
    CCS_CLIENTGRAPHICS_PenEdgeEffectT tPenEdgeType;
    CCS_CLIENTGRAPHICS_PenColorT      tPenForegroundColour;
    CCS_CLIENTGRAPHICS_PenColorT      tPenEdgeColour;
    CCS_CLIENTGRAPHICS_WindowColorT   tWindowColour;
    CCS_CLIENTGRAPHICS_WindowOpacityT tWindowOpacity;
    ULONG ulAttributeMask;
} stCCS_CG_DisplayAttributesT;

typedef struct stCCS_CG_Init_tag
{
    eCCRENDEROPTIONS tRenderOSDOption;
    CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT tIntendedDisplayAspectRatio;
} stCCS_CG_InitT;

typedef struct stCCS_CG_GraphicsAttributes_tag
{
    CCS_CLIENTGRAPHICS_IntendedDisplayAspectRatioT tIntendedDisplayAspectRatio;
} stCCS_CG_GraphicsAttributesT;

/** init ccgfx */
typedef CCS_ReturnT (*CCSCG_INIT) (stCCS_CG_InitT * pstInitParams);

/** open ccgfx */
typedef CCS_ReturnT (*CCSCG_OPEN) (void);

/** close ccgfx */
typedef CCS_ReturnT (*CCSCG_CLOSE) (void);

/** define window function ptr declaration */
typedef CCS_ReturnT (*CCS_CG_DEFINEWINDOW) (stCCS_CG_WindowDefT * pstWindowDef);

/** set current window function ptr declaration */
typedef CCS_ReturnT (*CCS_CG_SETCURRENTWINDOW) (UBYTE ubWindowIdentifier);

/** delete window function ptr */
typedef CCS_ReturnT (*CCS_CG_DELETEWINDOW) (UBYTE ubWindowIdentifier);

/** clear window function ptr */
typedef CCS_ReturnT (*CCS_CG_CLEARWINDOW) (UBYTE ubWindowIdentifier);

/** set window attributes */
typedef CCS_ReturnT (*CCSCG_SETWINDOWATTR) (stCCS_CG_WindowAttrT * pstWindowAttr);

/** show window function ptr */
typedef CCS_ReturnT (*CCSCG_SHOWWINDOW) (UBYTE ubWindowIdentifier);

/** hide window funtion ptr */
typedef CCS_ReturnT (*CCSCG_HIDEWINDOW) (UBYTE ubWindowIdentifier);

/** toggle window function ptr */
typedef CCS_ReturnT (*CCSCG_TOGGLEWINDOW) (UBYTE ubWindowIdentifier);

/** set pen attr function ptr */
typedef CCS_ReturnT (*CCSCG_SETPENATTR) (stCCS_CG_PenAttrT * pstPenAttr);

/** set pen colour function ptr */
typedef CCS_ReturnT (*CCSCG_SETPENCOLOUR) (stCCS_CG_PenColourT * pstPenColour);

/** set pen location function ptr */
typedef CCS_ReturnT (*CCSCG_SETPENLOCATION) (stCCS_CG_PenLocationT * pstPenLocation);

/** render character function ptr */
typedef CCS_ReturnT (*CCSCG_RENDERCHAR) (USHORT usChar);

/** notify flash period function ptr */
typedef CCS_ReturnT (*CCSCG_NOTIFYFLASH) (void);

/** render direct to OSD or via EPG option setting function ptr */
typedef eCCRENDEROPTIONS (*CCSCG_RENDER_OSD) (eCCRENDEROPTIONS eRenderOSD);

/** set display attributes functions ptr */
typedef CCS_ReturnT (*CCSCG_SETDISPLAYATTR) (APICC_CONFIG_PARAMS *params);

/** Added for Override support */
/** get display attributes */
typedef CCS_ReturnT (*CCSCG_GETDISPLAYATTR) (APICC_CONFIG_PARAMS *params);

/** set graphics attributes */
typedef CCS_ReturnT (*CCSCG_SETGFXATTR) (stCCS_CG_GraphicsAttributesT * pstGfxAttr);

/** auto-delete on timer */
typedef CCS_ReturnT (*CCSCG_AUTODELETEONTIMER) (ULONG timer_id);

/** vector table */
typedef struct CCS_CG_VectorTable_tag
{
    CCSCG_INIT                  pfInit;
    CCSCG_OPEN                  pfOpen;
    CCSCG_CLOSE                 pfClose;
    CCS_CG_SETCURRENTWINDOW     pfSetCurrentWindow;
    CCS_CG_DEFINEWINDOW         pfDefineWindow;
    CCS_CG_DELETEWINDOW         pfDeleteWindow;
    CCS_CG_CLEARWINDOW          pfClearWindow;
    CCSCG_SETWINDOWATTR         pfSetWindowAttr;
    CCSCG_SHOWWINDOW            pfShowWindow;
    CCSCG_HIDEWINDOW            pfHideWindow;
    CCSCG_TOGGLEWINDOW          pfToggleWindow;
    CCSCG_SETPENATTR            pfSetPenAttr;
    CCSCG_SETPENCOLOUR          pfSetPenColour;
    CCSCG_SETPENLOCATION        pfSetPenLocation;
    CCSCG_RENDERCHAR            pfRenderChar;
    CCSCG_NOTIFYFLASH           pfNotifyFlash;
    CCSCG_RENDER_OSD            pfRenderOSD;
    CCSCG_SETDISPLAYATTR        pfSetDisplayAttributes;
    CCSCG_GETDISPLAYATTR        pfGetDisplayAttributes;
    CCSCG_SETGFXATTR            pfSetGraphicsAttributes;
    CCSCG_AUTODELETEONTIMER     pfAutoDeleteOnTimer;

} stCCS_CG_VectorTableT;

/** client graphics module */
typedef struct CCS_CG_Module_tag
{
    BOOLEAN bInitialised; /**< client graphics module initialised flag */
    stCCS_CG_VectorTableT stVectorTable; /**< vector table */
} stCCS_CG_ModuleT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*-----------------------------------------------------------------------*/
/**
* Renders closed caption OSD
* @param eRenderOSD
* @return eCC_SET_RENDOR_OSD - Set To Render OSD
* @return eCC_SET_RENDOR_EPG - Set To Render by EPG
* @return eCC_GET_CURRENT_RENDER_SETTINGS - Return Current Option
*/
eCCRENDEROPTIONS CCS_ClientGraphics_RenderOSD(eCCRENDEROPTIONS eRenderOSD);

/*-----------------------------------------------------------------------*/
/**
* Initialises the CC client graphics subsystem.
* @param pstInitParams                 - init params
* @param pstVectorTable                - vector table of all gfx jump functions
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_Init(stCCS_CG_InitT * pstInitParams, stCCS_CG_VectorTableT * pstVectorTable);

/*-----------------------------------------------------------------------*/
/**
* Opens the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_Open(void);

/*-----------------------------------------------------------------------*/
/**
* Closes the CC client graphics subsystem.
* @return eSuccess                        - Command successfully done.
* @return eErrorBadParameter        - Invalid parameter detected.
* @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_Close(void);

/*-----------------------------------------------------------------------*/
/**
* Creates new CC window.
* @param ubWindowIdentifier          - Window ID [0 - 7].
* @param ubPriority                  - Windows display priority [0 - 7].
* @param ubAnchorPointId             - Anchor point to use for window position [0 - 8].
* @param bUseRelativeCoordinates     - Flag indicating relative / physical coordinate system.
* @param ubAnchorVerticalPosition    - Vertical position of windows anchor point.
* @param ubAnchorHorizontalPosition  - Horizontal position of windows anchor point.
* @param ubRowCount                  - Number of rows the window will hold [1 - 15].
* @param ubColumnCount               - Number of columns the window will hold.
* @param bRowLocked                  - Row lock flag [0 - 1].
* @param bColumnLocked               - Column lock flag [0 - 1].
* @param bVisible                    - Display flag [0 - 1].
* @param ubWindowStyleId             - Window style to utilise [0 - 7].
* @param ubPenStyleId                - Pen style to utilise [0 - 7].
* @return eSuccess                    - Command successfully done.
* @return eErrorBadParameter          - Invalid parameter detected.
* @return eErrorCommandNotDone        - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_CreateWindow(UBYTE   ubWindowIdentifier,
                                                    UBYTE   ubPriority,
                                                    UBYTE   ubAnchorPointId,
                                                    BOOLEAN bUseRelativeCoordinates,
                                                    UBYTE   ubAnchorVerticalPosition,
                                                    UBYTE   ubAnchorHorizontalPosition,
                                                    UBYTE   ubRowCount,
                                                    UBYTE   ubColumnCount,
                                                    BOOLEAN bRowLocked,
                                                    BOOLEAN bColumnLocked,
                                                    BOOLEAN bVisible,
                                                    UBYTE   ubWindowStyleId,
                                                    UBYTE   ubPenStyleId);

/*-----------------------------------------------------------------------*/
/**
 * Destroys CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess                  - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_DestroyWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets active CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetActiveWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Clears the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_ClearWindow(UBYTE ubWindowIdentifier);

/*-------------------------------------------------------------------------*/
/**
 * Sets new attributes of the active CC window.
 * @param ubJustification      - Text justification [0 - 3].
 * @param ubPrintDirection     - Direction in which text will be printed [0 - 3].
 * @param ubScrollDirection    - Direction in which text will scroll [0 - 3].
 * @param bEnableWordWrapping  - Flag to enable / disable word wrapping [0 - 1].
 * @param ubDisplayEffect      - Display effect [0 - 2].
 * @param ubEffectDirection    - Window wipe direction [0 - 3].
 * @param ubEffectSpeed        - Speed of wipe and fade effects (in 0.5s units).
 * @param ubPlaneColor         - Plane color of CC window.
 * @param ubPlaneOpacity       - Plane opacity [0 - 3].
 * @param ubBorderType         - Border type [0 - 5].
 * @param ubBorderColor        - Border color of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetWindowAttributes(UBYTE   ubJustification,
                                                           UBYTE   ubPrintDirection,
                                                           UBYTE   ubScrollDirection,
                                                           BOOLEAN bEnableWordWrapping,
                                                           UBYTE   ubDisplayEffect,
                                                           UBYTE   ubEffectDirection,
                                                           UBYTE   ubEffectSpeed,
                                                           UBYTE   ubPlaneColor,
                                                           UBYTE   ubPlaneOpacity,
                                                           UBYTE   ubBorderType,
                                                           UBYTE   ubBorderColor);

/*--------------------------------------------------------------------------*/
/**
 * Makes the requested CC window visible.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_ShowWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Hides the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_HideWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Toggles display of the requested CC window.
 * @param ubWindowIdentifier   - Id of CC window.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_ToggleWindow(UBYTE ubWindowIdentifier);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param ubSize                - Pen size to use to draw caption text [0 - 2].
 * @param ubFontStyle           - Font style to use [0 - 7].
 * @param ubCaptionTag          - Caption description tag [0 - 15].
 * @param ubCharacterOffsetting - Vertical offsetting of caption text [0 - 2].
 * @param bItalic               - Italic text flag [0 - 1].
 * @param bUnderlined           - Underline text flag [0 - 1].
 * @param ubEdgeType            - Text edge type [0 - 5].
 * @return eSuccess              - Command successfully done.
 * @return eErrorBadParameter    - Invalid parameter detected.
 * @return eErrorCommandNotDone  - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetPenAttributes(UBYTE   ubSize,
                                                        UBYTE   ubFontStyle,
                                                        UBYTE   ubCaptionTag,
                                                        UBYTE   ubCharacterOffsetting,
                                                        BOOLEAN bItalic,
                                                        BOOLEAN bUnderlined,
                                                        UBYTE   ubEdgeType);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen attributes for active CC window.
 * @param ubForegroundColor    - Foreground text color.
 * @param ubForegroundOpacity  - Foreground opacity [0 - 3].
 * @param ubBackgroundColor    - Background text color.
 * @param ubBackgroundOpacity  - Background opacity [0 - 3].
 * @param ubEdgeColor               - edge colour
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetPenColor(UBYTE ubForegroundColor,
                                                   UBYTE ubForegroundOpacity,
                                                   UBYTE ubBackgroundColor,
                                                   UBYTE ubBackgroundOpacity,
                                                   UBYTE ubEdgeColor);

/*--------------------------------------------------------------------------*/
/**
 * Sets new pen row and column position for active CC window.
 * @param ubRow                - Vertical position of pen location.
 * @param ubColumn             - Horizontal position of pen location.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetPenLocation(UBYTE ubRow,
                                                      UBYTE ubColumn);

/*--------------------------------------------------------------------------*/
/**
 * Renders a character to active CC window.
 * @param usCharacter          - Character to render.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_RenderCharacter(USHORT usCharacter);

/*--------------------------------------------------------------------------*/
/**
 * Updates captions windows, toggling flashing segments.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_NotifyFlashPeriod(void);

/*--------------------------------------------------------------------------*/
/**
 * Set display attributes.
 * @param  APICC_CONFIG_PARAMS *params - parameter overides
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_SetDisplayAttributes(APICC_CONFIG_PARAMS *params);

/*--------------------------------------------------------------------------*/
/**
 * Get display attributes.
 * @param  PICC_CONFIG_PARAMS *params - parameter overides
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCS_ClientGraphics_GetDisplayAttributes(APICC_CONFIG_PARAMS *params);

/*------------------------------------------------------------------------*/
/**
 * Sets graphics attributes
 * @param pstGfxAttr - graphics attributes
 * @return eSuccess             - Command successfully done.
 */
CCS_ReturnT CCS_ClientGraphics_SetGraphicsAttributes(stCCS_CG_GraphicsAttributesT *pstGfxAttr);

/*------------------------------------------------------------------------*/
/**
 * Notifies the client graphics that an auto-delete timer has fired.
 * @param timer_id - Timer identifier
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid timer identifier.
 */
CCS_ReturnT CCS_ClientGraphics_AutoDeleteOnTimer(ULONG timer_id);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif		/* CCS_CLIENTGRAPHICS_H */

/*==========================================================================
End of File.
=========================================================================*/

