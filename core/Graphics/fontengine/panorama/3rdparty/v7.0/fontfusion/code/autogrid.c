/*
	$Header: /home/archive/FontFusion/FontFusion/core/autogrid.c,v 1.11 2012/01/19 21:11:59 sflynn Exp $

 * autogrid.c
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
#include FF_AUTOGRID_HEADER
#include FF_AGRIDINT_HEADER
#include FF_UTIL_HEADER

#ifndef numSBPoints
#define numSBPoints 4
#endif





#ifdef ENABLE_AUTO_GRIDDING
static F26Dot6 ag_ModifyCvtGoal( F26Dot6 goal, F26Dot6 currentValue );
#endif
#ifdef ENABLE_AUTO_GRIDDING_CORE

static int ag_ProcessOutline(ag_DataType *hData, ag_ElementType* elem, int16 isFigure, int16 curveType, int16 cmd, OUT int16 *xDist[], OUT int32 *xDistCount, OUT int16 *yDist[], OUT int32 *yDistCount );

static int CheckMaxPoints(IN ag_HintHandleType hintHandle, IN ag_ElementType *elem);



static int ag_IsHinthandle( IN ag_HintHandleType hintHandle )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;

	return hData != NULL && hData->magic0xA5A0F5A5 == 0xA5A0F5A5 && hData->magic0x0FA55AF0 == 0x0FA55AF0; 
}


static F26Dot6 ag_T2K_Height_Shift( ag_DataType *hData, int32 yMultiplier, int16 UPEM, int index, int16 *ooy, F26Dot6 *oy, F26Dot6 *y )
{
	register F26Dot6 tmpY, shift;

	tmpY = *ooy = hData->ocvt[ index ];
	tmpY *= yMultiplier;
	
	tmpY /= UPEM;

	*oy = tmpY;
	shift = (*y = hData->cvt[index]) - tmpY;
	CLIENT_ASSERT( shift < 96 );
	CLIENT_ASSERT( shift > -96 );

	return shift; 
}



static int ag_SetUpCvt( ag_DataType *hData, int scale, int8 *xWeightIsOne )
{
	register int i, j, sign;
	register F26Dot6 tmp, xDelta;
	register int32 xMultiplier = hData->xPixelsPerEm*ag_pixelSize;
	register int32 yMultiplier = hData->yPixelsPerEm*ag_pixelSize;
	int16 UPEM 				  = hData->unitsPerEm;
	int errorCode 			  = 0;
	register F26Dot6 *cvt	  = hData->cvt;

	hData->cvtHasBeenSetUp	  = true;

	CLIENT_ASSERT( ag_ASCENDER_HEIGHT < ag_X_HEIGHT );
	CLIENT_ASSERT( ag_CAP_HEIGHT < ag_X_HEIGHT );
	CLIENT_ASSERT( ag_FIGURE_HEIGHT < ag_X_HEIGHT );

	
	for ( i = 0; i < MAX_CVT_ENTRIES; i++) {
		cvt[i] = 0;
		hData->ocvt[i] = 0;
	}


	
	tmp = hData->gData.heights[ag_X_HEIGHT].flat;
	hData->ocvt[ag_X_HEIGHT*2] = (int16)tmp;
	tmp *= yMultiplier;
	tmp += UPEM >>1;
	tmp /= UPEM;
	xDelta = tmp;
	if ( hData->fontType == ag_ROMAN ) {
		
		tmp += ag_pixelSize/8+1;
	}
	tmp += ag_pixelSize/2; 
	tmp &= ~(ag_pixelSize-1);
	cvt[ag_X_HEIGHT*2] = tmp;
	xDelta = tmp - xDelta; 

	
	
	for ( i = ag_MAX_HEIGHTS_IN-1; i >= 0; i--) {
		
		tmp = hData->gData.heights[i].flat;
#ifndef ENABLE_AUTO_HINTING
		
		if ( i == ag_FIGURE_HEIGHT && hData->fontType == ag_ROMAN ) {
			register F26Dot6 tmp2;
			tmp2 = hData->gData.heights[ag_CAP_HEIGHT].flat - hData->gData.heights[ag_FIGURE_HEIGHT].flat;
			if ( tmp2 < 0 )
				tmp2 = -tmp2;
			tmp2 *= yMultiplier;
			tmp2 += UPEM >> 1;
			tmp2 /= UPEM;

			if ( tmp2 <= ag_pixelSize/2 ) {
				tmp = hData->gData.heights[ag_CAP_HEIGHT].flat;
				
			}
		}
#endif
		hData->ocvt[i*2] = (int16)tmp;
		if ( scale ) {
			tmp *= yMultiplier;
			tmp += UPEM >> 1;
			tmp /= UPEM;
			if ( i == ag_X_HEIGHT && hData->fontType == ag_ROMAN ) {
				
				tmp += ag_pixelSize/8+1;
			} else if ( i < ag_X_HEIGHT || i == ag_PARENTHESES_TOP ) {
				tmp += xDelta;
			}
			tmp += ag_pixelSize/2; 
			tmp &= ~(ag_pixelSize-1);
			cvt[i*2] = tmp;
		}
		
		tmp = hData->gData.heights[i].overLap;
		hData->ocvt[i*2+1] = (int16)tmp; 
		if ( scale ) {
			sign = 1;
			if ( tmp < 0 ) {
				tmp = -tmp;
				sign = -1;
			}
			tmp *= yMultiplier;
			tmp += UPEM >> 1;
			tmp /= UPEM;
			tmp += ag_pixelSize/4; 
			tmp &= ~(ag_pixelSize-1);
			tmp = tmp * sign;
			cvt[i*2+1] = tmp + cvt[i*2];
		}
	}

	i = ag_CAP_HEIGHT; i = i + i;
	hData->y1Shift = ag_T2K_Height_Shift( hData, yMultiplier, UPEM, i, &hData->ooy1, &hData->oy1, &hData->y1 );

	i = ag_X_HEIGHT; i = i + i;
	hData->y2Shift = ag_T2K_Height_Shift( hData, yMultiplier, UPEM, i, &hData->ooy2, &hData->oy2, &hData->y2 );

	i = ag_LC_BASE_HEIGHT; i = i + i;
	hData->y3Shift = ag_T2K_Height_Shift( hData, yMultiplier, UPEM, i, &hData->ooy3, &hData->oy3, &hData->y3 );

	i = ag_DESCENDER_HEIGHT; i = i + i;
	hData->y4Shift = ag_T2K_Height_Shift( hData, yMultiplier, UPEM, i, &hData->ooy4, &hData->oy4, &hData->y4 );

	hData->mul[0] = yMultiplier; hData->div[0] = UPEM; hData->add[0] = hData->y1Shift;
	hData->mul[4] = yMultiplier; hData->div[4] = UPEM; hData->add[4] = hData->y4Shift;

	hData->mul[1] = hData->y1 - hData->y2; hData->div[1] = hData->ooy1 - hData->ooy2;
	hData->mul[2] = hData->y2 - hData->y3; hData->div[2] = hData->ooy2 - hData->ooy3;
	hData->mul[3] = hData->y3 - hData->y4; hData->div[3] = hData->ooy3 - hData->ooy4;
	CLIENT_ASSERT( T2K_H_ZONES == 5 );
	for ( i = 0; i < T2K_H_ZONES; i++ ) {
		hData->fmul[i] = hData->div[i] == 0 ? ONE16Dot16 : (int32)util_FixDiv(hData->mul[i] , hData->div[i] );
	}
	hData->add[1] = ((hData->y1 + hData->y2 - util_FixMul( hData->fmul[1], hData->ooy1 + hData->ooy2 )) + 1) >> 1;
	hData->add[2] = ((hData->y2 + hData->y3 - util_FixMul( hData->fmul[2], hData->ooy2 + hData->ooy3 )) + 1) >> 1;
	hData->add[3] = ((hData->y3 + hData->y4 - util_FixMul( hData->fmul[3], hData->ooy3 + hData->ooy4 )) + 1) >> 1;

	hData->yBounds[1] = hData->ooy1;
	hData->yBounds[2] = hData->ooy2;
	hData->yBounds[3] = hData->ooy3;
	hData->yBounds[4] = hData->ooy4;

	hData->fFastYAGDisabled = ( hData->ooy4 > hData->ooy3 || hData->ooy3 > hData->ooy2 || hData->ooy2 > hData->ooy1 );

	CLIENT_ASSERT( GLOBALNORMSTROKEINDEX == 72 );
	CLIENT_ASSERT( ag_MAXWEIGHTS == 12 );
	for ( j = 0; j < ag_MAXWEIGHTS; j++ ) {
		i = (int16)(j + GLOBALNORMSTROKEINDEX);
		tmp = hData->ocvt[i] = hData->gData.xWeight[j];
		if ( scale && tmp != 0 ) {
			tmp *= xMultiplier;
			tmp += UPEM>>1;
			tmp /= UPEM;
			if ( tmp < 33 ) tmp = 33; 
			cvt[i] = tmp;
		}
	}

#ifdef ENABLE_AUTO_GRIDDING
	
	tmp = cvt[GLOBALNORMSTROKEINDEX];
	for ( j = 1; j < ag_MAXWEIGHTS; j++ ) {
		i = (int16)(j + GLOBALNORMSTROKEINDEX);
		if ( cvt[i] != 0 ) {
			cvt[i] = ag_ModifyCvtGoal( tmp, cvt[i] );
		}
	}
#endif

	for ( j = 0; j < ag_MAXWEIGHTS; j++ ) {
		i = (int16)(j + GLOBALNORMSTROKEINDEX + ag_MAXWEIGHTS);
		tmp = hData->ocvt[i] = hData->gData.yWeight[j];
		if ( scale && tmp != 0 ) {
			tmp *= yMultiplier;
			tmp += UPEM>>1;
			tmp /= UPEM;
			if ( tmp < 33 )
				tmp = 33; 
			cvt[i] = tmp;
		}
	}

#ifdef ENABLE_AUTO_GRIDDING
	
	tmp = cvt[GLOBALNORMSTROKEINDEX + ag_MAXWEIGHTS];
	for ( j = 1; j < ag_MAXWEIGHTS; j++ ) {
		i = (int16)(j + GLOBALNORMSTROKEINDEX + ag_MAXWEIGHTS);
		if ( cvt[i] != 0 ) {
			cvt[i] = ag_ModifyCvtGoal( tmp, cvt[i] );
		}
	}
#endif

#ifdef ENABLE_AUTO_HINTING
	*xWeightIsOne = false;
#else
	*xWeightIsOne = (int8)(cvt[GLOBALNORMSTROKEINDEX] < 64+32);
#endif

	if ( hData->strat98 ) {
		*xWeightIsOne = false;
	}
	CLIENT_ASSERT( i <= MAX_CVT_ENTRIES );
	return errorCode; 
}




static void ag_T2KFastYAGScale( ag_DataType *hData, ag_ElementType* elem )
{
	register int16 *ooy = hData->ooy;
	register F26Dot6 *y = elem->y;
	register int i, zone, limit = elem->pointCount + numSBPoints;
	register int yin, y1, y2, y3, y4;
	
	register int32 *add = hData->add;
	register F16Dot16 *fmul = hData->fmul;

	y1 = hData->ooy1;
	y2 = hData->ooy2;
	y3 = hData->ooy3;
	y4 = hData->ooy4;

	for ( i = 0; i < limit; i++ ) {
		yin = ooy[i];
		if ( yin >= y2 ) {
			zone = 1; 
			if ( yin >= y1 ) {
				
				zone = 0;
			}
		} else {
			zone = 4; 
			if ( yin >= y3 ) {
				
				zone = 2;
			} else if ( yin > y4 ) {
				
				zone = 3;
			}
		}
		
		y[i] = util_FixMul( fmul[zone], yin) + add[zone];
	}
}




#endif 




#ifdef ENABLE_ALL_AUTO_HANDG_CODE


#ifdef ENABLE_AUTO_HINTING


#define tt_SVTCA_Y		0x00
#define tt_SVTCA_X		0x01

#define tt_CALL			0x2B

#define tt_SRP0_BASE	0x10
#define tt_SRP1_BASE	0x11
#define tt_SRP2_BASE	0x12

#define tt_PUSHB_BASE	0xB0
#define tt_PUSHW_BASE	0xB8
#define tt_NPUSHB		0x40
#define tt_NPUSHW		0x41

#define tt_MIAP_BASE	0x3E
#define tt_MDAP_BASE	0x2E

#define tt_ALIGNRP		0x3C
#define tt_MDRP_BASE	0xC0
#define tt_MIRP_BASE	0xE0

#define tt_IP_BASE		0x39

#define tt_IUPY			0x30
#define tt_IUPX			0x31

#define tt_IF			0x58
#define tt_ELSE			0x1B
#define tt_EIF			0x59
#define tt_JMPR			0x1C

#define tt_RS			0x43
#define tt_WS			0x42


#endif 


#define A_LOT_OF_POINTS_FOR_THE_SAME_COORDINATE 128







int16 ag_Abs16( register int16 z )
{
	if ( z < 0 )
		z = (int16)-z;
	return z; 
}


static int16 ag_FDist( register int16 dx, register int16 dy )
{
	if ( dx < 0 )
		dx = (int16)-dx;
	if ( dy < 0 )
		dy = (int16)-dy;
	
	return (int16)(dx > dy ? (dx + (dy>>1)) : (dy + (dx>>1))); 
}


static int ag_XDist( register ag_DataType *hData, register int pt1, register int pt2 )
{
	register int dx = hData->oox[pt2] - hData->oox[pt1];
	
	if ( dx < 0 )
		dx = -dx;
	return dx; 
}


static int ag_YDist( register ag_DataType *hData, register int pt1, register int pt2 )
{
	register int dy = hData->ooy[pt2] - hData->ooy[pt1];
	
	if ( dy < 0 )
		dy = -dy;
	return dy; 
}


int16 ag_Height( register ag_DataType *hData, int pt )
{
	register int	i, y, tmp, min, isFigure;
	int16 			cvtEntry, lowY;
	ag_HeightType	*heights;
	int 			doesNotPointRight, doesNotPointtLeft, doBothHeights;
	int16 prev, next, thresHold;

	doesNotPointRight	= hData->cos_f[pt] <= ag_COS_10_DEG && hData->cos_b[pt]  <= ag_COS_10_DEG;
	doesNotPointtLeft	= hData->cos_f[pt] >= -ag_COS_10_DEG && hData->cos_b[pt] >= -ag_COS_10_DEG;

	prev		= hData->prevPt[pt];
	next		= hData->nextPt[pt];
	y			= hData->ooy[pt];
	
	if ( doesNotPointRight && (hData->flags[pt] & YEX) && y > hData->ooy[prev] && y > hData->ooy[next]  ) {
		doesNotPointRight = false; 
	}
	if ( doesNotPointtLeft && (hData->flags[pt] & YEX) && y < hData->ooy[prev] && y < hData->ooy[next]  ) {
		doesNotPointtLeft = false; 
	}
	
	if ( doesNotPointRight && doesNotPointtLeft )
		return -1; 

	heights		= hData->gData.heights;
	lowY		= (int16)(hData->unitsPerEm/4);
	min			= hData->unitsPerEm / 66; 
	cvtEntry 	= -1;
	isFigure	= hData->isFigure;

	doBothHeights = true;
	
	if ( hData->onCurve[ pt ] ) {

		thresHold	= (int16)(hData->unitsPerEm/16);
		
		if ( (hData->onCurve[ next ] ) &&
			 ag_Abs16( (int16)(hData->oox[pt] - hData->oox[next]) ) > thresHold &&
			 (hData->cos_f[pt] > ag_COS_5_DEG || hData->cos_f[pt] < -ag_COS_5_DEG) ) {
			doBothHeights = false; 
		} else if ( (hData->onCurve[ prev ] ) &&
			 ag_Abs16( (int16)(hData->oox[pt] - hData->oox[prev]) ) > thresHold &&
			 (hData->cos_b[pt] > ag_COS_5_DEG || hData->cos_b[pt] < -ag_COS_5_DEG) ) {
			doBothHeights = false; 
		}
	}

	for ( i = 0; i <= ag_PARENTHESES_BOTTOM; i++ ) {
		tmp = heights[i].flat;
		if ( tmp > lowY ) {
			
			if ( doesNotPointRight )
				continue; 
		} else {
			
			if ( doesNotPointtLeft )
				continue; 
		}

		
		if ( i == ag_FIGURE_HEIGHT || i == ag_FIGURE_BASE_HEIGHT ) {
			if ( !isFigure )
				continue;
		} else {
			if ( isFigure )
				continue; 
		}

		
		
		tmp = tmp - y;
		if ( tmp < 0 )
			tmp = -tmp;
		if ( tmp < min ) {
			min = tmp;
			
			cvtEntry = (int16)(i+i);
			if ( min == 0 )
				break; 
		}

		if ( doBothHeights ) {
			
			tmp = y - heights[i].round;
			if ( tmp < 0 ) tmp = -tmp;
			if ( tmp < min ) {
				min = tmp;
				
				cvtEntry = (int16)(i+i+1);
				if ( min == 0 )
					break; 
			}
		}
	}
	return cvtEntry; 
}


static void ag_DoubleNorm( register int32 *A, register int32 *B )
{
	register int32 tmpA, tmpB;

	if ( (tmpA = *A) == 0 ) {
		*B = *B >= 0 ? SMALLFRAC_ONE : -SMALLFRAC_ONE;
	} else if ( (tmpB = *B) == 0 ) {
		*A = tmpA >= 0 ? SMALLFRAC_ONE : -SMALLFRAC_ONE;
	} else {
		register int32 root, old_root;
		register int32 square;

		root	 = tmpA >= 0 ? tmpA : -tmpA; 
		old_root = tmpB >= 0 ? tmpB : -tmpB;
		
		root	= root > old_root ? root + (old_root>>1) : old_root + (root>>1);

		
		tmpA	= tmpA * SMALLFRAC_ONE / root;
		tmpB	= tmpB * SMALLFRAC_ONE / root;
		root	= SMALLFRAC_ONE;

		square	= tmpA*tmpA + tmpB*tmpB;

		
		do {
			root = ((old_root = root) + square/root + 1 ) >> 1;
		} while (old_root != root );
		
		CLIENT_ASSERT( root != 0 );
		*A = (tmpA * SMALLFRAC_ONE) / root;
		*B = (tmpB * SMALLFRAC_ONE) / root;
	}
}



static void ag_ComputeTangents( register ag_DataType *hData )
{
	register int A, B, C, lastPoint, ctr;
	int16 xC, yC, xB, yB, xA, yA;
	int32 dxF, dyF;
	int32 dxB, dyB;
	register uint8 *onCurve = hData->onCurve;
	register int16 *oox = hData->oox;
	register int16 *ooy = hData->ooy;

	CLIENT_ASSERT( hData != NULL );
	
	for ( ctr = 0; ctr < hData->numberOfContours; ctr++ ) {
		lastPoint = hData->endPoint[ ctr ];
		if ( lastPoint <= hData->startPoint[ ctr ] )
			continue; 

		B  = hData->startPoint[ ctr ];
		A  = lastPoint;
		xA = oox[A];
		yA = ooy[A];
		while ( B <= lastPoint ) {
			int16 realX, realY;

			C  = hData->nextPt[B];
			xB = oox[B];
			yB = ooy[B];
			xC = oox[C];
			yC = ooy[C];
			if ( onCurve[ B ] ) {
				dxF = xC - xB;
				dyF = yC - yB;
				dxB = xB - xA;
				dyB = yB - yA;
				realX = xB;
				realY = yB;
			} else {
				int16 xAB, yAB, xBC, yBC;

				if ( !onCurve[ C ] ) {
					xC = (int16)(xC + xB + 1); xC >>= 1;
					yC = (int16)(yC + yB + 1); yC >>= 1;
				}
				if ( !onCurve[ A ] ) {
					xA = (int16)(xA + xB + 1); xA >>= 1;
					yA = (int16)(yA + yB + 1); yA >>= 1;
				}
				xAB = (int16)((xA + xB + 1) >> 1);
				yAB = (int16)((yA + yB + 1) >> 1);
				xBC = (int16)((xB + xC + 1) >> 1);
				yBC = (int16)((yB + yC + 1) >> 1);
				dxB = dxF = xBC - xAB;
				dyB = dyF = yBC - yAB;
				realX = (int16)((xBC + xAB + 1) >> 1);
				realY = (int16)((yBC + yAB + 1) >> 1);
			}

			ag_DoubleNorm( &dxF, &dyF );
			hData->cos_f[B] = dxF;
			hData->sin_f[B] = dyF;
			if ( !(onCurve[ B ] ) || (dxB == 0 && dxF == 0) || (dyB == 0 && dyF == 0) ) {
				hData->cos_b[B] = hData->cos_f[B];
				hData->sin_b[B] = hData->sin_f[B];
			} else {
				ag_DoubleNorm( &dxB, &dyB );
				hData->cos_b[B] = dxB;
				hData->sin_b[B] = dyB;
			}
			hData->realX[B] = realX;
			hData->realY[B] = realY;
			A	= B++;
			xA	= xB;
			yA	= yB;
		}
	}
}



static int16 ag_PrevDifferentYValue( register ag_DataType *hData, register int pt )
{
	register int16	thisY, *coord = hData->ooy;
	register int	prevPoint, i = A_LOT_OF_POINTS_FOR_THE_SAME_COORDINATE;

	thisY 		= coord[pt];
	prevPoint	= pt;
	do {
		prevPoint = hData->prevPt[prevPoint];
	} while ( coord[prevPoint] == thisY && prevPoint != pt && i-- > 0 );
	return coord[prevPoint]; 
}


static int16 ag_PrevDifferentXValue( register ag_DataType *hData, register int pt )
{
	register int16	thisX, *coord = hData->oox;
	register int	prevPoint, i = A_LOT_OF_POINTS_FOR_THE_SAME_COORDINATE;

	thisX		= coord[pt];
	prevPoint	= pt;
	do {
		prevPoint = hData->prevPt[prevPoint];
	} while ( coord[prevPoint] == thisX && prevPoint != pt && i-- > 0);
	return coord[prevPoint]; 
}



static void ag_FindXandYExtrema( register ag_DataType *hData )
{
	register int16	*coord;
	register uint16	*flags = hData->flags;
	register int16	*nextPt = hData->nextPt;
	register int	B, C, ctr;
	int16 			Az, Bz, Cz;

	for ( ctr = 0; ctr < hData->numberOfContours; ctr++ ) {
		
		C		= hData->startPoint[ ctr ];
		if ( hData->endPoint[ ctr ] <= C )
			continue; 
		coord	= hData->oox;
		Bz		= ag_PrevDifferentXValue( hData, C );
		Cz		= coord[C];
		do {
			Az	= Bz;
			Bz	= Cz;
			B	= C;
			do {
				C  = nextPt[C];
				Cz = coord[C];
			} while ( Cz == Bz && C != B );
			if ( (Bz > Cz && Bz > Az) || (Bz < Cz && Bz < Az) ) {
				flags[B] |= XEX;
			}
		} while ( C > B );

		
		C		= hData->startPoint[ ctr ];;
		coord	= hData->ooy;
		Bz		= ag_PrevDifferentYValue( hData, C );
		Cz		= coord[C];
		do {
			Az	= Bz;
			Bz	= Cz;
			B	= C;
			do {
				C  = nextPt[C];
				Cz = coord[C];
			} while ( Cz == Bz && C != B );
			if ( (Bz > Cz && Bz > Az) || (Bz < Cz && Bz < Az) ) {
				flags[B] |= YEX;
			}
		} while ( C > B );
	}
}


static void ag_FindInflections( register ag_DataType *hData )
{
	register int A, B, C;
	int ctr, lastPoint, beginPt, oldA, oldB, oldC, point;
	int32 crossProduct, oldCrossProduct;
	int32 dx1,dy1,dx2,dy2;
	int sign1, sign2;
	int32 limit;
	register uint16 *flags = hData->flags;
	register int16 *nextPt = hData->nextPt;
int myTEST = 0;
	limit = hData->unitsPerEm / 256;
	if ( limit == 0 ) limit = 1;

	C = 0;
	for ( ctr = 0; ctr < hData->numberOfContours; ctr++ ) {
		lastPoint = hData->endPoint[ ctr ];
		if ( lastPoint <= hData->startPoint[ ctr ]+1 )
			continue; 

		crossProduct = 0;
		B = hData->startPoint[ ctr ];
		A = hData->prevPt[B];
		while ( B <= lastPoint) {
			C = nextPt[B];
			dx1 = hData->oox[B] - hData->oox[A];
			dy1 = hData->ooy[B] - hData->ooy[A];
			dx2 = hData->oox[C] - hData->oox[B];
			dy2 = hData->ooy[C] - hData->ooy[B];

			if ( !( flags[B] & CORNER ) ) {
				crossProduct = dx1 * dy2 - dx2 * dy1;
				crossProduct /= (ag_FDist( (int16)(dx1+dx2), (int16)(dy1+dy2) ) +1);
				if (crossProduct<-limit || crossProduct>limit)
					break; 
			}
			A = B++;
		}

		if ( crossProduct == 0 ) {
			B = hData->startPoint[ ctr ];
			A = hData->prevPt[B];
			while ( B <= lastPoint) {
				C = nextPt[B];
				dx1 = hData->oox[B] - hData->oox[A];
				dy1 = hData->ooy[B] - hData->ooy[A];
				dx2 = hData->oox[C] - hData->oox[B];
				dy2 = hData->ooy[C] - hData->ooy[B];

				crossProduct = dx1 * dy2 - dx2 * dy1;
				crossProduct /= (ag_FDist( (int16)(dx1+dx2), (int16)(dy1+dy2) ) +1);

				if ( crossProduct != 0 )
					break; 
				A = B++;
			}
		}
		if ( B > lastPoint )
			continue; 

		oldA = A;
		oldB = B;
		oldC = C;
		oldCrossProduct = crossProduct;
		sign2 = (oldCrossProduct >= 0 ? 1 : -1);
		beginPt = B;
		do {
			A = hData->prevPt[B];
			C = nextPt[B];
			dx1 = hData->oox[B] - hData->oox[A];
			dy1 = hData->ooy[B] - hData->ooy[A];
			dx2 = hData->oox[C] - hData->oox[B];
			dy2 = hData->ooy[C] - hData->ooy[B];

			crossProduct = dx1 * dy2 - dx2 * dy1;
			crossProduct /= (ag_FDist( (int16)(dx1+dx2), (int16)(dy1+dy2) ) +1);
			sign1 = (crossProduct >= 0 ? 1 : -1);

			if ( crossProduct != 0 && (crossProduct<-limit || crossProduct>limit) ) {
				if ( sign1 != sign2 && (oldCrossProduct<-limit || oldCrossProduct>limit) ) {
					if ( !((flags[oldA] | flags[oldB] | flags[oldC]) & CORNER) ) {
						if ( !((flags[A] | flags[B] | flags[C]) & CORNER) ) {
							int pointCount, limitCount;

							point = oldA;
							for ( pointCount = 0; point != C; pointCount++ ) {
								point = nextPt[point];
							}
							limitCount = (pointCount+1)/2;
							point = oldA;
							for ( pointCount = 0; pointCount < limitCount; pointCount++ ) {
								point = nextPt[point];
							}
							if ( !(flags[point] & CORNER) ) {
								flags[point] |= INFLECTION;
							}
						}
					}
				}
				oldA = A;
				oldB = B;
				oldC = C;
				oldCrossProduct = crossProduct;
				sign2 = sign1;
			}
			if ( flags[B] & CORNER ) {
				oldCrossProduct = crossProduct = 0;
			}
myTEST++;
if ( myTEST > 1000 ) {
	myTEST++;
}
			B = nextPt[B];
		} while ( B != beginPt);
	}
}



static void ag_MarkPoints( register ag_DataType *hData )
{
	register int point, nextPt, prevPt;
	int lastPoint, limit, bigDistance;
	register uint16 *flags = hData->flags;
	register uint8 *onCurve = hData->onCurve;
	int limit1000 = ONE_PERCENT_OF_THE_EM/10+1; 
	int32 dist;

	lastPoint = hData->endPoint[ hData->numberOfContours-1 ];

	
	for ( point = lastPoint+numSBPoints; point >= 0; point-- ) {
		flags[point] = 0;
	}

	
	ag_FindXandYExtrema( hData );

	
	for ( point = lastPoint; point >= 0; point-- ) {
		if ( !(onCurve[point] ) ) {
			nextPt = hData->nextPt[point];
			prevPt = hData->prevPt[point];
			if ( flags[point] & XEX ) {
				dist = hData->oox[point] - hData->oox[nextPt];
				if ( dist < 0 )
					dist = -dist;
				if ( (onCurve[nextPt] ) && dist <= limit1000 ) {
					flags[point]  &= ~XEX;
					flags[nextPt] |=  XEX;
				}
				dist = hData->oox[point] - hData->oox[prevPt];
				if ( dist < 0 )
					dist = -dist;
				if ( (onCurve[prevPt] ) && dist <= limit1000 ) {
					flags[point]  &= ~XEX;
					flags[prevPt] |=  XEX;
				}
			}
			if ( flags[point] & YEX ) {
				dist = hData->ooy[point] - hData->ooy[nextPt];
				if ( dist < 0 )
					dist = -dist;
				if ( (onCurve[nextPt] ) && dist <= limit1000 ) {
					flags[point]  &= ~YEX;
					flags[nextPt] |=  YEX;
				}
				dist = hData->ooy[point] - hData->ooy[prevPt];
				if ( dist < 0 )
					dist = -dist;
				if ( (onCurve[prevPt] ) && dist <= limit1000 ) {
					flags[point]  &= ~YEX;
					flags[prevPt] |=  YEX;
				}
			}
		}
	}

	
	for ( point = lastPoint; point >= 0; point-- ) {
		
		if ( SMALLFRACVECMUL(hData->cos_f[point], hData->cos_b[point], hData->sin_f[point], hData->sin_b[point])  <= ag_COS_5_DEG ) {
			flags[point] |= CORNER;
		}

#define GO_LIGHT_ON_ITALICS
#ifdef GO_LIGHT_ON_ITALICS
		if ( hData->cos_f[point] > ag_COS_5_DEG || hData->cos_f[point] < -ag_COS_5_DEG ) {
			flags[point] |= IN_XF;
		} else if ( hData->sin_f[point] > ag_COS_5_DEG || hData->sin_f[point] < -ag_COS_5_DEG ) {
			flags[point] |= IN_YF;
		}
		if ( hData->cos_b[point] > ag_COS_5_DEG || hData->cos_b[point] < -ag_COS_5_DEG ) {
			flags[point] |= IN_XB;
		} else if ( hData->sin_b[point] > ag_COS_5_DEG || hData->sin_b[point] < -ag_COS_5_DEG ) {
			flags[point] |= IN_YB;
		}
#else
		if ( hData->cos_f[point] > ag_COS_15_DEG || hData->cos_f[point] < -ag_COS_15_DEG ) {
			flags[point] |= IN_XF;
		} else if ( hData->sin_f[point] > ag_COS_15_DEG || hData->sin_f[point] < -ag_COS_15_DEG ) {
			flags[point] |= IN_YF;
		}
		if ( hData->cos_b[point] > ag_COS_15_DEG || hData->cos_b[point] < -ag_COS_15_DEG ) {
			flags[point] |= IN_XB;
		} else if ( hData->sin_b[point] > ag_COS_15_DEG || hData->sin_b[point] < -ag_COS_15_DEG ) {
			flags[point] |= IN_YB;
		}
#endif
	}

	
	limit = (hData->unitsPerEm >> 7) + 1;
	for ( point = lastPoint; point >= 0; point-- ) {
		if ( flags[point] & CORNER  )
			continue; 

		nextPt = hData->nextPt[point];
		prevPt = hData->prevPt[point];
		if (onCurve[point] ) {
			if ( flags[point] & XEX ) {
				if ( (!(onCurve[nextPt] ) && ag_XDist(hData, point, nextPt) < limit) &&
					 (!(onCurve[prevPt] ) && ag_XDist(hData, point, prevPt) < limit) ) {
					 flags[point] |= X_ROUND;
				}
			}
			if ( flags[point] & YEX ) {
				if ( (!(onCurve[nextPt] ) && ag_YDist(hData, point, nextPt) < limit) &&
					 (!(onCurve[prevPt] ) && ag_YDist(hData, point, prevPt) < limit) ) {
					 flags[point] |= Y_ROUND;
				}
			}
		} else {
			if ( flags[point] & XEX ) {
				if ( (!(onCurve[nextPt] ) && ag_XDist(hData, point, nextPt) < limit) ||
					 (!(onCurve[prevPt] ) && ag_XDist(hData, point, prevPt) < limit) ) {
					 flags[point] |= X_ROUND;
				}
			}
			if ( flags[point] & YEX ) {
				if ( (!(onCurve[nextPt] ) && ag_YDist(hData, point, nextPt) < limit) ||
					 (!(onCurve[prevPt] ) && ag_YDist(hData, point, prevPt) < limit) ) {
					 flags[point] |= Y_ROUND;
				}
			}
		}
	}

	
	ag_FindInflections( hData );

	
	for ( point = (lastPoint+numSBPoints); point >= 0; point-- ) {
		if ( flags[point] & (CORNER | XEX) ) {
			flags[point] |= X_IMPORTANT;
		}
		if ( flags[point] & (CORNER | YEX) ) {
			flags[point] |= Y_IMPORTANT;
		}
	}
	flags[lastPoint+1] |= X_IMPORTANT;
	flags[lastPoint+2] |= X_IMPORTANT;

	
	bigDistance = TEN_PERCENT_OF_THE_EM;
	for ( point = lastPoint; point >= 0; point-- ) {
		nextPt = hData->nextPt[point];
		if ( onCurve[point] && onCurve[nextPt] ) {
			int16 dx, dy, dist;

			dx		= (int16)(hData->oox[point] - hData->oox[nextPt]);
			dy		= (int16)(hData->ooy[point] - hData->ooy[nextPt]);
			dist	= ag_FDist(dx, dy);
			if ( dist >= bigDistance ) {
				if ( hData->cos_f[point] >= -ag_SIN_2_5_DEG && hData->cos_f[point] <= ag_SIN_2_5_DEG ) {
					flags[point]  |= X_IMPORTANT;
					flags[nextPt] |= X_IMPORTANT;
				} else 	if ( hData->sin_f[point] >= -ag_SIN_2_5_DEG && hData->sin_f[point] <= ag_SIN_2_5_DEG ) {
					flags[point]  |= Y_IMPORTANT;
					flags[nextPt] |= Y_IMPORTANT;
				} else {
					flags[point]  |= (X_IMPORTANT | Y_IMPORTANT);
					flags[nextPt] |= (X_IMPORTANT | Y_IMPORTANT);
				}
			}
		}
	}
}


static int ag_BlackAndParallell( register ag_DataType *hData, register int pt1, register int pt2, SMALLFRAC xProj1, SMALLFRAC yProj1 )
{
	int32 dx = hData->oox[pt2] - hData->oox[pt1];
	int32 dy = hData->ooy[pt2] - hData->ooy[pt1];

	
	
	if ( (yProj1 * dx - xProj1 * dy) > 0 ) {
		register SMALLFRAC xProj2, yProj2;

		
		xProj2 = hData->cos_f[pt2];
		yProj2 = hData->sin_f[pt2];
		
		
		if ( ( (yProj2 * dx - xProj2 * dy) < 0 ) && (SMALLFRACVECMUL(xProj1, xProj2, yProj1, yProj2) <= -15892L) ) return true; 

		xProj2 = hData->cos_b[pt2];
		yProj2 = hData->sin_b[pt2];
		
		
		if ( ( (yProj2 * dx - xProj2 * dy) < 0 ) && (SMALLFRACVECMUL(xProj1, xProj2, yProj1, yProj2) <= -15892L) ) return true; 
	}
	return false; 
}


static void ag_FindPointPairs( register ag_DataType *hData )
{
	register	int		pt1, pt2, searchPointCount;
	register	uint16 	flags1, flags2;
	register	int32	dist, forwardPenalty, backwardPenalty, fDist, xDist, yDist;
	int					i, j;
	SMALLFRAC			xProj1F, yProj1F;
	SMALLFRAC			xProj1B, yProj1B;
	int					straight, p2InX, p2InY;
	register	uint16	*flags = hData->flags;

	pt2 = hData->endPoint[ hData->numberOfContours-1 ]; 
	
	for ( searchPointCount = pt1 = 0; pt1 <= pt2; pt1++ ) {
		hData->forwardAngleOrthogonalPair[pt1]	= -1;
		hData->backwardAngleOrthogonalPair[pt1]	= -1;

		if ( ( flags[pt1] & (X_IMPORTANT | Y_IMPORTANT | INFLECTION) ) &&
			 ( flags[pt1] & ( IN_XF | IN_YF  | IN_XB | IN_YB ) ) &&  
			 hData->nextPt[pt1] != pt1) {
			
			hData->searchPoints[ searchPointCount++ ] = (int16)pt1;
		}
	}

	
	for ( i = 0; i < searchPointCount; i++ ) {
		pt1		= hData->searchPoints[i];
		flags1	= flags[pt1];
		
		xProj1F = hData->cos_f[pt1];
		yProj1F = hData->sin_f[pt1];
		xProj1B = hData->cos_b[pt1];
		yProj1B = hData->sin_b[pt1];

		straight = xProj1B == xProj1F && yProj1B == yProj1F;
		forwardPenalty = backwardPenalty = SHORTMAX;

		
		for ( j = 0; j < searchPointCount; j++ ) {
			pt2 = hData->searchPoints[j];
			
			if ( pt2 == pt1 )
				continue; 
			flags2	= flags[pt2];
			p2InY	= flags2 & (IN_YF | IN_YB);
			p2InX	= flags2 & (IN_XF | IN_XB);

			
			if ( !((p2InX && (flags1 & (IN_XF | IN_XB))) || (p2InY && (flags1 & (IN_YF | IN_YB)))) )
				continue;
#ifdef OLD
			
			if ( (!( flags1 & (X_IMPORTANT | Y_IMPORTANT) ) || !( flags2 & (X_IMPORTANT | Y_IMPORTANT) )) && !(flags1 & flags2 & INFLECTION) ) continue; 
#endif
			xDist = hData->realX[pt2] -  hData->realX[pt1];
			yDist = hData->realY[pt2] -  hData->realY[pt1];
			
			fDist = xDist;
			if ( fDist < 0 )
				fDist = -fDist;
			dist  = yDist;
			if (  dist < 0 )
				dist = -dist;
			fDist = fDist > dist ? (fDist>>1) + (dist>>2) : (fDist>>2) + (dist>>1);

			if ( fDist < forwardPenalty ) {
				
				
				if ( (p2InX && (flags1 & IN_XF)) || (p2InY && (flags1 & IN_YF)) ) {
					
					dist = SMALLFRACVECMUL(-yProj1F, xDist, xProj1F, yDist );
					if ( dist < 0 )
						dist = -dist;
					dist = dist + fDist;
					
					if ( dist < forwardPenalty && ag_BlackAndParallell( hData, pt1, pt2, xProj1F, yProj1F ) ) {
						forwardPenalty							= dist;
						hData->forwardAngleOrthogonalPair[pt1]	= (int16)pt2;
					}
				}
			}
			
			if ( !straight && fDist < backwardPenalty ) {
				
				
				if ( (p2InX && (flags1 & IN_XB)) || (p2InY && (flags1 & IN_YB)) ) {
					dist = SMALLFRACVECMUL(-yProj1B, xDist, xProj1B, yDist );
					if ( dist < 0 ) dist = -dist;
					dist = dist + fDist;
					
					if ( dist < backwardPenalty && ag_BlackAndParallell( hData, pt1, pt2, xProj1B, yProj1B ) ) {
						backwardPenalty							= dist;
						hData->backwardAngleOrthogonalPair[pt1]	= (int16)pt2;
					}
				}
			}
		}
		
		if ( straight ) {
			hData->backwardAngleOrthogonalPair[pt1]	= hData->forwardAngleOrthogonalPair[pt1];
		}
	}
}


static void ag_AnalyzeChar( register ag_DataType *hData )
{
	register int A, B, C;
	register int ctr, lastPoint, firstPoint;
	register int16 *prevPt = hData->prevPt;
	register int16 *nextPt = hData->nextPt;
	register uint16 *flags;

	
	for ( ctr = 0; ctr < hData->numberOfContours; ctr++ ) {
		lastPoint  = hData->endPoint[ ctr ];
		firstPoint = hData->startPoint[ ctr ];

		if ( lastPoint > firstPoint ) { 
			
			A = lastPoint; B = firstPoint; C = B + 1;
			while ( B <= lastPoint ) {
				prevPt[ B ] = (int16)A;
				nextPt[ B ] = (int16)C;
				A = B;
				B = C++;
			}
			nextPt[ lastPoint ] = (int16)firstPoint;
		} else {
			
			prevPt[ firstPoint ] = (int16)firstPoint;
			nextPt[ firstPoint ] = (int16)firstPoint;
		}
	}
	
	
	
	ag_ComputeTangents( hData );
	
	ag_MarkPoints( hData );
	
	
	
	ag_FindPointPairs( hData );
	
	
	flags = hData->flags;
	for ( ctr = 0; ctr < hData->numberOfContours; ctr++ ) {
		lastPoint = hData->endPoint[ ctr ];
		if ( lastPoint <= hData->startPoint[ ctr ] )
			continue; 
		for ( B = hData->startPoint[ ctr ]; B <= lastPoint; B++ ) {
			if ( ( flags[B] & Y_IMPORTANT ) && ag_Height( hData, B ) >= 0  ) {
				flags[B] |= HEIGHT;
			}
		}
	}
}


#ifdef ENABLE_AUTO_HINTING



static void ag_SRP0(ag_DataType *hData, int point)
{
	if ( hData->RP0 != point ) {
		*hData->ttcode++ = tt_SRP0_BASE;
		*hData->ttdata-- = (int16)point;
		hData->RP0 = (int16)point;
	}
}


static void ag_SRP1(ag_DataType *hData, int point)
{
	if ( hData->RP1 != point ) {
		*hData->ttcode++ = tt_SRP1_BASE;
		*hData->ttdata-- = (int16)point;
		hData->RP1 = (int16)point;
	}
}


static void ag_SRP2(ag_DataType *hData, int point)
{
	if ( hData->RP2 != point ) {
		*hData->ttcode++ = tt_SRP2_BASE;
		*hData->ttdata-- = (int16)point;
		hData->RP2 = (int16)point;
	}
}


static void ag_IPPoint( ag_DataType *hData, int A, int B, int C )
{
	if ( hData->RP1 == C || hData->RP2 == A ) {
		ag_SRP1( hData, C );
		ag_SRP2( hData, A );
	} else {
		ag_SRP1( hData, A );
		ag_SRP2( hData, C );
	}
	*hData->ttcode++ = tt_IP_BASE;
	*hData->ttdata-- = (int16)B;
}



void ag_IF( register ag_DataType *hData, ag_ElementType *elem, int16 storeIndex )
{
	elem;
	CLIENT_ASSERT( storeIndex >= 0 && storeIndex <= 255 );

	*hData->ttcode++ = tt_PUSHB_BASE; 
	*hData->ttcode++ = (uint8)storeIndex;
	*hData->ttcode++ = tt_RS;
	*hData->ttcode++ = tt_IF;
}

void ag_ELSE( register ag_DataType *hData, ag_ElementType *elem )
{
	elem;

	*hData->ttcode++ = tt_ELSE;
}

void ag_EIF( register ag_DataType *hData, ag_ElementType *elem )
{
	elem;

	*hData->ttcode++ = tt_EIF;
}


void ag_JMPR( register ag_DataType *hData, ag_ElementType *elem, int32 positionOfTarget )
{
	int32 position1, n;

	elem;

	
	position1 = hData->ttcode - hData->ttCodeBase + 3;
	n = positionOfTarget - position1;

	*hData->ttcode++ = tt_PUSHW_BASE; 
	*hData->ttcode++ = (uint8)(n >> 8);
	*hData->ttcode++ = (uint8)(n & 0xff);

	*hData->ttcode++ = tt_JMPR;
}

#endif 

void ag_LINK( ag_DataType *hData, register ag_ElementType* elem, int16 *ooz, int16 doX, int16 doY, int16 minDist, int16 round, int8 c1, int8 c2, int from, int to )
{
	int pos;
	int32 dist;
	int16 cvtNumber;

	dist = ooz[to] - ooz[from];
	if ( dist >= 0 ) {
		
		pos = true;
	} else {
		
		dist = -dist;
		pos	= false;
	}
	
	if ( (cvtNumber = ag_GetCvtNumber( hData, doX, doY, 0, dist )) >= 0 ) {
		
		( pos ? ag_MoveDirectRelativePointInPositiveDirection : ag_MoveDirectRelativePointInNegativeDirection )( hData, elem, cvtNumber, from, to, doX );
	} else {
		
		(doX ? ag_MDRPX : ag_MDRPY)( hData, elem, -1, true, minDist, round, c1, c2, from, to );
	}
}

#ifdef OLD

FDEF[], 21
_BEGIN
_PUSHOFF

DUP[]

ROT[]

DUP[]

ROT[]

MD[O]

NEG[]

_PUSH, 5, 4

CINDEX[]

SWAP[]

MINDEX[]

DUP[]

ROT[]

MD[O]

NEG[]



_PUSH, 10

RS[]

MUL[]

_PUSH, 1

MUL[]


SWAP[]

GC[N]

ADD[]

ROT[]

GC[N]

ROT[]


_PUSH, 10

RS[]

MUL[]

_PUSH, 1

MUL[]


ADD[]


_PUSH, 11

RS[]

NOT[]


IF[]


DUP[]

ROT[]

DUP[]

ROT[]

GTEQ[]


IF[]


_PUSH, 64

SUB[]

SWAP[]

DUP[]

ROT[]

MAX[]


ELSE[]


_PUSH, 64

ADD[]

SWAP[]

DUP[]

ROT[]

MIN[]


EIF[]
SWAP[]


EIF[]



DUP[]

ADD[]

ADD[]

_PUSH, 192

DIV[]


ROUND[Gr]

SCFS[]


_END
_PUSHON
ENDF[]
#endif

#ifdef ENABLE_AUTO_GRIDDING
void ag_ADJUST( register ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 doY, int16 anchor, int16 from, int16 to )
{
	int32 dist1, value1, dist2, value2;
	register F26Dot6 *z1;
	register int16 *ooz1;
	register int32 multiplier;
	register int16 UPEM = hData->unitsPerEm;

	UNUSED(doY);
	if ( doX ) {
		multiplier		= hData->xPixelsPerEm*ag_pixelSize;
		ooz1			= hData->oox;
		z1				= elem->x;
	} else {
		multiplier		= hData->yPixelsPerEm*ag_pixelSize;
		ooz1			= hData->ooy;
		z1				= elem->y;
	}
	
	
	dist1 = ooz1[to] - ooz1[from];
	dist2 = ooz1[to] - ooz1[anchor];
	dist1 *= multiplier;
	dist2 *= multiplier;
	dist1 += UPEM>>1;
	dist2 += UPEM>>1;
	dist1 /= UPEM;
	dist2 /= UPEM;

	dist1 = (dist1 * hData->storage[ STORE_multiplier ] + 32 ) >> 6;
	dist2 = (dist2 * hData->storage[ STORE_multiplier ] + 32 ) >> 6;
	dist1 /= 64;
	dist2 /= 64;

	value1 = z1[from]	+ dist1;
	value2 = z1[anchor] + dist2;

	if ( hData->storage[ STORE_mulRepeatCount ] == 0 ) {
		if ( value2 >= value1 ) {
			value2 -= 64;
			if ( value2 < value1 )
				value2 = value1;
		} else {
			value2 += 64;
			if ( value2 > value1 )
				value2 = value1;
		}
	}
	if ( hData->fontType == ag_KANJI ) {
		z1[to] = (value1 + value2 +1)/2; 
	} else {
		z1[to] = (value1 + value1 + value2 + 1)/3;
	}
	if ( !hData->strat98 || dist1 >= doX ? 44 : 32 ) {
		z1[to] += ag_pixelSize/2;
		z1[to] &= ~(ag_pixelSize-1);
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING
void ag_ADJUST( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 doY, int16 anchor, int16 from, int16 to )
{
	elem; doX; doY;
	

	*hData->ttdata-- = 21;
	*hData->ttdata-- = to;
	*hData->ttdata-- = from;
	*hData->ttdata-- = anchor;
	*hData->ttcode++ = tt_CALL;
}
#endif

#ifdef ENABLE_AUTO_GRIDDING
void ag_ADJUSTSPACING( register ag_DataType *hData, register ag_ElementType* elem, int32 lsbPoint, int32 minPoint, int32 maxPoint, int32 rsbPoint )
{
	int32 lsb1, rsb1, ws1, aw1;
	int32 lsb2, rsb2, ws2;
	register F26Dot6 *x  = elem->x;
	register F26Dot6 *ox = hData->ox;
	F26Dot6  xLSB, xRSB;

	xLSB  = x[lsbPoint];
	xRSB  = x[rsbPoint];
	xRSB += ag_pixelSize/2;
	xRSB &= ~(ag_pixelSize-1);

	aw1  = xRSB	- xLSB;
	lsb1 = ox[minPoint]	- ox[lsbPoint];
	rsb1 = ox[rsbPoint]	- ox[maxPoint];
	if ( aw1 >= 3*ag_pixelSize && lsb1 > -8 && rsb1 > -8 ) {
		ws1 = lsb1 + rsb1;
		lsb2	= x[minPoint] - xLSB;
		rsb2	= xRSB - x[maxPoint];
		ws2		= lsb2 + rsb2;

		if ( ws2 < ws1 - 32 + (rsb2 < 32 ? 25 : 0) ) {
			xRSB += ag_pixelSize;
		} else if ( ws2 > ws1 + 32 + 25 ) {
			x[lsbPoint]	+= ag_pixelSize;
		} else if ( rsb2 <= rsb1 - (rsb2 < 32 ? 0 : 25) && lsb2 > lsb1 + 25  ) {
			x[lsbPoint]	+= ag_pixelSize;
			xRSB += ag_pixelSize;
		}
	}

	x[rsbPoint] = xRSB;
}
#endif 
#ifdef ENABLE_AUTO_HINTING
void ag_ADJUSTSPACING( register ag_DataType *hData, register ag_ElementType* elem, int32 lsbPoint, int32 minPoint, int32 maxPoint, int32 rsbPoint )
{
	
	hData;
	elem;
	lsbPoint;
	minPoint;
	maxPoint;
	rsbPoint;
}
#endif

#ifdef OLD

FDEF[], 22
_BEGIN
_PUSHOFF

_PUSH, 10, 4096, 9, 2048, 8, 8192, 11, 0
WS[]
WS[]
WS[]
WS[]
_END
_PUSHON
ENDF[]
#endif

#ifdef ENABLE_AUTO_GRIDDING
void ag_INIT_STORE( ag_DataType *hData )
{
	hData->storage[ STORE_multiplier ]		= 64*64;
	hData->storage[ STORE_minMul ]			= 32*64;
	hData->storage[ STORE_maxMul ]			= 128*64;
	hData->storage[ STORE_mulRepeatCount ]	= 0;
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_INIT_STORE( ag_DataType *hData )
{
	*hData->ttdata-- = 22;
	*hData->ttcode++ = tt_CALL;
}
#endif

#ifdef OLD

FDEF[], 23
_BEGIN
_PUSHOFF		
DUP[]			
GC[N]			
ROT[]			
_PUSH, 26		
CALL[]			
ROUND[Gr]		
DUP[]			

ROT[]			
DUP[]			
GC[N]			
ROT[]			
SUB[]			
_PUSH, 12		
SWAP[]			
WS[]			
_PUSH, 14, 11, 12
RS[]			
ROT[]			
ROT[]			
RS[]			
GT[]			
AND[]			

IF[]			

POP[]			
POP[]			
_PUSH, 11		
RS[]			

IF[]			
_PUSH, 0, 12		
RS[]			
LT[]			

IF[]
_PUSH, 8, 10	
RS[]			
WS[]			
_PUSH, 10, 32, 10, 9 	
RS[] 					
SWAP[] 					
RS[] 					
ADD[] 					
MUL[] 					
WS[] 					

ELSE[]			
_PUSH, 9, 10	
RS[]			
WS[]			
_PUSH, 10, 32, 10, 8 	
RS[] 					
SWAP[] 					
RS[] 					
ADD[] 					
MUL[] 					
WS[] 					

EIF[]			

EIF[]			
_PUSH, 13, 1, 11, 1, 11	
RS[]			
ADD[]			
WS[]			
WS[]			

ELSE[]			

SWAP[]			
SCFS[]			
_PUSH, 13, 0, 22	
CALL[]			
WS[]			

EIF[]			

_END
_PUSHON
ENDF[]
#endif


#ifdef ENABLE_AUTO_GRIDDING

void AG_CHECK_AND_TWEAK( ag_DataType *hData, ag_ElementType* elem, int16 doX, int16 cvtNumber, int16 ptA )
{
	int32 coord, goal;

	F26Dot6 *oz1, *z1;

	if ( doX ) {
		z1 = elem->x;
		oz1 = hData->ox;
	} else {
		z1 = elem->y;
		oz1 = hData->oy;
	}

	coord = z1[ptA];
	goal  = ag_ModifyHeightGoal( hData, cvtNumber, oz1[ptA] );
	goal += ag_pixelSize/2;
	goal &= ~(ag_pixelSize-1);

	hData->storage[ STORE_error ] = coord - goal;
	if ( hData->storage[ STORE_error ] != 0 && hData->storage[ STORE_mulRepeatCount ] < (8+6) ) {
		if ( hData->storage[ STORE_mulRepeatCount ] != 0 ) {
			if ( hData->storage[ STORE_error ] > 0 ) {
				hData->storage[ STORE_maxMul ]		= hData->storage[ STORE_multiplier ];
				hData->storage[ STORE_multiplier ]	= (hData->storage[ STORE_multiplier ] + hData->storage[ STORE_minMul ]) /  2;
			} else {
				hData->storage[ STORE_minMul ]		= hData->storage[ STORE_multiplier ];
				hData->storage[ STORE_multiplier ]	= (hData->storage[ STORE_multiplier ] + hData->storage[ STORE_maxMul ]) /  2;
			}
		}
		hData->storage[ STORE_mulRepeatCount ]++;
		hData->storage[ STORE_return ]	= 1; 
	} else {
		z1[ptA] = goal;
		ag_INIT_STORE( hData );
		hData->storage[ STORE_return ]	= 0; 
	}
}

#endif 
#ifdef ENABLE_AUTO_HINTING
void AG_CHECK_AND_TWEAK( ag_DataType *hData, ag_ElementType* elem, int16 doX, int16 cvtNumber, int16 ptA )
{
	hData; elem; doX;
	
	*hData->ttdata-- = 23;
	*hData->ttdata-- = ptA;
	*hData->ttdata-- = cvtNumber;
	*hData->ttcode++ = tt_CALL;
}
#endif



#ifdef OLD

FDEF[], 24
_BEGIN
_PUSHOFF		
DUP[]			
ROT[]			
GC[N]			
DUP[]			
ROT[]			
GC[N]			
GT[]			

IF[]			

SCFS[]			

ELSE[]			

POP[]			
POP[]			

EIF[]			

_END
_PUSHON
ENDF[]
#endif

#ifdef ENABLE_AUTO_GRIDDING
void ag_ASSURE_AT_LEAST_EQUAL( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point )
{
	F26Dot6 *z1;

	UNUSED(hData);
	z1 = doX ? elem->x : elem->y;
	if ( z1[point] < z1[prev] ) {
		z1[point] = z1[prev];
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING
void ag_ASSURE_AT_LEAST_EQUAL( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point )
{
	UNUSED(elem); UNUSED(doX);
	
	*hData->ttdata-- = 24;
	*hData->ttdata-- = point;
	*hData->ttdata-- = prev;
	*hData->ttcode++ = tt_CALL;
}
#endif

#ifdef OLD

FDEF[], 25
_BEGIN
_PUSHOFF		
DUP[]			
ROT[]			
GC[N]			
DUP[]			
ROT[]			
GC[N]			
LT[]			

IF[]			

SCFS[]			

ELSE[]			

POP[]			
POP[]			

EIF[]			

_END
_PUSHON
ENDF[]
#endif

#ifdef OLD

FDEF[], 27
_BEGIN
_PUSHOFF		
ROT[]			
SWAP[]			
DUP[]			
ROT[]			
MD[N]			
DUP[]			
_PUSH, 0		
GT[]			

IF[]			

DUP[]			
ROT[]			

DUP[]			
GC[N]			
ROT[]			
SUB[]			
SCFS[]			

SWAP[]			

DUP[]			
GC[N]			
ROT[]			
SUB[]			
SCFS[]			

ELSE[]			

POP[]			
POP[]			
POP[]			

EIF[]			


_END
_PUSHON
ENDF[]
#endif

#ifdef ENABLE_AUTO_GRIDDING
void ag_ASSURE_AT_MOST_EQUAL( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point )
{
	F26Dot6 *z1;

	UNUSED(hData);
	z1 = doX ? elem->x : elem->y;
	if ( z1[point] > z1[prev] ) {
		z1[point] = z1[prev];
	}
}

void ag_ASSURE_AT_MOST_EQUAL2( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point1, int16 point2 )
{
	F26Dot6 *z1;

	UNUSED(hData);
	z1 = doX ? elem->x : elem->y;
	if ( z1[point1] > z1[prev] ) {
		int16 diff = (int16)(z1[point1] - z1[prev]);

		z1[point1] -= diff;
		z1[point2] -= diff;
	}
}

#endif 
#ifdef ENABLE_AUTO_HINTING
void ag_ASSURE_AT_MOST_EQUAL( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point )
{
	UNUSED(elem); UNUSED(doX);
	
	*hData->ttdata-- = 25;
	*hData->ttdata-- = point;
	*hData->ttdata-- = prev;
	*hData->ttcode++ = tt_CALL;
}

void ag_ASSURE_AT_MOST_EQUAL2( ag_DataType *hData, register ag_ElementType* elem, int16 doX, int16 prev, int16 point1, int16 point2 )
{
	UNUSED(elem); UNUSED(doX);
	
	*hData->ttdata-- = 27;
	*hData->ttdata-- = point2;
	*hData->ttdata-- = point1;
	*hData->ttdata-- = prev;
	*hData->ttcode++ = tt_CALL;
}

#endif



#define PULL_HEIGHT (64+32)

#ifdef OLD

FDEF[], 26
_BEGIN
_PUSHOFF			
RCVT[]				
SWAP[]				
DUP[]				
_PUSH, 96, 4		
CINDEX[]			
ROLL[]				
LT[]				

IF[]				
	SUB[]			
	MAX[]			
ELSE[]				
	ADD[]			
	MIN[]			
EIF[]				
ROUND[Bl]			
_END
_PUSHON
ENDF[]
#endif


#ifdef ENABLE_AUTO_GRIDDING


F26Dot6 ag_ModifyHeightGoal( ag_DataType *hData, int16 cvtNumber, F26Dot6 currentValue )
{
	F26Dot6 newGoal, goal;

	if ( cvtNumber == CVT_EXIT_MARKER )
		return currentValue; 
	goal = hData->cvt[cvtNumber];
	if ( currentValue > goal ) {
		
		newGoal = currentValue-PULL_HEIGHT;
		if ( goal > newGoal )
			newGoal = goal;
	} else {
		
		newGoal = currentValue+PULL_HEIGHT;
		if ( goal < newGoal )
			newGoal = goal;
	}
	return newGoal; 
}
#endif 
#ifdef ENABLE_AUTO_HINTING
F26Dot6 ag_ModifyHeightGoal( ag_DataType *hData, int16 cvtNumber, F26Dot6 currentValue )
{
	*hData->ttdata-- = 26;
	
	*hData->ttdata-- = cvtNumber;
	*hData->ttdata-- = (int16)currentValue;
	*hData->ttcode++ = tt_CALL;
	return 0;
}
#endif


#ifdef ENABLE_AUTO_HINTING


static void ag_MRP( ag_DataType *hData, int16 cvtNumber, int16 move, int16 minDist, int16 round, int8 c1, int ptA, int ptB )
{
	uint8 value;

	ag_SRP0( hData, ptA );

	value = (uint8)(cvtNumber >= 0 ? tt_MIRP_BASE : tt_MDRP_BASE);
	if ( c1 == 'B' ) {
		value += 1;
	} else if ( c1 == 'G' ) {
		value += 0;
	} else if ( c1 == 'W' ) {
		value += 2;
	} else {
		CLIENT_ASSERT( false );
	}
	*hData->ttcode++ = (uint8)(value + (move ? 0x10 : 0) + (minDist ? 0x08 : 0 ) + (round ? 0x04 : 0));
	if ( cvtNumber >= 0 ) {
		*hData->ttdata-- = cvtNumber;
	}
	*hData->ttdata-- = (int16)ptB;
	hData->RP1 = hData->RP0;
	hData->RP2 = (int16)ptB;
	if ( move ) {
		hData->RP0 = (int16)ptB;
	}
}

#endif 

#ifdef ENABLE_AUTO_HINTING

static int ag_BytePush( int16 *argStore, int numberofArgs, register uint8 *uCharP )
{
	register int i;
	register int count = 0;

	CLIENT_ASSERT( numberofArgs <= 255 );
	if ( numberofArgs <= 8 ) {
		uCharP[count++] = (uint8)(tt_PUSHB_BASE + numberofArgs - 1);
	} else {
		uCharP[count++] = tt_NPUSHB;
		uCharP[count++] = (uint8)numberofArgs;
	}
	for ( i = 0; i < numberofArgs; i++ ) {
		CLIENT_ASSERT( argStore[i] >= 0 && argStore[i] <= 255 );
		uCharP[count++] = (uint8)argStore[i];
	}
	return count; 
}


static int ag_WordPush( int16 *argStore, int numberofArgs, register uint8 *uCharP )
{
	register int i;
	register int count = 0;

	CLIENT_ASSERT( numberofArgs <= 255 );
	if ( numberofArgs <= 8 ) {
		uCharP[count++] = (uint8)(tt_PUSHW_BASE + numberofArgs - 1);
	} else {
		uCharP[count++] = tt_NPUSHW;
		uCharP[count++] = (uint8)numberofArgs;
	}
	for ( i = 0; i < numberofArgs; i++ ) {
		uCharP[count++] = (uint8)((argStore[i] >> 8) & 0x00ff);
		uCharP[count++] = (uint8)(argStore[i] & 0x00ff);
	}
	return count; 
}


static int ag_ByteRunLength( register int16 *args, register int n )
{
	register int len;

	for ( len = 0; len < n && *args >= 0 && *args <= 255; args++ ) {
		len++;
	}
	return len; 
}
#endif 


#ifdef ENABLE_AUTO_HINTING

static int ag_OptimizingPushArguments( int16 *argStore, int numberofArgs, register uint8 *uCharP )
{
	register int i, count, argument;
	int argCount, n, byteRun, runLength;
	int doBytePush, limit;

	count = 0;
	for ( n = 0; numberofArgs > 0;  ) {
		argCount = numberofArgs > 255 ? 255 : numberofArgs;
		doBytePush = true;

		for ( runLength = 0, i = n; i < (n + argCount); i++ ) {
			argument = argStore[i];
			byteRun = ag_ByteRunLength( &argStore[i], n + argCount - i );
			
			limit = 3;
			if ( (runLength == 0) || ((byteRun + i) >= (n + argCount)) ) {
				limit = 2;
			}
			if ( byteRun >= limit ) {
				if ( runLength > 0 ) {
					argCount = runLength;
					doBytePush = false;
					break; 
				} else {
					argCount = byteRun;
					doBytePush = true;
					break; 
				}
			}
			if ( argument > 255 || argument < 0 ) doBytePush = false;
			runLength++;
		}
		numberofArgs -= argCount;

		count += (doBytePush ? ag_BytePush : ag_WordPush)( &argStore[n], argCount, &uCharP[count] );
		n += argCount;
	}
	return count; 
}

#endif 


#ifdef ENABLE_AUTO_GRIDDING

#define PULL_WEIGHT 42

F26Dot6 ag_ModifyWeightGoal( F26Dot6 goal, F26Dot6 currentValue )
{
	F26Dot6 newGoal;

	if ( currentValue > goal ) {
		
		newGoal = currentValue-PULL_WEIGHT;
		if ( goal > newGoal )
			newGoal = goal;
	} else {
		
		newGoal = currentValue+PULL_WEIGHT;
		if ( goal < newGoal )
			newGoal = goal;
	}
	return newGoal; 
}

#define CVT_PULL 32





static F26Dot6 ag_ModifyCvtGoal( F26Dot6 goal, F26Dot6 currentValue )
{
	F26Dot6 diff, newGoal = currentValue;

	diff = goal - currentValue;
	if ( diff < 0 )
		diff = -diff;
	if ( diff <= CVT_PULL ) {
		newGoal = goal;
	}
	return newGoal; 
}


#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_SVTCA_X( ag_DataType * hData )
{
	UNUSED(hData);
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_SVTCA_X( ag_DataType *hData )
{
	if ( !hData->inX ) {
		hData->inX = true;
		hData->inY = false;
		*hData->ttcode++ = tt_SVTCA_X;
	}
}
#endif

#ifdef ENABLE_AUTO_GRIDDING

void ag_SVTCA_Y( ag_DataType * hData )
{
	UNUSED(hData);
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_SVTCA_Y( ag_DataType *hData )
{
	if ( !hData->inY ) {
		hData->inX = false;
		hData->inY = true;
		*hData->ttcode++ = tt_SVTCA_Y;
	}
}
#endif

#ifdef ENABLE_AUTO_GRIDDING

void ag_MDRPX( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 move, int16 minDist, int16 round, int8 c1, int8 c2, int ptA, int ptB )
{
	register F26Dot6 dist;
	register int16 sign;
	register F26Dot6 *x;

	
	
	UNUSED(move);UNUSED(round);UNUSED(c1);UNUSED(c2);

	
	dist = hData->oox[ptB] - hData->oox[ptA];
	dist *= hData->xPixelsPerEm*ag_pixelSize;
	dist += hData->unitsPerEm>>1;
	dist /= hData->unitsPerEm;

	sign = 1;
	if ( dist < 0 ) {
		dist = -dist;
		sign = -1;
	}
	
	if ( hData->strat98 ) {
		if ( dist < ag_pixelSize/2 && minDist ) {
			dist += dist;
			if ( dist > ag_pixelSize/2 )
				dist = ag_pixelSize/2;
		}
	} else {
		if ( cvtNumber >= 0 ) {
			dist = ag_ModifyWeightGoal( hData->cvt[cvtNumber], dist );
		}
		dist += ag_pixelSize/2;
		dist &= ~(ag_pixelSize-1);
		if ( dist == 0 && minDist ) {
			dist = ag_pixelSize;
		}
	}
	x = elem->x;
	x[ptB] = x[ptA] + (dist * sign );
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MDRPX( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 move, int16 minDist, int16 round, int8 c1, int8 c2, int ptA, int ptB )
{
	CLIENT_ASSERT( hData->inX );
	elem; c2;
	ag_MRP( hData, cvtNumber, move, minDist, round, c1, ptA, ptB );
}
#endif

#ifdef ENABLE_AUTO_GRIDDING

void ag_MDRPY( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 move, int16 minDist, int16 round, int8 c1, int8 c2, int ptA, int ptB )
{
	register F26Dot6 dist, dist2;
	register int16 sign;
	register F26Dot6 *y;

	UNUSED(move);
	UNUSED(round);
	UNUSED(c1);
	UNUSED(c2);

	
	dist = hData->ooy[ptB] - hData->ooy[ptA];
	dist *= hData->yPixelsPerEm*ag_pixelSize;
	dist += hData->unitsPerEm>>1;
	dist /= hData->unitsPerEm;

	sign = 1;
	if ( dist < 0 ) {
		dist = -dist;
		sign = -1;
	}
	y = elem->y;
	
	dist2 = dist;
	if ( cvtNumber >= 0 ) {
		dist2 = ag_ModifyWeightGoal( hData->cvt[cvtNumber], dist );
	}
	if ( hData->strat98 ) {
#ifdef SEE_IF_BETTER_SOON
		
		if ( dist < ag_pixelSize/2 && minDist ) {
			dist += dist;
			if ( dist > ag_pixelSize/2 )
				dist = ag_pixelSize/2;
		}
#endif
		if ( dist2 >= ag_pixelSize*36/64 && hData->fontType != ag_KANJI ) {
			dist = dist2;
			dist += ag_pixelSize/2;
			dist &= ~(ag_pixelSize-1);
		}

#ifdef SUBTRACT_WEIGHT_TEST
if ( dist > 64 && hData->fontType == ag_KANJI ) {
	dist2 = dist;
	dist -= 22;
	if ( dist < 64 )
		dist = 64;
	dist = (dist + dist2) >> 1;
}
#endif
	} else {
		dist = dist2;
		dist += ag_pixelSize/2;
		dist &= ~(ag_pixelSize-1);
		if ( dist == 0 && minDist ) {
			dist = ag_pixelSize;
		}
	}
	y[ptB] = y[ptA] + (dist * sign );
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MDRPY( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 move, int16 minDist, int16 round, int8 c1, int8 c2, int ptA, int ptB )
{
	CLIENT_ASSERT( hData->inY );
	elem; c2;
	ag_MRP( hData, cvtNumber, move, minDist, round, c1, ptA, ptB );
}
#endif


#ifdef ENABLE_AUTO_GRIDDING

void ag_MDAPX( ag_DataType * hData, register ag_ElementType* elem, int16 round, int point )
{
	UNUSED(hData);
	if ( round ) {
		register F26Dot6 *x = elem->x;
		x[point] += ag_pixelSize/2;
		x[point] &= ~(ag_pixelSize-1);
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MDAPX( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point )
{
	CLIENT_ASSERT( hData->inX );
	elem;
	*hData->ttcode++ = (uint8)(tt_MDAP_BASE + ( round ? 1 : 0 ));
	*hData->ttdata-- = (int16)point;
	hData->RP0 = hData->RP1 = (int16)point;
}
#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_MDAPY( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point )
{
	UNUSED(hData);
	if ( round ) {
		register F26Dot6 *y = elem->y;
		y[point] += ag_pixelSize/2;
		y[point] &= ~(ag_pixelSize-1);
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MDAPY( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point )
{
	CLIENT_ASSERT( hData->inY );
	elem;
	*hData->ttcode++ = (uint8)(tt_MDAP_BASE + ( round ? 1 : 0 ));
	*hData->ttdata-- = (int16)point;
	hData->RP0 = hData->RP1 = (int16)point;
}
#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_MIAPX( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point, int16 cvtNumber)
{
	if ( round ) {
		register F26Dot6 *x = elem->x;
		x[point] = ag_ModifyHeightGoal( hData, cvtNumber, x[point] );
		x[point] += ag_pixelSize/2;
		x[point] &= ~(ag_pixelSize-1);
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MIAPX( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point, int16 cvtNumber)
{
	CLIENT_ASSERT( hData->inX );
	elem;
	*hData->ttcode++ = (uint8)(tt_MIAP_BASE + ( round ? 1 : 0 ));
	*hData->ttdata-- = cvtNumber;
	*hData->ttdata-- = (int16)point;
	hData->RP0 = hData->RP1 = (int16)point;
}
#endif 

#ifdef ENABLE_AUTO_GRIDDING

void ag_MIAPY( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point, int16 cvtNumber )
{
	if ( round ) {
		register F26Dot6 *y = elem->y;
		y[point] = ag_ModifyHeightGoal( hData, cvtNumber, y[point] );
		y[point] += ag_pixelSize/2;
		y[point] &= ~(ag_pixelSize-1);
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MIAPY( ag_DataType *hData, register ag_ElementType* elem, int16 round, int point, int16 cvtNumber)
{
	CLIENT_ASSERT( hData->inY );
	elem;
	*hData->ttcode++ = (uint8)(tt_MIAP_BASE + ( round ? 1 : 0 ));
	*hData->ttdata-- = cvtNumber;
	*hData->ttdata-- = (int16)point;
	hData->RP0 = hData->RP1 = (int16)point;
}
#endif 

typedef void (*ag_IPPointFuncPtr) ( ag_DataType *hData, register ag_ElementType* elem, int A, int B, int C );

#ifdef ENABLE_AUTO_GRIDDING

void ag_IPPointX( ag_DataType *hData, register ag_ElementType* elem, int A, int B, int C )
{
	int32 oDist = elem->oox[C] - elem->oox[A];
	UNUSED(hData);
	elem->x[B] = elem->x[A] + ((elem->oox[B] - elem->oox[A]) * (elem->x[C] - elem->x[A]) + (oDist>>1)) / oDist;

}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_IPPointX( register ag_DataType *hData, register ag_ElementType* elem, int A, int B, int C )
{
	register int point;
	CLIENT_ASSERT( hData->inX );
	elem;

	point = hData->nextPt[B];
	if ( hData->flags[point] & X_TOUCHED && hData->oox[point] == hData->oox[B] ) {
		return; 
	}
	point = hData->prevPt[B];
	if ( hData->flags[point] & X_TOUCHED && hData->oox[point] == hData->oox[B] ) {
		return; 
	}
	ag_IPPoint( hData, A, B, C );
}
#endif 

#ifdef ENABLE_AUTO_GRIDDING

void ag_IPPointY( ag_DataType *hData, register ag_ElementType* elem, int A, int B, int C )
{
	int32 oDist = elem->ooy[C] - elem->ooy[A];
	UNUSED(hData);
	elem->y[B] = elem->y[A] + ((elem->ooy[B] - elem->ooy[A]) * (elem->y[C] - elem->y[A]) + (oDist>>1))  / oDist;
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_IPPointY( register ag_DataType *hData, register ag_ElementType* elem, int A, int B, int C )
{
	register int point;
	CLIENT_ASSERT( hData->inY );
	elem;
	point = hData->nextPt[B];
	if ( hData->flags[point] & Y_TOUCHED && hData->ooy[point] == hData->ooy[B] ) {
		return; 
	}
	point = hData->prevPt[B];
	if ( hData->flags[point] & Y_TOUCHED && hData->ooy[point] == hData->ooy[B] ) {
		return; 
	}
	ag_IPPoint( hData, A, B, C );
}
#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_XSmooth( register ag_DataType *hData, register ag_ElementType *elem )
{
	register int A, B;
	int ctr, lastPoint, startPt, endPt, beginPt;
	register uint16 mask;
	register int16 *nextPt = hData->nextPt;
	register uint16 *flags = hData->flags;
	int32 oldStartX, newstartX, multiplier, divider;

	mask = X_TOUCHED;
	for ( ctr = 0; ctr < elem->contourCount; ctr++ ) {
		lastPoint = elem->ep[ ctr ];
		if ( lastPoint <= elem->sp[ ctr ] )
			continue; 
		B = elem->sp[ ctr ];
		while ( !(flags[B] & mask) && B <= lastPoint)
			B++;
		if ( B > lastPoint )
			continue; 

		beginPt = B;
		for (;;) {
			for ( B = nextPt[startPt = B]; !(flags[B] & mask); ) {
				B = nextPt[B];
			}
			endPt = B;

			oldStartX = hData->ox[startPt];
			newstartX = elem->x[startPt];
			divider = oldStartX - hData->ox[endPt];
			if ( divider == 0 ) {
				
				
				divider = newstartX - oldStartX;
				for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
					elem->x[A] += divider;
				}
			} else {
				multiplier = newstartX - elem->x[endPt];
				if ( multiplier > 8192 || multiplier < -8192 ) {
					multiplier = util_FixDiv( multiplier, divider );
					for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
						elem->x[A] = newstartX + util_FixMul( hData->ox[A] - oldStartX, multiplier );
					}
				} else {
					for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
						elem->x[A] = newstartX + (((hData->ox[A] - oldStartX) * multiplier) / divider);
					}
				}
			}
			if ( B == beginPt)
				break;
		}
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_XSmooth( register ag_DataType *hData, ag_ElementType *elem )
{
	elem;
	*hData->ttcode++ = tt_IUPX;
}
#endif 

#ifdef ENABLE_AUTO_GRIDDING

void ag_YSmooth( register ag_DataType *hData, register ag_ElementType *elem )
{
	register int A, B;
	int ctr, lastPoint, startPt, endPt, beginPt;
	register uint16 mask;
	register int16 *nextPt = hData->nextPt;
	register uint16 *flags = hData->flags;
	int32 oldStartY, newstartY, multiplier, divider;

	mask = Y_TOUCHED;
	for ( ctr = 0; ctr < elem->contourCount; ctr++ ) {
		lastPoint = elem->ep[ ctr ];
		if ( lastPoint <= elem->sp[ ctr ] )
			continue; 
		B = elem->sp[ ctr ];
		while ( !(flags[B] & mask) && B <= lastPoint)
			B++;
		if ( B > lastPoint )
			continue; 

		beginPt = B;
		for (;;) {
			for ( B = nextPt[startPt = B]; !(flags[B] & mask); ) {
				B = nextPt[B];
			}
			endPt = B;

			oldStartY = hData->oy[startPt];
			newstartY = elem->y[startPt];
			divider = oldStartY - hData->oy[endPt];
			if ( divider == 0 ) {
				
				
				divider = newstartY - oldStartY;
				for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
					elem->y[A] += divider;
				}
			} else {
				multiplier = newstartY - elem->y[endPt];
				if ( multiplier > 8192 || multiplier < -8192 ) {
					multiplier = util_FixDiv( multiplier, divider );
					for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
						elem->y[A] = newstartY + util_FixMul( hData->oy[A] - oldStartY, multiplier );
					}
				} else {
					for ( A = nextPt[startPt]; A != endPt; A = nextPt[A] ) {
						elem->y[A] = newstartY + (((hData->oy[A] - oldStartY) * multiplier) / divider);
					}
				}
			}
			if ( B == beginPt)
				break;
		}
	}
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_YSmooth( register ag_DataType *hData, ag_ElementType *elem )
{
	elem;
	*hData->ttcode++ = tt_IUPY;
}
#endif 





#ifdef ENABLE_AUTO_GRIDDING

void ag_MoveDirectRelativePointInPositiveDirection( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	( doX ? ag_MDRPX : ag_MDRPY )( hData, elem, cvtNumber, false, true, true, 'G', 'r', from, to );
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MoveDirectRelativePointInPositiveDirection( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	CLIENT_ASSERT( doX ? hData->inX : hData->inY );
	elem; doX;
	*hData->ttdata-- = 9;
	*hData->ttdata-- = (int16)to;
	*hData->ttdata-- = (int16)from;
	*hData->ttdata-- = cvtNumber;
	*hData->ttcode++ = tt_CALL;

	
	hData->RP0 = (int16)from;
	hData->RP1 = hData->RP0; 
	hData->RP2 = (int16)to;
}
#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_MoveDirectRelativePointInNegativeDirection( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	( doX ? ag_MDRPX : ag_MDRPY )( hData, elem, cvtNumber, false, true, true, 'G', 'r', from, to );
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_MoveDirectRelativePointInNegativeDirection( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	CLIENT_ASSERT( doX ? hData->inX : hData->inY );
	elem; doX;
	*hData->ttdata-- = 10;
	*hData->ttdata-- = (int16)to;
	*hData->ttdata-- = (int16)from;
	*hData->ttdata-- = cvtNumber;
	*hData->ttcode++ = tt_CALL;

	
	hData->RP0 = (int16)from;
	hData->RP1 = hData->RP0; 
	hData->RP2 = (int16)to;
}
#endif 






#ifdef ENABLE_AUTO_GRIDDING

void ag_BiDirectionalLink( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 minDist, int from, int to, int16 doX )
{
	register F26Dot6 distAB, goal, delta, *coord;

	if ( doX ) {
		distAB	= (int16)(hData->ox[to] - hData->ox[from]);
		coord	= elem->x;
	} else {
		distAB	= (int16)(hData->oy[to] - hData->oy[from]);
		coord	= elem->y;
	}
	CLIENT_ASSERT( distAB >= 0 );
	goal  = distAB;
	if ( cvtNumber >= 0 ) {
		goal = ag_ModifyWeightGoal( hData->cvt[cvtNumber], distAB );
	}
	goal += ag_pixelSize/2;
	goal &= ~(ag_pixelSize-1);
	if ( goal < minDist )
		goal = minDist;
	
	delta = (int16)((goal-distAB)/2); 

	coord[from] -= delta;
	coord[from]  += ag_pixelSize/2; 
	coord[from]  &= ~(ag_pixelSize-1);
	coord[to]    = coord[from] + goal;
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_BiDirectionalLink( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int16 minDist, int from, int to, int16 doX )
{
	CLIENT_ASSERT( doX ? hData->inX : hData->inY );
	CLIENT_ASSERT( cvtNumber < 0 );
	elem; cvtNumber; doX;
	*hData->ttdata-- = 14;
	*hData->ttdata-- = (int16)to;
	*hData->ttdata-- = (int16)from;
	*hData->ttdata-- = (int16)(minDist ? 64 : 0); 
	*hData->ttcode++ = tt_CALL;

	
	hData->RP0 = (int16)from;
	hData->RP1 = hData->RP0; 
	hData->RP2 = (int16)to;
}
#endif 


#ifdef ENABLE_AUTO_GRIDDING

void ag_BiDirectionalLinkWithCvt( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	ag_BiDirectionalLink( hData, elem, cvtNumber, ag_pixelSize, from, to, doX );
}
#endif 
#ifdef ENABLE_AUTO_HINTING

void ag_BiDirectionalLinkWithCvt( ag_DataType *hData, register ag_ElementType* elem, int16 cvtNumber, int from, int to, int16 doX )
{
	CLIENT_ASSERT( doX ? hData->inX : hData->inY );
	elem; doX;
	*hData->ttdata-- = 13;
	*hData->ttdata-- = (int16)to;
	*hData->ttdata-- = (int16)from;
	*hData->ttdata-- = cvtNumber;
	*hData->ttcode++ = tt_CALL;

	
	hData->RP0 = (int16)from;
	hData->RP1 = hData->RP0; 
	hData->RP2 = (int16)to;
}
#endif 



int16 ag_GetCvtNumber( ag_DataType *hData, int16 doX, int16 doY, int16 doD, int32 dist )
{
	register F26Dot6 delta, minDelta;
	register int i, best_i = -1;
	int16 cvtNumber, cvtNumberBase;
	int16 maxW, minW;

	UNUSED(doD);
	minDelta  = 0x7fff;
	cvtNumber = -1;
	if ( doX ) {
		cvtNumberBase = GLOBALNORMSTROKEINDEX;
		for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
			if ( hData->gData.xWeight[i] ) {
				maxW  = (int16)(hData->gData.xWeight[i] + (hData->gData.xWeight[i]>>1));
				minW  = (int16)(hData->gData.xWeight[i] - (hData->gData.xWeight[i]>>1));
				delta = (int16)(hData->gData.xWeight[i] - dist);
				if ( delta < 0 )
					delta = (int16)-delta;
				if ( delta < minDelta && dist >= minW && dist <= maxW ) {
					minDelta = delta;
					best_i = i;
				}
			}
		}
		if ( best_i >= 0 ) {
			cvtNumber = (int16)(cvtNumberBase + best_i);
		}
	} else if ( doY ) {
		cvtNumberBase = GLOBALNORMSTROKEINDEX + ag_MAXWEIGHTS;
		for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
			if ( hData->gData.yWeight[i] ) {
				maxW  = (int16)(hData->gData.yWeight[i] + (hData->gData.yWeight[i]>>1));
				minW  = (int16)(hData->gData.yWeight[i] - (hData->gData.yWeight[i]>>1));
				delta = (int16)(hData->gData.yWeight[i] - dist);
				if ( delta < 0 )
					delta = (int16)-delta;
				if ( delta < minDelta && dist >= minW && dist <= maxW ) {
					minDelta = delta;
					best_i = i;
				}
			}
		}
		if ( best_i >= 0 ) {
			cvtNumber = (int16)(cvtNumberBase + best_i);
		}
	}
	return cvtNumber; 
}



int16 ag_GetXMaxCvtVal( ag_DataType *hData )
{
	register int i;
	register int16 maxVal = 0;

	for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
		if ( hData->gData.xWeight[i] > maxVal ) maxVal = hData->gData.xWeight[i];
	}
	return maxVal; 
}


int16 ag_GetYMaxCvtVal( ag_DataType *hData )
{
	register int i;
	register int16 maxVal = 0;

	for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
		if ( hData->gData.yWeight[i] > maxVal ) maxVal = hData->gData.yWeight[i];
	}
	return maxVal; 
}



static void ag_FindLinks( ag_DataType *hData, tp_LinkType *links, int *linkCount )
{
	register int tLinkCount, i;
	int ctr, B, lastPoint, Bf, Bb;
	int doF, doB;
	int change;

	
	tLinkCount = 0;
	
	for ( ctr = 0; ctr < hData->numberOfContours && tLinkCount < hData->maxLinks; ctr++ ) {
		lastPoint = hData->endPoint[ ctr ];
		if ( lastPoint <= hData->startPoint[ ctr ] )
			continue; 

		
		for ( B = hData->startPoint[ ctr ]; B <= lastPoint; B++ ) {
			doF = doB = false; 
			Bf = hData->forwardAngleOrthogonalPair[B];
			if ( Bf >= 0 ) {
				doF   = true; 
			}
			Bb = hData->backwardAngleOrthogonalPair[B];
			if ( Bb >= 0 ) {
				doB = true; 
			}
			
			if ( !doB && !doF )
				continue; 

			
			if ( hData->flags[B] & HEIGHT ) {
				links[tLinkCount].type = INC_HEIGHT;
				links[tLinkCount].direction = 0xFF;
				links[tLinkCount].forwardTo = true;
				links[tLinkCount].priority = 1;
				links[tLinkCount].from = (int16)B; 
				links[tLinkCount].to   = (int16)B; 
				tLinkCount++;
			}
			
			if ( doF ) {
				
				if ( hData->forwardAngleOrthogonalPair[Bf] == B || hData->backwardAngleOrthogonalPair[Bf] == B ) {
					links[tLinkCount].type = INC_LINK;
					links[tLinkCount].direction = 0xFF;
					links[tLinkCount].forwardTo = true;
					links[tLinkCount].priority  = 5;
					links[tLinkCount].from = (int16)Bf;
					links[tLinkCount].to   = (int16)B;
					tLinkCount++;
					if ( tLinkCount >= hData->maxLinks )
						break; 
				}
			}
			
			if ( doB && (Bb != Bf || ( SMALLFRACVECMUL(hData->cos_f[B], hData->cos_b[B], hData->sin_f[B], hData->sin_b[B]) <= ag_COS_30_DEG )) ) {
				
				if ( hData->forwardAngleOrthogonalPair[Bb] == B || hData->backwardAngleOrthogonalPair[Bb] == B ) {
					links[tLinkCount].type = INC_LINK;
					links[tLinkCount].direction = 0xFF;
					links[tLinkCount].forwardTo = false;
					links[tLinkCount].priority = 5;
					links[tLinkCount].from = (int16)Bb;
					links[tLinkCount].to   = (int16)B;
					tLinkCount++;
					if ( tLinkCount >= hData->maxLinks )
						break; 
				}
			}
		}
	}
	
	for ( i = 0; i < tLinkCount; i++ ) {
		SMALLFRAC dx, dy;
		int to = links[i].to;

		
		if ( links[i].forwardTo ) {
			dx = hData->cos_f[to];
			dy = hData->sin_f[to];
		} else {
			dx = hData->cos_b[to];
			dy = hData->sin_b[to];
		}
		
		if ( dx > ag_COS_15_DEG || dx < -ag_COS_15_DEG ) {
			links[i].direction = INC_YDIR;
		} else if ( dy > ag_COS_15_DEG || dy < -ag_COS_15_DEG ) {
			links[i].direction = INC_XDIR;
		} else {
			links[i].direction = 0xff;
		}
	}

	
	
	B = tLinkCount-1;
	
	for ( change = true; change; ) {
		change = false;
		for ( i = 0; i < B; i++ ) {
			
			if ( links[i].priority > links[i+1].priority ) {
				tp_LinkType tmp;
				change = true;
				
				CLIENT_MEMCPY( (int8*)&tmp,			(int8*)&links[i],	sizeof( tp_LinkType ) );
				CLIENT_MEMCPY( (int8*)&links[i],	(int8*)&links[i+1],	sizeof( tp_LinkType ) );
				CLIENT_MEMCPY( (int8*)&links[i+1],	(int8*)&tmp,		sizeof( tp_LinkType ) );
			}
		}
	}
	
	*linkCount = (int16)tLinkCount;
}


static int ag_GetStems( register ag_DataType *hData, ag_ElementType *e, int16 **xDistPtr, int32 *xCountPtr, int16 **yDistPtr, int32 *yCountPtr )
{
	register int i;
	
	
	int16 *xDist, *yDist, tmp, limit = (int16)(hData->unitsPerEm/3+1);
	int32 xDistCount = 0, yDistCount = 0; 
	int returnCode = 0; 

	
	for ( i = 0; i < hData->linkCount; i++ ) {
		if ( hData->links[i].type != INC_LINK )
			continue; 
		if ( hData->links[i].direction == INC_XDIR ) {
			tmp = (int16)(e->oox[ hData->links[i].to ] - e->oox[ hData->links[i].from ]);
			if ( tmp < 0 )
				tmp = (int16)-tmp; 
			if ( tmp <= limit ) { 
				xDistCount++; 
			}
		} else if ( hData->links[i].direction == INC_YDIR ) {
			tmp = (int16)(e->ooy[ hData->links[i].to ] - e->ooy[ hData->links[i].from ]);
			if ( tmp < 0 )
				tmp = (int16)-tmp;  
			if ( tmp <= limit ) { 
				yDistCount++; 
			}
		}
	}

	
	xDist = (int16*)tsi_AllocMem( hData->mem, (xDistCount + 1) * sizeof( int16 ) ); 
	yDist = (int16*)tsi_AllocMem( hData->mem, (yDistCount + 1) * sizeof( int16 ) ); 
	memset(xDist, 0, (xDistCount+1) * sizeof( int16 ));
	memset(yDist, 0, (yDistCount+1) * sizeof( int16 ));

	xDistCount = yDistCount = 0;
	if ( xDist != NULL && yDist != NULL ) {
		
		
		for ( i = 0; i < hData->linkCount; i++ ) {
			if ( hData->links[i].type != INC_LINK )
				continue; 
			if ( hData->links[i].direction == INC_XDIR ) {
				tmp = (int16)(e->oox[ hData->links[i].to ] - e->oox[ hData->links[i].from ]);
				if ( tmp < 0 )
					tmp = (int16)-tmp;  
				if ( tmp <= limit ) { 
					xDist[ xDistCount++ ] = tmp; 
				}
			} else if ( hData->links[i].direction == INC_YDIR ) {
				tmp = (int16)(e->ooy[ hData->links[i].to ] - e->ooy[ hData->links[i].from ]);
				if ( tmp < 0 )
					tmp = (int16)-tmp;  
				if ( tmp <= limit ) { 
					yDist[ yDistCount++ ] = tmp; 
				}
			}
		}
	} else {
		
		returnCode = -1;
		tsi_DeAllocMem( hData->mem, (void*)xDist ); xDist = NULL;
		tsi_DeAllocMem( hData->mem, (void*)yDist ); yDist = NULL;
	}
	*xDistPtr = xDist; *xCountPtr = xDistCount;
	*yDistPtr = yDist; *yCountPtr = yDistCount;
	return returnCode; 
}


#ifdef ENABLE_AUTO_HINTING

#define CODE_MARGIN  1024
#define DATA_MARGIN  512


int ag_CheckArrayBounds( ag_DataType *hData )
{
	int32 n, thisMargin;
	int errorCode = 0;

	
	n = hData->ttcode - hData->ttCodeBase;
	thisMargin = hData->ttCodeBaseMaxLength - n;
	CLIENT_ASSERT( thisMargin >= 0 );
	if ( thisMargin < CODE_MARGIN ) {
		int8 *newP;
		
		hData->ttCodeBaseMaxLength = hData->ttCodeBaseMaxLength + 2 * CODE_MARGIN;
		newP = (int8*)tsi_AllocMem( hData->mem, (size_t)hData->ttCodeBaseMaxLength );
		if ( newP == NULL )
			return -1; 
		CLIENT_MEMCPY( newP, hData->ttCodeBase, (size_t)n );
		tsi_DeAllocMem( hData->mem, (void*)hData->ttCodeBase );
		hData->ttCodeBase = (uint8 *)newP;
		hData->ttcode = hData->ttCodeBase + n;
	}

	
	n = &hData->ttDataBase[hData->ttDataBaseMaxElements-1] - hData->ttdata;
	thisMargin = hData->ttDataBaseMaxElements - n;
	CLIENT_ASSERT( thisMargin >= 0 );
	if ( thisMargin < DATA_MARGIN ) {
		int32 oldLen = hData->ttDataBaseMaxElements;
		int16 *newP;
		
		hData->ttDataBaseMaxElements = hData->ttDataBaseMaxElements + 2 * DATA_MARGIN;
		newP = (int16*)tsi_AllocMem( hData->mem, (hData->ttDataBaseMaxElements) * sizeof( int16 ) );
		if ( newP == NULL )
			return -1; 
		CLIENT_MEMCPY( newP, hData->ttCodeBase, (size_t)oldLen );
		tsi_DeAllocMem( hData->mem, (void*)hData->ttDataBase );
		hData->ttDataBase = newP;
		hData->ttdata = &hData->ttDataBase[hData->ttDataBaseMaxElements-1] - n;
	}
	return errorCode; 
}
#endif 

#ifdef ENABLE_AUTO_HINTING
void ag_MovePushDataIntoInstructionStream( ag_DataType *hData, int32 ttcodePosition0, int32 ttdataPosition0 )
{
	int32 ttcodePosition1;
	int32 ttdataPosition1;
	int32 maxMemSize, numberOfInstructions, numberofArgs, length, position;
	int8 *newP;

	ttcodePosition1 = hData->ttcode - hData->ttCodeBase;
	ttdataPosition1 = &hData->ttDataBase[hData->ttDataBaseMaxElements-1] - hData->ttdata;
	if ( (ttdataPosition1+8) > hData->maxInfo.maxStackElements ) {
		hData->maxInfo.maxStackElements = (uint16)(ttdataPosition1+8); 
	}
	numberOfInstructions = ttcodePosition1 - ttcodePosition0;
	numberofArgs         = ttdataPosition1 - ttdataPosition0;

	maxMemSize = ttcodePosition1 + ttdataPosition1 * 3 + 2 * CODE_MARGIN; 

	newP = (int8*)tsi_AllocMem( hData->mem, (size_t)maxMemSize );
	CLIENT_ASSERT( newP != 0 );

	
	position = 0;
	CLIENT_MEMCPY(  &newP[position], (int8*)hData->ttCodeBase, (size_t)ttcodePosition0 );
	position += ttcodePosition0;

	
	
	length = ag_OptimizingPushArguments( hData->ttdata + 1, numberofArgs, (uint8*)&newP[position] );
	position += length;

	
	length = ttcodePosition1 - ttcodePosition0;
	CLIENT_MEMCPY(  &newP[position], (int8*)&hData->ttCodeBase[ttcodePosition0], (size_t)length );
	position += length;
	CLIENT_ASSERT( position <= maxMemSize );

	
	tsi_DeAllocMem( hData->mem, (int8*)hData->ttCodeBase );
	hData->ttCodeBase = (uint8 *)newP;
	hData->ttcode = hData->ttCodeBase + position;

	hData->ttdata += numberofArgs;
}
#endif 




#ifdef ENABLE_AUTO_HINTING

static int ag_ReadFile( tsiMemObject *mem, int8 *name, uint8 **p, int32 *length )
{
	int err;
	FILE *fp;
	int errorCode = 0;

	CLIENT_ASSERT( sizeof( uint8 ) == 1 );
	fp = fopen( name, "rb");
	if ( fp == NULL )
		return -1; 

	err = fseek( fp, 0L, SEEK_END ); 
	if ( err != 0 )
		errorCode = -1;
	*length = ftell( fp );
	err = fseek( fp, 0L, SEEK_SET ); 
	if ( err != 0 )
		errorCode = -1;
	*p = (uint8*)tsi_AllocMem( mem, (size_t)(*length) );
	if ( errorCode == 0 && *p != NULL ) {
		int32 count;
		
		count = (int32)fread( *p , sizeof( int8 ), (size_t)(*length), fp );
		if ( count != *length ) {
			errorCode = -1;
		}
	} else {
		errorCode = -1;
	}
	if ( errorCode < 0 ) {
		
		tsi_DeAllocMem( mem, (void*)*p );
		*p = NULL;
	}
	fclose( fp );
	return errorCode; 
}
#endif 








int ag_GetHintMaxInfo( IN ag_HintHandleType hintHandle, OUT ag_HintMaxInfoType *p )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;
	if ( p == 0L || !ag_IsHinthandle(hintHandle) )
		return -1; 

	
	CLIENT_MEMCPY(p, &hData->maxInfo, sizeof(ag_HintMaxInfoType));
	return 0; 
}




#ifdef ENABLE_AUTO_HINTING

int ag_GetGlobalHints( IN ag_HintHandleType hintHandle,
					 OUT uint8 **fpgm, OUT int32 *fpgmLength,
					 OUT uint8 **ppgm, OUT int32 *ppgmLength,
					 OUT int16 **cvt,  OUT int32 *cvtCount )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;
	register int i;
	register int16 *cvtArea;
	int err1, err2, err3;
	int8 xWeightIsOne;

	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 
	err1 = ag_ReadFile( hData->mem, "fpgm.bin", fpgm, fpgmLength ); 
	err2 = ag_ReadFile( hData->mem, "ppgm.bin", ppgm, ppgmLength ); 

	*cvtCount = MAX_CVT_ENTRIES;
	*cvt = cvtArea = (int16 *)tsi_AllocMem( hData->mem, MAX_CVT_ENTRIES * sizeof( int16 ) );
	if ( cvtArea != NULL ) {
		err3 = ag_SetUpCvt( hData, false, &xWeightIsOne );
		for ( i = 0; i < MAX_CVT_ENTRIES; i++ ) {
			cvtArea[i] = hData->ocvt[i];
		}
	} else {
		err3 = -1;
	}
	return err1 == 0 && err2 == 0 && err3 == 0 ? 0 : -1; 
}
#endif 




int ag_AutoFindStems( IN ag_HintHandleType hintHandle, IN ag_ElementType *elem, IN int16 isFigure, IN int16 curveType, OUT int16 *xDist[], OUT int32 *xDistCount, OUT int16 *yDist[], OUT int32 *yDistCount )
{
	int errorCode;
	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 
	errorCode = ag_ProcessOutline((ag_DataType *)hintHandle, elem, isFigure, curveType, CMD_FINDSTEMS, xDist, xDistCount, yDist, yDistCount );
	return errorCode; 
}


#ifdef ENABLE_AUTO_HINTING

int ag_AutoHintOutline( IN ag_HintHandleType hintHandle, IN ag_ElementType *elem, IN int16 isFigure, IN int16 curveType, OUT uint8 *hintFragment[], OUT int32 *hintLength )
{
	int errorCode;
	ag_DataType *hData = (ag_DataType *)hintHandle;

	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 
	CLIENT_ASSERT( hData->fontType == ag_ROMAN || hData->fontType == ag_KANJI );
	CLIENT_ASSERT( hData->hintInfoHasBeenSetUp );
	errorCode = ag_ProcessOutline(hData, elem, isFigure, curveType, CMD_AUTOHINT, NULL, NULL, NULL, NULL );
	*hintFragment	= hData->hintFragment;
	*hintLength		= hData->hintFragmentLength;
	if ( hData->hintFragmentLength > hData->maxInfo.maxSizeOfInstructions ) {
		hData->maxInfo.maxSizeOfInstructions = (uint16)hData->hintFragmentLength;
	}
	return errorCode; 
}
#endif 

#endif 






#ifdef ENABLE_AUTO_GRIDDING_CORE


static int ag_ProcessOutline(ag_DataType *hData, ag_ElementType* elem, int16 isFigure, int16 curveType, int16 cmd, OUT int16 *xDist[], OUT int32 *xDistCount, OUT int16 *yDist[], OUT int32 *yDistCount )
{
	int returnCode;

	hData->isFigure = isFigure;
	CLIENT_ASSERT( curveType == 2 || curveType == 3 ); 
	
	UNUSED (curveType);

	returnCode = CheckMaxPoints((IN ag_HintHandleType)hData, (IN ag_ElementType *) elem);
	if (returnCode)
		return returnCode;

	hData->numberOfContours	= (int16)elem->contourCount;
	hData->startPoint		= elem->sp;
	hData->endPoint			= elem->ep;
	hData->onCurve			= elem->onCurve;
	hData->oox				= elem->oox;
	hData->ooy				= elem->ooy;

	if ( cmd == CMD_AUTOGRID_YHEIGHTS ) {
		if ( hData->fFastYAGDisabled ) {
			returnCode = CMD_AUTOGRID_YHEIGHTS_DISABLED;
		} else {
			ag_T2KFastYAGScale( hData, elem );
		}
		return returnCode; 
	}
#ifdef ENABLE_ALL_AUTO_HANDG_CODE
	
	hData->linkCount = 0;

	ag_AnalyzeChar( hData );
	ag_FindLinks( hData, hData->links, &hData->linkCount );

	
	if ( cmd == CMD_AUTOGRID_ALL ) {
#ifdef ENABLE_AUTO_HINTING
		CLIENT_ASSERT( false );
#endif
#ifdef ENABLE_AUTO_GRIDDING
		returnCode = ag_DoGlyphProgram97( elem, hData );
#endif
		CLIENT_ASSERT( !returnCode );
	} else if ( cmd == CMD_FINDSTEMS ) {
		returnCode = ag_GetStems( hData, elem, xDist, xDistCount, yDist, yDistCount );
	} else if ( cmd == CMD_AUTOHINT ) {
#ifdef ENABLE_AUTO_HINTING
		int numberofArgs, numberOfInstructions;
#ifdef ENABLE_AUTO_GRIDDING
		CLIENT_ASSERT( false );
#endif
		hData->ttCodeBase = (uint8 *)tsi_AllocMem( hData->mem, (size_t)(hData->ttCodeBaseMaxLength = 5000) );
		hData->ttcode = hData->ttCodeBase;
		hData->ttDataBase = (int16 *)tsi_AllocMem( hData->mem, (hData->ttDataBaseMaxElements = 2500) * sizeof( int16 ) );
		hData->ttdata = &hData->ttDataBase[hData->ttDataBaseMaxElements-1];

		hData->hintFragment = 0;
		if ( hData->ttCodeBase != NULL && hData->ttDataBase != NULL ) {
			returnCode = ag_DoGlyphProgram97( elem, hData );
			numberofArgs			= &hData->ttDataBase[hData->ttDataBaseMaxElements-1] - hData->ttdata; 
			numberOfInstructions	= hData->ttcode - hData->ttCodeBase;

			hData->hintFragmentMaxLength	= numberOfInstructions + numberofArgs * 3; 
			hData->hintFragment 			= (uint8 *)tsi_AllocMem( hData->mem, (size_t)hData->hintFragmentMaxLength ); 
			hData->hintFragmentLength 		= 0;
			if ( hData->hintFragment != NULL ) {
				if ( (numberofArgs+8) > hData->maxInfo.maxStackElements ) {
					hData->maxInfo.maxStackElements = (uint16)(numberofArgs+8); 
				}
				hData->hintFragmentLength = ag_OptimizingPushArguments( hData->ttdata + 1, numberofArgs, hData->hintFragment );
				CLIENT_MEMCPY( (int8*)&hData->hintFragment[hData->hintFragmentLength], (int8*)hData->ttCodeBase, (size_t)numberOfInstructions);
				hData->hintFragmentLength += numberOfInstructions;
				CLIENT_ASSERT( hData->hintFragmentLength <= hData->hintFragmentMaxLength );
			} else {
				returnCode = -1;
			}
		} else {
			returnCode = -1;
		}
		tsi_DeAllocMem( hData->mem, (void*)hData->ttCodeBase );
		tsi_DeAllocMem( hData->mem, (void*)hData->ttDataBase );
		if ( returnCode == -1 ) {
			tsi_DeAllocMem( hData->mem, (void*)hData->hintFragment );
			hData->hintFragment = NULL;
		}
		
#endif
		;
	} else {
		CLIENT_ASSERT( false );
		returnCode = -1;
	}
#else 
	UNUSED( xDist ); UNUSED( xDistCount );
	UNUSED( yDist ); UNUSED( yDistCount );
#endif 
	return returnCode; 
}



int ag_SetHintInfo( IN ag_HintHandleType hintHandle, IN ag_GlobalDataType *gDataIn, ag_FontCategory fontType )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;
	int returnCode = 0;
	int i;

	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 

	hData->fontType			= fontType;
	if ( gDataIn ) {	
		CLIENT_MEMCPY( (int8*)&hData->gData, (int8*)gDataIn, sizeof(ag_GlobalDataType)  );
		for ( i = ag_ASCENDER_HEIGHT; i <= ag_PARENTHESES_BOTTOM; i++ ) {
			CLIENT_ASSERT( hData->gData.heights[i].round == hData->gData.heights[i].flat + hData->gData.heights[i].overLap );
		}
	}
	hData->hintInfoHasBeenSetUp = true;
	return returnCode; 
}



int ag_AutoGridOutline( IN ag_HintHandleType hintHandle, ag_ElementType* elem, IN int16 cmd, int16 isFigure, int16 curveType, int16 grayScale, int16 numSBPointsIn )
{
	int errorCode;
	ag_DataType *hData = (ag_DataType *)hintHandle;
	
#ifdef OLD
	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 
#endif
	CLIENT_ASSERT( ag_IsHinthandle(hintHandle) );

	hData->strat98 = grayScale ? true : false;
	errorCode = CheckMaxPoints(hintHandle, (IN ag_ElementType *) elem);
	if (errorCode)
		return errorCode;
	
#ifdef ENABLE_ALL_AUTO_HANDG_CODE
	if ( cmd == CMD_AUTOGRID_ALL ) {
		register int i, limit = elem->pointCount + numSBPointsIn;
		register F26Dot6 *oz = hData->ox;
		register F26Dot6 *z  = elem->x;
		for ( i = 0; i < limit; i++ ) {
			oz[i] = z[i];
		}
		i = elem->pointCount;
		elem->advanceWidth26Dot6 = z[i+1] - z[i];
		oz = hData->oy; z  = elem->y;
		for ( i = 0; i < limit; i++ ) {
			oz[i] = z[i];
		}
	}
#else
	UNUSED( numSBPointsIn );
#endif 

	CLIENT_ASSERT( hData->fontType == ag_ROMAN || hData->fontType == ag_KANJI );
	CLIENT_ASSERT( hData->hintInfoHasBeenSetUp );
	CLIENT_ASSERT( cmd == CMD_AUTOGRID_YHEIGHTS || cmd == CMD_AUTOGRID_ALL );
	errorCode = ag_ProcessOutline(hData, elem, isFigure, curveType, cmd, NULL, NULL, NULL, NULL );
	elem->advanceWidthInt = (elem->x[elem->pointCount+1] - elem->x[elem->pointCount] + 32) >> 6;

	
	return errorCode; 
}


int ag_HintInit( IN tsiMemObject *mem, IN int maxPointCount, IN int16 unitsPerEm, OUT  ag_HintHandleType *hintHandle )
{
	register ag_DataType *hData;
	int returnCode = 0;

	hData 								= (ag_DataType *)tsi_AllocMem( mem, sizeof( ag_DataType ) );
	if ( hData == NULL )
		return -1; 
	hData->mem							= mem;
	hData->magic0xA5A0F5A5				= 0xA5A0F5A5; 
	hData->magic0x0FA55AF0				= 0x0FA55AF0; 


#ifdef JAM_WEIGHTS
	

	int i;
	for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
		hData->gData.xWeight[i] = 0;
		hData->gData.yWeight[i] = 0;
	}
	hData->gData.xWeight[0] = (int16)(185 * (int32)unitsPerEm / 2048L);
	hData->gData.yWeight[0] = (int16)(145 * (int32)unitsPerEm / 2048L);
	hData->gData.heights[ag_ASCENDER_HEIGHT].flat		= 1466;
	hData->gData.heights[ag_ASCENDER_HEIGHT].overLap	= 25;
	hData->gData.heights[ag_CAP_HEIGHT].flat			= 1466;
	hData->gData.heights[ag_CAP_HEIGHT].overLap			= 25;
	hData->gData.heights[ag_FIGURE_HEIGHT].flat			= 1466;
	hData->gData.heights[ag_FIGURE_HEIGHT].overLap		= 25;
	hData->gData.heights[ag_X_HEIGHT].flat				= 1062;
	hData->gData.heights[ag_X_HEIGHT].overLap			= 25;
	hData->gData.heights[ag_UC_BASE_HEIGHT].flat		= 0;
	hData->gData.heights[ag_UC_BASE_HEIGHT].overLap		= -25;
	hData->gData.heights[ag_LC_BASE_HEIGHT].flat		= 0;
	hData->gData.heights[ag_LC_BASE_HEIGHT].overLap		= -25;
	hData->gData.heights[ag_FIGURE_BASE_HEIGHT].flat	= 0;
	hData->gData.heights[ag_FIGURE_BASE_HEIGHT].overLap = -25;
	hData->gData.heights[ag_DESCENDER_HEIGHT].flat		= -407;
	hData->gData.heights[ag_DESCENDER_HEIGHT].overLap	= -25;
	hData->gData.heights[ag_PARENTHESES_TOP].flat		= 1466;
	hData->gData.heights[ag_PARENTHESES_TOP].overLap	= 25;
	hData->gData.heights[ag_PARENTHESES_BOTTOM].flat	= -407;
	hData->gData.heights[ag_PARENTHESES_BOTTOM].overLap	= -25;
	for ( i = ag_ASCENDER_HEIGHT; i <= ag_PARENTHESES_BOTTOM; i++ ) {
		hData->gData.heights[i].round = (int16)(hData->gData.heights[i].flat + hData->gData.heights[i].overLap);
	}
#endif
	
	hData->maxInfo.maxZones 				= 2;
	hData->maxInfo.maxTwilightPoints		= 16;
	hData->maxInfo.maxStorage				= MAXSTORAGE;
	hData->maxInfo.maxFunctionDefs			= 32;
	hData->maxInfo.maxInstructionDefs		= 0;
	hData->maxInfo.maxStackElements			= 256; 
	hData->maxInfo.maxSizeOfInstructions	= 0;   


	hData->fontType						= ag_ROMAN;	
	hData->cvtHasBeenSetUp				= false;
	hData->hintInfoHasBeenSetUp			= false;

	maxPointCount += numSBPoints;		
	hData->maxPointCount 				= maxPointCount;
	hData->unitsPerEm 					= unitsPerEm;

	hData->strat98 = true;

#ifdef ENABLE_ALL_AUTO_HANDG_CODE
	hData->f 							= (uint8 *)tsi_AllocMem( mem, maxPointCount * sizeof( uint8 ) );
	hData->ox							= (F26Dot6 *)tsi_AllocMem( mem, 2 * maxPointCount * sizeof( F26Dot6 ) );
	hData->oy							= (F26Dot6 *)&hData->ox[maxPointCount];

	hData->nextPt						= (int16 *)tsi_AllocMem( mem, 3 * maxPointCount * sizeof( int16 ) );
	hData->prevPt						= &hData->nextPt[maxPointCount];
	hData->searchPoints					= &hData->nextPt[2 * maxPointCount];

	hData->flags						= (uint16 *)tsi_AllocMem( mem, maxPointCount * sizeof( uint16 ) );

	hData->realX						= (int16 *)tsi_AllocMem( mem, 2 * maxPointCount * sizeof( int16 ) );
	hData->realY						= &hData->realX[maxPointCount];

	hData->forwardAngleOrthogonalPair	= (int16 *)tsi_AllocMem( mem, 3 * maxPointCount * sizeof( int16 ) );
	hData->backwardAngleOrthogonalPair	= &hData->forwardAngleOrthogonalPair[maxPointCount];
	hData->pointToLineMap				= &hData->forwardAngleOrthogonalPair[2*maxPointCount];

	hData->cos_f						= (SMALLFRAC *)tsi_AllocMem( mem, 4 * maxPointCount * sizeof( SMALLFRAC ) );
	hData->sin_f						= &hData->cos_f[ maxPointCount ];
	hData->cos_b						= &hData->cos_f[ 2*maxPointCount ];
	hData->sin_b						= &hData->cos_f[ 3*maxPointCount ];

	hData->maxLinks						= maxPointCount + maxPointCount; 
	hData->links						= (tp_LinkType *)tsi_AllocMem( mem, hData->maxLinks * sizeof( tp_LinkType ) );

	if ( hData == NULL || hData->f == NULL || hData->ox == NULL || hData->oy == NULL ||
		 hData->nextPt == NULL || hData->flags == NULL || hData->realX == NULL || hData->forwardAngleOrthogonalPair == NULL ||
		 hData->cos_f == NULL || hData->links == NULL ) {
		if ( hData != NULL ) {
			ag_HintEnd( hData );
			hData = NULL;
		}
		returnCode = -1;
	}

#endif 

	*hintHandle = (ag_HintHandleType)hData;
	return returnCode; 
}



int ag_HintEnd( IN ag_HintHandleType hintHandle )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;
	tsiMemObject *mem;

	if ( hData != NULL ) {
		if ( !ag_IsHinthandle(hintHandle) )
			return -1; 
		mem = hData->mem;

#ifdef ENABLE_ALL_AUTO_HANDG_CODE
		tsi_DeAllocMem( mem, (void*)hData->f );
		tsi_DeAllocMem( mem, (void*)hData->ox );
		tsi_DeAllocMem( mem, (void*)hData->nextPt );
		tsi_DeAllocMem( mem, (void*)hData->flags );
		tsi_DeAllocMem( mem, (void*)hData->realX );
		tsi_DeAllocMem( mem, (void*)hData->forwardAngleOrthogonalPair );
		tsi_DeAllocMem( mem, (void*)hData->cos_f );
		tsi_DeAllocMem( mem, (void*)hData->links );
#endif
		tsi_DeAllocMem( mem, (void*)hData );
	}
	return 0; 
}


int ag_SetScale( IN ag_HintHandleType hintHandle, int32 xPixelsPerEm, int32 yPixelsPerEm, int8 *xWeightIsOne )
{
	register ag_DataType *hData = (ag_DataType *)hintHandle;
	if ( !ag_IsHinthandle(hintHandle) )
		return -1; 

	hData->xPixelsPerEm		= xPixelsPerEm;
	hData->yPixelsPerEm		= yPixelsPerEm;

	return ag_SetUpCvt( hData, true, xWeightIsOne ); 
}

static int CheckMaxPoints(IN ag_HintHandleType hintHandle, IN ag_ElementType *elem)
{
register ag_DataType *hData = (ag_DataType *)hintHandle;
int returnCode = 0;
	if ((elem->ep[elem->contourCount-1] + 1 + numSBPoints) > hData->maxPointCount)
	{
#ifdef ENABLE_ALL_AUTO_HANDG_CODE
	CLIENT_ASSERT (elem->ep[elem->contourCount-1] + 1 == elem->pointCount);
	hData->maxPointCount				= (elem->ep[elem->contourCount-1] + 1 + numSBPoints) + 32;
	tsi_DeAllocMem( hData->mem, (void*)hData->links );
	tsi_DeAllocMem( hData->mem, (void*)hData->cos_f );
	tsi_DeAllocMem( hData->mem, (void*)hData->forwardAngleOrthogonalPair );
	tsi_DeAllocMem( hData->mem, (void*)hData->realX );
	tsi_DeAllocMem( hData->mem, (void*)hData->flags );
	tsi_DeAllocMem( hData->mem, (void*)hData->nextPt );
	tsi_DeAllocMem( hData->mem, (void*)hData->ox );
	tsi_DeAllocMem( hData->mem, (void*)hData->f );

	hData->f 							= (uint8 *)tsi_AllocMem( hData->mem, hData->maxPointCount * sizeof( uint8 ) );
	hData->ox							= (F26Dot6 *)tsi_AllocMem( hData->mem, 2 * hData->maxPointCount * sizeof( F26Dot6 ) );
	hData->oy							= (F26Dot6 *)&hData->ox[hData->maxPointCount];

	hData->nextPt						= (int16 *)tsi_AllocMem( hData->mem, 3 * hData->maxPointCount * sizeof( int16 ) );
	hData->prevPt						= &hData->nextPt[hData->maxPointCount];
	hData->searchPoints					= &hData->nextPt[2 * hData->maxPointCount];

	hData->flags						= (uint16 *)tsi_AllocMem( hData->mem, hData->maxPointCount * sizeof( uint16 ) );

	hData->realX						= (int16 *)tsi_AllocMem( hData->mem, 2 * hData->maxPointCount * sizeof( int16 ) );
	hData->realY						= &hData->realX[hData->maxPointCount];

	hData->forwardAngleOrthogonalPair	= (int16 *)tsi_AllocMem( hData->mem, 3 * hData->maxPointCount * sizeof( int16 ) );
	hData->backwardAngleOrthogonalPair	= &hData->forwardAngleOrthogonalPair[hData->maxPointCount];
	hData->pointToLineMap				= &hData->forwardAngleOrthogonalPair[2*hData->maxPointCount];

	hData->cos_f						= (SMALLFRAC *)tsi_AllocMem( hData->mem, 4 * hData->maxPointCount * sizeof( SMALLFRAC ) );
	hData->sin_f						= &hData->cos_f[ hData->maxPointCount ];
	hData->cos_b						= &hData->cos_f[ 2*hData->maxPointCount ];
	hData->sin_b						= &hData->cos_f[ 3*hData->maxPointCount ];

	hData->maxLinks						= hData->maxPointCount + hData->maxPointCount; 
	hData->links						= (tp_LinkType *)tsi_AllocMem( hData->mem, hData->maxLinks * sizeof( tp_LinkType ) );

	if ( hData == NULL || hData->f == NULL || hData->ox == NULL || hData->oy == NULL ||
		 hData->nextPt == NULL || hData->flags == NULL || hData->realX == NULL || hData->forwardAngleOrthogonalPair == NULL ||
		 hData->cos_f == NULL || hData->links == NULL ) {
		if ( hData != NULL ) {
			ag_HintEnd( hData );

		}
		returnCode = -1;
	}
	
#endif 
	}
	return returnCode; 
}


#endif 


