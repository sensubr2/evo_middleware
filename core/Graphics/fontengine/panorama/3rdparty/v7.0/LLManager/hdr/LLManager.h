/*
 * LLManager.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLManager.h,v 1.188 2012/03/01 11:24:14 himanshu Exp $
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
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
#include "LLConfig.h"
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

#include LLM_WIDGET_HEADER

#ifndef ENABLE_TINY_PROFILE
/**** Function used to register with PANORAMA_Reg_Emphasis  ***/
void unicodeCallback(LLManager * llManager, uint32 offset, void * args);
#endif

#if defined(ENABLE_BOLD_OUTLINEFILTER) || defined(ENABLE_ALGORITHMIC_STYLE)
#include FF_SHAPET_HEADER
#endif /* ENABLE_BOLD_OUTLINEFILTER || ENABLE_ALGORITHMIC_STYLE */

#ifdef ENABLE_NATIVE_OTF
#include LLM_NATIVE_OTF_HEADER
#endif /* ENABLE_NATIVE_OTF */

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


#ifdef ENABLE_UNICODE_IMAGE_MAPPING
/**
 * change this to increase the number of possible Unicode to image mappings.
 */
#define MAX_UNICODE_IMAGE_MAPPING	5 /* number of possible different image that can be set by user. */
#define MAX_UNICODE_MAPPING			3 /* number of Unicode that can be used to map to single image. */
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */

#ifndef ENABLE_TINY_PROFILE
/**
 * This enum is used to get the state value of the variables modified from the last
 * layoutString call. These enums are handy if one wants to render a large string
 * @see LLManager::getLastStateValue
 */
typedef enum
{
	/**
	 * To get the number of Unicode/characters rendered in last layoutString call.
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

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	/**
	 * Actual Width of the Paragraph (RSB)
	 */
	int16 minX;

	/**
	 * Actual Width of the Paragraph (RSB)
	 */
	int16 maxX;
#endif /* ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES */

	/**
	 * Unicode Index of the first Unicode of paragraph
	 */
	uint32 indexOfFirstUnicode;

} LLMParaAttributes;
#endif /* ENABLE_TINY_PROFILE */

/**
 * Internal for LLManager.
 */
#ifdef ENABLE_NEW_RUN_CALLBACK
typedef void (* LLMUnicodeCallback)(LLManager *, uint32 uniIndex, void * handle);
#endif /* ENABLE_NEW_RUN_CALLBACK */

#ifdef ENABLE_CUSTOMRUN
	/*
	 * 0 - None of the feature is supported.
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

#ifdef ENABLE_OTF_PREPROCESSING
#define tag_OTFP				0x4F544650		/* OTFP */
#endif /* ENABLE_OTF_PREPROCESSING */
/**
* The Primary class for client's interaction with the Font Fusion and
 * LLE services.
 */
class LLManager
{

public:

	/* Enums */
#ifndef ENABLE_TINY_PROFILE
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
	 * The Point struct which is needed for screen related coordinates.
	 */
	typedef struct
	{
		uint16 x;
		uint16 y;

	}Point;
#endif /* ENABLE_TINY_PROFILE */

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
#ifndef ENABLE_TINY_PROFILE
		uint16			sizeRatio;
#endif /* ENABLE_TINY_PROFILE */
		uint8			isOTF;
#ifdef ENABLE_LLM_EXTENSION
		uint16  similarFontIds[LLM_MAX_FONT_FOR_FAMILY]; /* 0 -> regular, 1 -> bold, 2 -> italic, 3 -> bold italic */
		uint16 *fontFamilyName;
#endif /* ENABLE_LLM_EXTENSION */

#ifdef ENABLE_OTF_PREPROCESSING
		LLMCoverageRange * covRange;
		uint8 covRangeSetFlag;
#endif /* ENABLE_OTF_PREPROCESSING */
		
#ifdef ENABLE_DIRECT_METRICS
		LLMFontGlyphMetrics * fontGlyphMetrics;
		int fontGlyphMetricsLength;
#endif /* ENABLE_DIRECT_METRICS */

#ifdef ENABLE_SMARTSCALE
		uint8 isSmartScaleValid;
#endif /* ENABLE_SMARTSCALE */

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

#ifdef ENABLE_DELTA_LAYOUT	
	typedef uint8 (LLManager:: *AdjustUlistMethodPtr)(UniListNode *);
#endif /* ENABLE_DELTA_LAYOUT */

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

	LLM_MULTI_INST_VAR LLMFont * llmFontArray;
	LLM_MULTI_INST_VAR uint16 maxFontNum;

#ifdef ENABLE_MULTIPLE_INSTANCE
	static int numRef;
#endif /* ENABLE_MULTIPLE_INSTANCE */

	/* We use this for local reference across the manager */
	LLMFont fontInst;
	uint16 curFontID;

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	uint16 scriptToFontMap[LLM_MAX_OTF_SCRIPT_ID];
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

#ifndef ENABLE_TINY_PROFILE
	/* This is for the fontInfoString where the inbuilt font name in the file
	 * is in char format. LLManager will provide the single string interface for
	 * the font name and that is the Unicode interface. In case the font name is
	 * stored in char format then they are just typecasted to unsigned short. Its
	 * somewhat the double memory allocation, probably in future core FF can support
	 * this feature. If the font name is stored in Unicode format then that string from
	 * scaler is only returned */
	uint16 * fontInfoString;
#endif /* ENABLE_TINY_PROFILE */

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

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	LLMGPOSStruct * gposStruct;
	uint16 numRuns;
	uint16 currRunIndex;
	uint16 currGPOSGidInd;
	uint16 prevGPOSGidInd;
#endif /* ENABLE_DIRECT_GPOS_ACCESS */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * The three callbacks that LLManager needs to register/unregister
	 * the user-defined callbacks.
	 */
	LLMCallback * callbacks[3];
#endif /* ENABLE_TINY_PROFILE */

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
#ifdef ENABLE_LLM_MEMORY_VALIDATION
	uint32 totalRAM;
#endif /* ENABLE_LLM_MEMORY_VALIDATION */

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
	LLM_MULTI_INST_VAR uint32 cacheSize;
#endif /* ENABLE_CACHE_RESIZE */
	uint8 cacheFilter;
#endif /* ENABLE_CACHE */
	
#ifndef ENABLE_TINY_PROFILE
	int8 skewFactor ;
	int8 userSkewFactor;
	uint8 boldPercent;
#ifdef ENABLE_COLORBORDERS
	uint8 borderWidth;
#endif /* ENABLE_COLORBORDERS */
#ifdef ENABLE_OUTLINEFILTER
	uint8 outlineWidth;
#endif /* ENABLE_OUTLINEFILTER  */
#ifdef ENABLE_LINES_STYLES
	uint8 lineStyleFlag;
#endif /* ENABLE_LINES_STYLES */
#endif /* ENABLE_TINY_PROFILE */

	uint32 bufferWidth;
	uint32 bufferHeight;
	uint32 bufferRowBytes;
	uint32 logicalWidth;

	/* Other needed internal variables/objects */
	/* Common error code variable */
	int    errCode;

	/* Font Attributes */
#ifndef ENABLE_TINY_PROFILE
	uint32 fontStyle;
#endif /* ENABLE_TINY_PROFILE */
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
	//F16Dot16 lenX;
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

#ifdef ENABLE_T2K_TV_EFFECTS
	/* Variable to store shadow colors */
	uint8 shadowR;
	uint8 shadowG;
	uint8 shadowB;

	/* Shadow Width */
	uint8 shadowWidth;
#endif /* ENABLE_T2K_TV_EFFECTS */

	/* Okay we do this to have the depth dependent color value for our own calculations */
	LLM_MEM_BUF_TYPE foreColor;
	LLM_MEM_BUF_TYPE backColor;
#endif /* LLM_NO_COLOR_LCD_FILTERS */

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_OTF_JSTF
	/* Flag for the OTF Justification. If ON then OTF justification is done
	 * before the algorithmic justification, provided the JSTF table and the
	 * data for the current language and the script is there. */
	uint32 isOTFJstfEnabled:1;
#endif /* ENABLE_OTF_JSTF */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Flag for the wrapping
	 */
	uint32 textWrapping:1;
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_LINE_CAPACITY_INCREASE
	uint32 ensureNumLines:1;
#endif /* ENABLE_LINE_CAPACITY_INCREASE */

#ifdef ENABLE_SBIT
	/**
	 * Flag for enabling embedded bitmaps. By default its On.
	 */
	uint32 enableSbits:1;
#endif /* ENABLE_SBIT */

	/* Enum ranges from 0 to 3. So reserving 2 bits for the format. By default the
	 * input format is Unicode */
	uint32 inputFormat:2;

#ifndef LLM_COLOR_FORMAT_MONO
	/* The alias mode: enum ranges 0 - 2 */
	uint32 aliasMode:2;
#endif /* LLM_COLOR_FORMAT_MONO */

#ifndef ENABLE_TINY_PROFILE
	/*The LCD orientation, only applicable when any of the two LCD macros are set */
	uint32 lcdOrientation:3;

	uint32 isLastParaDone:1;
#endif /* ENABLE_TINY_PROFILE */
	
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
	 * basically used by the in-house tools. OEMs should use ENABLE_GASP_SUPPORT which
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

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Left and right indentation.
	 */
	uint16 leftIndent;  /* or the top one             */
	uint16 rightIndent; /* or the bottom one         */
#endif /* ENABLE_TINY_PROFILE */
    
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

#ifdef ENABLE_CHAR_TRANSFORMATION
	/* Rotation or flipping matrix */
	T2K_TRANS_MATRIX glyphTransMat;

	/*
	 * 0 - none
	 * 0x01 - rotation
	 * 0x02 - xAxis flip
	 * 0x03 - yAxis flip
	 */
    uint8 glyphTransMatType;
	uint8 widthTransRatio;
#endif /* ENABLE_CHAR_TRANSFORMATION */

	/* The Placeholder */
	PlaceHolder placeHolder;

#ifndef ENABLE_TINY_PROFILE
	/**
	 * The filter param struct, used for all filters. Basically we regulate the
	 * callback through the flags in it
	 */
	FilterParam filterParam;
#endif /* ENABLE_TINY_PROFILE */
#if defined(ENABLE_BOLD_OUTLINEFILTER) || defined(ENABLE_ALGORITHMIC_STYLE)
    T2K_AlgStyleDescriptor  algStyle;
#endif /* ENABLE_BOLD_OUTLINEFILTER || ENABLE_ALGORITHMIC_STYLE */

	LLMRect updateRect;
#ifndef ENABLE_TINY_PROFILE
	uint16 lastLineY;
#endif /* ENABLE_TINY_PROFILE */

	const uint8 * uniData;

	/* internal drivers for different input streams */
	static const LayoutMethodPtr layoutMethodArray[];

#ifdef ENABLE_DELTA_LAYOUT
	static const AdjustUlistMethodPtr adjustUlistArray[];
#endif /* ENABLE_DELTA_LAYOUT */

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
	/* Variable to store the line number for termination style */
	uint16 llmTerminationCount;
	uint16 terminationUnicode;
	uint16 terminationUniCount;
	uint32 llmTerminationHeight;
	ExtenderValue terminationUni;

#ifndef ENABLE_TINY_PROFILE
	LLMUnicode * terminationArray;
#endif /* ENABLE_TINY_PROFILE */

	uint16   terminationRenderLength;

	/* This can have following values
	 * 0x00 - Default Value
	 * 0x01 - Termination is applied
	 * 0x02 - Apply termination to previous record
	 */
	uint8 terminationRecordFlag;
#endif /* ENABLE_LLM_TERMINATION_STYLE */
	
#ifdef ENABLE_LINE_COLOR
	LLM_MEM_BUF_TYPE lineColorArray[3];
#endif /* ENABLE_LINE_COLOR */
	
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	LLMUnicodeImage * llmUnicodeImage;
	uint16 unicodeImageIndex;
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */
	
#ifdef ENABLE_CUSTOMRUN
	LLMCustomDrawCallback customDrawMethod;
	void * imgArgs;
#endif /* ENABLE_CUSTOMRUN */
	
	/* Env status for LLManager */
	LLMEnv llmEnv;
	
#ifdef ENABLE_AVOID_RECTS
	LLMAvoidRect * avHead;
	LLMAvoidRect * avTail;
	LLMMemMan * avoidRectMemMan;
	uint16 avoidRectCount;
	uint16 yMinHeightRect;
	int yMinAvRect;
	LLMAvoidRectHandle * rectPtrArray;
	LLMLineExtender avExtender;
#endif /* ENABLE_AVOID_RECTS*/

#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	uint8 bidirControl;
#endif /* ENABLE_DYNAMIC_BIDI_CONTROL */

#ifdef ENABLE_LLM_WIDGET_SUPPORT
	LLMWidgetStruct * widgetHead;
	LLMWidgetStruct * widgetTail;
	
	LLMMemMan * widgetMemMan;
	tsiMemObject * widgetMem;
#endif /* ENABLE_LLM_WIDGET_SUPPORT */

    
#ifndef ENABLE_TINY_PROFILE
	/* Added Variables to store total gNode,uNode and line count
	 * penX and penY after the layout call. Used to return last status.
	 */
	uint16 numLineCount;
	uint16 numUnicodeCount;
	uint16 numGlyphCount;
	uint32 lastPenX;
	uint32 lastPenY;
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_DELTA_LAYOUT
	const uint8 *pRemainingString;
	uint8 isStringEnd;
	uint8 isDeltaLayout;
	uint8 checkSyllableEnd;
#endif /* ENABLE_DELTA_LAYOUT */


#ifdef ENABLE_RUN_LEVEL_OTF
	/* This structure keeps all the OTF lists and Memory Managers for the Run Level OTF feature */
	RunLevelOTF rLevelOTF;
#endif /* ENABLE_RUN_LEVEL_OTF */

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
	uint8 alphaFactor;
#endif /* #if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA) */

#ifdef ENABLE_USER_FILTERS
	LLMUserFilter llmUserFilter;
#endif /* ENABLE_USER_FILTERS */

#ifndef ENABLE_TINY_PROFILE
	/* This member should be set true if the clipping of the last char in the line is intended, 
	 * else it should be set false. By default it is true (clipping allowed). */
	uint8 clipFlag;
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_RUNDATA_CACHE
	/* Head and Tail of the list of RunData. The Runs would have a pointer to one of the nodes in this list. */
	RunDataListNode * runDataHead;
	RunDataListNode * runDataTail;

	/* Memory Manager for the RunData List */
	LLMMemMan * runDataMemMan;
#endif /* ENABLE_RUNDATA_CACHE */

#ifdef ENABLE_FRACTIONAL_SIZE
	/**
	 * This member represent the total zoom factor calculated through repetetive 
	 * setZoomFactor API calls. It will be reset to default once layputString is called.
	 */
	F16Dot16 zoomFactor;
#endif /* ENABLE_FRACTIONAL_SIZE */

#ifdef ENABLE_NATIVE_OTF
	/* Tells whether any of the Panorama's OTF's lookups are marked or not.
	 * least-significant bit is for GPOS (1: Marked; 0: Not marked)
	 * Next significant bit is for GSUB  (1: Marked; 0: Not marked) */
	uint8 isNativeOTFApplied;

	/* Setting it to 1 means that the features would be marked in native OTFs, else 
	 * features would be marked in the font's otf class.
	 * By default it is 0 (font's OTFs would be used) */
	uint8 useNativeOTF;

#ifdef ENABLE_SMARTSCALE
	/* The factor by which the height of the glyph needs to be scaled down for any of the native OTF. */
	uint16 htFactor;
#endif /* ENABLE_SMARTSCALE */
#endif /* ENABLE_NATIVE_OTF */

#ifdef ENABLE_GRACEFUL_HANDLING
	int removedFontID;
#endif /* ENABLE_GRACEFUL_HANDLING */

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
	int layoutStringInternally(uint32 x, uint32 y
#ifdef ENABLE_DELTA_LAYOUT
									,uint8 deltaLayout = 0
#endif /* ENABLE_DELTA_LAYOUT */			
		);

	void reformatLtoRrun(RunListNode * llmRun, F16Dot16 *recMaxX, F16Dot16 * recMinX, uint8 needRender
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		,uint8 * fromStart = NULL, uint16 * extraWidth = NULL, RunListNode ** avRunNode = NULL, GidListNode ** avGidNode = NULL
#endif /* ENABLE_DYNAMIC_RUNCHANGE && ENABLE_AVOID_RECTS */
		);
		
#ifndef ENABLE_TINY_PROFILE
	void assignRunToNodes(RunListNode * llmRun);
#endif /* ENABLE_TINY_PROFILE */
	
#ifndef ENABLE_ALTERNATE_FONT_STREAM
	void setFont(const uint8 * byteArray, uint32 length, LLMFont * llmFont);
#else
	void setFont(const uint8 * byteArray, uint32 length, const uint8 * altByteArray, uint32 altLength, LLMFont * llmFont);
#endif /* ENABLE_ALTERNATE_FONT_STREAM */
	
	/**
	 * Final core setFont method.
	 */
	void setFont(LLMFont * llmFont);

#ifdef ENABLE_OTF_PREPROCESSING
	/* This function will create a coverage Range for llmfont and get the values for the 
	 * range from within the OTFP enabled font file 
	 */
	void createCovRange(LLMFont *llmfont);
	
	/* This function will free the memory allocate to coverage Range. Make sure that 
	 * the covRange passed must have memory allocated internally through createCovRange(LLMfont *)
	 */
	void freeCovRange(LLMCoverageRange *covRange);

#endif /* ENABLE_OTF_PREPROCESSING */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * This method scans the Unicode string and gets and makes the data structure for
	 * each line. Here, line means the physically separated lines by the user.
	 */
	void calculateNumLines(const uint16 * string);
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_CACHE
	/**
	 * Internal method to make the cache key based on the current font size/font
	 * and the style.
	 */
	/* In the case of Pano's OTFs enabled, the cacheKey comprises of:
	 * Font ID, Size, Style and Height Factor. */
	void makeCacheKey(uint16 htFac = 0);
#endif /* ENABLE_CACHE */
	
	/**
	 * Method converts the Unicode array to the font dependent GlyphID array
	 */
	uint16 convertCharArrToGlyphIDArr(RunListNode * runNode INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv) INCLUDE_EXC_OTF(uint8 gidCall = 0));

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
	void applyOTF(int scriptID, int langID, uint8 appyShaping, RunListNode* runNode = NULL);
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
	void formatLineForBidi(LineRecListNode *recNode, LineListNode * lStart, LineListNode * lEnd,uint8 flag = 0, uint8 needRender = 0);
	void unreverseLineForBidi(LineRecListNode *recNode, LineListNode * lStart, LineListNode * lEnd);
	/*void CHECK_RECORD_L2R(LineRecListNode *__recNode,uint8 * isLtoR);*/
	/*void REFORMAT_PARA_BIDI(LineRecListNode *__recNode);*/
	void assignNodeToRunByLevel(LineListNode * lNode);
#endif /* ENABLE_BIDIR */

	void copyRun ( RunListNode * run1, RunListNode * run2
#ifdef ENABLE_RUNDATA_CACHE
		, uint8 incNumRuns = 1
#endif /* ENABLE_RUNDATA_CACHE */
		);

	/**
	 * Sets the values of the filter parameters at startup.
	 */
	void setFilterParamValues();

#ifdef ENABLE_LLE_UTF8_STRING
	/**
	 * Decodes the UTF8 format to Unicode.
	 */
	int UTF8ToUnicode( const uint8* encString, int32 maxLength,UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL);
#endif /* ENABLE_LLE_UTF8_STRING */
    
#ifdef ENABLE_LLE_UTF16_STRING
	/**
	 * Decodes the UTF16 format to Unicode.
	 */
	int UTF16ToUnicode( const uint8* encString, int32 maxLength ,UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL);
#endif /* ENABLE_LLE_UTF8_STRING */

#ifndef ENABLE_TINY_PROFILE
	void updateLastLineY()
	{
		this->lastLineY = (uint16)(this->rTail->data.lEnd->data.baseY + this->maxDescent);
	}/* end method updateLastLineY */
#endif /* ENABLE_TINY_PROFILE */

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

#ifndef ENABLE_TINY_PROFILE
	void setPropsAndRenderRun (RunListNode * runNode);

	/**
	 * Processes the line with underline and strikethrough effects.
	 */
	void postProcessRun(RunListNode *runNode);
#endif /* ENABLE_TINY_PROFILE */

	uint16 getComplexScriptType (LLMUnicode unicode, uint16 prevValue);

	/**
	 * Sets the transformation matrix.
	 *
	 * @param None
	 * @returns None
	 * @comment Sets the transformation matrix. This is internal
	 *  to the engine.
	 */
	void setTransformation();

	/**
	 * This method calculates the line height, basically the metric to
	 * divide the area into lines.
	 */
	void getLineHeight(void);

	/**
	 * This method aligns the line according to the current alignment.
	 * Basically just changes the startX except in Justification where
	 * the whole cycle begins again.
	 *
	 * @param line - The LayoutLine object.
	 * @param penX - The last writing position.
	 */
	void alignLineLayout(LineListNode * lineNode, LineRecListNode * recNode
#ifndef ENABLE_TINY_PROFILE
						, F16Dot16 penX, int reorder = 0
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
						,LLMAvoidRect * avRect = NULL, uint8 lineHasAvRect = 0
#endif /* ENABLE_DYNAMIC_RUNCHANGE && ENABLE_AVOID_RECTS */
#endif /* ENABLE_TINY_PROFILE */
						);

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

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Deletes all the structs related to callback.
	 */
	void DeleteCallbacks();
#endif /* ENABLE_TINY_PROFILE */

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

#ifndef ENABLE_TINY_PROFILE
	void getTotalRuns(uint16 offset, int length, uint16 * outMap);
#endif /* ENABLE_TINY_PROFILE */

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
					,RunData            * currRunData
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
#ifdef ENABLE_INTERCHAR_SPACING
						  InterCharSpaceType charSpace,
#endif /* ENABLE_INTERCHAR_SPACING */
						  int16				 deltaY,
#endif /* ENABLE_EXTRA_RUN_PROPS */
						  RunListNode     ** tRunNode);


	void reIndexUniNodes(  LineRecListNode * recNode, RunListNode * sRunNode, RunListNode * eRunNode);
	void reIndexRecLines (LineRecListNode * recNode);
	void reLocateLineNodes(LineListNode * lStart, LineListNode * lEnd);
	void reShapeWord(UniListNode * fNode, UniListNode * lNode, RunListNode * runNode);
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

#ifdef ENABLE_LLE_RUNITER
	uint32 searchRun( LineListNode *lineNode, LineRecListNode *para, LLMRunIter **oldIter, int x ,uint8 flagBeAtStart = 0);
#endif /* ENABLE_LLE_RUNITER */

	/* Various drivers for input formats */
#ifdef ENABLE_LLE_UNICODE_STRING
	int layoutStringUnicode(uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);
#endif /* ENABLE_LLE_UNICODE_STRING */

#ifdef ENABLE_LLE_ASCII_STRING
	int layoutStringASCII(uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);
#endif /* ENABLE_LLE_ASCII_STRING */

#ifdef ENABLE_LLE_UTF8_STRING
	int layoutStringUTF8 (uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);
#endif /* ENABLE_LLE_UTF8_STRING */

#ifdef ENABLE_LLE_UTF16_STRING
	int layoutStringUTF16 (uint32 x, uint32 y, const uint8 * string, int length = -1,
							   UniListNode **listuHead = NULL,UniListNode **listuTail = NULL,
							   GidListNode **listgHead = NULL,GidListNode **listgTail = NULL,uint8 flag  = 0);
#endif /* ENABLE_LLE_UTF16_STRING */

#ifdef ENABLE_DELTA_LAYOUT
	/**
	 * Below are the Various methods specific to input formats, These removes unicode nodes
	 * from the unicode list.
	 * @param uniList - This is the start of uList from where we need to remove uNodes till
	 * end of list.
	 * @return - returns the total number of count we need to move back in input string to 
	 * adjust these deleted unicode nodes. This count will help to reprocess these deleted 
	 * nodes in next set of fast layout solution.
	 */
	uint8 adjustUlistUnicode(UniListNode *uList);
	uint8 adjustUlistASCII(UniListNode *uList);
	uint8 adjustUlistUTF8(UniListNode *uList);
	uint8 adjustUlistUTF16(UniListNode *uList);
#endif /* ENABLE_DELTA_LAYOUT */

#ifndef ENABLE_TINY_PROFILE
	/* Creates the internal structure with all empty state so that the additions etc are
	 * still possible in null data input */
	void createEmptyState(uint8 flag = 1);
#endif /* ENABLE_TINY_PROFILE */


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
	* Helps to search the available LLMUnicodeRange and fontID for the given Unicode.
	*
	* @param unicode - Unicode of which LLMUnicodeRange array is required.
	*
	* @return fontID for the Unicode, in which the current Unicode resides.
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
	 * It initializes the LLMFont class with font family and embedded style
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
	 * Updates the termination Unicode when change in font or style is encountered.
	 *
	 */
	void updateLLMTerminationStyle();

	/*
	 * Applies termination style to the specified Record and Line
	 * flag - This checks if Termination is applied to current Record or Previous Record.
	 */
	void applyTerminationStyle(LineRecListNode * recNode, LineListNode * lNode, uint8 flag = 0x00);

#endif /* ENABLE_LLM_TERMINATION_STYLE */

/**
	 * Deletes the rest of the nodes after the termination style in case of a call from Termination
	 * Deletes all the nodes after the first line in case of a call from Measure String.
	 * isTermination - true in case called from Termination
	 *               - false when called from Measure String.
	 */
	void deleteNodes(uint8 isTermination = 0x01);


#ifdef ENABLE_SPACE_WRAP
	void unWrapSpace(LineListNode * lineNode);
	void llmSpaceWrap(LineListNode * line, RunListNode * run,LineRecListNode * recNode
#ifdef ENABLE_AVOID_RECTS
					  ,GidListNode * gStartNode = NULL, GidListNode * gEndNode = NULL, uint16 * avSpace = NULL
#endif /* ENABLE_AVOID_RECTS */
					  );
#endif /* ENABLE_ADVANCE_SPACE_LAYOUT */
	
#ifdef ENABLE_FLOATING_OBJECT
	void insertRun(UniListNode * uNode,RunListNode * runNode,uint16 width,
		           uint16 height,uint8 fltObjType,uint8 beforeFlag,uint16 fltImgIndex
				   ,UniListNode ** tUniNode,RunListNode ** tRunNode);
#endif /* ENABLE_FLOATING_OBJECT */

	/* Internal set method to set the font size */
	void setSize();

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	uint8 searchUnicodeImageMapping(UniListNode * uNode,RunListNode ** runNode,RunListNode ** finalRun,GidListNode **cNode);
	void unWrapImage(RunListNode * currRun,RunListNode * runNode,uint8 isBefore,RunListNode ** tRunNode);
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */

#ifdef ENABLE_AVOID_RECTS
	/* Following method find the delta X by which current penX should be moved to place the the glyph which 
	 * is intersecting with Avoid Rect boundry.
	 */
	uint16 getNextPossibleX(uint32 xCo,uint32 yCo,GidListNode * gNode, LLMAvoidRect * sNode, uint32 * deltaBaseY = NULL);
	
	/* At time of createLayoutLine we do not have baseline information of a line, following method calculates approx
	 * baseline for the line which is used by the Avoid Rect to get initial avoid rect for that line.
	 */
	void getApproxBaseY(GidListNode * gNode,LineListNode * lNode,uint32 *baseY, uint8 isLine = 0);
	
	/* Following method update the record as due to application of Avoid Rect to previous records record parameters 
	 * will get changed.
	 */
	void updateRecordForAvoidRects(LineRecListNode * recStart);
	
	/* This method checks if passed record is valid and could contain a avoid rect in it. */
	uint8 hasAvoidRect(LineRecListNode * recNode);

	/* For each line we will have different baseline and for each baseline we will be having different avoid rect
	* and its siblings, following method finds the first valid Avoid Rect. */
	LLMAvoidRect * getStartRectNode(uint32 baseY, uint16 ascent, uint16 height);
	
	/* Following method sets the siblings for the first avoid rect and its later siblings, these siblings will determine
	* the best position for the glyph.
	*/
	uint8 sortByRectsByX(LLMAvoidRect * sNode);

	/* Following method check for the first and last glyph when alingLayiut is done, this helps to set the limit
	* on which gNode should be included or not as in case of other alignments then left X position of line is changed
	* which will affect the Avoid rect.
	*/
	void getFirstLastGlyph(LineListNode * lNode, LLMAvoidRect * avRect, GidListNode ** gEndAV, GidListNode ** gStartAV);
#endif /* ENABLE_AVOID_RECTS*/

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	void updateGPOSData(int16 deltaShiftX, int16 deltaShiftY, uint16 diffOffset, uint16 runIndex);
#endif /* ENABLE_DIRECT_GPOS_ACCESS */
	
#ifdef ENABLE_DIRECT_METRICS
	uint8 getGlyphProps(uint16 gid, RunListNode * runNode, LLMStaticDataGlyphMetrics * glyphObj, int * prevIndex);
#endif /* ENABLE_DIRECT_METRICS */
	

#ifdef ENABLE_RUN_LEVEL_OTF
	/* Following method marks the lookups for GSUB/GPOS for the specified Run according to the Hash pointer 
	 * set for the Run.
	 */
	void markLookupsForCurrRun(RunListNode* runNode, otfClass* otf);


	/* Following method applies OTF features on the specified Run by first marking the lookups using the 
	 * method markLookupsForCurrRun() and then applying OTFs using the method applyOTFOnRun().
	 * This method would be called from createLayoutLines only.
	 */
	void applyRunOTFProperties(RunListNode * runNode, GidListNode ** cNode);


	/**
	 * Method to create a new entry (for storing the GSUB/GOPOS features) in the Run Level OTF hash table.
	 * New entry would be created only if the selected features are different from the features in any of the 
	 * already present entries.
	 * Returns a pointer to the list containing the OTF features.
	 */
	RunOTFFeatures* createOTFEntry(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures *gposFeatures);
#endif /* ENABLE_RUN_LEVEL_OTF */


#ifdef ENABLE_RUNDATA_CACHE

	/* Following method searches the RunData List for the correct match of the runData passed through oldRunDataPtr.
	 * It returns the pointer to the matching node in the runData List.
	 * If a match is found in the existing cache then the found match is returned otherwise 
	 * a new runData is created in the cache and is returned.
	 * If the same old node can be re-used then isSameDataNode is set to TRUE.
	 * Also, if a runData becomes redundant (not used by any Run), then it is removed from the cache.
	 */
	RunDataListNode * searchRunDataPtr(RunDataListNode * oldRunDataPtr, uint8 * isSameDataNode);


	/* Following method checks if runDataNode can be deleted from the cache list and 
	 * deletes it from the RunData List and maintains the order of the list.
	 */
	uint8 checkAndDeleteRunDataListNode(RunDataListNode * runDataNode);


	/* Following method retuns the runKey for the rData. THe key is calculated using 
	 * the fontID, size, script and the aliasing mode.
	 */
	uint32 calculateRunKey(RunData * rData);


	/* Following method compares the propeties present in the runData structure.
	 * Returns TRUE if all the properties are same, else returns FALSE.
	 * Note that properties comprising the effective run key (fontID, size, script, aliasing mode, and 
	 * style) are not compared in this method; and they should be compared explicitly.
	 */
	int compareRunData(RunData * rData1, RunData * rData2);

#endif /* ENABLE_RUNDATA_CACHE */


	/* Following method modifies the fontID of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunFontID(RunListNode * runNode, uint16 fontID);


	/* Following method modifies the size of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunSize(RunListNode * runNode, LLM_FONTSIZE_TYPE size);


#ifdef LLM_NEED_SCRIPT
	/* Following method modifies the script of the runNode, and updates the runData pointer with the Run
	 * by internally searching for the correct props in the RunData List.
	 */
	void modifyRunScript(RunListNode * runNode, uint16 script);


	/* Following method modifies the lang of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunLang(RunListNode * runNode, uint16 lang);
#endif /* LLM_NEED_SCRIPT */


#ifdef ENABLE_BIDIR
	/* Following method modifies the bLevel of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunBLevel(RunListNode * runNode, uint8 bLevel);
#endif /* ENABLE_BIDIR */


	/* Following method modifies the style of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunStyle(RunListNode * runNode, uint16 style);


#ifdef ENABLE_LLM_EXTENSION
	/* Following method modifies the oriStyle of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunOriStyle(RunListNode * runNode, uint16 oriStyle);
#endif /* ENABLE_LLM_EXTENSION */


#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	/* Following method modifies the inter char Space of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunInterChar(RunListNode * runNode, InterCharSpaceType charSpace);
#endif /* ENABLE_INTERCHAR_SPACING */


	/* Following method modifies the deltaY of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunDeltaY(RunListNode * runNode, int16 deltaY);


#ifdef ENABLE_LINES_STYLES
	/* Following method modifies the lineStyle of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunLineStyle(RunListNode * runNode, LLMLineType lineType, LLMLineStyle lineStyle);
#endif /* ENABLE_LINES_STYLES */


#ifdef ENABLE_LINE_COLOR
	/* Following method modifies the line color of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunLineColor(RunListNode * runNode, LLMLineType lineType, uint8 red, uint8 green, uint8 blue);
#endif /* ENABLE_LINE_COLOR */
#endif /* ENABLE_EXTRA_RUN_PROPS */


#ifdef ENABLE_RUN_ANTIALIASED
	/* Following method modifies the aliasingMode of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunAliasing(RunListNode * runNode, LLMAlias aliasMode);
#endif /* ENABLE_RUN_ANTIALIASED */


#ifdef ENABLE_RUN_LEVEL_OTF
	/* Following method modifies the OTF pointer of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunOtfPtr(RunListNode * runNode, RunOTFFeatures* gsubposPtr);
#endif /* ENABLE_RUN_LEVEL_OTF */


#ifdef ENABLE_RUN_LEVEL_ALPHA
	/* Following method modifies the alphaFactor of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunAlphaFactor(RunListNode * runNode, uint8 alphaFactor);
#endif /* ENABLE_RUN_LEVEL_ALPHA */


#ifndef LLM_NO_COLOR_LCD_FILTERS
	/* Following method modifies the fore color of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunFColor(RunListNode * runNode, uint8 foreR, uint8 foreG, uint8 foreB);


	/* Following method modifies the back color of the runNode, [and in case if runData cache, it updates the 
	 * runData pointer with the Run by internally searching for the correct props in the RunData List.]
	 */
	void modifyRunBColor(RunListNode * runNode, uint8 backR, uint8 backG, uint8 backB);
#endif /* LLM_NO_COLOR_LCD_FILTERS */


#ifdef ENABLE_UNICODE_LINE_BREAKING

	/* Following method returns the GidListNode just before which the current line can be ended and 
	 * we can break into a new line.
	 */
	GidListNode * getLineBreakNode(GidListNode * cNode, GidListNode * lastWordNode, 
								   RunListNode ** runNode, RunListNode * wordEndRun, 
								   LineListNode * lineNode, uint8 * runMoved);


	/* Following method returns the Line Breaking Class of the uNode.
	 */
	uint8 getLineBreakClass(UniListNode * uNode, LLMUnicode * cachedStartCode, LLMUnicode * cachedEndCode, uint8 * cachedClass);

#endif /* ENABLE_UNICODE_LINE_BREAKING */

#ifdef ENABLE_LLE_STRING_METRICS
	/* This method updates the values of mParams according to the nodes from gNode till gEnd (excluding) - next gNode of last gNode of the lHead.
	 * It is called from createLayoutLines method in the case of a measureString call after the required first line has been finalized.
	 */
	void reUpdateMParams();
#endif /* ENABLE_LLE_STRING_METRICS */

#if (defined ENABLE_BIDIR) || (defined ENABLE_DYNAMIC_RUNCHANGE)
    RunListNode * breakRun(UniListNode * uStart, RunListNode * runNode);
	void locateRunNodes( RunListNode * rNode);
#endif /* #if (defined ENABLE_BIDIR) || (defined ENABLE_DYNAMIC_RUNCHANGE) */

#ifdef ENABLE_FRACTIONAL_SIZE
	/* Method to re-layout the current state zoomed with the given factor */
	void finalizeZoom(F16Dot16 factor);
#endif /* ENABLE_FRACTIONAL_SIZE */

	/* This method simply resets the memory pool and initializes the list nodes with
	 * the initial (NULL) values.
	 */
	void resetAllMemMans();

#ifdef ENABLE_NATIVE_OTF
	/* This method applies native OTF RUles in Panorama. */
	void applyPanoOTF(RunListNode * runNode);

	/* This method returns the native OTF class of Panorama. */
	otfClass * getNativeOTFClass() const;
#endif /* ENABLE_NATIVE_OTF */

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

#ifdef ENABLE_LLE_STRING_METRICS
	/**
	 * Used to measure the string with previously set or set through callback size/font/style etc.
	 * The inputformat depends on the InputFormat set. By default its Unicode. Length is not the
	 * length of the bytes.
	 *
	 * @param string - the char string that needs to be measured. The format of the data
	 *                 depends on the InputFormat set by the client. By default its Unicode.
	 * @param length - the length of the string passed.
	 * @param sMetrics - the target variable where the LLMStringMetrics metrics will be stored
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
#endif /* ENABLE_LLE_STRING_METRICS */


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
	uint32 getLogicalWidth();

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
	 * @param width - The distance between the two characters in a pixel. Can be in absolute or fixed (16.16) format.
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
	 * @param tabStopArray - Parameter to store the current default tabstopArray.
	 * @param length - Parameter to store the length of the current default tabstopArray
	 */
	void getTabstop(LLMTabstop ** tabStopArray, uint32 * length) const;
#endif /* ENABLE_TABSTOP */
#endif /* ENABLE_TAB_PROCESSING */

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */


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

#ifndef ENABLE_TINY_PROFILE
#ifdef ENABLE_ALTERNATE_FONT_STREAM
	/**
	 * Sets the font at a specified index from the byte array in memory. The data has to be retained
	 * till LLManager is expected to render the glyphs using the same font.
	 *
	 * @param byteArray - The byte array, which has the font in binary form.
	 *        No endianness should be changed
	 *
	 * @param length - The length of byteArray.
	 *
	 * @param altByteArray Addition data resource in case of Type1 fonts (pfb) with separate metrics file (afm)
	 *
	 * @param altLength Length of altByteArray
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
	 * Sets the font at a specified index with the InputStream. InputStream should be maintained by the caller.
	 *
	 * @param in - InputStream containing the font file data.
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */	
	void setFont(InputStream * in, int fontID);	

#ifdef ENABLE_ALTERNATE_FONT_STREAM	
	/**
	 * Sets the font at a specified index with the InputStream. InputStream should be maintained by the caller. 
	 *
	 * @param in - InputStream containing the font file data.
	 *
	 * @param altIn - InputStream containing the addition data resource in case of Type1 fonts (pfb) with separate metrics file (afm).
	 *
	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */		
	void setFont(InputStream * in, InputStream * altIn,  int fontID);
#endif /* ENABLE_ALTERNATE_FONT_STREAM */

	/**
	 * Sets the current font from the multi font (PFR/TTC) by specifying the
	 *		parent font ID and subFontIndex.
	 *
	 * @param parentID - The parent ID of the multi font (PFR/TTC)
	 *
	 * @param subFontIndex - The subFontIndex from the multi font (PFR/TTC).
	 *
 	 * @param fontID - The font ID at which the font should be set.
	 *
	 * @return None
	 *
	 * @see LLM_MAX_NUM_FONTS
	 */
	void setFont(int parentID, int subFontIndex, int fontID);
#endif /* ENABLE_TINY_PROFILE */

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
	int getCurFont();

#ifdef ENABLE_INTERCHAR_SPACING
    /**
	 * Retrieves the inter char space between the two characters in a pixel.
	 *
	 * @return The inter char space between two characters in a pixel. Can be in absolute or fixed (16.16) format.
	 *
	 * @see setInterCharSpace
     */
    InterCharSpaceType getInterCharSpace();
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

#ifdef ENABLE_DESKTOP_PROFILE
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
#endif /* ENABLE_DESKTOP_PROFILE */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Returns the number of character encoding tables present in the current font.
	 *
	 * @return number of character encoding tables present.
	 */
	int getNumEncodingTables();

	/**
     * Returns the value of the character encoding table in an array of uint32 tuple platformID:platformSpecificID.
	 * Please note that the size of the tableValue array should be equal or greater than the number of encoding tables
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
#endif /* ENABLE_TINY_PROFILE */

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */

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

#ifndef ENABLE_TINY_PROFILE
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
	 * or other style is not suggested for bidirectional languages, one can use WordExtender for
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
	 * characters rendered in the last render call, the actual number of glyphs rendered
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
#endif /* ENABLE_TINY_PROFILE */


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
	 * @param mode - The antialias mode.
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
	 * Will return the LCD color palette table.
	 *
	 * @return The LCD color palette table.
	 *
	 */
	const uint32 * getLcdColorPalette() const;

#endif /* ENABLE_LCD_SUPPORT */

/* @cond */
#endif /* LLM_COLOR_FORMAT_MONO */
/* @endcond */

#ifndef ENABLE_TINY_PROFILE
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
	 * @param flag - Boolean value, which if true sets a property, else resets the same.
	 * @return None
	 *
	 * @see getStyle,
	 *      setStyleVector,
	 *      LLMFontStyle
	 */
	void setStyle(LLMFontStyle fontStyle, int flag);
#endif /* ENABLE_TINY_PROFILE */

/* @cond */
#ifdef ENABLE_ALGORITHMIC_STYLE
/* @endcond */
	
	/**
	 * Sets the Algorithmic Style of the rendering engine.
	 * 
	 *
	 * @param style - Pointer to AlgStyleDescriptor which specifies style function,
	 *                Metric function and parameters to be passed to Algorithmic_style descriptor
	 * @param flag - Boolean value, which if true sets a property, else resets the same.
	 * @return None
	 *
	 */
	void setAlgorithmicStyle(T2K_AlgStyleDescriptor * style, int flag);

	/**
	 * Gets the Algorithmic Style of the rendering engine.
	 * 
	 *
	 *
	 * @return      - Pointer to AlgStyleDescriptor which specifies style function,
	 *                Metric function and parameters to be passed to Algorithmic_style descriptor
	 *
	 */
	T2K_AlgStyleDescriptor *  getAlgorithmicStyle();
	
/* @cond */
#endif /* ENABLE_ALGORITHMIC_STYLE */
/* @endcond */

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */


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
	 * Sets the current Font Point size of the LLmanager.
	 * @param size - The font size in fixed format (16.16)
	 * @return None.
	 *
	 * @see getFracSize, setSize, getSize
	 */
	void setFracSize(uint32 size);
#endif /* ENABLE_FRACTIONAL_SIZE */

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */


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
	void registerNewRunCallback(LLMUnicodeCallback method, void * args);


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
	void setOffsetArrayForCallback (uint32 * offsetArray, uint32 length);

#endif /* ENABLE_NEW_RUN_CALLBACK */

#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */

/* @cond */
#if defined(ENABLE_ALTGLYPH_CALLBACK) && defined(ENABLE_OTF_GSUB)
/* @endcond */


	/**
	 * Registers the callback for alternate glyph sequence. The registered
	 * method will be called when-ever the GSUB Lookup type 3 is encountered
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

#ifdef ENABLE_DESKTOP_PROFILE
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
#endif /* ENABLE_DESKTOP_PROFILE */


	/**
	 * Returns 1 if the glyph for the Unicode passed is present in the current font.
	 *
	 * @param unicode - The Unicode value whose existence is queried.
	 * @return 1 (true) if the Unicode exists else zero.
	 */
	int isUnicodePresent (LLMUnicode unicode);


	/**
	 * Renders the Unicode/Glyph ID with current set font, point size and modes at X and Y.
	 *
	 * @param x - The X coordinate from where the glyph should be rendered.
	 * @param y - The Y coordinate of the <b> baseline </b> on which the char
	 * should be rendered. y is <b>not</b> the top coordinate.
	 * @param unicode - The Unicode or the Glyph ID which is to be rendered.
	 * @param isGindex - Determines whether the Unicode parameter should be treated as
	 * Glyph ID or Unicode. A true value indicates a Glyph ID.
	 *
	 * @see layoutChar
	 */
	void renderChar (uint16 x, uint16 y, LLMUnicode unicode, uint8 isGindex = 0);


	/**
     * Returns the outline data of the Unicode/Glyph ID with current set font. This method does not render the text but just returns the outline.
	 *
	 * @param unicode - The Unicode or the Glyph ID whose outline data has to be generated.
	 * @param transMatrix - The transformation matrix which should be applied before retrieving the outlines. If NULL the matrix is not
	 *                      applied.
	 * @param isGindex - Determines whether the Unicode parameter should be treated as Glyph ID or Unicode. A true value indicates a Glyph ID.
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
	 * This API provides the maximum height possible of a Unicode glyph in the current
	 * font at the current set point size.
	 *
	 * @return The maximum possible value of the height of a Unicode glyph in the current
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
	 * point size.
	 *
	 * @return The maximum possible ascent of a glyph in the current font with current point size.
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
	 * point size. This method is needed when the user wants to do the placements itself.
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
	 * This API provides the maximum width possible of a Unicode in the current font at the current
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

#ifdef ENABLE_DESKTOP_PROFILE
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
#endif /* ENABLE_DESKTOP_PROFILE */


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

#ifndef ENABLE_TINY_PROFILE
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
	 * @return Zero if Text Wrapping is disabled else 1.
	 *
	 * @see setTextWrapping
	 */
	int getTextWrapping() const;
#endif /* ENABLE_TINY_PROFILE */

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
	 * @param uniString - The current Unicode values that are filled in the LLManager.
	 * @param uniArrayLength - The maximum length to which the Unicode will be written.
	 *
	 * @return The actual length of the uint16 buffer needed to store all the contents.
	 */
	int getUnicodeString(uint16 * uniString, uint32 uniArrayLength);

#ifdef ENABLE_LLM_UNICODE32
	/**
	 * Returns the final 32bit Unicode string formed after the multiple process Events
	 *
	 * @param uni32String - The current 32 bit Unicode that is filled in the LLManager.
	 * @param uni32ArrayLength - The maximum length to which the Unicode will be written.
	 *
	 * @return The actual length of the uint32 buffer needed to store all the contents.
	 */
	int getUnicode32String(uint32 * uni32String, uint32 uni32ArrayLength);
#endif /* ENABLE_LLM_UNICODE32 */

	/**
	 * Returns the final ASCII string formed after the multiple process Events. The Unicode values will be truncated if
	 * the Unicode value bigger than the ASCII value.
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
	 * @param byteString - The current Unicode in the LLManager that are encoded in UTF8 encoding.
	 * @param byteArrayLength - The maximum length to which the Unicode will be written in utf8 encoding.
	 *
	 * @return The actual length of the uint8 buffer needed to store all the contents to be written in UTF8 encoding.
	 */
	int getUtf8String(uint8 * byteString, uint32 byteArrayLength);


	/**
	 * Returns the number of Unicode present in the LLManager.
	 *
	 * @return The total number of Unicode present in the LLManager.
	 *
	 */
	uint32 getNumUnicodes();
#endif /* ENABLE_DYNAMIC_RUNCHANGE */

#ifdef ENABLE_GASP_SUPPORT
/* @cond */
	/**
	 * This is for internal use. We really do not expect any external app to be using
	 * this.
	 */
	void setGaspSupport(int flag);

	int getGaspSupport();
/* @endcond */

#endif /* ENABLE_GASP_SUPPORT */

#ifdef ENABLE_KERNING

	/**
	 * Returns the kerning value of the charCode corresponding to the baseLength characters
	 * in the baseSet array passed in terms of structure T2K_KernPair (t2k.h). These values are
	 * different from the 'kern' feature of GPOS in OTF tables. <br>
	 * The pointer returned should not be deleted by the user. The memory allocated is managed
	 * by LLManager.
	 *
	 * @param baseSet - array of Unicode corresponding to which the kerning values are needed.
	 * @param baseLength - length of Unicode stored in baseSet.
	 * @param charCode - the seed charCode.
	 * @param pairCount - the memlocation where the length of T2K_KernPair array will be stored.
	 *
	 * @return The T2K_KernPair array having the kerning pair values.
	 */
	const T2K_KernPair * getKernPairs( uint16 *baseSet, int baseLength, uint16 charCode, int *pairCount );

#endif /* ENABLE_KERNING */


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
	int16 getLineGap() const;

	/**
	 * Updates the lineGap used to place the baselines of the two consecutive
	 * text lines, from base to base. It is recommended to have the value
	 * of lineGap more than or equal to the size of the font chosen at least.
	 * If this API is not called ever then LLManager computes the appropriate
	 * line-gap itself. If this API is called with non-zero value, then after
	 * that instance the same set line-gap is used even if size is changed.
	 * To reset this and allow LLManager to compute the linegap itself, parameter
	 * lineGap should be passed with value equal to or less than ZERO.
	 *
	 * @param value - The distance desired between the lines in pixels.
     *
	 * @see getLineGap,
	 *      setAfterRecordGap,
	 *      setBeforeRecordGap,
	 *      getAfterRecordGap
	 *      getBeforeRecordGap
	 */
	void setLineGap(int16 value);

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
	int16 getBeforeRecordGap() const;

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
	int16 getAfterRecordGap() const;

	/**
	 * Updates the recordGap used to place the baselines of the two consecutive
	 * paragraphs, from base to base before the paragraph. It is recommended to have the value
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
	void setBeforeRecordGap(int16 recordGap);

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
	void setAfterRecordGap(int16 recordGap);

#endif /* ENABLE_LINEGAP */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Returns the Unicode of the extender that is current set.
	 * A zero infers that the user hasn't set any extender till yet.
	 *
	 * @return The current extender setting.
	 *
	 * @see setLineExtender, LLMLineExtender
	 */
	LLMLineExtender getLineExtender() const;

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
	/**
     * This method is used to apply the marked features on the rasterizer. <br>
     * This API takes the activated langs and scripts. It is advised to clear all
	 * the features using the clearAll API of FeatureIterator before marking them.
     *
	 * @param isGSUB - If true indicates to apply marked features for GSUB or GPOS
	 * @return none
	 */
	void applyMarkedFeatures(uint8 isGSUB);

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
#endif /* ENABLE_TINY_PROFILE */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Returns the current LLMFontStyle of LLManager.
	 *
	 * @returns Returns the current LLMFontStyle of LLManager used for rendering.
	 *
	 * @see setStyle,
	 *      setStyleVector,
	 *      LLMFontStyle
	 */
	LLMFontStyle getStyle() const;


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
	int isStyleSet(LLMFontStyle style) const;
#endif /* ENABLE_TINY_PROFILE*/


	/**
	 * Returns the current Font Point Size set in LLManager.
	 *
	 * @returns The current size used by the renderer.
	 *
	 * @see setSize
	 */
	uint16 getSize() const;

#ifdef ENABLE_FRACTIONAL_SIZE
	/**
	 * Gets the current Font Point size of the LLmanager.
	 *
	 * @return the current Font Point size of the LLManager.
	 *
	 * @see getFracSize, setSize, getSize
	 */
	uint32 getFracSize() const;
#endif /* ENABLE_FRACTIONAL_SIZE */
	
/* @cond */
#ifndef LLM_NO_COLOR_LCD_FILTERS
/* @endcond */

	/**
	 * Sets the current foreground color for the rendering engine. This will be
	 * valid only in grayscale or colored devices. The application of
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
	LLM_MEM_BUF_TYPE getForeGroundColor() const;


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
	LLM_MEM_BUF_TYPE getBackGroundColor() const;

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
	LLM_MEM_BUF_TYPE getOutlineColor() const;

/* @cond */
#endif /* ENABLE_COLORBORDERS */
/* @endcond */

/* @cond */
#ifdef ENABLE_T2K_TV_EFFECTS
/* @endcond */
	/**
	 * This method sets the shadow color for current rendering, applicable to Left and Right shadow only.
	 * @param rColor - The Red Component
	 * @param gColor - The Green Component
	 * @param bColor - The Blue Component
	 *
	 */
	void setShadowColor(uint8 rColor, uint8 gColor, uint8 bColor);

	/**
	 * This method will return the current shadow color
	 */
	LLM_MEM_BUF_TYPE getShadowColor();

	/* Shadow Width */
	/**
	 * This method sets the shadow width for current rendering, if not set default value of shadow width is used.
	 * @param shadowWidth - The shadow width
	 *
	 */
	void setShadowWidth(uint8 shadowWidth);

	/**
	 * This method will return the current shadow width
	 *
	 * @return shadowWidth - Shadow Width
	 *
	 */
	uint8 getShadowWidth();
/* @cond */
#endif /* ENABLE_T2K_TV_EFFECTS */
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
	void setOTFJustify (int flag);


	/**
	 * Returns the current state of JSTF justification. Non zero value means true.
	 *
	 * @return True (non zero) if the JSTF justification is turned ON.
	 */
	int getOTFJustify ();

#endif /* ENABLE_OTF_JSTF */

#ifdef ENABLE_LLE_RUNITER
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
	 * @param flagBeAtStart - flagBeAtStart is used to fix the RunIter values. If the given coordinate
	 *            values are more than half of the glyph width, RunIter shifts to next possible
	 *            glyph. For boundary conditions, the next glyph may be a new Run, the value
	 *            flagBeAtStart=1 limits the RunIter behavior such that the values remain
	 *            constant even if the given coordinate values shift the RunIter to next Run
	 *            values.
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
	 * @param flagBeAtStart - flagBeAtStart is used to fix the RunIter values. If the given coordinate
	 *            values are more than half of the glyph width, RunIter shifts to next possible
	 *            glyph. For boundary conditions, the next glyph may be a new Run, the value
	 *            flagBeAtStart=1 limits the RunIter behavior such that the values remain
	 *            constant even if the given coordinate values shift the RunIter to next Run
	 *            values.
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
#endif /* ENABLE_LLE_RUNITER */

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
	void * operator new(size_t size);


	/**
	 * The platform dependent delete operator
	 *
	 * @param mem The memory to be freed.
	 * @return None
	 */
	void operator delete(void * mem);
#endif /* ENABLE_LLMANAGER_NEWDELETE */


#ifndef ENABLE_TINY_PROFILE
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
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_COLORBORDERS	
	/**
	 * Sets the border width, if not set default value of border width is used
	 *
	 * @param borderWidth - Border Width
	 */
	void setBorderWidth(uint8 borderWidth);

	/**
	 * Gets the current value of border width
	 *
	 * @return borderWidth - Border Width
	 *
	 * @see setBorderWidth
	 */
	uint8 getBorderWidth();
#endif /* ENABLE_COLORBORDERS */

#ifdef ENABLE_OUTLINEFILTER	
	/**
	 * Sets the outline width, if not set default value of outline width is used
	 *
	 * @param outlineWidth - Outline Width
	 */
	void setOutlineWidth(uint8 outlineWidth);

	/**
	 * Gets the current value of outline width
	 *
	 * @return outlineWidth - Outline Width
	 *
	 * @see setOutlineWidth
	 */
	uint8 getOutlineWidth();
#endif /* ENABLE_OUTLINEFILTER */

#ifndef ENABLE_TINY_PROFILE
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
	uint8 getBoldPercentage();

	/**
	 * Get the current skewFactor
	 *
	 * @return current value of skew Factor
	 *
	 * @see setSkewFactor
	 */
	int8 getSkewFactor();
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_LINES_STYLES
	/**
	 * Sets the line style for underline, strikethrough and overline.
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
	 * Sets the user-defined color for underline, strikethrough or overline line styles.
	 * By default the color is set as black.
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
	 * Returns the color currently used by the underline,
	 * strikethrough or overline line styles in native color format. By default the color is black.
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
	 * Returns the font family name and embedded font style of the font ID you provide.
	 *
	 * @param id - The font id for which the font family and style is to be searched for.
	 * @param fontFamily - Unicode string pointer to store the font family name of the selected font.
	 * @param fontStyle - Pointer to store the embedded style of the selected font.
	 * @return 0 if user gives an invalid fontId as input else return 1 on success.
	 */
	int getFontFamilyAndStyleByFontId(int id, const uint16 **fontFamily, LLMFontStyle *fontStyle);

	/**
	 * Reinitializes the font iterator and returns 1 on success else 0
	 * if fails to initialize.
	 *
	 * @param fontStyle - The font style for which user wants to find the best
	 *  matched font from the set of fonts belonging to the family specified by curFontId param.
	 * @param curFontId - The font ID of the selected font. All the fonts belonging to the font family
	 * specified by curFontId will decide the best matched font.
	 * @param selectedFontId - Pointer to store the font ID of the best matched font.
	 * @param newFontSyle - Pointer to store the new font style, which decides which filter should work.
	 * @return 0 if user gives wrong invalid fontId as input else return 1 on success.
	 */
	int getValidFontAndStyle(uint32 fontStyle, int curFontId, int *selectedFontId, uint32 *newFontSyle);

#endif /* ENABLE_LLM_EXTENSION */

	/**
	 * Returns the total height of the buffer that is required for laying out the input text.
	 * @return The layout height.
	 */
	uint32 getLayoutHeight();
	
#ifdef ENABLE_T1_FORCE_ENCODING
	
	/**
	 * Gets the character encoding for the Type1 font. Does nothing if the index is invalid or the font is not Type1
	 * font.
	 *
	 * @param index - Index of the font in focus.
	 * @return Returns <code>FF_T1_DEFAULT_ENCODING</code> in case of invalid font index or if the font
	 * in focus is not Type1 font.
	 */
	FF_T1_Encoding getT1FontEncoding(int index);
	
	/**
	 * Sets the character encoding of the Type1 font. It is suggested to not to do so if the encoding of the font is custom encoding.
	 *
	 * @param index - Index of the font in focus.
	 * @param encoding - The desired encoding of the Type1 font.
	 * @return Returns 0 if the font in focus is not a valid font, non-Type1 font or the font encoding is not convertible.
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
	 * This method should be the last call before renderString, no further dynamics should be carried out after this step.
	 *
	 * @param lineNumber - Number of lines to be allowed in the text.
	 * @param applyNow   - User is required to do the re-layout according to this flag.
	 *                     For a false value (0), users are required to do a re-layout, i.e., the method layoutString()
	 *                     is called to view the termination effect. For true value (1), a re-layout is not required;
	 *                     the API renderString() is called to render the string, such that the run properties for the
	 *                     text remain unchanged.
	 */
	void setMaximumLines(uint16 lineNumber,uint8 applyNow = 0);

	/**
	 * Sets the maximum height of the layout after which termination should be applied.
	 * This method should be the last call before renderString, no further dynamics should be carried out after this step.
	 * 
	 * @param height     - Height of the layout required.
	 * @param applyNow   - User is required to do the re-layout according to this flag.
	 *                     For a false value (0), users are required to do a re-layout, i.e., the method layoutString()
	 *                     is called to view the termination effect. For true value (1), a re-layout is not required;
	 *                     the API renderString() is called to render the string, such that the run properties for the
	 *                     text remain unchanged.
	 */
	void setMaxHeight(uint32 height,uint8 applyNow = 0);

	/**
	 * Sets the Unicode value and the number of such Unicode needed for the termination style.
	 *
	 * @param unicode - Any valid Unicode which should be used as the termination Unicode.
	 * @param count   - Number of such termination Unicode needed.
	 *
	 */
	void setLLMTerminationStyle(uint16 unicode,uint16 count);

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Set the Unicode array which will be used as termination style.
	 *
	 * @param uniArray - Unicode array which should be used as termination style
	 * @param arrLen   - Unicode array length.
	 */
	void setLLMTerminationArray(LLMUnicode * uniArray,uint16 arrLen);
#endif /* ENABLE_TINY_PROFILE */

	
#endif /* ENABLE_LLM_TERMINATION_STYLE */

#ifdef ENABLE_AUTO_KERNING
	
	/**
	 * Sets the auto-kerning status of the LLManager. Will be applied if the font has the kerning data.
	 *
	 * @param flag - a boolean flag, non-zero means true.
	 *
	 */
	void setAutoKerning(int flag);
	
	/**
	 * Returns the auto-kerning status of the LLManager.
	 *
	 * @return A boolean flag, non-zero means true.
	 *
	 */	
	int getAutoKerning(void);
	
#endif /* ENABLE_AUTO_KERNING */
	
	int16 getFontType(int index);
	
#ifdef ENABLE_OTF_PREPROCESSING	
	/**
	 * Only for selected use. This method sets the filtering data for a particular font, which makes the OTF application faster.
	 * Pass NULL as range to remove coverage data.
	 * Data as input by user is given more preference than the coverage data obtained from Font
	 *
	 * @param range - the LLMCoverageRange range.
	 * @param rangeLength - range length.
	 * @param fontID - the font index.
	 *
	 */
	void setOTFCoverage(LLMCoverageRange * range, int fontID);	
#endif /* ENABLE_OTF_PREPROCESSING */	

#ifdef ENABLE_LOWLEVEL_ACCESS
	/**
	 * Returns the scaler of the font at index. This should only be used for the low level access to Font Fusion.
	 *
	 * @param index - Index of the font.
	 * @return T2K scaler object of the font.
	 */
	T2K *getFontInstScaler(int index);

	/**
	 * Returns the sfntClass of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return sfntClass object of the font.
	 */	
	sfntClass * getFontInstSfntClass(int index);
	
	/**
	 * Returns the data buffer of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return Data buffer of the font.
	 */	
	uint8 * getFontInstBuffer(int index);

	LineRecListNode * getRHead();

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	/**
	 * Returns teh GPOS structure which can be used to share compact GPOS data
	 */
	LLMGPOSStruct * getGPOSData();
#endif /* ENABLE_DIRECT_GPOS_ACCESS */

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	/**
	 * Returns the alternate data buffer of the font at index. This should only be used for the low level access to FontFusion.
	 *
	 * @param index - Index of the font.
	 * @return Alternate data buffer of the font.
	 */	
	uint8* getFontInstAltBuffer(int index);

#endif /* ENABLE_ALTERNATE_FONT_STREAM */

#ifdef ENABLE_CACHE
	/**
	 * Returns the cache. This should only be used for the low level access to FontFusion.
	 *
	 * @return FF_CM_Class object.
	 */
	FF_CM_Class *getCache();
#endif /* ENABLE_CACHE */

#endif /* ENABLE_LOWLEVEL_ACCESS */	


#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	/**
	 * Method to set the Unicode Image mapping structure which will be used to change the Unicode with Images or any other object.
	 *
	 * @param llmUnicodeImage - Array of LLMUnicodeImage structure.
	 * @param imageIndex	  - image index used by user, which will be returned at the time of custom callback.
	 *
	 */
	void setUnicodeToImageMapping(LLMUnicodeImage * llmUnicodeImage,int imageIndex);
#endif /* ENABLE_UNICODE_IMAGE_MAPPING */

#ifdef ENABLE_CUSTOMRUN
	/**
	 * Registers the callback for the custom run mechanism.
	 *
	 * @param method - The LLMCustomDrawCallback method which will be invoked when the event occurs.
	 *
	 * @param args - any arguments or handle that the caller expects when the callback is called.
	 *
	 */
	void registerCustomDrawCallback(LLMCustomDrawCallback method,void * args);
#endif /* ENABLE_CUSTOMRUN */
	
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	/**
	 * Sets the dynamic bidirectional control.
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
	 * Sets the mark class check. Enables the Mark class check for some fonts with non-standard advance width for mark glyphs. Font needs to have OTF tables to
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

#ifdef ENABLE_LLM_WIDGET_SUPPORT
	/** 
	 * Method to create Widget of specific type supported by Panorama.
	 *
	 * @param widgetType - LLMWidgetType object supported by Panorama.
	 * @param rect       - Rectangle with respect to the buffer on which current widget should be drawn.
	 *
	 * return - Returns the memory pointer of the widget created, this same will be used to set data type of the widget.
	 *
	 */
	void * createLLMWidget(LLMWidgetType widgetType,LLMRect rect);

	/**
	 * Method to set data type of the widgets, i.e. the values which should be used by Panorama while rendering widget.
	 *
	 * @param widget - memory location returned when widget is created by createLLMWidget method.
	 * @param widgetType - widgetType is object of type LLMWidgetType.
	 * @param widgetData - Widget specific data, all widget has specific structure, which user should fill and pass
	 *                     that to the Panorama.
	 */
	void setLLMWidget(void * widget,LLMWidgetType widgetType,void * widgetData);

	/**
	 * Method to delete widget.
	 *
	 * @param widget - Memory address of the widget which is obtained by the user when widget is created from 
	 *                 createLLMWidget method.
	 */
	void deleteLLMWidget(void * widget);
/* @cond */
	/**
	 * Internal Method
	 */

	void drawFromWidget(uint16 x,uint16 y);
/* @endcond */

#ifdef ENABLE_GRACEFUL_HANDLING
	/**
	 * This is an internal method. It <b>SHOULD NOT</b> be called by any external application.
	 */
	LLMEnv * getEnvStatus();
#endif /* ENABLE_GRACEFUL_HANDLING */
#endif /* ENABLE_LLM_WIDGET_SUPPORT */

/* @cond */
#ifdef ENABLE_GLOWFILTER
/* @endcond */
	/**
	 * Sets the user provided Glow text parameter required to draw the glow Filter glyph.
	 *
	 * @param glowIntensity - glowIntensity value to set the glow intensity of glow filter.
	 * @param glowSpread - glowSpread value to set the glow spread of glow filter.
	 * @param glowColor - glowColor value to set the glow color of glow filter.
	 *
	 */
	void setGlowParams(int32 glowIntensity, int32 glowSpread, LLM_MEM_BUF_TYPE glowColor);

	/**
	 * Gets the Glow text parameters used to draw the glow filter glyph.
	 *
	 * @param glowIntensity - pointer to glowIntensity variable to get current glow intensity of glow filter.
	 * @param glowSpread - pointer to glowSpread variable to get current glow spread of glow filter.
	 * @param glowColor - pointer to glowColor variable to get current glow color of glow filter.
	 *
	 */
	void getGlowParams(int32 *glowIntensity, int32 *glowSpread, LLM_MEM_BUF_TYPE *glowColor);
/* @cond */
#endif /* ENABLE_GLOWFILTER */
/* @endcond */

/* @cond */
#ifdef ENABLE_AVOID_RECTS
/* @endcond */
	/**
	 * Method to add new avoid rect to layout.
	 *
	 * @param xCo    - x co-ordinate of the avoid rect to be added.
	 * @param yCo    - y co-ordinate of the avoid rect to be added.
	 * @param width  - Width of the avoid rect to be added.
	 * @param height - Height of the avoid rect to be added.
	 *
	 * @return  Returns the LLMAvoidRectHandle
	 */
	LLMAvoidRectHandle insertAvoidRect(int xCo,int yCo,uint16 width, uint16 height);
	
	/**
	 * Method to delete added avoid rect.
	 *
	 * @param avHandle    - Avoid Rect handle which was returned by insertAvoidRect method.
	 */
	void deleteAvoidRect(LLMAvoidRectHandle avHandle);


	/**
	 * Method to delete all the avoid rects.
	 */
	void clearAvoidRects();

	/**
	 * The updateLayout() method updates LLManager after addition or deletion of avoid rects. This method should be called
	 * after all rectangles are added/deleted for correct layout.
	 */
	void updateLayout();

	/**
	 * Method to set extender for avoid rect which will be used while breaking glyph when avoid rect is
	 * encountered. If no extender is set, then default extender will be used.
	 * @param avExtender: Can have only two possible values:-
	 *					  Value 1: LLMWordExtender	-	This will slow down the performance; specially where
	 *													R2L script is used, like Arabic/Hebrew.
	 *			          Value 2: LLMNoExtender
	 */
	void setAvoidRectExtender(LLMLineExtender avExtender);
/* @cond */
#endif /* ENABLE_AVOID_RECTS */
/* @endcond */

/* @cond */
#ifdef ENABLE_DELTA_LAYOUT
/* @endcond */
	/**
	 * This method set/reset the LLManager delta layout flag value.
	 *
	 * @param flag - flag value is assigned to DeltaLayoutFlag(isDeltaLayout).
	 *
	 */	
	void setDeltaLayout(uint8 flag);
	
	/**
	 * This method returns the current delta Layout flag value.
	 * @return the flag status of delta layout.
	 */
	uint8 getDeltaLayout();
/* @cond */
#endif /* ENABLE_DELTA_LAYOUT */
/* @endcond */

#ifdef ENABLE_CHAR_TRANSFORMATION
	/**
	 * Sets the user transformation matrix.
	 *
	 * @param transMat - user transformation matrix. The matrix should not have
	 * the font size multiplication as it will be muliplied by font size internally.
	 * Also it should contain the valid values.
	 */	
	void setGlyphTransformation(T2K_TRANS_MATRIX * transMat);

	/**
	 * gets the user transformation matrix.
	 *
	 * @return  Returns the user transformation matrix.
	 */
	const T2K_TRANS_MATRIX * getGlyphTransformation() const;

	/*
	 * Method to set width Percentage factor when Char Transformation is used. With this Advance Width
	 * will be incremented by width + width * percent factor. By default 10% will be used.
	 *
	 * @param widthPercent - width percentage value, should be between 0 - 100.
	 *
	 */
	void  setCharTransWidthRatio(uint8 widthPercent);

	/*
	 * Method to get applied width percentage with Char Transformation
	 *
	 * @return - returns the applied width percentage value.
	 *
	 */
	uint8 getCharTransWidthRatio();
#endif /* ENABLE_CHAR_TRANSFORMATION */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Sets the font size ratio (in percentage) for the specified font
	 *
	 * @param index     - font array index
	 * @param sizeRatio - specified font size ratio 
	 */
	void setSizeRatio(int index, uint16 sizeRatio);

	/**
	 * Returns the font size ratio (in percentage) for the specified font
	 *
	 * @param index     - font array index
	 * @return - Returns the size ratio associated with font.
	 */
	uint16 getSizeRatio(int index);
#endif /* ENABLE_TINY_PROFILE */

#ifdef ENABLE_LLM_MEMORY_VALIDATION
	uint32 getRAMUsed();
#endif /* ENABLE_LLM_MEMORY_VALIDATION */

#ifdef LLM_NEED_SCRIPT
	 /**
	  * Method to get Script and blevel for a given Unicode.
	  *
	  * @param unicode     - Input Unicode
	  * @param script      - This will store the script associated with the given Unicode
	  * @param isRtoL      - This stoees the Bidir level value for the given Unicode. 
	  *						 1 - If Unicode belongs to R2L Script
	  *						 0 - If Unicode belongs to L2R Script
	  */
	void getScriptLevelType(LLMUnicode unicode, LLMScriptName * script, uint8 * isRtoL);
#endif /* LLM_NEED_SCRIPT */

#ifdef ENABLE_RUN_LEVEL_OTF
	/**
	 * Method to store the global level GSUB/GOPOS features in the global GSUBPOS structure.
	 *
	 * @param gsubFeatures  - Pointer to the structure containing the script, lang and feature indices selected by the user for GSUB.
	 * @param gposFeatures  - Pointer to the structure containing the script, lang and feature indices selected by the user for GPOS.
	 * @param isGSUB        - Its value is 1 for GSUB and 0 for GPOS and 2 for unicode Callback settings.
	 */
	void setOTFFeatures(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures *gposFeatures, uint8 isGSUB);

#endif /* ENABLE_RUN_LEVEL_OTF */

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
	/*
	 * Method to set Alpha factor which will be a run based property and used at time of rendering.
	 * with this individual runs can have different Alpha values.
	 *
	 * @param alphaFactor - alpha factor at run level, values should be between 0 - 100.
	 */
	void setAlphaFactor(uint8 alphaFactor);
#endif /* ENABLE_RUN_LEVEL_ALPHA */

#ifdef ENABLE_USER_FILTERS
	/*
	 * Method to set filters from client.
	 *
	 * @param filterMethod - filter function pointer of LLM_FilterFuncPtr type.
	 * @param filterParam  - required parameters for the filters.
	 *
	 */
	void setUserFilterMethod(LLM_FilterFuncPtr filterMethod, void * filterParam);
#endif /* ENABLE_USER_FILTERS */

#ifndef ENABLE_TINY_PROFILE
	/**
	 * Method to set the clipping flag of LLManager.
	 *
	 * @param clipping -  Its value is 1 if the clipping of the last char in the line is allowed
	 *                    else 0 if clipping is not to be allowed.
	 */
	void setClippingMode(int clipping);


	/**
	 * Method to get the clipping flag of LLManager.
	 *
	 * @return - returns the value of the clipping flag.
	 */
	uint8 getClippingMode();
#endif /* ENABLE_TINY_PROFILE */


#ifdef ENABLE_DIRECT_METRICS
	/**
	 * Method to pass Glyph metrics data which will be used by Panorama while rendering.
	 *
	 * @param obj - Pointer to LLMFontGlyphMetrics object array containing set of glyph metrics.
	 * @param fontGlyphMetricsLength - Length of obj structure, number of elements in LLMFontGlyphMetrics object array.
	 * @param fontID - Font ID for which Data is shared.
	 *
	 */
	void setFontGlyphMetric(LLMFontGlyphMetrics * obj, int fontGlyphMetricsLength, int fontID);
#endif /* ENABLE_DIRECT_METRICS */

#ifdef ENABLE_SMARTSCALE
	/**
	 * Method to enable or disable SmartScale feature. Enabling this scales the characters such that full 
	 * characters is visible within fixed display region. The technology ensures that the scaled characters
	 * are in proportion to the other characters in the font.
	 * Pls note, changing SmartScale will triger Cache flush.
	 *
	 * @param smartScaleFlag - Flag to set or unset smart scale, non-zero value is considered as True.
	 */
	void setSmartScale(int smartScaleFlag, int fontID);

	/**
	 * Method to get SmartScale flag value
	 *
	 * @return - returns SmartScale flag value, returns 0xFF is not a valid font.
	 */
	uint8 getSmartScale(int fontID);
#endif /* ENABLE_SMARTSCALE */

#ifdef ENABLE_FRACTIONAL_SIZE

	/**
	 * Magnify the text displayed by last renderString call.
	 *
	 * @param factor  - The factor by which the magnification needs to be done.
	 *                  The factor must be in F16Dot16 format i.e. Real values. 
	 *                  Eg. to magnify string by 25% the factor must be 1.25 in F16Dot16 format.
	 *
	 * @returns None
	 *
	 * @see getSize, setFracSize, getFracSize
	 */
	void setZoomFactor(F16Dot16 factor);

	/**
	 * Method to get total zoom factor applied since last layout.
	 *
	 * @return total zoom factor applied since last layout.
	 */
	F16Dot16 getZoomFactor();
#endif /* ENABLE_FRACTIONAL_SIZE */

	/**
	 * Method to get current length of font array.
	 *
	 * @return - returns length of font array.
	 */
	uint16 getFontArrayLength();

#ifdef ENABLE_GRACEFUL_HANDLING
	/**
	 * Method to get the error-code for the last error which has just occured in Panorama.
	 * 
	 * @param removedFontID - Memory location at which the font ID, of the font which has been removed
	 *                        due to an error (faulty font), needs to be set.
	 *                        If no font has been removed then -1 would be set.
	 *
	 * @return - returns the error code of the last error in Panorama.
	 */
	int getLastError(int * removedFontID);
#endif /* ENABLE_GRACEFUL_HANDLING */

#ifdef ENABLE_NATIVE_OTF

	/**
	 * Method to set the flag for using Panorama's native OTFs.
	 *
	 * @param useNativeOTFs -  Enabling this flag means that the features which would be marked after this API call would 
	 *                         be applied using the native OTFs (and not the font's OTFs).
	 *                         Disabling the flag means that the features which would be marked after this API call would 
	 *                         be applied using the font's OTFs.
	 */
	void setNativeOTFFlag(int useNativeOTFs);


	/**
	 * Method to get the native otf flag of LLManager.
	 *
	 * @return - returns the value of the native otf flag.
	 * 
	 * @see setNativeOTFFlag
	 */
	uint8 getNativeOTFFlag();

#endif /* ENABLE_NATIVE_OTF */

private:
	/* Some friend classes and methods needed so as to increase the performance */
	/* Friends classes */
	friend class LLMCallback;
	friend class GlyphIter;
	friend class GlyphObj;
	friend class LLMRunIter;
    /* Friend methods */
#ifdef ENABLE_TTF_FONT
	friend int LLM_GetContourCoords(void *, LLMGid, uint16, uint16 *, uint16 *);
#endif /* ENABLE_TTF_FONT */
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
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/LLManager.h,v 1.188 2012/03/01 11:24:14 himanshu Exp $
 *
 *    $Log: LLManager.h,v $
 *    Revision 1.188  2012/03/01 11:24:14  himanshu
 *    Fixing iOS sepcific warning.
 *
 *    Revision 1.187  2012/02/29 12:30:42  manish
 *    Adding improved integration of error-handling in Panorama and FF.
 *
 *    Revision 1.186  2012/02/09 14:21:47  manish
 *    Adding Native OTF support in Panorama.
 *
 *    Revision 1.185  2011/12/30 12:42:27  manish
 *    Adding graceful handling of asserts.
 *
 *    Revision 1.184  2011/12/30 07:14:21  mgupta
 *    Adding support for dynamically increasing font array.
 *
 *    Revision 1.183  2011/12/15 17:39:03  himanshu
 *    Updating iOS implementation.
 *
 *    Revision 1.182  2011/11/17 07:41:31  mgupta
 *    Adding new API setZoomFactor to enable text scaling.
 *
 *    Revision 1.181  2011/08/11 09:40:54  manish
 *    Moving all the LLM inline methods to the respective source files.
 *
 *    Revision 1.180  2011/07/14 09:29:54  mgupta
 *    Adding support to load OTFP coverage range data from the font file.
 *
 *    Revision 1.179  2011/06/30 05:17:41  himanshu
 *    Adding Smart Scale Core API's.
 *
 *    Revision 1.178  2011/06/29 05:44:44  himanshu
 *    Fixing Line Height Issue.
 *
 *    Revision 1.177  2011/06/14 08:55:57  himanshu
 *    Adding support for Direct Glyph metrics under ENABLE_DIRECT_METRICS macro.
 *
 *    Revision 1.176  2011/05/06 10:24:46  ljoshi
 *    Fixes for the warning errors in doxygen
 *
 *    Revision 1.175  2011/04/06 12:47:08  manish
 *    Adding Mantis issue fixes.
 *
 *    Revision 1.174  2011/04/06 12:08:20  manish
 *    Updating the reUpdateMParams method.
 *
 *    Revision 1.173  2011/03/23 10:27:04  manish
 *    Adding numUnicodes in the structure LLMStringMetrics. Modifying deleteterminationNode() to deleteNodes() so as to use it in measure string also.
 *
 *    Revision 1.172  2011/03/11 07:46:09  himanshu
 *    Updating GPOS Data code.
 *
 *    Revision 1.171  2011/03/09 09:52:59  himanshu
 *    Fixing termination in last line and Compile Issues.
 *
 *    Revision 1.170  2011/03/04 02:49:33  himanshu
 *    Fixing Space Wrap and Termination Issues.
 *
 *    Revision 1.169  2011/02/04 08:27:53  himanshu
 *    Fixing and adding support for new way to apply Termination Style.
 *
 *    Revision 1.168  2011/01/27 09:17:19  himanshu
 *    Fixing Samsung Termination issue with Tamil language.
 *
 *    Revision 1.167  2011/01/20 13:41:59  manish
 *    Adding support for Unicode Line Breaking Algorithm.
 *
 *    Revision 1.166  2010/12/16 09:04:51  manish
 *    Adding the support for enabling Run data cache.
 *
 *    Revision 1.165  2010/12/15 08:50:58  manish
 *    Moving the member clipFlag definition to proper place.
 *
 *    Revision 1.164  2010/10/05 13:40:59  manish
 *    Adding Clipping mode support - clipping of the last glyph in a line is now customizable. Also, the number of unclipped glyphs in a line can be received through the measureString method.
 *
 *    Revision 1.163  2010/09/09 14:14:14  himanshu
 *    Compile Issue Fix.
 *
 *    Revision 1.162  2010/09/09 12:54:53  himanshu
 *    Adding alphaFactor, width factor in transformation and user filter for OEM.
 *
 *    Revision 1.161  2010/09/06 11:28:19  manish
 *    Adding support for Run Level OTF.
 *
 *    Revision 1.160  2010/08/19 11:45:02  asharma
 *    Fixing compile issues and warnings for different macro combinations.
 *
 *    Revision 1.159  2010/08/13 08:04:58  himanshu
 *    Adding generic code for Bolt usage.
 *
 *    Revision 1.158  2010/07/26 10:22:22  himanshu
 *    Adding new API and fixing issues from OEM.
 *
 *    Revision 1.157  2010/07/20 12:57:00  himanshu
 *    Adding support for Memory Usage Reading.
 *
 *    Revision 1.156  2010/07/20 10:18:31  himanshu
 *    Adding support for Font Ratio.
 *
 *    Revision 1.155  2010/06/12 20:42:56  ljoshi
 *    Adding preprocessed OTF support and L2R Forced Rendering
 *
 *    Revision 1.154  2010/06/02 06:06:22  himanshu
 *    Adding support for Shadow Width.
 *
 *    Revision 1.153  2010/05/28 06:41:09  himanshu
 *    Adding support for exact width calculation in record structure.
 *
 *    Revision 1.152  2010/04/16 08:13:31  gaurav
 *    Adding support for user transformation under ENABLE_CHAR_TRANSFORMATION macro
 *
 *    Revision 1.151  2010/03/25 12:02:15  himanshu
 *    Fixing macro related compile issue fix.
 *
 *    Revision 1.150  2010/03/03 11:22:54  pmaheshwari
 *    Changes for delta layout feature.
 *
 *    Revision 1.149  2010/02/23 12:03:33  himanshu
 *    Shadow color and compiler error and warning fixes.
 *
 *    Revision 1.148  2010/02/22 10:56:05  himanshu
 *    Adding Shadow Color support.
 *
 *    Revision 1.147  2010/02/04 13:19:09  pmaheshwari
 *    Added support of pano API  LLManager::getLastStateValue() to all parameters as per pano reference doc.
 *
 *    Revision 1.146  2010/01/31 17:43:51  himanshu
 *    Cache issue fix in case of multiple Panorama instance.
 *
 *    Revision 1.145  2010/01/28 10:22:16  gaurav
 *    Changing API name getCacheInst() to getCache().
 *
 *    Revision 1.144  2010/01/18 19:11:46  ljoshi
 *    Comments fixed
 *
 *    Revision 1.143  2010/01/15 07:32:03  himanshu
 *    Adding Avoid Rect Support
 *
 *    Revision 1.142  2009/12/31 11:09:59  gaurav
 *    Added Low Level API to access the PANO cache instance.
 *
 *    Revision 1.141  2009/11/12 08:46:27  pmaheshwari
 *    Changes for the Glow Filter support.
 *
 *    Revision 1.140  2009/11/03 13:22:18  rpasricha
 *    Implementation of variable thickness for outline filter
 *
 *    Revision 1.139  2009/09/29 09:11:40  rpasricha
 *    Added API to set BorderWidth in bitmap border filter
 *
 *    Revision 1.138  2009/07/24 08:27:00  ljoshi
 *    Warning fix.
 *
 *    Revision 1.137  2009/07/21 03:29:34  rpasricha
 *    Implementation of Bold outline Filter and using algorithmic style function
 *
 *    Revision 1.136  2009/07/10 12:37:02  ljoshi
 *    Changes in comments for 5.0 release.
 *
 *    Revision 1.135  2009/05/25 09:53:47  ljoshi
 *    Comments Fix
 *
 *    Revision 1.134  2009/05/18 16:58:40  ljoshi
 *    Adding support for setFot thru InputStream
 *
 *    Revision 1.133  2009/04/09 04:09:59  himanshu
 *    Adding Support for termination Array.
 *
 *    Revision 1.132  2009/03/25 11:43:05  himanshu
 *    Adding Support for Windget/Text On Path feature.
 *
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
