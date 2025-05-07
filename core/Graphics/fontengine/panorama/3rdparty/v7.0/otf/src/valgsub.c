/*
 * valgsub.c
 * $Header: /home/archive/Panorama/layout/otf/src/valgsub.c,v 1.34 2012/01/17 09:02:34 manish Exp $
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
#include LLM_VALGSUBPOS_HEADER
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTFLANGSYS_HEADER
#include LLM_OTFCOMMON_HEADER

#ifdef ENABLE_LLE
#ifdef ENABLE_OTF_VALIDATION

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
static int validateScriptTable(InputStream * in, PlaceHolder * ph, LLMScriptName script);
#endif 

#ifdef ENABLE_OTF_GSUB




#define MaxGSUBLookupTypes 8


static int isGSUBLookupListValid ( otfClass *t, InputStream * in, PlaceHolder * ph);
static int validateGSUBLookup(InputStream * in, PlaceHolder * ph, uint16 nestingLevel);


LLM_DEFINE_VAL_GSUB_LOOKUP(1);
LLM_DEFINE_VAL_GSUB_LOOKUP(2);
LLM_DEFINE_VAL_GSUB_LOOKUP(3);
LLM_DEFINE_VAL_GSUB_LOOKUP(4);
LLM_DEFINE_VAL_GSUB_LOOKUP(5);
LLM_DEFINE_VAL_GSUB_LOOKUP(6);
LLM_DEFINE_VAL_GSUB_LOOKUP(7);
LLM_DEFINE_VAL_GSUB_LOOKUP(8);


static const
validateLookupTypeMethod validateGSUBLookupTypeMethodArray[MaxGSUBLookupTypes] =
{
	LLM_REFER_VAL_GSUB_LOOKUP(1),
	LLM_REFER_VAL_GSUB_LOOKUP(2),
	LLM_REFER_VAL_GSUB_LOOKUP(3),
	LLM_REFER_VAL_GSUB_LOOKUP(4),
	LLM_REFER_VAL_GSUB_LOOKUP(5),
	LLM_REFER_VAL_GSUB_LOOKUP(6),
	LLM_REFER_VAL_GSUB_LOOKUP(7),
	LLM_REFER_VAL_GSUB_LOOKUP(8)
};


int
validateGSUB(otfClass *t, PlaceHolder * ph)
{
	
	InputStream *tempStream;

#ifdef LLM_DEBUG_PRINT
	printf("** Validating GSUB\n");
#endif 

	
	UNUSED( ph );

	
	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->scriptListOffset,
		t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->scriptListOffset, 0, NULL );
	validAssert(( isScriptListValid(t->LLM_GET_GSUB, tempStream, ph)) , LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->featureListOffset,
		t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->featureListOffset, 0, NULL );
	validAssert(( isFeatureListValid(t->LLM_GET_GSUB, tempStream, ph) ), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->lookupListOffset,
		t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->lookupListOffset, 0, NULL );
	validAssert((isGSUBLookupListValid(t, tempStream, ph)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
	Delete_InputStream (tempStream, NULL);

#ifdef LLM_DEBUG_PRINT
	printf("scriptListOffset %d featureListOffset %d lookupListOffset %d\n",
		t->gsub->scriptListOffset, t->gsub->featureListOffset, t->gsub->lookupListOffset);
	printf("** Ends Validating GSUB\n");
#endif 

	return 1;

}



static int
isGSUBLookupListValid ( otfClass *t, InputStream * in, PlaceHolder * ph)
{
	
	if(t->LLM_GET_GSUB->lookupListOffset == 0)
	{
		return TRUE;
	}
	else
	{
		uint16 lookupCount;
		register uint16 index;
		uint32 selfOffset = Tell_InputStream(in);
		register uint16 tempOffset;
		
		uint16 nestingLevel = 0;

		
		
		validAssert(((in->pos + 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		lookupCount = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("GSUB Lookup Count = %d\n", lookupCount);
#endif 

		
		
		validAssert(((in->pos + lookupCount * 2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		for(index = 0; index < lookupCount; index ++)
		{

			
			Seek_InputStream(in,selfOffset + 2 + (index + index));

			
			tempOffset = (uint16)ReadInt16(in);

			
			Seek_InputStream(in,selfOffset + tempOffset);

			
			validateGSUBLookup(in, ph, nestingLevel);

		}

	}

	return TRUE;

}


static int
validateGSUBLookup(InputStream * in, PlaceHolder * ph, uint16 nestingLevel)
{

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 subTableCount;
		uint16 index;
		uint16 tempOffset;
		uint16 lookupType;
		uint16 lookupFlag;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		lookupType = ReadInt16(in);

		
		validAssert(((lookupType > 0) && (lookupType < 9)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
		lookupFlag = ReadInt16(in);
		UNUSED(lookupFlag);

		
		subTableCount = ReadInt16(in);

		
		validAssert(((in->pos + subTableCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		for(index = 0; index < subTableCount; index ++)
		{

			
			Seek_InputStream(in, selfOffset + 6 + index * 2);

			
			tempOffset = ReadInt16(in);

			
			
			validAssert(((in->posZero + selfOffset + tempOffset) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateGSUBLookupTypeMethodArray[lookupType - 1](in, ph, nestingLevel);

		}

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(1)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("1 - Format = %d ", substFormat);
#endif 

	
	validAssert(((substFormat >= 1) && (substFormat <=2)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	switch(substFormat)
	{
		
	case 1:
		{
			uint16 coverage;
			uint16 deltaGlyphID;

			
			validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);
			deltaGlyphID = ReadInt16(in);
			UNUSED(deltaGlyphID);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);
		}

		break;

		
	case 2:
		{
			uint16 coverage;
			uint16 glyphCount;

			
			validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);
			glyphCount = ReadInt16(in);
			validAssert(((in->pos + glyphCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);


		}

		break;

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(2)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("2 - Format = %d ", substFormat);
#endif 

	
	validAssert((substFormat == 1), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 coverage;
		uint16 sequenceCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		coverage = ReadInt16(in);
		sequenceCount = ReadInt16(in);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, selfOffset + coverage);
		validateCoverage(in, ph);

		
		Seek_InputStream(in, origOffset);

		for(index = 0; index < sequenceCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateSequence(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(3)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("3 - Format = %d ", substFormat);
#endif 

	
	validAssert((substFormat == 1), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 coverage;
		uint16 alternateSetCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		coverage = ReadInt16(in);
		alternateSetCount = ReadInt16(in);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, selfOffset + coverage);
		validateCoverage(in, ph);

		
		Seek_InputStream(in, origOffset);

		
		for(index = 0; index < alternateSetCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			
			validateSequence(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(4)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("4 - Format = %d ", substFormat);
#endif 

	
	validAssert((substFormat == 1), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 coverage;
		uint16 ligSetCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		coverage = ReadInt16(in);
		ligSetCount = ReadInt16(in);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, selfOffset + coverage);
		validateCoverage(in, ph);

		
		Seek_InputStream(in, origOffset);

		
		for(index = 0; index < ligSetCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, tempOffset);

			
			
			

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(5)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("5 - Format = %d ", substFormat);
#endif 

	
	validAssert(((substFormat >= 1) && (substFormat <= 3)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	switch(substFormat)
	{
	case 1:
		{
			uint16 coverage;
			uint16 subRuleSetCount;
			uint16 index;
			uint16 tempOffset;
			uint32 origOffset;


			
			validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);
			subRuleSetCount = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, origOffset);

			
			
			for(index = 0; index < subRuleSetCount; index ++)
			{
				
				tempOffset = ReadInt16(in);

				
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				validateSubRuleSet(in INCLUDE_ARG_GRACEFULLY(ph));

				
				Seek_InputStream(in, origOffset);

			}

		}

		break;

	case 2:
		{
			uint16 coverage;
			uint16 classDef;
			uint16 subClassSetCount;
			uint16 index;
			uint16 tempOffset;
			uint32 origOffset;


			
			validAssert((in->pos + 6 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);
			classDef = ReadInt16(in);
			UNUSED(classDef);
			subClassSetCount = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, origOffset);

			
			

			
			
			
			


			for(index = 0; index < subClassSetCount; index ++)
			{
				
				tempOffset = ReadInt16(in);

				
				if(tempOffset)
				{
					
					origOffset = Tell_InputStream(in);

					
					Seek_InputStream(in, selfOffset + tempOffset);

					
					validateSubClassRuleSet(in INCLUDE_ARG_GRACEFULLY(ph));

					
					Seek_InputStream(in, origOffset);
				}

			}

		}

		break;

	case 3:
		{
			uint16 glyphCount;
			uint16 substCount;
			register uint16 index;
			register uint16 tempOffset;

			
			validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			glyphCount = ReadInt16(in);
			substCount = ReadInt16(in);

			
			validAssert(((in->pos + 2*glyphCount + 4*substCount) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			for(index = 0; index < substCount; index ++)
			{
				Seek_InputStream(in, selfOffset + 6 + index*2);

				
				tempOffset = ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				validateCoverage(in, ph);

			}

		}

		break;

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(6)
{
	
	uint16 substFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("6 - Format = %d ", substFormat);
#endif 

	
	validAssert(((substFormat >= 1) && (substFormat <= 3)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	switch(substFormat)
	{
	case 1:
		{
			uint16 coverage;
			uint16 chainSubRuleSetCount;
			uint16 index;
			uint16 tempOffset;
			uint32 origOffset;


			
			validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);
			chainSubRuleSetCount = ReadInt16(in);

			validAssert((in->pos + chainSubRuleSetCount*2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, origOffset);

			
			
			for(index = 0; index < chainSubRuleSetCount; index ++)
			{
				
				tempOffset = ReadInt16(in);

				
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				validateChainSubRuleSet(in INCLUDE_ARG_GRACEFULLY(ph));

				
				Seek_InputStream(in, origOffset);

			}

		}

		break;

	case 2:
		{
			uint16 coverage;
			uint16 chainSubClassRuleSetCount;
			uint16 backtrackCalssDef;
			uint16 inputClassDef;
			uint16 lookAheadClassDef;
			uint16 index;
			uint16 tempOffset;
			uint32 origOffset;


			
			validAssert((in->pos + 10 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			coverage = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			validateCoverage(in, ph);

			
			Seek_InputStream(in, origOffset);

			backtrackCalssDef = ReadInt16(in);
			inputClassDef = ReadInt16(in);
			lookAheadClassDef = ReadInt16(in);
			chainSubClassRuleSetCount = ReadInt16(in);

			
			UNUSED(backtrackCalssDef);
			UNUSED(inputClassDef);
			UNUSED(lookAheadClassDef);

			validAssert((in->pos + chainSubClassRuleSetCount*2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			
			for(index = 0; index < chainSubClassRuleSetCount; index ++)
			{
				
				tempOffset = ReadInt16(in);

				
				if(tempOffset != 0)
				{
					
					origOffset = Tell_InputStream(in);

					
					Seek_InputStream(in, selfOffset + tempOffset);

					
					validateChainSubClassRuleSet(in INCLUDE_ARG_GRACEFULLY(ph));

					
					Seek_InputStream(in, origOffset);
				}

			}

		}

	case 3:
		{
			uint16 backtrackGlyphCount;
			uint16 inputGlyphCount;
			uint16 lookaheadGlyphCount;
			uint32 tempOffset;
			uint16 index;
			uint16 coverage;

			
			backtrackGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset = selfOffset + 4;

			if(backtrackGlyphCount > 0)
			{
				for(index = 0; index < backtrackGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + index * 2);
					coverage = (uint16)ReadInt16(in);
				}

				
				tempOffset += backtrackGlyphCount * 2;

			}

			
			Seek_InputStream(in, tempOffset);

			
			inputGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset += 2;

			if(inputGlyphCount > 0)
			{
				for(index = 0; index < inputGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + index * 2);
					
					coverage = (uint16)ReadInt16(in);
					Seek_InputStream(in, selfOffset + coverage);
				}

				
				tempOffset += inputGlyphCount * 2;
			}

			
			Seek_InputStream(in, tempOffset);

			
			lookaheadGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset += 2;

			if(lookaheadGlyphCount > 0)
			{
				for(index = 0; index < lookaheadGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + index * 2);
					
					coverage = (uint16)ReadInt16(in);
				}

				
				tempOffset += lookaheadGlyphCount * 2;

			}
		};

	}

	return TRUE;

}


LLM_DEFINE_VAL_GSUB_LOOKUP(7)
{

	
	IncCheckNesting(nestingLevel);

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{

		
		uint16 substFormat;
		uint16 extensionLookupType;
		uint32 extensionOffset;
		
		uint32 selfOffset = Tell_InputStream(in);

		substFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("7 - Format = %d ", substFormat);
#endif 

		
		validAssert((substFormat == 1), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		extensionLookupType = ReadInt16(in);

		
		validAssert(((extensionLookupType >= 1) && (extensionLookupType < 7)), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		extensionOffset = ReadInt32(in);

		
		Seek_InputStream(in, selfOffset + extensionOffset);

		
		validateGSUBLookupTypeMethodArray[extensionLookupType -1](in, ph, nestingLevel);

	}

	return TRUE;

}

LLM_DEFINE_VAL_GSUB_LOOKUP(8)
{
	
	
	UNUSED(ph);
	UNUSED(in);
	
	
	IncCheckNesting(nestingLevel);
	
	return TRUE;	
}

int
validateSequence(InputStream *in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	
	uint16 glyphCount;

	validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		glyphCount = ReadInt16(in);

	
	
	
		validAssert(((in->pos + glyphCount*2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	return TRUE;

}


#if 0
static int
validateLigSet (InputStream * in)
{
	
	validAssert(ph->llmEnv, ((in->pos + 2) < in->maxPos);

	{
		uint16 ligatureCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		ligatureCount = ReadInt16(in);

		validAssert(ph->llmEnv, ((in->pos + ligatureCount * 2) < in->maxPos);

		
		for(index = 0; index < ligatureCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateLig(in);

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}
#endif 


int validateLig (InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	
	validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
	{
		
		uint16 ligGlyph;
		uint16 compCount;

		ligGlyph = ReadInt16(in);
		UNUSED(ligGlyph);
		compCount = ReadInt16(in);

		
		validAssert(((in->pos + (compCount - 1)*2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}

int validateSubRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 subRuleCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		subRuleCount = ReadInt16(in);

		validAssert(((in->pos + subRuleCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		for(index = 0; index < subRuleCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateSubRule(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}



int validateSubRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 glyphCount;
		uint16 substCount;

		glyphCount = ReadInt16(in);
		substCount = ReadInt16(in);

		
		validAssert(( glyphCount > 0), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		validAssert(((in->pos + (glyphCount - 1) * 2 + substCount * 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}



int validateSubClassRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 subClassRuleCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		subClassRuleCount = ReadInt16(in);

		validAssert(((in->pos + subClassRuleCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		for(index = 0; index < subClassRuleCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateSubClassRule(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}




int validateSubClassRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 glyphCount;
		uint16 substCount;

		glyphCount = ReadInt16(in);
		substCount = ReadInt16(in);

		
		validAssert(( glyphCount > 0), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		validAssert(((in->pos + (glyphCount - 1) * 2 + substCount * 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		

	}

	return TRUE;

}



int validateChainSubRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 chainSubRuleCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		chainSubRuleCount = ReadInt16(in);

		validAssert(((in->pos + chainSubRuleCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		for(index = 0; index < chainSubRuleCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateChainSubRule(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


int validateChainSubRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 backTrackGlyphCount;
		uint16 inputGlyphCount;
		uint16 lookAheadGlyphCount;
		uint16 substCount;

		backTrackGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * backTrackGlyphCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		Seek_InputStream(in, Tell_InputStream(in) + 2 * backTrackGlyphCount);

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		inputGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * (inputGlyphCount - 1) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		Seek_InputStream(in, Tell_InputStream(in) + 2 * (inputGlyphCount - 1));

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		lookAheadGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * lookAheadGlyphCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		Seek_InputStream(in, Tell_InputStream(in) + 2 * lookAheadGlyphCount);

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		substCount = ReadInt16(in);
		validAssert((in->pos + 2 * substCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}



int validateChainSubClassRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	
	validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 chainSubClassRuleCount;
		uint16 index;
		uint16 tempOffset;
		uint32 origOffset;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		chainSubClassRuleCount = ReadInt16(in);

		validAssert(((in->pos + chainSubClassRuleCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		for(index = 0; index < chainSubClassRuleCount; index ++)
		{
			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateChainSubClassRule(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


int validateChainSubClassRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 backTrackGlyphCount;
		uint16 inputGlyphCount;
		uint16 lookAheadGlyphCount;
		uint16 substCount;
		uint32 origOffset;

		backTrackGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * backTrackGlyphCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, origOffset + 2 * backTrackGlyphCount);

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		inputGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * (inputGlyphCount - 1) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, origOffset + 2 * (inputGlyphCount - 1));

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		lookAheadGlyphCount = ReadInt16(in);
		validAssert((in->pos + 2 * lookAheadGlyphCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		origOffset = Tell_InputStream(in);

		
		Seek_InputStream(in, origOffset + 2 * lookAheadGlyphCount);

		
		validAssert((in->pos + 2 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		substCount = ReadInt16(in);
		validAssert((in->pos + 2 * substCount < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}


#endif 


#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)


static int
validateLangSysTable(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));

static int
validateFeatureTable(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));


int
validateLoadedGSUBPOS(ScriptList *scriptList, FeatureList *featureList, LookupList *lookupList INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	
	uint16 index1;
	uint16 index2;
	uint16 index3;

	
	
	
	if((scriptList == NULL) || (featureList == NULL) || (lookupList == NULL))
	{
		return TRUE;
	}

	
	validAssert((scriptList->scriptCount != 0), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
	
	for(index1 = 0; index1 < scriptList->scriptCount; index1 ++)
	{
#ifdef LLM_DEBUG_PRINT
		printf("Script:%d ", index1);
#endif 

		for (index2 = 0; index2 < scriptList->scriptTable[index1].langSysCount; index2++)
		{
#ifdef LLM_DEBUG_PRINT
			printf("Lang:%d ", index2);
#endif 

			for(index3 = 0; index3 < scriptList->scriptTable[index1].langSysRecord[index2].featureCount; index3++)
			{
#ifdef LLM_DEBUG_PRINT
				printf("[Feature:%d Val:%d]", index3, scriptList->scriptTable[index1].langSysRecord[index2].featureIndex[index3]);
#endif 

				
				
				
			}

		}

#ifdef LLM_DEBUG_PRINT
		printf("\n");
#endif 

	}

	
	for(index1 = 0; index1 < featureList->featureCount; index1 ++)
	{
#ifdef LLM_DEBUG_PRINT
		printf("Feature:%d ",index1);
#endif 

		for( index2 = 0; index2 < featureList->featureRecord[index1].lookupCount; index2 ++)
		{
#ifdef LLM_DEBUG_PRINT
			printf("Lookup[index:%d value:%d] ", index2, featureList->featureRecord[index1].lookupIndex[index2]);
#endif 

			validAssert((featureList->featureRecord[index1].lookupIndex[index2] < lookupList->lookupCount), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
		}

#ifdef LLM_DEBUG_PRINT
		printf("\n");
#endif 

	}

	return 1;

}



int
isScriptListValid ( gsubposClass *t , InputStream * in, PlaceHolder * ph)
{
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
	
	
	if(t->scriptListOffset != LLM_NULL_OFFSET)
	{
		uint16 numScripts;
		int index;
		uint32 tempOffset;
		uint32 origOffset;
		const OTFScriptTag *script;
		uint32 scriptTag;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		numScripts = ReadInt16(in);

		
		
		validAssert(((in->pos + numScripts * 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		
		origOffset = Tell_InputStream(in);
		UNUSED(origOffset);

		for(index = 0; index < numScripts; index ++)
		{
			
			scriptTag = ReadInt32(in);
			script = getScriptFromTag(scriptTag);

#if defined(ENABLE_OTFTAGS_STRINGS) && defined(LLM_DEBUG_PRINT)
			
			if(script == NULL)
			{
				
				
				printf("Script not VALID\n");
			}
			else
			{
				printf("Script: %s\n", script->name);
			}
#endif 

			
			if(script != NULL)
			{
				
				tempOffset = ReadInt16(in);

				
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				validateScriptTable(in, ph, script->id);
			}

			
			Seek_InputStream(in, origOffset);

		}

	}
#endif 

	return TRUE;

}



int
isFeatureListValid ( gsubposClass *t, InputStream * in, PlaceHolder * ph)
{
	UNUSED(ph);
	
	
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)
	
	if(t->featureListOffset != LLM_NULL_OFFSET)
	{
		uint16 featureCount;
		int index;
		uint32 tempOffset;
		uint32 origOffset;


		
		validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		featureCount = ReadInt16(in);

		
		
		validAssert(((in->pos + featureCount * 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		for(index = 0; index < featureCount; index ++)
		{
			
			ReadInt32(in);

			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, tempOffset);

			
			validateFeatureTable(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

#endif 

	return TRUE;

}


int validateCoverage (InputStream * in, PlaceHolder * ph)
{
	
	validAssert((in->pos + 4 < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
#ifdef ENABLE_OTF_COVERAGE_DATA_GENERATION
		FILE *fpID;
		char str[255];
#endif 
		uint16 coverageFormat;

		coverageFormat = ReadInt16(in);

		
		
		LLM_Assert(((coverageFormat == 1) || (coverageFormat == 2)), 1, ph->llmEnv);

#ifdef LLM_DEBUG_PRINT
		printf("covFormat: %d\n", coverageFormat);
#endif 

		switch(coverageFormat)
		{

		case 1:
			{
				uint16 glyphCount;

				glyphCount = ReadInt16(in);

				validAssert(((in->pos + glyphCount*2) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);
				
#ifdef ENABLE_OTF_COVERAGE_DATA_GENERATION
				{
					int index = 0;
					uint16 glyphID;
					
					while(index < glyphCount)
					{
						glyphID = ReadInt16(in);
						printf("\t{\t%d,\t%d\t}\t/*Single*/\t,\n", glyphID, glyphID);
						
						sprintf(str,"%d %d\n", glyphID, glyphID);
						fpID = NULL;
						fpID = fopen(COVERAGE_DATA_FNAME, "a");
						fwrite(str,sizeof(uint8),strlen(str),fpID);
						fclose(fpID);
						index ++;
					}
				}
#endif 

			}

			break;

		case 2:
			{
				uint16 start;
				uint16 end;
				uint16 rangeCount;
				uint16 startCoverageIndex;
				uint16 index;

				rangeCount = ReadInt16(in);

				
				validAssert(((in->pos + rangeCount*6) <= in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

				
				for(index = 0; index < rangeCount; index ++)
				{
					start = (uint16)ReadInt16(in);
					end = (uint16)ReadInt16(in);
					startCoverageIndex = (uint16)ReadInt16(in);
					UNUSED(startCoverageIndex);

					
					validAssert((start <= end), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

#ifdef ENABLE_OTF_COVERAGE_DATA_GENERATION
					printf("\t{\t%d,\t%d\t}\t/*Range*/\t,\n", start, end);
					sprintf(str,"%d %d\n", start, end);
					fpID = NULL;
					fpID = fopen(COVERAGE_DATA_FNAME, "a");
					fwrite(str,sizeof(uint8),strlen(str),fpID);
					fclose(fpID);
#endif 
					
					

				}

			}

		}
	}

	return TRUE;

}

static int
validateScriptTable(InputStream * in, PlaceHolder * ph, LLMScriptName script)
{
	UNUSED(ph);
	
	
	
	validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 index;
		uint16 defaultLangSys;
		uint16 languageSysCount;
		uint16 tempOffset;
		uint32 origOffset;
		uint32 selfOffset = Tell_InputStream(in);

		
		defaultLangSys = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("defaultLangSys %u\n", defaultLangSys);
#endif 

		if(defaultLangSys != 0)
		{
			
			validAssert(((in->posZero + defaultLangSys) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

			
			origOffset = Tell_InputStream(in);
			
			
			Seek_InputStream(in, selfOffset + defaultLangSys);
			
			
			validateLangSysTable(in INCLUDE_ARG_GRACEFULLY(ph));
			
			
			Seek_InputStream(in, origOffset);
		}

		
		languageSysCount = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("LangSysCount %u\n", languageSysCount);
#endif 

		
		
		validAssert(((in->pos + 6 * languageSysCount) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

		for(index = 0; index < languageSysCount; index ++)
		{

			
			if(getLangFromTag(ReadInt32(in), script) != NULL)
			{
				
				return 0;
			}


			
			tempOffset = ReadInt16(in);

			
			origOffset = Tell_InputStream(in);

			
			Seek_InputStream(in, selfOffset + tempOffset);

			
			validateLangSysTable(in INCLUDE_ARG_GRACEFULLY(ph));

			
			Seek_InputStream(in, origOffset);

		}

	}

	return TRUE;

}


static int
validateFeatureTable(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{
	
	
	validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 featureParams;
		uint16 lookupCount;

		
		featureParams = (uint16)ReadInt16(in);
		UNUSED(featureParams);
		lookupCount = (uint16)ReadInt16(in);

		
		validAssert(((in->pos + lookupCount * 2) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}


static int
validateLangSysTable(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph))
{

	
	
	validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	{
		uint16 lookupOrder;
		uint16 reqFeatureIndex;
		uint16 featureCount;

		
		lookupOrder = (uint16)ReadInt16(in);
		UNUSED(lookupOrder);
		reqFeatureIndex = (uint16)ReadInt16(in);
		UNUSED(reqFeatureIndex);
		featureCount = (uint16)ReadInt16(in);

		
		validAssert(((in->pos + 2 * featureCount) < in->maxPos), LLM_ERR_INTERNAL_VAL_GSUB, ph->llmEnv);

	}

	return TRUE;

}

#endif 
#endif 
#endif 



