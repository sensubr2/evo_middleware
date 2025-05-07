/*
 * LLMCharList.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMList.c,v 1.18 2012/02/09 14:21:47 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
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
#include LLM_LLMANAGERPRVT_HEADER
#include LLM_LLMLIST_HEADER
#ifndef ENABLE_OPENTYPE_SUPPORT
#include LLM_SHAPING_HEADER
#endif 



static const LLMListNode FreshCharListNode = { 
	NULL,				
	NULL				
};

static const ReposData    freshReposData  = {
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

static const GidListNodeData freshGidListNodeData  = { 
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

#if 0
LLMListNode * 
addCharListNode(LLMListNode ** head, LLMMemMan * memMan)
{
	CLIENT_ASSERT(head != NULL);

	if((*head) == NULL)
	{
		
		(*head) = (LLMListNode *) newMemListNode(memMan);
		*(*head) = FreshCharListNode;

		(*head)->next = *head;
		(*head)->prev = *head;

		return (*head);

	}
	else
	{
		LLMListNode * node = (LLMListNode *)newMemListNode(memMan);
		LLMListNode * pHead = *head;

		CLIENT_ASSERT(node != NULL);
		*node = FreshCharListNode;
		
		pHead->prev->next = node;
		node->prev = pHead->prev;
		node->next = pHead;
		pHead->prev = node;

		return node;

	}

}


LLMListNode * 
addAfterCharListNode(LLMListNode * pNode, LLMListNode ** pHead, 
					 LLMListNode ** pStart, LLMListNode ** pEnd, 
					 LLMMemMan * memMan)
{
	LLMListNode * node = (LLMListNode * ) newMemListNode(memMan);

	CLIENT_ASSERT(node != NULL);
	*node = FreshCharListNode;

	if(pNode == NULL)
	{
		CLIENT_ASSERT(*pHead == NULL);
		CLIENT_ASSERT(*pStart == NULL);
		CLIENT_ASSERT(*pEnd == NULL);
		
		*pHead = node;
		*pStart = node;
		*pEnd = node;
		node->next = node;
		node->prev = node;

	}
	else
	{
		node->next = pNode->next;
		node->prev = pNode;
		pNode->next = node;

		if(pNode == *pEnd)
		{
			*pEnd = node;
		}
		
		if(node->next != NULL)
		{
			node->next->prev = node;
		}
	}

	return node;

}


LLMListNode * 
addBeforeCharListNode(LLMListNode * pNode, LLMListNode ** pHead, 
					  LLMListNode ** pStart, LLMListNode ** pEnd, 
					  LLMMemMan * memMan)
{
	LLMListNode * node = (LLMListNode *) newMemListNode(memMan);
	
	CLIENT_ASSERT(node != NULL);
	*node = FreshCharListNode;
	
	if(pNode == NULL)
	{
		CLIENT_ASSERT(*pHead == NULL);
		CLIENT_ASSERT(*pStart == NULL);
		CLIENT_ASSERT(*pEnd == NULL);
		
		*pHead = node;
		*pStart = node;
		*pEnd = node;
		node->next = node;
		node->prev = node;

	}
	else
	{
		node->next = pNode;
		node->prev = pNode->prev;
		pNode->prev = node;
		
		if(node->prev != NULL)
		{
			node->prev->next = node;
		}

		if(pNode == *pHead)
		{
			CLIENT_ASSERT(pNode == *pStart);
			*pHead = node;
		}

		if(pNode == *pStart)
		{
			*pStart = node;
		}
		
	}
	
	return node;
	
}
#endif


#if 0
LLMListNode * 
detachCharListNode(LLMListNode * pNode, LLMListNode ** pStart, LLMListNode ** pEnd)
{
	CLIENT_ASSERT((pNode->next != pNode) && (pNode->prev != pNode));

	if(*pStart == pNode)
	{
		*pStart = pNode->next;
	}

	if(*pEnd == pNode)
	{
		*pEnd = pNode->prev;
	}

	pNode->prev->next = pNode->next;
	pNode->next->prev = pNode->prev;

	return pNode;

}
#endif 

#if 0
LLMListNode * 
deleteCharListNode(LLMListNode * pNode, LLMListNode ** pHead, LLMListNode ** pStart, 
				   LLMListNode ** pEnd, LLMMemMan * memMan)
{
	CLIENT_ASSERT(pNode != NULL);

	if(*pEnd == pNode)
	{
		*pEnd = pNode->prev;
	}

	if(pNode == *pHead)
	{
		
		CLIENT_ASSERT(*pHead == *pStart);

		if(pNode->next == pNode)
		{
			
			*pHead = NULL;
			*pStart = *pEnd = NULL;
		}
		else
		{
			*pHead = pNode->next;
			*pStart = *pHead;

			pNode->next->prev = pNode->prev;
			pNode->prev->next = pNode->next;

		}
	}
	else
	{
		if(pNode == *pStart)
		{
			CLIENT_ASSERT(pHead != pStart);
			CLIENT_ASSERT(pNode->next != pNode);
			*pStart = pNode->next;
		}
		
		pNode->prev->next = pNode->next;
		pNode->next->prev = pNode->prev;
	}

	deleteMemListNode(memMan, (uint8*)pNode);

	return pNode->next;

}
#endif

GidListNode * 
addGidListNode(GidListNode ** head, GidListNode ** tail, LLMMemMan * memMan)
{
	GidListNode * cNode;
	
	cNode = (GidListNode *)LLMADDNODEL(head, tail, memMan);
	LLM_CLIENT_ASSERT((cNode != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

	
	LLM_COPY_OBJECT(cNode->data, freshGidListNodeData);

	cNode->data.gsubTags = NULL;
	
	cNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
	cNode->data.relData = LpBase;
#endif 

#ifdef ENABLE_BIDIR
	if(cNode->prev != NULL)
	{
		cNode->prev->data.dNext = cNode;
	}

	cNode->data.dNext = cNode->next;
	cNode->data.dPrev = cNode->prev;
#endif 

	return cNode;

}

GidListNode * addBeforeGidListNode(GidListNode * pNode, GidListNode ** pHead, 
								   GidListNode ** pTail, GidListNode **pStart, 
								   GidListNode **pEnd, LLMMemMan * memMan)
{
	GidListNode * cNode;
	LLM_ADD_BEFORE_GID_NODE(pNode, cNode, pHead, pTail, pStart, pEnd, memMan);

	LLM_CLIENT_ASSERT((cNode != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

	
	LLM_COPY_OBJECT(cNode->data, freshGidListNodeData);

	cNode->data.gsubTags = NULL;
	
	cNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
	cNode->data.relData = LpBase;
#endif 

	return cNode;

}

GidListNode * addAfterGidListNode(GidListNode * pNode, GidListNode ** pHead, 
								   GidListNode ** pTail, GidListNode **pStart, 
								   GidListNode **pEnd, LLMMemMan * memMan)
{
	GidListNode * cNode ;
	LLM_ADD_AFTER_GID_NODE(pNode, cNode, pHead, pTail, pStart, pEnd, memMan);

	LLM_CLIENT_ASSERT((cNode != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

	
	LLM_COPY_OBJECT(cNode->data,freshGidListNodeData);

	cNode->data.gsubTags = NULL;
	cNode->data.rData = NULL;

#ifdef ENABLE_MANUAL_POSITIONING
	cNode->data.relData = LpBase;
#endif 

	return cNode;

}



LLMListNode * 
llmAddNodeL(LLMListNode ** head, LLMListNode ** tail, LLMMemMan * memMan)
{
	LLM_CLIENT_ASSERT((head != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
	LLM_CLIENT_ASSERT((tail != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

	if((*head) == NULL)
	{
		LLM_CLIENT_ASSERT((*tail == NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

		
		(*head) = (LLMListNode *) newMemListNode(memMan);
		*(*head) = FreshCharListNode;

		(*head)->next = NULL;
		(*head)->prev = NULL;
		*tail = *head;

		return (*head);

	}
	else
	{
		LLMListNode * node = (LLMListNode *)newMemListNode(memMan);

		LLM_CLIENT_ASSERT((node != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		LLM_CLIENT_ASSERT((*tail != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

		*node = FreshCharListNode;
		
		node->prev = *tail;
		(*tail)->next = node;
		
		*tail = node;
		
	
		return node;

	}
}

LLMListNode * 
llmAddAfterNodeL(LLMListNode * pNode, LLMListNode * cNode, LLMListNode ** pHead, LLMListNode ** pTail, LLMListNode ** pStart, LLMListNode ** pEnd, LLMMemMan * memMan)
{
	LLMListNode * node;

	
	if(cNode == NULL)
	{
		node = (LLMListNode *) newMemListNode(memMan);
		LLM_CLIENT_ASSERT((node != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		*node = FreshCharListNode;
	}
	else 
	{
		node = cNode;
	}

	if(pNode == NULL)
	{
		LLM_CLIENT_ASSERT(((*pHead == NULL ) && (*pTail == NULL)), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		LLM_CLIENT_ASSERT((((pStart == NULL) || (*pStart == NULL)) && ((pEnd == NULL) || (*pEnd  == NULL))), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		
		*pHead = node;
		*pTail = node;

		if(pStart != NULL)
		{
			*pStart = node;
		}

		if(pEnd != NULL)
		{
			*pEnd = node;
		}

		node->next = NULL;
		node->prev = NULL;

	}
	else
	{
		node->next = pNode->next;
		node->prev = pNode;
		pNode->next = node;
		
		if(node->next != NULL)
		{
			node->next->prev = node;
		}

		if(pNode == *pTail)
		{
			
			
			*pTail = node;
		}

		if((pEnd != NULL) && (pNode == *pEnd))
		{
			*pEnd = node;
		}

		
		if((pStart != NULL) && (*pStart == NULL))
		{
			*pStart = node;
			*pEnd = node;
		}

	}

	return node;

}

LLMListNode * 
llmAddBeforeNodeL(LLMListNode * pNode, LLMListNode * cNode, LLMListNode ** pHead, LLMListNode ** pTail, LLMListNode ** pStart, LLMListNode ** pEnd, LLMMemMan * memMan)
{
	LLMListNode * node;
	
	
	if(cNode == NULL)
	{
		node = (LLMListNode *) newMemListNode(memMan);
		LLM_CLIENT_ASSERT((node != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		*node = FreshCharListNode;
	}
	else 
	{
		node = cNode;
	}
	
	if(pNode == NULL)
	{
		LLM_CLIENT_ASSERT(((*pHead == NULL) && (*pTail == NULL)), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		LLM_CLIENT_ASSERT(((*pStart == NULL) && (*pEnd == NULL)), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
		
		*pHead = node;
		*pTail = node;
		*pStart = node;
		*pEnd = node;
		node->next = NULL;
		node->prev = NULL;

	}
	else
	{
		node->next = pNode;
		node->prev = pNode->prev;
		pNode->prev = node;
		
		if(node->prev != NULL)
		{
			node->prev->next = node;
		}

		if(pNode == *pHead)
		{
			
			*pHead = node;
		}

		if(pNode == *pStart)
		{
			*pStart = node;
		}

		if(*pStart == NULL)
		{
			
			*pStart = node;
			*pEnd = node;
		}
		
	}
	
	return node;
	
}

LLMListNode * 
llmDeleteNodeL(LLMListNode * pNode, LLMListNode ** pHead, LLMListNode ** pTail, LLMListNode ** pStart, LLMListNode ** pEnd, LLMMemMan * memMan)
{
	LLM_CLIENT_ASSERT((pNode != NULL), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);

	if((*pTail == pNode) || ((pEnd != NULL) && (*pEnd == pNode)))
	{
		if(*pTail == pNode)
		{
			LLM_CLIENT_ASSERT(((pEnd == NULL) || (*pEnd == pNode)), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
			*pTail = pNode->prev;
			
			if(*pTail != NULL)
			{
				(*pTail)->next = NULL;
			}
		}

		if((pStart != NULL) && (pEnd != NULL))
		{
			if(*pEnd != *pStart)
			{
				*pEnd = pNode->prev;
			}
			else
			{
				*pEnd = NULL;
				*pStart = NULL;
			}
		}

	}

	if((pNode == *pHead) || ((pStart != NULL) && (pNode == *pStart)))
	{
		if(pNode == *pHead)
		{
			
			LLM_CLIENT_ASSERT((((pStart == NULL) || (*pStart == NULL) || (*pHead == *pStart))), LLM_ERR_INTERNAL_LIST, memMan->llmEnv);
			
			
			*pHead = pNode->next;

			if(*pHead != NULL)
			{
				(*pHead)->prev = NULL;
			}
		}

		if((pStart != NULL) && (*pStart != NULL))
		{
			*pStart = pNode->next;
		}
	}
	
	
	{
		if(pNode->prev != NULL)
		{
			pNode->prev->next = pNode->next;
		}
		
		if(pNode->next != NULL)
		{
			pNode->next->prev = pNode->prev;
		}
	}

#ifdef ENABLE_MATRA_ADJUST
	
	if(memMan == NULL)
	{
		return pNode;
	}
	else 
#endif 
	{
		deleteMemListNode(memMan, (uint8*)pNode);
		return pNode->next;
	}
	
}



