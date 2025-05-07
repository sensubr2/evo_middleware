/*
	$Header: /home/archive/FontFusion/FontFusion/core/woff.c,v 1.5 2012/01/19 21:11:59 sflynn Exp $

 * woff.c
 * Font Fusion Copyright (c) 2010-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu Joshi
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

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER
#include FF_T2K_HEADER
#include FF_WOFF_HEADER

#ifdef ENABLE_WOFF

typedef struct
{
	uint32 length; 			
	uint16 numTables; 		
	uint16 reserved; 		
	uint32 totalSfntSize; 	
	uint16 majorVersion;	
	uint16 minorVersion; 	
	uint32 metaOffset; 		
	uint32 metaLength; 		
	uint32 metaOrigLength; 	
	uint32 privOffset; 		
	uint32 privLength; 		
}woffHeader;

static void sortWoffTable(woffClass * woff);
static void uncompressWoff(tsiMemObject *mem, InputStream *in, sfntClass *sfnt, woffClass * woff);

woffClass * tsi_NewWoffClass( tsiMemObject *mem, InputStream *in, sfntClass *sfnt )
{
	woffClass * woff = NULL;
	register woffTableDirectory * wTables = NULL;
	register int numTables = 0;
	register int i = 0;
	uint32 maxOriTableLength = 0;
	uint32 maxCompTableLength = 0;
	uint8 * unCompressedBuffer = NULL;
	woffHeader wHeader;

	woff = (woffClass *)tsi_AllocMem(mem, sizeof(woffClass));
	if(woff != NULL)
	{
		woff->mem = mem;
		woff->inCompress = in;
		woff->unCompress = NULL;
		woff->maxOriTableLength = 0;
		woff->maxCompTableLength = 0;
		woff->uncompressedData = NULL;

		
		
		ReadInt32(in); 
		ReadInt32(in); 
		wHeader.length         = (uint32)ReadInt32(in);
		wHeader.numTables      = (uint16)ReadInt16(in);

		if(ReadInt16(in)  != 0)
		{
			
			goto RETURN_BAD_FONT;
		}

		wHeader.totalSfntSize  = (uint32)ReadInt32(in);
		wHeader.majorVersion   = (uint16)ReadInt16(in);
		wHeader.minorVersion   = (uint16)ReadInt16(in);
		wHeader.metaOffset     = (uint32)ReadInt32(in);
		wHeader.metaLength     = (uint32)ReadInt32(in);
		wHeader.metaOrigLength = (uint32)ReadInt32(in);
		wHeader.privOffset     = (uint32)ReadInt32(in);
		wHeader.privLength     = (uint32)ReadInt32(in);

		numTables = wHeader.numTables;
		woff->numTables = (uint16)numTables;
		woff->totalSfntSize = wHeader.totalSfntSize;

		woff->uncompressedData = (uint8 *)tsi_AllocMem(mem, woff->totalSfntSize);
		unCompressedBuffer = woff->uncompressedData;

		
		woff->woffTable = (woffTableDirectory *)tsi_AllocMem(mem, (sizeof(woffTableDirectory) * numTables ));
		if(woff->woffTable != NULL)
		{
			wTables = woff->woffTable;
			for(i = 0; i < numTables; i++)
			{
				wTables[i].tag          = (uint32)ReadInt32(in);
				wTables[i].offset       = (uint32)ReadInt32(in);
				wTables[i].compLength   = (uint32)ReadInt32(in);
				wTables[i].origLength   = (uint32)ReadInt32(in);

				if(wTables[i].compLength > wTables[i].origLength)
				{
					
					goto RETURN_BAD_FONT;
				}

				wTables[i].origChecksum = (uint32)ReadInt32(in);
				if(wTables[i].origLength > maxOriTableLength)
				{
					maxOriTableLength = wTables[i].origLength;
				}

				if(wTables[i].compLength > maxCompTableLength)
				{
					maxCompTableLength = wTables[i].compLength;
				}
			}
		}
	}

	
	sortWoffTable(woff);
	woff->minOffset = woff->woffTable[0].offset;
	woff->maxOriTableLength  = maxOriTableLength;
	woff->maxCompTableLength = maxCompTableLength;
	
	uncompressWoff(mem, in, sfnt, woff);
	woff->inUncompress->userMethod = in->userMethod;
	sfnt->in = woff->inUncompress;
	return woff;

RETURN_BAD_FONT:
	if(woff->woffTable != NULL)
	{
		tsi_DeAllocMem(mem, (void *)woff->woffTable);
	}

	if(woff->uncompressedData != NULL)
	{
		tsi_DeAllocMem(mem, (void *)woff->uncompressedData);
	}

	if(woff != NULL)
	{
		tsi_DeAllocMem(mem, (void *)woff);
	}
	return NULL;

}

void Delete_woffClass(woffClass * woff)
{
	int errCode = 0;
	if(woff != NULL)
	{
		if(woff->woffTable != NULL)
		{
			tsi_DeAllocMem(woff->mem, (void *)woff->woffTable);
		}

		if(woff->inUncompress != NULL)
		{
			Delete_InputStream(woff->inUncompress, &errCode);
		}

		if(woff->uncompressedData != NULL)
		{
			tsi_DeAllocMem(woff->mem, (void *)woff->uncompressedData);
		}

		if(woff != NULL)
		{
			tsi_DeAllocMem(woff->mem, (void *)woff);
		}
	}
}

static void sortWoffTable(woffClass * woff)
{
	
	woffTableDirectory * woffTable = woff->woffTable;
	int numTables = woff->numTables;
	int range,limit;
	int swapValue = 0;
	int k = 0;
	int x = (numTables >> 1) - 1;

	while(x > 0)
	{
		range = 0x01;
		limit = numTables - x;
		while(range != 0x00)
		{
			range = 0x00;
			for(k = 0;((k + x) < numTables) ;k++)
			{
				if(woffTable[k].offset > woffTable[k + x].offset)
				{
					swapValue = woffTable[k].tag;
					woffTable[k].tag = woffTable[k + x].tag;
					woffTable[k + x].tag = swapValue;

					swapValue = woffTable[k].offset;
					woffTable[k].offset = woffTable[k + x].offset;
					woffTable[k + x].offset = swapValue;

					swapValue = woffTable[k].compLength;
					woffTable[k].compLength = woffTable[k + x].compLength;
					woffTable[k + x].compLength = swapValue;

					swapValue = woffTable[k].origLength;
					woffTable[k].origLength = woffTable[k + x].origLength;
					woffTable[k + x].origLength = swapValue;

					swapValue = woffTable[k].origChecksum;
					woffTable[k].origChecksum = woffTable[k + x].origChecksum;
					woffTable[k + x].origChecksum = swapValue;

					range = k;
				}
			}
			limit = range - x;
		}
		x = (x >> 1);
	}
}

void uncompressWoff(tsiMemObject *mem, InputStream *in, sfntClass * sfnt, woffClass * woff)
{
	int i = 0;
	int errCode = 0;
	uint16 numTables = 0;
	register woffTableDirectory * wTables = NULL;
	uint8 * originalBuffer = NULL;
	uint8 * compBuffer = NULL;
	uint32 originalLength = 0;
	uint8 * oriUnCompBuffer = NULL;
	int newOffset = 0;
	sfnt_OffsetTable *offsetTable = NULL;
	T2K_UnCompress userMethod;

	userMethod = in->userMethod;
	wTables = woff->woffTable;
	oriUnCompBuffer = woff->uncompressedData;
	newOffset = woff->minOffset;
	offsetTable = NULL;

	newOffset = 0;
	CLIENT_ASSERT(userMethod != NULL);

	numTables = woff->numTables;
	originalBuffer = (uint8 *)tsi_AllocMem(mem, sizeof(uint8) * woff->maxOriTableLength);
	compBuffer     = (uint8 *)tsi_AllocMem(mem, sizeof(uint8) * woff->maxCompTableLength);

	sfnt->offsetTable0 = (sfnt_OffsetTable *)tsi_AllocMem( mem, sizeof( sfnt_OffsetTable ) );
	offsetTable = sfnt->offsetTable0;
	offsetTable->numOffsets = numTables;
	offsetTable->mem = mem;
	offsetTable->table = (sfnt_DirectoryEntry *)tsi_AllocMem( mem, numTables * sizeof(sfnt_DirectoryEntry) );

	for(i = 0; i < numTables; i++)
	{
		offsetTable->table[i].checkSum = wTables[i].origChecksum;
		offsetTable->table[i].length = wTables[i].origLength;
		offsetTable->table[i].tag = wTables[i].tag;
		offsetTable->table[i].offset = newOffset;
		newOffset += ((offsetTable->table[i].length + 3) & ~0x03);

		
		CLIENT_MEMSET(originalBuffer, 0, woff->maxOriTableLength);
		Seek_InputStream(in, 0);
		originalLength = wTables[i].origLength;
		Seek_InputStream(in, wTables[i].offset);
		ReadSegment(in, compBuffer, wTables[i].compLength);

		if(originalLength == wTables[i].compLength)
		{
			CLIENT_MEMCPY(originalBuffer, compBuffer, originalLength);
		}
		else
		{
			errCode = userMethod(originalBuffer, &originalLength, compBuffer ,wTables[i].compLength);
			if((errCode != 0x00) || (originalLength > wTables[i].origLength))
			{
				
				continue;
			}
		}

		
		CLIENT_MEMCPY(oriUnCompBuffer, originalBuffer, ((originalLength + 3) & ~0x03));
		oriUnCompBuffer += ((originalLength + 3) & ~0x03);
	}

	tsi_DeAllocMem(mem, (void *)originalBuffer);
	tsi_DeAllocMem(mem, (void *)compBuffer);

	
	woff->inUncompress = New_InputStream3(mem, woff->uncompressedData, woff->totalSfntSize, &errCode);
}
#endif 

