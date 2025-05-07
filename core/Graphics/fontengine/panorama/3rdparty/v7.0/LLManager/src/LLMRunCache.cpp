/*
 * LLMRunCache.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMRunCache.cpp,v 1.5 2011/12/30 12:42:27 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Manish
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


#ifdef ENABLE_RUNDATA_CACHE

RunDataListNode *
LLManager::searchRunDataPtr(RunDataListNode * oldRunDataPtr, uint8 * isSameDataNode)
{
	RunDataListNode * runDataNode = this->runDataHead;
	RunDataListNode * lastRunKeyHead, * nextRunKeyHead;
	uint8 keyFound = FALSE;
	uint32 runKey = 0;

	
	runKey = calculateRunKey(&oldRunDataPtr->data);


	if(runDataNode == NULL)
	{
		
		runDataNode = (RunDataListNode *) LLMADDNODEL(&this->runDataHead, &this->runDataTail, this->runDataMemMan);

		LLM_COPY_OBJECT(runDataNode->data, (oldRunDataPtr->data));

		runDataNode->data.numRuns = 1;
		runDataNode->data.runKey = runKey;

		return runDataNode;
	}

	
	
	while(runDataNode->data.nextKeyRun)
	{
		if((runDataNode->data.runKey == runKey)
			 && (runDataNode->data.style == oldRunDataPtr->data.style))
		{
			keyFound = TRUE;
			break;
		}
		runDataNode = runDataNode->data.nextKeyRun;
	}

	lastRunKeyHead = runDataNode;
	nextRunKeyHead = lastRunKeyHead->data.nextKeyRun;

	if(keyFound || 
	   ((runDataNode->data.runKey == runKey)
	    && (runDataNode->data.style == oldRunDataPtr->data.style)))
	{
		

		uint8 useSamePtr = FALSE;
		keyFound = TRUE;

		while(runDataNode != nextRunKeyHead)
		{
			if(compareRunData(&oldRunDataPtr->data, &runDataNode->data))
			{
				if(runDataNode != oldRunDataPtr)
				{
					
					runDataNode->data.numRuns++;

					
					this->checkAndDeleteRunDataListNode(oldRunDataPtr);
					return runDataNode;
				}
				else if(oldRunDataPtr->data.numRuns == 1)
				{
					useSamePtr = TRUE;
				}
			}

			runDataNode = runDataNode->next;

		}
		
		
		if(useSamePtr)
		{
			*isSameDataNode = TRUE;
			return oldRunDataPtr;
		}
	}


	

	if(nextRunKeyHead == NULL)
	{
		runDataNode = this->runDataTail;
	}
	else
	{
		runDataNode = nextRunKeyHead->prev;
	}

	runDataNode = (RunDataListNode *)LLMADDAFTERNODEL(runDataNode, &this->runDataHead, &this->runDataTail, &this->runDataHead, &this->runDataTail, this->runDataMemMan);

	LLM_COPY_OBJECT(runDataNode->data, oldRunDataPtr->data);
	
	runDataNode->data.numRuns = 1;
	runDataNode->data.runKey = runKey;
	
	
	runDataNode->data.nextKeyRun = NULL;

	if(!keyFound)
	{
		LLM_AssureInternalState((lastRunKeyHead->data.nextKeyRun == NULL), LLM_ERR_INTERNAL_RUN_DATA_CACHE);
		lastRunKeyHead->data.nextKeyRun = runDataNode;
	}

	
	if(this->checkAndDeleteRunDataListNode(oldRunDataPtr))
		*isSameDataNode = TRUE;

	return runDataNode;
}


uint8
LLManager::checkAndDeleteRunDataListNode(RunDataListNode * runDataNode)
{
	
	if(runDataNode && (!(--runDataNode->data.numRuns)))
	{
		RunDataListNode * tempRunData = this->runDataHead;
		RunDataListNode * prevKeyRun = NULL;

		while(tempRunData)
		{
			
			if(tempRunData->data.nextKeyRun == runDataNode)
			{
				
				prevKeyRun = tempRunData;
			}
			tempRunData = tempRunData->data.nextKeyRun;
		}

		if(prevKeyRun)
		{
			
			prevKeyRun->data.nextKeyRun = runDataNode->next;
		}

		if(((prevKeyRun) || (runDataNode == this->runDataHead)) && (runDataNode->next != runDataNode->data.nextKeyRun))
		{
			
			runDataNode->next->data.nextKeyRun = runDataNode->data.nextKeyRun;
		}

		LLMDELETENODEL(runDataNode, &this->runDataHead, &this->runDataTail, NULL, NULL, this->runDataMemMan);

		return TRUE;
	}

	return FALSE;
}


uint32
LLManager::calculateRunKey(RunData * rData)
{
	

	
	
	
	
	return (uint32)(
#ifdef ENABLE_MULTIMODE_GLYPH_CACHING
#ifndef LLM_COLOR_FORMAT_MONO
		  ((uint32)(rData->aliasingMode << 30) & 0xC0000000)  |
#endif 
#endif 
#ifdef LLM_NEED_SCRIPT
		  ((uint32)(rData->script << 22) & 0x3FC00000) |
#endif 
		  (((uint32)LLM_GET_INT_FONTSIZE(rData->size) << 11) & 0x003FF800) |
		  (((uint32)rData->fontID) & 0x000007FF) );

}


int
LLManager::compareRunData(RunData * rData1, RunData * rData2)
{

	return(

#ifdef LLM_NEED_SCRIPT
				   (rData1->lang == rData2->lang)
#endif 
#ifndef LLM_NO_COLOR_LCD_FILTERS
				&& (rData1->bColor == rData2->bColor)
				&& (rData1->fColor == rData2->fColor)
#endif 
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
				&& (rData1->interCharSpace == rData2->interCharSpace)
#endif 
				&& (rData1->deltaY == rData2->deltaY)

#ifdef ENABLE_LINE_COLOR
				&& (rData1->lineColorArray[0] == rData2->lineColorArray[0])
				&& (rData1->lineColorArray[1] == rData2->lineColorArray[1])
				&& (rData1->lineColorArray[2] == rData2->lineColorArray[2])
#endif 
#ifdef ENABLE_COLORBORDERS
				&& (rData1->borderColor == rData2->borderColor)
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
				&& (rData1->shadowColor == rData2->shadowColor)
#endif 
#ifdef ENABLE_LINES_STYLES
				&& (rData1->lineStyle == rData2->lineStyle)
#endif 
#ifdef ENABLE_RUN_LEVEL_ALPHA
				&& (rData1->alphaFactor == rData2->alphaFactor)
#endif 
#endif 
#ifdef ENABLE_LLM_EXTENSION
				&& (rData1->oriStyle == rData2->oriStyle)
#endif 
#ifdef ENABLE_BIDIR
				&& (rData1->bLevel == rData2->bLevel)
#endif 
#ifdef ENABLE_RUN_LEVEL_OTF
				&& (rData1->gsubposPtr == rData2->gsubposPtr)
#endif 

	);

}



void
LLManager::copyRun ( RunListNode * run1, RunListNode * run2, uint8 incNumRuns)
{
	run1->data.ascent = run2->data.ascent;
	run1->data.height = run2->data.height;
	LLM_SET_L_TO_R(run1, LLM_GET_L_TO_R(run2) ? 1 : 0);

#ifdef ENABLE_CUSTOMRUN
	run1->data.objType = run2->data.objType;
	run1->data.imageIndex = run2->data.imageIndex;
#endif 

	if(incNumRuns)
	{
		
		checkAndDeleteRunDataListNode(run1->data.runDataPtr);

		run2->data.runDataPtr->data.numRuns++;
	}

		run1->data.runDataPtr = run2->data.runDataPtr;
}


int
LLManager::compareRuns ( RunListNode * run1, RunListNode * run2)
{
	return (
			(run1->data.runDataPtr == run2->data.runDataPtr)
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_ANCHOR_RUN
			&& (run1->data.deltaX == run2->data.deltaX)
#endif 
#endif 
#ifdef ENABLE_CUSTOMRUN
			&& (run1->data.objType == 0)
			&& (run2->data.objType == 0)
#endif 
			) ;

}

#else		


void
LLManager::copyRun ( RunListNode * run1, RunListNode * run2)
{
#ifdef LLM_NEED_SCRIPT
	run1->data.rData.script = run2->data.rData.script;
	run1->data.rData.lang   = run2->data.rData.lang;
#endif 

	run1->data.rData.fontID = run2->data.rData.fontID;
	run1->data.rData.size = run2->data.rData.size;
	run1->data.rData.style = run2->data.rData.style;
	run1->data.ascent = run2->data.ascent;
	run1->data.height = run2->data.height;
	LLM_SET_L_TO_R(run1, LLM_GET_L_TO_R(run2) ? 1 : 0);

#ifndef LLM_NO_COLOR_LCD_FILTERS
	run1->data.rData.fColor = run2->data.rData.fColor;
	run1->data.rData.bColor = run2->data.rData.bColor;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
	run1->data.rData.interCharSpace = run2->data.rData.interCharSpace;
#endif 
	run1->data.rData.deltaY		  = run2->data.rData.deltaY;
#ifdef ENABLE_LINES_STYLES
	run1->data.rData.lineStyle = run2->data.rData.lineStyle;
#endif 
#endif 

#ifdef ENABLE_BIDIR
	run1->data.rData.bLevel = run2->data.rData.bLevel;
#endif 
#ifdef ENABLE_LLM_EXTENSION
	run1->data.rData.oriStyle = run2->data.rData.oriStyle;
#endif 

#ifdef ENABLE_CUSTOMRUN
	run1->data.objType = run2->data.objType;
	run1->data.imageIndex = run2->data.imageIndex;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_LINE_COLOR
	run1->data.rData.lineColorArray[0] = run2->data.rData.lineColorArray[0];
	run1->data.rData.lineColorArray[1] = run2->data.rData.lineColorArray[1];
	run1->data.rData.lineColorArray[2] = run2->data.rData.lineColorArray[2];
#endif 

#ifdef ENABLE_COLORBORDERS
	run1->data.rData.borderColor = run2->data.rData.borderColor;
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	run1->data.rData.shadowColor = run2->data.rData.shadowColor;
#endif 
#ifdef ENABLE_RUN_LEVEL_ALPHA
	run1->data.rData.alphaFactor = run2->data.rData.alphaFactor;
#endif 
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	run1->data.rData.aliasingMode = run2->data.rData.aliasingMode;
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
	run1->data.rData.gsubposPtr = run2->data.rData.gsubposPtr;
#endif 
}


int
LLManager::compareRuns ( RunListNode * run1, RunListNode * run2)
{
	return (
#ifdef LLM_NEED_SCRIPT
			(run1->data.rData.script == run2->data.rData.script) &&
			(run1->data.rData.lang == run2->data.rData.lang)	 &&
#endif 
	        (run1->data.rData.size == run2->data.rData.size)     &&
	        (run1->data.rData.style == run2->data.rData.style)   &&
	        (run1->data.rData.fontID == run2->data.rData.fontID)
#ifndef LLM_NO_COLOR_LCD_FILTERS
	        && (run1->data.rData.bColor == run2->data.rData.bColor)
	        && (run1->data.rData.fColor == run2->data.rData.fColor)
#endif 
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
			&& (run1->data.rData.interCharSpace == run2->data.rData.interCharSpace)
#endif 
			&& (run1->data.rData.deltaY == run2->data.rData.deltaY)
#ifdef ENABLE_ANCHOR_RUN
			&& (run1->data.deltaX == run2->data.deltaX)
#endif 
#ifdef ENABLE_LINE_COLOR
	&& (run1->data.rData.lineColorArray[0] == run2->data.rData.lineColorArray[0])
	&& (run1->data.rData.lineColorArray[1] == run2->data.rData.lineColorArray[1])
	&& (run1->data.rData.lineColorArray[2] == run2->data.rData.lineColorArray[2])
#endif 
#ifdef ENABLE_COLORBORDERS
	&& (run1->data.rData.borderColor == run2->data.rData.borderColor)
#endif 
#ifdef ENABLE_T2K_TV_EFFECTS
	&& (run1->data.rData.shadowColor == run2->data.rData.shadowColor)
#endif 
#ifdef ENABLE_LINES_STYLES
			&& (run1->data.rData.lineStyle == run2->data.rData.lineStyle)
#endif 
#ifdef ENABLE_RUN_LEVEL_ALPHA
			&& (run1->data.rData.alphaFactor == run2->data.rData.alphaFactor)
#endif 
#endif 
#ifdef ENABLE_LLM_EXTENSION
			&& (run1->data.rData.oriStyle == run2->data.rData.oriStyle)
#endif 
#ifdef ENABLE_CUSTOMRUN
			&& (run1->data.objType == 0)
			&& (run2->data.objType == 0)
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	&& (run1->data.rData.aliasingMode == run2->data.rData.aliasingMode)
#endif 
#ifdef ENABLE_BIDIR
	&& (run1->data.rData.bLevel == run2->data.rData.bLevel)
#endif 
#ifdef ENABLE_RUN_LEVEL_OTF
	&& (run1->data.rData.gsubposPtr == run2->data.rData.gsubposPtr)
#endif 		
) ;

}

#endif 


void
LLManager::modifyRunFontID(RunListNode * runNode, uint16 fontID)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldFontID = oldRunDataPtr->data.fontID;

	
	oldRunDataPtr->data.fontID = fontID;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.fontID = oldFontID;
	}
#else
	runNode->data.rData.fontID = fontID;
#endif 
}


void
LLManager::modifyRunSize(RunListNode * runNode, LLM_FONTSIZE_TYPE size)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	LLM_FONTSIZE_TYPE oldSize = oldRunDataPtr->data.size;

	
	oldRunDataPtr->data.size = size;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.size = oldSize;
	}
#else
	runNode->data.rData.size = size;
#endif 
}


#ifdef LLM_NEED_SCRIPT
void
LLManager::modifyRunScript(RunListNode * runNode, uint16 script)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldScript = oldRunDataPtr->data.script;

	
	oldRunDataPtr->data.script = script;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.script = oldScript;
	}
#else
	runNode->data.rData.script = script;
#endif 
}


void
LLManager::modifyRunLang(RunListNode * runNode, uint16 lang)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldLang = oldRunDataPtr->data.lang;

	
	oldRunDataPtr->data.lang = lang;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.lang = oldLang;
	}
#else
	runNode->data.rData.lang = lang;
#endif 

}
#endif 


#ifdef ENABLE_BIDIR
void
LLManager::modifyRunBLevel(RunListNode * runNode, uint8 bLevel)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint8 oldBLevel = oldRunDataPtr->data.bLevel;

	
	oldRunDataPtr->data.bLevel = bLevel;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.bLevel = oldBLevel;
	}
#else
	runNode->data.rData.bLevel = bLevel;
#endif 

}
#endif 


void
LLManager::modifyRunStyle(RunListNode * runNode, uint16 style)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldStyle = oldRunDataPtr->data.style;

	
	oldRunDataPtr->data.style = style;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.style = oldStyle;
	}
#else
	runNode->data.rData.style = style;
#endif 
}


#ifdef ENABLE_LLM_EXTENSION
void
LLManager::modifyRunOriStyle(RunListNode * runNode, uint16 oriStyle)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldOriStyle = oldRunDataPtr->data.oriStyle;

	
	oldRunDataPtr->data.oriStyle = oriStyle;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.oriStyle = oldOriStyle;
	}
#else
	runNode->data.rData.oriStyle = oriStyle;
#endif 

}
#endif 


#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
void
LLManager::modifyRunInterChar(RunListNode * runNode, InterCharSpaceType charSpace)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldCharSpace = oldRunDataPtr->data.interCharSpace;

	
	oldRunDataPtr->data.interCharSpace = charSpace;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.interCharSpace = oldCharSpace;
	}
#else
	runNode->data.rData.interCharSpace = charSpace;
#endif 

}
#endif 


void
LLManager::modifyRunDeltaY(RunListNode * runNode, int16 deltaY)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint16 oldDeltaY = oldRunDataPtr->data.deltaY;

	
	oldRunDataPtr->data.deltaY = deltaY;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.deltaY = oldDeltaY;
	}
#else
	runNode->data.rData.deltaY = deltaY;
#endif 
}


#ifdef ENABLE_LINES_STYLES
void
LLManager::modifyRunLineStyle(RunListNode * runNode, LLMLineType lineType, LLMLineStyle lineStyle)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint8 oldLineStyle = oldRunDataPtr->data.lineStyle;

	
	LLM_SET_LINE_LINESTYLE(oldRunDataPtr->data.lineStyle, lineType, lineStyle);

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.lineStyle = oldLineStyle;
	}
#else
	LLM_SET_LINE_LINESTYLE(runNode->data.rData.lineStyle, lineType, lineStyle);
#endif 

}
#endif 


#ifdef ENABLE_LINE_COLOR
void
LLManager::modifyRunLineColor(RunListNode * runNode, LLMLineType lineType, uint8 red, uint8 green, uint8 blue)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	LLM_MEM_BUF_TYPE oldLineColor = oldRunDataPtr->data.lineColorArray[(lineType >> 1) - 1];

	
	oldRunDataPtr->data.lineColorArray[(lineType >> 1) - 1] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(red, green, blue);

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.lineColorArray[(lineType >> 1) - 1] = oldLineColor;
	}
#else
	runNode->data.rData.lineColorArray[(lineType >> 1) - 1] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(red, green, blue);
#endif 

}
#endif 


#ifdef ENABLE_RUN_LEVEL_ALPHA
void
LLManager::modifyRunAlphaFactor(RunListNode * runNode, uint8 alphaFactor)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint8 oldAlphaFactor = oldRunDataPtr->data.alphaFactor;

	
	oldRunDataPtr->data.alphaFactor = alphaFactor;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.alphaFactor = oldAlphaFactor;
	}
#else
	runNode->data.rData.alphaFactor = alphaFactor;
#endif 

}

#endif 
#endif 


#ifdef ENABLE_RUN_ANTIALIASED
void
LLManager::modifyRunAliasing(RunListNode * runNode, LLMAlias aliasMode)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	uint8 oldAliasMode = oldRunDataPtr->data.aliasingMode;

	
	oldRunDataPtr->data.aliasingMode = (uint8)aliasMode;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.aliasingMode = oldAliasMode;
	}
#else
	runNode->data.rData.aliasingMode = (uint8)aliasMode;
#endif 

}
#endif 


#ifdef ENABLE_RUN_LEVEL_OTF
void
LLManager::modifyRunOtfPtr(RunListNode * runNode, RunOTFFeatures* gsubposPtr)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	const RunOTFFeatures* oldGsubposPtr = oldRunDataPtr->data.gsubposPtr;

	
	oldRunDataPtr->data.gsubposPtr = gsubposPtr;

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.gsubposPtr = oldGsubposPtr;
	}
#else
	runNode->data.rData.gsubposPtr = gsubposPtr;
#endif 

}
#endif 


#ifndef LLM_NO_COLOR_LCD_FILTERS
void
LLManager::modifyRunFColor(RunListNode * runNode, uint8 foreR, uint8 foreG, uint8 foreB)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	LLM_MEM_BUF_TYPE oldFColor = oldRunDataPtr->data.fColor;

	
	oldRunDataPtr->data.fColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(foreR, foreG, foreB);

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.fColor = oldFColor;
	}
#else
	runNode->data.rData.fColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(foreR, foreG, foreB);
#endif 
}


void
LLManager::modifyRunBColor(RunListNode * runNode, uint8 backR, uint8 backG, uint8 backB)
{
#ifdef ENABLE_RUNDATA_CACHE
	RunDataListNode * oldRunDataPtr = runNode->data.runDataPtr;

	uint8 isSameDataNode = FALSE;
	LLM_MEM_BUF_TYPE oldBColor = oldRunDataPtr->data.bColor;

	
	oldRunDataPtr->data.bColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(backR, backG, backB);

	
	runNode->data.runDataPtr = this->searchRunDataPtr(runNode->data.runDataPtr, &isSameDataNode);

	
	if(!isSameDataNode)
	{
		oldRunDataPtr->data.bColor = oldBColor;
	}
#else
	runNode->data.rData.bColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(backR, backG, backB);
#endif 

}
#endif 






