/*
 * LLManager.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLManager.h,v 1.108 2008/07/08 04:03:05 ljoshi Exp $
 * Font Fusion Copyright (c) 1989-2008 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Lokesh Joshi
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */


#ifndef __LLMANAGER_HEADER__
#define __LLMANAGER_HEADER__

/*
 * Wrapper class LLManager, which will have all the Font Manager
 * specifics hidden from the client. Makes easier to understand.
 */

#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif /* LLM_LLCONFIG_HEADER */

/* The common FF files */
#include FF_T2K_HEADER
#include FF_CACHEMANAGER_HEADER
#include FF_T2KEXTRA_HEADER

/* Common LLManager files */
#include LLM_PLACER_HEADER
#include LLM_GSUBPOS_HEADER
#include LLM_OTFCOLOR_HEADER
#include LLM_OTFITER_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_LLMANAGERPRVT_HEADER
#include LLM_OTF_HEADER
#include LLM_LLMCALLBACK_HEADER
#include LLM_LLMTYPES_HEADER
#include LLM_LLMFILTER_HEADER
#include LLM_LLMMEMMAN_HEADER
#include LLM_LLMLIST_HEADER
#include LLM_LLMRUNITER_HEADER

/**** Function used to register with PANORAMA_Reg_Emphasis  ***/
void unicodeCallback(LLManager * llManager, uint32 offset, void * args);


#ifndef TRUE
#define TRUE 1
#endif /* TRUE */

#ifndef FALSE
#define FALSE 0
#endif /* FALSE */

/* Everything for LLManager should be inside this macro only */
#ifdef ENABLE_LLE


/*** Local Macro definition ***/
/**
 * Enables the user to set the background color according to the line accent.By default background color is set
 * according to the run accent.
 */
/* #define ENABLE_EXACT_RUN_METRICS_FOR_BACKCOLOR */


#ifdef ENABLE_LLM_TERMINATION_STYLE
/**
 * Change this to add more terminal unicodes by default.
 */
#define LLM_MAX_TERMINATION_COUNT 3
#endif /* ENABLE_LLM_TERMINATION_STYLE */


#ifdef ENABLE_UNICODE_IMAGE_MAPPING
/**
 * change this to increase the number of possible unicode to image mappings.
 */
#define MAX_UNICODE_IMAGE_MAPPING	5 /* number of possible different image that can be set by user. */
#define MAX_UNICODE_MAPPING			3 /* number of unicode that can be used to map to single image. */
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */


/**
 * The input mode enum.
 * @see LLmanager::setInputFormat
 * @see LLManager::getInputFormat
 */
typedef enum
{
	/**
	 * Unicode input mode, which is set by default
	 */
	LLMInputFormatUnicode /* = 0 */,

	/**
	 * UTF16 input mode
	 */
	LLMInputFormatUTF16   /* = 2 */,

	/**
	 * ASCII input mode
	 */
	LLMInputFormatASCII   /* = 3 */,

	/**
	 * UTF8 input mode
	 */
	LLMInputFormatUTF8    /* = 4 */

}LLMInputFormatEnum;


/**
 * The Grid fitting or Hinting enumeration.
 * @see LLManager::setGridFit
 * @see LLManager::getGridFit
 */
typedef enum
{
	/**
	 * No run time grid-fitting or hinting.
	 */
	LLMNoGridFit,

	/**
	 * The Native grid-fitting or hinting, is the most effective form of hinting.
	 */
	LLMNativeGridFit,

	/**
	 * The runtime dynamic grid-fitting or hinting.
	 */
	LLMAutoGridFit

#ifdef ENABLE_TV_MODE
	,
	/**
	 * Plain TV mode with no Y alignment.
	 */
	LLMTvModeGridFit

#ifdef  ENABLE_AUTO_GRIDDING_CORE
	,
	/**
	 * Enhanced one with Y direction alignment, turn ON ENABLE_AUTO_GRIDDING_CORE in config.h to use this mode, this is suggested to be used for TV Mode.
	 */
	LLMTvMode2GridFit
#endif /* ENABLE_AUTO_GRIDDING_CORE */
#endif /* ENABLE_TV_MODE */
	
#ifdef ENABLE_AUTO_GRIDDING_CORE
	,
	/**
	 * Enhanced Y direction alignment, best for fractional size mode.
	 */
	LLMYAlign
#endif /* ENABLE_AUTO_GRIDDING_CORE */

}LLMGridFitEnum;


/**
 * This enum is used to get the state value of the variables modified from the last
 * layoutString call. These enums are handy if one wants to render a large string
 * @see LLManager::getLastStateValue
 */
typedef enum
{
	/**
	 * To get the number of Unicodes/Characters rendered in last layoutString call.
	 */
	LastStateNumChars,

	/**
	 * To get the number of actual glyphs rendered in last layoutString call. Application
	 * of OTF tables change the actual number of glyphs that are actually rendered.
	 */
	LastStateNumGlyphs,

	/**
	 * The Number of Lines in the last string. Full support for the iterative writing is NOT
	 * supported right now.
	 */
	 LastStateNumLines,

	/**
	 * To get the last Pen X coordinate.
	 */
	LastStatePenX,

	/**
	 * To get the last Pen Y coordinate.
	 */
	LastStatePenY,

	/**
     * The illegal Stat Enum.
     */
    InvalidLastStateValueEnum

}LastStateValueEnum;

/**
 * Metrics struct that can be used by the client to get the information about
 * a glyph rendered.
 * @see LLManager::layoutChar
 */
typedef struct
{
	/**
	 * Width of the character.
	 */
	uint16 width;

	/**
	 * Height of the character.
	 */
	uint16 height;

	/**
	 * Advancewidth of the character.
	 */
	uint16 advanceWidth;

	/**
	 * Leftside-Bearing of the char. Can be Negative too.
	 */
	int16 leftSideBearing;

	/**
	 * Ascent of a character.
	 */
	uint16 ascent;

	/**
	 * Descent of a character. Can be negative too.
	 */
	int16 descent;

}LLMGlyphMetrics;


/**
 * Paragraph metrics can be used by the client to get the paragraph information.
 */
typedef struct
{
	/**
	 * Starting X coordinate of the paragraph.
	 */
	uint16 x;

	/**
	 * Starting Y coordinate of the paragraph.
	 */
	uint16 y;

	/**
	 * Height of the paragraph.
	 */
	uint16 height;

	/**
	 * Width of the paragraph.
	 */
	uint16 width;

	/**
	 * Number of lines in the paragraph.
	 */
	uint16 numLines;

	/**
	 * Unicode Index of the first Unicode of paragraph
	 */
	uint32 indexOfFirstUnicode;

} LLMParaAttributes;

/**
 * Internal for LLManager.
 */
#ifdef ENABLE_NEW_RUN_CALLBACK
typedef void (* LLMUnicodeCallback)(LLManager *, uint32 uniIndex, void * handle);
#endif /* ENABLE_NEW_RUN_CALLBACK */

#ifdef ENABLE_CUSTOMRUN
	/*
	 * 0 - Non of the feature is supported.
	 * 1 - For Floating Object Feature.
	 * 2 - For Unicode Image Mapping Feature.
	*/
	typedef void (* LLMCustomDrawCallback)(uint32 xCo, uint32 yCo,uint16 imgIndex,uint8 imgType,void * args);
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */

#ifdef ENABLE_USER_LINEBREAK
/**
 * The type of line break callback method.
 */
typedef int (* LLMLineBreakCallbackMethod)(uint32 uniOffset,void *);

/**
 * Argument type for line break mechanism.
 */
typedef struct
{
	/**
	 * The user needed arguments, may be a handle to some Widget etc.
	 */
	void * args;

	/**
	 * The line break callback method type
	 */
	LLMLineBreakCallbackMethod method;

} LLMLineBreakCallback;
#endif /* ENABLE_USER_LINEBREAK */

#ifdef ENABLE_DYNAMIC_COLOR

/**
 * The color orientation for dynamic color support.
 */
typedef enum
{
	/**
	 * RGB color format.
	 */
	LLMColorFormat_RGB,
	/**
	 * BGR color format
	 */
	LLMColorFormat_BGR
}LLMColorFormat;

/**
 * The color layout format for dynamic color support.
 */
typedef enum
{
	/**
	 * MONO data type.
	 */
	LLMColorLayout_MONO,

	/**
	 * GRAY data type.
	 */
	LLMColorLayout_GRAY,

	/**
	 * 32 bit data type.
	 */
	LLMColorLayout_R8G8B8,

	/**
	 * 32 bit data type.
	 */
	LLMColorLayout_R6G6B6,

	/**
	 * 16 bit data type
	 */
	LLMColorLayout_R5G6B5,

	/**
	 * 16 bit data type.
	 */
	LLMColorLayout_R5G5B5,

	/**
	 * 8 bit data type
	 */
	LLMColorLayout_R3G3B2,

	/**
	 * 8 bit data type
	 */
	LLMColorLayout_R3G2B3,

	/**
	 * 8 bit data type
	 */
	LLMColorLayout_R2G3B3,

	/**
	 * 32 bit ARGB/ABGR format with alpha channel */
	LLMColorLayout_A8R8G8B8,

	/**
	 * Internal use, should be the last one
	 */
	LLMColorLayout_MAX,

	/**
	 * Default color as per the compile conditionals.
	 */
	LLMColorLayout_Default = LLM_DEFAULT_COLOR_LAYOUT

}LLMColorLayout;

#endif /* ENABLE_DYNAMIC_COLOR */

/**
* The Primary class for client's interaction with the Font Fusion and
 * LLE services.
 */
class LLManager
{

public:

	/* Enums */
	/**
	 * Enumeration to explicitly indicate physical line boundaries.
	 */
	typedef enum
	{
		/**
		 * Carriage Return
		 */
		CR,
		/**
		 * Line Feed
		 */
		LF,
		/**
		 * Carriage Return + Line Feed
		 */
		CRLF,
		/**
		 * NewLine
		 */
		NL
	}NewLineType;

	/**
	 * The update rectangle that should be fetched by the client after any render options.
	 * This rectangle tells the area that should be re-rendered.
	 */
	typedef struct
	{

		uint16 xLeft;
		uint16 yTop;
		uint16 xRight;
		uint16 yDown;

	}UpdateRect;

	/**
	 * The Point struct which is needed for screen related coordinates.
	 */
	typedef struct
	{
		uint16 x;
		uint16 y;

	}Point;

#ifdef ENABLE_NEW_RUN_CALLBACK
	/**
	 * The Unicode Callback Structure.
	 */
	typedef struct
	{
		LLMUnicodeCallback method;
		uint32 * array;
		uint32 length;
		uint32 index;
		void * handle;

	}LLMUniCallback;
#endif /* ENABLE_NEW_RUN_CALLBACK */

private:

   /**
	* The internal struct used for the extender
	*/
	typedef struct
	{

		/* Will be allocated when the extender is set */
		LLMUnicode unicode;

		/* The width of the extender */
		uint16 width;
		int16 fLeft;
		uint16 height;
		uint16 ascent;
		LLM_AW_TYPE aw;


		/* The Glyph ID of the extender. We need this so as to get the
		* glyph ID when the font is changed. */
		LLMGid extenderGlyphID;

		/* Though not directly related but we need the GlyphID of the
		* space so as to break the line etc. This value gets changed
		* every time the font is changed etc. So this gets updated with
		* the updateExtender call. */
		LLMGid spaceGlyphID;

		/* Not using the enum */
		uint16 extender;

		/* These are the state variables which we use to cache the last state and do not render the glyphID till its really needed */
		uint16 fontID;
		LLM_FONTSIZE_TYPE size;
		uint16 style;

	} ExtenderValue;

	/* The font structure which we maintain for multiple fonts */
	typedef struct
	{

		tsiMemObject   *mem;
		InputStream    *in ;
		sfntClass      *font ;
		T2K            *scaler ;

#if defined(ENABLE_FONT_FILE_SUPPORT) || defined(ENABLE_T1)
		uint8          *fontBuffer; /* is NULL if font created from the const buffer */
#endif /* ENABLE_FONT_FILE_SUPPORT || ENABLE_T1 */

#ifdef ENABLE_OTF
		otfClass       *otf;
#endif /* ENABLE_OTF */

#ifdef ENABLE_ALTERNATE_FONT_STREAM
		uint8			*altFontBuffer;
		InputStream		*altIn;
#endif /* ENABLE_ALTERNATE_FONT_STREAM */

		int16			fontType;
		uint8			isOTF;
#ifdef ENABLE_LLM_EXTENSION
		uint16  similarFontIds[LLM_MAX_FONT_FOR_FAMILY]; /* 0 -> regular, 1 -> bold, 2 -> italic, 3 -> bold italic */
		uint16 *fontFamilyName;
#endif /* ENABLE_LLM_EXTENSION */

	}LLMFont;

#ifndef LLM_NO_COLOR_LCD_FILTERS
	/* Lokesh: 24Jun2005: Just to avoid the ORing and complex ifdefs, defining the
	 * comfortable enums here */
	typedef enum
	{
		/* The enum for all the ARGB filter styles */
#if defined(ENABLE_COLORBORDERS) && defined(ENABLE_T2K_TV_EFFECTS)
		FontStyleARGBFilters = (LLMFontLeftShadowed | LLMFontRightShadowed | LLMFontEngraved | LLMFontEmbossed | LLMFontBordered),
#elif defined(ENABLE_T2K_TV_EFFECTS)
		FontStyleARGBFilters = (LLMFontLeftShadowed | LLMFontRightShadowed | LLMFontEngraved | LLMFontEmbossed),
#elif defined(ENABLE_COLORBORDERS)
		FontStyleARGBFilters = LLMFontBordered,
#endif /* ENABLE_COLORBORDERS && ENABLE_T2K_TV_EFFECTS */

	} InternalEnums;
#endif /* LLM_NO_COLOR_LCD_FILTERS */

	/* the internal drivers for different input streams */
	typedef int (LLManager:: *LayoutMethodPtr)(uint32 , uint32 , const uint8 * , int ,UniListNode **,UniListNode **,GidListNode **,GidListNode **,uint8);

#ifdef ENABLE_DYNAMIC_COLOR
	/* the internal drivers for different color formats */
	typedef void (LLManager :: *PlaceGlyphOnBufferPtr)(int32, int32);
	typedef void (LLManager :: *drawHLinePtr)(uint16 , uint16 , uint16, uint8, uint8, uint8
#ifdef ENABLE_LINES_STYLES
											  , int
#endif /* ENABLE_LINES_STYLES */
											  );

	typedef void (LLManager :: *ClearAreaPtr)(void * ,int ,int ,int ,int);

#endif /* ENABLE_DYNAMIC_COLOR */

	/**
	 * The member variables
	 */

	/* The type for memory buffer depends on the RGB depth macro
	 * selected. */
	LLM_MEM_BUF_TYPE * memoryBuffer;

#ifdef ENABLE_ALPHA_CHANNEL
	uint8 *alphaBuffer;
#endif /* ENABLE_ALPHA_CHANNEL */

#ifdef ENABLE_CACHE
	/* Font Manager Objects */
	LLM_MULTI_INST_VAR FF_CM_Class	*cache;
#endif /* ENABLE_CACHE */

	/* memory handler for iterators/arrays etc */
	tsiMemObject    *commonMemObject;

	LLM_MULTI_INST_VAR LLMFont llmFontArray[LLM_MAX_NUM_FONTS];

#ifdef ENABLE_MULTIPLE_INSTANCE
	static int numRef;
#endif /* ENABLE_MULTIPLE_INSTANCE */

	/* We use this for local reference across the manager */
	LLMFont fontInst;
	uint16 curFontID;

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	uint8 scriptToFontMap[LLM_MAX_OTF_SCRIPT_ID];
	uint16 defaultFontID;
#endif /* ENABLE_SCRIPT_TO_FONT_MAP */

#ifdef ENABLE_NEW_RUN_CALLBACK
	LLMUniCallback uniCallback;
#endif /* ENABLE_NEW_RUN_CALLBACK */

#ifdef ENABLE_USER_LINEBREAK
	LLMLineBreakCallback * lineBreakCallback;
#endif /* ENABLE_USER_LINEBREAK */

#ifdef ENABLE_LCD_SUPPORT
	/* FIXME: All code for antialias needs to be under macro */
	ff_ColorTableType * colorTable;
#ifdef ENABLE_ALPHA_CHANNEL
	const ff_ColorTableType * origColorTable;
#endif /* ENABLE_ALPHA_CHANNEL */
#endif /* LLM_COLOR_FORMAT_MONO */

	/* This is for the fontInfoString where the inbuilt font name in the file
	 * is in char format. LLManager will provide the single string interface for
	 * the font name and that is the Unicode interface. In case the font name is
	 * stored in char format then they are just typecasted to unsigned short. Its
	 * somewhat the double memory allocation, probably in future core FF can support
	 * this feature. If the font name is stored in Unicode format then that string from
	 * scaler is only returned */
	uint16 * fontInfoString;

	/**
	 * The LayoutLine array size. This is used to maintain the line data, mainly used
	 * for re-organization of the Unicode string, application of justification etc.
	 */
	LineListNode * lHead;
	LineListNode * lTail;

	/* Line record head and tail */
	LineRecListNode * rHead;
	LineRecListNode * rTail;

	/* RunRecords */
	RunListNode * runHead;
	RunListNode * runTail;

	/**
	 * The three callbacks that LLManager needs to register/unregister
	 * the user-defined callbacks.
	 */
	LLMCallback * callbacks[3];

#ifdef ENABLE_KERNING
	T2K_KernPair * kernPair;
#endif /* ENABLE_KERNING */

	GidListNode * gHead;
	GidListNode * gTail;
	UniListNode * uHead;
	UniListNode * uTail;

	/* These are the temporary variable which are used many times to get the mapping from the gNode or the uNode */
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;

	/* Lokesh: Data structs for the char screen management */
	LLMMemMan * gidListMemMan;
	LLMMemMan * uniListMemMan;
	LLMMemMan * lineListMemMan;
	LLMMemMan * recListMemMan;
	LLMMemMan * runListMemMan;
	LLMMemMan * reposMemMan;
	tsiMemObject    *clistMemObject;

	/* The non-pointer variables, to have no problems due to byte alignment */
	/**
	 * The filterTag that is used to tag the filters used to cache the
	 * filters in cacheManager.
	 */
	/* uint8 filterTag; */
#ifdef ENABLE_BIDIR
	uint8 paraLevel;
#endif /* ENABLE_BIDIR */

#ifdef ENABLE_CACHE
	uint32 cacheKey;
#ifdef ENABLE_CACHE_RESIZE
	uint32 cacheSize;
#endif /* ENABLE_CACHE_RESIZE */
	uint8 cacheFilter;
#endif /* ENABLE_CACHE */
	
	int8 skewFactor ;
	int8 userSkewFactor;
	uint8 boldPercent;

#ifdef ENABLE_LINES_STYLES
	uint8 lineStyleFlag;
#endif /* ENABLE_LINES_STYLES */

	uint32 bufferWidth;
	uint32 bufferHeight;
	uint32 bufferRowBytes;
	uint32 logicalWidth;

	/* Other needed internal variables/objects */
	/* Common error code variable */
	int    errCode;

	/* Font Attributes */
	uint32 fontStyle;
	LLM_FONTSIZE_TYPE fontSize;

	uint16    command;

	/**
	 * The GridFit mode. This helps us to remove the if conditions when the
	 * final command for the render is cooked. By default is Native Grid Fitting
	 * T2K_NAT_GRID_FIT
	 */
	uint16 gridfitMode;
	uint8  greyScaleLevel; /* Def Value:  BLACK_AND_WHITE_BITMAP; */

#ifdef ENABLE_GASP_SUPPORT
	uint8  origGrayscaleLevel;
	uint16 origCommand;
#endif /* ENABLE_GASP_SUPPORT */

	/* Pen Attributes */
	F16Dot16 penX;
	F16Dot16 penY;
	/*F16Dot16 lenX;*/
	LLMMeasureStringParams * mParam;

	/* The starting X Y position for the rendering of the text */
	uint16 startX;
	uint16 startY;
	uint16 originX;
	uint16 originY;

	/* X and Y resolution */
	int32 xRes;
	int32 yRes;

#ifndef LLM_NO_COLOR_LCD_FILTERS
	/* Color */
	uint8 foreGroundR, foreGroundG, foreGroundB;
	uint8 backGroundR, backGroundG, backGroundB;
#ifdef ENABLE_COLORBORDERS
	uint8 outR, outG, outB;
#endif /* ENABLE_COLORBORDERS */
	/* Okay we do this to have the depth dependent color value for our own calculations */
	LLM_MEM_BUF_TYPE foreColor;
	LLM_MEM_BUF_TYPE backColor;
#endif /* LLM_NO_COLOR_LCD_FILTERS */

/* No need to have flags etc when the color format is mono */
#ifndef LLM_COLOR_FORMAT_MONO
	/**
	 * Describing the bit flags and bitfields here
	 */

	/* This is a dirty flag bit. Whenever the color is changed and
	 * alias mode is not subpixel and fore or back color is changed,
	 * this flag is made to true and is checked while the alias mode
	 * is changed.
	 */
	/* Range of values [0-1] */
	/* Used for subpixel antialiasing mode when the color is changed. */
	uint32 flagColorChangedSubpixel:1;
#if defined(ENABLE_T2K_TV_EFFECTS) || defined(ENABLE_COLORBORDERS)
	/* Used for TV effects when the color is changed */
	uint32 flagColorChangedTV:1;
#endif /* ENABLE_T2K_TV_EFFECTS || ENABLE_COLORBORDERS */
#endif /* LLM_COLOR_FORMAT_MONO */

	/* Range of value [0-3] */
	uint32 lineAlignment:2;

#ifdef ENABLE_OTF_JSTF
	/* Flag for the OTF Justification. If ON then OTF justification is done
	 * before the algorithmic justification, provided the JSTF table and the
	 * data for the current language and the script is there. */
	uint32 isOTFJstfEnabled:1;
#endif /* ENABLE_OTF_JSTF */

	/**
	 * Flag for the wrapping
	 */
	uint32 textWrapping:1;

#ifdef ENABLE_LINE_CAPACITY_INCREASE
	uint32 ensureNumLines:1;
#endif /* ENABLE_LINE_CAPACITY_INCREASE */

	/**
	 * Flag for enabling embedded bitmaps. By default its On.
	 */
	uint32 enableSbits:1;

	/* Enum ranges from 0 to 3. So reserving 2 bits for the format. By default the
	 * input format is Unicode */
	uint32 inputFormat:2;

#ifndef LLM_COLOR_FORMAT_MONO
	/* The alias mode: enum ranges 0 - 2 */
	uint32 aliasMode:2;
#endif /* LLM_COLOR_FORMAT_MONO */

	/*The LCD orientation, only applicable when any of the two LCD macros are set */
	uint32 lcdOrientation:3;

	uint32 isLastParaDone:1;
	
#ifdef ENABLE_AUTO_KERNING
	uint32 enableAutoKerning:1;
#endif /* ENABLE_AUTO_KERNING */

#if defined(ENABLE_SCRIPT_TO_FONT_MAP) && defined(ENABLE_NEW_RUN_CALLBACK)
	/* We need this flag to sense the select font call for correct run font selection */
	uint32 flagSenseFontSelect:1;
#endif /* ENABLE_SCRIPT_TO_FONT_MAP && ENABLE_NEW_RUN_CALLBACK */

	/** End of BitField Area **/

#ifdef ENABLE_LINEGAP
	/* The line gap */
	int16 lineGap;

	/* The record gaps */
	int16 beforeRecordGap;
	int16 afterRecordGap;

#endif /* ENABLE_LINEGAP */

#ifdef ENABLE_INTERCHAR_SPACING
	InterCharSpaceType interCharSpace;
#endif /* ENABLE_INTERCHAR_SPACING */

#ifdef ENABLE_OTF_JSTF
	/* Maximum number of characters in a line */
	uint16 maxCharsPerLine;
#endif /* ENABLE_OTF_JSTF */

	/* The platform IDs: Platform_ID and Platform_SpecificID
	 * By default these are 3 and 0: Microsoft - 1 */
	uint16 platformID;
	uint16 platformSpecificID;

	/* Very much temporary variables */
	F16Dot16 xAdvanceWidth;
	F16Dot16 yAdvanceWidth;

#ifdef ENABLE_GASP_SUPPORT
	/* By default the GASP table support is OFF. Can be enabled by the API, This is
	 * basically used by the inhouse tools. OEMs should use ENABLE_GASP_SUPPORT which
	 * enables the GASP support at compile time. Having conditional at runtime will
	 * be a real penalty */
	uint8 enableGasp;
#endif /* ENABLE_GASP_SUPPORT */

	/**
	 * The Line width, or rather the height at which the lines will be drawn.
	 * In this release, multiple fonts are not being supported in single line,
	 * the width of the line will depend on the font/style and the size.
	 */
	uint16 lineHeight;
	uint16 maxAscent;
	uint16 maxDescent;

	/**
	 * Left and right indentation.
	 */
	uint16 leftIndent;  /* or the top one             */
	uint16 rightIndent; /* or the bottom one         */
#ifndef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	uint16 indentSpace; /* left + right indent space */
#endif /* ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES */

#ifdef ENABLE_TAB_PROCESSING
	uint16 tabSpace;

#ifdef ENABLE_TABSTOP
	const LLMTabstop * tabstopArray;
	uint16 tabstopArrayLength;
#endif /* ENABLE_TABSTOP */
#endif /* ENABLE_TAB_PROCESSING */

#ifdef ENABLE_SBIT
	/* The requested Sbits depth from user */
	uint8 reqSbitsDepth;
#endif /* ENABLE_SBIT */
	
#ifdef ENABLE_MARKCLASS_CHECK
	uint8 checkMarkClass;
#endif /* ENABLE_MARKCLASS_CHECK */
	
#ifdef ENABLE_FRACTIONAL_SIZE
	uint8 fracSizeMode;
	uint16 fracPenCommand;
#endif /* ENABLE_FRACTIONAL_SIZE */
	
	/* The structs */
	/**
	 * The extender struct, used for line extending purposes.
	 */
	ExtenderValue extenderVal;

	/* Transformation matrix */
	T2K_TRANS_MATRIX transMat;

	/* The Placeholder */
	PlaceHolder placeHolder;

	/**
	 * The filter param struct, used for all filters. Basically we regulate the
	 * callback through the flags in it
	 */
	FilterParam filterParam;

	UpdateRect updateRect;
	uint16 lastLineY;

	const uint8 * uniData;

	/* internal drivers for different input streams */
	static const LayoutMethodPtr layoutMethodArray[];

#ifdef ENABLE_DYNAMIC_COLOR
	static const PlaceGlyphOnBufferPtr placeGlyphOnBufferMethodArray[];
	PlaceGlyphOnBufferPtr placeGlyphOnBuffer;

	static const drawHLinePtr drawHLineMethodArray[];
	drawHLinePtr drawHLine;

	static const ClearAreaPtr clearAreaMethodArray[];
	ClearAreaPtr clearAreaPtr;

	LLMColorLayout colorLayout;
	LLMColorFormat colorFormat;
#endif /* ENABLE_DYNAMIC_COLOR */

#ifdef ENABLE_LLM_UNICODE_RANGE
	LLMUnicodeRange * llmUniRangeArray;
	uint16 llmUniRangeArrayLen;
#endif /* ENABLE_LLM_UNICODE_RANGE */

#ifdef ENABLE_LLM_EXTENSION
	/* Memory handler for iterators/arrays */
	tsiMemObject    *extMemObject;
#endif /* ENABLE_LLM_EXTENSION */

#ifdef ENABLE_RUNTIME_METRICSCHECK
	uint16 underLineMaxDescent;
#endif /* ENABLE_RUNTIME_METRICSCHECK */

#ifdef ENABLE_LLM_TERMINATION_STYLE
	uint16 llmTerminationCount;
	uint16 terminationUnicode;
	uint16 terminationUniCount;
	uint32 llmTerminationHeight;
	ExtenderValue terminationUni;
#endif /* ENABLE_LLM_TERMINATION_STYLE */
	
#ifdef ENABLE_LINE_COLOR
	LLM_MEM_BUF_TYPE lineColorArray[3];
#endif /* ENABLE_LINE_COLOR */
	
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	LLMUnicodeImage * llmUnicodeImage;
	uint16 unicodeImageIndex;

	uint8 searchUnicodeImageMapping(UniListNode * uNode,RunListNode ** runNode,RunListNode ** finalRun,GidListNode **cNode);
	void unWrapImage(RunListNode * currRun,RunListNode * runNode,uint8 isBefore,RunListNode ** tRunNode);
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */
	
#ifdef ENABLE_CUSTOMRUN
	LLMCustomDrawCallback customDrawMethod;
	void * imgArgs;
#endif /* ENABLE_CUSTOMRUN */
	
	/* Env status for LLManager */
	LLMEnv llmEnv;
	
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	uint8 bidirControl;
#endif /* ENABLE_DYNAMIC_BIDI_CONTROL */

	/* Private Methods */

	DECLARE_COLOR_DRIVERS

	/**
	 * The main core module called by the various flavors of layoutString modules
	 * used to render the string on the memory area with previously
	 * set size/font/style etc.
	 *
	 * @param x - the X-distance from indent space which the string should start.
	 * @param y - the Y coordinate of the top-left corner of the buffer or logical
	 *        coordinate system.
	 * @param string - the Unicode string that needs to be drawn, string
	 *  should be Unicode null character (U-0000) terminated.
	 * @return The index of the last char rendered by the LLManager. The restriction
	 * on the number of chars to be rendered depends on many facts as the capacity of
	 * the LLManager, maximum number of lines that LLManager is capable of, and the font size.
	 */
	int layoutStringInternally(uint32 x, uint32 y);

	void reformatLtoRrun(RunListNode * llmRun);
	void assignRunToNodes(RunListNode * llmRun);
#ifndef ENABLE_ALTERNATE_FONT_STREAM
	void setFont(const uint8 * byteArray, uint32 length, LLMFont * llmFont);
#else
	void setFont(const uint8 * byteArray, uint32 length, const uint8 * altByteArray, uint32 altLength, LLMFont * llmFont);
#endif /* ENABLE_ALTERNATE_FONT_STREAM */

	/**
	 * This method scans the Unicode string and gets and makes the data structure for
	 * each line. Here, line means the physically separated lines by the user.
	 */
	void calculateNumLines(const uint16 * string);

#ifdef ENABLE_CACHE
	/**
	 * Internal method to make the cache key based on the current font size/font
	 * and the style.
	 */
	void makeCacheKey();
#endif /* ENABLE_CACHE */
	
	/**
	 * Method converts the Unicode array to the font dependent GlyphID array
	 */
	uint16 convertCharArrToGlyphIDArr(RunListNode * runNode);

#ifndef ENABLE_DYNAMIC_COLOR
	/**
	 * Main method that handles all the buffer format details and places
	 * the glyph on the target buffer. This is needed only in the case, when the
	 * direct rendering option is chosen.
	 */
	void placeGlyphOnBuffer(int32 X, int32 Y);
#endif /* ENABLE_DYNAMIC_COLOR */

#ifdef ENABLE_OTF
	/**
	 * Applies the OTF tables. This method should be called only when the font is
	 * OTF/TTF/T2K. Else it would return after checking the validity and the
	 * existence of the tables.
	 * It works on the input and the length which is set in the placeHolder object
	 * which is also a member of the class.
	 */
#ifdef ENABLE_COMPLEX_SHAPING
	void applyOTF(int scriptID, int langID, uint8 appyShaping);
#else
	void applyOTF();
#endif /* ENABLE_COMPLEX_SHAPING */
#endif /* ENABLE_OTF */

#ifdef ENABLE_COMPLEX_SHAPING
	uint8 applyShaping(LLMRun * lRun);
#endif /* ENABLE_COMPLEX_SHAPING */

	/**
	 * Renders the character internally on the cache, if its there, this should
	 * be transparent to the client.
	 */
	void renderCharInternally(LLMUnicode unicode
#ifdef ENABLE_FRACTIONAL_SIZE
							  , int8 fracX, int8 fracY
#endif /* ENABLE_FRACTIONAL_SIZE */
							  );
	
#ifdef ENABLE_MANUAL_POSITIONING
	void reposNodeMetrics( GidListNode * cNode, RunListNode * runNode);
#endif /* ENABLE_MANUAL_POSITIONING */

	/**
	 * Distributes the Unicode in the lines depending on the length
	 * of the string, width of the rendering area and the transformations
	 * applied.
	 */
	LineListNode * createLayoutLines (RunListNode * rStart, RunListNode * rEnd, LineListNode * lStart, LineRecListNode * recNode, int reorder = 0);

	/* Compares the properties of the Runs. This does not compares the starting and the ending
	 * glyphs, only the facial properties as script type etc */
	int compareRuns ( RunListNode * run1, RunListNode * run2);
	inline int compareRunsWithoutScript ( RunListNode * run1, RunListNode * run2);

#ifdef ENABLE_BIDIR
	void formatLineForBidi(LineRecListNode *recNode, LineListNode * lStart, LineListNode * lEnd,uint8 flag = 0);
#ifdef ENABLE_DYNAMIC_RUNCHANGE
	void unreverseLineForBidi(LineRecListNode *recNode, LineListNode * lStart, LineListNode * lEnd);
	/*void CHECK_RECORD_L2R(LineRecListNode *__recNode,uint8 * isLtoR);*/
	/*void REFORMAT_PARA_BIDI(LineRecListNode *__recNode);*/
	void assignNodeToRunByLevel(LineListNode * lNode);
#endif /* ENABLE_DYNAMIC_RUNCHANGE */
#endif /* ENABLE_BIDIR */

	void copyRun ( RunListNode * run1, RunListNode * run2);

	/**
	 * Sets the values of the filter parameters at startup.
	 */
	void setFilterParamValues();

	/**
	 * Decodes the UTF8 format to Unicode.
	 */
	int UTF8ToUnicode( const uint8* encString, int32 maxLength,UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL);

	/**
	 * Decodes the UTF16 format to Unicode.
	 */
	int UTF16ToUnicode( const uint8* encString, int32 maxLength ,UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL);


	void updateLastLineY()
	{
		this->lastLineY = (uint16)(this->rTail->data.lEnd->data.baseY + this->maxDescent);
	}/* end method updateLastLineY */

	/**
	 * Method to update the width of the glyph for extender.
	 * This should be calculated every time the font is changed, style is changed,
	 * size is changed or the extender style itself is changed,
	 */
	void updateExtender();

	/**
	 * Renders the single line, given the LayoutLine, string and the topmost coordinate.
	 */
	void renderLayoutLine (LayoutLine *layoutLine);

	void renderRun (RunListNode * runNode);

	void setPropsAndRenderRun (RunListNode * runNode);

	/**
	 * Processes the line with underline and strikethrough effects.
	 */
	void postProcessRun(RunListNode *runNode);

	uint16 getComplexScriptType (LLMUnicode unicode, uint16 prevValue);

	/**
	 * Sets the transformation matrix.
	 *
	 * @param None
	 * @returns None
	 * @comment Sets the transformation matrix. This is internal
	 *  to the engine.
	 */
	void setTransformation()
	{
		/* Depends on style size stretch coefficient etc point */
		transMat.t00 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(this->fontSize);
		transMat.t01 = ((F16Dot16)(this->skewFactor * LLM_GET_FIXED_FONTSIZE(this->fontSize)) >> 7);
		transMat.t10 = 0;
		transMat.t11 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(this->fontSize);

		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, this->enableSbits, &errCode );
		CLIENT_ASSERT( errCode == 0 );

	}/* end method setTransformation */


	/**
	 * This method calculates the line height, basically the metric to
	 * divide the area into lines.
	 */
	inline void getLineHeight(void)
	{
		/* Currently using fontSize * 1.5 */
		/* lineHeight = fontSize + (fontSize >> 1); */
		maxAscent = (uint16)(fontInst.scaler->yAscender >> 16);
		maxDescent = (uint16)((-fontInst.scaler->yDescender) >> 16);
		lineHeight = (uint16)(maxAscent + maxDescent);

	}/* end method getLineHeight */

	/**
	 * This method aligns the line according to the current alignment.
	 * Basically just changes the startX except in Justification where
	 * the whole cycle begins again.
	 *
	 * @param line - The LayoutLine object.
	 * @param penX - The last writing position.
	 */
	void alignLineLayout(LineListNode * lineNode, LineRecListNode * recNode, F16Dot16 penX, int reorder = 0);

#ifdef ENABLE_SPACE_TRUNCATION
	/**
	 * Method to return the index of the first non-space character.
	 * This is needed for all types of Extender mode, where the line
	 * should not begin with any space. Now space is not a Unicode but
	 * the GlyphID for this font.
	 *
	 * @return -1 if we encounter end before getting and non-space
	 *         character else the index where the non-space character
	 *         is found.
	 */
	int getFirstNonSpace(uint16 index, const uint16 * array, uint16 maxOffset);
#endif /* ENABLE_SPACE_TRUNCATION */

	/**
	 * Deletes all the structs related to callback.
	 */
	void DeleteCallbacks();

	/**
	 * Renders the Horizontal line with current fore color.
	 */
#ifndef ENABLE_DYNAMIC_COLOR
	void drawHLine(uint16 yCoord, uint16 startx, uint16 endx, uint8 lineColorR, uint8 lineColorG, uint8 lineColorB, int drawStyle = 0);
#endif /*ENABLE_DYNAMIC_COLOR*/


#ifdef ENABLE_OTF_JSTF

	/**
	 * A complete separate method to apply the JSTF tables. This could have been replaced by
	 * justifying lines in align layout and then justifying the remaining spaces by algorithmic
	 * justification. But due to this approach it was hard to calculate the maximum chars in
	 * a line which is needed to create a place holder for GSUB/GPOS application since JSTF
	 * is applied line by line and not on the whole string. The second reason was to avoid many
	 * if conditions. JSTF is used very rarely on embedded environment, so to enhance
	 * performance in normal control flow, this was the ideal approach. Calculating maximum chars
	 * etc is also done separately, not in the normal control flow. */
	void applyJSTF(uint16 numLines);

	/**
	 * Justifies a line with JSTF table. Here we are not concerned about the exact
	 * penX positions etc. Will just try to fit the string as closely as possible
	 * inside the width.
	 */
	void justifyLine(LayoutLine * line, uint16 width);


	int getLineLength(LayoutLine *line);

#endif /* ENABLE_OTF_JSTF */

	void getTotalRuns(uint16 offset, int length, uint16 * outMap);

	void getNextRun( LineRecListNode	* recNode,
					 RunListNode		* rNode,
					 RunListNode		* lastRun
#ifdef ENABLE_BIDIR
					,uint8				* lastLevel
#endif /* ENABLE_BIDIR */
#ifdef LLM_NEED_SCRIPT
					,uint16				* lastType
#endif /* LLM_NEED_SCRIPT */
#ifdef ENABLE_LLM_UNICODE_RANGE
					,uint16              * lastFontID
#endif /* ENABLE_LLM_UNICODE_RANGE */
);


#ifdef ENABLE_DYNAMIC_RUNCHANGE

	void deleteListNode (UniListNode     *  uNode,
						 RunListNode     *  runNode,
						 LineRecListNode *  recNode,
						 UniListNode     ** tUniNode,
						 RunListNode     ** tRunNode,
						 LineRecListNode ** tRecNode);

	/* 0: After The Node
	 * 1: Before the Node
	 * 2: On the node.
	 */
	void addListNode (UniListNode     *  uNode,
		              uint16             unicode,
		              RunListNode     *  runNode,
					  LineRecListNode *  recNode,
					  UniListNode     ** tUniNode,
					  RunListNode     ** tRunNode,
					  LineRecListNode ** tRecNode,
					  int flag = 0);

	void mergeRecords ( UniListNode * unicode,
		                LineRecListNode *  recNode1,
					    LineRecListNode *  recNode2,
						UniListNode     ** tUniNode,
					    RunListNode     ** tRunNode,
					    LineRecListNode ** tRecNode,
						int mergeFlag = 0);

   void setRunProperties (UniListNode     *  uNode,
		                  RunListNode     *  runNode,
						  LineRecListNode *  recNode,
						  LLM_FONTSIZE_TYPE  size,
						  int                fontID,
						  LLMFontStyle       styleVector,
#ifdef ENABLE_EXTRA_RUN_PROPS
						  InterCharSpaceType charSpace,
						  int16				 deltaY,
#endif /* ENABLE_EXTRA_RUN_PROPS */
						  RunListNode     ** tRunNode);

	void locateRunNodes( RunListNode * rNode);

	void reIndexUniNodes(  LineRecListNode * recNode, RunListNode * sRunNode, RunListNode * eRunNode);
	void reIndexRecLines (LineRecListNode * recNode);
	void reLocateLineNodes(LineListNode * lStart, LineListNode * lEnd);
	void reShapeWord(UniListNode * fNode, UniListNode * lNode, RunListNode * runNode);
	RunListNode * breakRun(UniListNode * uStart, RunListNode * runNode);
	void removeExtender(RunListNode * rNode);

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	void setRecordProps(const LLMRecordProperties * recordProps,
						  UniListNode * uNode,
		                  RunListNode * runNode,
						  LineRecListNode * recNode,
						  RunListNode ** tRunNode);
#endif /* ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES */
#endif /* ENABLE_DYNAMIC_RUNCHANGE */

	/* A very useful routine needed to delete any GID node and update the uNode pointer according
	 * to that. This is needed while deleting and adding the character to the complex strings.
	 * Where we need to delete all the contents of the word before forming them again */
	UniListNode * deleteGidNode (UniListNode * uNode, UniListNode * uStart, UniListNode * uEnd,
						         GidListNode ** gStart, GidListNode ** gEnd);

	/**
	 * Deletes all the GIDs from uStart till uEnd.
	 */
	void deleteGids (UniListNode * uStart, UniListNode * uEnd, RunListNode * runNode);

	void clearArea (int32 x1, int32 y1, int32 x2, int32 y2);

	void freeFont(LLMFont * font);

	uint32 searchRun( LineListNode *lineNode, LineRecListNode *para, LLMRunIter **oldIter, int x ,uint8 flagBeAtStart = 0);

	/* Various drivers for input formats */
	int layoutStringUnicode(uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);

	int layoutStringASCII(uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);

	int layoutStringUTF8 (uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);

	int layoutStringUTF16 (uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);


	/* Creates the internal structure with all empty state so that the additions etc are
	 * still possible in null data input */
	void createEmptyState(uint8 flag = 1);

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	/**
	 * Breaks the current record/paragraph into two parts.
	 *
	 * @param runNode - current runNode.
	 *		  lRecord - current paragraph.
	 *        *tRunNode - address of current runNode which is used to store the final runNode after breakRec is applied.
	 *        *tRecord - address of current paragraph which is used to store the final record after breakRec is applied.
	 *        *tUniNode - address of current uniNode which is used to store the final uniNode after breakRec is applied.
	 *
	 */
	void breakRec(UniListNode * uNode,
		          RunListNode * runNode,
				  LineRecListNode * lRecord,
				  RunListNode ** tRunNode,
				  LineRecListNode ** tRecord,
				  UniListNode ** tUniNode);

	void addStringList(UniListNode * uStart,
		               RunListNode * runNode,
					   uint8 * unicodeStr,
					   LineRecListNode * recNode,
					   UniListNode ** tUniNode,
					   RunListNode ** tRunNode,
					   LineRecListNode ** tRecNode,
					   int flag);

	void breakRunApplyScript(RunListNode * firstRun,
		                     RunListNode * lastRun,
							 LineRecListNode * firstRec,
							 LineRecListNode * lastRec,
							 uint8 isLtoR = 0);

	void breakRecInternal(RunListNode * runNode,
		                  LineRecListNode * lRecord,
						  RunListNode ** tRunNode,
						  LineRecListNode ** tRecord);

	void deleteString(UniListNode * firstNode,
		              RunListNode * firstRun,
					  UniListNode * lastNode,
					  RunListNode * lastRun,
					  UniListNode ** tUniNode,
					  RunListNode ** tRunNode,
					  LineRecListNode ** tRecord);

#endif /* ENABLE_DYNAMIC_RUNCHANGE */

#ifdef ENABLE_FONT_FILE_SUPPORT
	uint8 * loadFileData(const char * fileName, uint32 * dataLength, tsiMemObject * mem);
#endif /* ENABLE_FONT_FILE_SUPPORT */

#ifdef ENABLE_TAB_PROCESSING
#ifndef ENABLE_TABSTOP
	F16Dot16 getTabAdvanceWidth(GidListNode *gNode, RunListNode * runNode, F16Dot16 xCoordinate);
#else
	F16Dot16 getTabAdvanceWidth(GidListNode *gNode, RunListNode * runNode, F16Dot16 xCoordinate, uint16 * tabIndex);
#endif /* ENABLE_TABSTOP */
#endif /* ENABLE_TAB_PROCESSING */

#ifdef ENABLE_LLM_UNICODE_RANGE
/**
	* Helps to search the available LLMUnicodeRange and fontID for the given unicode.
	*
	* @param unicode - unicode of which LLMUnicodeRange array is required.
	*
	* @return fontID for the unicode, in which the current unicode resides.
	*
	* @see setUnicodeRangeFont
	*/
	uint16 searchFontByRange(LLMUnicode unicode);

#endif /* ENABLE_LLM_UNICODE_RANGE */

#ifdef ENABLE_ANCHOR_RUN
	void anchorRun(RunListNode * runNode,LineRecListNode * recNode);
	void updateRecord(LineRecListNode * recNode);
#endif /* ENABLE_ANCHOR_RUN */

#ifdef ENABLE_GASP_SUPPORT
	void gaspifyCommands();
#endif /* ENABLE_GASP_SUPPORT */

#ifdef ENABLE_LLM_EXTENSION
	/**
	 * It initialises the LLMFont class with font family and embedded style
	 * of font.
	 *
	 * @param llmFont - pointer to LLMFont class.
	 * @return 0 if the font already exists else 1 if font has been added
	 */
	int setEmbeddedFontFamilyAndStyle(LLMFont *llmFont);
#endif /* ENABLE_LLM_EXTENSION */

#ifdef ENABLE_LLM_TERMINATION_STYLE
	/* Methods Under this Macro should be used when in Static rendering, support of these method 
	 * is not in Dynamic environ.*/
	/**
	 * Updates the termination unicodes when change in font or style is encountered.
	 *
	 */
	void updateLLMTerminationStyle();

	/**
	 * Deletes the rest of the nodes after the termination style 
	 */
	void deleteterminationNode();

#endif /* ENABLE_LLM_TERMINATION_STYLE */

#ifdef ENABLE_SPACE_WRAP
	void unWrapSpace(LineListNode * lineNode);
	void llmSpaceWrap(LineListNode * line, RunListNode * run,LineRecListNode * recNode);
#endif /* ENABLE_ADVANCE_SPACE_LAYOUT */
	
#ifdef ENABLE_FLOATING_OBJECT
	void insertRun(UniListNode * uNode,RunListNode * runNode,uint16 width,
		           uint16 height,uint8 fltObjType,uint8 beforeFlag,uint16 fltImgIndex
				   ,UniListNode ** tUniNode,RunListNode ** tRunNode);
#endif /* ENABLE_FLOATING_OBJECT */

	/* Internal set method to set the font size */
	void setSize();
	
	/* Public definitions and members */
public:

#ifdef ENABLE_LCD_SUPPORT
	/**
	 * The LcdOrientation enumeration provides the list of orientations which can
	 * be set for an LCD target system.
	 *
	 * @see setLcdOrientation ,
	 *      setAntialiasMode
	 */
	typedef enum
	{
		/**
		 * Horizontal RGB configuration.
		 */
		LcdHRGB				= 0,
		/**
		 * Horizontal BGR configuration.
		 */
		LcdHBGR				= 1,
		/**
		 * Vertical RGB configuration.
		 */
		LcdVRGB				= 2,
		/**
		 * Vertical BGR configuration.
		 */
		LcdVBGR				= 3,
		/**
		 * Points to the maximum valid number the enumeration can hold; if a value greater
		 * than this number is set, it results in an error.
		 */
		LcdMaxOrientation
	}LcdOrientation;
#endif /* ENABLE_LCD_SUPPORT */

#ifdef ENABLE_LLMANAGER_NEWDELETE
	/**
	 * Constructor. LLManager is recommended to be created from heap. All the settings
	 * are allocated some legal value by default. If the ENABLE_EMBEDDED_FONT is not turned
	 * on in LLConfig.h then LLManager is without any font and any render/set/get property
	 * call can break.
	 *
	 * @return None
	 */
	LLManager();


	/**
	 * Destructor.
	 */
	~LLManager();
#endif /* ENABLE_LLMANAGER_NEWDELETE */

	/**
     * The manual constructor. This can be used if the ENABLE_LLMANAGER_NEWDELETE is disabled. Do not
	 * call this if ENABLE_LLMANAGER_NEWDELETE is enabled since this is automatically called from the default
	 * constructor. This should be called after the memory allocation to LLManager when ENABLE_LLMANAGER_NEWDELETE is
	 * disabled.
	 */
	void LLManagerCtor();

	/**
     * The manual destructor. This can be used if the ENABLE_LLMANAGER_NEWDELETE is disabled. Do not
	 * call this if ENABLE_LLMANAGER_NEWDELETE is enabled since this is automatically called from the default
	 * destructor. This should be called after the memory allocation to LLManager when ENABLE_LLMANAGER_NEWDELETE is
	 * disabled.
	 */
	void LLManagerDtor();

	/**
	 * Used to layout the string passed as an argument.
	 *
	 * @param x - the X-distance from indent space with which the string should start.
	 * @param y - the Y coordinate of the base line on which text needs to be rendered.
	 * @param string - the char string that needs to be drawn. The format of the data depends
	 *					on the input format as set earlier through API void LLManager::
	 *					setInputFormat (LLMInputFormatEnum inputFormat). By default the
	 *					input format is set to Unicode.
	 * @param length - the length of the string passed.
	 * @return the number of lines rendered by the call.
	 *
	 * @see setInputFormat,
	 *      getMaxGlyphAscent,
	 *      getMaxGlyphDescent,
	 *      renderString,
	 *      measureString,
	 *      registerNewRunCallback
	 */
	int layoutString (uint32 x, uint32 y, const uint8 * string, int length = -1);


	/**
	 * Used to render the string with the settings set by previously called layoutString.
	 *
	 * @return None.
	 *
	 * @see setInputFormat,
	 *      getMaxGlyphAscent,
	 *      getMaxGlyphDescent,
	 *      renderString,
	 *      measureString,
	 *      registerNewRunCallback
	 */
	void renderString();

	/**
	 * Used to measure the string with previously set or set through callback size/font/style etc.
	 * The inputformat depends on the InputFormat set. By default its Unicode. Length is not the
	 * length of the bytes.
	 *
	 * @param string - the char string that needs to be measured. The format of the data
	 *                 depends on the InputFormat set by the client. By default its Unicode.
	 * @param length - the length of the string passed.
	 * @return the length of the string in pixels.
	 *
	 * @see setInputFormat,
	 *      getMaxGlyphAscent,
	 *      getMaxGlyphDescent,
	 *      renderString,
	 *      measureString,
	 *      registerNewRunCallback
	 */
	int measureString(const uint8 * string, int length = -1, LLMStringMetrics * sMetrics = NULL);


	/**
	 * To set the memory area for the LLManager. LLManager will directly
	 * render the contents on this buffer. The way this buffer is
	 * interpreted depends on the settings for color depth and format.
	 * This API should be used at least once before any render method is
	 * called. Since the glyph will be directly rendered on this buffer only.
	 *
	 * @param buffer - The LLM_MEM_BUF_TYPE buffer for the rendering space. This
	 *        buffer interpretation is dependent on the format chosen by the client.
	 *		  Buffer should be passed as NULL in case of indirect rendering mode.
	 * @param width - The width of the target buffer.
	 * @param height - The height of the target buffer.
	 * @return None.
	 *
	 * @see setAlphaBuffer,
	 *      setOrigin
	 */
	void setRenderingArea(LLM_MEM_BUF_TYPE * buffer, uint32 width, uint32 height);

#ifdef ENABLE_ALPHA_CHANNEL
	/**
	 * To set the alpha buffer for direct text rendering. The size of the buffer should be equal to the
	 * size (height x width) in setRenderingArea call. If this is NULL then alpha channel will be ignored. For
	 * subpixel (LCD) mode, the size of alpha buffer should be three times the normal one. For each pixel 3 
	 * consecutive alpha values will be used in the order of R, G and B.
	 *
	 * @param alphaBuffer -  The uint8 alpha buffer.
	 *
	 * @see setRenderingArea
	 */
	void setAlphaBuffer(uint8 *alphaBuffer);
#endif /* ENABLE_ALPHA_CHANNEL */

	/**
	 * This sets the logical width according to which the text will be formatted.
	 *
	 * @param width - the width according to which the string needs to be formatted.This width
	 * can be bigger than the memory area width.
	 *
	 * @see setRenderingArea,
	 *      setOrigin
	 */
	void setLogicalWidth(uint32 width);

	/**
	 * Returns the current logical width.
	 *
	 * @return the current logical width.
	 *
	 * @see setLogicalWidth,
	 *      setRenderingArea,
	 *      setOrigin
	 */
	inline uint32 getLogicalWidth()
	{
		return this->logicalWidth;

	}/* end method getLogicalWidth */

	/**
	 * Sets the origin of the renderable area. Through this API the scrolling effect can be easily
	 * achieved.
	 *
	 * @param x - the x coordinate of the origin
	 *
	 * @param y - the y coordinate of the origin.
	 *
	 * @return none
	 *
	 * @see setRenderingArea,
	 *      setLogicalWidth
	 */
	void setOrigin(int x, int y);

#ifdef ENABLE_INTERCHAR_SPACING

	/**
	 * Sets the inter char space between the characters.
	 *
	 * @param width - the distance between the two characters in a pixel. Can be in absolute or fixed (16.16) format.
	 * @return none
	 */
	void setInterCharSpace(InterCharSpaceType width);
#endif /* ENABLE_INTERCHAR_SPACING */

#ifdef ENABLE_TAB_PROCESSING
	/**
	 * Sets the tab space value in pixels.
	 *
	 * @param tabSpace - Value to be set for tabSpace in pixels.
	 */
	void setTabSpace(int tabSpace);

	/**
	 * Returns the current tabSpace value in pixels.
	 *
	 * @returns the current tabSpace value in pixels.
	 */
	uint32 getTabSpace() const;

#ifdef ENABLE_TABSTOP
	/**
	 * Sets the default tabstops value.
	 *
	 * @param array - The array of LLMTabstop data type. Please note that the array should be sorted
	 *                increasingly in terms of value member of LLMTabstop.
	 * @param length - Length of the array.
	 */
	void setTabstop(const LLMTabstop * array, uint32 length);

	/**
	 * Returns the current tabstop property.
	 *
	 * @param arrayPtr - Parameter to store the current default tabstopArray.
	 * @param lengthPtr - Parameter to store the length of the current default tabstopArray
	 */
	void getTabstop(LLMTabstop ** tabStopArray, uint32 * length) const;
#endif /* ENABLE_TABSTOP */
#endif /* ENABLE_TAB_PROCESSING */

#ifdef ENABLE_FONT_FILE_SUPPORT
	/**
	 * Sets the current font with the file name. This API assumes the support
	 * for basic file routines fopen, fread, and fclose.
	 *
	 * @param fileName - File name with relative or absolute path from
	 *        the path of execution
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(const char * fileName, int fontID);

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	/**
	 * Sets the current font with the file name. This API assumes the support
	 * for basic file routines fopen, fread, and fclose.
	 *
	 * @param fileName - File name with relative or absolute path from
	 *        the path of execution
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @param altFileName Addition file resource in case of Type1 fonts (pfb) with separate metrics file (afm)
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(const char * fileName, const char * altFileName, int fontID);
#endif /* ENABLE_ALTERNATE_FONT_STREAM */
#endif /* ENABLE_FONT_FILE_SUPPORT */


	/**
	 * Sets the current font from the byte array in memory. The data has to be retained
	 * till LLManager is expected to render the glyphs using the same font.
	 *
	 * @param byteArray - The byte array, which has the font in binary form.
	 *        No endianness should be changed
	 *
	 * @param length - The length of byteArray.
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(const uint8 * byteArray, uint32 length, int fontID);

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	/**
	 * Sets the current font from the byte array in memory. The data has to be retained
	 * till LLManager is expected to render the glyphs using the same font.
	 *
	 * @param byteArray - The byte array, which has the font in binary form.
	 *        No endianness should be changed
	 *
	 * @param length - The length of byteArray.
	 *
	 * @param altByteArray Addition data resource in case of Type1 fonts (pfb) with separate metrics file (afm)
	 *
	 * @param altLength Length of of altByteArray
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(const uint8 * byteArray, uint32 length, const uint8 * altByteArray, uint32 altLength, int fontID);
#endif /* ENABLE_ALTERNATE_FONT_STREAM */

	/**
	 * Sets the current font from the multi font (PFR/TTC) by specifying the
	 *		parent font ID and subFontIndex.
	 *
	 * @param parentID - The parent ID of the multi font (PFR/TTC)
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @param subFontIndex - The subFontIndex from the multi font(PFR/TTC).
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(int parentID, int fontID,int subFontIndex);

	/**
	 * Selects the current font as the font ID passed.
	 * No font will be changed if the fontID passed is illegal or no font is set at
	 * the index value you provide.
	 *
	 * @param fontID - The fontID to which the corresponding font should be set as current font.
	 *
	 * @see setFont(const char * fileName, int fontID)
	 * @see setFont(const uint8 * byteArray, uint32 length, int fontID)
	 * @see setFont(int parentID, int fontID,int subFontIndex)
	 * @see removeFont, getCurFont, LLM_MAX_NUM_FONTS
	 */
	void selectFont(int fontID);


	/**
	 * Checks the validity of the font at the <code>fontID</code>.
	 *
	 * @param fontID - font ID for which you need to check the validity.
	 *
	 * @return 1 if font is valid else 0.
	 *
	 * @see setFont(const char * fileName, int fontID)
	 * @see setFont(const uint8 * byteArray, uint32 length, int fontID)
	 * @see setFont(int parentID, int fontID,int subFontIndex)
	 * @see selectFont
	 */
	int isValidFont(int fontID);

	/**
	 * Removes and deletes the resources for the font set at the <code>fontID</code> passed.
	 * No font will be changed if the fontID passed is illegal or no font is set at
	 * the index value you provide.
	 *
	 * @param fontID - The fontID to which the corresponding font should be removed.
	 *
	 * @see setFont(const char * fileName, int fontID)
	 * @see setFont(const uint8 * byteArray, uint32 length, int fontID)
	 * @see setFont(int parentID, int fontID,int subFontIndex)
	 * @see selectFont, getCurFont, LLM_MAX_NUM_FONTS
	 */
	void removeFont(int fontID);

	/**
	 * Returns the ID of the current font id set.
	 *
	 * @return The font ID of current font that is set.
	 */
	inline int getCurFont()
	{
		return this->curFontID;
	}/* end method getCurFontID */

#ifdef ENABLE_INTERCHAR_SPACING
    /**
	 * Retrieves the inter char space between the two characters in a pixel.
	 *
	 * @return The inter char space between two characters in a pixel. Can be in absolute or fixed (16.16) format.
	 *
	 * @see setInterCharSpace
     */
    inline InterCharSpaceType getInterCharSpace()
	{
		return this->interCharSpace;
	}/* end method getInterCharSpace */
#endif /* ENABLE_INTERCHAR_SPACING */

#ifdef ENABLE_SCRIPT_TO_FONT_MAP

	/**
	 * Sets the fontID to the default script font. Therefore, if any script is not mapped to the font then
	 * the font stored at fontID is chosen for that script. By default it is initialized to zero.
	 *
	 * @param fontID - The font ID for the default script font. This font ID should be valid.
	 *
	 * @see ENABLE_SCRIPT_TO_FONT_MAP,
	 *      LLM_MAX_NUM_FONTS,
	 *      LLManager::getDefaultScriptFont,
	 *      LLManager::mapFontToScript,
	 *      LLManager::clearMapFontToScript,
	 *      LLManager::getFontMapped
	 */
	void setDefaultScriptFont(int fontID);

	/**
	 * Returns the fontID for the default script font.
	 *
	 * @return The ID for default script font.
	 *
	 * @see ENABLE_SCRIPT_TO_FONT_MAP,
	 *      LLM_MAX_NUM_FONTS,
	 *      LLManager::setDefaultScriptFont,
	 *      LLManager::mapFontToScript,
	 *      LLManager::clearMapFontToScript,
	 *      LLManager::getFontMapped
	 */
	int getDefaultScriptFont();

	/**
	 * Maps the script to the font ID. This helps to render the multiple scripts in one line even
	 * when the scripts are in different font files.
	 *
	 * @param fontID - The font ID to which the script should be mapped.
	 * @param script - LLMScriptName type, the scrip which needs to be mapped to fontID.
	 *
	 * @see ENABLE_SCRIPT_TO_FONT_MAP,
	 *      LLM_MAX_NUM_FONTS,
	 *      LLManager::setDefaultScriptFont,
	 *      LLManager::getDefaultScriptFont,
	 *      LLManager::clearMapFontToScript,
	 *      LLManager::getFontMapped
	 */
	void mapFontToScript(int fontID, LLMScriptName script);

	/**
	 * Clears the map for all the scripts to which the font is mapped.
	 * @param fontID - The font ID at which the font is mapped.
	 *
	 * @see ENABLE_SCRIPT_TO_FONT_MAP,
	 *      LLM_MAX_NUM_FONTS,
	 *      LLManager::setDefaultScriptFont,
	 *      LLManager::getDefaultScriptFont,
	 *      LLManager::mapFontToScript,
	 *      LLManager::getFontMapped
	 */
	void clearMapFontToScript(int fontID);

	/**
	 * Returns the fontID to which the script is mapped. Returns -1 if no font is mapped to
	 * the script.
	 * @param script - The script ID that can be obtained through iterator or directly from header file.
	 *
	 * @see ENABLE_SCRIPT_TO_FONT_MAP,
	 *      LLM_MAX_NUM_FONTS,
	 *      LLManager::setDefaultScriptFont,
	 *      LLManager::getDefaultScriptFont,
	 *      LLManager::mapFontToScript,
	 *      LLManager::clearMapFontToScript
	 */
	int getFontMapped(LLMScriptName script);

#endif /* ENABLE_SCRIPT_TO_FONT_MAP */

	/**
	 * Sets the Platform ID and the Platform Specific ID for the current font.
	 * This is needed for the correct interpretation of the encoding in the TTF/OTF
	 * files. For detail read TTF/OTF specs.
	 * Commonly used PlatformID/Platform Specific ID is for Microsoft Platform:
	 * Platform ID:				3
	 * Platform Specific Id:	1
	 * These values are set by default.
	 *
	 * @param platformID - The Platform ID.
	 * @param platformSpecificID - The Platform Specific ID.
	 *
	 * @see getPlatformIDs
	 */
	void setPlatformIDs(uint16 platformID, uint16 platformSpecificID);


	/**
	 * Returns the current platform ID and the platformSpecificID of the current font in focus.
	 *
	 * @param platformIDptr - pointer to uint16 type, current platform ID is returned if the current font
	 *        is valid.
	 * @param platformSpecificID - pointer to uint16 type, current Platform Specific ID is returned if the
	 *        current font is valid
	 * @return non zero if the current font is focus is valid.
	 *
	 * @see setPlatformIDs
	 */
	int getPlatformIDs(uint16 * platformIDptr, uint16 * platformSpecificID);


	/**
	 * Returns the number of character encoding tables present in the current font.
	 *
	 * @return number of character encoding tables present.
	 */
	int getNumEncodingTables();

	/**
     * Returns the value of the character encoding table in an array of uint32 tuple platformID:platformSpecificID.
	 * Please note that the size of the tableValue array shld be equal or greater than the number of encoding tables
	 * present in the current font.
	 *
	 * @param tableValue uint32 array of tupled value
	 *
	 * @return 1 if successful else 0
	 */
	int getEncodingTableValue(uint32 * tableValue);

	/**
     * Searches for the encoding table values provided in the CMAP table of the current font.
	 *
	 * @param platformEncoding The platform character encoding value
	 * @param platformSpecificEncoding The platform specific character encoding value
	 *
	 * @return 1 if the tuple is present in the CMAP table of the current font else zero.
	 */
	int isEncodingPresent(uint32 platformEncoding, uint32 platformSpecificEncoding);

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
	/**
	 * Sets the current script and language system.
	 *
	 * @param isGSUB: If true, returns the ScriptIter for GSUB else for GPOS.
	 *        By default isGSUB is set to 1.
	 * @param script - The script ID, that can be obtained through iterator or directly from header file.
	 * @param lang The Language ID for that script. Its strictly needed
	 *        that this language ID should belong to the ScriptName passed. This
	 *        can be ensured through the Iterator usage or previous known values. The
	 *        default value of lang is LANGSYS_DEFAULT. So if not provided the
	 *        default language will be set.
	 * @return None
	 */
	void setScriptAndLang(int isGSUB, LLMScriptName script, LLMLangName lang = OTF_LANGSYS_DEFAULT);


#ifdef ENABLE_MANUAL_OTF
	/**
	 * Factory Method: returns the ScriptIter object for the current
	 * scripts available in the font.
	 *
	 * @param isGSUB: If true, returns the ScriptIter for GSUB else for GPOS.
	 * @return Handle to ScriptIter class.
	 *
	 * @see deleteScriptIter
	 */
	ScriptIter * getScriptIter(int isGSUB) const;


	/**
	 * Deletes the memory for ScriptIter object. Care should be taken
	 * that the ScriptIter allocated through getScriptIter method of LLManager
	 * instance should be deleted by the method of same instance.
	 *
	 * @param scriptIter - Handle to the ScriptIter object.
	 * @return None.
	 *
	 * @see getScriptIter
	 */
	void deleteScriptIter(ScriptIter * scriptIter) const;
#endif /* ENABLE_MANUAL_OTF */

#endif /* ENABLE_OTF_GSUB || ENABLE_OTF_GPOS */


	/**
	 * This API should be used to clear the entire contents of the buffer. In case of
	 * non-monochrome formats this API will fill the buffer with current set background
	 * color.
	 * @param red - unsigned char variable for red component
	 * @param green - unsigned char variable for green component
	 * @param blue - unsigned char variable for blue component
	 *
	 * @return None
	 */
	void clearBuffer(uint8 red = 0xFF, uint8 green = 0xFF, uint8 blue = 0xFF);

/* @cond */
#ifndef LLM_NO_COLOR_LCD_FILTERS
/* @endcond */
	/**
	 * This API gives the 8 bit color component for Foreground/Background or Outline.
	 * Client should remember that the actual color depth may be equal or less than the
	 * 8-bit depth. These values can be achieved by getForegroundColor etc APIs to get the
	 * exact RGB sequence depending on the layout and format and then using LLM_GET_R etc to
	 * get the RGB components.
	 *
	 * @param ffComponent - The component for which the color is queried, the background
	 * foreground or the outlines.
	 * @param colorComponent - Red, Green or Blue
	 * @return The absolute 8-bit color value.
	 *
	 * @see LLMComponent,
	 *      LLMColorComponent
	 */
	uint8 getAbsColor(LLMComponent ffComponent, LLMColorComponent colorComponent);
/* @cond */
#endif /* LLM_NO_COLOR_LCD_FILTERS */
/* @endcond */

	/**
	 * Returns the name or other details of the font in Unicode string.
	 *
	 * @param langID - The language enumeration.
	 * @param fontInfoEnum - The LLMFontInfo enumeration to indicate which information is needed.
	 * @param fontID - The font ID to which the script is mapped
	 * @return The Unicode string having the info. Client is <b> NOT </b> responsible
	 *         to delete the memory occupied by this enum, will be taken care by this
	 *         method.
	 * @see LLMFontInfo
	 */
	const uint16 * getFontInfo(uint16 langID, LLMFontInfo fontInfoEnum, int fontID);


	/**
	 * Sets the Extender style that will be used while breaking the lines. Using hyphen
	 * or other style is not suggested for bidir languages, one can use WordExtender for
	 * these languages. By default LLManager as NoExtender set.
	 *
	 * @param extender - The LLMLineExtender enum.
	 * @param args - Considered only when parameter extender has the value
	 *        UserExtender.
	 *
	 * @see LLMLineExtender
	 */
	void setLineExtender(LLMLineExtender extender, void * args = NULL);


	/**
	 * Sets the Line Justification style. By default, LLManager left aligns the text irrespective
	 * of the paragraph level.
	 *
	 * @param lineAlignment The LLMLineAlignment enumeration.
	 * @return None.
	 *
	 * @see setLineExtender,
	 *      LLMLineAlignment
	 */
	void setLineAlignment(LLMLineAlignment lineAlignment);


	/**
	 * Returns the current line alignment scheme.
	 *
	 * @return The current LLMLineAlignment.
	 */
	LLMLineAlignment getLineAlignment ();


	/**
	 * Sets the indent value. By default left and right indent values are zero.
	 *
	 * @param indent - LLMIndentEnum enumeration to indicate the indent type, which can be Left or Right.
	 * @param value - The value for the desired indentation.
	 *
	 * @see getIndentValue,
	 *      LLMIndentEnum
	 */
	void setIndentValue(LLMIndentEnum indent, uint16 value);


	/**
	 * Returns the current indent value depending on the parameter passed.
	 *
	 * @param indent Enumeration to indicate the indent type, which can be Left or Right.
	 * @return The indent value.
	 *
	 * @see getIndentValue,
	 *      LLMIndentEnum
	 */
	uint16 getIndentValue(LLMIndentEnum indent) const;


	/**
	 * A very handy utility to get the last render state values such as, the number of
	 * chars rendered in the last render call, the actual number of glyphs rendered
	 * corresponding to the number of chars passed, the last PenX, the last PenY.
	 *
	 * @param eVal - The LastStateValueEnum enumeration that specifies the property of which the value needs to be
	 * extracted.
	 * @return The Value corresponding to the property enum passed.
	 *
     *
	 * @see LastStateValueEnum
	 */
	uint16 getLastStateValue (LastStateValueEnum eVal);


#ifdef ENABLE_EMBEDDED_FONT
	/**
	 * Sets the current font to default, which is embedded in the code when
	 * ENABLE_EMBEDDED_FONT is turned ON. Default font header can be made from
	 * any file with the <b>Font2Data</b> tool provided with the SDK.
	 */
	void setFontToDefault();
#endif /* ENABLE_EMBEDDED_FONT */

/* @cond */
#ifndef LLM_COLOR_FORMAT_MONO
/* @endcond */
	/**
	 * Sets the antialias mode for the engine. Its recommended to not to use this
	 * API extensively. Font Fusion assumes that once antialias mode is set, client
	 * will continue to render text in the same mode. Changing the antialias mode
	 * is a processor extensive task.
	 *
	 * @param mode - The Antialias mode.
	 * @return None
	 *
	 * @see LLMAlias,
	 *      getAntialiasMode
	 */
	void setAntialiasMode(LLMAlias mode);


	/**
	 * Will return the current alias mode of the rendering engine.
	 *
	 * @return Current LLMAlias mode.
	 *
	 * @see LLMAlias,
	 *      setAntialiasMode
	 */
	LLMAlias getAntialiasMode() const;

#ifdef ENABLE_LCD_SUPPORT
	/**
	 * Will set the LCD orientation to the param specified.
	 *
	 * @param lcdOrn - The LCD screen orientation.
	 *
	 * @see LLManager::LcdOrientation
	 *      getLcdOrientation
	 */
	void setLcdOrientation(LLManager::LcdOrientation lcdOrn);

	/**
	 * Will return the current LCD orientation enum.
	 *
	 * @return The current LCD screen orientation.
	 *
	 * @see LLManager::LcdOrientation,
	 *      setLcdOrientation
	 */
	LLManager::LcdOrientation getLcdOrientation() const;

	/**
	 * Will return the lcd color palette table.
	 *
	 * @return The LCD color palette table.
	 *
	 */
	const uint32 * getLcdColorPalette() const;

#endif /* ENABLE_LCD_SUPPORT */

/* @cond */
#endif /* LLM_COLOR_FORMAT_MONO */
/* @endcond */

	/**
	 * Sets the current Font Style of the rendering engine.
	 * Styles can be applied in combination also, but client should
	 * know certain rules and regulations while setting the style. <br> We can divide
	 * the styles into two categories. In the first category we can
	 * have any combination of the styles. The styles that come under this
	 * category are <b> LLMFontBold, LLMFontItalics, LLMFontUnderline and
	 * LLMFontStrikethrough </b>. The second category is Filters,
	 * any one of the style under this can be applied with the styles
	 * in category one. The Styles under this category are <b> FontLeftShadowed,
	 * FontRightShadowed, FontEngraved, and FontEmbossed </b>.
	 *
	 * @param fontStyle - The LLMFontStyle enumeration so as to set the font style.
	 * @param flag - Boolean value, which if true sets a property, else unsets the same.
	 * @return None
	 *
	 * @see getStyle,
	 *      setStyleVector,
	 *      LLMFontStyle
	 */
	void setStyle(LLMFontStyle fontStyle, int flag);


	/**
	 * Sets the current style to the combinations of the styles in the style vector.
	 * In addition, the method also enables to set multiple styles in one go.
	 *
	 * @param styleVector - the ORed vector having the style bits set.
	 *
	 * @return none
	 *
	 * @see setStyle,
	 *      LLMFontStyle
	 */
	void setStyleVector(LLMFontStyle styleVector);


	/**
	 * Sets the current Font Point Size of LLManager.
	 *
	 * @param size - The font size to be set.
	 * @returns None
	 *
	 * @see getSize, setFracSize, getFracSize
	 */
	void setSize(uint16 size);
	
	
#ifdef ENABLE_FRACTIONAL_SIZE
	/**
	 * Sets the current Font Point size of the manager.
	 * @param size - The font size is fixed format (16.16)
	 * @return None.
	 *
	 * @see getFracSize, setSize, getSize
	 */
	void setFracSize(uint32 size);
#endif /* ENABLE_FRACTIONAL_SIZE */


	/* The register - unregistering methods */

	/**
	 * Registers the callback with the user arguments. Please see LLMCallbackEvent
	 * and LLMCallback for the details. <br>
	 * While registering the call backs, setRenderingArea should also be called with
	 * the buffer pointer as NULL and the needed width/height.
	 *
	 * @param event - The LLMCallbackEvent for which user registers the callback
	 * @param method - The LLMCallbackMethod() which will be invoked when the event occurs.
	 * @param args - The arguments which user needs at the time of callback.
	 *
	 * @see setRenderingArea,
	 *      unregisterCallback,
	 *      isCallbackRegistered,
	 *      LLMCallbackEvent,
	 *      LLMCallbackMethod
	 */
	void registerCallback(LLMCallbackEvent event, LLMCallbackMethod method, void * args);

	/**
	 * Un-registers the callback with the user arguments. Please see LLMCallbackEvent
	 * and LLMCallback for the details.
	 *
	 * @param event - The LLMCallbackEvent for which user un-registers the callback
	 *
	 * @see registerCallback,
	 *      isCallbackRegistered,
	 *      LLMCallbackEvent
	 */
	void unregisterCallback(LLMCallbackEvent event);


#ifdef ENABLE_NEW_RUN_CALLBACK

	/**
	 * Registers the callback for the new run mechanism.
	 *
	 * @param method - The LLMUnicodeCallback which is called back.
	 *
	 * @param args - any arguments or handle what the caller expects when the callback is called.
	 *
	 * @return none
	 *
	 * @see LLMUnicodeCallback,
	 *      setOffsetArrayForCallback,
	 *      ENABLE_NEW_RUN_CALLBACK
	 */
	inline void registerNewRunCallback(LLMUnicodeCallback method, void * args)
	{
		this->uniCallback.method = method;
		this->uniCallback.handle = args;
	}/* end method registerNewRunCallback */


	/**
	 * Sets the Unicode offset array which is referred and called at the offsets registered.
	 *
	 * @param offsetArray - The array of unsigned long offsets in the input array. It should be
	 * initialized with the Unicode indexes at which the callback (or the change in run properties) is required.
	 *
	 * @param length - The number of times the user needs to call the callback function
	 * for changing the style or size of a run.
	 *
	 * @see registerNewRunCallback,
	 *      ENABLE_NEW_RUN_CALLBACK
	 */
	inline void setOffsetArrayForCallback (uint32 * offsetArray, uint32 length)
	{
		this->uniCallback.array = offsetArray;
		this->uniCallback.length = length;
	}/* end method setOffsetArrayForCallback */

#endif /* ENABLE_NEW_RUN_CALLBACK */

	/**
	 * Returns Non zero value if any method is registered for the event else
	 * zero.
	 *
	 * @param event - The event for which the query has been made.
	 * @return Zero if no callback is registered else non-zero value.
	 *
	 * @see isCallbackRegistered,
	 *      unregisterCallback,
	 *      isCallbackRegistered,
	 *      LLMCallbackEvent
	 */
	int isCallbackRegistered(LLMCallbackEvent event);

/* @cond */
#if defined(ENABLE_ALTGLYPH_CALLBACK) && defined(ENABLE_OTF_GSUB)
/* @endcond */


	/**
	 * Registers the callback for alternate glyph sequence. The registered
	 * method will be called when-ever the GSUB Lookuptype 3 is encountered
	 * with multiple aesthetic glyphs for the same Unicode. This happens only
	 * for OTF font and when AALT feature is applied.
	 *
	 * @param method - The AltGlyphCallbackMethod which will be invoked when
	 *        the event occurs
	 * @param args - The arguments needed by the user when the method is called.
	 *
	 * @see unregisterAltCallback,
	 *      isAltCallbackRegistered,
	 *      AltGlyphCallbackMethod,
	 *      ENABLE_ALTGLYPH_CALLBACK
	 */
	void registerAltCallback(AltGlyphCallbackMethod method, void * args);


	/**
	 * Unregisters the callback for alternate/aesthetic glyphs if it was
	 * registered else just returns.
	 *
	 * @see registerAltCallback,
	 *      isAltCallbackRegistered
	 */
 	void unregisterAltCallback();


	/**
	 * Returns non-zero value if the callback for AALT (alternate/aesthetic glyphs)
	 * has been registered else returns zero.
	 *
	 * @return Non-Zero value of the callback for alternate glyphs is registered
	 *         else returns zero.
	 *
	 * @see registerAltCallback,
	 *      unregisterAltCallback
	 */
	int isAltCallbackRegistered();

/* @cond */
#endif /* ENABLE_ALTGLYPH_CALLBACK && ENABLE_OTF_GSUB */
/* @endcond */

	/**
	 * This is a special method, this is needed to render in two cases: <br>
	 * 1. When Alternate Glyphs are there and client wants to selects the
	 *    glyph ID after selecting them visually. <br>
	 * 2. When client wants to select any embedded extender in JSTF table. <br>.
	 * Note that to get the bitmap for this, the callbacks for render should be
	 * registered. This glyph will not be rendered in the rendering area
	 * registered for the string or the callback EventRender for normal
	 * characters.
	 *
	 * @param glyphID - The Glyph ID of a Unicode in the font. It should be
	 * taken care that this glyhID is very much particular to the current font
	 * and is not valid with some other font.
	 *
	 * @see renderChar,
	 *      registerAltCallback
	 */
	void renderGlyphID(uint16 glyphID);


	/**
	 * Returns 1 if the glyph for the Unicode passed is present in the current font.
	 *
	 * @param unicode - The unicode value whose existence is queried.
	 * @return 1 (true) if the Unicode exists else zero.
	 */
	int isUnicodePresent (LLMUnicode unicode);


	/**
	 * Renders the Unicode/Glyph ID with current set font, pointsize and modes at X and Y.
	 *
	 * @param x - The X coordinate from where the glyph should be rendered.
	 * @param y - The Y coordinate of the <b> baseline </b> on which the char
	 * should be rendered. y is <b>not</b> the top coordinate.
	 * @param unicode - The Unicode or the Glyph ID which is to be rendered.
	 * @param isGindex - Determines whether the unicode parameter should be treated as
	 * Glyph ID or Unicode. A true value indicates a Glyph ID.
	 *
	 * @see layoutChar
	 */
	void renderChar (uint16 x, uint16 y, LLMUnicode unicode, uint8 isGindex = 0);


	/**
     * Returns the outline data of the Unicode/Glyph ID with current set font. This method does not renders the text but just returns the outline.
	 *
	 * @param unicode - The Unicode or the Glyph ID whose outline data has to be generated.
	 * @param transMatrix - The transformation matrix which should be applied before retrieving the outlines. If NULL the matrix is not
	 *                      applied.
	 * @param isGindex - Determines whether the unicode parameter should be treated as Glyph ID or Unicode. A true value indicates a Glyph ID.
	 */
	GlyphClass * getCharOutline(uint16 unicode, T2K_TRANS_MATRIX * transMatrix = NULL, uint8 isGindex = 0);


	/**
	 * This API returns the accurate metrics of the glyph of the Unicode/Glyph ID
	 * passed without rendering over the buffer with current set size and modes.
	 *
	 * @param unicode - The Unicode or the Glyph ID of which the metrics is needed.
	 * @param metrics - The target variable where the values would be stored.
	 * @param isGindex - determines whether the Unicode argument should be treated as
	 * Glyph ID or Unicode. A true value indicates a Glyph ID.
	 *
	 * @see renderChar
	 */
	void layoutChar (LLMUnicode unicode, LLMGlyphMetrics *metrics, uint8 isGindex = 0);


	/**
	 * This API provides the maximum height possible of a unicode glyph in the current
	 * font at the current set pointsize.
	 *
	 * @return The maximum possible value of the height of a unicode glyph in the current
	 *         font.
	 *
	 * @note These methods are needed when the user wants to do the placements itself.
	 *
	 * @see getMaxGlyphWidth,
	 *      getMaxGlyphAscent,
	 *      getMaxGlyphDescent
	 */
	uint16 getMaxGlyphHeight() const;


	/**
	 * Returns the Maximum Possible ascent of a character for the current font at current
	 * pointsize.
	 *
	 * @return The maximum possible ascent of a glyph in the current font with current pointsize.
	 *
	 * @note These methods are needed when the user wants to do the placements itself.
	 *
	 * @see getMaxGlyphHeight,
	 *      getMaxGlyphWidth,
	 *      getMaxGlyphDescent
	 */
	int getMaxGlyphAscent() const;


	/**
	 * Returns the Maximum Possible descent of a character for the current font at current
	 * pointsize. This method is needed when the user wants to do the placements itself.
	 *
	 * @return The maximum possible descent value of a glyph in the current font with
	 * current point size.
	 *
	 * @see getMaxGlyphHeight,
	 *      getMaxGlyphWidth,
	 *      getMaxGlyphAscent
	 */
	int getMaxGlyphDescent() const;


	/**
	 * This API provides the maximum width possible of a unicode in the current font at the current
	 * set pointsize. This method is needed when the user wants to do the placements itself.
	 *
	 * @return The maximum possible glyph width possible in the current set font with current
	 * point size.
	 *
	 * @see getMaxGlyphHeight,
	 *      getMaxGlyphAscent,
	 *      getMaxGlyphDescent
	 *
	 */
	int getMaxGlyphWidth() const ;


	/**
	 * Sets the Gridding or Hinting settings of the LLManager. Now there are conflicts
	 * if the TV mode is set. So if there are conflicts or the same values are passed
	 * again zero if returned indicating the failure.
	 * Note that Hinting or grid fitting can improve the look to a great extent but at
	 * the same time it comes with a performance hit.
	 *
	 * @param gridfitEnum - The LLMGridFitEnum enumeration value for the value to be set.
	 * @return 1 (true) if the GridFit mode desired is set else 0 (false)
	 *
	 * @see getGridFit,
	 *      LLMGridFitEnum
	 */
	void setGridFit(LLMGridFitEnum gridfitEnum);


	/**
	 * Returns the current GridFit settings of the LLManager.
	 *
	 * @return The current GridFit setting value.
	 *
	 * @see setGridFit,
	 *      LLMGridFitEnum
	 */
	LLMGridFitEnum getGridFit() const ;


	/**
	 * Sets the input format mode. By default its Unicode format.
	 *
	 * @param inputFormat - The LLMInputFormatEnum value for the current input mode.
	 *
	 * @see getInputFormat,
	 *      LLMInputFormatEnum
	 */
	void setInputFormat(LLMInputFormatEnum inputFormat);


	/**
	 * Returns the enum value for the current Input mode.
	 *
	 * @return The Enum value for current input format mode.
	 *
	 * @see setInputFormat,
	 *      LLMInputFormatEnum
	 */
	LLMInputFormatEnum getInputFormat() const;


	/**
	 * Sets the text wrapping if passed non-zero value else turns off the text wrapping.
	 * By default the text wrapping is turned ON.
	 *
	 * @param value - Indicates a Boolean flag, where non-zero means true.
	 */
	void setTextWrapping (int value);


	/**
	 * Returns the status of the text wrapping setting. Returns 1 if the text will
	 * be wrapped else zero. By default the text wrapping is enabled
	 *
	 * @return Zero if Text Wrapping is disbaled else 1.
	 *
	 * @see setTextWrapping
	 */
	int getTextWrapping() const;

	/**
     * Sets the X and Y resolution. By default these are set to SCREEN_X_RES and SCREEN_Y_RES.
	 *
	 * @param xRes - The X resolution in dpi.
	 * @param yRes - The Y resolution in dpi.
	 *
	 * @see getResolution,
	 *      SCREEN_X_RES,
	 *      SCREEN_Y_RES
	 */
	void setResolution( int32 xRes, int32 yRes);

	/**
     * Returns the X and Y resolution. By default these are set to SCREEN_X_RES and SCREEN_Y_RES.
	 *
	 * @param xRes - Variable in which X resolution in dpi will be returned.
	 * @param yRes - Variable in which Y resolution in dpi will be returned.
	 *
	 * @see setResolution,
	 *      SCREEN_X_RES,
	 *      SCREEN_Y_RES
	 */
	void getResolution( int32 *xRes, int32 *yRes);

#ifdef ENABLE_SBIT
	/**
	 * Method to set the sbits flag so as to allow the embedded bitmaps. Non-Zero
	 * value is true. By default the embedded bitmaps are enabled.
	 *
	 * @param value - a boolean flag non-zero means true
	 * @return None
	 * @see setSbitsDepth,
	 *      getSbitsDepth
	 */
	void setSbits( int value );

    /**
	 * Method to set the desired bit depth of the embedded bitmaps. setSbits should be called
	 * with true before.  If font does not have the embedded bitmap corresponding to the bitdepth
	 * passed then no bitmap or empty bitmap is processed.
	 *
	 * @param sbitsDepth - the depth value of the embedded bitmap desired.
	 *
	 * @see setSbits,
	 *      getSbitsDepth
	 */
	void setSbitsDepth(int sbitsDepth);

	/**
	 * Returns the current set embedded bitmap depth.
	 *
	 * @return int- the current set embedded bitmap depth set.
	 *
	 * @see setSbits,
	 *      setSbitsDepth
	 */
	int getSbitsDepth() const;
	
	/**
	 * Returns 1 if the font has <b>only</b> bitmap/sbits glyphs else 0.
	 *
	 * @param fontID The index of the font for which the check has to be done.
	 * @return Returns 1 if the font has only bitmap/sbits glyphs else 0.
	 */
	int isFontPureSbits(uint32 fontID);
	
	/**
	 * Returns 1 if the font has <b>any</b> bitmap/sbits glyphs else 0.
	 *
	 * @param fontID The index of the font for which the check has to be done.
	 * @return Returns 1 if the font has any bitmap/sbits glyphs else 0.
	 */
	int fontSbitsExists(uint32 fontID);
#endif /* ENABLE_SBIT */

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	/**
	 * Returns the final Unicode string formed after the multiple process Events
	 *
	 * @param uniString - The current Unicodes that are filled in the LLManager.
	 * @param uniArrayLength - The maximum length to which the Unicodes will be written.
	 *
	 * @return The actual length of the uint16 buffer needed to store all the contents.
	 */
	int getUnicodeString(uint16 * uniString, uint32 uniArrayLength);

#ifdef ENABLE_LLM_UNICODE32
	/**
	 * Returns the final 32bit Unicode string formed after the multiple process Events
	 *
	 * @param uni32String - The current 32 bit Unicodes that are filled in the LLManager.
	 * @param uniArrayLength - The maximum length to which the Unicodes will be written.
	 *
	 * @return The actual length of the uint32 buffer needed to store all the contents.
	 */
	int getUnicode32String(uint32 * uni32String, uint32 uni32ArrayLength);
#endif /* ENABLE_LLM_UNICODE32 */

	/**
	 * Returns the final ASCII string formed after the multiple process Events. The unicode values will be truncated if
	 * the unicode value bigger than the ASCII value.
	 *
	 * @param charString - The current characters that are filled in the LLManager.
	 * @param charArrayLength - The maximum length to which the chars will be written.
	 *
	 * @return The actual length of the char buffer needed to store all the contents.
	 */
	int getAsciiString(char * charString, uint32 charArrayLength);


	/**
	 * Returns the final Unicode string in UTF8 encoding formed after the multiple process Events
	 *
	 * @param byteString - The current Unicodes in the LLManager that are encoded in UTF8 encoding.
	 * @param byteArrayLength - The maximum length to which the Unicodes will be written in utf8 encoding.
	 *
	 * @return The actual length of the uint8 buffer needed to store all the contents to be written in UTF8 encoding.
	 */
	int getUtf8String(uint8 * byteString, uint32 byteArrayLength);


	/**
	 * Returns the number of Unicodes present in the LLManager.
	 *
	 * @return The total number of Unicodes present in the LLManager.
	 *
	 */
	uint32 getNumUnicodes();
#endif /* ENABLE_DYNAMIC_RUNCHANGE */

#ifdef ENABLE_GASP_SUPPORT
	/**
	 * This is for internal use. We really do not expect any external app to be using
	 * this.
	 */
	void setGaspSupport(int flag);

	int getGaspSupport();

#endif /* ENABLE_GASP_SUPPORT */

#ifdef ENABLE_KERNING

	/**
	 * Returns the kerning value of the charCode corresponding to the baseLength characters
	 * in the baseSet array passed in terms of structure T2K_KernPair (t2k.h). These values are
	 * different from the 'kern' feature of GPOS in OTF tables. <br>
	 * The pointer returned should not be deleted by the user. The memory allocated is managed
	 * by LLManager.
	 *
	 * @param baseSet - array of unicodes corresponding to which the kerning values are needed.
	 * @param baseLength - length of unicodes stored in baseSet.
	 * @param charCode - the seed charCode.
	 * @param pairCount - the memlocation where the length of T2K_KernPair array will be stored.
	 *
	 * @return The T2K_KernPair array having the kerning pair values.
	 */
	const T2K_KernPair * getKernPairs( uint16 *baseSet, int baseLength, uint16 charCode, int *pairCount );

#endif /* ENABLE_KERNING */

	/* Inline Methods */

#ifdef ENABLE_LINEGAP
	/**
	 * Returns the current lineGap. If its zero then infers that the
	 * line gap has not been set by the user and it is being computed
	 * internally.
	 *
	 * @return The current line gap.
	 *
	 * @see setLineGap,
	 *      setAfterRecordGap,
	 *      setBeforeRecordGap,
	 *      getAfterRecordGap
	 *      getBeforeRecordGap
	 */
	inline int16 getLineGap() const
	{
		return this->lineGap;
	}/* end method getLineGap */

	/**
	 * Updates the lineGap used to place the baselines of the two consecutive
	 * text lines, from base to base. Its recommended to have the value
	 * of lineGap more than or equal to the size of the font chosen at least.
	 * If this API is not called ever then LLManager computes the appropriate
	 * line-gap itself. If this API is called with non-zero value, then after
	 * that instance the same set line-gap is used even if size is changed.
	 * To reset this and allow LLManager to compute the linegap itself, parameter
	 * lineGap should be passed with value equal to or less than ZERO.
	 *
	 * @param lineGap - The distance desired between the lines in pixels.
     *
	 * @see getLineGap,
	 *      setAfterRecordGap,
	 *      setBeforeRecordGap,
	 *      getAfterRecordGap
	 *      getBeforeRecordGap
	 */
	inline void setLineGap(int16 value)
	{
		/* Set the line gap */
		this->lineGap = value;
	}/* end method setLineGap */

	/**
	 * Returns the current recordGap before the paragraph. If its zero then infers that the
	 * record gap has not been set by the user and it is being computed
	 * internally.
	 *
	 * @return The current record gap.
	 *
	 * @see setLineGap,
     *      getLineGap,
     *      setAfterRecordGap,
	 *      setBeforeRecordGap,
	 *      getAfterRecordGap
	 */
	inline int16 getBeforeRecordGap() const
	{
		return this->beforeRecordGap;
	}/* end method getRecordGap */

	/**
	 * Returns the current recordGap after the paragraph. If its zero then infers that the
	 * record gap has not been set by the user and it is being computed
	 * internally.
	 *
	 * @return The current record gap.
	 *
	 * @see setLineGap,
     *      getLineGap,
     *      setAfterRecordGap,
	 *      setBeforeRecordGap,
	 *      getBeforeRecordGap
	 */
	inline int16 getAfterRecordGap() const
	{
		return this->afterRecordGap;
	}/* end method getRecordGap */

	/**
	 * Updates the recordGap used to place the baselines of the two consecutive
	 * paragraphs, from base to base before the paragraph. Its recommended to have the value
	 * of recordGap more than or equal to the size of the font chosen at least.
	 * If this API is not called ever then LLManager computes the appropriate
	 * record-gap itself. If this API is called with non-zero value, then after
	 * that instance the same set record-gap is used even if size is changed.
	 * To reset this and allow LLManager to compute the record gap itself, parameter
	 * recordGap should be passed with value equal to or less than ZERO.
	 *
	 * @param recordGap - The distance desired between the paragraphs in pixels.
     *
	 * @see getBeforeRecordGap,
	 *      getAfterRecordGap,
	 *      setAfterRecordGap
     *      setLineGap,
     *      getLineGap
	 */
	inline void setBeforeRecordGap(int16 recordGap)
	{
		this->beforeRecordGap = recordGap;
	}/* end method setRecordGap */

	/**
	 * Updates the recordGap used to place the baselines of the two consecutive
	 * paragraphs, from base to base after the paragraph. Its recommended to have the value
	 * of recordGap more than or equal to the size of the font chosen at least.
	 * If this API is not called ever then LLManager computes the appropriate
	 * record-gap itself. If this API is called with non-zero value, then after
	 * that instance the same set record-gap is used even if size is changed.
	 * To reset this and allow LLManager to compute the record gap itself, parameter
	 * recordGap should be passed with value equal to or less than ZERO.
	 *
	 * @param recordGap - The distance desired between the paragraphs in pixels.
     *
	 * @see getBeforeRecordGap,
	 *      getAfterRecordGap,
	 *      setBeforeRecordGap
     *      setLineGap,
     *      getLineGap
	 */
	inline void setAfterRecordGap(int16 recordGap)
	{
		this->afterRecordGap = recordGap;
	}/* end method setRecordGap */

#endif /* ENABLE_LINEGAP */

	/**
	 * Returns the Unicode of the extender that is current set.
	 * A zero infers that the user hasn't set any extender till yet.
	 *
	 * @return The current extender setting.
	 *
	 * @see setLineExtender, LLMLineExtender
	 */
	inline LLMLineExtender getLineExtender() const
	{
		return (LLMLineExtender)this->extenderVal.extender;

	}/* end method getLineExtender */

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
	/**
     * This method is used to apply the marked features on the rasterizer. <br>
     * This API takes the activated langs and scripts. It is advised to clear all
	 * the features using the clearAll API of FeatureIterator before marking them.
     *
	 * @param isGSUB - If true indicates to apply marked features for GSUB or GPOS
	 * @return none
	 */
	inline void applyMarkedFeatures(uint8 isGSUB)
	{
		markLookupsFromActiveLang(fontInst.otf, isGSUB);
	}/* end method */

	/**
	 * The direct method to apply the features in one go. The method returns 1 if the operation is successful
	 * and 0 if not. This method can be used directly if the developer is aware of the features,
	 * scripts and languages available in the input font. Else iterator method can be used for the
	 * same. Please note that <code>LLManager::applyMarkedFeatures</code> has to be used to apply the
	 * marked features.
	 *
	 * @param isGSUB - if true indicates GSUB has to be addressed else GPOS.
	 *
	 * @param script - The LLMScriptName type for the script whose feature has to be enabled/disabled.
	 *
	 * @param lang - LLMLangName type for the language whose feature has to be enabled/disabled.
	 *
	 * @param feature - LLMFeatureName type for the id of the feature which has to be enabled/disabled.
	 *
	 * @param markFlag - flag for enabling or disabling the feature.
	 *
	 * @return 1 if the operation is successful else 0.
	 */
	int markFeature (int isGSUB, LLMScriptName script, LLMLangName lang, LLMFeatureName feature, int markFlag = 1);


	/**
	 * The direct API to clear the flag for the feature under script/language supplied.
	 *
	 * @param isGSUB -  if true indicates GSUB has to be addressed else GPOS.
	 *
	 * @param script - The LLMScriptName type for the script whose feature has to be cleared.
	 *
	 * @param lang - LLMLangName type for the language whose feature has to be cleared.
	 *
	 * @return 1 if the operation is successful else 0.
	 */
	int clearAllFeature (int isGSUB, LLMScriptName script, LLMLangName lang);

#endif /* ENABLE_OTF_GSUB || ENABLE_OTF_GPOS */


	/**
	 * Returns the current LLMFontStyle of LLManager.
	 *
	 * @returns Returns the current LLMFontStyle of LLManager used for rendering.
	 *
	 * @see setStyle,
	 *      setStyleVector,
	 *      LLMFontStyle
	 */
	inline LLMFontStyle getStyle() const
	{
		return (LLMFontStyle)this->fontStyle;
	}/* end method getStyle */


	/**
	 * Returns Non-Zero if the current style is set, else returns
	 * zero.
	 *
	 * @param style - the LLMFontStyle enum.
	 * @return non-zero if the style is set else zero.
	 *
	 * @see setStyle,
	 *      setStyleVector,
	 *      getStyle,
	 *      LLMFontStyle
	 */
	inline int isStyleSet(LLMFontStyle style) const
	{
		return  (this->fontStyle & style);
	}/* end method isStyleSet */


	/**
	 * Returns the current Font Point Size set in LLManager.
	 *
	 * @returns The current size used by the renderer.
	 *
	 * @see setSize
	 */
	inline uint16 getSize() const
	{
		return (uint16)LLM_GET_INT_FONTSIZE(this->fontSize);
	}/* end method getSize */

#ifdef ENABLE_FRACTIONAL_SIZE
	inline uint32 getFracSize() const
	{
		return this->fontSize;
	}/* end method getSize */
#endif /* ENABLE_FRACTIONAL_SIZE */
	
/* @cond */
#ifndef LLM_NO_COLOR_LCD_FILTERS
/* @endcond */

	/**
	 * Sets the current foreground color for the rendering engine. This will be
	 * valid only in greyscale or colored devices. The application of
	 * color will be done depending on the current color setting of
	 * the rendering engine by the client.
	 *
	 * @param red - The Red Component
	 * @param green - The Green Component
	 * @param blue - The Blue Component
	 *
	 * @return None
	 *
	 * @see getForeGroundColor,
	 *      setBackGroundColor,
	 *      getBackGroundColor,
	 *      setOutlineColor,
	 *      getOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	void setForeGroundColor (uint8 red, uint8 green, uint8 blue);

	/**
	 * This method will return the LLM_MEM_BUF_TYPE combined color vector
	 * for foreground color having RGB components in it according to the
	 * RGB Layout and Format selected at compile time. R, G and B components
	 * can be obtained from the returned vector can be obtained by LLM_GET_R/G/B macros.
	 *
	 * @return LLM_MEM_BUF_TYPE - The RGB vector.
	 *
	 * @see setForeGroundColor,
	 *      setBackGroundColor,
	 *      getBackGroundColor,
	 *      setOutlineColor,
	 *      getOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	inline LLM_MEM_BUF_TYPE getForeGroundColor() const
	{
		return (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(this->foreGroundR,
												this->foreGroundG,
												this->foreGroundB);
	}/* end method getForeGroundColor */


    /**
	 * Sets the current background color for the rendering engine. This will be
	 * valid only in grayscale or colored devices. The application of
	 * color will be done depending on the current color setting of
	 * the rendering engine by the client.
	 *
	 * @param red - The Red Component
	 * @param green - The Green Component
	 * @param blue - The Blue Component
	 * @return None
	 *
	 * @see setForeGroundColor,
	 *      getForeGroundColor,
	 *      getBackGroundColor,
	 *      setOutlineColor,
	 *      getOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	void setBackGroundColor (uint8 red, uint8 green, uint8 blue);

	/**
	 * This method will return the LLM_MEM_BUF_TYPE combined color vector
	 * for background color having RGB components in it according to the
	 * RGB Layout and Format selected at compile time. R, G and B components
	 * can be obtained from the returned vector can be obtained by LLM_GET_R/G/B macros.
	 *
	 * @return LLM_MEM_BUF_TYPE - The RGB vector.
	 *
	 * @see setForeGroundColor,
	 *      getForeGroundColor,
	 *      setBackGroundColor,
	 *      setOutlineColor,
	 *      getOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	inline LLM_MEM_BUF_TYPE getBackGroundColor() const
	{
		return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->backGroundR,
												this->backGroundG,
												this->backGroundB);
	}/* end method getForeGroundColor */

/* @cond */
#ifdef ENABLE_COLORBORDERS
/* @endcond */
	/**
	 * Sets the current Outline color for the rendering engine. This will be
	 * valid only in grayscale or colored devices. The application of
	 * color will be done depending on the current color setting of
	 * the rendering engine by the client.
	 *
	 * @param red - The Red Component
	 * @param green - The Green Component
	 * @param blue - The Blue Component
	 * @return None
	 *
	 * @see setForeGroundColor,
	 *      getForeGroundColor,
	 *      setBackGroundColor,
	 *      getBackGroundColor,
	 *      getOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	void setOutlineColor (uint8 red, uint8 green, uint8 blue);


	/**
	 * This method will return the LLM_MEM_BUF_TYPE combined color vector
	 * for outline color having RGB components in it according to the
	 * RGB Layout and Format selected at compile time. R, G and B components
	 * can be obtained from the returned vector can be obtained by LLM_GET_R/G/B macros.
	 *
	 * @return LLM_MEM_BUF_TYPE - The RGB vector.
	 *
	 * @see setForeGroundColor,
	 *      getForeGroundColor,
	 *      setBackGroundColor,
	 *      getBackGroundColor,
	 *      setOutlineColor,
	 *      LLM_MEM_BUF_TYPE
	 */
	inline LLM_MEM_BUF_TYPE getOutlineColor() const
	{

		return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->outR, this->outG, this->outB);

	}/* end method getOutlineColor */

/* @cond */
#endif /* ENABLE_COLORBORDERS */
/* @endcond */

/* @cond */
#endif /* LLM_NO_COLOR_LCD_FILTERS */
/* @endcond */

#ifdef ENABLE_OTF_JSTF

	/**
	 * Enables the OTF JSTF table justification. This type of justification is different
	 * from the algorithmic justification. If enabled then the string is parsed again with
	 * lesser or more number of GSUB/GPOS lookups, as directed in the JSTF table. This
	 * process is somewhat iterative and performance intensive. None of the operations can
	 * be cached and this is done every time when a string is rendered provided the flag is
	 * turned ON through this API.
	 *
	 * @param flag - non-zero value will turn ON the flag.
	 */
	void setOTFJustify (int flag)
	{
		this->isOTFJstfEnabled = (flag == 0) ? 0 : 1;

	}/* end method setOTFJustify */


	/**
	 * Returns the current state of JSTF justification. Non zero value means true.
	 *
	 * @return True (non zero) if the JSTF justification is turned ON.
	 */
	int getOTFJustify ()
	{
		return (int)this->isOTFJstfEnabled;

	}/* end method getOTFJustify */

#endif /* ENABLE_OTF_JSTF */

    /* Run Iterator methods, implemented in LLMRunIter.cpp */

	/**
	 * Method to create the LLMRunIter from x and y coordinate for basic and needed string parsing.
	 *
     * @param x - The absolute x coordinate of the Unicode desired. The final Unicode may differ
	 *            from the x passed, but it will be the closest character to the x coordinate passed.
     *
	 * @param y - The absolute y coordinate of the Unicode desired. The final Unicode may differ from
	 *            the y passed, but it will be the closest character to the y coordinate passed.
	 *
	 * @param numPara - The index of the paragraph containing the Unicode.
	 * 			  This index aids you in querying the various fields of paragraph.
     *
     * @param numLine - The relative offset of the line from the paragraph. The absolute offset can
	 *            always be retrieved by adding this value to the paragraph's starting line offset.
     *
     * @param uniOffset - This is the relative offset of the Unicode from the run's starting offset.
	 *            The absolute offset can always be achieved by adding the offset to the run's starting
	 *            offset.
	 *
     * @param oldIter - This is the way Panorama helps the user to avoid any extra allocations and
	 *            de-allocations. Once the run iterator is created, then the same memory can be
	 *            re-used forever. The address returned in this case will be the same. If this is
	 *            passed as NULL, then a new object is created and returned.
	 *
	 * @param flagBeAtStart - If set to 1(one) then Panorama ensures that runIter values remains constant 
	 *            even if the given coordinate values could shift the runIter values to next run values, 
	 *            this is only usefull in case of boundry conditions. If the given coordinate values if 
	 *            more than half of the glypg width then runiter shifts to next possible glyph, in boundry
	 *           condition it could happen that next glyph is in new Run, so this flag limits this behaviour. 
	 *
     * @return A pointer to the LLMRunIter.
	 *
	 * @see getRunIter,
	 *      deleteRunIter,
	 *      getNumPara,
	 *      getParagraphAttributes
	 */
	LLMRunIter *getRunIter( int x, int y, uint32 *numPara, uint32 *numLine, uint32 *uniOffset, LLMRunIter *oldIter = NULL, uint8 flagBeAtStart = 0 );


	/**
	 * Method to create the LLMRunIter from paragraph and line for basic and needed string parsing.
	 *
     * @param x - The x coordinate of the Unicode desired. The final Unicode may differ from the x
	 *            passed, but it will be the closest character to the x coordinate passed.
	 *
     * @param numPara - The index of the paragraph
     *
     * @param numLine - The relative offset of the line from the paragraph
     *
     * @param uniOffset - This is the relative offset of the Unicode from the run's starting offset.
	 *            The absolute offset can always be achieved by adding the offset to the run's starting offset.
     *
     * @param oldIter - This is the way Panorama helps the user to avoid any extra allocations and
	 *            de-allocations. Once the run iterator is created, then the same memory can be
	 *            re-used forever. The address returned in this case will be the same. If this is
	 *            passed as NULL, then a new object is created and returned.
	 *
	 * @param flagBeAtStart - If set to 1(one) then Panorama ensures that runIter values remains constant 
	 *            even if the given coordinate values could shift the runIter values to next run values, 
	 *            this is only usefull in case of boundry conditions. If the given coordinate values if 
	 *            more than half of the glypg width then runiter shifts to next possible glyph, in boundry
	 *           condition it could happen that next glyph is in new Run, so this flag limits this behaviour.
	 *
     * @return - instance of LLMRunIter
	 *
	 * @see getRunIter,
	 *      deleteRunIter,
	 *      getNumPara,
	 *      getParagraphAttributes
     */
	LLMRunIter *getRunIter( int x, uint32 numPara, uint32 numLine, uint32 * uniOffset, LLMRunIter *oldIter = NULL , uint8 flagBeAtStart = 0);


	/**
	 * Method to delete the memory allocated for the LLMRunIter created.
	 *
	 * @param iterator - The instance of the LLMRunIter to be deleted.
	 *
	 * @return none
	 *
	 * @see getRunIter,
	 *      deleteRunIter,
	 *      getNumPara,
	 *      getParagraphAttributes
	 */
	void deleteRunIter( LLMRunIter **iterator );

	/**
	 * Returns the total number of paragraphs in the input string passed.
	 *
	 * @return The total number of paragraphs in the input string passed.
	 */
	uint16 getNumPara();

	/**
	 * Returns the paragraph attributes of the paragraph at index.
	 *
	 * @param index - The index of the paragraph whose attributes are needed
     *
	 * @param paraAttributes - The pointer to the LLMParaAttributes instance.
	 *
	 * @return The paragraph attributes of the paragraph at the index you specify.
	 *
	 * @see getNumPara,
	 *      LLMParaAttributes
	 */
	void getParagraphAttributes( int32 index, LLMParaAttributes *paraAttributes );

#ifdef ENABLE_DYNAMIC_COLOR
	/**
	 * Sets the color format as RGB or BGR.
	 *
	 * @param colorFormat The LLMColorFormat enumeration.
	 * @see getColorFormat,
	 *      setColorLayout,
	 *		getColorLayout
	 */
	void setColorFormat(LLMColorFormat colorFormat);

	/**
     * Returns the current color format.
	 *
	 * @return The color format.
	 * @see setColorFormat,
	 *      setColorLayout,
	 *		getColorLayout
	 */
	LLMColorFormat getColorFormat();

	/**
	 * Sets the color layout.
	 *
	 * @param colorLayout The LLMColorLayout enumeration.
	 * @see getColorLayout,
	 *      setColorFormat,
	 *      getColorFormat,
	 */
	int setColorLayout(LLMColorLayout colorLayout);

	/**
	 * Returns the current color layout.
	 *
	 * @return The color layout.
	 * @see setColorLayout,
	 *      setColorFormat,
	 *      getColorFormat,
	 */
	LLMColorLayout getColorLayout();

#ifdef ENABLE_MULTIPLE_INSTANCE
	/**
     * Returns the number of instances currently the LLManager has. This is static function and can be called as LLManager::getNumInstances()
	 *
	 * @return The number of current instances of LLManager
	 */
	static int getNumInstances()
	{
		return LLManager::numRef;
	}/* end method */
#endif /* ENABLE_MULTIPLE_INSTANCE */

#endif /* ENABLE_DYNAMIC_COLOR */

#ifdef ENABLE_LLMANAGER_NEWDELETE
	/**
	 * The platform dependent new operator
	 *
	 * @param size Size of the buffer.
	 * @return The Memory Area.
	 */
	void * operator new(size_t size)
	{
		return (void *)CLIENT_MALLOC(size);
	}/* end operator new */


	/**
	 * The platform dependent delete operator
	 *
	 * @param mem The memory to be freed.
	 * @return None
	 */
	void operator delete(void * mem)
	{
		CLIENT_FREE(mem);
	}/* end operator delete */
#endif /* ENABLE_LLMANAGER_NEWDELETE */

	/**
	 * Helps the user to get the number of subFonts present in the multi Font (PFR/TTC)
	 *	and also to store subFont names in the string.
	 *
	 * @param index - The parent ID of the multi font (PFR/TTC)
	 *
	 * @param subFontsBuffer - Stores the actual buffer size needed to store the name strings,
	 *                         including the null terminating character.
	 *
	 * @param fontNameStrBuffer - Used to store the name strings of the subFonts.
	 *
	 * @param languageID - The platform for which you want the fonts to be used. If
	 * you do not specify this argument, languageID will be set to the default value,
	 * 0x0409.
	 *
	 * @return	Number of subFonts present.
	 *
	 * @see setFont(const char * fileName, int fontID)
	 * @see setFont(const uint8 * byteArray, uint32 length, int fontID)
	 * @see setFont(int parentID, int fontID,int subFontIndex)
	 * @see LLM_MAX_NUM_FONTS,
	 */
	int enumerateFont( uint8 index, uint32 * subFontsBuffer, uint16 * fontNameStrBuffer, uint16 languageID = 0x0409 );


	/**
	 * Helps the user to get the number of subFonts present in the multi Font (PFR/TTC)
	 *
	 * @param index - The ID of the multi font (PFR/TTC)
	 *
	 * @return	Number of subFonts present in the multi font.
	 *
	 * @see setFont(const char * fileName, int fontID)
	 * @see setFont(const uint8 * byteArray, uint32 length, int fontID)
	 * @see setFont(int parentID, int fontID,int subFontIndex)
	 * @see LLM_MAX_NUM_FONTS
	 */
	int getSubFontCount(int index);

	/**
	 * Sets the bold percentage, if not set default value of bold percentage is used
	 *
	 * @param boldPct - bold percentage
	 */
	void setBoldPercentage(uint8 boldPct);

	/**
	 * sets the skew factor, the user needs to supply sine(skewAngle) multiplied by 32(shifted 5 times)
	 * if not set default skew factor is used.
	 *
	 * @param skewFactor - skew Factor sine(skewAngle) multiplied by 32
	 */
	void setSkewFactor(int8 skewFactor);

	/**
	 * Gets the current value of bold percentage
	 *
	 * @return boldPct - bold percentage
	 *
	 * @see setBoldPercentage
	 */
	inline uint8 getBoldPercentage()
	{
		return this->boldPercent;
	}/* end method getBoldPercentage */

	/**
	 * Get the current skewFactor
	 *
	 * @return current value of skew Factor
	 *
	 * @see setSkewFactor
	 */
	inline int8 getSkewFactor()
	{
		return this->userSkewFactor;
	}/* end method getSkewFactor */

#ifdef ENABLE_LINES_STYLES
	/**
	 * Sets the line style for underline, strikethru and overline.
	 *
	 * @param lineType - line Type of line whose style is to be changed
	 *
	 * @param lineStyle - tells the line style type
	 *
	 * @see getLineStyle, getLineColor, setLineColor
	 */
	void setLineStyle(LLMLineType lineType, LLMLineStyle lineStyle);

	/**
	 * Gets the line style for a specific line; underline, strikethrough and overline.
	 *
	 * @param lineType refers to the LLMLineType enumeration that is required to set the line
	 * type either to underline, strikethrough, or overline.
	 *
	 * @return LLMLineStyle enum value
	 *
	 * @see setLineStyle, getLineColor, setLineColor
	 */
	LLMLineStyle getLineStyle(LLMLineType lineType);
#endif /* ENABLE_LINES_STYLES */

#ifdef ENABLE_LINE_COLOR
	/**
	 * Sets the color of UnderLine, StrikeThrough or OverLine with user defined color. By default its black.
	 *
	 * @param lineType - LLMLineType enum value.
	 * @param red - Red component of the color.
	 * @param green - Green component of the color.
	 * @param blue - Blue component of the color.
	 *
	 * @see getLineColor, getLineStyle, setLineStyle
	 */
	void setLineColor(LLMLineType lineType, uint8 red, uint8 green, uint8 blue);

	/**
	 * Returns the the color of UnderLine, StrikeThrough or OverLine. By default its black.
	 *	
	 * @param lineType - LLMLineType enum value.
	 *
	 * @return Color of the line component in native color format.
	 *
	 * @see setLineColor, getLineStyle, setLineStyle
	 */
	LLM_MEM_BUF_TYPE getLineColor(LLMLineType lineType);
	
#endif /* ENABLE_LINE_COLOR */

#ifdef ENABLE_LLM_UNICODE_RANGE

	/**
	* Sets the LLMUnicodeRange array which will be used to set font according to the specified range.
	*
	* @param uniRangePtr - pointer to the LLMUnicodeRange structure.
	* @param arrLen      - Length of Array.
	*
	* @see getUnicodeRangeFont
	*/
	void setUnicodeRangeFont(LLMUnicodeRange *uniRangePtr,int arrLen);

	/**
	* Gets the LLMUnicodeRange array according to the given fontID.
	*
	* @param uniRangePtr  - Parameter to store the current default LLMUnicodeRange array.
	* @param arrLen - Parameter to store the length of the current default LLMUnicodeRange array.
	*
	* @see setUnicodeRangeFont
	*/
	void getUnicodeRangeFont(LLMUnicodeRange ** uniRangePtr,int * arrLen);

#endif /* ENABLE_LLM_UNICODE_RANGE */

#ifdef ENABLE_LLM_EXTENSION
	/**
	 * Returns the font family name and embedded font style of
	 *
	 * @param id - The font id for which the font family and style has to be found.
	 * @param fontFamily - Get initialised with the family name.
	 * @param fontStyle - Get initialised with the embedded style of the font.
	 * @return 0 if user give wrong invalid fontId as input else return 1 on success.
	 */
	int getFontFamilyAndStyleByFontId(int id, const uint16 **fontFamily, LLMFontStyle *fontStyle);

	/**
	 * Reinitialises the font iterator and return 1 on success and 0
	 * if fails to initialise.
	 *
	 * @param fontStyle - The font style for which user wants to find the best
	 *  matched font from the fonts belonging to the family specified by curFontId param.
	 * @param curFontId - This font id and all the font belonging to the family specified by curFontId
	 * will decide the best matched font.
	 * @param selectedFontId - Pointer which get initialised by the id of best matched font.
	 * @param newFontSyle - Pointer which gets initialised new style which decides which filter should work.
	 * @return 0 if user give wrong invalid fontId as input else return 1 on success.
	 */
	int getValidFontAndStyle(uint32 fontStyle, int curFontId, int *selectedFontId, uint32 *newFontSyle);

#endif /* ENABLE_LLM_EXTENSION */

	/**
	 * Return the total height of the buffer that is required for layouting the input text.
	 * @return The layout height.
	 */
	uint32 getLayoutHeight();
	
#ifdef ENABLE_T1_FORCE_ENCODING
	
	/**
	 * Sets the character encoding for the Type1 font. Does nothing if the index is invalid or the font is not Type1
	 * font.
	 *
	 * @param index - Index of the font in focus.
	 * @param Encoding of the font. Returns <code>FF_T1_DEFAULT_ENCODING</code> in case of invalid font index or the font
	 * in focus is not Type1 font.
	 */
	FF_T1_Encoding getT1FontEncoding(int index);
	
	/**
	 * Sets the character encoding of the Type1 font. Its suggested to not to do so if the encoding of the font is custom encoding.
	 *
	 * @param index - Index of the font in focus.
	 * @param encoding - The desired encoding of the Type1 font.
	 * @return Returns 0 if the font in focus is not a valid font, non-Type1 font or the font encoding is nor connvertible.
	 */
	int setT1FontEncoding(int index, FF_T1_Encoding encoding);
	
#endif /* ENABLE_T1_FORCE_ENCODING */

#ifdef ENABLE_CACHE
	/**
	 * Method to reset the cache used by LLManager. This API should not be used in normal circumstances. Resetting the cache will affect
	 * the performance of normal text rendering. Internally cache and its content are managed in every manner.
	 *
	 */
	void resetCache();
	
#ifdef ENABLE_CACHE_RESIZE
	/**
	 * Returns the current cache size in bytes.
	 *
	 * @return The cache size.
	 */
	uint32 getCacheSize();
	
	/**
	 * Sets the size of the cache in bytes.
	 *
	 * @param newSize The cache size.
	 */
	void setCacheSize(uint32 newSize);
#endif /* ENABLE_CACHE_RESIZE */
#endif /* ENABLE_CACHE */
	
#ifdef ENABLE_LLM_TERMINATION_STYLE

	/**
	 * Sets the maximum lines which should be there in the text.
	 * This method should be the last call before renderString, no further dynamics shld be carried out after this step.
	 *
	 * @param lineNumber - Number of line.
	 * @param applyNow   - User has to do relayout according to this flag, if false(0) then relayout is required ie; 
	 *                     call to layoutstring is required to see the termination effect. If this is passed as 1 
	 *                     then just call to renderString is required,If true then run properties will not be changed.
	 */
	void setMaximumLines(uint16 lineNumber,uint8 applyNow = 0);

	/**
	 * Sets the maximum height of the layout after which termination should be applied.
	 * This method should be the last call before renderString, no further dynamics shld be carried out after this step.
	 * 
	 * @param height     - Height of the layout required.
	 * @param applyNow   - User has to do relayout according to this flag, if false(0) then relayout is required ie; 
	 *                     call to layoutstring is required to see the termination effect. If this is passed as 1 
	 *                     then just call to renderString is required,If true then run properties will not be changed.
	 */
	void setMaxHeight(uint32 height,uint8 applyNow = 0);

	/**
	 * Sets the Unicode value and the number of such unicode needed for the termination style.
	 *
	 * @param unicode - Any valid unicode which should be used as the termination unicode.
	 * @param count   - Number of such termination unicode needed.
	 *
	 */
	void setLLMTerminationStyle(uint16 unicode,uint16 count);
	
#endif /* ENABLE_LLM_TERMINATION_STYLE */

#ifdef ENABLE_AUTO_KERNING
	
	/**
	 * Sets the autokerning status of the LLManager. Will be applied if the font has the kerning data.
	 *
	 * @param flag - a boolean flag non-zero means true.
	 *
	 */
	void setAutoKerning(int flag);
	
	/**
	 * Returns the autokerning status of the LLManager.
	 *
	 * @return A boolean flag non-zero means true.
	 *
	 */	
	int getAutoKerning(void);
	
#endif /* ENABLE_AUTO_KERNING */
	
	inline int16 getFontType(int index)
	{
		CLIENT_ASSERT(index < LLM_MAX_NUM_FONTS);
		return this->llmFontArray[index].fontType;
	} /* end method getFontType */

#ifdef ENABLE_LOWLEVEL_ACCESS
	/**
	 * Returns the scaler of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return T2K scaler object of the font.
	 */
	inline T2K *getFontInstScaler(int index)
	{
		CLIENT_ASSERT(index < LLM_MAX_NUM_FONTS);
		return this->llmFontArray[index].scaler;
	} /* end method getFontInstScaler */

	/**
	 * Returns the sfntClass of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return sfntClass object of the font.
	 */	
	inline sfntClass * getFontInstSfntClass(int index)
	{
		CLIENT_ASSERT(index < LLM_MAX_NUM_FONTS);
		return this->llmFontArray[index].font;		
	}/* end method getFontInstSfntClass */
	
	/**
	 * Returns the data buffer of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return Data buffer of the font.
	 */	
	inline uint8 * getFontInstBuffer(int index)
	{
		CLIENT_ASSERT(index < LLM_MAX_NUM_FONTS);
		return this->llmFontArray[index].fontBuffer;		
	}/* end method getFontInstBuffer */

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	/**
	 * Returns the alternate data buffer of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return Alternate data buffer of the font.
	 */	
	inline uint8* getFontInstAltBuffer(int index)
	{
		CLIENT_ASSERT(index < LLM_MAX_NUM_FONTS);
		return this->llmFontArray[index].altFontBuffer;		
	}/* end methid getFontInstAltBuffer */
#endif /* ENABLE_ALTERNATE_FONT_STREAM */
#endif /* ENABLE_LOWLEVEL_ACCESS */	


#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	/**
	 * Method to set the Unicode Image mapping Strcuture which will be used to change the Unicode with Images or any other object.
	 * 
	 * @param llmUnicodeImage - Array of LLMUnicodeImage strcuture.
	 * @param imageIndex	  - image index used by user, which will be return at the time of custun callback.
	 *
	 */
	void setUnicodeToImageMapping(LLMUnicodeImage * llmUnicodeImage,int imageIndex);
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */

#ifdef ENABLE_CUSTOMRUN
	/**
	 * Registers the callback for the custom run mechanism.
	 *
	 * @param method - The LLMCustomDrawCallback which is called back.
	 *
	 * @param args - any arguments or handle what the caller expects when the callback is called.
	 *
	 */
	inline void registerCustomDrawCallback(LLMCustomDrawCallback method,void * args)
	{
		this->customDrawMethod = method;
		this->imgArgs = args;
	}/* end method registerCustomDrawCallback */
#endif /* ENABLE_CUSTOMRUN */
	
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	/**
	 * Sets the dynamic Bidi Control.
	 *
	 * @param bCtrl - The LLMBidiControl argument to set the directionality of the text.
	 */
	void setBidiControl(LLMBidiControl bCtrl);
	
	/**
	 * Returns the current dynamic directionality control state.
	 *
	 * @return current directionality state.
	 */
	LLMBidiControl getBidiControl();
#endif /* ENABLE_DYNAMIC_BIDI_CONTROL */
	
#ifdef ENABLE_FRACTIONAL_SIZE
	/**
	 * Sets the fractional size mode ON/OFF. Hinting mode is suggested to be changed to LLMYAlignGridFit.
	 *
	 * @param mode - Flag for the fractional size mode.
	 */
	void setFracSizeMode(int mode);
	
	/**
	 * Returns the fractional size mode.
	 *
	 * @returns the current fractional size mode.
	 */
	int getFracSizeMode();
#endif /* ENABLE_FRACTIONAL_SIZE */
	
#ifdef ENABLE_MARKCLASS_CHECK
	
	/**
	 * Sets the mark class check. Enables the Marl class checks for some fonts with non-standard advance width for mark glyphs. Font needs to have OTF tables to
	 * support this feature. Right now its only applicable for RtoL glyphs.
	 *
	 * @param mode - Flag for the mark class check.
	 */
	void setMarkClassCheck(int mode);
	
	/**
	 * Returns the mark class check mode.
	 *
	 * @returns the current mark class check mode.
	 */
	int getMarkClassCheck();
#endif /* ENABLE_MARKCLASS_CHECK */

private:
	/* Some friend classes and methods needed so as to increase the performance */
	/* Friends classes */
	friend class LLMCallback;
	friend class GlyphIter;
	friend class GlyphObj;
	friend class LLMRunIter;
    /* Friend methods */
	friend int LLM_GetContourCoords(void *, LLMGid, uint16, uint16 *, uint16 *);
	friend void LLM_TransformXFunits( void *, int16, F16Dot16 *, F16Dot16 *);
	friend T2K * LLM_GetUpdatedScaler(void * manager);
	friend ReposData *	LLM_NewReposData(void * manager);
	friend void LLM_DeleteReposData(void * manager, ReposData ** reposData);
#ifdef ENABLE_LLM_EXTENSION
	friend class LLMFontIter;
#endif /* ENABLE_LLM_EXTENSION */

}; /* end class LLManager */

#endif /* ENABLE_LLE */

#endif /* __LLMANAGER_HEADER__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/LLManager.h,v 1.131 2009/02/26 09:01:34 ljoshi Exp $
 *
 *    $Log: LLManager.h,v $
 *    Revision 1.131  2009/02/26 09:01:34  ljoshi
 *    Compiler error and waring fix reported by OEM.
 *
 *    Revision 1.130  2009/02/20 06:48:46  ljoshi
 *    Support for ENABLE_MARKCLASS_CHECK
 *
 *    Revision 1.129  2009/02/10 12:42:29  ljoshi
 *    Adding support for string height and ascent.
 *
 *    Revision 1.128  2009/02/05 13:17:53  ljoshi
 *    Adding fixes for metter measureString metrics.
 *
 *    Revision 1.127  2008/12/24 11:24:30  himanshu
 *    Bug fixing.
 *
 *    Revision 1.126  2008/12/12 04:53:57  himanshu
 *    New runBreak with respect to blevel and mantis fixes.
 *
 *    Revision 1.125  2008/11/23 14:15:05  ljoshi
 *    Fixes for frac pen.
 *
 *    Revision 1.124  2008/11/18 10:12:20  ljoshi
 *    Fixing issue for -ve skew mode.
 *
 *    Revision 1.123  2008/11/13 09:07:13  himanshu
 *    Removing the extra macro (termination_by_height).
 *
 *    Revision 1.122  2008/11/12 12:02:16  himanshu
 *    new feature, termination by height and bug fixing.
 *
 *    Revision 1.121  2008/11/12 08:53:56  ljoshi
 *    Warning fix and changes for fractional font size.
 *
 *    Revision 1.120  2008/11/10 14:26:35  ljoshi
 *    Adding Fractional Size support
 *
 *    Revision 1.119  2008/11/03 11:19:33  ljoshi
 *    making return type uint32 for future cases.
 *
 *    Revision 1.118  2008/10/27 07:50:49  ljoshi
 *    Adding new manifest ENABLE_CACHE
 *
 *    Revision 1.117  2008/10/24 05:42:53  ljoshi
 *    Correcting the setBoldPercentage
 *
 *    Revision 1.116  2008/10/21 10:27:09  ljoshi
 *    Support for -ve skew factor and interchar space at milli level.
 *
 *    Revision 1.115  2008/10/01 06:06:48  ljoshi
 *    Adding code for cache resize and access to more FontFusion objects.
 *
 *    Revision 1.114  2008/09/24 05:20:29  ljoshi
 *    Adding support for runtime bidi control.
 *
 *    Revision 1.113  2008/09/17 07:08:24  ljoshi
 *    Making aw generic for accurate cases.
 *
 *    Revision 1.112  2008/09/08 09:08:37  himanshu
 *    Bug Fixing.
 *
 *    Revision 1.111  2008/08/25 12:23:30  himanshu
 *    Arabic code update.
 *
 *    Revision 1.110  2008/08/12 10:10:46  ljoshi
 *    Putting dynamic related methods under macro.
 *
 *    Revision 1.109  2008/08/12 07:16:54  himanshu
 *    Adding dynamic behaviour for R to L languages.
 *
 *    Revision 1.108  2008/07/08 04:03:05  ljoshi
 *    Adding macros for Library functions.
 *
 *    Revision 1.107  2008/07/03 09:03:13  himanshu
 *    Adding support for Unicode Image Mapping and Floating Objects.
 *
 *    Revision 1.106  2008/07/03 03:55:48  ljoshi
 *    Adding support for user defined line color support under macro ENABLE_LINE_COLOR.
 *
 *    Revision 1.105  2008/06/20 08:33:40  ljoshi
 *    Adding auto kerning.
 *
 *    Revision 1.104  2008/06/17 09:56:18  himanshu
 *    Adding code for the Right Alignment and Justification regarding Adobe Bug.
 *
 *    Revision 1.103  2008/03/05 10:22:27  ljoshi
 *    Adding LLMEnv member.
 *
 *    Revision 1.102  2008/03/04 15:47:41  ljoshi
 *    Adding 32bit Unicode Support
 *
 *    Revision 1.101  2008/03/04 09:20:02  ljoshi
 *    No need for checkForUnicodeNameString, FontFusion handles it now.
 *
 *    Revision 1.100  2008/02/27 15:37:28  jaydeep
 *    Added MultiGlyph view and some more enhancements to Glyph Tool.
 *
 *    Revision 1.99  2008/02/21 07:07:34  ljoshi
 *    Adding extra sniffing for languages that need Unicode Stream for NameStrings.
 *
 *    Revision 1.98  2008/02/13 10:47:44  ljoshi
 *    Adding APIs for low level Scaler access under manifest ENABLE_LOWLEVEL_ACCESS
 *
 *    Revision 1.97  2008/02/07 08:33:37  ljoshi
 *    Having OTF manual application helpers under manifest ENABLE_MANUAL_OTF
 *
 *    Revision 1.96  2008/02/06 05:45:34  himanshu
 *    Space Wrap support.
 *
 *    Revision 1.95  2008/01/24 14:37:28  ljoshi
 *    Himanshu: Adding support for line termination and termination style.
 *
 *    Revision 1.94  2008/01/22 14:50:30  ljoshi
 *    Adding support for Alpha in SubPixel Mode.
 *
 *    Revision 1.93  2008/01/11 07:23:31  ljoshi
 *    Adding support for setting encoding for Type1 fonts.
 *
 *    Revision 1.92  2008/01/07 11:15:52  ljoshi
 *    Fixing the correct shift for yDescender
 *
 *    Revision 1.91  2008/01/04 07:11:34  ljoshi
 *    Adding APIs to access the status of SBITs in a font.
 *
 *    Revision 1.90  2007/12/21 08:17:27  himanshu
 *    Bug Fixing for underLine issue.
 *
 *    Revision 1.89  2007/11/28 14:37:07  ljoshi
 *    Ritesh:Changes done for enabling dynamic color support in iterator mode.Moved the glypiter and glyphobj codes under the macro ENABLE_GLYPH_ITERATOR and ENABLE_GLYPH_OBJ respectively.
 *
 *    Revision 1.88  2007/11/20 08:51:48  ljoshi
 *    Changing setLogicalWidth to have a limit on maximum horizontal width.
 *
 *    Revision 1.87  2007/11/12 04:47:57  himanshu
 *    Making changes to Pano files according to the new Include system in FF.
 *
 *    Revision 1.86  2007/11/01 07:21:00  ljoshi
 *    Ritesh:Made setEmbeddedFontFamilyAndStyle as private api intead of public api.
 *
 *    Revision 1.85  2007/10/19 14:00:55  ljoshi
 *    Ritesh:Changed done for style based selection of fonts under the macro ENABLE_LLM_EXTENSION.
 *
 *    Revision 1.84  2007/10/15 05:41:44  ljoshi
 *    Adding support for GASP
 *
 *    Revision 1.83  2007/10/13 04:58:34  ljoshi
 *    Adding support for GASP
 *
 *    Revision 1.82  2007/10/11 08:41:19  himanshu
 *    Adding support for anchor run, code under ENABLE_ANCHOR_RUN macro.
 *
 *    Revision 1.81  2007/09/26 13:09:57  himanshu
 *    Comments correction.
 *
 *    Revision 1.80  2007/09/25 10:53:00  himanshu
 *    Support for the Unicode Range Based font toggling.
 *
 *    Revision 1.79  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.78  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.77  2007/09/10 10:22:48  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.76  2007/08/29 10:01:25  ljoshi
 *    Support and fixes for tabstops
 *
 *    Revision 1.75  2007/08/27 11:02:50  ljoshi
 *    Added support for Tabstop
 *
 *    Revision 1.74  2007/08/25 20:12:27  ljoshi
 *    Adding support for TABs
 *
 *    Revision 1.73  2007/08/21 15:24:42  ljoshi
 *    Support for -ve interCharSpacing.
 *
 *    Revision 1.72  2007/08/17 05:13:29  ljoshi
 *    Adding support for alternate file for Type1 Fonts.
 *
 *    Revision 1.71  2007/08/09 14:24:51  ljoshi
 *    Garima: Correcting/Adding the comments.
 *
 *    Revision 1.70  2007/08/07 07:36:11  ljoshi
 *    Updating the macros for all projects.
 *
 *    Revision 1.69  2007/07/27 14:23:23  himanshu
 *    support for deltaY.
 *
 *    Revision 1.68  2007/07/19 09:50:45  ljoshi
 *    Fixing the code when extra line styles is off. Optimising the code length.
 *
 *    Revision 1.67  2007/07/19 07:18:17  ljoshi
 *    Extending support for dotted line in dynamic colors
 *
 *    Revision 1.66  2007/07/19 04:36:00  ljoshi
 *    Lokesh/Himanshu: Adding support for dotted line
 *
 *    Revision 1.65  2007/07/18 10:03:52  ljoshi
 *    Adding support for run specific interchar space and correcting render syllable api.
 *
 *    Revision 1.64  2007/07/06 06:08:46  ljoshi
 *    Adding the support for character encoding table enumeration.
 *
 *    Revision 1.63  2007/07/04 06:52:49  ljoshi
 *    Adding the support for first line indent.
 *
 *    Revision 1.62  2007/06/29 10:09:40  ljoshi
 *    Addng argument reorder to alignLayout and making addString to accept uint8*
 *
 *    Revision 1.61  2007/06/19 13:35:48  jaydeep
 *    Jaydeep : added support for line style, bold percentage and skew factor.
 *
 *    Revision 1.60  2007/06/18 12:37:30  ljoshi
 *    Seprating color code in LLMColor.cpp
 *
 *    Revision 1.59  2007/06/18 06:56:22  ljoshi
 *    Fixing compilation errors with different macro conbinations.
 *
 *    Revision 1.58  2007/06/17 17:51:37  himanshu
 *    Adding support for deleteString
 *
 *    Revision 1.57  2007/06/15 10:50:25  ljoshi
 *    Adding support for multiple LLManager light instances
 *
 *    Revision 1.56  2007/06/15 08:21:44  ljoshi
 *    Adding support for dynamic ARGB
 *
 *    Revision 1.55  2007/06/14 07:10:56  ljoshi
 *    Adding support for page color.
 *
 *    Revision 1.54  2007/06/13 07:18:40  himanshu
 *    Adding support fro string insertion.
 *
 *    Revision 1.53  2007/06/12 07:12:44  ljoshi
 *    Adding support for paragraph specifi indentation support.
 *
 *    Revision 1.52  2007/06/12 04:47:51  ljoshi
 *    Adding support for paragraph specific properties as indents, line gaps, alignment.
 *
 *    Revision 1.51  2007/06/06 09:50:24  himanshu
 *    Shifting breakRec to private.
 *
 *    Revision 1.50  2007/06/06 07:18:51  ljoshi
 *    Introducingthe sensing for select font.
 *
 *    Revision 1.49  2007/06/06 05:07:20  ljoshi
 *    Adding comments for the newly added methods.
 *
 *    Revision 1.48  2007/06/05 07:29:48  ljoshi
 *    Adding support for paragraph specific propeties, api for getting glyph's outlines.
 *
 *    Revision 1.47  2007/06/04 15:35:52  himanshu
 *    Lokesh: New line error fix.
 *
 *    Revision 1.46  2007/06/04 15:21:41  himanshu
 *    Himanshu/Lokesh: added breakRec method for inserting paragraphs through RunIter.
 *
 *    Revision 1.45  2007/04/25 09:35:38  himanshu
 *    Himanshu : added new macro ENABLE_EXACT_RUN_METRICS_FOR_BACKCOLOR which helps to clearArea with respect to line ascent.
 *
 *    Revision 1.44  2007/04/23 05:55:07  himanshu
 *    Himanshu:- Implementation for break run.
 *
 *    Revision 1.43  2007/04/20 05:52:01  ljoshi
 *    Correction for font type.
 *
 *    Revision 1.42  2007/04/18 12:41:47  ljoshi
 *    Comments fixed.
 *
 *    Revision 1.41  2007/04/18 05:19:06  ljoshi
 *    Comments fix for enumarateFont
 *
 *    Revision 1.40  2007/04/17 14:48:20  ljoshi
 *    Implementation for recordGap under ENABLE_LINEGAP macro.
 *
 *    Revision 1.39  2007/04/17 10:02:32  ljoshi
 *    Optimizing the code for lineGap, putting the APIs under Macro.
 *
 *    Revision 1.38  2007/04/14 18:26:48  ljoshi
 *    Fix for the advanced extenders.
 *
 *    Revision 1.37  2007/04/14 04:25:07  ljoshi
 *    Error Fix
 *
 *    Revision 1.36  2007/04/13 14:25:51  ljoshi
 *    Fixing Delete related errors and deleteListNode merges too if called at uEnd.
 *
 *    Revision 1.35  2007/04/09 05:40:46  ljoshi
 *    Added ENABLE_LLMANAGAER_NEWDELETE to support the platforms where new/delete has a problem.
 *
 *    Revision 1.34  2007/04/04 10:12:53  ljoshi
 *    Added support for Mac DFONT format under ENABLE_MAC_RFORK macro plus fixed the cases where the name returned is of zero length.
 *
 *    Revision 1.33  2007/03/28 15:14:19  ljoshi
 *    Adding support for UTF8 encoder for output and other bug fixes.
 *
 *    Revision 1.32  2007/03/26 12:40:54  ljoshi
 *    Support for Alpha Channel
 *
 *    Revision 1.31  2007/03/08 10:39:00  himanshu
 *    Adding support for multiple fonts as in TTC/PFR
 *
 *    Revision 1.30  2007/02/27 12:54:13  ljoshi
 *    Changes for Manual Positioning for Thai and Hebrew.
 *
 *    Revision 1.29  2007/02/23 12:11:30  ljoshi
 *    Adding the support for language selection.
 *
 *    Revision 1.28  2007/02/22 13:04:27  himanshu
 *    Changes for the dynamic color support.
 *
 *    Revision 1.27  2007/02/22 10:28:01  ljoshi
 *    Language also a property of the run.
 *
 *    Revision 1.26  2007/02/19 04:47:42  himanshu
 *    Himanshu: Adding support for Mono and Gray dynamic color.
 *
 *    Revision 1.25  2007/02/13 06:41:31  ljoshi
 *    Initial CVS Version
 *
 *
******************************************************************************/
