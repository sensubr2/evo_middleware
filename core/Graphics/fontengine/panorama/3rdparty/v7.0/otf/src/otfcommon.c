/*
 * otfcommon.c
 * $Header: /home/archive/Panorama/layout/otf/src/otfcommon.c,v 1.31 2012/02/09 14:21:47 manish Exp $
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
#include LLM_OTFCOMMON_HEADER
#include LLM_GSUBPOS_HEADER
#include LLM_VALGSUBPOS_HEADER
#include FF_T2K_HEADER
#include LLM_GDEF_HEADER
#ifndef ENABLE_OPENTYPE_SUPPORT
#include LLM_JSTF_HEADER
#include LLM_BASE_HEADER
#endif 

#ifdef ENABLE_EXTENDED_BDF
#include FF_BDF_HEADER
#endif 


#if defined(ENABLE_LLE) && defined(ENABLE_OTF)

#if defined(ENABLE_OTF_GSUB) || defined (ENABLE_OTF_GPOS)
static gsubposClass *
New_gsubClass( tsiMemObject *mem, InputStream *in );
#endif 

#ifdef ENABLE_OTF_GDEF
static gdefClass *
New_gdefClass( tsiMemObject *mem, InputStream *in );
#endif 

#ifdef ENABLE_OTF_JSTF
static jstfClass *
New_jstfClass( tsiMemObject *mem, InputStream *in );
#endif 

#ifdef ENABLE_OTF_BASE
static baseClass *
New_baseClass ( tsiMemObject *mem, InputStream *in );
#endif 



void LoadOTFTables ( otfClass *otf , sfntClass *font, void * ph)
{
#ifdef ENABLE_EXTENDED_BDF
	bdfOTF * bdfObj = NULL;
#endif 

	InputStream * stream;
	sfnt_DirectoryEntry *dirEntry = NULL;
#ifdef ENABLE_NON_RAM_STREAM
	int errCode = 0;
	uint8 * buffer;
#endif 

#ifdef ENABLE_EXTENDED_BDF
	if(font->bdf != NULL)
	{
		bdfObj = font->bdf->bdfOTFObj;
	}
#endif 

#ifdef ENABLE_OTF_GSUB
	if ((otf->LLM_GET_GSUB == NULL) &&
		( 
#ifdef ENABLE_EXTENDED_BDF
		( ((bdfObj != NULL) && (bdfObj->gsubLength != 0)) ) || 
		( (font->offsetTable0 != NULL) && (dirEntry = GetTableDirEntry_sfntClass( font, tag_GSUB )) != NULL))
#else
		(dirEntry = GetTableDirEntry_sfntClass( font, tag_GSUB )) != NULL)
#endif 
		)
	{
#ifdef ENABLE_NON_RAM_STREAM
		buffer = NULL;

		if(font->in->ReadToRamFunc != NULL)
		{
			buffer = (uint8*) tsi_AllocMem(otf->mem, dirEntry->length);
			
			Seek_InputStream(font->in, dirEntry->offset);
			ReadSegment(font->in, buffer, dirEntry->length);
			
			stream = New_InputStream(otf->mem, buffer, dirEntry->length, &errCode);
		}
		else
#endif 
#ifdef ENABLE_EXTENDED_BDF
		if((bdfObj != NULL) && (bdfObj->gsubLength != 0))
		{
			stream = New_InputStream2( otf->mem, font->in, bdfObj->gsubOffset, bdfObj->gsubLength, 0, NULL );
		}
		else
#endif 
		{
			
			stream = New_InputStream2( otf->mem, font->in, dirEntry->offset, dirEntry->length, 0, NULL );
		}

		
		otf->LLM_GET_GSUB = New_gsubClass(otf->mem, stream);

#ifdef ENABLE_NON_RAM_STREAM		
		if(buffer != NULL)
		{
			
			otf->LLM_GET_GSUB->in = stream;
		}
		else
		{			
			otf->LLM_GET_GSUB->in = font->in;
			
#endif 
			
			
			Delete_InputStream (stream, NULL);

#ifdef ENABLE_NON_RAM_STREAM
		}
#endif 
		
		
		if((otf->LLM_GET_GSUB == NULL)
#ifdef ENABLE_OTF_VALIDATION
			|| (!validateGSUB(otf, (PlaceHolder *)ph))
#endif 
			)
		{
#ifdef LLM_DEBUG_PRINT
			printf("\nERROR #0003: GSUB not valid. Deleting the struct. GSUB won't be applicable\n");
#endif 
			deleteGSUB(otf);
			otf->LLM_GET_GSUB = NULL;

		}
		else
		{
		   
			loadGSUB(otf INCLUDE_ARG_GRACEFULLY(ph));
		}

	}
#endif 

#ifdef ENABLE_OTF_GPOS
	
	if ((otf->LLM_GET_GPOS == NULL) &&
		( 
#ifdef ENABLE_EXTENDED_BDF
		( ((bdfObj != NULL) && (bdfObj->gposLength != 0)) ) ||
		((font->offsetTable0 != NULL) && (dirEntry = GetTableDirEntry_sfntClass( font, tag_GPOS )) != NULL))
#else
		(dirEntry = GetTableDirEntry_sfntClass( font, tag_GPOS )) != NULL)
#endif 
		)
	{
#ifdef ENABLE_NON_RAM_STREAM
		buffer = NULL;

		if(font->in->ReadToRamFunc != NULL)
		{
			buffer = (uint8*) tsi_AllocMem(otf->mem, dirEntry->length);
			
			Seek_InputStream(font->in, dirEntry->offset);
			ReadSegment(font->in, buffer, dirEntry->length);
			
			stream = New_InputStream(otf->mem, buffer, dirEntry->length, &errCode);
		}
		else
#endif 
		
#ifdef ENABLE_EXTENDED_BDF
		if((bdfObj != NULL) && (bdfObj->gposLength != 0))
		{
			stream = New_InputStream2( otf->mem, font->in, bdfObj->gposOffset, bdfObj->gposLength, 0, NULL );
		}
		else
#endif 
		{
			
			stream = New_InputStream2( otf->mem, font->in, dirEntry->offset, dirEntry->length, 0, NULL );
		}

		
		otf->LLM_GET_GPOS = New_gsubClass(otf->mem, stream);

#ifdef ENABLE_NON_RAM_STREAM		
		if(buffer != NULL)
		{
			
			otf->LLM_GET_GPOS->in = stream;
		}
		else
		{
			otf->LLM_GET_GPOS->in = font->in;
#endif 
			
			
			Delete_InputStream (stream, NULL);

#ifdef ENABLE_NON_RAM_STREAM		
		}
#endif 
		
		
		if((otf->LLM_GET_GPOS == NULL)
#ifdef ENABLE_OTF_VALIDATION
			|| (!validateGPOS(otf, (PlaceHolder *)ph))
#endif 
			)
		{
#ifdef LLM_DEBUG_PRINT
			printf("\nERROR #0002: GPOS not valid. Deleting the struct. GPOS won't be applicable\n");
#endif 
			deleteGPOS(otf);
			otf->LLM_GET_GPOS = NULL;
		}
		else
		{

		   
			loadGPOS(otf INCLUDE_ARG_GRACEFULLY(ph));

		}

	}
#endif 

#ifdef ENABLE_OTF_GDEF
	
	if ((otf->gdef == NULL) &&
		(
#ifdef ENABLE_EXTENDED_BDF
		( ((bdfObj != NULL) && (bdfObj->gdefLength != 0)) ) ||
		( (font->offsetTable0 != NULL) && (dirEntry = GetTableDirEntry_sfntClass( font, tag_GDEF )) != NULL ))
#else
		(dirEntry = GetTableDirEntry_sfntClass( font, tag_GDEF )) != NULL )
#endif 
		)
	{
#ifdef ENABLE_NON_RAM_STREAM
		buffer = NULL;

		if(font->in->ReadToRamFunc != NULL)
		{
			buffer = (uint8*) tsi_AllocMem(otf->mem, dirEntry->length);
			
			Seek_InputStream(font->in, dirEntry->offset);
			ReadSegment(font->in, buffer, dirEntry->length);
			
			stream = New_InputStream(otf->mem, buffer, dirEntry->length, &errCode);
		}
		else
#endif 
#ifdef ENABLE_EXTENDED_BDF
			if((bdfObj != NULL) && (bdfObj->gdefLength != 0))
			{
				stream = New_InputStream2( otf->mem, font->in, bdfObj->gdefOffset, bdfObj->gdefLength, 0, NULL );
			}
			else
#endif 
		{
			
			stream = New_InputStream2( otf->mem, font->in, dirEntry->offset, dirEntry->length, 0, NULL );
		}

		
		otf->gdef = New_gdefClass(otf->mem, stream);

#ifdef ENABLE_NON_RAM_STREAM
		if(buffer != NULL)
		{
			
			otf->gdef->in = stream;
		}
		else
#endif 
		{		
			
			Delete_InputStream (stream, NULL);
		}

		
		

		
		loadGDEF(otf);

	}
#endif 

#ifdef ENABLE_OTF_JSTF

	
	if ((otf->jstf == NULL) &&
		(dirEntry = GetTableDirEntry_sfntClass( font, tag_JSTF )))
	{

		
		stream = New_InputStream2( otf->mem, font->in, dirEntry->offset, dirEntry->length, 0, NULL );

		
		otf->jstf = New_jstfClass(otf->mem, stream);

		
		Delete_InputStream (stream, NULL);

		
		

		
		loadJSTF(otf);

	}
#endif 

#ifdef ENABLE_OTF_BASE

	
	if ((otf->base == NULL) &&
		(dirEntry = GetTableDirEntry_sfntClass( font, tag_BASE )))
	{

		
		stream = New_InputStream2( otf->mem, font->in, dirEntry->offset, dirEntry->length, 0, NULL );

		
		otf->base = New_baseClass(otf->mem, stream);

		
		Delete_InputStream (stream, NULL);

		
		

		
		loadBASE(otf);

	}
#endif 


}



void
DeleteOTFTables ( otfClass *otf )
{

	if(otf == NULL)
	{
		return;
	}

#ifdef ENABLE_OTF_GSUB
	
	if(otf->LLM_GET_GSUB != NULL)
	{
		deleteGSUB(otf);
		otf->LLM_GET_GSUB = NULL;
	}
#endif 

#ifdef ENABLE_OTF_GPOS
	
	if(otf->LLM_GET_GPOS != NULL)
	{
		deleteGPOS(otf);
		otf->LLM_GET_GPOS = NULL;
	}
#endif 

#ifdef ENABLE_OTF_GDEF
	
	if(otf->gdef != NULL)
	{
		deleteGDEF(otf);
		otf->gdef = NULL;
	}
#endif 

#ifdef ENABLE_OTF_JSTF
	
	if(otf->jstf != NULL)
	{
		deleteJSTF(otf);
		otf->jstf = NULL;
	}
#endif 

#ifdef ENABLE_OTF_BASE
	
	if(otf->base != NULL)
	{
		deleteBASE(otf);
		otf->base = NULL;
	}
#endif 

}


otfClass *
CreateOtfClass ( tsiMemObject *mem, InputStream *in INCLUDE_ARG_GRACEFULLY(void * ph) )
{
	register otfClass *otf ;
	int errCode = 0;

	otf = (otfClass *) tsi_AllocMem( mem, sizeof( otfClass ) );

#ifdef ENABLE_OTF_GDEF
	
	otf->gdef = NULL;
#endif 

#ifdef ENABLE_OTF_GPOS
	otf->LLM_GET_GPOS = NULL;
#endif 

#ifdef ENABLE_OTF_GSUB
	otf->LLM_GET_GSUB = NULL;

#ifdef ENABLE_ALTGLYPH_CALLBACK
	otf->altCallback = NULL;
#endif 

#endif 

#ifdef ENABLE_OTF_JSTF
	otf->jstf = NULL;
#endif 

#ifdef ENABLE_OTF_BASE
	otf->base = NULL;
#endif 

	

	
	otf->mem = tsi_NewMemhandler( &errCode );
	ZERO_ERROR_ASSERT(errCode, ((PlaceHolder*)ph)->llmEnv);

	otf->in = in;

	return otf;

}


void
DeleteOtfClass ( otfClass * otf, tsiMemObject *mem)
{

	if((otf != NULL) && (mem != NULL))
	{
#ifdef ENABLE_OTF_GDEF
		
		otf->gdef = NULL;
#endif 

#ifdef ENABLE_OTF_GPOS
		otf->LLM_GET_GPOS = NULL;
#endif 

#ifdef ENABLE_OTF_GSUB
		otf->LLM_GET_GSUB = NULL;
#endif 

#ifdef ENABLE_OTF_JSTF
		otf->jstf = NULL;
#endif 

#ifdef ENABLE_OTF_BASE
		otf->base = NULL;
#endif 

#ifdef ENABLE_OTF_GSUB
#ifdef ENABLE_ALTGLYPH_CALLBACK
		if(otf->altCallback != NULL)
		{
			tsi_DeAllocMem(otf->mem, otf->altCallback);
			otf->altCallback = NULL;
		}
#endif 
#endif 

		
		
		tsi_DeleteMemhandler(otf->mem);

		
		tsi_DeAllocMem(mem, otf);

	}


}

#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

static gsubposClass *
New_gsubClass( tsiMemObject *mem, InputStream *in )
{
	uint32 version;
	
	uint32 selfOffset = in->pos;

	register gsubposClass *t ;

	
	version = ReadInt32(in);

	
	if(version != 0x00010000UL)
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0004: Version Mismatch. No Mem Allocation\n");
#endif 
		return NULL;

	}

	t = (gsubposClass *) tsi_AllocMem( mem, sizeof( gsubposClass ) );

	
	t->selfOffset = selfOffset;

	
	t->scriptListOffset = (uint16)ReadInt16(in);
	t->featureListOffset = (uint16)ReadInt16(in);
	t->lookupListOffset = (uint16)ReadInt16(in);

	t->featureList = NULL;
	t->lookupList = NULL;
	t->scriptList = NULL;
	t->lookupIn = NULL;

	t->aciveScript = NULL;
	t->activeLang = NULL;

	return t;

}
#endif 


#ifdef ENABLE_OTF_GDEF

static gdefClass *
New_gdefClass( tsiMemObject *mem, InputStream *in )
{
	uint32 version;
	
	uint32 selfOffset = in->pos;

	register gdefClass *t ;

	
	version = ReadInt32(in);

	
	if(version != 0x00010000UL)
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0006: Version Mismatch. No Mem Allocation\n");
#endif 
		return NULL;

	}

	t = (gdefClass *) tsi_AllocMem( mem, sizeof( gdefClass ) );

	
	t->selfOffset = selfOffset;

	
	t->glyphClassDef = (uint16)ReadInt16(in);
	t->attachList = (uint16)ReadInt16(in);
	t->ligCaretList = (uint16)ReadInt16(in);
	t->markAttachClassDef = (uint16)ReadInt16(in);

	
	t->in = NULL;

	return t;

}
#endif 

#ifdef ENABLE_OTF_JSTF

static jstfClass *
New_jstfClass( tsiMemObject *mem, InputStream *in )
{
	uint32 version;
	
	uint32 selfOffset = in->pos;

	register jstfClass *t ;

	
	version = ReadInt32(in);

	
	if(version != 0x00010000UL)
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0008: Version Mismatch. No Mem Allocation\n");
#endif 
		return NULL;

	}

	t = (jstfClass *) tsi_AllocMem( mem, sizeof( jstfClass ) );

	
	t->selfOffset = selfOffset;

	
	t->in = NULL;

	return t;

}
#endif 

#ifdef ENABLE_OTF_BASE

static baseClass *
New_baseClass ( tsiMemObject *mem, InputStream *in )
{
	uint32 version;
	
	uint32 selfOffset = in->pos;

	register baseClass *t ;

	
	version = ReadInt32(in);

	
	if(version != 0x00010000UL)
	{
#ifdef LLM_DEBUG_PRINT
		printf("\nERROR #0010: Version Mismatch. No Mem Allocation\n");
#endif 
		return NULL;

	}

	t = (baseClass *) tsi_AllocMem( mem, sizeof( baseClass ) );

	
	t->selfOffset = selfOffset;

	
	t->horizAxis = NULL;
	t->vertAxis = NULL;
	t->in = NULL;

	return t;

}

#endif 

uint8
getValueRecordLength(uint16 valueFormat)
{
	uint8 size = 0;

	if(hasXPlacement(valueFormat))
	{
		size += 2;
	}

	if(hasYPlacement(valueFormat))
	{
		size += 2;
	}

	if(hasXAdvance(valueFormat))
	{
		size += 2;
	}

	if(hasYAdvance(valueFormat))
	{
		size += 2;
	}

	if(hasXPlaDevice(valueFormat))
	{
		size += 2;
	}

	if(hasYPlaDevice(valueFormat))
	{
		size += 2;
	}

	if(hasXAdvDevice(valueFormat))
	{
		size += 2;
	}

	if(hasYAdvDevice(valueFormat))
	{
		size += 2;
	}

	
	return size;

}


int
getAnchorTable(InputStream * in, AnchorTable *anchorTable INCLUDE_ARG_GRACEFULLY(void * ph))
{

	
	validAssert(((in->pos + 6) < in->maxPos), LLM_ERR_INTERNAL_OTF, ((PlaceHolder*)ph)->llmEnv);

	
	anchorTable->selfOffset = Tell_InputStream(in);

	
	anchorTable->format = (uint16)ReadInt16(in);

	
	anchorTable->xCoordinate = (int16)ReadInt16(in);
	anchorTable->yCoordinate = (int16)ReadInt16(in);

	
	if(anchorTable->format == 2)
	{
		
		validAssert(((in->pos + 2) < in->maxPos), LLM_ERR_INTERNAL_OTF, ((PlaceHolder*)ph)->llmEnv);

		
		anchorTable->component1 = (uint16)ReadInt16(in);
	}
	else if(anchorTable->format == 3)
	{
		
		validAssert(((in->pos + 4) < in->maxPos), LLM_ERR_INTERNAL_OTF, ((PlaceHolder*)ph)->llmEnv);

		
		anchorTable->component1 = (uint16)ReadInt16(in);
		anchorTable->component2 = (uint16)ReadInt16(in);

	}

	return 1;

}


int
getValueRecord(InputStream * in, uint16 valueFormat, ValueRecord *valueRecord)
{
	
	CLIENT_MEMSET(valueRecord, 0, sizeof(ValueRecord));

	
	valueRecord->selfOffset = Tell_InputStream(in);

	
	valueRecord->valueFormat = valueFormat;

	if(hasXPlacement(valueFormat))
	{
		valueRecord->xPlacement = ReadInt16(in);
	}

	if(hasYPlacement(valueFormat))
	{
		valueRecord->yPlacement = ReadInt16(in);
	}

	if(hasXAdvance(valueFormat))
	{
		valueRecord->xAdvance = ReadInt16(in);
	}

	if(hasYAdvance(valueFormat))
	{
		valueRecord->yAdvance = ReadInt16(in);
	}

	if(hasXPlaDevice(valueFormat))
	{
		valueRecord->xPlaDevice = ReadInt16(in);
	}

	if(hasYPlaDevice(valueFormat))
	{
		valueRecord->yPlaDevice = ReadInt16(in);
	}

	if(hasXAdvDevice(valueFormat))
	{
		valueRecord->xAdvDevice = ReadInt16(in);
	}

	if(hasYAdvDevice(valueFormat))
	{
		valueRecord->yAdvDevice = ReadInt16(in);
	}

#if (defined ENABLE_NATIVE_OTF) && (defined ENABLE_SMARTSCALE)
	
	if(hasHFactor(valueFormat))
	{
		valueRecord->htFactor = (uint16)ReadInt16(in);
	}
#endif 

	return 1;

}


int
getDeviceValue (InputStream *in, int32 ppemSize, int16 *value)
{
	uint16 startSize = (uint16)ReadInt16(in);
	uint16 endSize = (uint16)ReadInt16(in);
	register uint16 format = (uint16)ReadInt16(in);

	
	if(( format   >= 1        ) && ( format   <= 3      ) &&
	   ( ppemSize >= startSize) && ( ppemSize <= endSize))
	{
		uint32 offset = Tell_InputStream(in);
		
		register uint16 index = (uint16)(ppemSize - startSize);
		register uint16 elem;
		
		uint16 mask = (uint16)(0xFFFF >> (16 - (1 << format)));

		
		Seek_InputStream(in, offset + (index >> (4 - format)));

		
		elem = (uint16)ReadInt16(in);

		

		elem = (uint16)(elem >> (16 - (( index % ( 1 << (4 - format) ) + 1) << format )));
		*value = (int16)(elem & mask);

		
		if( *value >= ((mask + 1) >> 1))
		{
			*value = (int16)(*value - (mask + 1));
		}

		
		return 1;

	}
	else
	{
		return 0;
	}

}


#ifdef ENABLE_OTF_JSTF
void
backupEnableFlags(otfClass * otf, uint8 isGSUB)
{
	gsubposClass * gsubpos;
	register LangSysRecord * activeLang ;
	register FeatureList *featureList ;
	register uint16 index;

#ifdef ENABLE_OTF_GSUB
	if(isGSUB == 1)
	{
		gsubpos = otf->gsubpos[LLM_GSUB_INDEX];
	}
	else
#endif 
#ifdef ENABLE_OTF_GPOS
	{
		gsubpos = otf->gsubpos[LLM_GPOS_INDEX];
	}
#elif defined(ENABLE_OTF_GSUB)
	{;}
#endif 

	
	if(gsubpos == NULL)
	{
		return;
	}

	
	activeLang = gsubpos->activeLang;
	featureList = gsubpos->featureList;

	for(index = 0; index < activeLang->featureCount; index++)
	{
		
		featureList->featureRecord[activeLang->featureIndex[index]].isAppliedBack =
			featureList->featureRecord[activeLang->featureIndex[index]].isApplied;
	}

}


void
restoreEnableFlags(otfClass * otf, uint8 isGSUB)
{

	gsubposClass * gsubpos;
	register LangSysRecord * activeLang ;
	register FeatureList *featureList ;
	register uint16 index;

#ifdef ENABLE_OTF_GSUB
	if(isGSUB == 1)
	{
		gsubpos = otf->gsubpos[LLM_GSUB_INDEX];
	}
	else
#endif 
#ifdef ENABLE_OTF_GPOS
	{
		gsubpos = otf->gsubpos[LLM_GPOS_INDEX];
	}
#elif defined(ENABLE_OTF_GSUB)
	{;}
#endif 

	
	if(gsubpos == NULL)
	{
		return;
	}

	
	activeLang = gsubpos->activeLang;
	featureList = gsubpos->featureList;

	for(index = 0; index < activeLang->featureCount; index++)
	{
		
		featureList->featureRecord[activeLang->featureIndex[index]].isApplied =
			featureList->featureRecord[activeLang->featureIndex[index]].isAppliedBack;
	}

}
#endif 

#ifdef ENABLE_SHAPING

const LangSysRecord *
getLangSysRecord ( const otfClass * otf, uint32 scriptTag, uint32 langTag, uint8 isGSUB INCLUDE_ARG_GRACEFULLY(void * ph))
{
	register ScriptTable * sArray = NULL;

	LLM_CLIENT_ASSERT((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INTERNAL_GET_LANGSYS_REC, ((PlaceHolder *)ph)->llmEnv);

	if(otf->gsubpos[isGSUB] != NULL)
	{
		LLM_CLIENT_ASSERT((otf->gsubpos[isGSUB]->scriptList != NULL), LLM_ERR_INTERNAL_GET_LANGSYS_REC, ((PlaceHolder *)ph)->llmEnv);
		sArray = otf->gsubpos[isGSUB]->scriptList->scriptTable;
	}

	if(sArray != NULL)
	{
		
		register uint16 start = 0;
		register uint16 end = otf->gsubpos[isGSUB]->scriptList->scriptCount;
		
		

		while(start < end)
		{
			if((sArray[start].scriptTag != NULL) && (sArray[start].scriptTag->tag == scriptTag))
			{
				if(langTag == 0x64666c74 )
				{
					return &(sArray[start].defaultLangSys);
				}
				else
				{
					LangSysRecord * langRecord = NULL;
					LangSysRecord * langArray;

					sArray = sArray + start;

					
					start = 0;
					end = sArray->langSysCount;
					langArray = sArray->langSysRecord;

					while(start < end)
					{
						if((langArray[start].languageTag != NULL) && (langArray[start].languageTag->tag == langTag))
						{
							langRecord = &langArray[start];
							break;
						}

						start ++;

					}

					if(langRecord == NULL)
					{
						langRecord = &sArray->defaultLangSys;
					}

					return langRecord;
				}
			}

			start ++;

		}
	}

	return NULL;

}

const FeatureRecord *
getFeatureRecord ( otfClass * otf, const LangSysRecord * langRecord, uint32 tag, uint8 isGSUB INCLUDE_ARG_GRACEFULLY(void * ph))
{
	LLM_CLIENT_ASSERT((isGSUB < LLM_GSUB_GPOS_MAX_INDEX), LLM_ERR_INTERNAL_GET_FTR_REC, ((PlaceHolder *)ph)->llmEnv);

	if(otf->gsubpos[isGSUB] != NULL)
	{
		
		register uint16 start = 0;
		register uint16 end = langRecord->featureCount;
		register FeatureRecord ** featureRecords = langRecord->featureRecords;
		register uint16 mid;
		register uint32 newTag;

		while(start < end)
		{
			mid = (uint16)((start + end) >> 1);
			newTag = featureRecords[mid]->featureTag->tag;

			if(tag == newTag)
			{
				return featureRecords[mid];
			}
			else if(tag < newTag)
			{
				end = mid;
			}
			else
			{
				start = (uint16)(mid + 1);
			}
		}

	}

	return NULL;

}
#endif 

void
llm_Error( LLMEnv *t, int errcode )
{
	
	
	{
#ifdef ENABLE_GRACEFUL_HANDLING
		t->numAPIs = 0;
#endif 
		CLIENT_LONGJMP( t->jmpBuf, errcode );
	}
}

#ifdef ENABLE_CHECK_TAG_CASE

uint32
LLM_getNormalizedTag(uint32 tag)
{
	uint32 normTag = 0;
	uint8 value;
	register int32 numShift = 24;

	for(;numShift >= 0;)
	{
		value = (uint8)((tag >> numShift) & 0xFF);

		if((value >= 0x41) && (value <= 0x5A))
		{
			value = (uint8)(value + 0x20);
		}

		normTag |= ((uint32)value) << numShift;

		numShift = numShift - 8;
	}

	return normTag;

}

uint32
LLM_getNormalizedTagToCaps(uint32 tag)
{
	uint32 normTag = 0;
	uint8 value;
	register int32 numShift = 24;

	for(;numShift >= 0;)
	{
		value = (uint8)((tag >> numShift) & 0xFF);

		if((value >= 0x61) && (value <= 0x7A))
		{
			value = (uint8)(value - 0x20);
		}

		normTag |= ((uint32)value) << numShift;

		numShift = numShift - 8;
	}

	return normTag;

}

#endif 



#endif 



