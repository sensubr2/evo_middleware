/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2ksc.c,v 1.13 2012/01/19 21:11:59 sflynn Exp $

 * t2ksc.c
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
#include FF_T2KSC_HEADER
#include FF_UTIL_HEADER


#ifdef ENABLE_TTF_FONT

static T2KInterSectType *AllocFreeNodes( tsiScanConv * t )
{
	register T2KInterSectType *ptr;
	register int32 N;

	if ( t->freeMemBlockMaxCount == 0 ) {
		N = T2K_SC_FIRST_MEM_BLOCK_BUFFER_SIZE;
		t->freeMemBlockMaxCount = T2K_SC_FREE_BLOCK_BUFFER_SIZE;
		t->freeMemBlocks = t->freeMemBlocksBuffer;
		t->freeMemBlockN = 0;
		t->freeMemBlocks[ 0 ] = ptr = t->firstMemBlockBuffer;
	} else {
		CLIENT_ASSERT( t->free == t->freeEnd );
		
		N = 256 + ((t->outlineXMax - t->outlineXMin + t->outlineYMax - t->outlineYMin)>>6);
		t->freeMemBlockN++;
		if ( t->freeMemBlockN >= t->freeMemBlockMaxCount ) {
			t->freeMemBlockMaxCount = t->freeMemBlockN << 1;
			if ( t->freeMemBlocks == t->freeMemBlocksBuffer ) {
				int i;
				t->freeMemBlocks = (T2KInterSectType **)tsi_AllocMem( t->mem, t->freeMemBlockMaxCount * sizeof( T2KInterSectType *) );
				for ( i = 0; i < T2K_SC_FREE_BLOCK_BUFFER_SIZE; i++ ) {
					t->freeMemBlocks[i] = t->freeMemBlocksBuffer[i];
				}
			} else {
				t->freeMemBlocks = (T2KInterSectType **)tsi_ReAllocMem( t->mem, t->freeMemBlocks, t->freeMemBlockMaxCount * sizeof( T2KInterSectType *) );
#ifdef KLC_WRK
				if (t->freeMemBlocks == NULL)
					return NULL;
#endif
			}
		}
		t->freeMemBlocks[ t->freeMemBlockN ] = ptr = (T2KInterSectType *)tsi_AllocMem( t->mem, N * sizeof( T2KInterSectType) );
	}

	t->free 	= ptr;
	t->freeEnd	= ptr + N;
	return ptr;
}

static void FreeAllNodes( tsiScanConv * t )
{
	int i;

	
	for ( i = 1; i <= t->freeMemBlockN ; i++) {
		tsi_DeAllocMem( t->mem, (void*)t->freeMemBlocks[ i ] );
	}
	if ( t->freeMemBlocks != t->freeMemBlocksBuffer ) tsi_DeAllocMem( t->mem, (void*)t->freeMemBlocks );
	t->freeMemBlockMaxCount  = 0;
}

#ifdef OLD
static T2KInterSectType *GetNewNode( tsiScanConv * t)
{
	T2KInterSectType *newbie = t->free;
	if ( newbie >= t->freeEnd ) {
		AllocFreeNodes( t );
		newbie = t->free;
	}
	t->free++;
	return newbie; 
}
#endif


static void ComputeScanBBox( register tsiScanConv *t )
{
	register int32 i, first, last;
	register int32 xmin, xmax;
	register int32 ymin, ymax;
	register int32 x,y;
	register T2KInterSectType *next, *node = NULL;

	xmin = ymin =  0x7fffffff;
	xmax = ymax = -0x7fffffff;

	first = t->minYIndex;
	last  = t->maxYIndex;
	while ( first <= last && (node = t->yEdgeHead[first]) == NULL ) {
		first++;
	}
	if ( node != NULL ) {
		y = (first << 6) + 32;
		if ( y < ymin ) ymin = y;
	}
	while ( first <= last && (node = t->yEdgeHead[last]) == NULL ) {
		last--;
	}
	if ( node != NULL ) {
		y = (last << 6) + 32;
		if ( y > ymax ) ymax = y;
	}
	for ( i = first; i <= last; i++ ) {
		node = t->yEdgeHead[i];
		if ( node != NULL ) {
			x = node->coordinate25Dot6_flag1 >> 1;
			if ( x < xmin ) {
				xmin = x;
			}
			while ( (next = (T2KInterSectType *)node->next) != NULL ) {
				node = next;
			}
			x = node->coordinate25Dot6_flag1 >> 1;
			if ( x > xmax ) {
				xmax = x;
			}
		}
	}
	t->minYIndex = first;
	t->maxYIndex = last;

	if ( t->doXEdges ) {
		first = t->minXIndex;
		last  = t->maxXIndex;
		while ( first <= last && (node = t->xEdgeHead[first]) == NULL ) {
			first++;
		}
		if ( node != NULL ) {
			x = (first << 6) + 32;
			if ( x < xmin ) xmin = x;
		}
		while ( first <= last && (node = t->xEdgeHead[last]) == NULL ) {
			last--;
		}
		if ( node != NULL ) {
			x = (last << 6) + 32;
			if ( x > xmax ) xmax = x;
		}
		t->minXIndex = first;
		t->maxXIndex = last;

		for ( i = first; i <= last; i++ ) {
			node = t->xEdgeHead[i];
			if ( node != NULL ) {
				y = node->coordinate25Dot6_flag1 >> 1;
				if ( y < ymin ) {
					ymin = y;
				}
				while ( (next = (T2KInterSectType *)node->next) != NULL ) {
					node = next;
				}
				y = node->coordinate25Dot6_flag1 >> 1;
				if ( y > ymax ) {
					ymax = y;
				}
			}
		}
	}

	if (xmin > xmax)
		xmin = xmax = 0;

	if (ymin > ymax)
		ymin = ymax = 0;

	t->xminSC = xmin;
	t->xmaxSC = xmax;
	t->yminSC = ymin;
	t->ymaxSC = ymax;

	t->scanBBoxIsComputed = true;
}


static void ComputeOutlineBBox( tsiScanConv *t, int32 *xPtr, int32 *yPtr, int32 lastPoint )
{
	register int32 i, *ptr, min, max, tmp;
	int32 direction;

	ptr = xPtr; 
	for ( direction = 0; direction < 2; direction++ ) {
		min = max = ptr[0];
		for ( i = 1; i <= lastPoint; i++ ) {
			tmp = ptr[i];
			if ( tmp > max ) {
				max = tmp;
			} else if ( tmp < min ) {
				min = tmp;
			}
		}
		if ( direction == 0 ) {
			t->outlineXMin = min;
			t->outlineXMax = max;
			ptr = yPtr; 
		} else {
			t->outlineYMin = min;
			t->outlineYMax = max;
		}
	}
}

#ifdef OLD
static void InsertData( tsiScanConv * t, T2KInterSectType **headPtr, int32 coordinate, uint8 flagBit0 )
{
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;
	register uint32	 utmp32;

	utmp32 = (uint32)coordinate;
	utmp32 += utmp32; 
	utmp32 |= flagBit0;

	coordinate25Dot6_flag1 = (int32)utmp32;

	newbie = t->free;
	if ( newbie >= t->freeEnd ) {
		AllocFreeNodes( t );
		newbie = t->free;
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next						= node;
		*headPtr							= newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next 	= next;
				node->next		= newbie;
				break; 
			}
			node = next;
		}
	}

}
#endif 

#define INTEGER_T2K_SC_LIMIT 46340


static void drawLine( register tsiScanConv *t, int32 x0, int32 y0, int32 x2, int32 y2 )
{
	int32 xA, xB, yA, yB, center, dist;
	uint8 flagBit0;
	register T2KInterSectType **head;
	register uint32	 utmp32;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
	int32 distAdd = 0;
#else 
	
	if ( (x0 & 63) == 32 ) x0--;
	if ( (y0 & 63) == 32 ) y0--;
	if ( (x2 & 63) == 32 ) x2--;
	if ( (y2 & 63) == 32 ) y2--;
#endif 

	
	xA = xB = yA = yB = dist = 0;
	flagBit0 = 0;if ( t->doXEdges ) {
	
	if ( x0 < x2 ) {
		xA = (int32)x0; yA = (int32)y0;
		xB = (int32)x2; yB = (int32)y2;
		flagBit0 = IS_POS_T2K_EDGE;
		dist = xB - xA;
		center = (xA + 31) & ~63;
		center += 32;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( ((x0 & 63) == 32) && t->prevX0 < x0 ) {
			center += 64; 
		}
#endif
	} else if ( x0 > x2 ) {
		xA = (int32)x2; yA = (int32)y2;
		xB = (int32)x0; yB = (int32)y0;
		flagBit0 = 0;
		dist = xB - xA;
		center = (xA + 31) & ~63;
		center += 32;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( ((x0 & 63) == 32) && t->prevX0 > x0 ) {
			xB--; 
		}
#endif
	} else {
		center = 1; xB = 0; dist = 0;
	}
	

	if ( center <= xB ) {
		head = &(t->xEdgeHead[center>>6]);
		 {
			int32 y, yStep = yB - yA;

			if ( t->couldOverflowIntegerMath && (dist >= INTEGER_T2K_SC_LIMIT || yStep >= INTEGER_T2K_SC_LIMIT || yStep <= -INTEGER_T2K_SC_LIMIT) ) {
				
				do {
					
					utmp32 = (uint32)(yA + util_FixMul( yStep, util_FixDiv( center - xA, dist ) ));
{ 
	T2KInterSectType **headPtr = head++;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}
					center += 64;
				} while ( center <= xB );
			} else {
				
				y = yStep * (center - xA);
				
				yStep <<= 6;
				do {
					
					utmp32 = (uint32)(yA + y / dist);
{ 
	T2KInterSectType **headPtr = head++;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}
					y		+=  yStep;
					center	+= 64;
				} while ( center <= xB );
			}
		}
#ifdef NOT_NEEDED_ANYMORE
		else {
			
			utmp32 = (uint32)(yA);
{ 
	T2KInterSectType **headPtr = head++;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}
		;
		}
#endif 

	}
}
	
	if ( y0 < y2 ) {
		yA = (int32)y0; xA = (int32)x0;
		yB = (int32)y2; xB = (int32)x2;
		flagBit0 = IS_POS_T2K_EDGE;
		dist = yB - yA;
		center = (yA + 31) & ~63;
		center += 32;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( ((y0 & 63) == 32)  && t->prevY0 < y0  ) {
			center += 64; 
		}
		distAdd =  ( xB < xA ) ? 0 : dist-1;  
#endif
	} else if ( y0 > y2 ) {
		yA = (int32)y2; xA = (int32)x2;
		yB = (int32)y0; xB = (int32)x0;
		flagBit0 = 0;
		dist = yB - yA;
		center = (yA + 31) & ~63;
		center += 32;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( ((y0 & 63) == 32) && t->prevY0 > y0 ) {
			yB--; 
		}
		distAdd =  ( xB < xA ) ? dist-1 : 0;  
#endif
	} else {
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		center = (y0 + 31) & ~63;
		center += 32;
		dist = 0;
		distAdd = 0;
#else
		center = 1; yB = 0;
#endif
	}
	

	if ( center <= yB ) {
		head = &(t->yEdgeHead[center>>6]);
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( dist != 0 )
#endif
		{
			int32 x, xStep = xB - xA;

			if ( t->couldOverflowIntegerMath && (dist >= INTEGER_T2K_SC_LIMIT || xStep >= INTEGER_T2K_SC_LIMIT || xStep <= -INTEGER_T2K_SC_LIMIT) ) {
				
				do {
					
					utmp32 = (uint32)(xA + util_FixMul( xStep, util_FixDiv( center - yA, dist ) ) );
{ 
	T2KInterSectType **headPtr = head++;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}
					center += 64;
				} while ( center <= yB );
			} else {
				
				x = xStep * (center - yA);
				xStep <<=  6;
				do {
					
#ifdef ENABLE_MORE_TT_COMPATIBILITY
					if ( x < 0 ) {
						utmp32 = (uint32)(xA - (-x+distAdd)/ dist);
					} else {
						utmp32 = (uint32)(xA + (x+distAdd)/ dist);
					}
#else
					utmp32 = (uint32)(xA + x / dist);
#endif
{ 
	T2KInterSectType **headPtr = head++;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}
					x 		+= xStep;
					center	+= 64;
				} while ( center <= yB );
			}
		}
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		
		else if ( (y0 & 63) == 32 && x0 != x2 ) {
for ( dist = 0; dist < 2; dist++ ) {
			
			if ( dist == 0 ) {
				utmp32 = (uint32) (x0 < x2 ? x0 : x2 );
				flagBit0 = IS_POS_T2K_EDGE;
			} else {
				utmp32 = (uint32) (x0 > x2 ? x0 : x2 );
				flagBit0 = 0;
			}
{ 
	T2KInterSectType **headPtr = head;
	register T2KInterSectType *node	= *headPtr;
	register T2KInterSectType *newbie; 
	register int32	 coordinate25Dot6_flag1;

	utmp32 += utmp32; 
	utmp32 |= flagBit0;
	coordinate25Dot6_flag1 = (int32)utmp32;
	if ( (newbie = t->free) >= t->freeEnd ) {
		newbie = AllocFreeNodes( t );
	}
	t->free++;
	newbie->coordinate25Dot6_flag1		= coordinate25Dot6_flag1;
	if ( node == NULL ||  node->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
		
		newbie->next = node; *headPtr = newbie;
	} else {
		for(;;) {
			register T2KInterSectType *next = (T2KInterSectType *)node->next;
			if ( next == NULL || next->coordinate25Dot6_flag1 > coordinate25Dot6_flag1 ) {
				
				newbie->next = next; node->next = newbie; break; 
			}
			node = next;
		}
	}
}

}
		}
#endif 

	}
#ifdef ENABLE_MORE_TT_COMPATIBILITY
	if ( x0 != x2 ) t->prevX0 = x0;
	if ( y0 != y2 ) t->prevY0 = y0;
#endif

	return ; 


}


static void drawParabola( register tsiScanConv *t, int32 x0, int32 y0, int32 x1, int32 y1, int32 x2, int32 y2 )
{
	int32 dZ, error, count, midX, midY;
	int32 Arr[16*7], *wp;

	wp = &Arr[0];
	
	dZ		= ((x0 - x1 - x1 + x2 ) >> 2); if ( dZ < 0 ) dZ = -dZ;
	error 	= dZ;
	dZ		= ((y0 - y1 - y1 + y2 ) >> 2); if ( dZ < 0 ) dZ = -dZ;
	if ( dZ > error ) error = dZ;
	dZ = t->maxError;
	for ( count = 0; error > dZ; count++ ) {
		error >>= 2; 
	}

	for (;;) {
		if ( count > 0 ) {
			midX = ((x0 + x1 + x1 + x2 + 2) >> 2);
			midY = ((y0 + y1 + y1 + y2 + 2) >> 2);
			count--;
			

			*wp++ = midX;
			*wp++ = midY;
			*wp++ = ((x1+x2+1)>>1);
			*wp++ = ((y1+y2+1)>>1);
			*wp++ = x2;
			*wp++ = y2;
			*wp++ = count;
			
			x1 = ((x0+x1+1)>>1);
			y1 = ((y0+y1+1)>>1);
			x2 = midX;
			y2 = midY;
			continue; 
		} else {
			drawLine( t, x0, y0, x2, y2 );
		}
		if ( wp > Arr ) {
			count	= *(--wp);
			y2 		= *(--wp);
			x2		= *(--wp);
			y1		= *(--wp);
			x1		= *(--wp);
			y0		= *(--wp);
			x0		= *(--wp);

			continue; 
		}
		break; 
	}

}

#ifdef T1_OR_T2_IS_ENABLED

static void draw3rdDegreeBezierInner( register tsiScanConv *t, int32 x0, int32 y0, int32 x1, int32 y1, int32 x2, int32 y2, int32 x3, int32 y3, int32 error )
{
	int32 dZ, count, midX, midY;
	int32 Arr[16*9], *wp;

	wp = &Arr[0];
	
	
	dZ		= (( 3*(x1+x2-x0-x3) + 4) >> 3); if ( dZ < 0 ) dZ = -dZ;
	if ( error < dZ ) error = dZ;
	dZ		= (( 3*(y1+y2-y0-y3) + 4) >> 3); if ( dZ < 0 ) dZ = -dZ;
	if ( error < dZ ) error = dZ;
	dZ = t->maxError;
	for ( count = 0; error > dZ; count++ ) {
		error >>= 2; 
	}


	for (;;) {
		if ( count > 0 ) {
			int32 xB, yB, xC, yC;

			midX = ((x0 + 3*(x1+x2) + x3 + 4) >> 3);
			midY = ((y0 + 3*(y1+y2) + y3 + 4) >> 3);
			count--;
			xC = (x2+x3+1)>>1;
			yC = (y2+y3+1)>>1;
			xB = (xC + ((x1+x2+1)>>1) + 1 ) >> 1;
			yB = (yC + ((y1+y2+1)>>1) + 1 ) >> 1;
			

			*wp++ = midX;
			*wp++ = midY;
			*wp++ = xB;
			*wp++ = yB;
			*wp++ = xC;
			*wp++ = yC;
			*wp++ = x3;
			*wp++ = y3;
			*wp++ = count;

			
			xB = (x0+x1+1)>>1;
			yB = (y0+y1+1)>>1;
			xC = (xB + ((x1+x2+1)>>1) + 1 ) >> 1;
			yC = (yB + ((y1+y2+1)>>1) + 1 ) >> 1;

			x1 = xB;
			y1 = yB;
			x2 = xC;
			y2 = yC;
			x3 = midX;
			y3 = midY;
			continue; 
		} else {
			drawLine( t, x0, y0, x3, y3 );
		}
		if ( wp > Arr ) {
			count	= *(--wp);
			y3 		= *(--wp);
			x3		= *(--wp);
			y2 		= *(--wp);
			x2		= *(--wp);
			y1		= *(--wp);
			x1		= *(--wp);
			y0		= *(--wp);
			x0		= *(--wp);

			continue; 
		}
		break; 
	}

}


static void draw3rdDegreeBezierOuter( register tsiScanConv *t, int32 x0, int32 y0, int32 x1, int32 y1, int32 x2, int32 y2, int32 x3, int32 y3 )
{
	int32 midX, midY;
	int32 xB, yB, xC, yC;
	int32 dZ, error;

	
	
	dZ		= (( 3*(x1+x2-x0-x3) + 4) >> 3); if ( dZ < 0 ) dZ = -dZ;
	error 	= dZ;
	dZ		= (( 3*(y1+y2-y0-y3) + 4) >> 3); if ( dZ < 0 ) dZ = -dZ;
	if ( error < dZ ) error = dZ;
	
	error = ( error + 2 ) >> 2;

	midX = ((x0 + 3*(x1+x2) + x3 + 4) >> 3);
	midY = ((y0 + 3*(y1+y2) + y3 + 4) >> 3);

	
	xB = (x0+x1+1)>>1;
	yB = (y0+y1+1)>>1;
	xC = (xB + ((x1+x2+1)>>1) + 1 ) >> 1;
	yC = (yB + ((y1+y2+1)>>1) + 1 ) >> 1;
	draw3rdDegreeBezierInner( t, x0, y0, xB, yB, xC, yC, midX, midY, error );

	
	xC = (x2+x3+1)>>1;
	yC = (y2+y3+1)>>1;
	xB = (xC + ((x1+x2+1)>>1) + 1 ) >> 1;
	yB = (yC + ((y1+y2+1)>>1) + 1 ) >> 1;
	draw3rdDegreeBezierInner( t, midX, midY, xB, yB, xC, yC, x3, y3, error );
}
#endif 

#ifdef T1_OR_T2_IS_ENABLED
static void Make3rdDegreeEdgeList( register tsiScanConv *t )
{
	int startPoint, lastPoint, ctr;
	int ptA, ptB;
	int32 Ax, Bx, Ay, By;
	register int32 *x = t->x;
	register int32 *y = t->y;
	int32 pointCount;
	register int8 *onCurve = t->onCurve;

	for ( ctr = 0; ctr < t->numberOfContours; ctr++ ) {
		ptA = startPoint = t->startPoint[ctr];
		lastPoint = t->endPoint[ctr];
		pointCount = lastPoint - startPoint + 1;

#ifdef ENABLE_MORE_TT_COMPATIBILITY
		ptB = lastPoint;
#endif
		while ( !onCurve[ ptA ] ) {
#ifdef ENABLE_MORE_TT_COMPATIBILITY
			ptB = ptA;
#endif
			ptA = (ptA + 1);
			CLIENT_ASSERT ( ptA <= lastPoint );
		}
		CLIENT_ASSERT( onCurve[ ptA ] );
		Ax  = x[ ptA ];	Ay  = y[ ptA ];

#ifdef ENABLE_MORE_TT_COMPATIBILITY
		if ( (Ax & 63) == 32 ) {
			t->prevX0 = x[ptB]; 
			if ( !onCurve[ ptB ] ) {
				x[ ptA ] = --Ax; 
			} else if ( t->prevX0 == Ax ) {
				if ( ptB != startPoint && onCurve[ ptB-1 ] ) t->prevX0 = x[ptB-1];
				if ( t->prevX0 == Ax ) x[ ptA ] = --Ax; 
			}
		}
		if ( (Ay & 63) == 32 ) {
			t->prevY0 = y[ptB]; 
			if ( !onCurve[ ptB ] ) {
				y[ ptA ] = --Ay; 
			} else if ( t->prevY0 == Ay ) {
				if ( ptB != startPoint && onCurve[ ptB-1 ] ) t->prevY0 = y[ptB-1];
				if ( t->prevY0 == Ay ) y[ ptA ] = --Ay; 
			}
		}
#endif 

		while ( pointCount > 0) {
			ptB = (ptA + 1);
			if ( ptB > lastPoint ) ptB = startPoint;
			Bx  = x[ ptB ];	By  = y[ ptB ];
			if ( onCurve[ ptB ] ) {
				
				drawLine( t, Ax, Ay, Bx, By );
				ptA = ptB; Ax = Bx; Ay = By;
				pointCount--;
			} else {
				int32 Cx, Dx, Cy, Dy;
				int ptC, ptD;
				
				ptC = (ptB + 1);
				if ( ptC > lastPoint ) ptC = startPoint;
				ptD = (ptC + 1);
				if ( ptD > lastPoint ) ptD = startPoint;

				CLIENT_ASSERT( !onCurve[ ptC ] );
				CLIENT_ASSERT( onCurve[ ptD ] );
				Cx  = x[ ptC ];	Cy  = y[ ptC ];
				Dx  = x[ ptD ];	Dy  = y[ ptD ];
				draw3rdDegreeBezierOuter( t, Ax, Ay, Bx, By, Cx, Cy, Dx, Dy );
				ptA = ptD; Ax = Dx; Ay = Dy;
				pointCount -= 3;
			}
		}
	}
}
#endif 


static void Make2ndDegreeEdgeList( register tsiScanConv *t )
{
	int startPoint, lastPoint, ctr;
	int ptA, ptB, ptC;
	int32 Ax, Bx, Cx, Ay, By, Cy;
	register int32 *x = t->x;
	register int32 *y = t->y;
	register int8 *onCurve = t->onCurve;

	ctr = 0;
SC_startContour:
	while ( ctr < t->numberOfContours ) {
		ptA = startPoint = t->startPoint[ctr];
		lastPoint = t->endPoint[ctr];

		if ( onCurve[ ptA ] ) {
			Ax  = x[ ptA ];	Ay  = y[ ptA ];
			ptB = -1; Bx = By = 0;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
			if ( (Ax & 63) == 32 ) {
				t->prevX0 = x[lastPoint]; 
				if ( !onCurve[ lastPoint ] ) {
					x[ ptA ] = --Ax; 
				} else if ( t->prevX0 == Ax ) {
					if ( lastPoint != startPoint && onCurve[ lastPoint-1 ] ) t->prevX0 = x[lastPoint-1];
					if ( t->prevX0 == Ax ) x[ ptA ] = --Ax; 
				}
			}
			if ( (Ay & 63) == 32 ) {
				t->prevY0 = y[lastPoint]; 
				if ( !onCurve[ lastPoint ] ) {
					y[ ptA ] = --Ay; 
				} else if ( t->prevY0 == Ay ) {
					if ( lastPoint != startPoint && onCurve[ lastPoint-1 ] ) t->prevY0 = y[lastPoint-1];
					if ( t->prevY0 == Ay ) y[ ptA ] = --Ay; 
				}
			}
#endif 
		} else {
			Bx  = x[ ptA ]; By  = y[ ptA ];
			ptB = lastPoint;

			Ax  = x[ ptB ]; Ay = y[ ptB ];
			if ( !onCurve[ ptB ] ) {
				Ax = (Ax + Bx + 1) >> 1;
				Ay = (Ay + By + 1) >> 1;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
				if ( (Ax & 63) == 32 ) {
					Ax--; x[ptA]--;x[ptB]--;
				}
				if ( (Ay & 63) == 32 ) {
					Ay--; y[ptA]--;y[ptB]--;
				}
#endif 
			}
#ifdef ENABLE_MORE_TT_COMPATIBILITY
			else {
				if ( (Ax & 63) == 32 ) {
					x[ ptB ] = --Ax; 
				}
				if ( (Ay & 63) == 32 ) {
					y[ ptB ] = --Ay; 
				}
			}
#endif 
			ptB = ptA; ptA = lastPoint; 
		}

		for (;;) {

			while ( ptB >= 0 ) {
				ptC = (ptB + 1); 
				if ( ptC > lastPoint ) ptC = startPoint;
				Cx = x[ ptC ];	Cy = y[ ptC ];
				if ( ! onCurve[ ptC ]) {
					register int32 tmpX = ((Bx + Cx + 1) >> 1);
					register int32 tmpY = ((By + Cy + 1) >> 1);
					drawParabola( t, Ax, Ay, Bx, By, tmpX, tmpY );
					if ( ptC == startPoint ) {ctr++; goto SC_startContour;}	
					Ax = tmpX; Ay = tmpY;
					Bx = Cx; By = Cy; ptA = ptB; ptB = ptC;
					continue; 
				}
				drawParabola( t, Ax, Ay, Bx, By, Cx, Cy );
				if ( ptC == startPoint ) {ctr++; goto SC_startContour;}	
				ptA = ptC; Ax = Cx; Ay = Cy;
				break; 
			}

			for (;;) {
				ptB = (ptA + 1); 
				if ( ptB > lastPoint ) ptB = startPoint;
				Bx = x[ ptB ];	By = y[ ptB ];
				if ( onCurve[ ptB ] ) {
					drawLine( t, Ax, Ay, Bx, By );
					if ( ptB == startPoint ) {ctr++; goto SC_startContour;}		
					ptA = ptB; Ax = Bx; Ay = By;
					continue;  
				}
				if ( ptB == startPoint ) {ctr++; goto SC_startContour;}			
				break; 
			}
		}
	}
} 


#define SUB_DIVISION_THRESHOLD_BW		2
#define SUB_DIVISION_THRESHOLD_GRAY		4

tsiScanConv *tsi_NewScanConv( tsiMemObject *mem, int16 numberOfContours, int16 *startPtr, int16 *endPtr,
								int32 *xPtr, int32 *yPtr, int8 *onCurvePtr, uint8 greyScaleLevel,
								int8 curveType, int8 xDropOutControl, int8 yDropOutControl,
								int smart_droput, int include_stubs, F26Dot6 oneHalfFUnit,
								int force_size)
{
	
	
	register tsiScanConv *t = (tsiScanConv *)tsi_FastAllocN( mem, sizeof( tsiScanConv ), T2K_FB_SC );
	t->mem = mem;

	t->smartDropout = (int8)(smart_droput ? true : false);  
	t->includeStubs = (int8)(include_stubs ? true : false); 

#ifdef ENABLE_MORE_TT_COMPATIBILITY
	if ( !t->includeStubs ) {
		
		if ( xDropOutControl || yDropOutControl ) {
			xDropOutControl = yDropOutControl = true;
		}
	}
#endif

	t->greyScaleLevel = greyScaleLevel;

	
	if ( force_size )
		t->maxError = SUB_DIVISION_THRESHOLD_BW;
	else
		t->maxError = greyScaleLevel > 0 ? SUB_DIVISION_THRESHOLD_GRAY : SUB_DIVISION_THRESHOLD_BW;

	if ( oneHalfFUnit > t->maxError ) t->maxError = oneHalfFUnit;
	if ( t->maxError > 16 ) t->maxError = 16;

	t->xDropOutControl	= xDropOutControl;
	t->yDropOutControl	= yDropOutControl;

	
	if ( force_size )
		t->doXEdges = true;
	else
		t->doXEdges = (int8)(yDropOutControl || greyScaleLevel > 0);

	t->weDidXDropouts = false;
	t->weDidYDropouts = false;

	t->numberOfContours	= numberOfContours;
	t->startPoint		= startPtr;
	t->endPoint			= endPtr;

	t->x				= xPtr;
	t->y				= yPtr;

	t->onCurve			= onCurvePtr;

	t->scanBBoxIsComputed = false; 

	{
		register int32 i, min, max, tmp;
		int32 direction;

		ComputeOutlineBBox( t, xPtr, yPtr, endPtr[ numberOfContours - 1 ] );
		t->couldOverflowIntegerMath = false;
		if ( (t->outlineXMax - t->outlineXMin) >= INTEGER_T2K_SC_LIMIT ||
			 (t->outlineYMax - t->outlineYMin) >= INTEGER_T2K_SC_LIMIT ) {
			t->couldOverflowIntegerMath = true;
		}

		{
			register T2KInterSectType **base;

			max = t->outlineXMax;  
			min = t->outlineXMin;
			for ( direction = 0; direction < 2; direction++ ) {
				max += 64; max >>= 6;
				min -= 64; min >>= 6;
				tmp		= max - min + 1;
				if ( direction == 0 && !t->doXEdges ) {
					base = NULL;
				} else {
					if ( tmp <= T2K_SC_BASE_BUFFER_SIZE ) {
						base = direction == 0 ? t->xBaseBuffer : t->yBaseBuffer;
					} else {
						base	= (T2KInterSectType **)tsi_AllocMem( mem, tmp * sizeof( T2KInterSectType * ) );
					}
					for ( i = 0; i < tmp; i++ ) {
						base[i] = NULL;
					}
				}
				if ( direction == 0 ) {
					t->xBase		= base;
					t->xEdgeHead	= base != NULL ? &base[-min] : NULL; 
					t->minXIndex	= min;
					t->maxXIndex	= max;

					min = t->outlineYMin;   
					max = t->outlineYMax;
				} else {
					t->yBase		= base;
					t->yEdgeHead	= &base[-min];
					t->minYIndex	= min;
					t->maxYIndex	= max;
				}
			}
		}
	}
	t->freeMemBlockMaxCount = 0;
	AllocFreeNodes( t );

	t->baseAddr 	= NULL;

	if ( curveType == 3 ) {
		;
#ifdef T1_OR_T2_IS_ENABLED
		Make3rdDegreeEdgeList( t );
#endif
	} else {
		Make2ndDegreeEdgeList( t );
	}
	return t; 
}

#ifdef ENABLE_MORE_TT_COMPATIBILITY

static int32 CountInterSections( register T2KInterSectType *node, int32 lim1, int32 lim2, register int count )
{
	if ( node != NULL ) {
		register int32 x1, x2;
		register T2KInterSectType *next = (T2KInterSectType *)node->next;
		CLIENT_ASSERT( next != NULL );
		lim1 -= 4;
		lim2 += 4;
		do {
			
			x1 = node->coordinate25Dot6_flag1 >> 1;
			x2 = next->coordinate25Dot6_flag1 >> 1;

			if ( x1 > lim2 ) 					break; 
			
			if ( x1 >= lim1 && ++count >= 2 )	break; 
			if ( x2 > lim2 )					break; 
			
			if ( x2 >= lim1 && ++count >= 2 )	break; 

			node = (T2KInterSectType *)next->next;
			if ( node == NULL ) 				break; 
			next = (T2KInterSectType *)node->next;
		} while ( next != NULL );
	}
	return count; 
}

static int IsStub(T2KInterSectType **yEdgeHead, T2KInterSectType **xEdgeHead, int32 x1, int32 x2, int32 yB, int32 ymin, int32 ymax )
{
	register int count;
	register int32 yA = yB-1;
	register int32 yC = yB+1;
	register int32 yB32 = (yB<<6)+32;

	

	count  = yC >= ymax ? 0 : CountInterSections( yEdgeHead[yC],  (x1<<6)+32, (x2<<6)+32, 0 );
	if ( count < 2 ) {
		count = CountInterSections( xEdgeHead[x1], yB32, (yC<<6)+32, count );
		if ( count < 2 ) {
			count = CountInterSections( xEdgeHead[x2], yB32, (yC<<6)+32, count );
		}
	}
	if ( count < 2 ) return true; 

	count  = yA < ymin ? 0 : CountInterSections( yEdgeHead[yA],  (x1<<6)+32, (x2<<6)+32, 0 );
	if ( count < 2 ) {
		count = CountInterSections( xEdgeHead[x1], (yA<<6)+32, yB32, count );
		if ( count < 2 ) {
			count = CountInterSections( xEdgeHead[x2], (yA<<6)+32, yB32, count );
		}
	}
	if ( count < 2 ) return true; 

	return false; 
}
#endif 


void MakeBits( register tsiScanConv *t, int8 xWeightIsOne, int8 omitBitMap, FF_GetCacheMemoryPtr funcptr, void *theCache,
				int bitRange255, uint8 *remapBits, int extraDimension )
{
	register int32 i , N;
	int32 xmin, xmax;
	int32 ymin, ymax;
	int32 w, h, rowBytes;
	register uint8 *baseAddr;
	register uint8 *ptr;
	int32 xmid, ymid;
	uint8 greyScaleLevel = t->greyScaleLevel;
#ifdef USE_NON_ZERO_WINDING_RULE
	int windingCount;
#endif

	UNUSED(xWeightIsOne);
	if ( !t->scanBBoxIsComputed ) {
		ComputeScanBBox( t );
	}
	xmin = t->xminSC;

	if ( extraDimension == 1 ) { 
		xmin -= 64;
	}

	xmax = t->xmaxSC;
	ymin = t->yminSC;
	ymax = t->ymaxSC;

	if ( extraDimension == 2 ) { 
		ymin -= 64;
	}

	xmid = (xmin+xmax) >> 1;
	ymid = (ymin+ymax) >> 1;

	
	t->fLeft26Dot6 = xmin;
	t->left		= xmin = ( xmin + 0  ) >> 6;
	t->right	= xmax = ( xmax + 64 + 0 ) >> 6;
	t->fTop26Dot6 = ymax + 64;
	t->top		= ymin = ( ymin + 0  ) >> 6;
	t->bottom	= ymax = ( ymax + 64 + 0 ) >> 6;

	
	

	w = xmax - xmin;
	h = ymax - ymin;

	if ( greyScaleLevel == 0 ) {
		#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
			rowBytes = (w+31) / 32;
			rowBytes <<= 2;
		#else
			rowBytes = (w+7) / 8;
		#endif
	} else {
		#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
			rowBytes = (w+3)/4;
			rowBytes <<= 2;
		#else
			rowBytes = w;
		#endif
	}
	t->rowBytes = rowBytes;
	t->baseAddr = NULL;
	t->internal_baseAddr = false;

	if ( omitBitMap ) return; 
	N = rowBytes * h;
	baseAddr = NULL;

	if ( funcptr != NULL ) {
		baseAddr = (uint8*) funcptr( theCache, N * sizeof( uint8 ) ); 
	}
	if ( baseAddr == NULL ) {
		baseAddr = (uint8*) tsi_FastAllocN( t->mem, N * sizeof( uint8 ), T2K_FB_SC_BITMAP );
		t->internal_baseAddr = true;
	}
	t->baseAddr = baseAddr;

	{
		register uint32 *lptr = (uint32*)baseAddr;
		register int32 lim = N >> 2;

		for ( i = 0; i < lim; i++ ) {
			lptr[i] = 0L;
		}
		for ( i <<=  2; i < N; i++ ) {
			baseAddr[i] = 0;
		}
	}
	if ( t->minYIndex <= t->maxYIndex && t->maxYIndex >=  ymax  ) {
		
		t->maxYIndex = ymax-1;
	}

	
	if ( greyScaleLevel > 0 ) {
#ifndef REVERSE_SC_Y_ORDER
		int32 h1 = h - 1;
#endif

		i = t->minYIndex;
#ifdef REVERSE_SC_Y_ORDER
		ptr = &baseAddr[  ( (i - ymin) ) * rowBytes]; 
#else
		ptr = &baseAddr[  ( h1 - (i - ymin) ) * rowBytes]; 
#endif
		ptr -= xmin; 
#ifdef REVERSE_SC_Y_ORDER
		for ( ; i <= t->maxYIndex; i++, ptr += rowBytes  ) {
#else
		for ( ; i <= t->maxYIndex; i++, ptr -= rowBytes  ) {
#endif
			T2KInterSectType *node, *next;
			int32 x1, x2, xA, xB;

			node = t->yEdgeHead[i];
			if ( node == NULL ) continue; 
			next = (T2KInterSectType *)node->next;
			CLIENT_ASSERT( next != NULL );
#ifdef USE_NON_ZERO_WINDING_RULE
			windingCount = 0;
#endif
			do {
				
				x1 = node->coordinate25Dot6_flag1;
				x2 = next->coordinate25Dot6_flag1;
#ifdef USE_NON_ZERO_WINDING_RULE
				windingCount += (( x1 & IS_POS_T2K_EDGE ) << 1) - 1; 
				windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				while ( windingCount != 0 ) {
					next = (T2KInterSectType *)next->next;
					x2 = next->coordinate25Dot6_flag1;
					windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				}
#endif
				x1 >>= 1; xA = x1; x1 >>= 6;
				x2 >>= 1; xB = x2; x2 >>= 6;
				if ( x1 == x2 ) {
					ptr[x1] = (uint8)(ptr[x1] + ((((xB & 63) - (xA & 63))) << 1));
				} else {
					ptr[x1] = (uint8)(ptr[x1] + (((63 - (xA & 63)) ) << 1));
					x1++;
					if ( x1 < x2 ) {
						
#ifdef MY_CPU_WRITES_WORDS_SLOW
						for ( ; x1 < x2; x1++ ) {
							ptr[x1] = (uint8)126;
						}
#else
						if ( (uintptr_w)&ptr[x1] & 1 ) ptr[x1++] = (uint8)126;

						for ( ; x1 < x2; x1 += 2 ) {
							*((uint16 *)&ptr[x1]) = (uint16)( (126 << 8) | 126 ); 
						}
#endif
					}
					ptr[x2] = (uint8)((((xB & 63))) << 1);
				}
				node = (T2KInterSectType *)next->next;
				if( node == NULL ) break; 
				next = (T2KInterSectType *)node->next;
			} while ( next != NULL );
		}
		for ( i = t->minXIndex; i <= t->maxXIndex; i++  ) {
			T2KInterSectType *node, *next;
			int32 y1, y2, x, k, yA, yB;
			uint8 otherSample, thisSample = 0;
			uint8 *otherPtr = NULL;

			node = t->xEdgeHead[i];
			if ( node == NULL ) continue; 
			next = (T2KInterSectType *)node->next;
			CLIENT_ASSERT( next != NULL );
#ifdef USE_NON_ZERO_WINDING_RULE
			windingCount = 0;
#endif
			do {
				
				y1 = node->coordinate25Dot6_flag1;
				y2 = next->coordinate25Dot6_flag1;
#ifdef USE_NON_ZERO_WINDING_RULE
				windingCount += (( y1 & IS_POS_T2K_EDGE ) << 1) - 1; 
				windingCount += (( y2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				while ( windingCount != 0 ) {
					next = (T2KInterSectType *)next->next;
					y2 = next->coordinate25Dot6_flag1;
					windingCount += (( y2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				}
#endif
				y1 >>= 1; yA = y1; y1 >>= 6;
				y2 >>= 1; yB = y2; y2 >>= 6;

				x  = i; x -= xmin;
#ifdef REVERSE_SC_Y_ORDER
				k = ( (y1 - ymin) ) * rowBytes + x; 
#else
				k = ( h1 - (y1 - ymin) ) * rowBytes + x; 
#endif

					if ( otherPtr != NULL && otherPtr != &baseAddr[k] ) {
						otherSample = *otherPtr;
						{
							int32 w1 = 63 - thisSample;
							int32 w2 = 63 - otherSample;
							w1 = w1 * w1; 	w2 = w2 * w2;
							w1 = 3970 - w1; w2 = 3970 - w2;
							*otherPtr = (uint8)( (w1 * thisSample + w2 * otherSample) /( w1 + w2) );
						}
						thisSample = 0;
					}

				if ( y1 == y2 ) {
					
					thisSample = (uint8)(thisSample + ((((yB & 63) - (yA & 63)) ) << 1));
					otherPtr = &baseAddr[k];
				} else {
					
					thisSample = (uint8)(thisSample + (((63 - (yA & 63)) ) << 1));
					otherPtr = &baseAddr[k];

					{
						otherSample = *otherPtr;
						{
							int32 w1 = 63 - thisSample;
							int32 w2 = 63 - otherSample;
							w1 = w1 * w1; 	w2 = w2 * w2;
							w1 = 3970 - w1; w2 = 3970 - w2;
							*otherPtr = (uint8)( (w1 * thisSample + w2 * otherSample) /( w1 + w2) );
						}
						thisSample = 0;
					}

					
#ifdef REVERSE_SC_Y_ORDER
					x += ( (y2 - ymin) ) * rowBytes;  
#else
					x += ( h1 - (y2 - ymin) ) * rowBytes;  
#endif
					thisSample = (uint8)(thisSample + ((((yB & 63)) ) << 1));
					otherPtr = &baseAddr[x];
				}
				node = (T2KInterSectType *)next->next;
				if( node == NULL ) break; 
				next = (T2KInterSectType *)node->next;
			} while ( next != NULL );
					if ( otherPtr != NULL ) {
						otherSample = *otherPtr;
						{
							int32 w1 = 63 - thisSample;
							int32 w2 = 63 - otherSample;
							w1 = w1 * w1; 	w2 = w2 * w2;
							w1 = 3970 - w1; w2 = 3970 - w2;
							*otherPtr = (uint8)( (w1 * thisSample + w2 * otherSample) /( w1 + w2) );
						}
					}
		}
		if ( bitRange255 ) {
			
			for ( i = 0; i < N; i++ ) {
				register int tmp8 = baseAddr[i];	
				tmp8 = tmp8 + tmp8 + (tmp8>>5);		
				baseAddr[i] = (uint8)tmp8;			
			}
		} else if ( remapBits != NULL ) {
			for ( i = 0; i < N; i++ ) {
				baseAddr[i] = remapBits[ baseAddr[i] ]; 
			}
		}
		return; 
	}

	
	i = t->maxYIndex;

#ifdef REVERSE_SC_Y_ORDER
	
	ptr = &baseAddr[  ( (i - ymin) ) * rowBytes ]; 
	for ( ; i >= t->minYIndex; i--, ptr -= rowBytes  ) { 
#else
	ptr = &baseAddr[  ( h - 1 - (i - ymin) ) * rowBytes ]; 
	for ( ; i >= t->minYIndex; i--, ptr += rowBytes  ) { 
#endif
		register T2KInterSectType *node, *next;
		register int32 x1, x2, b1, b2;

		node = t->yEdgeHead[i];
		if ( node == NULL ) continue; 
		next = (T2KInterSectType *)node->next;
		CLIENT_ASSERT( next != NULL );
#ifdef USE_NON_ZERO_WINDING_RULE
		windingCount = 0;
#endif
		do {
			
			
			x1 = node->coordinate25Dot6_flag1;
			x2 = next->coordinate25Dot6_flag1;
#ifdef USE_NON_ZERO_WINDING_RULE
			windingCount += (( x1 & IS_POS_T2K_EDGE ) << 1) - 1; 
			windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
			while ( windingCount != 0 ) {
				next = (T2KInterSectType *)next->next;
				x2 = next->coordinate25Dot6_flag1;
				windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
			}
#endif
			x1 = (x1 + 62) >> 7; 
			x2 = (x2 + 64) >> 7; 

			if ( x1 < x2 ) {
				x1 -= xmin;
				x2 -= (xmin + 1);
				b1 = x1 >> 3;
				b2 = x2 >> 3;

				

				if ( b1 == b2 ) {
					ptr[ b1 ] |= (uint8)(0x00ff >> (x1 & 0x07)) & (uint8)(0xff80 >> (x2 & 0x07));
				} else {
					ptr[ b1 ] |= (uint8)(0x00ff >> (x1 & 0x07));
					b1++;
#ifdef MY_CPU_WRITES_WORDS_SLOW
					for ( ; b1 < b2; b1++ ) {
						ptr[ b1 ] = (uint8)0xff;
					}
#else
					if ( ((uintptr_w)&ptr[b1]) & 1 ) ptr[b1++] = (uint8)0xff;

					for ( ; b1 < b2; b1 += 2 ) {
						*((uint16 *)&ptr[b1]) = (uint16)( 0xffff ); 
					}
#endif
					ptr[ b2 ] = (uint8)(0xff80 >> (x2 & 0x07));
				}
			}
			node = (T2KInterSectType *)next->next;
			if( node == NULL ) break; 
			next = (T2KInterSectType *)node->next;
		} while ( next != NULL );
	}


	
	if ( t->xDropOutControl ) {
		register int weDidXDropouts = false;
		
		
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		for ( i = t->minYIndex; i <= t->maxYIndex; i++  )
#else
		for ( i = t->minYIndex+1; i < t->maxYIndex; i++  )
#endif
		{
			T2KInterSectType *node, *next;
			int32 x1, x2, y, x, k;

			node = t->yEdgeHead[i];
			if ( node == NULL ) continue; 
			next = (T2KInterSectType *)node->next;
			if ( next == NULL ) continue; 
#ifdef USE_NON_ZERO_WINDING_RULE
			windingCount = 0;
#endif
			do {
				
				x1 = node->coordinate25Dot6_flag1;
				x2 = next->coordinate25Dot6_flag1;
#ifdef USE_NON_ZERO_WINDING_RULE
				windingCount += (( x1 & IS_POS_T2K_EDGE ) << 1) - 1; 
				windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				while ( windingCount != 0 ) {
					next = (T2KInterSectType *)next->next;
					x2 = next->coordinate25Dot6_flag1;
					windingCount += (( x2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				}
#endif
				x1 >>=1;
				x2 >>=1;
				if ( (x2 - x1) < 64 ) {
					y = i;
#ifdef OLD
					x1 = (x1 + 0) >> 6;
					x2 = (x2 + 0) >> 6;
					x1 -= xmin;
					x2 -= xmin;
#endif
					x1 = (x1 + x2 - 64) >> 7;
					x1 -= xmin;
					x2 = x1 + 1;
					if ( x1 < 0 )	x1 = 0;
					if ( x2 >= w )	x2 = w-1;
#ifdef REVERSE_SC_Y_ORDER
					k = (  (y - ymin) ) * rowBytes;
#else
					k = ( h - 1 - (y - ymin) ) * rowBytes;
#endif
					if ( (baseAddr[k + (x1>>3)] & (uint8)( 0x80 >> (x1 & 0x07))) == 0 &&
						 (baseAddr[k + (x2>>3)] & (uint8)( 0x80 >> (x2 & 0x07))) == 0 ) {
						
						x  = (node->coordinate25Dot6_flag1 >> 1);
						x2 = (next->coordinate25Dot6_flag1 >> 1);
#ifdef ENABLE_MORE_TT_COMPATIBILITY
						if ( t->includeStubs || !IsStub(t->yEdgeHead, t->xEdgeHead, ((x - 32) >> 6), ((x2 + 32) >> 6),  y, ymin, ymax ) ) {
							if ( t->smartDropout ) {
#endif
								if ( x > xmid ) { 
									x = (x + x2 - 2)>>1;
								} else {
									x = (x + x2 + 1)>>1;
								}
#ifdef ENABLE_MORE_TT_COMPATIBILITY
							}
#endif
							x = (x+0) >> 6;
							x -= xmin;
							
							baseAddr[k + (x>>3)] |= (uint8)( 0x80 >> (x & 0x07) );
							weDidXDropouts = true;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
						}
#endif
					}
				}
				node = (T2KInterSectType *)next->next;
				if( node == NULL ) break; 
				next = (T2KInterSectType *)node->next;
			} while ( next != NULL );
		}
		t->weDidXDropouts |= weDidXDropouts;
	}

	
	if ( t->yDropOutControl ) {
		register int weDidYDropouts = false;
		
		
#ifdef ENABLE_MORE_TT_COMPATIBILITY
		for ( i = t->minXIndex; i <= t->maxXIndex; i++  )
#else
		for ( i = t->minXIndex+1; i < t->maxXIndex; i++  )
#endif
		{
			T2KInterSectType *node, *next;
			int32 y1, y2, y, x, k1, k2;

			node = t->xEdgeHead[i];
			if ( node == NULL ) continue; 
			next = (T2KInterSectType *)node->next;
			if ( next == NULL ) continue; 
#ifdef USE_NON_ZERO_WINDING_RULE
			windingCount = 0;
#endif
			do {
				
				y1 = node->coordinate25Dot6_flag1;
				y2 = next->coordinate25Dot6_flag1;
#ifdef USE_NON_ZERO_WINDING_RULE
				windingCount += (( y1 & IS_POS_T2K_EDGE ) << 1) - 1; 
				windingCount += (( y2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				while ( windingCount != 0 ) {
					next = (T2KInterSectType *)next->next;
					y2 = next->coordinate25Dot6_flag1;
					windingCount += (( y2 & IS_POS_T2K_EDGE ) << 1) - 1; 
				}
#endif
				y1 >>=1;
				y2 >>=1;
				if ( (y2 - y1) < 64 ) {
					x = i;
					x -= xmin;
#ifdef OLD
					y1 = (y1 + 0) >> 6;
					y2 = (y2 + 0) >> 6;
#endif

					y1 = (y1 + y2 - 64) >> 7;
					y2 = y1 + 1;
					if ( y1 < ymin )  y1 = ymin;
					if ( y2 >= ymax ) y2 = ymax-1;

#ifdef REVERSE_SC_Y_ORDER
					k1 = (  (y1 - ymin) ) * rowBytes;
					k2 = (  (y2 - ymin) ) * rowBytes;
#else
					k1 = ( h - 1 - (y1 - ymin) ) * rowBytes;
					k2 = ( h - 1 - (y2 - ymin) ) * rowBytes;
#endif
					if ( (baseAddr[k1 + (x>>3)] & (uint8)( 0x80 >> (x & 0x07))) == 0 &&
						 (baseAddr[k2 + (x>>3)] & (uint8)( 0x80 >> (x & 0x07))) == 0 ) {
						
						y  = (node->coordinate25Dot6_flag1 >> 1);
						y2 = (next->coordinate25Dot6_flag1 >> 1);
#ifdef ENABLE_MORE_TT_COMPATIBILITY
						if ( t->includeStubs || !IsStub(t->xEdgeHead, t->yEdgeHead, ((y - 32) >> 6), ((y2 + 32) >> 6), x+xmin, xmin, xmax ) ) {
							if ( t->smartDropout ) {
#endif
								if ( y > ymid ) { 
									y = (y + y2 - 2)>>1;
								} else {
									y = (y + y2 + 1)>>1;
								}
#ifdef ENABLE_MORE_TT_COMPATIBILITY
							}
#endif
							y = (y+0) >> 6;
							
#ifdef REVERSE_SC_Y_ORDER
							k1 = ( (y - ymin) ) * rowBytes;
#else
							k1 = ( h - 1 - (y - ymin) ) * rowBytes;
#endif
							baseAddr[k1 + (x>>3)] |= (uint8)( 0x80 >> (x & 0x07) );
							weDidYDropouts = true;
#ifdef ENABLE_MORE_TT_COMPATIBILITY
						}
#endif
					}
				}
				node = (T2KInterSectType *)next->next;
				if( node == NULL ) break; 
				next = (T2KInterSectType *)node->next;
			} while ( next != NULL );
		}
		t->weDidYDropouts |= weDidYDropouts;
	}
}


void tsi_DeleteScanConv( tsiScanConv *t )
{
	if ( t != NULL ) {
		if ( t->baseAddr != NULL) tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		FreeAllNodes( t );
		if ( t->xBase != t->xBaseBuffer ) tsi_DeAllocMem( t->mem, (int8 *)t->xBase );
		if ( t->yBase != t->yBaseBuffer ) tsi_DeAllocMem( t->mem, (int8 *)t->yBase );
		tsi_FastDeAllocN( t->mem, (int8 *)t, T2K_FB_SC );
	}
}
#endif 




