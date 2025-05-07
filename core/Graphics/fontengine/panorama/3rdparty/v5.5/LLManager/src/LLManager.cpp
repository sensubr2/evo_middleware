/*
 * LLManager.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLManager.cpp,v 1.213.2.18 2011-08-18 01:24:42 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2008 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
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

#ifdef ENABLE_LP64_SUPPORT
#include<stdint.h>
#endif

#ifdef ENABLE_LLE


#define RENDER_GLYPH(rX, rY)											\
				if(this->callbacks[EventRender] == NULL)				\
				{														\
					PLACE_GLYPH_ON_BUFFER(rX , rY);						\
				}														\
				else													\
				{														\
					this->callbacks[EventRender]->origX = rX;			\
					this->callbacks[EventRender]->origY = rY;			\
					this->callbacks[EventRender]->flag = 0;				\
					this->callbacks[EventRender]->call();				\
																		\
				}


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

#define DOES_RUN_NEED_POSTPROCESS(__runNode) ((__runNode)->data.style & flagDoesNeedsPostProcess)
#define DEFAULT_BOLD_PCT 5
#ifdef ENABLE_COLORBORDERS
#define DEFAULT_BORDER_WIDTH 0
#endif 
#ifdef ENABLE_OUTLINEFILTER
#define DEFAULT_OUTLINE_WIDTH 0
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
#define DEFAULT_SHADOW_WIDTH 1
#endif 
#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_AVOID_RECTS
#define PROCESS_AVOID_RECTS																								\
				if(this->avHead != NULL)																				\
				{																										\
					glyphX = (uint16)(RealPoint(myPenX + 0x8000) + lineStartX);											\
					this->getApproxBaseY(node,lineNode,&approxBaseY, 1);												\
																														\
					if(sNode == NULL)																					\
					{																									\
						sNode = this->getStartRectNode(approxBaseY, node->data.ascent, node->data.height);				\
					}																						\
																														\
					if((!siblingFlag) && (sNode != NULL))																\
					{																									\
						checkFlag = 1;																					\
						siblingFlag = this->sortByRectsByX(sNode);														\
					}																						\
																														\
					if((checkFlag) && (wordExtShift == 0))																\
					{																									\
						glyphX = this->getNextPossibleX(glyphX,approxBaseY,node, sNode);								\
					}																									\
					else																								\
					{																									\
						glyphX = 0;																						\
					}																						\
				}

#define APPLY_AVOID_RECTS_1																								\
				if(sNode != NULL)																						\
				{																										\
					if((glyphX > 0) && (wordExtShift == 0))																\
					{																									\
						lineHasAvRect = 1;																				\
						if(this->avExtender != LLMWordExtender)															\
						{																								\
							(*extraWidth) = glyphX;																		\
							myPenX = myPenX + (F16Dot16)(glyphX << 16);													\
							node->data.x = (uint16)((myPenX) >> 16);													\
						}																								\
						else                                                                                            \
						{                                                                                               \
							GidListNode * gAvNode = NULL;																\
							uint16 extraPixels = 0;																		\
																														\
							if(lastWordNode != NULL)																	\
							{																							\
								gAvNode = lastWordNode->data.dNext;														\
								myPenX = ((lastWordNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(lastWordNode->data.aw);	\
																														\
								while(IsSpace(gAvNode) && (gAvNode != node) && ((uint16)(RealPoint(myPenX) + LLM_GNODE_GET_AW_DEVICE(gAvNode->data.aw)) < sNode->data.xCo))		\
								{																						\
									gAvNode = gAvNode->data.dNext;														\
								}																		\
																														\
								if((gAvNode != node) && (sNode->data.xCo > gAvNode->data.x))							\
								{																						\
									extraPixels = (uint16)(sNode->data.xCo - gAvNode->data.x);							\
								}																						\
								node = gAvNode;																			\
								myPenX = ((node->data.x) << 16) + LLM_GNODE_GET_AW_REAL(node->data.aw);					\
								wordExtShift = (uint16)(glyphX + extraPixels);													\
																														\
								if((*avRunNode) != llmRun)																\
								{																						\
									(*fromStart) = 0x02;																\
									(*extraWidth) = wordExtShift;														\
									(*avRunNode) = llmRun;																\
									(*avGidNode) = gAvNode;																\
									return;																				\
								}																						\
							}																							\
							else                                                                                        \
							{                                                                                           \
								llmRun = lineNode->data.dRunStart;														\
								gAvNode = llmRun->data.dgStart;															\
																														\
								if((gAvNode != node) && (sNode->data.xCo > gAvNode->data.x))							\
								{																						\
											\
									extraPixels = (uint16)(sNode->data.xCo - gAvNode->data.x);							\
								}																						\
								node = gAvNode;																			\
								wordExtShift = (uint16)(glyphX + extraPixels);													\
								myPenX = (F16Dot16)(((uint32)llmRun->data.x) << 16);									\
																														\
								(*fromStart) = 1;																		\
								(*extraWidth) = wordExtShift;															\
								return;																					\
							}

#define APPLY_AVOID_RECTS_2																								\
						}																				\
					}																									\
					else if(wordExtShift != 0)																			\
					{																									\
																	\
						node->data.x = (uint16)((myPenX) >> 16);														\
						wordExtShift = 0;																				\
					}																					\
				}																							\
																														\
				if((this->avHead != NULL) && (this->avExtender == LLMWordExtender))										\
				{																										\
					if( (!IsSpace(node)) && (node->data.dNext != NULL) && (IsSpace(node->data.dNext)) )					\
					{																									\
						lastWordNode = node;																			\
						(*avGidNode) = lastWordNode;																	\
						(*avRunNode) = llmRun;																			\
					}																									\
				}

#define REASSIGN_RECT_VAR							\
	this->penX = 0;									\
	this->xAdvanceWidth = 0;						\
	sNode = NULL;									\
	this->rectPtrArray[0] = NULL;					\
	lastWordNode = NULL;							\
	wordEndRun   = NULL;							\
	lineHasAvRect = 0;								\
	checkFlag = 0;									\
	siblingFlag = 0;								\
	deltaBaseY = 0;

#endif 
#endif 

#ifdef ENABLE_DELTA_LAYOUT
#define DELTA_TEXT_STRING_LENGTH 128
#define DELTA_UTF_STRING_LENGTH 256
#endif 

typedef enum
{
	InitialLayout = 0,
	DynamicLayout,
	DynamicJustificationLayout,
#ifdef ENABLE_DELTA_LAYOUT
	DeltaLayout
#endif 
} LayoutReorderTypeEnum;

static const LogicalLineRecord freshLineRecord = { 0 };
static const LayoutLine freshLine = { 0 };
static const GidListNode freshGidListNode = { 0 };
static const GidListNodeData freshGidListNodeData = { 0 };
static const LLMRun freshLLMRun =
{
	0,								
	0,								
	0,								
	0,								
	0,								
	0,								
	0,								
#ifdef ENABLE_LLM_EXTENSION
	0,								
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
	LLM_GET_COLOR(0, 0, 0),			
	LLM_GET_COLOR(0xFF, 0xFF, 0xFF),
#endif 

	NULL,							
	NULL,							
	NULL,							
	NULL,							
	NULL,							

#ifdef ENABLE_BIDIR
	NULL,							
	NULL,							
	NULL,							
	NULL,							
#endif 

#ifdef LLM_NEED_SCRIPT
	0,								
	(uint16)OTF_LANGSYS_DEFAULT,	
#endif 
	0,								
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	0,								
#endif 
	0,								
#ifdef ENABLE_ANCHOR_RUN
	0,								
#endif 
#ifdef ENABLE_LINES_STYLES
	0,								
#endif 
#ifdef ENABLE_LINE_COLOR
	{ 0, 0, 0 },					
#endif 

#ifdef ENABLE_COLORBORDERS
	LLM_GET_COLOR(0, 0, 0),
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	LLM_GET_COLOR(192, 192, 192),
#endif 
#endif 

	0,								
#ifdef ENABLE_BIDIR
	0,								
#endif 
#if (defined ENABLE_FLOATING_OBJECT) || (defined ENABLE_UNICODE_IMAGE_MAPPING)
	0xFFFF,								
	0,									
#endif 
#ifdef ENABLE_RUN_ANTIALIASED
	0,									
#endif 
};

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

#if !defined(ENABLE_UDB_SUPPORT) || defined(ENABLE_BIDIR)
uint8 getUniDataValue (uint16 unicode);
#endif 
	
#ifdef ENABLE_BIDIR
LLM_DECL_FORMATBIDIRLINE;
LLM_DECL_FORMATBIDIRPARA;
void getUniDataValues (UniListNode * pStart, UniListNode * pEnd);
void checkAndBreakRun (RunListNode ** runStart, RunListNode ** runEnd, RunListNode ** runHead, RunListNode ** runTail, LLMMemMan * rMemMan);
#ifdef ENABLE_BIDI_MIRRORING
uint16 LLM_getMirrorUnicode(UniListNode * uNode);
#endif 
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

static const LLMFontStyle lineStyleArray[3] =
{
	LLMFontUnderlined,
	LLMFontStrikethrough,
	LLMFontOverlined
};

static const LLMLineType lineTypeArray[3] =
{
	LLMUnderline,
	LLMStrikethru,
	LLMOverline	
};

static const LLMFontStyle flagDoesNeedsPostProcess = (LLMFontStyle)(LLMFontUnderlined | LLMFontStrikethrough | LLMFontOverlined);

#ifdef ENABLE_MULTIPLE_INSTANCE
LLManager::LLMFont LLManager::llmFontArray[LLM_MAX_NUM_FONTS];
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
	 this->gridfitMode = LLMNativeGridFit;
	 this->command = LLM_RENDER_COMMAND;
#ifdef ENABLE_GASP_SUPPORT
	 this->origCommand = this->command;
#endif 
	 this->fontSize = LLM_SET_FROM_INT_FONTSIZE(10);

#ifdef MULTIPLE_FONT_SUPPORT
	 
	 this->fontID = 0;
#endif 

	 
	 this->fontStyle = LLMFontPlain;
	 
	 this->skewFactor = 0;

	 
	 this->filterParam.fontStyle = (LLMFontStyle)this->fontStyle;

	 
	 this->penX = this->penY = 0;

#ifdef ENABLE_CACHE
	 
	 this->cacheFilter = 0;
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
		 CLIENT_ASSERT( errCode == 0 );
#endif 
		 
		 
		 CLIENT_MEMSET(this->llmFontArray, 0, sizeof(llmFontArray));
	 }

	 this->commonMemObject = tsi_NewMemhandler( &errCode );
	 CLIENT_ASSERT( errCode == 0 );

	 
	 this->clistMemObject = tsi_NewMemhandler( &errCode);
	 CLIENT_ASSERT( errCode == 0);

	 this->gHead = NULL;
	 this->gTail = NULL;
	 this->uHead = NULL;
	 this->uTail = NULL;

	 
	 this->gidListMemMan  = createMemMan(clistMemObject, sizeof(GidListNode), 64);
	 this->uniListMemMan  = createMemMan(clistMemObject, sizeof(UniListNode), 64);
	 this->lineListMemMan = createMemMan(clistMemObject, sizeof(LineListNode), 16);
	 this->recListMemMan  = createMemMan(clistMemObject, sizeof(LineRecListNode), 8);
	 this->runListMemMan = createMemMan(clistMemObject, sizeof(RunListNode), 16);
	 this->reposMemMan = createMemMan(clistMemObject, sizeof(ReposData), 16);

	 this->placeHolder.gListMan = this->gidListMemMan;
	 this->placeHolder.uListMan = this->uniListMemMan;

	 this->placeHolder.gHead = &this->gHead;
	 this->placeHolder.gTail = &this->gTail;

	 this->placeHolder.uHead = &this->uHead;
	 this->placeHolder.uTail = &this->uTail;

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

	 
	 this->fontInfoString = NULL;

#ifdef ENABLE_OTF
	 
	 fontInst.otf = NULL;

	 
	 fontInst.isOTF = 0;
#endif 

	 
	 CLIENT_MEMSET(this->callbacks, 0, sizeof(this->callbacks));

	 
	 this->extenderVal.extender = (uint8)LLMNoExtender;
	 
	 this->extenderVal.unicode = 0;

	 
	 this->lineAlignment = LLMLeftAligned;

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
	CLIENT_ASSERT( errCode == 0);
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

	 
	 this->leftIndent  = 0;
	 this->rightIndent = 0;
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

	 
	 setFilterParamValues();

	 
	 this->filterParam.filterTag = 0;
#if defined(ENABLE_BOLD_OUTLINEFILTER) || defined(ENABLE_ALGORITHMIC_STYLE)
	 this->algStyle.StyleFunc = NULL;
	 this->algStyle.StyleMetricsFunc = NULL;
#endif 

	 
	 this->enableSbits = 1;

#ifdef ENABLE_GASP_SUPPORT
	 this->enableGasp = 0;
#endif 

	 
	 this->inputFormat = LLMInputFormatUnicode;

	 
	 this->textWrapping = 1;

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

	this->terminationArray = NULL;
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
	
	this->mParam = NULL;
	
#ifdef ENABLE_LLM_WIDGET_SUPPORT
	this->widgetHead = NULL;
	this->widgetTail = NULL;
	this->widgetMem  = tsi_NewMemhandler( &errCode );
	this->widgetMemMan  = createMemMan(widgetMem, sizeof(LLMWidgetStruct), 8);
#endif 

#ifdef ENABLE_AVOID_RECTS
	this->avHead = NULL;
	this->avTail = NULL;
	this->avExtender = LLMNoExtender;
	this->avoidRectCount = 8;
	this->yMinAvRect = 0xFFFF;
	this->yMinHeightRect = 0;
	this->avoidRectMemMan  = createMemMan(clistMemObject, sizeof(LLMAvoidRect), 16);
	this->rectPtrArray = (LLMAvoidRectHandle *)tsi_AllocMem(clistMemObject, (sizeof(LLMAvoidRectHandle) * this->avoidRectCount));
	this->rectPtrArray[0] = NULL;
#endif 

	this->numLineCount = 0;
	this->numUnicodeCount = 0;
	this->numGlyphCount = 0;
	this->lastPenX = 0;
	this->lastPenY = 0;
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
#endif 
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
		for(i = 0; i < LLM_MAX_NUM_FONTS; i ++)
		{
			freeFont(&llmFontArray[i]);

			if(llmFontArray[i].mem != NULL)
			{
#ifdef ENABLE_KERNING
				if(llmFontArray[i].isKernUsed == 0x01)
				{
					tsi_DeAllocMem(llmFontArray[i].mem, this->kernPair);
					this->kernPair = NULL;
				}
#endif 
				tsi_DeleteMemhandler(llmFontArray[i].mem);
			}
		}

#ifdef ENABLE_CACHE
		
		FF_CM_Delete(this->cache, &this->errCode);
#endif 
	}

#ifdef ENABLE_LCD_SUPPORT
	
	FF_DeleteColorTable(this->commonMemObject, this->colorTable);
#endif 

	
	if(this->fontInfoString != NULL)
	{
		tsi_DeAllocMem(this->commonMemObject, this->fontInfoString);
	}

	
	DeleteCallbacks();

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
	deleteMemMan(this->avoidRectMemMan);
#endif 

	
	deleteMemMan(this->gidListMemMan);
	deleteMemMan(this->uniListMemMan);
	deleteMemMan(this->lineListMemMan);
	deleteMemMan(this->recListMemMan);
	deleteMemMan(this->runListMemMan);
	deleteMemMan(this->reposMemMan);
	tsi_DeleteMemhandler(this->clistMemObject);

#ifdef ENABLE_LLM_WIDGET_SUPPORT
	
	deleteMemMan(this->widgetMemMan);
	tsi_DeleteMemhandler(this->widgetMem);
#endif 


#ifdef ENABLE_LLM_EXTENSION
	tsi_DeleteMemhandler(this->extMemObject);
#endif 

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

#ifdef ENABLE_CACHE
inline void
LLManager :: makeCacheKey()
{
	
	
	
	
	this->cacheKey = (uint32)(
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
#ifndef LLM_COLOR_FORMAT_MONO
							  ((uint32)(this->aliasMode << 30) & 0xC0000000)  |
#endif 
#endif 
							  ((uint32)(this->fontStyle << 22) & 0x3FC00000)  |
							  (((uint32)LLM_GET_INT_FONTSIZE(this->fontSize)  << 11) & 0x003FF800)  |
							  (((uint32)this->curFontID      ) & 0x000007FF) );
}
#endif 

void
LLManager::freeFont(LLMFont * llmFont)
{
	CLIENT_ASSERT(llmFont != NULL);
	
	if((errCode = LLM_ENV_SETJMP) == 0)
	{
#ifdef ENABLE_LLM_EXTENSION
		register int  k;
#endif 
		
#if defined(ENABLE_FONT_FILE_SUPPORT) || defined(ENABLE_T1)
		if(llmFont->fontBuffer != NULL)
		{
			tsi_DeAllocMem(llmFont->mem, llmFont->fontBuffer);
			llmFont->fontBuffer = NULL;
		}
#endif 
		
#ifdef ENABLE_FONT_FILE_SUPPORT
#ifdef ENABLE_ALTERNATE_FONT_STREAM
		if(llmFont->altFontBuffer != NULL)
		{
			tsi_DeAllocMem(llmFont->mem, llmFont->altFontBuffer);
			llmFont->altFontBuffer = NULL;
		}
#endif 
#endif 
		
			
		if(llmFont->scaler != NULL)
		{
			
			T2K_PurgeMemory( llmFont->scaler, 1, &this->errCode );
			LLM_FF_ERRCODE_ASSERT;
			
			DeleteT2K(llmFont->scaler, &this->errCode);
			LLM_FF_ERRCODE_ASSERT;
			llmFont->scaler = NULL;
		}
		
#ifdef ENABLE_OTF
		if(llmFont->isOTF == 1)
		{
			DeleteOTFTables( llmFont->otf );
			DeleteOtfClass( llmFont->otf, llmFont->mem );
			llmFont->otf = NULL;
			llmFont->isOTF = 0;
		}
#endif 
		
		if(llmFont->font != NULL)
		{
			
			Delete_sfntClass( llmFont->font, &this->errCode );
			LLM_FF_ERRCODE_ASSERT;
			llmFont->font = NULL;
		}
		
		if(llmFont->in != NULL)
		{
			if(llmFont->in->mem == llmFont->mem)
			{
				
				Delete_InputStream(llmFont->in, &this->errCode);
				LLM_FF_ERRCODE_ASSERT;
			}
			llmFont->in = NULL;
		}
		
#ifdef ENABLE_ALTERNATE_FONT_STREAM
		if(llmFont->altIn != NULL)
		{
			if(llmFont->altIn->mem == llmFont->mem)
			{
				
				Delete_InputStream(llmFont->altIn, &this->errCode);
				LLM_FF_ERRCODE_ASSERT;
			}
			llmFont->altIn = NULL;
		}
#endif 
		
#ifdef ENABLE_LLM_EXTENSION
		
		for(k = 0; k < LLM_MAX_FONT_FOR_FAMILY; k++)
		{
			if(llmFont->similarFontIds[k] == FONTID_FROM_LLMFONT(llmFont))
			{
				break;
			} 
		} 
		
		if(k < LLM_MAX_FONT_FOR_FAMILY)
		{
			int register style = k;
			int register cntOfFont = 0;
			
			
			for(k = 0; k < LLM_MAX_FONT_FOR_FAMILY; k++)
			{
				if(llmFont->similarFontIds[k] != (uint16)-1)
				{
					this->llmFontArray[llmFont->similarFontIds[k]].similarFontIds[style] = (uint16)-1;
					cntOfFont++;
				} 
			} 
			
			if((cntOfFont == 1) && (llmFont->fontFamilyName != NULL))
			{
				
				
				
				tsi_DeAllocMem(this->extMemObject, llmFont->fontFamilyName);
				llmFont->fontFamilyName = NULL;
			} 
		} 
#endif 
	}
	else
	{
		llmFont->in = NULL;
		llmFont->font = NULL;
		llmFont->mem = NULL;
		llmFont->scaler = NULL;
		
#if defined(ENABLE_FONT_FILE_SUPPORT) || defined(ENABLE_T1)
		llmFont->fontBuffer = NULL;
#endif 
		
#ifdef ENABLE_OTF
		llmFont->otf = NULL;
#endif 
		
#ifdef ENABLE_ALTERNATE_FONT_STREAM
		llmFont->altFontBuffer = NULL;
		llmFont->altIn = NULL;
#endif 
		
#ifdef ENABLE_LLM_EXTENSION
		llmFont->fontFamilyName = NULL;
#endif 

#ifdef ENABLE_OTF_PREPROCESSING
		llmFont->covRange = NULL;
#endif 		
		
	}
	
}


void
LLManager::removeFont(int fontID)
{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	int i;
#endif 
	int j;
	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);

	if(this->llmFontArray[fontID].font != NULL)
	{
		if((this->llmFontArray[fontID].font->numberOfLogicalFonts > 1) && (this->llmFontArray[fontID].in != NULL))
		{
			for(j = 0 ;j < LLM_MAX_NUM_FONTS ;j++)
			{
				if((this->llmFontArray[j].font != NULL) &&
				   (this->llmFontArray[j].in == NULL) &&
				   ((this->llmFontArray[j].font->in == this->llmFontArray[fontID].in)
#ifdef ENABLE_MAC_RFORK
					|| ((this->llmFontArray[j].font->rfork != NULL) && (this->llmFontArray[j].font->rfork->origIn == this->llmFontArray[fontID].in))
#endif 
                   )
				   && (j != fontID))
				{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
					for(i = 0; i < LLM_MAX_OTF_SCRIPT_ID; i++)
					{
						if(scriptToFontMap[i] == j)
						{
							scriptToFontMap[i] = 0xFF;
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
				scriptToFontMap[i] = 0xFF;
				break;
			}
		}
#endif 

		
		LLM_FLUSH_CACHE;
		
		
		freeFont(&this->llmFontArray[fontID]);

		
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
		if((this->defaultFontID != 0xFFFF) && (this->defaultFontID != fontID))
		{
			this->selectFont(this->defaultFontID);
		}
		else
#endif 
		{
			for(j = 0; j < LLM_MAX_NUM_FONTS; j++)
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

}


#ifdef ENABLE_SCRIPT_TO_FONT_MAP

void
LLManager::setDefaultScriptFont(int fontID)
{
	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	CLIENT_ASSERT(this->llmFontArray[fontID].font != NULL);
	this->defaultFontID = (uint8)fontID;
}

int
LLManager::getDefaultScriptFont()
{
	return this->defaultFontID;
}

void
LLManager::mapFontToScript(int fontID, LLMScriptName script)
{
	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	CLIENT_ASSERT(this->llmFontArray[fontID].font != NULL);
	CLIENT_ASSERT(script < LLM_MAX_OTF_SCRIPT_ID);

	this->scriptToFontMap[script] = (uint8)fontID;

}

void
LLManager::clearMapFontToScript(int fontID)
{
	int script;

	
	for(script = 0; script < LLM_MAX_OTF_SCRIPT_ID; script ++)
	{
		if(this->scriptToFontMap[script] == (uint8)fontID)
		{
			this->scriptToFontMap[script] = 0xFF;
		}
	}

}

int
LLManager::getFontMapped(LLMScriptName script)
{
	CLIENT_ASSERT(script < LLM_MAX_OTF_SCRIPT_ID);

	return (int8)this->scriptToFontMap[script];
}

#endif 


#ifdef ENABLE_FONT_FILE_SUPPORT

uint8 *
LLManager::loadFileData(const char * fileName, uint32 * dataLength, tsiMemObject * mem)
{
	uint8 * data =  NULL;
	uint32 length = 0;
	uint32 count;
	
	FILE *filePtr;

	filePtr = fopen((const char *)fileName, "rb");

	CLIENT_ASSERT(mem != NULL);
	CLIENT_ASSERT(fileName != NULL);

	if (filePtr != NULL)
	{
		
		fseek( filePtr, 0L, SEEK_END );
		
		length = (uint32)ftell( filePtr );
		
		errCode = fseek( filePtr, 0L, SEEK_SET );
		
		data = (uint8*)tsi_AllocMem(mem, sizeof( uint8 ) * length);
		CLIENT_ASSERT( data != NULL );
		
		count = fread( data, sizeof( uint8 ), length, filePtr );
		CLIENT_ASSERT(count == length);
		
		fclose(filePtr);
	}

	*dataLength = length;
	return data;

}

void
LLManager::setFont(const char * fileName, int fontID)
{
	uint32 count;
	LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}
	
	
	freeFont(llmFont);

     
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
	    CLIENT_ASSERT( errCode == 0 );
	}

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		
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
	}
	else
	{
		this->removeFont(fontID);
	}

}

#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager::setFont(const char * fileName, const char * altFileName, int fontID)
{
	uint32 count;
	uint32 altCount;
	LLMFont * llmFont;
	
	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}
	
	
	freeFont(llmFont);
	
	
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
	    CLIENT_ASSERT( errCode == 0 );
	}
	
	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		
		llmFont->fontBuffer = loadFileData(fileName, &count, llmFont->mem);
		
		
		LLM_CHECK_AND_LOAD_MAC_T1(llmFont, fileName, count);
		
		
		if((altFileName != NULL) && (llmFont->fontBuffer != NULL) && (count > 0))
		{
			llmFont->altFontBuffer = loadFileData(altFileName, &altCount, llmFont->mem);
			setFont(llmFont->fontBuffer, count, llmFont->altFontBuffer, altCount, llmFont);
		}
	}
	else
	{
		this->removeFont(fontID);
	}	
	
}
#endif 

#endif 

void
LLManager::setFont(int parentID, int fontID, int subFontIndex)
{

	LLMFont * llmFont;
	T2K_AlgStyleDescriptor *stylePtr = NULL;

    CLIENT_ASSERT(parentID < LLM_MAX_NUM_FONTS);
    CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);

	llmFont = &this->llmFontArray[parentID];
	CLIENT_ASSERT(subFontIndex < llmFont->font->numberOfLogicalFonts);

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}
	
	
	freeFont(&this->llmFontArray[fontID]);

	
	if(this->llmFontArray[fontID].mem == NULL)
	{
		this->llmFontArray[fontID].mem = tsi_NewMemhandler( &errCode );
		CLIENT_ASSERT( errCode == 0 );
	}

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		
		llmFontArray[fontID].font   = FF_New_sfntClass(llmFontArray[fontID].mem,llmFont->fontType, subFontIndex, llmFont->in, NULL, stylePtr, &errCode );
		LLM_FF_ERRCODE_ASSERT;
		
		llmFontArray[fontID].scaler = NewT2K( llmFontArray[fontID].font->mem, llmFontArray[fontID].font, &errCode );
		LLM_FF_ERRCODE_ASSERT;

		
		LLM_SET_FILTER_MANUALLY(llmFont->scaler);
		
		
		LLM_SET_FRAC_SIZE_PROP(llmFont->scaler, this->fracSizeMode);
		
		Set_PlatformID(llmFontArray[fontID].scaler, this->platformID);
		Set_PlatformSpecificID(llmFontArray[fontID].scaler, this->platformSpecificID);
	}
	else
	{
		this->removeFont(fontID);
	}		
	
#ifdef ENABLE_LLM_EXTENSION
	if(setEmbeddedFontFamilyAndStyle(&(this->llmFontArray[fontID])) == 0)
	{
		
		freeFont(&(this->llmFontArray[fontID]));
	}
#endif 

}

void
LLManager :: setFont(const uint8 * byteArray, uint32 length, int fontID)
{
	LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}
	
	
	freeFont(llmFont);

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
#ifndef ENABLE_ALTERNATE_FONT_STREAM
		setFont(byteArray, length, llmFont);
#else
		setFont(byteArray, length, NULL, 0, llmFont);
#endif 
	}
	else
	{
		this->removeFont(fontID);
	}	
	
}

#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager :: setFont(const uint8 * byteArray, uint32 length, const uint8* altByteArray, uint32 altLength, int fontID)
{
	LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}
	
	
	freeFont(llmFont);

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		setFont(byteArray, length, altByteArray, altLength, llmFont);
	}
	else
	{
		this->removeFont(fontID);
	}	
}
#endif 

#ifndef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager :: setFont(const uint8 * byteArray, uint32 length, LLMFont * llmFont)
#else
void
LLManager :: setFont(const uint8 * byteArray, uint32 length, const uint8 * altByteArray, uint32 altLength, LLMFont * llmFont)
#endif 
{
    
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
	    CLIENT_ASSERT( errCode == 0 );
	}

	
	llmFont->in = New_InputStream3( llmFont->mem, (uint8 *)byteArray, length, &errCode );
	LLM_FF_ERRCODE_ASSERT;

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	if((altByteArray != NULL) && (altLength > 0))
	{
		llmFont->altIn = New_InputStream3( llmFont->mem, (uint8 *)altByteArray, altLength, &errCode );
	}
	else
	{
		llmFont->altIn = NULL;
	}
#endif 

	setFont(llmFont);

} 

void
LLManager::setFont(InputStream * in, int fontID)
{
	LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

    
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
	    CLIENT_ASSERT( errCode == 0 );
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}

	
	freeFont(llmFont);

	llmFont->in = in;

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	llmFont->altIn = NULL;
#endif 

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		setFont(llmFont);
	}
	else
	{
		this->removeFont(fontID);
	}
}

#ifdef ENABLE_ALTERNATE_FONT_STREAM
void
LLManager::setFont(InputStream * in, InputStream * altIn, int fontID)
{
	LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

    
	if(llmFont->mem == NULL)
	{
	    llmFont->mem = tsi_NewMemhandler( &errCode );
	    CLIENT_ASSERT( errCode == 0 );
	}

	if(this->llmFontArray[fontID].font != NULL)
	{
		
		LLM_FLUSH_CACHE;
	}

	
	freeFont(llmFont);

	llmFont->in = in;
	llmFont->altIn = altIn;

	if((errCode = LLM_ENV_SETJMP) == 0)
	{
		setFont(llmFont);
	}
	else
	{
		this->removeFont(fontID);
	}
}
#endif 


void
LLManager::setFont(LLMFont * llmFont)
{
	
	llmFont->fontType = FF_FontTypeFromStream(llmFont->in, &errCode);

	if((llmFont->fontType != FONT_TYPE_UNKNOWN) && (errCode == 0))
	{

#ifdef ENABLE_T1
		uint32 length = SizeInStream(llmFont->in);
		int sByte = ReadUnsignedByteMacro(llmFont->in);

		Rewind_InputStream(llmFont->in);

		
		CLIENT_ASSERT(length > 2 );

		
		if((FONT_TYPE_1 == llmFont->fontType) && (sByte == 0x80) )
		{
			
#ifdef ENABLE_FONT_FILE_SUPPORT
			if(llmFont->fontBuffer == NULL)
			{
#endif 
				
				llmFont->fontBuffer = (uint8*)tsi_AllocMem(llmFont->mem, sizeof(uint8)*length);
				
				ReadSegment(llmFont->in, llmFont->fontBuffer, length);
				
				
				llmFont->fontBuffer = ExtractPureT1FromPCType1( (uint8 *)llmFont->fontBuffer, &length, &errCode );
				LLM_FF_ERRCODE_ASSERT;
				
				
				if(llmFont->in->mem == llmFont->mem)
				{
					
					Delete_InputStream(llmFont->in, &errCode);
					LLM_FF_ERRCODE_ASSERT;
				}

				
				llmFont->in = New_InputStream3( llmFont->mem, (uint8 *)llmFont->fontBuffer, length, &errCode );
				LLM_FF_ERRCODE_ASSERT;
#ifdef ENABLE_FONT_FILE_SUPPORT
			}
			else
			{
				
				llmFont->fontBuffer = ExtractPureT1FromPCType1( (uint8 *)llmFont->fontBuffer, &length, &errCode );
				LLM_FF_ERRCODE_ASSERT;
			}
#endif 

		}
#endif 

	
#ifndef ENABLE_ALTERNATE_FONT_STREAM
		llmFont->font = New_sfntClass( llmFont->mem, llmFont->fontType, llmFont->in, NULL, &errCode );
#else
		llmFont->font = FF_New_sfntClass( llmFont->mem, llmFont->fontType, 0, llmFont->in, llmFont->altIn, NULL, &errCode );
#endif 
		LLM_FF_ERRCODE_ASSERT;

	if(llmFont->font == NULL)
	{
		CLIENT_ASSERT( errCode != 0 );
		errCode = 0;
		goto BADFONT;
	}
		
	CLIENT_ASSERT( errCode == 0 );

#ifdef ENABLE_OTF
	
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS) || defined(ENABLE_OTF_GDEF)

	
	
	if((llmFont->fontType == FONT_TYPE_OTF) || (llmFont->fontType == FONT_TYPE_TT_OR_T2K))
	{

		
#ifdef ENABLE_OTF_GSUB
		if(GetTableDirEntry_sfntClass( llmFont->font, tag_GSUB ) != NULL)
		{
			llmFont->isOTF = 1;
		}
#endif 

#ifdef ENABLE_OTF_GPOS
		if((llmFont->isOTF != 1) && (GetTableDirEntry_sfntClass( llmFont->font, tag_GPOS ) != NULL))
		{
			llmFont->isOTF = 1;
		}
#endif 

#ifdef ENABLE_OTF_GDEF
		if((llmFont->isOTF != 1) && (GetTableDirEntry_sfntClass( llmFont->font, tag_GDEF ) != NULL))
		{
			llmFont->isOTF = 1;
		}
#endif 

		
		if(llmFont->isOTF == 1)
		{
			llmFont->otf = CreateOtfClass(llmFont->mem, llmFont->in);

			if((errCode = LLM_ENV_SETJMP) == 0)
			{
				LoadOTFTables(llmFont->otf, llmFont->font, &this->placeHolder);
			}
			else
			{
				if(llmFont->isOTF == 1)
				{
					DeleteOTFTables( llmFont->otf );
					tsi_EmergencyShutDown(llmFont->otf->mem);
					tsi_DeAllocMem(llmFont->mem, llmFont->otf);
					llmFont->otf = NULL;
					llmFont->isOTF = 0;
					errCode = 0;
				}
			}
		}

	} 
#endif 
#endif 

	
	if (errCode == 0)
	{

		
		llmFont->scaler = NewT2K( llmFont->mem, llmFont->font, &errCode );
		CLIENT_ASSERT( errCode == 0 );
		
		
		LLM_SET_FILTER_MANUALLY(llmFont->scaler);
		
		
		LLM_SET_FRAC_SIZE_PROP(llmFont->scaler, this->fracSizeMode);
		
#ifdef ENABLE_SBIT
		
		if(T2K_FontSbitsExists(llmFont->scaler))
		{
			T2K_SetEBBitDepth(llmFont->scaler, this->reqSbitsDepth);
		}
#endif 

		
	 	Set_PlatformID(llmFont->scaler, this->platformID);
	 	Set_PlatformSpecificID(llmFont->scaler, this->platformSpecificID);

#ifdef ENABLE_CACHE
		
		makeCacheKey();
#endif 
		
#ifdef ENABLE_OTF
		
		setFontInfo(&this->placeHolder, llmFont->otf, llmFont->scaler);
#endif 

#ifdef ENABLE_LLM_EXTENSION
		if(setEmbeddedFontFamilyAndStyle(llmFont) == 0)
		{
			
			freeFont(llmFont);
		} 
#endif 

	}
	}
	else
	{
		
	BADFONT:
		
		if(errCode == 0)
		{
			if(llmFont->in->mem == llmFont->mem)
			{
				
				Delete_InputStream(llmFont->in, &this->errCode);
				CLIENT_ASSERT(this->errCode == 0);
			}
			llmFont->in = NULL;
		}
		else
		{
			
			llmFont->mem = NULL;
#if defined(ENABLE_FONT_FILE_SUPPORT) || defined(ENABLE_T1)
			llmFont->fontBuffer = NULL;
#endif 
		}

		llmFont->in = NULL;

	}

}

void
LLManager::selectFont (int fontID)
{
	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);

#ifdef ENABLE_KERNING
	if(this->kernPair != NULL)
	{
		tsi_DeAllocMem(this->fontInst.mem, this->kernPair);
		this->kernPair = NULL;
	}
#endif 

	this->fontInst = this->llmFontArray[fontID];
	CLIENT_ASSERT(fontInst.font != NULL);

	if(this->curFontID != fontID)
	{
		this->curFontID = (uint8)fontID;
		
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
	
}


int
LLManager :: isValidFont(int fontID)
{
    if((fontID >= LLM_MAX_NUM_FONTS) || (this->llmFontArray[fontID].font == NULL))
	{
		return 0;
	}
	else
	{
		return 1;
	}

}

#ifdef ENABLE_OTF_PREPROCESSING
void 
LLManager::setOTFCoverage(const LLMCoverageRange * range, int fontID)
{
	if((fontID < LLM_MAX_NUM_FONTS) && (this->llmFontArray[fontID].font != NULL))
	{
		this->llmFontArray[fontID].covRange = range;
	}
}
#endif 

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

#ifdef ENABLE_LLM_EXTENSION



int
LLManager::setEmbeddedFontFamilyAndStyle(LLMFont *llmFont)
{
	uint16 *fullFontName = NULL;
	uint16 *namePtr;
	uint16 style = 0;
	uint16 langID = 1033;
	register int i;
	register int k;

	if((this->platformID == 1) && (this->platformSpecificID == 0))
	{
		langID = 0;
	} 

	fullFontName = (uint16*)this->getFontInfo(langID, LLMFullFontName, (uint16)FONTID_FROM_LLMFONT(llmFont));

	
	if(fullFontName != NULL)
	{
		namePtr = fullFontName;

		while( *namePtr != 0 )
		{
			k = 0;

			while ( *namePtr == ' ' )
			{
				namePtr++;
			} 

			while ( (namePtr[k] != ' ') && (namePtr[k] != 0) )
			{
				k++;
			} 

			if( (k == 4) &&
				((namePtr[0] == (uint16)'b') || (namePtr[0] == (uint16)'B')) &&
				((namePtr[1] == (uint16)'o') || (namePtr[1] == (uint16)'O')) &&
				((namePtr[2] == (uint16)'l') || (namePtr[2] == (uint16)'L')) &&
				((namePtr[3] == (uint16)'d') || (namePtr[3] == (uint16)'D')))
			{
				style |= (uint16)LLMFontBold;
			} 

			if( (k == 6) &&
				((namePtr[0] == (uint16)'i') || (namePtr[0] == (uint16)'I')) &&
				((namePtr[1] == (uint16)'t') || (namePtr[1] == (uint16)'T')) &&
				((namePtr[2] == (uint16)'a') || (namePtr[2] == (uint16)'A')) &&
				((namePtr[3] == (uint16)'l') || (namePtr[3] == (uint16)'L')) &&
				((namePtr[4] == (uint16)'i') || (namePtr[4] == (uint16)'I')) &&
				((namePtr[5] == (uint16)'c') || (namePtr[5] == (uint16)'C')))
			{
				style |= (uint16)LLMFontItalic;
			} 

			namePtr += k;
		} 

	} 

	
	fullFontName = (uint16*)this->getFontInfo(langID, LLMFontFamilyName, (uint16)FONTID_FROM_LLMFONT(llmFont));

#ifdef ENABLE_T1
	if((FONT_TYPE_1 == llmFont->fontType) && ((fullFontName == NULL) || (fullFontName[0] == 0)))
	{
		fullFontName = (uint16*)this->getFontInfo(langID, LLMUniqueFontIdentifier, (uint16)FONTID_FROM_LLMFONT(llmFont));
	} 
#endif 

	
	
	

	if(fullFontName != NULL)
	{
		i = 0;
		while(i < LLM_MAX_NUM_FONTS)
		{
			k = 0;

			if(this->isValidFont(i) && (this->llmFontArray[i].fontFamilyName != NULL))
			{
				while((fullFontName[k] == this->llmFontArray[i].fontFamilyName[k]) &&
					(fullFontName[k] != 0) && (this->llmFontArray[i].fontFamilyName[k] != 0))
				{
					k++;
				} 

				if((fullFontName[k] == 0) && (this->llmFontArray[i].fontFamilyName[k] == 0))
				{
					
					
					if(this->llmFontArray[i].similarFontIds[style] != (uint16)-1)
					{
						
						
						return 0;
					}
					else
					{
						
						break;
					} 
				} 

			} 
			i ++;

		} 
	}
	else
	{
		i = LLM_MAX_NUM_FONTS;
	} 


	if(i < LLM_MAX_NUM_FONTS)
	{
		
		llmFont->fontFamilyName = this->llmFontArray[i].fontFamilyName;

		
		
		for(k = 0; k < LLM_MAX_FONT_FOR_FAMILY; k++)
		{
			llmFont->similarFontIds[k] = this->llmFontArray[i].similarFontIds[k];
		} 

		
		for(k = 0; k < LLM_MAX_FONT_FOR_FAMILY; k++)
		{
			if(llmFont->similarFontIds[k] != (uint16)-1)
			{
				this->llmFontArray[llmFont->similarFontIds[k]].similarFontIds[style] = (uint16)FONTID_FROM_LLMFONT(llmFont);
			} 
		} 
	}
	else
	{
		
		for(k = 0; k < LLM_MAX_FONT_FOR_FAMILY; k++)
		{
			llmFont->similarFontIds[k] = (uint16)-1;
		} 

		
		if(fullFontName != NULL)
		{
			k = 0;

			while(fullFontName[k] != 0)
			{
				k++;
			} 

			llmFont->fontFamilyName = (uint16*)tsi_AllocMem(this->extMemObject, (k + 1)*sizeof(uint16));

			k = 0;
			while(fullFontName[k] != 0)
			{
				llmFont->fontFamilyName[k] = fullFontName[k];
				k++;
			} 

			llmFont->fontFamilyName[k] = 0;
		}
		else
		{
			llmFont->fontFamilyName = NULL;
		} 
	} 

	
	llmFont->similarFontIds[style] = (uint16)FONTID_FROM_LLMFONT(llmFont);

	return 1;

} 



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
		register uint16 style;
		register uint16 styleBits;
		register uint32 trueStyle = fontStyle;
		register int i;
		register int j;
		register LLMFont* llmFont = &(this->llmFontArray[curFontId]);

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
				CLIENT_ASSERT(style != (uint16)-1);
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

				CLIENT_ASSERT(i < LLM_MAX_FONT_FOR_FAMILY);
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
		*fontFamily = this->llmFontArray[id].fontFamilyName;

		for(i = 0; i < LLM_MAX_FONT_FOR_FAMILY; i ++)
		{
			if(this->llmFontArray[id].similarFontIds[i] == id)
			{
				*fontStyle = (LLMFontStyle)i;
				break;
			} 
		} 

		CLIENT_ASSERT(i < LLM_MAX_FONT_FOR_FAMILY);
		errCode = 1;
	}

	return errCode;
} 

#endif 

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
		return;
	}

	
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

			this->filterParam.tvfilterParams.dX = this->shadowWidth;
			this->filterParam.tvfilterParams.dY = this->shadowWidth;

			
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

			this->filterParam.tvfilterParams.dX = this->shadowWidth;
			this->filterParam.tvfilterParams.dY = this->shadowWidth;

			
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

}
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
		return;
	}
#endif 

    
	if( style == NULL) 
	{
		return;
	}

	
	if(flag)
	{
		this->algStyle = *(style);
	}
	else
	{
		this->algStyle.StyleFunc = NULL;
		this->algStyle.StyleMetricsFunc = NULL;
	}
	
	FF_SetAlgorithmicStyle(fontInst.font,&(this->algStyle),&errCode);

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

void
LLManager :: setSize()
{
	
#ifndef ENABLE_EMBEDDED_FONT
	if(this->fontInst.font == NULL)
	{
		return;
	}
#endif 

#ifdef ENABLE_CACHE
	
	makeCacheKey();
#endif 
	
	
	setTransformation();

#ifdef ENABLE_GASP_SUPPORT
	gaspifyCommands();
#endif 

	
	getLineHeight();

	
	updateExtender();

	
	setFilterParamValues();

}


#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

int
LLManager :: markFeature (int isGSUB, LLMScriptName script, LLMLangName lang, LLMFeatureName feature, int markFlag)
{
	CLIENT_ASSERT(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	CLIENT_ASSERT(markFlag <= 1);

	if(fontInst.otf != NULL)
	{
		int index;
		register gsubposClass * gsubpos;

		setGsubposScriptLang(fontInst.otf, script, lang, (uint16)isGSUB);

		gsubpos = fontInst.otf->gsubpos[isGSUB];

		for(index = gsubpos->activeLang->featureCount - 1; index >= 0; index --)
		{
			if( gsubpos->activeLang->featureRecords[index]->featureTag->id == feature)
			{
				gsubpos->activeLang->featureRecords[index]->isApplied = (uint8)markFlag;
				break;
			}
		}

	}

	return 1;

}


int
LLManager :: clearAllFeature (int isGSUB, LLMScriptName script, LLMLangName lang)
{
	CLIENT_ASSERT(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);

	if(fontInst.otf != NULL)
	{
		int index;
		register gsubposClass * gsubpos;

		setGsubposScriptLang(fontInst.otf, script, lang, (uint16)isGSUB);

		gsubpos = fontInst.otf->gsubpos[isGSUB];

		for(index = gsubpos->activeLang->featureCount - 1; index >= 0; index --)
		{
			gsubpos->activeLang->featureRecords[index]->isApplied = 0;
		}

	}

	return 1;

}


void
LLManager :: setScriptAndLang(int isGSUB, LLMScriptName script, LLMLangName lang)
{
	if(fontInst.otf != NULL)
	{
		CLIENT_ASSERT(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
		setGsubposScriptLang(fontInst.otf, script, lang, (uint16)isGSUB);

#ifdef ENABLE_OTF_JSTF
		
		setJstfScriptLang(fontInst.otf, script, lang);
#endif 
	}

}


#ifdef ENABLE_MANUAL_OTF

ScriptIter *
LLManager :: getScriptIter(int isGSUB) const
{
	ScriptIter * scriptIter = NULL;

	CLIENT_ASSERT(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);

	if((fontInst.otf != NULL) && (fontInst.otf->gsubpos[isGSUB] != NULL))
	{
		scriptIter = (ScriptIter*)tsi_AllocMem(this->commonMemObject, sizeof(ScriptIter));
		scriptIter->ScriptIterCtor(fontInst.otf->gsubpos[isGSUB], this->commonMemObject);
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


uint16
LLManager :: convertCharArrToGlyphIDArr(RunListNode * runNode)
{
	register LLMRun * run = &runNode->data;
	register UniListNode * uNode = run->uStart;

#ifdef LLM_DEBUG_PRINT
	printf("The UniArray:  ");
#endif 

	
	selectFont(run->fontID);

	for (; (uNode->data.unicode != 0x00) && (uNode != run->uEnd->next); )
	{
#ifdef LLM_DEBUG_PRINT
		printf("%d ", string[strIndex]);
#endif 

#ifndef ENABLE_TAB_PROCESSING
		
		if(uNode->data.unicode == UNICODE_TAB)
		{
			uNode->data.unicode = UNICODE_SPACE;
		}
#endif 

#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
		if((uNode->data.unicode >= UNICODE_ZWNJ) && (uNode->data.unicode <= UNICODE_NNBSP)) 
		{
			if((uNode->data.unicode <= UNICODE_RLM) || (uNode->data.unicode >= UNICODE_LRE))
			{
				
				uNode->data.gLink->data.gid = UNICODE_FORMATTING_CHAR;
				uNode->data.gLink->data.width = 0;
				uNode->data.gLink->data.height = 0;
				uNode->data.gLink->data.ascent = 0;
				uNode->data.gLink->data.aw = 0;
				goto GOTO_NEXT;
			}
		}
#endif 
		
#ifdef ENABLE_BIDI_MIRRORING
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
		if(LLMNoBidi != this->bidirControl)
#endif 
		{
			uNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, LLM_getMirrorUnicode(uNode));
		}
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
		else
		{
			uNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, uNode->data.unicode);
		}
#endif 
#else
		uNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, uNode->data.unicode);
#endif 
		
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
	GOTO_NEXT:
#endif 
		
		uNode = uNode->next;
	}

	run->gStart = run->uStart->data.gLink;
	run->gEnd = run->uEnd->data.gLink;

#ifdef ENABLE_BIDIR
	run->dgStart = run->gStart;
	run->dgEnd   = run->gEnd;
#endif 

	return 1;

}



int
LLManager :: layoutStringInternally(uint32 X, uint32 Y
#ifdef ENABLE_DELTA_LAYOUT
									,uint8 deltaLayoutCall
#endif 							
									)
{
	register int i;
	register RunListNode * lRun;
	
	RunListNode * rRunStart = NULL;

#ifdef LLM_NEED_SCRIPT
	uint16 lastType;
#endif 

#ifdef ENABLE_BIDIR
	uint8 lastLevel;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
	uint16 lastFontID = 0xffff;
#endif 

#ifdef ENABLE_COMPLEX_SHAPING
	uint8 shapingApplied = 0;
#endif 

#ifdef ENABLE_LLM_EXTENSION
	int selectedFontId;
	uint32 newFontSyle;
#endif 

	LineRecListNode * lRecord = NULL;
	GidListNode * gNode;
	UniListNode * uNode;
	UniListNode * lastNode = NULL;
	
	LineListNode *lNode;
	uint16 paraUniIndex = 0; 


#ifdef ENABLE_LLM_TERMINATION_STYLE
	uint16 lineCount = 0;
	uint8 terminationFlag = 0x00;
#endif 
	
	this->isLastParaDone = 0;

#ifdef ENABLE_DELTA_LAYOUT
	if(!isDeltaLayout)
#endif 
	{
		this->startX = (uint16)(this->leftIndent + X);
		this->startY = (uint16)Y;
	} 

#ifdef ENABLE_NEW_RUN_CALLBACK
	this->uniCallback.index = 0;
#endif 

#ifdef ENABLE_DELTA_LAYOUT
	RunListNode * runLastDone = NULL;
	UniListNode * uLastDone = NULL;
#endif 

	if(gHead != NULL)
	{
		
		uNode = (UniListNode *)LLMADDNODEL(&uHead, &uTail, this->uniListMemMan);

		uNode->data.unicode = 0;

		
		uNode->data.gLink = NULL;
		gNode = addGidListNode(&gHead, &gTail, this->gidListMemMan);
		gNode->data.uLink = uNode;
		uNode->data.gLink = gNode;
		SET_SYLLABLE_START_END(uNode);

		i = 0;

		
		uNode = uHead;

#ifdef ENABLE_DELTA_LAYOUT
		
		if(!isDeltaLayout)
		{
#endif 
			for(lastNode = uNode; lastNode->data.unicode != 0; lastNode = lastNode->next, i++)
			{
				lRecord = (LineRecListNode *)LLMADDNODEL(&this->rHead, &this->rTail, this->recListMemMan);

				
				lRecord->data = freshLineRecord;

				
				UPDATE_RECORD_PROPS(lRecord);

				if(lRecord != rHead)
				{
					lastNode = lRecord->prev->data.pBreak->next;
					lRecord->data.index = (uint16)(lRecord->prev->data.index + 1);
				}
				else
				{
					lastNode = uHead;
					lRecord->data.index = 0;
				}

				
				lRecord->data.uStart = lastNode;
				lRecord->data.uniStart = (uint16)i;

				paraUniIndex = 0;

				for(; lastNode->data.unicode != 0; lastNode = lastNode->next, i++, paraUniIndex ++)
				{
					lastNode->data.index = paraUniIndex;

					if(LLM_IS_PARAGRAPH_SEPARATOR(lastNode->data.unicode))
					{
					
					
						lRecord->data.uEnd = lastNode;

						
						if((lastNode->data.unicode == UNICODE_LINE_BREAK_CR) && (lastNode->next->data.unicode == UNICODE_LINE_BREAK_LF))
						{
							
							lastNode = lastNode->next;
							i++;
							paraUniIndex ++;
							lastNode->data.index = paraUniIndex;
						}

						
						lRecord->data.pBreak = lastNode;
						break;
					}
				}

				
				if(lastNode->data.unicode == 0)
				{
					lastNode->data.index = paraUniIndex;
					break;
				}
			}

#ifdef ENABLE_DELTA_LAYOUT
		} 
#endif 
	
		for(uNode = uHead; uNode->data.unicode != 0; uNode = uNode->next, i++)
		{
#ifdef ENABLE_DELTA_LAYOUT
			
			if(isDeltaLayout)
			{
				if(deltaLayoutCall == 0)
				{
					lRecord = (LineRecListNode *)LLMADDNODEL(&this->rHead, &this->rTail, this->recListMemMan);
					
					lRecord->data = freshLineRecord;

					
					UPDATE_RECORD_PROPS(lRecord);
	
					if(lRecord != rHead)
					{
						uNode = lRecord->prev->data.pBreak->next;
						lRecord->data.index = (uint16)(lRecord->prev->data.index + 1);
						i = lRecord->prev->data.uniStart + lRecord->prev->data.pBreak->data.index + 1;
						paraUniIndex = 0;
					}
					else
					{
						uNode = uHead;
						lRecord->data.index = 0;
					}

					
					lRecord->data.uStart = uNode;
					lRecord->data.uniStart = (uint16)i;
				} 

				if(deltaLayoutCall == 1)
				{
					lRecord = this->rTail;
					runLastDone = lRecord->data.lEnd->data.runEnd;
					uLastDone = runLastDone->data.uEnd;
					uNode = uLastDone->next;
					paraUniIndex = uLastDone->data.index + 1;
				} 

				for(; uNode->data.unicode != 0; uNode = uNode->next, paraUniIndex ++)
				{
					uNode->data.index = paraUniIndex;

					if(LLM_IS_PARAGRAPH_SEPARATOR(uNode->data.unicode))
					{
						
						
						lRecord->data.uEnd = uNode;

						
						if((uNode->data.unicode == UNICODE_LINE_BREAK_CR) && (uNode->next->data.unicode == UNICODE_LINE_BREAK_LF))
						{
							
							uNode = uNode->next;
							paraUniIndex ++;
							uNode->data.index = paraUniIndex;
						}

						
						lRecord->data.pBreak = uNode;
						break;
					}
				}

				
				if(uNode->data.unicode == 0)
				{
					lRecord->data.uEnd = uNode;
				}
				lastNode = uNode;
			} 
#endif 
		
			
			if(lRecord->data.uEnd == NULL)
			{
				lRecord->data.uEnd = lastNode;
			}

#ifdef ENABLE_DELTA_LAYOUT
			if(isDeltaLayout && (lastNode->data.unicode == 0))
			{
				lRecord->data.pBreak = lastNode;
			}
			else
#endif 
			if((uNode == uHead) && (lastNode->data.unicode == 0))
			{
				lRecord->data.pBreak = lastNode;
			} 

			if(lastNode->data.unicode == 0)
			{
				CLIENT_ASSERT(lastNode->prev != NULL);
				lastNode->data.index = (uint16)(lastNode->prev->data.index + 1);
			}


			if( (uNode == uHead)
#ifdef ENABLE_DELTA_LAYOUT				
				&& (!isDeltaLayout)
#endif 
				)
			{
				lRecord = rHead;
			} 

#ifdef ENABLE_DELTA_LAYOUT
			if(!deltaLayoutCall)
			{
#endif 
				
				
				lRecord->data.lStart = (LineListNode *)LLMADDNODEL(&this->lHead, &this->lTail, this->lineListMemMan);
				lRecord->data.lEnd = lRecord->data.lStart;
				this->numLineCount = (uint16)(this->numLineCount + 1);

				
				lRecord->data.lStart->data.index = 0;

				
				if(lRecord != this->rHead)
				{
					lRecord->data.lineStart = (uint16)(lRecord->prev->data.lineStart + lRecord->prev->data.lEnd->data.index + 1);
				}
#ifdef ENABLE_DELTA_LAYOUT
			} 
#endif 
			if(lRecord->data.uEnd != lRecord->data.uStart)
			{
#ifdef ENABLE_DELTA_LAYOUT
				if(deltaLayoutCall)
				{
					lastNode = uLastDone->next;
					rRunStart = runLastDone;										
				}
				else
#endif 
				{
					lastNode = lRecord->data.uStart;
					rRunStart = NULL;
				} 
#ifdef ENABLE_BIDIR
				
				getUniDataValues(lastNode, lRecord->data.uEnd->prev);

				
				
				
				lRecord->data.embedLevel = LLM_FORMATBIDIRPARA( lRecord->data.uStart->data.gLink,
					                              
					                              lRecord->data.uEnd->prev->data.gLink, this->bidirControl);
#endif 

#ifdef LLM_NEED_SCRIPT
				lastType = LLM_SCR_NONE;
				lastType = getComplexScriptType(lastNode->data.unicode, lastType);
#endif 

#ifdef ENABLE_BIDIR
				
				lastLevel = lastNode->data.gLink->data.bLevel;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
				lastFontID = this->searchFontByRange(lastNode->data.unicode);
#endif 

				do
				{
					lRun = (RunListNode *)LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);
					
					lRun->data = freshLLMRun;

					if(lRun == NULL)
					{
						
						return 0;
					}

					if(rRunStart == NULL)
					{
						
						rRunStart = lRun;
					}


					getNextRun(lRecord,
							   lRun,
							   rRunStart
#ifdef ENABLE_BIDIR
							  ,&lastLevel
#endif 
#ifdef LLM_NEED_SCRIPT
    						  ,&lastType
#endif 
#ifdef ENABLE_LLM_UNICODE_RANGE
							  ,&lastFontID
#endif 
							);

					lastNode = (UniListNode *)lRun->data.uEnd;

#ifdef ENABLE_NEW_RUN_CALLBACK
					if(LLM_GET_NEED_CALLBACK(lRun))
					{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
						
						this->flagSenseFontSelect = 0;
#endif 

						CLIENT_ASSERT(this->uniCallback.method != NULL);
						this->uniCallback.method(this, lRecord->data.uniStart + lRun->data.uStart->data.index, uniCallback.handle);

#ifdef ENABLE_LLM_UNICODE_RANGE
						
#if defined(ENABLE_SCRIPT_TO_FONT_MAP) && defined(ENABLE_NEW_RUN_CALLBACK)
						if(lastFontID != 0xFFFF)
						{
							this->flagSenseFontSelect = 0;
						} 
#endif 
#endif 

#if defined(ENABLE_SCRIPT_TO_FONT_MAP) && defined(ENABLE_NEW_RUN_CALLBACK)
						
						if(this->flagSenseFontSelect)
#endif 
						{
							lRun->data.fontID = this->curFontID;
						}

#ifdef ENABLE_PARAGRAPH_UPDATE_CALLBACK
						UPDATE_RECORD_PROPS(lRecord);
#endif 

					}
#else
					lRun->data.fontID = this->curFontID;
#endif 

					lRun->data.size = this->fontSize;
					lRun->data.style = (uint16)this->fontStyle;
#ifdef ENABLE_LLM_EXTENSION
					if(this->getValidFontAndStyle(lRun->data.style, lRun->data.fontID, &selectedFontId, &newFontSyle) == 1)
					{
						lRun->data.oriStyle = lRun->data.style;
						lRun->data.fontID = (uint16)selectedFontId;
						lRun->data.style = (uint16)newFontSyle;
					} 
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
					lRun->data.fColor = this->foreColor;
					lRun->data.bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
					lRun->data.interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
					lRun->data.lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
					lRun->data.lineColorArray[0] = this->lineColorArray[0];
					lRun->data.lineColorArray[1] = this->lineColorArray[1];
					lRun->data.lineColorArray[2] = this->lineColorArray[2];		
#endif 

#ifdef ENABLE_COLORBORDERS
					lRun->data.borderColor = LLM_GET_COLOR(this->outR, this->outG, this->outB);
#endif 

#ifdef ENABLE_COLORBORDERS
					lRun->data.shadowColor = LLM_GET_COLOR(this->shadowR, this->shadowG, this->shadowB);
#endif 
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
#ifndef LLM_COLOR_FORMAT_MONO
					lRun->data.aliasingMode = this->aliasMode;
#endif 
#endif 

					
					convertCharArrToGlyphIDArr(lRun);

					
					lRun->data.ascent = this->maxAscent;
					lRun->data.height = (uint16)(this->maxDescent + this->maxAscent);

					
					createPlaceHolder(&this->placeHolder, lRun->data.uStart, lRun->data.uEnd, &lRun->data.gStart, &lRun->data.gEnd);
					this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;

#ifdef ENABLE_COMPLEX_SHAPING
					if((fontInst.isOTF == 1) || ((lRun->data.script == LLM_SCR_HEBREW) || (lRun->data.script == LLM_SCR_THAI)))
					{
						
						shapingApplied = applyShaping(&lRun->data);
					}
#endif 

#ifdef ENABLE_OTF
				   
					if(fontInst.isOTF == 1)
					{
#ifdef ENABLE_COMPLEX_SHAPING
						applyOTF(lRun->data.script, lRun->data.lang, shapingApplied);
#else
						applyOTF();
#endif 
					}
#endif 

#ifdef ENABLE_MATRA_ADJUST
					if(shapingApplied && (this->placeHolder.numAdjs != 0))
					{
						
						applyMpreAdjusts(&this->placeHolder);
					}
#endif 

					this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
				}while (lastNode->next != lRecord->data.uEnd);

#ifdef ENABLE_DELTA_LAYOUT
				if(checkSyllableEnd && lRecord->data.uEnd->data.unicode == 0)
				{
					GidListNode *mygNode = lRun->data.gEnd;
					GidListNode *tempgNode = mygNode;
					uint8 count = 0;
					UniListNode *myUnode = NULL;
					if(mygNode == lRun->data.gStart)
					{
						
						goto REMOVE_RUN;
					}
					else
					{
						
						mygNode = mygNode->prev;
						LLM_DELETE_GID_NODE( tempgNode, tempgNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
						while(mygNode != lRun->data.gStart && !GET_SYLLABLE_END(mygNode->data.uLink))
						{
							tempgNode = mygNode->prev;
							LLM_DELETE_GID_NODE( mygNode, mygNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
							mygNode = tempgNode;
						} 
						

						if(mygNode == lRun->data.gStart && !GET_SYLLABLE_END(mygNode->data.uLink))
						{
REMOVE_RUN:								
							
							RunListNode *tempRun = lRun;
							tempgNode = mygNode->prev;
							LLM_DELETE_GID_NODE( mygNode, mygNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
							
							myUnode = tempgNode->data.uLink;
							count = (this->*this->adjustUlistArray[this->inputFormat])(myUnode->next);
							myUnode->next->data.index = myUnode->data.index + 1;
							lRun = lRun->prev;
							tempRun = (RunListNode *) LLMDELETENODEL(tempRun, &this->runHead, &this->runTail, NULL, NULL, this->runListMemMan);
						}
						else
						{
							
							myUnode = mygNode->data.uLink;
							count = (this->*this->adjustUlistArray[this->inputFormat])(myUnode->next);
							myUnode->next->data.index = myUnode->data.index + 1;
							lRun->data.uEnd = myUnode;
							lRun->data.gEnd = mygNode;
#ifdef ENABLE_BIDIR
							lRun->data.dgEnd   = mygNode;
#endif 
						} 
					} 
					checkSyllableEnd = 0;
				} 
#endif 

				
#ifdef ENABLE_DELTA_LAYOUT
				if(!deltaLayoutCall)
				{
#endif 
					
					createLayoutLines(rRunStart, lRun, lRecord->data.lStart, lRecord);

					if(textWrapping == 0)
					{
						lRecord->data.lEnd = lRecord->data.lStart;
					}

#ifdef ENABLE_BIDIR
					formatLineForBidi(lRecord, lRecord->data.lStart, lRecord->data.lEnd);
#endif 
					UPDATE_RECORD_BASEY(lRecord)
#ifdef ENABLE_DELTA_LAYOUT
				}
				else
				{
					
					return 1;
				} 
#endif 
			}
			else
			{
				
				lNode = lRecord->data.lStart;

				lNode->data = freshLine;

				
				lRun = (RunListNode *)LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);

				lNode->data.runStart = lNode->data.runEnd = lRun;

#ifdef ENABLE_BIDIR
				lNode->data.dRunStart = lRun;
				lNode->data.dRunEnd = lRun;
#endif 

				lRun->data = freshLLMRun;
				lRun->data.line = lNode;

#ifdef ENABLE_NEW_RUN_CALLBACK
				if((uniCallback.index < uniCallback.length) && ((((uint32)lRecord->data.uniStart) == this->uniCallback.array[uniCallback.index])))
				{
					this->uniCallback.index ++;
					CLIENT_ASSERT(this->uniCallback.method != NULL);
					this->uniCallback.method(this, lRecord->data.uniStart, uniCallback.handle);
				}
#endif 

				lRun->data.uStart = lRun->data.uEnd = lRecord->data.uStart;

				lRun->data.x = GET_REC_FIRSTINDENT(lRecord);
				lRun->data.width = 0;
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
				lRun->data.fontID = this->defaultFontID;
#else
				lRun->data.fontID = this->curFontID;
#endif 
				lRun->data.size = this->fontSize;
				lRun->data.style = (uint16)(this->fontStyle);
				lRun->data.ascent = this->maxAscent;
				lRun->data.height = (uint16)(this->maxDescent + this->maxAscent);

#ifndef LLM_NO_COLOR_LCD_FILTERS
				lRun->data.fColor = this->foreColor;
				lRun->data.bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
				lRun->data.interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
				lRun->data.lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
				lRun->data.lineColorArray[0] = this->lineColorArray[0];
				lRun->data.lineColorArray[1] = this->lineColorArray[1];
				lRun->data.lineColorArray[2] = this->lineColorArray[2];		
#endif 				
#endif 

				
				lRecord->data.lEnd = lRecord->data.lStart;

				UPDATE_LLM_LINE(lNode, lRun);
				alignLineLayout(lNode, lRecord, 0);

				LLM_CALCULATE_LINE_BASEY(lNode, lRecord);

#ifdef ENABLE_LLM_TERMINATION_STYLE
				
				lineCount = 0;
				if(lRecord != this->rHead)
				{
					lineCount = (uint16)(lRecord->prev->data.lineStart + lRecord->prev->data.lEnd->data.index + 1);
				}

				
				if( (lRun->data.uStart != this->uTail->prev) && (( (this->llmTerminationHeight != 0) && (this->llmTerminationCount == 0) && (this->terminationRecordFlag == 0x00) &&
						(( (lNode->data.baseY + (lNode->data.height - lNode->data.ascent) ) >= this->llmTerminationHeight)))
						|| ((this->llmTerminationCount != 0) && (this->llmTerminationCount == (uint16)(lineCount + lNode->data.index + 1)))
					))
				{
					LineRecListNode *tmpRecNode = lRecord;
					LineListNode * tmpLine = lNode;
					
					
					if((this->llmTerminationCount == 0) && (lRecord != this->rHead))
					{
						terminationFlag = 0x01;
						tmpRecNode = lRecord->prev;
						tmpLine = tmpRecNode->data.lStart;

						this->llmTerminationCount = (uint16)(lRecord->data.lineStart + lNode->data.index);
					}

					this->applyTerminationStyle(tmpRecNode, tmpLine, terminationFlag);
#ifdef ENABLE_BIDIR
					if(terminationFlag == 0x00)
					{
						formatLineForBidi(tmpRecNode, tmpLine, tmpRecNode->data.lEnd);
					}
#endif 

					
					if(this->mParam)
					{
						
						reUpdateMParams();
					}

					goto APPLY_TERMINATION;
				}
#endif 

				
				if(this->mParam)
				{
					
					reUpdateMParams();

					
					deleteNodes(0);
				}

#ifdef ENABLE_DELTA_LAYOUT
				
				if(deltaLayoutCall)
				{
					return 1;
				} 
#endif 
			}

#ifdef ENABLE_DELTA_LAYOUT
			
			if(isDeltaLayout && !isStringEnd)
			{
				(this->*this->layoutMethodArray[this->inputFormat])(0, 0, pRemainingString, DELTA_TEXT_STRING_LENGTH, &this->uHead, &this->uTail, &this->gHead, &this->gTail, 1);
				uNode = (UniListNode *)LLMADDNODEL(&uHead, &uTail, this->uniListMemMan);
				uNode->data.unicode = 0;
				uNode->data.gLink = NULL;
				gNode = addGidListNode(&gHead, &gTail, this->gidListMemMan);
				gNode->data.uLink = uNode;
				uNode->data.gLink = gNode;
				SET_SYLLABLE_START_END(uNode);
				
			} 
			else if(isStringEnd)
			{
				
				break;
			} 
#endif 
			if(lRecord->data.pBreak->prev != NULL)
			{
				uNode = lRecord->data.pBreak->prev;
			}
			else
			{
				uNode = lRecord->data.pBreak;
			} 

#ifdef ENABLE_DELTA_LAYOUT
			if(!isDeltaLayout)
			{
				
				lRecord = lRecord->next;
			} 
#else
			lRecord = lRecord->next;
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
			if(this->terminationRecordFlag != 0)
			{
				goto APPLY_TERMINATION;
			}
#endif 
			if(lRecord == rTail->next)
			{
				
				break;
			} 

	} 

	
	CLIENT_ASSERT(this->lTail != NULL);

#ifdef ENABLE_LLM_TERMINATION_STYLE
APPLY_TERMINATION:
#endif 

	
	this->updateRect.left = 0;
	this->updateRect.top = 0;
	this->updateRect.right = (uint16)(this->bufferWidth - 1);
	this->updateRect.bottom = (uint16)(this->bufferHeight - 1);

#ifdef ENABLE_LLM_TERMINATION_STYLE
	if(this->llmTerminationCount > 0)
	{
		this->deleteNodes();
	}
#endif 
	}
	else
	{
		createEmptyState();
	}

	return 1;

}

#ifdef ENABLE_DELTA_LAYOUT	
void LLManager::setDeltaLayout(uint8 flag)
{
	this->isDeltaLayout = flag;
} 

uint8 LLManager::getDeltaLayout()
{
	return(this->isDeltaLayout);
} 

uint8 LLManager::adjustUlistUnicode(UniListNode *uList)
{
	register UniListNode *myUnode = uList;
	register UniListNode *tempUnode = NULL;
	uint8 count = 0;

	while(myUnode->data.unicode != 0)
	{
		tempUnode = myUnode->next;
		count = count + 1;
		LLMDELETENODEL(myUnode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
		
		myUnode = tempUnode;
	} 
	
	pRemainingString = (uint8 *)((uint16*) pRemainingString - count);
	return(count);
} 

uint8 LLManager::adjustUlistASCII(UniListNode *uList)
{
	register UniListNode *myUnode = uList;
	register UniListNode *tempUnode = NULL;
	uint8 count = 0;

	while(myUnode->data.unicode != 0)
	{
		tempUnode = myUnode->next;
		count = count + 1;
		LLMDELETENODEL(myUnode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
		
		myUnode = tempUnode;
	} 
	pRemainingString = pRemainingString - count;
	return(count);
} 

uint8 LLManager::adjustUlistUTF8(UniListNode *uList)
{
	register UniListNode *myUnode = uList;
	register UniListNode *tempUnode = NULL;
	uint8 count = 0;

	while(myUnode->data.unicode != 0)
	{
		tempUnode = myUnode->next;
		if(myUnode->data.unicode < 0x0080)
		{
			count = count + 1;
		}
		else if(myUnode->data.unicode < 0x0800)
		{
			count = count + 2;
		}
		else
		{
			count = count + 3;
		} 
		LLMDELETENODEL(myUnode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
		
		myUnode = tempUnode;
	} 
	pRemainingString = pRemainingString - count;
	return(count);
} 

uint8 LLManager::adjustUlistUTF16(UniListNode *uList)
{
	register UniListNode *myUnode = uList;

	uint8 count = 0;

	while(myUnode->data.unicode != 0)
	{
		
	} 
	pRemainingString = pRemainingString - count;
	
	return(count);
} 

#endif 

void
LLManager::	createEmptyState(uint8 flag)
{
	
	if(flag)
	{
		CLIENT_ASSERT(this->uHead == NULL);
		CLIENT_ASSERT(this->uTail == NULL);
		CLIENT_ASSERT(this->gHead == NULL);
		CLIENT_ASSERT(this->gTail == NULL);
		CLIENT_ASSERT(this->runHead == NULL);
		CLIENT_ASSERT(this->runTail == NULL);
		CLIENT_ASSERT(this->rHead == NULL);
		CLIENT_ASSERT(this->rTail == NULL);
		CLIENT_ASSERT(this->lHead == NULL);
		CLIENT_ASSERT(this->lTail == NULL);
		
		LLMADDNODEL(&uHead, &uTail, this->uniListMemMan);
		addGidListNode(&gHead, &gTail, this->gidListMemMan);
	
		LLMADDNODEL(&this->rHead, &this->rTail, this->recListMemMan);
	
		LLMADDNODEL(&this->lHead, &this->lTail, this->lineListMemMan);
	
		LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);
		this->lastPenX = 0;
		this->lastPenY = 0;
	}

	this->rHead->data = freshLineRecord;
	this->lHead->data = freshLine;
	this->runHead->data = freshLLMRun;

	
	UPDATE_RECORD_PROPS(rHead);

	uHead->data.unicode = 0;
	gHead->data.gid = 0;
	SET_SYLLABLE_START_END(uHead);
	uHead->data.index = 0;

	uHead->data.gLink = this->gHead;
	gHead->data.uLink = this->uHead;

	lHead->data.runStart = this->runHead;
	lHead->data.runEnd = this->runHead;
#ifdef ENABLE_BIDIR
	lHead->data.dRunStart = lHead->data.dRunEnd = lHead->data.runStart;
#endif 

	runHead->data.uStart = this->uHead;
	runHead->data.uEnd = this->uTail;
	runHead->data.gStart = NULL;
	runHead->data.gEnd = NULL;

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	runHead->data.fontID = this->defaultFontID;
#else
	runHead->data.fontID = this->curFontID;
#endif 
	runHead->data.size = this->fontSize;
	runHead->data.style = (uint16)(this->fontStyle);
	runHead->data.ascent = this->maxAscent;
	runHead->data.height = (uint16)(this->maxDescent + this->maxAscent);
	runHead->data.line = this->lHead;

#ifndef LLM_NO_COLOR_LCD_FILTERS
	runHead->data.fColor = this->foreColor;
	runHead->data.bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	runHead->data.interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
	runHead->data.lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
	runHead->data.lineColorArray[0] = this->lineColorArray[0];
	runHead->data.lineColorArray[1] = this->lineColorArray[1];
	runHead->data.lineColorArray[2] = this->lineColorArray[2];		
#endif 	
#endif 

	UPDATE_LLM_LINE(this->lHead, this->runHead);

	rHead->data.index = 0;
	rHead->data.lineStart = 0;
	rHead->data.lStart = this->rHead->data.lEnd = this->lHead;
	rHead->data.uEnd = rHead->data.uStart = rHead->data.pBreak = this->uHead;
	rHead->data.x = this->startX;

	lHead->data.baseY = (uint32)(this->startY + lHead->data.ascent - 1);
	lHead->data.x = this->startX;

	
	if(this->lineAlignment == LLMLeftAligned)
	{
		lHead->data.x = (uint16)( this->startX);
	}
	else if(this->lineAlignment == LLMRightAligned)
	{
		lHead->data.x = (uint16)(this->logicalWidth - this->rightIndent);
	}
	else if(this->lineAlignment == LLMCenterAligned)
	{
		lHead->data.x = (uint16)( this->startX + ((this->logicalWidth - (this->leftIndent + this->rightIndent)) >> 1));
	}

	lHead->data.rec = this->rHead;
	rHead->data.y = this->startY;

}

#ifdef ENABLE_BIDIR
void
LLManager :: reformatLtoRrun(register RunListNode * llmRun
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		, uint8 * fromStart, uint16 * extraWidth, RunListNode ** avRunNode, GidListNode ** avGidNode
#endif 
		)
{
	register GidListNode * node;
	register F16Dot16 myPenX = (F16Dot16)(((uint32)llmRun->data.x) << 16);
	register int isLtoR = LLMisScriptRtoL((LLMScriptName)llmRun->data.script);
	const GidListNode * gEnd = llmRun->data.dgEnd;

	F16Dot16 xValue = 0;
	F16Dot16 maxX = 0;
	F16Dot16 minX = 0;

	ReposData * rData;
	int16 deltaShift = 0;
	int16 xDisp = 0;

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	uint16 glyphX = 0;
	uint8 checkFlag = 0;
	uint8 siblingFlag = 0;
	uint32 approxBaseY = 0;
	uint16 wordExtShift = 0;
	LLMAvoidRect * sNode = NULL;
	GidListNode * lastWordNode = NULL;
	uint8 lineHasAvRect = 0;
	LineListNode * lineNode = llmRun->data.line;
	uint16 lineStartX = lineNode->data.x;

	if(GET_REC_ALIGNMENT(lineNode->data.rec) == LLMLeftAligned)
	{
		lineStartX = 0;
	}

	if((*fromStart) == 2)
	{
		node = (*avGidNode);
	}
	else
	{
		node = llmRun->data.dgStart;
	}
	
	wordExtShift = (*extraWidth);
	(*fromStart) = 0;
	(*extraWidth) = 0;
	lastWordNode = (*avGidNode);

	this->rectPtrArray[0] = NULL;
#else
	node = llmRun->data.dgStart;
#endif 

	
	if(isLtoR)
	{
		GidListNode * tmpNode;
#ifdef ENABLE_MARKCLASS_CHECK
		int needToCheckMarkClass = 0;
		
		if(this->checkMarkClass)
		{
			
			if(this->curFontID != llmRun->data.fontID)
			{
				selectFont(llmRun->data.fontID);
			}

			if((this->fontInst.otf != NULL) && (this->fontInst.otf->gdef != NULL))
			{
				needToCheckMarkClass = 1;
			}
		}
#endif 

#ifdef ENABLE_HEBREW_POSITIONING
		if(llmRun->data.script != LLM_SCR_HEBREW)
#endif 
		{
			for(; node != gEnd->data.dNext; node = node->data.dNext)
			{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
REINIT_NODE_X_R2L:
#endif 

#ifdef ENABLE_FRACTIONAL_SIZE
				if(this->fracSizeMode)
				{
					node->data.x = (uint16)RealPoint(myPenX);
					node->data.fracX = LLM_GET_FRAC_PART(myPenX);
				}
				else
#endif 
				{					
					node->data.x = (uint16)((myPenX + 0x8000) >> 16);
				}
	
#ifdef ENABLE_MARKCLASS_CHECK
				
				if(needToCheckMarkClass)
				{
					if((node->data.aw != 0) && (getClassType(this->fontInst.otf, node->data.gid) == MarkClass))
					{
						node->data.aw = 0;
						
						node->data.fLeft = 0;
					}
				}
#endif 
				
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				PROCESS_AVOID_RECTS;				
				APPLY_AVOID_RECTS_1;
				myPenX = myPenX + (wordExtShift << 16);
				(*fromStart) = 0xFF;
				goto REINIT_NODE_X_R2L;
				APPLY_AVOID_RECTS_2;
#endif 

#ifdef ENABLE_OTF
				
				if((this->fontInst.isOTF) && (node->data.rData != NULL))
				{
					rData = node->data.rData;
					xDisp = 0;
					
					if(rData->type == 1)
					{
						GidListNode * tmpNode = node;
						F16Dot16 deltaDiff = 0;
						while((tmpNode != NULL) && (tmpNode->data.gid != rData->glyphID))
						{
							tmpNode = tmpNode->data.dPrev;
						}
						if(tmpNode)
						{
							deltaDiff = (myPenX - tmpNode->data.x);
						}
						deltaShift = (int16)(RealPoint(0x8000 - deltaDiff + rData->xPos - rData->xAdvance));

						
						node->data.fLeft = (int16)(node->data.fLeft + deltaShift);
						
						xDisp = (uint16)(xDisp + deltaShift);
					}
					else
					{
						
						xDisp = (uint16)(xDisp + (int16)RealPoint(0x8000 + rData->xPos));
						
						node->data.fLeft = (int16)(node->data.fLeft + xDisp);
					}
				}
				else
#endif 
				{
					if((node->data.aw == 0) && (node->data.fLeft < 0) && (node != gEnd))
					{
						tmpNode = node->data.dNext;

						
						if(tmpNode->data.aw != 0)
						{
							node->data.fLeft = (int16)(LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw) + node->data.fLeft);
						}
						else
						{
							
							while(tmpNode != gEnd)
							{
								if(tmpNode->data.aw != 0)
								{
									node->data.fLeft = (int16)(LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw) + node->data.fLeft);
									break;
								}

								tmpNode = tmpNode->data.dNext;
							}
						}
					}
				}

				xValue = (F16Dot16)(myPenX + (((int)node->data.width + (int)node->data.fLeft) << 16));
				if(maxX < xValue)
				{
					maxX = xValue;
				}

				xValue = (F16Dot16)(myPenX + (node->data.fLeft << 16));
				if(minX > xValue)
				{
					minX = xValue;
				}
				myPenX = (F16Dot16)(myPenX + LLM_GNODE_GET_AW_REAL(node->data.aw));
			}
		}
#ifdef ENABLE_HEBREW_POSITIONING
		else
		{
			
			for(; node != gEnd->data.dNext; node = node->data.dNext)
			{
#ifdef ENABLE_FRACTIONAL_SIZE
				if(this->fracSizeMode)
				{
					node->data.x = (uint16)RealPoint(myPenX);
					node->data.fracX = LLM_GET_FRAC_PART(myPenX);
				}
				else
#endif 
				{
					node->data.x = (uint16)((myPenX + 0x8000) >> 16);
				}

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				PROCESS_AVOID_RECTS;
				APPLY_AVOID_RECTS_1;
				myPenX = myPenX + (wordExtShift << 16);
				(*fromStart) = 0xFF;
				goto REINIT_NODE_X_R2L;
				APPLY_AVOID_RECTS_2;
#endif 

				if((node->data.relData != LpBase) && (node != gEnd))
				{
					tmpNode = node->data.dNext;

					
					if(node->data.relData == LpBase)
					{
						node->data.fLeft = (int16)(LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw) + node->data.fLeft);
					}
					else
					{
						
						while(tmpNode != gEnd)
						{
							if(node->data.relData == LpBase)
							{
								node->data.fLeft = (int16)(LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw) + node->data.fLeft);
								break;
							}

							tmpNode = tmpNode->data.dNext;
						}
					}

					node->data.fLeft = (int16)(LLM_GNODE_GET_AW_DEVICE(node->data.dNext->data.aw) + node->data.fLeft);
				}

				xValue = (F16Dot16)(myPenX + (((int)node->data.width + (int)node->data.fLeft) << 16));
				if(maxX < xValue)
				{
					maxX = xValue;
				}

				xValue = (F16Dot16)(myPenX + (node->data.fLeft << 16));
				if(minX > xValue)
				{
					minX = xValue;
				}
				myPenX = (F16Dot16)(myPenX + LLM_GNODE_GET_AW_REAL(node->data.aw));
			}
		}
#endif 
	}
	else
	{
		
		for(; node != gEnd->data.dNext; node = node->data.dNext)	
		{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
REINIT_NODE_X_L2R:
#endif 
#ifdef ENABLE_FRACTIONAL_SIZE
			if(this->fracSizeMode)
			{
				node->data.x = (uint16)RealPoint(myPenX);
				node->data.fracX = LLM_GET_FRAC_PART(myPenX);
			}
			else
#endif 
			{
				node->data.x = (uint16)((myPenX + 0x8000) >> 16);
			}

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
			PROCESS_AVOID_RECTS;
			APPLY_AVOID_RECTS_1;
			myPenX = myPenX + (wordExtShift << 16);
			(*fromStart) = 0xFF;
			goto REINIT_NODE_X_L2R;
			APPLY_AVOID_RECTS_2;
#endif 
			
			xValue = (F16Dot16)(myPenX + (((int)node->data.width + (int)node->data.fLeft) << 16));
			if(maxX < xValue)
			{
				maxX = xValue;
			}

			xValue = (F16Dot16)(myPenX + (node->data.fLeft << 16));
			if(minX > xValue)
			{
				minX = xValue;
			}
			myPenX = (F16Dot16)(myPenX + LLM_GNODE_GET_AW_REAL(node->data.aw));
		}
	}

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	llmRun->data.width = (uint16)(LLM_GNODE_GET_AW_DEVICE(llmRun->data.dgEnd->data.aw) + 
					     (llmRun->data.dgEnd->data.x - llmRun->data.dgStart->data.x));
	if(lineHasAvRect == 0)
	{
		(*fromStart) = 0xFF;
	}
#endif 

	if(this->mParam)
	{
		this->mParam->minX  = minX;
		this->mParam->maxRX = maxX;
	}

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	llmRun->data.line->data.rec->data.maxX = (int16)((maxX + 0x8000) >> 16);
	llmRun->data.line->data.rec->data.minX = (int16)((minX + 0x8000) >> 16);
#endif 

}
#endif 

void
LLManager::assignRunToNodes(RunListNode * llmRun)
{
	GidListNode * node;
	uint16 numNodes = 0;

	
	for(node = llmRun->data.gStart; node != llmRun->data.gEnd->next; node = node->next)
	{
		node->data.gsubTags = (LLMFeatureTag *)llmRun;
		numNodes ++;
	}

	llmRun->data.numGlyphs = numNodes;

}


int
LLManager::measureString(const uint8 * string, int length,  LLMStringMetrics * sMetrics)
{
	
	uint32 curWidth = this->logicalWidth;
	uint16 retAdvanceWidth = 0;
	LLMMeasureStringParams mParam = {0};

	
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
			sMetrics->numUnicodes = (uint16)(this->lHead->data.runEnd->data.uEnd->data.index - this->lHead->data.runStart->data.uStart->data.index + 1);
		}
		
		
		return (int)retAdvanceWidth;
	}

	return 0;

}


int
LLManager::layoutString (uint32 x, uint32 y, const uint8 * string, int length )
{
	CLIENT_ASSERT(this->logicalWidth != 0);

	uTail = uHead = NULL;
	gTail = gHead = NULL;
	lHead = lTail = NULL;
	rHead = rTail = NULL;
	runHead = runTail = NULL;
	this->numLineCount = 0;
	this->numUnicodeCount = 0;
	this->numGlyphCount = 0;

	
	resetMemMan(this->lineListMemMan);
	resetMemMan(this->recListMemMan);
	resetMemMan(this->runListMemMan);
	resetMemMan(this->reposMemMan);
	resetMemMan(this->uniListMemMan);
	resetMemMan(this->gidListMemMan);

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

	
	if(string != NULL)
	{
		if(length < 0)
		{
			length = 0x7FFFFFFF;
		}

		
		return (this->*this->layoutMethodArray[this->inputFormat])(x, y, string, length, &this->uHead, &this->uTail, &this->gHead, &this->gTail, 0);

	}
	else
	{
		createEmptyState();
	}

	return 0;

}


void
LLManager::renderString( )
{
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
			}
		}
	}
	}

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

}


int
LLManager :: layoutStringASCII(uint32 X, uint32 Y, const uint8 * string, int length ,
							   UniListNode **listuHead ,UniListNode **listuTail,
							   GidListNode **listgHead ,GidListNode **listgTail,uint8 flag )
{

	register int index;
	UniListNode * uNode;
	GidListNode * gNode;
	register uint16 unicode;

#ifdef ENABLE_DELTA_LAYOUT
	
	int flagRecordEnd = 0;
	if(isDeltaLayout)
	{
		length = DELTA_TEXT_STRING_LENGTH;
		for( index = 0; (index < length) && (string[index] != 0); index++)
		{
			if(string[index] == UNICODE_LINE_BREAK_CR || string[index] == UNICODE_LINE_BREAK_LF 
				|| string[index] == UNICODE_LINE_BREAK_NL)
			{
				length = index + 1;
				if((string[index] == UNICODE_LINE_BREAK_CR) && (string[index + 1] == UNICODE_LINE_BREAK_LF))
				{
					length = length + 1;
				} 
				flagRecordEnd = 1;
				break;
			} 
		} 

		if(string[index] == 0)
		{
			length = index;
		}
		else
		{
			index = length - 1;
			if(string[index + 1] == UNICODE_SPACE && !flagRecordEnd)
			{
				index++;
				length = length + 1;
			} 
			else
			{
				
				while((string[index] != UNICODE_SPACE) && length && !flagRecordEnd)
				{
					--length;
				} 
				if(length == 0)
				{
					
					length = 129;
					checkSyllableEnd = 1;
				} 
			} 
		} 

		if( pRemainingString != NULL )
		{
			
			llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
			llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
			
		} 
	} 
#endif 

	for(index = 0; (string[index] != 0) && (index < length); index ++)
	{
		unicode = string[index];

		uNode = (UniListNode *)LLMADDNODEL(listuHead, listuTail, this->uniListMemMan);
		uNode->data.unicode = unicode;
		SET_SYLLABLE_START_END(uNode);

		gNode = addGidListNode(listgHead, listgTail, this->gidListMemMan);
		gNode->data.uLink = uNode;
		uNode->data.gLink = gNode;
	}

	
	this->numUnicodeCount = (uint16)(this->numUnicodeCount + index);
	this->numGlyphCount = (uint16)(this->numGlyphCount + index);
	
#ifdef ENABLE_DELTA_LAYOUT	
	if(isDeltaLayout)
	{
		pRemainingString = &string[index];
		if( string[index] == 0 )
		{
			
			isStringEnd = 1;
			checkSyllableEnd = 0;
		} 
	} 
#endif 

	if(flag == 0)
	{
		
		return layoutStringInternally(X, Y);
	}
	return 2;

}

int
LLManager::layoutStringUnicode(uint32 x, uint32 y, const uint8 * string, int length ,
							   UniListNode **listuHead ,UniListNode **listuTail,
							   GidListNode **listgHead ,GidListNode **listgTail,uint8 flag )
{
	register int index;
	register UniListNode * uNode;
	register GidListNode * gNode;
	register uint16 * uniString = (uint16*)string;
	uint16 unicode;

#ifdef ENABLE_DELTA_LAYOUT
	int flagRecordEnd = 0;
	if(isDeltaLayout)
	{
		length = DELTA_TEXT_STRING_LENGTH;
		for( index = 0; (index < length)  && (uniString[index] != 0) ; index++)
		{
			if(uniString[index] == UNICODE_LINE_BREAK_CR || uniString[index] == UNICODE_LINE_BREAK_LF
				|| uniString[index] == UNICODE_LINE_BREAK_NL)
			{
				length = index + 1;
				if((uniString[index] == UNICODE_LINE_BREAK_CR) && (uniString[index + 1] == UNICODE_LINE_BREAK_LF))
				{
					length = length + 1;
				} 
				flagRecordEnd = 1;
				break;
			} 
		} 

		if(uniString[index] == 0)
		{
			length = index;
		}
		else
		{
			index = length - 1;
			if(uniString[index + 1] == UNICODE_SPACE && !flagRecordEnd)
			{
				index++;
				length = length + 1;
			} 
			else
			{
				while((uniString[index] != UNICODE_SPACE) && (length) && !flagRecordEnd)
				{
					--length;
				} 
				if(length == 0)
				{
					length = 129;
					checkSyllableEnd = 1;
				} 
			} 
		} 

		if( pRemainingString != NULL )
		{
			llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
			llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
			
		} 
	} 
#endif 

	for(index = 0; (uniString[index] != 0) && (index < length); index ++)
	{
		unicode = uniString[index];

		uNode = (UniListNode *)LLMADDNODEL(listuHead, listuTail, this->uniListMemMan);
		uNode->data.unicode = unicode;
		SET_SYLLABLE_START_END(uNode);

		gNode = addGidListNode(listgHead, listgTail, this->gidListMemMan);
		gNode->data.uLink = uNode;
		uNode->data.gLink = gNode;

	}

	
	numUnicodeCount = (uint16)(numUnicodeCount + index);
	numGlyphCount = (uint16)(numGlyphCount + index);
	
#ifdef ENABLE_DELTA_LAYOUT
	if(isDeltaLayout)
	{
		pRemainingString = (uint8*) &uniString[index];
		if( uniString[index] == 0 )
		{
			isStringEnd = 1;
			checkSyllableEnd = 0;
		} 
	} 
#endif 

	if(flag == 0)
	{
		return layoutStringInternally(x, y);
	}
	return 2;

}

int
LLManager::layoutStringUTF8(uint32 X, uint32 Y, const uint8 * string, int length ,
							   UniListNode **listuHead ,UniListNode **listuTail,
							   GidListNode **listgHead ,GidListNode **listgTail,uint8 flag )
{

#ifdef ENABLE_DELTA_LAYOUT
	if(isDeltaLayout)
	{
		
		length = DELTA_UTF_STRING_LENGTH;
	} 
#endif 

	
	UTF8ToUnicode(string, length,listuHead,listuTail,listgHead,listgTail);

	if(flag == 0)
	{
		
		return layoutStringInternally(X, Y);
	}
	return 2;

}

int
LLManager::layoutStringUTF16(uint32 X, uint32 Y, const uint8 * string, int length ,
							   UniListNode **listuHead ,UniListNode **listuTail,
							   GidListNode **listgHead ,GidListNode **listgTail,uint8 flag )
	{

#ifdef ENABLE_DELTA_LAYOUT
	if(isDeltaLayout)
	{
		length = DELTA_UTF_STRING_LENGTH;
	} 
#endif 

	
	UTF16ToUnicode(string, length,listuHead,listuTail,listgHead,listgTail);

	if(flag == 0)
	{
		
		return layoutStringInternally(X, Y);
	}
	return 2;

}


#ifndef LLM_COLOR_FORMAT_MONO
void
LLManager::setAntialiasMode(LLMAlias mode)
{
	
	if((LLMAlias)this->aliasMode != mode)
	{
		
		this->aliasMode = mode;

		
		this->command = LLM_RENDER_COMMAND;

#ifdef ENABLE_CACHE
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
		
		this->makeCacheKey();
#else
		
		LLM_FLUSH_CACHE;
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
	CLIENT_ASSERT(lcdOrientation < LcdMaxOrientation);
	this->lcdOrientation = lcdOrn;

	
	LLM_FLUSH_CACHE;
	
	if(this->aliasMode == LLMSubPixelAlias)
	{
		
		this->command = (uint16)(LLM_RENDER_COMMAND | LcdCommands[this->lcdOrientation]);

#if defined(USE_FF_LINE_FILTER) && defined(ENABLE_EXTENDED_LCD_OPTION)
		this->filterParam.lineParams.mode = LcdCommands[this->lcdOrientation];
#endif 

		
		
	}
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


void LLManager :: renderCharInternally(LLMUnicode unicode
#ifdef ENABLE_FRACTIONAL_SIZE
									   , int8 fracX, int8 fracY
#endif 
)
{

	
	T2K_PurgeMemory( fontInst.scaler, 1, &this->errCode );

#ifdef ENABLE_CHAR_TRANSFORMATION
	if(!this->glyphTransMatType)
	{
#endif 
#ifdef ENABLE_CACHE
		
		if (!FF_CM_GlyphInCache(cache, cacheKey,	&fontInst.scaler, unicode,
#ifndef ENABLE_FRACTIONAL_SIZE
								0, 0, 
#else
								fracX, fracY,
#endif 
								greyScaleLevel, command, &errCode))
		{
			
			FF_CM_RenderGlyph(cache,cacheKey,  &fontInst.scaler, unicode,
#ifndef ENABLE_FRACTIONAL_SIZE
							  0, 0, 
#else
							  fracX, fracY,
#endif 
							  greyScaleLevel, command, &errCode);
		}
#else
		T2K_RenderGlyph(fontInst.scaler, unicode, 
#ifndef ENABLE_FRACTIONAL_SIZE
						0, 0, 
#else
						fracX, fracY,
#endif 
						greyScaleLevel, command, &errCode);
#endif 
#ifdef ENABLE_CHAR_TRANSFORMATION
	}
	else
	{
		
		T2K_RenderGlyph(fontInst.scaler, unicode, 
#ifndef ENABLE_FRACTIONAL_SIZE
						0, 0, 
#else
						fracX, fracY,
#endif 
						greyScaleLevel, command, &errCode);
	} 
#endif 
}


#ifndef LLM_NO_COLOR_LCD_FILTERS

void
LLManager::setForeGroundColor (uint8 red, uint8 green, uint8 blue)
{
	if(	(this->foreGroundR != red) || (this->foreGroundG != green) ||
		(this->foreGroundB != blue))
	{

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

	}

}


void
LLManager::setBackGroundColor (uint8 red, uint8 green, uint8 blue)
{
	
	if((this->backGroundR != red) || (this->backGroundG != green) || (this->backGroundB != blue))
	{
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

	}
}


#ifdef ENABLE_COLORBORDERS
void
LLManager::setOutlineColor (uint8 red, uint8 green, uint8 blue)
{
	if(	(this->outR != red) || (this->outG != green) || (this->outB != blue))
	{
		this->outR = red;
		this->outG = green;
		this->outB = blue;

		this->filterParam.borderParams.borderR = red;
		this->filterParam.borderParams.borderG = green;
		this->filterParam.borderParams.borderB = blue;

		if(this->fontStyle  & LLMFontBordered)
		{
			
			LLM_FLUSH_CACHE;
		}
		else
		{
			flagColorChangedTV = 1;
		}

	}

}
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
void 
LLManager::setShadowColor(uint8 rColor, uint8 gColor, uint8 bColor)
{
	if(	(this->shadowR != rColor) || (this->shadowG != gColor) || (this->shadowB != bColor))
	{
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
		}
		else
#endif 
		{
			flagColorChangedTV = 1;
		}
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

const uint16 *
LLManager::getFontInfo(uint16 langID, LLMFontInfo fontInfoEnum, int fontID)
{
	register LLMFont * llmFont;

	CLIENT_ASSERT(fontID < LLM_MAX_NUM_FONTS);
	llmFont = &this->llmFontArray[fontID];

	
	if(llmFont->scaler != NULL)
	{
		
		
		

		
		T2K_SetNameString(llmFont->scaler, langID, (uint16)fontInfoEnum, &this->errCode);

		if(llmFont->scaler->nameString16 != NULL)
		{
			return llmFont->scaler->nameString16;
		}
		else if(llmFont->scaler->nameString8 != NULL)
		{
			register int length = CLIENT_STRLEN((const char *)llmFont->scaler->nameString8);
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

			return this->fontInfoString;

		}

	}

	return NULL;

}



LineListNode *
LLManager::createLayoutLines(RunListNode * rStart, RunListNode * rEnd, LineListNode * lStart, LineRecListNode * recNode, int reorder)
{
	register LineListNode * lineNode = lStart;
	GidListNode * lastWordNode = NULL;
	GidListNode * pStart = rStart->data.gStart;
	GidListNode * pEnd = rEnd->data.gEnd;
	GidListNode * cNode = pStart;
	RunListNode * runNode = rStart;
	RunListNode * prevRunNode;
	uint8 runMoved = 0;
	uint32 maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);
#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	F16Dot16 maxX = 0;
	F16Dot16 minX = 0;
	F16Dot16 xValue = 0;
#endif 

#ifdef ENABLE_OTF
	ReposData * rData;
	
	int16 xDisp = 0;
	int16 yDisp = 0;
	int16 deltaShift;
	
	UniListNode * graphemeStart = NULL;
#endif 

#ifdef ENABLE_AUTO_KERNING
	int16 xKern = 0;
	int16 yKern = 0;
	F16Dot16 xKern16Dot16;
	F16Dot16 yKern16Dot16;
#endif 

#ifdef ENABLE_TABSTOP
	uint16 tabIndex = 0;
#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	uint8 imageIndex = 0;
#endif 

#ifdef ENABLE_AVOID_RECTS
	uint16 glyphX;
	uint8 checkFlag = 0;
	uint8 siblingFlag = 0;
	uint32 approxBaseY = 0;
	uint32 yMax = 0;
	LLMAvoidRect * sNode = NULL;
	RunListNode * wordEndRun = NULL;
	uint8 reLayoutCount = 0;
	uint8 lineHasAvRect = 0;
	uint16 deltaBaseY = 0;

	
	uint16 wordExtShift = 0;
#endif 

#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	uint8 widthConstraint = 0x00;
	uint16 lineCount = 0;
	uint32 terminationHeightCount = 0;
	uint8 terminationFlag = 0x00;
	if(recNode->prev != NULL)
	{
		lineCount = (uint16)(recNode->prev->data.lineStart + recNode->prev->data.lEnd->data.index + 1);

		terminationHeightCount = recNode->prev->data.lEnd->data.baseY +
			(recNode->prev->data.lEnd->data.height - recNode->prev->data.lEnd->data.ascent) + 1;
	}
#endif 


	
	CLIENT_ASSERT(this->logicalWidth > (uint32)(GET_REC_INDENTSPACE(recNode)));
	CLIENT_ASSERT(this->logicalWidth > (uint32)(GET_REC_FIRSTINDENT(recNode) + GET_REC_RIGHTINDENT(recNode)));

	if(lStart == recNode->data.lStart)
	{
		maxLineWidth = this->logicalWidth - (GET_REC_FIRSTINDENT(recNode) + GET_REC_RIGHTINDENT(recNode));
	}
	else
	{
		maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);
	}

	this->penX = 0;
	this->xAdvanceWidth = 0;
	this->yAdvanceWidth = 0;

	if(reorder == InitialLayout )
	{
		
		lStart->data = freshLine;
		lStart->data.runStart = rStart;
#ifdef ENABLE_BIDIR
		lStart->data.dRunStart = rStart;
#endif 
	}

#if (defined ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES) && (defined ENABLE_TAB_PROCESSING) && (defined ENABLE_TABSTOP)
	this->tabstopArray = recNode->data.tabstopArray;
	this->tabstopArrayLength = recNode->data.tabstopArrayLength;
#endif 

	lineNode->data.ascent = 0;
	lineNode->data.height = 0;
	lineNode->data.width = 0;
	lineNode->data.numWords = 0;

#ifdef ENABLE_DELTA_LAYOUT 
 while(1)
 {
	if(reorder == DeltaLayout)
	{
		runNode = rEnd->next;
		cNode = runNode->data.uStart->data.gLink;
		rEnd = runTail;
		pEnd = rEnd->data.gEnd;
	} 
#endif 

	do
	{
#ifdef ENABLE_ANCHOR_RUN
		if(runNode->data.deltaX != 0)
		{
			this->penX = this->penX + (F16Dot16)(runNode->data.deltaX << 16);
		}
#endif  

#ifdef ENABLE_DYNAMIC_RUNCHANGE
		if((reorder == DynamicLayout) && LLM_GET_HAS_EXTENDER(runNode))
		{
			removeExtender(runNode);
		}

		if(((reorder == DynamicLayout)
#ifdef ENABLE_DELTA_LAYOUT
			
			|| (reorder == DeltaLayout)
#endif 
			) && (runNode != rStart) && compareRuns(runNode, runNode->prev))
		{
#ifdef ENABLE_SPACE_WRAP
			
			if((runNode->data.line != NULL) && (lineNode != runNode->data.line) && (runNode->data.line->data.spaceFlag))
			{
				this->unWrapSpace(runNode->data.line);
			}
#endif 

			
			runNode = runNode->prev;

			
			
			{
				runMoved = 0;
			}

			runNode->data.gEnd = runNode->next->data.gEnd;
			runNode->data.uEnd = runNode->next->data.uEnd;

			
			if(runNode->next == rEnd)
			{
				rEnd = runNode;
			}

#ifdef ENABLE_BIDIR

			if((runNode->next != runTail) && (runNode->next->next != NULL))
			{
				runNode->next->next->data.dPrev = runNode->next->prev;
			}

			if(runNode->next != runHead)
			{
				runNode->next->prev->data.dNext = runNode->next->next;
			}

			runNode->data.dgEnd = runNode->data.gEnd;
			runNode->data.dgEnd->data.dNext = runNode->data.gEnd->next;
			runNode->data.dgEnd->data.dPrev = runNode->data.gEnd->prev;
#endif 

			LLMDELETENODEL(runNode->next, &runHead, &runTail, NULL, NULL, this->runListMemMan);

		}
		else
#endif 
		{
			
			runNode->data.x = (uint16)RealPoint(this->penX);

#ifdef ENABLE_ANCHOR_RUN
			runNode->data.x = (uint16)(runNode->data.x - runNode->data.deltaX);
#endif 

#ifdef ENABLE_CUSTOMRUN
			if(runNode->data.objType == 0)
#endif 
			{
				runNode->data.width = 0;
			}

#ifdef ENABLE_SPACE_WRAP
			if((runNode->data.line != NULL) && (lineNode != runNode->data.line) && (runNode->data.line->data.spaceFlag))
			{
				this->unWrapSpace(runNode->data.line);
			}
#endif 
			runNode->data.line = lineNode;
#ifdef ENABLE_DELTA_LAYOUT
			if(reorder == DeltaLayout)
			{
				
				reorder = InitialLayout;
#ifdef ENABLE_BIDIR
				
				if(runNode->prev->data.dPrev != NULL && runNode->prev->data.dNext == NULL)
				{
					runNode->prev->data.dNext = runNode;
				} 
#endif 
			} 
#endif 
		}

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		
RE_CALCULATE_AVOID_RECT:
#endif 

		
		if((reorder == InitialLayout )
#ifdef ENABLE_DYNAMIC_RUNCHANGE
            || ((LLMJustified == GET_REC_ALIGNMENT(recNode)) || (reorder == DynamicJustificationLayout))
#endif 
#ifdef ENABLE_FRACTIONAL_SIZE
			|| (this->fracSizeMode)
#endif 
			)
		{
			RESET_FILTER();
			SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

#ifdef ENABLE_LLM_EXTENSION
			this->fontStyle &= ~LLMMaxFontStyles;
#endif 
		}

		do
		{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		
SET_WORD_AVRECT_BREAK:
#endif 

			
			
			if( (((reorder == InitialLayout )
#ifdef ENABLE_DELTA_LAYOUT
				|| (reorder == DeltaLayout)
#endif 
					) 
#ifdef ENABLE_DYNAMIC_RUNCHANGE
                || ((LLMJustified == GET_REC_ALIGNMENT(recNode)) || (reorder == DynamicJustificationLayout))
#endif 
#ifdef ENABLE_FRACTIONAL_SIZE
				|| (this->fracSizeMode)
#endif 
                )
#ifdef ENABLE_CUSTOMRUN
				&& (runNode->data.objType == 0)
#endif 
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
			   && (cNode->data.gid != UNICODE_FORMATTING_CHAR)
#endif 
			   
                )

			{		
				
				LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, LLM_GET_FRAC_PART(this->penX), LLM_GET_FRAC_PART(this->penY));

#ifdef ENABLE_CHAR_TRANSFORMATION
				if(this->glyphTransMatType)
				{
					
					if(IsSpace(cNode))
					{
						if((this->glyphTransMatType == 0x03))
						{
							
							fontInst.scaler->xAdvanceWidth16Dot16 = -fontInst.scaler->xAdvanceWidth16Dot16;
						} 
					}
					else
					{
						fontInst.scaler->xAdvanceWidth16Dot16 = (fontInst.scaler->width << 16);
					} 
				} 
#endif 

#ifdef ENABLE_AUTO_KERNING
				
				CLIENT_ASSERT( cNode->next != NULL);				
				if(this->enableAutoKerning && (cNode != runNode->data.gEnd))
				{
					GetSfntClassKernValue(this->fontInst.font, cNode->data.gid, cNode->next->data.gid, &xKern, &yKern);
					
					T2K_TransformXFunits(this->fontInst.scaler, xKern, &xKern16Dot16, &yKern16Dot16);
					fontInst.scaler->xAdvanceWidth16Dot16 = fontInst.scaler->xAdvanceWidth16Dot16 + xKern16Dot16;
				}
#endif 
				

				
				this->xAdvanceWidth = fontInst.scaler->xAdvanceWidth16Dot16;
				this->yAdvanceWidth = fontInst.scaler->yAdvanceWidth16Dot16;

				CHECK_FOR_REPOSDATA(cNode);

				
				getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);

#ifdef ENABLE_OTF
				if((u1 != graphemeStart) && GET_SYLLABLE_START(u1))
				{
					
					xDisp = 0;
					yDisp = 0;
				}
#endif 
				
#ifdef ENABLE_INTERCHAR_SPACING
				if(this->interCharSpace != 0)
				{
					
					

					if((cNode == g2) && GET_SYLLABLE_END(u2) && (cNode != runNode->data.gEnd))
					{
						this->xAdvanceWidth = this->xAdvanceWidth + GET_FIXED_INTERCHARSPACE(this->interCharSpace);

						if(this->xAdvanceWidth < 0)
						{
							this->xAdvanceWidth = 0;
						}
					}
				}
#endif 

				cNode->data.height = (uint16)fontInst.scaler->height;
				cNode->data.width = (uint16)fontInst.scaler->width;

#ifdef ENABLE_MANUAL_POSITIONING
				if((cNode->data.relData == LpBase) || (cNode->data.gid == 0))
				{
#endif 
					cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(this->xAdvanceWidth));
#ifdef ENABLE_RUNTIME_METRICSCHECK
					
					if(this->xAdvanceWidth < 0)
					{
						cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(cNode->data.width << 16));
					}
#endif 

#ifdef ENABLE_RUNTIME_METRICSCHECK
					if((cNode->data.width == 0) || (cNode->data.height == 0))
					{
						cNode->data.fLeft = 0;
						cNode->data.ascent = 0;
					}
					else
#endif 
					{
						cNode->data.fLeft = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);

#ifndef ENABLE_EXTRA_RUN_PROPS
						cNode->data.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);

#else
						
						cNode->data.ascent = (uint16)((fontInst.scaler->fTop26Dot6 >> 6) + runNode->data.deltaY);
#endif 

					}
#ifdef ENABLE_MANUAL_POSITIONING
				}
				else
				{
					
					reposNodeMetrics(cNode, runNode);

#ifdef ENABLE_INTERCHAR_SPACING
					
					if((this->interCharSpace == 0) || ((cNode != g2) || !GET_SYLLABLE_END(u2)))
#endif 
					{
						this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw)) ;
					}
				}
#endif 

#ifdef ENABLE_OTF
				
				if((this->fontInst.isOTF) && (cNode->data.rData != NULL))
				{
					rData = cNode->data.rData;
					
					if(rData->type == 1)
					{						
						
						
						
#ifdef ENABLE_BIDIR
						if(cNode->data.bLevel == 0x00)
#endif 
						{
							GidListNode * tmpNode = cNode;
							F16Dot16 deltaDiff = 0;
							while(tmpNode->data.gid != rData->glyphID)
							{
								tmpNode = tmpNode->prev;
							}
							deltaDiff = (F16Dot16)(this->penX - (tmpNode->data.x << 16));
							deltaShift = (int16)(RealPoint(0x8000 - deltaDiff + rData->xPos - rData->xAdvance));

							
							cNode->data.fLeft = (int16)(cNode->data.fLeft + deltaShift);
							
							xDisp = (uint16)(xDisp + deltaShift);
						}
						
						deltaShift = (int16)(RealPoint(0x8000 + rData->yPos - rData->yAdvance));
						
						cNode->data.ascent = (int16)(cNode->data.ascent + deltaShift);
						
						yDisp = (uint16)(yDisp + deltaShift);
					}
					else
					{
						
#ifdef ENABLE_BIDIR
						if(cNode->data.bLevel == 0x00)
#endif 
						{
							xDisp = (uint16)(xDisp + (int16)RealPoint(0x8000 + rData->xPos));
							cNode->data.fLeft = (int16)(cNode->data.fLeft + xDisp );
						}

						yDisp = (uint16)(yDisp + (int16)RealPoint(0x8000 + rData->yPos));
						
						cNode->data.ascent = (int16)(cNode->data.ascent + yDisp );
					}
				}
#endif 
			}
			else
			{
				
#ifdef ENABLE_SPACE_WRAP
				if(IsSpace(cNode) && (cNode->data.aw == 0))
				{
					this->LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, 0, 0);
					cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
				}
#endif 
				this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw)) ;
			}

#ifdef ENABLE_FRACTIONAL_SIZE
			if(this->fracSizeMode)
			{
				cNode->data.x = (uint16)RealPoint(this->penX);
				cNode->data.fracX = LLM_GET_FRAC_PART(this->penX);
#ifdef ENABLE_Y_FRAC
				cNode->data.fracY = LLM_GET_FRAC_PART(this->penY);
#endif 
			}
			else
#endif 
			{
				cNode->data.x = (uint16)RealPoint(this->penX + 0x8000);
#ifdef ENABLE_FRACTIONAL_SIZE
				cNode->data.fracX = 0;
#ifdef ENABLE_Y_FRAC
				cNode->data.fracY = 0;
#endif 
#endif 
				
			}                     

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_UNICODE_IMAGE_MAPPING			
			if((this->unicodeImageIndex != 0) && (runNode->data.imageIndex == 0xFFFF))
			{
				RunListNode * tmpRun = runNode;
				RunListNode * finalRun;
				GidListNode * tmpNodeG;

				getMappingInfoG(cNode, lineNode->data.runStart->data.uStart,
					runNode->data.uEnd, lineNode->data.runStart->data.gStart,
					runNode->data.gEnd, &u1, &u2, &g1, &g2);

				imageIndex = this->searchUnicodeImageMapping(u1,&runNode,&finalRun,&tmpNodeG);
				if((g1 == g2)  && (imageIndex != 0xFF) )
				{
					RunListNode *imageRun = runNode;
					imageRun = finalRun;

					runNode->data.width = (uint16)(RealPoint(this->penX) - runNode->data.x);
					UPDATE_LLM_LINE(lineNode, runNode);
					runNode = imageRun;

					if(tmpRun == rEnd)
					{
						
						
						
						
						
						if( (finalRun->next != NULL) && (finalRun != lineNode->data.runEnd) && (finalRun->next->data.gStart != NULL) && 
							((lineNode == recNode->data.lStart) || (lineNode->data.runEnd != NULL) ||
							((lineNode != recNode->data.lStart) && (lineNode->data.runEnd == NULL)))
						  )
						{
							rEnd = finalRun->next;
						}
						else
						{
							rEnd = finalRun;
						}
					}

					cNode->data.width   = this->llmUnicodeImage[imageIndex].width;
					cNode->data.aw      = LLM_GNODE_SET_AW_FROM_DEVICE(this->llmUnicodeImage[imageIndex].width);
					
					cNode->data.ascent  = this->llmUnicodeImage[imageIndex].height;
					cNode->data.height  = (uint16)(cNode->data.ascent + this->maxDescent);
					cNode->data.fLeft   = 0;
					imageRun->data.width = this->llmUnicodeImage[imageIndex].width;
					
					imageRun->data.imageIndex = imageIndex;
					imageRun->data.objType = 2;
					imageRun->data.x = (uint16)(this->penX >> 16);

					
					this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
					
					if(tmpNodeG != NULL)
					{
						cNode = tmpNodeG;
					}

					
					

					
					
					
#if 0
					if((uint32)RealPoint(this->penX + this->xAdvanceWidth) > maxLineWidth)
					{
						cNode = tmpNodeG;
						runNode = finalRun;
						
						this->penX = this->penX + this->xAdvanceWidth;
						goto NEW_LINE;
					}
#endif

					
				}
			}

#endif 
#endif 

#ifdef ENABLE_TAB_PROCESSING
			
			if((cNode->data.uLink != NULL) && (cNode->data.uLink->data.unicode == UNICODE_TAB))
			{
				
				
				if(reorder)
				{
					getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);
				}

				if((u1 == u2) && (g1 == g2) && (u1->data.unicode == UNICODE_TAB))
				{
					
					if(this->curFontID != runNode->data.fontID)
					{
						this->selectFont(runNode->data.fontID);
					}
#ifndef ENABLE_TABSTOP
					this->xAdvanceWidth = getTabAdvanceWidth(cNode, runNode, this->penX);
#else
					this->xAdvanceWidth = getTabAdvanceWidth(cNode, runNode, this->penX, &tabIndex);
#endif 
					cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(this->xAdvanceWidth));
					cNode->data.gid = this->extenderVal.spaceGlyphID;
				}
			}
#endif 

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
			xValue = (F16Dot16)(this->penX + (((int)cNode->data.width + (int)cNode->data.fLeft) << 16));
			if(maxX < xValue)
			{
				maxX = xValue;
			}

			xValue = (F16Dot16)(this->penX + (cNode->data.fLeft << 16));
			if(minX > xValue)
			{
				minX = xValue;
			}
#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_AVOID_RECTS
			if(this->avHead != NULL)
			{
				glyphX = (uint16)RealPoint(this->penX + 0x8000);
				
				if(lineNode == recNode->data.lStart)
				{
					glyphX = (uint16)(glyphX + GET_REC_FIRSTINDENT(recNode) - this->startX);
				}
				else
				{
					glyphX = (uint16)(glyphX + GET_REC_LEFTINDENT(recNode) - this->startX);
				}

				
				if(reLayoutCount == 0)
				{
					approxBaseY = 0;
					this->getApproxBaseY(cNode,lineNode,&approxBaseY);
					approxBaseY += deltaBaseY;
				}

				if(sNode == NULL)
				{
					sNode = this->getStartRectNode(approxBaseY, cNode->data.ascent, cNode->data.height);
				}

				
				if((!siblingFlag) && (sNode != NULL))
				{
					checkFlag = 1;
					siblingFlag = this->sortByRectsByX(sNode);
				}

				if((checkFlag) && (wordExtShift == 0) )
				{
					glyphX = this->getNextPossibleX(glyphX,approxBaseY,cNode, sNode, (uint32 *)&yMax);
				}
				else
				{
					glyphX = 0;
				}

				
				if((glyphX > 0) && (wordExtShift == 0))
				{
					lineHasAvRect = 1;
					if(this->avExtender != LLMWordExtender)
					{
						this->penX = this->penX + (F16Dot16)(glyphX << 16);
						cNode->data.x = (uint16)((this->penX + 0x8000) >> 16);
					}
					else
					{
						
						GidListNode * gAvNode = NULL;
						uint16 extraPixels = 0;

						if(lastWordNode != NULL)
						{
							gAvNode = lastWordNode->next;
							if(lastWordNode == wordEndRun->data.gEnd)
							{
								wordEndRun = wordEndRun->next;
							}
							this->penX = ((lastWordNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(lastWordNode->data.aw);

							while(IsSpace(gAvNode) && (gAvNode != cNode) && ((uint16)(RealPoint(this->penX) + LLM_GNODE_GET_AW_DEVICE(gAvNode->data.aw)) < sNode->data.xCo))
							{
								if(gAvNode == wordEndRun->data.gEnd)
								{
									wordEndRun = wordEndRun->next;
								}
								gAvNode = gAvNode->next;
							}

							cNode = gAvNode;
							this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
							this->xAdvanceWidth = ((F16Dot16)LLM_GNODE_GET_AW_REAL(cNode->data.aw));
							wordExtShift = (uint16)(glyphX + extraPixels);
							runNode = wordEndRun;
						}
						else
						{
							runNode = lineNode->data.runStart;
							gAvNode = runNode->data.gStart;

							cNode = gAvNode;
							wordExtShift = (uint16)(glyphX + extraPixels);
							this->xAdvanceWidth = 0;
						}

						
						if( (cNode == runNode->data.gStart) && (runNode == lineNode->data.runStart) &&
							((uint32)(wordExtShift + LLM_GNODE_GET_AW_DEVICE(cNode->data.aw)) > maxLineWidth) )
						{
							deltaBaseY = (uint16)(yMax - approxBaseY + this->maxAscent + 1);

							reLayoutCount = 0;
							REASSIGN_RECT_VAR;
						}

						goto SET_WORD_AVRECT_BREAK;
					}
				}
				else if(wordExtShift)
				{
					this->penX = this->penX + (F16Dot16)(wordExtShift << 16);
					cNode->data.x = (uint16)((this->penX + 0x8000) >> 16);
					wordExtShift = 0;
				}
			}
#endif 
#endif 

			
			this->penX += this->xAdvanceWidth;

			
			
			
			if( (cNode != pEnd) &&
#ifdef ENABLE_SPACE_WRAP
				
				
				(lineNode->data.spaceFlag == 0) &&
#endif 
#ifdef ENABLE_CUSTOMRUN
				( runNode->data.objType != 0) ||
#endif 
				(((!IsSpace(cNode)) && IsSpace(cNode->next))
				))
			{
				
				if( (uint32)RealPoint(this->penX + 0x8000) <= maxLineWidth)
				{
					lastWordNode = cNode;
					lineNode->data.numWords ++;
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
					
					wordEndRun = runNode;
#endif 
				}
			}

			if( ( (uint32)(RealPoint(this->penX + 0x8000)) > maxLineWidth)
#ifdef ENABLE_SPACE_WRAP
				
				|| (lineNode->data.spaceFlag)
#endif 
			)
			{
#ifdef ENABLE_SPACE_WRAP
				
				if(IsSpace(cNode) 
#ifdef ENABLE_TAB_PROCESSING
					&& (cNode->data.uLink != NULL) && (cNode->data.uLink->data.unicode != UNICODE_TAB)
#endif 
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
					&& (runNode->data.objType == 0)
#endif 

					)
				{
					this->penX -= ((F16Dot16)(this->xAdvanceWidth));
					this->xAdvanceWidth = 0;
					cNode->data.aw = 0;
					lineNode->data.spaceFlag = 1;
					goto LABEL_NEXT;
				}
#endif 

#ifdef ENABLE_CHARACTER_DYNAMIC_COMPOSITION
				
				if(cNode == lineNode->data.runStart->data.gStart)
				{
LABEL_LESSWIDTH:
					getMappingInfoG(cNode,
						lineNode->data.runStart->data.uStart, runNode->data.uEnd,
						lineNode->data.runStart->data.gStart, runNode->data.gEnd,
						&u1, &u2, &g1, &g2);

					CLIENT_ASSERT(cNode == g1);

					
					if(!GET_SYLLABLE_START(u1))
					{
						CLIENT_ASSERT(u1->prev != NULL);
						SET_SYLLABLE_END(u1->prev);
						SET_SYLLABLE_START(u1);
					}

					if(!GET_SYLLABLE_END(u2))
					{
						CLIENT_ASSERT(u2->next != NULL);
						SET_SYLLABLE_START(u2->next);
						SET_SYLLABLE_END(u2);
					}

					
					cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_DEVICE((maxLineWidth - 1));

					if(cNode != g2)
					{
						g1 = cNode->next;

						do
						{
							g1->data.aw = 0;
							g1 = g1->next;
						}while(g1 != g2->next);

						cNode = g2;
					}

					
					this->penX = (maxLineWidth - 1) << 16;
#ifdef ENABLE_LLM_TERMINATION_STYLE
					
					widthConstraint = 0x01;
#endif 
					goto LABEL_NEXT;

				}

				
				getMappingInfoG(cNode,
					lineNode->data.runStart->data.uStart, runNode->data.uEnd,
					lineNode->data.runStart->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);

				if (cNode != g1 )
				{
					
					cNode = g1;

					
					if(cNode == lineNode->data.runStart->data.gStart)
					{
						goto LABEL_LESSWIDTH;
					}

					this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
					this->xAdvanceWidth = ((F16Dot16)LLM_GNODE_GET_AW_REAL(cNode->data.aw));

				}
#endif 

				
				if((this->extenderVal.extender == (uint8)LLMWordExtender) && (lastWordNode != NULL))
				{
					
					
					GidListNode * myNode = lastWordNode->next;
#ifdef ENABLE_SPACE_WRAP
					
					if( ( (uint32)(RealPoint(this->penX + 0x8000)) < maxLineWidth)
						 && (lineNode->data.spaceFlag)
				      )
					{
											
						while(IsSpace(myNode) && (myNode != cNode))
						{
							myNode = myNode->next;
						}
					}
					else
#endif 
					{
#ifdef ENABLE_LP64_SUPPORT
					this->penX =(int)(((uint16)(lastWordNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL((uint16)(lastWordNode->data.aw)));
#else
						this->penX = ((lastWordNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(lastWordNode->data.aw);
#endif
	
						
						while(IsSpace(myNode) && (myNode != cNode) && ((uint16)(RealPoint(this->penX) + LLM_GNODE_GET_AW_DEVICE(myNode->data.aw)) <= maxLineWidth))
						{
							myNode = myNode->next;
						}
						
					}
	
					cNode = myNode;

				
#ifdef ENABLE_LP64_SUPPORT	
					this->penX = (uint32_t)((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL((uint32_t)cNode->data.aw);
#else
					this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
#endif
					this->xAdvanceWidth = ((F16Dot16)LLM_GNODE_GET_AW_REAL(cNode->data.aw));
				}
				else if(((this->extenderVal.extender == (uint8)LLMHyphenExtender) || (this->extenderVal.extender == (uint8)LLMUserExtender)) && (!IsSpace(cNode)) && (!IsSpace(cNode->prev)))
				{
					uint16 hyphenAw;

					
					F16Dot16 nowX = 0;
					GidListNode * myNode = NULL;
					GidListNode * realCNode = cNode;
					
					RunListNode * oriRun = runNode;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
					
					if(reorder == DynamicLayout)
					{
						SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
					}
#endif 

					updateExtender();
					hyphenAw = LLM_GNODE_GET_AW_DEVICE(this->extenderVal.aw);

					
					if((0 == hyphenAw) || (hyphenAw >= maxLineWidth))
					{
						goto LABEL_AFTEREXTENDER;
					}

					if((RealPoint(this->penX) - nowX) >= (uint16)(maxLineWidth - hyphenAw))
					{
						do
						{
							
							if(cNode == lineNode->data.runStart->data.gStart)
							{
								
								cNode = realCNode;
								
								goto LABEL_AFTEREXTENDER;
							}
							
							myNode = cNode;
							
#ifdef ENABLE_CHARACTER_DYNAMIC_COMPOSITION
							getMappingInfoG(cNode,
											lineNode->data.runStart->data.uStart, lineNode->data.runStart->data.uEnd,
											lineNode->data.runStart->data.gStart, lineNode->data.runStart->data.gEnd,
											&u1, &u2, &g1, &g2);
							
							while(myNode != g1->prev)
#endif 
							{
								nowX += LLM_GNODE_GET_AW_DEVICE(myNode->data.aw);

								
								if(myNode == lineNode->data.runStart->data.gStart)
								{
									cNode = myNode;
									getMappingInfoG(cNode,
											lineNode->data.runStart->data.uStart, lineNode->data.runStart->data.uEnd,
											lineNode->data.runStart->data.gStart, lineNode->data.runStart->data.gEnd,
											&u1, &u2, &g1, &g2);

									cNode = g2->next;

									goto LABEL_AFTEREXTENDER;
								}

								if(myNode == runNode->data.gStart)
								{
									runNode = runNode->prev;
									CLIENT_ASSERT(runNode != NULL);
									
									runMoved = 0;
									SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
									updateExtender();
									hyphenAw = LLM_GNODE_GET_AW_DEVICE(this->extenderVal.aw);
								}
								myNode = myNode->prev;
							}
							
							if(cNode == runNode->data.gStart)
							{
								runMoved = 0;
								runNode = runNode->prev;
								CLIENT_ASSERT(runNode != NULL);
								SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
								updateExtender();
								hyphenAw = LLM_GNODE_GET_AW_DEVICE(this->extenderVal.aw);
							}
							
							cNode = myNode;
							
							
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
							if(runNode->data.objType != 0)
							{
								goto LABEL_AFTEREXTENDER;
							}
#endif 
							
						}while((RealPoint(this->penX) - nowX) > (uint16)(maxLineWidth - hyphenAw));
					}
					else
					{
						
						if(cNode == runNode->data.gStart)
						{
							goto LABEL_AFTEREXTENDER;
						}
						CLIENT_ASSERT(cNode != runNode->data.gStart);
						
						cNode = cNode->prev;
					}

					myNode = cNode->next;

					if((cNode != pEnd) && (!IsSpace(cNode)) && (!IsSpace(cNode->next)))
					{
						
						LLMGid newArray[2];

						newArray[0] = cNode->data.gid;
						newArray[1] = this->extenderVal.extenderGlyphID;

						
						getMappingInfoG(cNode,
										lineNode->data.runStart->data.uStart, lineNode->data.runStart->data.uEnd,
										lineNode->data.runStart->data.gStart, lineNode->data.runStart->data.gEnd,
										&u1, &u2, &g1, &g2);

						if(!GET_SYLLABLE_END(u2))
						{
							CLIENT_ASSERT(u2 != runNode->data.uEnd);
							SET_SYLLABLE_END(u2);
							SET_SYLLABLE_START(u2->next);
						}

						createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
						placeHolder.cNode = cNode;
						this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
						replaceOneByNumGlyph(&this->placeHolder, newArray, 2);
						this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

						cNode = cNode->next;

						cNode->data.width = this->extenderVal.width;
						cNode->data.fLeft = this->extenderVal.fLeft;
						cNode->data.height = this->extenderVal.height;
						cNode->data.ascent = this->extenderVal.ascent;
						cNode->data.aw = this->extenderVal.aw;

						cNode->data.x = (uint16)(cNode->prev->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
						
						
						LLM_SET_HAS_EXTENDER(runNode);

						this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->next->data.aw)) ;
						this->penX = this->penX - (((F16Dot16)nowX) << 16) + this->xAdvanceWidth + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
					}
					else
					{
						
						this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw)) ;
						this->penX = this->penX - (((F16Dot16)nowX) << 16) + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
#ifdef ENABLE_SPACE_WRAP
						
						if(IsSpace(myNode))
						{
							myNode->data.aw = 0;
							lineNode->data.spaceFlag = 1;
							myNode = myNode->next;
						}
#endif 
					}

					runNode = oriRun;
					cNode = myNode;

				}

#ifdef ENABLE_LLM_TERMINATION_STYLE
				if( (this->llmTerminationCount > 0) && (lineNode != NULL) && (this->llmTerminationCount == (uint16)(lineCount + lineNode->data.index + 1)))
				{
#ifdef ENABLE_DELTA_LAYOUT
					
					isStringEnd = 1;
#endif 

					
					if((cNode == runNode->data.gStart) && (runNode != lineNode->data.runStart))
					{
						runNode = runNode->prev;
						runMoved = 0;
					}
					cNode = cNode->prev;
					getMappingInfoG(cNode,
						lineNode->data.runStart->data.uStart, lineNode->data.runStart->data.uEnd,
						lineNode->data.runStart->data.gStart, lineNode->data.runStart->data.gEnd,
						&u1, &u2, &g1, &g2);
					
					
					SET_SYLLABLE_END(u2);
					runNode->data.gEnd = g2;
					runNode->data.uEnd = u2;
					lineNode->data.runEnd = runNode;
#ifdef ENABLE_BIDIR
					runNode->data.dgStart = runNode->data.gStart;
					runNode->data.dgEnd = runNode->data.gEnd;

					lineNode->data.dRunStart = lineNode->data.runStart;
					lineNode->data.dRunEnd = lineNode->data.runEnd;
#endif 
					recNode->data.lEnd = lineNode;

					UPDATE_LLM_LINE(lineNode, runNode);
					if(lineNode != this->lHead)
					{
						lineNode->data.index = (uint16)(lineNode->prev->data.index + 1);
					}

					this->applyTerminationStyle(recNode, lineNode);

					
					
					if(lastWordNode != NULL && (lastWordNode->data.uLink != NULL) &&
						lastWordNode->data.uLink->data.index < lineNode->data.runEnd->data.uEnd->data.index)
					{
						++lineNode->data.numWords;
					} 

					if(reorder == InitialLayout)
					{
						this->alignLineLayout(lineNode, recNode, penX, reorder);
					}

					
					if(!this->mParam)
					{
						return lineNode;
					}
					else
					{
						
						this->xAdvanceWidth = 0x00;
						cNode = runNode->data.gEnd->next;
					}
				}
#endif 

LABEL_AFTEREXTENDER:

				
				maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);

#ifdef ENABLE_USER_LINEBREAK
				
				if(this->lineBreakCallback != NULL)
				{
					int numBack = 0;

					
					getMappingInfoG(cNode->prev,
									lineNode->data.runStart->data.uStart, runNode->data.uEnd,
									lineNode->data.runStart->data.gStart, runNode->data.gEnd,
									&u1, &u2, &g1, &g2);
					CLIENT_ASSERT(cNode->prev == g2);

					numBack = this->lineBreakCallback->method(u2->data.index + recNode->data.uniStart, this->lineBreakCallback->args);

					if(numBack > 0)
					{
						
						while(numBack > 0)
						{
							u2 = u2->prev;
							numBack --;
						}

						
						getMappingInfoU(u2->next,
							lineNode->data.runStart->data.uStart, runNode->data.uEnd,
							lineNode->data.runStart->data.gStart, runNode->data.gEnd,
							&u1, &u2, &g1, &g2);
						cNode = g1;

						
						this->penX = (uint32)( ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw) );
					}

				}
#endif 

				 
				if(cNode == pStart)
				{
					
					this->penX = this->xAdvanceWidth;
					
					this->startX = 0;

					
					cNode = cNode->next;

					continue;

				}

				
				
				if((cNode->data.x < runNode->data.x)
#ifdef ENABLE_LLM_TERMINATION_STYLE
#ifdef ENABLE_SPACE_WRAP
					|| ( IsSpace(cNode) && (cNode->data.aw == 0) && (cNode->data.x <= runNode->data.x))
#endif 
#endif 
					)
				{
					runMoved = 0;

					while((cNode->data.x < runNode->data.x)
#ifdef ENABLE_LLM_TERMINATION_STYLE
#ifdef ENABLE_SPACE_WRAP
					|| ( IsSpace(cNode) && (cNode->data.aw == 0) && (cNode->data.x <= runNode->data.x))
#endif 
#endif 
						)
					{
						runNode = runNode->prev;
						CLIENT_ASSERT(runNode != NULL);
					}

					
					SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

				}
#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_UNICODE_IMAGE_MAPPING

#endif 
#endif 
				
				if(((runMoved == 0) && (cNode != runNode->data.gStart)))
				{
					prevRunNode = runNode;
				}
				else
				{
					CLIENT_ASSERT(runNode->prev != NULL);
					
					prevRunNode = runNode->prev;
				}

				
				lineNode->data.runEnd = prevRunNode;
#ifdef ENABLE_BIDIR
				lineNode->data.dRunEnd = lineNode->data.runEnd;
#endif 
				UPDATE_LLM_LINE(lineNode, prevRunNode);

#ifdef ENABLE_ANCHOR_RUN
				
				if((runNode->prev != NULL) && (runNode->data.deltaX != 0) && (prevRunNode == runNode->prev) && (runNode->data.line != prevRunNode->data.line))
				{
					this->penX = this->penX - (F16Dot16)(runNode->data.deltaX << 16);
				}
#endif 

				
				prevRunNode->data.width = (uint16)(RealPoint(this->penX - this->xAdvanceWidth) - prevRunNode->data.x);

				lineNode->data.width = (uint16)(lineNode->data.runEnd->data.x + lineNode->data.runEnd->data.width - lineNode->data.runStart->data.x);

				
				this->penX -= this->xAdvanceWidth;

				
				

				
				if(((reorder != InitialLayout )
#ifdef ENABLE_DELTA_LAYOUT
					&& (reorder != DeltaLayout)
#endif 					
					) && (lineNode->next != recNode->data.lEnd->next))				
				{
					lineNode = lineNode->next;
#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_SPACE_WRAP
				
				if(lineNode->data.spaceFlag)
				{
					this->unWrapSpace(lineNode);
				}
#endif 
#endif 
				}
				else
				{
					lineNode = (LineListNode*) LLMADDAFTERNODEL( lineNode, &this->lHead, &this->lTail, &recNode->data.lStart, &recNode->data.lEnd, this->lineListMemMan);
					CLIENT_ASSERT(lineNode == recNode->data.lEnd);
					this->numLineCount = (uint16)(this->numLineCount + 1);
				}

				
				lineNode->data = freshLine;

				
				lastWordNode = NULL;

				if(lineNode != this->lHead)
				{
					lineNode->data.index = (uint16)(lineNode->prev->data.index + 1);
				}

				if(cNode != runNode->data.gStart)
				{
					if(runMoved == 0)
					{
						if( (runNode != rEnd) && (cNode == runNode->next->data.gStart))
						{
							runNode = runNode->next;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
 							if((reorder == DynamicLayout) && LLM_GET_HAS_EXTENDER(runNode))
							{
								removeExtender(runNode);
							}
#endif 

							
							
							if(compareRuns(runNode, runNode->prev) == 0)
							{
								SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
							}
						}
						else
						{
							
							runNode = (RunListNode *)LLMADDAFTERNODEL(runNode, &this->runHead, &this->runTail, NULL, NULL, this->runListMemMan);
							runNode->data = freshLLMRun;

							
							copyRun(runNode, runNode->prev);
							
							
							runNode->data.ascent = this->maxAscent;
							runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);

#ifdef ENABLE_BIDIR
							
							runNode->data.dPrev = runNode->prev;
							runNode->data.dNext = runNode->next;

							runNode->prev->data.dNext = runNode;
							runNode->prev->data.dPrev = runNode->prev->prev;

							
							lineNode->data.rec = recNode;
							runNode->data.line = lineNode;
							if( (runNode->next != NULL) && (runNode->next->data.line != NULL) && (recNode == runNode->next->data.line->data.rec) )
							{
								runNode->next->data.dNext = runNode->next->next;
								runNode->next->data.dPrev = runNode;
							}

							lineNode->data.dRunStart = runNode;
							lineNode->data.dRunEnd = runNode;
#endif 

							
							runNode->data.gStart = cNode;
							runNode->data.gEnd = runNode->prev->data.gEnd;
							runNode->data.uEnd = runNode->prev->data.uEnd;

#ifdef ENABLE_BIDIR
							runNode->data.dgStart = runNode->data.gStart;
							runNode->data.dgEnd   = runNode->data.gEnd;
#endif 

							
#ifndef ENABLE_CHARACTER_DYNAMIC_COMPOSITION
							
							runNode->prev->data.uEnd = cNode->data.uLink->prev;
							runNode->data.uStart = cNode->data.uLink;
#else
							
							getMappingInfoG(cNode->prev, runNode->prev->data.uStart, runNode->prev->data.uEnd, runNode->prev->data.gStart, runNode->prev->data.gEnd, &u1, &u2, &g1, &g2);
							CLIENT_ASSERT(g2 == cNode->prev);
							runNode->prev->data.uEnd = u2;

							
							if(!GET_SYLLABLE_END(u2))
							{
								CLIENT_ASSERT(u2->next != NULL);
								SET_SYLLABLE_START(u2->next);
								SET_SYLLABLE_END(u2);
							}

							
							getMappingInfoG(cNode, u2->next, runNode->data.uEnd, g2->next, runNode->data.gEnd, &u1, &u2, &g1, &g2);
							CLIENT_ASSERT(g1 == cNode);
							runNode->data.uStart = u1;
#endif 

							
							if(runNode->prev == rEnd)
							{
								rEnd = runNode;
							}

						}
					}

					
					prevRunNode->data.gEnd = cNode->prev;
#ifdef ENABLE_BIDIR
					prevRunNode->data.dgStart = prevRunNode->data.gStart;
					prevRunNode->data.dgEnd   = prevRunNode->data.gEnd;
#endif 
				}

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_SPACE_WRAP
#ifdef ENABLE_LLM_TERMINATION_STYLE
				getMappingInfoG(lineNode->prev->data.runEnd->data.gEnd, lineNode->prev->data.runStart->data.uStart,
						prevRunNode->data.uEnd, lineNode->prev->data.runStart->data.gStart,
						prevRunNode->data.gEnd, &u1, &u2, &g1, &g2);
#endif 

				
				if(( (LLMJustified != GET_REC_ALIGNMENT(recNode)) && 
					 IsSpace(lineNode->prev->data.runEnd->data.gEnd) && 
				  (lineNode->prev->data.runStart->data.gStart != lineNode->prev->data.runEnd->data.gEnd))
#ifdef ENABLE_LLM_TERMINATION_STYLE
				  && (g1 == g2)
#endif 
				  )
				{
					this->llmSpaceWrap(lineNode->prev, prevRunNode, recNode);
				}
#endif 
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
				
				if((this->terminationRecordFlag != 0x00) && (this->mParam != NULL))
				{
					recNode->data.lEnd = lineNode->prev;
				}
#endif 

				
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				alignLineLayout(lineNode->prev, recNode, this->penX, reorder, sNode, lineHasAvRect );
				lineHasAvRect = 0;
#else
				alignLineLayout(lineNode->prev, recNode, this->penX, reorder);
#endif 


				
				if( (this->mParam)
#ifdef ENABLE_LLM_TERMINATION_STYLE
					&& (!( (this->terminationRecordFlag == 0x00) && (this->llmTerminationHeight != 0) && (this->llmTerminationCount == 0)) )
#endif 
				  )
				{
					reUpdateMParams();

					
					deleteNodes(0);
					return (this->lHead);
				}


#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				if( (checkFlag) && (reLayoutCount < 5) && (lineNode->prev->data.baseY != approxBaseY) )
				{
					reLayoutCount++;
					approxBaseY = lineNode->prev->data.baseY;
					
					lineNode = lineNode->prev;
					runNode = lineNode->data.runStart;
					cNode   = runNode->data.gStart;
					yMax = 0;
					REASSIGN_RECT_VAR;

#ifdef ENABLE_SPACE_WRAP
					if(lineNode->data.spaceFlag)
					{
						this->unWrapSpace(lineNode);
					}
#endif 
					goto RE_CALCULATE_AVOID_RECT;
				}
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
				if( (this->terminationRecordFlag == 0x00) && (this->llmTerminationHeight != 0) && (this->llmTerminationCount == 0))
				{
					

					
					terminationHeightCount = (uint32)(terminationHeightCount + lineNode->prev->data.height);

					
					if(( (terminationHeightCount) >= this->llmTerminationHeight))
					{
						LineListNode * iniLine = lineNode->prev;
						uint8 isApplied = 0x00;
						this->llmTerminationCount = (uint16)(lineCount + lineNode->prev->data.index + 1);
						this->terminationRecordFlag = 0x01;
						lineNode = lineNode->prev;
						terminationFlag = 0x00;
						if(lineNode == recNode->data.lStart)
						{
							isApplied = 0x01;
							if(recNode != this->rHead)
							{
								terminationFlag = 0x01;
								this->applyTerminationStyle(recNode->prev, recNode->prev->data.lEnd, terminationFlag);
							}
							else
							{
								
								this->applyTerminationStyle(recNode, lineNode, terminationFlag);
							}
						}

						lineNode = iniLine;
						
						if((isApplied == 0x00) && ((uint32)(lineNode->data.baseY + (lineNode->data.height - lineNode->data.ascent)) >= this->llmTerminationHeight) )
						{
							terminationFlag = 0x02;
							lineNode = lineNode->prev;
						}
#ifdef ENABLE_BIDIR
						lineNode->data.dRunEnd = lineNode->data.runEnd;
#endif 
						recNode->data.lEnd = lineNode;

						if(isApplied == 0x00)
						{
							this->applyTerminationStyle(recNode, lineNode);
						}
						else if((reorder == InitialLayout) && (terminationRecordFlag == 0x00))
						{
							this->alignLineLayout(lineNode, recNode, penX, reorder);
						}

						
						if(!this->mParam)
						{
							return lineNode;
						}
					}
				}
#endif 

				
				if(this->mParam)
				{
					reUpdateMParams();

					
					deleteNodes(0);
					return (this->lHead);
				}


				
				this->penX = 0;

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				REASSIGN_RECT_VAR
				approxBaseY = 0;
				reLayoutCount = 0;
#endif 

				
				runNode->data.x = (uint16)RealPoint(penX + 0x8000);

#ifdef ENABLE_ANCHOR_RUN
				this->penX = this->penX + (F16Dot16)(runNode->data.deltaX << 16);
#endif

				
				

#ifdef ENABLE_TABSTOP
				tabIndex = 0;
#endif 

				
				lineNode->data.runStart = runNode;
#ifdef ENABLE_BIDIR
				lineNode->data.dRunStart = lineNode->data.runStart;
#endif 
				runNode->data.line = lineNode;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_SPACE_WRAP
				
				SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
#endif 
#endif 

#ifdef ENABLE_SPACE_TRUNCATION
				
				charIndex = (uint16)getFirstNonSpace(charIndex, gArray, maxOffset);
#endif 

				if(cNode != NULL)
				{
					
					
				}
				else
				{
					
					LLMDELETENODEL(lineNode, &this->lHead, &this->lTail, &recNode->data.lStart, &recNode->data.lEnd, this->lineListMemMan);
					
					this->lastPenX = this->penX >>16;
					this->lastPenY = lTail->data.baseY;
					numLineCount = (uint16)(numLineCount - 1);
					return this->lTail;

				}
			}
			else
			{
LABEL_NEXT:
#ifdef ENABLE_DYNAMIC_RUNCHECK
				
				UPDATE_LLM_RUN(runNode, cNode);
#endif 

#ifdef ENABLE_BIDIR
				LLM_GNODE_DNEXT(cNode) = cNode->next;
				LLM_GNODE_DPREV(cNode) = cNode->prev;
#endif 

				
				cNode = cNode->next;

			}

			runMoved = 0;

		}while(cNode != runNode->data.gEnd->next );

#ifdef ENABLE_FLOATING_OBJECT
		
		if(runNode->data.objType)
		{
			
			runNode->data.width = (uint16)LLM_GNODE_GET_AW_DEVICE(runNode->data.gStart->data.aw);
		}
		else
#endif 
		{
			runNode->data.width = (uint16)(RealPoint(this->penX) - runNode->data.x);
		}

		
		UPDATE_LLM_LINE(lineNode, runNode);

#ifdef ENABLE_BIDIR
		runNode->data.dNext = runNode->next;
		runNode->data.dPrev = runNode->prev;
#endif 
		runNode = runNode->next;

		runMoved = 1;

    }while((runNode != rEnd->next) && (cNode != rEnd->data.gEnd->next));

#ifdef ENABLE_DELTA_LAYOUT
	UPDATE_RECORD_BASEY(recNode);
	if((reorder != DynamicLayout) && (reorder != DynamicJustificationLayout)  && (isDeltaLayout))
	{
		
		if((isStringEnd) || (cNode->data.uLink->data.unicode == UNICODE_LINE_BREAK_CR)
		|| (cNode->data.uLink->data.unicode == UNICODE_LINE_BREAK_LF) || (cNode->data.uLink->data.unicode == UNICODE_LINE_BREAK_NL))
		{
			break;
		} 
		lineNode->data.runEnd = rEnd;
		reorder = DeltaLayout;
		(this->*this->layoutMethodArray[this->inputFormat])(0, 0, pRemainingString, DELTA_TEXT_STRING_LENGTH, &this->uHead, &this->uTail, &this->gHead, &this->gTail, 1);
		layoutStringInternally(0, 0, 1);
	}
	else
	{
		
		break;
	} 
 } 
#endif 

	
	lineNode->data.runEnd = rEnd;
#ifdef ENABLE_BIDIR
	lineNode->data.dRunStart = lineNode->data.runStart;
	lineNode->data.dRunEnd = lineNode->data.runEnd;
#endif 

	
	lineNode->data.width = (uint16)(lineNode->data.runEnd->data.x + lineNode->data.runEnd->data.width - lineNode->data.runStart->data.x);

	
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	alignLineLayout(lineNode, recNode, this->penX, reorder, sNode, lineHasAvRect );
	lineHasAvRect = 0;
#else
	alignLineLayout(lineNode, recNode, this->penX, reorder);
#endif 

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	lineNode->data.baseY = (uint32)( lineNode->data.baseY + deltaBaseY);
	if( (checkFlag) && (reLayoutCount < 5) && (lineNode->data.baseY != approxBaseY) )
	{
		reLayoutCount++;
		deltaBaseY = 0;
		yMax = 0;
		REASSIGN_RECT_VAR;
		approxBaseY = lineNode->data.baseY;

#ifdef ENABLE_SPACE_WRAP
		if(lineNode->data.spaceFlag)
		{
			this->unWrapSpace(lineNode);
		}
#endif 

		runNode = lineNode->data.runStart;
		cNode   = runNode->data.gStart;
		goto RE_CALCULATE_AVOID_RECT;
	}
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	
	if(this->terminationRecordFlag == 0x00)
	{

		

		
		getMappingInfoG(rEnd->data.gEnd, lineNode->data.runStart->data.uStart,
						rEnd->data.uEnd, lineNode->data.runStart->data.gStart,
						rEnd->data.gEnd, &u1, &u2, &g1, &g2);

		if( (((this->llmTerminationHeight != 0) && (this->llmTerminationCount == 0) &&
			((terminationHeightCount + lineNode->data.height ) >= this->llmTerminationHeight))) ||
			( ((u2 != this->rTail->data.uEnd->prev) || (widthConstraint == 0x01)) && (this->llmTerminationCount != 0x00) && (this->llmTerminationCount == (uint16)(lineCount + lineNode->data.index + 1))) )
		{
			LineRecListNode * rNode = recNode;
			LineListNode * tlineNode = lineNode;

			if(this->llmTerminationCount == 0x00)
			{
				terminationFlag = 0x00;
				if(tlineNode != recNode->data.lStart)
				{
					terminationFlag = 0x02;
					tlineNode = lineNode->prev;
				}
				else
				{
					if(rNode != this->rHead)
					{
						terminationFlag = 0x01;
						rNode = recNode->prev;
					}
					tlineNode = rNode->data.lEnd;
				}
			}

			
			if((terminationFlag != 0x00) || (this->llmTerminationCount != 0x00))
			{
				this->applyTerminationStyle(rNode, tlineNode, terminationFlag);
			}
		}
	}
#endif 

	if(this->mParam)
	{
		
		reUpdateMParams();

		
		deleteNodes(0);

		return (this->lHead);
	}

#ifdef ENABLE_DYNAMIC_RUNCHANGE	
	if(reorder == DynamicLayout)
	{
		LineListNode * initLineNode;

		if(recNode != this->rTail)
		{
			initLineNode = recNode->next->data.lStart->prev;
		}
		else
		{
			initLineNode = this->lTail;
		}

		 if(lineNode != initLineNode)
		 {
			 do
			 {
				 initLineNode = initLineNode->prev;

				 LLMDELETENODEL(initLineNode->next, &lHead, &lTail, &recNode->data.lStart, &recNode->data.lEnd, this->lineListMemMan);
				 this->numLineCount = (uint16)(this->numLineCount - 1);

			 }while(initLineNode != lineNode);
		 }

				 
		CLIENT_ASSERT(lineNode == recNode->data.lEnd);
		
		
	}
#endif 
	this->lastPenX = this->penX >>16;
	this->lastPenY = lTail->data.baseY;

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	recNode->data.maxX = (int16)((maxX + 0x8000) >> 16);
	recNode->data.minX = (int16)((minX + 0x8000) >> 16);
#endif 
	return lineNode;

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
			CLIENT_ASSERT(args != NULL);
			
			this->lineBreakCallback = (LLMLineBreakCallback *)args;
		}
#endif 

		case LLMNoExtender:
		case LLMWordExtender:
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
			CLIENT_ASSERT(args != NULL);
			this->extenderVal.unicode = *((uint16 *)args);
			break;
		}
	}

	
	if( (this->fontInst.scaler != NULL ) && ((this->extenderVal.extender == LLMHyphenExtender) || (this->extenderVal.extender == LLMUserExtender)))
	{
		updateExtender();
	}

}

void
LLManager :: renderLayoutLine(register LayoutLine *layoutLine)
{
	RunListNode * runNode;

	
	CLIENT_ASSERT((layoutLine->width != 0) && (layoutLine->rec != NULL));


	runNode = LLM_LINE_START_DRUN(layoutLine);

	do
	{
		
		
		
		RESET_FILTER();
		SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

#ifdef ENABLE_LLM_EXTENSION
		this->fontStyle &= ~LLMMaxFontStyles;
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
		if(this->foreColor != runNode->data.fColor)
		{
			this->setForeGroundColor((uint8)LLM_GET_R(runNode->data.fColor),
				                     (uint8)LLM_GET_G(runNode->data.fColor),
									 (uint8)LLM_GET_B(runNode->data.fColor));
		}

		if(this->backColor != runNode->data.bColor)
		{
			this->setBackGroundColor((uint8)LLM_GET_R(runNode->data.bColor),
				                     (uint8)LLM_GET_G(runNode->data.bColor),
									 (uint8)LLM_GET_B(runNode->data.bColor));
		}

		if(this->backColor != LLM_GET_COLOR(0xFF, 0xFF, 0xFF))
		{

#ifndef ENABLE_EXACT_RUN_METRICS_FOR_BACKCOLOR
			clearArea((int32)(layoutLine->x  + runNode->data.x),
				      (int32)(layoutLine->baseY - runNode->data.ascent + 1),
				      (int32)(layoutLine->x  + runNode->data.x + runNode->data.width - 1),
					  (int32)(layoutLine->baseY - runNode->data.ascent + runNode->data.height - 1));
#else
			clearArea((int32)(layoutLine->x  + runNode->data.x),
				      (int32)(layoutLine->baseY - runNode->data.line->data.ascent + 1),
				      (int32)(layoutLine->x  + runNode->data.x + runNode->data.width - 1),
					  (int32)(layoutLine->baseY - runNode->data.line->data.ascent + runNode->data.line->data.height ));
#endif 

		}
#endif 

		
		renderRun (runNode);

		runNode = LLM_RUN_DNEXT(runNode);

	} while(runNode != LLM_RUN_DNEXT(LLM_LINE_END_DRUN(layoutLine)));

}

void
LLManager::renderRun (RunListNode * runNode)
{
	register GidListNode * cNode;
	register GidListNode * cEnd;
	register int32 lineX = runNode->data.line->data.x;
	register int32 lineY = runNode->data.line->data.baseY;

#ifdef ENABLE_RUN_ANTIALIASED
#ifndef LLM_COLOR_FORMAT_MONO
	if(runNode->data.aliasingMode != this->aliasMode)
	{
		this->setAntialiasMode((LLMAlias)runNode->data.aliasingMode);
	}
#endif 
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_COLORBORDERS
	if(this->fontStyle  & LLMFontBordered)
	{
		if(runNode->data.borderColor != LLM_GET_COLOR(this->outR,this->outG, this->outB))
		{
			this->outR = (uint8)LLM_GET_R(runNode->data.borderColor);
			this->outG = (uint8)LLM_GET_G(runNode->data.borderColor);
			this->outB = (uint8)LLM_GET_B(runNode->data.borderColor);

			this->filterParam.borderParams.borderR = this->outR;
			this->filterParam.borderParams.borderG = this->outG;
			this->filterParam.borderParams.borderB = this->outB;
		}

		
		LLM_FLUSH_CACHE;
	}
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	if((this->fontStyle  & LLMFontLeftShadowed) || (this->fontStyle  & LLMFontRightShadowed) )
	{
		if(runNode->data.shadowColor != LLM_GET_COLOR(this->shadowR,this->shadowG, this->shadowB))
		{
			this->shadowR = (uint8)LLM_GET_R(runNode->data.shadowColor);
			this->shadowG = (uint8)LLM_GET_G(runNode->data.shadowColor);
			this->shadowB = (uint8)LLM_GET_B(runNode->data.shadowColor);

			this->filterParam.tvfilterParams.borderR = this->shadowR;
			this->filterParam.tvfilterParams.borderG = this->shadowG;
			this->filterParam.tvfilterParams.borderB = this->shadowB;
		}

		
		LLM_FLUSH_CACHE;
	}
#endif 
#endif 

	cNode = LLM_RUN_START_DGNODE(runNode);
	cEnd = LLM_GNODE_DNEXT(LLM_RUN_END_DGNODE(runNode));

	do
	{
#ifdef ENABLE_CHAR_TRANSFORMATION
		if(this->glyphTransMatType == 0x03)
		{
			
			this->penX = (lineX + (F16Dot16)cNode->data.x) << 16;
		}
		else
#endif 
		{
			this->penX = (lineX + (F16Dot16)cNode->data.x + (F16Dot16)cNode->data.fLeft) << 16;
		} 

		this->penY = (lineY - (F16Dot16)cNode->data.ascent + 1) << 16;

		this->penX = (int32)(RealPoint(penX));
		this->penY = (int32)(RealPoint(penY));

		
#ifdef ENABLE_CUSTOMRUN
		if(runNode->data.objType == 0)
#endif 
		{	
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
			if(cNode->data.gid != UNICODE_FORMATTING_CHAR)
#endif 
			{
				
				LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, cNode->data.fracX, cNode->data.fracY);

				RENDER_GLYPH(this->penX, this->penY);
			}
		}
#ifdef ENABLE_CUSTOMRUN
		else
		{
			this->customDrawMethod(this->penX ,this->penY ,runNode->data.imageIndex,runNode->data.objType,this->imgArgs);
		}
#endif 

		cNode = LLM_GNODE_DNEXT(cNode);

    } while(cNode != cEnd);

#ifndef USE_FF_LINE_FILTER
	if((DOES_RUN_NEED_POSTPROCESS(runNode))
#ifdef ENABLE_CUSTOMRUN
		&& (runNode->data.objType == 0)
#endif 
		)
	{
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_LINES_STYLES
		this->lineStyleFlag = runNode->data.lineStyle;
#endif 
#ifdef ENABLE_LINE_COLOR
		this->lineColorArray[0] = runNode->data.lineColorArray[0];
		this->lineColorArray[1] = runNode->data.lineColorArray[1];
		this->lineColorArray[2] = runNode->data.lineColorArray[2];		
#endif 		
#endif 
		postProcessRun(runNode);
	}
#endif 

}


void
LLManager::setPropsAndRenderRun (RunListNode * runNode)
{
	SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
	renderRun(runNode);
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

void
LLManager::setOrigin(int x, int y)
{
	CLIENT_ASSERT( (x >= 0) && (y >= 0));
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

void
LLManager::alignLineLayout(LineListNode * lineNode, LineRecListNode * recNode, F16Dot16 posX, int reorder
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
						,LLMAvoidRect * avRect, uint8 lineHasAvRect
#endif 
						   )
{
	
	
	
	register uint16 spaceLeft;
	LayoutLine * line = &lineNode->data;
	int extraSpace = 0;
	uint16 recLineAlignment = GET_REC_ALIGNMENT(recNode);

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	GidListNode * gStartAV = NULL;
	GidListNode * gEndAV   = NULL;
#ifdef ENABLE_SPACE_WRAP
	GidListNode * gTempAV  = NULL;
	uint16 avSpace = 0;
#endif 
#endif 

#ifndef ENABLE_DYNAMIC_RUNCHANGE
	UNUSED(reorder);
#endif 
	lineNode->data.rec = recNode;

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	if((lineHasAvRect)  && (recLineAlignment != LLMLeftAligned))
	{
		this->getFirstLastGlyph(lineNode, avRect, &gEndAV, &gStartAV);
	}
#endif 

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.runStart->data.gStart != NULL)
	{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		if(avRect != NULL)
		{
			if(  (recLineAlignment != LLMJustified) && (recLineAlignment != LLMLeftAligned))
			{
				if( (this->avExtender == LLMWordExtender) && (gStartAV != NULL))
				{
					this->llmSpaceWrap(lineNode, lineNode->data.runEnd, recNode, gStartAV, NULL, &avSpace);
				}

				if(gEndAV != NULL)
				{
					this->penX = posX;
					this->llmSpaceWrap(lineNode, lineNode->data.runEnd, recNode, NULL , gEndAV);
					posX = this->penX;
				}
			}
		}
		else
#endif 
		{
			if( (recLineAlignment != LLMJustified) && (recLineAlignment != LLMLeftAligned))
			{
#ifdef ENABLE_LLM_TERMINATION_STYLE
				getMappingInfoG(lineNode->data.runEnd->data.gEnd, lineNode->data.runStart->data.uStart,
					lineNode->data.runEnd->data.uEnd, lineNode->data.runStart->data.gStart,
					lineNode->data.runEnd->data.gEnd, &u1, &u2, &g1, &g2);
#endif 

				if(( IsSpace(lineNode->data.runEnd->data.gEnd) && 
					(lineNode->data.runStart->data.gStart != lineNode->data.runEnd->data.gEnd))
#ifdef ENABLE_LLM_TERMINATION_STYLE
					&& (g1 == g2)
#endif 
					)
				{
					this->penX = posX;
					this->llmSpaceWrap(lineNode, lineNode->data.runEnd, recNode);
					posX = this->penX;
				}
			}
		}
	}
#endif 

	if(lineNode == recNode->data.lStart)
	{
		
		extraSpace = GET_REC_FIRSTINDENT(recNode) - GET_REC_LEFTINDENT(recNode);
	}

	
	spaceLeft = (uint16)(this->logicalWidth - RealPoint(posX) - (GET_REC_INDENTSPACE(recNode) + extraSpace));

	
	CLIENT_ASSERT(line->width == (uint16)RealPoint(posX));

	if(recLineAlignment == LLMLeftAligned)
	{
		line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);
	}
	else if(recLineAlignment == LLMRightAligned)
	{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		if(lineHasAvRect)
		{
#ifdef ENABLE_SPACE_WRAP
			if(  (gEndAV != NULL))
			{
				if( (gEndAV->data.x + spaceLeft) < avRect->data.xCo)
				{
					gTempAV = gEndAV;
					while( (gTempAV->data.x + spaceLeft) < avRect->data.xCo)
					{
						gTempAV->data.x = (uint16)(gTempAV->data.x + (avRect->data.xCo - gTempAV->data.x) + 1);
						gTempAV = gTempAV->next;
					}
				}

				gTempAV = gEndAV;
				while(gTempAV != lineNode->data.runEnd->data.gEnd->next)
				{
					gTempAV->data.x = (uint16)(gTempAV->data.x + spaceLeft);
					gTempAV = gTempAV->next;
				}
			}
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);

			if( (this->avExtender == LLMWordExtender) && (gStartAV != NULL))
			{
				
				if(gStartAV->prev != NULL)
				{
					avSpace = (uint16)(avRect->data.xCo - (gStartAV->prev->data.x + gStartAV->prev->data.aw + this->startX));
				}
				else
				{
					avSpace = (uint16)(avRect->data.xCo - this->startX - avSpace);
				}
				gTempAV = gStartAV;
				gTempAV = lineNode->data.runStart->data.gStart;
				while(gTempAV != gStartAV->next)
				{
					gTempAV->data.x = (uint16)(gTempAV->data.x + avSpace);
					gTempAV = gTempAV->next;
				}
			}
#else
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);
#endif 
		}
		else if(avRect != NULL)
		{
			
			line->x = (uint16)(avRect->data.xCo - GET_REC_RIGHTINDENT(recNode) - line->width);
		}
		else
#endif 
		{
			line->x = (uint16)(this->logicalWidth - GET_REC_RIGHTINDENT(recNode) - line->width);
		}
	}
	else if(recLineAlignment == LLMCenterAligned)
	{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		if(lineHasAvRect)
		{
#ifdef ENABLE_SPACE_WRAP
			if( (this->avExtender == LLMWordExtender) && (gEndAV != NULL))
			{
				gTempAV = gEndAV;
				while(gTempAV != lineNode->data.runEnd->data.gEnd->next)
				{
					gTempAV->data.x = (uint16)(gTempAV->data.x + extraSpace + (spaceLeft >> 1));
					gTempAV = gTempAV->next;
				}
			}
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);

			if( (this->avExtender == LLMWordExtender) && (gStartAV != NULL))
			{
				
				if(gStartAV->prev != NULL)
				{
					avSpace = (uint16)(avRect->data.xCo - (gStartAV->prev->data.x + gStartAV->prev->data.aw) - this->startX - avSpace);
				}
				else
				{
					avSpace = (uint16)(avRect->data.xCo - this->startX - avSpace);
				}
				gTempAV = lineNode->data.runStart->data.gStart;
				while(gTempAV != gStartAV->next)
				{
					gTempAV->data.x = (uint16)(gTempAV->data.x + avSpace);
					gTempAV = gTempAV->next;
				}
			}
#else
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);
#endif 
		}
		else if(avRect != NULL)
		{
			
			line->x = (uint16)(avRect->data.xCo - GET_REC_RIGHTINDENT(recNode) - line->width);
		}
		else
#endif 
		{
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace + (spaceLeft >> 1));
		}
	}
	else if(recLineAlignment == LLMJustified)
	{
		
#ifdef ENABLE_OTF_JSTF
		if(fontInst.isOTFJstfEnabled)
		{
			this->justifyLine(line, this->logicalWidth - (recNode->data.leftIndent + recNode->data.rightIndent ) - extraSpace + 1);
		}
#endif 

		line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace);

		
		if((line->numWords > 1) && (lineNode != recNode->data.lEnd)
#ifdef ENABLE_DYNAMIC_RUNCHANGE
			
			&& ((reorder == InitialLayout) || ( LLM_LINE_END_DRUN(line)->data.uEnd->next != recNode->data.uEnd))
#endif 
			)
		{
#ifndef ENABLE_ACCURATE_DYNAMIC_METRICS
			
			F16Dot16 incSpace = 0;
#endif 
			int numWords = line->numWords;
			RunListNode * runNode;
			GidListNode * gNode;
			F16Dot16 myPenX = 0;
			GidListNode * gStart;
			GidListNode * gEnd;
			F16Dot16 justSpace;

#ifdef ENABLE_SPACE_WRAP
			uint16 spaceWidth = 0;
#endif 

			
			GidListNode * pEnd = LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(line));

#ifdef ENABLE_SPACE_WRAP
			GidListNode * tmpNode = LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(line));
			GidListNode * endNode = LLM_GNODE_DPREV(LLM_RUN_START_DGNODE(LLM_LINE_START_DRUN(line)));
			
			RunListNode * tempRunNode = LLM_LINE_END_DRUN(line);

			
#ifdef ENABLE_LLM_TERMINATION_STYLE
			getMappingInfoG(tmpNode, line->runStart->data.uStart,
						line->runEnd->data.uEnd, line->runStart->data.gStart,
						line->runEnd->data.gEnd, &u1, &u2, &g1, &g2);
#endif 

			while((tmpNode != endNode) && IsSpace(tmpNode)  
#ifdef ENABLE_LLM_TERMINATION_STYLE
				&& (g1 == g2)
#endif 
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
				&& (line->runEnd->data.objType == 0)
#endif 
				)
			{
				spaceWidth = (uint16)(spaceWidth + LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw));
				
				
				if((tmpNode == LLM_RUN_START_DGNODE(tempRunNode)) && (IsSpace(LLM_GNODE_DPREV(tmpNode))))
				{
					tempRunNode = LLM_RUN_DPREV(tempRunNode);
				}
				tmpNode = LLM_GNODE_DPREV(tmpNode);
			}

			
			
			
			if((this->extenderVal.extender == (uint8)LLMWordExtender) 
				|| ((line->runEnd->data.flag1 == 0) && (this->extenderVal.extender != LLMNoExtender)) )
			{
				justSpace = ((F16Dot16)(spaceLeft + spaceWidth) << 16) / (line->numWords - 1);
			}
			else
			{
				justSpace = ((F16Dot16)(spaceLeft + spaceWidth) << 16) / (line->numWords);
			}
#else
			
			justSpace = ((F16Dot16)(spaceLeft) << 16) / (line->numWords);
#endif 

			gStart = LLM_RUN_START_DGNODE(LLM_LINE_START_DRUN(line));
			myPenX = (F16Dot16)(((F16Dot16)gStart->data.x) << 16);

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
			if(gEndAV != NULL)
			{
				myPenX = (F16Dot16)(gEndAV->data.x << 16);
			}
#endif 

			runNode = LLM_LINE_START_DRUN(line); 
			SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

			while(runNode != LLM_RUN_DNEXT(LLM_LINE_END_DRUN(line)))
			{
				gNode = LLM_RUN_START_DGNODE(runNode);
				gEnd  = LLM_RUN_END_DGNODE(runNode);

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				if((gEndAV != NULL) && (runNode == lineNode->data.runStart))
				{
					gNode = gEndAV;
				}
#endif 

				while(gNode != LLM_GNODE_DNEXT(gEnd))
				{
					gNode->data.x = (uint16)((myPenX + 0x8000) >> 16);

#ifdef ENABLE_LLM_TERMINATION_STYLE
					getMappingInfoG(LLM_GNODE_DNEXT(gNode), line->runStart->data.uStart,
						line->runEnd->data.uEnd, line->runStart->data.gStart,
						line->runEnd->data.gEnd, &u1, &u2, &g1, &g2);
#endif 

					
					if((gNode != pEnd) && !IsSpace(gNode) && IsSpace(LLM_GNODE_DNEXT(gNode))
#ifdef ENABLE_LLM_TERMINATION_STYLE
						&& (g1 == g2)
#endif 
#ifdef ENABLE_CUSTOMRUN
						&& (runNode->data.objType == 0)
#endif 
						)
					{
						CLIENT_ASSERT(numWords > 0);
						numWords --;
						
						this->LLM_RENDER_GLYPH_INTERNALLY(LLM_GNODE_DNEXT(gNode)->data.gid, 0, 0);
						LLM_GNODE_DNEXT(gNode)->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
#ifdef ENABLE_INTERCHAR_SPACING
						LLM_GNODE_DNEXT(gNode)->data.aw = (LLM_AW_TYPE)(LLM_GNODE_DNEXT(gNode)->data.aw + GET_FIXED_INTERCHARSPACE(this->interCharSpace));
#endif 

#ifndef ENABLE_ACCURATE_DYNAMIC_METRICS
                        /*For fixing the Coverity Warning - Unintended sign extension */
                        #ifdef ENABLE_LP64_SUPPORT
						(LLM_GNODE_DNEXT(gNode))->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL( (LLM_GNODE_GET_AW_REAL((uint32_t)(LLM_GNODE_DNEXT(gNode))->data.aw) + (justSpace + incSpace)) );
						#else
						(LLM_GNODE_DNEXT(gNode))->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL( (LLM_GNODE_GET_AW_REAL((LLM_GNODE_DNEXT(gNode))->data.aw) + (justSpace + incSpace)) );
						#endif
						incSpace = (justSpace + incSpace) & 0xFFFF;
#else
						(LLM_GNODE_DNEXT(gNode))->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(LLM_GNODE_GET_AW_REAL((LLM_GNODE_DNEXT(gNode))->data.aw) + (justSpace));
#endif 
					}

					
#ifdef ENABLE_CUSTOMRUN
					if(runNode->data.objType != 0)
					{
						myPenX = myPenX + (F16Dot16)(runNode->data.width << 16) + justSpace;
#ifndef ENABLE_ACCURATE_DYNAMIC_METRICS
						myPenX = myPenX + incSpace;
						incSpace = (justSpace + incSpace) & 0xFFFF;
#endif 
					}
					else
#endif 
					{
#ifdef ENABLE_LP64_SUPPORT
						myPenX = (F16Dot16)(myPenX + (int32_t)LLM_GNODE_GET_AW_REAL((uint16)gNode->data.aw));
#else
						myPenX = (F16Dot16)(myPenX + LLM_GNODE_GET_AW_REAL(gNode->data.aw));
#endif
					}
					gNode = LLM_GNODE_DNEXT(gNode);

				}

				
				
#ifdef ENABLE_ANCHOR_RUN
				runNode->data.x = (uint16)(LLM_RUN_START_DGNODE(runNode)->data.x - runNode->data.deltaX);
#else
				runNode->data.x = LLM_RUN_START_DGNODE(runNode)->data.x;
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
				getMappingInfoG(LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(line)), line->runStart->data.uStart,
								line->runEnd->data.uEnd, line->runStart->data.gStart,
								line->runEnd->data.gEnd, &u1, &u2, &g1, &g2);
#endif 

#ifdef ENABLE_SPACE_WRAP
				
				if((runNode == LLM_LINE_END_DRUN(line)) && IsSpace(LLM_RUN_END_DGNODE(runNode))
#ifdef ENABLE_LLM_TERMINATION_STYLE
					&& (g1 == g2)
#endif 
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
					&& (runNode->data.objType == 0)
#endif 
					)
				{
					uint16 xCo = GET_REC_LEFTINDENT(recNode);

					if((tmpNode != endNode))
					{
						xCo = (uint16)(tmpNode->data.x + LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw));
					}
					
					tmpNode = LLM_GNODE_DNEXT(tmpNode);
					while( (IsSpace(tmpNode)) && (tmpNode != LLM_GNODE_DNEXT(LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(line)))) )
					{
						tempRunNode->data.width = (uint16)(tempRunNode->data.width - LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw));
						tmpNode->data.aw = 0;
						tmpNode->data.x = xCo;

						
						if(tmpNode == LLM_RUN_START_DGNODE(tempRunNode))
						{
							tempRunNode->data.x = xCo;
						}

						if(tmpNode == LLM_RUN_END_DGNODE(tempRunNode))
						{
							tempRunNode = LLM_RUN_DNEXT(tempRunNode);
						}
						tmpNode = LLM_GNODE_DNEXT(tmpNode);
					}
					line->spaceFlag = 1;
				}
#endif 

				
				runNode->data.width = (uint16)(LLM_RUN_END_DGNODE(runNode)->data.x + LLM_GNODE_GET_AW_DEVICE(LLM_RUN_END_DGNODE(runNode)->data.aw) - 
					                           LLM_RUN_START_DGNODE(runNode)->data.x 
#ifdef ENABLE_ANCHOR_RUN
											   
											   + runNode->data.deltaX
#endif 
											   );
				runNode = LLM_RUN_DNEXT(runNode);
				SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

				
#ifdef ENABLE_ANCHOR_RUN
				if(runNode != NULL)
				{
					myPenX = (F16Dot16)(myPenX + (F16Dot16)(((F16Dot16)runNode->data.deltaX) << 16));
				}
#endif 

			}

			
			line->width = (uint16)(LLM_LINE_END_DRUN(line)->data.x + LLM_LINE_END_DRUN(line)->data.width - LLM_LINE_START_DRUN(line)->data.x);
			CLIENT_ASSERT(line->width <= (uint16)(this->logicalWidth - GET_REC_RIGHTINDENT(recNode) - line->x));
		}
		else
		{
			
			line->width = (uint16)((uint16)RealPoint(posX) );
		}
	}

	
	
	if(line->runStart->data.gStart == NULL)
	{
		line->width = 0;
	}

	
	if(recNode->data.x > lineNode->data.x)
	{
		recNode->data.x = lineNode->data.x;
	}

	if((recNode->data.x + recNode->data.width) < (lineNode->data.x + lineNode->data.width))
	{
		recNode->data.width = (uint16)(lineNode->data.x + lineNode->data.width - recNode->data.x);
	}

	LLM_CALCULATE_LINE_BASEY(lineNode, recNode)

	
	if(lineNode == recNode->data.lEnd)
	{
		UPDATE_RECORD_BASEY(recNode);
	}

}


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


void
LLManager::DeleteCallbacks()
{

	int i;

	for(i = 0; i < 3; i++)
	{
		if(this->callbacks[i])
		{
			this->callbacks[i]->LLMCallbackDtor();
			tsi_DeAllocMem(this->commonMemObject, this->callbacks[i]);

		}

	}

}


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

void
LLManager::renderGlyphID(uint16 glyphID)
{

	
	LLM_RENDER_GLYPH_INTERNALLY(glyphID, 0, 0);

	
	if(this->callbacks[EventMultipleGlyph] != NULL)
	{
		this->callbacks[EventMultipleGlyph]->origX = 0;
		this->callbacks[EventMultipleGlyph]->origY = 0;
		this->callbacks[EventMultipleGlyph]->flag = 0;

		this->callbacks[EventMultipleGlyph]->call();

	}

}

#ifdef ENABLE_MANUAL_POSITIONING
void
LLManager::reposNodeMetrics( GidListNode * cNode, RunListNode * runNode)
{
	
	cNode->data.aw = 0;

	
	GidListNode * gNode = cNode->prev;

	
	while((gNode != runNode->data.gStart) && (gNode->data.relData > LpBase))
	{
		gNode = gNode->prev;
	}

	if(gNode != runNode->data.gStart->prev)
	{
		switch(cNode->data.relData)
		{
			case LpPlaceAboveLeft:
			case LpPlaceTopLeft:
			case LpPlaceBelowLeft:
				cNode->data.fLeft = (int16)(-(LLM_GNODE_GET_AW_DEVICE(gNode->data.aw) - gNode->data.fLeft));
				break;

			case LpPlaceAboveRight:
			case LpPlaceTopRight:
			case LpPlaceBelowRight:
				cNode->data.fLeft = (int16)(-(LLM_GNODE_GET_AW_DEVICE(gNode->data.aw) - gNode->data.fLeft - gNode->data.width + cNode->data.width));
				break;

			case LpPlaceAboveMid:
			case LpPlaceTopMid:
			case LpPlaceBelowMid:
				cNode->data.fLeft = (int16)(-((LLM_GNODE_GET_AW_DEVICE(gNode->data.aw) - gNode->data.fLeft) - ((gNode->data.width - cNode->data.width) >> 1)));
				break;

		}

		
		if(cNode->data.relData < LpPlaceBelowLeft)
		{
			
			if((cNode->data.relData > LpPlaceAboveMid) && (gNode->next != cNode))
			{
				
				gNode = gNode->next;
				CLIENT_ASSERT(gNode->data.relData > LpBase);
			}

			
			cNode->data.ascent = (int16)(gNode->data.ascent + cNode->data.height + 1);
		}
		else
		{
			if(gNode->data.height > gNode->data.ascent)
			{
				cNode->data.ascent = (int16)(gNode->data.ascent - gNode->data.height - 1);
			}
			else
			{
				cNode->data.ascent = (int16)(-1);
			}
		}
	}
}
#endif 

void
LLManager::setFilterParamValues()
{
#ifndef ENABLE_BOLD_OUTLINEFILTER
	
	this->filterParam.boldParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) * this->boldPercent)/100;

	if(this->filterParam.boldParams.dX == 0)
	{
		this->filterParam.boldParams.dX = 1;
	}

	this->filterParam.boldParams.greyScaleLevel = this->greyScaleLevel;
#endif 

#ifdef USE_FF_LINE_FILTER
	this->filterParam.lineParams.greyScaleLevel = this->greyScaleLevel;
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
#ifdef ENABLE_T2K_TV_EFFECTS
	
	if(this->filterParam.tvfilterParams.selector > 3)
	{
		
		this->filterParam.tvfilterParams.dX = this->shadowWidth;
		this->filterParam.tvfilterParams.dY = this->shadowWidth;
	}
	else
	{
		this->filterParam.tvfilterParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) >> 4);

		if(this->filterParam.tvfilterParams.dX <= 1)
		{
			this->filterParam.tvfilterParams.dX = 1;
		}
		else
		{
			this->filterParam.tvfilterParams.dX = 2;
		}

		
		this->filterParam.tvfilterParams.dY = this->filterParam.tvfilterParams.dX;
	}

	this->filterParam.tvfilterParams.greyScaleLevel = this->greyScaleLevel;
#endif 

#ifdef ENABLE_COLORBORDERS
	

	if( this->borderWidth != 0)
	{
		this->filterParam.borderParams.dX = this->borderWidth;
	}
	else
	{
		this->filterParam.borderParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) >> 4);

		if(this->filterParam.borderParams.dX <= 1)
		{
			this->filterParam.borderParams.dX = 1;
		}
		else
		{
			this->filterParam.borderParams.dX = 2;
		}
	}


	
	this->filterParam.borderParams.dY = this->filterParam.borderParams.dX;

	this->filterParam.borderParams.greyScaleLevel = this->greyScaleLevel;
#endif 
#endif 

#ifdef ENABLE_OUTLINEFILTER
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

	
#endif 

#ifdef ENABLE_GLOWFILTER
	this->filterParam.glowParams.greyScaleLevel = this->greyScaleLevel;
#endif 

}


void
LLManager:: postProcessRun(RunListNode *runNode)
{
	register uint16 thickness ;
	register LineListNode * lineNode = runNode->data.line;
#ifdef ENABLE_LINES_STYLES
	register uint16 lineGap ;
	register LLMLineStyle lineStyle;
#endif 
	register uint16 index ;
	 uint16 baseArray[3];
	int i;
	uint16 x = (uint16)(lineNode->data.x + runNode->data.x);
	uint16 width = runNode->data.width;
#ifdef ENABLE_LINES_STYLES
	static const LLMLineType lineTypeArray[3] = { LLMUnderline, LLMStrikethru, LLMOverline };
#endif 

#ifdef ENABLE_RUNTIME_METRICSCHECK
	if(lineNode->data.underLineThickness < (uint16)(fontInst.scaler->yUnderlineThickness >> 16))
	{
		lineNode->data.underLineThickness = (uint16)(fontInst.scaler->yUnderlineThickness >> 16);
	}
	thickness = lineNode->data.underLineThickness;
#else
	thickness = (uint16)(fontInst.scaler->yUnderlineThickness >> 16);
#endif 

#ifdef ENABLE_RUNTIME_METRICSCHECK
	
	if((thickness == 0) || (thickness >= (runNode->data.height >> 1)))
	{
		
		if((fontInst.font->head == NULL) || (LLM_GET_INT_FONTSIZE(runNode->data.size) >= fontInst.font->head->lowestRecPPEM))
		{
			thickness = (uint16)((runNode->data.ascent + 5)/ 10);
		}
		else
		{
			thickness = 2;
		}
	}

	if(lineNode->data.underLineThickness < thickness)
	{
		lineNode->data.underLineThickness = thickness;
	}

	
	if(fontInst.scaler->yUnderlinePosition == 0)
	{
		baseArray[0] = (uint16)(lineNode->data.baseY + this->underLineMaxDescent);
#ifdef ENABLE_EXTRA_RUN_PROPS
		baseArray[0] = (uint16)(baseArray[0] - (runNode->data.deltaY));
#endif 
	}
#else
	if((thickness == 0) || (thickness >= (runNode->data.height >> 1)))
	{
		thickness = 1;
	}
#endif 

#ifndef ENABLE_RUNTIME_METRICSCHECK
	baseArray[0] = (uint16)(lineNode->data.baseY - (fontInst.scaler->yUnderlinePosition >> 16));
#else
	baseArray[0] = (uint16)(lineNode->data.baseY - lineNode->data.underLinePos);

	
	if(lineNode->data.underLinePos < -(((thickness << 1) + 3) + 2))
	{
		lineNode->data.underLinePos = (int16)(-((thickness << 1) + 3));
		baseArray[0] = (uint16)(lineNode->data.baseY - lineNode->data.underLinePos);
	}
#endif 
	baseArray[1] = (uint16)(lineNode->data.baseY - (runNode->data.ascent >> 2));
	baseArray[2] = (uint16)(lineNode->data.baseY - runNode->data.ascent + 1);

#ifdef ENABLE_EXTRA_RUN_PROPS
	baseArray[0] = (uint16)(baseArray[0] - (runNode->data.deltaY));
	baseArray[1] = (uint16)(baseArray[1] - (runNode->data.deltaY ));
	baseArray[2] = (uint16)(baseArray[2] - (runNode->data.deltaY >> 4) );
#endif 

#ifdef ENABLE_LINES_STYLES
	if(thickness < 2)
	{
		lineGap =  1;
	}
	else
	{
		lineGap = (uint16)(thickness >> 1);
	}
#endif 

	for(i = 0; i < 3; i++)
	{
		if(this->fontStyle & lineStyleArray[i])
		{
#ifdef ENABLE_LINES_STYLES
			lineStyle = LLM_GET_LINE_LINESTYLE(this->lineStyleFlag, lineTypeArray[i]);

			if(LLMLineStyleDouble != lineStyle)
			{
#endif 
				
				if(this->callbacks[EventRender] == NULL)
				{
					for(index = 0; index < thickness; index ++)
					{
#ifdef ENABLE_LINES_STYLES
#ifndef ENABLE_LINE_COLOR
						DRAW_H_LINE((uint16)(baseArray[i] + index), x, width, this->foreGroundR, this->foreGroundG, this->foreGroundB, lineStyle != LLMLineStyleSingle);
#else
						DRAW_H_LINE((uint16)(baseArray[i] + index), x, width, (uint8)LLM_GET_R(this->lineColorArray[i]), (uint8)LLM_GET_G(this->lineColorArray[i]), (uint8)LLM_GET_B(this->lineColorArray[i]), lineStyle != LLMLineStyleSingle);
#endif 
#else
#ifndef ENABLE_LINE_COLOR
						DRAW_H_LINE((uint16)(baseArray[i] + index), x, width, this->foreGroundR, this->foreGroundG, this->foreGroundB, 0);
#else
						DRAW_H_LINE((uint16)(baseArray[i] + index), x, width, (uint8)LLM_GET_R(this->lineColorArray[i]), (uint8)LLM_GET_G(this->lineColorArray[i]), (uint8)LLM_GET_B(this->lineColorArray[i]), 0);
#endif 
#endif 
					}
				}
				else
				{
					this->callbacks[EventRender]->origX = x;
					this->callbacks[EventRender]->origY = baseArray[i];
					this->callbacks[EventRender]->width = width;
					this->callbacks[EventRender]->thickness = thickness;
					this->callbacks[EventRender]->flag = (uint8)(lineTypeArray[i]);
					this->callbacks[EventRender]->call();
				}
#ifdef ENABLE_LINES_STYLES
			}
			else
			{
				
				if(this->callbacks[EventRender] == NULL)
				{
					for(index = 0; index < thickness; index ++)
					{
#ifndef ENABLE_LINE_COLOR
						DRAW_H_LINE((uint16)(baseArray[i] - thickness - lineGap + index), x, width, this->foreGroundR, this->foreGroundG, this->foreGroundB, 0);
						DRAW_H_LINE((uint16)(baseArray[i] + thickness - lineGap + index), x, width, this->foreGroundR, this->foreGroundG, this->foreGroundB, 0);
#else
						DRAW_H_LINE((uint16)(baseArray[i] - thickness - lineGap + index), x, width, (uint8)LLM_GET_R(this->lineColorArray[i]), (uint8)LLM_GET_G(this->lineColorArray[i]), (uint8)LLM_GET_B(this->lineColorArray[i]), 0);
						DRAW_H_LINE((uint16)(baseArray[i] + thickness - lineGap + index), x, width, (uint8)LLM_GET_R(this->lineColorArray[i]), (uint8)LLM_GET_G(this->lineColorArray[i]), (uint8)LLM_GET_B(this->lineColorArray[i]), 0);
#endif 
					}
				}
				else
				{
					
					this->callbacks[EventRender]->origX = x;
					this->callbacks[EventRender]->width = width;
					this->callbacks[EventRender]->thickness = thickness;
					this->callbacks[EventRender]->flag = (uint8)(lineTypeArray[i]);

					
					this->callbacks[EventRender]->origY = baseArray[i] - thickness - lineGap;
					this->callbacks[EventRender]->call();

					
					this->callbacks[EventRender]->origY = baseArray[i] + thickness - lineGap;
					this->callbacks[EventRender]->call();
				}
			}
#endif 
		}
	}

}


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


int
LLM_GetContourCoords(void * manager, LLMGid glyphID, uint16 index,
				 uint16 * xValue, uint16 * yValue)
{
	LLManager * llManager = (LLManager*)manager;
	uint16 command = (uint16)(llManager->command | T2K_RETURN_OUTLINES);

#ifdef ENABLE_CACHE
	
	FF_CM_RenderGlyph(llManager->cache, llManager->cacheKey,  &llManager->fontInst.scaler,
		              glyphID, 0, 0, llManager->greyScaleLevel,
					  command, &llManager->errCode);
#else
	T2K_RenderGlyph(llManager->fontInst.scaler,
					glyphID, 0, 0, llManager->greyScaleLevel,
					command, &llManager->errCode);
#endif 

	
	if(index < llManager->fontInst.scaler->glyph->pointCount - 2)
	{

		
		if(llManager->fontInst.scaler->glyph->onCurve[index])
		{
			*xValue = llManager->fontInst.scaler->glyph->oox[index];
			*yValue = llManager->fontInst.scaler->glyph->ooy[index];

			return 1;
		}

	}

	return 0;

}


T2K * LLM_GetUpdatedScaler(void * manager)
{
	return ((LLManager*)manager)->fontInst.scaler;
}


void
LLM_TransformXFunits( void * manager, int16 xValueInFUnits, F16Dot16 *x, F16Dot16 *y)
{
	T2K_TransformXFunits(((LLManager*)manager)->fontInst.scaler, xValueInFUnits, x, y);
}


uint16
LLM_GetGid( void * manager, LLMUnicode unicode)
{
	return (uint16)((LLManager*)manager)->isUnicodePresent(unicode);
}


ReposData *
LLM_NewReposData(void * manager)
{
	return (ReposData *)newMemListNode(((LLManager*)manager)->reposMemMan);
}


void
LLM_DeleteReposData(void * manager, ReposData ** reposData)
{
	CLIENT_ASSERT((reposData != NULL) && (*reposData != NULL));
	deleteMemListNode(((LLManager*)manager)->reposMemMan, (uint8*)(*reposData));
	*reposData = NULL;
}

#ifdef ENABLE_OTF_JSTF

void
LLManager::applyJSTF(uint16 numLines)
{
	register uint16 index ;

	this->maxCharsPerLine = 0;

	
	for(index = 0; index < numLines; index ++)
	{
		
		if(this->maxCharsPerLine < (lineLayout[index].endIndex - lineLayout[index].startIndex + 1 ))
		{
			maxCharsPerLine = lineLayout[index].endIndex - lineLayout[index].startIndex + 1;

		}

	}

}

void
LLManager::justifyLine(LayoutLine *line, uint16 width)
{


}

int
LLManager::getLineLength(LayoutLine *line)
{

	return 0;

}
#endif 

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
		CLIENT_ASSERT("Wrong LastStateValueEnum" == NULL);

	}
	return(lastState);

}


#ifdef ENABLE_EMBEDDED_FONT

void LLManager::setFontToDefault()
{

	 
	 setFont(&defFontData[0], defFontSize, 0);
	 selectFont(0);
	 CLIENT_ASSERT( errCode == 0 );

}

#endif 




#define IS_TRAIL_BYTE( c )          ( ((c) & 0xC0) == 0x80 )


int
LLManager::UTF8ToUnicode( const uint8* encString, int32 maxLength,UniListNode **listuHead ,UniListNode **listuTail ,
							   GidListNode **listgHead ,GidListNode **listgTail )
{
	register const uint8 * eChar;
	register uint16        tChar = 0;
	int            length  = 0;
	register UniListNode * uNode;
	register GidListNode * gNode;
	register uint16 nodeCount = 0;

#ifdef ENABLE_DELTA_LAYOUT
	const uint8* pStringTermination = NULL;
	register UniListNode * tempuNode = NULL;
	register GidListNode * tempgNode = NULL;
	uint8 flagRecordBreak = 0;
#endif 

	CLIENT_ASSERT(encString != NULL);

	eChar = encString;

#ifdef ENABLE_DELTA_LAYOUT
	
	if( pRemainingString != NULL )
	{
		llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
		llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
		
	} 
#endif 

	
	while( maxLength > (int)( length ))
	{
		
		if( *eChar == '\0' )
		{
			break;
		}

		if( IS_TRAIL_BYTE( *eChar ) )
		{       
			tChar = L'?';                  
		}
		else if( *eChar < 0xC0 )
		{
		

			tChar = *eChar;
		}
		else if( *eChar < 0xE0 )
		{
		  

			tChar = (uint16)( ((*eChar - 0xC0) << 6) +
				               (*(eChar + 1) - 0x80));
			eChar++;
			length++;
		}
		else if( *eChar < 0xF0 )
		{
		  

			tChar = (uint16)( ((*eChar - 0xE0) << 12) +
				               ((*(eChar + 1) - 0x80) << 6) +
				               (*(eChar + 2) - 0x80));

			eChar += 2;
			length += 2;
		}
		else
		{
		  
			
		   
			eChar += 3;
			length += 3;
		}

		uNode = (UniListNode *)LLMADDNODEL(listuHead, listuTail, this->uniListMemMan);
		uNode->data.unicode = tChar;
		SET_SYLLABLE_START_END(uNode);

		gNode = addGidListNode(listgHead, listgTail, this->gidListMemMan);
		gNode->data.uLink = uNode;
		uNode->data.gLink = gNode;

#ifdef ENABLE_DELTA_LAYOUT
		if(isDeltaLayout)
		{
			if(tChar == UNICODE_LINE_BREAK_CR || tChar == UNICODE_LINE_BREAK_LF 
				|| tChar == UNICODE_LINE_BREAK_NL || flagRecordBreak)
			{
				if(flagRecordBreak)
				{
					
					flagRecordBreak = 0;
					if(tChar == UNICODE_LINE_BREAK_LF)
					{
						pStringTermination = eChar + 1;
					}
					else
					{
						llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
						llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
						
					} 
					break;
				}
				else if(tChar == UNICODE_LINE_BREAK_CR)
				{
					flagRecordBreak = 1;
					pStringTermination = eChar + 1;
				}
				else
				{
					pStringTermination = eChar + 1;
					break;
				} 			
			} 
			if(tChar == UNICODE_SPACE)
			{
				
				pStringTermination = eChar + 1;
				tempuNode = uNode;
				tempgNode = gNode;
			} 
		} 
#endif 

		eChar++;
		length ++;
		nodeCount = (uint16)(nodeCount + 1);

	}

		
	this->numUnicodeCount = (uint16)(this->numUnicodeCount + nodeCount);
	this->numGlyphCount = (uint16)(this->numGlyphCount + nodeCount);
		
#ifdef ENABLE_DELTA_LAYOUT
	if(isDeltaLayout)
	{
		if( *eChar != '\0')
		{
			if(pStringTermination != NULL)
			{
				if((*listuTail)->data.unicode != UNICODE_LINE_BREAK_CR && (*listuTail)->data.unicode != UNICODE_SPACE
				&& (*listuTail)->data.unicode != UNICODE_LINE_BREAK_LF && (*listuTail)->data.unicode != UNICODE_LINE_BREAK_NL)
				{
					while((*listuTail) != tempuNode)
					{
						llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
						llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
						
					} 
				}
				pRemainingString = pStringTermination;
			}
			else
			{
				pStringTermination = eChar;
				checkSyllableEnd = 1;
			} 
		}
		else
		{
			pRemainingString = NULL;
			isStringEnd = 1;
		} 
	} 
#endif 

	return( length );

}



int
LLManager::UTF16ToUnicode( const uint8* encString, int32 maxLength,UniListNode **listuHead ,UniListNode **listuTail ,
							   GidListNode **listgHead ,GidListNode **listgTail )
{
	register const uint8 * eChar;
	register uint16        tChar = 0;
	int            length  = 0;
	register UniListNode * uNode;
	register GidListNode * gNode;

#ifdef ENABLE_DELTA_LAYOUT
	const uint8* pStringTermination = NULL;
	register UniListNode * tempuNode = NULL;
	register GidListNode * tempgNode = NULL;
	uint8 flagRecordBreak = 0;
#endif 

	CLIENT_ASSERT(encString != NULL);
	eChar = encString;

#ifdef ENABLE_DELTA_LAYOUT
	if( pRemainingString != NULL )
	{
		llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
		llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
		
	} 
#endif 

	
	while( maxLength > (int)( length << 1 ))
	{
		tChar = (uint16)((*eChar & 0xFF) | ((*(eChar + 1) & 0xFF) << 8));
		length ++;

		
		if(tChar == 0)
		{
			break;
		}

		
		eChar += 2;

		uNode = (UniListNode *)LLMADDNODEL(listuHead, listuTail, this->uniListMemMan);
		uNode->data.unicode = tChar;
		SET_SYLLABLE_START_END(uNode);

		gNode = addGidListNode(listgHead, listgTail, this->gidListMemMan);
		gNode->data.uLink = uNode;
		uNode->data.gLink = gNode;

#ifdef ENABLE_DELTA_LAYOUT
		if(isDeltaLayout)
		{
			if(tChar == UNICODE_LINE_BREAK_CR || tChar == UNICODE_LINE_BREAK_LF 
				|| tChar == UNICODE_LINE_BREAK_NL || flagRecordBreak)
			{
				if(flagRecordBreak)
				{
					flagRecordBreak = 0;
					if(tChar == UNICODE_LINE_BREAK_LF)
					{
						pStringTermination = eChar;
					}
					else
					{
						llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
						llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
						
					} 
					break;
				}
				else if(tChar == UNICODE_LINE_BREAK_CR)
				{
					flagRecordBreak = 1;
					pStringTermination = eChar;
				}
				else
				{
					pStringTermination = eChar;
					break;
				} 

			}
			if(tChar == UNICODE_SPACE)
			{
				pStringTermination = eChar;
				tempuNode = uNode;
				tempgNode = gNode;
			} 
		} 
#endif 

	}

	
		
	this->numUnicodeCount = (uint16)(this->numUnicodeCount + length);
	this->numGlyphCount = (uint16)(this->numGlyphCount + length);

#ifdef ENABLE_DELTA_LAYOUT
	if(isDeltaLayout)
	{
		if(tChar != 0)
		{
			if(pStringTermination != NULL)
			{			
				if((*listuTail)->data.unicode != UNICODE_LINE_BREAK_CR && (*listuTail)->data.unicode != UNICODE_SPACE
				&& (*listuTail)->data.unicode != UNICODE_LINE_BREAK_LF && (*listuTail)->data.unicode != UNICODE_LINE_BREAK_NL)
				{
					while((*listuTail) != tempuNode)
					{
						llmDeleteNodeL((LLMListNode*)*listgTail, (LLMListNode**)listgHead, (LLMListNode**)listgTail, NULL, NULL, this->gidListMemMan);
						llmDeleteNodeL((LLMListNode*)*listuTail, (LLMListNode**)listuHead, (LLMListNode**)listuTail, NULL, NULL, this->uniListMemMan);
						
					} 
				} 
				pRemainingString = pStringTermination;
			}
			else
			{
				pRemainingString = eChar;
				checkSyllableEnd = 1;
			} 
		}
		else
		{
			pRemainingString = NULL;
			isStringEnd = 1;
		} 
	} 
#endif 

	return length;

}


int
LLManager::isUnicodePresent (LLMUnicode unicode)
{

	return GetSfntClassGlyphIndex(fontInst.font, unicode);

}

void
LLManager::layoutChar (LLMUnicode unicode, LLMGlyphMetrics *metrics, uint8 isGindex)
{
	register LLMGid gIndex;

	CLIENT_ASSERT(metrics != NULL);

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

}

void
LLManager::renderChar(uint16 x, uint16 y, LLMUnicode unicode, uint8 isGindex )
{
	register LLMGid gIndex;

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

	
	LLM_RENDER_GLYPH_INTERNALLY(gIndex, 0, 0);

	RENDER_GLYPH ( (uint16)(RealPoint(this->penX + 0x8000)), (uint16)(RealPoint(this->penY + 0x8000)));

}

GlyphClass *
LLManager::getCharOutline(uint16 unicode, T2K_TRANS_MATRIX * transMatrix, uint8 isGindex)
{
	register uint16 tempCmd = (uint16)(GridFitCommands[this->gridfitMode] | T2K_RETURN_OUTLINES);

	if(isGindex == 1)
	{
		tempCmd |= T2K_CODE_IS_GINDEX;
	}

	if(transMatrix != NULL)
	{
		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, transMatrix, 0, &errCode );
		CLIENT_ASSERT(errCode == 0);
	}

	
	T2K_RenderGlyph(fontInst.scaler, unicode, 0, 0, greyScaleLevel, tempCmd, &errCode);
	CLIENT_ASSERT(errCode == 0);

	if(transMatrix != NULL)
	{
		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, this->enableSbits, &errCode );
		CLIENT_ASSERT(errCode == 0);
	}

	return fontInst.scaler->glyph;

}


#ifdef ENABLE_OTF

void
#ifdef ENABLE_COMPLEX_SHAPING
LLManager::applyOTF(int scriptID, int langID, uint8 shapingApplied)
#else
LLManager::applyOTF()
#endif 
{
#ifdef LLM_DEBUG_PRINT
	printf("Doing the GSUB/GPOS then \n");
#endif 

#ifdef ENABLE_OTF_PREPROCESSING
	this->placeHolder.covRange = fontInst.covRange;
#endif 	

   
	
	

	
	
#ifdef ENABLE_COMPLEX_SHAPING
	
	
	if(shapingApplied == 0)
#endif 
	{
#ifdef ENABLE_OTF_GSUB
		
		if(fontInst.otf->LLM_GET_GSUB != NULL)
		{
			
			applyGSUBLookup(fontInst.otf, &this->placeHolder);

			
			rewindPlaceHolder(&this->placeHolder);

		}
#endif 

#ifdef ENABLE_OTF_GPOS
		if(fontInst.otf->LLM_GET_GPOS != NULL)
		{
			
			applyGPOSLookup(fontInst.otf, &this->placeHolder);
		}
#endif 
	}
#ifdef ENABLE_COMPLEX_SHAPING
	else
	{
#ifdef ENABLE_OTF_GSUB

		LLMFeatureTag * gposTags = NULL;
		LLMFeatureTag * gsubTags = NULL;
		const OTFScriptTag * scriptTag = getScriptFromID((LLMScriptName)scriptID);
		const OTFLangsysTag * langTag = getLangFromID((LLMScriptName)scriptID, (LLMLangName)langID);
		const LangSysRecord * langSysRecord;

		getShapingTags(scriptID
#if defined(ENABLE_ARABIC_SHAPING) || defined(ENABLE_INDIC_SHAPING)					
				, &gsubTags, &gposTags
#endif 		
			   );

		this->placeHolder.defGsubTags = gsubTags;
		
#ifdef LLM_USE_SEAT_BELTS
		this->placeHolder.lookupSyllableMask = LLMgetScriptSyllableLookupMask((LLMScriptName)scriptID);
#endif 
		
		
		langSysRecord = getLangSysRecord(fontInst.otf, scriptTag->tag, langTag->tag, 1);

		if((gsubTags != NULL) && (langSysRecord != NULL))
		{
			applyGsubFeature(langSysRecord, gsubTags, fontInst.otf, &this->placeHolder);
		}

#endif 

#ifdef ENABLE_OTF_GPOS

		if(fontInst.otf->LLM_GET_GPOS != NULL)
		{
			
			langSysRecord = getLangSysRecord(fontInst.otf, scriptTag->tag, langTag->tag, 0);
			
			if((gposTags != NULL) && (langSysRecord != NULL))
			{
				applyGposFeature(langSysRecord, gposTags, fontInst.otf, &this->placeHolder);
			}
		}
#endif 

	}
#endif 

}
#endif 

#ifdef ENABLE_COMPLEX_SHAPING

uint8
LLManager::applyShaping(LLMRun * lRun)
{
	uint8 applyTags = 0;

	switch(lRun->script)
	{

#ifdef ENABLE_INDIC_SHAPING
#ifdef ENABLE_BENGALI_SHAPING
	case LLM_SCR_BENGALI   :
#endif 
	case LLM_SCR_DEVANAGARI:
#ifdef ENABLE_GUJRATI_SHAPING
	case LLM_SCR_GUJARATI   :
#endif 
#ifdef ENABLE_GURMUKHI_SHAPING
	case LLM_SCR_GURMUKHI  :
#endif 
#ifdef ENABLE_KANNADA_SHAPING
	case LLM_SCR_KANNADA   :
#endif 
#ifdef ENABLE_MALAYALAM_SHAPING
	case LLM_SCR_MALAYALAM :
#endif 
#ifdef ENABLE_ORIYA_SHAPING
	case LLM_SCR_ORIYA     :
#endif 
#ifdef ENABLE_TAMIL_SHAPING
	case LLM_SCR_TAMIL     :
#endif 

#ifdef ENABLE_TELUGU_SHAPING
	case LLM_SCR_TELUGU    :
#endif 
		{
			shapeIndic(lRun->script, &this->placeHolder);
			applyTags = 1;
			break;
		}
#endif 

#ifdef ENABLE_ARABIC_SHAPING
		
	case LLM_SCR_ARABIC:
		{
			shapeArabic(&this->placeHolder);
			applyTags = 2;
			break;
		}
#endif 

#ifdef ENABLE_HEBREW_SHAPING
	case LLM_SCR_HEBREW:
		{
			shapeHebrew(&this->placeHolder);
			applyTags = 3;
			break;
		}
#endif

#ifdef ENABLE_THAI_SHAPING
	case LLM_SCR_THAI:
		{
			shapeThai(&this->placeHolder);

#ifdef ENABLE_OTF
			
			if(this->placeHolder.otf != NULL)
			{
				applyTags = 3;
			}
#endif 
			
		}
#endif 

	default:
		;

	}

#ifdef ENABLE_BIDIR
	lRun->dgStart = lRun->gStart;
	lRun->dgEnd   = lRun->gEnd;
#endif 

	return applyTags;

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

void
LLManager::setGridFit(register LLMGridFitEnum gridfitEnum)
{
	if(this->gridfitMode != gridfitEnum)
	{
#ifndef ENABLE_GASP_SUPPORT
		
		this->command = (uint16)((~GridFitCommands[this->gridfitMode]) & this->command);
		this->gridfitMode = (uint16)gridfitEnum;
		
		this->command = (uint16)(GridFitCommands[this->gridfitMode] | this->command);
		
		LLM_FLUSH_CACHE;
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
		}
#endif 
	}
}

LLMGridFitEnum
LLManager::getGridFit() const
{
	return (LLMGridFitEnum)(this->gridfitMode);
}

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

#ifdef ENABLE_SBIT
void
LLManager::setSbits( int value )
{
	
	value = (value == 0) ? 0 : 1;

	if(this->enableSbits != (uint32)value)
	{
		
		this->enableSbits = value;

		
		if(fontInst.scaler != NULL)
		{
			setTransformation();
		}

		
		LLM_FLUSH_CACHE;

	}

}

void
LLManager::setSbitsDepth(int sbitsDepth)
{
	if(this->reqSbitsDepth != sbitsDepth)
	{
		this->reqSbitsDepth = (uint8)sbitsDepth;

		if(T2K_FontSbitsExists(fontInst.scaler))
		{
			T2K_SetEBBitDepth(fontInst.scaler, this->reqSbitsDepth);

			
			LLM_FLUSH_CACHE;
		}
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
	if((fontID < LLM_MAX_NUM_FONTS) && (this->llmFontArray[fontID].font != NULL))
	{
		this->fontInst = this->llmFontArray[fontID];
		
		if((this->fontInst.font->bloc != NULL) && (this->fontInst.font->loca == NULL)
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
	}
	
	return 0;
	
}

int
LLManager::fontSbitsExists(uint32 fontID)
{
	if((fontID < LLM_MAX_NUM_FONTS) && (this->llmFontArray[fontID].font != NULL))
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
			}

			
			setFilterParamValues();
			

		}
	}
}

int
LLManager::getGaspSupport()
{
	return this->enableGasp;
}

void
LLManager::gaspifyCommands()
{
	if((this->enableGasp) && (this->aliasMode != LLMNoAntialias))
	{
		uint8 localGrayscale = this->origGrayscaleLevel;
		uint16 localCommand = this->origCommand;

		T2K_GaspifyTheCmds(fontInst.scaler, &localGrayscale, &localCommand);

		if((localCommand != this->command)
#ifndef ENABLE_MULTIMODE_GLYPH_CACHING
		   || (localGrayscale != greyScaleLevel)
#endif 
		   )
		{
			LLM_FLUSH_CACHE;
		}
		
#ifdef ENABLE_CACHE
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
		if(localGrayscale == BLACK_AND_WHITE_BITMAP)
		{
			this->cacheKey = (uint32)(this->cacheKey & 0x3FFFFFFF);
		}
		else
		{
			this->cacheKey = (uint32)(((uint32)(this->aliasMode << 30) & 0xC0000000)						|
									  ((uint32)(this->fontStyle << 22) & 0x3FC00000)						|
									  (((uint32)LLM_GET_INT_FONTSIZE(this->fontSize)  << 11) & 0x003FF800)  |
									  (((uint32)this->curFontID      ) & 0x000007FF) );
		}
#endif 
#endif 

		this->command = localCommand;
		this->greyScaleLevel = localGrayscale;
		
		
#ifndef LLM_NO_COLOR_LCD_FILTERS
		LLM_SETGRAYSCALE_FILTERPARAMS;
#endif 
	}
}

#endif 

#ifdef LLM_NEED_SCRIPT
uint16
LLManager :: getComplexScriptType (LLMUnicode unicode, uint16 prevValue)
{
	
	if(LLM_SCR_NONE != prevValue)
	{
		uint8 uniValue = LLM_GET_UNIDATA(unicode);

		if((LLM_IS_STRONG_UNICODE(uniValue) == 0) || LLM_IS_WHITESPACE_UNIVAL(uniValue))
		{
			return prevValue;
		}
	}

	return getScriptType(unicode);

}
#endif 


void
LLManager::getNextRun( LineRecListNode * recNode, RunListNode * rNode, RunListNode * lastRun
#ifdef ENABLE_BIDIR
			   ,uint8 *lastLevel
#endif 
#ifdef LLM_NEED_SCRIPT
			   ,uint16 *lastType
#endif 
 #ifdef ENABLE_LLM_UNICODE_RANGE
			  ,uint16 * lastFontID
#endif 
)
{
	UniListNode * pStart = recNode->data.uStart;
	UniListNode * pEnd = recNode->data.uEnd->prev;

#ifdef ENABLE_BIDIR
	uint8 lLevel = *lastLevel;
#endif 
#ifdef LLM_NEED_SCRIPT
	uint16 lType = *lastType;
#endif 

#ifdef LLM_NEED_SCRIPT
	register uint16 scriptType = lType;
	LLMUnicode unicode;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
	uint16 fontID = *lastFontID;
	uint16 lastID = *lastFontID;
#endif 

	UniListNode * cNode;

	if(rNode != lastRun)
	{
		cNode = rNode->prev->data.uEnd->next;
	}
	else
	{
		cNode = pStart;
	}

	rNode->data.uStart = cNode;

#ifdef ENABLE_NEW_RUN_CALLBACK
	if((uniCallback.index < uniCallback.length) && (((uint32)rNode->data.uStart->data.index + (uint32)recNode->data.uniStart) == this->uniCallback.array[uniCallback.index]))
	{
		LLM_SET_NEED_CALLBACK( rNode, 1);
		this->uniCallback.index ++;
	}
	else
	{
		LLM_SET_NEED_CALLBACK( rNode, 0);
	}
#endif 

	do
	{

#ifdef LLM_NEED_SCRIPT
		unicode = cNode->data.unicode;
		scriptType = getComplexScriptType(unicode, scriptType);
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
		fontID = this->searchFontByRange(unicode);
#endif 

#ifdef ENABLE_NEW_RUN_CALLBACK
		if((uniCallback.index < uniCallback.length) && (((uint32)recNode->data.uniStart + (uint32)cNode->data.index) == this->uniCallback.array[uniCallback.index]))
		{
			break;
		}
#endif 

#if (defined LLM_NEED_SCRIPT) || (defined ENABLE_BIDIR) || (defined ENABLE_LLM_UNICODE_RANGE)
		if( 0
#ifdef LLM_NEED_SCRIPT
			|| (lType != scriptType)
#endif 

#ifdef ENABLE_BIDIR
			|| (lLevel != cNode->data.gLink->data.bLevel)
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
			|| ( (fontID != lastID))
#endif 
			)
			{
				
				goto LABEL_CHECK_FOR_LAST_WHITE_SPACE;
			}
#endif 
			cNode = cNode->next;

	} while (cNode != pEnd->next);

#ifdef LLM_NEED_SCRIPT
LABEL_CHECK_FOR_LAST_WHITE_SPACE:
#endif 
	
	
	if(cNode == rNode->data.uStart)
	{
		cNode = cNode->next;
		CLIENT_ASSERT(cNode != NULL);
	}

	rNode->data.uEnd = cNode->prev;

#ifdef LLM_NEED_SCRIPT
	rNode->data.script = lType;

	LLM_SET_L_TO_R (rNode, LLMisScriptRtoL((LLMScriptName)lType));

#ifdef ENABLE_LLM_UNICODE_RANGE
	if((fontID != lastID) && (lastID != 0xffff))
	{
		rNode->data.fontID = lastID;
		(*lastFontID)      = fontID;
	}
	else
	{
		if((fontID != 0xffff) && (lastID != 0xffff))
		{
			rNode->data.fontID = fontID;
		}
		else
#endif 

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	if(this->scriptToFontMap[rNode->data.script] != 0xFF)
	{
		rNode->data.fontID = this->scriptToFontMap[rNode->data.script];
	}
	else if(this->defaultFontID != 0xFFFF)
	{
		rNode->data.fontID = this->defaultFontID;
	}
	else
#endif 
	{
		rNode->data.fontID = this->curFontID;
	}

#ifdef ENABLE_LLM_UNICODE_RANGE
	}

	
	{
		*lastFontID = fontID;
		
	}
#endif 

	*lastType = scriptType;

#endif 

#ifdef ENABLE_BIDIR
	if (cNode != pEnd->next)
	{
		*lastLevel = cNode->data.gLink->data.bLevel;
	}

	
	rNode->data.bLevel = lLevel;

#endif 









}


void
LLManager::setPlatformIDs(uint16 platformID, uint16 platformSpecificID)
{
	this->platformID = platformID;
	this->platformSpecificID = platformSpecificID;

	if((fontInst.scaler != NULL) && ((fontInst.font->preferedPlatformID != platformID) || (fontInst.font->preferedPlatformSpecificID != platformSpecificID)))
	{
		
		Set_PlatformID(fontInst.scaler, this->platformID);
		Set_PlatformSpecificID(fontInst.scaler, this->platformSpecificID);
		FF_ForceCMAPChange(fontInst.scaler, &this->errCode);
	}

}

int
LLManager::getPlatformIDs(uint16 * platformIDptr, uint16 * platformSpecificIDptr)
{
	if(fontInst.scaler != NULL)
	{
		CLIENT_ASSERT(fontInst.font != NULL);
		CLIENT_ASSERT((platformIDptr != NULL) && (platformSpecificIDptr != NULL));
		*platformIDptr = fontInst.font->preferedPlatformID;
		*platformSpecificIDptr = fontInst.font->preferedPlatformSpecificID;

		return 1;
	}

	return 0;

}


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

#ifdef ENABLE_KERNING
const T2K_KernPair *
LLManager::getKernPairs( uint16 *baseSet, int baseLength, uint16 charCode, int *pairCount )
{
	CLIENT_ASSERT(baseSet != NULL);
	CLIENT_ASSERT(pairCount != NULL);

	if(this->kernPair != NULL)
	{
		tsi_DeAllocMem(this->fontInst.mem, this->kernPair);
		this->kernPair = NULL;
	}

	this->llmFontArray[this->curFontID].isKernUsed = 0x01;
	this->kernPair = T2K_FindKernPairs(this->fontInst.scaler, baseSet, baseLength, charCode, pairCount);

	return this->kernPair;

}
#endif 



int
LLManager::compareRuns ( RunListNode * run1, RunListNode * run2)
{
	return (
#ifdef LLM_NEED_SCRIPT
			(run1->data.script == run2->data.script) &&
			(run1->data.lang == run2->data.lang)	 &&
#endif 
	        (run1->data.size == run2->data.size)     &&
	        (run1->data.style == run2->data.style)   &&
	        (run1->data.fontID == run2->data.fontID)
#ifndef LLM_NO_COLOR_LCD_FILTERS
	        && (run1->data.bColor == run2->data.bColor)
	        && (run1->data.fColor == run2->data.fColor)
#endif 
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
			&& (run1->data.interCharSpace == run2->data.interCharSpace)
#endif 
			&& (run1->data.deltaY == run2->data.deltaY)
#ifdef ENABLE_ANCHOR_RUN
			&& (run1->data.deltaX == run2->data.deltaX)
#endif 
#ifdef ENABLE_LINE_COLOR
	&& (run1->data.lineColorArray[0] == run2->data.lineColorArray[0])
	&& (run1->data.lineColorArray[1] == run2->data.lineColorArray[1])
	&& (run1->data.lineColorArray[2] == run2->data.lineColorArray[2])
#endif 
#ifdef ENABLE_COLORBORDERS
	&& (run1->data.borderColor == run2->data.borderColor)
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
	&& (run1->data.shadowColor == run2->data.shadowColor)
#endif 
#ifdef ENABLE_LINES_STYLES
			&& (run1->data.lineStyle == run2->data.lineStyle)
#endif 
#endif 
#ifdef ENABLE_LLM_EXTENSION
			&& (run1->data.oriStyle == run2->data.oriStyle)
#endif 
#ifdef ENABLE_CUSTOMRUN
			&& (run1->data.objType == 0)
			&& (run2->data.objType == 0)
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	&& (run1->data.aliasingMode == run2->data.aliasingMode)
#endif 
#ifdef ENABLE_BIDIR
	&& (run1->data.bLevel == run2->data.bLevel)
#endif 
			) ;
}

#ifdef DO_LATER_FOR_DYNAMIC_RUN_BREAK
int
LLManager::compareRunsWithoutScript ( RunListNode * run1, RunListNode * run2)
{
	return ((run1->data.size == run2->data.size)     &&
	        (run1->data.style == run2->data.style)   &&
	        (run1->data.fontID == run2->data.fontID)) ;
}
#endif 



void
LLManager::copyRun ( RunListNode * run1, RunListNode * run2)
{
#ifdef LLM_NEED_SCRIPT
	run1->data.script = run2->data.script;
	run1->data.lang   = run2->data.lang;
#endif 

	run1->data.fontID = run2->data.fontID;
	run1->data.size = run2->data.size;
	run1->data.style = run2->data.style;
	run1->data.ascent = run2->data.ascent;
	run1->data.height = run2->data.height;
	LLM_SET_L_TO_R(run1, LLM_GET_L_TO_R(run2) ? 1 : 0);

#ifndef LLM_NO_COLOR_LCD_FILTERS
	run1->data.fColor = run2->data.fColor;
	run1->data.bColor = run2->data.bColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	run1->data.interCharSpace = run2->data.interCharSpace;
#endif 
	run1->data.deltaY		  = run2->data.deltaY;
#ifdef ENABLE_LINES_STYLES
	run1->data.lineStyle = run2->data.lineStyle;
#endif 
#endif 

#ifdef ENABLE_BIDIR
	run1->data.bLevel = run2->data.bLevel;
#endif 
#ifdef ENABLE_LLM_EXTENSION
	run1->data.oriStyle = run2->data.oriStyle;
#endif 

#ifdef ENABLE_CUSTOMRUN
	run1->data.objType = run2->data.objType;
	run1->data.imageIndex = run2->data.imageIndex;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_LINE_COLOR
	run1->data.lineColorArray[0] = run2->data.lineColorArray[0];
	run1->data.lineColorArray[1] = run2->data.lineColorArray[1];
	run1->data.lineColorArray[2] = run2->data.lineColorArray[2];
#endif 

#ifdef ENABLE_COLORBORDERS
	run1->data.borderColor = run2->data.borderColor;
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	run1->data.shadowColor = run2->data.shadowColor;
#endif 
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	run1->data.aliasingMode = run2->data.aliasingMode;
#endif 
}

#ifdef ENABLE_BIDIR

void
LLManager::formatLineForBidi(LineRecListNode * recNode, LineListNode * lStart, LineListNode * lEnd,uint8 flag)
{
	register LineListNode * lNode = lStart;
	register RunListNode * tmpRun;
	register GidListNode * gNode;
	register GidListNode * gEnd;
	RunListNode * lRun;
	int myPenX = 0;

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	uint16 oldPenX = 0;
	uint8 fromStart = 0;
	uint16 extraWidth = 0;
	RunListNode * avRunNode = NULL;
	GidListNode * avGidNode = NULL;
#endif 

	do
	{
		lNode->data.dRunStart = lNode->data.runStart;
		lNode->data.dRunEnd = lNode->data.runEnd;

		tmpRun = lNode->data.dRunStart;
		lRun = lNode->data.dRunEnd->next;

		do
		{
			tmpRun->data.dNext = tmpRun->next;
			tmpRun->data.dPrev = tmpRun->prev;
			lNode->data.isLtoR |=  (tmpRun->data.bLevel & 0x01);

			
			tmpRun->data.dgStart = tmpRun->data.gStart;
			tmpRun->data.dgEnd   = tmpRun->data.gEnd;

			tmpRun = tmpRun->data.dNext;

		}while(tmpRun != lRun);

		if((flag == 0) && (lNode->data.runStart->data.gStart != NULL))
		{
			gNode = lNode->data.runStart->data.gStart;
			gEnd  = lNode->data.runEnd->data.gEnd->next;
			if(gNode != NULL)
			{
				do
				{
					gNode->data.dNext = gNode->next;
					gNode->data.dPrev = gNode->prev;

					gNode = gNode->next;

				}while(gNode != gEnd);
			}
			lNode->data.runStart->data.gStart->data.dPrev = NULL;
			lNode->data.runStart->data.dgStart->data.dPrev = NULL;

			lNode->data.runEnd->data.gEnd->data.dNext = NULL;
			lNode->data.runEnd->data.dgEnd->data.dNext = NULL;
		}

		lNode->data.runStart->data.dPrev = NULL;
		lNode->data.runEnd->data.dNext = NULL;

		
		if(lNode->data.isLtoR == 1)
		{
			
			LLM_FORMATBIDIRLINE(&lNode->data.dRunStart, &lNode->data.dRunEnd, &this->runHead, &this->runTail, recNode->data.embedLevel, this->bidirControl);

			tmpRun = lNode->data.dRunStart;

			CLIENT_ASSERT(lNode->data.dRunStart->data.dPrev == NULL);
			CLIENT_ASSERT(lNode->data.dRunEnd->data.dNext == NULL);

			myPenX = lNode->data.runStart->data.x;

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
FROM_START_RUN:

			myPenX = myPenX + extraWidth;
#endif 

			do
			{
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				oldPenX = (uint16)myPenX;
#endif 

				tmpRun->data.x = (uint16)myPenX;
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				reformatLtoRrun(tmpRun, &fromStart, &extraWidth, &avRunNode, &avGidNode);
#else
				reformatLtoRrun(tmpRun);
#endif 

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				if( (fromStart != 0xFF) && ((fromStart != 0) || (avGidNode != NULL)) )
				{
					if(fromStart == 1)
					{
						tmpRun = lNode->data.dRunStart;
						myPenX = 0;
					}
					else if(fromStart == 2)
					{
						tmpRun = avRunNode;
					}
					else if(avGidNode != NULL)
					{
						if((avGidNode == avRunNode->data.dgEnd) && (avRunNode->data.dNext != NULL))
						{
							avRunNode = avRunNode->data.dNext;
							myPenX += avGidNode->data.aw;
							avGidNode = avRunNode->data.dgStart;
							tmpRun = avRunNode;
						}
					}
					goto FROM_START_RUN;
				}

				if(oldPenX != tmpRun->data.x)
				{
					myPenX += (tmpRun->data.x - oldPenX);
					oldPenX = tmpRun->data.x;
				}

				if(this->avExtender == LLMNoExtender)
				{
					myPenX += extraWidth;
					extraWidth = 0;
				}
				extraWidth = 0;
#endif 
				myPenX += tmpRun->data.width;
				tmpRun = tmpRun->data.dNext;

			}while(tmpRun != NULL);

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
			avRunNode = NULL;
			avGidNode = NULL;
#endif 

		}

		lNode =lNode->next;

	} while(lNode != lEnd->next);

}


#endif 

void
LLManager::updateExtender()
{
	
	this->extenderVal.extenderGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, this->extenderVal.unicode);
	this->extenderVal.size = this->fontSize;
	
	this->extenderVal.style = (uint16)this->fontStyle;

	if(this->extenderVal.extenderGlyphID == 0)
	{
		
		
		this->extenderVal.width = 0;
	}
	else
	{
		
		LLM_RENDER_GLYPH_INTERNALLY(this->extenderVal.extenderGlyphID, 0, 0);

		this->extenderVal.width = (uint16)fontInst.scaler->width;
		this->extenderVal.fLeft = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
		this->extenderVal.height = (uint16)fontInst.scaler->height;
		this->extenderVal.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
		this->extenderVal.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);

	}

	
	this->extenderVal.spaceGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, UNICODE_SPACE);

#ifdef ENABLE_RUNTIME_METRICSCHECK
	if(fontInst.scaler->yUnderlinePosition == 0)
	{
		this->LLM_RENDER_GLYPH_INTERNALLY((LLMGid)GetSfntClassGlyphIndex(fontInst.font, 0x0079), 0, 0);
		this->underLineMaxDescent = (uint16)(fontInst.scaler->height - (fontInst.scaler->fTop26Dot6 >> 6) + 1);
	}
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	this->updateLLMTerminationStyle();
#endif 

}

void
LLManager::setResolution( int32 xRes, int32 yRes)
{
	if((this->xRes != xRes) || (this->yRes != yRes))
	{
		this->xRes = xRes;
		this->yRes = yRes;
		setTransformation();

		getLineHeight();
		updateExtender();

		
		LLM_FLUSH_CACHE;
		CLIENT_ASSERT(this->errCode == 0);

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
	CLIENT_ASSERT(colorLayout < LLMColorLayout_MAX);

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

int LLManager::enumerateFont( uint8 index, uint32 * subFontsBuffer, uint16 * fontNameStrBuffer, uint16 languageID )
{
    register uint8 *temp;
    int fontIndex = 1;
    LLMFont pfrFontType;
    int numSubFonts;
    int strLenSize = 0;
    register int i = 0;
	
    numSubFonts = this->getSubFontCount(index);
	
	pfrFontType = llmFontArray[index];
	
	T2K_SetNameString( pfrFontType.scaler, languageID, LLMFullFontName , &errCode );
	LLM_GET_SIZE_ENUMERATE_FONT(pfrFontType.scaler);
	
    while(fontIndex < numSubFonts)
    {
        pfrFontType.font = FF_New_sfntClass(llmFontArray[index].mem,llmFontArray[index].fontType, fontIndex, llmFontArray[index].in, NULL, NULL, &errCode );
        pfrFontType.scaler = NewT2K( pfrFontType.font->mem, pfrFontType.font, &errCode );

		
        Set_PlatformID(pfrFontType.scaler, this->platformID);
        Set_PlatformSpecificID(pfrFontType.scaler, this->platformSpecificID);

		
        T2K_SetNameString( pfrFontType.scaler, languageID, LLMFullFontName , &errCode );

		LLM_GET_SIZE_ENUMERATE_FONT(pfrFontType.scaler);

        DeleteT2K(pfrFontType.scaler,&errCode);
        Delete_sfntClass( pfrFontType.font, &errCode );
        fontIndex++;

    }

    (* subFontsBuffer) = (uint32)strLenSize;

    return numSubFonts;

}

int LLManager::getSubFontCount(int index)
{
	if(this->isValidFont(index))
	{
		return llmFontArray[index].font->numberOfLogicalFonts;
	}
	return -1;
}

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
#ifndef ENABLE_TABSTOP
F16Dot16
LLManager::getTabAdvanceWidth(GidListNode *gNode, RunListNode * runNode, F16Dot16 xCoordinate)
#else
F16Dot16
LLManager::getTabAdvanceWidth(GidListNode *gNode, RunListNode * runNode, F16Dot16 xCoordinate, uint16 * tabIndex)
#endif 
{
	UNUSED(gNode);
	UNUSED(runNode);

#ifndef ENABLE_TABSTOP
	if(this->tabSpace > 0)
	{
		return (F16Dot16)((((((xCoordinate >> 16) + this->tabSpace)/this->tabSpace) * this->tabSpace) << 16) - xCoordinate);
	}
	else
	{
		return 0;
	}
#else
	uint16 tIndex = *tabIndex;

	if(tIndex < this->tabstopArrayLength)
	{
		uint16 x = (uint16)(xCoordinate >> 16);
		CLIENT_ASSERT(this->tabstopArray != NULL);

		while((x > this->tabstopArray[tIndex].value) && (tIndex < this->tabstopArrayLength))
		{
			tIndex ++;
		}

		*tabIndex = (uint16)(tIndex + 1);

		if(tIndex < this->tabstopArrayLength)
		{
			if(this->tabstopArray[tIndex].type == LLMTabstopLeft)
			{
				return (F16Dot16)((this->tabstopArray[tIndex].value << 16) - xCoordinate);
			}
		}
	}

	if(this->tabSpace > 0)
	{
		return (F16Dot16)((((((xCoordinate >> 16) + this->tabSpace)/this->tabSpace) * this->tabSpace) << 16) - xCoordinate);
	}
	else
	{
		return 0;
	}
#endif 
}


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
	CLIENT_ASSERT((tabstopArray != NULL) && (length != NULL));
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


uint16
LLManager::searchFontByRange(LLMUnicode unicode)
{
	register int ini = 0;
	register int fin = llmUniRangeArrayLen;
	register int mid = 0;

	while(ini < fin)
	{
		mid = (ini + fin) >> 1;

		if((unicode >= this->llmUniRangeArray[mid].uniStart) && (unicode <= this->llmUniRangeArray[mid].uniEnd))
		{
			return llmUniRangeArray[mid].fontID;
		}

		if(unicode > this->llmUniRangeArray[mid].uniEnd)
		{
			ini = mid + 1;
		}
		else
		{
			fin = mid;
		}
	}

	return (uint16)(-1);

}


void
LLManager::getUnicodeRangeFont(LLMUnicodeRange ** uniRangePtr,int * arrLen)
{
	(* uniRangePtr) = this->llmUniRangeArray;
	(* arrLen)      = this->llmUniRangeArrayLen;
}

#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_ANCHOR_RUN
void LLManager::anchorRun(RunListNode * runNode, LineRecListNode * recNode)
{
#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif
	LineListNode * lineNode = runNode->data.line;

	
	uint32 iniBaseY = recNode->data.lEnd->data.baseY - recNode->data.lEnd->data.ascent + recNode->data.lEnd->data.height;

	CLIENT_ASSERT(recNode != NULL);
	CLIENT_ASSERT(recNode->data.lStart != NULL);
	CLIENT_ASSERT(recNode->data.lEnd->data.runEnd);

	
#ifdef ENABLE_SPACE_WRAP
	if(runNode->data.line->data.spaceFlag)
	{
		this->unWrapSpace(runNode->data.line);
	}
#endif 

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode,lineNode);

	if(isLtoR == 2)
	{
		lineNode = recNode->data.lStart;
	}
#endif 

	runNode = lineNode->data.runStart;
	this->createLayoutLines(runNode, recNode->data.lEnd->data.runEnd, runNode->data.line, recNode, 1);

#ifdef ENABLE_BIDIR
	formatLineForBidi(recNode, lineNode, recNode->data.lEnd,0);
#endif 

	
	if((this->rHead != this->rTail) && (iniBaseY != (recNode->data.lEnd->data.baseY - recNode->data.lEnd->data.ascent + recNode->data.lEnd->data.height)))
	{
		reLocateLineNodes(recNode->data.lEnd->next, NULL);
	}

}

void LLManager::updateRecord(LineRecListNode * recNode)
{
	LineListNode * lStart;
	LineListNode * lEnd = NULL;

	lStart = recNode->data.lStart;
	reLocateLineNodes(lStart, lEnd);

}

#endif 
#endif 

#ifdef ENABLE_T1_FORCE_ENCODING

FF_T1_Encoding 
LLManager::getT1FontEncoding(int index)
{
	if((index < LLM_MAX_NUM_FONTS) && (this->llmFontArray[index].font != NULL) && (this->llmFontArray[index].font->T1 != NULL))
	{
		return tsi_GetT1Encoding(this->llmFontArray[index].font->T1);
	}
	
	return FF_T1_DEFAULT_ENCODING;
	
}

int 
LLManager::setT1FontEncoding(int index, FF_T1_Encoding encoding)
{
	if((index < LLM_MAX_NUM_FONTS) && (this->llmFontArray[index].font != NULL) && (this->llmFontArray[index].font->T1 != NULL))
	{
		return tsi_ForceT1Encoding(this->llmFontArray[index].font->T1, encoding);
	}
	
	return 0;
	
}

#endif 

uint32 LLManager::getLayoutHeight()
{
	CLIENT_ASSERT(this->lTail != NULL);
	CLIENT_ASSERT(this->lTail == this->rTail->data.lEnd);
	CLIENT_ASSERT(this->lTail->data.height >= this->lTail->data.ascent);

	return (uint32)((uint32)(this->lTail->data.baseY) + (uint32)(this->lTail->data.height - this->lTail->data.ascent) - this->startY + 1);

}

#ifdef ENABLE_CACHE
void
LLManager::resetCache()
{
	LLM_FLUSH_CACHE;
	CLIENT_ASSERT(this->errCode == 0);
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
		this->cacheSize = newSize;
		this->cache = FF_CM_SetCacheSize(this->cache, newSize, HASHSZ, &this->errCode);
		CLIENT_ASSERT(errCode == 0);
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
		LineRecListNode * recNode = this->rHead;
		LineListNode * lineNode = NULL;
		uint16 lineCount = 0;

		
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
		LineRecListNode * recNode = this->rHead;
		LineListNode * lineNode = NULL;

		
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
	}
#else
	UNUSED(applyNow);
#endif 
}


void LLManager::setLLMTerminationStyle(uint16 unicode,uint16 count)
{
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

}


void LLManager::setLLMTerminationArray(LLMUnicode * uniArray,uint16 arrLen)
{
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
}

void LLManager::updateLLMTerminationStyle()
{
	if(this->terminationArray == NULL)
	{
		if(this->terminationUnicode != 0)
		{
			this->terminationUni.size = this->fontSize;
			this->terminationUni.fontID = this->curFontID;
			this->terminationUni.style = (uint16)this->fontStyle;
			this->terminationUni.extenderGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, this->terminationUnicode);

			LLM_RENDER_GLYPH_INTERNALLY(this->terminationUni.extenderGlyphID, 0, 0);

			this->terminationUni.width  = (uint16)fontInst.scaler->width;
			this->terminationUni.fLeft  = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
			this->terminationUni.height = (uint16)fontInst.scaler->height;
			this->terminationUni.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
			this->terminationUni.aw     = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
		}
	}
	else
	{
		register int i = 0;
		register LLMGid gID = 0;
		register T2K * tScaler = this->fontInst.scaler;

		this->terminationRenderLength = 0;
		for(i = 0;i < this->terminationUniCount;i++)
		{
			gID = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i]);
			LLM_RENDER_GLYPH_INTERNALLY(gID, 0, 0);
			this->terminationRenderLength = (uint16)(this->terminationRenderLength + (tScaler->xAdvanceWidth16Dot16 >> 16));
		}
	}
}
#endif 

void LLManager::deleteNodes(uint8 isTermination)
{
	LineRecListNode * recNode = this->rHead;
	LineListNode * tmpLine = recNode->data.lStart;
#ifdef ENABLE_LLM_TERMINATION_STYLE
	uint16 lineCount = 0;

	if(isTermination)
	{
		
		while((recNode != NULL) && ((recNode->data.lineStart + recNode->data.lEnd->data.index + 1) < this->llmTerminationCount) )
		{
			recNode = recNode->next;
		}
	}
#endif 


	if(recNode != NULL)
	{
		tmpLine = recNode->data.lStart;
#ifdef ENABLE_LLM_TERMINATION_STYLE
		lineCount = (uint16)(recNode->data.lineStart + tmpLine->data.index);

		do
		{
#endif 

			if((!isTermination) 
#ifdef ENABLE_LLM_TERMINATION_STYLE
				|| ((lineCount + 1) == this->llmTerminationCount)
#endif 
				)
			{
				LLMListNode * tmpNode;

				
				
				

				
				if(tmpLine != recNode->data.lEnd)
				{
					recNode->data.lEnd = tmpLine;
				}

				tmpNode = (LLMListNode *)tmpLine->data.runEnd->data.uEnd->next;

				if(tmpNode == (LLMListNode *)this->uTail)
				{
					
					return;
				}

				do
				{
					tmpNode = LLMDELETENODEL(tmpNode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
					this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
				}while(tmpNode != (LLMListNode *)this->uTail);

				
				tmpLine->data.rec->data.pBreak = this->uTail;

				if(tmpLine->data.runEnd->data.gEnd != NULL)
				{
					tmpNode = (LLMListNode *)tmpLine->data.runEnd->data.gEnd->next;
				}
				else
				{
					tmpNode = (LLMListNode *)tmpLine->data.runEnd->data.uEnd->data.gLink->next;
				}

				do
				{
					tmpNode = LLMDELETENODEL(tmpNode, &this->gHead, &this->gTail, NULL, NULL, this->gidListMemMan);
					this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
				}while(tmpNode != (LLMListNode *)this->gTail);

				tmpNode = (LLMListNode *)tmpLine->data.runEnd->next;
				tmpLine->data.rec->data.lEnd = tmpLine;
				while((tmpNode != NULL) && tmpNode != (LLMListNode *)this->runTail->next)
				{
					tmpNode = LLMDELETENODEL(tmpNode, &this->runHead, &this->runTail, NULL, NULL, this->runListMemMan);
				}


				tmpLine = tmpLine->next;
				while((tmpLine != NULL) && (tmpLine != this->lTail->next))
				{
					tmpLine = (LineListNode *)LLMDELETENODEL(tmpLine, &this->lHead, &this->lTail,NULL, NULL, this->lineListMemMan);
					this->numLineCount = (uint16)(this->numLineCount - 1);
				}

				tmpNode = (LLMListNode *)recNode->next;
				while((this->rTail != NULL) && (tmpNode != (LLMListNode *)this->rTail->next))
				{
					tmpNode = LLMDELETENODEL(tmpNode, &this->rHead, &this->rTail, NULL, NULL, this->recListMemMan);
				}

#ifdef ENABLE_LLM_TERMINATION_STYLE
				break;
#endif 
			}

#ifdef ENABLE_LLM_TERMINATION_STYLE
			tmpLine = tmpLine->next;
			lineCount = (uint16)(lineCount + 1);
		}while(tmpLine != this->lTail->next);
#endif 

	}

}

#ifdef ENABLE_LLM_TERMINATION_STYLE
void LLManager::applyTerminationStyle(LineRecListNode * recNode, LineListNode * lNode, uint8 flag)
{
	RunListNode * runNode = NULL;
	GidListNode * cNode = NULL;
	LineRecListNode *tmpRecNode = recNode;
	LineListNode * tmpLine = lNode;
	LLMGid newArray[LLM_MAX_TERMINATION_COUNT + 1];
	uint8 alignLineFlag = 0x01;
	LLMUnicode firstUnicode = 0x00;
	uint16 localTerminationCount = this->terminationUniCount;
	register T2K * tmpScaler = NULL;
	uint32 perTerminationUniWidth = 0;
#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#else
	UNUSED(flag);
#endif 

	this->terminationRecordFlag = 0x01;
	this->llmTerminationCount = (uint16)(tmpRecNode->data.lineStart + tmpLine->data.index + 1);
	runNode = tmpLine->data.runEnd;

	
	if(runNode->data.gStart != NULL)
	{
		cNode = runNode->data.gEnd;
		this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
	}

	

	
	if((this->terminationUniCount != 0)
#ifdef ENABLE_CUSTOMRUN
		&& (runNode->data.objType == 0x00)
#endif 
		)
	{
		
		int i = 0;
		uint32 maxLineWidth = 0;
		uint16 totWidth = 0;

		if(tmpLine == recNode->data.lStart)
		{
			maxLineWidth = this->logicalWidth - (GET_REC_FIRSTINDENT(recNode) + GET_REC_RIGHTINDENT(recNode));
		}
		else
		{
			maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);
		}

		
		if(this->terminationArray == NULL)
		{
			firstUnicode = this->terminationUnicode;
#ifndef ENABLE_WIDTH_LINE_BREAK
			totWidth = (uint16)(this->terminationUniCount * LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw));
#else
			totWidth = (uint16)( ((this->terminationUniCount - 1) * LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw))
				+ (this->terminationUni.width) );
#endif 
		}
		else
		{
			firstUnicode = this->terminationArray[0];
			totWidth = this->terminationRenderLength;
		}

		
		if(totWidth > maxLineWidth)
		{
			perTerminationUniWidth = totWidth;
			localTerminationCount = this->terminationUniCount;

			if(this->terminationArray == NULL)
			{
				for(i = 0; perTerminationUniWidth > maxLineWidth;i++)
				{
					perTerminationUniWidth = perTerminationUniWidth - LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw);
					localTerminationCount--;
				}
			}
			else
			{
				for(i = 0; perTerminationUniWidth > maxLineWidth;i++)
				{
					LLM_RENDER_GLYPH_INTERNALLY((LLMUnicode)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i]), 0, 0);
					perTerminationUniWidth = (uint32)(perTerminationUniWidth - (this->fontInst.scaler->xAdvanceWidth16Dot16 >> 16));
					localTerminationCount--;
				}
			}

			if((perTerminationUniWidth > maxLineWidth) && (localTerminationCount != 0))
			{
				localTerminationCount--;
			}
		}

		
		if(localTerminationCount == 0)
		{
			firstUnicode = 0x0020;
		}

		if(tmpLine->data.runStart->data.gStart == NULL)
		{
			
			int i = 0;
			UniListNode * tmpUNode = NULL;

			runNode->data.x = 0;
			cNode = runNode->data.uStart->data.gLink;
			cNode = (GidListNode *)LLMADDBEFORENODEL(cNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			cNode->data = freshGidListNodeData;

			tmpUNode = runNode->data.uStart;
			tmpUNode = (UniListNode *)LLMADDBEFORENODEL(tmpUNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
			tmpUNode->data.unicode = firstUnicode;
			SET_SYLLABLE_START_END(tmpUNode);

			cNode->data.uLink = tmpUNode;
			tmpUNode->data.gLink = cNode;

			
			if(runNode->data.fontID == 0xFFFF)
			{
				if(runNode->prev != NULL)
				{
					runNode->data.fontID = runNode->prev->data.fontID;
				}
				else if(runNode->next != NULL)
				{
					runNode->data.fontID = runNode->next->data.fontID;
				}
				else
				{
					CLIENT_ASSERT(this->curFontID != 0xFFFF);
					runNode->data.fontID = this->curFontID;
				}
			}

			
			tmpRecNode->data.uStart = tmpUNode;
			runNode->data.uStart = runNode->data.uEnd = tmpUNode;
			runNode->data.gStart = runNode->data.gEnd = cNode;

#ifdef ENABLE_BIDIR
			cNode->data.unidata = getUniDataValue(tmpUNode->data.unicode);
			runNode->data.dgStart = runNode->data.dgEnd = cNode;
#endif 

			cNode = runNode->data.gStart;
			if(this->terminationArray == NULL)
			{
				for(i = 0; i < localTerminationCount; i++)
				{
					newArray[i] = this->terminationUni.extenderGlyphID;
				}
			}
			else
			{
				for(i = 0;i < localTerminationCount; i++)
				{
					newArray[i] = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i]);
				}
			}
			cNode->data.gid = newArray[0];

			createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
			placeHolder.cNode = cNode;
			this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
			replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount));
			this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

			this->penX = 0;
			if(this->terminationArray == NULL)
			{
				for(i = 0; i < localTerminationCount; i++)
				{
					cNode->data.gid    = this->terminationUni.extenderGlyphID;
					cNode->data.width  = this->terminationUni.width;
					cNode->data.fLeft  = this->terminationUni.fLeft;
					cNode->data.height = this->terminationUni.height;
					cNode->data.ascent = this->terminationUni.ascent;
					cNode->data.aw     = this->terminationUni.aw;

					if(cNode->prev == NULL)
					{
						cNode->data.x = 0;
					}
					else
					{
						cNode->data.x = (uint16)(cNode->prev->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
					}
					this->penX = this->penX + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
					cNode = cNode->next;
				}
			}
			else
			{
				tmpScaler = this->fontInst.scaler;
				for(i = 0; i < localTerminationCount; i++)
				{
					LLM_RENDER_GLYPH_INTERNALLY(newArray[i], 0, 0);
					cNode->data.width  = (uint16)(tmpScaler->width);
					cNode->data.fLeft  = (int16)(tmpScaler->fLeft26Dot6 >> 6);
					cNode->data.height = (uint16)(tmpScaler->height);
					cNode->data.ascent = (int16)(tmpScaler->fTop26Dot6 >> 6);
					cNode->data.aw     = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(tmpScaler->xAdvanceWidth16Dot16);

					if(cNode->prev == NULL)
					{
						cNode->data.x = 0;
					}
					else
					{
						cNode->data.x = (uint16)(cNode->prev->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
					}
					this->penX = this->penX + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
					cNode = cNode->next;
				}
			}

#ifdef ENABLE_BIDIR
			tmpLine->data.dRunStart = runNode;
#endif 

		}
		else
		{
#ifdef ENABLE_BIDIR
			if(flag == 0x01)
			{
				CHECK_RECORD_L2R(tmpRecNode,tmpLine);
			}
#endif 

#ifdef ENABLE_SPACE_WRAP
			if(tmpLine->data.spaceFlag)
			{
				this->unWrapSpace(tmpLine);
			}
#endif 

			cNode = runNode->data.gEnd;
#ifdef ENABLE_LP64_SUPPORT
			this->penX = (int32_t)((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
#else
			this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
#endif

			while((cNode != NULL) && ((uint32)(cNode->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->data.aw) + totWidth) >= maxLineWidth))
			{
				getMappingInfoG(cNode,
					runNode->data.uStart, runNode->data.uEnd,
					runNode->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);

				while(!GET_SYLLABLE_START(u1))
				{
					cNode = g1->prev;
					getMappingInfoG(cNode,
					runNode->data.uStart, runNode->data.uEnd,
					runNode->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);
				}

				while(cNode != g1->prev)
				{
					
					if((runNode->prev != NULL) && (cNode == runNode->data.gStart))
					{
						if(runNode == tmpLine->data.runStart)
						{
							goto FIRST_NODE_REACHED;
						}
						runNode = runNode->prev;
					}
					cNode = cNode->prev;
				}
			}

FIRST_NODE_REACHED:
			SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);
			if(cNode != NULL)
			{
				getMappingInfoG(cNode,
					runNode->data.uStart, runNode->data.uEnd,
					runNode->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);
			}

			

			
			if((cNode == NULL) || ( (g1 != g2) && (g1 == runNode->data.gStart) && (runNode == tmpLine->data.runStart) ) )
			{
				tmpScaler = this->fontInst.scaler;
				runNode->data.uStart->data.unicode = firstUnicode;
				runNode->data.gStart->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, firstUnicode);

				cNode = runNode->data.gStart;

				
				getMappingInfoG(cNode,
					runNode->data.uStart, runNode->data.uEnd,
					runNode->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);
				g1 = g1->next;
				while(g1 != g2->next)
				{
					g1 = (GidListNode *)LLMDELETENODEL(g1, &this->gHead, &this->gTail, NULL, NULL, this->gidListMemMan);
					this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
				}

				u1 = u1->next;
				while(u1 != u2->next)
				{
					u1 = (UniListNode *)LLMDELETENODEL(u1, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
					this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
				}

				LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, 0, 0);

				cNode->data.aw     = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(tmpScaler->xAdvanceWidth16Dot16);
				cNode->data.width  = (uint16)(tmpScaler->width);
				cNode->data.fLeft  = (int16)(tmpScaler->fLeft26Dot6 >> 6);
				cNode->data.height = (uint16)(tmpScaler->height);
				cNode->data.ascent = (int16)(tmpScaler->fTop26Dot6 >> 6);

				
				SET_SYLLABLE_START_END(runNode->data.uStart);
				runNode->data.uStart->data.gLink = runNode->data.gStart;
				runNode->data.gStart->data.uLink = runNode->data.uStart;

				runNode->data.uEnd = runNode->data.uStart;
				runNode->data.gEnd = runNode->data.gStart;

				if(localTerminationCount != 0)
				{
					localTerminationCount = (uint16)(localTerminationCount - 1);
				}
			}

			
			getMappingInfoG(cNode,
				runNode->data.uStart, runNode->data.uEnd,
				runNode->data.gStart, runNode->data.gEnd,
				&u1, &u2, &g1, &g2);

			runNode->data.uEnd = u2;
			runNode->data.gEnd = g2;
			tmpLine->data.runEnd = runNode;

/*For fixing the Coverity Warning - Unintended sign extension (SIGN_EXTENSION)*/
#ifdef ENABLE_LP64_SUPPORT
			this->penX = (intptr_t)((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
#else
			this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
#endif
			SET_CUR_LAYOUT_PROPS_FROM_RUN(runNode);

			
			if(runNode->data.fontID != this->curFontID)
			{
				this->selectFont(runNode->data.fontID);
			}

			newArray[0] = cNode->data.gid;
			if(this->terminationArray == NULL)
			{
				for(i = 1;i <= localTerminationCount; i++)
				{
					newArray[i] = this->terminationUni.extenderGlyphID;
				}

				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
				placeHolder.cNode = cNode;
				this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
				replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount + 1));
				this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

				for(i = 0;i< localTerminationCount;i++)
				{
					cNode = cNode->next;
					cNode->data.width  = this->terminationUni.width;
					cNode->data.fLeft  = this->terminationUni.fLeft;
					cNode->data.height = this->terminationUni.height;
					cNode->data.ascent = this->terminationUni.ascent;
					cNode->data.aw     = this->terminationUni.aw;

					cNode->data.x = (uint16)(cNode->prev->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
					this->penX = this->penX + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
				}
			}
			else
			{
				for(i = 1;i <= localTerminationCount; i++)
				{
					newArray[i] = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i - 1]);
				}

				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
				placeHolder.cNode = cNode;
				this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
				replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount + 1));
				this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

				tmpScaler = this->fontInst.scaler;
				for(i = 0;i< localTerminationCount;i++)
				{
					cNode = cNode->next;
					LLM_RENDER_GLYPH_INTERNALLY(newArray[i + 1], 0, 0);
					cNode->data.width  = (uint16)(tmpScaler->width);
					cNode->data.fLeft  = (int16)(tmpScaler->fLeft26Dot6 >> 6);
					cNode->data.height = (uint16)(tmpScaler->height);
					cNode->data.ascent = (int16)(tmpScaler->fTop26Dot6 >> 6);
					cNode->data.aw     = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(tmpScaler->xAdvanceWidth16Dot16);

					cNode->data.x = (uint16)(cNode->prev->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
					this->penX = this->penX + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
				}
			}

#ifdef ENABLE_BIDIR
			
			if(isLtoR)
			{
				uint32 currTermiHeight = this->llmTerminationHeight;
				uint16 currtermiCount  = this->llmTerminationCount;

				this->llmTerminationHeight = 0;
				this->llmTerminationCount  = 0;
				if(isLtoR == 2)
				{
					tmpLine = tmpRecNode->data.lStart;
				}

				REFORMAT_PARA_BIDI(tmpRecNode, tmpLine);
				this->createLayoutLines(tmpLine->data.runStart, tmpLine->data.runEnd, tmpLine, tmpRecNode, 0);
				this->formatLineForBidi(tmpRecNode, tmpLine, tmpRecNode->data.lEnd);

				this->llmTerminationHeight = currTermiHeight;
				this->llmTerminationCount  = currtermiCount;
			}
#endif 
		}
	}

	if((runNode->data.gStart != NULL)
#ifdef ENABLE_BIDIR
		&& (isLtoR == 0x00)
#endif 
		)
	{
#ifdef ENABLE_BIDIR
		runNode->data.dgStart = runNode->data.gStart;
		runNode->data.dgEnd = runNode->data.gEnd;
		tmpLine->data.dRunEnd = tmpLine->data.runEnd;
		tmpLine->data.dRunStart = tmpLine->data.runStart;
#endif 

		runNode->data.width = (uint16)(RealPoint(this->penX) - runNode->data.x);
#ifdef ENABLE_WIDTH_LINE_BREAK
		runNode->data.width = (uint16)(runNode->data.width + cNode->prev->data.width - RealPoint(cNode->prev->data.aw));
#endif 

		
		tmpLine->data.x = 0;
		tmpLine->data.width = (uint16)(runNode->data.x + runNode->data.width - tmpLine->data.runStart->data.x);

		
		this->lastPenX = (this->penX + 0x8000) >>16;

		if(alignLineFlag == 0x01)
		{
			alignLineLayout(tmpLine, tmpRecNode, this->penX, 0);
		}
	}
}

#endif 

#ifdef ENABLE_SPACE_WRAP
void LLManager::llmSpaceWrap(LineListNode * line, RunListNode * run, LineRecListNode * recNode
#ifdef ENABLE_AVOID_RECTS
					  ,GidListNode * gStartNode, GidListNode * gEndNode, uint16 * avSpace
#endif 
							 )
{
	GidListNode * tmpNode = line->data.runEnd->data.gEnd;
	uint32 maxLineWidth = 0;

	if(line == recNode->data.lStart)
	{
		maxLineWidth = this->logicalWidth - (GET_REC_FIRSTINDENT(recNode) + GET_REC_RIGHTINDENT(recNode));
	}
	else
	{
		maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);
	}

#ifndef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	UNUSED(recNode);
#endif 
	uint16 xCo = GET_REC_LEFTINDENT(recNode);
	uint16 spaceWidth = 0;					
	GidListNode * endNode = line->data.runStart->data.gStart->prev;
	GidListNode * firstNode = run->data.gEnd->next;

#ifdef ENABLE_AVOID_RECTS
	uint8 avRectFlag = 0;
	if(gEndNode != NULL)
	{
		endNode = gEndNode;
		avRectFlag = 2;
	}
	else if(gStartNode != NULL)
	{
		tmpNode = gStartNode;
		avRectFlag = 1;
	}
#endif 

#ifndef ENABLE_AVOID_RECTS
	if(((uint32)(this->penX >> 16) > maxLineWidth) || (LLMLeftAligned != GET_REC_ALIGNMENT(recNode)))
#else
	if(LLMLeftAligned != GET_REC_ALIGNMENT(recNode))
#endif 
	{
		while((tmpNode != endNode) && IsSpace(tmpNode)
#ifdef ENABLE_CUSTOMRUN
			&& (run->data.objType == 0)
#endif 
			)			
		{								
			
			
			if( (run != line->data.runStart) && (tmpNode == run->data.gStart) )
			{
				run = run->prev;
			}
			tmpNode = tmpNode->prev;					
		}						

#ifdef ENABLE_AVOID_RECTS
		
#endif 
		{
			if(tmpNode != endNode)					
			{
				xCo = (uint16)(tmpNode->data.x + LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw));
				tmpNode = tmpNode->next;
			}
			else
			{
				tmpNode = line->data.runStart->data.gStart;
				xCo = GET_REC_RIGHTINDENT(recNode);
			}

			while((tmpNode != firstNode)
#ifdef ENABLE_AVOID_RECTS
				&& (IsSpace(tmpNode))
#endif 
				)	
			{						
				spaceWidth = (uint16)(spaceWidth + LLM_GNODE_GET_AW_DEVICE(tmpNode->data.aw));
				tmpNode->data.aw = 0;					
				tmpNode->data.x = xCo;			
				tmpNode = tmpNode->next;			
			}
		}

		
#ifdef ENABLE_AVOID_RECTS
		if(gStartNode != NULL)
		{
			(*avSpace) = spaceWidth;
		}

		if(avRectFlag == 0)
#endif 
		{
			this->penX = (F16Dot16)((xCo + spaceWidth) << 16);
			line->data.width = (uint16)(this->penX >> 16);
			run->data.width = (uint16)((xCo - run->data.x) + spaceWidth);

			
			this->penX = this->penX - (F16Dot16)(spaceWidth << 16);

			run->data.width = (uint16)(run->data.width - spaceWidth);
			line->data.width = (uint16)(line->data.width - spaceWidth);
		}

#ifdef ENABLE_AVOID_RECTS
		if(gStartNode == NULL)
#endif 
		{
			line->data.spaceFlag = 1;
		}
	}
}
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

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_FLOATING_OBJECT
void LLManager::insertRun(UniListNode * uNode,RunListNode *runNode,uint16 width, uint16 height, 
						  uint8 fltObjType,uint8 beforeFlag,uint16 fltImgIndex,
						  UniListNode ** tUniNode,RunListNode ** tRunNode)
{
	RunListNode * newRun;
	UniListNode * uTmp;
	GidListNode * gTmp;
	LineListNode * lineNode = runNode->data.line;
	LineRecListNode * recNode = lineNode->data.rec;
	uint8 doBreak = 1;
	RunListNode * tmpRunNode = runNode;
#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

	(*tUniNode) = uNode;
	(*tRunNode) = runNode;

	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.spaceFlag)
	{
		this->unWrapSpace(lineNode);
	}
#endif 


#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode,lineNode);
#endif 

	if((!beforeFlag) && (uNode == recNode->data.uEnd->prev))
	{
		doBreak = 0;
	}

	if(runNode->data.gStart != NULL)
	{
		
		
		if((uNode != runNode->data.uEnd) || (beforeFlag))
		{
			runNode = this->breakRun(uNode,tmpRunNode);
			
			if((beforeFlag == 0) && (tmpRunNode != runNode))
			{
				runNode = runNode->prev;
			}
		}

		if(beforeFlag)
		{
			newRun = (RunListNode *)LLMADDBEFORENODEL(runNode,&runHead,&runTail,&lineNode->data.runStart,
				&lineNode->data.runEnd,this->runListMemMan);
			newRun->data = runNode->data;

#ifdef ENABLE_BIDIR
			newRun->data.dPrev = newRun->prev;
			if(newRun->prev != NULL)
			{
				newRun->prev->data.dNext = newRun;
			}
			
			newRun->data.dNext = newRun->next;
			if(newRun->next != NULL)
			{
				newRun->next->data.dPrev = newRun->prev;
			}

			if(newRun == lineNode->data.runStart)
			{
				lineNode->data.dRunStart = newRun;
			}
#endif 

			uTmp = (UniListNode *)LLMADDBEFORENODEL(runNode->data.uStart,&uHead,&uTail,&runNode->data.uStart,
					&runNode->data.uEnd,this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

			LLM_ADD_BEFORE_GID_NODE(runNode->data.gStart, gTmp, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
			runNode->data.uStart = uTmp->next;
			runNode->data.gStart = gTmp->next;

			if(newRun == lineNode->data.runStart)
			{
				recNode->data.uStart = uTmp;
			}
#ifdef ENABLE_BIDIR
			runNode->data.dgStart = runNode->data.gStart;
#endif 
		}
		else
		{
			newRun = (RunListNode *)LLMADDAFTERNODEL(runNode,&runHead,&runTail,&lineNode->data.runStart,
				&lineNode->data.runEnd,this->runListMemMan);
			newRun->data = runNode->data;

#ifdef ENABLE_BIDIR
			newRun->data.dPrev = newRun->prev;
			if(newRun->prev != NULL)
			{
				newRun->prev->data.dNext = newRun;
			}
			
			newRun->data.dNext = newRun->next;
			if(newRun->next != NULL)
			{
				newRun->next->data.dPrev = newRun->prev;
			}

			if(newRun == lineNode->data.runEnd)
			{
				lineNode->data.dRunEnd = newRun;
			}
#endif 

			uTmp = (UniListNode *)LLMADDAFTERNODEL(runNode->data.uEnd,&uHead,&uTail,&runNode->data.uStart,
					&runNode->data.uEnd,this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

			LLM_ADD_AFTER_GID_NODE(runNode->data.gEnd, gTmp, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
			
			runNode->data.uEnd = uTmp->prev;
			runNode->data.gEnd = gTmp->prev;
#ifdef ENABLE_BIDIR
			runNode->data.dgEnd = runNode->data.gEnd;
#endif 
		}

		newRun->data.fontID = runNode->data.fontID;
		newRun->data.script = runNode->data.script;

	}
	else
	{
		newRun = runNode;

		uTmp = (UniListNode *)LLMADDBEFORENODEL(runNode->data.uStart,
			&uHead,&uTail,&runNode->data.uStart,&runNode->data.uEnd,this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

		
		recNode->data.uStart = uTmp;

		LLM_ADD_BEFORE_GID_NODE(recNode->data.uEnd->data.gLink, gTmp, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
		this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
	}

	
	uTmp->data.unicode = 0x0039;
	gTmp->data = freshGidListNodeData;

	gTmp->data.uLink = uTmp;
	uTmp->data.gLink = gTmp;
	newRun->data.uStart = newRun->data.uEnd = uTmp;
	newRun->data.gStart = newRun->data.gEnd = gTmp;
	SET_SYLLABLE_START(newRun->data.uStart);
	SET_SYLLABLE_END(newRun->data.uStart);

#ifdef ENABLE_BIDIR
	newRun->data.dNext = newRun->next;
	newRun->data.dPrev = newRun->prev;

	newRun->data.dgStart = newRun->data.dgEnd = gTmp;
#endif 

	newRun->data.objType    = fltObjType;
	newRun->data.imageIndex = fltImgIndex;

#ifdef ENABLE_ANCHOR_RUN
	newRun->data.deltaX = 0;
#endif 

	gTmp->data.width  = width;
	gTmp->data.aw     = LLM_GNODE_SET_AW_FROM_DEVICE(width);
	gTmp->data.height = height;
	gTmp->data.ascent = height;

	newRun->data.width  = width;
	newRun->data.height = height;
	newRun->data.ascent = height;

	this->reIndexUniNodes(recNode,recNode->data.lStart->data.runStart,recNode->data.lEnd->data.runEnd);
	this->reLocateLineNodes(recNode->data.lStart, recNode->data.lEnd->next);
	
#ifdef ENABLE_BIDIR
	if(isLtoR == 2)
	{
		lineNode = recNode->data.lStart;
	}

	if(isLtoR)
	{
		REFORMAT_PARA_BIDI(recNode,lineNode);
	}
#endif 

	this->createLayoutLines(lineNode->data.runStart,recNode->data.lEnd->data.runEnd,lineNode,recNode,1);

#ifdef ENABLE_BIDIR
	formatLineForBidi(recNode, lineNode, recNode->data.lEnd);
#endif 

	if(newRun->next != NULL)
	{
		(*tRunNode) = newRun->next;
	}
	else
	{
		(*tRunNode) = newRun;
	}
	(*tUniNode) = (*tRunNode)->data.uStart;
	
	recNode = recNode->next;
	while(recNode != this->rTail->next)
	{
		lineNode = recNode->data.lStart;
		do
		{
			LLM_CALCULATE_LINE_BASEY(lineNode, recNode);
			lineNode = lineNode->next;
		}while(lineNode != recNode->data.lEnd->next);

		recNode = recNode->next;
	}
}

#endif 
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

void 
LLManager::setSkewFactor(int8 skewFactor)
{
	
	if(this->userSkewFactor != skewFactor)
	{
		LLM_FLUSH_CACHE;
		
		this->userSkewFactor = skewFactor;
		
		
		if(this->fontStyle & LLMFontItalic)
		{
			this->skewFactor = this->userSkewFactor;
			this->setTransformation();
		}
	}
}

#if (!(defined LLM_NO_COLOR_LCD_FILTERS)) && (defined ENABLE_COLORBORDERS)
void
LLManager::setBorderWidth(uint8 borderWidth)
{
	if(this->borderWidth != borderWidth)
	{
		LLM_FLUSH_CACHE;
		
		this->borderWidth = borderWidth;

		if(this->fontStyle & LLMFontBordered)
		{
			
			this->filterParam.borderParams.dX = borderWidth;
			this->filterParam.borderParams.dY = borderWidth;
		}

	}
}
#endif 

#ifdef ENABLE_OUTLINEFILTER
void
LLManager::setOutlineWidth(uint8 outlineWidth)
{
	if(this->outlineWidth != outlineWidth )
	{
		LLM_FLUSH_CACHE;
		
		this->outlineWidth = outlineWidth;

		if(this->fontStyle & LLMFontOutlined)
		{
			
			this->filterParam.outlineParams.thickness = outlineWidth;
		}

	}
}
#endif 


void
LLManager::setBoldPercentage(uint8 boldPct)
{
	if(this->boldPercent != boldPct)
	{
		LLM_FLUSH_CACHE;
		
		this->boldPercent = boldPct;
#ifndef ENABLE_BOLD_OUTLINEFILTER
		if(this->fontStyle & LLMFontBold)
		{
			
			this->filterParam.boldParams.dX = (LLM_GET_INT_FONTSIZE(this->fontSize) * this->boldPercent)/100;
			
			if(this->filterParam.boldParams.dX == 0)
			{
				this->filterParam.boldParams.dX = 1;
			}			
		}
#endif 
	}
}

#ifdef ENABLE_FRACTIONAL_SIZE

void 
LLManager::setFracSizeMode(int mode)
{
	if(this->fracSizeMode != mode)
	{
		this->fracSizeMode = (uint8)mode;
		LLM_FLUSH_CACHE;
		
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

#ifdef ENABLE_LLM_WIDGET_SUPPORT

void LLManager::drawFromWidget(uint16 x,uint16 y)
{
	RENDER_GLYPH(x, y);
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
		LLM_FLUSH_CACHE;
		
		this->shadowWidth = shadowWidth;

		if((this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed))
		{
			
			this->filterParam.tvfilterParams.dX = shadowWidth;
		}

	}
}
#endif 


void
LLManager::reUpdateMParams()
{
	
	if(this->runHead->data.gStart != NULL)
	{
		GidListNode * gNode = this->gHead;
		GidListNode * gEnd = this->lHead->data.runEnd->data.gEnd->next;

		F16Dot16 tempPenX = 0;
		F16Dot16 tempAW = 0;
		F16Dot16 xValue = 0;

		uint32 maxLineWidth = this->logicalWidth - (GET_REC_FIRSTINDENT(this->rHead) + GET_REC_RIGHTINDENT(this->rHead));

		while(gNode != gEnd)
		{
			

			tempAW = ((F16Dot16)LLM_GNODE_GET_AW_REAL(gNode->data.aw));

#ifndef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
			xValue = (F16Dot16)(tempPenX + (gNode->data.fLeft << 16));
			if(this->mParam->minX > xValue)
			{
				this->mParam->minX = xValue;
			}

#ifdef ENABLE_LP64_SUPPORT
            xValue = (F16Dot16)((uint32_t)(gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
#else
			xValue = (F16Dot16)((gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
#endif /*ENABLE_LP64_SUPPORT*/
			if(this->mParam->maxRX < xValue)
			{
				this->mParam->maxRX = xValue;
			}
#else

#ifdef ENABLE_LP64_SUPPORT
            xValue = (F16Dot16)((uint32_t)(gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
#else
			xValue = (F16Dot16)((gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
#endif /*ENABLE_LP64_SUPPORT*/

			if(this->mParam->maxRX < xValue)
			{
				this->mParam->maxRX = xValue;
			}

			xValue = (F16Dot16)(tempPenX + (gNode->data.fLeft << 16));
			if(this->mParam->minX > xValue)
			{
				this->mParam->minX = xValue;
			}
#endif 

			if(this->mParam->maxAX < (tempPenX + tempAW))
			{
				this->mParam->maxAX = tempPenX + tempAW;
			}

			if(this->mParam->ascent < gNode->data.ascent)
			{
				this->mParam->ascent = gNode->data.ascent;
			}

			if(this->mParam->descent > (gNode->data.ascent - gNode->data.height))
			{
				this->mParam->descent = (int16)(gNode->data.ascent - gNode->data.height);
			}

			if( ((uint32)RealPoint(tempPenX + 0x8000) + gNode->data.width) <= maxLineWidth)
			{
				
				this->mParam->numGlyphs++;
			}

			
			tempPenX += tempAW;

			gNode = gNode->next;
		}
	}

}






