/*
 * LLMLine.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMLine.cpp,v 1.36 2012/03/02 11:10:32 manish Exp $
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


#ifdef ENABLE_LLE

#define DOES_RUN_NEED_POSTPROCESS(__runNode) (RUN_DATA(__runNode).style & flagDoesNeedsPostProcess)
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

#ifdef ENABLE_LLM_WIDGET_SUPPORT
#define __ADD_WIDGETMEM_RAM this->totalRAM += this->widgetMem->totRAM
#else
#define __ADD_WIDGETMEM_RAM
#endif 

#ifdef ENABLE_LLM_MEMORY_VALIDATION
#define getMemoryData													\
	int memID = 0;														\
	this->totalRAM = 0;													\
	this->totalRAM += this->commonMemObject->totRAM;					\
	this->totalRAM += this->clistMemObject->totRAM;						\
	__ADD_WIDGETMEM_RAM;												\
	this->totalRAM += this->cache->mem->totRAM;							\
	this->totalRAM += (maxFontNum * sizeof(LLMFont));					\
	for(memID = 0; memID < maxFontNum; memID++)							\
	{																	\
		if(this->llmFontArray[memID].mem != NULL)						\
		{																\
			this->totalRAM += this->llmFontArray[memID].mem->totRAM;	\
		}													\
	}
#endif 


#define FRESH_RUNDATA_FONT_ID			0								
#define FRESH_RUNDATA_SIZE				0								
#define FRESH_RUNDATA_STYLE				0								
#ifdef ENABLE_LLM_EXTENSION
#define FRESH_RUNDATA_ORISTYLE			0								
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
#define FRESH_RUNDATA_FCOLOR			LLM_GET_COLOR(0, 0, 0)			
#define FRESH_RUNDATA_BCOLOR			LLM_GET_COLOR(0xFF, 0xFF, 0xFF)	
#endif 

#ifdef LLM_NEED_SCRIPT
	
	
	

#define FRESH_RUNDATA_SCRIPT			LLM_SCR_NONE					
#define FRESH_RUNDATA_LANG				(uint16)OTF_LANGSYS_DEFAULT	
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
#define FRESH_RUNDATA_INTERCHARSPACE	0								
#endif 
#define FRESH_RUNDATA_DELTAY			0								

#ifdef ENABLE_LINES_STYLES
#define FRESH_RUNDATA_LINE_STYLE		0								
#endif 
#ifdef ENABLE_LINE_COLOR
#define FRESH_RUNDATA_LINECOLOR_ARR		{ 0, 0, 0 }					
#endif 

#ifdef ENABLE_COLORBORDERS
#define FRESH_RUNDATA_BORDER_COLOR		LLM_GET_COLOR(0, 0, 0)
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
#define FRESH_RUNDATA_SHADOW_COLOR		LLM_GET_COLOR(192, 192, 192)
#endif 
#ifdef ENABLE_RUN_LEVEL_ALPHA
#define FRESH_RUNDATA_ALPHA_FACTOR		100								
#endif 
#endif 

#ifdef ENABLE_BIDIR
#define FRESH_RUNDATA_BLEVEL			0								
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
#define FRESH_RUNDATA_ALIAS_MODE		0								
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
#define FRESH_RUNDATA_GSUBPOSPTR		NULL							
#endif 

#ifdef ENABLE_RUNDATA_CACHE
#define FRESH_RUNDATA_NUM_RUNS			1								

#define FRESH_RUNDATA_RUN_KEY			0								
#define FRESH_RUNDATA_NEXT_KEY_RUN		NULL							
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

static const LogicalLineRecord freshLineRecord = { 
	0,													
	0,													
	0,													
	0,													
	0,													

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
#ifdef ENABLE_LINEGAP
	0,													
	0,													
	0,													
#endif 

#ifdef ENABLE_TABSTOP
	NULL,												
	0,													
#endif 
#endif 

	NULL,												
	NULL,												
	NULL,												
	NULL,												
	NULL,												
	0,													
	0,													
	
#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	0,													
	0,													
	0,													
	0,													
	0,													
	0,													
#endif 

#ifdef ENABLE_BIDIR
	0,													
#endif 
	
#ifdef ENABLE_AVOID_RECTS
	0,													
#endif 
 };

static const LayoutLine freshLine = { 
	0,													
	0,													
	0,													
	0,													
	0,													
	0,													
	0,													
	NULL,												
	NULL,												

#ifdef ENABLE_BIDIR
	NULL,												
	NULL,												
#endif 

	NULL,												
	
#ifdef ENABLE_RUNTIME_METRICSCHECK
	0,													
	0,													
#endif 
	
#ifdef ENABLE_BIDIR
	0,													
#endif 

#ifdef ENABLE_SPACE_WRAP
	0,													
#endif 

	0,													
 };

static const GidListNodeData freshGidListNodeData = { 
	FRESH_GIDDATA_ULINK,								
	FRESH_GIDDATA_GID,									
	FRESH_GIDDATA_X,									
	FRESH_GIDDATA_WIDTH,								
	FRESH_GIDDATA_HEIGHT,								
	FRESH_GIDDATA_ASCENT,								
	FRESH_GIDDATA_FLEFT,								
	FRESH_GIDDATA_AW,									
	FRESH_GIDDATA_GSUBTAGS,								
	FRESH_GIDDATA_RDATA,								

#ifdef ENABLE_BIDIR
	FRESH_GIDDATA_DNEXT,								
	FRESH_GIDDATA_DPREV,								
	FRESH_GIDDATA_BLEVEL,								
	FRESH_GIDDATA_BTYPE,								
	FRESH_GIDDATA_UNIDATA,								
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
	FRESH_GIDDATA_RELDATA,								
#endif 
	
#ifdef ENABLE_FRACTIONAL_SIZE
	FRESH_GIDDATA_FRACX,								
#ifdef ENABLE_Y_FRAC
	FRESH_GIDDATA_FRACY,								
#endif 
#endif 
	
#ifdef ENABLE_OTF_PREPROCESSING
	FRESH_GIDDATA_APPLYGPOS,							
#endif 
 };

static const GidListNode freshGidListNode = { 
	NULL,												
	NULL,												
	
	{	
		FRESH_GIDDATA_ULINK,							
		FRESH_GIDDATA_GID,								
		FRESH_GIDDATA_X,								
		FRESH_GIDDATA_WIDTH,							
		FRESH_GIDDATA_HEIGHT,							
		FRESH_GIDDATA_ASCENT,							
		FRESH_GIDDATA_FLEFT,							
		FRESH_GIDDATA_AW,								
		FRESH_GIDDATA_GSUBTAGS,							
		FRESH_GIDDATA_RDATA,							

#ifdef ENABLE_BIDIR
		FRESH_GIDDATA_DNEXT,							
		FRESH_GIDDATA_DPREV,							
		FRESH_GIDDATA_BLEVEL,							
		FRESH_GIDDATA_BTYPE,							
		FRESH_GIDDATA_UNIDATA,							
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
		FRESH_GIDDATA_RELDATA,							
#endif 
		
#ifdef ENABLE_FRACTIONAL_SIZE
		FRESH_GIDDATA_FRACX,							
#ifdef ENABLE_Y_FRAC
		FRESH_GIDDATA_FRACY,							
#endif 
#endif 
		
#ifdef ENABLE_OTF_PREPROCESSING
		FRESH_GIDDATA_APPLYGPOS,						
#endif 
	}
 };

static const RunData freshRunData =
{
	FRESH_RUNDATA_FONT_ID,					
	FRESH_RUNDATA_SIZE,						
	FRESH_RUNDATA_STYLE,					
#ifdef ENABLE_LLM_EXTENSION
	FRESH_RUNDATA_ORISTYLE,					
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
	FRESH_RUNDATA_FCOLOR,					
	FRESH_RUNDATA_BCOLOR,					
#endif 

#ifdef LLM_NEED_SCRIPT
	
	FRESH_RUNDATA_SCRIPT,					
	FRESH_RUNDATA_LANG,						
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	FRESH_RUNDATA_INTERCHARSPACE,			
#endif 
	FRESH_RUNDATA_DELTAY,					

#ifdef ENABLE_LINES_STYLES
	FRESH_RUNDATA_LINE_STYLE,				
#endif 
#ifdef ENABLE_LINE_COLOR
	FRESH_RUNDATA_LINECOLOR_ARR,			
#endif 

#ifdef ENABLE_COLORBORDERS
	FRESH_RUNDATA_BORDER_COLOR,
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	FRESH_RUNDATA_SHADOW_COLOR,
#endif 
#ifdef ENABLE_RUN_LEVEL_ALPHA
	FRESH_RUNDATA_ALPHA_FACTOR,				
#endif 
#endif 

#ifdef ENABLE_BIDIR
	FRESH_RUNDATA_BLEVEL,					
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	FRESH_RUNDATA_ALIAS_MODE,				
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
	FRESH_RUNDATA_GSUBPOSPTR,				
#endif 

#ifdef ENABLE_RUNDATA_CACHE
	FRESH_RUNDATA_NUM_RUNS,					

	FRESH_RUNDATA_RUN_KEY,					
	FRESH_RUNDATA_NEXT_KEY_RUN,				
#endif 
};

static const LLMRun freshLLMRun =
{
	0,								
	0,								
	0,								
	0,								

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

#ifdef ENABLE_RUNDATA_CACHE
	NULL,							
#else
	{
		FRESH_RUNDATA_FONT_ID,
		FRESH_RUNDATA_SIZE,
		FRESH_RUNDATA_STYLE
#ifdef ENABLE_LLM_EXTENSION
		, FRESH_RUNDATA_ORISTYLE
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
		, FRESH_RUNDATA_FCOLOR		
		, FRESH_RUNDATA_BCOLOR
#endif 

#ifdef LLM_NEED_SCRIPT
		, FRESH_RUNDATA_SCRIPT
		, FRESH_RUNDATA_LANG
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
		, FRESH_RUNDATA_INTERCHARSPACE
#endif 
		, FRESH_RUNDATA_DELTAY

#ifdef ENABLE_LINES_STYLES
		, FRESH_RUNDATA_LINE_STYLE
#endif 
	
#ifdef ENABLE_LINE_COLOR
		, FRESH_RUNDATA_LINECOLOR_ARR
#endif 

#ifdef ENABLE_COLORBORDERS
		, FRESH_RUNDATA_BORDER_COLOR
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
		, FRESH_RUNDATA_SHADOW_COLOR
#endif 

#ifdef ENABLE_RUN_LEVEL_ALPHA
		, FRESH_RUNDATA_ALPHA_FACTOR
#endif 
#endif 

#ifdef ENABLE_BIDIR
		, FRESH_RUNDATA_BLEVEL
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
		, FRESH_RUNDATA_ALIAS_MODE
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
		
		, FRESH_RUNDATA_GSUBPOSPTR
#endif 
	},								
#endif 

	0,								
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_ANCHOR_RUN)
	0,								
#endif 

	0,								

#if (defined ENABLE_FLOATING_OBJECT) || (defined ENABLE_UNICODE_IMAGE_MAPPING)
	0xFFFF,								
	0,									
#endif 
};

static const LLMFontStyle lineStyleArray[3] =
{
	LLMFontUnderlined,
	LLMFontStrikethrough,
	LLMFontOverlined
};

static const LLMFontStyle flagDoesNeedsPostProcess = (LLMFontStyle)(LLMFontUnderlined | LLMFontStrikethrough | LLMFontOverlined);

static const LLMLineType lineTypeArray[3] =
{
	LLMUnderline,
	LLMStrikethru,
	LLMOverline	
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
void getUniDataValues (UniListNode * pStart, UniListNode * pEnd INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv));
void checkAndBreakRun (RunListNode ** runStart, RunListNode ** runEnd, RunListNode ** runHead, RunListNode ** runTail, LLMMemMan * rMemMan);
#ifdef ENABLE_BIDI_MIRRORING
uint16 Decl_LLM_Get_Mirror_Unicode;
#endif 
#endif 

#ifdef __cplusplus
}
#endif  


void
LLManager::freeFont(LLMFont * llmFont)
{
	LLM_AssureInternalState((llmFont != NULL), LLM_ERR_INTERNAL_FREE_FONT);

	if(
#ifdef ENABLE_GRACEFUL_HANDLING
		(this->llmEnv.numAPIs) || 
#endif 
		((this->errCode = LLM_ENV_SETJMP) == 0))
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
#ifdef ENABLE_OTF_PREPROCESSING
			
			if(llmFont->covRangeSetFlag == 1)
			{
				freeCovRange(llmFont->covRange);
			}

#endif 	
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



#ifdef ENABLE_FONT_FILE_SUPPORT
uint8 *
LLManager::loadFileData(const char * fileName, uint32 * dataLength, tsiMemObject * mem)
{
	uint8 * data =  NULL;
	uint32 length = 0;
	uint32 count;
	
	FILE *filePtr;

	filePtr = fopen((const char *)fileName, "rb");

	LLM_AssureInternalState((mem != NULL), LLM_ERR_INTERNAL_LOAD_FILE_DATA);
	LLM_AssureInternalState((fileName != NULL), LLM_ERR_INTERNAL_LOAD_FILE_DATA);

	if (filePtr != NULL)
	{
		
		fseek( filePtr, 0L, SEEK_END );
		
		length = (uint32)ftell( filePtr );
		
		errCode = fseek( filePtr, 0L, SEEK_SET );
		
		data = (uint8*)tsi_AllocMem(mem, sizeof( uint8 ) * length);
		LLM_AssureInternalState(( data != NULL ), LLM_ERR_INTERNAL_LOAD_FILE_DATA);
		
		count = (uint32)fread( data, sizeof( uint8 ), length, filePtr );
		LLM_AssureInternalState((count == length), LLM_ERR_INTERNAL_LOAD_FILE_DATA);
		
		fclose(filePtr);
	}

	*dataLength = length;
	return data;

}

#endif 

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
		while(i < maxFontNum)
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
		i = maxFontNum;
	} 


	if(i < maxFontNum)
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
#endif 

void
LLManager :: setTransformation()
{
	F16Dot16 fontSize = (F16Dot16)LLM_GET_FIXED_FONTSIZE(this->fontSize);

#ifndef ENABLE_TINY_PROFILE
	if(fontInst.sizeRatio != 0)
	{
		fontSize = (fontSize *  fontInst.sizeRatio)/100;

		
		if(fontSize < 0x00008000)
		{
			fontSize = 0x00010000;
		}
	}
#endif 

#ifdef ENABLE_CHAR_TRANSFORMATION
	if ( ! this->glyphTransMatType )
	{
#endif 

		
		transMat.t00 = (F16Dot16)fontSize;
#ifndef ENABLE_TINY_PROFILE
		transMat.t01 = ((F16Dot16)(this->skewFactor * fontSize) >> 7);
#else
        transMat.t01 = 0;
#endif 
		transMat.t10 = 0;
		transMat.t11 = (F16Dot16)fontSize;

#ifndef ENABLE_TINY_PROFILE
		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, this->enableSbits, &errCode );
#else
        T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &transMat, 0, &errCode );
#endif 

#ifdef ENABLE_CHAR_TRANSFORMATION
	}
	else
	{
		T2K_TRANS_MATRIX tempMat;

		tempMat.t00 = util_FixMul(glyphTransMat.t00 , fontSize);
		tempMat.t01 = util_FixMul(glyphTransMat.t01 , fontSize);
		tempMat.t10 = util_FixMul(glyphTransMat.t10 , fontSize);
		tempMat.t11 = util_FixMul(glyphTransMat.t11 , fontSize);

		T2K_NewTransformation( fontInst.scaler, TRUE, this->xRes , this->yRes, &tempMat, this->enableSbits, &errCode );
	} 
#endif 

	LLM_AssertZeroError();
}



uint16
LLManager :: convertCharArrToGlyphIDArr(RunListNode * runNode INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv) INCLUDE_EXC_OTF(uint8 gidCall))
{
	register LLMRun * run = &runNode->data;
	register UniListNode * uNode = run->uStart;
	UniListNode * uEndNext = run->uEnd->next;

#ifdef LLM_DEBUG_PRINT
	printf("The UniArray:  ");
#endif 

	
	selectFont(RUN_DATA(runNode).fontID);

#ifdef ENABLE_NATIVE_OTF
	if(!gidCall)
#endif 
	{

		for (; (uNode->data.unicode != 0x00) && (uNode != uEndNext); )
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
				uNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, LLM_Get_Mirror_Unicode(uNode, llmEnv));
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
	}

#ifdef ENABLE_NATIVE_OTF
	
	else
	{
		
		register GidListNode * gNode = uNode->data.gLink;
		GidListNode * gEndNext = run->gEnd->next;

		for (; (gNode->data.gid != 0x00) && (gNode != gEndNext); )
		{
#ifndef ENABLE_TAB_PROCESSING
			
			if(gNode->data.gid == UNICODE_TAB)
			{
				
				gNode->data.uLink->data.unicode = UNICODE_SPACE;
			}
#endif 

#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
			if((gNode->data.gid >= UNICODE_ZWNJ) && (gNode->data.gid <= UNICODE_NNBSP)) 
			{
				if((gNode->data.gid <= UNICODE_RLM) || (gNode->data.gid >= UNICODE_LRE))
				{
					
					gNode->data.gid = UNICODE_FORMATTING_CHAR;
					gNode->data.width = 0;
					gNode->data.height = 0;
					gNode->data.ascent = 0;
					gNode->data.aw = 0;
					goto GOTO_NEXT_GID;
				}
			}
#endif 
			
#ifdef ENABLE_BIDI_MIRRORING
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
			if(LLMNoBidi != this->bidirControl)
#endif 
			{
				gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, LLM_Get_Mirror_Unicode_fromGID(uNode, gNode, llmEnv));
			}
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
			else
			{
				gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, gNode->data.gid);
			}
#endif 
#else
			gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, gNode->data.gid);
#endif 
			
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
		GOTO_NEXT_GID:
#endif 

			gNode = gNode->next;
		}
	}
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


#ifdef ENABLE_DELTA_LAYOUT
	RunListNode * runLastDone = NULL;
	UniListNode * uLastDone = NULL;
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	uint16 lineCount = 0;
	uint8 terminationFlag = 0x00;
#endif 

#ifdef ENABLE_NEW_RUN_CALLBACK
	this->uniCallback.index = 0;
#endif 

#ifndef ENABLE_TINY_PROFILE
	
	this->isLastParaDone = 0;
#endif 

#ifdef ENABLE_DELTA_LAYOUT
	if(!isDeltaLayout)
#endif 
	{
#ifndef ENABLE_TINY_PROFILE
		this->startX = (uint16)(this->leftIndent + X);
#else
        this->startX = (uint16)(X);
#endif 
		this->startY = (uint16)Y;
	} 

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	this->numRuns = 0x00;
	this->currRunIndex = 0x00;
	this->currGPOSGidInd = 0x00;
	this->prevGPOSGidInd = 0x00;
	uint16 numRecords = 0x00;
#endif 

#ifndef ENABLE_TINY_PROFILE
	if(gHead != NULL)
#endif 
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
#ifdef ENABLE_DIRECT_GPOS_ACCESS
				numRecords++;
#endif 

				
				LLM_COPY_OBJECT(lRecord->data, freshLineRecord);

				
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

#ifdef ENABLE_RUNDATA_CACHE
		RunDataListNode * currRunDataPtr, * lastRunKeyHead = NULL;
		uint8 isSameDataNode = 0;
#endif 

		RunData * runData;

		for(uNode = uHead; uNode->data.unicode != 0; uNode = uNode->next, i++)
		{
#ifdef ENABLE_DELTA_LAYOUT
			
			if(isDeltaLayout)
			{
				if(deltaLayoutCall == 0)
				{
					lRecord = (LineRecListNode *)LLMADDNODEL(&this->rHead, &this->rTail, this->recListMemMan);
					
					LLM_COPY_OBJECT(lRecord->data, freshLineRecord);

					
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
				LLM_AssureValidInput((lastNode->prev != NULL), LLM_ERR_INTERNAL_LAYOUTING_ERROR);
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
#ifndef ENABLE_TINY_PROFILE
				this->numLineCount = (uint16)(this->numLineCount + 1);
#endif 

				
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
				
				getUniDataValues(lastNode, lRecord->data.uEnd->prev INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

				
				
				
				lRecord->data.embedLevel = LLM_FORMATBIDIRPARA( lRecord->data.uStart->data.gLink,
					                              
												  lRecord->data.uEnd->prev->data.gLink, this->bidirControl, &this->llmEnv);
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
					
					LLM_COPY_OBJECT(lRun->data, freshLLMRun);

					if(lRun == NULL)
					{
						
						return 0;
					}

					if(rRunStart == NULL)
					{
						
						rRunStart = lRun;
					}

#ifdef ENABLE_RUNDATA_CACHE
					currRunDataPtr = lRun->data.runDataPtr = (RunDataListNode *) LLMADDNODEL(&this->runDataHead, &this->runDataTail, this->runDataMemMan);
					LLM_COPY_OBJECT(currRunDataPtr->data, freshRunData);

					if(!lastRunKeyHead)
					{
						lastRunKeyHead = this->runDataHead;
					}
#endif 

					runData = &(RUN_DATA(lRun));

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
							  ,runData
							);

					lastNode = (UniListNode *)lRun->data.uEnd;

#ifdef ENABLE_NEW_RUN_CALLBACK
					if(LLM_GET_NEED_CALLBACK(lRun))
					{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
						
						this->flagSenseFontSelect = 0;
#endif 

						LLM_AssureValidInput((this->uniCallback.method != NULL), LLM_ERR_INVALID_INPUT_UNICALLBACK_METHOD_UNSET);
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
							runData->fontID = this->curFontID;
						}

#ifdef ENABLE_PARAGRAPH_UPDATE_CALLBACK
						UPDATE_RECORD_PROPS(lRecord);
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
						runData->gsubposPtr = this->rLevelOTF.callbackOTFPtr;
						this->rLevelOTF.callbackOTFPtr = NULL;
#endif 
					}
#endif 


					runData->size = this->fontSize;
#ifndef ENABLE_TINY_PROFILE
					runData->style = (uint16)this->fontStyle;
#endif 

#ifdef ENABLE_LLM_EXTENSION
					if(this->getValidFontAndStyle(runData->style, runData->fontID, &selectedFontId, &newFontSyle) == 1)
					{
						runData->oriStyle = runData->style;
						runData->fontID = (uint16)selectedFontId;
						runData->style = (uint16)newFontSyle;
					}
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
					runData->fColor = this->foreColor;
					runData->bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
					runData->interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
					runData->lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
					runData->lineColorArray[0] = this->lineColorArray[0];
					runData->lineColorArray[1] = this->lineColorArray[1];
					runData->lineColorArray[2] = this->lineColorArray[2];
#endif 

#ifdef ENABLE_COLORBORDERS
					runData->borderColor = LLM_GET_COLOR(this->outR, this->outG, this->outB);
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
					runData->shadowColor = LLM_GET_COLOR(this->shadowR, this->shadowG, this->shadowB);
#endif 

#ifdef ENABLE_RUN_LEVEL_ALPHA
					runData->alphaFactor = this->alphaFactor;
#endif 
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
#ifndef LLM_COLOR_FORMAT_MONO
					runData->aliasingMode = this->aliasMode;
#endif 
#endif 

#ifdef ENABLE_RUNDATA_CACHE
					
					currRunDataPtr->data.runKey = calculateRunKey(&currRunDataPtr->data);

					if(currRunDataPtr->data.runKey != this->runDataHead->data.runKey)
					{
						lastRunKeyHead->data.nextKeyRun = currRunDataPtr;
						lastRunKeyHead = currRunDataPtr;
					}

					currRunDataPtr = lRun->data.runDataPtr = this->searchRunDataPtr(currRunDataPtr, &isSameDataNode);
#endif 

#ifdef ENABLE_NATIVE_OTF
					
					if(isNativeOTFApplied)
					{
						
						applyPanoOTF(lRun);
					}
					else
#endif 
					{
						
						convertCharArrToGlyphIDArr(lRun INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
					}

					
					lRun->data.ascent = this->maxAscent;
					lRun->data.height = (uint16)(this->maxDescent + this->maxAscent);

					
					createPlaceHolder(&this->placeHolder, lRun->data.uStart, lRun->data.uEnd, &lRun->data.gStart, &lRun->data.gEnd);
#ifndef ENABLE_TINY_PROFILE
					this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
#endif 

#ifdef ENABLE_COMPLEX_SHAPING
					if((fontInst.isOTF == 1) || ((runData->script == LLM_SCR_HEBREW) || (runData->script == LLM_SCR_THAI)))
					{
						
						shapingApplied = applyShaping(&lRun->data);
					}
#endif 

#ifdef ENABLE_OTF
				   
					if(fontInst.isOTF == 1)
					{
#ifdef ENABLE_RUN_LEVEL_OTF
						
						this->applyMarkedFeatures(1);
						this->applyMarkedFeatures(0);
#endif 
#ifdef ENABLE_COMPLEX_SHAPING
						applyOTF(runData->script, runData->lang, shapingApplied
#ifdef ENABLE_RUN_LEVEL_OTF
						, lRun
#endif 
						);
#else
						applyOTF();
#endif 
					}
#endif 

#ifdef ENABLE_MATRA_ADJUST
					if(shapingApplied && (this->placeHolder.numAdjs != 0))
					{
						
						applyMpreAdjusts(&this->placeHolder);
#ifdef ENABLE_BIDIR
						
						lRun->data.dgStart = lRun->data.gStart;
						lRun->data.dgEnd = lRun->data.gEnd;
#endif 
					}
#endif 

#ifndef ENABLE_TINY_PROFILE
					this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
#endif 
#ifdef ENABLE_DIRECT_GPOS_ACCESS
					this->numRuns++;
#endif 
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
#ifndef ENABLE_DIRECT_GPOS_ACCESS
					
					createLayoutLines(rRunStart, lRun, lRecord->data.lStart, lRecord);

#ifndef ENABLE_TINY_PROFILE
					if(textWrapping == 0)
					{
						lRecord->data.lEnd = lRecord->data.lStart;
					}
#endif 

#ifdef ENABLE_BIDIR
					formatLineForBidi(lRecord, lRecord->data.lStart, lRecord->data.lEnd);
#endif 
					UPDATE_RECORD_BASEY(lRecord)
#else
#ifdef ENABLE_BOLT_ENDLINE_FEED
					

					UniListNode * tmpUNode = NULL;
					GidListNode * tmpGNode = NULL;
					lRun = (RunListNode *)LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);
					lRun->data = freshLLMRun;
					
					
					RUN_DATA(lRun).bLevel = (uint8)(RUN_DATA(lRun->prev).bLevel + 1);

					LLM_AssureInternalState((lRun->prev != NULL), LLM_ERR_INTERNAL_LAYOUTING_ERROR);
					RUN_DATA(lRun).script = LLM_SCR_LATIN;
					RUN_DATA(lRun).fontID = this->curFontID;
					RUN_DATA(lRun).size = RUN_DATA(lRun->prev).size;

					tmpUNode = lRun->prev->data.uEnd;
					tmpUNode = (UniListNode *)LLMADDAFTERNODEL(tmpUNode, &uHead, &uTail, &lRun->data.uStart, &lRun->data.uEnd, this->uniListMemMan);
					tmpUNode->data.unicode = 0x000A;
					SET_SYLLABLE_START_END(tmpUNode);

					tmpGNode = lRun->prev->data.gEnd;
					tmpGNode = (GidListNode *)LLMADDAFTERNODEL(tmpGNode, &gHead, &gTail, &lRun->data.gStart, &lRun->data.gEnd, this->gidListMemMan);
					tmpGNode->data = freshGidListNodeData;
					tmpGNode->data.uLink = tmpUNode;
					tmpUNode->data.gLink = tmpGNode;
#ifdef ENABLE_BIDIR
					tmpGNode->data.unidata = getUniDataValue(tmpUNode->data.unicode);
					lRun->data.dgStart = lRun->data.dgEnd = tmpGNode;
#endif
#endif 
					lRecord->data.lStart->data.runStart = rRunStart;
					lRecord->data.lStart->data.runEnd   = lRun;
#endif 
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

				LLM_COPY_OBJECT(lNode->data, freshLine);

				
				lRun = (RunListNode *)LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);

				lNode->data.runStart = lNode->data.runEnd = lRun;

#ifdef ENABLE_BIDIR
				lNode->data.dRunStart = lRun;
				lNode->data.dRunEnd = lRun;
#endif 

				LLM_COPY_OBJECT(lRun->data, freshLLMRun);

#ifdef ENABLE_RUNDATA_CACHE
				currRunDataPtr = lRun->data.runDataPtr = (RunDataListNode *) LLMADDNODEL(&this->runDataHead, &this->runDataTail, this->runDataMemMan);
				LLM_COPY_OBJECT(currRunDataPtr->data, freshRunData);

				if(!lastRunKeyHead)
				{
					lastRunKeyHead = this->runDataHead;
				}
#endif 

				runData = &(RUN_DATA(lRun));

				lRun->data.line = lNode;

#ifdef ENABLE_NEW_RUN_CALLBACK
				if((uniCallback.index < uniCallback.length) && ((((uint32)lRecord->data.uniStart) == this->uniCallback.array[uniCallback.index])))
				{
					this->uniCallback.index ++;
					LLM_AssureInternalState((this->uniCallback.method != NULL), LLM_ERR_INTERNAL_LAYOUTING_ERROR);
					this->uniCallback.method(this, lRecord->data.uniStart, uniCallback.handle);

#ifdef ENABLE_RUN_LEVEL_OTF
					runData->gsubposPtr = this->rLevelOTF.callbackOTFPtr;
					this->rLevelOTF.callbackOTFPtr = NULL;
#endif 
				}
#endif 

				lRun->data.uStart = lRun->data.uEnd = lRecord->data.uStart;

				lRun->data.x = GET_REC_FIRSTINDENT(lRecord);
				lRun->data.width = 0;

				lRun->data.ascent = this->maxAscent;
				lRun->data.height = (uint16)(this->maxDescent + this->maxAscent);

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
				runData->fontID = this->defaultFontID;
#else
				runData->fontID = this->curFontID;
#endif 
				runData->size = this->fontSize;
				
#ifndef ENABLE_TINY_PROFILE
				runData->style = (uint16)(this->fontStyle);
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
				runData->fColor = this->foreColor;
				runData->bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
				runData->interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
				runData->lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
				runData->lineColorArray[0] = this->lineColorArray[0];
				runData->lineColorArray[1] = this->lineColorArray[1];
				runData->lineColorArray[2] = this->lineColorArray[2];
#endif 				
#endif 

#ifdef ENABLE_RUNDATA_CACHE
				
				currRunDataPtr->data.runKey = calculateRunKey(&currRunDataPtr->data);

				if(currRunDataPtr->data.runKey != this->runDataHead->data.runKey)
				{
					lastRunKeyHead->data.nextKeyRun = currRunDataPtr;
					lastRunKeyHead = currRunDataPtr;
				}

				currRunDataPtr = lRun->data.runDataPtr = this->searchRunDataPtr(currRunDataPtr, &isSameDataNode);
#endif 

				
				lRecord->data.lEnd = lRecord->data.lStart;

				UPDATE_LLM_LINE(lNode, lRun);
				alignLineLayout(lNode, lRecord
#ifndef ENABLE_TINY_PROFILE
								, 0
#endif 
								);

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
						tmpLine = tmpRecNode->data.lEnd;

						this->llmTerminationCount = (uint16)(lRecord->data.lineStart + lNode->data.index);
					}

					this->applyTerminationStyle(tmpRecNode, tmpLine, terminationFlag);
#ifdef ENABLE_BIDIR
					if(terminationFlag == 0x00)
					{
						formatLineForBidi(tmpRecNode, tmpLine, tmpRecNode->data.lEnd);
					}
#endif 

#ifdef ENABLE_LLE_STRING_METRICS
					
					if(this->mParam)
					{
						
						reUpdateMParams();
					}
#endif 

					goto APPLY_TERMINATION;
				}
#endif 

#ifdef ENABLE_LLE_STRING_METRICS
				
				if(this->mParam)
				{
					
					reUpdateMParams();

					
					deleteNodes(0);
				}
#endif 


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

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	uint32 gposLength = 0;
	RunListNode * tmpRun = this->runHead;

#ifdef ENABLE_BOLT_ENDLINE_FEED
	this->numRuns = this->numRuns + numRecords;
#else
	
	if(this->numRuns)
#endif 
	{
		this->gposStruct = (LLMGPOSStruct *)CLIENT_MALLOC(sizeof(LLMGPOSStruct) * this->numRuns);
	}

	for(int ii = 0; ii < this->numRuns; ii++)
	{
		this->gposStruct[ii].gposArrayLen = 0x00;
		this->gposStruct[ii].gidCount = 0;
		this->gposStruct[ii].gposArrayCount = 0;
		this->gposStruct[ii].gposArray = NULL;
		this->gposStruct[ii].gposFinalArrayLen = 0;

		if(LLMisScriptComplex((LLMScriptName)RUN_DATA(tmpRun).script INCLUDE_ARG_GRACEFULLY(&this->llmEnv)))
		{
			gposLength = (uint32)(tmpRun->data.uEnd->data.index - tmpRun->data.uStart->data.index + 1);

			this->gposStruct[ii].gposArrayLen = gposLength;
			if(this->gposStruct[ii].gposArray == NULL)
			{
				this->gposStruct[ii].gposFinalArrayLen = gposLength;
				this->gposStruct[ii].gposArray = (uint8 *)CLIENT_MALLOC(gposLength * sizeof(uint8));
			}
			else if(gposLength > this->gposStruct[ii].gposFinalArrayLen)
			{
				this->gposStruct[ii].gposFinalArrayLen = gposLength;
				this->gposStruct[ii].gposArray = (uint8 *)CLIENT_REALLOC(this->gposStruct[ii].gposArray, (gposLength * sizeof(uint8)));
			}
		}
		tmpRun = tmpRun->next;
	}

	LineRecListNode * tmpRecNode = this->rHead;
	while(tmpRecNode != NULL)
	{
		if(tmpRecNode->data.uEnd != tmpRecNode->data.uStart)
		{
			createLayoutLines(tmpRecNode->data.lStart->data.runStart, tmpRecNode->data.lEnd->data.runEnd, tmpRecNode->data.lStart, tmpRecNode);

			if(textWrapping == 0)
			{
				tmpRecNode->data.lEnd = tmpRecNode->data.lStart;
			}

#ifdef ENABLE_BIDIR
			formatLineForBidi(tmpRecNode, tmpRecNode->data.lStart, tmpRecNode->data.lEnd);
#endif 
			UPDATE_RECORD_BASEY(tmpRecNode)
		}
		else
		{
			this->currRunIndex++;
			lNode = tmpRecNode->data.lStart;
			UPDATE_LLM_LINE(lNode, lNode->data.runStart);
			alignLineLayout(lNode, tmpRecNode
#ifndef ENABLE_TINY_PROFILE
							, 0
#endif 
							);

			LLM_CALCULATE_LINE_BASEY(lNode, tmpRecNode);
		}
		tmpRecNode = tmpRecNode->next;
	}
#endif 

	
	LLM_AssureInternalState((this->lTail != NULL), LLM_ERR_INTERNAL_LAYOUTING_ERROR);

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
#ifndef ENABLE_TINY_PROFILE
	else
	{
		createEmptyState();
	}
#endif 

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


#ifndef ENABLE_TINY_PROFILE
void
LLManager::	createEmptyState(uint8 flag)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * runDataNode;
	RunData * runDataPtr;
#endif 

	
	if(flag)
	{
		LLM_AssureInternalState((this->uHead == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->uTail == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->gHead == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->gTail == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->runHead == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->runTail == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->rHead == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->rTail == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->lHead == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		LLM_AssureInternalState((this->lTail == NULL), LLM_ERR_INTERNAL_EMPTY_STATE);
		
		LLMADDNODEL(&uHead, &uTail, this->uniListMemMan);
		addGidListNode(&gHead, &gTail, this->gidListMemMan);
	
		LLMADDNODEL(&this->rHead, &this->rTail, this->recListMemMan);
	
		LLMADDNODEL(&this->lHead, &this->lTail, this->lineListMemMan);
	
		LLMADDNODEL(&this->runHead, &this->runTail, this->runListMemMan);
#ifndef ENABLE_TINY_PROFILE
		this->lastPenX = 0;
		this->lastPenY = 0;
#endif 
	}

	LLM_COPY_OBJECT(this->rHead->data, freshLineRecord);
	LLM_COPY_OBJECT(this->lHead->data, freshLine);
	LLM_COPY_OBJECT(this->runHead->data, freshLLMRun);

#ifdef ENABLE_RUNDATA_CACHE
	if(this->runDataHead == NULL)
	{
		resetMemMan(this->runDataMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));

		
		runDataNode = (RunDataListNode*)LLMADDNODEL(&this->runDataHead, &this->runDataTail, this->runDataMemMan);
		this->runHead->data.runDataPtr = runDataNode;
	}
	else
	{
		runDataNode = this->runHead->data.runDataPtr = this->runDataHead;
	}

	this->runHead->data.runDataPtr->data.numRuns = 1;

	runDataPtr = &(runDataNode->data);
#else
	
	RunData * runDataPtr = &(runHead->data.rData);
#endif 

	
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
	runDataPtr->fontID = this->defaultFontID;
#else
	runDataPtr->fontID = this->curFontID;
#endif 
	runDataPtr->size = this->fontSize;
	runDataPtr->style = (uint16)(this->fontStyle);

	runHead->data.ascent = this->maxAscent;
	runHead->data.height = (uint16)(this->maxDescent + this->maxAscent);
	runHead->data.line = this->lHead;

#ifndef LLM_NO_COLOR_LCD_FILTERS
	runDataPtr->fColor = this->foreColor;
	runDataPtr->bColor = this->backColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	runDataPtr->interCharSpace = this->interCharSpace;
#endif 
#ifdef ENABLE_LINES_STYLES
	runDataPtr->lineStyle = this->lineStyleFlag;
#endif 
#ifdef ENABLE_LINE_COLOR
	runDataPtr->lineColorArray[0] = this->lineColorArray[0];
	runDataPtr->lineColorArray[1] = this->lineColorArray[1];
	runDataPtr->lineColorArray[2] = this->lineColorArray[2];
#endif 	
#endif 

#ifdef ENABLE_RUNDATA_CACHE
	runDataPtr->runKey = 0;

	
	runDataPtr->runKey = calculateRunKey(runDataPtr);

#endif 

	UPDATE_LLM_LINE(this->lHead, this->runHead);

	rHead->data.index = 0;
	rHead->data.lineStart = 0;
	rHead->data.lStart = this->rHead->data.lEnd = this->lHead;
	rHead->data.uEnd = rHead->data.uStart = rHead->data.pBreak = this->uHead;
	rHead->data.x = this->startX;

	lHead->data.baseY = (uint32)(this->startY + lHead->data.ascent - 1);
	lHead->data.x = this->startX;

#ifndef ENABLE_TINY_PROFILE
	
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
#endif 

	lHead->data.rec = this->rHead;
	rHead->data.y = this->startY;

}
#endif 


#ifdef ENABLE_BIDIR

void
LLManager :: reformatLtoRrun(register RunListNode * llmRun, F16Dot16 *recMaxX, F16Dot16 * recMinX, uint8 needRender
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
		, uint8 * fromStart, uint16 * extraWidth, RunListNode ** avRunNode, GidListNode ** avGidNode
#endif 
		)
{
	RunData * runDataPtr = &( RUN_DATA(llmRun) );

	register GidListNode * node;
	register F16Dot16 myPenX = (F16Dot16)(((uint32)llmRun->data.x) << 16);
	register int isLtoR = LLMisScriptRtoL((LLMScriptName)runDataPtr->script INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	const GidListNode * gEnd = llmRun->data.dgEnd;
	const GidListNode * gStartPrev = LLM_RUN_START_DGNODE(llmRun)->data.dPrev;
	LLMGid baseGid = 0;
	uint8 numMarks = 0; 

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
			
			if(this->curFontID != runDataPtr->fontID)
			{
				selectFont(runDataPtr->fontID);
			}

			if((this->fontInst.otf != NULL) && (this->fontInst.otf->gdef != NULL))
			{
				needToCheckMarkClass = 1;
			}
		}
#endif 

#ifdef ENABLE_HEBREW_POSITIONING
		if(runDataPtr->script != LLM_SCR_HEBREW)
#endif 
		{
			
			if(needRender)
			{
				SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(llmRun) );
			}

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
				
				if((numMarks) && (baseGid) && (node->data.gid == baseGid))
				{
					
					GidListNode * tmpNode = LLM_GNODE_DPREV(node);
					F16Dot16 deltaDiff = 0;

					
					while((tmpNode != gStartPrev) && (numMarks))
					{
						rData = tmpNode->data.rData;

						
						
						if((rData) && (rData->glyphID == baseGid) && (rData->type == 1))
						{
							

							

							
							if(needRender)
							{
								SET_HF_AND_CACHEKEY(tmpNode->data.rData);

								LLM_RENDER_GLYPH_INTERNALLY(tmpNode->data.gid, 0, 0);
								tmpNode->data.fLeft = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
							}

							
							deltaDiff = (myPenX - (tmpNode->data.x << 16));

							deltaShift = (int16)(RealPoint(0x8000 + deltaDiff + rData->xPos - rData->xAdvance));
							tmpNode->data.fLeft = (int16)(tmpNode->data.fLeft + deltaShift);

							
							numMarks--;
						}

						tmpNode = LLM_GNODE_DPREV(tmpNode);
					}

					
					baseGid = 0;
				}

				
				if((this->fontInst.isOTF) && (node->data.rData != NULL))
				{
					rData = node->data.rData;
					xDisp = 0;
					
					if(rData->type == 1)
					{
						
						if((baseGid) && (baseGid != rData->glyphID))
						{
							
							numMarks = 0;
						}

						
						baseGid = rData->glyphID;

						
						numMarks++;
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

	if(maxX > (*recMaxX))
	{
		(*recMaxX) = maxX;
	}

	if(minX < (*recMinX))
	{
		(*recMinX) = minX;
	}

}
#endif 

#ifndef ENABLE_TINY_PROFILE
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
#endif 


#ifdef ENABLE_LLE_ASCII_STRING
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
#endif 

#ifdef ENABLE_LLE_UNICODE_STRING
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

#ifndef ENABLE_TINY_PROFILE
	
	numUnicodeCount = (uint16)(numUnicodeCount + index);
	numGlyphCount = (uint16)(numGlyphCount + index);
#endif 
	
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
#endif 

#ifdef ENABLE_LLE_UTF8_STRING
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
#endif 

#ifdef ENABLE_LLE_UTF16_STRING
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
#endif 


void LLManager :: renderCharInternally(LLMUnicode unicode
#ifdef ENABLE_FRACTIONAL_SIZE
									   , int8 fracX, int8 fracY
#endif 
)
{
	
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	uint16 curSmartScaleHt = 0;
	uint16 isSmartScaleSet = 0;
#endif 

	
	T2K_PurgeMemory( fontInst.scaler, 1, &this->errCode );
	LLM_AssertZeroError();

#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	
	if(htFactor)
	{
		int16 ascender = (int16)((fontInst.scaler->yAscender + 0xFFFF) >> 16);

		
		isSmartScaleSet = this->llmFontArray[this->curFontID].isSmartScaleValid;

		
		curSmartScaleHt = fontInst.scaler->bSmartScaleheight;

		
		T2K_SetSmartScaleHeight(fontInst.scaler, (uint16)((htFactor * ascender)/100));
	}
#endif 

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

	LLM_AssertZeroError();

#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	if(htFactor)
	{
		
		T2K_SetSmartScaleHeight(fontInst.scaler, curSmartScaleHt);
		T2K_SetSmartScale(fontInst.scaler, isSmartScaleSet);
	}
#endif 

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
	uint8 reLayoutCount = 0;
	uint8 lineHasAvRect = 0;
	uint16 deltaBaseY = 0;

	
	uint16 wordExtShift = 0;
#endif 

#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
	uint16 tempNumWordsRun = 0;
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

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	uint16 runIndex = this->currRunIndex;
#endif 

#ifdef ENABLE_SPACE_WRAP
	RunListNode * oldRunNode = NULL;
#endif 
	RunListNode * wordEndRun = NULL;

#ifdef ENABLE_UNICODE_LINE_BREAKING
	uint8 isLineSeparator = 0;
#endif 

#ifdef ENABLE_DIRECT_METRICS
	LLMStaticDataGlyphMetrics glyphObj;
	int prevIndex = -1;
	uint8 isHeaderInfo = 0x00;
#endif 

	RunData * tempRunDataPtr;

	
	
	LLM_AssureInternalState((this->logicalWidth > (uint32)(GET_REC_INDENTSPACE(recNode))), LLM_ERR_INTERNAL_CREATE_LINES);
	LLM_AssureInternalState((this->logicalWidth > (uint32)(GET_REC_FIRSTINDENT(recNode) + GET_REC_RIGHTINDENT(recNode))), LLM_ERR_INTERNAL_CREATE_LINES);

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
		
		LLM_COPY_OBJECT(lStart->data, freshLine);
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
#ifdef ENABLE_DIRECT_GPOS_ACCESS
		this->gposStruct[runIndex].gidCount = 0x00;
		this->gposStruct[runIndex].gposArrayCount = 0x00;
#endif 

		tempRunDataPtr = &( RUN_DATA(runNode) );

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
			) && (runNode != rStart)
#ifdef ENABLE_SPACE_WRAP
			
			  && (lineNode->data.spaceFlag == 0)
#endif 
			  && compareRuns(runNode, runNode->prev)
			  )
		{
#ifdef ENABLE_SPACE_WRAP
			
			if((runNode->data.line != NULL) && (lineNode != runNode->data.line) && (runNode->data.line->data.spaceFlag))
			{
				this->unWrapSpace(runNode->data.line);
			}
#endif 

			
			runNode = runNode->prev;
			tempRunDataPtr = &( RUN_DATA(runNode) );

			
			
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

#ifdef ENABLE_RUN_LEVEL_OTF
			if(fontInst.isOTF)
			{
				
				if(tempRunDataPtr->gsubposPtr != NULL)
				{
					
					this->penX = (runNode->data.gStart->data.x) << 16;

					
					lineNode->data.numWords = (uint16)(lineNode->data.numWords - tempNumWordsRun);
				}

				this->applyRunOTFProperties(runNode, &cNode);

			}

			
			tempNumWordsRun = 0;
#endif 

#ifdef ENABLE_RUNDATA_CACHE
			tempRunDataPtr->numRuns--;
			LLM_AssureInternalState((tempRunDataPtr->numRuns >= 1), LLM_ERR_INTERNAL_CREATE_LINES);
#endif 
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

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_SPACE_WRAP)
			if((reorder == DynamicLayout) && (runNode->data.line != NULL) && (lineNode != runNode->data.line) && (runNode->data.line->data.spaceFlag))
			{
				this->unWrapSpace(runNode->data.line);
			}
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
			if(fontInst.isOTF)
			{
				
				this->applyRunOTFProperties(runNode, &cNode);
			}

			
			tempNumWordsRun = 0;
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

			SET_CUR_LAYOUT_PROPS_FROM_RUN((*tempRunDataPtr));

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
				
#ifdef ENABLE_DIRECT_METRICS
					isHeaderInfo = this->getGlyphProps(cNode->data.gid, runNode, &glyphObj,  &prevIndex);
					if(isHeaderInfo == 0x00)
#endif
					{
						SET_HF_AND_CACHEKEY(cNode->data.rData);

						LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, LLM_GET_FRAC_PART(this->penX), LLM_GET_FRAC_PART(this->penY));
					}

#ifdef ENABLE_DIRECT_GPOS_ACCESS
				if( (runNode->data.uStart == runNode->data.uEnd) && (LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uStart->data.unicode)) )
				{
					fontInst.scaler->xAdvanceWidth16Dot16 = 0;
					fontInst.scaler->width = 0;
					fontInst.scaler->height = 0;
					fontInst.scaler->fLeft26Dot6 = 0;
					fontInst.scaler->fTop26Dot6 = 0;
				}
#endif 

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
						fontInst.scaler->xAdvanceWidth16Dot16 = ( (fontInst.scaler->width + ((fontInst.scaler->width * this->widthTransRatio)/100) ) << 16);
					} 
					fontInst.scaler->fLeft26Dot6 = 0;
				} 
#endif 

#ifdef ENABLE_AUTO_KERNING
				
				LLM_AssureInternalState(( cNode->next != NULL), LLM_ERR_INTERNAL_CREATE_LINES);				
				if(this->enableAutoKerning && (cNode != runNode->data.gEnd))
				{
					GetSfntClassKernValue(this->fontInst.font, cNode->data.gid, cNode->next->data.gid, &xKern, &yKern);
					
					T2K_TransformXFunits(this->fontInst.scaler, xKern, &xKern16Dot16, &yKern16Dot16);
					fontInst.scaler->xAdvanceWidth16Dot16 = fontInst.scaler->xAdvanceWidth16Dot16 + xKern16Dot16;
				}
#endif 
				

				
#ifdef ENABLE_DIRECT_METRICS
					if( isHeaderInfo == 0x01)
					{
						this->xAdvanceWidth = glyphObj.aw;
						this->yAdvanceWidth = 0;
					}
					else
#endif 
					{
						this->xAdvanceWidth = fontInst.scaler->xAdvanceWidth16Dot16;
						this->yAdvanceWidth = fontInst.scaler->yAdvanceWidth16Dot16;
					}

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
					
					

					if((cNode == g2) && GET_SYLLABLE_END(u2) )
					{
						this->xAdvanceWidth = this->xAdvanceWidth + GET_FIXED_INTERCHARSPACE(this->interCharSpace);

						if(this->xAdvanceWidth < 0)
						{
							this->xAdvanceWidth = 0;
						}
					}
				}
#endif 

#ifdef ENABLE_DIRECT_METRICS
				if( isHeaderInfo == 0x01)
				{
#ifndef ENABLE_ACCURATE_DYNAMIC_METRICS
					cNode->data.aw = (glyphObj.aw >> 16);
#else
					cNode->data.aw = glyphObj.aw;
#endif 
					cNode->data.width = glyphObj.width;
					cNode->data.height = glyphObj.height;
					cNode->data.ascent = (int16)(glyphObj.fTop >> 6);
					cNode->data.fLeft  = (int16)(glyphObj.fLeft >> 6);
				}
				else
#endif
				{
					cNode->data.height = (uint16)fontInst.scaler->height;
					cNode->data.width = (uint16)fontInst.scaler->width;
				}

#ifdef ENABLE_MANUAL_POSITIONING
				if((cNode->data.relData == LpBase) || (cNode->data.gid == 0))
				{
#endif 
#ifdef ENABLE_DIRECT_METRICS
						if( isHeaderInfo == 0x00)
#endif 
						{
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
								
								cNode->data.ascent = (uint16)((fontInst.scaler->fTop26Dot6 >> 6) + tempRunDataPtr->deltaY);
#endif 

						}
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
				
				if((this->fontInst.isOTF OR_IS_PANO_OTF_PRESENT) && (cNode->data.rData != NULL))
				{
#ifdef ENABLE_DIRECT_GPOS_ACCESS
					int16 deltaShiftX = 0;
					int16 deltaShiftY = 0;
#endif 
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
#ifdef ENABLE_DIRECT_GPOS_ACCESS
							deltaShiftX = deltaShift;
#endif 
							
							xDisp = (uint16)(xDisp + deltaShift);
						}
						
						deltaShift = (int16)(RealPoint(0x8000 + rData->yPos - rData->yAdvance));
						
						cNode->data.ascent = (int16)(cNode->data.ascent + deltaShift);
						
						yDisp = (uint16)(yDisp + deltaShift);
#ifdef ENABLE_DIRECT_GPOS_ACCESS
						deltaShiftY = deltaShift;
#endif 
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

#ifdef ENABLE_DIRECT_GPOS_ACCESS
						deltaShiftX = xDisp;
						deltaShiftY = yDisp;
#endif 
					}

#ifdef ENABLE_DIRECT_GPOS_ACCESS
					if( (deltaShiftX != 0) || (deltaShiftY != 0))
					{
						this->updateGPOSData(deltaShiftX, deltaShiftY, (this->currGPOSGidInd - this->prevGPOSGidInd), runIndex );
						this->prevGPOSGidInd = this->currGPOSGidInd;
					}
#endif 
				}

#ifdef ENABLE_DIRECT_GPOS_ACCESS
				this->gposStruct[runIndex].gidCount++;
#endif 
#endif 
			}
			else
			{
				
#ifdef ENABLE_SPACE_WRAP
				if(IsSpace(cNode) && (cNode->data.aw == 0))
				{
					RESET_HF_AND_CACHEKEY();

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

				
				if((g1 == g2) && (u1 == u2) )
				{
					imageIndex = this->searchUnicodeImageMapping(u1,&runNode,&finalRun,&tmpNodeG);
					if(imageIndex != 0xFF)
					{
						RunListNode *imageRun = runNode;
						imageRun = finalRun;

						runNode->data.width = (uint16)(RealPoint(this->penX) - runNode->data.x);
						UPDATE_LLM_LINE(lineNode, runNode);
						runNode = imageRun;
						tempRunDataPtr = &( RUN_DATA(runNode) );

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
							tempRunDataPtr = &( RUN_DATA(runNode) );

							
							this->penX = this->penX + this->xAdvanceWidth;
							goto NEW_LINE;
						}
#endif

						
					}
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
					
					if(this->curFontID != tempRunDataPtr->fontID)
					{
						this->selectFont(tempRunDataPtr->fontID);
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

						tempRunDataPtr = &( RUN_DATA(runNode) );

						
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
				
				( ((!IsSpace(cNode)) && IsSpace(cNode->next))
#ifdef ENABLE_CUSTOMRUN
				|| ( runNode->data.objType != 0)
#endif 
				))
			{
				
				
				if( 
#ifndef ENABLE_WIDTH_LINE_BREAK
					((uint32)RealPoint(this->penX + 0x8000) <= maxLineWidth)
#else
					( ((uint32)RealPoint(this->penX - this->xAdvanceWidth + 0x8000) + cNode->data.width) <= maxLineWidth )
#endif 
#ifndef ENABLE_TINY_PROFILE
					&& 
					((this->clipFlag) || (((uint32)RealPoint(this->penX - this->xAdvanceWidth + 0x8000) + cNode->data.width) <= maxLineWidth) ) 
#endif 
                   )
				{
					lastWordNode = cNode;
					lineNode->data.numWords ++;
					
					
					
					wordEndRun = runNode;

#ifdef ENABLE_RUN_LEVEL_OTF
					tempNumWordsRun++;
#endif 

				}
			}

			if( 
#ifndef ENABLE_WIDTH_LINE_BREAK 
				( (uint32)(RealPoint(this->penX + 0x8000)) > maxLineWidth) 
#else
				( ( (!IsSpace(cNode)) && ( ((uint32)RealPoint(this->penX - this->xAdvanceWidth + 0x8000) + cNode->data.width) > maxLineWidth) ) || 
				  ( (IsSpace(cNode) && ((uint32)(RealPoint(this->penX + 0x8000)) > maxLineWidth)) ) )
#endif 
#ifdef ENABLE_SPACE_WRAP
				
				|| (lineNode->data.spaceFlag)
#endif 
#ifndef ENABLE_TINY_PROFILE
				
				|| ((!this->clipFlag) && ( ((uint32)RealPoint(this->penX - this->xAdvanceWidth + 0x8000) + cNode->data.width) > maxLineWidth) )
#endif 
#ifdef ENABLE_UNICODE_LINE_BREAKING
				
				|| (isLineSeparator)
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
#ifdef ENABLE_UNICODE_LINE_BREAKING
					&& ((this->extenderVal.extender == (uint8)LLMUnicodeLineBreak) || (cNode->data.uLink->data.unicode != UNICODE_LINE_SEPARATOR))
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

					LLM_AssureInternalState((cNode == g1), LLM_ERR_INTERNAL_CREATE_LINES);

					
					if(!GET_SYLLABLE_START(u1))
					{
						LLM_AssureInternalState((u1->prev != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
						SET_SYLLABLE_END(u1->prev);
						SET_SYLLABLE_START(u1);
					}

					if(!GET_SYLLABLE_END(u2))
					{
						LLM_AssureInternalState((u2->next != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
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
#ifdef ENABLE_RUN_LEVEL_OTF
						tempNumWordsRun++;
#endif 

					} 

					if(reorder == InitialLayout)
					{
						this->alignLineLayout(lineNode, recNode
#ifndef ENABLE_TINY_PROFILE
											 , penX, reorder
#endif 
											 );
					}


#ifdef ENABLE_LLE_STRING_METRICS
					
					if(!this->mParam)
					{
						return lineNode;
					}
					else
#endif 
					{
						
						this->xAdvanceWidth = 0x00;
						cNode = runNode->data.gEnd->next;
					}
				}
#endif 

#ifndef ENABLE_TINY_PROFILE
				
				if((this->extenderVal.extender == (uint8)LLMWordExtender) && (lastWordNode != NULL))
				{
					
					

					
					GidListNode * myNode = lastWordNode->next;
					uint8 flag = 0x00;

					if(lastWordNode == wordEndRun->data.gEnd)
					{
						flag = 0x01;
						wordEndRun = wordEndRun->next;
					}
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
						this->penX = ((lastWordNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(lastWordNode->data.aw);
	
						
						
						while(IsSpace(myNode) && (myNode != cNode) && (((uint16)(RealPoint(this->penX) + LLM_GNODE_GET_AW_DEVICE(myNode->data.aw)) <= maxLineWidth) 
#ifdef ENABLE_SPACE_WRAP
							|| (lineNode->data.spaceFlag)
#endif 
							))
						{
							if(myNode == wordEndRun->data.gEnd)
							{
								flag = 0x01;
								wordEndRun = wordEndRun->next;
							}
							myNode = myNode->next;
						}
						
					}
	
					cNode = myNode;
					if(flag != 0x00)
					{
						
						if(runNode != wordEndRun)
						{
							runMoved = 0;
						}

						runNode = wordEndRun;
					}

					
					this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
					this->xAdvanceWidth = ((F16Dot16)LLM_GNODE_GET_AW_REAL(cNode->data.aw));
				}
				else if(((this->extenderVal.extender == (uint8)LLMHyphenExtender) || (this->extenderVal.extender == (uint8)LLMUserExtender)) && (!IsSpace(cNode)) && (!IsSpace(cNode->prev)))
				{
					
					LLM_AW_TYPE hyphenAw;

					
					F16Dot16 nowX = 0;
					GidListNode * myNode = NULL;
					GidListNode * realCNode = cNode;
					
					RunListNode * oriRun = runNode;

#ifdef ENABLE_DYNAMIC_RUNCHANGE
					
					if(reorder == DynamicLayout)
					{
						SET_CUR_LAYOUT_PROPS_FROM_RUN((*tempRunDataPtr));
					}
#endif 

					updateExtender();
					hyphenAw = this->extenderVal.aw;

					
					if((0 == hyphenAw) || (LLM_GNODE_GET_AW_DEVICE(hyphenAw) >= (uint16)(maxLineWidth)))
					{
						
						if(! IsSpace(cNode->prev))
						{
							
							lineNode->data.numWords++;
						}

						goto LABEL_AFTEREXTENDER;
					}

					if((RealPoint(this->penX)) >= (uint16)(maxLineWidth - LLM_GNODE_GET_AW_DEVICE(hyphenAw)))
					{
						do
						{
							myNode = cNode;

#ifdef ENABLE_CHARACTER_DYNAMIC_COMPOSITION
							getMappingInfoG(cNode,
											lineNode->data.runStart->data.uStart, lineNode->data.runStart->data.uEnd,
											lineNode->data.runStart->data.gStart, lineNode->data.runStart->data.gEnd,
											&u1, &u2, &g1, &g2);
							
#endif 

							
							if(g1 == runNode->data.gStart)
							{
								
								
								if(runNode == lineNode->data.runStart)
								{
									
									cNode = realCNode;

									
									runNode = oriRun;

									
									goto LABEL_AFTEREXTENDER;
								}

								runNode = runNode->prev;
								LLM_AssureInternalState((runNode != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
								
								runMoved = 0;
								SET_CUR_LAYOUT_PROPS_FROM_RUN(RUN_DATA(runNode));
								updateExtender();
								hyphenAw = this->extenderVal.aw;
							}

							
							while(myNode != g1->prev)
							{
								
								nowX += LLM_GNODE_GET_AW_REAL(myNode->data.aw);
								myNode = myNode->prev;
							}

							cNode = myNode;

							
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
							if(runNode->data.objType != 0)
							{
								
								cNode = realCNode;
								runNode = oriRun;
								goto LABEL_AFTEREXTENDER;
							}
#endif 
							
							
						}while( (uint32)(RealPoint(this->penX + 0x8000- nowX + LLM_GNODE_GET_AW_REAL(hyphenAw))) > maxLineWidth );
					}
					else
					{
						
						if(cNode == runNode->data.gStart)
						{
							goto LABEL_AFTEREXTENDER;
						}
						LLM_AssureInternalState((cNode != runNode->data.gStart), LLM_ERR_INTERNAL_CREATE_LINES);
						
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
							LLM_AssureInternalState((u2 != runNode->data.uEnd), LLM_ERR_INTERNAL_CREATE_LINES);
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
						
						this->penX = this->penX - nowX + this->xAdvanceWidth + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
					}
					else
					{
						
						this->xAdvanceWidth = (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw)) ;
						this->penX = this->penX - nowX + (F16Dot16)(LLM_GNODE_GET_AW_REAL(cNode->data.aw));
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
#ifdef ENABLE_UNICODE_LINE_BREAKING
				else if((this->extenderVal.extender == (uint8)LLMUnicodeLineBreak) && (!isLineSeparator))
				{
					cNode = this->getLineBreakNode(cNode, lastWordNode, &runNode, wordEndRun, lineNode, &runMoved);

					this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
					this->xAdvanceWidth = ((F16Dot16)LLM_GNODE_GET_AW_REAL(cNode->data.aw));
				}

				isLineSeparator = 0;
#endif 
#endif 

#ifndef ENABLE_TINY_PROFILE
LABEL_AFTEREXTENDER:
#endif 

				
				maxLineWidth = this->logicalWidth - GET_REC_INDENTSPACE(recNode);

#ifdef ENABLE_USER_LINEBREAK
				
				if(this->lineBreakCallback != NULL)
				{
					int numBack = 0;
					RunListNode * tmpRun = runNode;
					RunListNode * oriRun = runNode;

					uint16 oriNumWords = lineNode->data.numWords;

					
					if(! IsSpace(cNode->prev))
					{
						
						oriNumWords = ++lineNode->data.numWords;
					}

					
					if(cNode == tmpRun->data.gStart)
					{
						if(tmpRun == lineNode->data.runStart)
						{
							
							goto LABEL_NEXT;
						}
						runMoved = 0x00;
						tmpRun = tmpRun->prev;
					}
					runNode = tmpRun;

					
					getMappingInfoG(cNode->prev,
									lineNode->data.runStart->data.uStart, runNode->data.uEnd,
									lineNode->data.runStart->data.gStart, runNode->data.gEnd,
									&u1, &u2, &g1, &g2);
					LLM_AssureInternalState((cNode->prev == g2), LLM_ERR_INTERNAL_CREATE_LINES);

					numBack = this->lineBreakCallback->method(u2->data.index + recNode->data.uniStart, this->lineBreakCallback->args);

					if(numBack > 0)
					{
						tmpRun = runNode;
						
						while(numBack > 0)
						{
							
							if(u2 == tmpRun->data.uStart)
							{
								if(tmpRun == lineNode->data.runStart)
								{
									
									
									runNode = oriRun;

									if(cNode == runNode->data.gStart)
									{
										
									runMoved = 0x01;
									}

									
									lineNode->data.numWords = oriNumWords;

									goto USER_LINE_BREAK_NEXT_GLYPH;
								}

								
								runMoved = 0x00;

								tmpRun = tmpRun->prev;
							}
							u2 = u2->prev;

							
							if(LLM_IS_WHITESPACE(u2->data.unicode))
							{
								lineNode->data.numWords--;
							}

							numBack --;
						}

						if(u2 == tmpRun->data.uEnd)
						{
							tmpRun = tmpRun->next;
						}
						runNode = tmpRun;

						
						getMappingInfoU(u2->next,
							lineNode->data.runStart->data.uStart, runNode->data.uEnd,
							lineNode->data.runStart->data.gStart, runNode->data.gEnd,
							&u1, &u2, &g1, &g2
							INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
						cNode = g1;

#ifdef ENABLE_SPACE_WRAP
						
						if(IsSpace(cNode))
						{
							GidListNode * tmpgNode = cNode;

							
							tmpgNode = cNode;
							while((tmpgNode != NULL) && IsSpace(tmpgNode))
							{
								tmpgNode->data.aw = 0;
								tmpgNode = tmpgNode->prev;
							}

							
							lineNode->data.spaceFlag = 1;
							while((cNode != NULL) && IsSpace(cNode))
							{
								cNode->data.aw = 0;
								cNode = cNode->next;
							}
						}
#endif 

						
						if(cNode == runNode->data.gStart)
						{
							runMoved = 0x01;
						}

						
USER_LINE_BREAK_NEXT_GLYPH:
						
						this->xAdvanceWidth = LLM_GNODE_GET_AW_REAL(cNode->next->data.aw);
						this->penX = (uint32)( ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw) + this->xAdvanceWidth);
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

#ifdef ENABLE_SPACE_WRAP
				oldRunNode = NULL;
				if(lineNode->data.spaceFlag)
				{
					oldRunNode = runNode;
				}
#endif 

				
				
				if((cNode->data.x < runNode->data.x)
					|| ((cNode->data.aw == 0) && (cNode->data.x <= runNode->data.x))
					)
				{
					runMoved = 0;

#ifndef ENABLE_TINY_PROFILE

					while((cNode->data.x < runNode->data.x)
						|| ((cNode->data.aw == 0) && (cNode->data.x <= runNode->data.x))
						)
					{
						runNode = runNode->prev;
						LLM_AssureInternalState((runNode != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
					}

#ifdef ENABLE_SPACE_WRAP
					
					if((cNode->data.aw == 0) && (oldRunNode != NULL) && (cNode->data.x <= oldRunNode->data.x))
					{
						cNode = runNode->data.gEnd->next;
					}
#endif 
#endif 


					
					SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );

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
					LLM_AssureInternalState((runNode->prev != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
					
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

#ifdef ENABLE_INTERCHAR_SPACING
				if((this->interCharSpace != 0) 
#ifdef ENABLE_BIDIR
					&& (cNode->prev->data.bLevel == 0x00)
#endif 
					)
				{
					
					getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);

					if((cNode == g2) && GET_SYLLABLE_END(u2))
					{
						this->penX = this->penX - GET_FIXED_INTERCHARSPACE(this->interCharSpace);

						
						this->xAdvanceWidth = this->xAdvanceWidth - GET_FIXED_INTERCHARSPACE(this->interCharSpace);
					}

					
					getMappingInfoG(cNode->prev, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);

					if( (cNode->prev == g2) && GET_SYLLABLE_END(u2)
#ifdef ENABLE_SPACE_WRAP
						&& (cNode->prev->data.aw != 0)
#endif 
					  )
					{
						cNode->prev->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL((cNode->prev->data.aw - (GET_FIXED_INTERCHARSPACE(this->interCharSpace))));
					}
				}
#endif 

				
				prevRunNode->data.width = (uint16)(RealPoint(this->penX - this->xAdvanceWidth) - prevRunNode->data.x);
#ifdef ENABLE_WIDTH_LINE_BREAK
				prevRunNode->data.width = (uint16)(prevRunNode->data.width + cNode->prev->data.width - LLM_GNODE_GET_AW_DEVICE(cNode->prev->data.aw));
#endif 

				lineNode->data.width = (uint16)(lineNode->data.runEnd->data.x + lineNode->data.runEnd->data.width - lineNode->data.runStart->data.x);

				
				this->penX -= this->xAdvanceWidth;
#ifdef ENABLE_WIDTH_LINE_BREAK
				this->penX = (F16Dot16)(this->penX - LLM_GNODE_GET_AW_REAL(cNode->prev->data.aw) + (cNode->prev->data.width << 16));
#endif 

				
				

				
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
					LLM_AssureInternalState((lineNode == recNode->data.lEnd), LLM_ERR_INTERNAL_CREATE_LINES);
#ifndef ENABLE_TINY_PROFILE
					this->numLineCount = (uint16)(this->numLineCount + 1);
#endif 
				}

				
				LLM_COPY_OBJECT(lineNode->data, freshLine);

				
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
								SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );
							}
						}
						else
						{
							
							runNode = (RunListNode *)LLMADDAFTERNODEL(runNode, &this->runHead, &this->runTail, NULL, NULL, this->runListMemMan);
							LLM_COPY_OBJECT(runNode->data, freshLLMRun);

							
							copyRun(runNode, runNode->prev);
							
							
							SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );

							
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
							LLM_AssureInternalState((g2 == cNode->prev), LLM_ERR_INTERNAL_CREATE_LINES);
							runNode->prev->data.uEnd = u2;

							
							if(!GET_SYLLABLE_END(u2))
							{
								LLM_AssureInternalState((u2->next != NULL), LLM_ERR_INTERNAL_CREATE_LINES);
								SET_SYLLABLE_START(u2->next);
								SET_SYLLABLE_END(u2);
							}

							
							getMappingInfoG(cNode, u2->next, runNode->data.uEnd, g2->next, runNode->data.gEnd, &u1, &u2, &g1, &g2);
							LLM_AssureInternalState((g1 == cNode), LLM_ERR_INTERNAL_CREATE_LINES);
							runNode->data.uStart = u1;
#endif 

							
							if(runNode->prev == rEnd)
							{
								rEnd = runNode;
							}
#ifdef ENABLE_RUN_LEVEL_OTF
							
							tempNumWordsRun = 0;
#endif 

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
#ifdef ENABLE_LLE_STRING_METRICS
				
				if((this->terminationRecordFlag != 0x00) && (this->mParam != NULL))
				{
					recNode->data.lEnd = lineNode->prev;
				}
#endif 
#endif 

				
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				alignLineLayout(lineNode->prev, recNode, this->penX, reorder, sNode, lineHasAvRect );
				lineHasAvRect = 0;
#else
				alignLineLayout(lineNode->prev, recNode
#ifndef ENABLE_TINY_PROFILE
								, this->penX, reorder
#endif 
								);
#endif 


#ifdef ENABLE_LLE_STRING_METRICS
				
				if( (this->mParam)
#ifdef ENABLE_LLM_TERMINATION_STYLE
					&& (!( (this->terminationRecordFlag == 0x00) && (this->llmTerminationHeight != 0) && (this->llmTerminationCount == 0)) )
#endif 
				  )
				{
#ifdef ENABLE_LLE_STRING_METRICS
					reUpdateMParams();
#endif 

					
					deleteNodes(0);
					return (this->lHead);
				}
#endif 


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
					

					
					
#ifdef ENABLE_LINEGAP
					if(GET_REC_LINEGAP(recNode) > 0)	
					{
						terminationHeightCount = (uint32)(terminationHeightCount + GET_REC_LINEGAP(recNode));
					}
					else
#endif 
					{
						terminationHeightCount = (uint32)(terminationHeightCount + lineNode->prev->data.height);
					}

					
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
							this->alignLineLayout(lineNode, recNode
#ifndef ENABLE_TINY_PROFILE
												 , penX, reorder
#endif 
												 );
						}

#ifdef ENABLE_LLE_STRING_METRICS
						
						if(!this->mParam)
						{
							return lineNode;
						}
#endif 
					}
				}
#endif 

#ifdef ENABLE_LLE_STRING_METRICS
				
				if(this->mParam)
				{
					reUpdateMParams();

					
					deleteNodes(0);
					return (this->lHead);
				}
#endif 


				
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
				
				SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );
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
					
#ifndef ENABLE_TINY_PROFILE
                    
					this->lastPenX = this->penX >>16;
					this->lastPenY = lTail->data.baseY;
					numLineCount = (uint16)(numLineCount - 1);
#endif 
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

#ifdef ENABLE_UNICODE_LINE_BREAKING
				if((this->extenderVal.extender == (uint8)LLMUnicodeLineBreak) && (cNode->data.uLink) && (cNode->data.uLink->data.unicode == UNICODE_LINE_SEPARATOR))
				{
					isLineSeparator = 1;

					cNode->data.aw = cNode->data.width = 0;
					this->penX -= ((F16Dot16)(this->xAdvanceWidth));
					this->xAdvanceWidth = 0;
				}
#endif 

#ifdef ENABLE_DIRECT_GPOS_ACCESS
				this->currGPOSGidInd++;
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

		
		runNode->data.dgStart = runNode->data.gStart;
		runNode->data.dgEnd = runNode->data.gEnd;
#endif 
		runNode = runNode->next;

#ifdef ENABLE_DIRECT_METRICS
			prevIndex = -1;
#endif 

		runMoved = 1;

#ifdef ENABLE_DIRECT_GPOS_ACCESS
		runIndex++;
		this->currGPOSGidInd = this->prevGPOSGidInd = 0;
#endif 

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

#ifdef ENABLE_INTERCHAR_SPACING
	if((this->interCharSpace != 0) 
#ifdef ENABLE_BIDIR
		&& (rEnd->data.gEnd->data.bLevel == 0x00)
#endif 
		)
	{
		this->penX = this->penX - GET_FIXED_INTERCHARSPACE(this->interCharSpace);
		this->xAdvanceWidth = this->xAdvanceWidth - GET_FIXED_INTERCHARSPACE(this->interCharSpace);
		rEnd->data.gEnd->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(this->xAdvanceWidth));
		rEnd->data.width = (uint16)(RealPoint(this->penX) - rEnd->data.x);
	}
#endif 

	
	lineNode->data.width = (uint16)(lineNode->data.runEnd->data.x + lineNode->data.runEnd->data.width - lineNode->data.runStart->data.x);

	
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
	alignLineLayout(lineNode, recNode
#ifndef ENABLE_TINY_PROFILE
					, this->penX, reorder, sNode, lineHasAvRect
#endif 
					);
	lineHasAvRect = 0;
#else
	alignLineLayout(lineNode, recNode
#ifndef ENABLE_TINY_PROFILE
					, this->penX, reorder
#endif 
					);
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

#ifdef ENABLE_LLE_STRING_METRICS
	if(this->mParam)
	{
		
		reUpdateMParams();

		
		deleteNodes(0);

		return (this->lHead);
	}
#endif 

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

				 
		LLM_AssureInternalState((lineNode == recNode->data.lEnd), LLM_ERR_INTERNAL_CREATE_LINES);
		
		
	}
#endif 
    
#ifndef ENABLE_TINY_PROFILE
	this->lastPenX = this->penX >>16;
	this->lastPenY = lTail->data.baseY;
#endif 

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	recNode->data.maxX = (int16)((maxX + 0x8000) >> 16);
	recNode->data.minX = (int16)((minX + 0x8000) >> 16);
#endif 

#ifdef ENABLE_LLM_MEMORY_VALIDATION
	getMemoryData;
#endif 

#ifdef ENABLE_DIRECT_GPOS_ACCESS
	this->currRunIndex = runIndex;
#endif 
	return lineNode;

}


void
LLManager :: renderLayoutLine(register LayoutLine *layoutLine)
{
	RunListNode * runNode;
	RunData * runDataPtr;

	
	LLM_AssureValidInput(((layoutLine->width != 0) && (layoutLine->rec != NULL)), LLM_ERR_INTERNAL_RENDERING_ERROR);


	runNode = LLM_LINE_START_DRUN(layoutLine);

	do
	{
		runDataPtr = &( RUN_DATA(runNode) );

		
		
		
		RESET_FILTER();
		SET_CUR_LAYOUT_PROPS_FROM_RUN((*runDataPtr));

#ifdef ENABLE_LLM_EXTENSION
		this->fontStyle &= ~LLMMaxFontStyles;
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS
		if(this->foreColor != runDataPtr->fColor)
		{
			this->setForeGroundColor((uint8)LLM_GET_R(runDataPtr->fColor),
				                     (uint8)LLM_GET_G(runDataPtr->fColor),
									 (uint8)LLM_GET_B(runDataPtr->fColor));
		}

		if(this->backColor != runDataPtr->bColor)
		{
			this->setBackGroundColor((uint8)LLM_GET_R(runDataPtr->bColor),
				                     (uint8)LLM_GET_G(runDataPtr->bColor),
									 (uint8)LLM_GET_B(runDataPtr->bColor));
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

#if (defined ENABLE_RUN_ANTIALIASED && (!defined LLM_COLOR_FORMAT_MONO)) || (defined ENABLE_EXTRA_RUN_PROPS)
	RunData * runDataPtr = &( RUN_DATA(runNode) );
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
#ifndef LLM_COLOR_FORMAT_MONO
	if(runDataPtr->aliasingMode != this->aliasMode)
	{
		this->setAntialiasMode((LLMAlias)runDataPtr->aliasingMode);
	}
#endif 
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_COLORBORDERS
	if(this->fontStyle  & LLMFontBordered)
	{
		if(runDataPtr->borderColor != LLM_GET_COLOR(this->outR,this->outG, this->outB))
		{
			this->outR = (uint8)LLM_GET_R(runDataPtr->borderColor);
			this->outG = (uint8)LLM_GET_G(runDataPtr->borderColor);
			this->outB = (uint8)LLM_GET_B(runDataPtr->borderColor);

			this->filterParam.borderParams.borderR = this->outR;
			this->filterParam.borderParams.borderG = this->outG;
			this->filterParam.borderParams.borderB = this->outB;
		}

		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	if((this->fontStyle  & LLMFontLeftShadowed) || (this->fontStyle  & LLMFontRightShadowed) )
	{
		if(runDataPtr->shadowColor != LLM_GET_COLOR(this->shadowR,this->shadowG, this->shadowB))
		{
			this->shadowR = (uint8)LLM_GET_R(runDataPtr->shadowColor);
			this->shadowG = (uint8)LLM_GET_G(runDataPtr->shadowColor);
			this->shadowB = (uint8)LLM_GET_B(runDataPtr->shadowColor);

			this->filterParam.tvfilterParams.borderR = this->shadowR;
			this->filterParam.tvfilterParams.borderG = this->shadowG;
			this->filterParam.tvfilterParams.borderB = this->shadowB;
		}

		
		LLM_FLUSH_CACHE;
		
		LLM_AssureZeroErrorForCache();
	}
#endif 

#ifdef ENABLE_RUN_LEVEL_ALPHA
	this->alphaFactor = RUN_DATA(runNode).alphaFactor;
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

#if (defined ENABLE_FORMATTING_UNICODE_SUPPORT) || (defined ENABLE_UNICODE_LINE_BREAKING)
			if(

#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
			  (cNode->data.gid != UNICODE_FORMATTING_CHAR)
#endif 

#if (defined ENABLE_FORMATTING_UNICODE_SUPPORT) && (defined ENABLE_UNICODE_LINE_BREAKING)
			  &&
#endif 

#ifdef ENABLE_UNICODE_LINE_BREAKING
			  
			  ((this->extenderVal.extender != (uint8)LLMUnicodeLineBreak) || ((cNode->data.uLink) && (cNode->data.uLink->data.unicode != UNICODE_LINE_SEPARATOR)))
#endif 

			  )
#endif 
			{
				SET_HF_AND_CACHEKEY(cNode->data.rData);

				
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
		this->lineStyleFlag = runDataPtr->lineStyle;
#endif 
#ifdef ENABLE_LINE_COLOR
		this->lineColorArray[0] = runDataPtr->lineColorArray[0];
		this->lineColorArray[1] = runDataPtr->lineColorArray[1];
		this->lineColorArray[2] = runDataPtr->lineColorArray[2];		
#endif 		
#endif 

#ifndef ENABLE_TINY_PROFILE
		postProcessRun(runNode);
#endif 
	}
#endif 

}

#ifndef ENABLE_TINY_PROFILE

void
LLManager::setPropsAndRenderRun (RunListNode * runNode)
{
	SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );
	renderRun(runNode);
}
#endif 

void
LLManager::alignLineLayout(LineListNode * lineNode, LineRecListNode * recNode
#ifndef ENABLE_TINY_PROFILE
						, F16Dot16 posX, int reorder
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
						,LLMAvoidRect * avRect, uint8 lineHasAvRect
#endif 
#endif 
						   )
{
    LayoutLine * line = &lineNode->data;
#ifndef ENABLE_TINY_PROFILE
	
	
	
	
	register F16Dot16 spaceLeft;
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

	
	spaceLeft = (F16Dot16)( ((this->logicalWidth - (GET_REC_INDENTSPACE(recNode) + extraSpace)) << 16)  - posX );

	
	LLM_AssureInternalState((line->width == (uint16)RealPoint(posX)), LLM_ERR_INTERNAL_ALIGN_LINES);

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
				if( (gEndAV->data.x + RealPoint(spaceLeft)) < avRect->data.xCo)
				{
					gTempAV = gEndAV;
					while( (gTempAV->data.x + RealPoint(spaceLeft)) < avRect->data.xCo)
					{
						gTempAV->data.x = (uint16)(gTempAV->data.x + (avRect->data.xCo - gTempAV->data.x) + 1);
						gTempAV = gTempAV->next;
					}
				}

				gTempAV = gEndAV;
				while(gTempAV != lineNode->data.runEnd->data.gEnd->next)
				{
					gTempAV->data.x = (uint16)(gTempAV->data.x + RealPoint(spaceLeft));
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
					gTempAV->data.x = (uint16)(gTempAV->data.x + extraSpace + (RealPoint(spaceLeft) >> 1));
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
			line->x = (uint16)(GET_REC_LEFTINDENT(recNode) + extraSpace + (RealPoint(spaceLeft) >> 1));
		}
	}
	else if(recLineAlignment == LLMJustified)
	{
		
#ifdef ENABLE_OTF_JSTF
		if(this.isOTFJstfEnabled)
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
			RunListNode * runEnd = LLM_LINE_END_DRUN(line);

#ifdef ENABLE_SPACE_WRAP
			
			F16Dot16 spaceWidth = 0;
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
				spaceWidth = (F16Dot16)(spaceWidth + LLM_GNODE_GET_AW_REAL(tmpNode->data.aw));
				
				
				if((tmpNode == LLM_RUN_START_DGNODE(tempRunNode)) && (IsSpace(LLM_GNODE_DPREV(tmpNode))))
				{
					tempRunNode = LLM_RUN_DPREV(tempRunNode);
				}
				tmpNode = LLM_GNODE_DPREV(tmpNode);
			}

#ifdef ENABLE_WIDTH_LINE_BREAK
			if(spaceWidth != 0)
			{
				tmpNode = LLM_RUN_END_DGNODE(runEnd);
				spaceWidth = (F16Dot16)(spaceWidth - LLM_GNODE_GET_AW_REAL(tmpNode->data.aw) + (tmpNode->data.width << 16));
			}
#endif 

			
			
			
			if((this->extenderVal.extender == (uint8)LLMWordExtender) 
				|| ((line->runEnd->data.flag1 == 0) && (this->extenderVal.extender != LLMNoExtender)) )
			{
				justSpace = ((F16Dot16)(spaceLeft + spaceWidth)) / (line->numWords - 1);
			}
			else
			{
				justSpace = ((F16Dot16)(spaceLeft + spaceWidth)) / (line->numWords);
			}
#else
			
			justSpace = (spaceLeft) / (line->numWords);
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
			SET_CUR_LAYOUT_PROPS_FROM_RUN(RUN_DATA(runNode));

			RESET_HF_AND_CACHEKEY();

			while(runNode != LLM_RUN_DNEXT(runEnd))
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
						LLM_AssureInternalState((numWords > 0), LLM_ERR_INTERNAL_ALIGN_LINES);
						numWords --;

#ifdef ENABLE_TAB_PROCESSING
						
						if( !((LLM_GNODE_DNEXT(gNode)->data.uLink != NULL) && (LLM_GNODE_DNEXT(gNode)->data.uLink->data.unicode == UNICODE_TAB)) )
#endif 
						{
							
							this->LLM_RENDER_GLYPH_INTERNALLY(LLM_GNODE_DNEXT(gNode)->data.gid, 0, 0);
							LLM_GNODE_DNEXT(gNode)->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
						}

#ifdef ENABLE_INTERCHAR_SPACING
						LLM_GNODE_DNEXT(gNode)->data.aw = (LLM_AW_TYPE)(LLM_GNODE_DNEXT(gNode)->data.aw + GET_FIXED_INTERCHARSPACE(this->interCharSpace));
#endif 

#ifndef ENABLE_ACCURATE_DYNAMIC_METRICS
						(LLM_GNODE_DNEXT(gNode))->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL( (LLM_GNODE_GET_AW_REAL((LLM_GNODE_DNEXT(gNode))->data.aw) + (justSpace + incSpace)) );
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
						myPenX = (F16Dot16)(myPenX + LLM_GNODE_GET_AW_REAL(gNode->data.aw));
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
					while( (IsSpace(tmpNode)) && (tmpNode != LLM_GNODE_DNEXT(LLM_RUN_END_DGNODE(runEnd))) )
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
#ifdef ENABLE_WIDTH_LINE_BREAK
				if(runNode == LLM_LINE_END_DRUN(line))
				{
					runNode->data.width = (uint16)(LLM_RUN_END_DGNODE(runNode)->data.x + LLM_RUN_END_DGNODE(runNode)->data.width - 
						                           LLM_RUN_START_DGNODE(runNode)->data.x 
#ifdef ENABLE_ANCHOR_RUN
												   
												   + runNode->data.deltaX
#endif 
												   );
				}
#endif 

				runNode = LLM_RUN_DNEXT(runNode);
				SET_CUR_LAYOUT_PROPS_FROM_RUN(RUN_DATA(runNode));

				
#ifdef ENABLE_ANCHOR_RUN
				if(runNode != NULL)
				{
					myPenX = (F16Dot16)(myPenX + (F16Dot16)(((F16Dot16)runNode->data.deltaX) << 16));
				}
#endif 

			}

			
			line->width = (uint16)(LLM_LINE_END_DRUN(line)->data.x + LLM_LINE_END_DRUN(line)->data.width - LLM_LINE_START_DRUN(line)->data.x);
			LLM_AssureInternalState((line->width <= (uint16)(this->logicalWidth - GET_REC_RIGHTINDENT(recNode) - line->x)), LLM_ERR_INTERNAL_ALIGN_LINES);
		}
		else
		{
			
			line->width = (uint16)((uint16)RealPoint(posX) );
		}
	}
#else
    lineNode->data.rec = recNode;
#endif 

	
	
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


#ifndef ENABLE_TINY_PROFILE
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
#endif 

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
				LLM_AssureInternalState((gNode->data.relData > LpBase), LLM_ERR_INTERNAL_ALIGN_LINES);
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
#ifndef ENABLE_TINY_PROFILE
#ifdef ENABLE_BOLDFILTER
	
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
#endif 
}


#ifndef ENABLE_TINY_PROFILE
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

#if (defined ENABLE_RUNTIME_METRICSCHECK) || (defined ENABLE_EXTRA_RUN_PROPS)
	RunData * runDataPtr = &( RUN_DATA(runNode) );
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
		
		if((fontInst.font->head == NULL) || (LLM_GET_INT_FONTSIZE(runDataPtr->size) >= fontInst.font->head->lowestRecPPEM))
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
		baseArray[0] = (uint16)(baseArray[0] - (runDataPtr->deltaY));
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
	baseArray[0] = (uint16)(baseArray[0] - (runDataPtr->deltaY));
	baseArray[1] = (uint16)(baseArray[1] - (runDataPtr->deltaY));
	baseArray[2] = (uint16)(baseArray[2] - ((runDataPtr->deltaY) >> 4) );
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
#endif 

#ifdef ENABLE_TTF_FONT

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
#endif 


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
	LLM_CLIENT_ASSERT(((reposData != NULL) && (*reposData != NULL)), LLM_ERR_INTERNAL_DELETE_REPOS_DATA, &(((LLManager*)manager)->llmEnv));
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



#define IS_TRAIL_BYTE( c )          ( ((c) & 0xC0) == 0x80 )

#ifdef ENABLE_LLE_UTF8_STRING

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

	LLM_AssureValidInput((encString != NULL), LLM_ERR_INVALID_INPUT_STRING);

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
#endif 


#ifdef ENABLE_LLE_UTF16_STRING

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

	LLM_AssureValidInput((encString != NULL), LLM_ERR_INVALID_INPUT_STRING);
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
#endif 


#ifdef ENABLE_OTF

void
#ifdef ENABLE_COMPLEX_SHAPING
LLManager::applyOTF(int scriptID, int langID, uint8 shapingApplied, RunListNode* runNode)
#else
LLManager::applyOTF()
#endif 
{
#if (!defined ENABLE_RUN_LEVEL_OTF) && (defined ENABLE_COMPLEX_SHAPING)
	UNUSED(runNode);
#endif 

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
#ifdef ENABLE_RUN_LEVEL_OTF
			if(runNode != NULL)
			{
				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
			}
#endif 

			
			applyGSUBLookup(fontInst.otf, &this->placeHolder);

			
			rewindPlaceHolder(&this->placeHolder);

		}
#endif 

#ifdef ENABLE_OTF_GPOS
		if(fontInst.otf->LLM_GET_GPOS != NULL)
		{
#ifdef ENABLE_RUN_LEVEL_OTF
			if(runNode != NULL)
			{
				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
			}
#endif 

			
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
		this->placeHolder.lookupSyllableMask = LLMgetScriptSyllableLookupMask((LLMScriptName)scriptID INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
#endif 
		
		
		langSysRecord = getLangSysRecord(fontInst.otf, scriptTag->tag, langTag->tag, 1 INCLUDE_ARG_GRACEFULLY(&this->placeHolder));

		if((gsubTags != NULL) && (langSysRecord != NULL))
		{
			applyGsubFeature(langSysRecord, gsubTags, fontInst.otf, &this->placeHolder);
		}

#endif 

#ifdef ENABLE_OTF_GPOS

		if(fontInst.otf->LLM_GET_GPOS != NULL)
		{
			
			langSysRecord = getLangSysRecord(fontInst.otf, scriptTag->tag, langTag->tag, 0 INCLUDE_ARG_GRACEFULLY(&this->placeHolder));
			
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
#ifdef ENABLE_RUNDATA_CACHE
	uint16 script = lRun->runDataPtr->data.script;
#else
	uint16 script = lRun->rData.script;
#endif 
	switch(script)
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

#ifdef ENABLE_SINHALA_SHAPING
	case LLM_SCR_SINHALA:
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
	case LLM_SCR_TIBETAN:
#endif 
		{
			shapeIndic(script, &this->placeHolder);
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

#ifdef ENABLE_GASP_SUPPORT
void
LLManager::gaspifyCommands()
{
	if((this->enableGasp) && (this->aliasMode != LLMNoAntialias))
	{
		uint8 localGrayscale = this->origGrayscaleLevel;
		uint16 localCommand = this->origCommand;

		T2K_GaspifyTheCmds(fontInst.scaler, &localGrayscale, &localCommand);

		if((localCommand != this->command)
#if (! defined ENABLE_MULTIMODE_GLYPH_CACHING) || (defined ENABLE_NATIVE_OTF)
		   || (localGrayscale != greyScaleLevel)
#endif 
		   )
		{
			LLM_FLUSH_CACHE;
			
			LLM_AssureZeroErrorForCache();
		}
		
#ifdef ENABLE_CACHE
#if (defined ENABLE_MULTIMODE_GLYPH_CACHING) && (! defined ENABLE_NATIVE_OTF)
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

		if(
#ifdef ENABLE_STRONG_UNICODE_CHECK
			(LLM_IS_STRONG_UNICODE(uniValue) == 0) ||
#endif 
			LLM_IS_WHITESPACE_UNIVAL(uniValue))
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
			  ,RunData * currRunData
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
		LLM_AssureInternalState((cNode != NULL), LLM_ERR_INTERNAL_GET_NEXT_RUN);
	}

	rNode->data.uEnd = cNode->prev;

#ifdef LLM_NEED_SCRIPT
	currRunData->script = lType;

	LLM_SET_L_TO_R (rNode, LLMisScriptRtoL((LLMScriptName)lType INCLUDE_ARG_GRACEFULLY(&this->llmEnv)));

#ifdef ENABLE_LLM_UNICODE_RANGE
	if((fontID != lastID) && (lastID != 0xffff))
	{
		currRunData->fontID = lastID;
		(*lastFontID)      = fontID;
	}
	else
	{
		if((fontID != 0xffff) && (lastID != 0xffff))
		{
			currRunData->fontID = fontID;
		}
		else
#endif 

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
	if(this->scriptToFontMap[currRunData->script] != 0xFFFF)
	{
		currRunData->fontID = this->scriptToFontMap[currRunData->script];
	}
	else if(this->defaultFontID != 0xFFFF)
	{
		currRunData->fontID = this->defaultFontID;
	}
	else
#endif 
	{
		currRunData->fontID = this->curFontID;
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

	
	currRunData->bLevel = lLevel;

#endif 









}





#ifdef DO_LATER_FOR_DYNAMIC_RUN_BREAK
int
LLManager::compareRunsWithoutScript ( RunListNode * run1, RunListNode * run2)
{
	return ((RUN_DATA(run1).size == RUN_DATA(run2).size)     &&
	        (RUN_DATA(run1).style == RUN_DATA(run2).style)   &&
	        (RUN_DATA(run1).fontID == RUN_DATA(run2).fontID)) ;
}
#endif 
#ifdef ENABLE_BIDIR

void
LLManager::formatLineForBidi(LineRecListNode * recNode, LineListNode * lStart, LineListNode * lEnd,uint8 flag, uint8 needRender)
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

	F16Dot16 recMinX = 0;
	F16Dot16 recMaxX = 0;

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
			lNode->data.isLtoR |=  (RUN_DATA(tmpRun).bLevel & 0x01);

			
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
			
			LLM_FORMATBIDIRLINE(&lNode->data.dRunStart, &lNode->data.dRunEnd, &this->runHead, &this->runTail, recNode->data.embedLevel, this->bidirControl, &this->llmEnv);

			tmpRun = lNode->data.dRunStart;

			LLM_AssureInternalState((lNode->data.dRunStart->data.dPrev == NULL), LLM_ERR_INTERNAL_REFORMAT);
			LLM_AssureInternalState((lNode->data.dRunEnd->data.dNext == NULL), LLM_ERR_INTERNAL_REFORMAT);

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

#ifdef ENABLE_INTERCHAR_SPACING
				if((tmpRun == lNode->data.dRunEnd) && (this->interCharSpace != 0) && (tmpRun->data.dgEnd->data.bLevel != 0x00))
				{
#ifdef ENABLE_SPACE_WRAP
					if(tmpRun->data.dgEnd->data.aw != 0)
#endif 
					{
						tmpRun->data.dgEnd->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(tmpRun->data.dgEnd->data.aw - GET_FIXED_INTERCHARSPACE(this->interCharSpace));
						tmpRun->data.width = (uint16)(tmpRun->data.width - GET_INT_INTERCHARSPACE(this->interCharSpace));
						lNode->data.width = (uint16)(lNode->data.width - GET_INT_INTERCHARSPACE(this->interCharSpace));
					}
				}
#endif 

				tmpRun->data.x = (uint16)myPenX;
#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_AVOID_RECTS)
				reformatLtoRrun(tmpRun, &recMaxX, &recMinX, needRender, &fromStart, &extraWidth, &avRunNode, &avGidNode);
#else
				reformatLtoRrun(tmpRun, &recMaxX, &recMinX, needRender);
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

#ifdef ENABLE_LLE_STRING_METRICS
			if(this->mParam)
			{
				this->mParam->minX  = recMinX;
				this->mParam->maxRX = recMaxX;
			}
#endif 

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
			if((recNode->data.lStart == recNode->data.lEnd) || (recNode->data.maxX < (uint16)RealPoint(recMaxX)) )
			{
				recNode->data.maxX = (int16)((recMaxX + 0x8000) >> 16);
				recNode->data.minX = (int16)((recMinX + 0x8000) >> 16);
			}
#endif 
			recMaxX = 0;
			recMinX = 0;

		}

		lNode =lNode->next;

	} while(lNode != lEnd->next);

}


#endif 

void
LLManager::updateExtender()
{
#ifndef ENABLE_TINY_PROFILE
	
	this->extenderVal.width = 0;
	this->extenderVal.aw = 0;
	this->extenderVal.height = 0;

	
	this->extenderVal.extenderGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, this->extenderVal.unicode);
	this->extenderVal.size = this->fontSize;
	
	this->extenderVal.style = (uint16)this->fontStyle;

	RESET_HF_AND_CACHEKEY();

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

#ifdef ENABLE_WIDTH_LINE_BREAK
	this->extenderVal.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_DEVICE(this->extenderVal.width);
#endif 

	
	this->extenderVal.spaceGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, UNICODE_SPACE);

#ifdef ENABLE_RUNTIME_METRICSCHECK
	if(fontInst.scaler->yUnderlinePosition == 0)
	{
		this->LLM_RENDER_GLYPH_INTERNALLY((LLMGid)GetSfntClassGlyphIndex(fontInst.font, 0x0079), 0, 0);
		this->underLineMaxDescent = (uint16)(fontInst.scaler->height - (fontInst.scaler->fTop26Dot6 >> 6) + 1);
	}
#endif 
#endif 

#ifdef ENABLE_LLM_TERMINATION_STYLE
	this->updateLLMTerminationStyle();
#endif 

}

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
		LLM_AssureInternalState((this->tabstopArray != NULL), LLM_ERR_INTERNAL_GET_TAB_AW);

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


#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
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

	LLM_AssureInternalState((recNode != NULL), LLM_ERR_INTERNAL_ANCHOR_RUN);
	LLM_AssureInternalState((recNode->data.lStart != NULL), LLM_ERR_INTERNAL_ANCHOR_RUN);
	LLM_AssureInternalState((recNode->data.lEnd->data.runEnd), LLM_ERR_INTERNAL_ANCHOR_RUN);

	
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

#ifdef ENABLE_PREV_LINE_LAYOUT
	
	if((lineNode->prev) && (lineNode != recNode->data.lStart))
	{
		lineNode = lineNode->prev;
#ifdef ENABLE_SPACE_WRAP
		if(lineNode->data.spaceFlag)
		{
			this->unWrapSpace(lineNode);
		}
#endif 
	}
#endif 

	runNode = lineNode->data.runStart;
	this->createLayoutLines(runNode, recNode->data.lEnd->data.runEnd, runNode->data.line, recNode, 1);

#ifdef ENABLE_BIDIR
	formatLineForBidi(recNode, lineNode, recNode->data.lEnd,0, 1);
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

#ifdef ENABLE_LLM_TERMINATION_STYLE
void LLManager::updateLLMTerminationStyle()
{
	
	CLIENT_MEMSET(&this->terminationUni, 0, sizeof(this->terminationUni));

	RESET_HF_AND_CACHEKEY();
	
#ifndef ENABLE_TINY_PROFILE
	if(this->terminationArray == NULL)
#endif 
	{
		if(this->terminationUnicode != 0)
		{
			this->terminationUni.size = this->fontSize;
			this->terminationUni.fontID = this->curFontID;
#ifndef ENABLE_TINY_PROFILE
			this->terminationUni.style = (uint16)this->fontStyle;
#endif 
			this->terminationUni.extenderGlyphID = (LLMGid)GetSfntClassGlyphIndex(fontInst.font, this->terminationUnicode);

			LLM_RENDER_GLYPH_INTERNALLY(this->terminationUni.extenderGlyphID, 0, 0);

			this->terminationUni.width  = (uint16)fontInst.scaler->width;
			this->terminationUni.fLeft  = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
			this->terminationUni.height = (uint16)fontInst.scaler->height;
			this->terminationUni.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
			this->terminationUni.aw     = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
		}
	}
#ifndef ENABLE_TINY_PROFILE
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

#ifdef ENABLE_WIDTH_LINE_BREAK
		this->terminationRenderLength = (uint16)(this->terminationRenderLength - (tScaler->xAdvanceWidth16Dot16 >> 16) + tScaler->width);
#endif 

	}
#endif 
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
#ifndef ENABLE_TINY_PROFILE
					this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
#endif 
				}while(tmpNode != (LLMListNode *)this->uTail);

				
				tmpLine->data.rec->data.pBreak = this->uTail;

				this->uTail->data.index = (uint16)(this->runTail->data.uEnd->data.index + 1);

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
#ifndef ENABLE_TINY_PROFILE
					this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
#endif 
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
#ifndef ENABLE_TINY_PROFILE
					this->numLineCount = (uint16)(this->numLineCount - 1);
#endif 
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

	RESET_HF_AND_CACHEKEY();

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

		
#ifndef ENABLE_TINY_PROFILE
		if(this->terminationArray == NULL)
#endif 
		{
			firstUnicode = this->terminationUnicode;
#ifndef ENABLE_WIDTH_LINE_BREAK
			totWidth = (uint16)(this->terminationUniCount * LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw));
#else
			totWidth = (uint16)( ((this->terminationUniCount - 1) * LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw))
				+ (this->terminationUni.width) );
#endif 
		}
#ifndef ENABLE_TINY_PROFILE
		else
		{
			firstUnicode = this->terminationArray[0];
			totWidth = this->terminationRenderLength;
		}
#endif 

		
		if(totWidth > maxLineWidth)
		{
			perTerminationUniWidth = totWidth;
			localTerminationCount = this->terminationUniCount;

#ifndef ENABLE_TINY_PROFILE
			if(this->terminationArray == NULL)
#endif 
			{
				for(i = 0; perTerminationUniWidth > maxLineWidth;i++)
				{
					perTerminationUniWidth = perTerminationUniWidth - LLM_GNODE_GET_AW_DEVICE(this->terminationUni.aw);
					localTerminationCount--;
				}
			}
#ifndef ENABLE_TINY_PROFILE
			else
			{
				for(i = 0; perTerminationUniWidth > maxLineWidth;i++)
				{
					LLM_RENDER_GLYPH_INTERNALLY((LLMUnicode)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i]), 0, 0);
					perTerminationUniWidth = (uint32)(perTerminationUniWidth - (this->fontInst.scaler->xAdvanceWidth16Dot16 >> 16));
					localTerminationCount--;
				}
			}
#endif 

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
			uint16 index = 0;
			UniListNode * tmpUNode = NULL;

			runNode->data.x = 0;
			cNode = runNode->data.uStart->data.gLink;
			cNode = (GidListNode *)LLMADDBEFORENODEL(cNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			cNode->data = freshGidListNodeData;

			tmpUNode = runNode->data.uStart;
			tmpUNode = (UniListNode *)LLMADDBEFORENODEL(tmpUNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
			tmpUNode->data.unicode = firstUnicode;
			
			for(UniListNode * uNode = tmpUNode; uNode != tmpRecNode->data.pBreak->next;)
			{
				uNode->data.index = index++;
				uNode = uNode->next;
			}
			SET_SYLLABLE_START_END(tmpUNode);

			cNode->data.uLink = tmpUNode;
			tmpUNode->data.gLink = cNode;

			
			if(RUN_DATA(runNode).fontID == 0xFFFF)
			{
				if(runNode->prev != NULL)
				{
					RUN_DATA(runNode).fontID = RUN_DATA(runNode->prev).fontID;
				}
				else if(runNode->next != NULL)
				{
					RUN_DATA(runNode).fontID = RUN_DATA(runNode->next).fontID;
				}
				else
				{
					LLM_AssureInternalState((this->curFontID != 0xFFFF), LLM_ERR_INTERNAL_TERMINATION);
					RUN_DATA(runNode).fontID = this->curFontID;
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
#ifndef ENABLE_TINY_PROFILE
			if(this->terminationArray == NULL)
#endif 
			{
				for(i = 0; i < localTerminationCount; i++)
				{
					newArray[i] = this->terminationUni.extenderGlyphID;
				}
			}
#ifndef ENABLE_TINY_PROFILE
			else
			{
				for(i = 0;i < localTerminationCount; i++)
				{
					newArray[i] = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i]);
				}
			}
#endif 
			cNode->data.gid = newArray[0];

			createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
			placeHolder.cNode = cNode;
			
#ifndef ENABLE_TINY_PROFILE
			this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
#endif 
			replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount));
			
#ifndef ENABLE_TINY_PROFILE
			this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
#endif 

			this->penX = 0;
#ifndef ENABLE_TINY_PROFILE
			if(this->terminationArray == NULL)
#endif 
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
#ifndef ENABLE_TINY_PROFILE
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
#endif 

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
			this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);

			while((cNode != NULL) && ((uint32)(cNode->data.x + LLM_GNODE_GET_AW_DEVICE(cNode->data.aw) + totWidth) >= maxLineWidth))
			{
				getMappingInfoG(cNode,
					runNode->data.uStart, runNode->data.uEnd,
					runNode->data.gStart, runNode->data.gEnd,
					&u1, &u2, &g1, &g2);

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
#ifdef ENABLE_CUSTOMRUN
			
			if(runNode->data.objType != 0x00)
			{
				goto IMAGE_RUN_FOUND;
			}
#endif 

			SET_CUR_LAYOUT_PROPS_FROM_RUN(RUN_DATA(runNode));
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
#ifndef ENABLE_TINY_PROFILE
					this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
#endif 
				}

				u1 = u1->next;
				while(u1 != u2->next)
				{
					u1 = (UniListNode *)LLMDELETENODEL(u1, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
#ifndef ENABLE_TINY_PROFILE
					this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
#endif 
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

			this->penX = ((cNode->data.x) << 16) + LLM_GNODE_GET_AW_REAL(cNode->data.aw);
			SET_CUR_LAYOUT_PROPS_FROM_RUN(RUN_DATA(runNode));

			
			if(RUN_DATA(runNode).fontID != this->curFontID)
			{
				this->selectFont(RUN_DATA(runNode).fontID);
			}

			newArray[0] = cNode->data.gid;
#ifndef ENABLE_TINY_PROFILE
			if(this->terminationArray == NULL)
#endif 
			{
				for(i = 1;i <= localTerminationCount; i++)
				{
					newArray[i] = this->terminationUni.extenderGlyphID;
				}

				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
				placeHolder.cNode = cNode;
#ifndef ENABLE_TINY_PROFILE
				this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
#endif 
				replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount + 1));
				
#ifndef ENABLE_TINY_PROFILE
				this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
#endif 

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
#ifndef ENABLE_TINY_PROFILE
			else
			{
				for(i = 1;i <= localTerminationCount; i++)
				{
					newArray[i] = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, this->terminationArray[i - 1]);
				}

				createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd, &runNode->data.gStart, &runNode->data.gEnd);
				placeHolder.cNode = cNode;
				
#ifndef ENABLE_TINY_PROFILE
				this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
				replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount + 1));
				this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
#else
				replaceOneByNumGlyph(&this->placeHolder, newArray, (uint16)(localTerminationCount + 1));
#endif 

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
#endif 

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

#ifdef ENABLE_CUSTOMRUN
IMAGE_RUN_FOUND:
#endif 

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

#ifndef ENABLE_TINY_PROFILE
		
		this->lastPenX = (this->penX + 0x8000) >>16;
#endif 

		if(alignLineFlag == 0x01)
		{
			alignLineLayout(tmpLine, tmpRecNode
#ifndef ENABLE_TINY_PROFILE
							, this->penX, 0
#endif 
							);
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
				
				if(tmpNode == run->data.gEnd)
				{
					run = run->next;
				}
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

#ifdef ENABLE_DIRECT_GPOS_ACCESS
void 
LLManager::updateGPOSData(int16 deltaShiftX, int16 deltaShiftY, uint16 diffOffset, uint16 runIndex)
{
	if(this->gposStruct[runIndex].gposArray != NULL)
	{
		uint8 xShift = 0;
		uint8 yShift = 0;
		uint8 * ptr = this->gposStruct[runIndex].gposArray + this->gposStruct[runIndex].gposArrayCount;

		
		if(deltaShiftX >= 0)
		{
			xShift = (uint8)(deltaShiftX & 0x1F);
		}
		else
		{
			xShift = (uint8)((-deltaShiftX) & 0x1F);
			xShift |= 32;
		}

		
		if(deltaShiftY >= 0)
		{
			yShift |= (int8)(deltaShiftY & 0x1F);
		}
		else
		{
			yShift |= (int8)((-deltaShiftY) & 0x1F);
			yShift |= 32;
		}

		if( diffOffset <= 127)
		{
			*ptr = (uint8)(diffOffset & 0xFF);
			ptr++;

			if(yShift == 0)
			{
				*ptr = (64 | (xShift & 0x3F));
				ptr++;
			}
			else if(xShift == 0)
			{
				*ptr = (128 | (yShift & 0x3F));
				ptr++;
			}
			else
			{
				*ptr = ( (192 | (xShift & 0x3F)) & 0xFF); 
				ptr++;
				*ptr =  yShift; 
				ptr ++;
			}
		}
		else
		{
			LLM_AssureInternalState(( diffOffset < 0x7FFF), LLM_ERR_INTERNAL_UPDATE_GPOS_DATA);

			*ptr = 128;
			*ptr |= (diffOffset & 0x7F);
			ptr++;

			*ptr = (uint8)(diffOffset & 0xFF);
			ptr++;
			if(yShift == 0)
			{
				*ptr = (64 | (xShift & 0x3F));
				ptr++;
			}
			else if(xShift == 0)
			{
				*ptr = (128 | (yShift & 0x3F));
				ptr++;
			}
			else
			{
				*ptr = ( (192 | (xShift & 0x3F)) & 0xFF); 
				ptr++;
				*ptr =  yShift; 
				ptr ++;
			}
		}
		this->gposStruct[runIndex].gposArrayCount = (uint16)(ptr - this->gposStruct[runIndex].gposArray);
	}
}
#endif 

#ifdef ENABLE_LLE_STRING_METRICS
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

			
			xValue = (F16Dot16)((gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
			if(this->mParam->maxRX < xValue)
			{
				this->mParam->maxRX = xValue;
			}
#else
			xValue = (F16Dot16)((gNode->data.x + gNode->data.width + gNode->data.fLeft) << 16);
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

			LLM_COPY_OBJECT(newRun->data, runNode->data);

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
#ifndef ENABLE_TINY_PROFILE
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
#endif 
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

			LLM_COPY_OBJECT(newRun->data, runNode->data);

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
#ifndef ENABLE_TINY_PROFILE
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
#endif 
			
			runNode->data.uEnd = uTmp->prev;
			runNode->data.gEnd = gTmp->prev;
#ifdef ENABLE_BIDIR
			runNode->data.dgEnd = runNode->data.gEnd;
#endif 
		}

#ifdef ENABLE_RUNDATA_CACHE
		
		runNode->data.runDataPtr->data.numRuns++;
#endif 

		this->modifyRunFontID(newRun, RUN_DATA(runNode).fontID);
		this->modifyRunScript(newRun, RUN_DATA(runNode).script);

	}
	else
	{
		newRun = runNode;

		uTmp = (UniListNode *)LLMADDBEFORENODEL(runNode->data.uStart,
			&uHead,&uTail,&runNode->data.uStart,&runNode->data.uEnd,this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

		
		recNode->data.uStart = uTmp;

		LLM_ADD_BEFORE_GID_NODE(recNode->data.uEnd->data.gLink, gTmp, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
#ifndef ENABLE_TINY_PROFILE
		this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
#endif 
	}

	
	uTmp->data.unicode = 0x0039;

	LLM_COPY_OBJECT(gTmp->data, freshGidListNodeData);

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

#ifdef ENABLE_PREV_LINE_LAYOUT
	
	if((lineNode->prev) && (lineNode != recNode->data.lStart))
	{
		lineNode = lineNode->prev;
#ifdef ENABLE_SPACE_WRAP
		if(lineNode->data.spaceFlag)
		{
			this->unWrapSpace(lineNode);
		}
#endif 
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

#ifdef ENABLE_LLM_WIDGET_SUPPORT

void LLManager::drawFromWidget(uint16 x,uint16 y)
{
	RENDER_GLYPH(x, y);
}
#endif 

#ifdef ENABLE_CACHE
void
LLManager :: makeCacheKey(uint16 htFac)
{
#ifndef ENABLE_NATIVE_OTF
	UNUSED(htFac);

	
	
	
	
	this->cacheKey = (uint32)(
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
#ifndef LLM_COLOR_FORMAT_MONO
							  ((uint32)(this->aliasMode << 30) & 0xC0000000)  |
#endif 
#endif 
#ifndef ENABLE_TINY_PROFILE
							  ((uint32)(this->fontStyle << 22) & 0x3FC00000)  |
#endif /* ENABLE_TINY_PROFILE */                              
							  (((uint32)LLM_GET_INT_FONTSIZE(this->fontSize)  << 11) & 0x003FF800)  |
							  (((uint32)this->curFontID      ) & 0x000007FF) );

#else
	

	
	
	
	
	this->cacheKey = (uint32)(
							  ((((uint32)htFac) << 25) & 0xFE000000)  |
							  ((uint32)(this->fontStyle << 17) & 0x01FE0000)  |
							  (((uint32)LLM_GET_INT_FONTSIZE(this->fontSize)  << 7) & 0x0001FF80)  |
							  (((uint32)this->curFontID      ) & 0x0000007F) );

#endif 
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
	    LLM_AssureInternalState(( errCode == 0 ), LLM_ERR_INTERNAL_SET_FONT);
	}

	
	llmFont->in = New_InputStream3( llmFont->mem, (uint8 *)byteArray, length, &errCode );
	LLM_FF_ERRCODE_ASSERT;

#ifdef ENABLE_ALTERNATE_FONT_STREAM
	if((altByteArray != NULL) && (altLength > 0))
	{
		llmFont->altIn = New_InputStream3( llmFont->mem, (uint8 *)altByteArray, altLength, &errCode );
		LLM_AssertZeroError();
	}
	else
	{
		llmFont->altIn = NULL;
	}
#endif 

	setFont(llmFont);

} 

void
LLManager::setFont(LLMFont * llmFont)
{
#ifdef ENABLE_EXTENDED_BDF
	bdfOTF * bdfOTFObj = NULL;
#endif 

#ifdef ENABLE_GRACEFUL_HANDLING
	this->removedFontID = -1;
#endif 

	
	llmFont->fontType = FF_FontTypeFromStream(llmFont->in, &errCode);

	if((llmFont->fontType != FONT_TYPE_UNKNOWN) && (errCode == 0))
	{

#ifdef ENABLE_T1
		uint32 length = SizeInStream(llmFont->in);
		int sByte = ReadUnsignedByteMacro(llmFont->in);

		Rewind_InputStream(llmFont->in);

		
		LLM_AssureInternalState((length > 2 ), LLM_ERR_INTERNAL_SET_FONT);

		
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
		LLM_AssureInternalState(( errCode != 0 ), LLM_ERR_INTERNAL_SET_FONT);
		errCode = 0;
		goto BADFONT;
	}

#ifdef ENABLE_OTF
	
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS) || defined(ENABLE_OTF_GDEF)

	
	
	if((llmFont->fontType == FONT_TYPE_OTF) || (llmFont->fontType == FONT_TYPE_TT_OR_T2K)
#ifdef ENABLE_EXTENDED_BDF
		|| (llmFont->fontType == FONT_TYPE_BDF)
#endif 
		)
	{

		
#ifdef ENABLE_EXTENDED_BDF
		if(llmFont->font->bdf != NULL)
		{
			bdfOTFObj = llmFont->font->bdf->bdfOTFObj;
		}

		if((bdfOTFObj != NULL) && (
#ifdef ENABLE_OTF_GSUB
			(bdfOTFObj->gsubLength != 0x00) ||
#endif 
#ifdef ENABLE_OTF_GPOS
			(bdfOTFObj->gposLength != 0x00) ||
#endif 
#ifdef ENABLE_OTF_GDEF
			(bdfOTFObj->gdefLength != 0x00)
#endif 
			) )
		{
			llmFont->isOTF = 1;
		}
		else
#endif 
#ifdef ENABLE_OTF_GSUB
		if((llmFont->isOTF != 1) && (GetTableDirEntry_sfntClass( llmFont->font, tag_GSUB ) != NULL))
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
			llmFont->otf = CreateOtfClass(llmFont->mem, llmFont->in INCLUDE_ARG_GRACEFULLY(&this->placeHolder));

			if((errCode = LLM_ENV_SETJMP) == 0)
			{
				LoadOTFTables(llmFont->otf, llmFont->font, &this->placeHolder);
#ifdef ENABLE_OTF_PREPROCESSING
				createCovRange(llmFont);
#endif 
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
		LLM_AssureInternalState(( errCode == 0 ), LLM_ERR_INTERNAL_SET_FONT);
		
		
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
				LLM_AssureInternalState((this->errCode == 0), LLM_ERR_INTERNAL_SET_FONT);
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

#ifdef ENABLE_DIRECT_METRICS
uint8
LLManager:: getGlyphProps(uint16 gid, RunListNode * runNode, LLMStaticDataGlyphMetrics * glyphObj, int * prevIndex)
{
	int fontSize = RUN_DATA(runNode).size;
	int greyScaleLevel = this->greyScaleLevel;
	LLMFontGlyphMetrics * fontGlyphMetrics = this->llmFontArray[RUN_DATA(runNode).fontID].fontGlyphMetrics;
	int fontGlyphMetricsLength = this->llmFontArray[RUN_DATA(runNode).fontID].fontGlyphMetricsLength;

	int ini = 0;
	int fin = fontGlyphMetricsLength;
	int mid = (*prevIndex);

	if(mid == -1)
	{
		while(fin > ini)
		{
			mid = (ini + fin) >> 1;
			if(fontGlyphMetrics[mid].size == fontSize)
			{
				if(fontGlyphMetrics[mid].greyMode > greyScaleLevel)
				{
					while((fontGlyphMetrics[mid].size == fontSize) && (fontGlyphMetrics[mid].greyMode != greyScaleLevel))
					{
						mid--;
					}
				}
				else if(fontGlyphMetrics[mid].greyMode < greyScaleLevel)
				{
					while((fontGlyphMetrics[mid].size == fontSize) && (fontGlyphMetrics[mid].greyMode != greyScaleLevel))
					{
						mid++;
					}
				}
				(*prevIndex) = mid;
				break;
			}
			else if(fontGlyphMetrics[mid].size > fontSize)
			{
				fin = mid;
			}
			else if(fontGlyphMetrics[mid].size < fontSize)
			{
				ini = mid + 1;
			}
		}
	}

	if((fin > ini) && (gid < fontGlyphMetrics[mid].gidCount))
	{
		glyphObj->aw     =  (F16Dot16)fontGlyphMetrics[mid].gMetrics[gid].aw;
		glyphObj->width  =  (uint16)fontGlyphMetrics[mid].gMetrics[gid].width;
		glyphObj->height =  (uint16)fontGlyphMetrics[mid].gMetrics[gid].height;
		glyphObj->fLeft  =  (F26Dot6)fontGlyphMetrics[mid].gMetrics[gid].fLeft;
		glyphObj->fTop   =  (F26Dot6)fontGlyphMetrics[mid].gMetrics[gid].fTop;
		return 1;
	}

	return 0;
}
#endif 

#ifdef ENABLE_OTF_PREPROCESSING
void 
LLManager::freeCovRange(LLMCoverageRange *covRange)
{
	if(covRange)
	{
		if(covRange->gsubRange)
		{
			CLIENT_FREE(covRange->gsubRange);
		}
	
		if(covRange->gposRange)
		{
			CLIENT_FREE(covRange->gposRange);
		}

		CLIENT_FREE(covRange);
		covRange = NULL;

	}
}

void
LLManager::createCovRange(LLMFont *llmfont)
{
	sfnt_DirectoryEntry *dirEntry;

	if ((llmfont->covRange == NULL) &&
		((dirEntry = GetTableDirEntry_sfntClass(llmfont->font, tag_OTFP )) != NULL))
	{
		InputStream * stream;
		LLMCoverageRange *covRange;
		uint16 i;
		uint32 temp;

		stream = New_InputStream2( llmfont->font->mem, llmfont->font->in, dirEntry->offset, dirEntry->length, 0, NULL );

		covRange = (LLMCoverageRange*)CLIENT_MALLOC(sizeof(LLMCoverageRange));

		covRange->gsubRangeLength = ReadInt16(stream)/sizeof(LLMRange);
		covRange->gsubRange = (LLMRange *)CLIENT_MALLOC(covRange->gsubRangeLength * sizeof(LLMRange));
		for(i=0;i<covRange->gsubRangeLength;i++)
		{
			temp = ReadInt32(stream);
			covRange->gsubRange[i].start = (uint16) ((temp>>16) & 0xffff);
			covRange->gsubRange[i].end = (uint16) (temp & 0xffff);
		}

		covRange->gposRangeLength = ReadInt16(stream)/sizeof(LLMRange);
		covRange->gposRange = (LLMRange *)CLIENT_MALLOC(covRange->gposRangeLength * sizeof(LLMRange));
		for(i=0;i<covRange->gposRangeLength;i++)
		{
			temp = ReadInt32(stream);
			covRange->gposRange[i].start = (uint16) ((temp>>16) & 0xffff);
			covRange->gposRange[i].end = (uint16) (temp & 0xffff);
		}

		llmfont->covRange = covRange;
		llmfont->covRangeSetFlag = 1;

		
		Delete_InputStream (stream, NULL);

	}
}
#endif 


void
LLManager::getLineHeight(void)
{
	
	
#ifdef ENABLE_CHAR_TRANSFORMATION
	if(this->glyphTransMatType == 0x02)
	{
		
		maxAscent = (uint16)((-fontInst.scaler->yAscender) >> 16);
		maxDescent = (uint16)(fontInst.scaler->yDescender >> 16);
	}
	else
#endif 
	{
		maxAscent = (uint16)(fontInst.scaler->yAscender >> 16);
		maxDescent = (uint16)((-fontInst.scaler->yDescender) >> 16);
	} 
	lineHeight = (uint16)(maxAscent + maxDescent + 1);

}

#ifdef ENABLE_FRACTIONAL_SIZE
void 
LLManager::finalizeZoom(F16Dot16 factor)
{
#ifdef ENABLE_DYNAMIC_RUNCHANGE

	
	RunListNode *tRunNode;
	RunListNode *runNode = this->runHead;
	RunListNode *runEnd = this->runTail->next;
	F16Dot16 fracSize;

	while(runNode != runEnd)
	{
		
		fracSize = util_FixMul(RUN_DATA(runNode).size, factor);

		if(runNode->data.gStart != NULL)
		{
			
			setRunProperties(runNode->data.uEnd, runNode, runNode->data.line->data.rec, 
							fracSize, RUN_DATA(runNode).fontID, (LLMFontStyle)RUN_DATA(runNode).style, 
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
							RUN_DATA(runNode).interCharSpace, 
#endif 
							RUN_DATA(runNode).deltaY,
#endif 
							&tRunNode);

			
			runNode = tRunNode->next;
		}
		else
		{
			
			LineListNode *lineNode = runNode->data.line;

			RUN_DATA(runNode).size = fracSize;
			setFracSize(fracSize);

			lineNode->data.ascent = 0;
			lineNode->data.height = 0;

			runNode->data.ascent = this->maxAscent;
			runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);

			UPDATE_LLM_LINE(lineNode, runNode);

			reLocateLineNodes(lineNode, this->lTail->next);

			runNode = runNode->next;
		}
	}

#else

	
	setFracSize(util_FixMul(this->fontSize, factor));

	lHead = lTail = NULL;
	rHead = rTail = NULL;
	runHead = runTail = NULL;
	
#ifndef ENABLE_TINY_PROFILE
	this->numLineCount = 0;
	this->numUnicodeCount = 0;
	this->numGlyphCount = 0;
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

	resetMemMan(this->lineListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->recListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->runListMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
	resetMemMan(this->reposMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));

	
	LLMDELETENODEL(this->gTail, &this->gHead, &this->gTail, NULL, NULL, this->gidListMemMan);
	LLMDELETENODEL(this->uTail, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);

	layoutStringInternally(this->startX - this->leftIndent, this->startY);
#endif 
}
#endif 


void
LLManager::resetAllMemMans()
{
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
}

#endif 




 
