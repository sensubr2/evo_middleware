/*
	$Header: /home/archive/FontFusion/FontFusion/core/sniffer.c,v 1.21 2012/01/19 21:11:59 sflynn Exp $

 * sniffer.c
 * Font Fusion Copyright (c) 1999-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Robert Eggers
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
#include FF_T2K_HEADER

#ifdef ENABLE_SPD
#include FF_SPDREAD_HEADER
#endif


sfnt_OffsetTable *New_sfnt_OffsetTable( tsiMemObject *mem, InputStream *in );
void Delete_sfnt_OffsetTable( sfnt_OffsetTable *t );


static int IsTT(InputStream *in);

#ifdef ENABLE_OTF
static int IsOTF(InputStream *in);
#endif

#ifdef ENABLE_PFR
static int IsPFR(InputStream *in);
#endif

#ifdef ENABLE_T1
static int IsT1(InputStream *in);
#endif

#ifdef ENABLE_CFF
static int IsCFF(InputStream *in);
#endif

#ifdef ENABLE_PCL
static int IsPCLEO(InputStream *in);
#endif

#ifdef ENABLE_PCLETTO
static int IsPCLETTO(InputStream *in);
#endif

#ifdef ENABLE_SPD
static int IsSPD(InputStream *in);
#endif

#ifdef ENABLE_BDF
static int IsBDF(InputStream *in);
#endif

#ifdef ENABLE_MAC_RFORK
static int IsRFork(InputStream * in);
#endif

#ifdef ENABLE_WINFNT
static int IsWinFnt(InputStream * in);
#endif

#ifdef ENABLE_WOFF
static int IsWoff(InputStream * in);
#endif 


int16 ff_FontTypeFromStream(InputStream *in)
{

#ifdef ENABLE_OTF
	
	
	
	if (IsOTF(in))
		return FONT_TYPE_OTF;
#endif

	if (IsTT(in))
		return FONT_TYPE_TT_OR_T2K;

#ifdef ENABLE_PCL
	if (IsPCLEO(in))
		return FONT_TYPE_PCL;
#endif

#ifdef ENABLE_PCLETTO
	if (IsPCLETTO(in))
		return FONT_TYPE_PCLETTO;
#endif

#ifdef ENABLE_PFR
	if (IsPFR(in))
		return FONT_TYPE_PFR;
#endif

#ifdef ENABLE_CFF
	if (IsCFF(in))
		return FONT_TYPE_2;
#endif

#ifdef ENABLE_T1
	if (IsT1(in))
		return FONT_TYPE_1;
#endif

#ifdef ENABLE_SPD
	if (IsSPD(in))
		return FONT_TYPE_SPD;
#endif

#ifdef ENABLE_BDF
    if(IsBDF(in))
		return FONT_TYPE_BDF;
#endif

#ifdef ENABLE_MAC_RFORK
	if(IsRFork(in))
		return FONT_TYPE_RFORK;
#endif

#ifdef ENABLE_WINFNT
	if(IsWinFnt(in))
		return FONT_TYPE_WINFNT;
#endif

#ifdef ENABLE_WOFF
	if(IsWoff(in))
		return FONT_TYPE_WOFF;
#endif

	return FONT_TYPE_UNKNOWN;
}


int16 FF_FontTypeFromStream(InputStream *in, int *errCode)
{
	if ( (*errCode = CLIENT_SETJMP(in->mem->env)) == 0 )
	{ 
		return ff_FontTypeFromStream(in);
	}
	else
	{ 
		tsi_EmergencyShutDown(in->mem);
		return (int16)*errCode;
	}
}

#ifdef ENABLE_PCL
static int IsPCLEO(InputStream *in)
{
int		isMe;
uint8	aBuffer[10];
int16	temp16;

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 3 );
	isMe = (int)(((aBuffer[0] == 0x1b) && (aBuffer[1] == 0x29) && (aBuffer[2] == 0x73) ));

	if (isMe)
	{
		do
		{
			aBuffer[0] = ReadUnsignedByteMacro(in);
		} while (aBuffer[0] != 'W');

		temp16 = ReadInt16(in);
		isMe = (int)(temp16 != 72);	
	}

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif

#ifdef ENABLE_PCLETTO
static int IsPCLETTO(InputStream *in)
{
int		isMe;
uint8	aBuffer[10];
int16	temp16;

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 3 );
	isMe = (int)(((aBuffer[0] == 0x1b) && (aBuffer[1] == 0x29) && (aBuffer[2] == 0x73) ));

	if (isMe)
	{
		do
		{
			aBuffer[0] = ReadUnsignedByteMacro(in);
		} while (aBuffer[0] != 'W');

		temp16 = ReadInt16(in);
		isMe = (int)(temp16 == 72);	
	}

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif

#ifdef ENABLE_PFR
static int IsPFR(InputStream *in)
{
int		isMe;
uint8	aBuffer[10];

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );
	isMe = (int)(((aBuffer[0] == (uint8)'P') && (aBuffer[1] == (uint8)'F') && (aBuffer[2] == (uint8)'R') ));

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif

#ifdef ENABLE_OTF
static int IsOTF(InputStream *in)
{
int		isMe;
uint8	aBuffer[10];

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );

	
	isMe = (int)(((aBuffer[0] == (uint8)0x00)  &&
				 ((aBuffer[1] == (uint8)0x01)  ||
				  (aBuffer[1] == (uint8)0x02)) &&
				  (aBuffer[2] == (uint8)0x00)  &&
				  (aBuffer[3] == (uint8)0x00)  ));

	if (!isMe)	
		isMe = (int)(((aBuffer[0] == (uint8)'O') &&
					  (aBuffer[1] == (uint8)'T') &&
					  (aBuffer[2] == (uint8)'T') &&
					  (aBuffer[3] == (uint8)'O') ));

	if (!isMe)	
		isMe = (int)(((aBuffer[0] == (uint8)'t') &&
					  (aBuffer[1] == (uint8)'t') &&
					  (aBuffer[2] == (uint8)'c') &&
					  (aBuffer[3] == (uint8)'f') ));

	
	if (isMe)
	{
	sfnt_DirectoryEntry *tmpEntry;
	sfntClass *tmp_sfnt;

		
		isMe = 0;

		
		Seek_InputStream( in, 0 );
		
		tmp_sfnt = (sfntClass *) tsi_AllocMem( in->mem, sizeof( sfntClass ) );

		
		if (tmp_sfnt != NULL) {

			
			tmp_sfnt->offsetTable0 = New_sfnt_OffsetTable( in->mem, in );

			
			tmpEntry = GetTableDirEntry_sfntClass( tmp_sfnt, tag_DSIG );

#ifdef ENABLE_CFF
			if (tmpEntry == NULL)
			{
				
				tmpEntry = GetTableDirEntry_sfntClass( tmp_sfnt, tag_CFF );
			}
#endif

#ifdef ENABLE_OPENTYPE_VERT
			if (tmpEntry == NULL)
			{
				
				tmpEntry = GetTableDirEntry_sfntClass( tmp_sfnt, tag_GSUB );
			}
#endif

			
			isMe = (tmpEntry != NULL);

			
			Delete_sfnt_OffsetTable( tmp_sfnt->offsetTable0 );
			tsi_DeAllocMem( in->mem, (void*)tmp_sfnt );
		}
	}

	Seek_InputStream( in, 0 );
	return isMe;

}
#endif 

static int IsTT(InputStream *in)
{
int		isMe;
uint8	aBuffer[10];

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );

	
	isMe = (int)(((aBuffer[0] == (uint8)0x00)  &&
				 ((aBuffer[1] == (uint8)0x01)  ||
				  (aBuffer[1] == (uint8)0x02)) &&
				  (aBuffer[2] == (uint8)0x00)  &&
				  (aBuffer[3] == (uint8)0x00)  ));

	
	if (!isMe)
		isMe = (int)(((aBuffer[0] == (uint8)'O') &&
					  (aBuffer[1] == (uint8)'T') &&
					  (aBuffer[2] == (uint8)'T') &&
					  (aBuffer[3] == (uint8)'O') ));

	
	
	if (isMe)
	{
	sfntClass *tmp_sfnt;

		
		isMe = 0;

		
		Seek_InputStream( in, 0 );
		
		tmp_sfnt = (sfntClass *) tsi_AllocMem( in->mem, sizeof( sfntClass ) );

		
		if (tmp_sfnt != NULL) {

			
			tmp_sfnt->offsetTable0 = New_sfnt_OffsetTable( in->mem, in );

			
			isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_IndexToLoc ) != NULL);

#ifdef ENABLE_T2KS
			
			if (!isMe) {
				isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_sloc ) != NULL);
			}
#endif 

			
			if (!isMe)
			{
				
				isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_EBDT ) != NULL);

				
				if (!isMe) {
					isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_bloc ) != NULL);
				}
			}

			
			Delete_sfnt_OffsetTable( tmp_sfnt->offsetTable0 );
			tsi_DeAllocMem( in->mem, (void*)tmp_sfnt );
		}
	}


	
	if (!isMe)
		isMe = (int)(((aBuffer[0] == (uint8)'t') &&
					  (aBuffer[1] == (uint8)'t') &&
					  (aBuffer[2] == (uint8)'c') &&
					  (aBuffer[3] == (uint8)'f') ));

	
	if (!isMe)
		isMe = (int)(((aBuffer[0] == (uint8)'t') &&
					  (aBuffer[1] == (uint8)'r') &&
					  (aBuffer[2] == (uint8)'u') &&
					  (aBuffer[3] == (uint8)'e') ));

	Seek_InputStream( in, 0 );
	return isMe;
}

#ifdef ENABLE_T1
static int IsT1(InputStream *in)
{
int		isMe = 0;
int8	aBuffer[16], idx;

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 16 );

	idx = 0;
	while (idx < 13)
	{
		if(aBuffer[idx] == '%')
		{
			if(idx < 12)
			{
		idx++;

				if(aBuffer[idx] == '!')
				{
					isMe = 1;
					break;
				}
			}
		}
		
		idx++;
	}

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif 

#ifdef ENABLE_CFF
#define bufSize 150
static int IsCFF(InputStream *in)
{
int		isMe =true;
uint8	aBuffer[bufSize];

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8*)&aBuffer[0], bufSize );

	if ( (aBuffer[0] != (uint8)0x01) ||
		 ( ( 4 + aBuffer[2] ) >= bufSize ) ||
		 ( aBuffer[4 + aBuffer[2] ] == 0 ) ||
		 ( aBuffer[4 + aBuffer[2] ] >= bufSize - ( 4 + aBuffer[2] ) ) ||
		 (   aBuffer[ aBuffer[4 + aBuffer[2] ] + 4 + aBuffer[2] ] !=0 ) )
		isMe = false;

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif 

#ifdef ENABLE_SPD
static int IsSPD(InputStream *in)
{
int		isMe = false;
uint32	tmpuint32;

	Seek_InputStream( in, FH_FMVER + 4 );

	if ( SizeInStream(in) >= 4 ) {
		tmpuint32 = (uint32)ReadInt32(in);

		if (tmpuint32 == 0x0d0a0000)
			isMe = true;
	}

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif 

#ifdef ENABLE_BDF
static int IsBDF(InputStream *in)
{
	int isMe = false;
	int8 aBuffer[9];
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)aBuffer, 9 );
	isMe = (int)(((aBuffer[0] == 'S') &&
				  (aBuffer[1] == 'T') &&
				  (aBuffer[2] == 'A') &&
				  (aBuffer[3] == 'R') &&
				  (aBuffer[4] == 'T') &&
				  (aBuffer[5] == 'F') &&
				  (aBuffer[6] == 'O') &&
				  (aBuffer[7] == 'N') &&
				  (aBuffer[8] == 'T') ));

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif 

#ifdef ENABLE_MAC_RFORK
static int IsRFork(InputStream * in)
{
	uint32 mapOffset;
	uint32 dataOffset;
	uint32 dataLength;
	uint32 typeList;

	if((in->pos + 16) < in->maxPos)
	{
		dataOffset = (uint32)ReadInt32(in);
		mapOffset = (uint32)ReadInt32(in);
		dataLength = (uint32)ReadInt32(in);

		if ( (dataOffset >= in->maxPos) || (mapOffset >= in->maxPos) || ((dataOffset + dataLength) != mapOffset)) {
			return 0;
		}

		if(mapOffset + 20 < in->maxPos)
		{
			Seek_InputStream( in, mapOffset + 16 + 4  + 2  + 2 );

			typeList = (uint16)ReadInt16(in);

			if((typeList > 0) && ((mapOffset + typeList) < in->maxPos))
			{
				mapOffset = mapOffset + typeList;
				Seek_InputStream( in, mapOffset);
				
				
				if(FF_RforkGetSubCount(in, 0x73666e74 ) > 0)
				{
					return 1;
				}
			}
		}
	}

	return 0;

}
#endif 

#ifdef ENABLE_WINFNT
extern int16 ReadLittleInt16(InputStream * in);
extern int32 ReadLittleInt32(InputStream * in);
extern uint32 Seek_WinFntFontFile(InputStream *in, int32 fontNum, uint16 *isFonFile, uint16 * numFonts);

static int IsWinFnt(InputStream * in)
{
	uint16 version, isFonFile = 1;
	uint32 fntFileOffset;
	uint16 numFonts = 0;

	
	fntFileOffset = Seek_WinFntFontFile(in, 0, &isFonFile, &numFonts);
	
	
	if(isFonFile && !fntFileOffset)
	{
		return  0;
	}

	Seek_InputStream( in, fntFileOffset );
	version = (uint16)ReadLittleInt16(in);

	if((version == 0x200) || (version == 0x300))
	{
		
		
		
		

		if((uint32)ReadLittleInt32(in) <= in->maxPos)
		{
			Seek_InputStream(in, in->pos + 60 );
			
			
			
			
			
			if ( !(uint16)ReadLittleInt16(in))
			{
				return 1;
			}
		}
	}

	return 0;
}
#endif 

#ifdef ENABLE_WOFF
static int IsWoff(InputStream * in)
{
	int isMe = 0;
	int8 aBuffer[4];
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)aBuffer, 4 );
	isMe = (int)( (aBuffer[0] == 'w') && (aBuffer[1] == 'O') &&
				 (aBuffer[2] == 'F') && (aBuffer[3] == 'F') );

	Seek_InputStream( in, 0 );
	return isMe;
}
#endif 




