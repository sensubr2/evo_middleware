/*
 * LLMCharList.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMMemMan.c,v 1.12 2011/12/30 12:42:27 manish Exp $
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
#include LLM_LLMMEMMAN_HEADER

#define INC_CLIST_SIZE(value) (((value) + (value) + (value) + 1) >> 1)

#define CHECK_CHAR_LIST


struct LLMMemChunk_t
{
	struct LLMMemChunk_t * next;
	uint16 numChunks;
	uint16 isFull;
};

static LLMMemChunk * 
createCharList(tsiMemObject * mem, uint32 numChunks, uint32 nodeSize);


LLMMemMan * createMemMan(tsiMemObject * mem, uint32 nodeSize, uint32 initNumChunks  INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	LLMMemMan * memMan = (LLMMemMan*)tsi_AllocMem(mem, sizeof(LLMMemMan));

	nodeSize = ((nodeSize + 3) & ~0x03);
	memMan->nodeSize = nodeSize;
	memMan->mem = mem;
	memMan->head = createCharList(mem, initNumChunks, nodeSize);

#ifdef ENABLE_GRACEFUL_HANDLING
	memMan->llmEnv = llmEnv;
#endif 

	return memMan;

}

static LLMMemChunk * 
createCharList(tsiMemObject * mem, uint32 numChunks, uint32 nodeSize)
{
	LLMMemChunk * memChunk;
	uint8 * netMem;
	int i;
	int numSizeBytes = (((numChunks + 31) >> 3) & ~0x03);

	numChunks = (numChunks > 0xFFF0) ? 0xFFF0 : ((numChunks + 0x0F) & ~0x0F);

	netMem = (uint8*) tsi_AllocMem(mem, sizeof(LLMMemChunk) + numSizeBytes + (numChunks * nodeSize));
	CLIENT_ASSERT(netMem != NULL);

	memChunk = (LLMMemChunk *)netMem;
	memChunk->next = NULL;
	memChunk->numChunks = (uint16)(numChunks);
	memChunk->isFull = 0;

	netMem += sizeof(LLMMemChunk);

	for( i = 0; i < numSizeBytes; i++)
	{
		netMem[i] = 0;
	}

	return memChunk;

}


uint8 * 
newMemListNode( LLMMemMan * memMan)
{
	register uint8 * tmpPtr;
	register uint32 i;
	register LLMMemChunk * node = memMan->head;
	register uint32 j;

	CLIENT_ASSERT(node != NULL);
	
	while(node != NULL)
	{
		if(node->isFull == 0)
		{
			
			tmpPtr = (uint8*)node + sizeof(LLMMemChunk);
			
			
			node->numChunks = (uint16)(node->numChunks >> 4);
			
			
			for(i = 0; (i < node->numChunks) && (((uint16*)tmpPtr)[i] == 0xFFFF); i++);
			
			
			node->numChunks = (uint16)(node->numChunks << 4);

			if(i < (uint32)(node->numChunks >> 4))
			{
				i = i + i;
				
				if(tmpPtr[i] == 0xFF)
				{
					i ++;
#ifdef CHECK_CHAR_LIST
					CLIENT_ASSERT(tmpPtr[i] != 0xFF);
#endif 
				}
				
				for(j = 0; j < 8; j++)
				{
					if( (tmpPtr[i] & (0x80 >> j)) == 0)
					{
						
						
						tmpPtr[i] |= (0x80 >> j);
						break;
					}
				}

#ifdef CHECK_CHAR_LIST
				
				CLIENT_ASSERT(j != 8);
#endif 

				tmpPtr = tmpPtr + (((node->numChunks + 31) >> 3) & ~0x03);
			
#ifdef CHECK_CHAR_LIST
				
				CLIENT_ASSERT((((uintptr_w)(tmpPtr + ((i << 3) + j)*memMan->nodeSize)) & 0x03) == 0);
#endif 
				
				return (uint8*)(tmpPtr + ((i << 3) + j)*memMan->nodeSize);
			}
			else
			{
				node->isFull = 1;
			}

		}

		
		node = node->next;

	}

	
	node = createCharList(memMan->mem, INC_CLIST_SIZE(memMan->head->numChunks), memMan->nodeSize);

	node->next = memMan->head;
	
	memMan->head = node;

	
	tmpPtr = (uint8*)((uint8*)node + sizeof(LLMMemChunk));

	
	tmpPtr[0] |= 0x80;

	tmpPtr = tmpPtr + (((node->numChunks + 31) >> 3) & ~0x03);

#ifdef CHECK_CHAR_LIST
	
	CLIENT_ASSERT((((uintptr_w)tmpPtr) & 0x03) == 0);
#endif 

	return tmpPtr;

}

void deleteMemMan (LLMMemMan * memMan INCLUDE_ARG_GRACEFULLY(int * errCode))
{
	LLMMemChunk * node = memMan->head;
	tsiMemObject * mem = memMan->mem;

	LLM_SetMemManError((node != NULL), errCode);

	while(node != NULL)
	{
		memMan->head = node->next;

		
		tsi_DeAllocMem(mem, node);

		
		node = memMan->head;
	}

	tsi_DeAllocMem(mem, memMan);

}


void resetMemMan (LLMMemMan * memMan INCLUDE_ARG_GRACEFULLY(int * errCode))
{
	LLMMemChunk * node = memMan->head;
	uint32 i;
	uint8 * data;

	LLM_SetMemManError((node != NULL), errCode);

	while(node != NULL)
	{
		data = (uint8*) node;
		data += sizeof(LLMMemChunk);
		node->isFull = 0;

		for( i = 0; i < (uint32)(((node->numChunks + 31) >> 3) & ~0x03); i++)
		{
			data[i] = 0;
		}

		node = node->next;
	}

}


int 
deleteMemListNode(LLMMemMan * memMan, uint8 * pNode)
{
	register LLMMemChunk * node = memMan->head;
	register uint8 * tmpPtr = NULL;
	register uint32 fIndex;

	
	while(node != NULL)
	{
		
		tmpPtr = (uint8*)((uint8*)node + sizeof(LLMMemChunk) + (((node->numChunks + 31) >> 3) & ~0x03));

		
		if(((uintptr_w)(pNode) >= (uintptr_w)tmpPtr) && ((uintptr_w)(pNode) <= (uintptr_w)(tmpPtr + memMan->nodeSize * node->numChunks)))
		{
			
			break;
		}

		
		node = node->next;

	}

	
	if(node != NULL)
	{
		
		fIndex = ((uintptr_w)(pNode) - (uintptr_w)(tmpPtr))/memMan->nodeSize;
		tmpPtr = (uint8*)((uint8*)node + sizeof(LLMMemChunk) + (fIndex >> 3));
		
#ifdef CHECK_CHAR_LIST
		CLIENT_ASSERT((*tmpPtr) & (0x80 >> (fIndex & 0x07)));
#endif 
		
		
		*tmpPtr = (uint8)(*tmpPtr & ((~(0x80 >> (fIndex & 0x07))) & 0xff));
		node->isFull = 0;
	}
		
	return 0;

}



