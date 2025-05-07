/*
 * gpos.c
 * $Header: /home/archive/Panorama/layout/otf/src/gpos.c,v 1.45 2012/02/09 14:21:47 manish Exp $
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
#include LLM_LLMANAGERPRVT_HEADER

#ifdef ENABLE_LLE
#ifdef ENABLE_OTF_GPOS

LLM_DECL_LLOKUP_METHOD_TYPE


LLM_DEFINE_GPOS_LOOKUP(1);
LLM_DEFINE_GPOS_LOOKUP(2);
LLM_DEFINE_GPOS_LOOKUP(3);
LLM_DEFINE_GPOS_LOOKUP(4);
LLM_DEFINE_GPOS_LOOKUP(5);
LLM_DEFINE_GPOS_LOOKUP(6);
LLM_DEFINE_GPOS_LOOKUP(7);
LLM_DEFINE_GPOS_LOOKUP(8);
LLM_DEFINE_GPOS_LOOKUP(9);


static const LLM_GPOS_LOOKUP_METHOD LLM_OTF_LOOKUPARRAY(GPOS)[] =
{
	LLM_REFER_GPOS_LOOKUP(1),
	LLM_REFER_GPOS_LOOKUP(2),
	LLM_REFER_GPOS_LOOKUP(3),
	LLM_REFER_GPOS_LOOKUP(4),
	LLM_REFER_GPOS_LOOKUP(5),
	LLM_REFER_GPOS_LOOKUP(6),
	LLM_REFER_GPOS_LOOKUP(7),
	LLM_REFER_GPOS_LOOKUP(8),
	LLM_REFER_GPOS_LOOKUP(9)
};




int
loadGPOS(otfClass *t INCLUDE_ARG_GRACEFULLY(void * ph))
{
	
	InputStream *tempStream;

#ifdef ENABLE_OTF_COVERAGE_DATA_GENERATION
	FILE *fpID = fopen(COVERAGE_DATA_FNAME, "a");
	fprintf(fpID,"%s","GPOS\n");
	fclose(fpID);
#endif 

#if defined(LLM_DEBUG_PRINT) || defined(ENABLE_OTF_COVERAGE_DATA_GENERATION)
	printf("** Loading GPOS\n");
#endif 

	
	
	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->featureListOffset,
								   t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->featureListOffset, 0, NULL );
	if(!loadFeatureRecord(t, tempStream, 0))
	{
		Delete_InputStream (tempStream, NULL);
		deleteGPOS(t);
		t->LLM_GET_GPOS = NULL;
		return 0;
	}
	Delete_InputStream (tempStream, NULL);

	
	tempStream = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->scriptListOffset,
		t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->scriptListOffset, 0, NULL );
	if(!loadScriptRecord(t, tempStream, 0 INCLUDE_ARG_GRACEFULLY(ph)))
	{
		Delete_InputStream (tempStream, NULL);
		deleteGPOS(t);
		t->LLM_GET_GPOS = NULL;
		return 0;
	}
	Delete_InputStream (tempStream, NULL);

	
	
	
	t->LLM_GET_GPOS->lookupIn = New_InputStream2( t->mem, t->LLM_GET_GPOS_IN, t->LLM_GET_GPOS->selfOffset + t->LLM_GET_GPOS->lookupListOffset,
		t->in->maxPos - t->LLM_GET_GPOS->selfOffset - t->LLM_GET_GPOS->lookupListOffset, 0, NULL );
	if(!loadLookupRecord(t, t->LLM_GET_GPOS->lookupIn, 0))
	{
		deleteGPOS(t);
		t->LLM_GET_GPOS = NULL;
		return 0;
	}

#ifdef ENABLE_OTF_VALIDATION
	
	if(!validateLoadedGSUBPOS(t->LLM_GET_GPOS->scriptList, t->LLM_GET_GPOS->featureList, t->LLM_GET_GPOS->lookupList INCLUDE_ARG_GRACEFULLY((PlaceHolder*)ph) ))
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0001: GPOS not valid. Deleting the struct. GPOS won't be applicable\n");
#endif 

		deleteGPOS(t);
		t->LLM_GET_GPOS = NULL;

		return 0;
	}
#endif 

	
	markGPOSLookupsFromActiveLang(t);

#ifdef LLM_DEBUG_PRINT
	printf("** Ends Loading GPOS\n");
#endif 

	return TRUE;

}




void
applyGPOSLookup(otfClass * font , PlaceHolder * ph)
{
	
	
	LookupList *lookup = font->LLM_GET_GPOS->lookupList;
	if(lookup != NULL)
	{
		register uint16 index;
		register uint16 index1;
		uint32 offset;
		InputStream *in = font->LLM_GET_GPOS->lookupIn;
		register LookupTable * lookupTable;
		uint16 nestingLevel = 0;

#ifdef LLM_DEBUG_PRINT
		printf("*** Applying the GPOS ***\n");
#endif 

		
		for(index = 0; index < lookup->lookupCount; index ++)
		{
			lookupTable = &lookup->lookupTable[index];

			if(lookupTable->isPresent == 1)
			{
#ifdef LLM_DEBUG_PRINT
				printf("Applied Lookup -> Index %d Type %d Flag %d \n", index, lookupTable->lookupType, lookupTable->isPresent);
#endif 

				offset = lookupTable->offset;

				
				rewindPlaceHolder(ph);

				while(ph->cNode != (*ph->gEnd)->next)
				{
					for(index1 = 0; index1 < lookupTable->subTableCount; index1 ++)
					{
						ph->isAltered = 0;

#ifdef LLM_DEBUG_PRINT
						printf("Cur Index = %d GID %u -> \n", ph->curIndex, getCurGlyph(ph));
#endif 

						Seek_InputStream(in, offset + lookupTable->subTable[index1]);
						ph->lookupFlag = lookupTable->lookupFlag;
						LLM_OTF_CALL_GPOS_LOOKUP(lookupTable->lookupType, font, in, ph, nestingLevel);

						if(ph->isAltered != 0)
						{
							break;
#ifdef LLM_DEBUG_PRINT
							printf(" IS ");
#endif 
						}
						else
						{
							
#ifdef LLM_DEBUG_PRINT
							printf(" NOT ");
#endif 
						}

#ifdef LLM_DEBUG_PRINT
						printf(" Affected by subtable %d\n", index1);
#endif 

					}

					if(ph->isAltered == 0)
					{
						skipCurGlyph(ph);
					}

				}

			}
		}
	}

}

#ifdef ENABLE_SHAPING

#ifdef ENABLE_OTF_PREPROCESSING
static void tagNodeForGPOS(GidListNode * gNode, const LLMRange * rangeArray, uint16 rangeArrayLength)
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
				gNode->data.applyGpos = 1;
				return;
			}
		}
	}
	
	gNode->data.applyGpos = 0;
}

#endif 

void
applyGposFeature ( const LangSysRecord * langSysRecord, const LLMFeatureTag * gposTags, otfClass * font, PlaceHolder * ph)
{
	register LookupTable * lookupTable;
	LookupList *lookup;
	register InputStream *in;
	int index;
	uint32 offset;
	const OTFFeatureTag * fTag;
	const FeatureRecord * fRecord;
	int tagIndex;
	register GidListNode * cNode;
	int subIndex;

	LLM_CLIENT_ASSERT((gposTags != NULL), LLM_ERR_INTERNAL_OTF_GPOS, ph->llmEnv);
	LLM_CLIENT_ASSERT((font != NULL), LLM_ERR_INTERNAL_OTF_GPOS, ph->llmEnv);
	LLM_CLIENT_ASSERT((langSysRecord != NULL), LLM_ERR_INTERNAL_OTF_GPOS, ph->llmEnv);

	lookup = font->LLM_GET_GPOS->lookupList;
	in = font->LLM_GET_GPOS->lookupIn;

#ifdef ENABLE_OTF_PREPROCESSING
	if(ph->covRange != NULL)
	{
		register GidListNode * gEnd = (*(ph->gEnd))->next;
		
		cNode = *ph->gStart;
		
		do
		{
			tagNodeForGPOS(cNode, ph->covRange->gposRange, ph->covRange->gposRangeLength);
			cNode = cNode->next;
		}while(cNode != gEnd);
	}
#endif 	

	
	for(tagIndex = 0; gposTags[tagIndex].tag != MAX_FEATURE_NAME; tagIndex ++)
	{
		fTag = getFeatureFromID((LLMFeatureName)gposTags[tagIndex].tag INCLUDE_ARG_GRACEFULLY(ph));
		fRecord = getFeatureRecord(font, langSysRecord, fTag->tag, 0 INCLUDE_ARG_GRACEFULLY(ph));

		if(fRecord != NULL)
		{
			for(index = 0; index < fRecord->lookupCount; index ++)
			{
				cNode = (*ph->gStart);

				lookupTable = &lookup->lookupTable[fRecord->lookupIndex[index]];
				offset = lookupTable->offset;

				do
				{
					
#ifndef ENABLE_OTF_PREPROCESSING
					if(cNode->data.gsubTags != NULL)
#else
					if(((ph->covRange != NULL) && cNode->data.applyGpos) ||((ph->covRange == NULL) && (cNode->data.gsubTags != NULL)))
#endif 
					{
						ph->isAltered = 0;
						rewindPlaceHolder(ph);
						
						ph->cNode = cNode;

						
						for(subIndex = 0; subIndex < lookupTable->subTableCount; subIndex ++)
						{
							Seek_InputStream(in, offset + lookupTable->subTable[subIndex]);
							ph->lookupFlag = lookupTable->lookupFlag;
							LLM_OTF_CALL_GPOS_LOOKUP(lookupTable->lookupType, font, in, ph, 0);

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
	LookupList *lookup = font->LLM_GET_GPOS->lookupList;
	register LookupTable * lookupTable;
	InputStream *in = font->LLM_GET_GPOS->lookupIn;
	uint32 offset;

#ifdef LLM_DEBUG_PRINT
	printf("** Apply GPOS Lookup from index: %d \n", lookupIndex);
#endif 

	lookupTable = &lookup->lookupTable[lookupIndex];
	offset = lookupTable->offset;
	ph->lookupFlag = lookupTable->lookupFlag;

	for(index = 0; index < lookupTable->subTableCount; index ++)
	{
		Seek_InputStream(in, offset + lookupTable->subTable[index]);

		ph->isAltered = 0;

#ifdef LLM_DEBUG_PRINT
		printf("LookupType:%d BaseOffset %d AddOffset %d",lookup->lookupTable[lookupIndex].lookupType, offset, lookup->lookupTable[lookupIndex].subTable[index]);
#endif 

		LLM_OTF_CALL_GPOS_LOOKUP(lookupTable->lookupType, font, in, ph, nestingLevel);

		if(ph->isAltered == 1)
		{
			break;
		}

	}

#ifdef LLM_DEBUG_PRINT
	printf("\n");
#endif 

}




LLM_DEFINE_GPOS_LOOKUP(1)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 coverage ;
	int coverageIndex;

	
	UNUSED(otf);

	
	IncCheckNesting(nestingLevel);

	
	posFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS [1] - Format = %d\n", posFormat);
#endif 

	
	coverage = ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = getCoverageIndex(in, curGlyphID);

	
	if(coverageIndex != -1)
	{

		
		Seek_InputStream(in, selfOffset + 4);

		switch(posFormat)
		{
			
		case 1:
			{
				
				uint16 valueFormat = ReadInt16(in);
				ValueRecord valueRecord;

				
				getValueRecord(in, valueFormat, &valueRecord);

				
				applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
								 , 1
#endif 
								);

				return 1;

			}

			
		case 2:
			{
				
				uint16 valueFormat = ReadInt16(in);
				
				uint16 valueCount = ReadInt16(in);

				if(coverageIndex < valueCount)
				{
					ValueRecord valueRecord;

					
					uint16 valueRecordLength = getValueRecordLength(valueFormat);

					
					Seek_InputStream(in, selfOffset + 8 + valueRecordLength*coverageIndex);

					
					getValueRecord(in, valueFormat, &valueRecord);

					
					applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
									 , 1
#endif 
									 );

					return 1;

				}

			}

			break;

		}
	}

	return 0;

}



LLM_DEFINE_GPOS_LOOKUP(2)
{
	
	uint16 posFormat;
	
	uint32 selfOffset = Tell_InputStream(in);

	uint16 valueFormat1;
	uint16 valueFormat2;
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 nextGlyphID;

	
	uint16 coverage ;
	int coverageIndex;

	
	UNUSED(otf);

	
	IncCheckNesting(nestingLevel);

	
	posFormat = ReadInt16(in);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS [2] - Format = %d ", posFormat);
#endif 

	
	if(!ensureAvailableChars(ph, 2))
	{
		return 0;
	}

	nextGlyphID = (uint16)peekNextChar(ph);

	
	coverage = ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = getCoverageIndex(in, curGlyphID);

	if(coverageIndex != -1)
	{

		
		Seek_InputStream(in, selfOffset + 4);

		switch(posFormat)
		{

		case 1:
			{

				uint16 pairSetCount;
				
				uint32 pairSetOffset;
				uint16 pairValueCount;
				uint8 value1RecLength;
				uint8 value2RecLength;
				uint16 secondGlyph;
				register uint16 min = 0;
				register uint16 mid;
				register uint16 max;

				
				valueFormat1 = ReadInt16(in);
				valueFormat2 = ReadInt16(in);

				
				
				value1RecLength = getValueRecordLength(valueFormat1);
				value2RecLength = getValueRecordLength(valueFormat2);

				
				pairSetCount = ReadInt16(in);

				
				if(coverageIndex >= pairSetCount)
				{
					return 0;
				}

				
				Seek_InputStream(in, (selfOffset + 10) + (coverageIndex << 1));

				
				pairSetOffset = (uint32)(selfOffset + (uint16)(ReadInt16(in)));
				Seek_InputStream(in, pairSetOffset);

				
				pairValueCount = ReadInt16(in);

				
				
				max = pairValueCount;

				while(min < max)
				{
					mid = (uint16)((max + min) >> 1);

					
					Seek_InputStream(in, pairSetOffset + 2 + mid * (value1RecLength + value2RecLength + 2));

					
					secondGlyph = ReadInt16(in);

					if(nextGlyphID == secondGlyph)
					{
						ValueRecord valueRecord;

						
						if(valueFormat1 != 0)
						{
							
							getValueRecord(in, valueFormat1, &valueRecord);

							
							applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
											 , 1
#endif 
											 );

						}

						if(valueFormat2 != 0)
						{
							
							Seek_InputStream(in, pairSetOffset + 2 + mid * (value1RecLength + value2RecLength + 2) + 2 + value1RecLength);

							
							getValueRecord(in, valueFormat2, &valueRecord);

							
							if(valueFormat1 == 0)
							{
								
								moveFromCurPosition(ph,1);
							}

							
							applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
											 , 1
#endif 
											 );

						}

						return TRUE;

					}

					if(nextGlyphID > secondGlyph)
					{
						min = (uint16)(mid + 1);
					}
					else
					{
						max = mid;
					}

				}

			}

			break;

	case 2:
		{

			
			uint16 valueFormat1 = ReadInt16(in);
			uint16 valueFormat2 = ReadInt16(in);
			uint16 classDef1 = ReadInt16(in);
			uint16 classDef2 = ReadInt16(in);
			uint16 class1Count = ReadInt16(in);
			uint16 class2Count = ReadInt16(in);
			uint16 classIndex1;
			uint16 classIndex2;

			
			Seek_InputStream(in, selfOffset + classDef1);
			classIndex1 = getClassTypeFromIn(in, curGlyphID);

			Seek_InputStream(in, selfOffset + classDef2);
			classIndex2 = getClassTypeFromIn(in, nextGlyphID);

			
			if((classIndex1 < class1Count) && (classIndex2 < class2Count))
			{
				ValueRecord valueRecord;
				uint8 valueRecordSize;

				
				valueRecordSize = (uint8)(getValueRecordLength(valueFormat1) + getValueRecordLength(valueFormat2));

				
				Seek_InputStream(in, selfOffset + 16 + (classIndex1 * class2Count + classIndex2) * valueRecordSize);

				
				if(valueFormat1 != 0)
				{
				    
					getValueRecord(in, valueFormat1, &valueRecord);

					
					applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
									 , 1
#endif 
									 );

				}

				if(valueFormat2 != 0)
				{
					
					Seek_InputStream(in, selfOffset + 16 + ((classIndex1 * class2Count + classIndex2) * valueRecordSize) + getValueRecordLength(valueFormat1));

					
					getValueRecord(in, valueFormat2, &valueRecord);

					
					
					moveFromCurPosition(ph, 1);

					
					applyValueRecord(ph, &valueRecord, in
#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
									 , 1
#endif 
									 );

					
					
					

				}

				return 1;

			}
			else
			{
				return 0;
			}

		}

		}
    }

	return 0;

}



LLM_DEFINE_GPOS_LOOKUP(3)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 nextGlyphID = (uint16)peekNextChar(ph);

	
	uint16 coverage ;
	int coverageIndex;
	int nextCoverageIndex;

	
	UNUSED(otf);

	
	IncCheckNesting(nestingLevel);

	
#ifdef LLM_DEBUG_PRINT
	printf("GPOS [3] - Format = %d ", ReadInt16(in));
#else
	ReadInt16(in);
#endif 

	
	coverage = ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + coverage);
	coverageIndex = getCoverageIndex(in, curGlyphID);

	
	Seek_InputStream(in, selfOffset + coverage);
	nextCoverageIndex = getCoverageIndex(in, nextGlyphID);

	
	Seek_InputStream(in, selfOffset + 4);

	
	if((coverageIndex != -1) && (nextCoverageIndex != -1))
	{
		uint16 entryExitCount = ReadInt16(in);

		if((coverageIndex < entryExitCount) && (nextCoverageIndex < entryExitCount))
		{
			AnchorTable entryAnchorTable;
			AnchorTable exitAnchorTable;

			uint16 entryAnchor;
			uint16 exitAnchor;
			F16Dot16 entryX, entryY;
			F16Dot16 exitX, exitY;

			
			
			Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 2) + 2);
			exitAnchor = ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + 6 + (nextCoverageIndex << 2));
			entryAnchor = ReadInt16(in);

			
			if((exitAnchor != LLM_NULL_OFFSET) && (entryAnchor != LLM_NULL_OFFSET))
			{
				ReposData * reposData;

				
				Seek_InputStream(in, selfOffset + exitAnchor);
				
				getAnchorTable(in, &exitAnchorTable INCLUDE_ARG_GRACEFULLY(ph));

				
				Seek_InputStream(in, selfOffset + entryAnchor);
				
				getAnchorTable(in, &entryAnchorTable INCLUDE_ARG_GRACEFULLY(ph));

				
				

				
				applyAndGetAnchor(ph, &exitAnchorTable, curGlyphID, &exitX, &exitY, in);
				applyAndGetAnchor(ph, &entryAnchorTable, nextGlyphID, &entryX, &entryY, in);

				reposData = getCurReposData(ph);

				if(reposData != NULL)
				{
					
					
					reposData->xAdvance = entryX - exitX;
					reposData->yAdvance = entryY - exitY;

					reposData->isAbsolute = 1;

					
					setApplyAndMoveByNum (ph, 1);

					return TRUE;

				}

			}

		}

	}

	return FALSE;

}



LLM_DEFINE_GPOS_LOOKUP(4)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	LLMGid baseGlyphID = 0;

	
	uint16 markCoverage ;
	uint16 baseCoverage;
	int markCoverageIndex;
	int baseCoverageIndex;
	int numBack;

	
	IncCheckNesting(nestingLevel);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS [4] - Format = %d ", ReadInt16(in));
#else
	ReadInt16(in);
#endif 

	
	if( getClassType(otf, curGlyphID) != MarkClass)
	{
		return 0;
	}

	
	if(!ensureCoveredChars(ph, 1))
	{
		return 0;
	}

	
	markCoverage = ReadInt16(in);
	baseCoverage = ReadInt16(in);

	
	
	numBack = getLastClassTypeGlyph(ph, otf, &baseGlyphID, (ClassType)(BaseClass | LigatureClass | DefaultClass) );

	
#if 0
	if( (numBack != 1))
	{
		numBack = getLastClassTypeGlyph(ph, otf, &baseGlyphID, LigatureClass);
	}
	
	
	
	if( (numBack != 1))
	{
		numBack = getLastClassTypeGlyph(ph, otf, &baseGlyphID, DefaultClass);
	}
#endif 
	
	
	
	
	
	if((numBack == -1) )
	{
		return 0;
	}

	
	Seek_InputStream(in, selfOffset + markCoverage);
	markCoverageIndex = getCoverageIndex(in, curGlyphID);

	Seek_InputStream(in, selfOffset + baseCoverage);
	baseCoverageIndex = getCoverageIndex(in, baseGlyphID);

	
	if((markCoverageIndex != -1) && (baseCoverageIndex != -1))
	{
		uint16 markArrayOffset;
		uint16 baseArrayOffset;
		uint16 markCount;
		uint16 baseCount;
		uint16 classCount;
		uint16 markClass;
		uint16 markAnchorOffset;
		uint16 baseAnchorOffset;
		uint32 tempOffset;
		AnchorTable markAnchor;
		AnchorTable baseAnchor;
		F16Dot16 markX, markY;
		F16Dot16 baseX, baseY;
		ReposData * reposData;

		
		Seek_InputStream(in, selfOffset + 6);
		classCount = ReadInt16(in);
		markArrayOffset = ReadInt16(in);
		baseArrayOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + markArrayOffset);
		markCount = ReadInt16(in);

		
		if(markCoverageIndex >= markCount)
		{
			return 0;
		}

		
		tempOffset = selfOffset + markArrayOffset + 2 + (markCoverageIndex << 2);
		Seek_InputStream(in, tempOffset);

		markClass = ReadInt16(in);
		markAnchorOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + markArrayOffset + markAnchorOffset);
		getAnchorTable(in, &markAnchor INCLUDE_ARG_GRACEFULLY(ph));

		
		Seek_InputStream(in, selfOffset + baseArrayOffset);
		baseCount = ReadInt16(in);

		
		if(baseCoverageIndex >= baseCount )
		{
			return 0;
		}

		
		tempOffset =  (selfOffset + baseArrayOffset + 2) +
		              (baseCoverageIndex * (classCount << 1)) +
                      (markClass << 1);
		Seek_InputStream(in, tempOffset);

		
		baseAnchorOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + baseArrayOffset + baseAnchorOffset);
		getAnchorTable(in, &baseAnchor INCLUDE_ARG_GRACEFULLY(ph));

		
		applyAndGetAnchor(ph, &markAnchor, curGlyphID, &markX, &markY, in);
		applyAndGetAnchor(ph, &baseAnchor, baseGlyphID, &baseX, &baseY, in);

		reposData = getCurReposData(ph);

		
		
		reposData->xPos = baseX;
		reposData->yPos = baseY;

		
		reposData->xAdvance = markX;
		reposData->yAdvance = markY;

		
		
		reposData->glyphID = baseGlyphID;

		
		reposData->isAbsolute = 2;

		
		reposData->type = 1;

		
		setApplyAndMoveByNum (ph, 1);

		return 1;

	}

	return 0;

}



LLM_DEFINE_GPOS_LOOKUP(5)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	LLMGid ligaGlyphID ;

	
	uint16 markCoverage ;
	uint16 ligCoverage;
	int markCoverageIndex;
	int ligCoverageIndex;
	int numBack;

	
	IncCheckNesting(nestingLevel);

	
#ifdef LLM_DEBUG_PRINT
	printf("GPOS [5] - Format = %d ", ReadInt16(in));
#else
	ReadInt16(in);
#endif 

	
	if( getClassType(otf, curGlyphID) != MarkClass)
	{
		return 0;
	}

	
	if(!ensureCoveredChars(ph, 1))
	{
		return 0;
	}

	
	markCoverage = ReadInt16(in);
	ligCoverage = ReadInt16(in);

	
	numBack = getLastClassTypeGlyph(ph, otf, &ligaGlyphID, LigatureClass);

	
	if(numBack == -1)
	{
		return 0;
	}

	
	Seek_InputStream(in, selfOffset + markCoverage);
	markCoverageIndex = getCoverageIndex(in, curGlyphID);

	Seek_InputStream(in, selfOffset + ligCoverage);
	ligCoverageIndex = getCoverageIndex(in, ligaGlyphID);

	
	if((markCoverageIndex != -1) && (ligCoverageIndex != -1))
	{
		uint16 markArrayOffset;
		uint16 ligArrayOffset;
		uint16 markCount;
		uint16 ligCount;
		uint16 classCount;
		uint16 componentCount;
		uint16 markClass;
		uint16 markAnchorOffset;
		uint16 ligAnchorOffset = 0;
		uint16 classCount2;
		uint16 markClass2;
		uint32 tempOffset;
		uint32 ligAttachTable;
		AnchorTable markAnchor;
		AnchorTable ligaAnchor;
		F16Dot16 markX, markY;
		F16Dot16 ligaX, ligaY;
		int index;

		
		Seek_InputStream(in, selfOffset + 6);
		classCount = ReadInt16(in);
		markArrayOffset = ReadInt16(in);
		ligArrayOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + markArrayOffset);
		markCount = ReadInt16(in);

		
		if(markCoverageIndex >= markCount)
		{
			return 0;
		}

		
		tempOffset = selfOffset + markArrayOffset + 2 + (markCoverageIndex << 2);
		Seek_InputStream(in, tempOffset);

		markClass = ReadInt16(in);
		markAnchorOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + markArrayOffset + markAnchorOffset);
		getAnchorTable(in, &markAnchor INCLUDE_ARG_GRACEFULLY(ph));

		
		Seek_InputStream(in, selfOffset + ligArrayOffset);
		ligCount = ReadInt16(in);

		
		if(ligCoverageIndex >= ligCount)
		{
			return 0;
		}

		
		tempOffset =  (selfOffset + ligArrayOffset + 2) +
		              (ligCoverageIndex << 1);
		Seek_InputStream(in, tempOffset);

		
		ligAttachTable = selfOffset + ligArrayOffset + (uint16)ReadInt16(in);

		
		Seek_InputStream(in, ligAttachTable);

		
		componentCount = ReadInt16(in);

		
		classCount2 = (uint16)(classCount << 1);
		markClass2 = (uint16)(markClass << 1);

		
#ifdef ENABLE_BIDIR
		
		if(getCurBLevel(ph))
		{
			for(index = 0; index < componentCount; index ++)
			{

				
				Seek_InputStream(in, ligAttachTable + 2 + index * classCount2 + markClass2 );

				
				ligAnchorOffset = ReadInt16(in);

				if(ligAnchorOffset != LLM_NULL_OFFSET)
				{
					break;
				}

			}

		}
		else
#endif 
		{
			for(index = (componentCount - 1); index >= 0; index --)
			{

				
				Seek_InputStream(in, ligAttachTable + 2 + index * classCount2 + markClass2 );

				
				ligAnchorOffset = ReadInt16(in);

				if(ligAnchorOffset != LLM_NULL_OFFSET)
				{
					break;
				}

			}

		}

		if(index >= 0)
		{
			ReposData * reposData;

			
			Seek_InputStream(in, ligAttachTable + ligAnchorOffset);
			getAnchorTable(in, &ligaAnchor INCLUDE_ARG_GRACEFULLY(ph));

			
			applyAndGetAnchor(ph, &markAnchor, curGlyphID, &markX, &markY, in);
			applyAndGetAnchor(ph, &ligaAnchor, ligaGlyphID, &ligaX, &ligaY, in);

			reposData = getCurReposData(ph);

			
			reposData->xPos = ligaX - markX;
			reposData->yPos = ligaY - markY;
			reposData->xAdvance = 0;
			reposData->yAdvance = 0;

			
			
			reposData->glyphID = ligaGlyphID;

			reposData->isAbsolute = 1;

			
			reposData->type = 1;

			
			setApplyAndMoveByNum (ph, 1);

			return 1;

		}
		else
		{
			
			return 0;
		}


	}

	return FALSE;

}



LLM_DEFINE_GPOS_LOOKUP(6)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 curGlyphID = (uint16)getCurGlyph(ph);
	uint16 lastMarkID;

	
	uint16 mark1Coverage ;
	uint16 mark2Coverage;
	int mark1CoverageIndex;
	int mark2CoverageIndex;

	
	IncCheckNesting(nestingLevel);

	
#ifdef LLM_DEBUG_PRINT
	printf("GPOS [6] - Format = %d ", ReadInt16(in));
#else
	ReadInt16(in);
#endif 

	
	lastMarkID = (uint16)peekLastChar(ph);

	
	if(!ensureCoveredChars(ph, 1))
	{
		return 0;
	}

	
	if( (getClassType(otf, curGlyphID) != MarkClass) || (getClassType(otf, lastMarkID) != MarkClass))
	{
		return 0;
	}

	
	mark1Coverage = ReadInt16(in);
	mark2Coverage = ReadInt16(in);

	
	Seek_InputStream(in, selfOffset + mark1Coverage);
	mark1CoverageIndex = getCoverageIndex(in, curGlyphID);

	Seek_InputStream(in, selfOffset + mark2Coverage);
	mark2CoverageIndex = getCoverageIndex(in, lastMarkID);

	
	if((mark1CoverageIndex != -1) && (mark2CoverageIndex != -1))
	{
		uint16 mark1ArrayOffset;
		uint16 mark2ArrayOffset;
		uint16 mark1Count;
		uint16 mark2Count;
		uint16 classCount;
		uint16 mark1Class;
		uint16 mark1AnchorOffset;
		uint16 mark2AnchorOffset;
		AnchorTable mark1Anchor;
		AnchorTable mark2Anchor;
		F16Dot16 mark1X, mark1Y;
		F16Dot16 mark2X, mark2Y;
		ReposData * reposData;

		uint32 tempOffset;

		
		Seek_InputStream(in, selfOffset + 6);
		classCount = ReadInt16(in);
		mark1ArrayOffset = ReadInt16(in);
		mark2ArrayOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + mark1ArrayOffset);
		mark1Count = ReadInt16(in);

		
		if(mark1CoverageIndex >= mark1Count)
		{
			return 0;
		}

		
		tempOffset = selfOffset + mark1ArrayOffset + 2 + (mark1CoverageIndex << 2);
		Seek_InputStream(in, tempOffset);

		mark1Class = ReadInt16(in);
		mark1AnchorOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset+ mark1ArrayOffset + mark1AnchorOffset);
		getAnchorTable(in, &mark1Anchor INCLUDE_ARG_GRACEFULLY(ph));

		
		Seek_InputStream(in, selfOffset + mark2ArrayOffset);
		mark2Count = ReadInt16(in);

		
		if(mark2CoverageIndex >= mark2Count)
		{
			return 0;
		}

		
		tempOffset =  (selfOffset + mark2ArrayOffset + 2) +
		              (mark2CoverageIndex * (classCount << 1)) +
                      (mark1Class << 1);
		Seek_InputStream(in, tempOffset);

		
		mark2AnchorOffset = ReadInt16(in);

		
		Seek_InputStream(in, selfOffset + mark2ArrayOffset + mark2AnchorOffset);
		getAnchorTable(in, &mark2Anchor INCLUDE_ARG_GRACEFULLY(ph));

		
		applyAndGetAnchor(ph, &mark1Anchor, curGlyphID, &mark1X, &mark1Y, in);
		applyAndGetAnchor(ph, &mark2Anchor, lastMarkID, &mark2X, &mark2Y, in);

		reposData = getCurReposData(ph);

		
		reposData->xPos = mark2X - mark1X;
		reposData->yPos = mark2Y - mark1Y;
		reposData->xAdvance = 0;
		reposData->yAdvance = 0;

		
		
		reposData->glyphID = lastMarkID;

		reposData->isAbsolute = 1;
		
		
		reposData->type = 1;

		
		setApplyAndMoveByNum (ph, 1);

		return 1;

	}

	return FALSE;

}



LLM_DEFINE_GPOS_LOOKUP(7)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 posFormat = ReadInt16(in);
	uint16 coverage = 0;

	uint16 curGlyphID = (uint16)getCurGlyph(ph);

	int coverageIndex;

	
	IncCheckNesting(nestingLevel);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS [7] - Format = %d ", posFormat);
#endif 

	switch(posFormat)
	{

	case 1:
		{
			
			coverage = ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);
			coverageIndex = getCoverageIndex(in, curGlyphID);

			if(coverageIndex != -1)
			{
				uint16 posRuleSetCount;

				
				Seek_InputStream(in, selfOffset + 4);

				posRuleSetCount = ReadInt16(in);

				if(coverageIndex < posRuleSetCount)
				{

					
					uint32 posRuleSetOffset;
					uint16 posRuleCount;
					uint32 posRuleOffset;
					uint16 index;
					uint16 glyphCount;
					uint16 posCount;
					uint32 posLookupOffset;

					
					Seek_InputStream(in, selfOffset + 6 + (coverageIndex << 1));

					
					posRuleSetOffset = selfOffset + (uint16)ReadInt16(in);

					
					Seek_InputStream(in, posRuleSetOffset);

					
					posRuleCount = ReadInt16(in);

					
					for(index = 0; index < posRuleCount; index ++)
					{
						
						Seek_InputStream(in, posRuleSetOffset + 2 + (index << 1));

						posRuleOffset = ReadInt16(in);

						
						Seek_InputStream(in, posRuleSetOffset + posRuleOffset);

						
						glyphCount = ReadInt16(in);

						
						posCount = ReadInt16(in);

						
						posLookupOffset = (posRuleSetOffset + posRuleOffset) + 4 + ((glyphCount - 1) << 1);

						
						if(matchPattern(ph, otf, (uint16)(glyphCount - 1), in, *ph->gStart, *ph->gEnd) == 1)
						{
							
							uint16 sequenceIndex;
							uint16 lookupListIndex;
							uint16 oldPosition;

							
							for(index = 0; index < posCount; index ++)
							{
								
								Seek_InputStream(in, posLookupOffset + (index << 2));

								sequenceIndex = ReadInt16(in);
								lookupListIndex = ReadInt16(in);

								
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
				
				coverage = ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + coverage);
				coverageIndex = getCoverageIndex(in, curGlyphID);

				
				if(coverageIndex != -1)
				{

					
					uint16 classDef;

					
					
					uint16 sequenceIndex;
					uint16 lookupListIndex;
					uint16 index;
					uint16 index1;
					uint16 posClassSetCnt;
					uint16 classIndex;
					uint32 posClassSetOffset;
					uint32 posClassRuleOffset;

					
					uint16 posClassRuleCount;
					uint16 glyphCount;
					uint16 posCount;
					uint16 tempOffset;

					
					const GidListNode * glyphSeq = getCurGlyphSeq(ph);
					const GidListNode * origGlyphSeq = glyphSeq->next;

					
					Seek_InputStream(in, selfOffset + 4);

					
					classDef = ReadInt16(in);

					
					posClassSetCnt = ReadInt16(in);

					
					Seek_InputStream(in, selfOffset + classDef);
					classIndex = getClassTypeFromIn(in, glyphSeq->data.gid);

					
					if(classIndex >= posClassSetCnt)
					{
						return FALSE;
					}

					
					Seek_InputStream(in, selfOffset + 8  + (classIndex << 1) );

					
					posClassSetOffset = selfOffset + (uint16)ReadInt16(in);

					
					Seek_InputStream(in, posClassSetOffset);

					
					posClassRuleCount = ReadInt16(in);

					for(index = 0; index < posClassRuleCount; index ++)
					{
						Seek_InputStream(in, posClassSetOffset + 2 + (index << 1));

						
						tempOffset = ReadInt16(in);

						
						Seek_InputStream(in, posClassSetOffset + tempOffset);

						
						glyphCount = ReadInt16(in);

						if(ensureAvailableChars(ph, glyphCount) != 0)
						{

							
							posCount = ReadInt16(in);

							
							posClassRuleOffset = posClassSetOffset + tempOffset + 4;

							glyphSeq = origGlyphSeq;

							for(index1 = 1; index1 < glyphCount; index1 ++)
							{
								Seek_InputStream(in, posClassRuleOffset + ((index1 - 1) << 1));

								
								classIndex = ReadInt16(in);

								
								Seek_InputStream(in, selfOffset + classDef);

								
								
								if( getClassTypeFromIn(in, glyphSeq->data.gid) != classIndex)
								{
									break;
								};

								glyphSeq = glyphSeq->next;

							}

							
							if(index1 == glyphCount)
							{

								
								uint32 posLookupOffset = posClassRuleOffset + 2 * (glyphCount - 1);
								uint16 oldPosition;

								
								for(index1 = 0; index1 < posCount; index1 ++)
								{

									
									Seek_InputStream(in, posLookupOffset + (index1 << 2));

									
									sequenceIndex = ReadInt16(in);
									lookupListIndex = ReadInt16(in);

									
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

			break;


		case 3:
			{
				
				uint16 glyphCount = ReadInt16(in);

				
				if(ensureAvailableChars(ph, glyphCount) != 0)
				{

					
					uint16 posCount = ReadInt16(in);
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

						
						coverage = ReadInt16(in);

						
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

					for(index = 0; index < posCount; index++)
					{

						Seek_InputStream(in, tempOffset + (index << 2));

						
						sequenceIndex = ReadInt16(in);
						lookupListIndex = ReadInt16(in);

						
						oldPosition = getCurPosition(ph);

						
						moveFromCurPosition(ph, sequenceIndex);

						
						applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

						
						moveToIndex(ph, oldPosition);

					}

					
					moveFromCurPosition(ph, glyphCount);

					
					return TRUE;

				}

			}

			break;

	}

   	return FALSE;

}



LLM_DEFINE_GPOS_LOOKUP(8)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 posFormat = ReadInt16(in);
	uint16 coverage;

	uint16 curGlyphID = (uint16)getCurGlyph(ph);

	int coverageIndex;
	uint16 sequenceIndex;
	uint16 lookupListIndex;
	uint16 oldPosition;
	uint16 backtrackGlyphCount;
	uint16 inputGlyphCount;
	uint16 lookaheadGlyphCount;
	register uint16 index;
	uint16 posCount;
	uint32 tempOffset;

	
	IncCheckNesting(nestingLevel);

#ifdef LLM_DEBUG_PRINT
	printf("GPOS [8] - Format = %d ", posFormat);
#endif 

	switch(posFormat)
	{

	case 1:
		{

			
			coverage = ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);

			coverageIndex = getCoverageIndex(in, curGlyphID);

			if(coverageIndex != -1)
			{
				uint16 chainPosRuleSetCount;

				
				Seek_InputStream(in, selfOffset + 4);

				chainPosRuleSetCount = ReadInt16(in);

				
				if(coverageIndex < chainPosRuleSetCount)
				{

					
					uint32 chainPosRuleSetOffset = (coverageIndex << 1) + selfOffset;
					uint16 chainPosRuleCount;
					uint32 chainPosRuleOffset;

					
					Seek_InputStream(in, chainPosRuleSetOffset);

					
					chainPosRuleCount = ReadInt16(in);

					

					for(index = 0; index < chainPosRuleCount; index ++)
					{

						
						tempOffset = chainPosRuleSetOffset + (index << 1);
						Seek_InputStream(in, tempOffset);

						
						chainPosRuleOffset = ReadInt16(in);

						
						tempOffset += chainPosRuleOffset;
						Seek_InputStream(in, tempOffset);

						
						backtrackGlyphCount = ReadInt16(in);

						
						if(matchBackPattern(ph, backtrackGlyphCount, backtrackGlyphCount, in) == 0)
						{
							
							continue;
						}

						
						tempOffset += (2 + (backtrackGlyphCount << 1));
						Seek_InputStream(in, tempOffset);

						
						inputGlyphCount = ReadInt16(in);

						
						if(matchAheadPattern(ph, 1, inputGlyphCount - 1, in) == 0)
						{
							
							continue;
						}

						
						tempOffset += (2 + ((inputGlyphCount - 1) << 1));
						Seek_InputStream(in, tempOffset);

						
						lookaheadGlyphCount = ReadInt16(in);

						
						if(matchAheadPattern(ph, inputGlyphCount, lookaheadGlyphCount, in) == 0)
						{
							
							continue;
						}

						

						
						tempOffset += (2 + (lookaheadGlyphCount << 1));
						Seek_InputStream(in, tempOffset);

						
						posCount = ReadInt16(in);

						
						tempOffset += 2;

						
						for(index = 0; index < posCount; index ++)
						{

							
							Seek_InputStream(in, tempOffset + (index << 2));

							
							sequenceIndex = ReadInt16(in);
							lookupListIndex = ReadInt16(in);

							
							oldPosition = getCurPosition(ph);

							
							moveFromCurPosition(ph, sequenceIndex);

							
							applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

							
							moveToIndex(ph, oldPosition);

						}

						
						moveFromCurPosition(ph, inputGlyphCount);

						
						return TRUE;

					}

				}

			}

		}

		break;

	case 2:
		{
			
			coverage = ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + coverage);

			coverageIndex = getCoverageIndex(in, curGlyphID);

			
			if(coverageIndex != -1)
			{
				
				uint16 backtrackClassDef;
				uint16 inputClassDef;
				uint16 lookaheadClassDef;
				register uint16 index1;
				uint16 chainPosClassSetCnt;
				uint16 classIndex;
				uint16 chainPosClassSetOffset;
				uint32 chainPosClassRuleOffset;

				
				uint16 chainPosClassRuleCount;
				const GidListNode * glyphSeq = getCurGlyphSeq(ph);

				
				Seek_InputStream(in, selfOffset + 4);

				
				backtrackClassDef = ReadInt16(in);
				inputClassDef = ReadInt16(in);
				lookaheadClassDef = ReadInt16(in);

				
				
				Seek_InputStream(in, selfOffset + 10);

				
				chainPosClassSetCnt = ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + inputClassDef);
				classIndex = getClassTypeFromIn(in, glyphSeq->data.gid);

				
				if(classIndex >= chainPosClassSetCnt)
				{
					return FALSE;
				}

				
				Seek_InputStream(in, selfOffset + 12  + (classIndex << 1) );

				
				chainPosClassSetOffset = ReadInt16(in);

				
				Seek_InputStream(in, selfOffset + chainPosClassSetOffset);

				
				chainPosClassRuleCount = ReadInt16(in);

				for(index = 0; index < chainPosClassRuleCount; index ++)
				{
					
					tempOffset = selfOffset + chainPosClassSetOffset + 2 + (index << 1);
					Seek_InputStream(in, tempOffset);

					
					chainPosClassRuleOffset = ReadInt16(in);
					tempOffset = selfOffset + chainPosClassSetOffset + chainPosClassRuleOffset;
					Seek_InputStream(in, tempOffset);

					
					backtrackGlyphCount = ReadInt16(in);

					
					glyphSeq = getBackGlyphSeq(ph, backtrackGlyphCount, backtrackGlyphCount);

					if(glyphSeq == NULL)
					{
						continue;
					}

					for(index1 = 0; index1 < backtrackGlyphCount; index1 ++)
					{

						Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

						
						classIndex = ReadInt16(in);

						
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

					
					tempOffset += (2 + (backtrackGlyphCount << 1));
					Seek_InputStream(in, tempOffset);

					
					inputGlyphCount = ReadInt16(in);

					
					glyphSeq = getAheadGlyphSeq(ph, (uint16)1, (uint16)(inputGlyphCount - 1));

					if(glyphSeq == NULL)
					{
						continue;
					}

					for(index1 = 0; index1 < inputGlyphCount - 1; index1 ++)
					{

						Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

						
						classIndex = ReadInt16(in);

						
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


					
					tempOffset += (2 + ((inputGlyphCount - 1) << 1));
					Seek_InputStream(in, tempOffset);

					
					lookaheadGlyphCount = ReadInt16(in);

					
					glyphSeq = getAheadGlyphSeq(ph, inputGlyphCount, lookaheadGlyphCount );

					if(glyphSeq == NULL)
					{
						continue;
					}

					for(index1 = 0; index1 < lookaheadGlyphCount; index1 ++)
					{

						Seek_InputStream(in, tempOffset + 2 + (index1 << 1));

						
						classIndex = ReadInt16(in);

						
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

					

					
					tempOffset += (2 + (lookaheadGlyphCount << 1));
					Seek_InputStream(in, tempOffset);

					
					posCount = ReadInt16(in);

					
					tempOffset += 2;

					
					for(index = 0; index < posCount; index ++)
					{

						
						Seek_InputStream(in, tempOffset + (index << 2));

						
						sequenceIndex = ReadInt16(in);
						lookupListIndex = ReadInt16(in);

						
						oldPosition = getCurPosition(ph);

						
						moveFromCurPosition(ph, sequenceIndex);

						
						applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

						
						moveToIndex(ph, oldPosition);

					}

					
					moveFromCurPosition(ph, inputGlyphCount);

					
					return TRUE;

				}

            }

		}

		break;

	case 3:
		{
			const GidListNode * glyphSeq;

			
			backtrackGlyphCount = ReadInt16(in);

			
			glyphSeq = getBackGlyphSeq(ph, backtrackGlyphCount, backtrackGlyphCount);

			if(glyphSeq == NULL)
			{
				return FALSE;
			}

			
			tempOffset = selfOffset + 4;

			for(index = 0; index < backtrackGlyphCount; index ++)
			{
				Seek_InputStream(in, tempOffset + (index << 1));

				
				coverage = ReadInt16(in);
				Seek_InputStream(in, selfOffset + coverage);

				
				if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
				{
					return FALSE;
				}

				glyphSeq = glyphSeq->prev;

			}

			
			tempOffset += (backtrackGlyphCount << 1);
			Seek_InputStream(in, tempOffset);

			
			inputGlyphCount = ReadInt16(in);

			
			tempOffset += 2;

			
			glyphSeq = getAheadGlyphSeq(ph, 0, inputGlyphCount);

			if(glyphSeq == NULL)
			{
				return FALSE;
			}

			for(index = 0; index < inputGlyphCount; index ++)
			{
				Seek_InputStream(in, tempOffset + (index << 1));

				
				coverage = ReadInt16(in);
				Seek_InputStream(in, selfOffset + coverage);

				
				
				if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
				{
					return FALSE;
				}

				glyphSeq = glyphSeq->next;
				
				
				
				

			}

			
			tempOffset += (inputGlyphCount << 1);

			Seek_InputStream(in, tempOffset);

			
			lookaheadGlyphCount = ReadInt16(in);

			
			tempOffset += 2;

			
			glyphSeq = getAheadGlyphSeq(ph, inputGlyphCount, lookaheadGlyphCount);

			if(glyphSeq == NULL)
			{
				return FALSE;
			}

			for(index = 0; index < lookaheadGlyphCount; index ++)
			{
				Seek_InputStream(in, tempOffset + (index << 1));

				
				coverage = ReadInt16(in);
				Seek_InputStream(in, selfOffset + coverage);

				
				
				if(getCoverageIndex(in, glyphSeq->data.gid) == -1)
				{
					return FALSE;
				}

				glyphSeq = glyphSeq->next;
				
				
				
				


			}

			
			tempOffset += (lookaheadGlyphCount << 1);
			Seek_InputStream(in, tempOffset);

			
			posCount = ReadInt16(in);

			
			tempOffset += 2;

			
			for(index = 0; index < posCount; index ++)
			{

				
				Seek_InputStream(in, tempOffset + (index << 2));

				
				sequenceIndex = ReadInt16(in);
				lookupListIndex = ReadInt16(in);

				
				oldPosition = getCurPosition(ph);

				
				moveFromCurPosition(ph, sequenceIndex);

				
				applyLookupListFromIndex(otf, ph, lookupListIndex, nestingLevel);

				
				moveToIndex(ph, oldPosition);

			}

			
			moveFromCurPosition(ph, inputGlyphCount);

			
			return TRUE;

		}

	}

	return FALSE;

}



LLM_DEFINE_GPOS_LOOKUP(9)
{
	
	uint32 selfOffset = Tell_InputStream(in);

	
	uint16 posFormat = ReadInt16(in);
	uint16 extensionLookupType;
	
	uint32 extensionOffset;

	
	IncCheckNesting(nestingLevel);

#ifdef LLM_DEBUG_PRINT
	printf("Apply Lookup 9: Offset %u PosFormat %d  ", selfOffset, posFormat );
#endif 

	
	IncCheckNesting(nestingLevel);

	
	if(posFormat == 1)
	{
		
		extensionLookupType = ReadInt16(in);

		
		if((extensionLookupType >= 1) && (extensionLookupType <= 8) &&
			(extensionLookupType != 9))
		{

			
			extensionOffset = ReadInt32(in);

			
			Seek_InputStream(in, selfOffset + extensionOffset);

			
			LLM_OTF_CALL_GPOS_LOOKUP(extensionLookupType, otf, in, ph, nestingLevel);

		}

	}

	return TRUE;

}

#endif 
#endif 



