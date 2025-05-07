/*
  $Header: /home/archive/FontFusion/FontFusion/core/rfork.c,v 1.7 2007/11/18 04:34:43 ljoshi Exp $

 * rfork.c
 * Font Fusion Copyright (c) 1989-2005 all rights reserved by Bitstream Inc.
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
#include "LLMInclude.h"
#include "ffinclude.h"
#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_SYSHEAD_HEADER
#include FF_FORK_HEADER
#include FF_T2K_HEADER

#ifdef ENABLE_MAC_RFORK

static int getSubOffsets(InputStream * in, uint32 mapOffset, uint32 dataOffset, uint32 tag, uint32 * offsetArray);

rforkClass * New_rforkClass( tsiMemObject *mem, InputStream * in)
{
    uint32 mapOffset;
	uint32 dataOffset;
    uint32 resTypeList;
	uint32 numOffsets = 0;

	
	Rewind_InputStream(in);

	dataOffset = (uint32)ReadInt32(in);
   	mapOffset = (uint32)ReadInt32(in);
	
	ReadInt32(in);

	Seek_InputStream( in, mapOffset + 16 + 4  + 2  + 2 );

	resTypeList = (uint16)ReadInt16(in);

	mapOffset = mapOffset + resTypeList;
	Seek_InputStream( in, mapOffset);
	
	numOffsets = FF_RforkGetSubCount(in, 0x73666e74 );
	
	if(numOffsets > 0)
	{
		
		rforkClass * rClass = (rforkClass *)tsi_AllocMem(mem, ((sizeof(rforkClass) + 3) & ~0x03) + numOffsets * sizeof(uint32));
		rClass->mem = mem;
		rClass->in = NULL;
		rClass->numOffsets = numOffsets;

		
		rClass->offsetArray = (uint32 *)(((uint8 *)rClass) + ((sizeof(rforkClass) + 3) & ~0x03));

		
		Seek_InputStream( in, mapOffset);

		
		numOffsets =  getSubOffsets(in, mapOffset, dataOffset, 0x73666e74 , rClass->offsetArray);

		return rClass;

	}

	return NULL;

}

void Delete_rforkClass(rforkClass * rfork)
{
	if(rfork != NULL)
	{
		if(rfork->in != NULL)
		{
			Delete_InputStream(rfork->in, NULL);
		}

		tsi_DeAllocMem( rfork->mem, rfork);
	}
}

int16 setStatusForRFork( rforkClass * rfork, int32 fontNum, InputStream * in)
{
	int16 fontType;
	uint32 length;

	CLIENT_ASSERT((uint32)fontNum < rfork->numOffsets);

	Seek_InputStream(in, rfork->offsetArray[fontNum]);
	length = (uint32)ReadInt32(in);

	
	rfork->in = New_InputStream2(rfork->mem, in, rfork->offsetArray[fontNum] + 4, length, 0, NULL );
	
	rfork->origIn = in;

	fontType = ff_FontTypeFromStream(rfork->in);

	return fontType;

}

int FF_RforkGetSubCount(InputStream * in,  uint32 tag)
{
	int numTags;
	uint32 newTag;
	uint16 subCount;
	int index;

    numTags = ReadInt16(in) + 1;

    for ( index = numTags; index > 0; index -- )
    {
		newTag = ReadInt32(in);
		subCount = ReadInt16(in);
		ReadInt16(in);

		if ( newTag == tag )
		{
			return subCount + 1;
		}
	}

	return 0;

}

static int getSubOffsets(InputStream * in,  uint32 mapOffset, uint32 dataOffset, uint32 tag, uint32 * offsetArray)
{
	uint16 numTags;
	uint32 newTag;
	uint16 subCount;
	uint16 subOffset;

	int index;

    numTags = (uint16)(ReadInt16(in) + 1);

    for ( index = numTags; index > 0; index -- )
    {
		newTag = ReadInt32(in);
		subCount = ReadInt16(in);
		subOffset = ReadInt16(in);

		if ( newTag == tag )
		{
			subCount = (uint16)(subCount + 1);

			Seek_InputStream(in, mapOffset + subOffset );

			for ( index = 0; index < subCount; index ++ )
			{
				ReadInt16(in);  
				ReadInt16(in); 

				
				offsetArray[index] = (uint32)(ReadInt32(in) & 0xFFFFFF) + dataOffset;

				ReadInt32(in); 
			}

			return subCount;

		}
	}

	return 0;

}

#endif 


