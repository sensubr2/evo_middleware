/* PANORAMAFONT_USED */
/*
 * TSIMEM.C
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

/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "syshead.h"


#include "dtypes.h"
#include "tsimem.h"
#include "config.h"


#define MAGIC1	0xab1500ff
#define MAGIC2	0xa5a55a5a
#define MAGIC3	0xaa53C5aa
#define MAGIC4	0x5a
#define MAGIC5	0xf0




void tsi_Error( tsiMemObject *t, int errcode )
{
	if (t != NULL) {
		t->state = T2K_STATE_DEAD;
		longjmp( t->env, errcode );
	}
}

tsiMemObject *tsi_NewCustomSizeMemhandler( int *errCode, int max_pointers )
{
tsiMemObject *t;
register int i;

	assert( max_pointers != 0 );
	assert( errCode != NULL );
	*errCode = 0;
	t = (tsiMemObject *)CLIENT_MALLOC( sizeof( tsiMemObject ) );

	if ( t != NULL ) {
		t->stamp1 = MAGIC1;
		t->state  = T2K_STATE_ALIVE;
		t->stamp2 = MAGIC2;

		t->numPointers = 0;
		t->maxPointers = max_pointers;

		t->ii = 0;
		t->base = (void **)CLIENT_MALLOC( sizeof( void *) * t->maxPointers );

		if ( t->base != NULL ) {
			for ( i = 0; i < t->maxPointers; i++ ) {
				t->base[i] = NULL;
			}
		} else {
			CLIENT_FREE( t ); t = NULL;
			*errCode = T2K_ERR_MEM_MALLOC_FAILED;
		}
	} else {
		*errCode = T2K_ERR_MEM_MALLOC_FAILED;
	}

	if (t != NULL)
	{

#ifdef TRACK_RAM
		t->totRAM = (int32)(sizeof( tsiMemObject ) + sizeof( void *) * t->maxPointers);
		t->maxRAM = t->totRAM;
#endif

		for ( i = 0; i < T2K_MAX_FAST_BLOCKS; i++ ) {
			t->fast_base[i] = NULL;
			t->fast_size[i] = 0;
			t->fast_free[i] = true;
		}
	}

	return t;
}

tsiMemObject *tsi_NewMemhandler( int *errCode )
{

		assert(sizeof(int8) == 1);
		assert(sizeof(uint8) == 1);
		assert(sizeof(int16) == 2);
		assert(sizeof(uint16) == 2);

        assert(sizeof(int32) == 4);
		assert(sizeof(uint32) == 4);
#if 0  /*ENABLE_LP64_SUPPORT*/ //reverting  this because of  regression on runtime. epg crash is observed
		assert(sizeof(F26Dot6) == 8);
		assert(sizeof(F16Dot16) == 8);
#else
		assert(sizeof(F26Dot6) == 4);
		assert(sizeof(F16Dot16) == 4);
#endif /*ENABLE_LP64_SUPPORT*/
		assert(sizeof(uintptr_w) == sizeof(uint8 *));

	return tsi_NewCustomSizeMemhandler( errCode, 501 );
}

void *tsi_FastAllocN(  register tsiMemObject *t, size_t size, int N )
{
register void *p;

	assert( N < T2K_MAX_FAST_BLOCKS );
	if ( t->fast_free[N] ) {
		t->fast_free[N] = false;
		if ( size > t->fast_size[N] ) {
			tsi_DeAllocMem( t, t->fast_base[N] );
			t->fast_base[N]	= tsi_AllocMem( t, size );
			t->fast_size[N]	= size;
		}
		p = t->fast_base[N];
	} else {
		p = tsi_AllocMem( t, size );
	}

	return p;
}

void tsi_FreeFastMemBlocks( tsiMemObject *t )
{
register int i;

	for ( i = 0; i < T2K_MAX_FAST_BLOCKS; i++ ) {
		assert( t->fast_free[i] );
		tsi_DeAllocMem( t, t->fast_base[i] );
		t->fast_base[i] = NULL;
		t->fast_size[i] = 0;
		t->fast_free[i] = true;
	}
}


void tsi_DeleteMemhandler( tsiMemObject *t )
{
#ifdef OLD
	tsi_Assert( t, t->stamp1 == MAGIC1 && t->stamp2 == MAGIC2 , T2K_ERR_BAD_MEM_STAMP );
	tsi_Assert( t, t->numPointers == 0, T2K_ERR_MEM_LEAK );
#endif

	assert( t->stamp1 == MAGIC1 && t->stamp2 == MAGIC2 );
	tsi_FreeFastMemBlocks( t );
	assert( t->numPointers == 0 );

#ifdef TRACK_RAM
	t->totRAM -= (sizeof( tsiMemObject ) + sizeof( void *) * t->maxPointers);
	printf("********************\n" );
	printf("t->totRAM = %d\n", t->totRAM );
	printf("t->maxRAM = %d\n", t->maxRAM );
	printf("********************\n" );
#endif

	CLIENT_FREE( t->base );
	CLIENT_FREE( t );
}

void tsi_EmergencyShutDown( tsiMemObject *t )
{
	if ( t != NULL ) {
		register int i, maxPointers = t->maxPointers;
		register void **base = t->base;

		for ( i = 0; i < maxPointers; i++ ) {
			if ( base[i] != NULL ) {
				CLIENT_FREE( base[i] );
			}
		}

		CLIENT_FREE( base );
		CLIENT_FREE( t );
	}
}



#if defined(OS400)

#define headerSize ((((3*sizeof(uint32) ))/16+1)*16)
#else

#define headerSize ((((3*sizeof(uint32) ))/16+1)*16)

#endif

#define tailSize (sizeof(int8) + sizeof(int8))

#ifdef BIG_TEST
void tsi_ValidatePointer( register tsiMemObject *t, void *pIn );
void tsi_ValidatePointer( register tsiMemObject *t, void *pIn )
{
register uint32 *plong;
int err;
int8 *p = (int8*)pIn;
uint32 size;

	tsi_Assert( t, t != NULL, T2K_ERR_NULL_MEM );

	p -= headerSize;
	plong = (uint32*)p;

	err = ( plong[0] != MAGIC3 );
	if ( err == 0 ) {
		size = plong[1];
		err |= ( ((uint8*)p)[headerSize + size] 		!= MAGIC4 );
		err |= ( ((uint8*)p)[headerSize + size + 1] 	!= MAGIC5 );
	}

	tsi_Assert( t, err == 0, T2K_ERR_MEM_INVALID_PTR );
}

void  tsi_ValidateMemory( register tsiMemObject *t )
{
register int	i, maxPointers;
register void	**base;

	tsi_Assert( t, t != NULL, T2K_ERR_NULL_MEM );

	base = t->base;
	maxPointers = t->maxPointers;
	for ( i = 0; i < maxPointers; i++ ) {
		if ( base[i] != NULL ) {
			tsi_ValidatePointer( t, (int8*)base[i] + headerSize );
		}
	}
}
#endif




void *tsi_AllocMem( register tsiMemObject *t, size_t size )
{
register int	i, maxPointers;
register uint8	*p;
register uint32	*plong;
register void	**base;

#ifdef BIG_TEST
	tsi_ValidateMemory( t );
#endif

	tsi_Assert( t, t != NULL, T2K_ERR_NULL_MEM );


	p = (uint8*)CLIENT_MALLOC( headerSize + size + tailSize );
	tsi_Assert( t, p != NULL, T2K_ERR_MEM_MALLOC_FAILED );

#ifdef TRACK_RAM
	t->totRAM += headerSize + size + tailSize;
	if ( t->totRAM > t->maxRAM )
		t->maxRAM = t->totRAM;
#endif

	plong = (uint32*)p;

	plong[0] = MAGIC3;
	plong[1] = size;
	p[headerSize + size]	= (uint8)MAGIC4;
	p[headerSize + size+1]	= (uint8)MAGIC5;

	tsi_Assert( t, t->numPointers < t->maxPointers, T2K_ERR_MEM_TOO_MANY_PTRS );

	base = t->base;
	maxPointers = t->maxPointers;

	{
		register uint32 index;

		index = t->ii;
		for ( i = 0; i < maxPointers; i++ ) {
			if ( base[index] == NULL ) {
				base[index] = p;
				plong[2] = index;
				t->numPointers++;
				break;
			}
			index = (index + 1 ) % maxPointers;
		}
		t->ii = index;
	}

	tsi_Assert( t, i < maxPointers, T2K_ERR_MEM_BAD_LOGIC );

#ifdef ZAP_MEMORY
	{
		assert( false );
		for ( i = 0; i < size; i++ )  {
			((int8*)p)[i+headerSize] = 0x5a;
		}
	}
#endif

	return (p+headerSize);
}



void *tsi_ReAllocMem( register tsiMemObject *t, void *pIn, size_t size2 )
{
register int	i, maxPointers;
register void	**base;
register uint32	*plong;
uint8			*p = (uint8*)pIn;
uint32			size1;

#ifdef BIG_TEST
	tsi_ValidateMemory( t );
#endif

	if ( p != NULL ) {
		p -= headerSize;
		plong = (uint32*)p;

		tsi_Assert( t, plong[0] == MAGIC3, T2K_ERR_BAD_MEM_STAMP );

		size1 = plong[1];
		tsi_Assert( t, ((uint8*)p)[headerSize + size1]		== MAGIC4, T2K_ERR_BAD_MEM_STAMP );
		tsi_Assert( t, ((uint8*)p)[headerSize + size1 + 1]	== MAGIC5, T2K_ERR_BAD_MEM_STAMP );

		base = t->base;
		maxPointers = t->maxPointers;
		tsi_Assert( t, t->numPointers > 0 && t->numPointers <= maxPointers, T2K_ERR_BAD_PTR_COUNT );


		i = (int)plong[2];
		assert( base[i] == p );
		base[i] = CLIENT_REALLOC( p, headerSize + size2 + tailSize );

#ifdef TRACK_RAM
		t->totRAM -= size1;
		t->totRAM += size2;
		if ( t->totRAM > t->maxRAM )
			t->maxRAM = t->totRAM;
#endif

		p = (uint8*)base[i];
		tsi_Assert( t, p != NULL, T2K_ERR_MEM_REALLOC_FAILED );

		plong = (uint32*)p;
		tsi_Assert( t, plong[0] == MAGIC3, T2K_ERR_BAD_MEM_STAMP );
		plong[1] = size2;

		p[headerSize + size2]	= (uint8)MAGIC4;
		p[headerSize + size2+1]	= (uint8)MAGIC5;
		tsi_Assert( t, i < t->maxPointers, T2K_ERR_MEM_BAD_PTR );

		return (p+headerSize);
	}

	return NULL;
}



void tsi_DeAllocMem( register tsiMemObject *t, void *pIn )
{
register void	**base;
register uint32	*plong;
int8			*p = (int8*)pIn;
uint32			size, index;

#ifdef BIG_TEST
	assert( false );
	tsi_ValidateMemory( t );
#endif

	assert(t != NULL);
	if ( p != NULL ) {
		p -= headerSize;
		plong = (uint32*)p;

		tsi_Assert( t, plong[0] == MAGIC3, T2K_ERR_BAD_MEM_STAMP );

		size = plong[1];
		tsi_Assert( t, ((uint8*)p)[headerSize + size]		== MAGIC4, T2K_ERR_BAD_MEM_STAMP );
		tsi_Assert( t, ((uint8*)p)[headerSize + size + 1]	== MAGIC5, T2K_ERR_BAD_MEM_STAMP );

#ifdef ZAP_MEMORY
		{
			int i;
			for ( i = 0; i < size; i++ )  {
				((int8*)pIn)[i] = 0xa5;
			}

		}
#endif

		base = t->base;

		index = plong[2];

		tsi_Assert( t, base[index] == p, T2K_ERR_MEM_BAD_PTR );

		base[index] = NULL;
		t->numPointers--;

		CLIENT_FREE(p);

#ifdef TRACK_RAM
		t->totRAM -= (headerSize+size+tailSize);
#endif

	}
}










