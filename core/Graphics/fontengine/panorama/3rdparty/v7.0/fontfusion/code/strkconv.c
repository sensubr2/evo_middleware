/*
	$Header: /home/archive/FontFusion/FontFusion/core/strkconv.c,v 1.6 2012/01/19 21:11:59 sflynn Exp $

 * strkconv.c
 * Font Fusion Copyright (c) 2000-2012 all rights reserved by Bitstream Inc.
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
#include FF_STRCONV_HEADER
#include FF_UTIL_HEADER


#ifdef ENABLE_STRKCONV

#ifdef ENABLE_TTF_FONT

#define INTEGER_T2K_SC_LIMIT 46340


#define AUTO_SHARPEN2





static void DrawLine(ffStrkConv *t, F26Dot6 x0, F26Dot6 y0, F26Dot6 x2, F26Dot6 y2,
					 int end0, int end2, int32 xRadius, int32 yRadius )
{
F26Dot6		xA, xB, yA, yB, center, dist, lim;
F26Dot6		limA, limB;
F26Dot6		absDx, absDy;
int			endA, endB;
int			mostlyX;
int32		xmin = t->xmin;
int32		ymin = t->ymin;
int32		rowBytes = t->rowBytes;

register uint8 *ptr, *baseAddr = t->baseAddr;
register uint8 pixv,pixv2, pixo, *ptrB;

#ifndef REVERSE_SC_Y_ORDER
int32		h1 = t->ymax - t->ymin - 1;
#endif

#ifdef BOUNDS_CHECK_ON
int32	xmax = t->xmax;
int32	ymax = t->ymax;
#endif

	absDx = x2 - x0;
	if ( absDx < 0 )
		absDx = -absDx;
	absDy = y2 - y0;
	if ( absDy < 0 )
		absDy = -absDy;

	absDx = (absDx * yRadius );
	absDy = (absDy * xRadius );

	mostlyX = absDx >= absDy;
	
	xA = xB = yA = yB = 0;
	endA = endB = 0;
	pixv2 = 0;

	if ( mostlyX )
	{
		
		if ( x0 < x2 ) {
			xA = x0; yA = y0; endA = end0;
			xB = x2; yB = y2; endB = end2;
		} else if ( x0 > x2 ) {
			xA = x2; yA = y2; endA = end2;
			xB = x0; yB = y0; endB = end0;
		}

		dist = xB - xA;

		limB = xB;
		limA = (xA + 31) & ~63;

		if ( absDx >= absDy && absDx > 0 ) {
			lim		= xB + xRadius;
			center	= (xA + 31 - xRadius) & ~63;
		} else {
			lim		= limB;
			center	= limA;
		}

		center += 32;

		
		
		
		CLIENT_ASSERT( dist+xRadius+xRadius < INTEGER_T2K_SC_LIMIT );

		if ( center <= lim )
		{
			F26Dot6 z, y, yStep = yB - yA;
			z = yStep * (center - xA);
			yStep <<= 6;

#ifdef BOUNDS_CHECK_ON
			if ( (center>>6) < xmin )
			{
				SysBeep(10);
			}
			if ( (lim>>6) >= xmax )
			{
				SysBeep(10);
			}
#endif

			do
			{
				y = (yA + z / dist);

				
				{
					int done;
					int32 y1, y2, x;

					y1 = y - yRadius;
					y2 = y + yRadius;

#ifdef BOUNDS_CHECK_ON
					if ( (y1>>6) < ymin )
					{
						SysBeep(10);
					}
					if ( (y2>>6) >= ymax )
					{
						SysBeep(10);
					}
#endif

					x = (center>>6) - xmin;

#ifdef REVERSE_SC_Y_ORDER
					ptr  = &baseAddr[( ((y1>>6) - ymin) ) * rowBytes + x];
					ptrB = &baseAddr[( ((y2>>6) - ymin) ) * rowBytes + x];
#else
					ptr  = &baseAddr[( h1 - ((y1>>6) - ymin) ) * rowBytes + x];
					ptrB = &baseAddr[( h1 - ((y2>>6) - ymin) ) * rowBytes + x];
#endif

					if ( ptr == ptrB ) {
						pixv = (uint8)(y2-y1);
						pixv = (uint8)(pixv+pixv);
						done = true;
					} else {
						pixv = (uint8)(63 - ( y1 & 63 ));
						pixv = (uint8)(pixv+pixv);
						pixv2 = (uint8)( y2 & 63 );
						pixv2 = (uint8)(pixv2+pixv2);
						done = false;

#ifdef AUTO_SHARPEN2
						if ( pixv >= pixv2 ) {
							pixv2 = (uint8)((pixv2+1) >> 1);
							pixv = (uint8)(pixv + pixv2);
							if ( pixv > 126 ) {
								pixv2 = (uint8)(pixv2 + pixv - 126);
								pixv = 126;
							}
						} else {
							pixv = (uint8)((pixv+1) >> 1);
							pixv2 = (uint8)(pixv2 + pixv);
							if ( pixv2 > 126 ) {
								pixv = (uint8)(pixv + (pixv + pixv2 - 126));
								pixv2 = 126;
							}
						}
#endif 

					}

					if ( (center < limA && !endA) || (center > limB && !endB) ) { 
						for (;;) {
							pixo = *ptr ;
							if ( pixo == 0 ) {
								*ptr = (uint8)(0x80 | pixv);
							} else {
								pixo &= 0x7f;
								if ( pixo > pixv )
									pixv = pixo;
								*ptr = pixv;
							}

							if ( done )
								break; 
							done = true;
							
							pixv = pixv2;
							for ( ;; ) {
#ifdef REVERSE_SC_Y_ORDER
									ptr += rowBytes;
#else
									ptr -= rowBytes;
#endif
								if ( ptr == ptrB )
									break; 
								pixo = *ptr;
								*ptr = (uint8)(pixo == 0 ? (0x80 | 126) : 126);
							}
						}
					} else {
						for (;;) {
							pixo = *ptr ;
							if ( pixo >= 128 ) {
								pixo = (uint8)(pixo - 128);
								if ( pixo > pixv )
									pixv = pixo;
								*ptr = pixv;
							} else {
								if ( pixv > pixo )
									*ptr = pixv;
							}

							if ( done )
								break; 
							done = true;
							
							pixv = pixv2;
							for ( ;; ) {
#ifdef REVERSE_SC_Y_ORDER
									ptr += rowBytes;
#else
									ptr -= rowBytes;
#endif
								if ( ptr == ptrB )
									break; 
								*ptr = 126;
							}
						}
					}
				}
				z		+= yStep;
				center	+=  64;
			} while( center <= lim );
		}
	}

	if ( ( !mostlyX) ) {
		
		if ( y0 < y2 ) {
			xA = x0; yA = y0; endA = end0;
			xB = x2; yB = y2; endB = end2;
		} else if ( y0 > y2 ) {
			xA = x2; yA = y2; endA = end2;
			xB = x0; yB = y0; endB = end0;
		}

		dist = yB - yA;

		limB = yB;
		limA = (yA + 31) & ~63;
		if ( absDy > absDx ) {
			lim 	= yB + yRadius;
			center	= (yA + 31 - yRadius) & ~63;
		} else {
			lim		= limB;
			center	= limA;
		}

		center += 32;
		
		
		
		CLIENT_ASSERT( dist+yRadius+yRadius < INTEGER_T2K_SC_LIMIT );

		if ( center <= lim ) {
			F26Dot6 z, x, xStep = xB - xA;
			z = xStep * (center - yA); xStep <<= 6;

#ifdef BOUNDS_CHECK_ON
			if ( (center>>6) < ymin )
			{
				SysBeep(10);
			}
			if ( (lim>>6) >= ymax )
			{
				SysBeep(10);
			}
#endif

			do
			{
				x		 = (xA + z / dist);

				
				{
					int done;
					int32 x1, x2;
					x1 = x - xRadius;
					x2 = x + xRadius;

#ifdef BOUNDS_CHECK_ON
					if ( (x1>>6) < xmin )
					{
						SysBeep(10);
					}
					if ( (x2>>6) >= xmax )
					{
						SysBeep(10);
					}
#endif

#ifdef REVERSE_SC_Y_ORDER
					ptr = &baseAddr[( ((center>>6) - ymin) ) * rowBytes - xmin];
#else
					ptr = &baseAddr[( h1 - ((center>>6) - ymin) ) * rowBytes - xmin];
#endif

					x = (x1>>6);
					

					
					if ( ((x1 ^ x2) & (~63)) == 0 ) {
						pixv = (uint8)(x2-x1);
						pixv = (uint8)(pixv+pixv);
						done = true;
					} else {
						pixv = (uint8)(63 - ( x1 & 63 ));
						pixv = (uint8)(pixv+pixv);
						pixv2 = (uint8)( x2 & 63 );
						pixv2 = (uint8)(pixv2+pixv2);
						done = false;

#ifdef AUTO_SHARPEN2
						if ( pixv >= pixv2 ) {
							pixv2 = (uint8)((pixv2+1) >> 1);
							pixv = (uint8)(pixv + pixv2);
							if ( pixv > 126 ) {
								pixv2 = (uint8)(pixv2 + pixv - 126);
								pixv = 126;
							}
						} else {
							pixv = (uint8)((pixv+1) >> 1);
							pixv2 = (uint8)(pixv2 + pixv);
							if ( pixv2 > 126 ) {
								pixv = (uint8)(pixv + pixv2 - 126);
								pixv2 = 126;
							}
						}
#endif 

					}

					if ( (center < limA && !endA) || (center > limB && !endB) ) { 
						for (;;) {
							pixo = ptr[x] ;
							if ( pixo == 0 ) {
								ptr[x] = (uint8)(0x80 | pixv);
							} else {
								pixo &= 0x7f;
								if ( pixo > pixv )
									pixv = pixo;
								ptr[x] = pixv;
							}

							if ( done )
								break; 
							done = true;
							
							pixv = pixv2;
							x2 >>= 6;
							for ( x = x+1; x < x2; x++ ) {
								pixo = ptr[x];
								ptr[x] = (uint8)(pixo == 0 ? (0x80 | 126) : 126);
							}
						}
					} else {
						for (;;) {
							pixo = ptr[x] ;
							if ( pixo >= 128 ) {
								pixo = (uint8)(pixo - 128);
								if ( pixo > pixv )
									pixv = pixo;
								ptr[x] = pixv;
							} else {
								if ( pixv > pixo )
									ptr[x] = pixv;
							}

							if ( done )
								break; 
							done = true;
							
							pixv = pixv2;
							x2 >>= 6;
							for ( x = x+1; x < x2; x++ ) {
								ptr[x] = 126;
							}
						}
					}
				}

				z		+= xStep;
				center	+=  64;

			} while( center <= lim );
		}
	}
}


static void DrawCurve(ffStrkConv *t, F26Dot6 x0, F26Dot6 y0, F26Dot6 x1, F26Dot6 y1, F26Dot6 x2, F26Dot6 y2,
					  int end0, int end2, int32 xRadius, int32 yRadius )
{
int32	dZ, error, count, midX, midY;
int32	Arr[16*7], *wp;

	wp = &Arr[0];
	
	dZ		= ((x0 - x1 - x1 + x2 ) >> 2); if ( dZ < 0 ) dZ = -dZ;
	error	= dZ;
	dZ		= ((y0 - y1 - y1 + y2 ) >> 2); if ( dZ < 0 ) dZ = -dZ;

	if ( dZ > error )
		error = dZ;

	for ( count = 0; error > 8; count++ ) {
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
			DrawLine( t, x0, y0, x2, y2, end0, end2 && wp <= Arr, xRadius, yRadius );
			end0 = false;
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


static void ParseStrokes(ffStrkConv *t, int32 xRadius, int32 yRadius, int8 omitBitMap,
						 FF_GetCacheMemoryPtr funcptr, void *theCache, int bitRange255, uint8 *remapBits  )
{
register int32	tmp;
register int32	*x = t->x;
register int32	*y = t->y;
int32			xmin, xmax;
int32			ymin, ymax;
int32			w, h, rowBytes, N;
int16			ctr, point, lastPoint;
uint8			*baseAddr;

	lastPoint = t->endPoint[t->numberOfContours-1];

	xmin = xmax = x[0];
	ymin = ymax = y[0];
	for ( point = 1; point <= lastPoint; point++ ) {
		if ( (tmp=x[point]) > xmax ) {
			xmax = tmp;
		} else if ( tmp < xmin ) {
			xmin = tmp;
		}
		if ( (tmp=y[point]) > ymax ) {
			ymax = tmp;
		} else if ( tmp < ymin ) {
			ymin = tmp;
		}
	}
	
	xmin -= xRadius*2+0;
	xmax += xRadius*2+0;
	ymin -= yRadius*2+0;
	ymax += yRadius*2+0;

	
	t->fLeft26Dot6 = xmin;
	t->left		= xmin = ( xmin + 0  ) >> 6;
	t->right	= xmax = ( xmax + 64 + 0 ) >> 6;
	t->fTop26Dot6 = ymax + 64;
	t->top		= ymin = ( ymin + 0  ) >> 6;
	t->bottom	= ymax = ( ymax + 64 + 0 ) >> 6;

	t->xmin = xmin;
	t->xmax = xmax;
	t->ymin = ymin;
	t->ymax = ymax;

	w = xmax - xmin;
	h = ymax - ymin;

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
		rowBytes = (w+3) & ~3;
#else
		rowBytes = w;
#endif

	t->rowBytes = rowBytes;
	t->baseAddr = NULL;

	if ( omitBitMap )
		return; 
	N = rowBytes * h;
	baseAddr = NULL;
	t->internal_baseAddr = false;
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
		register int32  i, lim = N >> 2;

		for ( i = 0; i < lim; i++ ) {
			lptr[i] = 0L;
		}
		for ( i <<=  2; i < N; i++ ) {
			baseAddr[i] = 0L;
		}
	}

	{
		register int8 *onCurve = t->onCurve;

		for ( ctr = 0; ctr < t->numberOfContours; ctr++ ) {
			F26Dot6 x0, y0, x2, y2;
			int openContour, end0, end2;
			lastPoint = t->endPoint[ctr];
			point = t->startPoint[ctr];
			x0 = x[point];
			y0 = y[point];

			openContour = x0 != x[lastPoint] || y0 != y[lastPoint];
			end0 = openContour;
			end2 = false;
			for ( point++; point <= lastPoint; point++ ) {
				x2 = x[point];
				y2 = y[point];
				if ( point >= lastPoint ) end2 = openContour;
				if ( onCurve[point] ) {
					DrawLine( t, x0, y0, x2, y2, end0, end2, xRadius, yRadius );

					x0 = x2;
					y0 = y2;
				} else {
					F26Dot6 x4, y4;

					point++;
					x4 = x[point];
					y4 = y[point];

					if ( !onCurve[point] ) {
						x4 = (x4 + x2 + 1) >> 1;
						y4 = (y4 + y2 + 1) >> 1;
						point--;
					}
					DrawCurve(  t, x0, y0, x2, y2, x4, y4, end0, end2, xRadius, yRadius );

#ifdef OLD
						x2 = ( x0 + x2 + x2 + x4 + 2 ) >> 2;
						y2 = ( y0 + y2 + y2 + y4 + 2 ) >> 2;
						DrawLine( t, x0, y0, x2, y2, end0, false, xRadius, yRadius );
						DrawLine( t, x2, y2, x4, y4, false, end2, xRadius, yRadius );
#endif

					x0 = x4;
					y0 = y4;
				}
				end0 = false;
			}
		}
	}

	
	{
		register int	i;
		register uint8	tmp8;

		if ( bitRange255 ) {
			
			for ( i = 0; i < N; i++ ) {
				tmp8 = baseAddr[i];								
				if ( tmp8 >= 128 ) {
					baseAddr[i] = 0;							
				} else {
					tmp8 = (uint8)(tmp8 + tmp8 + (tmp8>>5));	
					baseAddr[i] = (uint8)tmp8;					
				}
			}
		} else if ( remapBits != NULL ) {
			for ( i = 0; i < N; i++ ) {
				tmp8 = baseAddr[i];								
				if ( tmp8 >= 128 ) {
					baseAddr[i] = remapBits[ 0 ]; 				
				} else {
					baseAddr[i] = remapBits[ tmp8 ]; 			
				}
			}
		} else {
			for ( i = 0; i < N; i++ ) {
				if ( baseAddr[i] >= 128 ) {
					baseAddr[i] = 0;							
				}
			}
		}
	}
}



ffStrkConv *ff_NewStrkConv( tsiMemObject *mem, int16 numberOfContours, int16 *startPtr, int16 *endPtr,
							int32 *xPtr, int32 *yPtr, int8 *onCurvePtr )
{

register ffStrkConv *t = (ffStrkConv *)tsi_FastAllocN( mem, sizeof( ffStrkConv ), T2K_FB_SC );

	t->mem = mem;
	t->baseAddr = NULL;
	t->numberOfContours	= numberOfContours;
	t->startPoint		= startPtr;
	t->endPoint			= endPtr;

	t->x				= xPtr;
	t->y				= yPtr;

	t->onCurve			= onCurvePtr;

	return t; 
}


void MakeStrkBits(ffStrkConv *t, int8 omitBitMap, FF_GetCacheMemoryPtr funcptr, void *theCache,
				  int bitRange255, uint8 *remapBits, int32 xRadius, int32 yRadius  )
{
	ParseStrokes( t, xRadius, yRadius, omitBitMap, funcptr, theCache, bitRange255, remapBits  );
}



void ff_DeleteStrkConv( ffStrkConv *t )
{
	if ( t != NULL ) {
		if ( t->baseAddr != NULL)
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		tsi_FastDeAllocN( t->mem, (int8*)t, T2K_FB_SC );
	}
}

#endif 
#endif 




