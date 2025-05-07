/*
 * valgpos.c
 * $Header: /home/archive/Panorama/layout/otf/src/valgpos.c,v 1.17 2011/12/30 12:42:27 manish Exp $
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
#include FF_SYSHEAD_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_VALGSUBPOS_HEADER
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTFLANGSYS_HEADER

#ifdef ENABLE_LLE
#ifdef ENABLE_OTF_GPOS
#ifdef ENABLE_OTF_VALIDATION



#define MaxGPOSLookupTypes 9


static int isGPOSLookupListValid ( otfClass *t, InputStream * in, PlaceHolder * ph);
static int validateGPOSLookup(InputStream * in, PlaceHolder *ph, uint16 nestingLevel);



LLM_DEFINE_VAL_GPOS_LOOKUP(1);
LLM_DEFINE_VAL_GPOS_LOOKUP(2);
LLM_DEFINE_VAL_GPOS_LOOKUP(3);
LLM_DEFINE_VAL_GPOS_LOOKUP(4);
LLM_DEFINE_VAL_GPOS_LOOKUP(5);
LLM_DEFINE_VAL_GPOS_LOOKUP(6);
LLM_DEFINE_VAL_GPOS_LOOKUP(7);
LLM_DEFINE_VAL_GPOS_LOOKUP(8);
LLM_DEFINE_VAL_GPOS_LOOKUP(9);


static const
validateLookupTypeMethod validateGPOSLookupTypeMethodArray[MaxGPOSLookupTypes] =
{
	LLM_REFER_VAL_GPOS_LOOKUP(1),
	LLM_REFER_VAL_GPOS_LOOKUP(2),
	LLM_REFER_VAL_GPOS_LOOKUP(3),
	LLM_REFER_VAL_GPOS_LOOKUP(4),
	LLM_REFER_VAL_GPOS_LOOKUP(5),
	LLM_REFER_VAL_GPOS_LOOKUP(6),
	LLM_REFER_VAL_GPOS_LOOKUP(7),
	LLM_REFER_VAL_GPOS_LOOKUP(8),
	LLM_REFER_VAL_GPOS_LOOKUP(9)
};


int
validateGPOS(otfClass *t, PlaceHolder * ph)
{
	
	InputStream *tempStream;

#ifdef LLM_DEBUG_PRINT
	printf("** Validating GPOS\n");
#endif 

	UNUSED(ph);

	
	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->scriptListOffset,
		t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->scriptListOffset, 0, NULL );
	validAssert((isScriptListValid(t->LLM_GET_GPOS, tempStream, ph)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->featureListOffset,
		t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->featureListOffset, 0, NULL );
	validAssert((isFeatureListValid(t->LLM_GET_GPOS, tempStream, ph)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->lookupListOffset,
		t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->lookupListOffset, 0, NULL );
	validAssert((isGPOSLookupListValid(t, tempStream, ph)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

#ifdef LLM_DEBUG_PRINT
	printf("scriptListOffset %d featureListOffset %d lookupListOffset %d\n",
		t->gpos->scriptListOffset, t->LLM_GET_GPOS->featureListOffset, t->LLM_GET_GPOS->lookupListOffset);
	printf("** Ends Validating GPOS\n");
#endif 

	return 1;

}



static int
isGPOSLookupListValid ( otfClass *t, InputStream * in, PlaceHolder * ph)
{
	UNUSED(ph);
	
	if(t->LLM_GET_GPOS->lookupListOffset != 0)
	{
		uint16 lookupCount;
		int index;
		uint32 selfOffset = Tell_InputStream(in);
		uint32 tempOffset;
		
		uint16 nestingLevel = 0;

		UNUSED(nestingLevel);

		
		
		validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		lookupCount = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("GPOS Lookup Count = %d\n", lookupCount);
#endif 

		
		
		validAssert(((in->pos + lookupCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		for(index = 0; index < lookupCount; index ++)
		{

			
			Seek_InputStream(in,selfOffset + 2 + index * 2);

			
			tempOffset = (uint16)ReadInt16(in);

			
			Seek_InputStream(in,selfOffset + tempOffset);

			
			validAssert((validateGPOSLookup(in, ph, nestingLevel)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		}

	}

	return TRUE;

}



static int
validateGPOSLookup(InputStream * in, PlaceHolder * ph, uint16 nestingLevel)
{

	UNUSED(ph);
	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	{
		uint16 subTableCount;
		uint16 index;
		uint16 tempOffset;
		uint16 lookupType;
		uint16 lookupFlag;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		lookupType = (uint16)ReadInt16(in);

		
		validAssert(((lookupType > 0) && (lookupType < 10)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
		lookupFlag = (uint16)ReadInt16(in);
		UNUSED(lookupFlag);

		
		subTableCount = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("LookupType %d subTableCount %d\n", lookupType, subTableCount);
#endif 

		
		validAssert(((in->pos + subTableCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		for(index = 0; index < subTableCount; index ++)
		{
			
			Seek_InputStream(in, selfOffset + 6 + index * 2);

			
			tempOffset = (uint16)ReadInt16(in);

			
			validAssert(((selfOffset + tempOffset) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validAssert((validateGPOSLookupTypeMethodArray[lookupType - 1](in, ph, nestingLevel)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		}

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(1)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 1 - Format = %d\n", posFormat);
#endif 

	
	validAssert(((posFormat >= 1) && (posFormat <=2)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	switch(posFormat)
	{
		
	case 1:
		{
			uint16 coverage;
			uint16 valueFormat;

			
			validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			coverage = (uint16)ReadInt16(in);
			valueFormat = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + getValueRecordLength(valueFormat)) <=  in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

		}

		break;

		
	case 2:
		{
			uint16 coverage;
			uint16 valueCount;
			uint16 valueFormat;

			
			validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			coverage = (uint16)ReadInt16(in);
			valueFormat = (uint16)ReadInt16(in);
			valueCount = (uint16)ReadInt16(in);

			validAssert(((in->pos + valueCount * getValueRecordLength(valueFormat)) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

		}

		break;

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(2)
{

	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	uint16 coverage;
	uint16 valueFormat1;
	uint16 valueFormat2;
	
	register uint32 tempOffset;
	register uint16 index;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 2 - Format = %d ", posFormat);
#endif 

	
	validAssert(((posFormat >= 1) && (posFormat <=2)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	switch(posFormat)
	{
	case 1:
		{
			uint16 pairSetCount;
			uint16 pairSetOffset;
			uint16 pairValueCount;

			
			tempOffset = selfOffset + 10;

			
			validAssert(((in->pos + 8) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			coverage = (uint16)ReadInt16(in);
			valueFormat1 = (uint16)ReadInt16(in);
			valueFormat2 = (uint16)ReadInt16(in);
			pairSetCount = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			for(index = 0; index < pairSetCount; index ++)
			{
				Seek_InputStream(in, tempOffset + index * 2);

				pairSetOffset = (uint16)ReadInt16(in);

				Seek_InputStream(in, selfOffset + pairSetOffset);

				
				pairValueCount = (uint16)ReadInt16(in);

				
				validAssert(((in->pos + pairValueCount * (2 + getValueRecordLength(valueFormat1) + getValueRecordLength(valueFormat2))) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			}

		}

		break;

	case 2:
		{
			uint16 class1Count;
			uint16 class2Count;

			
			validAssert(((in->pos + 14) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			coverage = (uint16)ReadInt16(in);
			valueFormat1 = (uint16)ReadInt16(in);
			valueFormat2 = (uint16)ReadInt16(in);

			
			ReadInt32(in);

			class1Count = (uint16)ReadInt16(in);
			class2Count = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, selfOffset + 16);
			
			validAssert(((in->pos + class1Count * class2Count * (getValueRecordLength(valueFormat1) + getValueRecordLength(valueFormat2)))), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		}

		break;

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(3)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 coverage;
	uint16 entryExitCount;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 3 - Format = %d ", posFormat);
#endif 

	
	validAssert((posFormat == 1), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	
	validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	coverage = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + coverage);
	validateCoverage(in, ph);

	
	Seek_InputStream(in, selfOffset + 4);

	entryExitCount = (uint16)ReadInt16(in);

	
	validAssert(((in->pos + entryExitCount * 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(4)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 markCoverage;
	uint16 baseCoverage;
	uint16 classCount;
	uint16 baseArray;
	uint16 baseCount;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 4 - Format = %d ", posFormat);
#endif 

	
	validAssert((posFormat == 1), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	
	validAssert(((in->pos + 10) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	markCoverage = (uint16)ReadInt16(in);
	baseCoverage = (uint16)ReadInt16(in);
	classCount = (uint16)ReadInt16(in);
	
	ReadInt16(in);
	baseArray = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + markCoverage);
	validateCoverage(in, ph);

	Seek_InputStream(in, selfOffset + baseCoverage);
	validateCoverage(in, ph);

	
	Seek_InputStream(in, selfOffset + baseArray);

	
	validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	baseCount = (uint16)ReadInt16(in);

	
	
	validAssert(((in->pos + baseCount * classCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(5)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 markCoverage;
	uint16 ligCoverage;
	uint16 classCount;
	uint16 ligArray;
	uint32 tempOffset;
	uint16 ligCount;
	register uint16 index;
	uint16 ligAttach;
	uint16 componentCount;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 5 - Format = %d ", posFormat);
#endif 

	
	validAssert((posFormat == 1), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	
	validAssert(((in->pos + 10) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	markCoverage = (uint16)ReadInt16(in);
	ligCoverage = (uint16)ReadInt16(in);
	classCount = (uint16)ReadInt16(in);
	
	ReadInt16(in);
	ligArray = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + markCoverage);
	validateCoverage(in, ph);

	Seek_InputStream(in, selfOffset + ligCoverage);
	validateCoverage(in, ph);

	
	Seek_InputStream(in, selfOffset + ligArray);

	
	ligCount = (uint16)ReadInt16(in);

	
	tempOffset = Tell_InputStream(in);

	for(index = 0; index < ligCount; index ++)
	{
		Seek_InputStream(in, tempOffset + index * 2);

		ligAttach = (uint16)ReadInt16(in);

		
		Seek_InputStream(in, tempOffset - 2 + ligAttach);

		componentCount = (uint16)ReadInt16(in);

		
		validAssert(((in->pos + componentCount * classCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(6)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 mark1Coverage;
	uint16 mark2Coverage;
	uint16 classCount;
	uint16 mark2Array;
	uint16 mark2Count;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 6 - Format = %d ", posFormat);
#endif 

	
	validAssert((posFormat == 1), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	
	validAssert(((in->pos + 10) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	mark1Coverage = (uint16)ReadInt16(in);
	mark2Coverage = (uint16)ReadInt16(in);
	classCount = (uint16)ReadInt16(in);
	
	ReadInt16(in);
	mark2Array = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + mark1Coverage);
	validateCoverage(in, ph);

	Seek_InputStream(in, selfOffset + mark2Coverage);
	validateCoverage(in, ph);

	
	Seek_InputStream(in, selfOffset + mark2Array);

	
	validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	mark2Count = (uint16)ReadInt16(in);

	
	
	validAssert(((in->pos + mark2Count * classCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(7)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 coverage;
	register uint16 index;
	register uint16 index1;
	uint16 glyphCount;
	uint16 posCount;
	uint8 classFlag = 0;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 7 - Format = %d ", posFormat);
#endif 

	
	validAssert(((posFormat >= 1) && (posFormat <= 3)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	switch(posFormat)
	{

	
	case 2: classFlag = 1;
	case 1:
		{
			uint16 posRuleSetCount;
			uint16 posRuleCount;
			uint32 posRuleSetOffset;
			uint8 arrayOffset = 6;
			uint32 posRuleOffset;

			
			validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, selfOffset + 4);

			
			if(classFlag == 1)
			{
				
				validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
				ReadInt16(in);

				
				arrayOffset += 2;
			}

			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			posRuleSetCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + posRuleSetCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			for(index = 0; index < posRuleSetCount; index ++)
			{
				
				Seek_InputStream(in, selfOffset + arrayOffset + 2 * index);

				
				posRuleSetOffset = selfOffset + ReadInt16(in);

				
				Seek_InputStream(in, posRuleSetOffset);

				
				validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

				
				posRuleCount = (uint16)ReadInt16(in);

				
				validAssert(((in->pos + posRuleCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

				for(index1 = 0; index1 < posRuleCount; index1 ++)
				{
					Seek_InputStream(in, posRuleSetOffset + 2 + index1 * 2);

					
					posRuleOffset = posRuleSetOffset + ReadInt16(in);

					
					Seek_InputStream(in, posRuleOffset);

					
					validAssert(((in->pos + 4) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

					
					glyphCount = (uint16)ReadInt16(in);
					posCount = (uint16)ReadInt16(in);

					
					validAssert(((in->pos + (glyphCount - 1)* 2 + posCount * 4) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

				}

			}

		}

		break;

	case 3:
		{

			
			validAssert(((in->pos + 4) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			glyphCount = (uint16)ReadInt16(in);
			posCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + glyphCount * 2 + posCount * 4) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			for(index = 0; index < glyphCount; index ++)
			{
				
				Seek_InputStream(in, selfOffset + 6 + index * 2);

				
				coverage = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + coverage);
				validateCoverage(in, ph);

			}

		}

		break;

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(8)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 coverage;
	register uint16 index;
	register uint32 tempOffset;
	
	uint16 glyphCount;
	uint16 posCount;
	uint8 classFlag = 0;

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 8 - Format = %d ", posFormat);
#endif 

	
	validAssert(((posFormat >= 1) && (posFormat <= 3)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	switch(posFormat)
	{

	
	case 2: classFlag = 1;
	case 1:
		{
			uint16 chainPosRuleSetCount;
			uint16 chainPosRuleCount;
			uint32 chainPosRuleSetOffset;
			uint8 arrayOffset = 6;
			register uint16 index1;


			
			validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, selfOffset + 4);

			
			if(classFlag == 1)
			{
				
				validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
				ReadInt16(in);
				ReadInt16(in);
				ReadInt16(in);

				
				arrayOffset += 6;

			}

			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			chainPosRuleSetCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + chainPosRuleSetCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			for(index = 0; index < chainPosRuleSetCount; index ++)
			{
				
				Seek_InputStream(in, selfOffset + arrayOffset + 2 * index);

				
				chainPosRuleSetOffset = selfOffset + ReadInt16(in);

				
				if(chainPosRuleSetOffset != selfOffset)
				{

					
					Seek_InputStream(in, chainPosRuleSetOffset);

					
					validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

					
					chainPosRuleCount = (uint16)ReadInt16(in);

					
					validAssert(((in->pos + chainPosRuleCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

					
					for(index1 = 0; index1 < chainPosRuleCount; index1 ++)
					{

						
						Seek_InputStream(in, chainPosRuleSetOffset + 2 + index1 * 2);

						
						tempOffset = chainPosRuleSetOffset + ReadInt16(in);

						
						Seek_InputStream(in, tempOffset);

						
						validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

						
						glyphCount = (uint16)ReadInt16(in);
						
						validAssert(((in->pos + glyphCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
						tempOffset += (2 + glyphCount * 2);

						
						Seek_InputStream(in, tempOffset);
						
						glyphCount = (uint16)ReadInt16(in);
						
						validAssert(((in->pos + (glyphCount - 1)*2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
						tempOffset += glyphCount * 2;

						
						Seek_InputStream(in, tempOffset);
						
						glyphCount = (uint16)ReadInt16(in);
						
						validAssert(((in->pos + glyphCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
						tempOffset += (2 + glyphCount * 2);

						Seek_InputStream(in, tempOffset);
						
						validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

						posCount = (uint16)ReadInt16(in);

						
						validAssert(((in->pos + posCount * 4) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

					}
				}

			}

		}

		break;

	case 3:
		{
			
			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			glyphCount = (uint16)ReadInt16(in);
			
			validAssert(((in->pos + glyphCount * 2 ) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			tempOffset = selfOffset + 4;

			
			for(index = 0; index < glyphCount; index ++)
			{
				
				Seek_InputStream(in, tempOffset + index * 2);

				
				coverage = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + coverage);
				validateCoverage(in, ph);

			}

			
			tempOffset += glyphCount * 2;
			Seek_InputStream(in, tempOffset);

			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
			
			glyphCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + glyphCount * 2 ) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			
			tempOffset = tempOffset + 2;

			
			for(index = 0; index < glyphCount; index ++)
			{
				
				Seek_InputStream(in, tempOffset + index * 2);

				
				coverage = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + coverage);
				validateCoverage(in, ph);

			}

			
			tempOffset += glyphCount * 2;
			Seek_InputStream(in, tempOffset);

			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
			
			glyphCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + glyphCount * 2 ) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

			
			
			tempOffset = tempOffset + 2;

			
			for(index = 0; index < glyphCount; index ++)
			{
				
				Seek_InputStream(in, tempOffset + index * 2);

				
				coverage = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + coverage);
				validateCoverage(in, ph);

			}

			
			tempOffset += glyphCount*2;
			Seek_InputStream(in, tempOffset);

			
			validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);
			
			posCount = (uint16)ReadInt16(in);

			
			validAssert(((in->pos + posCount * 4 ) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

		}

		break;

	}

	return TRUE;

}



LLM_DEFINE_VAL_GPOS_LOOKUP(9)
{
	
	uint16 posFormat;
	
	
	uint16 extnLookupType;

	UNUSED(ph);
	
	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 8) < in->maxPos), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	posFormat = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS: 9 - Format = %d ", posFormat);
#endif 

	
	validAssert((posFormat == 1), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	extnLookupType = (uint16)ReadInt16(in);

	
	validAssert(((extnLookupType != 9) && (extnLookupType <= 10)), LLM_ERR_INTERNAL_VAL_GPOS, ph->llmEnv);

	
	

	return TRUE;

}

#endif 
#endif 
#endif 



