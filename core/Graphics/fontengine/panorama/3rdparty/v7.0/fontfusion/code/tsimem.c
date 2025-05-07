/*
	$Header: /home/archive/FontFusion/FontFusion/core/tsimem.c,v 1.15 2012/01/19 21:11:59 sflynn Exp $

 * tsimem.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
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


#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER


#define MAGIC1	0xab1500ff
#define MAGIC2	0xa5a55a5a
#define MAGIC3	0xaa53C5aa
#define MAGIC4	0x5a
#define MAGIC5	0xf0




void tsi_Error( tsiMemObject *t, int errcode )
{
	if (t != NULL) {
#ifdef CLIENT_ERROR
		CLIENT_ERROR(t, errcode);
#endif
		t->state = T2K_STATE_DEAD;
		CLIENT_LONGJMP( t->env, errcode );
	}
}

#ifndef ENABLE_CLIENT_ALLOC
tsiMemObject *tsi_NewCustomSizeMemhandler( int *errCode, int max_pointers )
#else
tsiMemObject *tsi_NewCustomSizeMemhandler( int *errCode, int max_pointers, tsi_ClientAllocMethod allocPtr, tsi_ClientDeAllocMethod freePtr, tsi_ClientReAllocMethod reallocPtr, void * clientArgs )
#endif 
{
	tsiMemObject *t;
	register int i;

	CLIENT_ASSERT( max_pointers != 0 );
	CLIENT_ASSERT( errCode != NULL );
	*errCode = 0;

#ifndef ENABLE_CLIENT_ALLOC
	t = (tsiMemObject *)CLIENT_MALLOC( sizeof( tsiMemObject ) );
#else
	t = (tsiMemObject *)allocPtr( sizeof( tsiMemObject ), clientArgs );
#endif 

	if ( t != NULL ) 
	{
		t->state  = T2K_STATE_ALIVE;
		
#ifdef ENABLE_MEM_VALIDATION
		t->stamp1 = MAGIC1;
		t->stamp2 = MAGIC2;

		t->numPointers = 0;
		t->maxPointers = max_pointers;
#else
		UNUSED( max_pointers );
#endif 
		
#ifdef ENABLE_CLIENT_ALLOC
		t->allocPtr   = allocPtr;
		t->freePtr    = freePtr;
		t->reallocPtr = reallocPtr;
		t->clientArgs = clientArgs;
#endif 

#ifdef ENABLE_MEM_VALIDATION
		t->ii = 0;

#ifndef ENABLE_CLIENT_ALLOC
		t->base = (void **)CLIENT_MALLOC( sizeof( void *) * t->maxPointers );
#else
		t->base = (void **)allocPtr( sizeof( void *) * t->maxPointers, clientArgs );
#endif 

		if ( t->base != NULL ) {
			for ( i = 0; i < t->maxPointers; i++ ) {
				t->base[i] = NULL;
			}
		} else {
#ifndef ENABLE_CLIENT_ALLOC
			CLIENT_FREE( t );
#else
			freePtr (t, clientArgs);
#endif 
			t = NULL;
			*errCode = T2K_ERR_MEM_MALLOC_FAILED;
		}
#endif 
	} else {
		*errCode = T2K_ERR_MEM_MALLOC_FAILED;
	}

	if (t != NULL)
	{
#ifdef ENABLE_MEM_VALIDATION
#ifdef TRACK_RAM
		t->totRAM = (int32)(sizeof( tsiMemObject ) + sizeof( void *) * t->maxPointers);
		t->maxRAM = t->totRAM;
#endif 
#endif 
		for ( i = 0; i < T2K_MAX_FAST_BLOCKS; i++ ) {
			t->fast_base[i] = NULL;
			t->fast_size[i] = 0;
			t->fast_free[i] = true;
		}
	}

	return t; 
	
}

#ifndef ENABLE_CLIENT_ALLOC
tsiMemObject *tsi_NewMemhandler( int *errCode )
#else
tsiMemObject *tsi_NewMemhandler( int *errCode, tsi_ClientAllocMethod allocPtr, tsi_ClientDeAllocMethod freePtr, tsi_ClientReAllocMethod reallocPtr, void * clientArgs)
#endif 
{
		
		CLIENT_ASSERT(sizeof(int8) == 1);
		CLIENT_ASSERT(sizeof(uint8) == 1);
		CLIENT_ASSERT(sizeof(int16) == 2);
		CLIENT_ASSERT(sizeof(uint16) == 2);
		CLIENT_ASSERT(sizeof(int32) == 4);
		CLIENT_ASSERT(sizeof(uint32) == 4);
		CLIENT_ASSERT(sizeof(F26Dot6) == 4);
		CLIENT_ASSERT(sizeof(F16Dot16) == 4);
		CLIENT_ASSERT(sizeof(uintptr_w) == sizeof(uint8 *));

#ifndef ENABLE_CLIENT_ALLOC
		return tsi_NewCustomSizeMemhandler( errCode, 501 );
#else
		CLIENT_ASSERT((allocPtr != NULL) && (freePtr != NULL) && (reallocPtr != NULL));
		return tsi_NewCustomSizeMemhandler( errCode, 501, allocPtr, freePtr, reallocPtr, clientArgs );
#endif 
}

void *tsi_FastAllocN(  register tsiMemObject *t, size_t size, int N )
{
	register void *p;

	CLIENT_ASSERT( N < T2K_MAX_FAST_BLOCKS );
	if ( t->fast_free[N] ) {
		t->fast_free[N] = false;
		if ( size > t->fast_size[N] ) {
			tsi_DeAllocMem( t, t->fast_base[N] );
			t->fast_base[N]	= tsi_AllocMem( t, size );
			t->fast_size[N]	= (int32)size;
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
		CLIENT_ASSERT( t->fast_free[i] );
		tsi_DeAllocMem( t, t->fast_base[i] );
		t->fast_base[i] = NULL;
		t->fast_size[i] = 0;
		t->fast_free[i] = true;
	}
}


void tsi_DeleteMemhandler( tsiMemObject *t )
{
#ifdef ENABLE_MEM_VALIDATION
#ifdef OLD
	tsi_Assert( t, t->stamp1 == MAGIC1 && t->stamp2 == MAGIC2 , T2K_ERR_BAD_MEM_STAMP );
	tsi_Assert( t, t->numPointers == 0, T2K_ERR_MEM_LEAK ); 
#endif

	CLIENT_ASSERT( t->stamp1 == MAGIC1 && t->stamp2 == MAGIC2 );
	tsi_FreeFastMemBlocks( t );
	CLIENT_ASSERT( t->numPointers == 0 ); 

#ifdef TRACK_RAM
	t->totRAM -= (sizeof( tsiMemObject ) + sizeof( void *) * t->maxPointers);
	printf("********************\n" );
	printf("t->totRAM = %d\n", t->totRAM );
	printf("t->maxRAM = %d\n", t->maxRAM );
	printf("********************\n" );
#endif
#endif 
	
#ifndef ENABLE_CLIENT_ALLOC
#ifdef ENABLE_MEM_VALIDATION
	CLIENT_FREE( t->base );
#endif 
	CLIENT_FREE( t );
#else
#ifdef ENABLE_MEM_VALIDATION
	t->freePtr( t->base, t->clientArgs );
#endif 
	t->freePtr( t, t->clientArgs );
#endif 
	
}

void tsi_EmergencyShutDown( tsiMemObject *t )
{
	if ( t != NULL ) {
#ifdef ENABLE_MEM_VALIDATION
		register int i, maxPointers = t->maxPointers;
		register void **base = t->base;

		for ( i = 0; i < maxPointers; i++ ) {
			if ( base[i] != NULL ) {
#ifndef ENABLE_CLIENT_ALLOC
				CLIENT_FREE( base[i] );
#else
				t->freePtr( base[i], t->clientArgs );
#endif 
			}
		}
#endif 
		
#ifndef ENABLE_CLIENT_ALLOC
#ifdef ENABLE_MEM_VALIDATION
		CLIENT_FREE( base );
#endif 
		CLIENT_FREE( t );
#else
#ifdef ENABLE_MEM_VALIDATION
		t->freePtr( base, t->clientArgs );
#endif 
		t->freePtr( t, t->clientArgs );
#endif 
	}
}



#if defined(OS400)

#define headerSize ((((3*sizeof(uint32) ))/16+1)*16)
#else

#define headerSize ((((3*sizeof(uint32) ))/16+1)*16)

#endif

#define tailSize (sizeof(int8) + sizeof(int8))

#ifdef BIG_TEST
#ifdef ENABLE_MEM_VALIDATION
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
#endif 




void *tsi_AllocMem( register tsiMemObject *t, size_t size )
{
#ifdef ENABLE_MEM_VALIDATION
	register int	i, maxPointers;
	register uint8	*p;
	register uint32	*plong;
	register void	**base;

#ifdef BIG_TEST
	tsi_ValidateMemory( t );
#endif

	tsi_Assert( t, t != NULL, T2K_ERR_NULL_MEM );

	
#ifndef ENABLE_CLIENT_ALLOC
	p = (uint8*)CLIENT_MALLOC( headerSize + size + tailSize );
#else
	p = (uint8*)t->allocPtr( headerSize + size + tailSize, t->clientArgs );
#endif 

	tsi_Assert( t, p != NULL, T2K_ERR_MEM_MALLOC_FAILED );

#ifdef TRACK_RAM
	t->totRAM += headerSize + size + tailSize;
	if ( t->totRAM > t->maxRAM )
		t->maxRAM = t->totRAM;
#endif

	plong = (uint32*)p;

	plong[0] = MAGIC3;
	plong[1] = (int32)size;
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
		CLIENT_ASSERT( false ); 
		for ( i = 0; i < size; i++ )  {
			((int8*)p)[i+headerSize] = 0x5a;
		}
	}
#endif

	return (p+headerSize); 
#else
	
#ifndef ENABLE_CLIENT_ALLOC
	UNUSED(t);
	return CLIENT_MALLOC( size );
#else
	return t->allocPtr( size, t->clientArgs );
#endif 
	
#endif 
}



void *tsi_ReAllocMem( register tsiMemObject *t, void *pIn, size_t size2 )
{
	uint8			*p = (uint8*)pIn;

#ifdef ENABLE_MEM_VALIDATION
	register int	i, maxPointers;
	register void	**base;
	register uint32	*plong;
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
		CLIENT_ASSERT( base[i] == p );

#ifndef ENABLE_CLIENT_ALLOC
		base[i] = CLIENT_REALLOC( p, headerSize + size2 + tailSize );
#else
		base[i] = t->reallocPtr( p, headerSize + size2 + tailSize, t->clientArgs );
#endif 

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
		plong[1] = (uint32)size2;
		
		p[headerSize + size2]	= (uint8)MAGIC4;
		p[headerSize + size2+1]	= (uint8)MAGIC5;
		tsi_Assert( t, i < t->maxPointers, T2K_ERR_MEM_BAD_PTR );

		return (p+headerSize); 
	}

	return NULL; 
#else
#ifndef ENABLE_CLIENT_ALLOC
	UNUSED(t);
	return CLIENT_REALLOC( p, size2);
#else
	return t->reallocPtr( p, size2, t->clientArgs );
#endif 
	
#endif 
	
}



void tsi_DeAllocMem( register tsiMemObject *t, void *pIn )
{
#ifdef ENABLE_MEM_VALIDATION
	register void	**base;
	int8			*p = (int8*)pIn;
	register uint32	*plong;
	uint32			size, index;

#ifdef BIG_TEST
	CLIENT_ASSERT( false );
	tsi_ValidateMemory( t );
#endif

	CLIENT_ASSERT(t != NULL);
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

#ifndef ENABLE_CLIENT_ALLOC
		CLIENT_FREE(p);
#else
		t->freePtr(p,t->clientArgs);
#endif 

#ifdef TRACK_RAM
		t->totRAM -= (headerSize+size+tailSize);
#endif

	}
#else
#ifndef ENABLE_CLIENT_ALLOC
	UNUSED(t);
	CLIENT_FREE(pIn);
#else
	t->freePtr(pIn, t->clientArgs);
#endif 	
#endif 
	
}







