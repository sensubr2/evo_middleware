/*
 * jstf.c
 * $Header: /home/archive/Panorama/layout/otf/src/jstf.c,v 1.9 2007/11/12 04:47:57 himanshu Exp $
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
#include LLM_JSTF_HEADER
#include LLM_OTFCOMMON_HEADER

#ifdef ENABLE_LLE


#ifdef ENABLE_OTF_JSTF

static void
loadJSTFScriptRecord (otfClass *t, InputStream *in);

static void
loadJstfScriptTable( JstfScriptTable * scriptTable, uint32 scriptTag,
					InputStream * in);

static void
loadJstfLangSys(JstfLangSys * langSys, InputStream * in);



int
loadJSTF (otfClass *t)
{
	
	
#ifdef LLM_DEBUG_PRINT
	printf("** Loading JSTF\n");
#endif 

	
	t->jstf->in = New_InputStream2( t->mem, t->in, t->jstf->selfOffset,
		t->in->maxPos - t->gsub->selfOffset, 0, NULL );
	
	loadJSTFScriptRecord(t, t->jstf->in);

	return 1;

}


void
deleteJSTF (otfClass *otf)
{
	register uint16 index;
	register uint16 index1;
	register jstfClass * jstf;
	register JstfLangSysRecord * langSysRecord;


	if((otf != NULL) && (otf->jstf != NULL))
	{
		jstf = otf->jstf;

		if(jstf->jstfScriptRecord != NULL)
		{

			for(index = 0 ; index < jstf->jstfScriptCount; index++)
			{
				
				if(jstf->jstfScriptRecord[index].jstfScriptTable.extenderGlyphTable != NULL)
				{
					if(jstf->jstfScriptRecord[index].jstfScriptTable.extenderGlyphTable->glyphCount != 0)
					{

						
						CLIENT_FREE(jstf->jstfScriptRecord[index].jstfScriptTable.extenderGlyphTable->extenderGlyphID);
					}

					
					CLIENT_FREE(jstf->jstfScriptRecord[index].jstfScriptTable.extenderGlyphTable);

				}


				
				if(jstf->jstfScriptRecord[index].jstfScriptTable.defJstfLangSys != NULL)
				{

					
					CLIENT_FREE(jstf->jstfScriptRecord[index].jstfScriptTable.defJstfLangSys->jstfPriority);

					
					CLIENT_FREE(jstf->jstfScriptRecord[index].jstfScriptTable.defJstfLangSys);

				}

				
				if(jstf->jstfScriptRecord[index].jstfScriptTable.jstfLangSysRecord != NULL)
				{

					for(index1 = 0; index1 < jstf->jstfScriptRecord[index].jstfScriptTable.jstfLangSysCount; index1 ++)
					{
						langSysRecord = &jstf->jstfScriptRecord[index].jstfScriptTable.jstfLangSysRecord[index1];

						
						if(langSysRecord->langsysTag != NULL)
						{

							
							CLIENT_FREE(langSysRecord->jstfLangSys.jstfPriority);

						}

					}

					
					CLIENT_FREE(jstf->jstfScriptRecord[index].jstfScriptTable.jstfLangSysRecord);

				}

			}

			
			CLIENT_FREE(jstf->jstfScriptRecord);

		}

		
		Delete_InputStream(jstf->in, NULL);

		
		tsi_DeAllocMem(otf->mem, otf->jstf);
		otf->jstf = NULL;

	}

}



static void
loadJSTFScriptRecord (otfClass *t, InputStream *in)
{

	register jstfClass * jstf = t->jstf;
	register uint16 index;
	register uint16 tempOffset16;
	register uint32 tempOffset;
	
	uint32 selfOffset = Tell_InputStream(in);

	JstfLangSys * langSys = NULL;

	
	ReadInt32(in);

	
	jstf->jstfScriptCount = ReadInt16(jstf->in);

	
	jstf->jstfScriptRecord = (JSTFScriptRecord*)
		CLIENT_MALLOC(sizeof(JSTFScriptRecord) * jstf->jstfScriptCount);

	
	tempOffset = Tell_InputStream(jstf->in);

	for(index = 0; index < jstf->jstfScriptCount; index ++)
	{
		Seek_InputStream(jstf->in, tempOffset + index * 6);

		
		jstf->jstfScriptRecord[index].scriptTag = getScriptFromTag(ReadInt32(in));

		
		if(jstf->jstfScriptRecord[index].scriptTag != NULL)
		{
			
			tempOffset16 = ReadInt16(in);

			
			Seek_InputStream(in, selfOffset + tempOffset16);

			
			loadJstfScriptTable(&jstf->jstfScriptRecord[index].jstfScriptTable, jstf->jstfScriptRecord[index].scriptTag->id, in) ;
		}

	}

}


static void
loadJstfScriptTable( JstfScriptTable * scriptTable, uint32 scriptTag, InputStream * in)
{

	
	register uint32 selfOffset = Tell_InputStream(in);
	register uint16 tempOffset = 0;
	register uint32 tempOffset32 = 0;
	register uint16 index;

	
	tempOffset = ReadInt16(in);

	if(tempOffset != NULL_OFFSET)
	{
		
		scriptTable->extenderGlyphTable = (ExtenderGlyphTable*)CLIENT_MALLOC(sizeof(ExtenderGlyphTable));

		
		Seek_InputStream(in, selfOffset + tempOffset);

		scriptTable->extenderGlyphTable->glyphCount = ReadInt16(in);

		scriptTable->extenderGlyphTable->extenderGlyphID =
			(uint16*)CLIENT_MALLOC(sizeof(uint16) * scriptTable->extenderGlyphTable->glyphCount);

		for(index = 0; index < scriptTable->extenderGlyphTable->glyphCount; index ++)
		{
			scriptTable->extenderGlyphTable->extenderGlyphID[index] = ReadInt16(in);
		}

	}
	else
	{
		scriptTable->extenderGlyphTable = NULL;
	}

	
	Seek_InputStream(in, selfOffset + 2);
	tempOffset = ReadInt16(in);

	if(tempOffset != NULL_OFFSET)
	{
		
		scriptTable->defJstfLangSys = (JstfLangSys*)CLIENT_MALLOC(sizeof(JstfLangSys));

		Seek_InputStream(in, selfOffset + tempOffset);

		
		loadJstfLangSys(scriptTable->defJstfLangSys, in);

	}
	else
	{
		
		scriptTable->defJstfLangSys = NULL;
	}

	
	Seek_InputStream(in, selfOffset + 4);

	
	scriptTable->jstfLangSysCount = ReadInt16(in);

	
	scriptTable->jstfLangSysRecord = (JstfLangSysRecord*)CLIENT_MALLOC(sizeof(JstfLangSysRecord) * scriptTable->jstfLangSysCount);

	tempOffset32 = Tell_InputStream(in);

	
	for(index = 0; index < scriptTable->jstfLangSysCount; index ++)
	{
		Seek_InputStream(in, tempOffset32 + index * 6);

		scriptTable->jstfLangSysRecord[index].langsysTag =
			getLangFromTag(ReadInt32(in), scriptTag);

		
		if(scriptTable->jstfLangSysRecord[index].langsysTag != NULL)
		{
			
			tempOffset = ReadInt16(in);
			Seek_InputStream(in, selfOffset + tempOffset);

			
			loadJstfLangSys( &scriptTable->jstfLangSysRecord[index].jstfLangSys, in);

		}

	}

}


static void
loadJstfLangSys(JstfLangSys * langSys, InputStream * in)
{
	register uint16 index;
    
	langSys->selfOffset = Tell_InputStream(in);

	
	langSys->jstfPriorityCnt = ReadInt16(in);

	
	langSys->jstfPriority = (uint16*)CLIENT_MALLOC(sizeof(uint16) * langSys->jstfPriorityCnt);

	
	for(index = 0; index < langSys->jstfPriorityCnt; index ++)
	{
		
		langSys->jstfPriority[index] = ReadInt16(in);

	}

}



int
getJstfLookupCount(InputStream * in)
{
	return ReadInt16(in);
}


int
getJstfLookupList(uint16 * lookupIndex, InputStream * in)
{
	register uint16 index;
	uint16 count = 0;

	if(lookupIndex == NULL)
	{
		
		return 0;
	}

	
	count = ReadInt16(in);

	
	for(index = 0; index < count; index ++)
	{
		lookupIndex[index] = ReadInt16(in);
	}

	return 1;

}



int
setJstfScriptLang(otfClass *otf, LLMScriptName script, LLMLangName lang)
{
	register uint16 index = 0;
	register jstfClass * jstf = otf->jstf;

	if(jstf != NULL)
	{
		for(index = 0; index < jstf->jstfScriptCount; index ++)
		{
			if(script == jstf->jstfScriptRecord[index].scriptTag->id)
			{
				
				jstf->activeScript = &jstf->jstfScriptRecord[index].jstfScriptTable;

				break;
			}

		}

		
		if(index != jstf->jstfScriptCount)
		{
			if(lang == LANGSYS_DEFAULT)
			{
				
				jstf->activeLang = jstf->activeScript->defJstfLangSys;
			}
			else
			{
				
				for(index = 0; index < jstf->activeScript->jstfLangSysCount; index ++)
				{
					if(lang == jstf->activeScript->jstfLangSysRecord[index].langsysTag->id)
					{
						
						jstf->activeLang = &jstf->activeScript->jstfLangSysRecord[index].jstfLangSys;

						break;

					}

				}

				if(index >= jstf->activeScript->jstfLangSysCount)
				{
					
					jstf->activeLang = jstf->activeScript->defJstfLangSys;

				}

			}
		}
		else
		{



		}

	}

	return 1;

}


#endif 
#endif 



