/*
 * base.c
 * $Header: /home/archive/Panorama/layout/otf/src/base.c,v 1.8 2007/11/12 04:47:57 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2004 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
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


#include "pano_cfg.h"
#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include FF_DTYPES_HEADER
#include FF_SYSHEAD_HEADER
#include FF_TSIMEM_HEADER
#include LLM_BASE_HEADER
#include LLM_OTFCOMMON_HEADER

#ifdef ENABLE_OTF_BASE

#define loadHoriAxisTable( otf ) loadAxisTable(otf, otf->base->in, 1)
#define loadVertAxisTable( otf ) loadAxisTable(otf, otf->base->in, 0)


static int
loadAxisTable(otfClass *otf, InputStream *in, uint16 isHoriz);

static int
loadBaseScript(otfClass *otf, BaseScript * baseScript, ScriptName scriptID,
			   InputStream *in);

static int
loadMinMaxTable(otfClass *otf, MinMax * minMax, InputStream *in);

static void
deleteAxisTable(otfClass *otf, uint16 isHoriz);

static void
deleteScript(otfClass *otf, BaseScript *baseScript);

static void
deleteMinMax( otfClass *otf, MinMax *minMax);


#ifdef ENABLE_OTFTAGS_STRINGS
static const OTFBaseTag baseTagArray[] =
{
	{ LLMMakeTag('h', 'a', 'n', 'g'), "hang", BASE_HANG },
	{ LLMMakeTag('i', 'c', 'f', 'b'), "icfb", BASE_ICFB },
	{ LLMMakeTag('i', 'c', 'f', 't'), "icft", BASE_ICFT },
	{ LLMMakeTag('i', 'd', 'e', 'o'), "ideo", BASE_IDEO },
	{ LLMMakeTag('i', 'd', 't', 'p'), "idtp", BASE_IDTP },
	{ LLMMakeTag('m', 'a', 't', 'h'), "math", BASE_MATH },
	{ LLMMakeTag('r', 'o', 'm', 'n'), "romn", BASE_ROMN }

};
#else
static const OTFBaseTag baseTagArray[] =
{
	{ LLMMakeTag('h', 'a', 'n', 'g'), BASE_HANG },
	{ LLMMakeTag('i', 'c', 'f', 'b'), BASE_ICFB },
	{ LLMMakeTag('i', 'c', 'f', 't'), BASE_ICFT },
	{ LLMMakeTag('i', 'd', 'e', 'o'), BASE_IDEO },
	{ LLMMakeTag('i', 'd', 't', 'p'), BASE_IDTP },
	{ LLMMakeTag('m', 'a', 't', 'h'), BASE_MATH },
	{ LLMMakeTag('r', 'o', 'm', 'n'), BASE_ROMN }

};

#endif 

int
loadBASE (otfClass *otf)
{
	register uint16 tempOffset;
	register baseClass * base = otf->base;


	
	base->in = New_InputStream2( otf->mem, otf->in, base->selfOffset,
		otf->in->maxPos - base->selfOffset + 1, 0, NULL );

	
	ReadInt32(base->in);

	
	tempOffset = ReadInt16(base->in);

	
	if(tempOffset != NULL_OFFSET)
	{
		base->horizAxis = (AxisTable*)CLIENT_MALLOC(sizeof(AxisTable));
		Seek_InputStream(base->in, tempOffset);
		loadHoriAxisTable(otf);
	}
	else
	{
		base->horizAxis = NULL;
	}

	
	Seek_InputStream(base->in, 6);

	
	tempOffset = ReadInt16(base->in);

	
	if(tempOffset != NULL_OFFSET)
	{
		Seek_InputStream(base->in, base->selfOffset + tempOffset);
		loadVertAxisTable(otf);
	}
	else
	{
		base->vertAxis = NULL;
	}

	return 1;

}

void
deleteBASE(otfClass *otf)
{

	
	baseClass * base = otf->base;

	
	if(base->horizAxis != NULL)
	{
		deleteAxisTable(otf, 1);
	}

	if(base->vertAxis != NULL)
	{
		deleteAxisTable(otf, 0);
	}

	
	Delete_InputStream(otf->base->in, NULL);

	
	tsi_DeAllocMem(otf->mem, otf->base);
	otf->base = NULL;

}


static int
loadAxisTable(otfClass *otf, InputStream *in, uint16 isHoriz)
{

	AxisTable *axisTable;
	
	uint32 selfOffset = Tell_InputStream(in);
	uint16 tempOffset;
	uint16 baseScript;
	register uint16 index;

	if(isHoriz)
	{
		axisTable = otf->base->horizAxis;
	}
	else
	{
		axisTable = otf->base->vertAxis;
	}

	
	tempOffset = ReadInt16(in);

	if(tempOffset != NULL_OFFSET)
	{
		
		Seek_InputStream(in, selfOffset + tempOffset);

		
		axisTable->baseTagCount = ReadInt16(in);

		
		axisTable->baseTagArray = (OTFBaseTag **)
			CLIENT_MALLOC(sizeof(OTFBaseTag*) * axisTable->baseTagCount);

		
		for(index = 0; index < axisTable->baseTagCount; index ++)
		{
			
                        
			axisTable->baseTagArray[index] = (OTFBaseTag *)getBaseTag(ReadInt32(in));
		}

	}
	else
	{
		axisTable->baseTagCount = 0;
		axisTable->baseTagArray = NULL;
	}


	
	Seek_InputStream(in, selfOffset + 2);

	
	tempOffset = ReadInt16(in);

	
	if(tempOffset != NULL_OFFSET)
	{
		
		axisTable->baseScriptCount = ReadInt16(in);

		
		axisTable->baseScriptRecord = (BaseScriptRecord*)
			CLIENT_MALLOC(sizeof(BaseScriptRecord) * axisTable->baseScriptCount);

		for(index = 0; index < axisTable->baseScriptCount; index ++)
		{
			
			Seek_InputStream(in, selfOffset + tempOffset + 2 + index * 6);

			
			axisTable->baseScriptRecord[index].scriptTag = getScriptFromTag(ReadInt32(in));

			
			baseScript = ReadInt16(in);

			if(baseScript != NULL_OFFSET)
			{
				
				Seek_InputStream(in, selfOffset + tempOffset + baseScript);

				
				axisTable->baseScriptRecord[index].baseScript = (BaseScript*)CLIENT_MALLOC(sizeof(BaseScript));

				
				loadBaseScript(otf, axisTable->baseScriptRecord[index].baseScript,
					axisTable->baseScriptRecord[index].scriptTag->id, in);

			}
			else
			{
				axisTable->baseScriptRecord[index].baseScript = NULL;
			}

		}

	}
	else
	{

		axisTable->baseScriptCount = 0;
		axisTable->baseScriptRecord = NULL;

	}

	return 1;

}


static int
loadBaseScript(otfClass *otf, BaseScript * baseScript,
			   ScriptName scriptID, InputStream *in)
{
	
	register uint32 selfOffset = Tell_InputStream(in);
	register uint16 index;
	register uint16 tempOffset;

	
	tempOffset = ReadInt16(in);

	if(tempOffset != NULL_OFFSET)
	{
		
		BaseValues *baseValues;

		
		baseScript->baseValues = (BaseValues*)CLIENT_MALLOC(sizeof(BaseValues));

		baseValues = baseScript->baseValues;

		
		Seek_InputStream(in, selfOffset + tempOffset);

		
		
		baseValues->selfOffset = Tell_InputStream(in);

		
		baseValues->defaultIndex = ReadInt16(in);

		
		baseValues->baseCoordCount = ReadInt16(in);

		
		baseValues->baseCoord = (uint16*)CLIENT_MALLOC(sizeof(uint16) * baseValues->baseCoordCount);

		
		for(index = 0; index < baseValues->baseCoordCount; index ++)
		{
			baseValues->baseCoord[index] = ReadInt16(in);
		}
	}
	else
	{
		baseScript->baseValues = NULL;
	}

	
	Seek_InputStream(in, selfOffset + 2);

	
	tempOffset = ReadInt16(in);

	if(tempOffset != NULL_OFFSET)
	{
		
		baseScript->defaultMinMax = (MinMax*)CLIENT_MALLOC(sizeof(MinMax));

		
		Seek_InputStream(in, selfOffset + tempOffset);

		
		loadMinMaxTable(otf, baseScript->defaultMinMax, in);
	}
	else
	{
		 baseScript->defaultMinMax = NULL;
	}

	
	Seek_InputStream(in, selfOffset + 4);
	baseScript->baseLangSysCount = ReadInt16(in);

	if(baseScript->baseLangSysCount != 0)
	{
		baseScript->baseLangSysRecord = (BaseLangSysRecord*)
			CLIENT_MALLOC(sizeof(BaseLangSysRecord) * baseScript->baseLangSysCount);

		for(index = 0; index < baseScript->baseLangSysCount; index++)
		{
			Seek_InputStream(in, selfOffset + 6 + 6*index);

			baseScript->baseLangSysRecord[index].languageTag =
				getLangFromTag(ReadInt32(in), scriptID);

			
			loadMinMaxTable(otf, &baseScript->baseLangSysRecord[index].minMax, in);

		}

	}
	else
	{
		baseScript->baseLangSysRecord = NULL;
	}


 

	return 1;

}


static int
loadMinMaxTable(otfClass *otf, MinMax * minMax, InputStream *in)
{
	register uint16 index;
	minMax->selfOffset = Tell_InputStream(in);

	

	
	minMax->minCoord = ReadInt16(in);
	minMax->maxCoord = ReadInt16(in);

	
	minMax->featMinMaxCount = ReadInt16(in);

	
	minMax->featMinMaxRecord =
		(FeatMinMaxRecord*)CLIENT_MALLOC(sizeof(FeatMinMaxRecord) * minMax->featMinMaxCount);

	for(index = 0; index < minMax->featMinMaxCount; index++)
	{
		
		minMax->featMinMaxRecord[index].featureTag = getFeatureFromTag(ReadInt32(in));

		
		minMax->featMinMaxRecord[index].minCoord = ReadInt16(in);
		minMax->featMinMaxRecord[index].maxCoord = ReadInt16(in);

	}

	return 1;

}


const OTFBaseTag *
getBaseTag(uint32 tag)
{

	register int index;

	
	for(index = 0; index < NUM_BASE_TAGS; index ++)
	{
		if(baseTagArray[index].tag == tag)
		{
			return &baseTagArray[index];
		}

	}

	return NULL;

}


static void
deleteAxisTable(otfClass *otf, uint16 isHoriz)
{
	register AxisTable *axisTable;
	register uint16 index;

	if(isHoriz)
	{
		axisTable = otf->base->horizAxis;
	}
	else
	{
		axisTable = otf->base->vertAxis;
	}

	
	if(axisTable->baseTagCount != 0)
	{
		
		CLIENT_FREE(axisTable->baseTagArray);

	}

	
	if(axisTable->baseScriptCount != 0)
	{
		for(index = 0; index < axisTable->baseScriptCount; index++)
		{
			if(axisTable->baseScriptRecord[index].baseScript != NULL)
			{
				deleteScript(otf, axisTable->baseScriptRecord[index].baseScript);
			}

		}

		
		CLIENT_FREE(axisTable->baseScriptRecord);

	}

	
	CLIENT_FREE(axisTable);


}

static void
deleteScript(otfClass *otf, register BaseScript * baseScript)
{

	
	if(baseScript->baseValues != NULL)
	{
		if(baseScript->baseValues->baseCoord != NULL)
		{
			
			CLIENT_FREE(baseScript->baseValues->baseCoord);

		}

		
		CLIENT_FREE(baseScript->baseValues);

	}

	
	if(baseScript->defaultMinMax != NULL)
	{
		deleteMinMax(otf, baseScript->defaultMinMax);
	}

	
	if(baseScript->baseLangSysCount != 0)
	{
		
		CLIENT_FREE(baseScript->baseLangSysRecord);

	}

}

static void
deleteMinMax( otfClass *otf, MinMax *minMax)
{
	 
	if(minMax->featMinMaxRecord != NULL)
	{
		CLIENT_FREE(minMax->featMinMaxRecord);
	}

	
	CLIENT_FREE(minMax);

}


#endif 


