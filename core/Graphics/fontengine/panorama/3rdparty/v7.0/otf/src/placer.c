/*
 * placer.c
 * $Header: /home/archive/Panorama/layout/otf/src/placer.c,v 1.49 2012/02/09 14:21:47 manish Exp $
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
#include FF_SYSHEAD_HEADER
#include LLM_PLACER_HEADER
#include LLM_LLMANAGERPRVT_HEADER
#ifndef ENABLE_OPENTYPE_SUPPORT
#include LLM_SHAPING_HEADER
#endif 

#ifdef ENABLE_OTF

static const ReposData freshReposData = {
	FRESH_REPOSDATA_XPOS,				
	FRESH_REPOSDATA_YPOS,				
	FRESH_REPOSDATA_XADVANCE,			
	FRESH_REPOSDATA_YADVANCE,			
	FRESH_REPOSDATA_ISABSOLUTE,			
	FRESH_REPOSDATA_TYPE,				
	FRESH_REPOSDATA_GLYPHID				
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	, FRESH_REPOSDATA_HTFACTOR			
#endif 
};

GidListNodeType
getGidNodeType(GidListNode * gNode, GidListNode * gStartNode, GidListNode * gEndNode,
			   UniListNode * uStartNode, UniListNode * uEndNode, LLMListNode ** resNode
			   INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	UNUSED(uStartNode);

	
	if((gNode != gStartNode) || (gNode != gEndNode)
		
		|| (gNode->data.uLink != uStartNode) || (gNode->data.uLink != uEndNode) )
	{
		if((gNode->data.uLink != uEndNode) && (gNode->data.uLink->next->data.gLink == gNode))
		{
			
			UniListNode * cNode = gNode->data.uLink;

			while((cNode->data.gLink == gNode) && (cNode != uEndNode->next))
			{
				cNode = cNode->next;
			};

			LLM_CLIENT_ASSERT((cNode != gNode->data.uLink), LLM_ERR_INTERNAL_PLACER, llmEnv);

			*resNode = (LLMListNode *)(cNode->prev);
			return GidCharOne2Many;
		}
		else if(((gNode != gEndNode) && (gNode->next->data.uLink == gNode->data.uLink)) ||
			((gNode != gStartNode) && (gNode->prev->data.uLink == gNode->data.uLink)))
		{
			
			GidListNode * cNode = gNode;

			while((cNode->data.uLink == gNode->data.uLink) && (cNode != gEndNode->next))
			{
				cNode = cNode->next;
			}

			if(cNode != gNode)
			{
				cNode = cNode->prev;
			}

			*resNode = (LLMListNode *)(cNode);
			return GidCharMany2One;

		}

		

	}

	*resNode = (LLMListNode *)gNode->data.uLink;
	return GidCharOne2One;

}


void
replaceCurGlyph(PlaceHolder * ph, LLMGid glyph)
{
	
	if(ph->cNode != (*ph->gEnd)->next)
	{
		
		ph->cNode->data.gid = glyph;

		

		

		

		
		ph->curIndex ++;

		ph->cNode = ph->cNode->next;

	}

	ph->isAltered = 1;

}

void
removeCurGlyph(PlaceHolder *ph)
{
	GidListNode * node = NULL;
	GidListNode * cNode;
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;
	LLMGid gArray[LLM_MAX_GID_SET] = { 0 };
	uint16 gCount = 0;
			
	cNode = ph->cNode;
		
	getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &u2, &g1, &g2);
	
	if(g1 == g2)
	{
		UniListNode * uNode;

		while(!GET_SYLLABLE_START(u1) && (u1 != ph->uStart->prev))
		{
			u1 = u1->prev;
		}
		
		getMappingInfoU(u1, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uNode, &g1, &node INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
		
		while(!GET_SYLLABLE_END(u2) && (u2 != ph->uEnd->next))
		{
			u2 = u2->next;
		}
		
		if(u1 != u2)
		{
			getMappingInfoU(u2, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uNode, &u2, &node, &g2 INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
			LLM_CLIENT_ASSERT((g1 != g2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
		}
		else
		{
			
			LLM_CLIENT_ASSERT(((u1 != ph->uStart) || (u2 != ph->uEnd)), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

			if(u1 != ph->uStart)
			{
				while(!GET_SYLLABLE_START(u1) && (u1 != ph->uStart->prev))
				{
					u1 = u1->prev;
				}
				
				getMappingInfoU(u1, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uNode, &g1, &node INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
			}
			else
			{
				while(!GET_SYLLABLE_END(u2) && (u2 != ph->uEnd->next))
				{
					u2 = u2->next;
				}
			
				LLM_CLIENT_ASSERT((u1 != u2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				
				getMappingInfoU(u2, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uNode, &u2, &node, &g2 INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
				LLM_CLIENT_ASSERT((g1 != g2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
			}
		}
	}
	
	node = g1;
	g2 = g2->next;
	
	while(node != g2)
	{
		if(node != cNode)
		{
			gArray[gCount] = node->data.gid;
			gCount ++;
		}
		
		node = node->next;
	}
	
	if(g1 == cNode)
	{
		g1 = g1->next;
	}
	
	ph->cNode = g1;
	
	replaceNumGlyphByNum(ph, (uint16)(gCount + 1), gArray, gCount);
	
}

void
skipCurGlyph(PlaceHolder * ph)
{
	
	if(ph->cNode != (*ph->gEnd)->next)
	{
		
		ph->curIndex ++;
		ph->cNode = ph->cNode->next;

	}

}


void
replaceOneByNumGlyph (PlaceHolder * ph, LLMGid *glyph, uint16 num)
{
	register uint16 index;
	GidListNode * node = NULL;
	GidListNode * cNode;
	GidListNodeType mapType;
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;

#if !defined(ENABLE_BIDIR) && !defined(ENABLE_SHAPING)
	
	UNUSED(glyph);
#endif 

	LLM_CLIENT_ASSERT((num != 0), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

	cNode = ph->cNode;

	cNode->data.gid = glyph[0];

	mapType = getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &u2, &g1, &g2);

	for(index = 1; index < num; index ++)
	{
		node = (GidListNode*)LLMADDAFTERNODEL(cNode, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, ph->gListMan);
		ph->numGlyphCountAdjust = (uint16)(ph->numGlyphCountAdjust + 1);

		LLM_CLIENT_ASSERT((node != NULL), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

		node->data.gid = glyph[index];
		node->data.uLink = NULL;
		
		node->data.gsubTags = ph->defGsubTags;
		node->data.rData = NULL;

#ifdef ENABLE_BIDIR
		
		node->data.bLevel = cNode->data.bLevel;

		node->data.unidata = cNode->data.unidata;

		if(cNode->data.dNext != NULL)
		{
			cNode->data.dNext->data.dPrev = node;
		}
		node->data.dNext = cNode->data.dNext;
		cNode->data.dNext = node;
		node->data.dPrev = cNode;
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
		node->data.relData = LpBase;
#endif 

		
		cNode = node;

	}

	
	ph->curIndex = (uint16)(ph->curIndex + num);
	ph->isAltered = 1;

	if(num != 1)
	{
		
		if(mapType == GidCharOne2One)
		{
			
			node->data.uLink = u1;
		}
		else if(mapType == GidCharMany2One)
		{
			
			if(ph->cNode == g2)
			{
				LLM_CLIENT_ASSERT((ph->cNode->data.uLink == u1), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				ph->cNode->data.uLink = NULL;
				
				node->data.uLink = u1;
			}
		}
		else if(mapType == GidCharOne2Many)
		{
			
			
			u2->data.gLink = node;
			node->data.uLink = u1;
		}
		else
		{
			LLM_CLIENT_ASSERT((mapType == GidCharMany2Many), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
			
			if(ph->cNode == g2)
			{
				u2->data.gLink = node;
				node->data.uLink = u1;
				ph->cNode->data.uLink = NULL;
			}
		}
	}

}


void
replaceNumGlyphByNum(PlaceHolder * ph, uint16 numGlyphs, LLMGid * glyphArray, uint16 numNewGlyphs)
{
	register uint16 index = 0;
	GidListNode * cNode = ph->cNode;
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;
	UniListNode * uTmp;
	GidListNode * gTmp;
	GidListNode * lastNode;
	
	LLM_CLIENT_ASSERT((numGlyphs > 1), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
	LLM_CLIENT_ASSERT((numNewGlyphs > 1), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
	
	if(numGlyphs >= numNewGlyphs)
	{
		
		
		getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uTmp, &g1, &lastNode);
		index ++;
		
		
		while( (index < numNewGlyphs) && (cNode != *ph->gEnd))
		{
			index ++;
			cNode = cNode->next;
		}
		
		LLM_CLIENT_ASSERT((index == numNewGlyphs), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
		lastNode = cNode;
		
		
		while( (index < numGlyphs) && (cNode != *ph->gEnd))
		{
			index ++;
			cNode = cNode->next;
		}
		
		LLM_CLIENT_ASSERT((index == numGlyphs), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

		
		getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uTmp, &u2, &gTmp, &g2);

		cNode = lastNode->next;
		
		for(index = numNewGlyphs; index < numGlyphs; index ++)
		{
#ifdef ENABLE_OTF_GPOS
			if(cNode->data.rData != NULL)
			{
				LLM_DeleteReposData(ph->llManager, &cNode->data.rData);
			}
#endif 
			
			
			if(cNode == g1)
			{
				LLM_CLIENT_ASSERT((g1 != g2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				g1 = g1->next;
			}
			
			if(cNode == g2)
			{
				LLM_CLIENT_ASSERT((g2 != g1), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				g2 = g2->prev;
			}
			
#ifdef ENABLE_BIDIR
			if(cNode->data.dPrev != NULL)
			{
				cNode->data.dPrev->data.dNext = cNode->next;
			}

			if(cNode->data.dNext != NULL)
			{
				cNode->data.dNext->data.dPrev = cNode->prev;
			}
#endif 
			
			cNode = (GidListNode *)LLMDELETENODEL(cNode, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, ph->gListMan);
			ph->numGlyphCountAdjust = (uint16)(ph->numGlyphCountAdjust - 1);
		}
	}
	else
	{
		
		
		
		getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uTmp, &g1, &lastNode);
		index ++;
		
		
		while( (index < numGlyphs) && (cNode != *ph->gEnd))
		{
			index ++;
			cNode = cNode->next;
		}
		
		LLM_CLIENT_ASSERT((index == numGlyphs), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
		lastNode = cNode;
				
		
		getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uTmp, &u2, &gTmp, &g2);
		
		gTmp = ph->cNode;
		
		for(index = numGlyphs; index < numNewGlyphs; index ++)
		{
			cNode = (GidListNode*)LLMADDAFTERNODEL(gTmp, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, ph->gListMan);
			ph->numGlyphCountAdjust = (uint16)(ph->numGlyphCountAdjust + 1);
			
			LLM_CLIENT_ASSERT((cNode != NULL), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
			
			cNode->data.gid = 0;
			cNode->data.uLink = NULL;
			
			cNode->data.gsubTags = ph->defGsubTags;
			cNode->data.rData = NULL;
			
#ifdef ENABLE_BIDIR
			
			cNode->data.bLevel = cNode->data.bLevel;
			
			cNode->data.unidata = cNode->data.unidata;

			if(gTmp->data.dNext != NULL)
			{
				gTmp->data.dNext->data.dPrev = cNode;
			}
			cNode->data.dNext = gTmp->data.dNext;
			gTmp->data.dNext = cNode;
			cNode->data.dPrev = gTmp;
#endif 
			
#ifdef ENABLE_MANUAL_POSITIONING
			cNode->data.relData = LpBase;
#endif 
			
			
			gTmp = cNode;
			
		}
		
	}

	
	cNode = ph->cNode;
	index = 0;
	
	while(index < numNewGlyphs)
	{
#ifdef ENABLE_OTF_GPOS
		if(cNode->data.rData != NULL)
		{
			LLM_DeleteReposData(ph->llManager, &cNode->data.rData);
		}
#endif 
		
		cNode->data.gid = glyphArray[index];
		cNode->data.uLink = NULL;
		
		cNode->data.gsubTags = ph->defGsubTags;
		cNode->data.rData = NULL;
		
#ifdef ENABLE_BIDIR
		
		cNode->data.bLevel = cNode->data.bLevel;

		cNode->data.unidata = cNode->data.unidata;
#endif 
		
#ifdef ENABLE_MANUAL_POSITIONING
		cNode->data.relData = LpBase;
#endif 
		
		index ++;
		
		cNode = cNode->next;
	}
	
	
	LLM_CLIENT_ASSERT((g1 != g2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
	
	if(u1 == u2)
	{
		
		
		
		lastNode = g1->next;
		
		while(lastNode != g2)
		{
			lastNode->data.uLink = NULL;
			lastNode = lastNode->next;
		};
		
		
		g1->data.uLink = u1;
		u1->data.gLink = g1;
		g2->data.uLink = u1;
		
	}
	else
	{
		
		
		
		uTmp = u1->next;
		while(uTmp != u2)
		{
			uTmp->data.gLink = NULL;
			uTmp = uTmp->next;
		};
		
		
		lastNode = g1->next;
		while(lastNode != g2)
		{
			lastNode->data.uLink = NULL;
			lastNode = lastNode->next;
		};
		
		
		u1->data.gLink = g1;
		g1->data.uLink = u2;
		u2->data.gLink = g2;
		g2->data.uLink = u1;
		
	}
}
 
void
replaceNumGlyphByOne (PlaceHolder * ph, LLMGid glyph, uint16 num)
{
	register uint16 index = 0;
	GidListNode * cNode = ph->cNode;
	GidListNode * g1;
	GidListNode * g2;
	UniListNode * u1;
	UniListNode * u2;
	UniListNode * uTmp;
	GidListNode * lastNode;

	
	getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uTmp, &g1, &lastNode);
	index ++;

	while( (index < num) && (cNode != *ph->gEnd))
	{
		index ++;
		cNode = cNode->next;

	}

	
	getMappingInfoG(cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uTmp, &u2, &lastNode, &g2);

	lastNode = cNode;

	if(index == num)
	{
		cNode = ph->cNode;

		cNode->data.gid = glyph;

#ifdef ENABLE_OTF_GPOS
		if(cNode->data.rData != NULL)
		{
			LLM_DeleteReposData(ph->llManager, &cNode->data.rData);
		}
#endif 

		cNode->data.gsubTags = ph->defGsubTags;

#ifdef ENABLE_MANUAL_SHAPING
		cNode->data.relData = LpBase;
#endif 

		cNode = cNode->next;

		for(index = 1; index < num; index ++)
		{
#ifdef ENABLE_OTF_GPOS
			if(cNode->data.rData != NULL)
			{
				LLM_DeleteReposData(ph->llManager, &cNode->data.rData);
			}
#endif 

			
			if(cNode == g1)
			{
				LLM_CLIENT_ASSERT((g1 != g2), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				g1 = g1->next;
			}

			if(cNode == g2)
			{
				LLM_CLIENT_ASSERT((g2 != g1), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);
				g2 = g2->prev;
			}

#ifdef ENABLE_BIDIR
			if(cNode->data.dPrev != NULL)
			{
				cNode->data.dPrev->data.dNext = cNode->next;
			}

			if(cNode->data.dNext != NULL)
			{
				cNode->data.dNext->data.dPrev = cNode->prev;
			}
#endif 
			
			cNode = (GidListNode *)LLMDELETENODEL(cNode, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, ph->gListMan);
			ph->numGlyphCountAdjust = (uint16)(ph->numGlyphCountAdjust - 1);

		}

		
		ph->curIndex ++;

		ph->cNode = ph->cNode->next;

		ph->isAltered = 1;

	}

	
	if(g1 == g2)
	{
		if(u1 == u2)
		{
			
			g1->data.uLink = u1;
			u1->data.gLink = g1;
		}
		else
		{
			

			
			uTmp = u1->next;
			while(uTmp != u2)
			{
				uTmp->data.gLink = NULL;
				uTmp = uTmp->next;
			};

			
			u1->data.gLink = g1;
			u2->data.gLink = g1;
			g1->data.uLink = u2;

		}
	}
	else
	{
		if(u1 == u2)
		{
			

			
			lastNode = g1->next;
			while(lastNode != g2)
			{
				lastNode->data.uLink = NULL;
				lastNode = lastNode->next;
			};

			
			g1->data.uLink = u1;
			u1->data.gLink = g1;
			g2->data.uLink = u1;

		}
		else
		{
			

			
			uTmp = u1->next;
			while(uTmp != u2)
			{
				uTmp->data.gLink = NULL;
				uTmp = uTmp->next;
			};

			
			lastNode = g1->next;
			while(lastNode != g2)
			{
				lastNode->data.uLink = NULL;
				lastNode = lastNode->next;
			};

			
			u1->data.gLink = g1;
			g1->data.uLink = u2;
			u2->data.gLink = g2;
			g2->data.uLink = u1;

		}
	}

}


void
skipNumGlyph (PlaceHolder * ph, uint16 num)
{
	
	GidListNode * node = ph->cNode;
	uint16 i = 0;

	while((i < num) && (node != (*ph->gEnd)->next))
	{
		node = node->next;
		i++;
	}

	
	if(i == num)
	{
		
		ph->curIndex = (uint16)(ph->curIndex + num);
		ph->cNode = node;
	}

}


LLMGid
getCurGlyph(PlaceHolder *ph)
{
	
	return ph->cNode->data.gid;
}


const GidListNode *
getCurGlyphSeq(PlaceHolder *ph)
{
	return ph->cNode;
}


const GidListNode *
getBackGlyphSeq(PlaceHolder *ph, uint16 backOffset, uint16 count)
{
	GidListNode * cNode;
	GidListNode * prevNode = (*ph->gStart)->prev;

	cNode = ph->cNode;

   
	while((backOffset > 0) && (cNode != prevNode))
	{
		cNode = cNode->prev;
		backOffset --;
	}

	if(backOffset == 0)
	{
		
		GidListNode * returnNode = cNode;

		while((count > 0) && (cNode != prevNode))
		{
			cNode = cNode->prev;
			count --;
		}

		if(count == 0)
		{
			return returnNode;
		}
	}

	return NULL;

}


const GidListNode *
getAheadGlyphSeq(PlaceHolder *ph, uint16 aheadOffset, uint16 count)
{
	GidListNode * cNode;
	GidListNode * nextNode = (*ph->gEnd)->next;

	cNode = ph->cNode;

	while((aheadOffset > 0) && (cNode != nextNode))
	{
		cNode = cNode->next;
		aheadOffset --;
	}

	if(aheadOffset == 0)
	{
		
		GidListNode * returnNode = cNode;

		while((count > 0) && (cNode != nextNode))
		{
			cNode = cNode->next;
			count --;
		}

		if(count == 0)
		{
			return returnNode;
		}
	}

	return NULL;

}
#endif 


void
createPlaceHolder(PlaceHolder * ph,
				  UniListNode * uStart,
				  UniListNode * uEnd,
				  GidListNode ** gStart,
				  GidListNode ** gEnd)
{
#ifdef ENABLE_OTF
	ph->curIndex = 0;
#endif 

	ph->gStart = gStart;
	ph->gEnd = gEnd;
	ph->cNode = *gStart;

	ph->uStart = uStart;
	ph->uEnd = uEnd;

	
	ph->scaler = LLM_GetUpdatedScaler(ph->llManager);

	ph->defGsubTags = NULL;
	ph->lookupFlag = 0;
	
#ifdef LLM_USE_SEAT_BELTS
	ph->lookupSyllableMask = 0;
#endif 

}


void
deletePlaceHolder(PlaceHolder * ph)
{
#ifdef ENABLE_INDIC_SHAPING
	if(ph->outLoc != NULL)
	{
		tsi_DeAllocMem(ph->mem, ph->outLoc);
	}
	
#ifdef ENABLE_MATRA_ADJUST
	tsi_DeAllocMem(ph->mem, ph->phAdj);
#endif 
	
#else
	UNUSED(ph);
#endif 
}


#ifdef ENABLE_OTF


static int 
checkForFlags(LLMGid gid, otfClass * otf, uint16 lookupFlag)
{
    if ((lookupFlag != 0) && (gid < 0xFFFE)) 
	{
		ClassType glyphClass = DefaultClass;
		
#ifdef ENABLE_OTF_GDEF
		if (otf->gdef != NULL) 
		{
			glyphClass = getClassType(otf, gid);
		}
#else
		UNUSED(otf);
#endif 
		
		switch (glyphClass)
		{
			case DefaultClass:
				return 1;
				
			case BaseClass:
			case ComponentClass:
			{
				if ((lookupFlag & LLMLookUpFlagIgnoreBaseGlyphs) != 0)
				{
					return 0;
				}
				break;
			}
				
			case LigatureClass:
			{
				if ((lookupFlag & LLMLookUpFlagIgnoreLigatures) != 0)
				{
					return 0;
				}
				break;
			}
				
			case MarkClass:
			{
#ifdef ENABLE_OTF_GDEF
				if ((lookupFlag & LLMLookUpFlagIgnoreMarks) == 0) 
				{
					uint16 markAttachType = (uint16)((lookupFlag & 0xFF00) >> 8);
					
					if ((markAttachType != 0) && (otf->gdef->markAttachClassDef != 0)) 
					{
						if(getMarkAttachClassType(otf, gid) != markAttachType)
						{
							return 0;
						}
					}
				}
				else
				{
					
					return 0;
				}
#endif 
				
				break;
				
			}
				
			default:
				return 1;
		}
	}
	
	return 1;
	
}

#ifdef ENABLE_OTF_GDEF
static int 
checkForFlags2(LLMGid gid, ClassType glyphClass, otfClass * otf, uint16 lookupFlag)
{
	if ((lookupFlag != 0) && (gid < 0xFFFE)) 
	{
		switch (glyphClass)
		{
			case DefaultClass:
				return 1;
				
			case BaseClass:
			case ComponentClass:
			{
				if ((lookupFlag & LLMLookUpFlagIgnoreBaseGlyphs) != 0)
				{
					return 0;
				}
				break;
			}
				
			case LigatureClass:
			{
				if ((lookupFlag & LLMLookUpFlagIgnoreLigatures) != 0)
				{
					return 0;
				}
				break;
			}
				
			case MarkClass:
			{
				if ((lookupFlag & LLMLookUpFlagIgnoreMarks) == 0) 
				{
					uint16 markAttachType = (uint16)((lookupFlag & 0xFF00) >> 8);
					
					if ((markAttachType != 0) && (otf->gdef->markAttachClassDef != 0)) 
					{
						if(getMarkAttachClassType(otf, gid) != markAttachType)
						{
							return 0;
						}
					}
				}
				
				break;
			}
				
			default:
				return 1;
		}
		
	}
	
	return 1;
	
}
#endif 

int
matchPattern(PlaceHolder * ph, otfClass * otf, uint16 compCount, InputStream * in, GidListNode * gStart, GidListNode * gEnd)
{
	uint16 index = 0;
	GidListNode * tmpNode;
	
	uint16 altIndex = 0;

	ph->complexMatchIndex = 0;
	tmpNode = ph->cNode->next;
	
	UNUSED(otf);
	UNUSED(gStart);

	while ((index < compCount) && (tmpNode != gEnd->next ))
	{
		if(checkForFlags(tmpNode->data.gid, otf, ph->lookupFlag))
		{
			if(tmpNode->data.gid != (LLMGid)ReadInt16(in))
			{
				return 0;
			}

			
			index ++;
		}
		else
		{
			ph->matchPatternGidSet[altIndex] = tmpNode->data.gid;
			altIndex ++;
		}

		
		tmpNode = tmpNode->next;

	}

	if(index == compCount)
	{
		
		ph->complexMatchIndex = (uint8)altIndex;
		
		
		return 1;
	}
	else
	{
		
		return 0;
	}

}


int
moveFromCurPosition(PlaceHolder * ph, uint16 offset)
{
	register GidListNode * cNode = ph->cNode;
	register uint16 index = 0;

	while((index < offset) && (cNode != (*ph->gEnd)->next))
	{
		cNode = cNode->next;
		index ++;
	}

	if(index == offset)
	{
		
		ph->curIndex = (uint16)(ph->curIndex + offset);
		ph->cNode = cNode;
		return 1;
	}

	return 0;

}


void
rewindPlaceHolder(register PlaceHolder * ph)
{
	
	if(ph->cNode != (*ph->gStart))
	{
		
		ph->curIndex = 0;

		ph->cNode = (*ph->gStart);

	}

	ph->isAltered = 0;

}


int
matchBackPattern(PlaceHolder * ph, uint16 backOffset, uint16 compCount, InputStream * in)
{
	
	if(compCount)
	{
		
		uint16 index = 0;
		GidListNode * tmpNode = ph->cNode;

		
		while((index < backOffset) && (tmpNode != *ph->gStart))
		{
			tmpNode = tmpNode->prev;
			index ++;
		}

		if(index == backOffset)
		{
			index = 0;

			
			while( (index < compCount) )
			{
				if(tmpNode->data.gid  != (LLMGid)ReadInt16(in))
				{
					return 0;
				}

				tmpNode = tmpNode->next;
				index ++;

			}

			if(index ==compCount)
			{
				return 1;
			}
		}

		
		return 0;
	}
	
	return 1;

}


int
matchAheadPattern(PlaceHolder * ph, uint16 aheadOffset, uint32 compCount, InputStream * in)
{
	
	if(compCount)
	{
		
		uint16 index = 0;
		GidListNode * tmpNode = ph->cNode;

		
		while((index < aheadOffset) && (tmpNode != *ph->gEnd))
		{
			tmpNode = tmpNode->next;
			index ++;
		}

		if(index == aheadOffset)
		{
			index = 0;

			while((index < compCount) && (tmpNode != (*ph->gEnd)->next))
			{
				if(tmpNode->data.gid  != (LLMGid)ReadInt16(in))
				{
					return 0;
				}

				tmpNode = tmpNode->next;
				index++;

			}

			if(index == compCount)
			{
				
				return 1;
			}

		}

		
		return 0;
	}
	
	return 1;

}

#ifdef ENABLE_OTF_GPOS

void
applyValueRecord(PlaceHolder *ph, ValueRecord * valueRecord, InputStream *in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
				 , uint8 move
#endif 
				 )
{

	F16Dot16 valueX;
	F16Dot16 valueY;
	register ReposData * reposData;
	register uint16 valueFormat = valueRecord->valueFormat;
	int16 deviceValue = 0;

	if(ph->cNode->data.rData == NULL)
	{
		ph->cNode->data.rData = LLM_NewReposData(ph->llManager);
		*ph->cNode->data.rData = freshReposData;
	}
#ifdef ENABLE_NATIVE_OTF
	else if(ph->isNativeOTFCall)
	{
		
		*ph->cNode->data.rData = freshReposData;
	}
#endif 

	
	reposData = ph->cNode->data.rData;

    
	if(hasXPlacement(valueFormat))
	{
		
		LLM_TransformXFunits(ph->llManager, valueRecord->xPlacement, &valueX, &valueY);
	 	reposData->xPos += valueX;
	}

	if(hasYPlacement(valueFormat))
	{
		T2K_TransformYFunits((T2K*)ph->scaler, valueRecord->yPlacement, &valueX, &valueY);
	 	reposData->yPos += valueY;
	}

	if(hasXAdvance(valueFormat))
	{
		
		LLM_TransformXFunits(ph->llManager, valueRecord->xAdvance, &valueX, &valueY);
		reposData->xAdvance += valueX;
	}

	if(hasYAdvance(valueFormat))
	{
		T2K_TransformYFunits((T2K*)ph->scaler, valueRecord->yAdvance, &valueX, &valueY);
		reposData->yAdvance += valueY;
	}

	if(hasXPlaDevice(valueFormat))
	{

		
		deviceValue = 0;

		
		LLM_TransformXFunits(ph->llManager, valueRecord->xPlacement, &valueX, &valueY);

		
		if(valueRecord->xPlaDevice != LLM_NULL_OFFSET)
		{

			
			Seek_InputStream(in, valueRecord->selfOffset + valueRecord->xPlaDevice);

			
			getDeviceValue(in, ph->scaler->xPixelsPerEm, &deviceValue);

		}


		
		reposData->xPos += (deviceValue + valueX);

	}

	if(hasYPlaDevice(valueFormat))
	{
		
		deviceValue = 0;

		
		T2K_TransformYFunits((T2K*)ph->scaler, valueRecord->yPlacement, &valueX, &valueY);

		
		if(valueRecord->yPlaDevice != LLM_NULL_OFFSET)
		{

			
			Seek_InputStream(in, valueRecord->selfOffset + valueRecord->yPlaDevice);

			
			getDeviceValue(in, ph->scaler->yPixelsPerEm, &deviceValue);

		}


		
		reposData->yPos += (deviceValue + valueY);

	}

	if(hasXAdvDevice(valueFormat))
	{
		
		deviceValue = 0;

		
		LLM_TransformXFunits(ph->llManager, valueRecord->xAdvance, &valueX, &valueY);

		
		if(valueRecord->xAdvDevice != LLM_NULL_OFFSET)
		{
			
			Seek_InputStream(in, valueRecord->selfOffset + valueRecord->xAdvDevice);

			
			getDeviceValue(in, ph->scaler->xPixelsPerEm, &deviceValue);

		}

		
		reposData->xAdvance += (deviceValue + valueX);

	}

	if(hasYAdvDevice(valueFormat))
	{
		
		deviceValue = 0;

		
		T2K_TransformYFunits((T2K*)ph->scaler, valueRecord->yAdvance, &valueX, &valueY);

		
		if(valueRecord->yAdvDevice != LLM_NULL_OFFSET)
		{
			
			Seek_InputStream(in, valueRecord->selfOffset + valueRecord->yAdvDevice);

			
			getDeviceValue(in, ph->scaler->yPixelsPerEm, &deviceValue);

		}

		
		reposData->yAdvance += (deviceValue + valueY);

	}

#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	if(hasHFactor(valueFormat))
	{
		
		reposData->htFactor = valueRecord->htFactor;

		if(!move)
		{
			
			return;
		}
	}
#endif 

	ph->curIndex ++;

	ph->cNode = ph->cNode->next;

	
	ph->isAltered = 1;

}
#endif 

#ifdef ENABLE_OTF_GDEF
int
getLastClassTypeGlyph(PlaceHolder *ph, otfClass * otf, LLMGid *glyphID, ClassType classType )
{

	register int16 index = 1;
	register ClassType cType;
	GidListNode * tmpNode = ph->cNode;

	
	if(tmpNode == (*ph->gStart))
	{
		return -1;
	}

	tmpNode = tmpNode->prev;

	
	do
	{
		
		cType = getClassType(ph->otf, tmpNode->data.gid);

		
		if(checkForFlags2(tmpNode->data.gid, cType, otf, ph->lookupFlag))
		{
			if(cType & classType)
			{
				*glyphID = tmpNode->data.gid;
				
				
				return index;
			}
			
			index ++;
			
		}

		tmpNode = tmpNode->prev;
		

	} while (tmpNode != (*ph->gStart)->prev);

	
	return -1;

}

#endif 

#ifdef ENABLE_OTF_GPOS

int
applyAndGetAnchor(PlaceHolder *ph, AnchorTable *anchorTable,
				  LLMGid glyphID , F16Dot16 *xValue, F16Dot16 *yValue,
				  InputStream * in)
{

	F16Dot16 valueX;
	F16Dot16 valueY;

	switch(anchorTable->format)
	{
	case 1:
		{
			
			LLM_TransformXFunits(ph->llManager, anchorTable->xCoordinate, &valueX, &valueY);
			*xValue = valueX;

			T2K_TransformYFunits((T2K*)ph->scaler, anchorTable->yCoordinate, &valueX, &valueY);
			*yValue = valueY;

			return 1;
		};

	case 2:
		{
			uint16 contourX;
			uint16 contourY;

			
#ifdef ENABLE_TTF_FONT
			if(LLM_GetContourCoords(ph->llManager, glyphID,
				                 anchorTable->component1, &contourX, &contourY))
			{
				
				LLM_TransformXFunits(ph->llManager, contourX, &valueX, &valueY);
				*xValue = valueX;

				T2K_TransformYFunits((T2K*)ph->scaler, contourY, &valueX, &valueY);
				*yValue = valueY;

			}
			else
#endif 
			{
				LLM_TransformXFunits(ph->llManager, anchorTable->xCoordinate, &valueX, &valueY);
				*xValue = valueX;

				T2K_TransformYFunits((T2K*)ph->scaler, anchorTable->yCoordinate, &valueX, &valueY);
				*yValue = valueY;
			}

			return 1;

		};

	case 3:
		{

			int16 deviceValue = 0;

			
			if(anchorTable->component1 != LLM_NULL_OFFSET)
			{
				
				Seek_InputStream(in, anchorTable->selfOffset + anchorTable->component1);
				
				getDeviceValue(in, ph->scaler->xPixelsPerEm, &deviceValue);

			}

			
			LLM_TransformXFunits(ph->llManager, anchorTable->xCoordinate, &valueX, &valueY);
			
			
			*xValue = deviceValue + valueX;

			deviceValue = 0;

			
			if(anchorTable->component2 != LLM_NULL_OFFSET)
			{
				
				Seek_InputStream(in, anchorTable->selfOffset + anchorTable->component2);
				
				getDeviceValue(in, ph->scaler->yPixelsPerEm, &deviceValue);

			}

			T2K_TransformYFunits((T2K*)ph->scaler, anchorTable->yCoordinate, &valueX, &valueY);
			
			
			*yValue = deviceValue + valueY;

			return 1;
		};

	}

	
	return 0;

}
#endif 


void
setApplyAndMoveByNum( PlaceHolder *ph, uint16 num)
{
	GidListNode * cNode = ph->cNode;
	uint16 index = 0;

	ph->isAltered = 1;
	LLM_CLIENT_ASSERT((ph->cNode->data.rData != NULL), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

	while((index < num) && (cNode != (*ph->gEnd)->next))
	{
		cNode = cNode->next;
		index ++;
	}

	if(index == num)
	{
		ph->cNode = cNode;
		ph->curIndex = (uint16)(ph->curIndex + num);
	}

}

uint8
ensureAvailableChars(PlaceHolder * ph, uint16 length)
{
	GidListNode * cNode = ph->cNode;
	uint16 index = 0;

	while((index < length) && (cNode != (*ph->gEnd)->next))
	{
		cNode = cNode->next;

		index ++;

	}

	if(index == length)
	{
		return 1;
	}
	else
	{
		return 0;
	}

}

uint8
ensureCoveredChars(PlaceHolder *ph, uint16 length)
{
	GidListNode * cNode = (*ph->gStart);
	uint16 index =0;

	
	do
	{
		cNode = cNode->next;
		index ++;

	} while( (index < length) && (cNode != ph->cNode->next));

	if(index >= length)
	{
		return 1;
	}

	return 0;
}


LLMGid
peekNextChar(PlaceHolder * ph)
{
	if((ph->cNode != (*ph->gEnd)) && (ph->cNode != (*ph->gEnd)->next))
	{
		return ph->cNode->next->data.gid;
	}

	return 0;
}


LLMGid
peekLastChar(PlaceHolder * ph)
{
	if(ph->cNode != (*ph->gStart))
	{
		return ph->cNode->prev->data.gid;
	}

	return 0;

}


uint16
getCurPosition(PlaceHolder * ph)
{
	return ph->curIndex;
}


void
moveToIndex(PlaceHolder *ph, uint16 index)
{
	register uint16 i = 0;
	register GidListNode * cNode = (*ph->gStart);

	while((i < index) && (cNode != (*ph->gEnd)->next))
	{
		cNode = cNode->next;
		i++;
	}

	if(i == index)
	{
		ph->curIndex = index;
		ph->cNode = cNode;
	}
}

#ifdef ENABLE_OTF_GPOS
ReposData *
getCurReposData(PlaceHolder *ph)
{

	if(ph->cNode->data.rData == NULL)
	{
		ph->cNode->data.rData = LLM_NewReposData(ph->llManager);
		*ph->cNode->data.rData = freshReposData;
	}

	return ph->cNode->data.rData;

}
#endif 


void
setFontInfo(PlaceHolder * ph,  const otfClass * otf, const T2K    *scaler)
{
	ph->otf = otf;
	ph->scaler = scaler;

}


int getNumGids(PlaceHolder * ph)
{
	int index = 0;
	GidListNode * tmpNode = (*ph->gStart);

	while(tmpNode != (*ph->gEnd)->next)
	{
		tmpNode = tmpNode->next;
		index ++;
	}

	return index;
}








GidListNodeType
getMappingInfoG (GidListNode * gSeed,
				 UniListNode * uStart, UniListNode * uEnd,
				 GidListNode * gStart, GidListNode * gEnd,
				 UniListNode ** uNode1, UniListNode ** uNode2,
				 GidListNode ** gNode1, GidListNode ** gNode2)
{
	uint8 mappingType = 0;
	register GidListNode * gNode;
	register GidListNode * g1;
	register GidListNode * gN;

	UNUSED(uEnd);

	gNode = gSeed->prev;

	if((gNode != gStart->prev) &&
	   ((gNode->data.uLink == NULL) ||
	    (gSeed->data.uLink == NULL) ||
		(gSeed->data.uLink == gNode->data.uLink) ||
		
		(gNode->data.uLink->data.gLink == gSeed)
		))
	{
		
		while((gNode->data.uLink == NULL) && (gNode != gStart->prev))
		{
			gNode = gNode->prev;
		}
	}
	else
	{
		gNode = gSeed;
	}

	
	g1 = gNode;

	gNode = g1->next;

	
	if((gNode != gEnd->next) && 
	   ((gNode->data.uLink == NULL) || 
	    (gNode->data.uLink == g1->data.uLink) ||
		
		(gNode->data.uLink->data.gLink == g1)
		))
	{
		while((gNode->data.uLink == NULL) && (gNode != gEnd->next))
		{
			gNode = gNode->next;
		}

		
		gN = gNode;
	}
	else
	{
		
		gN = g1;
	}

	
	*uNode1 = g1->data.uLink;
	*uNode2 = gN->data.uLink;

	if((g1 == gN) && (*uNode1 == *uNode2))
	{
		
		gNode = (GidListNode *)(*uNode2)->prev;

		
		if(((UniListNode *)gNode != uStart->prev) && ((((UniListNode *)gNode)->data.gLink == NULL) || (((UniListNode *)gNode)->data.gLink == g1)))
		{
			while((((UniListNode *)gNode)->data.gLink == NULL) && ((UniListNode *)gNode != uStart->prev))
			{
				gNode = gNode->prev;
			}

			
			*uNode1 = (UniListNode *)gNode;

		}

		
		if(*uNode1 == *uNode2)
		{
			mappingType = (uint8)GidCharOne2One;
		}
		else
		{
			mappingType = (uint8)GidCharOne2Many;
		}

		goto LABEL_RETURN_MAP_TYPE;

	}

	if((g1 != gN) && (*uNode1 == *uNode2))
	{
		
		mappingType = (uint8)GidCharMany2One;
		goto LABEL_RETURN_MAP_TYPE;
	}

	if((g1 != gN) && (*uNode1 != *uNode2))
	{
		
		mappingType = (uint8)GidCharMany2Many;
		gNode = (GidListNode *)(*uNode1);
		*uNode1 = *uNode2;
		*uNode2 = (UniListNode *)gNode;
		goto LABEL_RETURN_MAP_TYPE;
	}

LABEL_RETURN_MAP_TYPE:
	*gNode1 = g1;
	*gNode2 = gN;

	return (GidListNodeType)mappingType;

}


GidListNodeType
getMappingInfoU (UniListNode * uSeed,
				 UniListNode * uStart, UniListNode * uEnd,
				 GidListNode * gStart, GidListNode * gEnd,
				 UniListNode ** uNode1, UniListNode ** uNode2,
				 GidListNode ** gNode1, GidListNode ** gNode2
				 INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	
	uint8 mappingType = 0;
	register UniListNode * uNode;
	register UniListNode * u1;
	register UniListNode * uN;

	uNode = uSeed->next;

	UNUSED(gStart);

	
	if((uNode != uEnd->next) &&
	   ((uNode->data.gLink == NULL) ||
	    (uSeed->data.gLink == NULL) ||
		(uSeed->data.gLink == uNode->data.gLink) ||
		
		((uNode->data.gLink != NULL) && (uNode->data.gLink->data.uLink == uSeed))))
	{
		
		while((uNode->data.gLink == NULL) && (uNode != uEnd->next))
		{
			uNode = uNode->next;
		}
	}
	else
	{
		uNode = uSeed;
	}

	uN = uNode;

	uNode = uN->prev;

	
	if((uNode != uStart->prev) &&
	   ((uNode->data.gLink == NULL) ||
	    (uNode->data.gLink == uN->data.gLink) ||
		
		(uN->data.gLink->data.uLink == uNode)))
	{
		while((uNode->data.gLink == NULL) && (uNode != uStart->prev))
		{
			uNode = uNode->prev;
		}

		
		u1 = uNode;
	}
	else
	{
		
		u1 = uN;
	}

	
	*gNode1 = u1->data.gLink;
	LLM_CLIENT_ASSERT((*gNode1 != NULL), LLM_ERR_INTERNAL_PLACER, llmEnv);

	*gNode2 = uN->data.gLink;
	LLM_CLIENT_ASSERT((*gNode2 != NULL), LLM_ERR_INTERNAL_PLACER, llmEnv);

	if((u1 == uN) && (*gNode1 == *gNode2))
	{
		
		uNode = (UniListNode *)(*gNode1)->next;

		
		if(((GidListNode *)uNode != gEnd->next) && ((((GidListNode *)uNode)->data.uLink == NULL) || (((GidListNode *)uNode)->data.uLink == u1)))
		{
			while((((GidListNode *)uNode)->data.uLink == NULL) && ((GidListNode *)uNode != gEnd->next))
			{
				uNode = uNode->next;
			}

			
			*gNode2 = (GidListNode *)uNode;

		}

		
		if(*gNode1 == *gNode2)
		{
			mappingType = (uint8)GidCharOne2One;
		}
		else
		{
			mappingType = (uint8)GidCharMany2One;
		}

		goto LABEL_RETURN_MAP_TYPE;

	}

	if((u1 != uN) && (*gNode1 == *gNode2))
	{
		
		mappingType = (uint8)GidCharOne2Many;
		goto LABEL_RETURN_MAP_TYPE;
	}

	if((u1 != uN) && (*gNode1 != *gNode2))
	{
		
		mappingType = (uint8)GidCharMany2Many;
		goto LABEL_RETURN_MAP_TYPE;
	}

LABEL_RETURN_MAP_TYPE:
	*uNode1 = u1;
	*uNode2 = uN;

	return (GidListNodeType)mappingType;

}


GidListNodeType
setMappingInfo(UniListNode * uStart, UniListNode * uEnd,
			   GidListNode * gStart, GidListNode * gEnd
			   INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	register UniListNode * uNode = uStart;
	register GidListNode * gNode = gStart;

	while((uNode != uEnd) && (uNode != NULL))
	{
		uNode = uNode->next;
	}
	LLM_CLIENT_ASSERT((uNode != NULL), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

	while((gNode != gEnd) && (gNode != NULL))
	{
		gNode = gNode->next;
	}
	LLM_CLIENT_ASSERT((gNode != NULL), LLM_ERR_INTERNAL_PLACER, ph->llmEnv);

	
	if(gStart == gEnd)
	{
		if(uStart == uEnd)
		{
			
			gStart->data.uLink = uStart;
			uStart->data.gLink = gStart;
			return GidCharOne2One;
		}
		else
		{
			
			
			uNode = uStart->next;
			while(uNode != uEnd)
			{
				uNode->data.gLink = NULL;
				uNode = uNode->next;
			}

			
			uStart->data.gLink = gStart;
			uEnd->data.gLink = gStart;
			gStart->data.uLink = uEnd;

			return GidCharOne2Many;

		}
	}
	else
	{
		if(uStart == uEnd)
		{
			
			
			gNode = gStart->next;
			while(gNode != gEnd)
			{
				gNode->data.uLink = NULL;
				gNode = gNode->next;
			}

			
			gStart->data.uLink = uStart;
			uStart->data.gLink = gStart;
			gEnd->data.uLink = uStart;

			return GidCharMany2One;
		}
		else
		{
			

			
			uNode = uStart->next;
			while(uNode != uEnd)
			{
				uNode->data.gLink = NULL;
				uNode = uNode->next;
			}

			
			gNode = gStart->next;
			while(gNode != gEnd)
			{
				gNode->data.uLink = NULL;
				gNode = gNode->next;
			}

			
			uStart->data.gLink = gStart;
			gStart->data.uLink = uEnd;
			uEnd->data.gLink = gEnd;
			gEnd->data.uLink = uStart;

			return GidCharMany2Many;
		}
	}

}


#ifdef ENABLE_MATRA_ADJUST
void addMatraPre(PlaceHolder * ph, GidListNode * base, GidListNode * mPre)
{	
	if(ph->numAdjs == ph->lenAdjs)
	{
		ph->lenAdjs = ph->lenAdjs + (ph->lenAdjs >> 1);
		ph->phAdj = (PhMatraAdjustPair *)tsi_ReAllocMem(ph->mem, ph->phAdj, sizeof(PhMatraAdjustPair) * ph->lenAdjs);
	}
	
	ph->phAdj[ph->numAdjs].base = base;
	ph->phAdj[ph->numAdjs].mPre = mPre;
	
	ph->numAdjs = ph->numAdjs + 1;
	
}

void applyMpreAdjusts(PlaceHolder * ph)
{
	int index;
	register GidListNode * cNode;
	GidListNode * gEnd;
	register GidListNode * base;
	register GidListNode * mPre;
	GidListNode * g1;
	GidListNode * g2;
	GidListNode * gTmp;
	UniListNode * u1;
	UniListNode * u2;
	UniListNode * uTmp;
	uint8 flagBreak;
	GidListNode * lastNode = *ph->gStart;
		
	gEnd = (*ph->gEnd)->next;

	for(index = 0; index < ph->numAdjs; index ++)
	{
		base = ph->phAdj[index].base;
		mPre = ph->phAdj[index].mPre;
		
		cNode = lastNode;
		
		flagBreak = 0;
		
		while(cNode != gEnd)
		{
			if(!(flagBreak & 1) && (cNode == base))
			{
				flagBreak |= 1;
				
				if(flagBreak != 3)
				{
					cNode = *ph->gStart;
				}
				else 
				{
					break;
				}
			}
			else if(!(flagBreak & 2) && (cNode== mPre))
			{
				flagBreak |= 2;
				
				if(flagBreak != 3)
				{
					cNode = *ph->gStart;
				}
				else 
				{
					break;
				}				
			}
			
			cNode =cNode->next;
		}
		
		if(cNode != gEnd)
		{	
			lastNode = mPre->next;
			
			if(mPre->next != base)
			{
				
				getMappingInfoG(mPre, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uTmp, &g1, &gTmp);
				getMappingInfoG(base, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uTmp, &u2, &gTmp, &g2);
				
				
				if(g1 == mPre)
				{
					g1 = g1->next;
				}
				
				
				LLM_DELETE_GID_NODE(mPre, gTmp, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, NULL);
				LLM_ADD_NODE_BEFORE_GID_NODE(base, mPre, ph->gHead, ph->gTail, ph->gStart, ph->gEnd, ph->gListMan);
				
				
				setMappingInfo(u1, u2, g1, g2 INCLUDE_ARG_GRACEFULLY(ph));
			}
		}
		
	}
	
	
	ph->numAdjs = 0;
	
}

#endif 

#endif 


#ifdef ENABLE_BIDIR
uint8
getCurBLevel(PlaceHolder *ph)
{
	return ph->cNode->data.bLevel;
}
#endif 


#ifdef ENABLE_NATIVE_OTF
int
matchBackPatternReverse(PlaceHolder * ph, uint16 compCount, InputStream * in)
{
	
	if(compCount)
	{
		
		uint16 index = 0;
		GidListNode * tmpNode = ph->cNode->prev;

		while( (index < compCount) && (tmpNode != (*ph->gStart)->prev))
		{
			if(tmpNode->data.gid != (LLMGid)ReadInt16(in))
			{
				return 0;
			}

			tmpNode = tmpNode->prev;
			index ++;

		}

		if(index ==compCount)
		{
			return 1;
		}

		
		return 0;
	}
	
	return 1;

}
#endif 



