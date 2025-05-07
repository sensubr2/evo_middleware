/*
	$Header: /home/archive/FontFusion/FontFusion/core/util.c,v 1.7 2008/07/08 13:02:41 rpasricha Exp $

 * util.c
 * Font Fusion Copyright (c) 1989-2008 all rights reserved by Bitstream Inc.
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
#include FF_UTIL_HEADER



#if 0

uint8 *ReadFileIntoMemory( tsiMemObject *mem, const int8 *fname, uint32 *size )
{
	uint8 *dataPtr;
	int error;
	size_t count;
	FILE *fp;

	CLIENT_ASSERT( fname != NULL );
	fp		= fopen(fname, "rb"); CLIENT_ASSERT( fp != NULL );
	error	= fseek( fp, 0L, SEEK_END ); CLIENT_ASSERT( error == 0 );
	*size	= (uint32)ftell( fp ); CLIENT_ASSERT( ferror(fp) == 0 );
	error	= fseek( fp, 0L, SEEK_SET ); CLIENT_ASSERT( error == 0 ); 
	dataPtr	= (uint32*)tsi_AllocMem( mem, sizeof( int8 ) * *size ); CLIENT_ASSERT( dataPtr != NULL );
	count	= fread( dataPtr, sizeof( int8 ), *size, fp ); CLIENT_ASSERT( ferror(fp) == 0 && count == *size );
	error	= fclose( fp ); CLIENT_ASSERT( error == 0 );
	return	dataPtr; 
}
#endif
#ifdef ENABLE_WRITE

void WriteDataToFile( const int8 *fname, void *dataIn, uint32 size )
{
	int error;
	size_t count;
	FILE *fp	= fopen( fname, "wb" ); CLIENT_ASSERT( fp != NULL );
	count		= fwrite( dataIn, sizeof( int8 ), size, fp ); CLIENT_ASSERT( ferror(fp) == 0 && count == size );
	error		= fclose( fp ); CLIENT_ASSERT( error == 0 );
}
#endif



void util_SortShortArray( int16 *a, int32 n )
{
	register int16 change, tmp;
	register int32 i;

	n--;
	for ( change = 1; change; ) {
		change = 0;
		for ( i = 0; i < n; i++ ) {
			if ( a[i+1] < a[i] ) {
				change = 1;
				
				tmp = a[i];
				a[i] = a[i+1];
				a[i+1] = tmp;
			}
		}
	}
}





F16Dot16 util_FixMul( F16Dot16 mA, F16Dot16 mB )
{
	uint16 mA_Hi, mA_Lo;
	uint16 mB_Hi, mB_Lo;
	uint32 d1, d2, d3;
	F16Dot16 result;
	int sign;


	if ( mA < 0 ) {
		mA = -mA;
		sign = -1;
		if ( mB < 0 ) {
			sign = 1;
			mB = -mB;
		}
	} else {
		sign = 1;
		if ( mB < 0 ) {
			sign = -1;
			mB = -mB;
		}
	}
	

	mA_Hi = (uint16)(mA>>16);
	mA_Lo = (uint16)(mA);
	mB_Hi = (uint16)(mB>>16);
	mB_Lo = (uint16)(mB);

	
	d3  = (uint32)mA_Lo * mB_Lo;		
	d2  = (uint32)mA_Lo * mB_Hi;		
	d2 += (uint32)mA_Hi * mB_Lo;				
	d1  = (uint32)mA_Hi * mB_Hi;		

	result 	 = (F16Dot16)((d1 << 16) + d2 + (d3 >> 16));
	result	*= sign;
	return result; 
}


F16Dot16 util_FixMul26Dot6( F16Dot16 mA, F16Dot16 mB )
{
	uint16 mA_Hi, mA_Lo;
	uint16 mB_Hi, mB_Lo;
	uint32 d1, d2, d3;
	F16Dot16 result;
	int sign;


	if ( mA < 0 ) {
		mA = -mA;
		sign = -1;
		if ( mB < 0 ) {
			sign = 1;
			mB = -mB;
		}
	} else {
		sign = 1;
		if ( mB < 0 ) {
			sign = -1;
			mB = -mB;
		}
	}
	

	mA_Hi = (uint16)(mA>>16);
	mA_Lo = (uint16)(mA);
	mB_Hi = (uint16)(mB>>16);
	mB_Lo = (uint16)(mB);

	
	d3  = (uint32)(mA_Lo * mB_Lo);		
	d2  = (uint32)(mA_Lo * mB_Hi);		
	d2 += mA_Hi * mB_Lo;				
	d1  = (uint32)(mA_Hi * mB_Hi);		

	
	result 	 = (F16Dot16)((d1 << (16+10)) + (d2<<10) + (d3 >> (16-10)));
	result	*= sign;
	return result; 
}



#ifdef OLD
static int32 ShortFracMulTest(int32 a, int16 b)
{
	int negative = 0;
	uint16 al, ah;
	uint32 lowlong, midlong, hilong;

	if (a < 0) { a = -a; negative = 1; }
	if (b < 0) { b = (int16)-b; negative ^= 1; }

	al = (uint16)a; ah = (uint16)(a >> 16);

	midlong = (uint32)(ah * b);
	hilong = midlong & 0xFFFF0000;
	midlong <<= 16;
	midlong += 1 << 13;
	lowlong = (al * b) + midlong;
	if (lowlong < midlong)
		hilong += 0x10000;

	midlong = (lowlong >> 14) | (hilong << 2);
	return (int32)(negative ? -(int32)midlong : midlong);
}
#endif



int32 util_ShortFracMul( int32 mA, int16 mB )
{
	uint16 mA_Hi, mA_Lo;
	uint16 mB_Lo;
	uint32 d2, d3;
	F16Dot16 result;
	int sign;

	

	mB_Lo = (uint16)(mB);
	if ( mA < 0 ) {
		mA = -mA;
		sign = -1;
		if ( mB < 0 ) {
			sign = 1;
			mB_Lo = (uint16)-mB;
		}
	} else {
		sign = 1;
		if ( mB < 0 ) {
			sign = -1;
			mB_Lo = (uint16)-mB;
		}
	}

	mA_Hi = (uint16)(mA>>16);
	mA_Lo = (uint16)(mA);
	

	
	d3  = (uint32)(mA_Lo * mB_Lo);		
	d2  = (uint32)mA_Hi * mB_Lo;				
	


	result 	 = (F16Dot16)((d2<<2) + ((d3+8192) >> (16-2))); 
	result	*= sign;

	
	return result; 
}




F16Dot16 util_FixDiv( F16Dot16 mA, F16Dot16 mB )
{
#ifdef NEWWAY

	int sign;
	uint32 high16, low16;
	F16Dot16 Q;
	uint32 tmp16;

	if ( mA < 0 ) {
		mA = -mA;
		sign = -1;
		if ( mB < 0 ) {
			sign = 1;
			mB = -mB;
		}
	} else {
		sign = 1;
		if ( mB < 0 ) {
			sign = -1;
			mB = -mB;
		}
	}

	high16 = (uint32)mA / (uint32)mB;
	low16  = (uint32)mA % (uint32)mB;
	
	
	high16 <<= 16;
	while ( low16 > 0xffff ) {
		low16 >>= 1;
		mB >>= 1;
		
	}
	low16  <<= 16;
	tmp16 = low16;
	low16 = tmp16 / mB;
	tmp16 = tmp16 % mB;
	if ((tmp16+tmp16) > (uint32)mB ) {
		low16++;
	}
	Q = (F16Dot16)(high16 + low16);
	Q *= sign;
	return Q; 
#else 
	int sign;
	uint32 high16, low16;
	F16Dot16 Q;

	if ( mA < 0 ) {
		mA = -mA;
		sign = -1;
		if ( mB < 0 ) {
			sign = 1;
			mB = -mB;
		}
	} else {
		sign = 1;
		if ( mB < 0 ) {
			sign = -1;
			mB = -mB;
		}
	}

	high16 = (uint32)mA / (uint32)mB;
	low16  = (uint32)mA % (uint32)mB;
	
	
	high16 <<= 16;
	while ( low16 > 0xffff ) {
		low16 >>= 1;
		mB >>= 1;
		
	}
	low16  <<= 16;
	low16   /= mB;

	Q = (F16Dot16)(high16 + low16);
	Q *= sign;
	return Q; 
#endif
}

#ifdef OLD

F16Dot16 util_FixSinOLD( F16Dot16 in )
{
	F16Dot16 node1pow1, node3;  
	F16Dot16 node1pow2;
	F16Dot16 node1pow3;
	F16Dot16 out;

	if ( in > 90 * 0x10000 ) in = 90 * 0x10000;
	else if ( in < 0 ) in = 0;

	node1pow1	= -113041 + util_FixMul( 2512, in);
	node1pow2	= util_FixMul(node1pow1,node1pow1);
	node1pow3	= util_FixMul(node1pow1,node1pow2);

	node3	= 14830
			+ util_FixMul(68243, node1pow1)
			- util_FixMul(14871, node1pow2)
			- util_FixMul( 2280, node1pow3);

	out =  41697 + util_FixMul( 20249, node3 );
	if ( out < 0 ) out = 0;
	return out; 
}
#endif


F16Dot16 util_FixSin( F16Dot16 in )
{
	F16Dot16 node1pow1;  
	F16Dot16 node1pow2;
	F16Dot16 node1pow3;
	F16Dot16 node1pow4;
	F16Dot16 node1pow5;
	F16Dot16 out;

	if ( in > 90 * 0x10000 ) in = 90 * 0x10000;
	else if ( in < 0 ) in = 0; 

	node1pow1   = in;
	node1pow1  /= 90; 
	node1pow1  -= 0x8000; 

	node1pow2	= (node1pow1 * node1pow1) >> 15; 
	node1pow3	= (node1pow1 * node1pow2) >> 15; 
	node1pow4	= (node1pow2 * node1pow2) >> 15; 
	node1pow5	= (node1pow2 * node1pow3) >> 15; 

	out			= 46343 +
				+ (( node1pow1 *  18198 ) >> 14)
				+ (( node1pow2 * -14284 ) >> 15)
				+ (( node1pow3 *  -3742 ) >> 15)
				+ (( node1pow4 *    711 ) >> 15)
				+ (( node1pow5 *    114 ) >> 15);

	if ( out > 0x10000 ) out = 0x10000;
	return out; 
}


#ifdef OLDOLD


static F16Dot16 util_FixDivOld( F16Dot16 N, F16Dot16 D )
{
	F16Dot16 Q;
	
	
	Q = (int32)(((double)N / (double)D ) * (double)ONE16Dot16);
	return Q; 

}

void TESTFIXDIV( void )
{
	F16Dot16 N, D, Q1, Q2, Q3;
	float fQ;
	int32 tick1, tick2, testCount;


	tick1 = TickCount();
	for ( N = 0; N < 1000; N++ ) {
		for ( D = 0; D < 4000; D++ ) {
			Q2 = util_FixMul( N, D );
		}
	}
	tick2 = TickCount();
	printf("util_FixMul ticks = %d\n", tick2-tick1 );
	tick1 = TickCount();
	for ( N = 0; N < 1000; N++ ) {
		for ( D = 0; D < 4000; D++ ) {
			Q2 = util_FixDiv( N, D );
		}
	}
	tick2 = TickCount();
	printf("util_FixDiv ticks = %d\n", tick2-tick1 );
	tick1 = TickCount();
	for ( N = 0; N < 1000; N++ ) {
		for ( D = 0; D < 4000; D++ ) {
			Q2 = util_FixDivOld( N, D );
		}
	}
	tick2 = TickCount();
	printf("util_FixDivOld ticks = %d\n", tick2-tick1 );

	printf("Testing FixDiv\n");
	testCount = 0;
	for ( N = -20000000L; N <= 20000000L; N += 1003 ) {
		for ( fQ = 0.01; fQ < 100.0;  fQ *= 1.01 ) {
			Q1 = ONE16Dot16 * fQ;
			D = N / fQ;
			if ( D == 0 )
				continue; 
			Q2 = util_FixDiv( N, D );
			Q3 = util_FixDivOld( N, D );
			if ( false && Q2 != Q3 ) {
				printf("%d / %d : Q1 = %d, Q2 = %d\, Q3 = %d\n", N, D, Q1, Q2, Q3 );
			}
			CLIENT_ASSERT( Q2 >= Q3 -2 && Q2 <= Q3 + 2 );

			Q1 = ONE16Dot16 * (-fQ);
			D = N / (-fQ);
			Q2 = util_FixDiv( N, D );
			Q3 = util_FixDivOld( N, D );
			if ( false && Q2 != Q3 ) {
				printf("%d / %d : Q1 = %d, Q2 = %d\, Q3 = %d\n", N, D, Q1, Q2, Q3 );
			}
			CLIENT_ASSERT( Q2 >= Q3 -2 && Q2 <= Q3 + 2 );
			testCount += 2;
		}
	}
	printf("OK FixDiv, did %d tests\n", testCount );
}
#endif 


F16Dot16 util_EuclidianDistance( register F16Dot16 a, register F16Dot16 b )
{
	F16Dot16 root;

	if ( a < 0 ) a = -a;
	if ( b < 0 ) b = -b;

	if ( a == 0 ) {
		return b; 
	} else if ( b == 0 ) {
		return a; 
	} else {
		root	= a > b ? a + (b>>1) : b + (a>>1); 

		
		root = (root + util_FixMul( a, util_FixDiv( a, root) ) + util_FixMul( b, util_FixDiv( b, root) ) + 1) >> 1;
		root = (root + util_FixMul( a, util_FixDiv( a, root) ) + util_FixMul( b, util_FixDiv( b, root) ) + 1) >> 1;
		root = (root + util_FixMul( a, util_FixDiv( a, root) ) + util_FixMul( b, util_FixDiv( b, root) ) + 1) >> 1;
		
#ifdef OLD
	F16Dot16 square;
		square	= util_FixMul( a, a) + FixMul( b, b);

		do {
			
printf("root = %d\n", root );
			root = ((old_root = root) + util_FixMul( a, util_FixDiv( a, root) ) + util_FixMul( b, util_FixDiv( b, root) ) + 1) >> 1;
		} while (old_root != root );
		CLIENT_ASSERT( util_FixMul( root, root ) < util_FixMul( square, 65536+65 ) );
		CLIENT_ASSERT( util_FixMul( root, root ) > util_FixMul( square, 65536-65 ) );
#endif
		return root; 
	}
}


void util_ComputeIntersection( int16 line1_pt1_x, int16 line1_pt1_y, int16 line1_pt2_x, int16 line1_pt2_y,
							   int16 line2_pt1_x, int16 line2_pt1_y, int16 line2_pt2_x, int16 line2_pt2_y,
							   int16 *x, int16 *y )
{
	int32 dx1, dy1, dx2, dy2, x1, y1, x2, y2;
	int32 Num,Denom, t;


	dx1 = line1_pt2_x - line1_pt1_x;	dy1 = line1_pt2_y - line1_pt1_y;
	dx2 = line2_pt2_x - line2_pt1_x;	dy2 = line2_pt2_y - line2_pt1_y;

	x1 = line1_pt1_x; y1 = line1_pt1_y;
	x2 = line2_pt1_x; y2 = line2_pt1_y;

	Num   = (y2 - y1) * dx1 - (x2 - x1) * dy1;
	Denom = dx2 * dy1 - dy2 * dx1;

	if ( Denom != 0 ) { 
		t = util_FixDiv( Num, Denom );
		*x = (int16)( x2 + util_FixMul( dx2, t ) );
		*y = (int16)( y2 + util_FixMul( dy2, t ) );
	} else {
		*x = (int16)((line1_pt2_x+line2_pt1_x)/2);
		*y = (int16)((line1_pt2_y+line2_pt1_y)/2);
	}
}
#ifdef ALGORITHMIC_STYLES
#ifdef ENABLE_POSTHINT_ALGORITHMIC_STYLES
void util_ComputeIntersection26Dot6( F26Dot6 line1_pt1_x, F26Dot6 line1_pt1_y, F26Dot6 line1_pt2_x, F26Dot6 line1_pt2_y,
							   F26Dot6 line2_pt1_x, F26Dot6 line2_pt1_y, F26Dot6 line2_pt2_x, F26Dot6 line2_pt2_y,
							   F26Dot6 *x, F26Dot6 *y )
{
	F26Dot6 dx1, dy1, dx2, dy2, x1, y1, x2, y2;
	int32 Num,Denom, t;

	dx1 = line1_pt2_x - line1_pt1_x;	dy1 = line1_pt2_y - line1_pt1_y;
	dx2 = line2_pt2_x - line2_pt1_x;	dy2 = line2_pt2_y - line2_pt1_y;

	x1 = line1_pt1_x; y1 = line1_pt1_y;
	x2 = line2_pt1_x; y2 = line2_pt1_y;

	Num   =  util_FixMul26Dot6((y2-y1) , dx1) - util_FixMul26Dot6((x2-x1) , dy1);
	Denom =  util_FixMul26Dot6(dx2 , dy1)- util_FixMul26Dot6(dy2 , dx1);

	if ( Denom != 0 ) { 

		t = util_FixDiv( Num, Denom );
		*x = (F26Dot6)( x2 + (util_FixMul( dx2<<10, t )>>10));
		*y = (F26Dot6)( y2 + (util_FixMul( dy2<<10, t )>>10));
	} else {
		*x = (F26Dot6)((line1_pt2_x+line2_pt1_x)/2);
		*y = (F26Dot6)((line1_pt2_y+line2_pt1_y)/2);
	}
}
#endif
#endif


#ifdef ENABLE_HASH_CLASS



static int IsPrimeLike( register int32 i )
{
	if ( (i & 1) == 0 )
		return false;
	CLIENT_ASSERT( i > 7 );
	if ( i % 3  == 0 )
		return false;
	if ( i % 5  == 0 )
		return false;
	if ( i % 7  == 0 )
		return false;
	if ( i > 11 ) {
		if ( i % 11  == 0 )
			return false;
		if ( i > 13 ) {
			if ( i % 13  == 0 )
				return false;
		}
	}
	return true;
}


hashClass *New_hashClass( tsiMemObject *mem, int32 maxItems, FF_STRS_ARE_EQUAL_FUNC_PTR stringsAreEqual, void *privPtr )
{
	int32 i, m;
	hashClass *t = (hashClass *) tsi_AllocMem( mem, sizeof( hashClass ) );

	t->mem				= mem;
	t->numItems			= 0;
	t->maxItems			= maxItems;
	t->enum_x			= 0;
	t->stringsAreEqual	= stringsAreEqual;
	t->privPtr			= privPtr;
	
	t->UE_hash			= NULL;
	t->first_UE_code	= 0x0100;
	t->num_UE_codes		= 0;

	CLIENT_ASSERT( maxItems > 1 );

	i	= maxItems + (maxItems+maxItems+3)/3; 
	i	= (i + 2) >> 1;
	i	= i + i + 3; 

	while ( !IsPrimeLike( i ) ) i += 2; 

	t->m	= m = i;
	CLIENT_ASSERT( i > maxItems + (maxItems>>1) );

	t->hash = (hashEntry *)tsi_AllocMem( mem, t->m * sizeof( hashEntry ) );
	for ( i = 0; i < m; i++ ) {
		t->hash[i].key   = 0xffff;
		t->hash[i].value = 0xffff;
	}
	return t; 
}



static int32 ConvertStrToKey( int8 *s, int32 m )
{
	register int32 h;

	for ( h = 0; *s != 0; s++ ) {
		h = ((h<<8) + *s) % m;
	}
	return h;
}


int get_using_uint16_hashClass( hashClass *t, uint16 key, uint16 *value )
{
	int32 m = t->m;
	int32 x = key % m;
	register hashEntry *hash = t->hash;

	while ( hash[x].key != 0xffff || hash[x].value != 0xffff )  {
		if ( hash[x].key  == key ) {
			t->x   = x;
			*value = hash[x].value;
			return true; 
		}
		x = (x + 1) % m;
	}
	t->x = x;
	*value = 0xffff;
	return false; 
}



int get_using_str_hashClass( hashClass *t, int8 *keystr, uint16 *value )
{
	int32 m = t->m;
	int32 x;
	register hashEntry *hash = t->hash;

	CLIENT_ASSERT( t->stringsAreEqual != NULL );
	x = ConvertStrToKey( keystr, m );
	while ( hash[x].key != 0xffff || hash[x].value != 0xffff )  {
		if ( t->stringsAreEqual( t->privPtr, keystr, hash[x].key ) ) {
			t->x   = x;
			*value = hash[x].value;
			return true; 
		}
		x = (x + 1) % m;
	}

	
	if (t->UE_hash != NULL)
	{
	uint16 ii;

		for (ii = 0; ii < t->num_UE_codes; ii++)
		{
			if (CLIENT_STRCMP((const char *)t->UE_hash[ii].name, (const char *)keystr) == 0)
			{
				*value = t->UE_hash[ii].charCode;
				return true;
			}
		}
	}

	t->x = x;
	*value = 0xffff;
	return false; 
}


void put_hashClass( hashClass *t, uint16 key, uint16 value, int8 *keyStr  )
{
	register hashEntry *hash = t->hash;
	uint16 oldValue;
	int found;

	CLIENT_ASSERT( !( key == 0xffff && value == 0xffff) ); 
	if ( keyStr != NULL ) {
		CLIENT_ASSERT( t->stringsAreEqual != NULL );
		found = get_using_str_hashClass( t, keyStr, &oldValue );
	} else {
		found = get_using_uint16_hashClass( t, key, &oldValue );
	}

	if ( found ) {
		hash[t->x].value = value; 
	} else {
		
		CLIENT_ASSERT( hash[t->x].key   == 0xffff );
		CLIENT_ASSERT( hash[t->x].value == 0xffff );
		hash[t->x].key	= key;
		hash[t->x].value = value;
		t->numItems++;
		CLIENT_ASSERT( t->numItems <= t->maxItems );
	}
}


void rewind_enum_hashClass( hashClass *t )
{
	CLIENT_ASSERT( t != NULL );
	t->enum_x		  = 0;
}


int next_enum_hashClass( hashClass *t, uint16 *key, uint16 *value )
{
	register hashEntry *hash = t->hash;
	register int32 m = t->m;
	register int32 x = t->enum_x;
	int found = false;

	while ( x < m ) {
		if ( hash[x].key == 0xffff && hash[x].value == 0xffff ) {
			x++;
			continue; 
		} else {
			*key   = hash[x].key;
			*value = hash[x++].value;
			found  = true;
			break; 
		}
	}
	t->enum_x = x;
	return found; 
}



void Delete_hashClass( hashClass *t )
{
	if ( t != NULL ) {
		if (t->UE_hash != NULL)
			tsi_DeAllocMem( t->mem, (void*)t->UE_hash );
		tsi_DeAllocMem( t->mem, (void*)t->hash );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#ifdef ACTICATE_HASHCLASS_TESTUNIT


#define HASH_TEST_BUFFER_SIZE 1000
#define HASH_TEST_BUFFER_ENTRY 5
static int8 buffer[HASH_TEST_BUFFER_SIZE*HASH_TEST_BUFFER_ENTRY];
static int8 buffer_initialized = false;

static int8 *TEST_STR( void *privptr, uint16 key )
{
	privptr;

	CLIENT_ASSERT( key >= 0 && key < HASH_TEST_BUFFER_SIZE );
	if (!buffer_initialized) {
		int32 i;
		for ( i = 0; i < HASH_TEST_BUFFER_SIZE; i++ ) {
			int8 *p = &buffer[i*HASH_TEST_BUFFER_ENTRY];
			sprintf(p, "%d", i );
		}
		buffer_initialized = 1;
	}

	return &buffer[key*HASH_TEST_BUFFER_ENTRY];
}

static int StringsAreEqual( void *privptr, int8 *str, uint16 n )
{
	privptr;
	return (CLIENT_STRCMP( str, TEST_STR(NULL, n) ) == 0);
}


void TEST__hashClass( tsiMemObject *mem )
{
	uint16 i, key, value, value2;
	int found;
	hashClass *t;
	int8 *str;

	
	t = New_hashClass( mem, 1000, NULL, NULL );

	for ( i = 0; i < 1000; i++ ) {
		key = (uint16)(117 + i * 3);
		value = (uint16)(i+i+3);
		put_hashClass( t, key, value, NULL );
	}
	for ( i = 0; i < 1000; i++ ) {
		key = (uint16)(117 + i * 3);
		value  = (uint16)(i+i+3);
		found = get_using_uint16_hashClass( t, key, &value2 );
		CLIENT_ASSERT( found );
		CLIENT_ASSERT( value == value2 );
		found = get_using_uint16_hashClass( t, (uint16)(key-1), &value2 );
		CLIENT_ASSERT( !found );
		found = get_using_uint16_hashClass( t, (uint16)(key+1), &value2 );
		CLIENT_ASSERT( !found );
	}
	printf("hashClass: OK, passed uint16 ->uint16 testing!\n");

	Delete_hashClass( t );

	
	t = New_hashClass( mem, 1000, StringsAreEqual, NULL );

	for ( i = 0; i < 1000; i++ ) {
		key = i;
		value = (uint16)(i+i+3);
		if ( i != 500 ) put_hashClass( t, key, value, TEST_STR(NULL, key) );
	}
	for ( i = 0; i < 1000; i++ ) {
		key = i;
		value  = (uint16)(i+i+3);
		str    = TEST_STR( NULL, key );

		found = get_using_str_hashClass( t, str, &value2 );
		if ( i == 500 ) {
			CLIENT_ASSERT( !found );
		} else {
			CLIENT_ASSERT( found );
			CLIENT_ASSERT( value == value2 );
		}
	}
	printf("hashClass: OK, passed str ->uint16 testing!\n");

	Delete_hashClass( t );

}
#endif 
#endif 




