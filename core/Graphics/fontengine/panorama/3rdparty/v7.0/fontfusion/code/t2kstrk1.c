/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2kstrk1.c,v 1.10 2012/01/19 21:11:59 sflynn Exp $

 * t2kstrk1.c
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

#ifdef ENABLE_TTF_FONT
#ifdef ENABLE_T2KS

#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_TRUETYPE_HEADER
#include FF_T2KSTRK1_HEADER
#include FF_UTIL_HEADER

#define MITER_JOIN	0
#define ROUND_JOIN	1
#define BEVEL_JOIN	2

#define BUTT_CAP				0
#define SQUARE_50PERCENT_CAP	1
#define ROUND_CAP				2
#define SQUARE_CAP				3


typedef struct
{
	
	tsiMemObject	*mem;

	int32			leftCount, leftMaxCount;
	int16			*xyLeft;
	int32			rightCount, rightMaxCount;
	int16			*xyRight;

	
	int				rot1Dx, rot1Dy, rot1IsForPoint;
	
} PathClass;


static PathClass *New_PathClass( tsiMemObject *mem )
{
	PathClass *t;

	t  = (PathClass*) tsi_AllocMem( mem, sizeof( PathClass ) );

	t->mem				= mem;
	t->leftCount 		= 0;
	t->rightCount		= 0;

	t->leftMaxCount	 	= 256;
	t->rightMaxCount	= 256;

	t->xyLeft 	= (int16*)tsi_AllocMem( mem, sizeof(int16) * t->leftMaxCount );
	t->xyRight 	= (int16*)tsi_AllocMem( mem, sizeof(int16) * t->rightMaxCount );

	t->rot1IsForPoint = -1;
	return t; 
}


static void Delete_PathClass( PathClass *t )
{
	tsi_DeAllocMem( t->mem, (void*)t->xyLeft );
	tsi_DeAllocMem( t->mem, (void*)t->xyRight );
	tsi_DeAllocMem( t->mem, (void*)t );
}

typedef void (*PF_ADD_POINT) ( PathClass *t, int16 x, int16 y, int16 onOff );



static void AddLeftPoint( register PathClass *t, int16 x, int16 y, int16 onOff )
{
register int32	count = t->leftCount;
register int16	*xyLeft;

	if ( (t->leftCount = count + 3) > t->leftMaxCount ) {
		t->leftMaxCount = count + (count>>1) + 16;
		t->xyLeft = (int16*)tsi_ReAllocMem( t->mem, t->xyLeft, sizeof(int16) * t->leftMaxCount );
#ifdef KLC_WRK
		if (t->xyLeft == NULL)
			return;
#endif
	}

	xyLeft = &t->xyLeft[count];
	xyLeft[ 0 ] = x;
	xyLeft[ 1 ] = y;
	xyLeft[ 2 ] = onOff;
}


static void Add2LeftPoints(register PathClass *t, int16 x1, int16 y1, int16 onOff1,
						   int16 x2, int16 y2, int16 onOff2 )
{
register int32	count = t->leftCount;
register int16	*xyLeft;

	if ( (t->leftCount = count + 6) > t->leftMaxCount ) {
		t->leftMaxCount = count + (count>>1) + 16;
		t->xyLeft 	= (int16*)tsi_ReAllocMem( t->mem, t->xyLeft, sizeof(int16) * t->leftMaxCount );
#ifdef KLC_WRK
		if (t->xyLeft == NULL)
			return;
#endif
	}

	xyLeft = &t->xyLeft[count];
	xyLeft[ 0 ] = x1;
	xyLeft[ 1 ] = y1;
	xyLeft[ 2 ] = onOff1;
	xyLeft[ 3 ] = x2;
	xyLeft[ 4 ] = y2;
	xyLeft[ 5 ] = onOff2;
}



static void AddRightPoint( PathClass *t, int16 x, int16 y, int16 onOff )
{
int32			count = t->rightCount;
register int16	*xyRight;

	if ( ( t->rightCount = count + 3) > t->rightMaxCount ) {
		t->rightMaxCount = count + (count>>1) + 16;
		t->xyRight 	= (int16*)tsi_ReAllocMem( t->mem, t->xyRight, sizeof(int16) * t->rightMaxCount );
#ifdef KLC_WRK
		if (t->xyRight == NULL)
			return;
#endif
	}

	xyRight = &t->xyRight[count];
	xyRight[ 0 ] = x;
	xyRight[ 1 ] = y;
	xyRight[ 2 ] = onOff;
}



static int Distance( int dx, int dy )
{
int32 root, square;

	if ( dy == 0 ) {
		if ( dx < 0 ) dx = -dx;
		root = dx;
	} else if ( dx == 0 ) {
		if ( dy < 0 ) dy = -dy;
		root = dy;
	} else {
		if ( dx < 0 ) dx = -dx;
		if ( dy < 0 ) dy = -dy;

		root = dx > dy ? dx + (dy>>1) : dy + (dx>>1);

		CLIENT_ASSERT( dx >= 0 && dx < 32768 );
		CLIENT_ASSERT( dy >= 0 && dy < 32768 );

		
		square = (int32)dx*dx + (int32)dy*dy;
		root = (( root + square/root) + 1 ) >> 1;
		root = (( root + square/root) + 1 ) >> 1; 
	}

	return root; 
}


static int ApproxDistance( int dx, int dy)
{
	if (dy<0)
		dy = -dy;
	if (dx<0)
		dx = -dx;

	return (dx > dy ? dx + (dy>>1) : dy + (dx>>1)) ; 
}



static int IsIntersection(int16 line1_pt1_x, int16 line1_pt1_y, int16 line1_pt2_x, int16 line1_pt2_y,
						  int16 line2_pt1_x, int16 line2_pt1_y, int16 line2_pt2_x, int16 line2_pt2_y,
						  int16 *x, int16 *y )
{
int32	dx1, dy1, dx2, dy2, x1, y1, x2, y2;
int32	Num,Denom, t1, t2;
int		result = false;

	dx1 = line1_pt2_x - line1_pt1_x;
	dy1 = line1_pt2_y - line1_pt1_y;
	dx2 = line2_pt2_x - line2_pt1_x;
	dy2 = line2_pt2_y - line2_pt1_y;

	x1 = line1_pt1_x; y1 = line1_pt1_y;
	x2 = line2_pt1_x; y2 = line2_pt1_y;

	Num   = (y2 - y1) * dx1 - (x2 - x1) * dy1;
	Denom = dx2 * dy1 - dy2 * dx1;

	if ( Denom != 0  ) {
		t1 = util_FixDiv( Num, Denom );
		
		if ( t1 >= 0 && t1 <= ONE16Dot16 ) {
			Num   = (y1 - y2) * dx2 - (x1 - x2) * dy2;
			Denom = dx1 * dy2 - dy1 * dx2;
			if ( Denom != 0   ) {
				t2 = util_FixDiv( Num, Denom );
				if (  t2 >= 0 && t2 <= ONE16Dot16 ) {
					result = true;
				}
			}
		}
		*x = (int16)( x2 + ((util_FixMul( dx2<<2, t1 )+2)>>2) );
		*y = (int16)( y2 + ((util_FixMul( dy2<<2, t1 )+2)>>2) );
	} else {
		*x = (int16)((line1_pt2_x+line2_pt1_x)/2);
		*y = (int16)((line1_pt2_y+line2_pt1_y)/2);
	}

	return result; 
}


#define SafeFixDiv(a,b)  ((b) != 0 ? util_FixDiv( (a), (b)) : ONE16Dot16 )


static void lineJoin(PathClass *t, int joinType, int x1, int y1, int x2, int y2, int onOff2,
					 int pointNum2, int x3, int y3, int r  )
{
PF_ADD_POINT	AddOutsidePoint;

F16Dot16	length, mul;
int32		area;
int32		direction;
int16		xLeft, yLeft, xRight, yRight;
int16		xOutside, yOutside;
int			rot1Dx, rot1Dy, rot2Dx, rot2Dy;
int			miterLimit = r + r;
int			iLeft, iRight;
int			posArea, maxArea;
int			d1 = ApproxDistance( x2-x1, y2-y1 );
int			d2 = ApproxDistance( x3-x2, y3-y2 );

	
	area = (int32)(x2-x1)*(y3-y2) - (int32)(y2-y1)*(x3-x2); 
	posArea = area;
	if ( posArea< 0 )
		posArea = -posArea;
	maxArea = d1*d2;

	
	direction = ((int32)(x2-x1)*(x3-x2) + (int32)(y2-y1)*(y3-y2));

	if ( ( posArea < (maxArea>>3) && direction > 0 ) || ( !onOff2  && posArea < (maxArea>>2) && direction < 0 ) ) {
		rot1Dx = -(y3 - y1);	
		rot1Dy =   x3 - x1;		

		length = Distance( rot1Dx+rot1Dx, rot1Dy+rot1Dy );
		mul = SafeFixDiv( r+r, length);
		rot1Dx = util_FixMul( rot1Dx, mul );
		rot1Dy = util_FixMul( rot1Dy, mul );

		length = Distance( rot1Dx<<3, rot1Dy<<3);
#ifdef OLD_ROUNDING
		mul = SafeFixDiv( r+r, length);
		rot1Dx = util_FixMul( rot1Dx, mul );
		rot1Dy = util_FixMul( rot1Dy, mul );
#endif
	    if ( length > 0 ) {
      		register int r8 = r<<3;
			if ( rot1Dx >= 0 ) {
				rot1Dx = ( rot1Dx * ( r8 ) + (length >>1) ) / length;
			} else {
				rot1Dx = -rot1Dx;
				rot1Dx = ( rot1Dx * ( r8 ) + (length >>1) ) / length;
				rot1Dx = -rot1Dx;
			}
			if ( rot1Dy >= 0 ) {
				rot1Dy = ( rot1Dy * ( r8 ) + (length >>1) ) / length;
			} else {
				rot1Dy = -rot1Dy;
				rot1Dy = ( rot1Dy * ( r8 ) + (length >>1) ) / length;
				rot1Dy = -rot1Dy;
			}
	    }


		AddLeftPoint(  t, (int16)(x2+rot1Dx), (int16)(y2+rot1Dy), (int16)onOff2 );
		AddRightPoint( t, (int16)(x2-rot1Dx), (int16)(y2-rot1Dy), (int16)onOff2 );

		return; 
	}

	
	
	
	if ( pointNum2 == t->rot1IsForPoint ) {
		rot1Dx = t->rot1Dx;
		rot1Dy = t->rot1Dy;
	} else {
		rot1Dx = -(y2 - y1);	
		rot1Dy =   x2 - x1;		

		length = Distance( rot1Dx+rot1Dx, rot1Dy+rot1Dy );
		mul = SafeFixDiv( r+r, length);
		rot1Dx = util_FixMul( rot1Dx, mul );
		rot1Dy = util_FixMul( rot1Dy, mul );

		length = Distance( rot1Dx<<3, rot1Dy<<3 );
#ifdef OLD_ROUNDING
		mul = SafeFixDiv( r+r, length);
		rot1Dx = util_FixMul( rot1Dx, mul );
		rot1Dy = util_FixMul( rot1Dy, mul );
#endif
		if ( length > 0 ) {
      		register int r8 = r<<3;
			if ( rot1Dx >= 0 ) {
				rot1Dx = ( rot1Dx * ( r8 ) + (length >>1) ) / length;
			} else {
				rot1Dx = -rot1Dx;
				rot1Dx = ( rot1Dx * ( r8 ) + (length >>1) ) / length;
				rot1Dx = -rot1Dx;
			}
			if ( rot1Dy >= 0 ) {
				rot1Dy = ( rot1Dy * ( r8 ) + (length >>1) ) / length;
			} else {
				rot1Dy = -rot1Dy;
				rot1Dy = ( rot1Dy * ( r8 ) + (length >>1) ) / length;
				rot1Dy = -rot1Dy;
			}
	    }

	}

	
	rot2Dx = -(y3 - y2);	
	rot2Dy =   x3 - x2;		
	length = Distance( rot2Dx+rot2Dx, rot2Dy+rot2Dy );

	mul = SafeFixDiv( r+r, length);
	rot2Dx = util_FixMul( rot2Dx, mul );
	rot2Dy = util_FixMul( rot2Dy, mul );
	length = Distance( rot2Dx<<3, rot2Dy<<3 );
#ifdef OLD_ROUNDING
	mul = SafeFixDiv( r+r, length);
	rot2Dx = util_FixMul( rot2Dx, mul );
	rot2Dy = util_FixMul( rot2Dy, mul );
#endif
	if ( length > 0 ) {
      	register int r8 = r<<3;
		if ( rot2Dx >= 0 ) {
			rot2Dx = ( rot2Dx * ( r8 ) + (length >>1) ) / length;
		} else {
			rot2Dx = -rot2Dx;
			rot2Dx = ( rot2Dx * ( r8 ) + (length >>1) ) / length;
			rot2Dx = -rot2Dx;
		}
		if ( rot2Dy >= 0 ) {
			rot2Dy = ( rot2Dy * ( r8 ) + (length >>1) ) / length;
		} else {
			rot2Dy = -rot2Dy;
			rot2Dy = ( rot2Dy * ( r8 ) + (length >>1) ) / length;
			rot2Dy = -rot2Dy;
		}
    }

	
	t->rot1Dx = rot2Dx; t->rot1Dy = rot2Dy;
	t->rot1IsForPoint = pointNum2+1;

	iLeft  = IsIntersection((int16)(x1+rot1Dx), (int16)(y1+rot1Dy), (int16)(x2+rot1Dx),
							(int16)(y2+rot1Dy), (int16)(x2+rot2Dx), (int16)(y2+rot2Dy),
							(int16)(x3+rot2Dx), (int16)(y3+rot2Dy), &xLeft,  &yLeft );

	iRight = IsIntersection((int16)(x1-rot1Dx), (int16)(y1-rot1Dy), (int16)(x2-rot1Dx),
							(int16)(y2-rot1Dy), (int16)(x2-rot2Dx), (int16)(y2-rot2Dy),
							(int16)(x3-rot2Dx), (int16)(y3-rot2Dy), &xRight, &yRight );

	{

		if ( area > 0 ) {
			
			xOutside = xRight;
			yOutside = yRight;
			rot1Dx = -rot1Dx;
			rot1Dy = -rot1Dy;
			rot2Dx = -rot2Dx;
			rot2Dy = -rot2Dy;

			
			if ( iLeft || !onOff2 ) {
				AddLeftPoint( t, xLeft, yLeft, (int16)onOff2 );
			} else {
				
				Add2LeftPoints( t, (int16)(x2-rot1Dx), (int16)(y2-rot1Dy), (int16)onOff2,
								   (int16)(x2-rot2Dx), (int16)(y2-rot2Dy), (int16)onOff2  );
			}
			AddOutsidePoint = AddRightPoint;
		} else {
			
			xOutside = xLeft;
			yOutside = yLeft;
			
			
			if ( iRight || !onOff2 ) {
				AddRightPoint( t, xRight, yRight, (int16)onOff2 );
			} else {
				
				AddRightPoint( t, (int16)(x2-rot1Dx), (int16)(y2-rot1Dy), (int16)onOff2  );
				AddRightPoint( t, (int16)(x2-rot2Dx), (int16)(y2-rot2Dy), (int16)onOff2  );
			}
			AddOutsidePoint = AddLeftPoint;
		}

		if ( joinType == MITER_JOIN || onOff2 == 0 ) {
			
			if ( Distance( xOutside - x2, yOutside - y2 ) <= miterLimit || onOff2 == 0 ) {
				AddOutsidePoint( t, xOutside, yOutside, (int16)onOff2);
			} else {
				
				CLIENT_ASSERT( onOff2 != 0 );
				AddOutsidePoint( t, (int16)(x2+rot1Dx), (int16)(y2+rot1Dy), 1 );
				AddOutsidePoint( t, (int16)(x2+rot2Dx), (int16)(y2+rot2Dy), 1 );
			}
		} else if ( joinType == ROUND_JOIN ) {
			int16 xRot, yRot, p0x, p0y, p1x, p1y, p2x, p2y, dx, dy;
			length = Distance( dx = (int16)(xOutside - x2), dy = (int16)(yOutside - y2 ));
			mul = SafeFixDiv( r, length);
			dx = (int16)util_FixMul( dx, mul );
			dy = (int16)util_FixMul( dy, mul );
			p0x  = (int16)(x2 + dx);
			p0y  = (int16)(y2 + dy);
			xRot = (int16)-dy;
			yRot =  dx;
			util_ComputeIntersection((int16)(x1+rot1Dx), (int16)(y1+rot1Dy), (int16)(x2+rot1Dx),
									 (int16)(y2+rot1Dy), (int16)(p0x), (int16)(p0y),
									 (int16)(p0x+xRot),  (int16)(p0y+yRot), &p1x, &p1y );

			util_ComputeIntersection((int16)(x2+rot2Dx), (int16)(y2+rot2Dy), (int16)(x3+rot2Dx),
									 (int16)(y3+rot2Dy), (int16)(p0x), (int16)(p0y),
									 (int16)(p0x+xRot),  (int16)(p0y+yRot), &p2x, &p2y );

			AddOutsidePoint( t, (int16)(x2+rot1Dx), (int16)(y2+rot1Dy), 1 );
			
			AddOutsidePoint( t, p1x, p1y, 0 );
			AddOutsidePoint( t, p2x, p2y, 0 );
			AddOutsidePoint( t, (int16)(x2+rot2Dx), (int16)(y2+rot2Dy), 1 );
		} else if ( joinType == BEVEL_JOIN ) {
			AddOutsidePoint( t, (int16)(x2+rot1Dx), (int16)(y2+rot1Dy), 1 );
			AddOutsidePoint( t, (int16)(x2+rot2Dx), (int16)(y2+rot2Dy), 1 );
		} else {
			;
			CLIENT_ASSERT(false );
		}
	}
}



static void EndCap( PathClass *t, int capType, int x, int y, int dx, int dy, int r )
{
int			xr, yr, rot1Dx, rot1Dy;
F16Dot16	length, mul;

	
	length = Distance( dx+dx, dy+dy );
	mul = SafeFixDiv( r+r, length);
	dx = util_FixMul( dx, mul );
	dy = util_FixMul( dy, mul );
	length = Distance( dx<<3, dy<<3);
#ifdef OLD_ROUNDING
	mul = SafeFixDiv( r+r, length);
	dx = util_FixMul( dx, mul );
	dy = util_FixMul( dy, mul );
#endif
    if ( length > 0 ) {
        register int r8 = r<<3;

		if ( dx >= 0 ) {
			dx = ( dx * ( r8 ) + (length >>1) ) / length;
		} else {
			dx = -dx;
			dx = ( dx * ( r8 ) + (length >>1) ) / length;
			dx = -dx;
		}
		if ( dy >= 0 ) {
			dy = ( dy * ( r8 ) + (length >>1) ) / length;
		} else {
			dy = -dy;
			dy = ( dy * ( r8 ) + (length >>1) ) / length;
			dy = -dy;
		}
    }

	xr = x + dx;
	yr = y + dy;
	
	rot1Dx = -dy;	
	rot1Dy =  dx;   

	if ( capType == SQUARE_CAP ) {
		Add2LeftPoints( t, (int16)(xr + rot1Dx), (int16)(yr + rot1Dy), 1,
						   (int16)(xr - rot1Dx), (int16)(yr - rot1Dy), 1 );
	} else if ( capType == BUTT_CAP ) {
		Add2LeftPoints( t, (int16)(x  + rot1Dx), (int16)(y  + rot1Dy), 1,
		    			   (int16)(x  - rot1Dx), (int16)(y  - rot1Dy), 1 );
	} else if ( capType == SQUARE_50PERCENT_CAP ) {
		xr = x + ((dx+1)>>1);
		yr = y + ((dy+1)>>1);
		Add2LeftPoints( t, (int16)(xr  + rot1Dx), (int16)(yr  + rot1Dy), 1,
						   (int16)(xr  - rot1Dx), (int16)(yr  - rot1Dy), 1 );
	} else if ( capType == ROUND_CAP ) {
		Add2LeftPoints( t, (int16)(x  + rot1Dx), (int16)(y  + rot1Dy), 1,
						   (int16)(xr + rot1Dx), (int16)(yr + rot1Dy), 0 );
		Add2LeftPoints( t, (int16)(xr - rot1Dx), (int16)(yr - rot1Dy), 0,
						   (int16)(x  - rot1Dx), (int16)(y  - rot1Dy), 1 );
	}
}



static void glyph_EnsureSpaceForNPoints( GlyphClass *glyph, int N )
{
if ( N  > glyph->pointCountMax ) {

	register int	limit, i;
	register int16	*oox, *ooy;
	register uint8	*onCurve;
	register int16	*ooxOld, *ooyOld;
	register uint8	*onCurveOld;
	F26Dot6			*memBase;

	
	memBase = glyph->x; ooxOld = glyph->oox; ooyOld = glyph->ooy; onCurveOld = glyph->onCurve;
	limit = N + SbPtCount;
	AllocGlyphPointMemory( glyph, limit );
	oox = glyph->oox; ooy = glyph->ooy; onCurve = glyph->onCurve;

	limit = glyph->pointCount + SbPtCount; 
	for ( i = 0; i < limit; i++ ) {
		oox[i]          = ooxOld[i];
		ooy[i]          = ooyOld[i];
		onCurve[i]      = onCurveOld[i];
		}
	tsi_FastDeAllocN( glyph->mem, memBase, T2K_FB_POINTS); 
	}
}


static int32 myDist( PathClass *path, int32 leftIndex, int32 rightIndex )
{
int32	dx = path->xyLeft[leftIndex]   - path->xyRight[rightIndex];
int32	dy = path->xyLeft[leftIndex+1] - path->xyRight[rightIndex+1];

	if ( dx < 0 )
		dx = -dx;
	if ( dy < 0 )
		dy = -dy;

	return dx + dy; 
}


static int IsOverExtended( PathClass *path )
{
int32	dist_0   = 0;
int32	dist_180 = 0;
int32	leftIndex, rightIndex, rightMidIndex;
int32	leftCountDiv2 = path->leftCount >> 1;

	rightMidIndex = (path->rightCount + 1 ) / 2;
	rightMidIndex = (rightMidIndex+rightMidIndex+3)/6;
	rightMidIndex = rightMidIndex + rightMidIndex + rightMidIndex;

	for ( leftIndex = 0; leftIndex < path->leftCount; leftIndex += 3) {
		
		rightIndex = (leftIndex * path->rightCount + leftCountDiv2) / path->leftCount;
		rightIndex = (rightIndex+rightIndex+3)/6;
		rightIndex = rightIndex + rightIndex + rightIndex;
		if ( rightIndex >= path->rightCount ) {
			rightIndex = path->rightCount - 3;
		}
		
		dist_0 += myDist( path, leftIndex, rightIndex );
		rightIndex = rightIndex + rightMidIndex;
		if ( rightIndex >= path->rightCount ) {
			rightIndex = rightIndex - path->rightCount;
		}
		
		dist_180 += myDist( path, leftIndex, rightIndex );
	}

	return dist_180 <= dist_0; 
}


static void glyph_MergePathIntoGlyph( GlyphClass *glyph, PathClass *path, int open )
{
int				i, limit, point, count;
register int16	*oox, *ooy;
register uint8	*onCurve;
int				ctr = glyph->contourCount++;

	
	
	
	
	glyph->sp[ctr] = glyph->pointCount;

	
	count = (path->leftCount + path->rightCount)/3;

	glyph_EnsureSpaceForNPoints( glyph, glyph->pointCount + count );
	oox = glyph->oox; ooy = glyph->ooy; onCurve = glyph->onCurve;

	limit = path->leftCount;
	point = glyph->sp[ctr];
	for ( i = 0; i < limit; ) {
		oox[point]		= path->xyLeft[i++];
		ooy[point]		= path->xyLeft[i++];
		onCurve[point]	= (uint8)path->xyLeft[i++];
		point++;
	}
	CLIENT_ASSERT( i == limit );
	if ( open ) {
		limit = path->rightCount;
#ifdef KLC_WRK
		for ( i = limit-1; i >= 2; )
#else
		for ( i = limit-1; i >= 0; )
#endif
		{
			onCurve[point]	= (uint8)path->xyRight[i--];
			ooy[point]		= path->xyRight[i--];
			oox[point]		= path->xyRight[i--];
			point++;
		}
		CLIENT_ASSERT( i == -1 );
		glyph->ep[ctr] = (int16)(point-1);
	} else {
		int isOverExtended = IsOverExtended( path );
		glyph->ep[ctr] = (int16)(point-1);
		ctr = glyph->contourCount++;
		glyph->pointCount  = (int16)point;
		glyph->sp[ctr] = glyph->pointCount;

		limit = path->rightCount;
		if ( isOverExtended ) {
			
			for ( i = 0; i < limit; ) {
				oox[point]		= path->xyRight[i++];
				ooy[point]		= path->xyRight[i++];
				onCurve[point]	= (uint8)path->xyRight[i++];
				point++;
			}
			CLIENT_ASSERT( i == limit );
		} else {
#ifdef KLC_WRK
			for ( i = limit-1; i >= 2; )
#else
			for ( i = limit-1; i >= 0; )
#endif
			{
				onCurve[point]	= (uint8)path->xyRight[i--];
				ooy[point]		= path->xyRight[i--];
				oox[point]		= path->xyRight[i--];
				point++;
			}
			CLIENT_ASSERT( i == -1 );
		}

		glyph->ep[ctr] = (int16)(point-1);
	}

	glyph->pointCount	= (int16)point;
	glyph->ep[ctr]		= (int16)(point-1);

	CLIENT_ASSERT( glyph->pointCount <= glyph->pointCountMax );
	CLIENT_ASSERT( glyph->contourCount <= glyph->contourCountMax );
}



static void glyph_StrokeCtr(GlyphClass *glyph, int ctr, GlyphClass *glyph2, int radius, int joinType,
							int capType, int open )
{
int			point, count;
int			x1,y1,x2,y2;
int			overlap = 0;

PathClass	*path  = New_PathClass( glyph->mem );

	point = glyph->sp[ctr];
	count = glyph->ep[ctr] - point + 1;

	if ( count > 1 ) {
		int pointNum2;
		x1 = glyph->oox[point];
		y1 = glyph->ooy[point];
		if ( open && x1 == glyph->oox[point + count -1] && y1 == glyph->ooy[point + count -1] ) {
			open = false;
			overlap = 1;
		}
		point++;
		x2 = glyph->oox[point];
		y2 = glyph->ooy[point];
		point++;

		if ( open ) {
			EndCap( path, capType, x1, y1, x1-x2, y1-y2, radius );
		} else {
			int point3 = glyph->ep[ctr]-overlap;
			int x0 = glyph->oox[point3];
			int y0 = glyph->ooy[point3];

			pointNum2 = glyph->sp[ctr];
			lineJoin( path, joinType, x0, y0, x1, y1, glyph->onCurve[pointNum2], pointNum2, x2,  y2, radius );
		}

		for ( ; point <= glyph->ep[ctr];  point++ ) {
			int x3,y3;
			x3 = glyph->oox[point];
			y3 = glyph->ooy[point];

			pointNum2 = point-1;
			lineJoin( path, joinType, x1, y1, x2, y2, glyph->onCurve[pointNum2], pointNum2, x3,  y3, radius );
			x1 = x2;
			y1 = y2;
			x2 = x3;
			y2 = y3;
		}

		if ( open ) {
			EndCap( path, capType, x2, y2, x2-x1, y2-y1, radius );
		} else {
			int point3 = glyph->sp[ctr]+overlap;
			int x3 = glyph->oox[point3];
			int y3 = glyph->ooy[point3];

			pointNum2 = glyph->ep[ctr];
			lineJoin( path, joinType, x1, y1, x2, y2, glyph->onCurve[pointNum2], pointNum2, x3,  y3, radius );
		}
		
		glyph_MergePathIntoGlyph( glyph2, path, open );
	}
	Delete_PathClass( path );
}

static void YShiftGlyph( GlyphClass *glyph, register int shift )
{
register int	i, y, endPoint;
register int16	*ooy = glyph->ooy;

	if ( glyph->contourCount > 0 ) {
		endPoint = glyph->ep[ glyph->contourCount-1 ];
		for ( i = 0; i <= endPoint; i++ ) {
			y = ooy[i];
			y += shift;
			ooy[i] = (int16)y;
		}
	}
}


static void ApplyHintsToStrokeGlyph( GlyphClass *glyph, F16Dot16 xScale, F16Dot16 yScale, int radius, int alwaysOn )
{
register int	ptA, ptB, endPoint, i1;
register int16	zA, zB, dz;
register int16	*ooz, pixSize;
register uint8	*usage;

int				pass, ctr;
F16Dot16		scale;
F26Dot6			strokeDiameter, alignment;

#define kUsageBufferSize 32
#define kUsageBufferMask 127

uint32 usageBuffer[kUsageBufferSize];

	CLIENT_ASSERT( sizeof( uint32) >= 4 * sizeof(uint8) ); 
	for ( pass = 0; pass < 2; pass++ ) {
		if ( pass == 0 ) {
			
			strokeDiameter = util_FixMul( radius+radius, scale = yScale );

#ifdef OLD
			if ( strokeDiameter >= 1*64+16 )
				continue; 
#endif

			pixSize = (int16)(util_FixDiv( 64, yScale ) );
			ooz = glyph->ooy;
		} else {
			
			strokeDiameter = util_FixMul( radius+radius, scale = xScale);

#ifdef OLD
			if ( strokeDiameter >= 1*64+16 )
				continue; 
#endif

			pixSize = (int16)(util_FixDiv( 64, xScale ) );
			ooz = glyph->oox;
		}
		alignment = strokeDiameter + 32;
		if ( alignment < 64 )
			alignment = 64;
		alignment = alignment & 64 ? 32 : 0;
		if ( !alwaysOn ) {
			register uint32 *usage32 = usageBuffer;
			for ( ptA = 0; ptA < kUsageBufferSize; ) {
				usage32[ptA++] = 0;
				usage32[ptA++] = 0;
				usage32[ptA++] = 0;
				usage32[ptA++] = 0;
			}
		}
		usage = (uint8 *)usageBuffer;
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			endPoint = glyph->ep[ ctr ];
			ptA = glyph->sp[ ctr ];
			zA = ooz[ptA];
			for ( ptB = ptA+1; ptB <= endPoint; ) {
				zB = ooz[ptB];
				dz = (int16)(zA - zB);
				if ( dz <= 1 && dz >= -1 ) {
					int32 z2, z1;

					z1 = util_FixMul( zA, scale );  

#ifdef OLD
					z2 = (z1 & ~63) + 32;           
#endif

					
					if ( alignment == 0 ) {
						z2 = ((z1+32) & ~63) ;
					} else {
						z2 = (z1 & ~63) + 32;
					}
					i1 = (int)(z2 >> 6);
					if ( !alwaysOn && (usage[i1 & kUsageBufferMask] || usage[(i1-1) & kUsageBufferMask] || usage[(i1+1) & kUsageBufferMask]) ) {
						;
					} else {
						register int16 delta = (int16)(z2-z1);
						
						if ( delta >= 0 ) {
							zA = (int16)(zA + ((( delta) * pixSize + 32) >> 6));
						} else {
							zA = (int16)(zA - (((-delta) * pixSize + 32) >> 6));
						}
						ooz[ptA] = zA;
						ooz[ptB] = zA;
					}
					usage[i1 & kUsageBufferMask] = 1;
				}
				ptA = ptB;
				zA  = zB;
				ptB++;
			}
		}
	}
}


GlyphClass *ff_glyph_StrokeGlyph( GlyphClass *glyph1, int radius, int joinType, int capType, int open )
{
int ctr, pointCount1, pointCount2;
GlyphClass *glyph2;

	glyph2 = New_EmptyGlyph( glyph1->mem, 0, 0, 0, 0 );

	glyph2->contourCountMax = glyph1->contourCount;
	
	glyph2->contourCountMax = (int16)(glyph2->contourCountMax + glyph2->contourCountMax);

	if ( glyph2->contourCountMax <= T2K_CTR_BUFFER_SIZE ) {
		glyph2->sp = glyph2->ctrBuffer;
		glyph2->ep = &glyph2->sp[T2K_CTR_BUFFER_SIZE];
	} else {
		glyph2->sp = (int16*) tsi_AllocMem( glyph2->mem, sizeof(int16) * 2 * glyph2->contourCountMax);
		glyph2->ep   = &glyph2->sp[glyph2->contourCountMax];
	}
	glyph2->sp[0] = glyph2->ep[0] = 0;
	glyph2->contourCount = 0;

	
	for ( ctr = 0; ctr < glyph1->contourCount; ctr++ ) {
		glyph_StrokeCtr( glyph1, ctr, glyph2, radius, joinType, capType, open );
	}
	pointCount1 =  glyph1->pointCount;
	pointCount2 =  glyph2->pointCount;

	glyph2->ooy[pointCount2 + 0] = glyph1->ooy[pointCount1 + 0];
	glyph2->oox[pointCount2 + 0] = glyph1->oox[pointCount1 + 0];

	glyph2->ooy[pointCount2 + 1] = glyph1->ooy[pointCount1 + 1];
	glyph2->oox[pointCount2 + 1] = glyph1->oox[pointCount1 + 1];

#if SbPtCount >= 4
	glyph2->ooy[pointCount2 + 2] = glyph1->ooy[pointCount1 + 2];
	glyph2->oox[pointCount2 + 2] = glyph1->oox[pointCount1 + 2];

	glyph2->ooy[pointCount2 + 3] = glyph1->ooy[pointCount1 + 3];
	glyph2->oox[pointCount2 + 3] = glyph1->oox[pointCount1 + 3];
#endif

	Delete_GlyphClass( glyph1 );

	return glyph2; 
}





#ifdef ENABLE_WRITE

int Write2Numbers( uint16 arrIn[], OutputStream *out )
{
int more = true, pass;
uint8 bitCount, mask, val = 0;
uint16 arr[2];

	arr[0] = arrIn[0];
	arr[1] = arrIn[1];

	for ( pass = 0; more; pass++ ) {
		more = false; val = 0;
		bitCount = 4; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[0] & mask; arr[0] >>= bitCount; more |= (arr[0] != 0);

		bitCount = 3; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[1] & mask; arr[1] >>= bitCount; more |= (arr[1] != 0);

		val <<= 1; val |= (more ? 1 : 0 );

		WriteUnsignedByte( out, val );

		if ( !more ) {
			break; 
		}
	}

	return pass + 1; 
}
#endif


void ff_Read2Numbers( InputStream *in, uint16 arr[] )
{
int i,N, more;
uint8 aData[8], aCode;
uint8 bitCount, mask;

	arr[0] = 0;
	arr[1] = 0;

	N = 0;
	for ( i = 0; i < 8; i++ ) {
		aCode = ReadUnsignedByteMacro( in );
		more = aCode & 1; aCode >>= 1;
		aData[i] = aCode;
		N++;
		if ( !more) break;
	}
	for ( i = N-1; i >= 0; i-- ) {
		bitCount = 3; mask = (uint8)((1 << bitCount) - 1);
		arr[1] <<= bitCount; arr[1] |= aData[i] & mask; aData[i] >>= bitCount;
		bitCount = 4; mask = (uint8)((1 << bitCount) - 1);
		arr[0] <<= bitCount; arr[0] |= aData[i] & mask; aData[i] >>= bitCount;
	}
}


#ifdef ENABLE_WRITE

int Write4Numbers( uint16 arrIn[], OutputStream *out )
{
int more = true, pass;
uint8 bitCount, mask, val = 0;
uint16 arr[4];

	arr[0] = arrIn[0];
	arr[1] = arrIn[1];
	arr[2] = arrIn[2];
	arr[3] = arrIn[3];

	for ( pass = 0; more; pass++ ) {
		more = false; val = 0;
		bitCount = 1; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[0] & mask; arr[0] >>= bitCount; more |= (arr[0] != 0);

		bitCount = 1; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[1] & mask; arr[1] >>= bitCount; more |= (arr[1] != 0);

		bitCount = 2; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[2] & mask; arr[2] >>= bitCount; more |= (arr[2] != 0);

		bitCount = 3; mask = (uint8)((1 << bitCount) - 1);
		val <<= bitCount; val |= arr[3] & mask; arr[3] >>= bitCount; more |= (arr[3] != 0);

		val <<= 1; val |= (more ? 1 : 0 );

		WriteUnsignedByte( out, val );

		if ( !more ) {
			break; 
		}
	}

	return pass + 1; 
}
#endif



void ff_Read4Numbers( InputStream *in, uint16 arr[] )
{
int i,N, more;
uint8 aData[8], aCode;
uint8 bitCount, mask;

	arr[0] = 0;
	arr[1] = 0;
	arr[2] = 0;
	arr[3] = 0;

	N = 0;
	for ( i = 0; i < 8; i++ ) {
		aCode = ReadUnsignedByteMacro( in );
		more = aCode & 1; aCode >>= 1;
		aData[i] = aCode;
		N++;
		if ( !more)
			break;
	}
	for ( i = N-1; i >= 0; i-- ) {
		bitCount = 3; mask = (uint8)((1 << bitCount) - 1);
		arr[3] <<= bitCount; arr[3] |= aData[i] & mask; aData[i] >>= bitCount;
		bitCount = 2; mask = (uint8)((1 << bitCount) - 1);
		arr[2] <<= bitCount; arr[2] |= aData[i] & mask; aData[i] >>= bitCount;
		bitCount = 1; mask = (uint8)((1 << bitCount) - 1);
		arr[1] <<= bitCount; arr[1] |= aData[i] & mask; aData[i] >>= bitCount;
		bitCount = 1; mask = (uint8)((1 << bitCount) - 1);
		arr[0] <<= bitCount; arr[0] |= aData[i] & mask; aData[i] >>= bitCount;
	}
}


#ifdef ENABLE_WRITE

void WriteLowUnsignedNumber( OutputStream *out, uint32 n )
{
uint8 value;

	for(;;) {
		if ( n >= 240 ) {
			value = (uint8)(240 + (n&0x0f));
			n >>= 4;
			WriteUnsignedByte( out, value );
		} else {
			value = (uint8)(n);
			WriteUnsignedByte( out, value );
			break; 
		}
	}
}
#endif


static uint32 ReadLowUnsignedNumber( InputStream *in, void *entropycoder )
{
uint8	value;
uint32	n = 0;
uint32	shift = 0;

#ifdef SOME_DAY_BITLEVEL
	SCODER *sc = (SCODER *)entropycoder;
#else
	UNUSED(entropycoder);
#endif

	for (;;) {

#ifdef SOME_DAY_BITLEVEL
		if ( sc != NULL ) {
			SCODER_ReadSymbol( sc, in );
		} else {
			value = ReadUnsignedByteMacro( in );
		}
#else
		value = ReadUnsignedByteMacro( in );
#endif

		if ( value >= 240 ) {
			n |= ((uint32)value-240) << shift;
			shift += 4;
		} else {
			n |= ((uint32)value) << shift;
			break; 
		}
	}

	return n; 
}


static void AllocatePointSpaceIfNeeded( GlyphClass *t, int32 N )
{
register int16 *oox, *ooy;
register int16 *ooxOld, *ooyOld;
register uint8 *onCurve;
register uint8 *onCurveOld;

F26Dot6 *memBase;
int i, limit;

	if ( N > t->pointCountMax ) {
		
		memBase = t->x; ooxOld = t->oox; ooyOld = t->ooy; onCurveOld = t->onCurve;
		AllocGlyphPointMemory( t, N + 32 );
		oox = t->oox; ooy = t->ooy; onCurve = t->onCurve;

		limit = t->pointCount + SbPtCount;
		for ( i = 0; i < limit; i++ ) {
			oox[i]		= ooxOld[i];
			ooy[i]		= ooyOld[i];
			onCurve[i]	= onCurveOld[i];
		}
		tsi_FastDeAllocN( t->mem, memBase, T2K_FB_POINTS); 
	}
}


static void AllocateContourSpaceIfNeeded( GlyphClass *t, int32 N )
{
	
	glyph_AllocContours( t, (int16)N );
}


static InputStream *GetGlyphStream( sfntClass *font, int32 index, uint32 *lengthPtr )
{
InputStream *stream = NULL;
slocClass *sloc;
sfnt_DirectoryEntry *dirEntry  = GetTableDirEntry_sfntClass( font, tag_GlyphData );
uint32 length = 0;

	sloc = font->sloc;

	if ( dirEntry != NULL && sloc != NULL && index >= 0 && index < font->numGlyphs ) {
		uint32 position = (uint32)Tell_InputStream( font->in );
		uint32 offset1 = FF_SLOC_MapIndexToOffset( sloc, font->in, index + 0);
		uint32 offset2 = FF_SLOC_MapIndexToOffset( sloc, font->in, index + 1);

		length = offset2 - offset1;

		CLIENT_ASSERT( offset2 >= offset1 );
		Seek_InputStream( font->in, position );
		stream = New_InputStream2( font->mem, font->in, dirEntry->offset + offset1, length, T2K_FB_IOSTREAM, NULL );
	}
	*lengthPtr = length;

	return stream; 
}


ffhmClass *FF_New_ffhmClass( tsiMemObject *mem, InputStream *in )
{
register int32 i, version, N = 0;
ffhmClass *t = NULL;

	version					= ReadInt32( in );
	if ( version >= 0x00010000 && version < 0x00020000 ) {
		t 					= (ffhmClass *) tsi_AllocMem( mem, sizeof( ffhmClass ) );
		t->mem				= mem;
		t->version			= version;

		t->N				= N = ReadInt32( in );
		t->gIndex			= (uint16 *)tsi_AllocMem( mem, sizeof( uint16 ) * (N+N) );
		t->aw				= &t->gIndex[ N ];

		t->defaultWidth 	= (uint16)ReadInt16( in );
		t->reserved 		= (uint16)ReadInt16( in );

		for ( i = 0; i < N; i++ ) {
			t->gIndex[i] = (uint16)ReadInt16( in );
		}
		for ( i = 0; i < N; i++ ) {
			t->aw[i] 	= (uint16)ReadInt16( in );
		}
	}

#define RESCALE_STROKE_TO_2048
#ifdef  RESCALE_STROKE_TO_2048
	t->defaultWidth <<= 3;
	for (i=0; i<N; i++) {
		t->aw[i] <<= 3;
	}
#endif

	return t; 
}


uint16 FF_GetAW_ffhmClass( void *param1, register uint16 index )
{
register ffhmClass	*t = (ffhmClass *)param1;
register int32		low, mid, high;
register uint16		midIndex, value, *gIndex = t->gIndex;

	value = t->defaultWidth;
	low = 0;
	high = t->N - 1;
	
	do {
		mid = (low + high) >> 1;
		midIndex = gIndex[mid];
		if ( index > midIndex ) {
			low = mid+1;
		} else if ( index < midIndex ) {
			high = mid-1;
		} else { 
			value = t->aw[mid];
			break; 
		}
	} while ( high >= low );

	return value; 
}



void FF_Delete_ffhmClass( ffhmClass *t )
{
	if ( t != NULL ) {
		CLIENT_ASSERT( t->gIndex != NULL );
		tsi_DeAllocMem( t->mem, (void*)t->gIndex );
		
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#ifdef ENABLE_WRITE

void FF_Write_ffhmClass( OutputStream *out, int32 numGlyphs, uint16 *aw, uint16 defaultWidth )
{
register int	i, N = 0;
uint32			pos0, pos1;

	pos0	= Tell_OutputStream( out );
	for ( i = 0; i < numGlyphs; i++ ) {
		if ( aw[i] != defaultWidth ) N++;
	}

	WriteInt32( out, 0x00010000 );
	WriteInt32( out, N );
	printf("ffhm: N = %d, defaultWidth = %d\n", N, defaultWidth );
	WriteInt16( out, (int16)defaultWidth );
	WriteInt16( out, 0 ); 

	for ( i = 0; i < numGlyphs; i++ ) {
		if ( aw[i] != defaultWidth ) {
			WriteInt16( out, (int16)i );
		}
	}
	for ( i = 0; i < numGlyphs; i++ ) {
		if ( aw[i] != defaultWidth ) {
			WriteInt16( out, (int16)aw[i] );
		}
	}
	pos1	= Tell_OutputStream( out );
	
	{
		int errCode;
		ffhmClass *ffhm;
		InputStream *in = New_InputStream3( out->mem,  GET_POINTER( out ) + pos0, pos1-pos0, &errCode );

		printf("Starting ffhm class unit test...\n");
		CLIENT_ASSERT( errCode == 0 );
		ffhm = FF_New_ffhmClass( out->mem, in );

		for ( i = 0; i < numGlyphs; i++ ) {
			uint16 result = FF_GetAW_ffhmClass( ffhm, (uint16)i );
			CLIENT_ASSERT( result == aw[i] );
			UNUSED( result );
		}

		FF_Delete_ffhmClass( ffhm );
		Delete_InputStream( in, &errCode);
		CLIENT_ASSERT( errCode == 0 );
		printf("ffhm class unit test OK!!!\n");
	}
}
#endif




GlyphClass *ff_New_GlyphClassT2KS( sfntClass *font, GlyphClass *glyph, int32 index, uint16 *aWidth, uint16 *aHeight, void *model, int depth )
{
tsiMemObject	*mem = font->mem;
register int	i, iOut, j;
register int16	*oox = NULL, *ooy = NULL;
register uint8	*onCurve;
register int	pointCount = 0;
register int16	xmin, ymax;

register InputStream *in;

uint32			glyphLength;
uint16			arr[4], num0011, numXX11, numXXXX, numCTRS;
int16			stmp;

#ifdef SOME_DAY_BITLEVEL
void			*entropycoder;
OrionModelClass	*orion = (OrionModelClass *)model;
int32			switchPos, numSwitches;
uint8			*switchData = NULL;
#endif

	UNUSED(model);

	in = GetGlyphStream( font, index, &glyphLength );
	if ( glyphLength == 0 ) {
		if ( glyph == NULL ) {
			glyph = New_EmptyGlyph( mem, 0, 0, 0, 0 );
			oox = glyph->oox; ooy = glyph->ooy;
			pointCount = 0;
		}
	} else {

#ifdef KLC_WRK
		if (in == NULL) {
			return NULL;
		}
#else
		CLIENT_ASSERT( in != NULL );
#endif

		ff_Read4Numbers( in, arr );

		num0011 = arr[0];
		numXX11 = arr[1];
		numXXXX = arr[2];
		numCTRS = arr[3];

		if ( depth > 0 && (num0011!=0 || numXX11 != 0 || numXXXX != 0 ) ) {
			
			CLIENT_ASSERT( false );
			num0011 = numXX11 = numXXXX = 0;
		}

		
		for ( i = 0; i < num0011; i++ ) {
			uint16 aWidth, aHeight;
			int32 radIndex;

			radIndex =  (int32)ReadLowUnsignedNumber( in, NULL );
			glyph = ff_New_GlyphClassT2KS( font, glyph, radIndex, &aWidth, &aHeight, model, depth+1 );
#ifdef KLC_WRK
			if (glyph == NULL)
				return NULL;
#endif
		}
		
		for ( i = 0; i < numXX11; i++ ) {
			uint16 aWidth, aHeight;
			int16 dx, dy;
			int onCurve, countA, countB;
			int32 radIndex;;

			onCurve = ReadDeltaXYValue( in, &dx, &dy );
			CLIENT_ASSERT( onCurve == 0  || onCurve == 1 );
			dx = (int16)((dx + dx) + onCurve);

			countA = glyph == NULL ? 0 : glyph->pointCount;
			radIndex =  (int32)ReadLowUnsignedNumber( in, NULL );
			glyph = ff_New_GlyphClassT2KS( font, glyph, radIndex, &aWidth, &aHeight, model, depth+1 );
#ifdef KLC_WRK
			if (glyph == NULL)
				return NULL;
#endif
			CLIENT_ASSERT( glyph != NULL );
			countB = glyph->pointCount;
			oox = glyph->oox; ooy = glyph->ooy;
			for ( j = countA; j < countB; j++ ) {
				oox[j] = (int16)(oox[j] + dx);
				ooy[j] = (int16)(ooy[j] + dy);
			}
		}
		
		for ( i = 0; i < numXXXX; i++ ) {
			uint16 aWidth, aHeight;
			int16 dxO, dyO, dxS, dyS, xScale4Dot12, yScale4Dot12;
			int onCurve, countA, countB;
			int32 radIndex;
			F16Dot16 xMul, yMul;

			onCurve = ReadDeltaXYValue( in, &dxO, &dyO );
			CLIENT_ASSERT( onCurve == 0  || onCurve == 1 );
			dxO = (int16)((dxO + dxO) + onCurve);

			onCurve = ReadDeltaXYValue( in, &dxS, &dyS );
			CLIENT_ASSERT( onCurve == 0  || onCurve == 1 );
			dxS = (int16)((dxS + dxS) + onCurve);
			xMul = util_FixDiv(256 + dxS, 256); xScale4Dot12 = (int16)((xMul + (1 << 3)) >> 4);
			yMul = util_FixDiv(256 + dyS, 256); yScale4Dot12 = (int16)((yMul + (1 << 3)) >> 4);

			countA = glyph == NULL ? 0 : glyph->pointCount;
			radIndex = (int32)ReadLowUnsignedNumber( in, NULL );
			glyph = ff_New_GlyphClassT2KS( font, glyph, radIndex, &aWidth, &aHeight, model, depth+1 );
#ifdef KLC_WRK
			if (glyph == NULL)
				return NULL;
#endif
			CLIENT_ASSERT( glyph != NULL );
			countB = glyph->pointCount;
			oox = glyph->oox; ooy = glyph->ooy;
			for ( j = countA; j < countB; j++ ) {
				oox[j] = (int16)((((int32)oox[j] * xScale4Dot12  + (1 << 11) ) >> 12) + dxO);
				ooy[j] = (int16)((((int32)ooy[j] * yScale4Dot12  + (1 << 11) ) >> 12) + dyO);
			}
		}

		if ( glyph == NULL ) {
			glyph = New_EmptyGlyph( mem, 0, 0, 0, 0 );
		}
		oox = glyph->oox; ooy = glyph->ooy;

		AllocateContourSpaceIfNeeded( glyph, glyph->contourCount + numCTRS );

#ifdef SOME_DAY_BITLEVEL
		entropycoder = NULL;
		if ( orion != NULL ) {
			entropycoder = orion->ep;
		}
#endif

		stmp = glyph->pointCount;
		for ( i = 0; i < numCTRS; ) {
			uint16 arr[2];
			ff_Read2Numbers( in, arr );

			glyph->sp[glyph->contourCount]	= stmp;
			glyph->ep[glyph->contourCount]	= (int16)(arr[0] + stmp);
			stmp = (int16)(glyph->ep[glyph->contourCount] + 1);
			glyph->contourCount++; i++;
			if ( i >= numCTRS )
				break; 
			glyph->sp[glyph->contourCount]	= stmp;
			glyph->ep[glyph->contourCount]	= (int16)(arr[1] + stmp);
			stmp = (int16)(glyph->ep[glyph->contourCount] + 1);
			glyph->contourCount++; i++;
		}
		CLIENT_ASSERT( glyph->contourCount <= glyph->contourCountMax );
		pointCount = stmp - glyph->pointCount;

		iOut = glyph->pointCount;
		if (pointCount > 0  ) {
			int16 x, y;

			AllocatePointSpaceIfNeeded( glyph, glyph->pointCount+pointCount );
			oox = glyph->oox; ooy = glyph->ooy; onCurve = glyph->onCurve;
			CLIENT_ASSERT( iOut+pointCount  <= glyph->pointCountMax );
			glyph->hintLength = 0;

#ifdef SOME_DAY_BITLEVEL
			if ( orion != NULL ) {
				numSwitches = (pointCount+7)/8;;
				switchData = (uint8*) tsi_AllocMem( mem, numSwitches * sizeof( uint8 ) );
				for ( switchPos = 0; switchPos < numSwitches; switchPos++ ) {
					switchData[ switchPos ] = SCODER_ReadSymbol( orion->control, in ); 
				}
				orion->OrionState = ORION_STATE_0 % orion->num_eb1; ;
			}
			switchPos = 0;

#endif

			x = y = 0;
			xmin = 0x7fff;
			ymax = -0x7fff;
			for ( i = 0; i < pointCount; i++ ) {
				int16 dx, dy;

#ifdef SOME_DAY_BITLEVEL
				if ( orion != NULL ) {
					if ( switchData[ switchPos>>3 ] & (1 << (switchPos&7)) ) {
						uint8 index;
						int i256 = orion->OrionState << 8;
						
						index = SCODER_ReadSymbol( orion->copy[ orion->OrionState ], in );
						
						i256 += index;
						dx = orion->dx[i256];
						dy = orion->dy[i256];
						onCurve[iOut] = (uint8)orion->onCurve[i256];
						
					} else {
						
						
						onCurve[iOut] = (uint8)ReadOrionDeltaXYValue( in, orion, &dy, &dx);
						
					}
					switchPos++;
					Set_OrionState( orion, dx, dy, (int8)onCurve[i] );
				} else {
					
					onCurve[iOut] = (uint8)ReadDeltaXYValue( in, &dy, &dx );
				}
#else
				
				onCurve[iOut] = (uint8)ReadDeltaXYValue( in, &dy, &dx );
#endif
				x = (int16)(x + dx);
				y = (int16)(y + dy);
				if ( x < xmin )
					xmin = x;
				if ( y > ymax )
					ymax = y;
				oox[iOut] = x;
				ooy[iOut] = y;
				iOut++;
			}
			glyph->xmin = xmin;
			glyph->ymax = ymax;

#ifdef SOME_DAY_BITLEVEL
			tsi_DeAllocMem( mem, (void*)switchData );
#endif

			CLIENT_ASSERT( xmin >= -200 );
			CLIENT_ASSERT( ymax <= 500);
		}
		pointCount = iOut;
	}

#ifdef RESCALE_STROKE_TO_2048
	if ( depth == 0 ) {
		glyph->xmin <<= 3;
		glyph->ymax <<= 3;
	}
#endif

	CLIENT_ASSERT( oox != NULL );
	CLIENT_ASSERT( pointCount <= glyph->pointCountMax );
	{
		uint16 aw, ah, upem = GetUPEM( font );
		int16 lsb, tsb;

		aw = ah = upem;

		CLIENT_ASSERT( font->GetAWFuncPtr1 != NULL );
		aw = font->GetAWFuncPtr1( font->GetAWParam1, (uint16)index );

#ifdef OLD
		if ( font->ffhm != NULL ) {
			aw = FF_GetAW_ffhmClass( font->ffhm, (uint16)index );
		}
#endif

		lsb = glyph->xmin;
		tsb = (int16)(upem - glyph->ymax);
		ooy[pointCount + 0] = 0;
		oox[pointCount + 0] = (int16)(glyph->xmin - lsb);

		ooy[pointCount + 1] = 0;
		oox[pointCount + 1] = (int16)(oox[pointCount + 0] + aw);

#if SbPtCount >= 4
		{
			int32 xMid = (oox[pointCount + 0] + oox[pointCount + 1]) >> 1;
			ooy[pointCount + 2] = (int16)(glyph->ymax + tsb);
			oox[pointCount + 2] = (int16)xMid;

			ooy[pointCount + 3] = (int16)(ooy[pointCount + 2] - ah);
			oox[pointCount + 3] = (int16)xMid;
		}
#else
	tsb;ah;
#endif

		*aWidth = aw;
		*aHeight = ah;
	}

#ifdef RESCALE_STROKE_TO_2048
	if ( depth == 0 ) {
		for ( i=0; i<=pointCount; i++) {
			oox[i] <<= 3;
			ooy[i] <<= 3;
		}
	}
#endif

	glyph->pointCount = (int16)pointCount;

	Delete_InputStream( in, NULL );

	if ( depth == 0 ) {
		int radius;
		int joinType = MITER_JOIN;  
		int capType  = SQUARE_CAP;	

		CLIENT_ASSERT( font->ffst != NULL );
		radius = font->ffst->minRadius + util_FixMul( font->currentCoordinate[0], font->ffst->maxRadius - font->ffst->minRadius );
		
		if ( font->greyScaleLevel == 0 && font->yScale > 0 ) {
			
			int32 diameter = util_FixMul( radius+radius, font->yScale );
			
			diameter += 32; diameter >>= 6; diameter <<= 6;
			
			if ( diameter < 64 ) diameter = 64;
			
			radius = util_FixDiv( diameter/2, font->yScale );
			
			while ( util_FixMul( radius+radius, font->yScale ) < diameter ) {
				radius++;
			}
		}
		YShiftGlyph( glyph, radius ); 
		if ( font->useNativeHints )
			ApplyHintsToStrokeGlyph( glyph, font->xScale, font->yScale, radius, font->greyScaleLevel == 0 );
		if ( font->strokeGlyph ) {
			glyph = ff_glyph_StrokeGlyph( glyph, radius, joinType, capType, true);
		}
		if ( font->maxp->maxPoints < glyph->pointCount ) {
			font->maxp->maxPoints = (uint16)glyph->pointCount;
		}
		if ( font->maxp->maxContours < glyph->contourCount ) {
			font->maxp->maxContours = (uint16)glyph->contourCount;
		}
	}

	return glyph; 
}







static void Set_ffstDefaults( ffstClass *t  )
{
	t->numAxes			= 1;
	t->minRadius		= 2;
	t->maxRadius		= 10;
	t->gIndexFirstRoman	= 0;
	t->gIndexLastRoman	= 0;
}

#ifdef ENABLE_WRITE

void FF_Write_ffstClass( OutputStream *out, int gIndexFirstRoman, int gIndexLastRoman )
{
	WriteInt16( out, 1); 
	WriteInt16( out, 0); 

	WriteInt16( out, 0); WriteInt16( out, 1);  
	WriteInt16( out, 1); WriteInt16( out, 2);  
	WriteInt16( out, 2); WriteInt16( out, 10); 
	WriteInt16( out, 3); WriteInt16( out, (int16)gIndexFirstRoman); 
	WriteInt16( out, 4); WriteInt16( out, (int16)gIndexLastRoman); 
}

#endif 


ffstClass *FF_New_ffstClass( tsiMemObject *mem, InputStream *in, uint32 length )
{
	ffstClass *t	= (ffstClass *) tsi_AllocMem( mem, sizeof( ffstClass ) );
	t->mem			= mem;

	t->majorVersion	= 0;
	t->minorVersion	= 0;

	Set_ffstDefaults( t );

	if ( in != NULL ) {
		t->majorVersion		= ReadInt16( in );
		t->minorVersion		= ReadInt16( in );

		if ( t->majorVersion == 1 ) {
			int i;
			for ( i = 4; i < (int)length; i += 4) {
				int16 selector	= ReadInt16( in );
				int16 value		= ReadInt16( in );

				switch( selector ) {
				case 0:
					t->numAxes		= value;
					break;
				case 1:
					t->minRadius	= value;
					break;
				case 2:
					t->maxRadius	= value;
					break;
				case 3:
					t->gIndexFirstRoman	= value;
					break;
				case 4:
					t->gIndexLastRoman	= value;
					break;
				default:
					break;
				}
			}
		}
	}

#ifdef RESCALE_STROKE_TO_2048
	t->minRadius *= 8;
	t->maxRadius *= 8;
#endif

	return t; 
}


void FF_Delete_ffstClass( ffstClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}


#endif 
#endif 




