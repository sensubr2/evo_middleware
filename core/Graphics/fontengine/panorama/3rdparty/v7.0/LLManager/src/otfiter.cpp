/*
 * otfiter.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/otfiter.cpp,v 1.18 2012/01/04 11:35:42 mgupta Exp $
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

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_LLMANAGER_HEADER
#include LLM_OTFITER_HEADER

#ifdef ENABLE_LLE

#ifdef ENABLE_MANUAL_OTF
#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)



void
ScriptIter :: ScriptIterCtor (gsubposClass * gSubpos, tsiMemObject * memObject)
{

	this->scriptList = gSubpos->scriptList;

	
	this->featureList = gSubpos->featureList;

	
	this->gSubpos = gSubpos;

	
	this->memObject = memObject;

	this->index = -1;

}


int
ScriptIter :: next()
{
	
	index ++;

	if((scriptList != NULL) && (index < scriptList->scriptCount))
	{
		return 1;
	}

	return 0;

}


int
ScriptIter :: moveTo(uint32 elemIndex)
{
	if((scriptList != NULL) && (elemIndex >= scriptList->scriptCount))
	{
		
		return 0;
	}

	
	this->index = (uint16)elemIndex;

	return 1;

}


void
ScriptIter :: reverse()
{
	
	index = -1;
}

#ifdef ENABLE_OTFTAGS_STRINGS
const char *
ScriptIter :: getName() const
{
	if((scriptList != NULL) && (index < scriptList->scriptCount) && (index >= 0) && (scriptList->scriptTable[index].scriptTag != NULL))
	{
		return scriptList->scriptTable[index].scriptTag->name;

	}
	else
	{

		return NULL;

	}

}
#endif 


LLMScriptName
ScriptIter :: getID() const
{
	if((scriptList != NULL) && (index < scriptList->scriptCount) && (index >= 0) && (scriptList->scriptTable[index].scriptTag != NULL))
	{
		return scriptList->scriptTable[index].scriptTag->id;

	}
	else
	{

		return LLM_MAX_OTF_SCRIPT_ID;

	}

}


LangIter *
ScriptIter :: getLangIter() const
{
	LangIter *langIter = NULL;

	

	if(scriptList != NULL)
	{
		langIter = (LangIter*)tsi_AllocMem(this->memObject, sizeof(LangIter));
		langIter->LangIterCtor(&scriptList->scriptTable[index], this->featureList, this->memObject);
	}

	return langIter;

}

void
ScriptIter :: deleteLangIter(LangIter * langIter) const
{
	
	tsi_DeAllocMem(this->memObject, langIter);

}





void
LangIter :: LangIterCtor (const ScriptTable * scriptTable,
					      const FeatureList * featureList,
					      tsiMemObject * memObject)
{

	this->scriptTable = scriptTable;
	this->featureList = featureList;
	this->index = -1;
	this->memObject = memObject;

}


int LangIter :: next()
{
	
	index ++;

	if(index < scriptTable->langSysCount)
	{
		return 1;
	}

	return 0;

}


void LangIter :: reverse()
{
	
	index = -1;
}


int
LangIter :: moveTo(uint32 elemIndex)
{
	if(elemIndex >= this->scriptTable->langSysCount)
	{
		
		return 0;
	}

	
	this->index = (uint16)elemIndex;

	return 1;

}

#ifdef ENABLE_OTFTAGS_STRINGS
const char *
LangIter :: getName() const
{
	if((index < scriptTable->langSysCount) && (index >= 0) &&
		(scriptTable->langSysRecord[index].languageTag != NULL))
	{
		return scriptTable->langSysRecord[index].languageTag->name;
	}
	else
	{
		return NULL;
	}

}
#endif 

LLMLangName
LangIter :: getID() const
{
	if((index < scriptTable->langSysCount) && (index >= 0) &&
		(scriptTable->langSysRecord[index].languageTag != NULL))
	{
		return scriptTable->langSysRecord[index].languageTag->id;
	}
	else
	{
		return OTF_MAX_LANGSYS;
	}

}


FeatureIter *
LangIter :: getFeatureIter() const
{
	register FeatureIter * featureIter;

	
	

	featureIter = (FeatureIter*)tsi_AllocMem(this->memObject, sizeof(FeatureIter));

	featureIter->FeatureIterCtor(&scriptTable->langSysRecord[index],
			                     this->featureList, this->memObject);
	return featureIter;

}


FeatureIter *
LangIter :: getDefLangFeatureIter() const
{
	register FeatureIter * featureIter;

	
	

	featureIter = (FeatureIter*)tsi_AllocMem(this->memObject, sizeof(FeatureIter));

	featureIter->FeatureIterCtor(&scriptTable->defaultLangSys,
			                     this->featureList, this->memObject);
	return featureIter;

}




void
LangIter :: deleteFeatureIter(FeatureIter * featureIter) const
{

	
	tsi_DeAllocMem(this->memObject, featureIter);

}



void
FeatureIter :: FeatureIterCtor ( const LangSysRecord * langSysRecord,
							const FeatureList * featureList,
							tsiMemObject * memObject)
{

	this->langSysRecord = langSysRecord;
	this->featureList = featureList;
	this->memObject = memObject;

	this->index = -1;

}


void
FeatureIter :: reverse()
{

	this->index = -1;

}


int
FeatureIter :: next()
{
	
	index ++;

	if(index < this->langSysRecord->featureCount)
	{
		return 1;
	}

	return 0;

}


LLMFeatureName
FeatureIter :: getID() const
{
	return this->langSysRecord->featureRecords[this->index]->featureTag->id;

}

#ifdef ENABLE_OTFTAGS_STRINGS
const char *
FeatureIter :: getName() const
{

	
	if(this->index < this->featureList->featureCount)
	{
		return this->langSysRecord->featureRecords[this->index]->featureTag->name;
	}
	else
	{
		return NULL;
	}

}
#endif 

int
FeatureIter :: moveTo(uint32 elemIndex)
{
	if(elemIndex >= this->langSysRecord->featureCount)
	{
		
		return 0;
	}

	
	this->index = (uint16)elemIndex;

	return 1;

}


void
FeatureIter :: mark()
{

	
	this->langSysRecord->featureRecords[this->index]->isApplied = 1;

}


void
FeatureIter :: clear()
{

	
	this->langSysRecord->featureRecords[this->index]->isApplied = 0;

}


void
FeatureIter :: clearAll()
{
	register int i;

	
	for(i = 0; i < this->langSysRecord->featureCount; i ++)
	{
		this->langSysRecord->featureRecords[i]->isApplied = 0;

	}

}



#endif 
#endif 



#ifdef ENABLE_LLM_EXTENSION

int 
LLMFontIter :: sync(LLManager *llManager)
{
	int errCode = 0;

	if(llManager != NULL)
	{		
		register int i;
		register int j;
		register int k;
		register int numFonts = 0;
		register int numFamily = 0;
		register uint16 tempArraySize;
		uint8 *fontArray = NULL;

		register uint16 maxFontNum = llManager->maxFontNum;

		this->llManager = llManager;
		this->mem = llManager->extMemObject;

		if(this->familyIndex == NULL)
		{
			tempArraySize = (maxFontNum >> 1) + 1;
			this->familyIndex = (uint16*)tsi_AllocMem(this->mem, sizeof(uint16)*tempArraySize);
		}
		else
		{
			tempArraySize = this->familyIndexSize;
		}

		k = ((maxFontNum + 7) >> 3);

		fontArray = (uint8*)tsi_AllocMem(this->mem, sizeof(uint8)*k);

		
		
		 

		for(i = 0; i < k; i ++)
		{
			fontArray[i] = 0;
		} 
		
		i = 0;
		numFonts = 0;

		while(i < maxFontNum)
		{
			if(((fontArray[i >> 3] & (0x80 >> (i&7))) == 0)&& llManager->isValidFont(i))
			{
				for(j = 0; j < LLM_MAX_FONT_FOR_FAMILY; j++)
				{
					if(llManager->llmFontArray[i].similarFontIds[j] != (uint16)-1)
					{
						
						k = llManager->llmFontArray[i].similarFontIds[j];
						fontArray[k >> 3] |= (0x80 >> (k&7));
						numFonts++;
					} 
				} 

				numFamily++;

				
				if(numFamily > tempArraySize)
				{
					tempArraySize += 10;
					this->familyIndex = (uint16*)tsi_ReAllocMem(this->mem, this->familyIndex, sizeof(uint16)*tempArraySize);
				} 			

				this->familyIndex[numFamily - 1] = (uint16)i;
			} 

			i++;
		} 

		tsi_DeAllocMem(this->mem, fontArray);
		
		this->familyId = -1;
		this->numFontFamily = numFamily;
		this->numFont = numFonts;
		this->familyIndexSize = tempArraySize;
		errCode = 1;
	}

	return errCode;
}


int
LLMFontIter :: getFontIter(LLManager *llManager)
{
	int errCode = 0;
	
	if(llManager != NULL)
	{
		this->familyIndex = NULL;
		this->familyIndexSize = 0;

		return this->sync(llManager);		
	} 
	
	return errCode;
	
} 

const uint16 *
LLMFontIter :: getNextFamily()
{
	uint16 *ptr = NULL;

	if(this->familyId < (this->numFontFamily - 1))
	{
		this->familyId++;
		ptr = llManager->llmFontArray[this->familyIndex[this->familyId]].fontFamilyName;	
	} 

	return ptr;
} 
	
void 
LLMFontIter :: deleteFontIter()
{
	if(this->familyIndex != NULL)
	{
		tsi_DeAllocMem(this->mem, this->familyIndex);
		this->familyIndex = NULL;
	} 
		
	this->numFontFamily = 0;
	this->familyId = -1;
	this->numFont = 0;
} 

int 
LLMFontIter :: getNumFamily() const
{
	return this->numFontFamily;
} 


const uint16*
LLMFontIter :: getFontIndexArray()
{
	uint16 *ptr = NULL;
	
	if(this->familyId < this->numFontFamily)
	{
		ptr = llManager->llmFontArray[this->familyIndex[this->familyId]].similarFontIds;
	} 	
	
	return (const uint16*)(ptr);
	
} 

int
LLMFontIter :: getNumFont() const
{	
	int register j;
	int register numFonts = 0;
	uint16 *ptr = NULL;

	if(this->familyId < this->numFontFamily)
	{
		ptr = llManager->llmFontArray[this->familyIndex[this->familyId]].similarFontIds;

		for(j = 0; j < LLM_MAX_FONT_FOR_FAMILY; j++)
		{
			if(ptr[j] != (uint16)-1)
			{
				numFonts++;
			} 
		} 
	} 	

	return numFonts;
	
} 

int
LLMFontIter :: getTotalFont() const
{
	return this->numFont;
} 

int
LLMFontIter :: moveTo(int familyIndex)
{
	if((familyIndex >= 0) && (familyIndex < this->numFontFamily))
	{
		this->familyId = familyIndex;
		return 1;
	}
	else
	{
		return 0;
	} 

} 

#endif 
#endif 


