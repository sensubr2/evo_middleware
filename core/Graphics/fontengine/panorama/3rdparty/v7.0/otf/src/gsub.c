/*
 * gsub.c
 * $Header: /home/archive/Panorama/layout/otf/src/gsub.c,v 1.57 2012/02/29 08:34:00 manish Exp $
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
#include FF_DTYPES_HEADER
#include FF_SYSHEAD_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include LLM_GSUBPOS_HEADER
#include LLM_VALGSUBPOS_HEADER
#include LLM_OTFFEATURE_HEADER
#include FF_TT_PRVT_HEADER
#include LLM_PLACER_HEADER
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTFLANGSYS_HEADER
#include LLM_GDEF_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_LLMLIST_HEADER
#include LLM_LLMANAGERPRVT_HEADER

#ifdef ENABLE_LLE

#ifdef ENABLE_OTF_GSUB

LLM_DECL_LLOKUP_METHOD_TYPE


LLM_DEFINE_GSUB_LOOKUP(1);
LLM_DEFINE_GSUB_LOOKUP(2);
LLM_DEFINE_GSUB_LOOKUP(3);
LLM_DEFINE_GSUB_LOOKUP(4);
LLM_DEFINE_GSUB_LOOKUP(5);
LLM_DEFINE_GSUB_LOOKUP(6);
LLM_DEFINE_GSUB_LOOKUP(7);
LLM_DEFINE_GSUB_LOOKUP(8);

static const LLM_GSUB_LOOKUP_METHOD LLM_OTF_LOOKUPARRAY(GSUB)[] =
{
	LLM_REFER_GSUB_LOOKUP(1),
	LLM_REFER_GSUB_LOOKUP(2),
	LLM_REFER_GSUB_LOOKUP(3),
	LLM_REFER_GSUB_LOOKUP(4),
	LLM_REFER_GSUB_LOOKUP(5),
	LLM_REFER_GSUB_LOOKUP(6),
	LLM_REFER_GSUB_LOOKUP(7),
	LLM_REFER_GSUB_LOOKUP(8)
};



int
loadGSUB(otfClass *t INCLUDE_ARG_GRACEFULLY(void * ph))
{
	
	InputStream *tempStream;

#ifdef ENABLE_OTF_COVERAGE_DATA_GENERATION
	FILE *fpID = fopen(COVERAGE_DATA_FNAME, "a");
	fprintf(fpID,"%s","GSUB\n");
	fclose(fpID);
#endif 

#if defined(LLM_DEBUG_PRINT) || defined(ENABLE_OTF_COVERAGE_DATA_GENERATION)
	printf("** Loading GSUB\n");
#endif 

	
	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->featureListOffset,
								   t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->featureListOffset, 0, NULL );
	if(!loadFeatureRecord(t, tempStream, 1))
	{
		Delete_InputStream (tempStream, NULL);
		deleteGSUB(t);
		t->LLM_GET_GSUB = NULL;
		return 0;
	}
	Delete_InputStream (tempStream, NULL);

	
	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->scriptListOffset,
		t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->scriptListOffset, 0, NULL );
	if(!loadScriptRecord(t, tempStream, 1 INCLUDE_ARG_GRACEFULLY(ph)))
	{
		Delete_InputStream (tempStream, NULL);
		deleteGSUB(t);
		t->LLM_GET_GSUB = NULL;
		return 0;
	}
	Delete_InputStream (tempStream, NULL);

	
	
	
 	t->LLM_GET_GSUB->lookupIn = New_InputStream2( t->mem, t->LLM_GET_GSUB_IN, t->LLM_GET_GSUB->selfOffset + t->LLM_GET_GSUB->lookupListOffset,
		t->in->maxPos - t->LLM_GET_GSUB->selfOffset - t->LLM_GET_GSUB->lookupListOffset, 0, NULL );
	if(!loadLookupRecord(t, t->LLM_GET_GSUB->lookupIn, 1))
	{
		deleteGSUB(t);
		t->LLM_GET_GSUB = NULL;
		return 0;
	}

#ifdef ENABLE_OTF_VALIDATION
	
	if(!validateLoadedGSUBPOS(t->LLM_GET_GSUB->scriptList, t->LLM_GET_GSUB->featureList, t->LLM_GET_GSUB->lookupList INCLUDE_ARG_GRACEFULLY((PlaceHolder*)ph)) )
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0005: GPOS not valid. Deleting the struct. GPOS won't be applicable\n");
#endif 
		deleteGSUB(t);
		t->LLM_GET_GSUB = NULL;

		return 0;
	}
#endif 

	
	markGSUBLookupsFromActiveLang(t);

	return TRUE;

}





int
applyGSUBLookup(otfClass * font , PlaceHolder * ph)
{
	int isApplied = 0;

	
	
	LookupList *lookup = font->LLM_GET_GSUB->lookupList;
	if(lookup != NULL)
	{
		register uint16 index;
		register uint16 index1;
		register LookupTable * lookupTable;
		uint32 offset;
		InputStream *in = font->LLM_GET_GSUB->lookupIn;
		uint16 nestingLevel = 0;

#ifdef LLM_DEBUG_PRINT
		printf("*** Applying the GSUB ***\n");
#endif 

		
		for(index = 0; index < lookup->lookupCount; index ++)
		{
			lookupTable = &lookup->lookupTable[index];

#ifdef LLM_DEBUG_PRINT
			printf("\nLookup => Index %d Type %d IsPresent %d Flags %d Offset:%u:%s\n",
				index, lookup->lookupTable[index].lookupType,
				lookup->lookupTable[index].isPresent,
				lookup->lookupTable[index].lookupFlag,
				lookup->lookupTable[index].offset,
				lookup->lookupTable[index].isPresent == 1 ?  "Marked": "NOT Marked");
#endif 

			if(lookupTable->isPresent == 1)
			{
				
				
				offset = lookupTable->offset;

				
				rewindPlaceHolder(ph);

				do
				{
					for(index1 = 0; index1 < lookupTable->subTableCount; index1 ++)
					{
						ph->isAltered = 0;

#ifdef LLM_DEBUG_PRINT
						printf("CurIndex %d GID %u -> ", ph->curIndex, getCurGlyph(ph));
#endif 

						Seek_InputStream(in, offset + lookupTable->subTable[index1]);
						ph->lookupFlag = lookupTable->lookupFlag;
						LLM_OTF_CALL_GSUB_LOOKUP(lookupTable->lookupType, font, in, ph, nestingLevel);

						if(ph->isAltered != 0)
						{
							isApplied = 1;
							break;
						}

					}

					
					if(ph->isAltered == 0 || ((lookupTable->lookupType == 5) || (lookupTable->lookupType == 6)))
					{
						skipCurGlyph(ph);
					}

				}while(ph->cNode != (*ph->gEnd)->next);

			}
		}
	}

	return isApplied;

}

#ifdef ENABLE_SHAPING

#ifdef ENABLE_OTF_PREPROCESSING

static void tagNodeForGSUB(GidListNode * gNode, const LLMRange * rangeArray, uint16 rangeArrayLength)
{
	register uint16 start;
	register uint16 end;
	register uint16 min = 0;
	register uint16 mid;
	register uint16 max = rangeArrayLength;
	register uint16 tarGlyphID = gNode->data.gid;
	
	if(tarGlyphID >= rangeArray[0].start)
	{
		
		while(min < max)
		{
			
			mid = (uint16)((max + min) >> 1);
			
			
			start = rangeArray[mid].start;
			end = rangeArray[mid].end;
			
			if(tarGlyphID < start)
			{
				
				max = mid;
			}
			else if(tarGlyphID > end)
			{
				
				min = (uint16)(mid + 1);
			}
			else
			{
				return;
			}
		}
	}
	
	gNode->data.gsubTags = NULL;
} 

#endif 

void
applyGsubFeature ( const LangSysRecord * langSysRecord, const LLMFeatureTag * gsubTags, otfClass * font, PlaceHolder * ph)
{
	register LookupTable * lookupTable;
	LookupList *lookup = font->LLM_GET_GSUB->lookupList;
	register InputStream *in = font->LLM_GET_GSUB->lookupIn;
	int index;
	uint32 offset;
	const OTFFeatureTag * fTag;
	const FeatureRecord * fRecord;
	int tagIndex;
	register GidListNode * cNode;
	int subIndex;

	LLM_CLIENT_ASSERT((gsubTags != NULL), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);
	LLM_CLIENT_ASSERT((font != NULL), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);
	LLM_CLIENT_ASSERT((langSysRecord != NULL), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);

#ifdef ENABLE_OTF_PREPROCESSING
	if(ph->covRange != NULL)
	{
		register GidListNode * gEnd = (*(ph->gEnd))->next;
		cNode = *ph->gStart;
		do
		{
			tagNodeForGSUB(cNode, ph->covRange->gsubRange, ph->covRange->gsubRangeLength);
			cNode = cNode->next;
		}while(cNode != gEnd);
	}
#endif 
	
	
	for(tagIndex = 0; gsubTags[tagIndex].tag != MAX_FEATURE_NAME; tagIndex ++)
	{
		fTag = getFeatureFromID((LLMFeatureName)gsubTags[tagIndex].tag INCLUDE_ARG_GRACEFULLY(ph));
		fRecord = getFeatureRecord(font, langSysRecord, fTag->tag, 1 INCLUDE_ARG_GRACEFULLY(ph));

		if(fRecord != NULL)
		{
			for(index = 0; index < fRecord->lookupCount; index ++)
			{
				cNode = (*ph->gStart);

				lookupTable = &lookup->lookupTable[fRecord->lookupIndex[index]];
				offset = lookupTable->offset;

				do
				{
					if((cNode->data.gsubTags != NULL) && (cNode->data.gsubTags[tagIndex].flag != 0))
					{
						ph->isAltered = 0;
						rewindPlaceHolder(ph);
						
						ph->cNode = cNode;

						
						for(subIndex = 0; subIndex < lookupTable->subTableCount; subIndex ++)
						{
							Seek_InputStream(in, offset + lookupTable->subTable[subIndex]);
							ph->lookupFlag = lookupTable->lookupFlag;
							LLM_OTF_CALL_GSUB_LOOKUP(lookupTable->lookupType, font, in, ph, 0);

							if(ph->isAltered != 0)
							{
								break;
							}

						}

					}

					cNode = cNode->next;

				} while(cNode != (*ph->gEnd)->next);

			}
		}
	}
}

#endif 

static void
applyLookupListFromIndex ( otfClass * font, PlaceHolder * ph,
						  uint16 lookupIndex, uint16 nestingLevel )
{
	uint16 index;
	LookupList *lookup = font->LLM_GET_GSUB->lookupList;
	register LookupTable * lookupTable;
	InputStream *in = font->LLM_GET_GSUB->lookupIn;
	uint32 offset;

#ifdef LLM_DEBUG_PRINT
	printf("** Apply Lookup from index: %d \n", lookupIndex);
#endif 

	lookupTable = &lookup->lookupTable[lookupIndex];
	offset = lookupTable->offset;
	ph->lookupFlag = lookupTable->lookupFlag;

	for(index = 0; index < lookupTable->subTableCount; index ++)
	{
		Seek_InputStream(in, offset + lookupTable->subTable[index]);

		ph->isAltered = 0;

#ifdef LLM_DEBUG_PRINT
		printf("LookupType:%d BaseOffset %d AddOffset %d",lookupTable->lookupType, offset, lookupTable->subTable[index]);
#endif 

		LLM_OTF_CALL_GSUB_LOOKUP(lookupTable->lookupType, font, in, ph, nestingLevel);

		if(ph->isAltered == 1)
		{
			break;
		}

	}

#ifdef LLM_DEBUG_PRINT
	printf("\n");
#endif 

}



uint16
getCoverageCount (InputStream * in)
{
	
	uint16 coverageFormat = (uint16)ReadInt16(in);

	switch(coverageFormat)
	{
	case 1:
		
		return ReadInt16(in);

	case 2:
		{
			uint16 total = 0;
			uint16 start;
			uint16 end;
			uint16 index;
			uint16 rangeCount = (uint16)ReadInt16(in);

            
			for(index = 0; index < rangeCount; index ++)
			{
				start = (uint16)ReadInt16(in);
				end = (uint16)ReadInt16(in);

				
				ReadInt16(in);

				total = (uint16)( total + end - start + 1);

			}

			return total;

		}

	}

	
	return 0;

}





LLM_DEFINE_GSUB_LOOKUP(1)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage = (uint16)ReadInt16(in);

	uint16 curGlyphID = (uint16)getCurGlyph(ph);

	int coverageIndex;

	
	UNUSED(otf);

#ifdef LLM_DEBUG_PRINT
	printf("Lkp 1: Offset %u substFormat %d ", selfOffset, substFormat);
#endif 

	
	IncCheckNesting(nestingLevel);

	
	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = getCoverageIndex(in, curGlyphID);

    
	if(coverageIndex != -1)
	{
		
		Seek_InputStream(in, selfOffset + 4);

#ifdef LLM_DEBUG_PRINT
		printf("*Applied \n");
#endif 

		switch(substFormat)
		{

			
		case 1:
			{
				uint16 deltaGlyphID = (uint16)ReadInt16(in);

				
				curGlyphID = (uint16)((curGlyphID + deltaGlyphID) & 0xFFFFU);

				
				replaceCurGlyph(ph, curGlyphID);

			}

			return TRUE;

			
		case 2:
			{
				uint16 glyphCount = (uint16)ReadInt16(in);

				if(coverageIndex < glyphCount)
				{
					
					Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 1));

					
					replaceCurGlyph(ph, ReadInt16(in));

					return TRUE;
				}
			}

			break;

#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
		
		case 3:
			{

				ValueRecord valueRecord;

				
				getValueRecord(in, (uint16)ReadInt16(in), &valueRecord);

				
				applyValueRecord(ph, &valueRecord, in, 0);

				
				curGlyphID = (uint16)((curGlyphID + (((uint16)ReadInt16(in)) & 0xFFFFU)));

				
				replaceCurGlyph(ph, curGlyphID);

				return TRUE;

			}
#endif 
		}

	}

#ifdef LLM_DEBUG_PRINT
	printf("Not Applied\n");
#endif 

	return FALSE;

}



LLM_DEFINE_GSUB_LOOKUP(2)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage = (uint16)ReadInt16(in);
	uint16 sequenceCount = (uint16)ReadInt16(in);

	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 coverageIndex;
	uint16 sequence;
	uint16 glyphCount;
	LLMGid * charArray;
	uint16 index;

	
	UNUSED(otf);

	
	LLM_CLIENT_ASSERT((substFormat == 1), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 2: Offset %u substFormat %d ", selfOffset, substFormat);
#else	
	UNUSED(substFormat);
#endif

	
	IncCheckNesting(nestingLevel);

	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = (uint16)getCoverageIndex(in, curGlyphID);

	if(((int16)coverageIndex == -1) || (coverageIndex >= sequenceCount))
	{
#ifdef LLM_DEBUG_PRINT
		printf("Not Applied \n");
#endif 
		return FALSE;
	}

	
	Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 1));
	sequence = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + sequence);
	glyphCount = (uint16)ReadInt16(in);

	
	if(glyphCount > 0)
	{
		charArray = (LLMGid*)CLIENT_MALLOC(sizeof(LLMGid) * glyphCount);

		for(index = 0; index < glyphCount; index ++)
		{
			charArray[index] = (uint16)ReadInt16(in);
		}

		
		replaceOneByNumGlyph(ph, charArray, glyphCount);

		
		CLIENT_FREE(charArray);
	}
	else
	{
		removeCurGlyph(ph);
	}

	return TRUE;

}



LLM_DEFINE_GSUB_LOOKUP(3)
{
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 alternateSet;

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage = (uint16)ReadInt16(in);
	
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	int16 coverageIndex;
	uint16 glyphCount;
	uint16 alternateSetCount = (uint16)ReadInt16(in);;

	
	LLM_CLIENT_ASSERT((substFormat == 1), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);

#ifndef ENABLE_ALTGLYPH_CALLBACK
	UNUSED(otf);
#endif 

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 3: Offset %u substFormat %d altSetCount %d ", selfOffset, substFormat, alternateSetCount);
#else 
	UNUSED(substFormat);
#endif

	
	IncCheckNesting(nestingLevel);

	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = (int16)getCoverageIndex(in, curGlyphID);

	if((coverageIndex == -1) || (coverageIndex >= alternateSetCount))
	{
#ifdef LLM_DEBUG_PRINT
		printf("Not Applied\n");
#endif 
		return FALSE;
	}
	else
	{
#ifdef LLM_DEBUG_PRINT
		printf("Aesthetic Glyph !!!\n");
#endif 

		
		Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 1));

		
		alternateSet = (uint16)ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + alternateSet);

		
		glyphCount = (uint16)ReadInt16(in);

		if(glyphCount > 0)
		{

			
#ifdef ENABLE_ALTGLYPH_CALLBACK
			if(otf->altCallback != NULL)
			{
				register uint16 index;
				int count;

				
				otf->altCallback->length = (uint16)(glyphCount + 1);
				otf->altCallback->gidArray =
					(uint16*)tsi_AllocMem(otf->mem, sizeof(uint16) * otf->altCallback->length);

				
				otf->altCallback->gidArray[0] = curGlyphID;

				for(index = 1; index < otf->altCallback->length; index ++)
				{
					otf->altCallback->gidArray[index] = (uint16)ReadInt16(in);
				}

				
				count = otf->altCallback->method(otf->altCallback->gidArray,
					                             otf->altCallback->length,
					                             otf->altCallback->args);

				
				if((count >= 0) && (count < glyphCount))
				{

					replaceCurGlyph(ph, otf->altCallback->gidArray[count]);

				}
				else
				{
					replaceCurGlyph(ph, otf->altCallback->gidArray[1]);

				}

				
				tsi_DeAllocMem(otf->mem, otf->altCallback->gidArray);
				otf->altCallback->gidArray = NULL;
				otf->altCallback->length = 0;

			}
			else
#endif 
			{
			   
				replaceCurGlyph(ph, ReadInt16(in));

			}

		}

	}

    return TRUE;

}



LLM_DEFINE_GSUB_LOOKUP(4)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage = (uint16)ReadInt16(in);

	uint16 curGlyphID = (uint16)getCurGlyph(ph);

	int coverageIndex;

	
	uint16 ligSetCount = (uint16)ReadInt16(in);

	
	UNUSED(otf);

	
	LLM_CLIENT_ASSERT((substFormat == 1), LLM_ERR_INTERNAL_OTF_GSUB, ph->llmEnv);

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 4: Offset %u substFormat %d ligSetCnt %d ", selfOffset, substFormat, ligSetCount);
#else 
	UNUSED(substFormat);
#endif

	
	IncCheckNesting(nestingLevel);

	
	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = getCoverageIndex(in, curGlyphID);

	if((coverageIndex < 0) || (coverageIndex >= ligSetCount))
	{
#ifdef LLM_DEBUG_PRINT
		printf(" Not Applied\n");
#endif 
		return FALSE;
	}
	else
	{

		uint32 ligSetOffset;
		uint16 tempOffset;
		uint16 ligCount;
		uint16 index;
		uint16 ligGlyph;
		uint16 compCount;

		
		Seek_InputStream(in, selfOffset + 6 + 2 * coverageIndex);

		
		
		ligSetOffset = selfOffset + (uint16)ReadInt16(in);

		
		Seek_InputStream(in, ligSetOffset);

		
		ligCount = (uint16)ReadInt16(in);

		
		for(index = 0; index < ligCount; index ++)
		{
			GidListNode * g1;
			GidListNode * g2;
			
#ifdef LLM_USE_SEAT_BELTS
			if((ph->lookupSyllableMask) && (ph->lookupFlag & LLMLookUpFlagIgnoreMask))
			{
				GidListNode * gTmp;
				UniListNode * u1;
				UniListNode * u2;
				UniListNode * uTmp;
				
				
				getMappingInfoG(ph->cNode, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &u2, &g1, &g2);
				
				
				while(!GET_SYLLABLE_START(u1) && (u1 != ph->uStart))
				{
					u1 = u1->prev;
				}
				
				
				getMappingInfoU(u1, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &u1, &uTmp, &g1, &gTmp INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
				
				
				while(!GET_SYLLABLE_END(u2) && (u2 != ph->uEnd))
				{
					u2 = u2->next;
				}
				
				
				getMappingInfoU(u2, ph->uStart, ph->uEnd, *ph->gStart, *ph->gEnd, &uTmp, &u2, &gTmp, &g2 INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
			}
			else
#endif 
			{
				g1 = *ph->gStart;
				g2 = *ph->gEnd;
			}
			
			
			
			Seek_InputStream(in, ligSetOffset + 2 + (index << 1));

			
			tempOffset = (uint16)ReadInt16(in);
			Seek_InputStream(in, ligSetOffset + tempOffset);

			
			ligGlyph = (uint16)ReadInt16(in);

			
			compCount = (uint16)ReadInt16(in);

			
			if(matchPattern(ph, otf, (uint16)(compCount - 1), in, g1, g2) == 1)
			{
				if(ph->complexMatchIndex == 0)
				{
					
					replaceNumGlyphByOne(ph, ligGlyph, compCount );
				}
				else
				{
					LLMGid tempGlyphArray[LLM_MAX_GID_SET + LLM_MAX_GID_SET];
					
					
					tempGlyphArray[0] = ligGlyph;
					
					for(index = 1; index <= ph->complexMatchIndex; index ++)
					{
						tempGlyphArray[index] = ph->matchPatternGidSet[index - 1];
					}
					
					
					replaceNumGlyphByNum(ph, (uint16)(compCount + ph->complexMatchIndex), tempGlyphArray, (uint16)(ph->complexMatchIndex + 1));
					
				}
				
				return TRUE;

			}

		}

	}

	return TRUE;

}



LLM_DEFINE_GSUB_LOOKUP(5)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage = 0;
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	int coverageIndex;

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 5: Offset %u substFormat %d  ", selfOffset, substFormat );
#endif 

	
	IncCheckNesting(nestingLevel);

	switch(substFormat)
	{

	case 1:
		{

			
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			coverageIndex = getCoverageIndex(in, curGlyphID);

			if(coverageIndex != -1)
			{
				uint16 subRuleSetCount;

				
				Seek_InputStream(in, selfOffset + 4);

				subRuleSetCount = (uint16)ReadInt16(in);

				if(coverageIndex < subRuleSetCount)
				{

					
					uint32 subRuleSetOffset;
					uint16 subRuleCount;
					uint32 subRuleOffset;
					uint16 index;
					uint16 glyphCount;
					uint16 substCount;
					uint32 subLookupOffset;

					
					Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 1));

					
					subRuleSetOffset = selfOffset + (uint16)ReadInt16(in);

					
					Seek_InputStream(in, subRuleSetOffset);

					
					subRuleCount = (uint16)ReadInt16(in);

					
					for(index = 0; index < subRuleCount; index ++)
					{

						
						Seek_InputStream(in, subRuleSetOffset + 2 + (index << 1));

						subRuleOffset = (uint16)ReadInt16(in);

						
						Seek_InputStream(in, subRuleSetOffset + subRuleOffset);

						
						glyphCount = (uint16)ReadInt16(in);

						
						substCount = (uint16)ReadInt16(in);

						
						subLookupOffset = (subRuleSetOffset + subRuleOffset) + 4 + ((glyphCount - 1) << 1);

						
						if(matchPattern(ph, otf, (uint16)(glyphCount - 1), in, *ph->gStart, *ph->gEnd) == 1)
						{
							
							uint16 sequenceIndex;
							uint16 lookupListIndex;
							uint16 oldPosition;

							
							for(index = 0; index < substCount; index ++)
							{

								
								Seek_InputStream(in, subLookupOffset + (index << 2));

								sequenceIndex = (uint16)ReadInt16(in);
								lookupListIndex = (uint16)ReadInt16(in);

								
								oldPosition = getCurPosition(ph);

								
								moveFromCurPosition(ph, sequenceIndex);
#ifdef LLM_DEBUG_PRINT
								printf("** Recursive call to lookup index %d\n", lookupListIndex);
#endif 
								
								applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

								
								moveToIndex(ph, oldPosition);

							}

							
							moveFromCurPosition(ph, glyphCount);

							
							return TRUE;

						}

					}

				}

			}

		};

		break;


	case 2:
		{
			
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			coverageIndex = getCoverageIndex(in, curGlyphID);

			
			if(coverageIndex != -1)
			{
				
				uint16 classDef;
				
				

				uint16 sequenceIndex;
				uint16 lookupListIndex;
				register uint16 index;
				register uint16 index1;
				uint16 subClassSetCnt;
				uint16 classIndex;
				uint32 subClassSetOffset;
				uint32 subClassRuleOffset;

				
				uint16 subClassRuleCount;
				uint16 glyphCount;
				uint16 substCount;
				uint16 tempOffset;

				const GidListNode * oldGlyphSeq = getCurGlyphSeq(ph);
				register const GidListNode * glyphSeq = oldGlyphSeq;

				
				Seek_InputStream(in, selfOffset + 4);

				
				classDef = (uint16)ReadInt16(in);

				
				subClassSetCnt = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + classDef);
				classIndex = getClassTypeFromIn(in, glyphSeq->data.gid);

				
				if(classIndex >= subClassSetCnt)
				{
					return FALSE;
				}

				
				Seek_InputStream(in, selfOffset + 8  + (classIndex << 1) );

				
				subClassSetOffset = selfOffset + (uint16)ReadInt16(in);

				
				if(subClassSetOffset >  selfOffset)
				{
				
				Seek_InputStream(in, subClassSetOffset);

				
				subClassRuleCount = (uint16)ReadInt16(in);

				for(index = 0; index < subClassRuleCount; index ++)
				{
					Seek_InputStream(in, subClassSetOffset + 2 + (index << 1));

					
					tempOffset = (uint16)ReadInt16(in);

					
					Seek_InputStream(in, subClassSetOffset + tempOffset);

					
					glyphCount = (uint16)ReadInt16(in);

					if(ensureAvailableChars(ph, glyphCount) != 0)
					{

						
						substCount = (uint16)ReadInt16(in);

						
						subClassRuleOffset = subClassSetOffset + tempOffset + 4;

						glyphSeq = oldGlyphSeq->next;

						for(index1 = 1; index1 < glyphCount; index1 ++)
						{
							Seek_InputStream(in, subClassRuleOffset + ((index1 - 1) << 1));

							
							classIndex = (uint16)ReadInt16(in);

							
							Seek_InputStream(in, selfOffset + classDef);

							
							if( getClassTypeFromIn(in, glyphSeq->data.gid) != classIndex)
							{
								break;
							};

							glyphSeq = glyphSeq->next;

						}

						
						if(index1 == glyphCount)
						{
							
							uint32 substLookupOffset = subClassRuleOffset + 2 * (glyphCount - 1);
							uint16 oldPosition;

							
							for(index1 = 0; index1 < substCount; index1 ++)
							{

								
								Seek_InputStream(in, substLookupOffset + (index1 << 2));

								sequenceIndex = (uint16)ReadInt16(in);
								lookupListIndex = (uint16)ReadInt16(in);

								
								oldPosition = getCurPosition(ph);

								
								moveFromCurPosition(ph, sequenceIndex);

								
								applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

								
								moveToIndex(ph, oldPosition);

							}

							
							moveFromCurPosition(ph, glyphCount);

							
							return TRUE;

						}

					}

				}

				
				return TRUE;

				}
			}

		};

		break;


	case 3:
		{
			
			uint16 glyphCount = (uint16)ReadInt16(in);

			
			if(ensureAvailableChars(ph, glyphCount) != 0)
			{
				
				uint16 substCount = (uint16)ReadInt16(in);
				uint16 coverage;
				
				const GidListNode * glyphSeq = getCurGlyphSeq(ph);

				
				uint32 tempOffset = selfOffset + 6;

				
				uint16 index;
				uint16 sequenceIndex ;
				uint16 lookupListIndex ;
				uint16 oldPosition;

				
				for(index = 0; index < glyphCount; index ++)
				{
					
					Seek_InputStream(in, tempOffset + (index << 1));

					
					coverage = (uint16)ReadInt16(in);

					
					Seek_InputStream(in, selfOffset + coverage);

					
					
					if( getCoverageIndex(in, glyphSeq->data.gid) == -1)
					{
						break;
					}

					glyphSeq = glyphSeq->next;

				}

				if(index != glyphCount)
				{
					return FALSE;
				}

				
				tempOffset = selfOffset + 6 + (glyphCount << 1);

				for(index = 0; index < substCount; index++)
				{
					Seek_InputStream(in, tempOffset + (index << 2));

					
					sequenceIndex = (uint16)ReadInt16(in);
					lookupListIndex = (uint16)ReadInt16(in);

					
					oldPosition = getCurPosition(ph);

					
					moveFromCurPosition(ph, sequenceIndex);

					
					applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

					
					moveToIndex(ph, oldPosition);

				}

				
				moveFromCurPosition(ph, glyphCount);

				
				return TRUE;

			}

		};

		break;

	}

#ifdef LLM_DEBUG_PRINT
	printf("NOT Applied\n");
#endif 
	return FALSE;

}



LLM_DEFINE_GSUB_LOOKUP(6)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 coverage;
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 substCount;
	uint16 sequenceIndex;
	uint16 lookupListIndex;
	uint16 oldPosition;
	uint16 backtrackGlyphCount;
	uint16 inputGlyphCount;
	uint16 lookaheadGlyphCount;
	register uint16 index;
	int coverageIndex;
	uint32 tempOffset;

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 6: Offset %u substFormat %d  ", selfOffset, substFormat );
#endif 

	
	IncCheckNesting(nestingLevel);

	switch(substFormat)
	{

	case 1:
#ifdef ENABLE_NATIVE_OTF
	
	case 4:
#endif 
		{

			
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);

			coverageIndex = getCoverageIndex(in, curGlyphID);

			if(coverageIndex != -1)
			{
				uint16 chainSubRuleSetCount;

				
				Seek_InputStream(in, selfOffset + 4);

				chainSubRuleSetCount = (uint16)ReadInt16(in);

				
				if(coverageIndex < chainSubRuleSetCount)
				{

					
					uint32 chainSubRuleSetOffset;
					uint16 chainSubRuleCount;

					
					tempOffset = (uint32)((coverageIndex << 1) + selfOffset + 6);
					Seek_InputStream(in, tempOffset);
					chainSubRuleSetOffset = (uint32)((uint16)ReadInt16(in) + selfOffset);

					
					Seek_InputStream(in, chainSubRuleSetOffset);

					
					chainSubRuleCount = (uint16)ReadInt16(in);

					

					for(index = 0; index < chainSubRuleCount; index ++)
					{

						
						
						tempOffset = (uint32)(chainSubRuleSetOffset + 2 + (index << 1));
						Seek_InputStream(in, tempOffset);

						
						
						tempOffset = (uint32)(chainSubRuleSetOffset + (uint16)ReadInt16(in));
						Seek_InputStream(in, tempOffset);

						
						backtrackGlyphCount = (uint16)ReadInt16(in);

						
#ifdef ENABLE_NATIVE_OTF
						if(substFormat == 4)
						{
							if(matchBackPatternReverse(ph, backtrackGlyphCount, in) == 0)
							{
								
								continue;
							}
						}
						else
#endif 
						{
							if(matchBackPattern(ph, backtrackGlyphCount, backtrackGlyphCount, in) == 0)
							{
								
								continue;
							}
						}

						
						tempOffset += (2 + (backtrackGlyphCount << 1));
						Seek_InputStream(in, tempOffset);

						
						inputGlyphCount = (uint16)ReadInt16(in);

						
						if(matchAheadPattern(ph, 1, inputGlyphCount - 1, in) == 0)
						{
							
							continue;
						}

						
						tempOffset += (2 + ((inputGlyphCount - 1) << 1));
						Seek_InputStream(in, tempOffset);

						
						lookaheadGlyphCount = (uint16)ReadInt16(in);

						
						if(matchAheadPattern(ph, inputGlyphCount, lookaheadGlyphCount, in) == 0)
						{
							
							continue;
						}

						

						
						tempOffset += (2 + (lookaheadGlyphCount << 1));
						Seek_InputStream(in, tempOffset);

						
						substCount = (uint16)ReadInt16(in);

						
						tempOffset += 2;

					   
						
						

						
						for(index = 0; index < substCount; index ++)
						{

							
							Seek_InputStream(in, tempOffset + (index << 2));

							sequenceIndex = (uint16)ReadInt16(in);
							lookupListIndex = (uint16)ReadInt16(in);

							
							oldPosition = getCurPosition(ph);

							
							moveFromCurPosition(ph, sequenceIndex);

							
							applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

							
							moveToIndex(ph, oldPosition);

						}

						
						
						

						
						return TRUE;

					}

				}

			}

		}

		break;

	case 2:
		{
			
			coverage = (uint16)ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);

			coverageIndex = getCoverageIndex(in, curGlyphID);

			
			if(coverageIndex != -1)
			{
				
				uint16 backtrackClassDef;
				uint16 inputClassDef;
				uint16 lookaheadClassDef;
				uint16 index1;

				
				
				uint16 chainSubClassSetCnt;
				uint16 classIndex;
				uint16 chainSubClassSetOffset;
				uint32 chainSubClassRuleOffset;

				
				uint16 chainSubClassRuleCount;
				const GidListNode * glyphSeq = getCurGlyphSeq(ph);

				
				Seek_InputStream(in, selfOffset + 4);

				
				backtrackClassDef = (uint16)ReadInt16(in);
				inputClassDef = (uint16)ReadInt16(in);
				lookaheadClassDef = (uint16)ReadInt16(in);

				
				
				Seek_InputStream(in, selfOffset + 10);

				
				chainSubClassSetCnt = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + inputClassDef);
				classIndex = getClassTypeFromIn(in, glyphSeq->data.gid);

				
				if(classIndex >= chainSubClassSetCnt)
				{
					return FALSE;
				}

				
				Seek_InputStream(in, selfOffset + 12  + (classIndex << 1) );

				
				chainSubClassSetOffset = (uint16)ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + chainSubClassSetOffset);

				
				chainSubClassRuleCount = (uint16)ReadInt16(in);

				for(index = 0; index < chainSubClassRuleCount; index ++)
				{
					
					tempOffset = selfOffset + chainSubClassSetOffset + 2 + (index << 1);
					Seek_InputStream(in, tempOffset);

					
					chainSubClassRuleOffset = (uint16)ReadInt16(in);
					tempOffset = selfOffset + chainSubClassSetOffset + chainSubClassRuleOffset;
					Seek_InputStream(in, tempOffset);

					backtrackGlyphCount = (uint16)ReadInt16(in);

					if(backtrackGlyphCount > 0)
					{
						
						glyphSeq = getBackGlyphSeq(ph, 1, backtrackGlyphCount);

						if(glyphSeq == NULL)
						{
							continue;
						}

						for(index1 = 0; index1 < backtrackGlyphCount; index1 ++)
						{

							Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

							
							classIndex = (uint16)ReadInt16(in);

							
							Seek_InputStream(in, selfOffset + backtrackClassDef);

							
							if( getClassTypeFromIn(in, glyphSeq->data.gid) != classIndex)
							{
								break;
							};

							glyphSeq = glyphSeq->prev;

						}

						if(index1 != backtrackGlyphCount)
						{
							
							continue;
						}

					}

					
					tempOffset += (2 + (backtrackGlyphCount << 1));
					Seek_InputStream(in, tempOffset);

					inputGlyphCount = (uint16)ReadInt16(in);

					if(inputGlyphCount > 1)
					{
						
						glyphSeq = getAheadGlyphSeq(ph, (uint16)1, (uint16)(inputGlyphCount - 1));

						if(glyphSeq == NULL)
						{
							continue;
						}

						for(index1 = 0; index1 < inputGlyphCount - 1; index1 ++)
						{
							Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

							
							classIndex = (uint16)ReadInt16(in);

							
							Seek_InputStream(in, selfOffset + inputClassDef);

							
							if( getClassTypeFromIn(in, glyphSeq->data.gid) != classIndex)
							{
								break;
							};

							glyphSeq = glyphSeq->next;

						}

						if(index1 != (inputGlyphCount - 1))
						{
							
							continue;
						}
					}

					
					tempOffset += (2 + ((inputGlyphCount - 1) << 1));
					Seek_InputStream(in, tempOffset);

					
					lookaheadGlyphCount = (uint16)ReadInt16(in);

					if(lookaheadGlyphCount > 0)
					{
						
						glyphSeq = getAheadGlyphSeq(ph, inputGlyphCount, lookaheadGlyphCount );

						if(glyphSeq == NULL)
						{
							continue;
						}

						for(index1 = 0; index1 < lookaheadGlyphCount; index1 ++)
						{

							Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

							
							classIndex = (uint16)ReadInt16(in);

							
							Seek_InputStream(in, selfOffset + lookaheadClassDef);

							
							if( getClassTypeFromIn(in, glyphSeq->data.gid) != classIndex)
							{
								break;
							};

							glyphSeq = glyphSeq->next;

						}

						if(index1 != lookaheadGlyphCount)
						{
							
							continue;
						}
					}

					

					
					tempOffset += (2 + (lookaheadGlyphCount << 1));
					Seek_InputStream(in, tempOffset);

					
					substCount = (uint16)ReadInt16(in);

					
					tempOffset += 2;

				   
					
					

					
					for(index = 0; index < substCount; index ++)
					{

						
						Seek_InputStream(in, tempOffset + (index << 2));

						sequenceIndex = (uint16)ReadInt16(in);
						lookupListIndex = (uint16)ReadInt16(in);

						
						oldPosition = getCurPosition(ph);

						
						moveFromCurPosition(ph, sequenceIndex);

						
						applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

						
						moveToIndex(ph, oldPosition);

					}

					
					
					

					
					return TRUE;

				}

            }

		}

		break;

	case 3:
		{
			const GidListNode * glyphSeq;

			
			backtrackGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset = selfOffset + 4;

			if(backtrackGlyphCount > 0)
			{
				
				glyphSeq = getBackGlyphSeq(ph, 1, backtrackGlyphCount);

				if(glyphSeq == NULL)
				{
					return FALSE;
				}

				for(index = 0; index < backtrackGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + (index << 1));

					
					coverage = (uint16)ReadInt16(in);

					
					Seek_InputStream(in, selfOffset + coverage);

					
					if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
					{
						return FALSE;
					}

					glyphSeq = glyphSeq->prev;

				}

				
				tempOffset += (backtrackGlyphCount << 1);

			}

			
			Seek_InputStream(in, tempOffset);

			
			inputGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset += 2;

			if(inputGlyphCount > 0)
			{
				
				glyphSeq = getAheadGlyphSeq(ph, 0, inputGlyphCount);

				if(glyphSeq == NULL)
				{
					return FALSE;
				}

				for(index = 0; index < inputGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + (index << 1));

					
					coverage = (uint16)ReadInt16(in);

					
					Seek_InputStream(in, selfOffset + coverage);

					
					if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
					{
						return FALSE;
					}

					glyphSeq = glyphSeq->next;

				}

				
				tempOffset += (inputGlyphCount << 1);
			}

			
			Seek_InputStream(in, tempOffset);

			
			lookaheadGlyphCount = (uint16)ReadInt16(in);

			
			tempOffset += 2;

			if(lookaheadGlyphCount > 0)
			{
				
				glyphSeq = getAheadGlyphSeq(ph, inputGlyphCount, lookaheadGlyphCount);

				if(glyphSeq == NULL)
				{
					return FALSE;
				}

				for(index = 0; index < lookaheadGlyphCount; index ++)
				{
					Seek_InputStream(in, tempOffset + (index << 1));

					
					coverage = (uint16)ReadInt16(in);

					
					Seek_InputStream(in, selfOffset + coverage);

					
					if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
					{
						return FALSE;
					}

					glyphSeq = glyphSeq->next;

				}

				
				tempOffset += (lookaheadGlyphCount << 1);

			}

			
			Seek_InputStream(in, tempOffset);

			
			substCount = (uint16)ReadInt16(in);

			
			tempOffset += 2;

			
			

			
			for(index = 0; index < substCount; index ++)
			{

				
				Seek_InputStream(in, tempOffset + (index << 2));

				sequenceIndex = (uint16)ReadInt16(in);
				lookupListIndex = (uint16)ReadInt16(in);

				
				oldPosition = getCurPosition(ph);

				
				moveFromCurPosition(ph, sequenceIndex);

				
				applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

				
				moveToIndex(ph, oldPosition);

			}

			
			
			

			
			return TRUE;

		};

    }

	
	return FALSE;

}



LLM_DEFINE_GSUB_LOOKUP(7)
{

	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 substFormat = (uint16)ReadInt16(in);
	uint16 extensionLookupType;
	
	uint32 extensionOffset;

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 7: Offset %u substFormat %d  ", selfOffset, substFormat );
#endif 

	
	IncCheckNesting(nestingLevel);

	
	if(substFormat == 1)
	{
		
		extensionLookupType = (uint16)ReadInt16(in);

		
		if((extensionLookupType >= 1) && (extensionLookupType <= 8) &&
			(extensionLookupType != 7))
		{

			
			extensionOffset = ReadInt32(in);

			
			Seek_InputStream(in, selfOffset + extensionOffset);

			
			return LLM_OTF_CALL_GSUB_LOOKUP(extensionLookupType, otf, in, ph, nestingLevel);

		}

	}

	return TRUE;
}



LLM_DEFINE_GSUB_LOOKUP(8)
{

	
	UNUSED(ph);
	UNUSED(in);
	UNUSED(otf);

	
	IncCheckNesting(nestingLevel);

    
	return TRUE;

}

#endif 

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

void
deleteGSUBPOS(otfClass * otf, int isGSUB)
{
	gsubposClass *gSubPos;

	LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gSubPos = otf->gsubpos[isGSUB];

	
	if(gSubPos == NULL)
	{
		return;
	}

	if(gSubPos->scriptList != NULL)
	{
		deleteScriptRecord(gSubPos);
	}

	if(gSubPos->featureList != NULL)
	{
		deleteFeatureRecord(gSubPos);
	}

	if(gSubPos->lookupList != NULL)
	{
		deleteLookupRecord(gSubPos);
	}

	
	Delete_InputStream( gSubPos->lookupIn, NULL);

#ifdef ENABLE_NON_RAM_STREAM
	if(gSubPos->in != otf->in)
	{
		
		Delete_InputStream(gSubPos->in, NULL);
	}
#endif 

	
	tsi_DeAllocMem(otf->mem, gSubPos);

}




void
markLookupsFromActiveLang(otfClass *otf, uint8 isGSUB 
#ifdef ENABLE_NATIVE_OTF
						  , otfClass * panoOtf, uint8 * isNativeOTFApplied
#endif 
						  )
{
	otfClass * tempOTF = otf;

#ifdef ENABLE_NATIVE_OTF
	uint8 i = 0x00;

	
	while(i < 2)
#endif 
	{
		
		if(tempOTF != NULL)
		{
			gsubposClass * gsubpos;
			LangSysRecord * activeLang ;
			
			FeatureList *featureList ;
			LookupList *lookupList ;
			register int16 index;
			register int16 index1;
			register FeatureRecord ** fRecords;

			LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
			gsubpos = tempOTF->gsubpos[isGSUB];

			
			if(gsubpos != NULL)
			{
#ifdef ENABLE_NATIVE_OTF
				uint8 nativeOTFMarked = 0x00;
#endif 

				
				activeLang = gsubpos->activeLang;
				
				featureList = gsubpos->featureList;
				lookupList = gsubpos->lookupList;

				fRecords = activeLang->featureRecords;

				if((activeLang != NULL) && (featureList != NULL) && (lookupList != NULL))
				{
					
					for(index = (int16)(lookupList->lookupCount - 1); index >= 0 ; index --)
					{
						lookupList->lookupTable[index].isPresent = 0;
					}

#ifdef ENABLE_NATIVE_OTF
					
					if(i)
					{
						nativeOTFMarked = *isNativeOTFApplied;

						if(isGSUB)
						{
							nativeOTFMarked = (uint8)((nativeOTFMarked)&(0x01));
						}
						else
						{
							nativeOTFMarked = (uint8)((nativeOTFMarked)&(0x02));
						}
					}
#endif 

					for(index = (int16)(activeLang->featureCount - 1); index >= 0 ; index--)
					{
						if(fRecords[index]->isApplied == TRUE)
						{
							for(index1 = (int16)(fRecords[index]->lookupCount - 1); index1 >= 0 ; index1 --)
							{

								lookupList->lookupTable[fRecords[index]->lookupIndex[index1]].isPresent = 1;

#ifdef ENABLE_NATIVE_OTF
								
								if(i)
								{
									nativeOTFMarked = (uint8)((nativeOTFMarked)|(0x01<<isGSUB));
								}
#endif 

							}

						}

					}

#ifdef LLM_DEBUG_PRINT
					for(index = 0; index < lookupList->lookupCount; index ++)
					{
						printf("Lookup Index %d type %d flag %d \n", index, lookupList->lookupTable[index].lookupType, lookupList->lookupTable[index].isPresent);
					}
#endif 
				}

#ifdef ENABLE_NATIVE_OTF
				if(i)
				{
					*isNativeOTFApplied = nativeOTFMarked;
				}
#endif 
			}
		}

#ifdef ENABLE_NATIVE_OTF
		i = (uint8)(i+1);

		tempOTF = panoOtf;
#endif 
	}

}







int
loadScriptRecord(otfClass * font, InputStream *in, uint8 isGSUB INCLUDE_ARG_GRACEFULLY(void * ph))
{
	gsubposClass * gsubpos;

	LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gsubpos = font->gsubpos[isGSUB];

	
	if(gsubpos->scriptListOffset != 0)
	{
		int16 numScripts = 0;
		int index;
		uint16 tempOffset;
		uint32 origOffset;
		ScriptTable * scriptTable;

		
		uint32 selfOffset = Tell_InputStream(in);

		
		numScripts = ReadInt16(in);

		
		if(numScripts > 0)
		{

			gsubpos->scriptList = (ScriptList *)CLIENT_MALLOC(sizeof(ScriptList));

			
			gsubpos->scriptList->scriptCount = (uint16)numScripts;

			
			gsubpos->scriptList->scriptTable = (ScriptTable*)CLIENT_MALLOC( gsubpos->scriptList->scriptCount * sizeof(ScriptTable));

			
			scriptTable = gsubpos->scriptList->scriptTable;

			
			

			for(index = 0; index < gsubpos->scriptList->scriptCount ; index ++)
			{
				
				scriptTable[index].scriptTag = getScriptFromTag((uint32)ReadInt32(in));

#if defined(ENABLE_OTFTAGS_STRINGS) && defined(LLM_DEBUG_PRINT)
				printf("Script: %s\n", scriptTable[index].scriptTag->name);
#endif 

				
				tempOffset = (uint16)ReadInt16(in);

				
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				loadScriptTable(gsubpos, &scriptTable[index], in INCLUDE_ARG_GRACEFULLY(ph));

				
				Seek_InputStream(in, origOffset);

			}

			
			if(gsubpos->scriptList->scriptCount != 0)
			{
				
				gsubpos->aciveScript = &gsubpos->scriptList->scriptTable[0];
				gsubpos->activeLang = &gsubpos->aciveScript->defaultLangSys;
			}

			return TRUE;
		}

	}

	return FALSE;

}



void
deleteScriptRecord(gsubposClass *gSubPos)
{
	register uint16 index;
	register uint16 index1;
	register ScriptTable * scriptTable;

	if(gSubPos->scriptList != NULL)
	{
		for(index = 0; index <  gSubPos->scriptList->scriptCount; index ++ )
		{
			scriptTable = &gSubPos->scriptList->scriptTable[index];
			
			
			if((scriptTable->defaultLangSys.featureRecords != NULL) && ((scriptTable->langSysCount == 0) || (scriptTable->defaultLangSys.featureRecords != scriptTable->langSysRecord[0].featureRecords)))
			{
				
				CLIENT_FREE(scriptTable->defaultLangSys.featureRecords);
			}
			
			
			
			if(scriptTable->langSysRecord != NULL)
			{
				for(index1 = 0; index1 < scriptTable->langSysCount; index1 ++)
				{
					
					CLIENT_FREE(scriptTable->langSysRecord[index1].featureRecords);
				}

				
				CLIENT_FREE(scriptTable->langSysRecord);
			}

		}

		
		CLIENT_FREE(gSubPos->scriptList->scriptTable);

		
		CLIENT_FREE(gSubPos->scriptList);

	}

}



int
loadScriptTable(gsubposClass * gsubpos, ScriptTable * script, InputStream *in INCLUDE_ARG_GRACEFULLY(void * ph))
{
	uint16 index;
	uint16 tempOffset;
	uint32 origOffset;
	uint32 selfOffset = Tell_InputStream(in);

	
 	tempOffset = (uint16)ReadInt16(in);

	
	origOffset = Tell_InputStream(in);

	
	if(tempOffset != 0)
	{
		
		Seek_InputStream(in, selfOffset + tempOffset);
		
#ifdef LLM_DEBUG_PRINT
		printf("Default Language\n");
#endif 
		
		
		script->defaultLangSys.languageTag = NULL;
		script->defaultLangSys.featureRecords = NULL;
		script->defaultLangSys.featureCount = 0;
		loadLangSysTable(gsubpos, &script->defaultLangSys, in);
		
		
		script->defaultLangSys.languageTag = NULL;
		
		
		Seek_InputStream(in, origOffset);
	}
	else
	{
		script->defaultLangSys.featureRecords = NULL;
		script->defaultLangSys.featureCount = 0;
#ifdef LLM_DEBUG_PRINT
		printf("No Default Language System is present. First one will be used as default.\n");
#endif 
	}

	
	script->langSysRecord = NULL;
	script->langSysCount  = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("LangSysCount %u\n", script->langSysCount);
#endif 

	if(gsubpos->featureList != NULL)
	{
		if(script->langSysCount != 0)
		{
			
			script->langSysRecord = (LangSysRecord *)CLIENT_MALLOC(sizeof(LangSysRecord) * script->langSysCount);

			
			for(index = 0; index < script->langSysCount; index ++)
			{

				if(script->scriptTag != NULL)
				{
					
					script->langSysRecord[index].languageTag = getLangFromTag(ReadInt32(in), script->scriptTag->id);

#if defined(ENABLE_OTFTAGS_STRINGS) && defined(LLM_DEBUG_PRINT)
					if(script->langSysRecord[index].languageTag != NULL)
					{
						printf("Language: %s\n", script->langSysRecord[index].languageTag->name);
					}
					else
					{
						printf("Unknown Language\n");
					}
#endif 

					
					tempOffset = (uint16)ReadInt16(in);

					
					origOffset = Tell_InputStream(in);

					
					Seek_InputStream(in, selfOffset + tempOffset);

					
					loadLangSysTable(gsubpos, &script->langSysRecord[index], in);

					
					Seek_InputStream(in, origOffset);
				}

			}

			
			if(script->defaultLangSys.featureRecords == NULL)
			{
				script->defaultLangSys = script->langSysRecord[0];
			}
		}
		else
		{
			
			script->langSysRecord = NULL;

			validAssert((script->defaultLangSys.featureRecords != NULL), LLM_ERR_INTERNAL_OTF_GSUB, ((PlaceHolder*)ph)->llmEnv);
		}
	}
	
	else
	{
		script->langSysCount = 0;
	}

	return TRUE;

}



int
loadLangSysTable(gsubposClass * gsubpos, LangSysRecord * langSysRecord, InputStream * in)
{
	if(gsubpos->featureList != NULL)
	{
		register int index;
		register FeatureRecord * fArray = gsubpos->featureList->featureRecord;
		uint16 featureIndex;
		uint32 featureTag = 0;
		uint8 needSort = 0;


		
		ReadInt16(in);

		
		langSysRecord->reqFeatureIndex = (uint16)ReadInt16(in);
		langSysRecord->featureCount = (uint16)ReadInt16(in);

		langSysRecord->featureRecords = (FeatureRecord **)CLIENT_MALLOC(sizeof(FeatureRecord *) * langSysRecord->featureCount);

#ifdef LLM_DEBUG_PRINT
		printf("Feature indexes: ");
#endif 

		for(index = 0; index < langSysRecord->featureCount;)
		{
			featureIndex = (uint16)ReadInt16(in);

			
			if(featureIndex < gsubpos->featureList->featureCount)
			{
				if(needSort == 0)
				{
					if(featureTag <= fArray[featureIndex].featureTag->tag)
					{
						featureTag = fArray[featureIndex].featureTag->tag;
					}
					else
					{
						needSort = 1;
					}
				}

				langSysRecord->featureRecords[index] = &fArray[featureIndex];
				index ++;
			}
			else
			{
				
				langSysRecord->featureCount = (uint16)(langSysRecord->featureCount - 1);
			}

#ifdef LLM_DEBUG_PRINT
			printf("[%d] ", featureIndex);
#endif 
		}

		
		if(needSort)
		{
			FeatureRecord ** featureRecords = langSysRecord->featureRecords;
			register FeatureRecord * featureNode;

			
			for ( needSort = 1; needSort; )
			{
				needSort = 0;

				for ( index = langSysRecord->featureCount - 2; index >= 0; index --)
				{
					if ( featureRecords[index]->featureTag->tag > featureRecords[index + 1]->featureTag->tag )
					{
						needSort = 1;
						featureNode = featureRecords[index];
						featureRecords[index] = featureRecords[index + 1];
						featureRecords[index + 1]  = featureNode;
					}
				}
			}
		}
#ifdef LLM_DEBUG_PRINT
		printf("\n");
#endif 
	}

	return TRUE;

}



int
loadFeatureRecord(otfClass * font, InputStream *in, uint8 isGSUB)
{
	gsubposClass * gsubpos;

	LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gsubpos = font->gsubpos[isGSUB];

	
	if(gsubpos->featureListOffset != 0)
	{
		int16 numFeatures = 0;
		int index;
		uint16 tempOffset;
		uint32 origOffset;
		uint32 selfOffset = Tell_InputStream(in);
		uint32 tag;

		numFeatures = ReadInt16(in);

		
		if(numFeatures > 0)
		{
			
			gsubpos->featureList = (FeatureList *)CLIENT_MALLOC(sizeof(FeatureList));

			
			gsubpos->featureList->featureCount = (uint16)numFeatures;

#ifdef LLM_DEBUG_PRINT
			printf("Feature Count: %d\n", gsubpos->featureList->featureCount);
#endif 

			
			gsubpos->featureList->featureRecord = (FeatureRecord*)CLIENT_MALLOC( gsubpos->featureList->featureCount * sizeof(FeatureRecord));

			for(index = 0; index < gsubpos->featureList->featureCount; index ++)
			{
				tag = (uint32)ReadInt32(in);
				gsubpos->featureList->featureRecord[index].featureTag = getFeatureFromTag(tag);

				
				gsubpos->featureList->featureRecord[index].isApplied = 0;

#ifdef LLM_DEBUG_PRINT
				printf("%c%c%c%c : %s ", (tag >> 24) & 0xff, (tag >> 16) & 0xff,
											 (tag >> 8 ) & 0xff, (tag) & 0xff,
						gsubpos->featureList->featureRecord[index].featureTag->name);
#endif 

				
				tempOffset = (uint16)ReadInt16(in);

				
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, selfOffset + tempOffset);

				
				loadFeature(&gsubpos->featureList->featureRecord[index], in);

				
				Seek_InputStream(in, origOffset);

			}

			return TRUE;
		}
	}

	return FALSE;

}



void
deleteFeatureRecord(gsubposClass *gSubPos)
{
	register uint16 index;

	if(gSubPos->featureList != NULL)
	{
		for(index = 0; index < gSubPos->featureList->featureCount; index ++)
		{
			
			CLIENT_FREE(gSubPos->featureList->featureRecord[index].lookupIndex);

		}

		
		CLIENT_FREE(gSubPos->featureList->featureRecord);

		
		CLIENT_FREE(gSubPos->featureList);

	}

}



int
loadFeature(FeatureRecord * feature, InputStream * in)
{
	uint16 index;

	
	ReadInt16(in);

	
	feature->lookupCount = (uint16)ReadInt16(in);

	
	feature->lookupIndex = (uint16 *) CLIENT_MALLOC(sizeof(uint16) * feature->lookupCount);

#ifdef LLM_DEBUG_PRINT
	printf("Lkp Cnt : %d ", feature->lookupCount);
#endif 

	
	for(index = 0; index < feature->lookupCount; index ++)
	{
		
		feature->lookupIndex[index] = (uint16)ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
		printf("[%u] ", feature->lookupIndex[index]);
#endif 

	}

#ifdef LLM_DEBUG_PRINT
	printf("\n");
#endif 

	return TRUE;

}




int
loadLookupRecord(otfClass * font, InputStream *in, uint8 isGSUB )
{
	gsubposClass * gsubpos;

	LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gsubpos = font->gsubpos[isGSUB];

	
	if(gsubpos->lookupListOffset != 0)
	{
		int16 numLookupRecs = 0;
		uint32 origOffset;
		uint16 tempOffset;
		int index;

		
		numLookupRecs = ReadInt16(in);

		
		if(numLookupRecs > 0)
		{
			
			gsubpos->lookupList = (LookupList *)CLIENT_MALLOC(sizeof(LookupList));

			
			gsubpos->lookupList->lookupCount = (uint16)numLookupRecs;

#ifdef LLM_DEBUG_PRINT
			printf("Lookup Count: %d\n", gsubpos->lookupList->lookupCount);
#endif 

			
			gsubpos->lookupList->lookupTable =
				(LookupTable *)CLIENT_MALLOC( gsubpos->lookupList->lookupCount * sizeof(LookupTable));

			for(index = 0; index < gsubpos->lookupList->lookupCount; index ++)
			{
				tempOffset = (uint16)ReadInt16(in);
				origOffset = Tell_InputStream(in);

				
				Seek_InputStream(in, tempOffset);

#ifdef LLM_DEBUG_PRINT
				printf("%d. ", index);
#endif 

				
				loadLookupTable(&gsubpos->lookupList->lookupTable[index], in);
				gsubpos->lookupList->lookupTable[index].isPresent = 0;

				
				Seek_InputStream(in, origOffset);

			}

#ifdef LLM_DEBUG_PRINT
			printf("\n");
#endif 

			return TRUE;
		}

	}

	return FALSE;

}


void
deleteLookupRecord(gsubposClass *gSubPos)
{
	register uint16 index;

	if(gSubPos->lookupList != NULL)
	{
		for(index = 0; index < gSubPos->lookupList->lookupCount; index ++)
		{
			
			CLIENT_FREE(gSubPos->lookupList->lookupTable[index].subTable);

		}

		
		CLIENT_FREE(gSubPos->lookupList->lookupTable);

		
		CLIENT_FREE(gSubPos->lookupList);

	}

}


int
loadLookupTable(LookupTable * lookupTable, InputStream * in)
{
	register uint16 index;

	
	lookupTable->isPresent = 0;

	
	lookupTable->offset = Tell_InputStream(in);

	
	lookupTable->lookupType = (uint16)ReadInt16(in);
	lookupTable->lookupFlag = (uint16)ReadInt16(in);

	
	lookupTable->subTableCount = (uint16)ReadInt16(in);

	
	lookupTable->subTable =
		(uint16*)CLIENT_MALLOC(sizeof(uint16) * lookupTable->subTableCount );

	for(index = 0; index < lookupTable->subTableCount; index ++)
	{
		
		lookupTable->subTable[index] = (uint16)ReadInt16(in);

	}

#ifdef LLM_DEBUG_PRINT
	printf("[ Type:%d  Subtable Count:%d  Flag:%d]\n", lookupTable->lookupType, lookupTable->subTableCount,
		lookupTable->lookupFlag);
#endif 

	return TRUE;

}


int
getCoverageIndex (InputStream *in, LLMGid tarGlyphID)
{
	
	register uint32 selfOffset = Tell_InputStream(in);

	
	uint16 coverageFormat = (uint16)ReadInt16(in);

	switch(coverageFormat)
	{
	case 1:
		{
			uint16 glyphCount = (uint16)ReadInt16(in);
			uint16 min = 0;
			uint16 max = glyphCount;
			uint16 mid;
			LLMGid glyphID;

			
			while(min < max)
			{
				
				mid = (uint16)((max + min) >> 1);

				
				Seek_InputStream(in, selfOffset + 4 + (mid << 1));

				glyphID = (uint16)ReadInt16(in);

				if(tarGlyphID == glyphID)
				{
					return mid;
				}
				else if(glyphID > tarGlyphID)
				{
					
					max = mid;
				}
				else
				{
					
					min = (uint16)(mid + 1);
				}

			}

		}

		break;

	case 2:
		{
			uint16 start;
			uint16 end;
			uint16 rangeCount = (uint16)ReadInt16(in);
			uint16 min = 0;
			uint16 mid;
			uint16 max = rangeCount;

			
			while(min < max)
			{
				
				mid = (uint16)((max + min) >> 1);

				
				
				Seek_InputStream(in, selfOffset + 4 + ((mid << 2) + (mid << 1)));

				
				start = (uint16)ReadInt16(in);
				end = (uint16)ReadInt16(in);

				if(tarGlyphID < start)
				{
					
					max = mid;
				}
				else if(tarGlyphID > end)
				{
					
					min = (uint16)(mid + 1);
				}
				else
				{
					
					return (tarGlyphID - start + (uint16)ReadInt16(in));
				}

			}

		}

		break;

	}

	
	return -1;

}


void
setGsubposScriptLang( otfClass *otf, LLMScriptName script, LLMLangName lang, uint16 isGSUB)
{
	register uint16 index;
	register gsubposClass * gsubpos;
	register ScriptList * scriptList;

	LLM_RemoveAssert(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gsubpos = otf->gsubpos[isGSUB];

	if(gsubpos == NULL)
	{
		return;
	}

	scriptList = gsubpos->scriptList;

	
	for(index = 0; index < scriptList->scriptCount; index ++)
	{
		if((scriptList->scriptTable[index].scriptTag != NULL) && (script == scriptList->scriptTable[index].scriptTag->id))
		{
			
			break;
		}
	}

	
	if(index < scriptList->scriptCount)
	{

		
		gsubpos->aciveScript = &scriptList->scriptTable[index];

		
		if(lang == OTF_LANGSYS_DEFAULT)
		{
			
			gsubpos->activeLang = &gsubpos->aciveScript->defaultLangSys;
		}
		else
		{
			uint16 index1;

			for(index1 = 0; index1 < gsubpos->aciveScript->langSysCount; index1 ++)
			{

				if(lang == gsubpos->aciveScript->langSysRecord[index1].languageTag->id)
				{
					
					break;
				}
			}

			
			if(index1 != gsubpos->aciveScript->langSysCount)
			{
				gsubpos->activeLang = &gsubpos->aciveScript->langSysRecord[index1];
			}
			else
			{
				
				gsubpos->activeLang = &gsubpos->aciveScript->defaultLangSys;
			}

		}

	}

}


#endif 
#endif 



