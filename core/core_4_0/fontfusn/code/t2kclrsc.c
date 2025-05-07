/*
 * T2KCLRSC.c
 * Copyright (C) 1989-1998 all rights reserved by Type Solutions, Inc. Plaistow, NH, USA.
 * Author: Sampo Kaasila
 *
 * This software is the property of Type Solutions, Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and ownership of the software or intellectual property
 * therewithin is hereby transferred.
 *
 * This information in this software is subject to change without notice
 */
#include "syshead.h"
#include "config.h"
#include "dtypes.h"
#include "tsimem.h"
#include "t2ksc.h"
#include "t2kclrsc.h"
#include "util.h"

#include "t2kstrm.h"
#include "glyph.h"
#include "t2kexec.h"
#include "t2k.h"


#ifdef ENABLE_T2KE

tsiColorScanConv *tsi_NewColorScanConv(	tsiMemObject *mem, void	*T2KE, void *t2kHandle, short numberOfContours, short *startPtr, short *endPtr,
										tsiColorDescriptor *colorDescriptor, long numColorPlanes,
				              			long *xPtr, long *yPtr, char *onCurvePtr, uint8 greyScaleLevel, short *oox, short *ooy, uint16 UPEM, F26Dot6 oneHalfFUnit )
{
	uint16 i, totalNumberOfContours;
	register tsiColorScanConv *t = (tsiColorScanConv *)tsi_AllocMem( mem, sizeof( tsiColorScanConv ) );
	

	UNUSED( numberOfContours );
	t->mem	= mem;
	t->T2KE = T2KE;
	
	assert( colorDescriptor != NULL );
	assert( numColorPlanes > 0 );
	
	t->scArr 				= NULL;
	t->numColorPlanes		= numColorPlanes;
	
#ifdef OLD
	t->em0Dx = em0Dx;
	t->em0Dy = em0Dy;
	t->em1Dx = em1Dx;
	t->em1Dy = em1Dy;
	t->em0Len = util_EuclidianDistance( em0Dx, em0Dy);
	t->em1Len = util_EuclidianDistance( em1Dx, em1Dy);
	
	t->em0Dx = util_FixDiv( t->em0Dx, t->em0Len );	/* Normalize to length 1.0 */
	t->em0Dy = util_FixDiv( t->em0Dy, t->em0Len );
	
	t->em1Dx = util_FixDiv( t->em1Dx, t->em1Len ); /* Normalize to length 1.0 */
	t->em1Dy = util_FixDiv( t->em1Dy, t->em1Len );
#endif

	t->scArr 				= (tsiScanConv **)tsi_AllocMem( mem, t->numColorPlanes * sizeof( tsiScanConv * ) );
	t->colorDescriptor		= (tsiColorDescriptor *)tsi_AllocMem( mem, t->numColorPlanes * sizeof( tsiColorDescriptor ) );

	
	
	totalNumberOfContours	= 0;
	for ( i = 0; i < t->numColorPlanes; i++ ) {
		short numCtrs = colorDescriptor[i].numContoursInThisPlane;
		t->colorDescriptor[i] = colorDescriptor[i];
		{
			long point, endPoint;
			short xmax, xmin, ymax, ymin, tmp;
			
			if ( colorDescriptor[i].paintType != 0 &&  t->colorDescriptor[i].scaleType == T2K_SCALE_BY_CONTOUR) {
				point = startPtr[ totalNumberOfContours ];
				endPoint = endPtr[ totalNumberOfContours + numCtrs - 1 ];
				xmax = xmin = oox[point];
				ymax = ymin = ooy[point];
				for (;point <= endPoint; point++ ) {
					tmp = oox[point];
					if ( tmp < xmin ) {
						xmin = tmp;
					} else if ( tmp > xmax ) {
						xmax = tmp;
					}
					tmp = ooy[point];
					if ( tmp < ymin ) {
						ymin = tmp;
					} else if ( tmp > ymax ) {
						ymax = tmp;
					}
				}
			} else {
				xmin = ymin = 0;
				xmax = ymax = (short)UPEM;
			}
			
			T2K_TransformXFunits( (T2K *)t2kHandle,  xmin, &(t->colorDescriptor[i].axis0OrigX), &(t->colorDescriptor[i].axis0OrigY) );
			T2K_TransformXFunits( (T2K *)t2kHandle,  xmax, &(t->colorDescriptor[i].axis0DeltaX), &(t->colorDescriptor[i].axis0DeltaY) );
			t->colorDescriptor[i].axis0DeltaX -= t->colorDescriptor[i].axis0OrigX;
			t->colorDescriptor[i].axis0DeltaY -= t->colorDescriptor[i].axis0OrigY;
			
			
			t->colorDescriptor[i].axis0OrigX >>= 10;	/* convert to 26.6 */
			t->colorDescriptor[i].axis0OrigY >>= 10;
			t->colorDescriptor[i].axis0Length  = util_EuclidianDistance(t->colorDescriptor[i].axis0DeltaX, t->colorDescriptor[i].axis0DeltaY);
			t->colorDescriptor[i].axis0DeltaX = util_FixDiv( t->colorDescriptor[i].axis0DeltaX, t->colorDescriptor[i].axis0Length );	/* Normalize to length 1.0 */
			t->colorDescriptor[i].axis0DeltaY = util_FixDiv( t->colorDescriptor[i].axis0DeltaY, t->colorDescriptor[i].axis0Length );
			
			T2K_TransformYFunits( (T2K *)t2kHandle,  ymin, &(t->colorDescriptor[i].axis1OrigX), &(t->colorDescriptor[i].axis1OrigY) );
			T2K_TransformYFunits( (T2K *)t2kHandle,  ymax, &(t->colorDescriptor[i].axis1DeltaX), &(t->colorDescriptor[i].axis1DeltaY) );
			t->colorDescriptor[i].axis1DeltaX -= t->colorDescriptor[i].axis1OrigX;
			t->colorDescriptor[i].axis1DeltaY -= t->colorDescriptor[i].axis1OrigY;
			t->colorDescriptor[i].axis1OrigX >>= 10;	/* convert to 26.6 */
			t->colorDescriptor[i].axis1OrigY >>= 10;
			t->colorDescriptor[i].axis1Length  = util_EuclidianDistance(t->colorDescriptor[i].axis1DeltaX, t->colorDescriptor[i].axis1DeltaY);
			t->colorDescriptor[i].axis1DeltaX = util_FixDiv( t->colorDescriptor[i].axis1DeltaX, t->colorDescriptor[i].axis1Length );	/* Normalize to length 1.0 */
			t->colorDescriptor[i].axis1DeltaY = util_FixDiv( t->colorDescriptor[i].axis1DeltaY, t->colorDescriptor[i].axis1Length );
			
		}
		t->scArr[i] = tsi_NewScanConv( mem, (short)numCtrs, &startPtr[totalNumberOfContours], &endPtr[totalNumberOfContours],
				              		   xPtr, yPtr, onCurvePtr, greyScaleLevel, (char)colorDescriptor[i].curveType, false, false, oneHalfFUnit );
		totalNumberOfContours = (uint16)(totalNumberOfContours + numCtrs);
	}
	assert( totalNumberOfContours == numberOfContours );
	
	t->baseARGB = NULL;
	return t; /*****/
}

static void MapToNormalizedSpace( tsiColorDescriptor *color, long xmin, long xmax, long ymin, long ymax, long *xPtr, long *yPtr )
{
	register long tmpX, tmpY, tmpZ;
	register long x = *xPtr;
	register long y = *yPtr;
	
	x = util_FixMul( xmax-xmin, x );				/* [0,xmax-xmin] */
	y = util_FixMul( ymax-ymin, y );				/* [0,ymax-ymin] */
	x += xmin;										/* [xmin-xmax] */
	y += ymin;										/* [ymin-ymax] */

	tmpX = x - color->axis0OrigX;
	tmpY = y - color->axis0OrigY;
	tmpZ = util_FixMul( tmpX, color->axis0DeltaX ) + util_FixMul( tmpY, color->axis0DeltaY );

	tmpX = x - color->axis1OrigX;
	tmpY = y - color->axis1OrigY;
	y	 = util_FixMul( tmpX, color->axis1DeltaX ) + util_FixMul( tmpY, color->axis1DeltaY );
	x	 = tmpZ;

	x <<= 10; y <<= 10;								/* Convert to 16.16 */
	*xPtr = util_FixDiv(x, color->axis0Length );		/* normalize to [0,1.0] space,*/
	*yPtr = util_FixDiv(y, color->axis1Length );		/* It is clear that we can still be out of bounds */
}

void MakeColorBits( tsiColorScanConv *t, uint8 greyScaleLevel, char xWeightIsOne, char omitBitMap, FF_GetCacheMemoryPtr funcptr, void *theCache )
{
	register uint32 *baseARGB = NULL;
	register long i, N = 0, pIndex;
	register tsiScanConv *bwSC;
	long xmin, xmax, ymin, ymax;
	F16Dot16 cachedY, cachedDy, cachedDx;
	F16Dot16 x00, y00, x01, y01, x10, y10;
	int vectorsAreCached = false;
	int32 rowBytes, height;

	UNUSED( greyScaleLevel );
	cachedY = 0x8000000;
	height = rowBytes = 1;/* To avoid warnings */
	assert( greyScaleLevel > 0 );
	cachedDy = cachedDx = 0;/* To avoid warnings */


	x00 = y00 = x01 = y01 = x10 = y10 = 0;
#ifdef OLD
	bwSC = t->scArr[0]; assert( bwSC != NULL );
	xmin	= bwSC->xEdge[0];	xmax 	= xmin;
	ymin	= bwSC->yEdge[0];	ymax 	= ymin;
		
	for ( pIndex = 0; pIndex < t->numColorPlanes; pIndex++ ) {
		register long *xEdge, *yEdge;
		
		bwSC	= t->scArr[pIndex];
		xEdge	= bwSC->xEdge;
		yEdge	= bwSC->yEdge;
		N = bwSC->numEdges;
		for ( i = 0; i < N; i++ ) {
			long x = xEdge[i];
			long y = yEdge[i];

			if ( x < xmin ) {
				xmin = x;
			} else if ( x > xmax ) {
				xmax = x;
			}
			if ( y < ymin ) {
				ymin = y;
			} else if ( y > ymax ) {
				ymax = y;
			}
		}
	}
#endif /* OLD */
	bwSC = t->scArr[0]; assert( bwSC != NULL );
	MakeBits( bwSC, xWeightIsOne, true, NULL, NULL ); /* Omit bitmap generation */
	xmin = bwSC->xminSC;
	xmax = bwSC->xmaxSC;
	ymin = bwSC->yminSC;
	ymax = bwSC->ymaxSC;
	for ( pIndex = 1; pIndex < t->numColorPlanes; pIndex++ ) {
		bwSC = t->scArr[pIndex];
		MakeBits( bwSC, xWeightIsOne, true, NULL, NULL ); /* Omit bitmap generation */
		if ( bwSC->xminSC < xmin ) {
			xmin = bwSC->xminSC;
		} else if ( bwSC->xmaxSC > xmax ) {
			xmax = bwSC->xmaxSC;
		}
		if ( bwSC->yminSC < ymin ) {
			ymin = bwSC->yminSC;
		} else if ( bwSC->ymaxSC > ymax ) {
			ymax = bwSC->ymaxSC;
		}

	}	

	for ( pIndex = 0; pIndex < t->numColorPlanes; pIndex++ ) {
		register uint8 *baseGrey;
		int32 R,G,B,alpha;
		uint32 paintType = t->colorDescriptor[pIndex].paintType;
		short scaleType = t->colorDescriptor[pIndex].scaleType;
		


		
		if ( scaleType != T2K_SCALE_BY_EM && paintType != 0 ) {
			vectorsAreCached = false;
		}
		
		if ( !vectorsAreCached && paintType != 0 ) {
			F16Dot16 x, y;
		
			x = 0;
			y = 0;
			MapToNormalizedSpace( &(t->colorDescriptor[pIndex]), xmin, xmax, ymin, ymax, &x, &y);
			x00 = x; y00 = y;
			x = ONE16Dot16;
			y = 0;
			MapToNormalizedSpace( &(t->colorDescriptor[pIndex]), xmin, xmax, ymin, ymax, &x, &y);
			x10 = x-x00; y10 = y-y00;
			x = 0;
			y = ONE16Dot16;
			MapToNormalizedSpace( &(t->colorDescriptor[pIndex]), xmin, xmax, ymin, ymax, &x, &y);
			x01 = x-x00; y01 = y-y00;
			vectorsAreCached = true;
		}
		bwSC = t->scArr[pIndex];
		bwSC->xminSC = xmin; bwSC->xmaxSC = xmax;
		bwSC->yminSC = ymin; bwSC->ymaxSC = ymax;

		MakeBits( bwSC, xWeightIsOne, omitBitMap, NULL, NULL );

		

		R = G = B = 0; /* To avoid warnings */
		if ( paintType == 0 ) {
			R = (int32)((t->colorDescriptor[pIndex].ARGB >> 16) & 0xff);
			G = (int32)((t->colorDescriptor[pIndex].ARGB >>  8) & 0xff);
			B = (int32)((t->colorDescriptor[pIndex].ARGB >>  0) & 0xff);
		}
			
		baseGrey = bwSC->baseAddr;
		if ( pIndex == 0 ) {
			t->rowBytes		= rowBytes = bwSC->rowBytes;
			t->fTop26Dot6	= bwSC->fTop26Dot6;
			t->fLeft26Dot6 	= bwSC->fLeft26Dot6;
			t->left 		= bwSC->left;
			t->right 		= bwSC->right;
			t->top 			= bwSC->top;
			t->bottom		= bwSC->bottom;
			if ( omitBitMap ) return; /*****/ /*****/ /*****/ /*****/ /*****/ /*****/ /*****/

			
			height			= bwSC->bottom - bwSC->top;
			N 				= rowBytes * height;
			baseARGB 				= NULL;
			t->internal_baseARGB	= false;
			if ( funcptr != NULL ) {
				baseARGB = (uint32 *) funcptr( theCache, N * sizeof( uint32 )  ); /* can return NULL */
			}
			if ( baseARGB == NULL ) {
				baseARGB				= (uint32 *)tsi_AllocMem( t->mem, N * sizeof( uint32 ) ); assert( baseARGB != NULL );
				t->internal_baseARGB	= true;
			}
			t->baseARGB			= baseARGB;
			
			for ( i = 0; i < N; i++ ) {
				uint32 result, thisColor;
				
				alpha = baseGrey[i];
				result = 0; /* Clear the memory if alpha != 0 */
				if ( alpha != 0 ) {
					if ( paintType != 0 ) {
						F16Dot16 x, y, *gStackValues;
						
						y = i / rowBytes; 									/* 0 .. height-1	*/
						if ( y != cachedY ) {
							cachedY = y;
							y = ONE16Dot16 - util_FixDiv( y , height-1  );	/* 0 -- 1.0			*/
							cachedDx = x00 + util_FixMul( x01, y );
							cachedDy = y00 + util_FixMul( y01, y );
						}
						x = i % rowBytes; 									/* 0 .. rowBytes-1	*/
						x = util_FixDiv( x , rowBytes-1  );					/* 0 -- 1.0			*/
						y = util_FixMul( y10, x ) + cachedDy;
						x = util_FixMul( x10, x ) + cachedDx;
						/* MapToNormalizedSpace( &(t->colorDescriptor[pIndex]), xmin, xmax, ymin, ymax, &x, &y); */
										
						if ( scaleType == T2K_SCALE_BY_CONTOUR ) {
							if ( x < 0 ) x = 0; else if ( x > ONE16Dot16 ) x = ONE16Dot16;
							if ( y < 0 ) y = 0; else if ( y > ONE16Dot16 ) y = ONE16Dot16;
						} else {
							x &= 0xffff;
							y &= 0xffff;
						}
						
						
						gStackValues = tsi_T2KEGetARGB( t->T2KE, x, y, paintType );
						alpha = alpha * (gStackValues[0]>>16); alpha /= 255;
						R = (gStackValues[1]>>16); G = (gStackValues[2]>>16); B = (gStackValues[3]>>16);
					}
					assert( alpha >= 0 && alpha <= 126 );
					alpha 		 = alpha + alpha + (alpha>>5); /* map 126 to 255 */
					result		 = (uint32)alpha; result <<= 24;
					alpha++; /* [1,255] -> [2,256], so we can divide with 256 */
alpha = 256;
					thisColor 	 = (uint32)(alpha * R); /* we are << 8 */
					result 		|= (thisColor << 8) & 0x00ff0000;
					thisColor 	 = (uint32)(alpha * G); /* we are << 8 */
					result 		|= thisColor & 0x0000ff00;
					thisColor 	 = (uint32)(alpha * B); /* we are << 8 */
					result 		|= (thisColor >> 8); /* no need to and with a mask here */
				}
				baseARGB[i]	 = result; /* Always write out the result zero or otherwise. */
			}
		} else {
			for ( i = 0; i < N; i++ ) {
				alpha = baseGrey[i];
				if ( alpha != 0 ) {
					uint32 result;
					int32 old_alpha, oldR,oldG,oldB;
					
					if ( paintType != 0 ) {
						F16Dot16 x, y, *gStackValues;
						
						y = i / rowBytes; 									/* 0 .. height-1	*/
						if ( y != cachedY ) {
							cachedY = y;
							y = ONE16Dot16 - util_FixDiv( y , height-1  );	/* 0 -- 1.0			*/
							cachedDx = x00 + util_FixMul( x01, y );
							cachedDy = y00 + util_FixMul( y01, y );
						}
						x = i % rowBytes; 									/* 0 .. rowBytes-1	*/
						x = util_FixDiv( x , rowBytes-1  );					/* 0 -- 1.0			*/
						y = util_FixMul( y10, x ) + cachedDy;
						x = util_FixMul( x10, x ) + cachedDx;
						/* MapToNormalizedSpace( &(t->colorDescriptor[pIndex]), xmin, xmax, ymin, ymax, &x, &y); */
										
						if ( scaleType == T2K_SCALE_BY_CONTOUR ) {
							if ( x < 0 ) x = 0; else if ( x > ONE16Dot16 ) x = ONE16Dot16;
							if ( y < 0 ) y = 0; else if ( y > ONE16Dot16 ) y = ONE16Dot16;
						} else {
							x &= 0xffff;
							y &= 0xffff;
						}
						
						
						gStackValues = tsi_T2KEGetARGB( t->T2KE, x, y, paintType );
						alpha = alpha * (gStackValues[0]>>16); alpha /= 255;
						R = (gStackValues[1]>>16); G = (gStackValues[2]>>16); B = (gStackValues[3]>>16);
					}
					assert( alpha >= 0 && alpha <= 126 );
					alpha 		= alpha + alpha + (alpha>>5); /* map 126 to 255 */
					result 		= baseARGB[i];
					old_alpha	= (long)( result >> 24); 
					oldR		= (long)((result >> 16) & 0xff);
					oldG		= (long)((result >>  8) & 0xff);
					oldB		= (long)(result & 0xff);
					
					alpha++; 	/* [1,255] -> [2,256] */
					old_alpha 	= old_alpha + (old_alpha>>7); /* [0,255] -> [0,256] */
					
					oldR 		= oldR + (alpha*( R - oldR ) >> 8); /* (((long)(256-alpha) * oldR + alpha * R	)>>8) & 0xff; */
					oldG 		= oldG + (alpha*( G - oldG ) >> 8);
					oldB 		= oldB + (alpha*( B - oldB ) >> 8);
					alpha 		= old_alpha + (alpha*(256-old_alpha) >> 8) - 1; /* [1,256] -> [0,255] */
					
					result  = (uint32)alpha;	result <<= 8; 
					result |= oldR; 			result <<= 8;
					result |= oldG; 			result <<= 8;
					result |= oldB;
					baseARGB[i] = result;
				}
			}
		}
		tsi_FastDeAllocN( t->mem, bwSC->baseAddr, T2K_FB_SC_BITMAP ); bwSC->baseAddr = NULL;
	}
}


void tsi_DeleteColorScanConv( tsiColorScanConv *t )
{
	
	if ( t != NULL ) {
		long i;
		
		for ( i = 0; i < t->numColorPlanes; i++ ) {
			tsi_DeleteScanConv( t->scArr[i] );
		}
		tsi_DeAllocMem( t->mem, (char *)t->scArr );
		tsi_DeAllocMem( t->mem, (char *)t->colorDescriptor );
		tsi_DeAllocMem( t->mem, (char *)t->baseARGB );
		tsi_DeAllocMem( t->mem, (char *)t );
	}
}
	
	
#endif /* ENABLE_T2KE */
