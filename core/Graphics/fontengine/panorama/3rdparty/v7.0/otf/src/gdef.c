/*
 * gdef.c
 * $Header: /home/archive/Panorama/layout/otf/src/gdef.c,v 1.21 2011/03/03 04:37:10 himanshu Exp $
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
#include LLM_GDEF_HEADER

#if defined(ENABLE_LLE) && defined(ENABLE_OTF)

static const ClassType ClassTypeMap[] =
{
	DefaultClass	,
	BaseClass		,
	LigatureClass	,
	MarkClass		,
	ComponentClass	,
	InvalidClass	
};


uint16
getClassTypeFromIn(register InputStream *in, LLMGid glyphID)
{
	uint16 classFormat;

	classFormat = ReadInt16(in);

	
	if((classFormat == 1) || (classFormat == 2))
	{
		switch(classFormat)
		{
		case 1:
			{
				register uint16 startGlyph = ReadInt16(in);
				register uint16 glyphCount = ReadInt16(in);

				if( (glyphID >= startGlyph) && (glyphID  < (LLMGid)(startGlyph + glyphCount)) )
				{
					uint32 origOffset = Tell_InputStream(in);

					Seek_InputStream(in, origOffset + ((glyphID - startGlyph) << 1));

					
					return ReadInt16(in);

				}

			}

			break;

		case 2:
			{
				
				
				register uint16 min = 0;
				register uint16 mid;
				register uint16 max = ReadInt16(in) ;
				register uint16 start;
				register uint16 end;				

				
				uint32 tableOffset = Tell_InputStream(in);;

				
				while(min < max)
				{

					
					mid = (uint16)((max + min) >> 1);

					
					
					Seek_InputStream(in, tableOffset + ((mid + mid + mid) << 1)  );

					
					start = ReadInt16(in);
					end = ReadInt16(in);

					if(glyphID < start)
					{
						
						max = mid;
					}
					else if(glyphID > end)
					{
						
						min = (uint16)(mid + 1);
					}
					else
					{
						
						return ReadInt16(in);
					}

				}

			}

			break;

		}

	}

	
	
	return 0;

}

#ifdef ENABLE_OTF_GDEF

int
loadGDEF (otfClass *t)
{
	if(t->gdef != NULL)
	{
		register gdefClass * gdef = t->gdef;

#ifdef ENABLE_NON_RAM_STREAM
		if(gdef->in == NULL)
#endif 
		{
			gdef->in = New_InputStream2( t->mem, t->in, gdef->selfOffset, t->in->maxPos - gdef->selfOffset, 0, NULL );
		}

#ifdef ENABLE_GDEF_CACHING

		Seek_InputStream(gdef->in, gdef->glyphClassDef);

		gdef->classFormat = ReadInt16(gdef->in);

#ifdef ENABLE_GDEF_EXTENDEDCACHING
		gdef->range = NULL;
#endif 

		if((gdef->classFormat == 1) || (gdef->classFormat == 2))
		{
			switch(gdef->classFormat)
			{
			case 1:
				{
					gdef->startGlyph = ReadInt16(gdef->in);
					gdef->glyphCount = ReadInt16(gdef->in);

					if(gdef->glyphCount == 0)
					{
						goto DELETE_GDEF;
					}

					gdef->glyphClassDef = (uint16)(gdef->glyphClassDef + 4);
				}

				break;

			case 2:
				{
#ifdef ENABLE_GDEF_EXTENDEDCACHING
					int index;
#endif 

					
					gdef->glyphCount = ReadInt16(gdef->in) ;

					if(gdef->glyphCount == 0)
					{
						goto DELETE_GDEF;
					}

					gdef->startGlyph = ReadInt16(gdef->in);
					gdef->glyphClassDef = (uint16)(gdef->glyphClassDef + 4);

#ifdef ENABLE_GDEF_EXTENDEDCACHING
					gdef->range = (OTFGdefRange *)tsi_AllocMem(t->mem, sizeof(OTFGdefRange) * gdef->glyphCount);

					gdef->range[0].start = gdef->startGlyph;
					gdef->range[0].end = ReadInt16(gdef->in);
					gdef->range[0].classType = ReadInt16(gdef->in);

					for(index = 1; index < gdef->glyphCount; index ++)
					{
						gdef->range[index].start = ReadInt16(gdef->in);
						gdef->range[index].end = ReadInt16(gdef->in);
						gdef->range[index].classType = ReadInt16(gdef->in);
					}
#endif 

				}

				break;

			}
		}
		else
		{
DELETE_GDEF:

			
			deleteGDEF(t);
			t->gdef = NULL;
		}
#endif 

		return 1;
	}

	return 0;

}

void
deleteGDEF(otfClass *font)
{
	register gdefClass * gdef = font->gdef;

	
	Delete_InputStream( gdef->in, NULL);

#ifdef ENABLE_GDEF_EXTENDEDCACHING
	if(gdef->range != NULL)
	{
		tsi_DeAllocMem(font->mem, gdef->range);
	}
#endif 
	
	
	tsi_DeAllocMem(font->mem, gdef);

}


ClassType
getClassType (const otfClass * font, LLMGid glyphID)
{
	if(font->gdef == NULL)
	{
		return DefaultClass;
	}
	else
	{
		uint16 classType = 0;
		register gdefClass * gdef = font->gdef;
			
#ifdef ENABLE_GDEF_CACHING

		switch(gdef->classFormat)
		{
			case 1:
			{
				if( (glyphID >= gdef->startGlyph) && (glyphID  < (LLMGid)(gdef->startGlyph + gdef->glyphCount)) )
				{					
					Seek_InputStream(gdef->in, gdef->glyphClassDef + ((glyphID - gdef->startGlyph) << 1));
					
					
					classType = ReadInt16(gdef->in);
				}
			}
				
			break;
				
			case 2:
			{
				if(glyphID >= gdef->startGlyph)
				{
					register uint16 min = 0;
					register uint16 mid;
					register uint16 max = gdef->glyphCount;
					register uint16 start;
					register uint16 end;				
					
#ifndef ENABLE_GDEF_EXTENDEDCACHING
					
					uint32 tableOffset = gdef->glyphClassDef;
#else
					register OTFGdefRange * range = gdef->range;
#endif 
					
					
					while(min < max)
					{
						
						mid = (uint16)((max + min) >> 1);
						
#ifndef ENABLE_GDEF_EXTENDEDCACHING
						
						
						Seek_InputStream(gdef->in, tableOffset + ((mid + mid + mid) << 1)  );
						
						
						start = ReadInt16(gdef->in);
						end = ReadInt16(gdef->in);
#else
						start = range[mid].start;
						end = range[mid].end;
#endif 
						
						if(glyphID < start)
						{
							
							max = mid;
						}
						else if(glyphID > end)
						{
							
							min = (uint16)(mid + 1);
						}
						else
						{
#ifndef ENABLE_GDEF_EXTENDEDCACHING
							
							classType = ReadInt16(gdef->in);
#else
							classType = range[mid].classType;
#endif 
							break;
						}
						
					}
				}
				
			}
				
			break;
				
		}
		
		
#else
		
		Seek_InputStream(gdef->in, gdef->glyphClassDef);
		
		classType = getClassTypeFromIn(gdef->in, glyphID);
#endif 
		
		
		if(classType < 5)
		{
			
			return ClassTypeMap[classType];
		}
		else
		{

		    
			return DefaultClass;

		}
	}
}


uint16
getMarkAttachClassType(const otfClass * font, LLMGid glyphID)
{
	if(font->gdef == NULL)
	{
		return DefaultClass;
	}
	else
	{
		uint16 classType;
		register gdefClass * gdef = font->gdef;
		
		
		Seek_InputStream(gdef->in, gdef->markAttachClassDef);
		classType = getClassTypeFromIn(gdef->in, glyphID);
		
		if(classType < 5 )
		{
			return classType;
		}
		else
		{
		    
			return 0;
		}
	}	
}

#endif 

#endif 



