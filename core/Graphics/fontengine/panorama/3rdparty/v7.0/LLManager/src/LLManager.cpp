/*
 * LLManager.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLManager.cpp,v 1.383 2012/03/01 11:24:14 himanshu Exp $
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Lokesh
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

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_LLMANAGER_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_JSTF_HEADER
#include LLM_PLACER_HEADER
#include FF_T2KEXTRA_HEADER
#include LLM_LLMFILTER_HEADER
#include LLM_SHAPING_HEADER
#ifdef ENABLE_EMBEDDED_FONT
#include LLM_DEFAULTFONT_HEADER
#endif 

#ifdef ENABLE_MAC_T1
#ifndef MAC_OS_X_VERSION_10_0
#include <resources.h>
#else
#include "CoreServices/CoreServices.h"
#endif 
#endif 


#ifdef ENABLE_LLE



#define LLM_SET_TVFILTER_PARAM(__tvFilter)							\
		__tvFilter.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) >> 4);\
																	\
		if(__tvFilter.dX <= 1)										\
		{															\
			__tvFilter.dX = 1;										\
		}															\
		else														\
		{															\
			__tvFilter.dX = 2;										\
		}											\
																	\
		__tvFilter.dY = __tvFilter.dX;								\
																	\
		__tvFilter.greyScaleLevel = this->greyScaleLevel;


#define DELETE_GID_NODE(__gNode, __gHead, __gTail, __gStart, __gEnd)					\
																						\
				if(__gNode->data.rData != NULL)											\
				{																		\
					deleteMemListNode(this->reposMemMan, (uint8*)__gNode->data.rData);	\
				}															\
																						\
				__gNode = (GidListNode *)LLMDELETENODEL(__gNode, __gHead, __gTail, __gStart, __gEnd, this->gidListMemMan);

#define DEFAULT_BOLD_PCT 5
#ifdef ENABLE_COLORBORDERS
#define DEFAULT_BORDER_WIDTH 0
#endif 
#ifdef ENABLE_OUTLINEFILTER
#define DEFAULT_OUTLINE_WIDTH 0
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
#define DEFAULT_SHADOW_WIDTH 0xFF
#endif 

#ifdef ENABLE_DELTA_LAYOUT
#define DELTA_TEXT_STRING_LENGTH 128
#define DELTA_UTF_STRING_LENGTH 256
#endif 

#ifdef ENABLE_NATIVE_OTF
#define LLM_GET_OTF_CLASS(__to, __from)	\
		if(this->useNativeOTF)			\
		{								\
			__to = getNativeOTFClass();	\
		}								\
		else							\
		{								\
			__to = __from;				\
		}
#else
#define LLM_GET_OTF_CLASS(__to, __from)	\
		__to = __from;
#endif 


#ifdef ENABLE_LCD_SUPPORT
static const uint16 LcdCommands[LLManager::LcdMaxOrientation] =
{
	T2K_LCD_MODE | EXT_HOR_RGB,
	T2K_LCD_MODE | EXT_HOR_BGR,
	T2K_LCD_MODE | EXT_VER_RGB,
	T2K_LCD_MODE | EXT_VER_BGR
};
#endif 

static const uint16 GridFitCommands[] =
{
	0				,	
	T2K_NAT_GRID_FIT,	
	T2K_GRID_FIT	,	
	T2K_TV_MODE		,	
	T2K_TV_MODE_2	,	
	T2K_Y_ALIGN         
};

#ifdef __cplusplus
extern "C" {            
#endif  
	
const uint8 * LLM_getUniData();

#ifdef __cplusplus
}
#endif  

#ifdef ENABLE_DYNAMIC_COLOR
static const int sizeOfMemBufTypeArray[] =
{
	sizeof(LLM_MEM_BUF_TYPE_MONO),
	sizeof(LLM_MEM_BUF_TYPE_GRAY),
	sizeof(LLM_MEM_BUF_TYPE_888),
	sizeof(LLM_MEM_BUF_TYPE_666),
	sizeof(LLM_MEM_BUF_TYPE_565),
	sizeof(LLM_MEM_BUF_TYPE_555),
	sizeof(LLM_MEM_BUF_TYPE_332),
	sizeof(LLM_MEM_BUF_TYPE_323),
	sizeof(LLM_MEM_BUF_TYPE_233),
	sizeof(LLM_MEM_BUF_TYPE_A888)
};
#endif 


#ifdef ENABLE_MULTIPLE_INSTANCE
LLManager::LLMFont * LLManager::llmFontArray = NULL;
uint16 LLManager::maxFontNum = LLM_MAX_NUM_FONTS;
FF_CM_Class	* LLManager::cache;
int LLManager::numRef = 0;
#ifdef ENABLE_CACHE_RESIZE
uint32	LLManager::cacheSize;
#endif  
#endif 

#ifdef ENABLE_LLMANAGER_NEWDELETE

LLManager::LLManager()
{
	LLManagerCtor();
}


LLManager::~LLManager()
{
	LLManagerDtor();
}

#endif 

void
LLManager::LLManagerCtor()
{
#ifdef ENABLE_GRACEFUL_HANDLING
	 
	 LLMEnv * tempLLMEnv = &this->llmEnv;
	 this->llmEnv.numAPIs = 0;
#endif 

	 LLM_ParentAPISetjmp();
	 LLM_IncNumAPIsInJumpBuf();

#ifdef ENABLE_MULTIPLE_INSTANCE
	LLManager::numRef ++;
#endif 

	

	this->originX = 0;
	this->originY = 0;

	
	this->xRes = SCREEN_X_RES;
	this->yRes = SCREEN_Y_RES;

	this->uniData = LLM_getUniData();

	this->bufferWidth = this->bufferHeight = this->logicalWidth = 0;

	
	fontInst.scaler = NULL;
	fontInst.font = NULL;
	fontInst.in = NULL;
	this->lHead = NULL;
	this->lTail = NULL;
	this->rHead = NULL;
	this->rTail = NULL;

#ifdef ENABLE_MARKCLASS_CHECK
	this->checkMarkClass = 0;
#endif 
	
#ifdef ENABLE_FRACTIONAL_SIZE
	this->fracSizeMode = 0;
	this->fracPenCommand = 0;
#endif 
	
	
	 this->errCode = 0;
	 
#ifndef ENABLE_TINY_PROFILE
	 this->gridfitMode = LLMNativeGridFit;
#else
	 this->gridfitMode = 0x01;
#endif 
	 this->command = LLM_RENDER_COMMAND;
#ifdef ENABLE_GASP_SUPPORT
	 this->origCommand = this->command;
#endif 
	 this->fontSize = LLM_SET_FROM_INT_FONTSIZE(10);

#ifdef MULTIPLE_FONT_SUPPORT
	 
	 this->fontID = 0;
#endif 

#ifndef ENABLE_TINY_PROFILE
	 
	 this->fontStyle = LLMFontPlain;
    
	 
	 this->skewFactor = 0;
    
     
	 this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 

	 
	 this->penX = this->penY = 0;

#ifdef ENABLE_CACHE
	 
	 this->cacheFilter = 0;
#endif 
	
#ifdef ENABLE_LLM_MEMORY_VALIDATION
	 this->totalRAM = 0;
#endif 

	 
	 this->greyScaleLevel = BLACK_AND_WHITE_BITMAP;

#ifdef ENABLE_GASP_SUPPORT
	 this->origGrayscaleLevel = BLACK_AND_WHITE_BITMAP;
#endif 

#ifdef ENABLE_MULTIPLE_INSTANCE
	 if(LLManager::numRef == 1)
#endif 
	 {
#ifdef ENABLE_CACHE
#ifdef ENABLE_CACHE_RESIZE
		 this->cacheSize = DEFAULT_CACHE_SIZE;
#endif 

		 
		 this->cache = FF_CM_New(DEFAULT_CACHE_SIZE, &errCode);
		 LLM_AssertZeroError();
#endif 

		 maxFontNum = LLM_MAX_NUM_FONTS;
		 
		 if(maxFontNum == 1)
		 {
			maxFontNum = 2;
		 }

		 size_t llmFontArraySize = (size_t)(maxFontNum * sizeof(LLMFont));

		 llmFontArray = (LLMFont *)CLIENT_MALLOC(llmFontArraySize);

		 
		 CLIENT_MEMSET(this->llmFontArray, 0, llmFontArraySize);
	 }

	 this->commonMemObject = tsi_NewMemhandler( &errCode );
	 LLM_AssertZeroError();

	 
	 this->clistMemObject = tsi_NewMemhandler( &errCode);
	 LLM_AssertZeroError();

	 this->gHead = NULL;
	 this->gTail = NULL;
	 this->uHead = NULL;
	 this->uTail = NULL;

	 
	 this->gidListMemMan  = createMemMan(clistMemObject, sizeof(GidListNode), 64 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->uniListMemMan  = createMemMan(clistMemObject, sizeof(UniListNode), 64 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->lineListMemMan = createMemMan(clistMemObject, sizeof(LineListNode), 16 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->recListMemMan  = createMemMan(clistMemObject, sizeof(LineRecListNode), 8 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->runListMemMan = createMemMan(clistMemObject, sizeof(RunListNode), 16 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->reposMemMan = createMemMan(clistMemObject, sizeof(ReposData), 16 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));

	 this->placeHolder.gListMan = this->gidListMemMan;
	 this->placeHolder.uListMan = this->uniListMemMan;

	 this->placeHolder.gHead = &this->gHead;
	 this->placeHolder.gTail = &this->gTail;

	 this->placeHolder.uHead = &this->uHead;
	 this->placeHolder.uTail = &this->uTail;

#ifdef ENABLE_GRACEFUL_HANDLING
	
#ifdef ENABLE_LLM_WIDGET_SUPPORT
	this->widgetMemMan = NULL;
#endif 
#ifdef ENABLE_AVOID_RECTS
	this->avoidRectMemMan = NULL;
#endif 
#ifdef ENABLE_RUN_LEVEL_OTF
	this->rLevelOTF.otfListMemMan = NULL;
	this->rLevelOTF.featureIndexMemMan = NULL;
	this->rLevelOTF.otfMemMan = NULL;
#endif 
#ifdef ENABLE_RUNDATA_CACHE
	this->runDataMemMan = NULL;
#endif 
#endif 

#ifndef LLM_COLOR_FORMAT_MONO

	 
	 this->aliasMode = LLMNoAntialias;

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
	 this->filterParam.lineParams.mode = 0;
#endif 
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
#ifdef ENABLE_LCD_SUPPORT
	 
	this->lcdOrientation = LcdHRGB;
#endif 
	 
	 this->foreGroundR = this->foreGroundG = this->foreGroundB = 0;
	 this->backGroundR = this->backGroundG = this->backGroundB = 255;
#ifdef ENABLE_COLORBORDERS
	 this->outR = this->outG = this->outB =0;
#endif 

	 
	 this->foreColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->foreGroundR, this->foreGroundG, this->foreGroundB);
	 this->backColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->backGroundR, this->backGroundG, this->backGroundB);

#ifdef ENABLE_T2K_TV_EFFECTS
	 
	 this->filterParam.tvfilterParams.Red = this->foreGroundR;
	 this->filterParam.tvfilterParams.Green = this->foreGroundG;
	 this->filterParam.tvfilterParams.Blue = this->foreGroundB;

	 
	 this->filterParam.tvfilterParams.selector = 0x00;
#endif 

#ifdef ENABLE_GLOWFILTER
	 
	 this->filterParam.glowParams.spread = 0;
	 this->filterParam.glowParams.glow = 0;
	 this->filterParam.glowParams.glowR = 0;
	 this->filterParam.glowParams.glowG = 0;
	 this->filterParam.glowParams.glowB = 0;
#endif 

#ifdef ENABLE_LCD_SUPPORT
	 
	 this->flagColorChangedSubpixel = 0;

	 
	 this->colorTable = FF_NewColorTable(this->commonMemObject,
		 backGroundR, backGroundG, backGroundB,
		 foreGroundR, foreGroundG, foreGroundB );
#ifdef ENABLE_ALPHA_CHANNEL	
	this->origColorTable = FF_GetColorTable();
#endif 
#endif 
#endif 

#ifndef ENABLE_TINY_PROFILE
	 
	 this->fontInfoString = NULL;
#endif 

#ifdef ENABLE_OTF
	 
	 fontInst.otf = NULL;

	 
	 fontInst.isOTF = 0;
#endif 

#ifndef ENABLE_TINY_PROFILE
	 
	 CLIENT_MEMSET(this->callbacks, 0, sizeof(this->callbacks));
#endif 

	 
	 this->extenderVal.extender = (uint8)LLMNoExtender;
	 
	 this->extenderVal.unicode = 0;

#ifndef ENABLE_TINY_PROFILE
	 
	 this->lineAlignment = LLMLeftAligned;
#endif 

#ifdef ENABLE_LINEGAP
	 
	 this->lineGap = 0;
	 this->beforeRecordGap = 0;
	 this->afterRecordGap = 0;
#endif 

	 
	 this->platformID = 3;
	 this->platformSpecificID = 1;

	 this->curFontID = 0xFFFF;

#ifdef ENABLE_LLM_EXTENSION
	 
	this->extMemObject = tsi_NewMemhandler( &errCode);
	LLM_AssertZeroError();
#endif 

#ifdef ENABLE_EMBEDDED_FONT
#ifdef ENABLE_MULTIPLE_INSTANCE
	 if(LLManager::numRef == 1)
#endif 
	 {
		 
		 setFont(&defFontData[0], defFontSize, 0);
		 selectFont(0);
		 CLIENT_ASSERT( errCode == 0 );

		 
		 
		 
		 
	 }
#endif 

#ifndef ENABLE_TINY_PROFILE
	 
	 this->leftIndent  = 0;
	 this->rightIndent = 0;
#endif 
    
#ifndef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	 this->indentSpace = 0;
#endif 
 	 
#ifdef ENABLE_OTF
	 this->placeHolder.llManager = this;
	 this->placeHolder.llmEnv = &this->llmEnv;
#ifdef ENABLE_INDIC_SHAPING
	 
	 this->placeHolder.mem = this->commonMemObject;
	 this->placeHolder.outLoc = NULL;
#endif 

#ifdef ENABLE_MATRA_ADJUST
	this->placeHolder.lenAdjs = 8;
	this->placeHolder.numAdjs = 0;
	this->placeHolder.phAdj = (PhMatraAdjustPair *)tsi_AllocMem(this->placeHolder.mem, sizeof(PhMatraAdjustPair) * this->placeHolder.lenAdjs);
#endif 	
		
	 
	 createPlaceHolder(&this->placeHolder, NULL, NULL, &gHead, &gTail);

	 
	 setFontInfo(&this->placeHolder, fontInst.otf, fontInst.scaler);
#endif 

#ifndef ENABLE_TINY_PROFILE
	 this->boldPercent = DEFAULT_BOLD_PCT;
#ifdef ENABLE_COLORBORDERS
	 this->borderWidth = DEFAULT_BORDER_WIDTH;
#endif 
#ifdef ENABLE_OUTLINEFILTER
	 this->outlineWidth = DEFAULT_OUTLINE_WIDTH;
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
	 this->shadowWidth = DEFAULT_SHADOW_WIDTH;
#endif 
	 this->userSkewFactor = (1 << 5);
#endif 

	 
	 setFilterParamValues();

#ifndef ENABLE_TINY_PROFILE
	 
	 this->filterParam.filterTag = 0;
#endif 
#if defined(ENABLE_BOLD_OUTLINEFILTER) || defined(ENABLE_ALGORITHMIC_STYLE)
	 this->algStyle.StyleFunc = NULL;
	 this->algStyle.StyleMetricsFunc = NULL;
#endif 

#ifdef ENABLE_SBIT
	 
	 this->enableSbits = 1;
#endif 

#ifdef ENABLE_GASP_SUPPORT
	 this->enableGasp = 0;
#endif 

	 
	 this->inputFormat = LLMInputFormatUnicode;

#ifndef ENABLE_TINY_PROFILE
	 
	 this->textWrapping = 1;
#endif 

#ifdef ENABLE_LINE_CAPACITY_INCREASE
	 this->ensureNumLines = 1;
#endif 

#ifdef ENABLE_KERNING
	 this->kernPair = NULL;
#endif 

#ifdef ENABLE_SBIT
	 this->reqSbitsDepth = 0;
#endif 

#ifdef ENABLE_NEW_RUN_CALLBACK
	 this->uniCallback.array = NULL;
	 this->uniCallback.handle = NULL;
	 this->uniCallback.length = 0;
	 this->uniCallback.index = 0;
#endif 

#ifdef ENABLE_USER_LINEBREAK
	 this->lineBreakCallback = NULL;
#endif 

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
 	 this->defaultFontID = 0xFFFF;
	 CLIENT_MEMSET(scriptToFontMap, 0xFF, sizeof(scriptToFontMap));
#endif 

#ifdef ENABLE_INTERCHAR_SPACING
	 this->interCharSpace = 0;
#endif 

#ifdef ENABLE_DYNAMIC_COLOR
	 this->colorLayout = LLMColorLayout_Default;
#ifdef LLM_COLOR_FORMAT_RGB
	 this->colorFormat   = LLMColorFormat_RGB;
#else
	 this->colorFormat   = LLMColorFormat_BGR;
#endif 
     placeGlyphOnBuffer = placeGlyphOnBufferMethodArray[this->colorLayout];
	 drawHLine          = drawHLineMethodArray[this->colorLayout];
	 clearAreaPtr       = clearAreaMethodArray[this->colorLayout];
#endif 

#ifdef ENABLE_ALPHA_CHANNEL
	 this->alphaBuffer = NULL;
#endif 

	
	
	

#ifdef ENABLE_LINES_STYLES
	 this->lineStyleFlag = 0;
#endif 

#ifdef ENABLE_TAB_PROCESSING
	this->tabSpace = DEFAULT_NUM_TAB_PIXELS;

#ifdef ENABLE_TABSTOP
	tabstopArray = NULL;
	tabstopArrayLength = 0;
#endif 
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
	this->llmUniRangeArrayLen = 0;
	this->llmUniRangeArray = NULL;
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	this->llmTerminationCount = 0;
	this->terminationUnicode  = 0;
	this->terminationUniCount = 0;
	this->llmTerminationHeight = 0;

#ifndef ENABLE_TINY_PROFILE
	this->terminationArray = NULL;
#endif 

	this->terminationRenderLength = 0;
	this->terminationRecordFlag = 0x00;
#endif 

#ifdef ENABLE_AUTO_KERNING
	this->enableAutoKerning = 0;
#endif 
	
#ifdef ENABLE_LINE_COLOR
	this->lineColorArray[0] = 0;
	this->lineColorArray[1] = 0;
	this->lineColorArray[2] = 0;	
#endif 

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	this->llmUnicodeImage = NULL;
	this->unicodeImageIndex = 0;
#endif 
	
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	this->bidirControl = (uint8)LLMDefaultBidi;
#endif 
	
#ifdef ENABLE_LLE_STRING_METRICS
	this->mParam = NULL;
#endif 
	
#ifdef ENABLE_LLM_WIDGET_SUPPORT
	this->widgetHead = NULL;
	this->widgetTail = NULL;
	this->widgetMem  = tsi_NewMemhandler( &errCode );
	this->widgetMemMan  = createMemMan(widgetMem, sizeof(LLMWidgetStruct), 8 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
#endif 

#ifdef ENABLE_AVOID_RECTS
	this->avHead = NULL;
	this->avTail = NULL;
	this->avExtender = LLMNoExtender;
	this->avoidRectCount = 8;
	this->yMinAvRect = 0xFFFF;
	this->yMinHeightRect = 0;
	this->avoidRectMemMan  = createMemMan(clistMemObject, sizeof(LLMAvoidRect), 16 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	this->rectPtrArray = (LLMAvoidRectHandle *)tsi_AllocMem(clistMemObject, (sizeof(LLMAvoidRectHandle) * this->avoidRectCount));
	this->rectPtrArray[0] = NULL;
#endif 

#ifndef ENABLE_TINY_PROFILE
	this->numLineCount = 0;
	this->numUnicodeCount = 0;
	this->numGlyphCount = 0;
	this->lastPenX = 0;
	this->lastPenY = 0;
#endif 
    
#ifndef LLM_NO_COLOR_LCD_FILTERS
#ifdef ENABLE_T2K_TV_EFFECTS
	this->shadowR = 192;
	this->shadowG = 192;
	this->shadowB = 192;
#endif 
#endif 
#ifdef ENABLE_DELTA_LAYOUT
	this->pRemainingString = NULL;
	this->isStringEnd = 0;
	this->isDeltaLayout = 0;
	this->checkSyllableEnd = 0;
#endif 

#ifdef ENABLE_CHAR_TRANSFORMATION
	this->glyphTransMatType = 0;
	this->glyphTransMat.t00 = this->glyphTransMat.t01 = this->glyphTransMat.t10 = this->glyphTransMat.t11 = 0;
	this->widthTransRatio = 10;
#endif 

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	this->gposStruct = NULL;
	this->numRuns = 0x00;
	this->currRunIndex = 0x00;
	this->currGPOSGidInd = 0x00;
	this->prevGPOSGidInd = 0x00;
#endif 


#ifdef ENABLE_RUN_LEVEL_OTF

	 this->rLevelOTF.runOTFFeaturesTable = (RunLevelOTFEntry *)tsi_AllocMem(clistMemObject, (sizeof(RunLevelOTFEntry) * RUN_LEVEL_OTF_HASH_SIZE));
	 CLIENT_MEMSET(this->rLevelOTF.runOTFFeaturesTable, 0, (sizeof(RunLevelOTFEntry) * RUN_LEVEL_OTF_HASH_SIZE));

	 this->rLevelOTF.otfListMemMan = createMemMan(clistMemObject, sizeof(RunOTFFeaturesList), 1 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
	 this->rLevelOTF.featureIndexMemMan = createMemMan(clistMemObject, sizeof(OTFFeatureList), 1 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));

	 this->rLevelOTF.gsubHead = this->rLevelOTF.gsubTail = NULL;

	 this->rLevelOTF.gposHead = this->rLevelOTF.gposTail = NULL;

	 this->rLevelOTF.otfMemMan = createMemMan(clistMemObject, sizeof(OTFFeatureList), 1 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));

	 this->rLevelOTF.callbackOTFPtr = NULL;
#endif 

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
	this->alphaFactor = 100;
#endif 

#ifdef ENABLE_USER_FILTERS
	this->llmUserFilter.filterMethod = NULL;
	this->llmUserFilter.param = NULL;
#endif 

#ifndef ENABLE_TINY_PROFILE
	
	this->clipFlag = 1;
#endif 


#ifdef ENABLE_RUNDATA_CACHE
	this->runDataHead = NULL;
	this->runDataTail = NULL;
	this->runDataMemMan = createMemMan(clistMemObject, sizeof(RunDataListNode), 16 INCLUDE_ARG_GRACEFULLY(tempLLMEnv));
#endif 

	 LLM_DecNumAPIsInJumpBuf();

	 LLM_AfterLongjmpDestructor();

#ifdef ENABLE_NATIVE_OTF
	isNativeOTFApplied = 0x00;
	useNativeOTF = 0x00;
	this->placeHolder.isNativeOTFCall = 0x00;
#endif 

#ifdef ENABLE_GRACEFUL_HANDLING
	 removedFontID = -1;
#endif 

	 LLM_DecNumAPIsInJumpBuf();

	 LLM_AfterLongjmpDestructor();

}


void
LLManager :: LLManagerDtor()
{
	int i;

#ifdef ENABLE_MULTIPLE_INSTANCE
	LLManager::numRef --;
#endif 

#ifdef ENABLE_CACHE
	if (this->cache)
	{
		FF_CM_SetFilter(this->cache, 0, NULL, NULL);
	}
#endif 

#ifdef ENABLE_MULTIPLE_INSTANCE
	if(LLManager::numRef == 0)
#endif 
	{
		for(i = 0; i < maxFontNum; i ++)
		{
			freeFont(&llmFontArray[i]);

			if(llmFontArray[i].mem != NULL)
			{
				tsi_DeleteMemhandler(llmFontArray[i].mem);
			}
		}

		CLIENT_FREE(llmFontArray);

#ifdef ENABLE_CACHE
		
		FF_CM_Delete(this->cache, &this->errCode);
#endif 
	}

#ifdef ENABLE_LCD_SUPPORT
	
	FF_DeleteColorTable(this->commonMemObject, this->colorTable);
#endif 

#ifndef ENABLE_TINY_PROFILE
	
	if(this->fontInfoString != NULL)
	{
		tsi_DeAllocMem(this->commonMemObject, this->fontInfoString);
	}
#endif 

#ifndef ENABLE_TINY_PROFILE
	
	DeleteCallbacks();
#endif 

#ifdef ENABLE_KERNING
	
	if(this->kernPair != NULL)
	{
		tsi_DeAllocMem(this->commonMemObject, this->kernPair);
	}
#endif 

	
	deletePlaceHolder(&this->placeHolder);

	
	tsi_DeleteMemhandler(this->commonMemObject);

#ifdef ENABLE_AVOID_RECTS
	tsi_DeAllocMem(this->clistMemObject, this->rectPtrArray);
	deleteMemMan(this->avoidRectMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
#endif 

	
	deleteMemMan(this->gidListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->uniListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->lineListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->recListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->runListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->reposMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));

#ifdef ENABLE_LLM_WIDGET_SUPPORT
	
	deleteMemMan(this->widgetMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	tsi_DeleteMemhandler(this->widgetMem);
#endif 


#ifdef ENABLE_LLM_EXTENSION
	tsi_DeleteMemhandler(this->extMemObject);
#endif 

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	if(this->gposStruct)
	{
		for(int ii = this->numRuns - 1; ii >= 0 ; ii--)
		{
			if(this->gposStruct[ii].gposArray != NULL)
			{
				CLIENT_FREE(this->gposStruct[ii].gposArray);
			}
		}
		CLIENT_FREE(this->gposStruct);
		this->gposStruct = NULL;
	}
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
	tsi_DeAllocMem(this->clistMemObject, this->rLevelOTF.runOTFFeaturesTable);

	deleteMemMan(this->rLevelOTF.otfListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->rLevelOTF.featureIndexMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	deleteMemMan(this->rLevelOTF.otfMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
#endif 

#ifdef ENABLE_RUNDATA_CACHE
	deleteMemMan(this->runDataMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
#endif 

	tsi_DeleteMemhandler(this->clistMemObject);

}


void
LLManager :: setRenderingArea(LLM_MEM_BUF_TYPE * buffer, uint32 width,
							   uint32 height)
{

	this->memoryBuffer = buffer;
	this->bufferWidth = width;
	this->bufferHeight = height;

	if(this->logicalWidth == 0)
	{
		this->logicalWidth = this->bufferWidth;
	}

#ifndef ENABLE_DYNAMIC_COLOR
#ifdef LLM_COLOR_FORMAT_MONO
	this->bufferRowBytes = (this->bufferWidth + 7)>> 3;
#elif defined(LLM_COLOR_FORMAT_GRAY)
	this->bufferRowBytes = this->bufferWidth;
#else
	this->bufferRowBytes = (this->bufferWidth << 2);
#endif 
#else
	if(this->colorLayout == LLMColorLayout_MONO)
	{
		this->bufferRowBytes = (this->bufferWidth + 7)>> 3;
	}
	else if(this->colorLayout == LLMColorLayout_GRAY)
	{
		this->bufferRowBytes = this->bufferWidth;
	}
	else
	{
		this->bufferRowBytes = (this->bufferWidth * sizeOfMemBufTypeArray[this->colorLayout]);
	}
#endif 

}

#ifdef ENABLE_ALPHA_CHANNEL
void
LLManager::setAlphaBuffer(uint8 *alphaBuffer)
{
	this->alphaBuffer = alphaBuffer;
}
#endif 

void
LLManager::removeFont(int fontID)
{
	LLM_ParentAPISetjmp();

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	int i;
#endif 
	int j;

	
	LLM_IncNumAPIsInJumpBuf();

	LLM_FillErrCode((fontID < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);

	if(this->llmFontArray[fontID].font != NULL)
	{
		if((this->llmFontArray[fontID].font->numberOfLogicalFonts > 1) && (this->llmFontArray[fontID].in != NULL))
		{
			for(j = 0 ;j < maxFontNum ;j++)
			{
				if((this->llmFontArray[j].font != NULL) &&
				   (this->llmFontArray[j].in == NULL) &&
				   ((this->llmFontArray[j].font->in == this->llmFontArray[fontID].in)
#ifdef ENABLE_MAC_RFORK
					|| ((this->llmFontArray[j].font->rfork != NULL) && (this->llmFontArray[j].font->rfork->origIn == this->llmFontArray[fontID].in))
#endif 
#ifdef ENABLE_WINFNT
					|| ((this->llmFontArray[j].font->winFnt != NULL) && (this->llmFontArray[j].font->winFnt->origIn == this->llmFontArray[fontID].in))
#endif 
                   )
				   && (j != fontID))
				{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
					for(i = 0; i < LLM_MAX_OTF_SCRIPT_ID; i++)
					{
						if(scriptToFontMap[i] == j)
						{
							scriptToFontMap[i] = 0xFFFF;
							break;
						}
					}
#endif 

					freeFont(&this->llmFontArray[j]);

				}
			}
		}

		if (this->fontInst.font ==  this->llmFontArray[fontID].font)
		{
			this->fontInst.font = NULL;
			this->fontInst.scaler = NULL;
		}

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
		
		

		
		for(i = 0; i < LLM_MAX_OTF_SCRIPT_ID; i++)
		{
			if(scriptToFontMap[i] == fontID)
			{
				scriptToFontMap[i] = 0xFFFF;
				break;
			}
		}
#endif 

		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
		
		
		freeFont(&this->llmFontArray[fontID]);

		
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
		
		if(isValidFont(defaultFontID))
		{
			this->selectFont(this->defaultFontID);
		}
		else
#endif 
		{
			for(j = 0; j < maxFontNum; j++)
			{
				if(this->llmFontArray[j].font != NULL)
				{
					this->selectFont(j);
					
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
					this->defaultFontID = (uint8)j;
#endif 
					break;
				}
			}
		}
	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();
}


#ifdef ENABLE_SCRIPT_TO_FONT_MAP

void
LLManager::setDefaultScriptFont(int fontID)
{
	LLM_FillErrCode(((fontID < maxFontNum) && (this->llmFontArray[fontID].font != NULL)), LLM_ERR_INVALID_INPUT_FONT_ID);
	this->defaultFontID = (uint16)fontID;
}

int
LLManager::getDefaultScriptFont()
{
	return this->defaultFontID;
}

void
LLManager::mapFontToScript(int fontID, LLMScriptName script)
{
	LLM_FillErrCode(((fontID < maxFontNum) && (this->llmFontArray[fontID].font != NULL) && (script < LLM_MAX_OTF_SCRIPT_ID))
							 , LLM_ERR_INVALID_INPUT_FONT_ID_OR_SCRIPT);

	this->scriptToFontMap[script] = (uint16)fontID;

}

void
LLManager::clearMapFontToScript(int fontID)
{
	int script;

	
	for(script = 0; script < LLM_MAX_OTF_SCRIPT_ID; script ++)
	{
		if(this->scriptToFontMap[script] == (uint16)fontID)
		{
			this->scriptToFontMap[script] = 0xFFFF;
		}
	}

}

int
LLManager::getFontMapped(LLMScriptName script)
{
	LLM_FillErrCodeRetNeg((script < LLM_MAX_OTF_SCRIPT_ID), LLM_ERR_INVALID_INPUT_SCRIPT);

	return (int16)this->scriptToFontMap[script];
}

#endif 


#ifndef ENABLE_TINY_PROFILE
#ifdef ENABLE_FONT_FILE_SUPPORT

void
LLManager::setFont(const char * fileName, int fontID)
{
	LLM_ParentAPISetjmp();

	uint32 count;
	LLMFont * llmFont;

	
	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	if(this->curFontID == (uint16)fontID)
	{
		this->curFontID = 0xFFFF;
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
	
	
	freeFont(llmFont);

     
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
		LLM_AssertZeroError();
	}

	LLM_Setjmp()
	
	llmFont->fontBuffer = loadFileData(fileName, &count, llmFont->mem);

	
	LLM_CHECK_AND_LOAD_MAC_T1(llmFont, fileName, count);

	if((llmFont->fontBuffer != NULL) && (count > 0))
	{
#ifndef ENABLE_ALTERNATE_FONT_STREAM
		setFont(llmFont->fontBuffer, count, llmFont);
#else
		setFont(llmFont->fontBuffer, count, NULL, 0, llmFont);
#endif 
	}

	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf()
	LLM_AfterLongjmpRemFont(fontID)

}

#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager::setFont(const char * fileName, const char * altFileName, int fontID)
{
	LLM_ParentAPISetjmp();
	uint32 count;
	uint32 altCount;
	LLMFont * llmFont;

	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	if(this->curFontID == (uint16)fontID)
	{
		this->curFontID = 0xFFFF;
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
	
	
	freeFont(llmFont);

	
	if(llmFont->mem == NULL)
	{
		llmFont->mem = tsi_NewMemhandler( &errCode );
		LLM_AssertZeroError()( errCode == 0 );
	}

	LLM_Setjmp();
	
	llmFont->fontBuffer = loadFileData(fileName, &count, llmFont->mem);
	
	
	LLM_CHECK_AND_LOAD_MAC_T1(llmFont, fileName, count);
	
	
	if((altFileName != NULL) && (llmFont->fontBuffer != NULL) && (count > 0))
	{
		llmFont->altFontBuffer = loadFileData(altFileName, &altCount, llmFont->mem);
		setFont(llmFont->fontBuffer, count, llmFont->altFontBuffer, altCount, llmFont);
	}

	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}
#endif 

#endif 

void
LLManager::setFont(int parentID, int subFontIndex, int fontID)
{
	LLM_ParentAPISetjmp();
	LLMFont * llmFont;
	T2K_AlgStyleDescriptor *stylePtr = NULL;

	
	LLM_IncNumAPIsInJumpBuf();

    LLM_FillErrCode((parentID < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	EXPAND_LLMFONTARRAY(fontID);

	llmFont = &this->llmFontArray[parentID];

	LLM_FillErrCode((subFontIndex < llmFont->font->numberOfLogicalFonts), LLM_ERR_INVALID_INPUT_SUBFONT_ID);

	if(this->curFontID == (uint16)fontID)
	{
		this->curFontID = 0xFFFF;
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
	
	
	freeFont(&this->llmFontArray[fontID]);

	
	if(this->llmFontArray[fontID].mem == NULL)
	{
		this->llmFontArray[fontID].mem = tsi_NewMemhandler( &errCode );
		LLM_AssertZeroError();
	}

	LLM_Setjmp();
	
	llmFontArray[fontID].font   = FF_New_sfntClass(llmFontArray[fontID].mem,llmFont->fontType, subFontIndex, llmFont->in, NULL, stylePtr, &errCode );
	LLM_FF_ERRCODE_ASSERT;
	
	llmFontArray[fontID].scaler = NewT2K( llmFontArray[fontID].font->mem, llmFontArray[fontID].font, &errCode );
	LLM_FF_ERRCODE_ASSERT;

	
	LLM_SET_FILTER_MANUALLY(llmFont->scaler);
	
	
	LLM_SET_FRAC_SIZE_PROP(llmFont->scaler, this->fracSizeMode);
	
	Set_PlatformID(llmFontArray[fontID].scaler, this->platformID);
	Set_PlatformSpecificID(llmFontArray[fontID].scaler, this->platformSpecificID);

#ifdef ENABLE_LLM_EXTENSION
	if(setEmbeddedFontFamilyAndStyle(&(this->llmFontArray[fontID])) == 0)
	{
		
		freeFont(&(this->llmFontArray[fontID]));
	}
#endif 

	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}
#endif 

void
LLManager :: setFont(const uint8 * byteArray, uint32 length, int fontID)
{
#ifdef ENABLE_EMBEDDED_FONT
	LLM_CheckAndSetjmp();
#else
	LLM_ParentAPISetjmp()
#endif 
	LLMFont * llmFont;

	
	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	if(this->curFontID == (uint16)fontID)
	{
		this->curFontID = 0xFFFF;
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}

	
	freeFont(llmFont);

	LLM_Setjmp();

#ifndef ENABLE_ALTERNATE_FONT_STREAM
	setFont(byteArray, length, llmFont);
#else
	setFont(byteArray, length, NULL, 0, llmFont);
#endif 

	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}

#ifndef ENABLE_TINY_PROFILE
#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager :: setFont(const uint8 * byteArray, uint32 length, const uint8* altByteArray, uint32 altLength, int fontID)
{
	LLM_ParentAPISetjmp();
	LLMFont * llmFont;

	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	if(this->curFontID == (uint16)fontID)
	{
		this->curFontID = 0xFFFF;
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
	
	
	freeFont(llmFont);

	LLM_Setjmp();
	setFont(byteArray, length, altByteArray, altLength, llmFont);
	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}
#endif 


void
LLManager::setFont(InputStream * in, int fontID)
{
	LLM_ParentAPISetjmp();
	LLMFont * llmFont;

	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	
	if(llmFont->mem == NULL)
	{
		llmFont->mem = tsi_NewMemhandler( &errCode );
		LLM_AssertZeroError();
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}

	
	freeFont(llmFont);

	llmFont->in = in;

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	llmFont->altIn = NULL;
#endif 

	LLM_Setjmp();
	setFont(llmFont);
	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}

#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager::setFont(InputStream * in, InputStream * altIn, int fontID)
{
	LLM_ParentAPISetjmp();
	LLMFont * llmFont;

	LLM_IncNumAPIsInJumpBuf();

	EXPAND_LLMFONTARRAY(fontID);
	llmFont = &this->llmFontArray[fontID];

	
	if(llmFont->mem == NULL)
	{
		llmFont->mem = tsi_NewMemhandler( &errCode );
		LLM_AssertZeroError();
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}

	
	freeFont(llmFont);

	llmFont->in = in;
	llmFont->altIn = altIn;

	LLM_Setjmp();
	setFont(llmFont);
	LLM_SimplyRemoveFont();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

}
#endif 
#endif 

void
LLManager::selectFont (int fontID)
{
#ifdef ENABLE_GRACEFUL_HANDLING
	this->removedFontID = -1;
#endif 

	LLM_CheckAndSetjmp();
	LLM_IncNumAPIsInJumpBuf();

	LLM_FillErrCode((fontID < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	this->fontInst = this->llmFontArray[fontID];
	LLM_FillErrCode((fontInst.font != NULL), LLM_ERR_INVALID_INPUT_NO_FONT_SELECTED);

	if(this->curFontID != fontID)
	{
		this->curFontID = (uint16)fontID;
		
#if defined(ENABLE_SCRIPT_TO_FONT_MAP) && defined(ENABLE_NEW_RUN_CALLBACK)
		this->flagSenseFontSelect = 1;
#endif 

		
		
		
		

#ifdef ENABLE_GASP_SUPPORT
		if(this->enableGasp)
		{
			uint8 localGrayscale = this->origGrayscaleLevel;
			uint16 localCommand = this->origCommand;
			
			T2K_GaspifyTheCmds(fontInst.scaler, &this->greyScaleLevel, &this->command);
			
			if(localCommand != this->command)
			{
				LLM_FLUSH_CACHE;
				
				LLM_AssureZeroErrorForCache();
			}
			
			this->command = localCommand;
			this->greyScaleLevel = localGrayscale;
		}
#endif 
	
#ifdef ENABLE_GASP_SUPPORT
		gaspifyCommands();
#endif 

		
		LLM_SET_FRAC_SIZE_PROP(this->fontInst.scaler, this->fracSizeMode);
		
		
		setTransformation();

#ifdef ENABLE_CACHE
		
		makeCacheKey();
#endif 
	
		
		getLineHeight();
	
		
		updateExtender();
	
		
		setFontInfo(&this->placeHolder, fontInst.otf, fontInst.scaler);
	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();
}


int
LLManager :: isValidFont(int fontID)
{
	
    if((fontID >= maxFontNum) || (fontID < 0) || (this->llmFontArray[fontID].font == NULL))
	{
		return 0;
	}
	else
	{
		return 1;
	}

}

#ifndef ENABLE_TINY_PROFILE
void
LLManager::setStyleVector(LLMFontStyle styleVector)
{
	static const LLMFontStyle styleArray[] =
	{
		LLMFontPlain ,
		LLMFontItalic ,
		LLMFontBold,

#ifndef LLM_COLOR_FORMAT_MONO
#ifdef ENABLE_COLORBORDERS
		LLMFontBordered,
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
		LLMFontLeftShadowed,
		LLMFontRightShadowed,
		LLMFontEmbossed,
		LLMFontEngraved,
#endif 
#endif 
#ifdef ENABLE_OUTLINEFILTER
		LLMFontOutlined,
#endif 
#ifdef ENABLE_GLOWFILTER
		LLMFontGlow,
#endif 

		LLMFontUnderlined,
		LLMFontOverlined,
		LLMFontStrikethrough
#ifdef ENABLE_USER_FILTERS
		, LLMFontUserFilter
#endif 
#ifdef ENABLE_FLICKER_FILTER
		, LLMFontFlickerFilter
#endif 
	};

	static const int length = sizeof(styleArray)/sizeof(styleArray[0]);

	if(styleVector != LLMFontPlain)
	{
		int i;

		for(i = 0; i < length; i++)
		{
			if((styleVector & styleArray[i]) != ((LLMFontStyle)this->fontStyle & styleArray[i]))
			{
				this->setStyle((LLMFontStyle)styleArray[i], styleVector & styleArray[i] ? 1:0);
			}
		}
	}
	else
	{
		this->setStyle(LLMFontPlain, 1);
	} 

}
#endif 

#ifdef ENABLE_LLM_EXTENSION






static const int8 styleArray[16][4] =
{
	-1, -1, -1, -1,
	-1, -1, -1, -1,
	-1, -1, -1, -1,
	-1, -1, LLMFontPlain, LLMFontItalic,
	-1, -1, -1, -1,
	-1, LLMFontPlain, -1, LLMFontBold,
	LLMFontBold, -1, -1, LLMFontBold,
	-1, -1, -1, LLMFontBold,
	-1, -1, -1, -1,
	-1, LLMFontPlain, LLMFontPlain, -1,
	LLMFontItalic, -1, LLMFontBold|LLMFontItalic, -1,
	-1, -1, LLMFontPlain, -1,
	LLMFontBold, LLMFontBold|LLMFontItalic, -1, -1,
	-1, LLMFontPlain, -1, -1,
	LLMFontBold, -1, -1, -1,
	-1, -1, -1, -1,
};



int
LLManager::getValidFontAndStyle(uint32 fontStyle, int curFontId, int *selectedFontId, uint32 *newFontSyle)
{
	int errCode = 0;

	if(this->isValidFont(curFontId) == 1)
	{
		LLM_CheckAndSetjmp();

		register uint16 style;
		register uint16 styleBits;
		register uint32 trueStyle = fontStyle;
		register int i;
		register int j;
        LLMFont* llmFont = &(this->llmFontArray[curFontId]);

		LLM_IncNumAPIsInJumpBuf();

		style = (uint16)(fontStyle & (LLMFontBold|LLMFontItalic));

		if(llmFont->similarFontIds[style] != (uint16)-1)
		{
			
			if(trueStyle & LLMFontBold)
			{
				trueStyle &= ~LLMFontBold;
			} 

			if(trueStyle & LLMFontItalic)
			{
				trueStyle &= ~LLMFontItalic;
			} 
		}
		else
		{
			i = 0;
			j = 0; 

			
			styleBits = 0;
			for(i = 0; i < LLM_MAX_FONT_FOR_FAMILY; i++)
			{
				if(llmFont->similarFontIds[i] != (uint16)-1)
				{
					styleBits |= 1<<i;
					j++;
				} 
			} 

			if(j != 1)
			{
				
				
				style = styleArray[styleBits][style];
				LLM_AssureInternalState((style != (uint16)-1), LLM_ERR_INVALID_INPUT_FONTSTYLE);
			}
			else
			{
				
				for(i = 0; i < LLM_MAX_FONT_FOR_FAMILY ; i++)
				{
					if(llmFont->similarFontIds[i] != (uint16)-1)
					{
						break;
					} 
				} 

				LLM_AssureInternalState((i < LLM_MAX_FONT_FOR_FAMILY), LLM_ERR_INVALID_INPUT_FONTSTYLE);
				style = (uint16)i;

			}

			if(style & LLMFontBold)
			{
				trueStyle &= ~LLMFontBold;
			} 

			if(style & LLMFontItalic)
			{
				trueStyle &= ~LLMFontItalic;
			} 
		} 

		*newFontSyle = trueStyle;
		*selectedFontId = llmFont->similarFontIds[style];

		errCode = 1;

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpSimple();
	} 

	return errCode;
} 

int
LLManager::getFontFamilyAndStyleByFontId(int id, const uint16 **fontFamily, LLMFontStyle *fontStyle)
{
	register int i;
	int errCode = 0;

	if(this->isValidFont(id) == 1)
	{
		LLM_ParentAPISetjmp();
		LLM_IncNumAPIsInJumpBuf();

		*fontFamily = this->llmFontArray[id].fontFamilyName;

		for(i = 0; i < LLM_MAX_FONT_FOR_FAMILY; i ++)
		{
			if(this->llmFontArray[id].similarFontIds[i] == id)
			{
				*fontStyle = (LLMFontStyle)i;
				break;
			} 
		} 

		LLM_AssureInternalState((i < LLM_MAX_FONT_FOR_FAMILY), LLM_ERR_INVALID_INPUT_FONT_STYLE_FAMILY);
		errCode = 1;

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpSimple();
	}

	return errCode;
} 

#endif 

#ifndef ENABLE_TINY_PROFILE
void
LLManager :: setStyle(LLMFontStyle fontStyle, int flag)
{
#ifdef ENABLE_LLM_EXTENSION
	int selectedFontId;
	uint32 newFontSyle;
	uint32 tempStyle;
#endif 

#ifndef ENABLE_EMBEDDED_FONT
	if(this->fontInst.font == NULL)
	{
		this->errCode = LLM_ERR_INVALID_INPUT_NO_FONT_SELECTED;
		return;
	}
#endif 

    
#ifndef LLM_COLOR_FORMAT_MONO
	if( ((fontStyle < 0) || (fontStyle >= LLMMaxFontStyles)) ||
		((flag != 0) && (flag != 1))
#ifdef ENABLE_LCD_SUPPORT
#if defined(ENABLE_T2K_TV_EFFECTS) || defined(ENABLE_COLORBORDERS)
		||
		((this->aliasMode == LLMSubPixelAlias) && (fontStyle & FontStyleARGBFilters))
#endif 
#endif 
		  )
#else
	if( ((fontStyle < 0) || (fontStyle >= LLMMaxFontStyles)) ||
		((flag != 0) && (flag != 1)))

#endif 
	{
		this->errCode = LLM_ERR_INVALID_INPUT_FONTSTYLE;
		return;
	}

	LLM_CheckAndSetjmp();

	
	LLM_IncNumAPIsInJumpBuf();

#ifdef ENABLE_USER_FILTERS
	if(fontStyle & LLMFontUserFilter)
	{
		if(flag)
		{
			this->fontStyle = (LLMFontStyle)((uint16)this->fontStyle | (uint16)fontStyle);
			this->filterParam.filterTag |= UserStyleFilterTag;
			this->filterParam.llmUserFilter.filterMethod = this->llmUserFilter.filterMethod;
			this->filterParam.llmUserFilter.param = this->llmUserFilter.param;
		}
		else
		{
			this->fontStyle = (LLMFontStyle)((uint16)this->fontStyle & ~(uint16)fontStyle);
		}
	}
#endif 

	
	if(flag)
	{
		if(LLMFontPlain == fontStyle)
		{
			this->fontStyle = 0;
			this->skewFactor = 0;
			this->filterParam.filterTag = 0;
		}
		else
		{
			this->fontStyle = (LLMFontStyle)((uint16)this->fontStyle | (uint16)fontStyle);
		}
	}
	else
	{
		this->fontStyle = (LLMFontStyle)((uint16)this->fontStyle & ~(uint16)fontStyle);
	}

#ifdef ENABLE_LLM_EXTENSION
	tempStyle = this->fontStyle;

	if(this->getValidFontAndStyle(this->fontStyle, this->curFontID, &selectedFontId, &newFontSyle) == 1)
	{
		if(this->curFontID != selectedFontId)
		{
			flag = 1;

			this->selectFont(selectedFontId);

		} 

		if(flag == 1)
		{
			fontStyle = (LLMFontStyle)newFontSyle;
			this->skewFactor = 0;
		} 

		if((fontStyle & LLMFontBold) == 0)
		{
			tempStyle &= ~LLMFontBold;
		} 

		if((fontStyle & LLMFontItalic) == 0)
		{
			tempStyle &= ~LLMFontItalic;
		} 
	} 
#endif 

	this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;

#ifndef LLM_NO_COLOR_LCD_FILTERS
#if defined(ENABLE_T2K_TV_EFFECTS) || defined(ENABLE_COLORBORDERS)
	if(this->fontStyle  & FontStyleARGBFilters)
	{
	   
		if(this->flagColorChangedTV == 1)
		{
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
			
			flagColorChangedTV = 0;
		}
	}
#endif 
#endif 

	if(fontStyle & LLMFontItalic)
	{
		if(flag)
		{
			
			
			this->skewFactor = this->userSkewFactor;
		}
		else
		{
			this->skewFactor = 0;
		}
	}
#ifndef ENABLE_LLM_EXTENSION
else
#endif 
	if(fontStyle & LLMFontBold)
	{
#ifdef ENABLE_BOLD_OUTLINEFILTER
		if(flag)
		{
			this->algStyle.StyleFunc = tsi_SHAPET_BOLD_GLYPH;
			this->algStyle.StyleMetricsFunc = tsi_SHAPET_BOLD_METRICS;
			this->algStyle.params[0] = (F16Dot16)((((this->boldPercent >> 1) + 100) << 16) /100);
			FF_SetAlgorithmicStyle(fontInst.font,&(this->algStyle),&errCode);
		}
		else
		{
			this->algStyle.StyleFunc = NULL;
			this->algStyle.StyleMetricsFunc = NULL;
			FF_SetAlgorithmicStyle(fontInst.font,NULL,&errCode);
		}
#else
#ifdef ENABLE_BOLDFILTER
		
		if(flag)
		{
			
			this->filterParam.boldParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) * this->boldPercent)/100;
			if(this->filterParam.boldParams.dX == 0)
			{
				this->filterParam.boldParams.dX = 1;
			}
			this->filterParam.boldParams.greyScaleLevel = this->greyScaleLevel;

			
			this->filterParam.filterTag |= BoldStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~BoldStyleFilterTag;
		}
#endif 
#endif 
	}
#ifdef USE_FF_LINE_FILTER
#ifndef ENABLE_LLM_EXTENSION
else
#endif 
	if(fontStyle & LLMFontStrikethrough)
	{
		if(flag)
		{
			this->filterParam.lineParams.greyScaleLevel = this->greyScaleLevel;
			this->filterParam.filterTag |= StrikeStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~StrikeStyleFilterTag;
		}
	}
#ifndef ENABLE_LLM_EXTENSION
else
#endif 
	if(fontStyle & LLMFontUnderlined)
	{
		if(flag)
		{
			this->filterParam.lineParams.greyScaleLevel = this->greyScaleLevel;
			this->filterParam.filterTag |= UnderlineStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~UnderlineStyleFilterTag;
		}
	}
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
#ifdef ENABLE_COLORBORDERS

#ifndef ENABLE_LLM_EXTENSION
else
#endif 
	if(fontStyle & LLMFontBordered)
	{
		if(flag)
		{
			
#ifdef ENABLE_T2K_TV_EFFECTS
			this->filterParam.filterTag &= ~(LShadowStyleFilterTag  |
				                             RShadowStyleFilterTag  |
											 EmbossedStyleFilterTag |
											 EngravedStyleFilterTag  );
			this->fontStyle  &= ~(LLMFontLeftShadowed | LLMFontRightShadowed | LLMFontEngraved  | LLMFontEmbossed);
#endif 

#ifdef ENABLE_LLM_EXTENSION
			this->filterParam.fontStyle = (LLMFontStyle)tempStyle;
#else
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 

			LLM_SET_TVFILTER_PARAM(this->filterParam.borderParams);
			if( this->borderWidth != 0)
			{
				this->filterParam.borderParams.dX = this->borderWidth;
				this->filterParam.borderParams.dY = this->borderWidth;
			}

			this->filterParam.borderParams.Red = this->foreGroundR;
			this->filterParam.borderParams.Green = this->foreGroundG;
			this->filterParam.borderParams.Blue = this->foreGroundB;

			this->filterParam.borderParams.borderR = this->outR;
			this->filterParam.borderParams.borderG = this->outG;
			this->filterParam.borderParams.borderB = this->outB;

			this->filterParam.filterTag |= BorderStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~BorderStyleFilterTag;
		}
	}
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS

#if (!defined ENABLE_LLM_EXTENSION) || (defined ENABLE_COLORBORDERS)
else
#endif 
	if(fontStyle & LLMFontLeftShadowed)
	{
		if(flag)
		{
#ifdef ENABLE_COLORBORDERS
			
			this->filterParam.filterTag &= ~(BorderStyleFilterTag);
			this->fontStyle  &= ~(LLMFontBordered);
#ifdef ENABLE_LLM_EXTENSION
			this->filterParam.fontStyle = (LLMFontStyle)tempStyle;
#else
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 
#endif 

			if(this->shadowWidth == DEFAULT_SHADOW_WIDTH)
			{
				LLM_SET_TVFILTER_PARAM(this->filterParam.tvfilterParams);
				this->shadowWidth = (uint8)this->filterParam.tvfilterParams.dX;
			}

			this->filterParam.tvfilterParams.dX = (int32)this->shadowWidth;
			this->filterParam.tvfilterParams.dY = (int32)this->shadowWidth;

			
			this->filterParam.tvfilterParams.selector = 4;

			this->filterParam.tvfilterParams.sunnyBorderR = 255;
			this->filterParam.tvfilterParams.sunnyBorderG = 255;
			this->filterParam.tvfilterParams.sunnyBorderB = 255;
			this->filterParam.tvfilterParams.borderR = (uint32)this->shadowR;
			this->filterParam.tvfilterParams.borderG = (uint32)this->shadowG;
			this->filterParam.tvfilterParams.borderB = (uint32)this->shadowB;

			this->filterParam.filterTag |= LShadowStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~LShadowStyleFilterTag;
		}
	}

	else if(fontStyle & LLMFontRightShadowed)
	{
		if(flag)
		{
#ifdef ENABLE_COLORBORDERS
			
			this->filterParam.filterTag &= ~(BorderStyleFilterTag);
			this->fontStyle  &= ~(LLMFontBordered);
#ifdef ENABLE_LLM_EXTENSION
			this->filterParam.fontStyle = (LLMFontStyle)tempStyle;
#else
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 
#endif 

			if(this->shadowWidth == DEFAULT_SHADOW_WIDTH)
			{
				LLM_SET_TVFILTER_PARAM(this->filterParam.tvfilterParams);
				this->shadowWidth = (uint8)this->filterParam.tvfilterParams.dX;
			}

			this->filterParam.tvfilterParams.dX = (int32)this->shadowWidth;
			this->filterParam.tvfilterParams.dY = (int32)this->shadowWidth;

			
			this->filterParam.tvfilterParams.selector = 5;
			this->filterParam.tvfilterParams.sunnyBorderR = 255;
			this->filterParam.tvfilterParams.sunnyBorderG = 255;
			this->filterParam.tvfilterParams.sunnyBorderB = 255;
			this->filterParam.tvfilterParams.borderR = (uint32)this->shadowR;
			this->filterParam.tvfilterParams.borderG = (uint32)this->shadowG;
			this->filterParam.tvfilterParams.borderB = (uint32)this->shadowB;

			this->filterParam.filterTag |= RShadowStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~RShadowStyleFilterTag;
		}
	}

	else if(fontStyle & LLMFontEmbossed)
	{
		if(flag)
		{
#ifdef ENABLE_COLORBORDERS
			
			this->filterParam.filterTag &= ~(BorderStyleFilterTag);
			this->fontStyle  &= ~(LLMFontBordered);
#ifdef ENABLE_LLM_EXTENSION
			this->filterParam.fontStyle = (LLMFontStyle)tempStyle;
#else
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 
#endif 

			LLM_SET_TVFILTER_PARAM(this->filterParam.tvfilterParams);

			
			this->filterParam.tvfilterParams.selector = 1;

			this->filterParam.tvfilterParams.sunnyBorderR = (this->foreGroundR + 2 * this->backGroundR) / 3 ;
			this->filterParam.tvfilterParams.sunnyBorderG = (this->foreGroundG + 2 * this->backGroundG) / 3 ;
			this->filterParam.tvfilterParams.sunnyBorderB = (this->foreGroundB + 2 * this->backGroundB) / 3 ;

			this->filterParam.tvfilterParams.borderR = (2 * this->foreGroundR + this->backGroundR) / 3 ;
			this->filterParam.tvfilterParams.borderG = (2 * this->foreGroundG + this->backGroundG) / 3 ;;
			this->filterParam.tvfilterParams.borderB = (2 * this->foreGroundB + this->backGroundB) / 3 ;;

			this->filterParam.filterTag |= EmbossedStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~EmbossedStyleFilterTag;
		}
	}

	else if(fontStyle & LLMFontEngraved)
	{
		if(flag)
		{
#ifdef ENABLE_COLORBORDERS
			
			this->filterParam.filterTag &= ~(BorderStyleFilterTag);
			this->fontStyle  &= ~(LLMFontBordered);
#ifdef ENABLE_LLM_EXTENSION
			this->filterParam.fontStyle = (LLMFontStyle)tempStyle;
#else
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
#endif 
#endif 

			LLM_SET_TVFILTER_PARAM(this->filterParam.tvfilterParams);

			
			this->filterParam.tvfilterParams.selector = 2;

			this->filterParam.tvfilterParams.sunnyBorderR = (this->foreGroundR + 2 * this->backGroundR) / 3 ;
			this->filterParam.tvfilterParams.sunnyBorderG = (this->foreGroundG + 2 * this->backGroundG) / 3 ;
			this->filterParam.tvfilterParams.sunnyBorderB = (this->foreGroundB + 2 * this->backGroundB) / 3 ;

			this->filterParam.tvfilterParams.borderR = (2 * this->foreGroundR + this->backGroundR) / 3 ;
			this->filterParam.tvfilterParams.borderG = (2 * this->foreGroundG + this->backGroundG) / 3 ;;
			this->filterParam.tvfilterParams.borderB = (2 * this->foreGroundB + this->backGroundB) / 3 ;;

			this->filterParam.filterTag |= EngravedStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~EngravedStyleFilterTag;
		}

	}

#ifdef ENABLE_GLOWFILTER
	else if(fontStyle & LLMFontGlow)
	{
		if(flag)
		{
			this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;
			this->filterParam.filterTag |= TextGlowStyleFilterTag;

			this->filterParam.glowParams.greyScaleLevel = this->greyScaleLevel;
			this->filterParam.glowParams.Red    = this->foreGroundR;
			this->filterParam.glowParams.Green  = this->foreGroundG;
			this->filterParam.glowParams.Blue   = this->foreGroundB;
		}
		else
		{
			this->filterParam.filterTag &= ~TextGlowStyleFilterTag;
		}
	} 
#endif 

#ifdef ENABLE_OUTLINEFILTER

#ifndef ENABLE_LLM_EXTENSION
else
#endif 
	if(fontStyle & LLMFontOutlined)
	{
		if(flag)
		{
			this->filterParam.outlineParams.greyScaleLevel = this->greyScaleLevel;

			if(this->outlineWidth == 0)
			{
				this->filterParam.outlineParams.thickness = (uint8)(LLM_GET_INT_FONTSIZE(this->fontSize) >> 4);

				if(this->filterParam.outlineParams.thickness <= 1)
				{
					this->filterParam.outlineParams.thickness = 1;
				}
				else
				{
					this->filterParam.outlineParams.thickness = 2;
				}
			}
			else
			{
				this->filterParam.outlineParams.thickness = this->outlineWidth;
			} 

			this->filterParam.filterTag |= OutlineStyleFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~OutlineStyleFilterTag;
		}
	}
#endif 
#endif 
#endif 

#ifdef ENABLE_FLICKER_FILTER
	if(fontStyle & LLMFontFlickerFilter)
	{
		if(flag)
		{
			this->filterParam.filterTag |= FlickerFilterTag;
		}
		else
		{
			this->filterParam.filterTag &= ~FlickerFilterTag;
		}
	}
#endif 

#ifdef ENABLE_CHAR_TRANSFORMATION
	if(!this->glyphTransMatType)
	{
#endif 
#ifdef ENABLE_CACHE
		
		if((fontStyle == LLMFontPlain) || (this->filterParam.filterTag == 0) )
		{
			FF_CM_SetFilter(this->cache, 0, NULL, NULL);
		}
		else
		{
			
			FF_CM_SetFilter(this->cache, this->filterParam.filterTag, (FF_T2K_FilterFuncPtr)LLMFilterFunction, (void *)&this->filterParam);
		}

		
		makeCacheKey();
#endif 
#ifdef ENABLE_CHAR_TRANSFORMATION
	}
	else
	{
		if((fontStyle == LLMFontPlain) || (this->filterParam.filterTag == 0) )
		{
			FF_Set_T2K_Core_FilterReference(this->fontInst.scaler, NULL, NULL);
		}
		else
		{
			
			FF_Set_T2K_Core_FilterReference(this->fontInst.scaler, (FF_T2K_FilterFuncPtr)LLMFilterFunction, (void *)&this->filterParam);
		}
	}
#endif 

	
	setTransformation();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();

}
#endif 


#ifdef ENABLE_ALGORITHMIC_STYLE
T2K_AlgStyleDescriptor *
LLManager :: getAlgorithmicStyle()
{
	return &(this->algStyle);

}

void
LLManager :: setAlgorithmicStyle(T2K_AlgStyleDescriptor * style, int flag)
{
#ifndef ENABLE_EMBEDDED_FONT
	if(this->fontInst.font == NULL)
	{
#endif 

		
		if( style != NULL) 
		{

			
			if(flag)
			{
				this->algStyle = *(style);
			}
			else
			{
				this->algStyle.StyleFunc = NULL;
				this->algStyle.StyleMetricsFunc = NULL;
			}

			LLM_CheckAndSetjmp();

			
			LLM_IncNumAPIsInJumpBuf();

			FF_SetAlgorithmicStyle(fontInst.font,&(this->algStyle),&errCode);
			LLM_AssertZeroError();

			LLM_DecNumAPIsInJumpBuf();

			LLM_AfterLongjmpSimple()
		}
		else
		{
			this->errCode = LLM_ERR_INVALID_INPUT_ALGOSTYLE;
		}
#ifndef ENABLE_EMBEDDED_FONT
	}
	else
	{
		this->errCode = LLM_ERR_NO_FONT_SELECTED;
	}
#endif 
}

#endif 

#ifdef ENABLE_FRACTIONAL_SIZE
void
LLManager::setFracSize(uint32 size)
{
	if(this->fontSize != size)
	{
		this->fontSize = size;
		setSize();
	}
}
#endif 

void
LLManager :: setSize(uint16 size)
{
	if(LLM_GET_INT_FONTSIZE(this->fontSize) != size)
	{
		this->fontSize = LLM_SET_FROM_INT_FONTSIZE(size);
		setSize();
	}
}


#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

#ifndef ENABLE_TINY_PROFILE
int
LLManager :: markFeature (int isGSUB, LLMScriptName script, LLMLangName lang, LLMFeatureName feature, int markFlag)
{
	LLM_FillErrCodeRetZero((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INVALID_INPUT_OTF_TABLE_TYPE);
	LLM_FillErrCodeRetZero((markFlag <= 1), LLM_ERR_INVALID_INPUT_OTF_FTR_MARK_FLAG);

	otfClass * otf = NULL;
	uint8 isMarked = 0;

	LLM_GET_OTF_CLASS(otf, fontInst.otf);

	if((otf != NULL)
#ifdef ENABLE_NATIVE_OTF
		&& (otf->gsubpos[isGSUB] != NULL)
#endif 
		)
	{
		int index;
		register gsubposClass * gsubpos;
		register FeatureRecord ** fRecords;

		setGsubposScriptLang(otf, script, lang, (uint16)isGSUB);

		gsubpos = otf->gsubpos[isGSUB];

		fRecords = gsubpos->activeLang->featureRecords;

		for(index = gsubpos->activeLang->featureCount - 1; index >= 0; index --)
		{
			if( fRecords[index]->featureTag->id == feature)
			{
				fRecords[index]->isApplied = (uint8)markFlag;

				isMarked = 1;

				break;
			}
		}

	}

	return ((int)isMarked);

}


int
LLManager :: clearAllFeature (int isGSUB, LLMScriptName script, LLMLangName lang)
{
	LLM_FillErrCodeRetZero((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INVALID_INPUT_OTF_TABLE_TYPE);

	otfClass * otf = NULL;

	LLM_GET_OTF_CLASS(otf, fontInst.otf);

	if((otf != NULL)
#ifdef ENABLE_NATIVE_OTF
		
		&& (otf->gsubpos[isGSUB] != NULL)
#endif 
		)
	{
		int index;
		register FeatureRecord ** fRecords;

		setGsubposScriptLang(otf, script, lang, (uint16)isGSUB);

		fRecords = otf->gsubpos[isGSUB]->activeLang->featureRecords;

		for(index = otf->gsubpos[isGSUB]->activeLang->featureCount - 1; index >= 0; index --)
		{
			fRecords[index]->isApplied = 0;
		}

	}

	return 1;

}


void
LLManager :: setScriptAndLang(int isGSUB, LLMScriptName script, LLMLangName lang)
{
	LLM_FillErrCode((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INVALID_INPUT_OTF_TABLE_TYPE);

	otfClass * otf = NULL;

	LLM_GET_OTF_CLASS(otf, fontInst.otf);

	if(otf != NULL)
	{
		setGsubposScriptLang(otf, script, lang, (uint16)isGSUB);

#ifdef ENABLE_OTF_JSTF
		
		setJstfScriptLang(fontInst.otf, script, lang);
#endif 
	}

}
#endif 


#ifdef ENABLE_MANUAL_OTF

ScriptIter *
LLManager :: getScriptIter(int isGSUB) const
{
	ScriptIter * scriptIter = NULL;
	otfClass * otf = NULL;

	LLM_GET_OTF_CLASS(otf, fontInst.otf);

	LLM_ReturnNull(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);

	if((otf != NULL) && (otf->gsubpos[isGSUB] != NULL))
	{
		scriptIter = (ScriptIter*)tsi_AllocMem(this->commonMemObject, sizeof(ScriptIter));
		scriptIter->ScriptIterCtor(otf->gsubpos[isGSUB], this->commonMemObject);
	}

	return scriptIter;

}


void
LLManager :: deleteScriptIter(ScriptIter * scriptIter) const
{
	
	tsi_DeAllocMem(this->commonMemObject, scriptIter);

}

#endif 

#endif 

#ifdef ENABLE_LLE_STRING_METRICS
int
LLManager::measureString(const uint8 * string, int length,  LLMStringMetrics * sMetrics)
{
	LLM_ParentAPISetjmp();

	
	uint32 curWidth = this->logicalWidth;
	uint16 retAdvanceWidth = 0;
	LLMMeasureStringParams mParam = {
		0,				
		0,				
		0,				
		0,				
		0,				
		0				
	};

	
	LLM_IncNumAPIsInJumpBuf();

	
	if((sMetrics == NULL) || (sMetrics->maxWidth == 0))
	{
		this->logicalWidth = 0x7FFFF;
	}
	else
	{
		this->logicalWidth = sMetrics->maxWidth;
	}

	this->startX = 0;

	
	

	
	this->mParam = &mParam;
	
	
	layoutString(0, 0, string, length);
	
	
	this->mParam = NULL;

	
	this->logicalWidth = curWidth;
	retAdvanceWidth = (uint16)((mParam.maxAX + 0x8000) >> 16);

	
	if(this->lHead != NULL)
	{
		if(sMetrics != NULL)
		{
			sMetrics->lsb = (int16)(mParam.minX >> 16);
			
			sMetrics->aw = retAdvanceWidth;
			if((sMetrics->maxWidth != 0) && ((uint32)sMetrics->aw > sMetrics->maxWidth))
			{
				sMetrics->aw = (uint16)sMetrics->maxWidth;
				retAdvanceWidth = (uint16)sMetrics->maxWidth;
			}

			sMetrics->width = (uint16)((mParam.maxRX - mParam.minX + ONE16Dot16 + 0x8000) >> 16);
			sMetrics->ascent = (int16)(mParam.ascent);
			sMetrics->height = (uint16)(mParam.ascent - mParam.descent + 1);
			sMetrics->fAscent = (int16)(this->lHead->data.ascent);
			sMetrics->fHeight = (uint16)(this->lHead->data.height);

			
			if(sMetrics->fHeight < sMetrics->height)
			{
				sMetrics->fHeight = sMetrics->height;
			}
			sMetrics->numGlyphs = mParam.numGlyphs;
			sMetrics->numUnicodes = (uint16)(this->lHead->data.runEnd->data.uEnd->data.index - this->lHead->data.runStart->data.uStart->data.index + 1);
		}

		LLM_DecNumAPIsInJumpBuf();

		
		return (int)retAdvanceWidth;
	}

	LLM_DecNumAPIsInJumpBuf();
	return 0;

	LLM_AfterLongjmpRetZero();

}
#endif 


int
LLManager::layoutString (uint32 x, uint32 y, const uint8 * string, int length )
{
	LLM_ParentAPISetjmp();

	LLM_IncNumAPIsInJumpBuf();
	LLM_FillErrCodeRetZero((this->logicalWidth != 0), LLM_ERR_INVALID_INPUT_LOGICAL_WIDTH);

	uTail = uHead = NULL;
	gTail = gHead = NULL;
	lHead = lTail = NULL;
	rHead = rTail = NULL;
	runHead = runTail = NULL;
    
#ifndef ENABLE_TINY_PROFILE
	this->numLineCount = 0;
	this->numUnicodeCount = 0;
	this->numGlyphCount = 0;
#endif 

#ifdef ENABLE_FRACTIONAL_SIZE
	this->zoomFactor = DEFAULT_ZOOMFACTOR;
#endif 

#ifdef ENABLE_RUNDATA_CACHE
	this->runDataHead = this->runDataTail = NULL;
	resetMemMan(this->runDataMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
#endif 

	
	resetMemMan(this->lineListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->recListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->runListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->reposMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->uniListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->gidListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));

#ifdef ENABLE_RUN_LEVEL_OTF

	resetMemMan(this->rLevelOTF.featureIndexMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->rLevelOTF.otfListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));

	CLIENT_MEMSET(this->rLevelOTF.runOTFFeaturesTable, 0, (sizeof(RunLevelOTFEntry) * RUN_LEVEL_OTF_HASH_SIZE));

#endif 

#ifdef ENABLE_DELTA_LAYOUT
	pRemainingString = NULL;
	isStringEnd = 0;
	checkSyllableEnd = 0;
#endif  

#ifdef ENABLE_LLM_TERMINATION_STYLE
	
	if(this->llmTerminationHeight != 0)
	{
		this->llmTerminationCount = 0;
	}
	this->terminationRecordFlag = 0x00;
#endif 

	this->penX = 0;
	this->penY = 0;

	
#ifndef ENABLE_TINY_PROFILE
	if(string != NULL)
#endif 
	{
		int retVal = 0;

		if(length < 0)
		{
			length = 0x7FFFFFFF;
		}

		
		retVal = (this->*this->layoutMethodArray[this->inputFormat])(x, y, string, length, &this->uHead, &this->uTail, &this->gHead, &this->gTail, 0);

		LLM_DecNumAPIsInJumpBuf();
		return retVal;

	}
#ifndef ENABLE_TINY_PROFILE
	else
	{
		createEmptyState();
	}
#endif 

	LLM_DecNumAPIsInJumpBuf();

	LLM_AfterLongjmpRemFontNEmptyState(curFontID);

	return 0;

}


void
LLManager::renderString( )
{
	LLM_ParentAPISetjmp();

	
	LLM_IncNumAPIsInJumpBuf();

	if(gHead != NULL)
	{
		register LineListNode *lNode;
		register LineRecListNode * lRecord;

		for(lRecord = this->rHead; lRecord != this->rTail->next; lRecord = lRecord->next)
		{
			
			{
				for(lNode = lRecord->data.lStart; lNode != lRecord->data.lEnd->next; lNode = lNode->next)
				{
					if((lNode->data.width != 0) &&
					   (this->originY <= (lNode->data.baseY - lNode->data.ascent + lNode->data.height)) &&
					   ((int32)(this->originY + this->bufferHeight - 1) >= (int32)(lNode->data.baseY - lNode->data.ascent + 1)))
					{
						renderLayoutLine(&lNode->data);
					}
					else if(((int32)(this->originY + this->bufferHeight - 1) < (int32)(lNode->data.baseY - lNode->data.ascent + 1))) 
					{
						goto POST_RENDER;
					}
				}
			}
		}
	}

POST_RENDER: ;

#ifdef ENABLE_LLM_WIDGET_SUPPORT
	if(this->widgetHead != NULL)
	{
		register LLMWidgetStruct * wNode;

		for(wNode = this->widgetHead; wNode != NULL;wNode = wNode->next)
		{
			(*wNode->widgetData.paint)(&wNode->widgetData);
		}
	}
#endif 

	LLM_DecNumAPIsInJumpBuf();

	LLM_AfterLongjmpRemFontNEmptyState(curFontID);;

}



#ifndef LLM_COLOR_FORMAT_MONO
void
LLManager::setAntialiasMode(LLMAlias mode)
{
	
	if((LLMAlias)this->aliasMode != mode)
	{
#ifdef ENABLE_CACHE
#ifndef ENABLE_MULTIMODE_GLYPH_CACHING
		LLM_CheckAndSetjmp();
		LLM_IncNumAPIsInJumpBuf();
#endif 
#endif 

		
		this->aliasMode = mode;

		
		this->command = LLM_RENDER_COMMAND;

#ifdef ENABLE_CACHE
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
		
		this->makeCacheKey();
#else
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
#endif 
#endif 
		
		
		if(mode == LLMNoAntialias)
		{
			
			this->greyScaleLevel = BLACK_AND_WHITE_BITMAP;

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
			this->filterParam.lineParams.mode = 0;
#endif 
		}
		else if(mode == LLMGrayScaleAlias)
		{
			
			this->greyScaleLevel = GREY_SCALE_BITMAP_HIGH_QUALITY;

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
			
			this->filterParam.lineParams.mode = 0;
#endif 
		}
#ifdef ENABLE_LCD_SUPPORT
		else if(mode == LLMSubPixelAlias)
		{
#if defined(ENABLE_T2K_TV_EFFECTS) || defined(ENABLE_COLORBORDERS)
		    
			if(!(this->fontStyle  & FontStyleARGBFilters))
#endif 
			{
				
				this->command = (uint16)(this->command | LcdCommands[this->lcdOrientation]);

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
				
				this->filterParam.lineParams.mode = LcdCommands[this->lcdOrientation];
#endif 

				this->greyScaleLevel = GREY_SCALE_BITMAP_HIGH_QUALITY;

				
				if(this->flagColorChangedSubpixel == 1)
				{
					FF_ModifyColorTable(this->colorTable, this->backGroundR, this->backGroundG, this->backGroundB, 	this->foreGroundR, this->foreGroundG, this->foreGroundB);
					
					this->flagColorChangedSubpixel = 0;
				}
			}
		}
#endif 

#ifdef ENABLE_GASP_SUPPORT
			this->origCommand = command;
			this->origGrayscaleLevel = this->greyScaleLevel;
			gaspifyCommands();
#endif 

		
		setFilterParamValues();

#ifdef ENABLE_CACHE
#ifndef ENABLE_MULTIMODE_GLYPH_CACHING
		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();
#endif 
#endif 

	}

}

LLMAlias
LLManager::getAntialiasMode() const
{
		return (LLMAlias)this->aliasMode;

}

#ifdef ENABLE_LCD_SUPPORT

void
LLManager::setLcdOrientation(LLManager::LcdOrientation lcdOrn)
{
	LLM_ParentAPISetjmpForCache();
	LLM_IncNumAPIsInJumpBufForCache();

	LLM_FillErrCode((lcdOrn < LcdMaxOrientation), LLM_ERR_INVALID_INPUT_LCD_ORIENTATION);

	this->lcdOrientation = lcdOrn;

	
	LLM_FLUSH_CACHE;
	
	LLM_AssureZeroErrorForCache();

	if(this->aliasMode == LLMSubPixelAlias)
	{
		
		this->command = (uint16)(LLM_RENDER_COMMAND | LcdCommands[this->lcdOrientation]);

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
		this->filterParam.lineParams.mode = LcdCommands[this->lcdOrientation];
#endif 

		
		
	}

	LLM_DecNumAPIsInJumpBufForCache();
	LLM_AfterLongjmpSimpleForCache();
}

LLManager::LcdOrientation
LLManager :: getLcdOrientation() const
{
	return (LcdOrientation)this->lcdOrientation;

}

const uint32 *
LLManager::getLcdColorPalette() const
{
	return &this->colorTable->ARGB[0];
}

#endif 
#endif 


#ifndef LLM_NO_COLOR_LCD_FILTERS

void
LLManager::setForeGroundColor (uint8 red, uint8 green, uint8 blue)
{
	if(	(this->foreGroundR != red) || (this->foreGroundG != green) ||
		(this->foreGroundB != blue))
	{
		LLM_CheckAndSetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->foreGroundR = red;
		this->foreGroundG = green;
		this->foreGroundB = blue;

		
		this->foreColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->foreGroundR, this->foreGroundG, this->foreGroundB);

#ifdef ENABLE_T2K_TV_EFFECTS
		
		this->filterParam.tvfilterParams.Red = red;
		this->filterParam.tvfilterParams.Green = green;
		this->filterParam.tvfilterParams.Blue = blue;
#endif 

#ifdef ENABLE_COLORBORDERS
		this->filterParam.borderParams.Red = red;
		this->filterParam.borderParams.Green = green;
		this->filterParam.borderParams.Blue = blue;
#endif 

#if defined(ENABLE_T2K_TV_EFFECTS) || defined(ENABLE_COLORBORDERS)
	   
		if(this->fontStyle & FontStyleARGBFilters)
		{
			
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();

#ifdef ENABLE_T2K_TV_EFFECTS
			if(this->fontStyle  & (LLMFontEngraved  | LLMFontEmbossed ))
			{

				this->filterParam.tvfilterParams.sunnyBorderR = (this->foreGroundR + 2 * this->backGroundR) / 3 ;
				this->filterParam.tvfilterParams.sunnyBorderG = (this->foreGroundG + 2 * this->backGroundG) / 3 ;
				this->filterParam.tvfilterParams.sunnyBorderB = (this->foreGroundB + 2 * this->backGroundB) / 3 ;

				this->filterParam.tvfilterParams.borderR = (2 * this->foreGroundR + this->backGroundR) / 3 ;
				this->filterParam.tvfilterParams.borderG = (2 * this->foreGroundG + this->backGroundG) / 3 ;;
				this->filterParam.tvfilterParams.borderB = (2 * this->foreGroundB + this->backGroundB) / 3 ;;
			}
#endif 

		}
		else
		{
			
			
			flagColorChangedTV = 1;
		}
#endif 

#ifdef ENABLE_LCD_SUPPORT
		

		
		if(this->aliasMode == LLMSubPixelAlias)
		{
			FF_ModifyColorTable(this->colorTable, this->backGroundR, this->backGroundG, this->backGroundB,
				this->foreGroundR, this->foreGroundG, this->foreGroundB);
		}
		else
		{
			
			this->flagColorChangedSubpixel = 1;
		}
#endif 

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();

	}

}


void
LLManager::setBackGroundColor (uint8 red, uint8 green, uint8 blue)
{
	
	if((this->backGroundR != red) || (this->backGroundG != green) || (this->backGroundB != blue))
	{
		LLM_CheckAndSetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->backGroundR = red;
		this->backGroundG = green;
		this->backGroundB = blue;

		
		this->backColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->backGroundR, this->backGroundG, this->backGroundB);

#ifdef ENABLE_T2K_TV_EFFECTS
		if(this->fontStyle  & (LLMFontLeftShadowed | LLMFontRightShadowed | LLMFontEngraved  | LLMFontEmbossed ))
		{
			
			if(this->fontStyle  & (LLMFontEngraved  | LLMFontEmbossed ))
			{
				LLM_FLUSH_CACHE;
				
				LLM_AssureZeroErrorForCache();

				this->filterParam.tvfilterParams.sunnyBorderR = (this->foreGroundR + 2 * this->backGroundR) / 3 ;
				this->filterParam.tvfilterParams.sunnyBorderG = (this->foreGroundG + 2 * this->backGroundG) / 3 ;
				this->filterParam.tvfilterParams.sunnyBorderB = (this->foreGroundB + 2 * this->backGroundB) / 3 ;

				this->filterParam.tvfilterParams.borderR = (2 * this->foreGroundR + this->backGroundR) / 3 ;
				this->filterParam.tvfilterParams.borderG = (2 * this->foreGroundG + this->backGroundG) / 3 ;;
				this->filterParam.tvfilterParams.borderB = (2 * this->foreGroundB + this->backGroundB) / 3 ;;
			}
		}
		else
		{
			
			
			flagColorChangedTV = 1;

		}
#endif 

#ifdef ENABLE_LCD_SUPPORT
		

	    
		if(this->aliasMode == LLMSubPixelAlias)
		{
			FF_ModifyColorTable(this->colorTable, this->backGroundR, this->backGroundG, this->backGroundB,
				this->foreGroundR, this->foreGroundG, this->foreGroundB);
		}
		else
		{
			
			this->flagColorChangedSubpixel = 1;
		}
#endif 

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache()

	}
}


#ifdef ENABLE_COLORBORDERS
void
LLManager::setOutlineColor (uint8 red, uint8 green, uint8 blue)
{
	if(	(this->outR != red) || (this->outG != green) || (this->outB != blue))
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->outR = red;
		this->outG = green;
		this->outB = blue;

		this->filterParam.borderParams.borderR = red;
		this->filterParam.borderParams.borderG = green;
		this->filterParam.borderParams.borderB = blue;

		if(this->fontStyle  & LLMFontBordered)
		{
			
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
		}
		else
		{
			flagColorChangedTV = 1;
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();

	}

}
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
void 
LLManager::setShadowColor(uint8 rColor, uint8 gColor, uint8 bColor)
{
	if(	(this->shadowR != rColor) || (this->shadowG != gColor) || (this->shadowB != bColor))
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->shadowR = rColor;
		this->shadowG = gColor;
		this->shadowB = bColor;

		this->filterParam.tvfilterParams.borderR = (uint32)this->shadowR;
		this->filterParam.tvfilterParams.borderG = (uint32)this->shadowG;
		this->filterParam.tvfilterParams.borderB = (uint32)this->shadowB;

#ifdef ENABLE_COLORBORDERS		
		if(this->fontStyle  & LLMFontBordered)
		{
			
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
		}
		else
#endif 
		{
			flagColorChangedTV = 1;
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}
#endif 

uint8
LLManager::getAbsColor(LLMComponent ffComponent, LLMColorComponent colorComponent)
{

	if(ffComponent == LLMForeground)
	{
		if(colorComponent == LLMRed)
		{
			return this->foreGroundR;
		}
		else if(colorComponent == LLMGreen)
		{
			return this->foreGroundG;
		}
		else
		{
			return this->foreGroundB;
		}
	}
	else if(ffComponent == LLMBackground)
	{
		if(colorComponent == LLMRed)
		{
			return this->backGroundR;
		}
		else if(colorComponent == LLMGreen)
		{
			return this->backGroundG;
		}
		else
		{
			return this->backGroundB;
		}
	}
#ifdef ENABLE_COLORBORDERS
	else if(ffComponent == LLMOutline)
	{
		if(colorComponent == LLMRed)
		{
			return this->outR;
		}
		else if(colorComponent == LLMGreen)
		{
			return this->outG;
		}
		else
		{
			return this->outB;
		}
	}
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
	else if(ffComponent == LLMShadowColor)
	{
		if(colorComponent == LLMRed)
		{
			return this->shadowR;
		}
		else if(colorComponent == LLMGreen)
		{
			return this->shadowG;
		}
		else
		{
			return this->shadowB;
		}
	}
#endif 

	
	return 0;

}
#endif 

#ifndef ENABLE_TINY_PROFILE
const uint16 *
LLManager::getFontInfo(uint16 langID, LLMFontInfo fontInfoEnum, int fontID)
{
	LLM_CheckAndSetjmp();

	register LLMFont * llmFont;

	
	LLM_IncNumAPIsInJumpBuf();

	LLM_FillErrCodeRetNull((fontID < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	llmFont = &this->llmFontArray[fontID];

	
	if(llmFont->scaler != NULL)
	{
		
		
		

		
		T2K_SetNameString(llmFont->scaler, langID, (uint16)fontInfoEnum, &this->errCode);
		LLM_AssertZeroError();

		if(llmFont->scaler->nameString16 != NULL)
		{
			LLM_DecNumAPIsInJumpBuf();
			return llmFont->scaler->nameString16;
		}
		else if(llmFont->scaler->nameString8 != NULL)
		{
			register int length = (int)CLIENT_STRLEN((const char *)llmFont->scaler->nameString8);
			register int i;

			
			if(this->fontInfoString != NULL)
			{
				tsi_DeAllocMem(this->commonMemObject, this->fontInfoString);
			}

			this->fontInfoString = (uint16 *)tsi_AllocMem(this->commonMemObject, sizeof(uint16) * (length + 1)) ;

			for(i = 0; i < length; i++)
			{
				this->fontInfoString[i] = llmFont->scaler->nameString8[i];
			}
			
			this->fontInfoString[length] = 0;

			LLM_DecNumAPIsInJumpBuf();

			return this->fontInfoString;

		}

	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(fontID);

	return NULL;

}


void
LLManager::setLineExtender(LLMLineExtender extender, void * args)
{
	
	this->extenderVal.extender = (uint8)(extender);

	switch(extender)
	{
#ifdef ENABLE_USER_LINEBREAK
		case LLMUserCallbackExtender:
		{
			LLM_FillErrCode((args != NULL), LLM_ERR_INVALID_INPUT_LINE_EXTENDER_ARG);
			
			this->lineBreakCallback = (LLMLineBreakCallback *)args;
		}
#endif 

		case LLMNoExtender:
		case LLMWordExtender:
#ifdef ENABLE_UNICODE_LINE_BREAKING
		case LLMUnicodeLineBreak:
#endif 
		{
			this->extenderVal.width = 0;
			this->extenderVal.aw = 0;
			break;
		}

		case LLMHyphenExtender:
		{
			
			this->extenderVal.unicode = UNICODE_HYPHEN;
			break;
		}

		case LLMUserExtender:
		{
			LLM_FillErrCode((args != NULL), LLM_ERR_INVALID_INPUT_LINE_EXTENDER_ARG);
			this->extenderVal.unicode = *((uint16 *)args);
			break;
		}
	}

#ifdef ENABLE_USER_LINEBREAK
	if(extender != LLMUserCallbackExtender)
	{
		this->lineBreakCallback = NULL;
	}
#endif 

	
	if( (this->fontInst.scaler != NULL ) && ((this->extenderVal.extender == LLMHyphenExtender) || (this->extenderVal.extender == LLMUserExtender)))
	{
		updateExtender();
	}

}


void
LLManager::setLineAlignment (LLMLineAlignment lineAlignment)
{
	
	this->lineAlignment = (uint8)lineAlignment;

}


LLMLineAlignment
LLManager::getLineAlignment ()
{
	
	return (LLMLineAlignment)this->lineAlignment;

}
#endif 

void
LLManager::setOrigin(int x, int y)
{
	LLM_FillErrCode(( (x >= 0) && (y >= 0)), LLM_ERR_INVALID_INPUT_ORIGIN);
	this->originX = (uint16)x;
	this->originY = (uint16)y;
}


#ifdef ENABLE_INTERCHAR_SPACING
void
LLManager::setInterCharSpace(InterCharSpaceType space)
{
	this->interCharSpace = space;
}
#endif 

#ifdef ENABLE_TAB_PROCESSING

void
LLManager::setTabSpace(int tabSpace)
{
	this->tabSpace = (uint16)tabSpace;
}

uint32
LLManager::getTabSpace() const
{
	return this->tabSpace;
}

#endif 

#ifndef ENABLE_TINY_PROFILE
void
LLManager::registerCallback(LLMCallbackEvent event, LLMCallbackMethod method, void * args)
{
	if(this->callbacks[event] == NULL)
	{
		this->callbacks[event] = (LLMCallback*)tsi_AllocMem(this->commonMemObject, sizeof(LLMCallback));
		this->callbacks[event]->LLMCallbackCtor(this);

	}

	this->callbacks[event]->args = args;
	this->callbacks[event]->method = method;

}


void
LLManager::unregisterCallback(LLMCallbackEvent event)
{

	if(this->callbacks[event] != NULL)
	{
		this->callbacks[event]->LLMCallbackDtor();
		tsi_DeAllocMem(this->commonMemObject, this->callbacks[event]);
		this->callbacks[event] = NULL;
	}

}


int
LLManager::isCallbackRegistered (LLMCallbackEvent event)
{
	if(this->callbacks[event] != NULL)
	{
		return 1;
	}
	else
	{
		return 0;
	}

}
#endif 



#ifdef ENABLE_ALTGLYPH_CALLBACK
#ifdef ENABLE_OTF_GSUB
void
LLManager::registerAltCallback(AltGlyphCallbackMethod method, void * args)
{

	
	if((fontInst.otf) && (fontInst.otf->LLM_GET_GSUB))
	{
		
		if(fontInst.otf->altCallback == NULL)
		{
			fontInst.otf->altCallback =
				(AltCallback *)tsi_AllocMem(fontInst.otf->mem, sizeof(AltCallback));
		}

		
		fontInst.otf->altCallback->args = args;
		fontInst.otf->altCallback->method = method;
		fontInst.otf->altCallback->gidArray = NULL;

	}

}


void
LLManager:: unregisterAltCallback()
{
	
	if((fontInst.otf) && (fontInst.otf->LLM_GET_GSUB) && (fontInst.otf->altCallback))
	{
		
		if(fontInst.otf->altCallback->gidArray != NULL)
		{
			tsi_DeAllocMem(fontInst.otf->mem, fontInst.otf->altCallback->gidArray);
			fontInst.otf->altCallback->gidArray = NULL;
		}

		tsi_DeAllocMem(fontInst.otf->mem, fontInst.otf->altCallback);

		
		fontInst.otf->altCallback = NULL;

	}
}


int
LLManager::isAltCallbackRegistered()
{
	
	if((fontInst.otf) && (fontInst.otf->LLM_GET_GSUB) && (fontInst.otf->altCallback))
	{
		return 1;
	}
	else
	{
		return 0;
	}

}

#endif 
#endif 

#ifdef ENABLE_DESKTOP_PROFILE
void
LLManager::renderGlyphID(uint16 glyphID)
{
	LLM_ParentAPISetjmp();

	
	LLM_IncNumAPIsInJumpBuf();

	RESET_HF_AND_CACHEKEY();

	
	LLM_RENDER_GLYPH_INTERNALLY(glyphID, 0, 0);

	
	if(this->callbacks[EventMultipleGlyph] != NULL)
	{
		this->callbacks[EventMultipleGlyph]->origX = 0;
		this->callbacks[EventMultipleGlyph]->origY = 0;
		this->callbacks[EventMultipleGlyph]->flag = 0;

		this->callbacks[EventMultipleGlyph]->call();

	}

	LLM_DecNumAPIsInJumpBuf();

	LLM_AfterLongjmpRemFontNEmptyState(curFontID);
}
#endif 


#ifndef ENABLE_TINY_PROFILE
void
LLManager::setIndentValue(LLMIndentEnum indent, uint16 value)
{
	if(indent == LLMLeftIndent)
	{
		this->leftIndent = value;
	}
	else if(indent == LLMRightIndent)
	{
		this->rightIndent = value;
	}

#ifndef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	
	this->indentSpace = (uint16)(this->leftIndent + this->rightIndent);
#endif 

}
#endif 


void
LLManager::setLogicalWidth(uint32 width)
{
	
	if(width < 0x7FFF)
	{
		this->logicalWidth = width;
	}
	else
	{
		this->logicalWidth = 0x7FFF;
	}
}

#ifndef ENABLE_TINY_PROFILE
uint16
LLManager::getIndentValue(LLMIndentEnum indent) const
{
	if(indent == LLMLeftIndent)
	{
		return this->leftIndent;
	}
	else if(indent == LLMRightIndent)
	{
		return this->rightIndent;

	}

	return 0;

}


uint16
LLManager::getLastStateValue (LastStateValueEnum eVal)
{
	uint16 lastState = InvalidLastStateValueEnum;
	
	switch(eVal)
	{
	case LastStateNumChars:
		lastState = this->numUnicodeCount;
		break;
	
	case LastStateNumGlyphs:
		lastState = this->numGlyphCount;
		break;
	
	case LastStateNumLines:
		lastState = this->numLineCount;
		break;
	
	case LastStatePenX:
		lastState = (uint16)(this->lastPenX);
		break;

	case LastStatePenY:
		lastState = (uint16)(this->lastPenY);
		break;

	default:
		LLM_FillErrCodeRetZero(("Wrong LastStateValueEnum" == NULL), LLM_ERR_INVALID_INPUT_LAST_STATE_ENUM);

	}
	return(lastState);

}
#endif 


#ifdef ENABLE_EMBEDDED_FONT

void LLManager::setFontToDefault()
{
	 LLM_ParentAPISetjmp();
	 
	 LLM_IncNumAPIsInJumpBuf();

	 
	 setFont(&defFontData[0], defFontSize, 0);
	 selectFont(0);
	 LLM_AssertZeroError();

	 LLM_DecNumAPIsInJumpBuf();
	 LLM_AfterLongjmpSimple();

}

#endif 

int
LLManager::isUnicodePresent (LLMUnicode unicode)
{

	return GetSfntClassGlyphIndex(fontInst.font, unicode);

}

#ifdef ENABLE_DESKTOP_PROFILE
void
LLManager::layoutChar (LLMUnicode unicode, LLMGlyphMetrics *metrics, uint8 isGindex)
{
	LLM_ParentAPISetjmp();
	register LLMGid gIndex;

	
	LLM_IncNumAPIsInJumpBuf();

	LLM_FillErrCode((metrics != NULL), LLM_ERR_INVALID_INPUT_NULL_MEM);

	if(isGindex == 0)
	{
		gIndex = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, unicode);
	}
	else
	{
		gIndex = unicode;
	}

	if(gIndex != 0)
	{

		RESET_HF_AND_CACHEKEY();

		
		LLM_RENDER_GLYPH_INTERNALLY(gIndex, 0, 0);

		metrics->height = (uint16)fontInst.scaler->height;
		metrics->width = (uint16)fontInst.scaler->width;
		metrics->advanceWidth = (uint16)((fontInst.scaler->xAdvanceWidth16Dot16 + 0x8000) >> 16);
		metrics->leftSideBearing = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
		metrics->ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
	}
	else
	{
		metrics->height = 0;
		metrics->width = 0;
	}

	LLM_DecNumAPIsInJumpBuf();

	LLM_AfterLongjmpRemFontNEmptyState(curFontID);

}

void
LLManager::renderChar(uint16 x, uint16 y, LLMUnicode unicode, uint8 isGindex )
{
	LLM_ParentAPISetjmp();
	register LLMGid gIndex;

	
	LLM_IncNumAPIsInJumpBuf();

	if(isGindex == 0)
	{
		gIndex = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, unicode);
	}
	else
	{
		gIndex = unicode;
	}

	this->penX = ((F16Dot16)x) << 16;
	this->penY = ((F16Dot16)y) << 16;;

	RESET_HF_AND_CACHEKEY();

	
	LLM_RENDER_GLYPH_INTERNALLY(gIndex, 0, 0);

	RENDER_GLYPH ( (uint16)(RealPoint(this->penX + 0x8000)), (uint16)(RealPoint(this->penY + 0x8000)));

	LLM_DecNumAPIsInJumpBuf();

	LLM_AfterLongjmpRemFontNEmptyState(curFontID);
}

GlyphClass *
LLManager::getCharOutline(uint16 unicode, T2K_TRANS_MATRIX * transMatrix, uint8 isGindex)
{
	LLM_ParentAPISetjmp();
	register uint16 tempCmd = (uint16)(GridFitCommands[this->gridfitMode] | T2K_RETURN_OUTLINES);

	
	LLM_IncNumAPIsInJumpBuf();

	if(isGindex == 1)
	{
		tempCmd |= T2K_CODE_IS_GINDEX;
	}

	if(transMatrix != NULL)
	{
		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, transMatrix, 0, &errCode );
		LLM_AssertZeroError();
	}

	
	T2K_RenderGlyph(fontInst.scaler, unicode, 0, 0, greyScaleLevel, tempCmd, &errCode);
	LLM_AssertZeroError();

	if(transMatrix != NULL)
	{
#ifdef ENABLE_SBIT
		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, this->enableSbits, &errCode );
#else
        T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, 0, &errCode );
#endif 
		LLM_AssertZeroError();
	}

	LLM_DecNumAPIsInJumpBuf();
	return fontInst.scaler->glyph;

	LLM_AfterLongjmpRetNull();

}
#endif 

uint16
LLManager::getMaxGlyphHeight() const
{
	
	return this->lineHeight;

}

int
LLManager::getMaxGlyphAscent() const
{
	return this->maxAscent;
}

int
LLManager::getMaxGlyphDescent() const
{
	return this->maxDescent;
}

int
LLManager::getMaxGlyphWidth() const
{
	return ((fontInst.scaler->xMaxLinearAdvanceWidth + 0x8000) >> 16);
}

#ifdef ENABLE_DESKTOP_PROFILE
void
LLManager::setGridFit(register LLMGridFitEnum gridfitEnum)
{
	LLM_ParentAPISetjmpForCache();
	LLM_IncNumAPIsInJumpBufForCache();

	if(this->gridfitMode != gridfitEnum)
	{
#ifndef ENABLE_GASP_SUPPORT
		
		this->command = (uint16)((~GridFitCommands[this->gridfitMode]) & this->command);
		this->gridfitMode = (uint16)gridfitEnum;
		
		this->command = (uint16)(GridFitCommands[this->gridfitMode] | this->command);
		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
#else
		
		this->origCommand = (uint16)((~GridFitCommands[this->gridfitMode]) & this->origCommand);
		this->gridfitMode = (uint16)gridfitEnum;
		
		this->origCommand = (uint16)(GridFitCommands[this->gridfitMode] | this->origCommand);

		if((fontInst.scaler != NULL) && (this->enableGasp == 1) && (this->aliasMode != LLMNoAntialias))
		{
			gaspifyCommands();
		}
		else
		{
			this->greyScaleLevel = this->origGrayscaleLevel;
			this->command = this->origCommand;
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
		}
#endif 
	}

	LLM_DecNumAPIsInJumpBufForCache();
	LLM_AfterLongjmpSimpleForCache();
}

LLMGridFitEnum
LLManager::getGridFit() const
{
	return (LLMGridFitEnum)(this->gridfitMode);
}
#endif 

void
LLManager::setInputFormat(LLMInputFormatEnum inputFormat)
{
	this->inputFormat = inputFormat;
}

LLMInputFormatEnum
LLManager::getInputFormat() const
{
	return (LLMInputFormatEnum)this->inputFormat;
}

#ifndef ENABLE_TINY_PROFILE
void
LLManager::setTextWrapping (int value)
{
   
	this->textWrapping = (value == 0) ? 0 : 1;
}

int
LLManager::getTextWrapping() const
{
	return this->textWrapping;
}
#endif 

#ifdef ENABLE_SBIT
void
LLManager::setSbits( int value )
{
	
	value = (value == 0) ? 0 : 1;

	if(this->enableSbits != (uint32)value)
	{
		LLM_ParentAPISetjmp();
		
		LLM_IncNumAPIsInJumpBuf();

		
		this->enableSbits = value;

		
		if(fontInst.scaler != NULL)
		{
			setTransformation();
		}

		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpSimple()
	}

}

void
LLManager::setSbitsDepth(int sbitsDepth)
{
	if(this->reqSbitsDepth != sbitsDepth)
	{
		LLM_ParentAPISetjmpForCache()

		
		LLM_IncNumAPIsInJumpBufForCache();

		this->reqSbitsDepth = (uint8)sbitsDepth;

		if(T2K_FontSbitsExists(fontInst.scaler))
		{
			T2K_SetEBBitDepth(fontInst.scaler, this->reqSbitsDepth);

			
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
		}

		LLM_DecNumAPIsInJumpBufForCache();

		LLM_AfterLongjmpSimpleForCache()
	}

}

int
LLManager::getSbitsDepth() const
{
	return (int)this->reqSbitsDepth;
}

int 
LLManager::isFontPureSbits(uint32 fontID)
{
	if((fontID < maxFontNum) && (this->llmFontArray[fontID].font != NULL))
	{
		this->fontInst = this->llmFontArray[fontID];
		
#ifdef ENABLE_TTF_FONT
		if(((this->fontInst.font->bloc != NULL) && (this->fontInst.font->loca == NULL))
#ifdef ENABLE_BDF
		   || (this->fontInst.font->bdf != NULL)
#endif 
#ifdef ENABLE_WINFNT
		   || (this->fontInst.font->winFnt != NULL)
#endif 
			)
		{
			return 1;
		}
#else
#ifdef ENABLE_BDF
            if(this->fontInst.font->bdf != NULL)
            {
                return 1;
            }
#endif 
        
#ifdef ENABLE_WINFNT
        if(this->fontInst.font->winFnt != NULL)
        {
            return 1;
        }
#endif 
#endif 
	}
	
	return 0;
	
}

int
LLManager::fontSbitsExists(uint32 fontID)
{
	if((fontID < maxFontNum) && (this->llmFontArray[fontID].font != NULL))
	{
		this->fontInst = this->llmFontArray[fontID];
		
		return T2K_FontSbitsExists(this->fontInst.scaler);
	}
	
	return 0;

}

#endif 

#ifdef ENABLE_GASP_SUPPORT
void
LLManager::setGaspSupport(int flag)
{
	if(flag != this->enableGasp)
	{
		LLM_ParentAPISetjmpForCache()

		
		LLM_IncNumAPIsInJumpBufForCache();

		this->enableGasp = (uint8)flag;

		if(this->aliasMode != LLMNoAntialias)
		{
			if(flag)
			{
				gaspifyCommands();
			}
			else
			{
				
				this->command = this->origCommand;
				this->greyScaleLevel = this->origGrayscaleLevel;
				
				LLM_FLUSH_CACHE;
				
				LLM_AssureZeroErrorForCache();
			}

			
			setFilterParamValues();
			

		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}

int
LLManager::getGaspSupport()
{
	return this->enableGasp;
}
#endif 

#ifdef ENABLE_DESKTOP_PROFILE
void
LLManager::setPlatformIDs(uint16 platformID, uint16 platformSpecificID)
{
	LLM_ParentAPISetjmp();

	
	LLM_IncNumAPIsInJumpBuf();

	this->platformID = platformID;
	this->platformSpecificID = platformSpecificID;

	if((fontInst.scaler != NULL) && ((fontInst.font->preferedPlatformID != platformID) || (fontInst.font->preferedPlatformSpecificID != platformSpecificID)))
	{
		
		Set_PlatformID(fontInst.scaler, this->platformID);
		Set_PlatformSpecificID(fontInst.scaler, this->platformSpecificID);
#ifdef ENABLE_TTF_FONT
		FF_ForceCMAPChange(fontInst.scaler, &this->errCode);
#endif 
		LLM_AssertZeroError();
	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpRemFont(this->curFontID);

}

int
LLManager::getPlatformIDs(uint16 * platformIDptr, uint16 * platformSpecificIDptr)
{
	if(fontInst.scaler != NULL)
	{
		LLM_FillErrCodeRetZero((fontInst.font != NULL), LLM_ERR_INVALID_INPUT_NO_FONT_SELECTED);
		LLM_FillErrCodeRetZero(((platformIDptr != NULL) && (platformSpecificIDptr != NULL)), LLM_ERR_INVALID_INPUT_NULL_MEM);
		*platformIDptr = fontInst.font->preferedPlatformID;
		*platformSpecificIDptr = fontInst.font->preferedPlatformSpecificID;

		return 1;
	}

	return 0;

}
#endif 

#ifndef ENABLE_TINY_PROFILE
int
LLManager::	getNumEncodingTables()
{
	if((fontInst.scaler != NULL) && (fontInst.font->cmap != NULL))
	{
		return fontInst.font->cmap->numEncodingTables;
	}

	return 0;

}

int
LLManager::getEncodingTableValue(uint32 * tableValue)
{
	if((fontInst.scaler != NULL) && (fontInst.font->cmap != NULL))
	{
		register uint32 numEncodingTables = fontInst.font->cmap->numEncodingTables;
		register sfnt_platformEntry ** platform = fontInst.font->cmap->platform;
		register uint32 index;

		for(index = 0; index < numEncodingTables; index ++)
		{
			tableValue[index] = (((uint32)platform[index]->platformID) << 16) | platform[index]->specificID;
		}

		return 0;
	}

	return 0;

}


int
LLManager::isEncodingPresent(uint32 platformEncoding, uint32 platformSpecificEncoding)
{
	if((fontInst.scaler != NULL) && (fontInst.font->cmap != NULL))
	{
		register uint32 numEncodingTables = fontInst.font->cmap->numEncodingTables;
		register sfnt_platformEntry ** platform = fontInst.font->cmap->platform;
		register uint32 index;

		for(index = 0; index < numEncodingTables; index ++)
		{
			if((platform[index]->platformID == platformEncoding) && (platform[index]->specificID == platformSpecificEncoding))
			{
				return 1;
			}
		}
	}

	return 0;

}
#endif 

#ifdef ENABLE_KERNING
const T2K_KernPair *
LLManager::getKernPairs( uint16 *baseSet, int baseLength, uint16 charCode, int *pairCount )
{
	LLM_FillErrCodeRetNull((baseSet != NULL), LLM_ERR_INVALID_INPUT_NULL_MEM);
	LLM_FillErrCodeRetNull((pairCount != NULL), LLM_ERR_INVALID_INPUT_NULL_MEM);

	if(this->kernPair != NULL)
	{
		tsi_DeAllocMem(this->commonMemObject, this->kernPair);
		this->kernPair = NULL;
	}

	this->kernPair = T2K_FindKernPairs(this->fontInst.scaler, baseSet, baseLength, charCode, pairCount);

	return this->kernPair;

}
#endif 

void
LLManager::setResolution( int32 xRes, int32 yRes)
{
#ifndef ENABLE_MULTIPLE_INSTANCE
	if((this->xRes != xRes) || (this->yRes != yRes))
#endif 
	{
		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		this->xRes = xRes;
		this->yRes = yRes;
		setTransformation();

		getLineHeight();
		updateExtender();

		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();

	}
}

void
LLManager::getResolution( int32 *xRes, int32 *yRes)
{
	*xRes = this->xRes;
	*yRes = this->yRes;
}

#ifdef ENABLE_DYNAMIC_COLOR

int LLManager::setColorLayout(LLMColorLayout colorLayout)
{
	LLM_FillErrCodeRetNeg((colorLayout < LLMColorLayout_MAX), LLM_ERR_INVALID_INPUT_COLOR_LAYOUT);

	this->colorLayout = colorLayout;
	this->placeGlyphOnBuffer = placeGlyphOnBufferMethodArray[this->colorLayout];
	this->drawHLine          = drawHLineMethodArray[this->colorLayout];
	this->clearAreaPtr       = clearAreaMethodArray[this->colorLayout];

	return sizeOfMemBufTypeArray[colorLayout];

}


void LLManager::setColorFormat(LLMColorFormat colorFormat)
{
	this->colorFormat   = colorFormat;
}

LLMColorLayout LLManager::getColorLayout()
{
	return this->colorLayout;
}


LLMColorFormat LLManager::getColorFormat()
{
	return this->colorFormat;
}

#endif 

#ifndef ENABLE_TINY_PROFILE
int LLManager::enumerateFont( uint8 index, uint32 * subFontsBuffer, uint16 * fontNameStrBuffer, uint16 languageID )
{
	LLM_ParentAPISetjmp();

    register uint8 *temp;
    int fontIndex = 1;
    LLMFont pfrFontType;
    int numSubFonts;
    int strLenSize = 0;
    register int i = 0;
	
	
	LLM_IncNumAPIsInJumpBuf();

    numSubFonts = this->getSubFontCount(index);
	
	pfrFontType = llmFontArray[index];
	
	T2K_SetNameString( pfrFontType.scaler, languageID, LLMFullFontName , &errCode );
	LLM_AssertZeroError();
	LLM_GET_SIZE_ENUMERATE_FONT(pfrFontType.scaler);
	
    while(fontIndex < numSubFonts)
    {
        pfrFontType.font = FF_New_sfntClass(llmFontArray[index].mem,llmFontArray[index].fontType, fontIndex, llmFontArray[index].in, NULL, NULL, &errCode );
		LLM_AssertZeroError();
        pfrFontType.scaler = NewT2K( pfrFontType.font->mem, pfrFontType.font, &errCode );
		LLM_AssertZeroError();

		
        Set_PlatformID(pfrFontType.scaler, this->platformID);
        Set_PlatformSpecificID(pfrFontType.scaler, this->platformSpecificID);

		
        T2K_SetNameString( pfrFontType.scaler, languageID, LLMFullFontName , &errCode );
		LLM_AssertZeroError();

		LLM_GET_SIZE_ENUMERATE_FONT(pfrFontType.scaler);

        DeleteT2K(pfrFontType.scaler,&errCode);
		LLM_AssertZeroError();
        Delete_sfntClass( pfrFontType.font, &errCode );
		LLM_AssertZeroError();
        fontIndex++;

    }

    (* subFontsBuffer) = (uint32)strLenSize;

	LLM_DecNumAPIsInJumpBuf();
    return numSubFonts;

	LLM_AfterLongjmpRetZero();

}

int LLManager::getSubFontCount(int index)
{
	if(this->isValidFont(index))
	{
		return llmFontArray[index].font->numberOfLogicalFonts;
	}
	return -1;
}
#endif 

#ifdef ENABLE_LINES_STYLES
void LLManager::setLineStyle(LLMLineType lineType, LLMLineStyle lineStyle)
{
	LLM_SET_LINE_LINESTYLE(this->lineStyleFlag, lineType, lineStyle);
}

LLMLineStyle LLManager::getLineStyle(LLMLineType lineType)
{
	return LLM_GET_LINE_LINESTYLE(this->lineStyleFlag, lineType);
}
#endif 

#ifdef ENABLE_TAB_PROCESSING
#ifdef ENABLE_TABSTOP
void
LLManager::setTabstop(const LLMTabstop * array, uint32 length)
{
	this->tabstopArray = array;
	this->tabstopArrayLength = (uint16)length;
}

void
LLManager::getTabstop(LLMTabstop ** tabstopArray, uint32 * length) const
{
	LLM_Return((tabstopArray != NULL) && (length != NULL));
	*tabstopArray = (LLMTabstop *)this->tabstopArray;
	*length = this->tabstopArrayLength;

}
#endif 
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
void
LLManager::setUnicodeRangeFont(LLMUnicodeRange *uniRangePtr,int arrLen)
{
	this->llmUniRangeArray = uniRangePtr;
	this->llmUniRangeArrayLen     = (uint16)arrLen;
}


void
LLManager::getUnicodeRangeFont(LLMUnicodeRange ** uniRangePtr,int * arrLen)
{
	(* uniRangePtr) = this->llmUniRangeArray;
	(* arrLen)      = this->llmUniRangeArrayLen;
}

#endif 

#ifdef ENABLE_T1_FORCE_ENCODING

FF_T1_Encoding 
LLManager::getT1FontEncoding(int index)
{
	if((index < maxFontNum) && (this->llmFontArray[index].font != NULL) && (this->llmFontArray[index].font->T1 != NULL))
	{
		return tsi_GetT1Encoding(this->llmFontArray[index].font->T1);
	}
	
	return FF_T1_DEFAULT_ENCODING;
	
}

int 
LLManager::setT1FontEncoding(int index, FF_T1_Encoding encoding)
{
	if((index < maxFontNum) && (this->llmFontArray[index].font != NULL) && (this->llmFontArray[index].font->T1 != NULL))
	{
		return tsi_ForceT1Encoding(this->llmFontArray[index].font->T1, encoding);
	}
	
	return 0;
	
}

#endif 

uint32 LLManager::getLayoutHeight()
{
	LLM_FillErrCodeRetZero((this->lTail != NULL) && (this->lTail == this->rTail->data.lEnd) && (this->lTail->data.height >= this->lTail->data.ascent)
				  , LLM_ERR_INVALID_INPUT_NO_STRING);

	return (uint32)((uint32)(this->lTail->data.baseY) + (uint32)(this->lTail->data.height - this->lTail->data.ascent) - this->startY + 1);

}

#ifdef ENABLE_CACHE
void
LLManager::resetCache()
{
	LLM_ParentAPISetjmpForCache();
	LLM_IncNumAPIsInJumpBufForCache();
	LLM_FLUSH_CACHE;
	
	LLM_AssureZeroErrorForCache();
	LLM_DecNumAPIsInJumpBufForCache();
	LLM_AfterLongjmpSimpleForCache();
}

#ifdef ENABLE_CACHE_RESIZE

uint32 
LLManager::getCacheSize()
{
	return this->cacheSize;
	
}


void 
LLManager::setCacheSize(uint32 newSize)
{
	if(this->cacheSize != newSize)
	{
		FF_CM_Class *newCache;

		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		
		newCache = FF_CM_SetCacheSize(this->cache, newSize, HASHSZ, &this->errCode);

		if(newCache)
		{
			this->cacheSize = newSize;
			this->cache = newCache;
		}

		LLM_AssertZeroError();

		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();
	}
}

#endif 
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE

void LLManager::setMaximumLines(uint16 lineNumber,uint8 applyNow)
{
	this->llmTerminationCount = lineNumber;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	if(applyNow)
	{
		LLM_ParentAPISetjmp();

		LineRecListNode * recNode = this->rHead;
		LineListNode * lineNode = NULL;
		uint16 lineCount = 0;

		
		LLM_IncNumAPIsInJumpBuf();

		
		while((recNode != NULL) && ((recNode->data.lineStart + recNode->data.lEnd->data.index + 1) < this->llmTerminationCount))
		{
			recNode = recNode->next;
		}

		if(recNode != NULL)
		{
			lineNode = recNode->data.lStart;
			lineCount = (uint16)(recNode->data.lineStart + lineNode->data.index);
			while(lineNode != recNode->data.lEnd->next)
			{
				if((lineCount + 1) == this->llmTerminationCount)
				{
					
					break;
				}

				lineNode = lineNode->next;
				lineCount = (uint16)(lineCount + 1);
			}
		}

		if(recNode != NULL)
		{
			if(lineNode->data.runStart->data.gStart != NULL)
			{
				if(this->terminationUniCount != 0)
				{
#ifdef ENABLE_SPACE_WRAP
					if(lineNode->data.spaceFlag)
					{
						this->unWrapSpace(lineNode);
					}
#endif 
					this->createLayoutLines(lineNode->data.runStart,recNode->data.lEnd->data.runEnd,lineNode,recNode,1);
				}
			}

			this->deleteNodes();
		}

		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();
	}
#else
	UNUSED(applyNow);
#endif 
}


void LLManager::setMaxHeight(uint32 height,uint8 applyNow)
{
	this->llmTerminationHeight = height;
	this->llmTerminationCount = 0;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
	if(applyNow)
	{
		LLM_ParentAPISetjmp();
		LineRecListNode * recNode = this->rHead;
		LineListNode * lineNode = NULL;

		
		LLM_IncNumAPIsInJumpBuf();

		
		while((recNode != NULL) && ((recNode->data.lEnd->data.baseY + (recNode->data.lEnd->data.height - recNode->data.lEnd->data.ascent + 1)) < this->llmTerminationHeight))
		{
			recNode = recNode->next;
		}

		if(recNode != NULL)
		{
			lineNode = recNode->data.lStart;
			while(lineNode != recNode->data.lEnd->next)
			{
				if((lineNode->data.baseY + (lineNode->data.height - lineNode->data.ascent + 1)) > this->llmTerminationHeight)
				{
					if(lineNode->prev != NULL)
					{
						lineNode = lineNode->prev;
						recNode = lineNode->data.rec;
					}
					this->llmTerminationCount = (uint16)(recNode->data.lineStart + lineNode->data.index + 1);
					break;
				}
				else if((lineNode->data.baseY + (lineNode->data.height - lineNode->data.ascent + 1)) == this->llmTerminationHeight)
				{
					
					this->llmTerminationCount = (uint16)(recNode->data.lineStart + lineNode->data.index + 1);
					break;
				}

				lineNode = lineNode->next;
			}
		}

		if( ( (this->llmTerminationCount != 0) || (this->terminationArray != NULL) ) && (lineNode != NULL))
		{
			if(lineNode->data.runStart->data.gStart != NULL)
			{
#ifdef ENABLE_SPACE_WRAP
				if(lineNode->data.spaceFlag)
				{
					this->unWrapSpace(lineNode);
				}
#endif 
				this->createLayoutLines(lineNode->data.runStart,recNode->data.lEnd->data.runEnd,lineNode,recNode,1);
			}
			else if(this->llmTerminationCount != 0)
			{
				this->llmTerminationCount--;
			}

			this->deleteNodes();
		}

		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();
	}
#else
	UNUSED(applyNow);
#endif 
}


void LLManager::setLLMTerminationStyle(uint16 unicode,uint16 count)
{
	LLM_ParentAPISetjmp();

	
	LLM_IncNumAPIsInJumpBuf();
	
	this->terminationUnicode  = unicode;

	if(count < LLM_MAX_TERMINATION_COUNT)
	{
		this->terminationUniCount = count;
	}
	else
	{
		this->terminationUniCount = LLM_MAX_TERMINATION_COUNT;
	}

	this->terminationUni.unicode = this->terminationUnicode;
	this->updateLLMTerminationStyle();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();

}

#ifndef ENABLE_TINY_PROFILE
void LLManager::setLLMTerminationArray(LLMUnicode * uniArray,uint16 arrLen)
{
	LLM_ParentAPISetjmp();

	
	LLM_IncNumAPIsInJumpBuf();

	this->terminationArray       = uniArray;

	if(arrLen < LLM_MAX_TERMINATION_COUNT)
	{
		this->terminationUniCount = arrLen;
	}
	else
	{
		this->terminationUniCount = LLM_MAX_TERMINATION_COUNT;
	}
	this->updateLLMTerminationStyle();

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();
}
#endif 


#endif 

#ifdef ENABLE_AUTO_KERNING

void 
LLManager::setAutoKerning(int flag)
{
	this->enableAutoKerning = (uint32)(flag & 0x01);
}

int  
LLManager::getAutoKerning(void)
{
	return (int)this->enableAutoKerning;
}

#endif 

#ifdef ENABLE_LINE_COLOR
void
LLManager::setLineColor(LLMLineType lineType, uint8 red, uint8 green, uint8 blue)
{
	this->lineColorArray[(lineType >> 1) - 1] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(red, green, blue);
}

LLM_MEM_BUF_TYPE
LLManager::getLineColor(LLMLineType lineType)
{
	return (LLM_MEM_BUF_TYPE)this->lineColorArray[(lineType >> 1) - 1];
}
#endif 

#ifdef ENABLE_DYNAMIC_BIDI_CONTROL

void 
LLManager::setBidiControl(LLMBidiControl bCtrl)
{
	this->bidirControl = (uint8)bCtrl;
}

LLMBidiControl 
LLManager::getBidiControl()
{
	return (LLMBidiControl)this->bidirControl;
}
	
#endif 

#ifndef ENABLE_TINY_PROFILE
void 
LLManager::setSkewFactor(int8 skewFactor)
{
	
	if(this->userSkewFactor != skewFactor)
	{
		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		this->userSkewFactor = skewFactor;
		
		
		if(this->fontStyle & LLMFontItalic)
		{
			this->skewFactor = this->userSkewFactor;
			this->setTransformation();
		}

		LLM_DecNumAPIsInJumpBuf();
		LLM_AfterLongjmpSimple();
	}
}
#endif 

#if (!(defined LLM_NO_COLOR_LCD_FILTERS)) && (defined ENABLE_COLORBORDERS)
void
LLManager::setBorderWidth(uint8 borderWidth)
{
	if(this->borderWidth != borderWidth)
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		this->borderWidth = borderWidth;

		if(this->fontStyle & LLMFontBordered)
		{
			
			this->filterParam.borderParams.dX = borderWidth;
			this->filterParam.borderParams.dY = borderWidth;
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}
#endif 

#ifdef ENABLE_OUTLINEFILTER
void
LLManager::setOutlineWidth(uint8 outlineWidth)
{
	if(this->outlineWidth != outlineWidth )
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
		
		this->outlineWidth = outlineWidth;

		if(this->fontStyle & LLMFontOutlined)
		{
			
			this->filterParam.outlineParams.thickness = outlineWidth;
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}
#endif 

#ifndef ENABLE_TINY_PROFILE
void
LLManager::setBoldPercentage(uint8 boldPct)
{
	if(this->boldPercent != boldPct)
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
		
		this->boldPercent = boldPct;
#ifdef ENABLE_BOLDFILTER
		if(this->fontStyle & LLMFontBold)
		{
			
			this->filterParam.boldParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) * this->boldPercent)/100;
			
			if(this->filterParam.boldParams.dX == 0)
			{
				this->filterParam.boldParams.dX = 1;
			}			
		}
#endif 

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}
#endif 

#ifdef ENABLE_FRACTIONAL_SIZE

void 
LLManager::setFracSizeMode(int mode)
{
	if(this->fracSizeMode != mode)
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->fracSizeMode = (uint8)mode;
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
		
		if(this->fontInst.scaler != NULL)
		{
			LLM_SET_FRAC_SIZE_PROP(this->fontInst.scaler, this->fracSizeMode);
		}
		
		if(mode)
		{
			this->fracPenCommand = T2K_USE_FRAC_PEN;
			this->command = (uint16)(this->command | T2K_USE_FRAC_PEN);
		}
		else
		{
			this->fracPenCommand = 0;
			this->command = (uint16)(this->command & ~T2K_USE_FRAC_PEN);
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}

int
LLManager::getFracSizeMode()
{
	return this->fracSizeMode;
}

#endif 

#ifdef ENABLE_MARKCLASS_CHECK

void
LLManager::setMarkClassCheck(int mode)
{
	this->checkMarkClass = (uint8)mode;
}

int
LLManager::getMarkClassCheck()
{
	return this->checkMarkClass;
}

#endif 

#ifdef ENABLE_GLOWFILTER
void LLManager::setGlowParams(int32 glowIntensity, int32 glowSpread, LLM_MEM_BUF_TYPE glowColor)
{
	this->filterParam.glowParams.glow = glowIntensity;
	this->filterParam.glowParams.spread = glowSpread;
	this->filterParam.glowParams.glowR = (uint32) LLM_GET_R(glowColor);
	this->filterParam.glowParams.glowG = (uint32) LLM_GET_G(glowColor);
	this->filterParam.glowParams.glowB = (uint32) LLM_GET_B(glowColor);
} 

void LLManager::getGlowParams(int32 *glowIntensity, int32 *glowSpread, LLM_MEM_BUF_TYPE *glowColor)
{
	if(glowIntensity != NULL)
	{
		*glowIntensity = this->filterParam.glowParams.glow;
	} 
	
	if(glowSpread != NULL)
	{
		*glowSpread = this->filterParam.glowParams.spread;
	} 
	
	if(glowColor != NULL)
	{
		*glowColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR((uint8)this->filterParam.glowParams.glowR, (uint8)this->filterParam.glowParams.glowG, (uint8)this->filterParam.glowParams.glowB);
	} 
} 
#endif 

#ifdef ENABLE_CHAR_TRANSFORMATION
void LLManager::setGlyphTransformation(T2K_TRANS_MATRIX * transMat)
{
	if( !transMat )
	{
		glyphTransMat.t00 = glyphTransMat.t01 = glyphTransMat.t10 = glyphTransMat.t11 = 0;
		glyphTransMatType = 0;
	}
	else
	{
		glyphTransMat.t00 = transMat->t00;
		glyphTransMat.t01 = transMat->t01;
		glyphTransMat.t10 = transMat->t10;
		glyphTransMat.t11 = transMat->t11;
		
		if(glyphTransMat.t00 != 0 || glyphTransMat.t10 != 0 || glyphTransMat.t01 != 0 || glyphTransMat.t11 != 0)
		{
			
			glyphTransMatType = 0x01; 

			if(glyphTransMat.t01 == 0 && glyphTransMat.t10 == 0)
			{
				if(glyphTransMat.t00 > 0 &&  glyphTransMat.t11 < 0)
				{
					glyphTransMatType = 0x02; 
				}
				else if( glyphTransMat.t00 < 0 &&  glyphTransMat.t11 > 0)
				{
					glyphTransMatType = 0x03; 
				}  
			} 
		}
		else
		{
			glyphTransMatType = 0;
		}  
	} 

	if(this->fontInst.font != NULL)
	{
		this->setTransformation();
	}

	if(this->fontStyle)
	{
		this->setStyle((LLMFontStyle)this->fontStyle, 1);
	}

} 
#endif 
#endif 


#ifdef ENABLE_T2K_TV_EFFECTS
void
LLManager::setShadowWidth(uint8 shadowWidth)
{
	if(this->shadowWidth != shadowWidth)
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		this->shadowWidth = shadowWidth;

		if((this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed))
		{
			
			this->filterParam.tvfilterParams.dX = shadowWidth;
		}

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}
#endif 

#ifndef ENABLE_TINY_PROFILE
void
LLManager::setSizeRatio(int index, uint16 sizeRatio)
{
	if(this->isValidFont(index))
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		this->llmFontArray[index].sizeRatio = sizeRatio;
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}


uint16
LLManager::getSizeRatio(int index)
{
	if(this->isValidFont(index))
	{
		return this->llmFontArray[index].sizeRatio;
	}
	return 0;
}
#endif 


#ifdef LLM_NEED_SCRIPT
void 
LLManager::getScriptLevelType(LLMUnicode unicode, LLMScriptName * script, uint8 * isRtoL)
{
	LLMScriptName tmpScript = LLM_SCR_NONE;
	uint8 tmpisRtoL = 0;

	tmpScript = (LLMScriptName)getComplexScriptType(unicode, (uint16)tmpScript);
	if(	LLMisScriptRtoL(tmpScript INCLUDE_ARG_GRACEFULLY(&this->llmEnv)))
	{
		tmpisRtoL = 1;
	}
	(* script) = tmpScript;
	(* isRtoL) = tmpisRtoL;
}
#endif 


#ifdef ENABLE_DIRECT_GPOS_ACCESS
LLMGPOSStruct * 
LLManager:: getGPOSData()
{
	return this->gposStruct;
}
#endif 


#ifdef ENABLE_CHAR_TRANSFORMATION
void 
LLManager:: setCharTransWidthRatio(uint8 widthPercent)
{
	if(widthPercent <= 100)
	{
		this->widthTransRatio = widthPercent;
	}
}


uint8 
LLManager::getCharTransWidthRatio()
{
	return this->widthTransRatio;
}
#endif 


#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
void 
LLManager::setAlphaFactor(uint8 alphaFactor)
{
	if(alphaFactor <= 100)
	{
		this->alphaFactor = alphaFactor;
	}
}
#endif 


#ifdef ENABLE_USER_FILTERS
void 
LLManager::setUserFilterMethod(LLM_FilterFuncPtr filterMethod, void * filterParam)
{
	this->llmUserFilter.filterMethod = filterMethod;
	this->llmUserFilter.param = filterParam;
}
#endif 

#ifdef ENABLE_DIRECT_METRICS
void
LLManager:: setFontGlyphMetric(LLMFontGlyphMetrics * obj, int fontGlyphMetricsLength, int fontID)
{
	if((fontID < LLM_MAX_NUM_FONTS) && (this->isValidFont(fontID)) )
	{
		this->llmFontArray[fontID].fontGlyphMetrics = obj;
		this->llmFontArray[fontID].fontGlyphMetricsLength = fontGlyphMetricsLength;
	}
}
#endif 

#ifdef ENABLE_SMARTSCALE
void
LLManager::setSmartScale(int smartScaleFlag, int fontID)
{
	if((this->isValidFont(fontID) != 0x00) && (this->llmFontArray[fontID].isSmartScaleValid != (uint8)smartScaleFlag))
	{
		LLM_ParentAPISetjmpForCache();
		LLM_IncNumAPIsInJumpBufForCache();

		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
		this->llmFontArray[fontID].isSmartScaleValid = (uint8)smartScaleFlag;
		T2K_SetSmartScale(this->llmFontArray[fontID].scaler, (int16)(smartScaleFlag != 0));

		LLM_DecNumAPIsInJumpBufForCache();
		LLM_AfterLongjmpSimpleForCache();
	}
}

uint8
LLManager::getSmartScale(int fontID)
{
	if(this->isValidFont(fontID) != 0x00)
	{
		return this->llmFontArray[fontID].isSmartScaleValid;
	}
	return 0xFF;
}
#endif 


uint32
LLManager::getLogicalWidth()
{
	return this->logicalWidth;
}


int
LLManager::getCurFont()
{
	return this->curFontID;
}


#ifdef ENABLE_INTERCHAR_SPACING
InterCharSpaceType
LLManager::getInterCharSpace()
{
	return this->interCharSpace;
}
#endif 


#ifdef ENABLE_NEW_RUN_CALLBACK
void
LLManager::registerNewRunCallback(LLMUnicodeCallback method, void * args)
{
	this->uniCallback.method = method;
	this->uniCallback.handle = args;
}


void
LLManager::setOffsetArrayForCallback (uint32 * offsetArray, uint32 length)
{
	this->uniCallback.array = offsetArray;
	this->uniCallback.length = length;
}

#endif 


#ifdef ENABLE_LINEGAP
int16
LLManager::getLineGap() const
{
	return this->lineGap;
}


void
LLManager::setLineGap(int16 value)
{
	
	this->lineGap = value;
}


int16
LLManager::getBeforeRecordGap() const
{
	return this->beforeRecordGap;
}


int16
LLManager::getAfterRecordGap() const
{
	return this->afterRecordGap;
}


void
LLManager::setBeforeRecordGap(int16 recordGap)
{
	this->beforeRecordGap = recordGap;
}


void
LLManager::setAfterRecordGap(int16 recordGap)
{
	this->afterRecordGap = recordGap;
}

#endif 

#ifndef ENABLE_TINY_PROFILE
LLMLineExtender
LLManager::getLineExtender() const
{
	return (LLMLineExtender)this->extenderVal.extender;
}


#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
void
LLManager::applyMarkedFeatures(uint8 isGSUB)
{
	LLM_FillErrCode((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INVALID_INPUT_OTF_TABLE_TYPE);
	

	markLookupsFromActiveLang(fontInst.otf, isGSUB
#ifdef ENABLE_NATIVE_OTF
							  , (getNativeOTFClass()), &isNativeOTFApplied
#endif 
							  );
}
#endif 
#endif 

#ifndef ENABLE_TINY_PROFILE
LLMFontStyle
LLManager::getStyle() const
{
	return (LLMFontStyle)this->fontStyle;
}


int
LLManager::isStyleSet(LLMFontStyle style) const
{
	return  (this->fontStyle & style);
}
#endif 

uint16
LLManager::getSize() const
{
	return (uint16)LLM_GET_INT_FONTSIZE(this->fontSize);
}


#ifdef ENABLE_FRACTIONAL_SIZE
uint32
LLManager::getFracSize() const
{
	return this->fontSize;
}
#endif 


#ifndef LLM_NO_COLOR_LCD_FILTERS

LLM_MEM_BUF_TYPE
LLManager::getForeGroundColor() const
{
	return (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(this->foreGroundR,
											this->foreGroundG,
											this->foreGroundB);
}


LLM_MEM_BUF_TYPE
LLManager::getBackGroundColor() const
{
	return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->backGroundR,
											this->backGroundG,
											this->backGroundB);
}

#ifdef ENABLE_COLORBORDERS


LLM_MEM_BUF_TYPE
LLManager::getOutlineColor() const
{
	return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->outR, this->outG, this->outB);
}

#endif 


#ifdef ENABLE_T2K_TV_EFFECTS
LLM_MEM_BUF_TYPE
LLManager::getShadowColor()
{
	return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->shadowR, this->shadowG, this->shadowB);
}


uint8
LLManager::getShadowWidth()
{
	return this->shadowWidth;
}

#endif 
#endif 


#ifdef ENABLE_OTF_JSTF
void
LLManager::setOTFJustify (int flag)
{
	this->isOTFJstfEnabled = (flag == 0) ? 0 : 1;
}


int
LLManager::getOTFJustify ()
{
	return (int)this->isOTFJstfEnabled;
}
#endif 


#ifdef ENABLE_LLMANAGER_NEWDELETE
void * 
LLManager::operator new(size_t size)
{
	return (void *)CLIENT_MALLOC(size);
}


void
LLManager::operator delete(void * mem)
{
	CLIENT_FREE(mem);
}
#endif 


#ifdef ENABLE_COLORBORDERS
uint8
LLManager::getBorderWidth()
{
	return this->borderWidth;
}
#endif 


#ifdef ENABLE_OUTLINEFILTER
uint8
LLManager::getOutlineWidth()
{
	return this->outlineWidth;
}
#endif 


#ifndef ENABLE_TINY_PROFILE
uint8
LLManager::getBoldPercentage()
{
	return this->boldPercent;
}


int8
LLManager::getSkewFactor()
{
	return this->userSkewFactor;
}
#endif 

int16
LLManager::getFontType(int index)
{
	LLM_FillErrCodeRetNeg((index < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	return this->llmFontArray[index].fontType;
} 


#ifdef ENABLE_LOWLEVEL_ACCESS
T2K *
LLManager::getFontInstScaler(int index)
{
	LLM_FillErrCodeRetNull((index < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	return this->llmFontArray[index].scaler;
} 


sfntClass *
LLManager::getFontInstSfntClass(int index)
{
	LLM_FillErrCodeRetNull((index < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	return this->llmFontArray[index].font;
}


uint8 *
LLManager::getFontInstBuffer(int index)
{
	LLM_FillErrCodeRetNull((index < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	return this->llmFontArray[index].fontBuffer;
}


LineRecListNode *
LLManager::getRHead()
{
	LLM_FillErrCodeRetNull((this->rHead != NULL), LLM_ERR_INVALID_INPUT_NO_STRING);
	return this->rHead;
}


#ifdef ENABLE_ALTERNATE_FONT_STREAM
uint8*
LLManager::getFontInstAltBuffer(int index)
{
	LLM_FillErrCodeRetNull((index < maxFontNum), LLM_ERR_INVALID_INPUT_FONT_ID);
	return this->llmFontArray[index].altFontBuffer;
}
#endif 


#ifdef ENABLE_CACHE
FF_CM_Class *
LLManager::getCache()
{
	return this->cache;
} 
#endif 
#endif 	


#ifdef ENABLE_CUSTOMRUN
void
LLManager::registerCustomDrawCallback(LLMCustomDrawCallback method,void * args)
{
	this->customDrawMethod = method;
	this->imgArgs = args;
}
#endif 


#ifdef ENABLE_CHAR_TRANSFORMATION
const T2K_TRANS_MATRIX * 
LLManager::getGlyphTransformation() const
{
	return &glyphTransMat;
}
#endif 


#ifdef ENABLE_LLM_MEMORY_VALIDATION
uint32
LLManager::getRAMUsed()
{
	return totalRAM;
}
#endif 

#ifndef ENABLE_TINY_PROFILE
void
LLManager::setClippingMode(int clipping)
{
	this->clipFlag = (uint8)clipping;
}


uint8
LLManager::getClippingMode()
{
	return this->clipFlag;
}
#endif 

#ifdef ENABLE_FRACTIONAL_SIZE
void LLManager::setZoomFactor(F16Dot16 factor)
{
	F16Dot16 tmpZoomFactor = this->zoomFactor;

	if(factor == 0)
	{
		
#ifndef ENABLE_DYNAMIC_RUNCHANGE
		setFracSize(util_FixDiv(this->fontSize, this->zoomFactor));
#endif 
		this->zoomFactor = DEFAULT_ZOOMFACTOR;
		finalizeZoom(tmpZoomFactor);
	}
	else
	{

		tmpZoomFactor = util_FixMul(this->zoomFactor , factor);

		
		if((factor != DEFAULT_ZOOMFACTOR) && (tmpZoomFactor != 0))
		{
			LineListNode *lNode = this->lHead;
			LayoutLine *layoutLine;
			RunListNode * runNode;
			RunListNode * runEndNext;
			GidListNode * cNode;
			GidListNode * cEnd;
			RunData * runDataPtr;
			uint16 mAscent;
			uint16 mDescent;
			F16Dot16 tmpPenX;
			uint16 tmpRunWidth;
			uint16 tmpLineWidth;
			uint16 maxLineWidth = 0;
			F16Dot16 fracSize;

			
			int32 maxBaseY = (this->originY + this->bufferHeight - 1);

#ifdef ENABLE_OTF
			ReposData * rData;
			int16 deltaShift;
			F16Dot16 xPos;
			F16Dot16 xAdvance;
			F16Dot16 yPos;
			F16Dot16 yAdvance;
#endif 

			this->zoomFactor = tmpZoomFactor;

			while(lNode != this->lTail->next)
			{
				layoutLine = &lNode->data;
				runNode = LLM_LINE_START_DRUN(layoutLine);
				runEndNext = LLM_RUN_DNEXT(LLM_LINE_END_DRUN(layoutLine));
				mAscent = 0;
				mDescent = 0;
				tmpPenX = 0;
				tmpLineWidth = 0;

				do
				{
					runDataPtr = &( RUN_DATA(runNode) );

					
					fracSize = util_FixMul(runDataPtr->size, this->zoomFactor);

					if(fracSize != 0)
					{
						if(this->curFontID != runDataPtr->fontID)
						{
							this->selectFont(runDataPtr->fontID);
						}

						setFracSize(fracSize);

						if(this->maxAscent > mAscent)
						{
							mAscent = this->maxAscent;
						}

						if(this->maxDescent > mDescent)
						{
							mDescent = this->maxDescent;
						}

						if(layoutLine->width != 0)
						{
							runNode->data.x = (uint16)(tmpPenX >> 16);
							tmpRunWidth = 0;
							cNode = LLM_RUN_START_DGNODE(runNode);
							cEnd = LLM_GNODE_DNEXT(LLM_RUN_END_DGNODE(runNode));

							do
							{
								rData = cNode->data.rData;
								SET_HF_AND_CACHEKEY(rData);

								LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, cNode->data.fracX, cNode->data.fracY);
								cNode->data.fLeft = (int16)(this->fontInst.scaler->fLeft26Dot6 >> 6);
								cNode->data.ascent = (int16)(this->fontInst.scaler->fTop26Dot6 >> 6);
								cNode->data.aw = (LLM_AW_TYPE) LLM_GNODE_SET_AW_FROM_REAL(this->fontInst.scaler->xAdvanceWidth16Dot16);
								cNode->data.height = (uint16)this->fontInst.scaler->height;
#ifdef ENABLE_OTF
								
								if((this->fontInst.isOTF) && (rData != NULL))
								{
									
									xPos = util_FixMul(rData->xPos, this->zoomFactor);
									yPos = util_FixMul(rData->yPos, this->zoomFactor);			

									if(rData->type == 1)
									{
										yAdvance = util_FixMul(rData->yAdvance, this->zoomFactor);
#ifdef ENABLE_BIDIR
										if(cNode->data.bLevel == 0x00)
#endif 
										{
											xAdvance = util_FixMul(rData->xAdvance, this->zoomFactor);
											GidListNode * tmpNode = cNode;
											F16Dot16 deltaDiff = 0;
											while(tmpNode->data.gid != rData->glyphID)
											{
												tmpNode = tmpNode->prev;
											}
											deltaDiff = (F16Dot16)(tmpPenX - (tmpNode->data.x << 16));
											deltaShift = (int16)(RealPoint(0x8000 - deltaDiff + xPos - xAdvance));

											
											cNode->data.fLeft = (int16)(cNode->data.fLeft + deltaShift);

										}
										
										deltaShift = (int16)(RealPoint(0x8000 + yPos - yAdvance));
										
										cNode->data.ascent = (int16)(cNode->data.ascent + deltaShift);
									}
									else
									{
#ifdef ENABLE_BIDIR
										if(cNode->data.bLevel == 0x00)
#endif 
										{
											cNode->data.fLeft = (int16)(cNode->data.fLeft + (int16)RealPoint(0x8000 + xPos));
										}

										
										cNode->data.ascent = (int16)(cNode->data.ascent + (int16)RealPoint(0x8000 + yPos));
									}
								}
#endif 

								if(cNode->data.ascent > mAscent)
								{
									mAscent = cNode->data.ascent;
								}

								if((cNode->data.height - cNode->data.ascent) > mDescent)
								{
									mDescent = (uint16)(cNode->data.height - cNode->data.ascent);
								}

								cNode->data.x = (uint16)(tmpPenX >> 16);
								tmpPenX = tmpPenX + LLM_GNODE_SET_AW_FROM_REAL(cNode->data.aw);
								tmpRunWidth = (uint16)(tmpRunWidth + LLM_GNODE_GET_AW_DEVICE(cNode->data.aw));
								
								cNode = LLM_GNODE_DNEXT(cNode);

							}while(cNode != cEnd);

							runNode->data.width = tmpRunWidth;
							tmpLineWidth = (uint16)(tmpLineWidth + tmpRunWidth);
						}
					}

					runNode = LLM_RUN_DNEXT(runNode);

				} while(runNode != runEndNext);

				layoutLine->height = (uint16)(mAscent + mDescent + 1);

#ifdef ENABLE_T2K_TV_EFFECTS
				
				if((this->fontStyle & LLMFontRightShadowed) || (this->fontStyle & LLMFontLeftShadowed))
				{
					layoutLine->height = (uint16)(layoutLine->height + this->filterParam.tvfilterParams.dY);
				}
#endif 

				layoutLine->ascent = mAscent;

				LLM_CALCULATE_LINE_BASEY(lNode, lNode->data.rec);

				
				if(tmpLineWidth > maxLineWidth)
				{
					maxLineWidth = tmpLineWidth;
				}

				if(((int32)(lNode->data.baseY - lNode->data.ascent + 1)) > maxBaseY)
				{
					
					break;
				}

				lNode = lNode->next;
			}

			if(0 != maxLineWidth)
			{
				this->logicalWidth = (uint32)(maxLineWidth + this->leftIndent + this->rightIndent);
			}

		}
	}
}

F16Dot16
LLManager::getZoomFactor()
{
	return this->zoomFactor;
}
#endif 

uint16
LLManager::getFontArrayLength()
{
	return this->maxFontNum;
}


#ifdef ENABLE_GRACEFUL_HANDLING
#ifdef ENABLE_LLM_WIDGET_SUPPORT
LLMEnv *
LLManager::getEnvStatus()
{
	return &(this->llmEnv);
}
#endif 


int
LLManager::getLastError(int * removedFontID)
{
	int tempErrCode = this->errCode;

	if(removedFontID != NULL)
	{
		*removedFontID = this->removedFontID;
	}

	
	this->errCode = 0;
	this->removedFontID = -1;

	return tempErrCode;
}
#endif 


#ifdef ENABLE_NATIVE_OTF
void
LLManager::setNativeOTFFlag(int useNativeOTFs)
{
	this->useNativeOTF = (uint8) useNativeOTFs;
}


uint8
LLManager::getNativeOTFFlag()
{
	return this->useNativeOTF;
}
#endif 

#ifdef ENABLE_OTF_PREPROCESSING
void 
LLManager::setOTFCoverage(LLMCoverageRange * range, int fontID)
{
	if((fontID < maxFontNum) && (this->llmFontArray[fontID].font != NULL))
	{
		if(this->llmFontArray[fontID].covRangeSetFlag == 1)
		{
			freeCovRange(this->llmFontArray[fontID].covRange);
		}
		this->llmFontArray[fontID].covRange = range;
		this->llmFontArray[fontID].covRangeSetFlag = 0;
	}
}
#endif 





