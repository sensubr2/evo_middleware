/*
 * LLMDynamic.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMDynamic.cpp,v 1.103 2012/03/01 09:40:27 mgupta Exp $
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

#ifdef ENABLE_DYNAMIC_RUNCHANGE

#ifdef __cplusplus
extern "C" {            
#endif  

#if !defined(ENABLE_UDB_SUPPORT) || defined(ENABLE_BIDIR)
uint8 getUniDataValue (LLMUnicode unicode);
#endif 

#ifdef ENABLE_BIDIR
LLM_DECL_FORMATBIDIRLINE;
LLM_DECL_FORMATBIDIRPARA;
#endif 

#ifdef __cplusplus
}
#endif  


#ifdef ENABLE_GRACEFUL_HANDLING
#ifdef LLM_CHECK_COMPLEXWORD
#ifndef ENABLE_MANUAL_OTF
#ifdef LLM_NEED_SCRIPT
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(LLMisScriptComplex((LLMScriptName)RUN_DATA(__rNode).script, __llmEnv))
#endif 
#else
#ifdef LLM_NEED_SCRIPT
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(LLMisScriptComplex((LLMScriptName)RUN_DATA(__rNode).script, __llmEnv) || (this->fontInst.isOTF) OR_IS_PANO_OTF_PRESENT)
#else
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(this->fontInst.isOTF OR_IS_PANO_OTF_PRESENT)
#endif 
#endif 
#endif 

#else				

#ifdef LLM_CHECK_COMPLEXWORD
#ifndef ENABLE_MANUAL_OTF
#ifdef LLM_NEED_SCRIPT
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(LLMisScriptComplex((LLMScriptName)RUN_DATA(__rNode).script))
#endif 
#else
#ifdef LLM_NEED_SCRIPT
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(LLMisScriptComplex((LLMScriptName)RUN_DATA(__rNode).script) || (this->fontInst.isOTF) OR_IS_PANO_OTF_PRESENT)
#else
#define LLM_IS_WORD_COMPLEX(__rNode, __llmEnv)														\
	(this->fontInst.isOTF OR_IS_PANO_OTF_PRESENT)
#endif 
#endif 
#endif 
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
#define SCRIPTLANG_SAME_AS_HASH_ENTRY(__newGsub, __newGpos, __hash)  (__newGsub.scriptIndex == __hash.gsubScriptIndex) &&		\
													(__newGpos.scriptIndex == __hash.gposScriptIndex) &&						\
													(__newGsub.langIndex == __hash.gsubLangIndex) &&							\
													(__newGpos.langIndex == __hash.gposLangIndex) &&							\
													(__newGsub.featureCount == (__hash.featureCount & 0x00FF))&&				\
													(__newGpos.featureCount == ((__hash.featureCount & 0xFF00) >> 8))

#define COPY_SCRIPTLANG_TO_HASH_ENTRY(__newGsub, __newGpos, __hash)  __hash.gsubScriptIndex = __newGsub.scriptIndex;			\
													__hash.gposScriptIndex = __newGpos.scriptIndex;								\
													__hash.gsubLangIndex = __newGsub.langIndex;									\
													__hash.gposLangIndex = __newGpos.langIndex;									\
													__hash.featureCount = __newGpos.featureCount;								\
													__hash.featureCount = (uint16)(__hash.featureCount << 8);					\
													__hash.featureCount = (uint16)(__hash.featureCount | __newGsub.featureCount);
#endif 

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

void
LLManager::reIndexUniNodes( LineRecListNode * recNode, RunListNode * sRunNode, RunListNode * eRunNode)
{
	uint16 baseIndex = 0;
	UniListNode * uNode = sRunNode->data.uStart;
	UniListNode * uEnd = eRunNode->data.uEnd;

	if(sRunNode != recNode->data.lStart->data.runStart)
	{
		baseIndex = (uint16)(sRunNode->prev->data.uEnd->data.index + 1);
	}

	do
	{
		uNode->data.index = (uint16)baseIndex;
		uNode = uNode->next;
		baseIndex = (uint16)(baseIndex + 1);
	}while (uNode != uEnd->next);

	if(recNode->data.uStart != recNode->data.uEnd)
	{
		recNode->data.uEnd->data.index = (uint16)(recNode->data.uEnd->prev->data.index + 1);

		if(recNode->data.uEnd != recNode->data.pBreak)
		{
			if(recNode->data.uEnd->next == recNode->data.pBreak)
			{
				recNode->data.pBreak->data.index = (uint16)(recNode->data.uEnd->data.index + 1);
			}
			else
			{
				LLM_AssureInternalState((recNode->data.pBreak->data.unicode == 0), LLM_ERR_INTERNAL_REINDEX_UNODES);
				LLM_AssureInternalState((recNode->data.pBreak->prev->prev == recNode->data.uEnd), LLM_ERR_INTERNAL_REINDEX_UNODES);

				recNode->data.pBreak->prev->data.index = (uint16)(recNode->data.uEnd->data.index + 1);
				recNode->data.pBreak->data.index       = (uint16)(recNode->data.uEnd->data.index + 2);

			}
		}
	}
	else if(recNode->data.uEnd != recNode->data.pBreak)
	{
		
		recNode->data.pBreak->data.index = (uint16)(recNode->data.uEnd->data.index + 1);
	}

}


void
LLManager::reIndexRecLines (LineRecListNode * recNode)
{
	
	uint16 index = 0;
	LineListNode * lStart = recNode->data.lStart;
	LineListNode * lEnd = recNode->data.lEnd->next;

	do
	{
		lStart->data.index = index;

		index = (uint16)(index + 1);
		lStart = lStart->next;

	}while(lStart != lEnd);

    
	if(recNode != rHead)
	{
		recNode->data.uniStart = recNode->prev->data.uniStart + recNode->prev->data.pBreak->data.index + 1;
	}

}

void
LLManager::removeExtender(RunListNode * rNode)
{
	GidListNode * gNode;

	LLM_AssureInternalState((rNode != NULL), LLM_ERR_INTERNAL_REMOVE_EXTENDER);
	LLM_AssureInternalState((LLM_GET_HAS_EXTENDER(rNode)), LLM_ERR_INTERNAL_REMOVE_EXTENDER);

	gNode = rNode->data.gEnd->prev;

	LLM_AssureInternalState((gNode != NULL), LLM_ERR_INTERNAL_REMOVE_EXTENDER);

	createPlaceHolder(&this->placeHolder, rNode->data.uStart, rNode->data.uEnd, &rNode->data.gStart, &rNode->data.gEnd);
	placeHolder.cNode = gNode;
	this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
	replaceNumGlyphByOne(&this->placeHolder, gNode->data.gid, 2);
	this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

	LLM_UNSET_HAS_EXTENDER(rNode);

}


void
LLManager::reLocateLineNodes(LineListNode * lStart, LineListNode * lEnd)
{
	LineRecListNode * recStart = lStart->data.rec;
	LineRecListNode * recNode = recStart;

	LLM_AssureInternalState((recStart != NULL), LLM_ERR_INTERNAL_RELOCATE_LNODES);

	if(lStart == this->lHead)
	{
		
		lStart->data.baseY = (uint32)(this->startY + lStart->data.ascent - 1);

#ifdef ENABLE_LINEGAP
		if(GET_REC_BEFOREGAP(recNode) > 0)
		{
			LLM_AssureInternalState((recNode == this->rHead), LLM_ERR_INTERNAL_RELOCATE_LNODES);
			lStart->data.baseY = (uint32)(lStart->data.baseY + GET_REC_BEFOREGAP(recNode));
		}
#endif 

		lStart = lStart->next;
	}

	
	if(lStart != lEnd)
	{
#ifndef ENABLE_LINEGAP
		do
		{
			lStart->data.baseY = (uint32)(lStart->prev->data.baseY + lStart->prev->data.height  - lStart->prev->data.ascent + lStart->data.ascent);
			lStart = lStart->next;
		}while(lStart != lEnd);
#else
		do
		{
			recNode = lStart->data.rec;

			if((GET_REC_LINEGAP(recNode) < 1) && (GET_REC_BEFOREGAP(recNode) < 1) && (recNode == this->rHead || (GET_REC_AFTERGAP(recNode->prev) < 1)))
			{
				do
				{
					lStart->data.baseY = (uint32)(lStart->prev->data.baseY + lStart->prev->data.height  - lStart->prev->data.ascent + lStart->data.ascent);
					lStart = lStart->next;
				}while((lStart != lEnd) && (lStart != recNode->data.lEnd->next));
			}
			else
			{
				do
				{
					if(lStart->data.rec->data.lStart != lStart)
					{
						
						if(GET_REC_LINEGAP(recNode) > 0)
						{
							lStart->data.baseY = (uint32)(lStart->prev->data.baseY + GET_REC_LINEGAP(recNode));
						}
						else
						{
							lStart->data.baseY = (uint32)(lStart->prev->data.baseY + lStart->prev->data.height  - lStart->prev->data.ascent + lStart->data.ascent);
						}
					}
					else
					{
						
						lStart->data.baseY = (uint32)(lStart->prev->data.baseY + lStart->prev->data.height  - lStart->prev->data.ascent + lStart->data.ascent);

						if(GET_REC_BEFOREGAP(recNode) > 0)
						{
							lStart->data.baseY = (uint32)(lStart->data.baseY + GET_REC_BEFOREGAP(recNode));
						}

						if(recNode != this->rHead)
						{
							lStart->data.baseY = lStart->data.baseY + GET_REC_AFTERGAP(recNode->prev);
						}

					}

					lStart = lStart->next;

				}while((lStart != lEnd) && (lStart != recNode->data.lEnd->next));

			}

		}while(lStart != lEnd);
#endif 
	}

	recNode = recStart;

	
	do
	{
		UPDATE_RECORD_BASEY(recNode)
		recNode = recNode->next;

	}while(recNode != NULL);


}

void
LLManager::reShapeWord(UniListNode * fNode, UniListNode * lNode, RunListNode * runNode)
{
#ifdef ENABLE_SHAPING
	uint8 shapingApplied;
#endif 

	RunListNode tempRunNode;

	if(this->curFontID != RUN_DATA(runNode).fontID)
	{
		this->selectFont(RUN_DATA(runNode).fontID);
	}

#ifdef ENABLE_RUNDATA_CACHE
	
	tempRunNode.data.runDataPtr = NULL;
#endif 

	copyRun(&tempRunNode, runNode
#ifdef ENABLE_RUNDATA_CACHE
		, 0
#endif 
		);

	tempRunNode.data.uStart = fNode;
	tempRunNode.data.uEnd = lNode;
	tempRunNode.data.gStart = fNode->data.gLink;
	tempRunNode.data.gEnd = lNode->data.gLink;

	
	tempRunNode.data.line = NULL;

#ifdef LLM_CHECK_COMPLEXWORD
	if(LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv))
#endif 
	{
		createPlaceHolder(&this->placeHolder, tempRunNode.data.uStart, tempRunNode.data.uEnd,
						  &tempRunNode.data.gStart, &tempRunNode.data.gEnd);
		this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;
#ifdef ENABLE_COMPLEX_SHAPING
		
		shapingApplied = applyShaping(&tempRunNode.data);
#endif 

#ifdef ENABLE_NATIVE_OTF
		
		applyPanoOTF(&tempRunNode);
#endif 

#ifdef ENABLE_OTF
		if(fontInst.isOTF == 1)
		{
#ifdef ENABLE_COMPLEX_SHAPING

#ifdef ENABLE_RUN_LEVEL_OTF
			
			this->markLookupsForCurrRun(&tempRunNode, fontInst.otf);
#endif 

			this->applyOTF(RUN_DATA(&tempRunNode).script, RUN_DATA(&tempRunNode).lang, shapingApplied
#ifdef ENABLE_RUN_LEVEL_OTF
			, &tempRunNode
#endif 
			);
#else
			applyOTF();
#endif 
		}

#ifdef ENABLE_MATRA_ADJUST
		
		if(shapingApplied && (this->placeHolder.numAdjs != 0))
		{
			
			applyMpreAdjusts(&this->placeHolder);
		}
#endif 
#endif 

		this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;
		if(tempRunNode.data.uStart == runNode->data.uStart)
		{
			runNode->data.gStart = tempRunNode.data.gStart;
#ifdef ENABLE_BIDIR
			runNode->data.dgStart = tempRunNode.data.gStart;
#endif 
		}

		if(tempRunNode.data.uEnd == runNode->data.uEnd)
		{
			runNode->data.gEnd = tempRunNode.data.gEnd;
#ifdef ENABLE_BIDIR
			runNode->data.dgEnd = tempRunNode.data.gEnd;
#endif 
		}
	}

	
	locateRunNodes(&tempRunNode);

}


void
LLManager::deleteListNode (UniListNode * uniNode, RunListNode * runNode, LineRecListNode * recNode,
						   UniListNode ** tUniNode, RunListNode ** tRunNode, LineRecListNode ** tRecNode)
{
	UniListNode * fNode; 
	UniListNode * lNode; 
	UniListNode * uNode = NULL;
	UniListNode * origFNode = NULL;
	UniListNode * origLNode = NULL;
	UniListNode * retUniNode = uniNode->next;
	GidListNode * gNode;
	LineListNode * lineNode = runNode->data.line;
	LineListNode * lStart = lineNode;
	LineListNode * lEnd = NULL;
	uint8 isFirst = 0;
	uint8 isSingleChar = 0;
	uint8 firstLastFlags = 0; 
#if defined (LLM_CHECK_COMPLEXWORD) || defined (ENABLE_AUTO_KERNING)
	uint8 newCheckFlag = 0;
#endif 
	RunListNode * runStart = lineNode->data.runStart;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;

	
	uint8 firstFlag = (uint8)(uniNode == runStart->data.uStart);
#endif 

	LLM_AssureInternalState(((recNode != NULL) && (runNode != NULL) && (lStart != NULL)), LLM_ERR_INTERNAL_DELETE_NODES);

	
	if((uniNode == lineNode->data.runEnd->data.uEnd) && (uniNode != recNode->data.uStart) && (uniNode->prev != NULL))
	{
		retUniNode = uniNode->prev;
	}

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.spaceFlag)
	{
		this->unWrapSpace(lineNode);
	}
#endif 

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	if(runNode->data.objType == 2)
	{
		this->unWrapImage(NULL,runNode,1,&runNode);
	}
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	if(runNode->data.objType == 1)
	{
		runNode->data.imageIndex = 0xFFFF;
		runNode->data.objType  = 0;
	}
#endif 

	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode,lineNode);
#endif 

	if(((uniNode == recNode->data.uEnd) || ((recNode->data.uEnd != recNode->data.pBreak) && (uniNode == recNode->data.pBreak))) && (recNode->next != NULL))
	{
		mergeRecords(uniNode, recNode, recNode->next, tUniNode, tRunNode, tRecNode);
		return;
	}

	*tRunNode = runNode;
	*tRecNode = recNode;
	fNode = uniNode;
	lNode = uniNode;

	
	if(runNode->data.gStart == NULL)
	{
		
		if(uniNode != recNode->data.uEnd)
		{
			if(uniNode == recNode->data.pBreak)
			{
				LLM_AssureInternalState((uniNode->prev != NULL), LLM_ERR_INTERNAL_DELETE_NODES);
			}
			else
			{
				LLM_AssureInternalState((recNode == this->rTail), LLM_ERR_INTERNAL_DELETE_NODES);
				LLM_AssureInternalState((uniNode == recNode->data.uEnd->next), LLM_ERR_INTERNAL_DELETE_NODES);
			}

			uniNode = uniNode->prev;
			retUniNode = uniNode->next;

		}

		uNode = uniNode;
		LLM_AssureInternalState(((uNode == recNode->data.uEnd) || (uNode == recNode->data.pBreak)), LLM_ERR_INTERNAL_DELETE_NODES);

		gNode = uNode->data.gLink;
		LLM_AssureInternalState((gNode->data.rData == NULL), LLM_ERR_INTERNAL_DELETE_NODES);

		
		LLM_DELETE_GID_NODE( gNode, gNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
		this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

		
		uNode = (UniListNode *)LLMDELETENODEL(uNode, &uHead, &uTail, NULL, NULL, this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);

		if(recNode->data.pBreak != recNode->data.uEnd)
		{

			uNode = recNode->data.pBreak;

			if(uNode->data.unicode == 0)
			{
				uNode = uNode->prev;

				if(uNode != NULL)
				{
					
					if((recNode->prev != NULL) && (uNode == recNode->prev->data.pBreak))
					{
						recNode->prev->data.pBreak = uNode->next;
						goto LABEL_DELETE_RUN_PREV;
					}
				}
			}

			if((uNode != recNode->data.uEnd) && (uNode != NULL))
			{
				gNode = uNode->data.gLink;
				LLM_AssureInternalState((gNode->data.rData == NULL), LLM_ERR_INTERNAL_DELETE_NODES);
				LLM_AssureInternalState((retUniNode == uNode), LLM_ERR_INTERNAL_DELETE_NODES);
				retUniNode = retUniNode->next;

				
				LLM_DELETE_GID_NODE(gNode, gNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
				this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

				
				uNode = (UniListNode *)LLMDELETENODEL(uNode, &uHead, &uTail, NULL, NULL, this->uniListMemMan);
				this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
			}

		}

LABEL_DELETE_RUN_PREV:
		runNode->data.uStart = runNode->data.uEnd = NULL;

		LLM_AssureInternalState((runNode->data.gEnd == NULL), LLM_ERR_INTERNAL_DELETE_NODES);
		goto LABEL_DELETE_RUN;

	}

	if(!LLM_IS_WHITESPACE(uniNode->data.unicode) && (runNode->data.uStart != runNode->data.uEnd))
	{
		
		while(!LLM_IS_WHITESPACE(fNode->data.unicode) && (fNode != runNode->data.uStart))
		{
			fNode = fNode->prev;
		}

		if((fNode != uNode) && ((fNode != runNode->data.uStart) || LLM_IS_WHITESPACE(fNode->data.unicode)))
		{
			fNode = fNode->next;
		}

		
		while(!LLM_IS_WHITESPACE(lNode->data.unicode) && (lNode != runNode->data.uEnd) )
		{
			lNode = lNode->next;
		}

		if((lNode != uNode) && ((lNode != runNode->data.uEnd) || LLM_IS_WHITESPACE(lNode->data.unicode)))
		{
			lNode = lNode->prev;
		}

		origFNode = fNode;
		origLNode = lNode;

		if(fNode == lNode)
		{
			isSingleChar = 1;
		}

		uNode = fNode;

		if(uNode->data.gLink == runNode->data.gStart)
		{
			isFirst = 1;
		}

		if(fNode == runNode->data.uStart)
		{
			firstLastFlags |= 0x01;
		}

		if(lNode == runNode->data.uEnd)
		{
			firstLastFlags |= 0x02;
		}

		if(fNode != lNode)
		{
			if(uniNode == fNode)
				fNode = fNode->next;
			else if(uniNode ==lNode)
				lNode = lNode->prev;

		}
	}

	
#if defined (LLM_CHECK_COMPLEXWORD) || defined (ENABLE_AUTO_KERNING)
	if( LLM_IS_WHITESPACE(uniNode->data.unicode) && (uniNode != runNode->data.uStart) && (uniNode != runNode->data.uEnd) &&
		(fNode->prev != NULL) && (!LLM_IS_WHITESPACE(fNode->prev->data.unicode)) &&
		(lNode->next != NULL) && (!LLM_IS_WHITESPACE(lNode->next->data.unicode)) && ( 1
#ifdef LLM_CHECK_COMPLEXWORD
	   || LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv)
#endif 
#ifdef ENABLE_AUTO_KERNING
	   || (this->enableAutoKerning)
#endif 
		))
	{

		
#ifdef LLM_CHECK_COMPLEXWORD
		if(LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv))
		{
			if((LLM_IS_WHITESPACE(fNode->data.unicode)) && (fNode != runNode->data.uStart))
			{
				fNode = fNode->prev;

				while((!LLM_IS_WHITESPACE(fNode->data.unicode)) && (fNode != runNode->data.uStart))
				{
					fNode = fNode->prev;
				}

				if(LLM_IS_WHITESPACE(fNode->data.unicode))
				{
					fNode = fNode->next;
				}
			}

		}
		else
#endif 
		{
			fNode = fNode->prev;
		}

		
#ifdef LLM_CHECK_COMPLEXWORD
		if(LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv))
		{
			if((LLM_IS_WHITESPACE(lNode->data.unicode)) && (lNode != runNode->data.uEnd))
			{
				lNode = lNode->next;
			}

			while((!LLM_IS_WHITESPACE(lNode->data.unicode)) && (lNode != runNode->data.uEnd))
			{
				lNode = lNode->next;
			}

			if(LLM_IS_WHITESPACE(lNode->data.unicode))
			{
				lNode = lNode->prev;
			}
		}
		else
#endif 
		{
			lNode = lNode->next;
		}

		origFNode = fNode;
		origLNode = lNode;

		newCheckFlag = 1;
		if(fNode == runNode->data.uStart)
		{
			firstLastFlags |= 0x01;
		}

		if(lNode == runNode->data.uEnd)
		{
			firstLastFlags |= 0x02;
		}
	}
#endif 

	
	if(this->curFontID != RUN_DATA(runNode).fontID)
	{
		selectFont(RUN_DATA(runNode).fontID);
	}

	if(
#if defined (LLM_CHECK_COMPLEXWORD) || defined (ENABLE_AUTO_KERNING)
		(newCheckFlag == 1) ||
#endif 
		(
#ifdef LLM_CHECK_COMPLEXWORD
	   LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv) &&
#endif 
	   !LLM_IS_WHITESPACE(uniNode->data.unicode) && (runNode->data.uStart != runNode->data.uEnd)) )
	{
		
#ifdef ENABLE_BIDIR
		
		if((origFNode == runStart->data.uStart))
		{
			firstFlag = 1;
		}
#endif 

		deleteGids(origFNode, origLNode, runNode);

		
		uNode = (UniListNode *)LLMDELETENODEL(uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);

		
		if(uniNode == recNode->data.uStart)
		{
			recNode->data.uStart = uNode;
		}

			uNode = fNode;

			if(firstLastFlags & 0x01)
			{
				fNode = runNode->data.uStart;
			}

			if(firstLastFlags & 0x02)
			{
				lNode = runNode->data.uEnd;
			}

			gNode = NULL;

			
			if(fNode != runNode->data.uStart)
			{
				gNode = fNode->prev->data.gLink;
			}
			else
			{
				gNode = lNode->next->data.gLink;
				isFirst = 1;
			}

			
			if(isSingleChar == 0)
			{
				do
				{
					if(isFirst != 1)
					{
						LLM_ADD_AFTER_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
					}
					else
					{
						LLM_ADD_BEFORE_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
						isFirst = 0;
					}
					this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

					uNode->data.gLink = gNode;
					gNode->data.uLink = uNode;

					
					gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);

					gNode->data.gsubTags = NULL;
					gNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
					gNode->data.relData = LpBase;
#endif 

#ifdef ENABLE_BIDIR
					gNode->data.unidata = getUniDataValue(uNode->data.unicode);
#endif 

					uNode = uNode->next;

				} while(uNode != lNode->next);
			}

#ifdef ENABLE_BIDIR
			runNode->data.dgStart = runNode->data.gStart;
			runNode->data.dgEnd = runNode->data.gEnd;
#endif 

			
			if(firstLastFlags & 0x01)
			{
				gNode = runNode->data.gStart;
			}
			else
			{
				gNode = fNode->prev->data.gLink;
			}

			lEnd = lStart;
	}
	else
	{

		
		isSingleChar = 0;

		if((runStart == lineNode->data.runEnd) && (recNode->data.lStart == recNode->data.lEnd))
		{
			LLM_AssureInternalState((runStart == runNode), LLM_ERR_INTERNAL_DELETE_NODES);
			if((runNode->data.gStart != NULL) && (runNode->data.uStart == runNode->data.uEnd))
			{
				
				isSingleChar = 1;
			}
			
		}

		
		
#ifdef ENABLE_BIDIR
		
		if((runNode == runStart) && (runNode->prev != NULL) && ((RUN_DATA(runNode->prev).bLevel & 0x01) == 0x01))
		{
			gNode = (GidListNode *)LLMDELETENODEL(uniNode->data.gLink, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
			if(runNode->data.gStart != NULL)
			{
				gNode->data.dPrev = NULL;
				gNode->data.dNext = gNode->next;
				isLtoR = 2;
			}
		}
		else
#endif 
		{
			deleteGids(uniNode, uniNode, runNode);
		}

		
		uNode = (UniListNode *)LLMDELETENODEL(uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);

		
		if(uniNode == recNode->data.uStart)
		{
			recNode->data.uStart = uNode;
		}

		
		if(isSingleChar == 1)
		{
			runNode->data.uStart = runNode->data.uEnd = uNode;
			runNode->data.width = 0;
			lineNode->data.width =0;
#ifdef ENABLE_BIDIR
			this->modifyRunBLevel(runNode, 0);
			runNode->data.flag1 = 0;
#endif 

			
			uNode->data.index = 0;

			
			recNode->data.uStart = uNode;

			alignLineLayout(lineNode, recNode, 0);

			
			goto LABLE_DO_NOTHING_NOW;
		}

LABEL_DELETE_RUN:

		if(runNode->data.uStart == NULL)
		{
			
			if(this->runHead == this->runTail)
			{
				LLM_AssureInternalState((runNode == this->runHead), LLM_ERR_INTERNAL_DELETE_NODES);
				LLM_AssureInternalState((this->uHead == this->uTail), LLM_ERR_INTERNAL_DELETE_NODES);
				runNode->data.uStart = runNode->data.uEnd = uHead;
				LLM_AssureInternalState((this->rHead == this->rTail), LLM_ERR_INTERNAL_DELETE_NODES);
				LLM_AssureInternalState((this->lHead == this->lTail), LLM_ERR_INTERNAL_DELETE_NODES);
				this->rHead->data.uEnd = this->rHead->data.pBreak = this->uHead;

				
				this->rHead->data.uStart = this->uHead;

				
				this->uHead->data.index = 0;
				this->rHead->data.uniStart = 0;

				goto LABLE_DO_NOTHING_NOW;
			}

			uNode = NULL;

			
			LLM_AssureInternalState(((runNode->data.uEnd == NULL) && (runNode->data.gEnd == NULL) && (runNode->data.gStart == NULL)), LLM_ERR_INTERNAL_DELETE_NODES);

#ifdef ENABLE_RUNDATA_CACHE
			this->checkAndDeleteRunDataListNode(runNode->data.runDataPtr);
#endif 

			runNode = (RunListNode *)LLMDELETENODEL(runNode, &runHead, &runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

			runStart = lineNode->data.runStart;

#ifdef ENABLE_BIDIR
			if(runNode == runStart)
			{
				lineNode->data.dRunStart = runNode;
			}
#endif 

			
			if((runStart != lineNode->data.runEnd) && (runNode != runStart) && (runNode != NULL) &&  compareRuns(runNode->prev, runNode))
			{
				runNode = runNode->prev;
			}
			else if(runNode != NULL)
			{
				
				retUniNode = runNode->data.uStart;
			}

			*tRunNode = runNode;

			if(runStart == NULL)
			{
				runNode = NULL;

				
				LLM_AssureInternalState((lineNode->data.runEnd == NULL), LLM_ERR_INTERNAL_DELETE_NODES);

				lineNode = (LineListNode *)LLMDELETENODEL(lineNode, &lHead, &lTail, &recNode->data.lStart, &recNode->data.lEnd, this->lineListMemMan);
				this->numLineCount = (uint16)(this->numLineCount - 1);

				if(recNode->data.lStart == NULL)
				{
					if(recNode != this->rTail)
					{
						lineNode = recNode->next->data.lStart;
					}

					
					LLM_AssureInternalState((recNode->data.lEnd == NULL), LLM_ERR_INTERNAL_DELETE_NODES);

					
					recNode = (LineRecListNode *)LLMDELETENODEL(recNode, &rHead, &rTail, NULL, NULL, this->recListMemMan);

					*tRecNode = recNode;

					
					if(recNode != NULL)
					{
						if(recNode == this->rHead)
						{
							recNode->data.index = 0;
							recNode = recNode->next;
						}

						if(recNode != NULL)
						{
							do
							{
								recNode->data.index = (uint16)(recNode->prev->data.index + 1);
								recNode = recNode->next;
							}while (recNode != NULL );
						}
					}

					
					recNode = *tRecNode;
				}
				else
				{
					
					reIndexRecLines(recNode);
				}

				if(lineNode != NULL)
				{
					lStart = lineNode;
					goto LABEL_CALCULATE;
				}
				else
				{
					retUniNode = NULL;
					goto LABLE_DO_NOTHING_NOW;
				}
			}

			
			goto LABEL_RECREATE_LINE;

		}

		goto LABEL_RECREATE_LINE;

	}

	if(runNode == NULL)
	{
		
		if(lineNode != lTail)
		{
			runNode = lineNode->data.runEnd;
			LLM_AssureInternalState((runNode != runTail), LLM_ERR_INTERNAL_DELETE_NODES);

			lineNode->data.runEnd = lineNode->next->data.runEnd;
		}
	}


	if((this->rHead != NULL) && (this->rHead->data.lStart->data.runStart != NULL))
	{
		this->uHead = this->rHead->data.lStart->data.runStart->data.uStart;
		this->gHead = this->rHead->data.lStart->data.runStart->data.gStart;

		
		if(this->gHead == NULL)
		{
			
			this->gHead = this->rHead->data.uEnd->data.gLink;
			LLM_AssureInternalState((this->gHead != NULL), LLM_ERR_INTERNAL_DELETE_NODES);
			LLM_AssureInternalState((this->gHead->prev == NULL), LLM_ERR_INTERNAL_DELETE_NODES);
		}
	}

	
	if((isSingleChar == 0)
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
		&& (runNode->data.objType == 0)
#endif 
	   )
	{
		reShapeWord(fNode, lNode, runNode);
	}

LABEL_RECREATE_LINE:

#ifdef ENABLE_BIDIR
	
	if(firstFlag)
	{
		runStart->data.gStart->data.dPrev = NULL;
		
		if((lineNode->prev) && (lineNode->prev->data.runEnd->data.gStart))
		{
			lineNode->prev->data.runEnd->data.gEnd->data.dNext = NULL;
		}
	}
#endif 

	
	if((runNode == NULL) || (runNode->data.line->data.rec != recNode))
	{
		LLM_AssureInternalState((lineNode->data.rec == recNode), LLM_ERR_INTERNAL_DELETE_NODES);
		runNode = lineNode->data.runEnd;
		*tRunNode = runNode;
		retUniNode = runNode->data.uEnd;
	}

	reIndexUniNodes(recNode, runStart, recNode->data.lEnd->data.runEnd);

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

	lStart = recNode->data.lEnd;
	lEnd = createLayoutLines(runStart, recNode->data.lEnd->data.runEnd, lineNode, recNode, 1);

#ifdef ENABLE_BIDIR
	formatLineForBidi(recNode, lineNode, recNode->data.lEnd,0);
#endif 


	
	if((retUniNode == this->uTail) && (retUniNode != this->uHead))
	{
		*tRunNode = this->runTail;
		retUniNode = retUniNode->prev;
	}
	else
	{
		
		runNode = runStart;

		fNode = runNode->data.uStart;

		do
		{
			do
			{
				if(fNode == retUniNode)
				{
					*tRunNode = runNode;
					goto LABEL_CALCULATE;
				}

				fNode = fNode->next;

			}while(fNode != runNode->data.uEnd->next);

			runNode = runNode->next;

		}while(runNode != recNode->data.lEnd->data.runEnd->next);
	}


	
	
	if(((lEnd != this->lTail) && (lStart != lEnd)) ||
		((lStart != this->lTail) && (lStart->next != NULL) && (lStart->data.baseY + lStart->data.height - lStart->data.ascent) != (lStart->next->data.baseY - lStart->next->data.ascent) ))
	{
		lStart = lEnd->next;

LABEL_CALCULATE:

		lEnd = lTail->next; 
		reLocateLineNodes(lStart, lEnd);

	}

#ifdef ENABLE_AVOID_RECTS
	this->updateRecordForAvoidRects(recNode);
#endif 

	
	if((recNode->data.lStart == recNode->data.lEnd))
	{
		recNode->data.width = (uint16)(recNode->data.lStart->data.x + recNode->data.lStart->data.width - recNode->data.x);
	}

LABLE_DO_NOTHING_NOW:

	
	if(recNode == this->rHead)
	{
		LLM_AssureInternalState((recNode->data.uniStart == 0), LLM_ERR_INTERNAL_DELETE_NODES);
		recNode = recNode->next;
	}

	while(recNode != NULL)
	{
		recNode->data.uniStart = recNode->prev->data.uniStart + recNode->prev->data.pBreak->data.index + 1;
		
		recNode->data.lineStart = (uint16)(recNode->prev->data.lineStart + recNode->prev->data.lEnd->data.index + 1);
		recNode = recNode->next;
	}

	
	*tUniNode = retUniNode;

}

void
LLManager::addListNode (UniListNode * uniNode, uint16 unicode, RunListNode * runNode, LineRecListNode * recNode,
						UniListNode ** tUniNode, RunListNode ** tRunNode, LineRecListNode ** tRecNode, int flag)
{
	UniListNode * fNode; 
	UniListNode * lNode; 
	UniListNode * uNode;
	UniListNode * retUniNode;
	GidListNode * gNode;
	LineListNode * lineNode = runNode->data.line;
	LineListNode * lStart = lineNode;
	LineListNode * lEnd = recNode->data.lEnd;
	uint16 tempFontID;
	uint32 iniBaseY = lEnd->data.baseY - lEnd->data.ascent + lEnd->data.height;
	uint8 firstLastFlags = 0; 

#ifdef ENABLE_RUNTIME_METRICSCHECK
	GidListNode * newGid = NULL;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
	uint16 fontID = 0xffff;
#endif 

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	uint8 objType = 0;
	uint16 imageIndex = 0xFFFF;
#endif 

	RunData * runDataPtr;

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.spaceFlag)
	{
		this->unWrapSpace(lineNode);
	}

	
	if((LLM_IS_WHITESPACE(unicode) || LLM_IS_SEGSEP(unicode)) && !(LLM_IS_PARAGRAPH_SEPARATOR(unicode))
#ifdef ENABLE_TAB_PROCESSING
		&& (unicode != UNICODE_TAB)
#endif 
		)
	{
		
		
		if((lineNode != recNode->data.lStart) && (uniNode == runNode->data.uStart) &&
			(runNode == lineNode->data.runStart) && (flag))
		{
			flag = 0;
			lineNode = lineNode->prev;

			
			if(lineNode->data.spaceFlag)
			{
				this->unWrapSpace(lineNode);
			}

			runNode  = lineNode->data.runEnd;
			uniNode  = runNode->data.uEnd;

			
			
		}
	}
#endif 

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	
	if(runNode->data.objType == 2)
	{
		this->unWrapImage(NULL,runNode,1,&runNode);
	}
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	
	objType = runNode->data.objType;
	imageIndex = runNode->data.imageIndex;

	if(objType != 0)
	{
		runNode->data.objType = 0;
		runNode->data.imageIndex = 0xFFFF;
	}
#endif 

	*tRunNode = runNode;
	*tRecNode = recNode;

	fNode = uniNode;
	lNode = uniNode;

	LLM_AssureInternalState(((recNode != NULL) && (runNode != NULL) && (lStart != NULL)), LLM_ERR_INTERNAL_ADD_NODES);

	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode,lineNode);
#endif 

	
	if(this->curFontID != RUN_DATA(runNode).fontID)
	{
		selectFont(RUN_DATA(runNode).fontID);
	}


	if(runNode->data.gStart != NULL)
	{
		
		while(!LLM_IS_WHITESPACE(fNode->data.unicode) && (fNode != runNode->data.uStart))
		{
			fNode = fNode->prev;
		}

		if((fNode != uniNode) && ((fNode != runNode->data.uStart) || LLM_IS_WHITESPACE(fNode->data.unicode)))
		{
			fNode = fNode->next;
		}

		
		while(!LLM_IS_WHITESPACE(lNode->data.unicode) && (lNode != runNode->data.uEnd) )
		{
			lNode = lNode->next;
		}

		if((lNode != uniNode) && ((lNode != runNode->data.uEnd) || LLM_IS_WHITESPACE(lNode->data.unicode)))
		{
			lNode = lNode->prev;
		}

	}

#ifdef LLM_NEED_SCRIPT
	
	if((fNode->data.unicode != 0) && !LLM_IS_PARAGRAPH_SEPARATOR(fNode->data.unicode))
	{
		getMappingInfoU(fNode, runNode->data.line->data.runStart->data.uStart,
						runNode->data.uEnd, runNode->data.line->data.runStart->data.gStart,
						runNode->data.gEnd, &u1, &u2, &g1, &g2
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	}
	else
	{
		g1 = g2 = NULL;
	}
#endif 

#ifdef LLM_CHECK_COMPLEXWORD
	if((!LLM_IS_WORD_COMPLEX(runNode, &this->llmEnv) || (fNode == lNode)) && (g1 == g2))
#endif 
	{
		
        if((flag == 1) || (runNode->data.gStart == NULL))
		{
			uNode = (UniListNode *)LLMADDBEFORENODEL(uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

#ifdef ENABLE_BIDIR
			
			if((runNode == lineNode->data.runStart) && (runNode->prev != NULL) && ((RUN_DATA(runNode->prev).bLevel & 0x01) == 0x01))
			{
				gNode = (GidListNode *)LLMADDBEFORENODEL(uniNode->data.gLink, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
				gNode->data.dPrev = NULL;
				gNode->data.dNext = gNode->next;
				
				isLtoR = 2;
			}
			else
#endif 
			{
				LLM_ADD_BEFORE_GID_NODE(uniNode->data.gLink, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			}
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

			
			LLM_COPY_OBJECT(gNode->data, freshGidListNodeData);

#ifdef ENABLE_BIDIR
			if(gNode == runNode->data.gStart)
			{
				runNode->data.dgStart = gNode;
			}
#endif 

			
			if(uniNode == recNode->data.uStart)
			{
				recNode->data.uStart = uNode;
			}

			
			if(fNode->prev == uNode)
			{
				fNode = uNode;
			}

		}
		else if(flag == 0)
		{
			uNode = (UniListNode *)LLMADDAFTERNODEL(uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

			LLM_ADD_AFTER_GID_NODE(uniNode->data.gLink, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);
			
			LLM_COPY_OBJECT(gNode->data, freshGidListNodeData);

#ifdef ENABLE_BIDIR
			if(gNode == runNode->data.gEnd)
			{
				runNode->data.dgEnd = gNode;
			}
#endif 

			
			if(lNode->next == uNode)
			{
				lNode = uNode;
			}

		}
		else
		{
			uNode = uniNode;
			gNode = uniNode->data.gLink;
		}

		uNode->data.gLink = gNode;
		gNode->data.uLink = uNode;

		gNode->data.gsubTags = NULL;
		gNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
		gNode->data.relData = LpBase;
#endif 

		if(runNode->data.gStart == NULL)
		{
			fNode = lNode = uNode;
		}

		retUniNode = uNode;
		uNode->data.unicode = unicode;
		SET_SYLLABLE_START_END(uNode);
		gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);

#ifdef ENABLE_RUNTIME_METRICSCHECK
		
		newGid = gNode;
#endif 

#ifdef ENABLE_BIDIR
		gNode->data.unidata = getUniDataValue(unicode);
#endif 

		
		if(runNode->data.gStart == runNode->data.gEnd)
		{
			runNode->data.uStart = runNode->data.uEnd = uNode;
			
			fNode = lNode = uNode;
			

			recNode->data.uStart = uNode;
		}

	}
#ifdef LLM_NEED_SCRIPT
	else
	{
		uint8 isFirst = 0;
		uint8 isSingleChar = 0;
		

		if(runNode->data.gStart != NULL)
		{

			
			if((fNode == lNode) && (LLM_IS_WHITESPACE(lNode->data.unicode)))
			{
				if(lNode != runNode->data.uEnd)
				{
					lNode = lNode->next;

					
					while(!LLM_IS_WHITESPACE(lNode->data.unicode) && (lNode != runNode->data.uEnd) )
					{
						lNode = lNode->next;
					}

					if((lNode != uniNode) && ((lNode != runNode->data.uEnd) || LLM_IS_WHITESPACE(lNode->data.unicode)))
					{
						lNode = lNode->prev;
					}

					if(lNode == fNode)
					{
						
						goto LABEL_CREATE_LAYOUT;

					}
				}
			}

			uNode = fNode;

			if(uNode->data.gLink == runNode->data.gStart)
			{
				isFirst = 1;
			}

			
			deleteGids(fNode,lNode, runNode);

			if(fNode == runNode->data.uStart)
			{
				firstLastFlags |= 0x01;
			}

			if(lNode == runNode->data.uEnd)
			{
				firstLastFlags |= 0x02;
			}

LABEL_CREATE_LAYOUT:

			
			if(flag == 0)
			{
				uNode = (UniListNode *)LLMADDAFTERNODEL( uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
				this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

				
				if(lNode->next == uNode)
				{
					lNode = uNode;
				}
			}
			else if(flag == 1)
			{
				uNode = (UniListNode *)LLMADDBEFORENODEL( uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
				this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

				
				if(uniNode == recNode->data.uStart)
				{
					recNode->data.uStart = uNode;
				}

				
				if(fNode->prev == uNode)
				{
					fNode = uNode;
				}
			}
			else
			{
				uNode = uniNode;
			}

			
			retUniNode = uNode;

ME1:

			uNode->data.gLink = NULL;
			uNode->data.unicode = unicode;
			SET_SYLLABLE_START_END(uNode);

			uNode = fNode;

			if(firstLastFlags & 0x01)
			{
				fNode = runNode->data.uStart;
			}

			if(firstLastFlags & 0x02)
			{
				lNode = runNode->data.uEnd;
			}

			gNode = NULL;

			
			if(fNode != runNode->data.uStart)
			{
				gNode = fNode->prev->data.gLink;
			}
			else
			{
				gNode = lNode->next->data.gLink;
				isFirst = 1;
			}

		   
			if(isSingleChar == 0)
			{
				do
				{
					if(isFirst != 1)
					{
						LLM_ADD_AFTER_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
					}
					else
					{
						LLM_ADD_BEFORE_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
						isFirst = 0;
					}
					this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

					
					LLM_COPY_OBJECT(gNode->data, freshGidListNodeData);

					uNode->data.gLink = gNode;
					gNode->data.uLink = uNode;

					
					gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);

					gNode->data.gsubTags = NULL;
					gNode->data.rData = NULL;

#ifdef ENABLE_BIDIR
					gNode->data.unidata = getUniDataValue(uNode->data.unicode);
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
					gNode->data.relData = LpBase;
#endif 

					uNode = uNode->next;

				} while(uNode != lNode->next);
#ifdef ENABLE_BIDIR
				runNode->data.dgStart = runNode->data.gStart;
				runNode->data.dgEnd   = runNode->data.gEnd;

				
				if( (runNode == lineNode->data.runStart) && (lineNode != this->lHead ) && lineNode->prev->data.runStart->data.gStart != NULL )
				{
					lineNode->prev->data.dRunEnd->data.dgEnd->data.dNext = NULL;
				}
#endif 
			}

			
			if(firstLastFlags & 0x01)
			{
				gNode = runNode->data.gStart;
			}
			else
			{
				gNode = fNode->prev->data.gLink;
			}

			lEnd = lStart;
		}
		else
		{
            uint16 scriptLangTag;

			uNode = (UniListNode *)LLMADDBEFORENODEL(uniNode, &uHead, &uTail, &runNode->data.uStart, &runNode->data.uEnd, this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount + 1);

			runNode->data.uStart = runNode->data.uEnd = uNode;

#ifdef LLM_NEED_SCRIPT
			scriptLangTag = getComplexScriptType(unicode, LLM_SCR_NONE);

			runDataPtr = &(RUN_DATA(runNode));

			if(scriptLangTag != runDataPtr->script)
			{
				this->modifyRunScript(runNode, scriptLangTag);
				runDataPtr = &(RUN_DATA(runNode));

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
				if((scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
				{
					tempFontID = scriptToFontMap[runDataPtr->script];
				}
				else
				{
					tempFontID = this->defaultFontID;
				}
#else
				tempFontID = this->curFontID;
#endif 

				this->modifyRunFontID(runNode, tempFontID);

				if(this->curFontID != tempFontID)
				{
					this->selectFont(tempFontID);

					
					runNode->data.ascent = this->maxAscent;
					runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);
				}
			}
#endif 

			fNode = lNode = uNode;
			recNode->data.uStart = uNode;

			
			retUniNode = uNode;

			firstLastFlags = 0x03;

			goto ME1;

		}

	
	
	
	
	
	
	
    
    
    
    

	}
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	if((runNode->data.objType == 1))
	{
		if(retUniNode == runNode->data.uStart)
		{
			runNode = this->breakRun(retUniNode->next,runNode);
			runNode = runNode->prev;
		}
		else if(retUniNode == runNode->data.uEnd)
		{
			runNode = this->breakRun(retUniNode,runNode);
		}
		runNode->data.objType = 0;
		runNode->data.imageIndex = 0xFFFF;
		fNode = runNode->data.uStart;
		lNode = runNode->data.uEnd;
	}
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
	fontID = this->searchFontByRange(unicode);

	
#if 0
	if(fontID == 0xFFFF)
	{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
			if((scriptToFontMap[runNode->data.script] != 0xFFFF) && (runNode->data.fontID != scriptToFontMap[runNode->data.script]))
			{
				fontID = scriptToFontMap[runNode->data.script];
			}
			else
			{
				fontID = this->defaultFontID;
			}
#else
			fontID = this->curFontID;
#endif 
	}
#endif
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	if((objType == 1) && (flag != 0x2))
	{
		if(retUniNode != runNode->data.uEnd)
		{
			runNode = this->breakRun(retUniNode->next,runNode);
		}
		else
		{
			runNode = this->breakRun(retUniNode,runNode);
			runNode = runNode->prev;
		}
		runNode->data.objType = objType;
		runNode->data.imageIndex = imageIndex;
		runNode->data.gStart->data.width = runNode->data.width;
		
		runNode->data.gStart->data.aw    = LLM_GNODE_SET_AW_FROM_DEVICE(runNode->data.width);

		
		if(flag == 1)
		{
			runNode = runNode->prev;
			lNode = runNode->data.uEnd;
		}
		else if((runNode->next != NULL) && (runNode != lineNode->data.runEnd))
		{
			runNode = runNode->next;
			fNode = runNode->data.uStart;
		}
	}
#endif 

	

	runDataPtr = &(RUN_DATA(runNode));

	uint16 tempScript = getComplexScriptType(unicode, runDataPtr->script);

	
	if( (tempScript != runDataPtr->script) && (runDataPtr->script == 0) &&
		(runNode->data.gStart->next == runNode->data.gEnd) &&
		(IsSpace(runNode->data.gStart) || IsSpace(runNode->data.gStart))
		)
	{
		this->modifyRunScript(runNode, tempScript);
	}

	runDataPtr = &(RUN_DATA(runNode));

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
#ifdef ENABLE_LLM_UNICODE_RANGE
	if(fontID != 0xFFFF)
	{
		tempFontID = fontID;
	}
	else
#endif 
	{
		if((scriptToFontMap[tempScript] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[tempScript]))
		{
			tempFontID = scriptToFontMap[tempScript];
		}
		else
		{
			
			
			
			
			if((tempScript == runDataPtr->script) || (LLM_IS_WHITESPACE(unicode)))
			{
				tempFontID = runDataPtr->fontID;
			}
			else
			{
				tempFontID = this->defaultFontID;
			}
		}
	}
#else
	tempFontID = this->curFontID;
#endif 

	
	if(((tempScript != runDataPtr->script)
#ifdef ENABLE_LLM_UNICODE_RANGE
		|| ((fontID != runDataPtr->fontID) && (fontID != 0xffff))
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
		|| ((fontID == 0xFFFF) && (scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
		|| ((fontID == 0xFFFF) && (scriptToFontMap[runDataPtr->script] == 0xFFFF)&& (runDataPtr->fontID != tempFontID))
#endif 
#endif 
		) && (runNode->data.uStart != runNode->data.uEnd))
	{
		if((retUniNode != runNode->data.uStart) && (retUniNode != runNode->data.uEnd))
		{
			runNode = breakRun(retUniNode, runNode);
			runNode = breakRun(retUniNode->next, runNode);
			runNode = runNode->prev;

			this->modifyRunScript(runNode, tempScript);

			if(fNode != retUniNode)
			{
#if 0
				fNode = uniNode;
				while(!LLM_IS_WHITESPACE(fNode->data.unicode) && (fNode != runNode->prev->data.uStart))
				{
					fNode = fNode->prev;
				}

				if((fNode != uniNode) && ((fNode != runNode->prev->data.uStart) || LLM_IS_WHITESPACE(fNode->data.unicode)))
				{
					fNode = fNode->next;
				}
				this->reShapeWord(fNode,retUniNode->prev,runNode->prev);
#else
				
				this->reShapeWord(fNode,runNode->prev->data.uEnd,runNode->prev);
#endif

				if((uniNode->next != NULL) && (uniNode->next == runNode->data.uStart)
#ifdef ENABLE_BIDIR
					&& (isLtoR)
#endif 
					)
				{
					fNode = uniNode->next;
				}
			}

		}
		else
		{
			if(retUniNode == runNode->data.uStart)
			{
				runNode = breakRun(retUniNode->next, runNode);
				
				fNode = runNode->data.uStart;
				runNode = runNode->prev;
#ifdef ENABLE_BIDIR
				
				if((firstLastFlags == 0x03) && ((RUN_DATA(runNode->next).bLevel & 0x01) == 0x01))
				{
					this->reShapeWord(runNode->next->data.uStart,runNode->next->data.uEnd,runNode->next);
				}
#endif 
			}
			else
			{
				runNode = breakRun(retUniNode, runNode);
				
				if((flag != 2) || (lNode != fNode))
				{
					lNode = retUniNode->prev;
				}
#ifdef ENABLE_BIDIR
				
				if((firstLastFlags == 0x03) && ((RUN_DATA(runNode->prev).bLevel & 0x01) == 0x01))
				{
					this->reShapeWord(runNode->prev->data.uStart,runNode->prev->data.uEnd,runNode->prev);
				}
#endif 
			}

			this->modifyRunScript(runNode, tempScript);

		}

#ifdef ENABLE_BIDIR
		
		
		if(!LLMisScriptRtoL((LLMScriptName)tempScript INCLUDE_ARG_GRACEFULLY(&this->llmEnv)))
		{
			this->modifyRunBLevel(runNode, 0);
			runNode->data.flag1 = 0x00;
		}
#endif 

		
		
		if((retUniNode == runNode->data.uEnd) && (lNode != fNode) && (retUniNode != lNode)
			&& (runNode != lineNode->data.runEnd)
			)
		{
			if((!LLM_IS_WHITESPACE(fNode->data.unicode)) ||(fNode == retUniNode))
			{
				fNode = retUniNode->next;
			}
			else if(LLM_IS_WHITESPACE(fNode->data.unicode) && (lNode == retUniNode))
			{
				fNode = lNode;
			}
		}

		runDataPtr = &(RUN_DATA(runNode));

#ifdef ENABLE_LLM_UNICODE_RANGE
		if(fontID != 0xffff)
		{
			tempFontID = fontID;
		}
		else
		{
#endif 

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
			if((scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
			{
				tempFontID = scriptToFontMap[runDataPtr->script];
			}
			else
			{
				tempFontID = this->defaultFontID;
			}
#else
			tempFontID = this->curFontID;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
		}
#endif 

		if(tempFontID != runDataPtr->fontID)
		{
			this->modifyRunFontID(runNode, tempFontID);

			if(this->curFontID != tempFontID)
			{
				this->selectFont(tempFontID);

				
				runNode->data.ascent = this->maxAscent;
				runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);
			}

			retUniNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, retUniNode->data.unicode);
		}


		
		locateRunNodes(runNode);

		
		if((runNode->prev != NULL) && (lNode == runNode->prev->data.uEnd))
		{
			runNode = runNode->prev;
		}
		else if((runNode->next != NULL) && (fNode == runNode->next->data.uStart))
		{
			runNode = runNode->next;

			
			if( ((LLM_IS_WHITESPACE(fNode->data.unicode)) || (flag == 0x02)) && (lNode == runNode->prev->data.uEnd) )
			{
				lNode = fNode;
			}
		}

		this->selectFont(RUN_DATA(runNode).fontID);

	}

	
	else if(((tempScript != runDataPtr->script)
#ifdef ENABLE_LLM_UNICODE_RANGE
		|| ((fontID != runDataPtr->fontID) && (fontID != 0xffff))
#endif 
		) && (runNode->data.uStart == runNode->data.uEnd))
	{
		
		this->modifyRunScript(runNode, tempScript);

		runDataPtr = &(RUN_DATA(runNode));

#ifdef ENABLE_LLM_UNICODE_RANGE
		if(fontID != 0xFFFF)
		{
			tempFontID = fontID;
		}
		else
		{
#endif 

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
			if((scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
			{
				tempFontID = scriptToFontMap[runDataPtr->script];
			}
			else
			{
				tempFontID = this->defaultFontID;
			}
#else
			tempFontID = this->curFontID;
#endif 

#ifdef ENABLE_LLM_UNICODE_RANGE
		}
#endif 

		if(tempFontID != runDataPtr->fontID)
		{
			this->modifyRunFontID(runNode, tempFontID);

			if(this->curFontID != tempFontID)
			{
				this->selectFont(tempFontID);

				
				runNode->data.ascent = this->maxAscent;
				runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);
			}

			retUniNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, retUniNode->data.unicode);
		}
	}

	

	if((this->rHead != NULL) && (this->rHead->data.lStart->data.runStart != NULL))
	{
		this->uHead = this->rHead->data.lStart->data.runStart->data.uStart;
		this->gHead = this->rHead->data.lStart->data.runStart->data.gStart;

		
		if(this->gHead == NULL)
		{
			
			this->gHead = this->rHead->data.uEnd->data.gLink;
			LLM_AssureInternalState((this->gHead != NULL), LLM_ERR_INTERNAL_ADD_NODES);
			LLM_AssureInternalState((this->gHead->prev == NULL), LLM_ERR_INTERNAL_ADD_NODES);
		}
	}


	
	
	if((LLM_IS_WHITESPACE(uniNode->data.unicode)) && (!LLM_IS_PARAGRAPH_SEPARATOR(retUniNode->data.unicode)) && (!LLM_IS_WHITESPACE(retUniNode->data.unicode)))
	{
		if((flag == 1) && (fNode != runNode->data.uStart))
		{
			fNode = fNode->prev;
		}
		else if((flag == 0) && (lNode != runNode->data.uEnd))
		{
			
			lNode = lNode->next;
		}
	}

#ifdef ENABLE_CUSTOMRUN
	if(runNode->data.objType == 0)
#endif 
	{
		reShapeWord(fNode, lNode, runNode);
	}

#ifdef ENABLE_FLOATING_OBJECT
	
	if((objType != 0) && (flag == 0x02))
	{
		objType = 0;
		imageIndex = 0xFFFF;
		this->selectFont(RUN_DATA(runNode).fontID);
		runNode->data.ascent = this->maxAscent;
		runNode->data.height = (uint16)(this->maxAscent + this->maxDescent);
	}
#endif 

#ifdef ENABLE_RUNTIME_METRICSCHECK
	
	if(LLM_IS_PARAGRAPH_SEPARATOR(unicode) && (newGid != NULL) && (newGid->data.ascent > runNode->data.ascent))
	{
		newGid->data.ascent = runNode->data.ascent;
	}

	
	if(LLM_IS_PARAGRAPH_SEPARATOR(unicode) && (newGid != NULL) )
	{
		newGid->data.aw = 0;
	}
#endif 

	reIndexUniNodes(recNode, lineNode->data.runStart, recNode->data.lEnd->data.runEnd);
	

#ifdef ENABLE_BIDIR
	if(isLtoR == 2)
	{
		lineNode = recNode->data.lStart;
	}

	if((isLtoR) && (!LLM_IS_PARAGRAPH_SEPARATOR(retUniNode->data.unicode)))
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

	lStart = recNode->data.lEnd;
	lEnd = createLayoutLines(lineNode->data.runStart, recNode->data.lEnd->data.runEnd, lineNode, recNode, 1);

#ifdef ENABLE_BIDIR
	formatLineForBidi(recNode, lineNode, recNode->data.lEnd,0);
#endif 

	
	runNode = lineNode->data.runStart;

	fNode = runNode->data.uStart;

	
	
	
	if((flag != 0) && ((retUniNode != this->runTail->data.uEnd) && (retUniNode != recNode->data.uEnd->prev))
#ifdef ENABLE_SPACE_WRAP
		&& (!LLM_IS_WHITESPACE(retUniNode->data.unicode) || (retUniNode != lineNode->data.runEnd->data.uEnd))
#endif 
		)
	{
		retUniNode = retUniNode->next;
	}

	do
	{
		do
		{
			if(fNode == retUniNode)
			{
				*tRunNode = runNode;
				goto LABEL_CALCULATE;
			}

			fNode = fNode->next;

		}while(fNode != runNode->data.uEnd->next);

		runNode = runNode->next;

	}while(runNode != recNode->data.lEnd->data.runEnd->next);

LABEL_CALCULATE:

	
	reIndexUniNodes(recNode, recNode->data.lStart->data.runStart, recNode->data.lEnd->data.runEnd);

	
	if((lEnd != this->lTail) &&
	   ((lStart != lEnd) || (iniBaseY != (recNode->data.lEnd->data.baseY - recNode->data.lEnd->data.ascent + recNode->data.lEnd->data.height))))
	{

		lStart = lEnd->next;
		lEnd = lTail->next; 

		reLocateLineNodes(lStart, lEnd);
	}

#ifdef ENABLE_AVOID_RECTS
	this->updateRecordForAvoidRects(recNode);
#endif 

	
	if(recNode == this->rHead)
	{
		LLM_AssureInternalState((recNode->data.uniStart == 0), LLM_ERR_INTERNAL_ADD_NODES);
		recNode = recNode->next;
	}

	while(recNode != NULL)
	{
		recNode->data.uniStart = recNode->prev->data.uniStart + recNode->prev->data.pBreak->data.index + 1;
		
		recNode->data.lineStart = (uint16)(recNode->prev->data.lineStart + recNode->prev->data.lEnd->data.index + 1);
		recNode = recNode->next;
	}

	*tUniNode = retUniNode;

}

void
LLManager :: mergeRecords (UniListNode * uniNode,
						   LineRecListNode *  recNode1,
					       LineRecListNode *  recNode2,
						   UniListNode     ** tUniNode,
					       RunListNode     ** tRunNode,
					       LineRecListNode ** tRecNode,
					       int mergeFlag )
{

	RunListNode * runNode1;
	RunListNode * runNode2;
	UniListNode * uNode;
	GidListNode * gNode;
	LineListNode * lineNode;
	LineListNode * lStart;
	LineListNode * lEnd;
	int reorder = 1;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

	*tUniNode = uniNode;

	LLM_AssureInternalState(((recNode1 != NULL) || (recNode1->next == recNode2) || (recNode1->prev == recNode2)), LLM_ERR_INTERNAL_MERGE_REC);

	if((recNode2 != NULL) && (recNode1->prev == recNode2))
	{
		recNode1 = recNode2;
		recNode2 = recNode1->next;
	}

	if(recNode2 == NULL)
	{
		*tRecNode = recNode1;
		*tUniNode = uniNode ;
		return;
	}

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	
	if((recNode2->data.alignment == LLMJustified) && (recNode1->data.alignment != LLMJustified))
	{
		reorder = 2;
	}
#endif 

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode1,recNode1->data.lEnd);

	if(((recNode2->data.lStart->data.isLtoR) && (recNode2->data.embedLevel == 0)) || (recNode2->data.embedLevel))
	{
		unreverseLineForBidi(recNode2, recNode2->data.lStart, recNode2->data.lEnd);
	}
#endif 

	
	runNode1 = recNode1->data.lEnd->data.runEnd;
	runNode2 = recNode2->data.lStart->data.runStart;

	
	if(LLM_GET_HAS_EXTENDER(runNode1))
	{
		removeExtender(runNode1);
	}

	if(LLM_GET_HAS_EXTENDER(runNode2))
	{
		removeExtender(runNode2);
	}

	
	if((mergeFlag == 0) || (mergeFlag == 2))
	{
		uNode = recNode1->data.uEnd;
		gNode = uNode->data.gLink;
		LLM_AssureInternalState((gNode->data.rData == NULL), LLM_ERR_INTERNAL_MERGE_REC);

		
		LLM_DELETE_GID_NODE(gNode, gNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
		this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

		if((uNode == uniNode) || ((recNode1->data.pBreak != recNode1->data.uEnd) && (uniNode == recNode1->data.pBreak)))
		{
			*tUniNode = recNode1->data.pBreak->next;
			
			uniNode = (*tUniNode);
		}

	
	uNode = (UniListNode *)LLMDELETENODEL(uNode, &uHead, &uTail, NULL, NULL, this->uniListMemMan);
	this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);

	
	if(recNode1->data.pBreak != recNode1->data.uEnd)
	{
		LLM_AssureInternalState((uNode == recNode1->data.pBreak), LLM_ERR_INTERNAL_MERGE_REC);

		uNode = recNode1->data.pBreak;
		gNode = uNode->data.gLink;
		LLM_AssureInternalState((gNode->data.rData == NULL), LLM_ERR_INTERNAL_MERGE_REC);

		
		LLM_DELETE_GID_NODE(gNode, gNode, &gHead, &gTail, NULL, NULL, this->gidListMemMan);
		this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

		if(recNode1->data.uEnd == uniNode)
		{
			*tUniNode = uNode->next;
		}

		
		uNode = (UniListNode *)LLMDELETENODEL(uNode, &uHead, &uTail, NULL, NULL, this->uniListMemMan);
		this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);

	}

	LLM_AssureInternalState((uNode == runNode2->data.uStart), LLM_ERR_INTERNAL_MERGE_REC);
	}

	recNode1->data.lEnd->data.runEnd = recNode2->data.lStart->data.runEnd;

#ifdef ENABLE_BIDIR
	recNode1->data.lEnd->data.dRunEnd = recNode1->data.lEnd->data.runEnd;
#endif 

	lineNode = recNode2->data.lStart;
	LLMDELETENODEL(lineNode, &lHead, &lTail, &recNode2->data.lStart, &recNode2->data.lEnd, this->lineListMemMan);
	this->numLineCount = (uint16)(this->numLineCount - 1);

	lineNode = recNode1->data.lEnd;

	if(recNode2->data.lEnd != NULL)
	{
		recNode1->data.lEnd = recNode2->data.lEnd;
	}

	
	if(recNode1->data.uStart == recNode1->data.uEnd)
	{
		recNode1->data.uStart = recNode2->data.uStart;
	}

	recNode1->data.pBreak = recNode2->data.pBreak;
	recNode1->data.uEnd = recNode2->data.uEnd;

	recNode2 = (LineRecListNode *)LLMDELETENODEL(recNode2, &rHead, &rTail, NULL, NULL, this->recListMemMan);

	
	if(recNode2 != NULL)
	{
		if(recNode2 == this->rHead)
		{
			recNode2->data.index = 0;
			recNode2 = recNode2->next;
		}

		if(recNode2 != NULL)
		{
			do
			{
				recNode2->data.index = (uint16)(recNode2->prev->data.index + 1);
				recNode2 = recNode2->next;
			}while (recNode2 != NULL );
		}
	}

	
	
	
	
	if( (mergeFlag != 2) && (compareRuns(runNode1, runNode2) || (runNode1->data.gStart == NULL) || (runNode2->data.gStart == NULL)))
	{
		if(runNode1->data.gStart != NULL && runNode2->data.gStart != NULL)
		{
			runNode1->data.gEnd = runNode2->data.gEnd;
#ifdef ENABLE_BIDIR
			runNode1->data.dgEnd = runNode1->data.gEnd;
#endif 
			runNode1->data.uEnd = runNode2->data.uEnd;
		}
		else if(runNode1->data.gStart == NULL)
		{
			
			copyRun(runNode1, runNode2);

			runNode1->data.gStart = runNode2->data.gStart;
			runNode1->data.uStart = runNode2->data.uStart;

			runNode1->data.gEnd = runNode2->data.gEnd;
			runNode1->data.uEnd = runNode2->data.uEnd;

#ifdef ENABLE_BIDIR
			runNode1->data.dgStart = runNode2->data.dgStart;
			runNode1->data.dgEnd   = runNode2->data.dgEnd;

			runNode1->data.dNext = runNode2->next;
			if(runNode2->next != NULL)
			{
				runNode2->next->data.dPrev = runNode1;
			}
#endif 

		}

#ifdef ENABLE_RUNDATA_CACHE
		this->checkAndDeleteRunDataListNode(runNode2->data.runDataPtr);
#endif 

		LLMDELETENODEL(runNode2, &runHead, &runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

		
#ifdef ENABLE_BIDIR
		lineNode->data.dRunStart = lineNode->data.runStart;
		lineNode->data.dRunEnd = lineNode->data.runEnd;
#endif 

	}

	lStart = recNode1->data.lEnd;
	lEnd = lStart;

	
	if(mergeFlag == 0)
	{
		
		if(runNode1->data.gStart != NULL)
		{
			
			reIndexUniNodes(recNode1, lineNode->data.runStart, recNode1->data.lEnd->data.runEnd);

#ifdef ENABLE_BIDIR
			if(isLtoR == 2)
			{
				lineNode = recNode1->data.lStart;
			}

			if(isLtoR)
			{
				REFORMAT_PARA_BIDI(recNode1,lineNode);
			}
#endif 

#ifdef ENABLE_SPACE_WRAP
			
			if(lineNode->data.spaceFlag)
			{
				this->unWrapSpace(lineNode);
			}
#endif 

			lEnd = createLayoutLines(lineNode->data.runStart, recNode1->data.lEnd->data.runEnd, lineNode, recNode1, reorder);

#ifdef ENABLE_BIDIR
			formatLineForBidi(recNode1, lineNode, recNode1->data.lEnd,0);
#endif 
		}
		else
		{
			lEnd = lStart;
		}
	}

	uNode = runNode1->data.uStart;
	runNode2 = runNode1;

	do
	{
		do
		{
			if(uNode == uniNode)
			{
				*tRunNode = runNode2;
				goto LABEL_CALCULATE;
			}

			uNode = uNode->next;

		}while(uNode != runNode2->data.uEnd->next);

		runNode2 = runNode2->next;

	}while(runNode2 != recNode1->data.lEnd->data.runEnd->next);

LABEL_CALCULATE:

	if(lEnd != this->lTail)
	{
		lStart = lEnd->next;
		lEnd = lTail->next; 
		reLocateLineNodes(lStart, lEnd);

	}

#ifdef ENABLE_AVOID_RECTS
	this->updateRecordForAvoidRects(recNode1);
#endif 

	recNode2 = recNode1;

	
	if(recNode2 == this->rHead)
	{
		LLM_AssureInternalState((recNode2->data.uniStart == 0), LLM_ERR_INTERNAL_MERGE_REC);
		recNode2 = recNode2->next;
	}

	while(recNode2 != NULL)
	{
		recNode2->data.uniStart = recNode2->prev->data.uniStart + recNode2->prev->data.pBreak->data.index + 1;
		recNode2 = recNode2->next;
	}

	*tRecNode = recNode1;

}


UniListNode *
LLManager::deleteGidNode (UniListNode * uNode, UniListNode * uStart, UniListNode * uEnd,
						  GidListNode ** gStart, GidListNode ** gEnd)
{
	GidListNode * gNode = NULL;
	GidListNodeType nodeType;
	LLMListNode * resNode = NULL;

	nodeType = getGidNodeType(uNode->data.gLink, *gStart, *gEnd, uStart, uEnd, &resNode INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

	switch(nodeType)
	{
		case GidCharOne2One:
		{
			gNode = uNode->data.gLink;

			if(gNode->data.rData != NULL)
			{
				deleteMemListNode(this->reposMemMan, (uint8*)gNode->data.rData);
			}

				
				LLM_DELETE_GID_NODE(gNode, gNode, &gHead, &gTail, gStart, gEnd, this->gidListMemMan);
				this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

				uNode->data.gLink = NULL;
				uNode = uNode->next;

		}

			break;

		case GidCharOne2Many:
		{
			gNode = uNode->data.gLink;

			if(gNode->data.rData != NULL)
			{
				deleteMemListNode(this->reposMemMan, (uint8*)gNode->data.rData);
			}

				
				 LLM_DELETE_GID_NODE(uNode->data.gLink, uNode->data.gLink, &gHead, &gTail, gStart, gEnd, this->gidListMemMan);
				 this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

				
				for(; uNode != (UniListNode *)resNode->next; uNode = uNode->next)
				{
					uNode->data.gLink = NULL;
				}

		}

			break;

		case GidCharMany2One:
		{
			
			for(gNode = uNode->data.gLink; gNode != (GidListNode *)resNode->next; gNode = gNode->next)
			{
				if(gNode->data.rData != NULL)
				{
					deleteMemListNode(this->reposMemMan, (uint8*)gNode->data.rData);
				}

				LLM_DELETE_GID_NODE(gNode, gNode, &gHead, &gTail, gStart, gEnd, this->gidListMemMan);
				this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
			}

				uNode->data.gLink = NULL;
				uNode = uNode->next;

		}

			break;

		case GidCharMany2Many:
		{
			
		}

		break;

	}

	return uNode;

}

void
LLManager::deleteGids (UniListNode * uStart, UniListNode * uEnd, RunListNode * runNode)
{
	GidListNode * g1;
	GidListNode * g2;
	GidListNode * tmpG;
	UniListNode * u1;
	UniListNode * u2;

	
	getMappingInfoU(uStart, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &tmpG
					INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	

	
	getMappingInfoU(uEnd, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &tmpG, &g2
					INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	

	tmpG = g1;
	g1 = g2;
	g2 = g2->next;

	do
	{
		if(tmpG->data.rData != NULL)
		{
			deleteMemListNode(this->reposMemMan, (uint8*)tmpG->data.rData);
		}

		LLM_DELETE_GID_NODE(tmpG, tmpG, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
		this->numGlyphCount = (uint16)(this->numGlyphCount - 1);

	}while (tmpG != g2);

#ifdef ENABLE_BIDIR
	runNode->data.dgStart = runNode->data.gStart;
	runNode->data.dgEnd = runNode->data.gEnd;
#endif 

}

void
LLManager::setRunProperties (UniListNode     *  uniNode,
		                     RunListNode     *  runNode,
						     LineRecListNode *  recNode,
						     LLM_FONTSIZE_TYPE  size,
						     int                fontID,
						     LLMFontStyle       styleVector,
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
							 InterCharSpaceType	charSpace,
#endif 
							 int16				deltaY,
#endif 
						     RunListNode     ** tRunNode)
{
	UniListNode * fNode; 
	UniListNode * lNode; 
	UniListNode * uNode;
	UniListNode * retUniNode = uniNode;
	GidListNode * gNode;
	LineListNode * lineNode = runNode->data.line;
	LineListNode * lStart = lineNode;
	LineListNode * lEnd = recNode->data.lEnd;
	
	uint32 lastY = lEnd->data.baseY - lEnd->data.ascent + lEnd->data.height;
	uint8 updateLineFlag = 0;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

	lEnd = NULL;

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

	RunData * runDataPtr = &(RUN_DATA(runNode));

	if(runDataPtr->fontID != fontID
#ifdef ENABLE_LLM_EXTENSION
		|| (this->curFontID != runDataPtr->fontID)
#endif 
		)
	{
		selectFont(fontID);
		updateLineFlag = 0x01;
	}

	if(runDataPtr->size != size)
	{
		this->modifyRunSize(runNode, size);
		LLM_SET_SIZE_FROM_RUN(size);
		
		updateLineFlag = 0x02;

#ifdef ENABLE_OTF
		
		if(fontID == runDataPtr->fontID)
		{
			this->selectFont(fontID);
		}
#endif 
	}

	if(runDataPtr->style != styleVector)
	{
		updateLineFlag = (uint8)(updateLineFlag | 0x04);
		RESET_FILTER();
		this->modifyRunStyle(runNode, (uint16)styleVector);

		this->setStyleVector((LLMFontStyle)styleVector);

#ifdef ENABLE_LLM_EXTENSION
		this->fontStyle &= ~LLMMaxFontStyles;

		this->modifyRunStyle(runNode, (uint16)this->fontStyle);
		this->modifyRunOriStyle(runNode, (uint16)styleVector);

		if(fontID != this->curFontID)
		{
			fontID = this->curFontID;
		} 

#endif 
	}

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	if(runDataPtr->interCharSpace != charSpace)
	{
		this->modifyRunInterChar(runNode, charSpace);

		
		this->interCharSpace = charSpace;
		updateLineFlag = (uint8)(updateLineFlag | 0x04);
	}
#endif 

	if(runDataPtr->deltaY != deltaY)
	{
		this->modifyRunDeltaY(runNode, deltaY);
		updateLineFlag = (uint8)(updateLineFlag | 0x04);
	}
#endif 

	
	
	if(updateLineFlag & 0x03)
	{
		if((lineNode->data.ascent == runNode->data.ascent) ||
		   (((int)lineNode->data.height - (int)lineNode->data.ascent) == this->maxDescent))
		{
			RunListNode * rNode;
			lineNode->data.ascent = 0;
			lineNode->data.height = 0;

			runNode->data.ascent = this->maxAscent;
			runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);

			rNode = lineNode->data.runStart;

			do
			{
				UPDATE_LLM_LINE(lineNode, rNode);
				rNode = rNode->next;
			}while (rNode != lineNode->data.runEnd->next);
		}
		else
		{
			runNode->data.ascent = this->maxAscent;
			runNode->data.height = (uint16)(this->maxDescent + this->maxAscent);
		}

		
		
		
	}

	
	if((runDataPtr->fontID != fontID)
		
#ifdef ENABLE_OTF
		|| ((this->fontInst.isOTF OR_IS_PANO_OTF_PRESENT) && ((updateLineFlag & 0x02)==0x02))
#endif 
		)
	{

#ifdef ENABLE_COMPLEX_SHAPING
		uint8 shapingApplied;
#endif 
		uint8 isFirst = 0;

		this->modifyRunFontID(runNode, (uint16)fontID);

		runDataPtr = &(RUN_DATA(runNode));

		if(runNode->data.gStart != NULL)
		{
			fNode = runNode->data.uStart;
			lNode = runNode->data.uEnd;

			if(runNode->data.gStart != gHead)
			{
				gNode = runNode->data.gStart->prev;
			}
			else
			{
				gNode = runNode->data.gEnd->next;
				isFirst = 1;
			}

			uNode = fNode;

			
			deleteGids(fNode, lNode, runNode);

			
			do
			{
				if(isFirst != 1)
				{
					LLM_ADD_AFTER_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
				}
				else
				{
					LLM_ADD_BEFORE_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
					isFirst = 0;
				}
				this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

				uNode->data.gLink = gNode;
				gNode->data.uLink = uNode;

				
				
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
				if(((uNode->data.unicode >= UNICODE_ZWNJ) && (uNode->data.unicode <= UNICODE_RLM)) 
					|| ((uNode->data.unicode >= UNICODE_LRE) && (uNode->data.unicode <= UNICODE_NNBSP))) 
				{
						gNode->data.gid = UNICODE_FORMATTING_CHAR;
				}
				else
				{
#endif 
					gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
				}
#endif 
				gNode->data.gsubTags = NULL;
				gNode->data.rData = NULL;

#ifdef ENABLE_BIDIR
				gNode->data.unidata = getUniDataValue(uNode->data.unicode);
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
				gNode->data.relData = LpBase;
#endif 

				uNode = uNode->next;

			} while(uNode != lNode->next);

#ifdef ENABLE_BIDIR
			
			runNode->data.dgStart = runNode->data.gStart;
			runNode->data.dgEnd = runNode->data.gEnd;

			
			if((lineNode != this->lHead) && (runNode == lineNode->data.runStart) && (runNode->prev->data.gStart != NULL))
			{
				lineNode->prev->data.dRunEnd->data.gEnd->data.dNext = NULL;
				lineNode->data.dRunStart->data.dgStart->data.dPrev = NULL;
			}
#endif 

			createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd,
							  &runNode->data.gStart, &runNode->data.gEnd);
			this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;

#ifdef ENABLE_SHAPING
			
			shapingApplied = applyShaping(&runNode->data);
#endif 

#ifdef ENABLE_NATIVE_OTF
			applyPanoOTF(runNode);
#endif 

#ifdef ENABLE_OTF
			if(fontInst.isOTF == 1)
			{
#ifdef ENABLE_COMPLEX_SHAPING
				applyOTF(runDataPtr->script, runDataPtr->lang, shapingApplied
#ifdef ENABLE_RUN_LEVEL_OTF
				, runNode
#endif 
				);
#else
				applyOTF();
#endif 
			}
#endif 
			this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

		}
	}

	if(runNode->data.gStart != NULL)
	{
		
		locateRunNodes(runNode);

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

		lStart = recNode->data.lEnd;

#ifdef ENABLE_PREV_LINE_LAYOUT
		
		if((updateLineFlag) && (lineNode->prev) && (lineNode != recNode->data.lStart))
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

		lEnd = createLayoutLines(lineNode->data.runStart, recNode->data.lEnd->data.runEnd, lineNode, recNode, 1);

#ifdef ENABLE_BIDIR
		formatLineForBidi(recNode, lineNode, recNode->data.lEnd,0);
#endif 

		
		runNode = lineNode->data.runStart;
		fNode = runNode->data.uStart;

		
		do
		{
			do
			{
				if(fNode == retUniNode)
				{
					*tRunNode = runNode;
					goto LABEL_CALCULATE;
				}

				fNode = fNode->next;

			}while(fNode != runNode->data.uEnd->next);

			runNode = runNode->next;

		}while(runNode != recNode->data.lEnd->data.runEnd->next);
	}

LABEL_CALCULATE:

#ifdef ENABLE_AVOID_RECTS
	this->updateRecordForAvoidRects(recNode);
#endif 

		
		if((lEnd != this->lTail) && ((lStart != lEnd) || (lastY != (recNode->data.lEnd->data.baseY - recNode->data.lEnd->data.ascent + recNode->data.lEnd->data.height))))
		{
			
			if(lEnd != NULL)
			{
				lStart = lEnd->next;
			}
			else
			{
				lStart = lineNode;
			}

			lEnd = lTail->next; 

			reLocateLineNodes(lStart, lEnd);
		}

}


#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES

void LLManager::setRecordProps(const LLMRecordProperties * recordProps,
								 UniListNode * uniNode,
								 RunListNode * runNode,
								 LineRecListNode * recNode,
								 RunListNode ** tRunNode)
{
#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

	LLM_AssureInternalState((recNode != NULL), LLM_ERR_INTERNAL_SET_REC_PROPS);

	
#ifdef ENABLE_BIDIR
	if((recNode->data.embedLevel) && ((recNode->data.leftIndent != recordProps->leftIndent) ||
	   (recNode->data.rightIndent != recordProps->rightIndent) ||
	   (recNode->data.firstLineIndent != recordProps->firstLineIndent))
	  )
	{
		isLtoR = 1;
		this->unreverseLineForBidi(recNode,recNode->data.lStart,recNode->data.lEnd);
	}
#endif 

	
	recNode->data.leftIndent = recordProps->leftIndent;
	recNode->data.rightIndent = recordProps->rightIndent;
	recNode->data.firstLineIndent = recordProps->firstLineIndent;

	
	recNode->data.alignment = (uint8)recordProps->alignment;

#ifdef ENABLE_LINEGAP
	recNode->data.lineGap = recordProps->lineGap;
	recNode->data.afterGap = recordProps->afterGap;
	recNode->data.beforeGap = recordProps->beforeGap;
#endif 

#ifdef ENABLE_TABSTOP
	recNode->data.tabstopArray = recordProps->tabstopArray;
	recNode->data.tabstopArrayLength = recordProps->tabstopArrayLength;
#endif 

	
	if(recNode->data.uStart != recNode->data.uEnd)
	{
		UniListNode * fNode;
		UniListNode * endNode;
		RunListNode * runEnd;
		LineListNode * lStart;
		LineListNode * lEnd;
		uint32 lastY ;

#ifdef ENABLE_SPACE_WRAP
		
		if(recNode->data.lStart->data.spaceFlag)
		{
			this->unWrapSpace(recNode->data.lStart);
		}
#endif 

		lStart = recNode->data.lEnd;
		lastY = lStart->data.baseY - lStart->data.ascent + lStart->data.height;

#ifdef ENABLE_BIDIR
		if(isLtoR)
		{
			REFORMAT_PARA_BIDI(recNode,recNode->data.lStart);
		}
#endif 

		lEnd = createLayoutLines(recNode->data.lStart->data.runStart, recNode->data.lEnd->data.runEnd, recNode->data.lStart, recNode, 1);

#ifdef ENABLE_BIDIR
		
		this->formatLineForBidi(recNode,recNode->data.lStart,recNode->data.lEnd);
#endif 

		
		
		fNode = runNode->data.uStart;
		endNode =  runNode->data.uEnd->next;

		do
		{
			if(fNode == uniNode)
			{
				*tRunNode = runNode;
				goto LABEL_CALCULATE;
			}

			fNode = fNode->next;

		}while(fNode != endNode);

		
		runNode = recNode->data.lStart->data.runStart;
		runEnd = recNode->data.lEnd->data.runEnd->next;

		do
		{
			fNode = runNode->data.uStart;
			endNode =  runNode->data.uEnd->next;

			do
			{
				if(fNode == uniNode)
				{
					*tRunNode = runNode;
					goto LABEL_CALCULATE;
				}

				fNode = fNode->next;

			}while(fNode != endNode);

			runNode = runNode->next;

		}while(runNode != runEnd);

		LLM_AssureInternalState(("Invalid State" == NULL), LLM_ERR_INTERNAL_SET_REC_PROPS);

LABEL_CALCULATE:

		
		if((lEnd != this->lTail) && ((lStart != lEnd) || (lastY != (recNode->data.lEnd->data.baseY - recNode->data.lEnd->data.ascent + recNode->data.lEnd->data.height))))
		{
			
			if(lEnd != NULL)
			{
				lStart = lEnd->next;
			}
			else
			{
				lStart = recNode->data.lStart;
			}

			lEnd = lTail->next; 

			reLocateLineNodes(lStart, lEnd);
		}

	}
}

#endif 

uint32 LLManager::getNumUnicodes()
{
	LineRecListNode * recNode = this->rHead;
	uint32 numChars = 0;

	if(recNode != NULL)
	{
		LLM_ParentAPISetjmp();
		
		LLM_IncNumAPIsInJumpBuf();

		do
		{
			LLM_AssureInternalState((recNode->data.lStart->data.runStart != NULL), LLM_ERR_INTERNAL_GET_NUM_UNICODES);

			if(recNode->data.lEnd->data.runEnd->data.gStart != NULL)
			{
				numChars = numChars + recNode->data.lEnd->data.runEnd->data.uEnd->data.index + 1;
			}

			numChars ++;

			if(recNode->data.pBreak != recNode->data.uEnd)
			{
				numChars ++;

				
				if(recNode->data.uEnd->next != recNode->data.pBreak)
				{
					numChars++;
				}
			}

			recNode = recNode->next;

		} while(recNode != NULL);

		LLM_DecNumAPIsInJumpBuf();
		return numChars - 1;

		LLM_AfterLongjmpEmptyState();
	}

	return 0;

}


int
LLManager::getUnicodeString(uint16 * uniString, uint32 uniArrayLength)
{
	LineRecListNode * recNode = this->rHead;
	UniListNode * uNode;
	UniListNode * uEnd;
	uint32 numChars = 0;

	if(recNode != NULL)
	{
		LLM_ParentAPISetjmp();
		
		LLM_IncNumAPIsInJumpBuf();

		uNode = recNode->data.lStart->data.runStart->data.uStart;
		LLM_AssureInternalState((this->rTail != NULL), LLM_ERR_INTERNAL_GET_STRING);
		uEnd = this->rTail->data.pBreak->next;

		if(uniString != NULL)
		{
			while((uNode != uEnd) && (numChars < uniArrayLength))
			{
				uniString[numChars] = (uint16)uNode->data.unicode;
				numChars ++;
				uNode = uNode->next;
			}
		}

		
		while(uNode != uEnd)
		{
			numChars ++;
			uNode = uNode->next;
		}

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpEmptyState();
	}

	return numChars;

}

#ifdef ENABLE_LLM_UNICODE32

int
LLManager::getUnicode32String(uint32 * uniString, uint32 uniArrayLength)
{
	LineRecListNode * recNode = this->rHead;
	UniListNode * uNode;
	UniListNode * uEnd;
	uint32 numChars = 0;

	if(recNode != NULL)
	{
		uNode = recNode->data.lStart->data.runStart->data.uStart;
		LLM_AssureInternalState((this->rTail != NULL), LLM_ERR_INTERNAL_GET_STRING);
		uEnd = this->rTail->data.pBreak->next;

		if(uniString != NULL)
		{
			while((uNode != uEnd) && (numChars < uniArrayLength))
			{
				uniString[numChars] = uNode->data.unicode;
				numChars ++;
				uNode = uNode->next;
			}
		}

		
		while(uNode != uEnd)
		{
			numChars ++;
			uNode = uNode->next;
		}
	}

	return numChars;

}

#endif 

int
LLManager::getAsciiString(char * charString, uint32 charArrayLength)
{
	LineRecListNode * recNode = this->rHead;
	UniListNode * uNode;
	UniListNode * uEnd;
	uint32 numChars = 0;

	if(recNode != NULL)
	{
		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		uNode = recNode->data.lStart->data.runStart->data.uStart;
		LLM_AssureInternalState((this->rTail != NULL), LLM_ERR_INTERNAL_GET_STRING);
		uEnd = this->rTail->data.pBreak->next;

		if(charString != NULL)
		{
			while((uNode != uEnd) && (numChars < charArrayLength))
			{
				charString[numChars] = (char)uNode->data.unicode;
				numChars ++;
				uNode = uNode->next;
			}
		}

		
		while(uNode != uEnd)
		{
			numChars ++;
			uNode = uNode->next;
		}

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpEmptyState();
	}

	return numChars;

}


int
LLManager::getUtf8String(uint8 * byteString, uint32 byteArrayLength)
{
	LineRecListNode * recNode = this->rHead;
	UniListNode * uNode;
	LLMUnicode unicode;
	UniListNode * uEnd;
	uint32 numChars = 0;
	uint8 numBytes = 0;
	static const uint8 firstByteMarkArray[] = { 0x00, 0x00, 0xC0, 0xE0  };
	uint8 * writeBuffer;

	if(recNode != NULL)
	{
		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		uNode = recNode->data.lStart->data.runStart->data.uStart;
		LLM_AssureInternalState((this->rTail != NULL), LLM_ERR_INTERNAL_GET_STRING);
		uEnd = this->rTail->data.pBreak->next;

		if(byteString == NULL)
		{
			byteArrayLength = 0;
		}

		while(uNode != uEnd)
		{
			
			unicode = uNode->data.unicode;

			
			if (unicode < 0x0080)
			{
				numBytes = 1;
			}
			else if (unicode < 0x0800)
			{
				numBytes = 2;
			}
			else
			{
				numBytes = 3;
			}

			numChars = numChars + numBytes;

			if(numChars <= byteArrayLength)
			{
				writeBuffer = &byteString[numChars - 1];

				switch (numBytes)
				{
					case 4:
						*writeBuffer = (uint8)((unicode | 0x80) & 0xBF);
						writeBuffer = writeBuffer - 1;
						unicode = (uint16)(unicode >> 6);
					case 3:
						*writeBuffer = (uint8)((unicode | 0x80) & 0xBF);
						writeBuffer = writeBuffer - 1;
						unicode = (uint16)(unicode >> 6);
					case 2:
						*writeBuffer = (uint8)((unicode | 0x80) & 0xBF);
						writeBuffer = writeBuffer - 1;
						unicode = (uint16)(unicode >> 6);
					case 1:
						*writeBuffer = (uint8)( unicode | firstByteMarkArray[numBytes]);
				}
			}

			uNode = uNode->next;

		}

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpEmptyState();
	}

	return numChars;

}


void LLManager ::breakRec(UniListNode * uNode,RunListNode * runNode,LineRecListNode * lRecord,
						  RunListNode ** tRunNode,LineRecListNode ** tRecord,UniListNode ** tUniNode)
{
	LineListNode * lineNode = runNode->data.line;
	LineListNode * tempLine = lineNode;
	LineListNode * lEnd = NULL;
	LineRecListNode * tempRec = lRecord;
	RunListNode * newRun        = NULL;
	UniListNode * uEnd   = uNode;
	UniListNode * pBreak = NULL;

	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	uint8 objType = 0;
	uint16 imageIndex = 0xFFFF;
#endif 

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.spaceFlag)
	{
		this->unWrapSpace(lineNode);
	}
#endif 

	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

#ifdef ENABLE_BIDIR
	if((lRecord->data.embedLevel) || (lineNode->data.isLtoR))
	{
		unreverseLineForBidi(lRecord, lRecord->data.lStart, lRecord->data.lEnd);
		isLtoR = 1;
	}
#endif 


#ifdef ENABLE_FLOATING_OBJECT
	if((!LLM_IS_PARAGRAPH_SEPARATOR(uNode->data.unicode)) && (uNode->prev != NULL) &&
		(LLM_IS_PARAGRAPH_SEPARATOR(uNode->prev->data.unicode)) && (runNode->prev->data.line == lineNode)
		)
	{
		
		if(uNode == runNode->data.uStart)
		{
			runNode  = runNode->prev;
		}
		uEnd     = uNode    = uNode->prev;
	}

	if((runNode->prev != NULL)&& (tempLine == runNode->prev->data.line))
	{
		
		if((runNode->data.objType == 1) && 
		   (runNode->prev->data.uStart == runNode->prev->data.uEnd) && (runNode->prev->data.uStart == uEnd)
		   )
		{
			objType    = runNode->data.objType;
			imageIndex = runNode->data.imageIndex;
		}
		
		else if( (runNode->prev->data.objType == 1) &&
			     LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uStart->data.unicode) &&
				 LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uEnd->data.unicode)
				)
		{
			objType    = runNode->prev->data.objType;
			imageIndex = runNode->prev->data.imageIndex;
		}

		if(objType != 0)
		{
			runNode->prev->data.uEnd = runNode->data.uEnd;
			runNode->prev->data.gEnd = runNode->data.gEnd;
#ifdef ENABLE_BIDIR
			runNode->prev->data.dgEnd = runNode->prev->data.gEnd;
#endif

			runNode = runNode->prev;
			runNode->data.objType = 0;
			runNode->data.imageIndex = 0xFFFF;

			LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &tempLine->data.runStart, &tempLine->data.runEnd, this->runListMemMan);
		}
	}
	
	else if((runNode->next != NULL)&& (tempLine == runNode->next->data.line))
	{
		if( (runNode->next->data.objType == 1) &&
			LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uStart->data.unicode) &&
			LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uEnd->data.unicode)
			)
		{
			objType    = runNode->next->data.objType;
			imageIndex = runNode->next->data.imageIndex;
		}

		if(objType != 0)
		{
			runNode->data.uEnd = runNode->next->data.uEnd;
			runNode->data.gEnd = runNode->next->data.gEnd;
#ifdef ENABLE_BIDIR
			runNode->data.dgEnd = runNode->data.gEnd;
#endif

			runNode->data.objType = 0;
			runNode->data.imageIndex = 0xFFFF;

			LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &tempLine->data.runStart, &tempLine->data.runEnd, this->runListMemMan);
		}
	}

#endif 

	
	if((!LLM_IS_PARAGRAPH_SEPARATOR(uNode->data.unicode)) && (uNode->prev != NULL) && (LLM_IS_PARAGRAPH_SEPARATOR(uNode->prev->data.unicode))
		 )
	{
		runNode  = runNode->prev;
		tempLine = lineNode = lineNode->prev;
		uEnd     = uNode    = uNode->prev;
	}

	
	if(LLM_IS_PARAGRAPH_SEPARATOR(uNode->data.unicode))
	{
		pBreak = uNode;
	}
	else
	{
		
		return;
	}

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
	
	if((runNode->next != NULL) && (lineNode == runNode->next->data.line) && (runNode->next->data.objType == 2) && (pBreak->next == runNode->next->data.uStart))
	{
		this->unWrapImage(runNode,runNode->next,1,&runNode);
	}

	if((runNode->prev != NULL) && (lineNode == runNode->prev->data.line) && (runNode->prev->data.objType == 2) && (pBreak->prev == runNode->prev->data.uEnd))
	{
		this->unWrapImage(runNode,runNode->prev,0,&runNode);
	}
#endif 

	if((pBreak->data.unicode == UNICODE_LINE_BREAK_LF) && (uNode != runNode->data.uStart) && (uNode->prev->data.unicode == UNICODE_LINE_BREAK_CR))
	{
		uEnd = uNode->prev;
	}

	
	if((pBreak != lRecord->data.uStart) && (runNode->prev != NULL) && (pBreak == runNode->data.uStart) && (runNode->data.uStart == runNode->data.uEnd)
	   && (lineNode->data.runStart == lineNode->data.runEnd))
	{
		if((pBreak != lRecord->data.uStart) && (uEnd != lRecord->data.uStart))
		{
			runNode  = runNode->prev;
			lineNode = lineNode->prev;

			runNode->data.uEnd = runNode->next->data.uEnd;
			runNode->data.gEnd = runNode->next->data.gEnd;
#ifdef ENABLE_BIDIR
			runNode->data.dgEnd = runNode->next->data.gEnd;
#endif 
			uEnd     = runNode->data.uEnd;

			LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &lineNode->next->data.runStart, &lineNode->next->data.runEnd, this->runListMemMan);

			LLMDELETENODEL(lineNode->next, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
			this->numLineCount = (uint16)(this->numLineCount - 1);

			if((LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uStart->data.unicode)) && (LLM_IS_PARAGRAPH_SEPARATOR(runNode->data.uEnd->data.unicode)) &&
			   (lineNode->data.runStart == lineNode->data.runEnd))
			{
				uEnd = runNode->data.uStart;
				pBreak = runNode->data.uEnd;

				if(runNode->data.uStart != lRecord->data.uStart)
				{
					runNode  = runNode->prev;
					lineNode = lineNode->prev;

					runNode->data.uEnd = runNode->next->data.uEnd;
					runNode->data.gEnd = runNode->next->data.gEnd;
#ifdef ENABLE_BIDIR
					runNode->data.dgEnd = runNode->next->data.gEnd;
#endif 

					LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &lineNode->next->data.runStart, &lineNode->next->data.runEnd, this->runListMemMan);

					LLMDELETENODEL(lineNode->next, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
					this->numLineCount = (uint16)(this->numLineCount - 1);
				}
			}
		}
		else
		{
			runNode  = runNode->next;
			lineNode = lineNode->next;

			runNode->data.uStart = runNode->prev->data.uEnd;
			runNode->data.gStart = runNode->prev->data.gEnd;

			LLMDELETENODEL(runNode->prev, &this->runHead, &this->runTail, &lineNode->prev->data.runStart, &lineNode->prev->data.runEnd, this->runListMemMan);

			LLMDELETENODEL(lineNode->prev, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
			this->numLineCount = (uint16)(this->numLineCount - 1);

			if((LLM_IS_PARAGRAPH_SEPARATOR(runNode->prev->data.uStart->data.unicode)) && (LLM_IS_PARAGRAPH_SEPARATOR(runNode->prev->data.uEnd->data.unicode)) &&
			   (lineNode->prev->data.runStart == lineNode->prev->data.runEnd))
			{
				runNode->data.uStart = runNode->prev->data.uStart;
				runNode->data.gStart = runNode->prev->data.gStart;

				LLMDELETENODEL(runNode->prev, &this->runHead, &this->runTail, &lineNode->prev->data.runStart, &lineNode->prev->data.runEnd, this->runListMemMan);

				LLMDELETENODEL(lineNode->prev, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
				this->numLineCount = (uint16)(this->numLineCount - 1);
			}
		}

		tempLine = lineNode;
	}
	
	else if((pBreak == runNode->data.uStart) && (pBreak != lRecord->data.uStart) &&
		(LLM_IS_PARAGRAPH_SEPARATOR(pBreak->prev->data.unicode)) && (pBreak->data.unicode == UNICODE_LINE_BREAK_LF)
		&& (pBreak->prev->data.unicode == UNICODE_LINE_BREAK_CR) && (runNode->prev != NULL))
	{
		if(runNode->data.uStart != runNode->data.uEnd)
		{
			runNode = this->breakRun(pBreak->next,runNode);
			runNode  = runNode->prev->prev;
		}
		else
		{
			runNode = runNode->prev;
		}

		lineNode = lineNode->prev;

		runNode->data.uEnd = runNode->next->data.uEnd;
		runNode->data.gEnd = runNode->next->data.gEnd;
		uEnd     = runNode->data.uEnd->prev;
		pBreak   = runNode->data.uEnd;

		LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &lineNode->next->data.runStart, &lineNode->next->data.runEnd, this->runListMemMan);
	}

	
	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

	
#ifdef ENABLE_FLOATING_OBJECT
	if(objType == 0)
#endif 
	{
		this->locateRunNodes(runNode);
	}

	
	if((uEnd == runNode->data.uStart) && (pBreak == runNode->data.uEnd) && (runNode->data.uStart == uHead) && (runNode->data.uEnd->next == uTail))
	{
		LLM_AssureInternalState((pBreak == runNode->data.uEnd), LLM_ERR_INTERNAL_BREAK_REC);
		LLM_AssureInternalState((runNode == runHead && runNode == runTail), LLM_ERR_INTERNAL_BREAK_REC);
		LLM_AssureInternalState((lineNode == lHead && lineNode == lTail), LLM_ERR_INTERNAL_BREAK_REC);
		LLM_AssureInternalState((lRecord == rHead && rHead == rTail), LLM_ERR_INTERNAL_BREAK_REC);

		runNode->data.gStart = runNode->data.gEnd = NULL;
		runNode->data.uStart = runNode->data.uEnd = uEnd;
		runNode->data.width = 0;
		lineNode->data.width = 0;
#ifdef ENABLE_BIDIR
		runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif 

		
		lineNode->data.rec->data.width = 0;

		lRecord->data.uEnd = uEnd;

		goto DO_NOTHING;

	}

	
	if(pBreak == this->rTail->data.lEnd->data.runEnd->data.uEnd)
	{
		
		if((rTail->data.uEnd == rTail->data.pBreak) && (uEnd != tempRec->data.uStart))
		{
			tempRec->data.lEnd->data.runEnd->data.uEnd = uEnd->prev;

#ifdef ENABLE_FLOATING_OBJECT
			if(objType)
			{
				runNode->data.objType = objType;
				runNode->data.imageIndex = imageIndex;

				runNode->data.gStart->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_DEVICE(runNode->data.width);
				runNode->data.gStart->data.width = runNode->data.width;
			}
#endif 

			getMappingInfoU(uEnd->prev,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
							lineNode->data.runStart->data.gStart, runNode->data.gEnd,
							&u1, &u2, &g1, &g2
							INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

			tempRec->data.lEnd->data.runEnd->data.gEnd = g2;

			tempRec->data.uEnd = uEnd;

			LLM_AssureInternalState((pBreak->next != NULL && pBreak->next->data.unicode == 0), LLM_ERR_INTERNAL_BREAK_REC);
			tempRec->data.pBreak = pBreak->next;

			if(tempLine->data.runStart->data.uStart == uEnd || tempLine->data.runStart->data.uEnd == pBreak)
			{
				LLM_AssureInternalState((tempLine->data.runStart == tempLine->data.runEnd), LLM_ERR_INTERNAL_BREAK_REC);
				LLM_AssureInternalState((tempLine != tempRec->data.lStart), LLM_ERR_INTERNAL_BREAK_REC);

				LLMDELETENODEL(tempLine->data.runStart, &this->runHead, &this->runTail, &tempLine->data.runStart, &tempLine->data.runEnd, this->runListMemMan);
				this->numLineCount = (uint16)(this->numLineCount - 1);

				tempLine = tempLine->prev;
				lEnd = createLayoutLines(tempLine->data.runStart, tempLine->data.runEnd, tempLine, tempRec, 1);
			}
			else
			{
				lEnd = createLayoutLines(tempLine->data.runStart, tempRec->data.lEnd->data.runEnd, tempLine, tempRec, 1);
			}

			*tUniNode = uEnd->prev;
			*tRunNode = lEnd->data.runEnd;

#ifdef ENABLE_BIDIR
			if(isLtoR)
			{
				RunListNode * run = tempRec->data.lStart->data.runStart;
				RunListNode * endNode = lEnd->data.runEnd->next;
				do
				{
					this->locateRunNodes(run);
					RUN_DATA(run).bLevel = run->data.gStart->data.bLevel;
					run = run->next;
				}while(run != endNode);
			}
			formatLineForBidi(tempRec, tempRec->data.lStart, lEnd);
#endif 

			return;
		}
	}

	
	if((uEnd != lineNode->data.runStart->data.uStart) && (pBreak != lineNode->data.runEnd->data.uEnd))
	{
		
		if(pBreak != runNode->data.uEnd)
		{
			runNode = this->breakRun(pBreak->next,runNode);
			newRun = runNode->prev;
		}
		else
		{
			newRun = runNode;
			runNode = runNode->next;
		}

		if((newRun->data.uStart == uEnd) && (newRun->data.uEnd == pBreak))
		{
			
			LLMDELETENODEL(runNode->prev, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

			newRun = runNode->prev;
#ifdef ENABLE_BIDIR
			newRun->data.dNext = newRun->next;
			newRun->next->data.dPrev = newRun;
#endif 
		}
		else
		{
			newRun->data.uEnd = uEnd->prev;
			getMappingInfoU(uEnd->prev,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
							lineNode->data.runStart->data.gStart, runNode->data.gEnd,
							&u1, &u2, &g1, &g2
							INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

			newRun->data.gEnd = g2;

			if((runNode == lineNode->data.runEnd) && (lineNode != lRecord->data.lEnd))
			{
				lineNode->data.runEnd = newRun;
#ifdef ENABLE_BIDIR
				lineNode->data.dRunEnd = newRun;
#endif 
				goto NO_NEW_LINE;
			}
		}
	}


	
	if((pBreak == lineNode->data.runEnd->data.uEnd) || (uEnd == lineNode->data.runStart->data.uStart))
	{
		
		if((lRecord->data.lStart->data.runStart != lRecord->data.lEnd->data.runEnd) && (runNode->data.uStart == uEnd) && (runNode->data.uEnd == pBreak))
		{
			
			
			if((runNode == lineNode->data.runStart) && (runNode->next != NULL))
			{
				if(lineNode->data.runStart != lineNode->data.runEnd)
				{
					runNode = (RunListNode *)LLMDELETENODEL(runNode, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);
					lineNode = lineNode->prev;
				}
				else
				{
					runNode->data.gStart = runNode->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
					runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif 
					runNode->data.width = 0;
					runNode->data.line->data.width = 0;
					
					if(lineNode->prev != NULL)
					{
						
						lineNode->prev->data.runEnd = runNode->prev;
					}

					if(runNode->data.uStart == lRecord->data.uStart)
					{
						runNode = runNode->next;
					}
				}
				goto NO_NEW_LINE;
			}
			else
			{
				LLM_AssureInternalState((runNode != lRecord->data.lStart->data.runStart), LLM_ERR_INTERNAL_BREAK_REC);
				runNode = runNode->prev;
				runNode->data.uEnd = runNode->next->data.uEnd;
				runNode->data.gEnd = runNode->next->data.gEnd;

#ifdef ENABLE_BIDIR
				runNode->data.dgEnd = runNode->data.gEnd;
#endif 

				LLMDELETENODEL(runNode->next, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

				
				

				lineNode = runNode->data.line;
			}

		}

		
		if((runNode->data.uStart == uEnd) && (runNode->data.uEnd == pBreak))
		{
			LLMADDBEFORENODEL(runNode, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

			
			runNode->data.width = 0;

			LLM_COPY_OBJECT(runNode->prev->data, runNode->data);

			runNode->prev->data.uStart = runNode->prev->data.uEnd = uEnd;
			runNode->prev->data.gStart = runNode->prev->data.gEnd = NULL;

#ifdef ENABLE_BIDIR
			runNode->data.dPrev       = runNode->prev;
			runNode->prev->data.dNext = runNode;

			runNode->prev->data.dgStart = runNode->prev->data.dgEnd = NULL;
			runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif 

			runNode->data.uEnd = runNode->data.uStart = pBreak->next;
			runNode->data.gStart = runNode->data.gEnd = NULL;
		}
		else
		{
			
			if((runNode == lRecord->data.lEnd->data.runEnd) || (pBreak->next != runNode->next->data.uStart))
			{
				runNode = this->breakRun(pBreak->next,runNode);
			}
			else
			{
				runNode = runNode->next;

				if(uEnd->prev != NULL)
				{
					runNode->prev->data.uEnd = uEnd->prev;

					getMappingInfoU(uEnd->prev,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
									lineNode->data.runStart->data.gStart, runNode->data.gEnd,
									&u1, &u2, &g1, &g2
									INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

					runNode->prev->data.gEnd = g2;
#ifdef ENABLE_BIDIR
					runNode->prev->data.dgEnd = g2;
#endif 
				}

				
				goto NO_NEW_LINE;
			}

			
			if((pBreak->next == lRecord->data.uEnd) || (pBreak == lRecord->data.uEnd))
			{
				if(uEnd->prev != NULL)
				{
					runNode->prev->data.uEnd = uEnd->prev;

					getMappingInfoU(uEnd->prev,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
									lineNode->data.runStart->data.gStart, runNode->data.gEnd,
									&u1, &u2, &g1, &g2
									INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

					runNode->prev->data.gEnd = g2;

#ifdef ENABLE_FLOATING_OBJECT
					if(objType)
					{
						runNode->prev->data.objType = objType;
						runNode->prev->data.imageIndex = imageIndex;

						runNode->prev->data.gStart->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_DEVICE(runNode->prev->data.width));
						runNode->prev->data.gStart->data.width = runNode->prev->data.width;
					}
#endif 
				}

				LLM_AssureInternalState((runNode->data.uStart == lRecord->data.uEnd), LLM_ERR_INTERNAL_BREAK_REC);
				runNode->data.uEnd = runNode->data.uStart;
				runNode->data.gStart = runNode->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
				runNode->prev->data.dgEnd = runNode->prev->data.gEnd;
				runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif 
				runNode->data.width = 0;

			}
			else
			{
				
				if((lineNode->next != NULL) && (lineNode->data.rec != lineNode->next->data.rec) && (pBreak == lineNode->data.runEnd->data.uEnd))
				{
					runNode->data.gStart = runNode->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
					runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif
					runNode->data.width  = 0;
					runNode->prev->data.uEnd = uEnd->prev;

					getMappingInfoU(uEnd->prev,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
									lineNode->data.runStart->data.gStart, runNode->data.gEnd,
									&u1, &u2, &g1, &g2
									INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

					runNode->prev->data.gEnd = g2;
				}
				else if((lineNode == lRecord->data.lStart) && (uEnd == lineNode->data.runStart->data.uStart))
				{
					
					runNode->prev->data.gStart = runNode->prev->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
					runNode->prev->data.dgStart = runNode->prev->data.dgEnd = NULL;
#endif 
					runNode->prev->data.width = 0;
				}
				else if(lineNode != lRecord->data.lStart)
				{
					
					LLMDELETENODEL(runNode->prev, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

					
					lineNode = lineNode->prev;
					goto NO_NEW_LINE;
				}

			}

		}

	}

	LLMADDAFTERNODEL(lineNode, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
	this->numLineCount = (uint16)(this->numLineCount + 1);

	LLM_COPY_OBJECT(lineNode->next->data, lineNode->data);

#ifdef ENABLE_SPACE_WRAP
	lineNode->next->data.spaceFlag = 0;
#endif 

	lineNode->data.runEnd = runNode->prev;

#ifdef ENABLE_BIDIR
	lineNode->data.dRunEnd = runNode->prev;
	lineNode->data.dRunStart = lineNode->data.runStart;
#endif 

	runNode->prev->data.line = lineNode;

NO_NEW_LINE:
	
	LLMADDAFTERNODEL(lRecord, &this->rHead, &this->rTail, &this->rHead, &this->rTail, this->recListMemMan);

	lRecord->next->data  = lRecord->data;

	lRecord->data.uEnd    = uEnd;
	lRecord->data.pBreak  = pBreak;
	lRecord->data.lEnd    = lineNode;

	
	if((runNode->prev != NULL) && (runNode->prev->data.gStart == NULL))
	{
		lRecord->data.uStart  = runNode->prev->data.uStart;
	}

	lineNode->next->data.runStart = runNode;
	runNode->data.line = lineNode->next;

#ifdef ENABLE_FLOATING_OBJECT
	if(objType != 0)
	{
		runNode->data.objType = objType;
		runNode->data.imageIndex = imageIndex;
	}
#endif 

#ifdef ENABLE_BIDIR
	lineNode->next->data.dRunStart = runNode;
	lineNode->next->data.dRunEnd = lineNode->next->data.runEnd;
#endif 

	lineNode->next->data.rec   = lRecord->next;
	lRecord->next->data.lStart = lineNode->next;
	lRecord->next->data.uStart = lineNode->next->data.runStart->data.uStart;

	lRecord  = lRecord->next;
	lineNode = lineNode->next;


	
	if((this->rHead != NULL) && (this->rHead->data.lStart->data.runStart != NULL))
	{
		LLM_AssureInternalState((this->runHead == this->rHead->data.lStart->data.runStart), LLM_ERR_INTERNAL_BREAK_REC);
		this->uHead = this->rHead->data.lStart->data.runStart->data.uStart;
		this->gHead = this->rHead->data.lStart->data.runStart->data.gStart;

		
		if(this->gHead == NULL)
		{
			
			this->gHead = this->rHead->data.uEnd->data.gLink;
			LLM_AssureInternalState((this->gHead != NULL), LLM_ERR_INTERNAL_BREAK_REC);
			LLM_AssureInternalState((this->gHead->prev == NULL), LLM_ERR_INTERNAL_BREAK_REC);
		}
	}


	
	for(;tempRec != lRecord->next;tempRec = tempRec->next)
	{
		tempLine = tempRec->data.lStart;
		reIndexRecLines(tempRec);

		
		

		if(tempRec != this->rHead)
		{
			tempRec->data.index  = (uint16)(tempRec->prev->data.index + 1);
			tempRec->data.lineStart = (uint16)(tempRec->prev->data.lineStart + tempRec->prev->data.lEnd->data.index + 1);
		}
		else
		{
			tempRec->data.index  = 0;
		}

		if(tempLine->data.runStart->data.gStart != NULL)
		{
#ifdef ENABLE_BIDIR
			if(isLtoR)
			{
				REFORMAT_PARA_BIDI(tempRec,tempRec->data.lEnd);
			}
#endif 

#ifdef ENABLE_SPACE_WRAP
			if(tempLine->data.spaceFlag)
			{
				this->unWrapSpace(tempLine);
			}
#endif 

			reIndexUniNodes(tempRec, tempLine->data.runStart, tempRec->data.lEnd->data.runEnd);
			lEnd = createLayoutLines(tempLine->data.runStart, tempRec->data.lEnd->data.runEnd, tempLine, tempRec, 1);

#ifdef ENABLE_BIDIR
			formatLineForBidi(tempRec, tempRec->data.lStart, lEnd,0);
#endif 

			
			if((tempRec->data.lStart == lEnd))
			{
				tempRec->data.width = (uint16)(tempRec->data.lStart->data.x + tempRec->data.lStart->data.width - tempRec->data.x);
			}
		}
		else
		{
			tempLine->data.width = 0;
			
			tempLine->data.rec->data.width = 0;
			tempRec->data.lEnd = tempRec->data.lStart;
#ifdef ENABLE_BIDIR
			tempLine->data.runStart->data.flag1 = 0;

			this->modifyRunBLevel(tempLine->data.runStart, 0x00);

#endif 
			UPDATE_LLM_LINE(tempLine, tempLine->data.runStart);
			alignLineLayout(tempLine, tempRec, 0);
		}

		
		
		
		UPDATE_RECORD_BASEY(tempRec);

#ifdef ENABLE_BIDIR
		
#endif 
	}

#ifdef ENABLE_AVOID_RECTS
	
	if(tempRec != NULL)
	{
		this->updateRecordForAvoidRects(tempRec->prev);
	}
	else
	{

		this->updateRecordForAvoidRects(tempRec);
	}
#endif 

	
	for(;tempRec != this->rTail->next;tempRec = tempRec->next)
	{
		tempLine = tempRec->data.lStart;

		if(tempRec != this->rHead)
		{
			tempRec->data.index  = (uint16)(tempRec->prev->data.index + 1);
			tempRec->data.lineStart = (uint16)(tempRec->prev->data.lineStart + tempRec->prev->data.lEnd->data.index + 1);
		}

		do
		{
			LLM_CALCULATE_LINE_BASEY(tempLine, tempRec)
			tempLine = tempLine->next;
		}while(tempLine != tempRec->data.lEnd->next);

	}


DO_NOTHING:
	*tRunNode = runNode;
	*tRecord  = lRecord;
	*tUniNode = runNode->data.uStart;

}


void LLManager::addStringList(UniListNode * uStart,RunListNode * runNode,uint8 * unicodeStr,LineRecListNode * recNode,
							  UniListNode ** tUniNode, RunListNode ** tRunNode, LineRecListNode ** tRecNode,int flag)
{
#if defined(ENABLE_SPACE_WRAP) || defined(ENABLE_BIDIR)
	LineListNode * lineNode = runNode->data.line;
#endif 

	UniListNode * fNode = uStart;
	UniListNode * lNode = uStart;
	UniListNode * tempNode = NULL;
	GidListNode * gNode = NULL;

	UniListNode *listuHead = NULL;
	UniListNode *listuTail = NULL;
	GidListNode *listgHead = NULL;
	GidListNode *listgTail = NULL;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 

#ifdef ENABLE_FLOATING_OBJECT
	uint8 objType = 0;
	uint16 imageIndex = 0xFFFF;
#endif 

#ifdef ENABLE_SPACE_WRAP
	if(lineNode->data.spaceFlag)
	{
		this->unWrapSpace(lineNode);
	}
#endif 

	
#if (defined ENABLE_LLE_ASCII_STRING) && (defined ENABLE_LLE_UTF8_STRING)
	if((this->inputFormat == LLMInputFormatASCII) || (this->inputFormat == LLMInputFormatUTF8))
#elif defined ENABLE_LLE_ASCII_STRING
	if(this->inputFormat == LLMInputFormatASCII)
#elif defined ENABLE_LLE_UTF8_STRING
	if(this->inputFormat == LLMInputFormatUTF8)
	{
		if(unicodeStr[0] == 0)
		{
			return;
		}
	}
	else
#elif  (defined ENABLE_LLE_UTF16_STRING) || (defined ENABLE_LLE_UNICODE_STRING)
	{
		if((unicodeStr[0] == 0) && (unicodeStr[1] == 0))
		{
			return;
		}
	}
#endif 

	LLMInputFormatEnum inputFormat = this->getInputFormat();
	int isFirst       = 0;

	UniListNode * uniNode;
	RunListNode * firstRun = runNode;
	RunListNode * lastRun  = NULL;

	LineRecListNode * firstRec = recNode;
	LineRecListNode * lastRec  = NULL;

	
	if(LLM_GET_HAS_EXTENDER(runNode))
	{
		removeExtender(runNode);
	}

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(recNode,lineNode);
#endif 

	if(runNode->data.gStart != NULL)
	{
		uniNode = uStart;

		*tRunNode = runNode;
		*tRecNode = recNode;

		LLM_AssureInternalState(((recNode != NULL) && (runNode != NULL) && (runNode->data.line != NULL)), LLM_ERR_INTERNAL_ADD_STRING);

		if(this->curFontID != RUN_DATA(runNode).fontID)
		{
			selectFont(RUN_DATA(runNode).fontID);
		}

#ifdef ENABLE_UNICODE_IMAGE_MAPPING
		if(runNode->data.objType == 2)
		{
			this->unWrapImage(NULL,runNode,1,&runNode);
		}
#endif 

#ifdef ENABLE_FLOATING_OBJECT
		
		objType = runNode->data.objType;
		imageIndex = runNode->data.imageIndex;

		if(objType != 0)
		{
			runNode->data.objType = 0;
			runNode->data.imageIndex = 0xFFFF;
		}
#endif 


		while(!LLM_IS_WHITESPACE(fNode->data.unicode) && (fNode != runNode->data.uStart))
		{
			fNode = fNode->prev;
		}

		if((fNode != uniNode) && ((fNode != runNode->data.uStart) || LLM_IS_WHITESPACE(fNode->data.unicode)))
		{
			fNode = fNode->next;
		}

		while(!LLM_IS_WHITESPACE(lNode->data.unicode) && (lNode != runNode->data.uEnd) )
		{
			lNode = lNode->next;
		}

		if((lNode != uniNode) && ((lNode != runNode->data.uEnd) || LLM_IS_WHITESPACE(lNode->data.unicode)))
		{
			lNode = lNode->prev;
		}

		if((fNode == lNode) && (LLM_IS_WHITESPACE(lNode->data.unicode)))
		{
			if(lNode != runNode->data.uEnd)
			{
				lNode = lNode->next;

				while(!LLM_IS_WHITESPACE(lNode->data.unicode) && (lNode != runNode->data.uEnd) )
				{
					lNode = lNode->next;
				}

				if((lNode != uniNode) && ((lNode != runNode->data.uEnd) || LLM_IS_WHITESPACE(lNode->data.unicode)))
				{
					lNode = lNode->prev;
				}
			}
			else if((fNode != runNode->data.uStart) && (fNode->prev != NULL))
			{
				
				fNode = fNode->prev;
				while(!LLM_IS_WHITESPACE(fNode->data.unicode) && (fNode != runNode->data.uStart))
				{
					fNode = fNode->prev;
				}

				if((fNode != uniNode) && ((fNode != runNode->data.uStart) || LLM_IS_WHITESPACE(fNode->data.unicode)))
				{
					fNode = fNode->next;
				}
			}
		}

		
		UniListNode * tmp = fNode;
		tempNode = lNode;
		

		(this->*this->layoutMethodArray[inputFormat])( 0, 0, (const unsigned char *)unicodeStr, 0x7FFFFFFF, &listuHead, &listuTail, &listgHead, &listgTail, 1 );

		if(flag == 0)
		{
			if(uniNode == runNode->data.uEnd)
			{
				runNode->data.uEnd = listuTail;
				runNode->data.gEnd = listgTail;
			}

			if(lNode == uniNode)
			{
				lNode = listuTail;
			}

			listuTail->next = uniNode->next;

			if(uniNode->next != NULL)
			{
				uniNode->next->prev = listuTail;
			}

			listuHead->prev = uniNode;
			uniNode->next = listuHead;

			getMappingInfoU(uniNode, runNode->data.line->data.runStart->data.uStart,
						runNode->data.uEnd, runNode->data.line->data.runStart->data.gStart,
						runNode->data.gEnd, &u1, &u2, &g1, &g2
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
			listgTail->next = g2->next;
			if(g2->next != NULL)
			{
				g2->next->prev = listgTail;
			}
			listgHead->prev = g2;
			g2->next = listgHead;

			
			if((runNode->data.uEnd->next == firstRec->data.uEnd) )
			{
				
				if(firstRec->data.pBreak->data.unicode != 0)
				{
					runNode->data.uEnd = firstRec->data.pBreak;
					tempNode = runNode->data.uEnd;
				}
				else
				{
					runNode->data.uEnd = firstRec->data.pBreak->prev;
				}
				lNode = runNode->data.uEnd;
				runNode->data.gEnd = lNode->data.gLink;
				
				
				
			}
		}
		else
		{
			if(uniNode == runNode->data.uStart)
			{
				runNode->data.uStart = listuHead;
				runNode->data.gStart = listgHead;

				if(uniNode == recNode->data.uStart)
				{
					recNode->data.uStart = listuHead;
				}
			}

			if(fNode == uniNode)
			{
				tmp = fNode = listuHead;
			}

			listuHead->prev = uniNode->prev;

			if(uniNode->prev != NULL)
			{
				uniNode->prev->next = listuHead;
			}

			uniNode->prev = listuTail;
			listuTail->next = uniNode;

			getMappingInfoU(uniNode, runNode->data.line->data.runStart->data.uStart,
						runNode->data.uEnd, runNode->data.line->data.runStart->data.gStart,
						runNode->data.gEnd, &u1, &u2, &g1, &g2
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
			listgTail->next = g1;
			listgHead->prev = g1->prev;
			if(g1->prev != NULL)
			{
				g1->prev->next = listgHead;
			}
			g1->prev = listgTail;

			if(g1 == this->gHead)
			{
				this->gHead = listgHead;
			}

		}

		if(lNode != runNode->data.uEnd)
		{
			deleteGids(tmp,tempNode, runNode);
		}
		else
		{
			deleteGids(tmp,lNode, runNode);
		}
		tempNode = NULL;
		tempNode = fNode;

		if(fNode != runNode->data.uStart)
		{
			gNode = fNode->prev->data.gLink;
		}
		else
		{
			gNode = lNode->next->data.gLink;
			isFirst = 1;
		}

		do
		{
			if(isFirst != 1)
			{
				LLM_ADD_AFTER_GID_NODE(gNode,gNode,&gHead,&gTail,&runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			}
			else
			{
				LLM_ADD_BEFORE_GID_NODE(gNode,gNode,&gHead,&gTail,&runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
				isFirst = 0;
			}
			this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

			tempNode->data.gLink = gNode;
			gNode->data          = freshGidListNodeData;
			gNode->data.uLink    = tempNode;

			
			
#ifndef ENABLE_TAB_PROCESSING
			if(tempNode->data.unicode == 0x0009)
			{
				tempNode->data.unicode = 0x0020;
			}
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
			gNode->data.relData = LpBase;
#endif 

#ifdef ENABLE_BIDIR
			gNode->data.unidata = getUniDataValue(tempNode->data.unicode);
			
			if(LLMisScriptRtoL((LLMScriptName)getComplexScriptType(tempNode->data.unicode, RUN_DATA(runNode).script) INCLUDE_ARG_GRACEFULLY(&this->llmEnv)))
			{
				isLtoR = 2;
			}
#endif 

			tempNode = tempNode->next;

		} while(tempNode != lNode->next);

#ifdef ENABLE_BIDIR
		runNode->data.dgStart = runNode->data.gStart;
		runNode->data.dgEnd = runNode->data.gEnd;
#endif 

#ifdef ENABLE_FLOATING_OBJECT
		
		if(objType == 1)
		{
			runNode = this->breakRun(lNode,runNode);
			runNode->data.objType = objType;
			runNode->data.imageIndex = imageIndex;
			runNode->data.gStart->data.width = runNode->data.width;
			runNode->data.gStart->data.aw    = LLM_GNODE_SET_AW_FROM_DEVICE(runNode->data.width);
			runNode->data.gStart->data.height = runNode->data.gStart->data.ascent = runNode->data.height;
			runNode = runNode->prev;
		}
		else
#endif 
		{
		
		if((fNode != runNode->data.uStart) && (fNode != runNode->data.uEnd))
		{
			runNode = this->breakRun(fNode,runNode);
		}

		
		if(lNode != runNode->data.uEnd)
		{
			runNode = this->breakRun(lNode->next,runNode);
			runNode = runNode->prev;
		}
		}

		firstRun = runNode;
	}
	else
	{
		(this->*this->layoutMethodArray[inputFormat])( 0, 0, (const unsigned char *)unicodeStr, 0x7FFFFFFF, &listuHead, &listuTail, &listgHead, &listgTail, 1);

		
		if(runNode->prev != NULL)
		{
			LLM_AssureInternalState((runNode->data.uStart != this->uHead), LLM_ERR_INTERNAL_ADD_STRING);
			runNode->data.uStart->prev->next = listuHead;
			listuHead->prev = runNode->data.uStart->prev;
		}

		
		

		
		if(recNode->data.uEnd == recNode->data.pBreak)
		{
			runNode->data.uStart     = listuHead;
			listuTail->next          = runNode->data.uEnd;
			runNode->data.uEnd->prev = listuTail;
		}
		else
		{
			runNode->data.uEnd = recNode->data.pBreak;
			listuTail->next = runNode->data.uStart;
			runNode->data.uStart->prev = listuTail;
			runNode->data.uStart = listuHead;
		}

		
		
		

		
		if(listuHead->prev != NULL)
		{
			listgHead->prev = listuHead->prev->data.gLink;
			listuHead->prev->data.gLink->next = listgHead;
#ifdef ENABLE_BIDIR
			listgHead->data.dPrev = listgHead->prev;
			listuHead->prev->data.gLink->data.dNext = listgHead;
#endif 
		}

		if(listuTail->next != NULL)
		{
			listgTail->next = listuTail->next->data.gLink;
			listuTail->next->data.gLink->prev = listgTail;
#ifdef ENABLE_BIDIR
			listgTail->data.dNext = listgTail->next;
			listuTail->next->data.gLink->data.dPrev = listgTail;
#endif 
		}
		runNode->data.gStart = listgHead;
		runNode->data.gEnd   = listgTail;
		
#ifdef ENABLE_BIDIR
		runNode->data.dgStart = listgHead;
		runNode->data.dgEnd   = listgTail;
#endif 

		if(this->uHead == this->uTail)
		{
			this->uHead = listuHead;
			this->uTail = listuTail->next;

			this->gHead = listgHead;
			this->gTail = listgTail->next;
		}

		
		recNode->data.uStart = runNode->data.uStart;

		UniListNode * tempNode = runNode->data.uStart;

		gNode    = firstRec->data.uEnd->data.gLink;
		isFirst = 1;

		
		if(recNode->data.uStart->data.unicode == 0)
		{
			lNode = runNode->data.uEnd->next;
		}
		else
		{
			lNode = runNode->data.uEnd;
		}

		do
		{
			
#if 0
			if(isFirst != 1)
			{
				gNode = (GidListNode *)LLMADDAFTERNODEL(gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			}
			else
			{
				gNode = (GidListNode *)LLMADDBEFORENODEL(gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
				isFirst = 0;
			}

			tempNode->data.gLink = gNode;
			gNode->data          = freshGidListNodeData;
			gNode->data.uLink    = tempNode;
#else
			gNode = tempNode->data.gLink;
#endif

#ifndef ENABLE_TAB_PROCESSING
			
			if(tempNode->data.unicode == 0x0009)
			{
				tempNode->data.unicode = 0x0020;
			}
#endif 

#ifdef ENABLE_BIDIR
			gNode->data.unidata = getUniDataValue(tempNode->data.unicode);
			
			if(LLMisScriptRtoL((LLMScriptName)getComplexScriptType(tempNode->data.unicode, RUN_DATA(runNode).script) INCLUDE_ARG_GRACEFULLY(&this->llmEnv)))
			{
				isLtoR = 2;
			}
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
			gNode->data.relData = LpBase;
#endif 

			tempNode = tempNode->next;

		} while((tempNode != lNode) && (tempNode->data.unicode != 0));
	}

	this->breakRecInternal(runNode,recNode,&lastRun,&lastRec);

	this->breakRunApplyScript(firstRun,lastRun,firstRec,lastRec
#ifdef ENABLE_BIDIR
		,isLtoR
#endif 
		);

	

	
	if((firstRec != lastRec) && ((listuTail == lastRec->prev->data.uEnd) || (listuTail == lastRec->prev->data.pBreak) ||
								 ((lastRec->data.uEnd != lastRec->data.pBreak) && (listuTail == lastRec->data.uEnd->next))))
	{
		
		listuTail = lastRec->data.uStart;
	}
	else if(((firstRec == lastRec) && (lastRec->data.uStart != lastRec->data.uEnd) && ((listuTail == lastRec->data.uEnd) || (listuTail == lastRec->data.uEnd->next))))
	{
		
		listuTail = lastRec->data.uEnd->prev;
	}

	firstRun = lastRec->data.lStart->data.runStart;
	lastRun = lastRec->data.lEnd->data.runEnd->next;

	
	if((listuTail->next != NULL) &&
		((!LLM_IS_PARAGRAPH_SEPARATOR(listuTail->next->data.unicode)) && (listuTail->next != lastRec->data.pBreak))
	  )
	{
		listuTail = listuTail->next;
	}

	do
	{
		fNode = firstRun->data.uStart;
		lNode =  firstRun->data.uEnd->next;

		do
		{
			if(fNode == listuTail)
			{
				*tRunNode = firstRun;
				goto LABEL_CALCULATE;
			}

			fNode = fNode->next;

		}while(fNode != lNode);

		firstRun = firstRun->next;

	}while(firstRun != lastRun);

LABEL_CALCULATE:
	*tRecNode = lastRec;
	*tUniNode = listuTail;

}


void LLManager::breakRunApplyScript(RunListNode * firstRun,RunListNode * lastRun,LineRecListNode * firstRec,LineRecListNode * lastRec,uint8 isLtoR)
{
	UNUSED(lastRec);

#ifndef ENABLE_BIDIR
	UNUSED(isLtoR);
#endif 

	RunListNode * tempRun = firstRun;

	UniListNode * tempNode = NULL;
	UniListNode * u1       = NULL;

	uint16 tempScript  = 0;
	uint16 tempFontID  = 0;
	LineRecListNode * tempRec;
	LineListNode * tempLine;

	RunData * runDataPtr;

	do
	{
		runDataPtr = &(RUN_DATA(tempRun));

		if(tempRun->data.gStart != NULL)
		{
			if(this->curFontID != runDataPtr->fontID)
			{
				selectFont(runDataPtr->fontID);
			}

			tempNode = u1 = tempRun->data.uStart;

			
			tempScript = getComplexScriptType(tempNode->data.unicode, runDataPtr->script);
			if((tempScript != runDataPtr->script) && (tempRun->data.gStart != NULL))
			{
				this->modifyRunScript(tempRun, tempScript);
				runDataPtr = &(RUN_DATA(tempRun));

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
				if((scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
				{
					tempFontID = scriptToFontMap[runDataPtr->script];
				}
				else
				{
					tempFontID = this->defaultFontID;
				}
#else
				tempFontID = this->curFontID;
#endif 

				if(tempFontID != runDataPtr->fontID)
				{
					this->modifyRunFontID(tempRun, tempFontID);
					runDataPtr = &(RUN_DATA(tempRun));
					this->selectFont(tempFontID);

					
					tempRun->data.ascent = this->maxAscent;
					tempRun->data.height = (uint16)(this->maxDescent + this->maxAscent);
				}
			}

			do
			{
				
				tempScript = getComplexScriptType(tempNode->data.unicode, runDataPtr->script);

				if(tempScript != runDataPtr->script)
				{
					tempRun = this->breakRun(tempNode,tempRun);
					this->reShapeWord(u1,tempNode->prev,tempRun->prev);

					runDataPtr = &(RUN_DATA(tempRun));

					if((tempRun != NULL) && (tempRun->prev->data.line == lastRun->data.line))
					{
						lastRun = lastRun->next;
					}

					this->modifyRunScript(tempRun, tempScript);
					runDataPtr = &(RUN_DATA(tempRun));

#ifdef ENABLE_SCRIPT_TO_FONT_MAP
					if((scriptToFontMap[runDataPtr->script] != 0xFFFF) && (runDataPtr->fontID != scriptToFontMap[runDataPtr->script]))
					{
						tempFontID = scriptToFontMap[runDataPtr->script];
					}
					else
					{
						tempFontID = this->defaultFontID;
					}
#else
					tempFontID = this->curFontID;
#endif 

					if(tempFontID != runDataPtr->fontID)
					{
						this->modifyRunFontID(tempRun, tempFontID);
						runDataPtr = &(RUN_DATA(tempRun));
						this->selectFont(tempFontID);

						
						tempRun->data.ascent = this->maxAscent;
						tempRun->data.height = (uint16)(this->maxDescent + this->maxAscent);
					}

					u1 = tempNode;
					tempNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, tempNode->data.unicode);

				}
				else
				{
					tempNode->data.gLink->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, tempNode->data.unicode);
				}

				tempNode = tempNode->next;
			}while((tempNode != tempRun->data.uEnd->next) && (tempNode->data.unicode != 0));

			this->selectFont(RUN_DATA(tempRun).fontID);
			reShapeWord(u1,tempNode->prev,tempRun);
		}

		
		tempRun = tempRun->next;

	}while((tempRun != lastRun->next) && (tempRun != NULL));


	
	if((this->rHead != NULL) && (this->rHead->data.lStart->data.runStart != NULL))
	{
		LLM_AssureInternalState((this->runHead == this->rHead->data.lStart->data.runStart), LLM_ERR_INTERNAL_BREAK_RUN);
		this->uHead = this->rHead->data.lStart->data.runStart->data.uStart;
		this->gHead = this->rHead->data.lStart->data.runStart->data.gStart;

		
		if(this->gHead == NULL)
		{
			
			this->gHead = this->rHead->data.uEnd->data.gLink;
			LLM_AssureInternalState((this->gHead != NULL), LLM_ERR_INTERNAL_BREAK_RUN);
			LLM_AssureInternalState((this->gHead->prev == NULL), LLM_ERR_INTERNAL_BREAK_RUN);
		}
	}

	
	for(tempRec = firstRec;tempRec != lastRec->next;tempRec = tempRec->next)
	{
		tempLine = tempRec->data.lStart;
		reIndexRecLines(tempRec);

		if(tempRec != this->rHead)
		{
			tempRec->data.index  = (uint16)(tempRec->prev->data.index + 1);
			tempRec->data.lineStart = (uint16)(tempRec->prev->data.lineStart + tempRec->prev->data.lEnd->data.index + 1);
		}
		else
		{
			tempRec->data.index  = 0;
		}

		if(tempLine->data.runStart->data.gStart != NULL)
		{
			
			
#ifdef ENABLE_SPACE_WRAP
			if(tempLine->data.spaceFlag)
			{
				this->unWrapSpace(tempLine);
			}
#endif 

#ifdef ENABLE_BIDIR
		if(isLtoR)
		{
			this->unreverseLineForBidi(tempRec,tempRec->data.lStart,tempRec->data.lEnd);
			REFORMAT_PARA_BIDI(tempRec,tempRec->data.lEnd);
		}
#endif 

		createLayoutLines(tempLine->data.runStart, tempRec->data.lEnd->data.runEnd, tempLine, tempRec, 1);

#ifdef ENABLE_BIDIR
		formatLineForBidi(tempRec, tempRec->data.lStart, tempRec->data.lEnd);
#endif 
		}
		else
		{
			tempLine->data.width = 0;
			
			tempRec->data.width = 0;
			tempRec->data.lEnd = tempRec->data.lStart;
			UPDATE_LLM_LINE(tempLine, tempLine->data.runStart);
			alignLineLayout(tempLine, tempRec, 0);
		}

		
		reIndexUniNodes(tempRec, tempLine->data.runStart, tempRec->data.lEnd->data.runEnd);

		
		if(tempRec->prev != NULL)
		{
			tempRec->data.uniStart = tempRec->prev->data.uniStart + tempRec->prev->data.pBreak->data.index + 1;
		}
	}

	
	for(;tempRec != this->rTail->next;tempRec = tempRec->next)
	{
		tempLine = tempRec->data.lStart;

		if(tempRec != this->rHead)
		{
			tempRec->data.index  = (uint16)(tempRec->prev->data.index + 1);
			tempRec->data.uniStart = tempRec->prev->data.uniStart + tempRec->prev->data.pBreak->data.index + 1;
			tempRec->data.lineStart = (uint16)(tempRec->prev->data.lineStart + tempRec->prev->data.lEnd->data.index + 1);
		}

		

	}

	
	reLocateLineNodes(firstRec->data.lStart, NULL);

}


void LLManager ::breakRecInternal(RunListNode * runNode,LineRecListNode * lRecord,RunListNode ** tRunNode,LineRecListNode ** tRecord)
{
	LineListNode * lineNode = runNode->data.line;
	UniListNode * uNode = NULL;
	UniListNode * uEnd  = NULL;
	UniListNode * uEndRec   = NULL;
	UniListNode * pBreakRec = NULL;

	uEnd = runNode->data.uEnd;


	this->locateRunNodes(runNode);

	for(uNode = runNode->data.uStart; (uNode->data.unicode != 0) && (uNode != uEnd->next); uNode = uNode->next)
	{
		if(LLM_IS_PARAGRAPH_SEPARATOR(uNode->data.unicode))
		{
			uEndRec    = uNode;
			pBreakRec  = uEndRec;

			if((uNode != runNode->data.uEnd) && (uNode->data.unicode == UNICODE_LINE_BREAK_CR) && (uNode->next->data.unicode == UNICODE_LINE_BREAK_LF))
			{
				uNode = uNode->next;
				pBreakRec = uNode;
			}

			
			LLM_AssureInternalState((pBreakRec != this->uTail), LLM_ERR_INTERNAL_BREAK_REC);
			if(pBreakRec->next->data.unicode == 0)
			{
				uNode = uNode->next;
				pBreakRec = uNode;

				
				if(uEndRec != runNode->data.uStart)
				{
					runNode->data.uEnd   = uEndRec->prev;
					runNode->data.gEnd   = uEndRec->prev->data.gLink;
#ifdef ENABLE_BIDIR
					runNode->data.dgEnd = runNode->data.gEnd;
#endif 

					if((lineNode == lRecord->data.lStart) && (runNode == lineNode->data.runStart))
					{
						lRecord->data.uStart = runNode->data.uStart;
					}
				}
				else
				{
					runNode->data.uStart = runNode->data.uEnd = uEndRec;
					runNode->data.gStart = runNode->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
					runNode->data.dgStart = runNode->data.dgEnd = NULL;
#endif 
				}

				lRecord->data.uEnd   = uEndRec;
				lRecord->data.pBreak = pBreakRec;

				goto JUST_RETURN;
			}

			
			if((runNode->data.uStart == uEndRec) && ((runNode->data.uEnd == pBreakRec) || ((pBreakRec->data.unicode == 0) && (runNode->data.uEnd->next == pBreakRec))))
			{
				LLM_AssureInternalState(((lineNode->data.runStart == runNode) && (lineNode->data.runEnd == runNode)), LLM_ERR_INTERNAL_BREAK_REC);
				runNode->data.uStart = runNode->data.uEnd = uEndRec;
				runNode->data.gStart = runNode->data.gEnd = NULL;
#ifdef ENABLE_BIDIR
				runNode->data.dgStart = runNode->prev->data.dgEnd = NULL;
#endif 
				lRecord->data.uStart = lRecord->data.uEnd = uEndRec;

				
				if(uEndRec != pBreakRec)
				{
					lRecord->data.pBreak = pBreakRec;
				}
				goto DO_NOTHING;
			}

			if(runNode->data.uStart == uEndRec)
			{
				uEndRec = runNode->data.uStart;

				if((runNode->data.uStart == uEndRec) && (runNode->data.uStart->next == pBreakRec))
				{
					pBreakRec = runNode->data.uStart->next;
				}

				runNode = this->breakRun(pBreakRec->next,runNode);

				runNode->prev->data.gStart = runNode->prev->data.gEnd = NULL;

#ifdef ENABLE_BIDIR
				runNode->prev->data.dgStart = runNode->prev->data.dgEnd = NULL;
#endif 
				
				LLM_AssureInternalState((runNode->prev->data.uStart == uEndRec), LLM_ERR_INTERNAL_BREAK_REC);
				runNode->prev->data.uEnd = uEndRec;
				runNode->prev->data.width = 0;

				
				if((runNode->prev == lineNode->data.runStart) && (lineNode != lRecord->data.lStart))
				{
					runNode = (RunListNode *)LLMDELETENODEL(runNode->prev, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);
					lineNode = lineNode->prev;
					goto NO_NEW_LINE;
				}

			}
			else if(pBreakRec != runNode->data.uEnd)
			{
				runNode = this->breakRun(pBreakRec->next,runNode);

				if(uEndRec != pBreakRec)
				{
					runNode->prev->data.uEnd = uEndRec->prev;
					runNode->prev->data.gEnd = uEndRec->prev->data.gLink;
				}
				else if(uEndRec == pBreakRec)
				{
					runNode->prev->data.uEnd = uEndRec->prev;
					runNode->prev->data.gEnd = uEndRec->prev->data.gLink;
				}

#ifdef ENABLE_BIDIR
				runNode->prev->data.dgEnd = uEndRec->prev->data.gLink;
#endif 
			}
			else
			{
				
				runNode->data.uEnd = uEndRec->prev;
				runNode->data.gEnd = uEndRec->prev->data.gLink;
#ifdef ENABLE_BIDIR
				runNode->data.dgEnd = uEndRec->prev->data.gLink;
#endif 

				lRecord->data.uEnd       = uEndRec;

				
				if(uEndRec != pBreakRec)
				{
					lRecord->data.pBreak     = pBreakRec;
				}
				lineNode->data.runEnd = runNode;
#ifdef ENABLE_BIDIR
				lineNode->data.dRunEnd = runNode;
#endif 
				goto DO_NOTHING;
			}


			LLMADDAFTERNODEL(lineNode, &this->lHead, &this->lTail, &lRecord->data.lStart, &lRecord->data.lEnd, this->lineListMemMan);
			this->numLineCount = (uint16)(this->numLineCount + 1);
			lineNode->next->data           = lineNode->data;
NO_NEW_LINE:
			LLMADDAFTERNODEL(lRecord, &this->rHead, &this->rTail, &this->rHead, &this->rTail, this->recListMemMan);

			lRecord->next->data            = lRecord->data;
			runNode->data.line             = lineNode->next;

			lineNode->data.runEnd  = runNode->prev;

			if(lRecord->data.uStart == lRecord->data.uEnd)
			{
				lRecord->data.lStart->data.runStart = lRecord->data.lStart->data.runEnd = runNode->prev;
				lRecord->data.uStart = runNode->prev->data.uStart;
				lRecord->data.lEnd = lRecord->data.lStart;
			}

			lRecord->data.lEnd     = lineNode;
			lRecord->data.uEnd     = uEndRec;
			lRecord->data.pBreak   = pBreakRec;

			lRecord->next->data.index        = (uint16)(lRecord->data.index + 1);
			lineNode->next->data.runStart    = runNode;
#ifdef ENABLE_BIDIR
			lineNode->data.dRunEnd = runNode->prev;
			lineNode->next->data.dRunStart = runNode;
#endif 
			lineNode->next->data.rec         = lRecord->next;
			lRecord->next->data.lStart       = lineNode->next;

			lRecord->next->data.uStart    = runNode->data.uStart;
			lRecord->next->data.lineStart = (uint16)(lRecord->data.lineStart + lRecord->data.lEnd->data.index + 1);

			
			if(lineNode->data.runStart->data.gStart == NULL)
			{
				lineNode->data.width = 0;
				lineNode->data.rec->data.width = 0;
			}

			lRecord  = lRecord->next;
			lineNode = lineNode->next;

			
			if(lineNode->data.runStart->data.gStart == NULL)
			{
				lineNode->data.width = 0;
				lineNode->data.rec->data.width = 0;
			}

		}

DO_NOTHING:
		if(uNode->data.unicode == 0)
		{
			break;
		}
	}

	
	if((uNode->data.unicode == 0))
	{
		

		if(this->runHead == this->runTail)
		{
			LLM_AssureInternalState((runNode == this->runHead), LLM_ERR_INTERNAL_BREAK_REC);
		}

		LLM_AssureInternalState((uNode->prev != NULL), LLM_ERR_INTERNAL_BREAK_REC);
		runNode->data.uEnd = uNode->prev;

		
		
		if(runNode == lRecord->data.lStart->data.runStart)
		{
			lRecord->data.uStart = runNode->data.uStart;
		}
	}

JUST_RETURN:

	*tRunNode = runNode;
	*tRecord  = lRecord;

}


void LLManager::deleteString(UniListNode * firstNode,RunListNode * firstRun,UniListNode * lastNode,
							 RunListNode * lastRun,UniListNode ** tUniNode,RunListNode ** tRunNode,LineRecListNode ** tRecord)
{
	GidListNode * gNode;
	GidListNode * iniGid = NULL;
	GidListNode * finGid = NULL;
	LineListNode * lineNode = NULL;
	RunListNode * tempRun  = NULL;
	UniListNode * tempNode = NULL;
	LineListNode * firstLine = NULL;
	LineListNode * lastLine  = NULL;
	LineRecListNode * iniRec = NULL;
	LineRecListNode * finRec = NULL;
	LineRecListNode * tempRec = NULL;
	UniListNode * prevNode;
	uint8 blankRunFlag = 0;
#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
#endif 
	UniListNode * tempUnode = NULL;
	int reorder = 1;

	while(!GET_SYLLABLE_END(lastNode))
	{
		lastNode = lastNode->next;
	}

	if(firstNode != firstRun->data.uStart)
	{
		firstRun = this->breakRun(firstNode,firstRun);
	}

	if((lastNode != lastRun->data.uEnd) && (lastNode != lastRun->data.uStart))
	{
		lastRun  = this->breakRun(lastNode->next,lastRun);
		lastRun = lastRun->prev;
	}

	firstLine = firstRun->data.line;
	iniRec = firstLine->data.rec;

	lastLine = lastRun->data.line;
	finRec   = lastLine->data.rec;

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	
	if((iniRec != finRec) && (finRec->data.alignment == LLMJustified) && (iniRec->data.alignment != LLMJustified))
	{
		reorder = 2;
	}
#endif 

#ifdef ENABLE_BIDIR
	CHECK_RECORD_L2R(iniRec,firstLine);
	if(((lastLine->data.isLtoR) && (finRec->data.embedLevel == 0)) || (finRec->data.embedLevel))
	{
		unreverseLineForBidi(finRec, finRec->data.lStart, finRec->data.lEnd);
	}
#endif 

	if(this->uHead == this->rTail->data.uEnd)
	{
		LLM_AssureInternalState((this->uTail == this->rTail->data.pBreak), LLM_ERR_INTERNAL_DELETE_STRING);
		return;
	}

	lineNode = firstRun->data.line;

	prevNode = firstNode->prev;

	if(firstRun->data.gStart == NULL)
	{
		blankRunFlag = 0x01;
	}

	if(lastRun->data.gStart == NULL)
	{
		blankRunFlag = (uint8)(blankRunFlag | 0x02);
	}

	if((prevNode == NULL) || (LLM_IS_PARAGRAPH_SEPARATOR(prevNode->data.unicode)))
	{
		prevNode = lastNode->next;
	}

	
	if((blankRunFlag == 0x003) && (firstRun == lastRun))
	{
		return;
	}

#ifdef ENABLE_SPACE_WRAP
	if(firstLine->data.spaceFlag)
	{
		this->unWrapSpace(firstLine);
	}
#endif 

	if((iniRec != finRec) && (finRec != NULL))
	{
		
		tempRec = iniRec->next;
		do
		{
			this->mergeRecords(iniRec->data.uEnd,iniRec,tempRec,&tempUnode,&tempRun,&iniRec,2);
			tempRec = iniRec->next;
		}while(tempRec != finRec->next);
	}

	
	finRec   = iniRec;

	
	if(iniRec->data.lStart != iniRec->data.lEnd)
	{
		if((firstRun == firstLine->data.runStart) && (firstLine != iniRec->data.lStart))
		{
			firstLine = firstLine->prev;
#ifdef ENABLE_SPACE_WRAP
			if(firstLine->data.spaceFlag)
			{
				this->unWrapSpace(firstLine);
			}
#endif 
		}
		else if((lastRun == lastLine->data.runEnd) && (lastLine != iniRec->data.lEnd) && (lastLine != this->lTail))
		{
			lastLine = lastLine->next;
		}

		
		if((firstLine != iniRec->data.lEnd) && (firstLine->next != NULL))
		{
			lineNode = firstLine->next;
			lastLine = iniRec->data.lEnd;

			do
			{
				
#ifdef ENABLE_SPACE_WRAP
					if(lineNode->data.spaceFlag)
					{
						this->unWrapSpace(lineNode);
					}
#endif 
				tempRun = lineNode->data.runStart;
				while(tempRun != lineNode->data.runEnd->next)
				{
					tempRun->data.line = firstLine;
					tempRun = tempRun->next;
				}
				firstLine->data.runEnd = lineNode->data.runEnd;
#ifdef ENABLE_BIDIR
				firstLine->data.dRunEnd = lineNode->data.runEnd;
#endif 
				lineNode = (LineListNode *)LLMDELETENODEL(lineNode, &lHead, &lTail, &iniRec->data.lStart, &iniRec->data.lEnd, this->lineListMemMan);
				this->numLineCount = (uint16)(this->numLineCount - 1);
			}while(lineNode != lastLine->next);
		}
	}
	else
	{
		
		RunListNode * tRun = NULL;
		if(iniRec != this->rTail)
		{
			tRun = iniRec->next->data.lStart->data.runStart;
		}

		tempRun = firstRun;
		while(tempRun != tRun)
		{
			tempRun->data.line = iniRec->data.lEnd;
			tempRun = tempRun->next;
		}
	}

	
	lastLine = firstLine;
	if((blankRunFlag & 0x01) == 0x01)
	{
		
		
		
		LLM_AssureInternalState((tempUnode != NULL), LLM_ERR_INTERNAL_DELETE_STRING);
		firstNode = tempUnode;
	}

	if((blankRunFlag & 0x02) == 0x02)
	{
		
		lastRun = firstLine->data.runEnd;
		lastNode = lastRun->data.uEnd;

		
		if((LLM_IS_PARAGRAPH_SEPARATOR(lastNode->data.unicode)) && (lastNode->prev != NULL) && ((blankRunFlag & 0x01) != 0x01) )
		{
			lastNode = lastNode->prev;
		}
	}

	
	if((firstRun->data.gStart != NULL))
	{
		getMappingInfoU(firstNode,firstLine->data.runStart->data.uStart, firstRun->data.uEnd,
						firstLine->data.runStart->data.gStart, firstRun->data.gEnd,
						&u1, &u2, &iniGid, &gNode
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	}
	else
	{
		iniGid = iniRec->data.uStart->data.gLink;
	}

	if(lastRun->data.gStart != NULL)
	{
		getMappingInfoU(lastNode,lastLine->data.runStart->data.uStart, lastRun->data.uEnd,
						lastLine->data.runStart->data.gStart, lastRun->data.gEnd,
						&u1, &u2, &gNode, &finGid
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));
	}
	else
	{
		if(finRec->data.uEnd == finRec->data.pBreak)
		{
			finGid = finRec->data.pBreak->data.gLink;
		}
		else
		{
			
			if(finRec->data.uEnd->next != finRec->data.pBreak)
			{
				finGid = finRec->data.uEnd->next->data.gLink;
			}
			else
			{
				finGid = finRec->data.uEnd->data.gLink;
			}
		}
	}

	
	if((firstNode != lastNode) || (blankRunFlag == 0))
	{
		
		while(iniGid != finGid->next)
		{
			LLM_DELETE_GID_NODE(iniGid, iniGid, &this->gHead, &this->gTail, NULL, NULL, this->gidListMemMan);
			this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
		}

		
		while(firstNode != lastNode->next)
		{
			
			if(firstNode == iniRec->data.uStart)
			{
				iniRec->data.uStart = firstNode->next;
			}

			if(firstNode == iniRec->data.uEnd)
			{
				iniRec->data.uEnd = iniRec->data.uStart;
			}

			firstNode = (UniListNode *)LLMDELETENODEL(firstNode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
			this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
		}
	}

	
	if((lastRun == lastLine->data.runEnd) && (firstRun == firstLine->data.runStart))
	{
		lastRun->data.gStart = lastRun->data.gEnd = NULL;
		lastRun->data.width = 0;

		lastRun->data.uStart = lastRun->data.uEnd = iniRec->data.uEnd;
		iniRec->data.uStart = lastRun->data.uStart;
		iniRec->data.uEnd = iniRec->data.uEnd;
		iniRec->data.pBreak = iniRec->data.pBreak;
	}
	else
	{
		lastRun = lastRun->next;
	}

	if(firstRun != lastRun)
	{
		lineNode = firstLine;
		for(tempRun = firstRun;(tempRun != lastRun) && (this->runHead != this->runTail);)
		{
#ifdef ENABLE_BIDIR
			if(tempRun->prev != NULL)
			{
				tempRun->prev->data.dNext = tempRun->next;
			}

			if(tempRun->next != NULL)
			{
				tempRun->next->data.dPrev = tempRun->prev;
			}
#endif 

#ifdef ENABLE_RUNDATA_CACHE
			checkAndDeleteRunDataListNode(tempRun->data.runDataPtr);
#endif 

			tempRun = (RunListNode *) LLMDELETENODEL(tempRun, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);
		}

		
#ifdef ENABLE_BIDIR
		lineNode->data.dRunStart = lineNode->data.runStart;
		lineNode->data.dRunEnd   = lineNode->data.runEnd;
#endif 

		if(tempRun != NULL)
		{
			lastRun = tempRun;

			
			if(tempRun == this->runHead)
			{
				tempRun->data.uStart->prev = NULL;
				if(tempRun->data.gStart != NULL)
				{
					tempRun->data.gStart->prev = NULL;
				}
				else
				{
					tempRun->data.uStart->data.gLink->prev = NULL;
				}
			}
		}
	}

	
	if((this->uHead == this->rTail->data.uEnd) ||
		((this->rTail->data.uEnd != this->rTail->data.pBreak) && (this->uHead == this->rTail->data.uEnd->next))
	  )
	{
		LLM_AssureInternalState((this->uTail == this->rTail->data.pBreak), LLM_ERR_INTERNAL_DELETE_STRING);

		if(this->uHead != this->uTail)
		{
			tempNode = this->uHead;
			do
			{
				tempNode = (UniListNode *)LLMDELETENODEL(tempNode, &this->uHead, &this->uTail, NULL, NULL, this->uniListMemMan);
				this->numUnicodeCount = (uint16)(this->numUnicodeCount - 1);
			}while(tempNode != this->uTail);
		}

		if(this->gHead != this->gTail)
		{
			iniGid = this->gHead;

			do
			{
				LLM_DELETE_GID_NODE(iniGid, iniGid, &this->gHead, &this->gTail, NULL, NULL, this->gidListMemMan);
				this->numGlyphCount = (uint16)(this->numGlyphCount - 1);
			}while(iniGid != this->gTail);
		}

		if(this->runHead != this->runTail)
		{
			LLMDELETENODEL(this->runTail, &this->runHead, &this->runTail, NULL, NULL, this->runListMemMan);
		}

		if(this->lHead != this->lTail)
		{
			LLMDELETENODEL(this->lTail, &this->lHead, &this->lTail, NULL, NULL, this->lineListMemMan);
			this->numLineCount = (uint16)(this->numLineCount - 1);
		}

		if(this->rHead != this->rTail)
		{
			LLMDELETENODEL(this->rTail, &this->rHead, &this->rTail, NULL, NULL, this->recListMemMan);
		}

		
		this->createEmptyState(0);
		prevNode = this->runHead->data.uStart;
		finRec = iniRec = this->rHead;
		firstLine = lastLine = this->lHead;
	}

	lineNode = iniRec->data.lStart;
	
	if((this->rHead != NULL) && (this->rHead->data.lStart->data.runStart != NULL))
	{
		LLM_AssureInternalState((this->runHead == this->rHead->data.lStart->data.runStart), LLM_ERR_INTERNAL_DELETE_STRING);
		this->uHead = this->rHead->data.lStart->data.runStart->data.uStart;
		this->gHead = this->rHead->data.lStart->data.runStart->data.gStart;

		if(this->gHead == NULL)
		{
			this->gHead = this->rHead->data.uEnd->data.gLink;
			LLM_AssureInternalState((this->gHead != NULL), LLM_ERR_INTERNAL_DELETE_STRING);
			LLM_AssureInternalState((this->gHead->prev == NULL), LLM_ERR_INTERNAL_DELETE_STRING);
		}
	}

	if(iniRec != this->rHead)
	{
		iniRec->data.index  = (uint16)(iniRec->prev->data.index + 1);
		iniRec->data.lineStart = (uint16)(iniRec->prev->data.lineStart + iniRec->prev->data.lEnd->data.index + 1);
	}
	else
	{
		iniRec->data.index  = 0;
	}

	LLM_AssureInternalState((lineNode->data.runStart != NULL), LLM_ERR_INTERNAL_DELETE_STRING);
	if(lineNode->data.runStart->data.gStart != NULL)
	{
		reIndexRecLines(iniRec);
		reLocateLineNodes(iniRec->data.lStart,iniRec->data.lEnd->next);
		reIndexUniNodes(iniRec, lineNode->data.runStart, iniRec->data.lEnd->data.runEnd);

#ifdef ENABLE_SPACE_WRAP
		if(lineNode->data.spaceFlag)
		{
			this->unWrapSpace(lineNode);
		}
#endif 

#ifdef ENABLE_BIDIR
		if(isLtoR)
		{
			REFORMAT_PARA_BIDI(iniRec,lineNode);
		}
#endif 

		createLayoutLines(lineNode->data.runStart, iniRec->data.lEnd->data.runEnd, lineNode, iniRec, reorder);

#ifdef ENABLE_BIDIR
		formatLineForBidi(iniRec, lineNode, iniRec->data.lEnd);
#endif 

	}
	else
	{
		lineNode->data.width = 0;
		iniRec->data.lEnd = iniRec->data.lStart;
		UPDATE_LLM_LINE(lineNode, lineNode->data.runStart);
		alignLineLayout(lineNode, iniRec, 0);
	}

	tempRec = iniRec->next;
	if(tempRec != NULL)
	{
		lineNode = tempRec->data.lStart;
		reLocateLineNodes(lineNode,NULL);
	}

	lineNode = iniRec->data.lStart;
	tempRun = lineNode->data.runStart;
	tempNode = tempRun->data.uStart;
	if(tempRun->data.gStart != NULL)
	{
		do
		{
			do
			{
				if(tempNode == prevNode)
				{
					*tRunNode = tempRun;
					goto LABEL_CALCULATE;
				}

				tempNode = tempNode->next;
			}while(tempNode != tempRun->data.uEnd->next);

			tempRun = tempRun->next;

		}while(tempRun != finRec->data.lEnd->data.runEnd->next);

		LLM_AssureInternalState(("Invalid Condition in deleteString" == NULL), LLM_ERR_INTERNAL_DELETE_STRING);
	}

LABEL_CALCULATE:
	*tRecord = iniRec;
	*tUniNode = tempNode;
	*tRunNode = tempRun;

}

#endif 

#ifdef ENABLE_SPACE_WRAP

void LLManager::unWrapSpace(LineListNode *lineNode)
{
	if(lineNode->data.spaceFlag)
	{
		LLM_AssureInternalState((lineNode->data.runStart->data.gStart != NULL), LLM_ERR_INTERNAL_UNWRAP_SPACE);
		RunListNode * runNode = lineNode->data.runEnd;
		GidListNode * gNode   = runNode->data.gEnd;
		GidListNode * endNode = lineNode->data.runStart->data.gStart->prev;

		
		if(RUN_DATA(runNode).fontID != this->curFontID)
		{
			this->selectFont(RUN_DATA(runNode).fontID);
			SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );
		}

		RESET_HF_AND_CACHEKEY();
		this->LLM_RENDER_GLYPH_INTERNALLY(gNode->data.gid, 0, 0);
#ifdef ENABLE_CHAR_TRANSFORMATION
		if((this->glyphTransMatType == 0x03))
		{
			
			fontInst.scaler->xAdvanceWidth16Dot16 = -fontInst.scaler->xAdvanceWidth16Dot16;
		} 
#endif 
		this->xAdvanceWidth = fontInst.scaler->xAdvanceWidth16Dot16;

#ifdef ENABLE_INTERCHAR_SPACING
		
		SET_INTERCHARSPACE_FROM_RUN( RUN_DATA(runNode) );
		this->xAdvanceWidth = this->xAdvanceWidth + GET_FIXED_INTERCHARSPACE(this->interCharSpace);
#endif 

		while((gNode != endNode) && IsSpace(gNode) && (gNode->data.aw == 0))
		{
			gNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(this->xAdvanceWidth);

			if((gNode == runNode->data.gStart) && (runNode != lineNode->data.runStart) && (IsSpace(gNode->prev)))
			{
				runNode = runNode->prev;
				SET_CUR_LAYOUT_PROPS_FROM_RUN( RUN_DATA(runNode) );
				this->LLM_RENDER_GLYPH_INTERNALLY(gNode->data.gid, 0, 0);
#ifdef ENABLE_CHAR_TRANSFORMATION
				if((this->glyphTransMatType == 0x03))
				{
					
					fontInst.scaler->xAdvanceWidth16Dot16 = -fontInst.scaler->xAdvanceWidth16Dot16;
				} 
#endif 
				this->xAdvanceWidth = fontInst.scaler->xAdvanceWidth16Dot16;
#ifdef ENABLE_INTERCHAR_SPACING
				
				SET_INTERCHARSPACE_FROM_RUN( RUN_DATA(runNode) );
				this->xAdvanceWidth = this->xAdvanceWidth + GET_FIXED_INTERCHARSPACE(this->interCharSpace);
#endif 
			}
			gNode = gNode->prev;
		}

		lineNode->data.spaceFlag = 0;
	}

}
#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_UNICODE_IMAGE_MAPPING

void LLManager::setUnicodeToImageMapping(LLMUnicodeImage * llmUnicodeImage,int imageIndex)
{
#ifdef ENABLE_GRACEFUL_HANDLING
	if(imageIndex > MAX_UNICODE_IMAGE_MAPPING)
	{
		this->errCode = LLM_ERR_INVALID_INPUT_IMAGE_INDEX;
		return;
	}
#else
	LLM_AssureInternalState((imageIndex <= MAX_UNICODE_IMAGE_MAPPING), LLM_ERR_INTERNAL_SET_UNICODE_IMAGE_MAP);
#endif 

	this->llmUnicodeImage = llmUnicodeImage;
	this->unicodeImageIndex = (uint16)imageIndex;

}

void LLManager::unWrapImage(RunListNode * currRun,RunListNode * runNode,uint8 isBefore,RunListNode ** tRunNode)
{
	UniListNode * uNode = runNode->data.uStart;
	UniListNode * lNode = runNode->data.uEnd;
	LineListNode * lineNode = runNode->data.line;
	GidListNode * gNode;
	uint8 isFirst = 0;

	
	
	if((uNode != lineNode->data.rec->data.uStart) && (runNode->prev != NULL) && (runNode->prev->data.gStart != NULL))
	{
		gNode = runNode->prev->data.gEnd;
	}
	else
	{
		gNode = lNode->next->data.gLink;
		isFirst = 1;
	}
	this->deleteGids(runNode->data.uStart,runNode->data.uEnd,runNode);

	RESET_HF_AND_CACHEKEY();

	do
	{
		
		if(isFirst != 1)
		{
			LLM_ADD_AFTER_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
		}
		else
		{
			LLM_ADD_BEFORE_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
			isFirst = 0;
		}
		this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

		uNode->data.gLink = gNode;
		gNode->data.uLink = uNode;

		
		gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);
		this->LLM_RENDER_GLYPH_INTERNALLY(gNode->data.gid, 0, 0);

		gNode->data.width = (uint16)fontInst.scaler->width;
		gNode->data.fLeft = (int16)(fontInst.scaler->fLeft26Dot6 >> 6);
		gNode->data.height = (uint16)fontInst.scaler->height;
		gNode->data.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
		gNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);

		gNode->data.gsubTags = NULL;
		gNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
		gNode->data.relData = LpBase;
#endif 

		uNode = uNode->next;

	} while(uNode != lNode->next);

	runNode->data.imageIndex = 0xFFFF;
	runNode->data.objType    = 0;

	
	uNode = runNode->data.uStart;
	while(uNode != lNode->next)
	{
		uNode->data.syllFlags = 0x03;
		uNode = uNode->next;
	}

	if(currRun != NULL)
	{
		if(isBefore)
		{
			currRun->data.uEnd = runNode->data.uEnd;
			currRun->data.gEnd = runNode->data.gEnd;
			LLMDELETENODEL(runNode, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd,
				this->runListMemMan);
			(* tRunNode) = currRun;
		}
		else
		{
			runNode->data.uEnd = currRun->data.uEnd;
			runNode->data.gEnd = currRun->data.gEnd;
			LLMDELETENODEL(currRun, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd,
				this->runListMemMan);
			(* tRunNode) = runNode;
		}
	}
	else
	{
		
		if((runNode->prev != NULL) && (runNode != lineNode->data.runStart) && (compareRuns(runNode->prev,runNode)))
		{
			runNode->prev->data.uEnd = runNode->data.uEnd;
			runNode->prev->data.gEnd = runNode->data.gEnd;
			LLMDELETENODEL(runNode, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd,
				this->runListMemMan);
			(* tRunNode) = runNode->prev;
		}
	}
#ifdef ENABLE_BIDIR
		runNode->data.dgEnd = runNode->data.gEnd;
#endif 
}


uint8 LLManager::searchUnicodeImageMapping(UniListNode * uNode,RunListNode ** runNode,RunListNode ** finalRun,
										   GidListNode **cNode)
{
	uint8 index = 0;
	uint16 mapCount = 0;
	uint8 i = 0;
	UniListNode * tmpNodeU = uNode;
	RunListNode * tmpNodeR = (*runNode);
	RunListNode * baseNodeR = NULL;

	UniListNode * startNode = NULL;
	UniListNode * endNode = NULL;

	for(index = 0;index < this->unicodeImageIndex;index++)
	{
		mapCount = this->llmUnicodeImage[index].mapCount;

		
		if((this->unicodeImageIndex == 1) && (this->llmUnicodeImage[index].unicode[0] != tmpNodeU->data.unicode))
		{
			return (uint8)(-1);
		}

		for(i = 0;(i < mapCount) && (tmpNodeU != tmpNodeR->data.uEnd->next);i++, tmpNodeU = tmpNodeU->next)
		{
			if(this->llmUnicodeImage[index].unicode[i] == tmpNodeU->data.unicode)
			{
				if((i == (mapCount - 1)) && (startNode != NULL))
				{
					endNode = tmpNodeU;
					goto MATCH_FOUND;
				}
				
				else if(i == 0)
				{
					startNode = tmpNodeU;
					endNode = tmpNodeU;

					
					if(mapCount == 1)
					{
						goto MATCH_FOUND;
					}
				}
			}
			else
			{
				
				startNode = NULL;
				endNode   = NULL;
			}
		}

		
		tmpNodeU  = uNode;
		startNode = NULL;
		endNode   = NULL;

	}

MATCH_FOUND:
	if((index < this->unicodeImageIndex) ||
		((mapCount == 1) && (startNode != NULL))
	   )
	{
		(*finalRun) = tmpNodeR;
		if(startNode != tmpNodeR->data.uStart)
		{
			tmpNodeR = this->breakRun(startNode,tmpNodeR);
			(*finalRun) = tmpNodeR;
		}

		if(endNode != tmpNodeR->data.uEnd)
		{
			tmpNodeR = this->breakRun(endNode->next,tmpNodeR);
			(*finalRun) = tmpNodeR->prev;
		}

		baseNodeR = (*finalRun);
		LLMGid gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, 0x0039);
		createPlaceHolder(&this->placeHolder, baseNodeR->data.uStart, baseNodeR->data.uEnd,
			              &baseNodeR->data.gStart, &baseNodeR->data.gEnd);
		placeHolder.cNode = baseNodeR->data.gStart;
		this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;

		replaceNumGlyphByOne(&this->placeHolder,gid,mapCount);
		this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

		
#ifdef ENABLE_BIDIR
		baseNodeR->data.dgEnd = baseNodeR->data.gEnd;
		baseNodeR->data.dgStart = baseNodeR->data.gStart;
#endif 

		startNode->data.syllFlags = 0x01;

		if(startNode != endNode)
		{
			tmpNodeU = startNode->next;
			while(tmpNodeU != endNode)
			{
				tmpNodeU->data.syllFlags = 0x00;
				tmpNodeU = tmpNodeU->next;
			}
		}

		if(endNode != startNode)
		{
			endNode->data.syllFlags = 0x02;
		}
		else
		{
			endNode->data.syllFlags = (uint16)(endNode->data.syllFlags | 0x02);
		}

		
		if((*runNode) == (*finalRun)->prev)
		{
			(*runNode) = (*finalRun)->prev;
		}
		else
		{
			(*runNode) = (*finalRun);
		}

		(*cNode) = (*finalRun)->data.gEnd;
		return index;
	}

	(*finalRun) = NULL;
	(*cNode)    = NULL;
	return (uint8)(-1);

}

#endif 
#endif 

#if (defined ENABLE_BIDIR) || (defined ENABLE_DYNAMIC_RUNCHANGE)
RunListNode *
LLManager::breakRun(UniListNode * uStart, RunListNode * runNode)
{
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;

	LineListNode * lineNode;
	LLM_AssureInternalState((runNode != NULL), LLM_ERR_INTERNAL_BREAK_RUN);

	lineNode = runNode->data.line;

	if((uStart == runNode->data.uStart) || (runNode->data.gStart == NULL))
	{
		return runNode;
	}
	else
	{

		LLMADDAFTERNODEL(runNode, &this->runHead, &this->runTail, &lineNode->data.runStart, &lineNode->data.runEnd, this->runListMemMan);

		LLM_COPY_OBJECT(runNode->next->data, runNode->data);

#ifdef ENABLE_RUNDATA_CACHE
		runNode->data.runDataPtr->data.numRuns++;
#endif 

#ifdef ENABLE_ANCHOR_RUN
		runNode->next->data.deltaX = 0;
#endif 

		
		if(LLM_GET_HAS_EXTENDER(runNode))
		{
			LLM_AssureInternalState((LLM_GET_HAS_EXTENDER(runNode->next)), LLM_ERR_INTERNAL_BREAK_RUN);
			LLM_UNSET_HAS_EXTENDER(runNode);
		}

		getMappingInfoU(uStart,lineNode->data.runStart->data.uStart, runNode->data.uEnd,
						lineNode->data.runStart->data.gStart, runNode->data.gEnd,
						&u1, &u2, &g1, &g2
						INCLUDE_ARG_GRACEFULLY(&this->llmEnv));

		
		runNode->data.uEnd = u1->prev;
		runNode->data.gEnd = g1->prev;

		runNode->next->data.uStart = u1;
		runNode->next->data.gStart = g1;

#ifdef ENABLE_BIDIR
		runNode->data.dNext = runNode->next;
		runNode->data.dPrev = runNode->prev;

		runNode->next->data.dgStart = g1;
		runNode->data.dgEnd         = g1->prev;

		runNode->data.gEnd->data.dNext = runNode->data.gEnd->next;
		runNode->data.dgEnd->data.dNext = runNode->data.gEnd->next;

		runNode->next->data.gStart->data.dPrev = runNode->next->data.gStart->prev;
		runNode->next->data.dgStart->data.dPrev = runNode->next->data.gStart->prev;
#endif 

		runNode = runNode->next;
#ifdef ENABLE_BIDIR
		lineNode->data.dRunEnd = lineNode->data.runEnd;

		
		runNode->data.dNext = runNode->next;
		runNode->data.dPrev = runNode->prev;
#endif 

		return runNode;
	}
}


void
LLManager::locateRunNodes( RunListNode * runNode)
{
	if(runNode->data.gStart != NULL)
	{

		GidListNode * cNode = runNode->data.gStart;
		GidListNode * pEnd = runNode->data.gEnd->next;
		RunData * runDataPtr = &( RUN_DATA(runNode) );
#ifdef ENABLE_OTF
		ReposData * rData;
		
		int16 xDisp = 0;
		int16 yDisp = 0;
		int16 deltaShift;
#endif 
#ifdef ENABLE_AUTO_KERNING
		int16 xKern;
		int16 yKern;
		F16Dot16 xKern16Dot16;
		F16Dot16 yKern16Dot16;
#endif 
#ifdef ENABLE_TAB_PROCESSING
#ifdef ENABLE_TABSTOP
		uint16 tabIndex = 0;
#endif 
#endif 
#ifdef ENABLE_SPACE_WRAP
		uint8 spaceFlag = 0;
		if(runNode->data.line != NULL)
		{
			spaceFlag = runNode->data.line->data.spaceFlag;
		}
#endif 

		if(this->curFontID != runDataPtr->fontID)
		{
			selectFont(runDataPtr->fontID);
		}

		if(this->fontSize != runDataPtr->size)
		{
			LLM_SET_SIZE_FROM_RUN(runDataPtr->size);
		}

#ifndef ENABLE_TINY_PROFILE
		RESET_FILTER();
		if(this->fontStyle != runDataPtr->LLM_RUN_STYLE)
		{
			this->setStyleVector((LLMFontStyle)runDataPtr->LLM_RUN_STYLE);
		}
#endif 

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_INTERCHAR_SPACING)
		this->interCharSpace = runDataPtr->interCharSpace;
#endif 

#ifdef ENABLE_CUSTOMRUN
		if(runNode->data.objType == 0)
#endif 
		{

			do
			{
				
#ifdef ENABLE_RUNTIME_METRICSCHECK
				
				if((cNode->data.uLink != NULL) && (LLM_IS_PARAGRAPH_SEPARATOR(cNode->data.uLink->data.unicode)))
				{
					goto LOCATE_NEXT_GLYPH;
				}
#endif 
				
#ifdef ENABLE_SPACE_WRAP
				if( (spaceFlag == 0) || ((!IsSpace(cNode)) && (cNode->data.aw != 0)))
#endif 
				{
					SET_HF_AND_CACHEKEY(cNode->data.rData);

					
					LLM_RENDER_GLYPH_INTERNALLY(cNode->data.gid, 0, 0);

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
								
								fontInst.scaler->xAdvanceWidth16Dot16 =  ( (fontInst.scaler->width + ((fontInst.scaler->width * this->widthTransRatio)/100) ) << 16);
							} 
							fontInst.scaler->fLeft26Dot6 = 0;
						} 
#endif 

#ifdef ENABLE_AUTO_KERNING
					
					if(this->enableAutoKerning && (cNode->next != NULL))
					{
						GetSfntClassKernValue(this->fontInst.font, cNode->data.gid, cNode->next->data.gid, &xKern, &yKern);

						T2K_TransformXFunits(this->fontInst.scaler, xKern, &xKern16Dot16, &yKern16Dot16);

						fontInst.scaler->xAdvanceWidth16Dot16 = fontInst.scaler->xAdvanceWidth16Dot16 + xKern16Dot16;
					}
#endif 

					
					

#ifdef ENABLE_INTERCHAR_SPACING
					if(this->interCharSpace != 0)
					{
						getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);

						if((cNode == g2) && GET_SYLLABLE_END(u2) )
						{
							fontInst.scaler->xAdvanceWidth16Dot16 = fontInst.scaler->xAdvanceWidth16Dot16 + GET_FIXED_INTERCHARSPACE(this->interCharSpace);

							if(fontInst.scaler->xAdvanceWidth16Dot16 < 0)
							{
								fontInst.scaler->xAdvanceWidth16Dot16 = 0;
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

#ifdef ENABLE_TAB_PROCESSING
						
						if((cNode->data.uLink != NULL) && (cNode->data.uLink->data.unicode == UNICODE_TAB))
						{
							getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);

							if((u1 == u2) && (g1 == g2) && (u1->data.unicode == UNICODE_TAB))
							{
								if(this->curFontID != runDataPtr->fontID)
								{
									this->selectFont(runDataPtr->fontID);
								}
#ifndef ENABLE_TABSTOP
								cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(getTabAdvanceWidth(cNode, runNode, (cNode->data.x << 16))));
#else
								cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(getTabAdvanceWidth(cNode, runNode, (cNode->data.x << 16), &tabIndex)));
#endif 
							}
						}
						else
#endif 
						{
							cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
#ifdef ENABLE_RUNTIME_METRICSCHECK
							
							if(fontInst.scaler->xAdvanceWidth16Dot16 < 0)
							{
								cNode->data.aw = (LLM_AW_TYPE)(LLM_GNODE_SET_AW_FROM_REAL(cNode->data.width << 16));
							}
#endif 
						}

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
							cNode->data.ascent = (uint16)(fontInst.scaler->fTop26Dot6 >> 6);
						}
#ifdef ENABLE_MANUAL_POSITIONING
					}
					else
					{
						
						reposNodeMetrics(cNode, runNode);

#ifdef ENABLE_INTERCHAR_SPACING
						
						if((this->interCharSpace != 0) && (cNode == g2) && GET_SYLLABLE_END(u2))
						{
							cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(fontInst.scaler->xAdvanceWidth16Dot16);
						}
#endif 
					}
#endif 

#ifdef ENABLE_OTF
					

					
					getMappingInfoG(cNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart, runNode->data.gEnd, &u1, &u2, &g1, &g2);
					if( (cNode == g1) && (GET_SYLLABLE_START(u1)))
					{
						xDisp = 0;
						yDisp = 0;
					}

					if((this->fontInst.isOTF OR_IS_PANO_OTF_PRESENT) && (cNode->data.rData != NULL))
					{
						rData = cNode->data.rData;

						if(rData->type == 1)
						{
							SET_HF_AND_CACHEKEY(rData);

							
							LLM_RENDER_GLYPH_INTERNALLY(rData->glyphID, 0, 0);

							
#ifdef ENABLE_BIDIR
							if(cNode->data.bLevel == 0x00)
#endif 
							{
								deltaShift = (int16)(RealPoint(0x8000 - fontInst.scaler->xAdvanceWidth16Dot16 + rData->xPos - rData->xAdvance));
								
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

						
						if(rData->isAbsolute == 0)
						{
							cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(( (LLM_GNODE_GET_AW_REAL(cNode->data.aw)) + LLM_GNODE_GET_AW_REAL(rData->xAdvance)));
						}
						else if(rData->isAbsolute == 1)
						{
							cNode->data.aw = (LLM_AW_TYPE)LLM_GNODE_SET_AW_FROM_REAL(rData->xAdvance);
						}
					}
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
					cNode->data.ascent = (uint16)(cNode->data.ascent + runDataPtr->deltaY);
#endif 
				}
#ifdef ENABLE_RUNTIME_METRICSCHECK
LOCATE_NEXT_GLYPH:
#endif 
				cNode = cNode->next;

			} while(cNode != pEnd);
		}
	}

}
#endif 

#ifdef ENABLE_BIDIR
void LLManager::unreverseLineForBidi(LineRecListNode *recNode, LineListNode * lStart, LineListNode * lEnd)
{
	register GidListNode * gNode;
	register GidListNode * gEnd;
	register LineListNode * lNode = lStart;
	register RunListNode * tmpRun;
	register RunListNode * lRun;

	UNUSED(recNode);

	do
	{
		lNode->data.dRunStart = lNode->data.runStart;
		lNode->data.dRunEnd = lNode->data.runEnd;

		tmpRun = lNode->data.runStart;
		lRun = lNode->data.runEnd;

		tmpRun->data.dPrev = NULL;
		lRun->data.dNext = NULL;
		lRun = lRun->next;

		
		if(lNode->data.isLtoR == 1)
		{
			lNode->data.isLtoR = 0;

			do
			{
				tmpRun->data.dNext = tmpRun->next;
				tmpRun->data.dPrev = tmpRun->prev;

				
				tmpRun->data.dgStart = tmpRun->data.gStart;
				tmpRun->data.dgEnd = tmpRun->data.gEnd;
				tmpRun = tmpRun->next;

			}while(tmpRun != lRun);

		}

		lNode =lNode->next;

	} while(lNode != lEnd->next);

	
	gNode = lStart->data.runStart->data.gStart;
	if(gNode != NULL)
	{
		
		gEnd  = lEnd->data.runEnd->data.gEnd;

		if(gEnd != NULL)
		{
			gEnd = gEnd->next;
		}

		do
		{
			gNode->data.dNext = gNode->next;
			gNode->data.dPrev = gNode->prev;

			gNode = gNode->next;

		}while(gNode != gEnd);
	}

}

void LLManager::assignNodeToRunByLevel(LineListNode * lNode)
{
	uint8 oldLevel = 0;
	register RunListNode * runNode = lNode->data.runStart;
	register GidListNode * gNode = runNode->data.gStart;
	register GidListNode * endgNode = lNode->data.runEnd->data.gEnd->next;
	register RunListNode * lastRun = lNode->data.runEnd->next;

	if(gNode != NULL)
	{
		oldLevel = gNode->data.bLevel;
		
		while((gNode != endgNode) && (runNode != lastRun))
		{
			if((oldLevel != gNode->data.bLevel) && (runNode->data.gStart != runNode->data.gEnd))
			{
				if(gNode != runNode->data.gStart)
			{
				getMappingInfoG(gNode, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart,
					runNode->data.gEnd, &u1, &u2, &g1, &g2);
				runNode = this->breakRun(u1,runNode);
				oldLevel = gNode->data.bLevel;
				}
				else
				{
					getMappingInfoG(gNode->next, runNode->data.uStart, runNode->data.uEnd, runNode->data.gStart,
						runNode->data.gEnd, &u1, &u2, &g1, &g2);
					runNode = this->breakRun(u1,runNode);
					oldLevel = gNode->data.bLevel;
				}
			}

			
			if(gNode == runNode->data.gEnd)
			{
				runNode = runNode->next;

				if(runNode != NULL)
				{
					oldLevel = RUN_DATA(runNode).bLevel;
					gNode = runNode->data.gStart;
				}
				else
				{
					gNode = gNode->next;
				}
			}
			else
			{
				gNode = gNode->next;
			}
		}
	}
}
#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifdef ENABLE_AVOID_RECTS
LLMAvoidRectHandle LLManager::insertAvoidRect(int xCo, int yCo, uint16 width, uint16 height)
{
	LLMAvoidRect * node;

	if(this->avHead == NULL)
	{
		node = (LLMAvoidRect *)LLMADDNODEL(&this->avHead, &this->avTail, this->avoidRectMemMan);
	}
	else
	{
		node = this->avHead;
		while((node->next != NULL) && (yCo > node->data.yCo))
		{
			
			if((node->data.xCo == xCo) && (node->data.yCo == yCo) && (node->data.height == height) && (node->data.width == width))
			{
				return NULL;
			}
			node = node->next;
		}

		if(( (yCo > node->data.yCo) && (node->next == NULL) ) ||
			( (yCo == node->data.yCo) && (xCo > node->data.xCo) ) )
		{
			node = (LLMAvoidRect *)LLMADDAFTERNODEL(node,&this->avHead,&this->avTail,&this->avHead,&this->avTail,this->avoidRectMemMan);
		}
		else
		{
			node = (LLMAvoidRect *)LLMADDBEFORENODEL(node,&this->avHead,&this->avTail,&this->avHead,&this->avTail,this->avoidRectMemMan);
		}
	}

	if(yCo < this->yMinAvRect)
	{
		this->yMinAvRect = yCo;
		this->yMinHeightRect = height;
	}

	node->data.xCo = xCo;
	node->data.yCo = yCo;
	node->data.width = width;
	node->data.height = height;

	return (LLMAvoidRectHandle) node;

}

void LLManager::deleteAvoidRect(LLMAvoidRectHandle avHandle)
{
	LLMAvoidRect * tmpNode = (LLMAvoidRect *)avHandle;
	int yCo = 0;
	uint16 height = 0;

	yCo = tmpNode->data.yCo;
	height = tmpNode->data.height;

	if(yCo < this->yMinAvRect)
	{
		this->yMinAvRect = yCo;
		this->yMinHeightRect = height;
	}

	LLMDELETENODEL(tmpNode, &this->avHead, &this->avTail, NULL, NULL, this->avoidRectMemMan);
}


void LLManager::clearAvoidRects()
{
	this->avHead = this->avTail = NULL;
	resetMemMan(this->avoidRectMemMan INCLUDE_ARG_GRACEFULLY(&this->errCode));
}


void LLManager::updateLayout()
{
	LineRecListNode * iniRec = this->rHead;
	LLMAvoidRect * tmpRect = this->avHead;
	LineListNode * lStart = iniRec->data.lStart;
	LineListNode * lEnd   = iniRec->data.lEnd;
	uint32 iniBaseY = lEnd->data.baseY - lEnd->data.ascent + lEnd->data.height;
	uint16 avTmpCount = 0;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
	LineListNode * tmpLine = NULL;
#endif 

	
	uint32 yMin = 0;
	uint32 yMax = 0;

	iniRec = this->rHead;

	if((tmpRect != NULL) && (iniRec != NULL))
	{
		LLM_ParentAPISetjmp();

		
		LLM_IncNumAPIsInJumpBuf();

		while(iniRec != NULL)
		{
			lStart = iniRec->data.lStart;
			lEnd   = iniRec->data.lEnd;

			while(lStart != lEnd->next)
			{
				yMin = lStart->data.baseY - lStart->data.ascent;
				yMax = lStart->data.baseY + (lStart->data.height - lStart->data.ascent);

				if( ( ((int)yMin >= this->yMinAvRect) && ((int)yMin <= (this->yMinAvRect + this->yMinHeightRect) ) ) ||
					( (this->yMinAvRect >= (int)yMin) && ((int)yMax >= (this->yMinAvRect + this->yMinHeightRect) ) ) ||
					( (this->yMinAvRect >= (int)yMin) && ((int)yMax >= this->yMinAvRect ) && ((int)yMax < (this->yMinAvRect + this->yMinHeightRect) ) ) )
				{
					
					iniBaseY = lEnd->data.baseY - lEnd->data.ascent + lEnd->data.height;
					goto APPLY_AVOID_RECT;
				}
				lStart = lStart->next;
			}
			iniRec  = iniRec->next;
		}

APPLY_AVOID_RECT:
		if(iniRec != NULL)
		{
			this->yMinAvRect = 0xFFFF;
			this->yMinHeightRect = 0;

			tmpRect = this->avHead;
			while(tmpRect != NULL)
			{
				avTmpCount++;
				tmpRect = tmpRect->next;
			}

			if(this->avoidRectCount < avTmpCount)
			{
				this->avoidRectCount = (uint16)(this->avoidRectCount + (this->avoidRectCount >> 1));
				this->rectPtrArray = (void **)tsi_ReAllocMem(this->clistMemObject, this->rectPtrArray, (sizeof(void *) * this->avoidRectCount));
			}

			if(lStart->data.runStart->data.gStart != NULL)
			{
#ifdef ENABLE_SPACE_WRAP
				if(lStart->data.spaceFlag)
				{
					this->unWrapSpace(lStart);
				}
#endif 

#ifdef ENABLE_BIDIR
				tmpLine = lStart;
				do
				{
					isLtoR |= tmpLine->data.isLtoR;
					tmpLine = tmpLine->next;
				}while(tmpLine != lEnd->next);

				if(isLtoR)
				{
					this->unreverseLineForBidi(iniRec, lStart, iniRec->data.lEnd);
				}
#endif 

				lEnd = this->createLayoutLines(lStart->data.runStart, iniRec->data.lEnd->data.runEnd, lStart, iniRec, 1);

#ifdef ENABLE_BIDIR
				this->formatLineForBidi(iniRec, lStart, iniRec->data.lEnd, 0);
#endif 

				if((lEnd != this->lTail) &&
					((lStart != lEnd) || (iniBaseY != (iniRec->data.lEnd->data.baseY - iniRec->data.lEnd->data.ascent + iniRec->data.lEnd->data.height))))
				{

					lStart = lEnd->next;
					this->reLocateLineNodes(lStart, NULL);
				}
			}

			this->updateRecordForAvoidRects(iniRec);

			iniRec = iniRec->next;
			while(iniRec != NULL)
			{
				iniRec->data.lineStart = (uint16)(iniRec->prev->data.lineStart + iniRec->prev->data.lEnd->data.index + 1);
				iniRec = iniRec->next;
			}
		}

		LLM_DecNumAPIsInJumpBuf();

		LLM_AfterLongjmpEmptyState();
	}
}

void LLManager::setAvoidRectExtender(LLMLineExtender avExtender)
{
	if( (avExtender != LLMWordExtender) && (avExtender != LLMNoExtender) )
	{
		this->avExtender = LLMNoExtender;
	}
	else
	{
		this->avExtender = avExtender;
	}
}

LLMAvoidRect * LLManager::getStartRectNode(uint32 baseY, uint16 ascent, uint16 height)
{
	uint16 decent = (uint16)(height - ascent);
	LLMAvoidRect * startNode = NULL;
	LLMAvoidRect * node = this->avHead;
	uint16 dist1 = 0;
	uint16 dist2 = 0;

	if(ascent < this->maxAscent)
	{
		ascent = this->maxAscent;
	}

	while(node != NULL)
	{
		
		if( ( (node->data.yCo <= (int)baseY) && ((int)(node->data.yCo + node->data.height) >= (int)(baseY - ascent)) ) ||
			( (node->data.yCo > (int)baseY) && ((int)(baseY + decent) >= node->data.yCo)) )
		{
			if(startNode != NULL)
			{
				dist1 = (startNode->data.yCo > (int)(baseY) )? (uint16)(startNode->data.yCo - (baseY)) : (uint16)( (baseY) - startNode->data.yCo);
				dist2 = (node->data.yCo > (int)(baseY) )? (uint16)(node->data.yCo - (baseY)) : (uint16)( (baseY) - node->data.yCo);
			}

			if( (startNode == NULL) ||
				( (node != startNode) && (node->data.xCo < startNode->data.xCo) && (dist2 < dist1) ) )
			{
				startNode = node;
			}
		}
		node = node->next;
	}

	return startNode;
}

uint8 LLManager::sortByRectsByX(LLMAvoidRect * sNode)
{
	LLMAvoidRect * currNode = sNode;
	LLMAvoidRect * node = this->avHead;
	int id = 0;
	int i = 0;
	int j = 0;
	uint8 flag = 0;
	void * tmp = NULL;
	uint8 sortFlag = 0;
	this->rectPtrArray[0] = NULL;

	while(node != NULL)
	{
		if( (node != currNode) &&
			((node->data.xCo + node->data.width) > (currNode->data.xCo + currNode->data.width)) )
		{
			rectPtrArray[id++] = (LLMAvoidRectHandle)node;
			sortFlag = 1;
		}
		node = node->next;
	}
	this->rectPtrArray[id] = NULL;

	
	if(id > 1)
	{
		for(i = 0; i < id; i++)
		{
			for(j = 0; j < (id - 1); j++)
			{
				if( ((LLMAvoidRect *)rectPtrArray[j])->data.xCo > ((LLMAvoidRect *)rectPtrArray[j + 1])->data.xCo )
				{
					tmp = rectPtrArray[j];
					rectPtrArray[j] = rectPtrArray[j + 1];
					rectPtrArray[j + 1] = tmp;

					flag = 1;
				}
			}
			if(!flag)
			{
				break;
			}
			flag = 0;
		}
	}

	return sortFlag;
}

uint16 LLManager::getNextPossibleX(uint32 xCo, uint32 yCo, GidListNode * gNode, LLMAvoidRect * sNode, uint32 * deltaBaseY)
{
	uint16 finalWidth = 0;
	LLMAvoidRect * tmpNode = NULL;
	uint16 yMax = 0;
	uint32 newX = 0;
	uint32 newY = 0;
	uint16 diffCo = 0;
	uint16 extraWidth = 0;
	uint32 posY = yCo;
	int16 fLeft = gNode->data.fLeft;
	int avIndex = 0;

	if(sNode == NULL)
	{
		return 0;
	}

	
	if(deltaBaseY != NULL)
	{
		(* deltaBaseY) = 0;
	}

	tmpNode = this->avHead;
	if(fLeft < 0)
	{
		fLeft = (int16)-fLeft;
	}

	
	yCo = yCo + (gNode->data.height - gNode->data.ascent);
	newY = (gNode->data.height - gNode->data.ascent);

	newX = xCo + this->startX;
	if(gNode->data.aw >= gNode->data.width)
	{
		extraWidth = LLM_GNODE_GET_AW_DEVICE(gNode->data.aw);
	}
	else
	{
		extraWidth = gNode->data.width;
	}

	
	if(gNode->data.ascent < 0)
	{
		yCo = yCo - gNode->data.ascent;
	}
	else
	{
		posY = posY - gNode->data.ascent;
	}

	tmpNode = sNode;

	
	if(finalWidth != 0)
	{
		newX = newX + this->startX;
		finalWidth = (uint16)(finalWidth + this->startX);
		xCo = newX;
		diffCo = 0;
	}

	while(tmpNode != NULL)
	{
		if(((int)yCo > tmpNode->data.yCo) && ((int)(yCo - gNode->data.ascent - newY) < (tmpNode->data.yCo + tmpNode->data.height)))
		{
			if(	( ((int)newX >= tmpNode->data.xCo) && ((int)newX <= (tmpNode->data.xCo + tmpNode->data.width)) ) ||
				(((int)(newX + extraWidth) > tmpNode->data.xCo) && ((int)(newX + extraWidth) <= (tmpNode->data.xCo + tmpNode->data.width)) ) ||
				( ((int)newX <= tmpNode->data.xCo) && ( (int)(newX + extraWidth) >= (tmpNode->data.xCo + tmpNode->data.width)) ) )
			{
				if(diffCo == 0)
				{
					
					if((int)newX > tmpNode->data.xCo)
					{
						diffCo = (uint16)(newX - tmpNode->data.xCo);
						finalWidth = (uint16)(finalWidth + (tmpNode->data.width - diffCo) + 1 + fLeft);
						newX = newX + (tmpNode->data.width - diffCo) + 1 + fLeft;
					}
					else if((int)(newX + extraWidth) > tmpNode->data.xCo)
					{
						diffCo = (uint16)(tmpNode->data.xCo - newX);
						finalWidth = (uint16)(finalWidth + tmpNode->data.width + diffCo + 1 + fLeft);
						newX = newX + tmpNode->data.width + diffCo + 1 + fLeft;
					}
					else if((int)newX <= tmpNode->data.xCo)
					{
						newX = newX + tmpNode->data.xCo + tmpNode->data.width + 1 + fLeft;
					}
				}
				else
				{
					finalWidth = (uint16)(finalWidth + (uint16)((tmpNode->data.xCo + tmpNode->data.width) - newX));
					newX = newX + ((tmpNode->data.xCo + tmpNode->data.width) - newX) + fLeft;
				}

				if(yMax < (tmpNode->data.yCo + tmpNode->data.height))
				{
					yMax = (uint16)(tmpNode->data.yCo + tmpNode->data.height);
				}
			}
		}
		tmpNode = (LLMAvoidRect *)this->rectPtrArray[avIndex++];
	}

	if(deltaBaseY != NULL)
	{
		(*deltaBaseY) = (uint32)(yMax);
	}
	return finalWidth;
}


void LLManager::getApproxBaseY(GidListNode * gNode,LineListNode * lNode,uint32 *baseY, uint8 isLine)
{
	int ascent = this->maxAscent;
	LineRecListNode * recNode = lNode->data.rec;
	uint32 newBaseY = 0;

	if(isLine)
	{
		(*baseY) = lNode->data.baseY;
		return;
	}

	if(gNode->data.ascent > ascent)
	{
		ascent = gNode->data.ascent;
	}

	if((recNode == NULL) || (lNode->data.runStart->data.gStart == NULL))
	{
		if(lNode != this->lHead)
		{
			newBaseY = lNode->prev->data.baseY + (lNode->prev->data.height - lNode->prev->data.ascent) + ascent;
		}
		else
		{
			newBaseY = this->startY + ascent - 1;
		}
	}
	else
	{
#ifdef ENABLE_LINEGAP
		if(lNode != recNode->data.lStart)
		{
			if(GET_REC_LINEGAP(recNode) < 1)
			{
				newBaseY = (uint32)(lNode->prev->data.baseY + lNode->prev->data.height  - lNode->prev->data.ascent + ascent);
			}
			else
			{
				newBaseY = (uint32)(lNode->prev->data.baseY + GET_REC_LINEGAP(recNode));
			}
		}
		else
		{
			if(lNode != this->lHead)
			{
				newBaseY = (uint32)(lNode->prev->data.baseY + lNode->prev->data.height  - lNode->prev->data.ascent + ascent);
			}
			else
			{
				newBaseY = this->startY + ascent - 1;
			}
		}
#else
		if(lNode != this->lHead)
		{
			newBaseY = (uint32)(lNode->prev->data.baseY + lNode->prev->data.height  - lNode->prev->data.ascent + ascent);
		}
		else
		{
			newBaseY = this->startY + ascent - 1;
		}
#endif 
	}

	if(newBaseY > (*baseY))
	{
		(*baseY) = newBaseY;
	}
}

void LLManager::updateRecordForAvoidRects(LineRecListNode * recStart)
{
	LineRecListNode * tempRec = NULL;
	LineListNode * lNode;
	LineListNode * lEnd = NULL;
	uint8 needLayout = 0;

#ifdef ENABLE_BIDIR
	uint8 isLtoR = 0;
	LineListNode * tmpLine;
#endif 

	if(recStart == NULL)
	{
		return;
	}

	tempRec = recStart->next;
	while(tempRec != NULL)
	{
		lNode = tempRec->data.lStart;
		lEnd  = tempRec->data.lEnd;
		needLayout = 0x00;
		if(tempRec->data.lStart->data.runStart->data.gStart != NULL)
		{
			if(this->hasAvoidRect(tempRec))
			{
				tempRec->data.isAvoidRect = 1;
				needLayout = 0x01;
			}
			else if(tempRec->data.isAvoidRect)
			{
				tempRec->data.isAvoidRect = 0;
				needLayout = 0x02;
			}

			if(needLayout)
			{
#ifdef ENABLE_SPACE_WRAP
				if(lNode->data.spaceFlag)
				{
					this->unWrapSpace(lNode);
				}
#endif 

#ifdef ENABLE_BIDIR
				tmpLine = lNode;
				isLtoR = 0;
				do
				{
					isLtoR |= tmpLine->data.isLtoR;
					tmpLine = tmpLine->next;
				}while(tmpLine != lEnd->next);

				if(isLtoR)
				{
					this->unreverseLineForBidi(tempRec, lNode, tempRec->data.lEnd);
				}
#endif 

				if(needLayout == 0x01)
				{
					lEnd = this->createLayoutLines(lNode->data.runStart,tempRec->data.lEnd->data.runEnd,lNode,tempRec,1);
				}
				else 
				{
					this->createLayoutLines(lNode->data.runStart,tempRec->data.lEnd->data.runEnd,lNode,tempRec,1);
				}
#ifdef ENABLE_BIDIR
				this->formatLineForBidi(tempRec, lNode, tempRec->data.lEnd, 0, 1);
#endif 
			}
		}
		else
		{
			UPDATE_LLM_LINE(lNode, lNode->data.runStart);
			alignLineLayout(lNode, tempRec, 0);
		}
		tempRec = tempRec->next;
	}

	if((lEnd != NULL) && (lEnd != this->lTail))
	{
		this->reLocateLineNodes(lEnd,NULL);
	}
}

uint8 LLManager::hasAvoidRect(LineRecListNode * recNode)
{
	LLMAvoidRect * tmpAvoidRect = this->avHead;
	LineListNode * lStart = NULL;
	LineListNode * lEnd   = NULL;
	uint32 yMin = 0;
	uint32 yMax = 0;
	uint32 y0 = 0;
	uint16 height = 0;

	lStart = recNode->data.lStart;
	lEnd   = recNode->data.lEnd;
	yMin = lStart->data.baseY - lStart->data.ascent;
	yMax = lEnd->data.baseY + (lEnd->data.height - lEnd->data.ascent);

	while(tmpAvoidRect != NULL)
	{
		y0 = tmpAvoidRect->data.yCo;
		height = tmpAvoidRect->data.height;

		if( ((y0 + height) >= yMin) && (y0 <= yMax) )
		{
			this->rectPtrArray[0] = NULL;
			return 1;
		}
		tmpAvoidRect = tmpAvoidRect->next;
	}

	return 0;
}

void LLManager::getFirstLastGlyph(LineListNode * lNode, LLMAvoidRect * avRect, GidListNode ** gEndAV, GidListNode ** gStartAV)
{
	GidListNode * gNode  = NULL;
	int avStartX = avRect->data.xCo;
	int avEndX   = avStartX + avRect->data.width;
	uint8 foundFlag = 0;
	int avIndex = 0;

	GidListNode * pStart = LLM_RUN_START_DGNODE(LLM_LINE_START_DRUN(&lNode->data));
	GidListNode * pEnd   = LLM_GNODE_DNEXT(LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(&lNode->data)));
	LLMAvoidRect * tmpAvNode = avRect;

	(*gStartAV) = NULL;
	(*gEndAV)   = NULL;

	while(tmpAvNode != NULL)
	{
		if( (int)(tmpAvNode->data.xCo + tmpAvNode->data.width) > avEndX)
		{
			avEndX = tmpAvNode->data.xCo + tmpAvNode->data.width;
		}
		tmpAvNode = (LLMAvoidRect *)this->rectPtrArray[avIndex++];
	}

	gNode = LLM_RUN_END_DGNODE(LLM_LINE_END_DRUN(&lNode->data));
	while(gNode != pStart)
	{
		if(gNode->data.x < avEndX)
		{
			if((this->avExtender == LLMWordExtender) && (IsSpace(gNode)) )
			{
				(*gEndAV) = LLM_GNODE_DNEXT(gNode);
			}
			else
			{
				(*gEndAV) = gNode;
			}
			foundFlag = 1;
			break;
		}
		gNode = LLM_GNODE_DPREV(gNode);
	}

	if(!foundFlag)
	{
		(*gEndAV) = gNode;
	}

	gNode = pStart;
	foundFlag = 0;
	while(gNode != pEnd)
	{
		if(gNode->data.x > avStartX)
		{
			if(this->avExtender == LLMWordExtender)
			{
				if(!IsSpace(gNode))
				{
					(*gStartAV) = LLM_GNODE_DPREV(gNode);
				}
				else
				{
					(*gStartAV) = gNode;
				}
			}
			else
			{
				(*gStartAV) = LLM_GNODE_DPREV(gNode);
			}
			foundFlag = 1;
			break;
		}
		gNode = LLM_GNODE_DNEXT(gNode);
	}

	
	if(!foundFlag)
	{
		(*gStartAV) = gNode;
	}
}

#endif 


#ifdef ENABLE_RUN_LEVEL_OTF
void LLManager::markLookupsForCurrRun(RunListNode* runNode, otfClass* otf)
{
	int8 isGSUB;
	uint16 lookupCount;
	gsubposClass * gsubpos;
	LangSysRecord * currLang = NULL;
	LookupList *lookupList ;
	register uint16 index;

	const RunOTFFeatures* runGsubposInfo = NULL;
	OTFFeatureList* globalGSUBPOSFeatures;

	OTFFeatureList* featureIndexList = NULL;

	runGsubposInfo = RUN_DATA(runNode).gsubposPtr;

	for(isGSUB = 1; isGSUB >= 0; isGSUB--)
	{
		gsubpos = otf->gsubpos[isGSUB];

		
		if(gsubpos == NULL)
		{
			continue;
		}

		lookupList = gsubpos->lookupList;
		lookupCount = lookupList->lookupCount;

		
		for(index = 0; index < lookupCount; index ++)
		{
			lookupList->lookupTable[index].isPresent = 0;
		}

		if(isGSUB)
		{
			globalGSUBPOSFeatures = this->rLevelOTF.gsubHead;
		}
		else
		{
			globalGSUBPOSFeatures = this->rLevelOTF.gposHead;
		}

		
		if(globalGSUBPOSFeatures)
		{
			featureIndexList = globalGSUBPOSFeatures;
			currLang = gsubpos->activeLang;
		}

		if(runGsubposInfo)
		{
			

			uint8 gsubFeatureCount = (uint8)(runGsubposInfo->featureCount & 0x00FF);
			uint8 gposFeatureCount = (uint8)((runGsubposInfo->featureCount & 0xFF00) >> 8);

			uint8 langIndex = 0;
			uint8 scriptIndex = 0;

			if(isGSUB && gsubFeatureCount)
			{
				langIndex = runGsubposInfo->gsubLangIndex;
				scriptIndex = runGsubposInfo->gsubScriptIndex;
				featureIndexList = runGsubposInfo->head;
			}
			else if((!isGSUB) && gposFeatureCount)
			{
				langIndex = runGsubposInfo->gposLangIndex;
				scriptIndex = runGsubposInfo->gposScriptIndex;
				featureIndexList = runGsubposInfo->head;
				for(index = 0; index < gsubFeatureCount; index++)
				{
					featureIndexList = featureIndexList->next;
				}
			}

			
			if(langIndex <= 0)
			{
				currLang = &(gsubpos->scriptList->scriptTable[scriptIndex].defaultLangSys);
			}
			else
			{
				currLang = &(gsubpos->scriptList->scriptTable[scriptIndex].langSysRecord[langIndex - 1]);
			}

		}

		while(featureIndexList)
		{
			uint8 featureIndex = featureIndexList->featureIndex;
			uint16* lookupIndex = currLang->featureRecords[featureIndex]->lookupIndex;

			lookupCount = currLang->featureRecords[featureIndex]->lookupCount;

			for(index = 0; index < lookupCount; index ++)
			{
				lookupList->lookupTable[lookupIndex[index]].isPresent = 1;
			}

			featureIndexList = featureIndexList->next;
		}
	}

}


RunOTFFeatures* LLManager::createOTFEntry(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures * gposFeatures)
{
	uint32 hashIndex = 0;
	int index;
	uint8 useThis;
	RunLevelOTFEntry* hashEntry;
	RunOTFFeaturesList* runOTFInfoList = NULL;

	uint8 gsubFeatureCount = gsubFeatures->featureCount;
	uint8 gposFeatureCount = gposFeatures->featureCount;

	
	for(index = 0; index < gsubFeatureCount; index++)
	{
		hashIndex = hashIndex + (0x0001 << gsubFeatures->featureIndexArray[index]);
	}
	for(index = 0; index < gposFeatureCount; index++)
	{
		hashIndex = hashIndex + (0x0001 << gposFeatures->featureIndexArray[index]);
	}

	
	hashIndex = hashIndex & (RUN_LEVEL_OTF_HASH_SIZE - 1);

	
	hashEntry = &(this->rLevelOTF.runOTFFeaturesTable[hashIndex]);

	if(hashEntry->otfHead)
	{
		runOTFInfoList = hashEntry->otfHead;
	}

	
	while(runOTFInfoList)
	{
		useThis = TRUE;
		if(SCRIPTLANG_SAME_AS_HASH_ENTRY((*gsubFeatures), (*gposFeatures), runOTFInfoList->data))
		{
			OTFFeatureList* featureIndexList = runOTFInfoList->data.head;

			
			for(index = 0; index < gsubFeatureCount; index++)
			{
				if(featureIndexList->featureIndex != (uint32)gsubFeatures->featureIndexArray[index])
				{
					useThis = FALSE;
					break;
				}
				featureIndexList = featureIndexList->next;
			}
			if(useThis)
			{
				for(index = 0; index < gposFeatureCount; index++)
				{
					if(featureIndexList->featureIndex != (uint32)gposFeatures->featureIndexArray[index])
					{
						useThis = FALSE;
						break;
					}
					featureIndexList = featureIndexList->next;
				}
			}
			if(useThis)
			{
				break;
			}
		}

		
		runOTFInfoList = runOTFInfoList->next;
	}

	if(!runOTFInfoList)
	{
		
		LLMADDNODEL(&(hashEntry->otfHead), &(hashEntry->otfTail), this->rLevelOTF.otfListMemMan);
		runOTFInfoList = hashEntry->otfTail;

		COPY_SCRIPTLANG_TO_HASH_ENTRY((*gsubFeatures), (*gposFeatures), runOTFInfoList->data);

		runOTFInfoList->data.head = runOTFInfoList->data.tail = NULL;

		
		for(index = 0; index < gsubFeatureCount; index++)
		{
			LLMADDNODEL(&(runOTFInfoList->data.head), &(runOTFInfoList->data.tail), this->rLevelOTF.featureIndexMemMan);
			runOTFInfoList->data.tail->featureIndex = gsubFeatures->featureIndexArray[index];
		}
		for(index = 0; index < gposFeatureCount; index++)
		{
			LLMADDNODEL(&(runOTFInfoList->data.head), &(runOTFInfoList->data.tail), this->rLevelOTF.featureIndexMemMan);
			runOTFInfoList->data.tail->featureIndex = gposFeatures->featureIndexArray[index];
		}

	}

	return &(runOTFInfoList->data);

}


void LLManager::setOTFFeatures(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures *gposFeatures, uint8 isGSUB)
{
	uint8 index;

	if(isGSUB == 2)
	{
		
		if(gsubFeatures->featureCount || gposFeatures->featureCount)
		{
			this->rLevelOTF.callbackOTFPtr = this->createOTFEntry(gsubFeatures, gposFeatures);
		}
	}
	else
	{
		if(isGSUB)
		{
			
			while(this->rLevelOTF.gsubHead)
			{
				LLMDELETENODEL(this->rLevelOTF.gsubHead, &(this->rLevelOTF.gsubHead), &(this->rLevelOTF.gsubTail), NULL, NULL, this->rLevelOTF.otfMemMan);
			}

			
			for(index = 0; index < gsubFeatures->featureCount; index++)
			{
				LLMADDNODEL(&(this->rLevelOTF.gsubHead), &(this->rLevelOTF.gsubTail), this->rLevelOTF.otfMemMan);
				this->rLevelOTF.gsubTail->featureIndex = (uint8)gsubFeatures->featureIndexArray[index];
			}
		}
		else
		{
			
			while(this->rLevelOTF.gposHead)
			{
				LLMDELETENODEL(this->rLevelOTF.gposHead, &(this->rLevelOTF.gposHead), &(this->rLevelOTF.gposTail), NULL, NULL, this->rLevelOTF.otfMemMan);
			}

			
			for(index = 0; index < gposFeatures->featureCount; index++)
			{
				LLMADDNODEL(&(this->rLevelOTF.gposHead), &(this->rLevelOTF.gposTail), this->rLevelOTF.otfMemMan);
				this->rLevelOTF.gposTail->featureIndex = (uint8)gposFeatures->featureIndexArray[index];
			}
		}
	}
}


void LLManager::applyRunOTFProperties(RunListNode * runNode, GidListNode ** cNode_t)
{

	
	this->markLookupsForCurrRun(runNode, fontInst.otf);

	if(RUN_DATA(runNode).gsubposPtr != NULL)
	{

		UniListNode * fNode; 
		UniListNode * lNode; 
		UniListNode * uNode;
		GidListNode * gNode;

#ifdef ENABLE_COMPLEX_SHAPING
		uint8 shapingApplied;
#endif 
		uint8 isFirst = 0;

#ifdef ENABLE_SPACE_WRAP
		if(runNode->data.line && runNode->data.line->data.spaceFlag)
		{
			this->unWrapSpace(runNode->data.line);
		}
#endif 

		if(runNode->data.gStart != NULL)
		{
			fNode = runNode->data.uStart;
			lNode = runNode->data.uEnd;

			if(runNode->data.gStart != gHead)
			{
				gNode = runNode->data.gStart->prev;
			}
			else
			{
				gNode = runNode->data.gEnd->next;
				isFirst = 1;
			}

			uNode = fNode;

			
			deleteGids(fNode, lNode, runNode);

			
			do
			{
				if(isFirst != 1)
				{
					LLM_ADD_AFTER_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
				}
				else
				{
					LLM_ADD_BEFORE_GID_NODE(gNode, gNode, &gHead, &gTail, &runNode->data.gStart, &runNode->data.gEnd, this->gidListMemMan);
					isFirst = 0;
				}
				this->numGlyphCount = (uint16)(this->numGlyphCount + 1);

				uNode->data.gLink = gNode;
				gNode->data.uLink = uNode;

				
				gNode->data.gid = (LLMGid)GetSfntClassGlyphIndex(this->fontInst.font, uNode->data.unicode);

				gNode->data.gsubTags = NULL;
				gNode->data.rData = NULL;

#ifdef ENABLE_BIDIR
				if(gNode == runNode->data.gStart)
				{
					runNode->data.dgStart = gNode;
				}

				if(gNode == runNode->data.gEnd)
				{
					runNode->data.dgEnd = gNode;
				}

				gNode->data.unidata = getUniDataValue(uNode->data.unicode);
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
				gNode->data.relData = LpBase;
#endif 

				uNode = uNode->next;

			} while(uNode != lNode->next);

			createPlaceHolder(&this->placeHolder, runNode->data.uStart, runNode->data.uEnd,
							  &runNode->data.gStart, &runNode->data.gEnd);
			this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;

#ifdef ENABLE_SHAPING
			
			shapingApplied = applyShaping(&runNode->data);
#endif 

			
			this->applyOTF(RUN_DATA(runNode).script, RUN_DATA(runNode).lang, shapingApplied
#ifdef ENABLE_RUN_LEVEL_OTF
			, runNode
#endif 
			);

#ifdef ENABLE_BIDIR
			runNode->data.dgStart = runNode->data.gStart;
			runNode->data.dgEnd = runNode->data.gEnd;
#endif 

			this->numGlyphCount = this->placeHolder.numGlyphCountAdjust;

			this->locateRunNodes(runNode);
		}

		*cNode_t = runNode->data.gStart;

	}
}

#endif 

#endif 





