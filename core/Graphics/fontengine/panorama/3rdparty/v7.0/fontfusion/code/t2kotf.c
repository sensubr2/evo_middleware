/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2kotf.c,v 1.4 2012/01/19 16:44:42 sflynn Exp $

 * t2kotf.c
 * Font Fusion Copyright (c) 2009-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Lokesh Joshi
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

#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#ifdef ENABLE_OPENTYPE_SUPPORT

#include FF_SYSHEAD_HEADER
#include FF_FORK_HEADER
#include FF_T2K_HEADER
#include FF_T2KOTF_HEADER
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
#include LLM_OTFFEATURE_HEADER
#include LLM_GSUBPOS_HEADER

#define PLACER_CAST(__p) (PlaceHolder *)(__p)
#define OTFCLASS_CAST(__o) (otfClass *)(__o)
#define MEMMAN_CAST(__m) (LLMMemMan *)(__m)
#define GID_CAST(__g) (GidListNode *)(__g)
#define UNI_CAST(__g) (UniListNode *)(__g)

t2kotfClass * New_t2kotfClass( tsiMemObject *mem, InputStream * in, void * font)
{
	t2kotfClass * t2kotf = NULL;
	otfClass * otf;
	PlaceHolder *placer = (PlaceHolder *)tsi_AllocMem(mem, sizeof(PlaceHolder));
	otf = CreateOtfClass(mem, in);
	LoadOTFTables(otf, (sfntClass *)font, placer);
	
	if(
#ifdef ENABLE_OTF_GSUB
	   NULL != otf->LLM_GET_GSUB
#else
	   NULL != otf->LLM_GET_GPOS
#endif 
	   )
	{		
		t2kotf = (t2kotfClass *)tsi_AllocMem(mem, sizeof(t2kotfClass));
		
		t2kotf->mem = mem;
		
		t2kotf->gidListMemMan  = createMemMan(mem, sizeof(GidListNode), 8);
		t2kotf->uniListMemMan  = createMemMan(mem, sizeof(UniListNode), 8);
		t2kotf->reposMemMan = createMemMan(mem, sizeof(ReposData), 4);
		t2kotf->otf = otf;
		t2kotf->placer = placer;

		placer->llManager = t2kotf;
		placer->llmEnv = NULL;
		
		placer->gListMan = MEMMAN_CAST(t2kotf->gidListMemMan);
		placer->uListMan = MEMMAN_CAST(t2kotf->uniListMemMan);
		
		placer->gHead = (GidListNode **)(&t2kotf->gHead);
		placer->gTail = (GidListNode **)(&t2kotf->gTail);
		
		placer->uHead = (UniListNode **)(&t2kotf->uHead);
		placer->uTail = (UniListNode **)(&t2kotf->uTail);
	}
	else
	{
		tsi_DeAllocMem(mem, placer);
		DeleteOtfClass(otf, mem);
	}
	
	return t2kotf;

}

void Delete_t2kotfClass(t2kotfClass * t2kotf)
{
	if(NULL != t2kotf)
	{
		if(t2kotf->otf != NULL)
		{
			DeleteOTFTables(t2kotf->otf);
			DeleteOtfClass(t2kotf->otf, t2kotf->mem);
		}
		
		if(t2kotf->gidListMemMan != NULL)
		{
			deleteMemMan(MEMMAN_CAST(t2kotf->gidListMemMan));
		}

		if(t2kotf->uniListMemMan != NULL)
		{
			deleteMemMan(MEMMAN_CAST(t2kotf->uniListMemMan));
		}
		
		if(t2kotf->reposMemMan != NULL)
		{
			deleteMemMan(MEMMAN_CAST(t2kotf->reposMemMan));
		}
		
		if(t2kotf->placer != NULL)
		{
			tsi_DeAllocMem(t2kotf->mem, t2kotf->placer);
		}
		
		tsi_DeAllocMem(t2kotf->mem, t2kotf);
		
	}
}

uint16 applyOTFFeaturesOnGlyph (t2kotfClass * t2kotf, void * scaler, uint16 unicode, int isGindex, uint16 featureVector, int isGSUB)
{
	uint16 scriptID;
	uint32 scriptTag;
	int errCode;
	UniListNode *uNode;
	GidListNode *gNode;
	int index;
	ScriptTable *scriptTable;
	LangSysRecord * langSysRecord;
	FeatureRecord ** featureRecord;
	int count;
	otfClass * otf = (otfClass *)t2kotf->otf;
	int applyOTF = 0;
	int matchFlag = 0;
	gsubposClass *gSubPos;
	
	CLIENT_ASSERT(isGSUB < LLM_GSUB_GPOS_MAX_INDEX);
	gSubPos = otf->gsubpos[isGSUB];	
		
	if(gSubPos != NULL)
	{
		resetMemMan(MEMMAN_CAST(t2kotf->uniListMemMan));
		resetMemMan(MEMMAN_CAST(t2kotf->gidListMemMan));
		resetMemMan(MEMMAN_CAST(t2kotf->reposMemMan));
		
		t2kotf->gHead = NULL;
		t2kotf->gTail = NULL;
		t2kotf->uHead = NULL;
		t2kotf->uTail = NULL;
		
		if(isGindex)
		{
			scriptID = LLM_SCR_DEFAULT;
		}
		else
		{
			scriptID = getScriptType(unicode);
		}
		
		scriptTag = getScriptFromID(scriptID)->tag;
		
		for(index = 2; index > 0; index --)
		{
			uNode = (UniListNode *)LLMADDNODEL(&t2kotf->uHead, &t2kotf->uTail, MEMMAN_CAST(t2kotf->uniListMemMan));
			SET_SYLLABLE_START_END(uNode);	
			gNode = addGidListNode((GidListNode **)&t2kotf->gHead, (GidListNode **)&t2kotf->gTail, MEMMAN_CAST(t2kotf->gidListMemMan));
			gNode->data.uLink = uNode;
			uNode->data.gLink = gNode;
		}
		
		(UNI_CAST(t2kotf->uHead))->data.unicode = unicode;
		
		if(!isGindex)
		{
			(GID_CAST(t2kotf->gHead))->data.gid =  (LLMGid)T2K_GetGlyphIndex(scaler, unicode, &errCode);
		}
		else
		{
			(GID_CAST(t2kotf->gHead))->data.gid =  unicode;
		}		
		
		(UNI_CAST(t2kotf->uTail))->data.unicode = 0;
		(GID_CAST(t2kotf->gTail))->data.gid =  0;
		
		t2kotf->scaler = scaler;	
		
		createPlaceHolder(PLACER_CAST(t2kotf->placer), UNI_CAST(t2kotf->uHead), UNI_CAST(t2kotf->uTail), (GidListNode **)&t2kotf->gHead, (GidListNode **)&t2kotf->gTail);	
		
#ifdef LLM_USE_SEAT_BELTS
		(PLACER_CAST(t2kotf->placer))->lookupSyllableMask = LLMgetScriptSyllableLookupMask((LLMScriptName)scriptID);
#endif 
		
		count = gSubPos->scriptList->scriptCount;
		scriptTable = gSubPos->scriptList->scriptTable;
		
		if((scriptTag == LLM_SCR_DEFAULT) || (count == 1))
		{
			matchFlag = 1;
		}
		
		for(index = 0; index < count; index ++)
		{
			if(matchFlag || ((scriptTable[index].scriptTag != NULL) && (scriptTable[index].scriptTag->tag == scriptTag)))
			{
				int featureCount;
				int fIndex;
				
				langSysRecord = &scriptTable[index].defaultLangSys;
				
				featureCount = langSysRecord->featureCount;
				featureRecord = langSysRecord->featureRecords;
				
				for(fIndex = 0; fIndex < featureCount; fIndex ++)
				{
					if(featureRecord[fIndex]->featureTag->id == featureVector)
					{
						featureRecord[fIndex]->isApplied = 1;
						applyOTF = 1;
					}
				}
			}
		}
		
		if(applyOTF)
		{
			markLookupsFromActiveLang(otf, 1);
			rewindPlaceHolder(PLACER_CAST(t2kotf->placer));
			
#ifdef ENABLE_OTF_GSUB
			
			if(applyGSUBLookup(otf, PLACER_CAST(t2kotf->placer)))
			{
				return (GID_CAST(t2kotf->gHead))->data.gid;
			}
			
#endif 
		}
	}
	
	return 0;
	
}

#ifdef ENABLE_OTF_GPOS

ReposData *
LLM_NewReposData(void * manager)
{
	t2kotfClass * t2kotf = (t2kotfClass *)manager;
	return (ReposData *)newMemListNode(MEMMAN_CAST(t2kotf->reposMemMan));
}

void
LLM_DeleteReposData(void * manager, ReposData ** reposData)
{
	t2kotfClass * t2kotf = (t2kotfClass *)manager;
	deleteMemListNode(MEMMAN_CAST(t2kotf->reposMemMan), (uint8*)(*reposData));
	*reposData = NULL;
}

void
LLM_TransformXFunits( void * manager, int16 xValueInFUnits, F16Dot16 *x, F16Dot16 *y)
{
	t2kotfClass * t2kotf = (t2kotfClass *)manager;
	T2K_TransformXFunits((T2K*)t2kotf->scaler, xValueInFUnits, x, y);
}

int
LLM_GetContourCoords(void * manager, LLMGid glyphID, uint16 index,
					 uint16 * xValue, uint16 * yValue)
{
	t2kotfClass * t2kotf = (t2kotfClass *)manager;
	int errCode;
	T2K * scaler = (T2K*)t2kotf->scaler;
	
	T2K_RenderGlyph(scaler, glyphID, 0, 0, BLACK_AND_WHITE_BITMAP, T2K_SCAN_CONVERT | T2K_RETURN_OUTLINES | T2K_SKIP_SCAN_BM, &errCode);
	
	
	if(index < (scaler->glyph->pointCount - 2))
	{
		
		
		if(scaler->glyph->onCurve[index])
		{
			*xValue = scaler->glyph->oox[index];
			*yValue = scaler->glyph->ooy[index];
			
			return 1;
		}
		
	}
	
	return 0;
}
#endif 

T2K * LLM_GetUpdatedScaler(void * manager)
{
	t2kotfClass * t2kotf = (t2kotfClass *)manager;
	return (T2K*)t2kotf->scaler;
}

#endif 







