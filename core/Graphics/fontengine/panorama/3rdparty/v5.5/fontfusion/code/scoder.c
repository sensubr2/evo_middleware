/* PANORAMAFONT_USED */
/*
 * SCODER.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila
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

#include "dtypes.h"
#include "config.h"
#include "tsimem.h"
#include "t2kstrm.h"
#include "scoder.h"

#ifdef ENABLE_ORION

void SCODER_SequenceLookUp( SCODER *t )
{
uint8			symbol[ No_of_chars ], thisSymbol;
register int	i, j, k, numSymbols, thisNumSlots;
register uint8	*numBitsUsed = t->numBitsUsed;
uint32			numBits;



	numSymbols = 0;
	for ( numBits = 1; numBits <= t->maxBits; numBits++ ) {
		for ( i = 0; i < No_of_chars; i++ ) {
			if ( numBitsUsed[i] == (uint8)numBits ) {
				symbol[numSymbols++] = (uint8)i;
			}
		}

	}
	assert( numSymbols <= No_of_chars );

	assert( (uint32)(1L << t->maxBits) == t->numEntries );
	for ( k = i = 0; i < numSymbols; i++ ) {
		thisSymbol = symbol[i];
		thisNumSlots = 1L << (t->maxBits - t->numBitsUsed[thisSymbol]);
		assert( k % thisNumSlots ==  0 );
		for ( j = 0; j < thisNumSlots; j++ ) {
			t->LookUpSymbol[k++] = thisSymbol;
		}
		assert( (uint32)k <= t->numEntries );
	}
}



SCODER *New_SCODER_FromStream( tsiMemObject *mem, InputStream *in )
{
int		i;
uint32	maxBits;
uint8	value, bitCategory1, bitCategory2;

SCODER *t = (SCODER *) tsi_AllocMem( mem, sizeof( SCODER ) );

	t->mem				= mem;
	t->numBitsUsed 		= (uint8*)tsi_AllocMem( mem, No_of_chars * sizeof( uint8 ) );

	maxBits = ReadUnsignedByteMacro( in );
	for ( i = 0; i < No_of_chars; ) {
		value				= ReadUnsignedByteMacro( in );
		bitCategory1		= (uint8)(value >> 4);
		bitCategory2		= (uint8)(value & 0x0f);
		t->numBitsUsed[i++]	= (uint8)(bitCategory1 == 15 ? 0 : maxBits - bitCategory1);
		t->numBitsUsed[i++]	= (uint8)(bitCategory2 == 15 ? 0 : maxBits - bitCategory2);
	}
	t->maxBits		= maxBits;
	t->numEntries	= (uint32)(1L << maxBits);
	t->LookUpSymbol	= (uint8*) tsi_AllocMem( mem,t->numEntries * sizeof( uint8 ) );
	t->LookUpBits	= NULL;
	SCODER_SequenceLookUp( t );

	return t;
}



uint8 SCODER_ReadSymbol( register SCODER *t, register InputStream *in )
{
register uint32		tmp;
register uint8		symbol;
register uint32		maxBits		= t->maxBits;
register uint32		bitCountIn	= in->bitCountIn;
register uint32		bitBufferIn	= in->bitBufferIn;


	while ( bitCountIn < maxBits ) {

		tmp         = ReadUnsignedByteMacro( in );

		tmp        <<= 24 - bitCountIn;
		bitBufferIn |= tmp;
		bitCountIn  += 8;
	}
	symbol			= t->LookUpSymbol[ bitBufferIn >> (32 - maxBits) ];
	tmp				= t->numBitsUsed[ symbol ];
	bitCountIn		-= tmp;
	bitBufferIn		<<= tmp;
	in->bitCountIn	= bitCountIn;
	in->bitBufferIn	= bitBufferIn;

	return symbol;
}



void Delete_SCODER( SCODER *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (void*)t->numBitsUsed );
		tsi_DeAllocMem( t->mem, (void*)t->LookUpSymbol );
		tsi_DeAllocMem( t->mem, (void*)t->LookUpBits );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#endif





