/* PANORAMAFONT_USED */
/*
 * SNIFFER.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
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

#include "syshead.h"

/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "t2k.h"
#ifdef ENABLE_SPD
#include "spdread.h"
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

	return FONT_TYPE_UNKNOWN;
}


int16 FF_FontTypeFromStream(InputStream *in, int *errCode)
{
	if ( (*errCode = setjmp(in->mem->env)) == 0 )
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


	if (isMe)
	{
	sfnt_DirectoryEntry *tmpEntry;
	sfntClass *tmp_sfnt;
	tsiMemObject *tmp_mem;
	int errCode;


		isMe = 0;


		Seek_InputStream( in, 0 );

		tmp_mem = tsi_NewMemhandler( &errCode );

		tmp_sfnt = (sfntClass *) tsi_AllocMem( tmp_mem, sizeof( sfntClass ) );

		tmp_sfnt->offsetTable0 = New_sfnt_OffsetTable( tmp_mem, in );


		tmpEntry = GetTableDirEntry_sfntClass( tmp_sfnt, tag_DSIG );

#ifdef ENABLE_CFF
		if (tmpEntry == NULL)
		{

			tmpEntry = GetTableDirEntry_sfntClass( tmp_sfnt, tag_CFF );
		}
#endif


		isMe = (tmpEntry != NULL);


		Delete_sfnt_OffsetTable( tmp_sfnt->offsetTable0 );
		tsi_DeAllocMem( tmp_mem, (void*)tmp_sfnt );
		tsi_DeleteMemhandler( tmp_mem );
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
	tsiMemObject *tmp_mem;
	int errCode;


		isMe = 0;


		Seek_InputStream( in, 0 );

		tmp_mem = tsi_NewMemhandler( &errCode );

		tmp_sfnt = (sfntClass *) tsi_AllocMem( tmp_mem, sizeof( sfntClass ) );

		tmp_sfnt->offsetTable0 = New_sfnt_OffsetTable( tmp_mem, in );


		isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_IndexToLoc ) != NULL);


		if (!isMe) {
			isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_sloc ) != NULL);
		}


		if (!isMe)
		{

			isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_EBDT ) != NULL);


			if (!isMe) {
				isMe = (GetTableDirEntry_sfntClass( tmp_sfnt, tag_bloc ) != NULL);
			}
		}


		Delete_sfnt_OffsetTable( tmp_sfnt->offsetTable0 );
		tsi_DeAllocMem( tmp_mem, (void*)tmp_sfnt );
		tsi_DeleteMemhandler( tmp_mem );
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
int		isMe;
int8	aBuffer[16], idx;

	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 16 );

	idx = 0;
	while ( (aBuffer[idx] != '%') && (idx < 13))
		idx++;

	isMe = (int)(((aBuffer[idx] == '%') && (aBuffer[idx+1] == '!')));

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
	ReadSegment( in, (void *)aBuffer, 9 );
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







