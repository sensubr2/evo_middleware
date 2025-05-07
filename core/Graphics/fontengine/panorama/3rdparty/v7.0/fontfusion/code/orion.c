/*
 * ORION.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila, Robert Eggers, Mike Dewsnap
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
#include FF_SCODER_HEADER
#include FF_ORION_HEADER

#ifdef ENABLE_ORION

OrionModelClass *New_OrionModelClassFromStream( tsiMemObject *mem, InputStream *in )
{
	int i, j;
	uint8 major, minor;

	OrionModelClass *t	= (OrionModelClass *) tsi_AllocMem( mem, sizeof( OrionModelClass ) );
	t->mem				= mem;

	major			= ReadUnsignedByteMacro( in );
	minor			= ReadUnsignedByteMacro( in );
	t->num_eb1		= ReadUnsignedByteMacro( in );
	t->num_e		= ReadUnsignedByteMacro( in );

	t->num_eb2		= t->num_e - t->num_eb1 - 1;

	CLIENT_ASSERT( major 		== ORION_MAJOR_VERSION );
	CLIENT_ASSERT( minor 		== ORION_MINOR_VERSION );
	

	t->copy		= (SCODER **)tsi_AllocMem( mem, t->num_eb1 * sizeof( SCODER * ) );
	t->literal	= (SCODER **)tsi_AllocMem( mem, t->num_e   * sizeof( SCODER * ) );

	t->control	= New_SCODER_FromStream( mem, in );
	t->ep		= New_SCODER_FromStream( mem, in );

	for ( i = 0; i < t->num_eb1; i++ ) {
		 t->copy[i] = New_SCODER_FromStream( mem, in );
	}

	for ( i = 0; i < t->num_e; i++ ) {
		t->literal[i] = New_SCODER_FromStream( mem, in );
	}

	t->dx		= (int16*)tsi_AllocMem( mem, t->num_eb1 * 256 * sizeof(int16) );
	t->dy		= (int16*)tsi_AllocMem( mem, t->num_eb1 * 256 * sizeof(int16) );
	t->onCurve	=  (int8*)tsi_AllocMem( mem, t->num_eb1 * 256 * sizeof(int8)  );

	j = t->num_eb1 * 256;
	for ( i = 0; i < j; i++ ) {
		t->onCurve[i] = (int8)ReadDeltaXYValue( in, &(t->dx[i]), &(t->dy[i]) );
	}

	return t; 
}




void Set_OrionState( OrionModelClass *t, int dx, int dy, int8 onCurve )
{
	int adx, ady, OrionState;

	adx = dx; ady = dy;
	if ( adx < 0 ) adx = -adx;
	if ( ady < 0 ) ady = -ady;
	if ( adx > ady ) {
		OrionState = dx >= 0 ? 0 : 4;
	} else {
		OrionState = dy >= 0 ? 2 : 6;
	}
	if ( !onCurve ) OrionState |= 1;
	OrionState = OrionState % t->num_eb1;
	CLIENT_ASSERT( OrionState < t->num_eb1 );
	t->OrionState = OrionState;
}


void Delete_OrionModelClass( OrionModelClass *t )
{
	if ( t != NULL ) {
		int i;

		for ( i = 0; i < t->num_e; i++ ) {
			Delete_SCODER( t->literal[i] );
		}

		for ( i = 0; i < t->num_eb1; i++ ) {
			Delete_SCODER( t->copy[i] );
		}
		tsi_DeAllocMem( t->mem, (void*)t->literal );
		tsi_DeAllocMem( t->mem, (void*)t->copy );
		Delete_SCODER( t->control );
		Delete_SCODER( t->ep );
		tsi_DeAllocMem( t->mem, (void*)t->dx );
		tsi_DeAllocMem( t->mem, (void*)t->dy );
		tsi_DeAllocMem( t->mem, (void*)t->onCurve );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#endif 




