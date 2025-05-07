/*
 * LLMRunIter.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMRunIter.cpp,v 1.102 2012/02/29 12:30:41 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Ritesh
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
#include LLM_LLMRUNITER_HEADER
#include LLM_LLMANAGER_HEADER


#ifdef ENABLE_LLE_RUNITER

#ifdef __cplusplus
extern "C" {
#endif  

const uint8 * LLM_getUniData();
#ifndef ENABLE_UDB_SUPPORT
uint8 getUniDataValue (uint16 unicode);
#endif 
#ifdef __cplusplus
}
#endif  

void
LLMRunIter::runIterCtor( LLManager *ffManager )
{
	this->currRun = NULL;
	this->currUnode = NULL;
	this->currPara	= NULL;
	this->currLine  = NULL;

	this->ffManager = ffManager;
	this->currRun = NULL;

	this->uniData = LLM_getUniData();
} 


int 
LLMRunIter::next()
{	
	if( this->currRun->next != NULL )
	{
		
		if( (this->currRun == this->currLine->data.runEnd) && (this->currLine->next != NULL) )
		{
			if( (this->currLine == this->currPara->data.lEnd) && (this->currPara->next != NULL) )
			{
				
				this->currPara = this->currPara->next;
			}

			this->currLine = this->currLine->next;
		}

		this->currRun = this->currRun->next;

		
		this->currUnode = this->currRun->data.uStart;
		return 1;

	}

	return 0;
}

int
LLMRunIter::prev()
{
	if( this->currRun->prev != NULL )
	{
		
		if( (this->currRun == this->currLine->data.runStart) && (this->currLine->prev != NULL) )
		{
			if( (this->currLine == this->currPara->data.lStart) && (this->currPara->prev != NULL) )
			{
				
				this->currPara = this->currPara->prev;
			}

			this->currLine = this->currLine->prev;
		}

		this->currRun = this->currRun->prev;

		
		this->currUnode = this->currRun->data.uStart;
		return 1;

	}

	return 0;
} 

#ifdef ENABLE_DYNAMIC_RUNCHANGE

int
LLMRunIter::deleteCurUnicode()
{
	Runiter_ParentAPISetjmp();
	RunIter_ValidateJumpBuf();
	RunListNode *prevRun = this->currRun->prev;
	LineRecListNode *para = this->currPara;

	if( this->currUnode->data.unicode != 0 )
	{
		this->ffManager->deleteListNode(this->currUnode, this->currRun, this->currPara,
			&this->currUnode, &this->currRun, &this->currPara);

		if(this->currRun == NULL)
		{
			this->currRun = prevRun;
			this->currUnode = this->currRun->data.uEnd;
		}

		RunIter_AssureInternalState((this->currRun != NULL), LLM_ERR_INTERNAL_RUNITER);

		this->currLine = this->currRun->data.line;
		this->currPara = this->currLine->data.rec;

#ifndef ENABLE_LLM_UNISET
		
		while((this->currUnode != NULL) && (GET_SYLLABLE_START(this->currUnode) != 1) && (this->currUnode->prev != NULL))
		{
			this->currUnode = this->currUnode->prev;
		}
#endif 

		if( ((this->currUnode->data.unicode == 0) || (this->currUnode == this->currPara->data.uEnd)
			)
			 )
		{
			
			this->currUnode = this->currRun->data.uEnd;

#ifndef ENABLE_LLM_UNISET
			while((this->currUnode != NULL) && (GET_SYLLABLE_START(this->currUnode) != 1))
			{
				this->currUnode = this->currUnode->prev;
			}
#endif 

		}

		
		if(!GET_SYLLABLE_START(this->currUnode))
		{
			while(!GET_SYLLABLE_START(this->currUnode))
			{
				this->currUnode = this->currUnode->prev;
			}
		}

		
		if(para == this->currPara)
		{
			RunIter_checkAndInvalidateJumpBuf();
			return 1;
		}
		else
		{
			
			RunIter_checkAndInvalidateJumpBuf();
			return 2;
		}
	}

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();

	return 0;

}

int
LLMRunIter::joinLine()
{
	Runiter_ParentAPISetjmp();

	LLMSyllableMetrics syllableInfo;
	int flagGetNext = 1;

	RunIter_ValidateJumpBuf()

	if( this->currUnode == this->currPara->data.uEnd)
	{
		flagGetNext = 0;
	}

	this->ffManager->mergeRecords (this->currUnode,
		                           this->currPara,
								   this->currPara->next,
								   &this->currUnode,
								   &this->currRun,
								   &this->currPara);

	
	this->currLine = this->currRun->data.line;

	if(flagGetNext == 1)
	{
#ifdef ENABLE_UNISET_AT_PRIORITY
		if(this->getNextUniset() == 0)
#else
		if(this->getNextSyllable() == 0)
#endif 
		{
			
			
			if((this->currRun != NULL) && (this->currRun->next != NULL) && (this->currLine == this->currRun->next->data.line))
			{
				this->next();
			}
		}
	}

#ifdef ENABLE_UNISET_AT_PRIORITY
	this->getCurUnisetMetrics(&syllableInfo);
#else
	this->getCurSyllableMetrics(&syllableInfo);
#endif 

	RunIter_checkAndInvalidateJumpBuf();

	return 0;

	RunIter_AfterLongjmpRetNull();

}

void
LLMRunIter::addUnicode(uint16 unicode, int flagBefore)
{
	Runiter_ParentAPISetjmp();
	RunIter_ValidateJumpBuf();

	if(flagBefore == 0)
	{
		
		while(GET_SYLLABLE_END(this->currUnode) != 2)
		{
			this->currUnode = this->currUnode->next;
		}
	}

	this->ffManager->addListNode(this->currUnode, unicode, this->currRun, this->currPara,
		&this->currUnode, &this->currRun, &this->currPara, flagBefore);

	this->currLine = this->currRun->data.line;

	
	if((currUnode->data.unicode == 0) ||  (currUnode == this->currPara->data.uEnd))
	{
		this->currUnode = this->currUnode->prev;

		if( this->currUnode->data.syllFlags != 3 )
		{
			LLMSyllableMetrics syllableInfo;

#ifdef ENABLE_UNISET_AT_PRIORITY
			this->getCurUnisetMetrics( &syllableInfo );
#else
			this->getCurSyllableMetrics( &syllableInfo );
#endif 
		}
	}

	
	if(!GET_SYLLABLE_START(this->currUnode))
	{
		while(!GET_SYLLABLE_START(this->currUnode))
		{
			this->currUnode = this->currUnode->prev;
		}
	}

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();

}


void
LLMRunIter::setProperty( LLM_FONTSIZE_TYPE size, int fontID, int styleVector
#ifdef ENABLE_EXTRA_RUN_PROPS
						 , LLMExtraRunProperties * extraProps
#endif 
						 )
{
	Runiter_CheckAndSetjmpForCache();
	RunIter_ValidateJumpBufForCache();

#ifdef ENABLE_EXTRA_RUN_PROPS
	if(extraProps != NULL)
	{
		this->ffManager->setRunProperties(this->currUnode, this->currRun, this->currPara,
										  size, fontID, (LLMFontStyle)styleVector,
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
										  extraProps->interCharSpace,
#endif 
										  extraProps->deltaY,
#endif 
										  &this->currRun);
	}
	else
#endif 
	{
		this->ffManager->setRunProperties(this->currUnode, this->currRun, this->currPara,
										  size, fontID, (LLMFontStyle)styleVector,
#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_INTERCHAR_SPACING
										  RUN_DATA(this->currRun).interCharSpace,
#endif 
										  RUN_DATA(this->currRun).deltaY,
#endif 
										  &this->currRun);
	}

	this->currLine = this->currRun->data.line;
	this->currPara = this->currLine->data.rec;

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();

}

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES

int
LLMRunIter::getRecordProperty(LLMRecordProperties * recordProperty) const
{
	if(this->currPara != NULL)
	{
		recordProperty->alignment = (LLMLineAlignment)this->currPara->data.alignment;

		
#ifdef ENABLE_LINEGAP
		recordProperty->lineGap = this->currPara->data.lineGap;
		recordProperty->beforeGap = this->currPara->data.beforeGap;
		recordProperty->afterGap = this->currPara->data.afterGap;
#endif 

		
#ifdef ENABLE_TABSTOP
		recordProperty->tabstopArray = this->currPara->data.tabstopArray;
		recordProperty->tabstopArrayLength = this->currPara->data.tabstopArrayLength;
#endif 

		
		recordProperty->firstLineIndent = this->currPara->data.firstLineIndent;
		recordProperty->leftIndent = this->currPara->data.leftIndent;
		recordProperty->rightIndent = this->currPara->data.rightIndent;

		return 1;

	}

	return 0;

}

void
LLMRunIter::setRecordProperty(const LLMRecordProperties * recordProps)
{
	if(this->currPara != NULL)
	{
		Runiter_ParentAPISetjmp();
		RunIter_ValidateJumpBuf();

		LLMLineAlignment oldAlignment = (LLMLineAlignment)this->currPara->data.alignment;
#ifdef ENABLE_BIDIR
		uint8 isLtoR = 0;
#endif 

#ifdef ENABLE_AVOID_RECTS
		uint8 validAvRect = 0;

		validAvRect = this->ffManager->hasAvoidRect(this->currPara);
#endif 

		
		if( ((recordProps->firstLineIndent == this->currPara->data.firstLineIndent) &&
		    (recordProps->leftIndent == this->currPara->data.leftIndent) &&
		    (recordProps->rightIndent == this->currPara->data.rightIndent)
#ifdef ENABLE_TABSTOP
		   && (recordProps->tabstopArray == this->currPara->data.tabstopArray)
		   && (recordProps->tabstopArrayLength == this->currPara->data.tabstopArrayLength)
		   && ((recordProps->tabstopArray == NULL) || (CLIENT_MEMCMP(recordProps->tabstopArray, this->currPara->data.tabstopArray, recordProps->tabstopArrayLength * sizeof(LLMTabstop)) == 0))
#endif 
		   )
#ifdef ENABLE_AVOID_RECTS
		   || (validAvRect)
#endif 
		   )
		{
			RunIter_AssureInternalState((recordProps->alignment <= LLMJustified), LLM_ERR_INTERNAL_RUNITER);

			if(this->currPara->data.alignment != recordProps->alignment)
			{
				
				LineListNode * lStart = this->currPara->data.lStart;
				LineListNode * lEnd = this->currPara->data.lEnd->next;
				uint8 checkAlignment = 1;
				LineListNode * tmpLine = NULL;

				
				if(oldAlignment == LLMJustified)
				{
					checkAlignment = 2;
				}

				this->currPara->data.alignment = (uint8)recordProps->alignment;

				
				if( (lStart->data.runStart->data.gStart != NULL) && 
					( (recordProps->alignment == LLMJustified) || (oldAlignment == LLMJustified)
#ifdef ENABLE_SPACE_WRAP
					|| (recordProps->alignment == LLMLeftAligned)
#endif 
#ifdef ENABLE_BIDIR
					|| ( this->currPara->data.embedLevel )
#endif 
#ifdef ENABLE_AVOID_RECTS
					|| (validAvRect)
#endif 
					)
				  )
				{					
					
#ifdef ENABLE_SPACE_WRAP
					if(lStart->data.spaceFlag)
					{
						this->ffManager->unWrapSpace(lStart);
					}
#endif 

					
					
					tmpLine = lStart;
					do
					{
						if(LLM_GET_HAS_EXTENDER(tmpLine->data.runEnd))
						{
							this->ffManager->removeExtender(tmpLine->data.runEnd);
						}
#ifdef ENABLE_BIDIR
						isLtoR |= tmpLine->data.isLtoR;
#endif 
						tmpLine = tmpLine->next;
					}while(tmpLine != lEnd);

#ifdef ENABLE_BIDIR
					if(isLtoR)
					{
						this->ffManager->unreverseLineForBidi(this->currPara, lStart, this->currPara->data.lEnd);
					}
#endif 

					this->ffManager->createLayoutLines(lStart->data.runStart,this->currPara->data.lEnd->data.runEnd,lStart,this->currPara,checkAlignment);
#ifdef ENABLE_BIDIR
					this->ffManager->formatLineForBidi(this->currPara, lStart, this->currPara->data.lEnd,0, 1);
#endif 
				}
				else
				{
					do
					{
						this->ffManager->alignLineLayout(lStart, this->currPara, ((uint32)lStart->data.width << 16));
						lStart = lStart->next;

					}while(lStart != lEnd);
				}
			}

#ifdef ENABLE_LINEGAP
			this->currPara->data.lineGap = recordProps->lineGap;
			this->currPara->data.beforeGap = recordProps->beforeGap;
			this->currPara->data.afterGap = recordProps->afterGap;
			this->ffManager->reLocateLineNodes(this->currPara->data.lStart, NULL);
#endif 

		}
		else
		{
			this->ffManager->setRecordProps(recordProps, this->currUnode, this->currRun, this->currPara, &this->currRun);

			
			this->currLine = this->currRun->data.line;
		}

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmp();
	}
}


void
LLMRunIter::setRecordIndents(uint16 leftIndent, uint16 rightIndent, uint16 firstLineIndent)
{

	if(this->currPara != NULL)
	{
		Runiter_ParentAPISetjmp();
		RunIter_ValidateJumpBuf();

		
		if(firstLineIndent == 0xFFFF)
		{
			firstLineIndent = leftIndent;
		}

		if((leftIndent != this->currPara->data.leftIndent) &&
	       (rightIndent != this->currPara->data.rightIndent) &&
		   (firstLineIndent != this->currPara->data.firstLineIndent))
		{
			LLMRecordProperties recordProps;

#ifdef ENABLE_LINEGAP
			recordProps.lineGap = this->currPara->data.lineGap;
			recordProps.afterGap = this->currPara->data.afterGap;
			recordProps.beforeGap = this->currPara->data.beforeGap;
#endif 

			recordProps.alignment = (LLMLineAlignment)this->currPara->data.alignment;
			recordProps.leftIndent = leftIndent;
			recordProps.rightIndent = rightIndent;
			recordProps.firstLineIndent = firstLineIndent;

#ifdef ENABLE_TABSTOP
			recordProps.tabstopArray = this->currPara->data.tabstopArray;
			recordProps.tabstopArrayLength = this->currPara->data.tabstopArrayLength;
#endif 

			this->ffManager->setRecordProps(&recordProps, this->currUnode, this->currRun, this->currPara, &this->currRun);

			this->currLine = this->currRun->data.line;

			RunIter_AssureInternalState((this->currPara == this->currLine->data.rec), LLM_ERR_INTERNAL_RUNITER);
		}

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmp();
	}
}


int
LLMRunIter::getRecordIndents(uint16 *leftIndent, uint16 *rightIndent,uint16 *firstLineIndent) const
{
	if(this->currPara != NULL)
	{
		if(leftIndent != NULL)
		{
			*leftIndent = this->currPara->data.leftIndent;
		}

		if(rightIndent != NULL)
		{
			*rightIndent = this->currPara->data.rightIndent;
		}

		if(firstLineIndent != NULL)
		{
			*firstLineIndent = this->currPara->data.firstLineIndent;
		}

		return 1;

	}

	return 0;

}

#ifdef ENABLE_TABSTOP

void
LLMRunIter::setRecordTabstop(const LLMTabstop * array, uint32 length)
{

	if(this->currPara != NULL)
	{
		Runiter_ParentAPISetjmp();
		RunIter_ValidateJumpBuf();

		
		if((array != this->currPara->data.tabstopArray) ||
	       (length != this->currPara->data.tabstopArrayLength) ||
		   ((array != NULL) && (CLIENT_MEMCMP(array, this->currPara->data.tabstopArray, length * sizeof(LLMTabstop)) != 0)))
		{
			LLMRecordProperties recordProps;

#ifdef ENABLE_LINEGAP
			recordProps.lineGap = this->currPara->data.lineGap;
			recordProps.afterGap = this->currPara->data.afterGap;
			recordProps.beforeGap = this->currPara->data.beforeGap;
#endif 

			recordProps.alignment = (LLMLineAlignment)this->currPara->data.alignment;
			recordProps.leftIndent = this->currPara->data.leftIndent;
			recordProps.rightIndent = this->currPara->data.rightIndent;
			recordProps.firstLineIndent = this->currPara->data.firstLineIndent;

#ifdef ENABLE_TABSTOP
			recordProps.tabstopArray = array;
			recordProps.tabstopArrayLength = (uint16)length;
#endif 

			this->ffManager->setRecordProps(&recordProps, this->currUnode, this->currRun, this->currPara, &this->currRun);

			this->currLine = this->currRun->data.line;

			RunIter_AssureInternalState((this->currPara == this->currLine->data.rec), LLM_ERR_INTERNAL_RUNITER);
		}

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmp();
	}
}

void
LLMRunIter::getRecordTabstop(LLMTabstop ** tabStopArray, uint32 * length) const
{
	if(this->currPara != NULL)
	{
		if(tabStopArray != NULL)
		{
			*tabStopArray = (LLMTabstop *) this->currPara->data.tabstopArray;
		}

		if(length != NULL)
		{
			*length = this->currPara->data.tabstopArrayLength;
		}
	}
}

#endif 
#endif 

#endif 


int32
LLMRunIter::getUniIndexFromX( int32 xCoord, uint16 *trailing, uint8 bestFit )
{
	Runiter_CheckAndSetjmp();
	GidListNode *gNode = LLM_RUN_START_DGNODE(this->currRun);
	GidListNode *gEnd  = LLM_RUN_END_DGNODE(this->currRun); 
	UniListNode *uNode1;
	UniListNode *uNode2 = NULL;
	GidListNode *gNode2;
	UniListNode *tempUnode = NULL;
	uint32 endWidth = 0; 
	uint32 startWidth = 0;
	int32 offset = 0;
	uint32 deltaShift = 0;

	RunIter_ValidateJumpBuf();

#ifdef ENABLE_FRACTIONAL_SIZE
	if(this->ffManager->fracSizeMode)
	{
		deltaShift = 0;
	}
	else
#else
	{deltaShift = 0x8000;}
#endif 
	
#ifdef ENABLE_ANCHOR_RUN
	endWidth =  ((F16Dot16)this->currRun->data.deltaX << 16);
#endif 

#ifdef ENABLE_AVOID_RECTS
	
	
	uint8 avRectFlag = this->currPara->data.isAvoidRect;
	if((avRectFlag) && (gNode != NULL))
	{
		endWidth = endWidth + (uint32)(gNode->data.x << 16);
	}
#endif 
	
	*trailing = 0; 
	
	if((xCoord >= 0) && (xCoord <= (int32)( this->currRun->data.width - 1)))
	{
		if(LLM_RUN_START_DGNODE(this->currRun) == NULL)
		{
			*trailing = 0;
			RunIter_checkAndInvalidateJumpBuf();
			return 0;
		}
		
		if( xCoord != 0 )
		{
			while( (gNode != LLM_GNODE_DNEXT(gEnd)) && ((int32)RealPoint(endWidth + deltaShift) <= xCoord) )
			{
				endWidth += LLM_GNODE_GET_AW_REAL(gNode->data.aw);

#ifdef ENABLE_THAI_SHAPING
				
				if((RUN_DATA(this->currRun).script == LLM_SCR_THAI) && (LLM_GNODE_DNEXT(gNode) != NULL) && (LLM_GNODE_DNEXT(gNode)->data.aw == 0) )
				{
					endWidth -= ONE16Dot16;
				}
#endif 

				
				
				gNode = LLM_GNODE_DNEXT(gNode);
#ifdef ENABLE_AVOID_RECTS
				if( (avRectFlag) && (gNode != NULL) && ( (uint16)RealPoint(endWidth + deltaShift) < gNode->data.x  ))
				{
					endWidth = (F16Dot16)(gNode->data.x << 16);
				}
#endif 
			}
			
			if( ((gNode == LLM_GNODE_DNEXT(gEnd)) || ((int32)RealPoint(endWidth + deltaShift) > xCoord) )
#ifdef ENABLE_ANCHOR_RUN
			   && (gNode != LLM_RUN_START_DGNODE(this->currRun))
#endif 
			   )
			{
				
				if(gNode == NULL)
				{
					gNode = gEnd;
				}
				else
				{
					gNode = LLM_GNODE_DPREV(gNode);
					RunIter_AssureInternalState((gNode != NULL), LLM_ERR_INTERNAL_RUNITER);
				}
			}
		}
		
		
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
		if(this->currRun->data.objType != 0)
		{
			uNode1 = tempUnode = this->currRun->data.uStart;
			uNode2 = this->currRun->data.uEnd;
			startWidth = (gNode->data.x - (this->currRun->data.x ));
			endWidth = ((F16Dot16)((gNode->data.x - this->currRun->data.x) + this->currRun->data.width) << 16);

			goto CALC_OFFSET;
		}
#endif 

		
		
		if(gNode != LLM_GNODE_DNEXT(gEnd))
		{
			getMappingInfoG (gNode,
							 this->currRun->data.uStart, this->currRun->data.uEnd,
							 this->currRun->data.gStart, gEnd,
							 &uNode1, &uNode2, &gNode, &gNode2);
			
#ifndef ENABLE_LLM_UNISET
			if(GET_SYLLABLE_START(uNode1) != 1)
			{
				while( (GET_SYLLABLE_START(uNode1) != 1 ) )
				{
					uNode1 = uNode1->prev;
				}
				
				getMappingInfoU (uNode1,
								 this->currRun->data.uStart, this->currRun->data.uEnd,
								 this->currRun->data.gStart, gEnd,
								 &uNode1, &uNode2, &gNode, &gNode2
								 INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));
			}
#endif 
			
			
			
			
			startWidth = (gNode->data.x - (this->currRun->data.x 
#ifdef ENABLE_ANCHOR_RUN
										   + this->currRun->data.deltaX
#endif 
										   ));
			tempUnode = uNode1;
			
#ifndef ENABLE_LLM_UNISET
			if(GET_SYLLABLE_END(uNode2) != 2 )
			{
				while( (GET_SYLLABLE_END(uNode2) != 2 ) )
				{
					uNode2 = uNode2->next;
				}
				
				getMappingInfoU (uNode2,
								 this->currRun->data.uStart, this->currRun->data.uEnd,
								 this->currRun->data.gStart, gEnd,
								 &uNode1, &uNode2, &gNode, &gNode2
								 INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));
			}
#endif 
			
			
			endWidth = ((F16Dot16)(gNode2->data.x - this->currRun->data.x) << 16) + LLM_GNODE_GET_AW_REAL(gNode2->data.aw);
		}
		
#ifdef ENABLE_UNICODE_IMAGE_MAPPING
CALC_OFFSET:
#endif 
		
		endWidth = RealPoint(endWidth + deltaShift);
		
		if(xCoord < (int32)endWidth)
		{
			
			*trailing = (uint16)( ((endWidth-1) - xCoord) >= (xCoord - startWidth) ? 0:1 );
		}
		else if( (xCoord >= (int32)endWidth) && (this->currRun->data.width != 0) )
		{
			
			
			
			
			*trailing = 1;
		}
		
		if( *trailing == 0 )
		{
			uNode1 = tempUnode;
		}
		else
		{
			uNode1 = uNode2;
		}
		
		RunIter_AssureInternalState(( uNode1 != NULL ), LLM_ERR_INTERNAL_RUNITER);
		
		offset = uNode1->data.index - this->currRun->data.uStart->data.index ;
	}
	else
	{
		if(bestFit)
		{
			if(xCoord > 0)
			{
				offset = (this->currRun->data.uEnd->data.index - this->currRun->data.uStart->data.index);
			}
			else
			{
				offset = 0;
			}
		}
		else
		{
			offset = -1;
		}
	}

	RunIter_checkAndInvalidateJumpBuf();
	return offset;

	RunIter_AfterLongjmpRetZero();
} 

int32
LLMRunIter::getXFromUniIndex( int32 uniIndex )
{
	Runiter_ParentAPISetjmp();

	UniListNode *uNode;
	UniListNode *uEnd;
	UniListNode *uNode1;
	UniListNode *uNode2;
	GidListNode *gNode1;
	GidListNode *gNode2;

	int32 count = 0;
	int32 xOffsetFromRunStart = 0; 

	RunIter_ValidateJumpBuf();

	if(uniIndex >= 0)
	{
		if( this->currRun->data.gStart == NULL )
		{
			return 0;
		}

		uNode = this->currRun->data.uStart;
		uEnd = this->currRun->data.uEnd;

		while( (uNode != uEnd->next) && (count < (int32)uniIndex) )
		{
			uNode = uNode->next;
			count++;
		}

		if( (uNode == uEnd->next) && (uniIndex >= count) )
		{
			
			return -1;
		}

		getMappingInfoU (uNode,
				 this->currRun->data.uStart, uEnd,
				 this->currRun->data.gStart, this->currRun->data.gEnd,
				 &uNode1, &uNode2, &gNode1, &gNode2
				 INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		if( uNode == uNode1 )
		{
			xOffsetFromRunStart = gNode1->data.x - this->currRun->data.x;
		}
		else if( uNode == uNode2 )
		{
			xOffsetFromRunStart = gNode2->data.x - this->currRun->data.x;
		}
	}
	else
	{
		xOffsetFromRunStart = -1;
	}

	RunIter_checkAndInvalidateJumpBuf();

	return xOffsetFromRunStart;

	RunIter_AfterLongjmpRetNeg();

} 


#ifdef ENABLE_LLM_UNISET
uint16
LLMRunIter::getNextUniset()
{
	if( (this->currRun->data.gStart != NULL) )
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;

		getMappingInfoU (this->currUnode,
				this->currRun->data.uStart, this->currRun->data.uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		if( uNode2 != NULL && uNode2 != this->currRun->data.uEnd)
		{
			this->currUnode = uNode2->next;
			return 1;
		}
	}

	return 0;
} 

uint16
LLMRunIter::getPrevUniset()
{
	if( (this->currRun->data.gStart != NULL) )
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;

		getMappingInfoU (this->currUnode,
				this->currRun->data.uStart, this->currRun->data.uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		if( uNode1 != NULL && uNode1 != this->currRun->data.uStart )
		{
			this->currUnode = uNode1->prev;

			getMappingInfoU (this->currUnode,
				this->currRun->data.uStart, this->currRun->data.uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

			this->currUnode = uNode1;
			return 1;
		}
	}
	return 0;

} 

uint16
LLMRunIter::getCurUnisetProperties( LLMUnisetProperties *uniInfo ) const
{
	

	uint16 count = 0;
	uint16 count1 = 0;

	if( this->currRun->data.gStart == NULL )
	{
		
		uniInfo->unicodeOffset = 0;
		uniInfo->numUnicodes = 0;
		uniInfo->numGlyphs = 0;
		uniInfo->width = this->currRun->data.width;
	}
	else
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;
		register GidListNode *gNode;

		
		uniInfo->unicodeOffset = (uint16)(this->currUnode->data.index - this->currRun->data.uStart->data.index);

		getMappingInfoU (this->currUnode,
				this->currRun->data.uStart, this->currRun->data.uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		gNode = gNode1;

		while( gNode != gNode2->next )
		{
			uniInfo->gidArray[count] = gNode->data.gid;
			count++;
			count1 = (uint16)(count1 + LLM_GNODE_GET_AW_DEVICE(gNode->data.aw));
			gNode = gNode->next;
		}

		uniInfo->numGlyphs = count;
		uniInfo->width = count1;

		
		count = 0;
		gNode = (GidListNode*)uNode1;

		while( gNode != (GidListNode*)uNode2->next )
		{
			uniInfo->uniArray[count] = ((UniListNode*)gNode)->data.unicode;
			count++;
			gNode = (GidListNode*)((UniListNode*)gNode)->next;
		}

		uniInfo->numUnicodes = count;
	}

	return 1;

} 


uint16
LLMRunIter::getCurUnisetMetrics( LLMUnisetMetrics *unisetMetrics ) const
{
	GidListNode *gNode;
	int32 top ;
	int32 bottom ;

	if( (this->currRun->data.gStart == NULL) )
	{
		unisetMetrics->x = (uint16)(this->currLine->data.x);
		unisetMetrics->y = this->currRun->data.ascent;
		unisetMetrics->height = this->currRun->data.height;
		unisetMetrics->width = this->currRun->data.width;
	}
	else
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;

		getMappingInfoU (this->currUnode,
			this->currRun->data.uStart, this->currRun->data.uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2
			INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		gNode = gNode1;

		unisetMetrics->width  = 0;
		top = gNode->data.ascent;
		bottom = top + gNode->data.height;

		while( gNode != gNode2->next )
		{
			unisetMetrics->width = (uint16)(unisetMetrics->width + LLM_GNODE_GET_AW_DEVICE(gNode->data.aw));

			if(  gNode->data.ascent < top )
			{
				top = gNode->data.ascent;
			}

			if( (gNode->data.ascent + gNode->data.height) > bottom )
			{
				bottom = gNode->data.ascent + gNode->data.height;
			}

			gNode = gNode->next;
		}

		
		unisetMetrics->y = (uint16)top;

		
		unisetMetrics->height = (uint16)(bottom - top);

		
		unisetMetrics->x = (uint16)(this->currLine->data.x + gNode1->data.x); 

	}

	return 1;

}

void
LLMRunIter::renderCurrUniset( )
{
	if( this->currRun->data.gStart != NULL )
	{
		RunListNode uniSetRun;
		RunData * uniSetRunDataPtr;
		RunData * tempRunData;

#ifdef ENABLE_RUNDATA_CACHE
		RunDataListNode uniSetRunData;
		uniSetRunDataPtr = &(uniSetRunData.data);
#else
		uniSetRunDataPtr = &(uniSetRun.data.rData);
#endif 

		GidListNode *gNode;
		int32 top ;
		int32 bottom ;
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;

		getMappingInfoU (this->currUnode,
			this->currRun->data.uStart, this->currRun->data.uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2
			INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		uniSetRun.next = NULL;
		uniSetRun.prev = NULL;
		uniSetRun.data.width  = 0;
		uniSetRun.data.uStart = this->currUnode; 
		uniSetRun.data.gStart = gNode1; 
		top = gNode1->data.ascent;
		bottom = top + gNode1->data.height;

		gNode = gNode1;

		while( gNode != gNode2->next )
		{
			uniSetRun.data.width = (uint16)(uniSetRun.data.width + LLM_GNODE_GET_AW_DEVICE(gNode->data.aw)); 

			if( gNode->data.ascent < top )
			{
				top = gNode->data.ascent;
			}

			if( (gNode->data.ascent + gNode->data.height) > bottom )
			{
				bottom = gNode->data.ascent + gNode->data.height;
			}

			uniSetRun.data.gEnd = gNode; 

			gNode = gNode->next;
		}

		uniSetRun.data.ascent = (uint16)top;

#ifdef ENABLE_RUNDATA_CACHE
		uniSetRunData.prev = NULL;
		uniSetRunData.next = NULL;
#endif 

		tempRunData = &(RUN_DATA(this->currRun));

		uniSetRunDataPtr->fontID = tempRunData->fontID;
#ifdef LLM_NEED_SCRIPT
		uniSetRunDataPtr->script = tempRunData->script;
#endif 
		uniSetRunDataPtr->size = tempRunData->size;
		uniSetRunDataPtr->style = tempRunData->style;

#ifdef ENABLE_RUNDATA_CACHE
		uniSetRun.data.runDataPtr = &uniSetRunData;
#endif 

		uniSetRun.data.height = (uint16)(bottom - top);
		uniSetRun.data.line = this->currLine;
		uniSetRun.data.uEnd = uNode2;
		uniSetRun.data.x = (uint16)(this->currLine->data.x + gNode1->data.x);

		
		this->ffManager->renderRun(&uniSetRun);
	}

}


int
LLMRunIter::getNumUniset() const
{
	if( this->currRun->data.gStart == 0 )
	{
		return 0;
	}
	else
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;
		int count = 0;

		UniListNode *uNode = this->currRun->data.uStart;
		UniListNode *uEnd = this->currRun->data.uEnd;

		while( (uNode != NULL) && (uNode != uEnd->next) )
		{
			getMappingInfoU (uNode,
			this->currRun->data.uStart, this->currRun->data.uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2
			INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

			count++;
			uNode = uNode2->next;
		}

		return count;
	}
}


int
LLMRunIter::gotoUniset( int32 X )
{
	uint16 returnVal = 0;
	int32 numUnisetInRun = 0;

	if( (this->currRun->data.gStart != NULL) )
	{
		register UniListNode *uNode1;
		register UniListNode *uNode2;
		register GidListNode *gNode1;
		register GidListNode *gNode2;
		register UniListNode *uNode;
		register UniListNode *uEnd;
		int32 count = 0;

		if( (X >= ( numUnisetInRun = (uint32)this->getNumUniset())) || (X < 0) )
		{
			
			
				X = numUnisetInRun - 1;
		}

		uNode = this->currRun->data.uStart;
		uEnd = this->currRun->data.uEnd;

		while( (uNode != uEnd->next) && (count < X) )
		{
			getMappingInfoU (uNode,
			this->currRun->data.uStart, this->currRun->data.uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2
			INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

			count++;
			uNode = uNode2->next;
		}

		if( count == X )
		{
			this->currUnode = uNode;
			returnVal = 1;
		}
	}

	return returnVal;
}

#endif 


void
LLMRunIter::getLineProperties( LLMLineProperties *lineProp ) const
{
	lineProp->baseLineY = this->currLine->data.baseY;
	lineProp->height = this->currLine->data.height;
	lineProp->index = this->currLine->data.index;
	lineProp->width = this->currLine->data.width;
	lineProp->x = this->currLine->data.x;
	lineProp->y = this->currLine->data.ascent;
} 

void
LLMRunIter::getRunProperties ( LLMRunProperties *runProp ) const
{
	RunData * rDataPtr = &(RUN_DATA(currRun));

	runProp->ascent = currRun->data.ascent;
	runProp->fontID = rDataPtr->fontID;
	runProp->height = currRun->data.height;
#ifdef LLM_NEED_SCRIPT
	runProp->script = rDataPtr->script;
    runProp->lang = rDataPtr->lang;
#endif 
	runProp->size = rDataPtr->size;
	runProp->style = rDataPtr->LLM_RUN_STYLE;
	runProp->width = currRun->data.width;
	runProp->x = (uint16)(this->currLine->data.x + currRun->data.x);

#ifndef LLM_NO_COLOR_LCD_FILTERS
	runProp->foreColor = rDataPtr->fColor;
	runProp->backColor = rDataPtr->bColor;
#endif 

	runProp->startUnicodeIndex	= currPara->data.uniStart + currRun->data.uStart->data.index;
	runProp->endUniCodeIndex	= currPara->data.uniStart + currRun->data.uEnd->data.index;

#ifdef ENABLE_BIDIR
	runProp->isRtoL				= (uint8)(rDataPtr->bLevel & 0x01);
#endif 

#ifdef ENABLE_CUSTOMRUN
	runProp->objType = currRun->data.objType;
	runProp->imageIndex = currRun->data.imageIndex;
#endif 

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef  ENABLE_INTERCHAR_SPACING	
	runProp->extraProps.interCharSpace  = rDataPtr->interCharSpace;
#endif 
	runProp->extraProps.deltaY          = rDataPtr->deltaY;
#ifdef ENABLE_ANCHOR_RUN
	runProp->extraProps.deltaX          = currRun->data.deltaX;
#endif 

#ifdef ENABLE_LINE_COLOR
	runProp->extraProps.lineColorArray[0] = rDataPtr->lineColorArray[0];
	runProp->extraProps.lineColorArray[1] = rDataPtr->lineColorArray[1];
	runProp->extraProps.lineColorArray[2] = rDataPtr->lineColorArray[2];
#endif 

#ifdef ENABLE_COLORBORDERS
	runProp->extraProps.borderColor = rDataPtr->borderColor;
#endif 

#ifdef ENABLE_T2K_TV_EFFECTS
	runProp->extraProps.shadowColor = rDataPtr->shadowColor;
#endif 

#ifdef ENABLE_RUN_LEVEL_ALPHA
	runProp->extraProps.alphaFactor = rDataPtr->alphaFactor;
#endif 
#endif 

#ifdef ENABLE_RUN_ANTIALIASED
	runProp->aliasingMode = rDataPtr->aliasingMode;
#endif 

#ifdef ENABLE_RUN_LEVEL_OTF
	runProp->gsubposPtr = rDataPtr->gsubposPtr;
#endif 
}


int
LLMRunIter::getNumGlyphs( ) const
{
	register GidListNode *gNode;
	register GidListNode *gEnd;
	int count = 0;

	gNode = currRun->data.gStart;

	
	if(gNode != NULL)
	{
		gEnd = currRun->data.gEnd->next;

		while( gNode != gEnd)
		{
			count++;
			gNode = gNode->next;
		}
	}

	return count;

} 


static const LLMParaAttributes freshAttributes = {
	0,												
	0,												
	0,												
	0,												
	0,												
#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
	0,												
	0,												
#endif 
	0												
};


LLMRunIter *
LLManager::getRunIter (int x, uint32 numPara, uint32 numLine, uint32 *uniOffset, LLMRunIter *oldIter,uint8 flagBeAtStart)
{
	LLM_ParentAPISetjmp();

	register LineRecListNode *para;
	register LineListNode *lineNode;
	uint32 count;
	uint8 prev = 0;

	LLM_IncNumAPIsInJumpBuf();

	*uniOffset = (uint32)-1; 

	
	if( (oldIter != NULL) && (oldIter->currPara != NULL) )
	{
		count =  oldIter->getParaIndex();

		if( numPara >= count )
		{
			para = oldIter->currPara;
			count = numPara - count;
		}
		else
		{
			count = count - numPara;

			if( numPara <= count )
			{
				para = this->rHead;
				count = numPara;
			}
			else
			{
				para = oldIter->currPara;
				prev = 1;
			}
		}
	}
	else
	{
		count = numPara;
		para = this->rHead;
	}

	if( prev == 1)
	{
		while( (para != NULL) && (count > 0) )
		{
			count --;
			para = para->prev;
		}
	}
	else
	{
		while( (para != NULL) && (count > 0) )
		{
			count --;
			para = para->next;
		}
	}


	
	prev = 0;

	if(para != NULL)
	{
		
		if( oldIter != NULL && oldIter->currPara == para )
		{
			count =  oldIter->getLineIndex();

			if( numLine >= count )
			{
				lineNode = oldIter->currLine;
				count = numLine - count;
			}
			else
			{
				count = count - numLine;

				if( numLine <= count )
				{
					lineNode = para->data.lStart;
					count = numLine;
				}
				else
				{
					lineNode = oldIter->currLine;
					prev = 1;
				}
			}
		}
		else
		{
			count = numLine;
			lineNode = para->data.lStart;
		}


		if( prev == 1)
		{
			while( (lineNode != NULL) && (count > 0) )
			{
				count --;
				lineNode = lineNode->prev;
			}
		}
		else
		{
			while( (lineNode != NULL) && (count > 0) )
			{
				count --;
				lineNode = lineNode->next;
			}
		}

		
		if(lineNode == NULL || lineNode->data.rec != para)
		{
			return oldIter;
		}
		else
		{
			*uniOffset = this->searchRun( lineNode, para, &oldIter, x ,flagBeAtStart);
		}
	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();

	return oldIter;
} 



LLMRunIter*
LLManager::getRunIter( int x, int y, uint32 *numPara, uint32 *numLine, uint32 *uniOffset, LLMRunIter *oldIter,uint8 flagBeAtStart )
{
	LLM_ParentAPISetjmp();
	LineRecListNode *para = this->rHead;
	LineListNode *lineNode;
	uint16 prev = 0;

	*numLine = (uint32)-1;
	*numPara = (uint32)-1;
	*uniOffset = (uint32)-1;

	LLM_IncNumAPIsInJumpBuf();

	if( (oldIter != NULL) && (oldIter->currPara != NULL) )
	{
		if( y >= oldIter->currPara->data.y )
		{
			para = oldIter->currPara;

		}
		else
		{
			
			if( ((prev = (uint16)((y < (para->data.y - 1) - y) ? 0:1)) == 0) || (oldIter->currPara->prev == NULL) )
			{
				para = this->rHead;
			}
			else
			{
				para = oldIter->currPara->prev;
			}
		}

	}
	else
	{
		para = this->rHead;
	}

	if( prev == 0 )
	{
		while( (para != this->rTail) && (y > (para->data.y + para->data.height - 1)) )
		{
			para = para->next;
		}
	}
	else
	{
		while( (para != this->rHead) && (y < (para->data.y) ) )
		{
			para = para->prev;
		}
	}

	LLM_AssureInternalState((para != NULL), LLM_ERR_INTERNAL_RUNITER);

	*numPara = para->data.index;
	*numLine = 0;

	lineNode = para->data.lStart;

	
	while( (lineNode != NULL) && (lineNode != para->data.lEnd->next) && (y > (int)(lineNode->data.baseY - lineNode->data.ascent + lineNode->data.height)) )
	{
		lineNode = lineNode->next;
		*numLine = *numLine + 1;
	}

	if( (lineNode == NULL) || (lineNode == para->data.lEnd->next) )
	{
		lineNode = para->data.lEnd;
		
		
		
	}

	
	if(lineNode == NULL || lineNode->data.rec != para)
	{
		LLM_DecNumAPIsInJumpBuf();
		return oldIter;
	}
	else
	{
		*uniOffset = this->searchRun( lineNode, para, &oldIter, x ,flagBeAtStart);
	}

	LLM_DecNumAPIsInJumpBuf();
	LLM_AfterLongjmpSimple();

	return oldIter;

} 

void
LLManager::deleteRunIter( LLMRunIter **iterator )
{
	if( *iterator != NULL )
	{
		tsi_DeAllocMem( this->commonMemObject, *iterator );
		*iterator = NULL;
	}

} 

uint16
LLManager::getNumPara( )
{
	if(this->rTail != NULL)
	{
		return (uint16)(this->rTail->data.index + 1);
	}

	return 0;
}

void
LLManager::getParagraphAttributes( int32 index, LLMParaAttributes *paraAttributes )
{
	LineRecListNode *lRecord;
	*paraAttributes = freshAttributes;
	
	uint16 numParas = this->getNumPara();

	if( (index >= 0) && (index < numParas) )
	{
		lRecord = rHead;
		

		while( index !=  lRecord->data.index )
		{
			lRecord = lRecord->next;
			
		}

		if( lRecord != NULL )
		{
			paraAttributes->x = lRecord->data.x;
			paraAttributes->y = lRecord->data.y;
			paraAttributes->height = lRecord->data.height;
			paraAttributes->width = lRecord->data.width;

			
			paraAttributes->numLines = (uint16)(lRecord->data.lEnd->data.index + 1);

			paraAttributes->indexOfFirstUnicode = lRecord->data.uniStart;

#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
			paraAttributes->maxX = lRecord->data.maxX;
			paraAttributes->minX = lRecord->data.minX;
#endif 
		}
	}
}

uint16
LLMRunIter::getCurSyllableMetrics( LLMSyllableMetrics *syllableInfo ) const
{
	int32 top ;
	int32 bottom ;

	if( (this->currRun->data.gStart == NULL) || (this->currUnode->data.unicode == 0))
	{
		syllableInfo->x = (uint16)(this->currLine->data.x);
		syllableInfo->y = this->currRun->data.ascent;
		syllableInfo->height = this->currRun->data.height;
		syllableInfo->width = this->currRun->data.width;
	}
	else
	{
#ifdef ENABLE_UNISET_AT_PRIORITY
		Runiter_ParentAPISetjmp();
#else
		Runiter_CheckAndSetjmp();
#endif 

		UniListNode *uNode1;
		UniListNode *uNode2;
		GidListNode *gNode1;
		GidListNode *gNode2;
		register GidListNode *gCurUnode;
		register UniListNode *uNode;

		RunIter_ValidateJumpBuf();

		UniListNode *uEnd = currRun->data.uEnd->next;
		syllableInfo->width  = 0;

		
		uNode = this->currUnode;
		getMappingInfoU (uNode,
			this->currRun->data.uStart, uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2
			INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		top = gNode1->data.ascent;
		bottom = top - gNode1->data.height;
		gCurUnode = gNode1;


		do
		{
			getMappingInfoU (uNode,
				this->currRun->data.uStart, uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));
			
			if( gNode1 != NULL && gNode2 != NULL )
			{
				while( gNode1 != gNode2->next )
				{
					syllableInfo->width = (uint16)(syllableInfo->width + LLM_GNODE_GET_AW_DEVICE(gNode1->data.aw));

					if(  gNode1->data.ascent > top )
					{
						top = gNode1->data.ascent;
					}

					if( (gNode1->data.ascent - gNode1->data.height) < bottom )
					{
						bottom = gNode1->data.ascent - gNode1->data.height;
					}

					gNode1 = gNode1->next;
				}
			}

			if(GET_SYLLABLE_END(uNode2))
			{
				break;
			}

			uNode = uNode2->next;

		}while(uNode != uEnd);


		
		syllableInfo->y = (uint16)(top + this->currLine->data.baseY);

		
		syllableInfo->height = (uint16)(top - bottom + 1);

		
		syllableInfo->x = (uint16)(this->currLine->data.x + gCurUnode->data.x);

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmpRetZero();

	}

	return 1;

}


int
LLMRunIter::getNumSyllable( ) const
{
	if( this->currRun->data.gStart == 0 )
	{
		return 0;
	}
	else
	{
		UniListNode *uNode = this->currRun->data.uStart;
		UniListNode *uEnd = this->currRun->data.uEnd;
		int count = 0;

		while( (uNode != uEnd->next) )
		{
			if( GET_SYLLABLE_START(uNode) == 1 )
			{
				count++;
			}

			uNode = uNode->next;
		}

		return count;
	}
}

int
LLMRunIter::gotoSyllable( int32 N )
{
	uint16 returnVal = 0;

	if( (this->currRun->data.gStart != NULL) )
	{
		UniListNode *uNode = this->currRun->data.uStart;
		UniListNode *uEnd = this->currRun->data.uEnd;
		int32 count = 0;
		int32 numSyllableInRun = (int32)this->getNumSyllable();


		if( (N >= numSyllableInRun) || (N < 0) )
		{
			
			
			N = numSyllableInRun - 1;
		}

		while( (count < N) && (uNode != uEnd->next))
		{
			uNode = uNode->next;

			while( GET_SYLLABLE_START(uNode) != 1 )
			{
				uNode = uNode->next;
			}

			count++;
		}

		if( (count == N) && (uNode != uEnd->next) )
		{
			this->currUnode = uNode;
			returnVal = 1;
		}
		else
		{
			returnVal = 0;
		}
	}

	return returnVal;
}

uint16
LLMRunIter::getNextSyllable()
{
	if( (this->currRun->data.gStart != NULL) )
	{
		UniListNode *uNode = this->currUnode;

		if( GET_SYLLABLE_START(uNode) == 1 )
		{
			uNode = uNode->next;
		}

		while( (uNode != NULL) && (GET_SYLLABLE_START(uNode) != 1) && (uNode != this->currRun->data.uEnd->next) )
		{
			uNode = uNode->next;
		}

		if( (uNode != NULL) && (uNode != this->currRun->data.uEnd->next) )
		{
			this->currUnode = uNode;
			return 1;
		}
	}
	return 0;

}

uint16
LLMRunIter::getPrevSyllable()
{
	if( (this->currRun->data.gStart != NULL) )
	{
		UniListNode *uNode = this->currUnode;

		if( GET_SYLLABLE_START(uNode) == 1 )
		{
			uNode = this->currUnode->prev;
		}

		if( (uNode != NULL) && (uNode != this->currRun->data.uStart->prev) )
		{
			while( (uNode != NULL) && (GET_SYLLABLE_START(uNode) != 1) && (uNode != this->currRun->data.uStart->prev) )
			{
				this->currUnode = uNode;
				uNode = uNode->prev;
			}

			if( (uNode != NULL) && (uNode != this->currRun->data.uStart->prev) )
			{
				this->currUnode = uNode;
				return 1;
			}
		}
	}
	return 0;
}


uint16
LLMRunIter::getCurSyllableProperties ( LLMSyllableProperties *syllableProps )
{
	if( (this->currRun->data.gStart == NULL) || (this->currUnode->data.unicode == 0) )
	{
		syllableProps->unicodeOffset = 0;
		syllableProps->numUnicodes = 0;
		syllableProps->numGlyphs = 0;
		syllableProps->width = 0;
	}
	else
	{
		Runiter_ParentAPISetjmp();

		UniListNode *uNode1;
		UniListNode *uNode2;
		GidListNode *gNode1;
		GidListNode *gNode2;
		register UniListNode *uNode = this->currUnode;
		register UniListNode * uEnd = currRun->data.uEnd->next;

		RunIter_ValidateJumpBuf();

		syllableProps->width  = 0;
		syllableProps->numGlyphs = 0;
		syllableProps->numUnicodes = 0;

		
		syllableProps->unicodeOffset = (uint16)(uNode->data.index - this->currRun->data.uStart->data.index);


		do
		{
			getMappingInfoU (uNode,
				this->currRun->data.uStart, uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2
				INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

			
			if( uNode1 != NULL && uNode2 != NULL )
			{
				while( uNode1 != uNode2->next )
				{
					syllableProps->uniArray[syllableProps->numUnicodes] = uNode1->data.unicode;
					syllableProps->numUnicodes++;
					uNode1 = uNode1->next;
				}
			}

			
			if( gNode1 != NULL && gNode2 != NULL )
			{
				while( gNode1 != gNode2->next )
				{
					syllableProps->width = (uint16)(syllableProps->width + LLM_GNODE_GET_AW_DEVICE(gNode1->data.aw));
					syllableProps->gidArray[syllableProps->numGlyphs] = gNode1->data.gid;
					syllableProps->numGlyphs ++;

					gNode1 = gNode1->next;
				}
			}

			if(GET_SYLLABLE_END(uNode2))
			{
				break;
			}

			uNode = uNode2->next;

		}while(uNode != uEnd);

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmpRetZero();

	}

	return 1;

}

#if 0
void
LLMRunIter::renderCurSyllable( )
{
	if( this->currRun->data.gStart != NULL )
	{
		RunListNode syllableRun;
		GidListNode *gNode;
		int32 top;
		int32 bottom;
		UniListNode *uNode1;
		UniListNode *uNode2;
		GidListNode *gNode1;
		GidListNode *gNode2;

		getMappingInfoU (this->currUnode,
			this->currRun->data.uStart, this->currRun->data.uEnd,
			this->currRun->data.gStart, this->currRun->data.gEnd,
			&uNode1, &uNode2, &gNode1, &gNode2);

		gNode = gNode1; 

		while( (uNode2->data.syllFlags & 0x2) != 2 )
		{
			getMappingInfoU (uNode2->next,
				this->currRun->data.uStart, this->currRun->data.uEnd,
				this->currRun->data.gStart, this->currRun->data.gEnd,
				&uNode1, &uNode2, &gNode1, &gNode2);
		}

		syllableRun.next = NULL;
		syllableRun.prev = NULL;
		syllableRun.data.width  = 0;
		syllableRun.data.uStart = this->currUnode; 
		syllableRun.data.gStart = gNode; 
		top = gNode->data.ascent;
		bottom = top + gNode->data.height;


		while( gNode != gNode2->next )
		{
			syllableRun.data.width = (uint16)(syllableRun.data.width + LLM_GNODE_GET_AW_DEVICE(gNode->data.aw)); 

			if( gNode->data.ascent < top )
			{
				top = gNode->data.ascent;
			}

			if( (gNode->data.ascent + gNode->data.height) > bottom )
			{
				bottom = gNode->data.ascent + gNode->data.height;
			}

			syllableRun.data.gEnd = gNode; 

			gNode = gNode->next;
		}

		syllableRun.data.ascent = (uint16)top;
		syllableRun.data.fontID = this->currRun->data.fontID;
		syllableRun.data.height = (uint16)(bottom - top);
		syllableRun.data.line = this->currLine;
#ifdef LLM_NEED_SCRIPT
		syllableRun.data.script = this->currRun->data.script;
#endif 
		syllableRun.data.size = this->currRun->data.size;
		syllableRun.data.style = this->currRun->data.style;

		syllableRun.data.uEnd = uNode2;
		syllableRun.data.x = (uint16)(this->currLine->data.x + gNode->data.x);

		
		this->ffManager->setPropsAndRenderRun(&syllableRun);
	}
}
#endif 

void
LLMRunIter:: render( )
{
	if (currRun != NULL)
	{
		this->ffManager->renderRun(currRun);
	}
}

#if defined(ENABLE_DYNAMIC_RUNCHANGE) && defined(ENABLE_OTF)
int
LLMRunIter::setLanguage(LLMLangName langName)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	RunData * runDataPtr = &(RUN_DATA(this->currRun));
	if(LLM_isLangValid(langName, (LLMScriptName)runDataPtr->script))
	{
		if(runDataPtr->lang != (uint16)langName)
		{
			
			this->ffManager->modifyRunLang(this->currRun, (uint16)langName);

			
			setProperty(runDataPtr->size, runDataPtr->fontID, runDataPtr->style);
			return 1;
		}
	}

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpRetNullForCache();

	return 0;

}
#endif 

uint32
LLManager::searchRun( LineListNode *lineNode, LineRecListNode *para, LLMRunIter **oldIter, int x ,uint8 flagBeAtStart)
{
	register RunListNode *run = LLM_LINE_START_DRUN(&lineNode->data);
	register RunListNode *runEnd = LLM_RUN_DNEXT(LLM_LINE_END_DRUN(&lineNode->data));
	int32 count;
	int32 uniOffset = -1;
	uint16 trail = 0;

	
	x -= lineNode->data.x;

	if( x >= run->data.x )
	{
		while( (run != NULL) && (run != runEnd) && ( x >=  (run->data.x + run->data.width))  )
		{
			run = LLM_RUN_DNEXT(run);
		}

		if( (run == NULL) || (run == runEnd) )
		{
			run = LLM_LINE_END_DRUN(&lineNode->data);
			
			
			if( (x = run->data.x + run->data.width - 1) < 0 )
			{
				x = run->data.x;
			}
		}
	}
	else
	{
		x = 0;
		run = LLM_LINE_START_DRUN(&lineNode->data);
	}

	LLM_AssureInternalState(( run != NULL ), LLM_ERR_INTERNAL_RUNITER);


	if(*oldIter == NULL )
	{
		*oldIter = (LLMRunIter*)tsi_AllocMem( this->commonMemObject, sizeof(LLMRunIter) );
	}

	
	(*oldIter)->runIterCtor( this );
	(*oldIter)->currRun = run; 

	
	(*oldIter)->currPara = para;					
	(*oldIter)->currLine = lineNode;				

	if(run->data.gStart != NULL )
	{
		uniOffset = (*oldIter)->getUniIndexFromX( x - (run->data.x), &trail );
	}

	if( uniOffset < 0 )
	{
		uniOffset = 0;
	}

	count = 0;
	(*oldIter)->currUnode = run->data.uStart;

	while( count < uniOffset )
	{
		(*oldIter)->currUnode = (*oldIter)->currUnode->next;
		count++;
	}

	if( (trail == 1) && ((*oldIter)->currUnode != (LLM_LINE_END_DRUN(&lineNode->data))->data.uEnd) &&(!flagBeAtStart) )
	{
				
		
#ifdef ENABLE_BIDIR
		if(RUN_DATA(run).bLevel & 0x01)
		{
			

			
#ifdef ENABLE_LLM_UNISET
			
			if((*oldIter)->isFirstNode())
#else
			
			if((*oldIter)->isFirstSyllable())
#endif 
			{
				(*oldIter)->prev();
			}
#ifdef ENABLE_LLM_UNISET
			else 
			{
				
				(*oldIter)->getPrevUniset();
			}
#else
			else 
			{
				
				(*oldIter)->getPrevSyllable();
			}
#endif 
		}
		else
#endif 
#ifdef ENABLE_LLM_UNISET
		
		if((*oldIter)->isLastNode())
#else
		
		if((*oldIter)->isLastSyllable())
#endif 
		{
			(*oldIter)->next();
		}
#ifdef ENABLE_LLM_UNISET
		else 
		{
			
			(*oldIter)->getNextUniset();
		}
#else
		
		else 
		{
			
			(*oldIter)->getNextSyllable();
		}
#endif 
	}

	
#ifndef ENABLE_LLM_UNISET
	if ( GET_SYLLABLE_START((*oldIter)->currUnode) != 1 )
	{
		(*oldIter)->getPrevSyllable();
	}
#endif 

	return (uint32)uniOffset;
}

int
LLMRunIter::isFirstNode() const
{
	if((this->currRun->data.gStart == NULL) && (this->currRun->data.gEnd == NULL))
	{
		return -1;
	}
	else
	{
		return (this->currUnode == this->currRun->data.uStart);
	}
} 

int
LLMRunIter::isLastNode() const
{
	if((this->currRun->data.gStart == NULL) && (this->currRun->data.gEnd == NULL))
	{
		return -1;
	}
	else
	{
		return (this->currUnode == this->currRun->data.uEnd);
	}
} 

#ifndef ENABLE_LLM_UNISET

int
LLMRunIter::isFirstSyllable() const
{
	if((this->currRun->data.gStart == NULL) && (this->currRun->data.gEnd == NULL))
	{
		return -1;
	}
	else
	{
		UniListNode *uNode1 = this->currRun->data.uStart;
		int retVal = 0;

		while(GET_SYLLABLE_END(uNode1) != 2)
		{
			if(this->currUnode == uNode1)
			{
				retVal = 1;
				break;
			}

			uNode1 = uNode1->next;
		}

		if((retVal == 0) && (this->currUnode == uNode1))
		{
			retVal = 1;
		}

		return retVal;
	}
} 

int
LLMRunIter::isLastSyllable() const
{
	if((this->currRun->data.gStart == NULL) && (this->currRun->data.gEnd == NULL))
	{
		return -1;
	}
	else
	{
		UniListNode *uNode1 = this->currRun->data.uEnd;
		int retVal = 0;

		while(GET_SYLLABLE_START(uNode1) != 1)
		{
			if(this->currUnode == uNode1)
			{
				retVal = 1;
				break;
			}

			uNode1 = uNode1->prev;
		}

		if((retVal == 0) && (this->currUnode == uNode1))
		{
			retVal = 1;
		}

		return retVal;
	}
} 

#endif 

int
LLMRunIter::isFirstRun() const
{
	return (this->currLine->data.runStart == this->currRun);
} 

int
LLMRunIter::isLastRun() const
{
	return (this->currLine->data.runEnd == this->currRun);
} 

int
LLMRunIter::isFirstLine() const
{
	return(this->getLineIndex() == 0);
} 

int
LLMRunIter::isLastLine() const
{
	LLMParaAttributes paraAttrib;
	this->ffManager->getParagraphAttributes(this->getParaIndex(), &paraAttrib);
	return (paraAttrib.numLines - 1 == this->getLineIndex());
} 

int
LLMRunIter::isFirstRecord() const
{
	return(this->getParaIndex() == 0);
} 

int
LLMRunIter::isLastRecord() const
{
	return((this->ffManager->getNumPara() - this->getParaIndex() - 1) == 0);

} 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
int LLMRunIter::breakRun(int isBefore)
{
	UniListNode * tempUniNode = NULL;
    RunListNode * tempRunNode = NULL;

	tempUniNode  = this->currUnode;
	tempRunNode  = this->currRun;

	if(isBefore == 1)
	{
		while(!GET_SYLLABLE_START(tempUniNode))
		{
			tempUniNode = tempUniNode->prev;
		}

		if(tempUniNode == tempRunNode->data.uStart)
		{
			return 0;
		}
	}
	else
	{
		while(!GET_SYLLABLE_END(tempUniNode))
		{
			tempUniNode = tempUniNode->next;
		}

		if(tempUniNode == tempRunNode->data.uEnd)
		{
			return 0;
		}

		if(tempUniNode != tempRunNode->data.uEnd)
		{
			tempUniNode = tempUniNode->next;
		}
	}

	this->currRun = this->ffManager->breakRun(tempUniNode,tempRunNode);

	return 1;

}
#endif 

#ifdef ENABLE_DYNAMIC_RUNCHANGE
void LLMRunIter::breakRec()
{
	Runiter_ParentAPISetjmp();
	RunIter_ValidateJumpBuf();

	this->ffManager->breakRec(this->currUnode,this->currRun,this->currPara,&this->currRun,&this->currPara,&this->currUnode);

	this->currLine = this->currRun->data.line;

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();

}
#endif 

int
LLMRunIter::setRunIterByUnicodeIndex(int32 unicodeIndex, RunListNode ** runNode, UniListNode ** uniNode)
{
	
	int errCode = 0; 

	if(unicodeIndex >= 0)
	{
		Runiter_CheckAndSetjmp();

		LineRecListNode *para = this->ffManager->rHead;
		LineRecListNode *prevPara = NULL;
		RunListNode *tmpRun = NULL;
		RunListNode *prevRun = NULL;
		RunListNode *runEndNext = NULL;
		uint32 unicodeOffsetFromPara = 0;
		UniListNode *unode = NULL;
		UniListNode *uEndNext = NULL;

		RunIter_ValidateJumpBuf();

		if( (uint32)unicodeIndex >= this->currPara->data.uniStart )
		{
			para = this->currPara;
		}

		
		
		while((para != NULL) && (para->data.uniStart <= (uint32)unicodeIndex))
		{
			prevPara = para;
			para = para->next;
		}

		if((unicodeIndex - prevPara->data.uniStart) <= (prevPara->data.pBreak->data.index))
		{
			
			unicodeOffsetFromPara = unicodeIndex - prevPara->data.uniStart;

			tmpRun = prevPara->data.lStart->data.runStart;
			runEndNext = prevPara->data.lEnd->data.runEnd->next;

			RunIter_AssureInternalState((tmpRun != NULL), LLM_ERR_INTERNAL_RUNITER);
			while((tmpRun != runEndNext) && (tmpRun->data.uStart->data.index <= unicodeOffsetFromPara))
			{
				prevRun = tmpRun;
				tmpRun = tmpRun->next;
			}

			RunIter_AssureInternalState((prevRun != NULL), LLM_ERR_INTERNAL_RUNITER);
			if((prevRun->data.uEnd->data.index >= unicodeOffsetFromPara) && (prevRun->data.gStart != NULL))
			{
				
				unode = prevRun->data.uStart;
				uEndNext = prevRun->data.uEnd->next;

				while((unode != uEndNext) && (unode->data.index < unicodeOffsetFromPara))
				{
					unode = unode->next;
				}

				if(unode != uEndNext)
				{
					
					this->currUnode = unode;
					this->currRun = prevRun;
					this->currPara = prevPara;					
					this->currLine = prevRun->data.line;		
					

#ifndef ENABLE_LLM_UNISET
					if ( GET_SYLLABLE_START(this->currUnode) != 1 )
					{
						this->getPrevSyllable();
					}
#endif 
					errCode = 1; 
				}
				else
				{
					

					errCode = 2;
				}
			}
			else
			{
				errCode = 2;
				if(runNode != NULL)
				{
					(* runNode)   = prevRun;
				}

				if((uniNode != NULL) && (prevRun != NULL))
				{
					(* uniNode)   = prevRun->data.uStart;
				}
			}
		}

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmp();
	}

	return errCode;
}

#ifdef ENABLE_DYNAMIC_RUNCHANGE

void LLMRunIter::addString(uint8 * str,int isBefore)
{
	UniListNode * tempUniNode = this->currUnode;

	if(isBefore == 1)
	{
		while(!GET_SYLLABLE_START(tempUniNode))
		{
			tempUniNode = tempUniNode->prev;
		}
	}
	else
	{
		while(!GET_SYLLABLE_END(tempUniNode))
		{
			tempUniNode = tempUniNode->next;
		}
	}

	this->ffManager->addStringList(tempUniNode,this->currRun, str,this->currPara,
		                           &this->currUnode, &this->currRun, &this->currPara,isBefore);
	this->currLine = this->currRun->data.line;
}


void LLMRunIter::deleteString(int uniStart,int uniEnd)
{
	Runiter_ParentAPISetjmp();

	int errCode;

	RunListNode * firstRun = NULL;
	UniListNode * firstNode = NULL;

	RunListNode * lastRun = NULL;
	UniListNode * lastNode = NULL;

	RunIter_ValidateJumpBuf();

	errCode = this->setRunIterByUnicodeIndex(uniStart,&firstRun,&firstNode);
	if(errCode != 2)
	{
		firstRun = this->currRun;
		firstNode = this->currUnode;
	}
	else if((firstRun->next != NULL) && (firstRun->data.gStart != NULL))
	{
		
		firstRun  = firstRun->next;
		firstNode = firstRun->data.uStart;
	}

	errCode = this->setRunIterByUnicodeIndex(uniEnd,&lastRun,&lastNode);
	if(errCode != 2)
	{
		lastRun = this->currRun;
		lastNode = this->currUnode;
	}

	
	while(!GET_SYLLABLE_END(lastNode))
	{
		lastNode = lastNode->next;
	}
	if((lastNode != lastRun->data.uEnd) && (lastRun->prev != NULL))
	{
		lastRun  = lastRun->prev;
		lastNode = lastRun->data.uEnd;
	}

	this->ffManager->deleteString(firstNode,firstRun,lastNode,lastRun,&lastNode,&lastRun,&this->currPara);

	this->currRun  = lastRun;
	this->currUnode = lastNode;
	this->currLine = lastRun->data.line;

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();

}

#ifdef ENABLE_EXTRA_RUN_PROPS
#ifdef ENABLE_LINES_STYLES
void
LLMRunIter::setLineStyle(LLMLineType lineType, LLMLineStyle lineStyle)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	this->ffManager->modifyRunLineStyle(this->currRun, lineType, lineStyle);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}

LLMLineStyle
LLMRunIter::getLineStyle(LLMLineType lineType)
{
	return LLM_GET_LINE_LINESTYLE(RUN_DATA(this->currRun).lineStyle, lineType);
}
#endif 

#ifdef ENABLE_ANCHOR_RUN
void LLMRunIter::anchorRun(int16 x)
{
	
	
	if( ((x != this->currRun->data.deltaX) || (this->currUnode != this->currRun->data.uStart)) 
		&& (this->currRun->data.gStart != NULL))
	{
		Runiter_ParentAPISetjmp();

		UniListNode * tempUniNode = this->currUnode;
		UniListNode * uNode1 = NULL;
		UniListNode * uNode2 = NULL;
		GidListNode * gNode1 = NULL;
		GidListNode * gNode2 = NULL;
#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
		uint32 leftIndent = this->currPara->data.leftIndent;
		uint32 rightIndent = this->currPara->data.rightIndent;
#endif 
		

		RunIter_ValidateJumpBuf();

		
		

		
		{
			while(!GET_SYLLABLE_START(tempUniNode))
			{
				tempUniNode = tempUniNode->prev;
			}
		}

		getMappingInfoU (tempUniNode,
								 this->currRun->data.uStart, this->currRun->data.uEnd,
								 this->currRun->data.gStart, this->currRun->data.gEnd,
								 &uNode1, &uNode2, &gNode1, &gNode2
								 INCLUDE_ARG_GRACEFULLY(&this->ffManager->llmEnv));

		
		
		if((x + gNode1->data.width) < (int)(this->ffManager->getLogicalWidth()
#ifdef ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
			- (leftIndent + rightIndent)
#endif 
			))
		{
			this->currRun = this->ffManager->breakRun(tempUniNode,this->currRun);
			this->currRun->data.deltaX = x;
			this->ffManager->anchorRun(this->currLine->data.runStart,this->currPara);
		}

		RunIter_checkAndInvalidateJumpBuf();
		RunIter_AfterLongjmp();
	}
}

void LLMRunIter::updateRecord()
{
	Runiter_ParentAPISetjmp();
	RunIter_ValidateJumpBuf();
	
	this->ffManager->updateRecord(this->currPara);

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();
}

#endif 
#endif 

#ifdef ENABLE_FLOATING_OBJECT
void LLMRunIter::insertRun(uint16 width,uint16 height,uint8 beforeFlag,uint16 fltImgIndex)
{
	Runiter_ParentAPISetjmp();

	UniListNode * tempUniNode = this->currUnode;

	RunIter_ValidateJumpBuf();

	if(beforeFlag)
	{
		while(!GET_SYLLABLE_START(tempUniNode))
		{
			tempUniNode = tempUniNode->prev;
		}
	}
	else
	{
		while(!GET_SYLLABLE_END(tempUniNode))
		{
			tempUniNode = tempUniNode->next;
		}

		if(tempUniNode != this->currRun->data.uEnd)
		{
			tempUniNode = tempUniNode->next;
		}
	}

	this->ffManager->insertRun(tempUniNode,this->currRun,width,height,1,beforeFlag,fltImgIndex,&currUnode,&currRun);
	this->currLine = this->currRun->data.line;

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();
}
#endif 


#ifdef ENABLE_CUSTOMRUN
uint8 LLMRunIter::getRunType()
{
	return this->currRun->data.objType;
}
#endif 


#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_LINE_COLOR)
void LLMRunIter::setLineColor(LLMLineType lineType, uint8 red, uint8 green, uint8 blue)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	this->ffManager->modifyRunLineColor(this->currRun, lineType, red, green, blue);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}
#endif 

#endif 

int LLMRunIter::nextLine()
{
	if(this->currLine->next != NULL)
	{
		this->currLine = this->currLine->next;
		this->currPara = this->currLine->data.rec;

		this->currRun   = this->currLine->data.runStart;
		this->currUnode = this->currRun->data.uStart;

		return 1;
	}

	return 0;
}

int LLMRunIter::prevLine()
{
	if(this->currLine->prev != NULL)
	{
		this->currLine = this->currLine->prev;
		this->currPara = this->currLine->data.rec;

		this->currRun   = this->currLine->data.runStart;
		this->currUnode = this->currRun->data.uStart;

		return 1;
	}

	return 0;
}

int LLMRunIter::nextRec()
{
	if(this->currPara->next != NULL)
	{
		this->currPara = this->currPara->next;
		this->currLine = this->currPara->data.lStart;

		this->currRun   = this->currLine->data.runStart;
		this->currUnode = this->currRun->data.uStart;

		return 1;
	}

	return 0;
}

int LLMRunIter::prevRec()
{
	if(this->currPara->prev != NULL)
	{
		this->currPara = this->currPara->prev;
		this->currLine = this->currPara->data.lStart;

		this->currRun   = this->currLine->data.runStart;
		this->currUnode = this->currRun->data.uStart;

		return 1;
	}

	return 0;
}

#if (defined ENABLE_DYNAMIC_RUNCHANGE) && (defined ENABLE_RUN_ANTIALIASED)
#ifndef LLM_COLOR_FORMAT_MONO
void LLMRunIter::setAliasingMode(LLMAlias aliasMode)
{
	if(aliasMode != RUN_DATA(this->currRun).aliasingMode)
	{
		Runiter_ParentAPISetjmpForCache();
		RunIter_ValidateJumpBufForCache();

		this->ffManager->modifyRunAliasing(this->currRun, aliasMode);

		RunIter_CheckAndInvalidateJumpBufForCache();
		RunIter_AfterLongjmpForCache();
	}
}
#endif  
#endif 

void LLMRunIter::getNextWord(uint8 * posFlag)
{
	Runiter_ParentAPISetjmp();
	RunIter_ValidateJumpBuf();

	if(this->currUnode == this->ffManager->rTail->data.uEnd->prev)
	{
		(* posFlag) = 1;
		RunIter_checkAndInvalidateJumpBuf();
		return;
	}	

	if(this->currUnode == this->currRun->data.uEnd)
	{
		if(this->currRun == this->currLine->data.runEnd)
		{
			if(this->currLine == this->currPara->data.lEnd)
			{
				this->currPara = this->currPara->next;
				RunIter_AssureInternalState((this->currPara != NULL), LLM_ERR_INTERNAL_RUNITER);
			}
			this->currLine = this->currLine->next;
			RunIter_AssureInternalState((this->currLine != NULL), LLM_ERR_INTERNAL_RUNITER);
		}
		this->currRun = this->currRun->next;
		RunIter_AssureInternalState((this->currRun != NULL), LLM_ERR_INTERNAL_RUNITER);
		this->currUnode = this->currRun->data.uStart;
	}
	else
	{
		this->currUnode = this->currUnode->next;
	}

	if((this->currUnode == this->currRun->data.uStart) && (this->currRun == this->currLine->data.runStart))
	{
		(* posFlag) = 0;
		RunIter_checkAndInvalidateJumpBuf();
		return;
	}

	
	while(!LLM_IS_WHITESPACE(this->currUnode->data.unicode))
	{
		if(this->currUnode == this->currRun->data.uEnd)
		{
			if(this->currRun == this->currLine->data.runEnd)
			{
				(* posFlag) = 1;
				RunIter_checkAndInvalidateJumpBuf();
				return;
			}
			else
			{
				this->currRun = this->currRun->next;
				this->currUnode = this->currRun->data.uStart;
			}
		}
		else if((this->currUnode == this->currRun->data.uStart) && (this->currRun == this->currLine->data.runStart))
		{
			break;
		}
		else
		{
			this->currUnode = this->currUnode->next;
		}
	}

	
	while(LLM_IS_WHITESPACE(this->currUnode->data.unicode))
	{
		if(this->currUnode == this->currRun->data.uEnd)
		{
			if(this->currRun == this->currLine->data.runEnd)
			{
				break;
			}
			else
			{
				this->currRun = this->currRun->next;
				this->currUnode = this->currRun->data.uStart;
			}
		}
		else
		{
			this->currUnode = this->currUnode->next;
		}
	}

	if((this->currRun == this->currLine->data.runEnd) && (this->currUnode == this->currRun->data.uEnd))
	{
		(* posFlag) = 1;
	}
	else
	{
		(* posFlag) = 0;
	}

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();
}


void LLMRunIter::getPrevWord(uint8 * posFlag)
{
	Runiter_ParentAPISetjmp();

	RunIter_ValidateJumpBuf();

	if(this->currUnode == this->ffManager->rHead->data.uStart)
	{
		(* posFlag) = 0;
		RunIter_checkAndInvalidateJumpBuf();
		return;
	}

	if(this->currUnode == this->currRun->data.uStart)
	{
		if(this->currRun == this->currLine->data.runStart)
		{
			if(this->currLine == this->currPara->data.lStart)
			{
				this->currPara = this->currPara->prev;
				RunIter_AssureInternalState((this->currPara != NULL), LLM_ERR_INTERNAL_RUNITER);
			}
			this->currLine = this->currLine->prev;
			RunIter_AssureInternalState((this->currLine != NULL), LLM_ERR_INTERNAL_RUNITER);
		}
		this->currRun = this->currRun->prev;
		RunIter_AssureInternalState((this->currRun != NULL), LLM_ERR_INTERNAL_RUNITER);
		this->currUnode = this->currRun->data.uEnd;
	}
	else
	{
		this->currUnode = this->currUnode->prev;
	}

	
	if(this->currRun->data.gStart == NULL)
	{
		(* posFlag) = 0;
		RunIter_checkAndInvalidateJumpBuf();
		return;
	}

	
	if((this->currUnode == this->currRun->data.uEnd) && (this->currRun == this->currLine->data.runEnd))
	{		
		(* posFlag) = 1;
		RunIter_checkAndInvalidateJumpBuf();
		return;
	}

	
	if(LLM_IS_WHITESPACE(this->currUnode->data.unicode))
	{
		while(LLM_IS_WHITESPACE(this->currUnode->data.unicode))
		{
			if(this->currUnode == this->currRun->data.uStart)
			{
				if(this->currRun == this->currLine->data.runStart)
				{
					(* posFlag) = 0;
					RunIter_checkAndInvalidateJumpBuf();
					return;
				}
				else
				{
					this->currRun = this->currRun->prev;
					this->currUnode = this->currRun->data.uEnd;
				}
			}
			else
			{
				this->currUnode = this->currUnode->prev;
			}
		}
	}
	

	
	while(!LLM_IS_WHITESPACE(this->currUnode->data.unicode))
	{
		if(this->currUnode == this->currRun->data.uStart)
		{
			if(this->currRun == this->currLine->data.runStart)
			{
				(* posFlag) = 0;
				RunIter_checkAndInvalidateJumpBuf();
				return;
			}
			else
			{
				this->currRun = this->currRun->prev;
					this->currUnode = this->currRun->data.uEnd;
			}
		}
		else
		{
			this->currUnode = this->currUnode->prev;
		}
	}

	if(this->currUnode == this->currRun->data.uEnd)
	{
		this->currRun = this->currRun->next;
		this->currLine = this->currRun->data.line;
		this->currPara = this->currLine->data.rec;
	}
	this->currUnode = this->currUnode->next;
	(* posFlag) = 0;

	RunIter_checkAndInvalidateJumpBuf();
	RunIter_AfterLongjmp();
}

void LLMRunIter::getWordStartEnd(uint32 * startIndex, uint32 * endIndex, uint8 checkSpace)
{
	RunListNode * tempRun = this->currRun;
	UniListNode * tempNode = this->currUnode;
	uint8 flagStartEnd = 0;	

	(*startIndex) = 0xFFFF;
	(*endIndex)   = 0xFFFF;

	if((tempNode == tempRun->data.uStart) && (tempRun == this->currLine->data.runStart))
	{
		flagStartEnd = 0x01;
		(*startIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
	}
	
	if((tempNode == tempRun->data.uEnd) && (tempRun == this->currLine->data.runEnd))
	{
		flagStartEnd = (uint8)(flagStartEnd | 0x02);
		(*endIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
	}

	
	if((flagStartEnd & 0x01) != 0x01)
	{
		if(LLM_IS_WHITESPACE(tempNode->data.unicode))
		{
			while(LLM_IS_WHITESPACE(tempNode->data.unicode))
			{
				if(tempNode == tempRun->data.uStart)
				{
					if(tempRun == this->currLine->data.runStart)
					{
						(*startIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
						goto CALC_END;
					}
					tempRun = tempRun->prev;
				}
				tempNode = tempNode->prev;
			}
		}

		while(!LLM_IS_WHITESPACE(tempNode->data.unicode))		
		{
			if(tempNode == tempRun->data.uStart)
			{
				if(tempRun == this->currLine->data.runStart)
				{
					(*startIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
					goto CALC_END;
				}
				tempRun = tempRun->prev;
			}
			tempNode = tempNode->prev;
		}

		tempNode = tempNode->next;
		(* startIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);

	}

CALC_END:
	
	tempNode = this->currUnode;
	tempRun  = this->currRun;
	if((flagStartEnd & 0x02) != 0x02)
	{
		while(!LLM_IS_WHITESPACE(tempNode->data.unicode))
		{
			if(tempNode == tempRun->data.uEnd)
			{
				if(tempRun == this->currLine->data.runEnd)
				{
					(*endIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
					return;
				}
				tempRun = tempRun->next;
			}
			tempNode = tempNode->next;
		}

		
		if(LLM_IS_WHITESPACE(tempNode->data.unicode))
		{
			if(checkSpace)
			{
				while(LLM_IS_WHITESPACE(tempNode->data.unicode))
				{
					if(tempNode == tempRun->data.uEnd)
					{
						if(tempRun == this->currLine->data.runEnd)
						{
							(*endIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
							return;
						}
						tempRun = tempRun->next;
					}
					tempNode = tempNode->next;
				}
			}

			
			if(tempRun != this->ffManager->runHead)
			{
				if(tempNode == tempRun->data.uStart)
				{
					tempRun = tempRun->prev;
				}
				tempNode = tempNode->prev;
			}
			(* endIndex) = (uint32)(tempNode->data.index + this->currPara->data.uniStart);
		}
	}

}


#ifdef ENABLE_RUN_LEVEL_OTF
void LLMRunIter::setOTFFeatures(GSUBPOSFeatures * gsubFeatures, GSUBPOSFeatures *gposFeatures)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	RunOTFFeatures* gsubposPtr;

	if((gsubFeatures == NULL) || (gposFeatures == NULL))
	{
		
		gsubposPtr = NULL;
	}
	else
	{
		gsubposPtr = this->ffManager->createOTFEntry(gsubFeatures, gposFeatures);
	}

	this->ffManager->modifyRunOtfPtr(this->currRun, gsubposPtr);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}

#endif 

#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
void LLMRunIter::setAlphaFactor(uint8 alphaFactor)
{
	if(alphaFactor <= 100)
	{
		Runiter_ParentAPISetjmpForCache();
		RunIter_ValidateJumpBufForCache();

		this->ffManager->modifyRunAlphaFactor(this->currRun, alphaFactor);

		RunIter_CheckAndInvalidateJumpBufForCache();
		RunIter_AfterLongjmpForCache();
	}
}
#endif 



#ifdef ENABLE_DYNAMIC_RUNCHANGE
#ifndef LLM_NO_COLOR_LCD_FILTERS
void LLMRunIter::setForeColor(uint8 foreR, uint8 foreG, uint8 foreB)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	this->ffManager->modifyRunFColor(this->currRun, foreR, foreG, foreB);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}


void LLMRunIter::setBackColor(uint8 backR, uint8 backG, uint8 backB)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	this->ffManager->modifyRunBColor(this->currRun, backR, backG, backB);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}
#endif 


void LLMRunIter::setSize(LLM_FONTSIZE_TYPE size)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	setProperty(size, RUN_DATA(this->currRun).fontID, RUN_DATA(this->currRun).style);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}


void LLMRunIter::setFont(int fontID)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	setProperty(RUN_DATA(this->currRun).size, fontID, RUN_DATA(this->currRun).style);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}


void LLMRunIter::setStyleVector(int styleVector)
{
	Runiter_ParentAPISetjmpForCache();
	RunIter_ValidateJumpBufForCache();

	setProperty(RUN_DATA(this->currRun).size, RUN_DATA(this->currRun).fontID, styleVector);

	RunIter_CheckAndInvalidateJumpBufForCache();
	RunIter_AfterLongjmpForCache();
}

#endif 

#endif 



