/*
	$Header: /home/archive/FontFusion/FontFusion/core/shapet.c,v 1.30 2012/01/19 16:44:42 sflynn Exp $

 * shapet.c
 * Font Fusion Copyright (c) 1989-2010 all rights reserved by Bitstream Inc.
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
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_AUTOGRID_HEADER
#include FF_T2K_HEADER
#include FF_SHAPET_HEADER
#include FF_UTIL_HEADER

#ifdef ALGORITHMIC_STYLES


#include FF_TRUETYPE_HEADER



void FF_SetAlgorithmicStyle(sfntClass *sfnt, T2K_AlgStyleDescriptor *StylePtr, int *errCode)
{

	CLIENT_ASSERT( errCode != NULL );
	CLIENT_ASSERT( sfnt != NULL );

	
	if (errCode == NULL)
		return;

	
	if (sfnt == NULL)
	{
		*errCode = T2K_ERR_NULL_MEM;
		return;
	}

	
	FF_SetStyling(sfnt, StylePtr);
}

#ifdef ENABLE_CHECK_CONTOUR_DIRECTION
#define ACTUAL_CLOCKWISE_DIRECTON 0x01
#define ACTUAL_ANTICLOCKWISE_DIRECTION	0x02
#define PROPOSED_CLOCKWISE_DIRECTON 0x04
#define PROPOSED_ANTICLOCKWISE_DIRECTION	0x08
#define PROPOSED_DIRECTION_NOT_DETERMINED   0x10
#define PROPOSED_DIRECTION		0x0C
#define TRUE_CLOCKWISE_DIRECTION (ACTUAL_CLOCKWISE_DIRECTON|PROPOSED_CLOCKWISE_DIRECTON)
#define TRUE_ANTICLOCKWISE_DIRECTION (ACTUAL_ANTICLOCKWISE_DIRECTION|PROPOSED_ANTICLOCKWISE_DIRECTION)
#define NUMBER_OF_REFERENCE_POINTS 4

typedef struct
{
	int16 x;
	int16 y;
} Point;


int8 IsPointInPolygon(const Point **poly, int npoints, int16 xt, int16 yt)
{
	int16 x0,y0;
	int16 x1,y1;
	uint16 crossingCount = 0, i;

	if (npoints < 3)
	{
		return 0; 
	}

     x0 = (*poly + npoints - 1)->x; 
     y0 = (*poly + npoints - 1)->y; 

	 
	for(i = 0 ; i < npoints ; i++)
	{
		x1 = (*poly + i)->x;
		y1 = (*poly + i)->y;

		if( (x0 < xt) && (xt <= x1) )
		{
			

			if ((int32)(xt - x0) * (int32)(y1 - y0) >= (int32)(x1 - x0) * (int32)(yt - y0))
				crossingCount++;
		}
		else if( (x1 < xt) && (xt <= x0) )
		{
			

			if ((int32)(xt - x1) * (int32)(y0 - y1) >= (int32)(x0 - x1) * (int32)(yt - y1))
				crossingCount++;
		}

		x0 = x1;
		y0 = y1;
	}

	
    return (int8)(crossingCount&1); 
}


static void CheckContourDirection(GlyphClass *glyph)
{
	register int16 ctr, m;
	register int16 *oox  = 	glyph->oox;
	register int16 *ooy  = 	glyph->ooy;
	register uint8 *onCurve  = glyph->onCurve;
	int16  *xmin = NULL, *xmax, *ymin, *ymax;
	int16  lxmin, lxmax, lymin, lymax;
	uint16 *ctrStatus,*ctrIndex;
	int16 start, end;
	uint16 right[NUMBER_OF_REFERENCE_POINTS];
	int16 x0 = 0 , y0 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0, xmid = 0, ymid = 0; 
	int16 xRef[NUMBER_OF_REFERENCE_POINTS], yRef[NUMBER_OF_REFERENCE_POINTS];
	int16 chordAbove = 0, hullAbove = 0;
	uint16 dirCount[NUMBER_OF_REFERENCE_POINTS];
	int32 area;
	uint8 firstPass;
	int16 ptA, ptB, ptC;
	int i, k;
	register F26Dot6 *xPtr = glyph->x;
	register F26Dot6 *yPtr = glyph->y;

	int16 flips;
	F26Dot6  tempX, tempY;
	uint8 pointType;

	int16 *ooxApprox, *ooyApprox;
	int16 maxOnCurvePolySize;
	Point *poly = NULL;
	int16 npoints = 0;
	int16 glyphContourCount;

	glyphContourCount = glyph->contourCount;

	
	if(glyphContourCount == 1)
	{
		start = glyph->sp[0];
		end = glyph->ep[0];

		
		x1 = oox[end];
		y1 = ooy[end];
		area = 0;
		for(ptB = start; ptB <= end; ptB++)
		{
			area += (int32)((oox[ptB] - x1)*(ooy[ptB] + y1));
			x1 = oox[ptB];
			y1 = ooy[ptB];
		}
		if(area < 0)
		{	
			flips = (int16)((end - start)>>1);
			flips = (int16)(flips + start);
			start++;
			i = start;
			k = end;

			for ( ; i <= flips; i++, k-- ) {
				
				tempX				= xPtr[i];
				tempY				= yPtr[i];
				pointType			= onCurve[i];

				xPtr[i]		= xPtr[k];
				yPtr[i]		= yPtr[k];
				onCurve[i]		= onCurve[k];

				xPtr[k]			= tempX;
				yPtr[k]			= tempY;
				onCurve[k]		= pointType;
			}			
		}
	
	}
	else 
	{
		int n = glyph->ep[glyphContourCount-1] + 1;
		int16 idx = 0;
		
		
		xmin  = (int16*) tsi_AllocMem( glyph->mem, (6 * glyphContourCount + (n + n)) * sizeof(int16) );
		xmax = (int16*)&xmin[glyphContourCount];
		ymin = (int16*)&xmax[glyphContourCount];
		ymax = (int16*)&ymin[glyphContourCount];
		ctrIndex = (uint16*)&ymax[glyphContourCount];
		ctrStatus = (uint16*)&ctrIndex[glyphContourCount];

		ooxApprox = (int16*)&ctrStatus[glyphContourCount];
		ooyApprox = (int16*)&ooxApprox[n];

		for(idx = 0; idx < n; idx++)
		{
			ooxApprox[idx] = oox[idx];
			ooyApprox[idx] = ooy[idx];
		}

		maxOnCurvePolySize = 0;

		
		for(ctr = 0; ctr < glyphContourCount; ctr++)
		{
			start = glyph->sp[ctr];
			end = glyph->ep[ctr];

			if( (end - start + 1) > maxOnCurvePolySize )
			{
				maxOnCurvePolySize = (int16)(end - start + 1);
			}

			for(ptB = start; ptB <= end; ptB++)
			{
				if(onCurve[ptB])
				{
					ooxApprox[ptB] = oox[ptB];
					ooyApprox[ptB] = ooy[ptB];
				}
				else
				{
					
					ptA = (int16)(ptB - 1);
					if(ptA < start)
						ptA = end;
					ptC = (int16)(ptB + 1);
					if( ptC > end)
						ptC = start;
					if(!onCurve[ptA] && !onCurve[ptC])
					{
						
						ooxApprox[ptB] = (int16)((oox[ptA] + (int16)(oox[ptB] << 1) + (int16)(oox[ptB] << 2) + oox[ptC]  + 7)>>3);
						ooyApprox[ptB] = (int16)((ooy[ptA] + (int16)(ooy[ptB] << 1) + (int16)(ooy[ptB] << 2) + ooy[ptC]  + 7)>>3);
					}
					else if(!onCurve[ptA])
					{
						
						ooxApprox[ptB] = (int16)((oox[ptA] + (int16)oox[ptB] + (int16)(oox[ptB] << 2) + (int16)(oox[ptC]<<1) + 7)>>3);
						ooyApprox[ptB] = (int16)((ooy[ptA] + (int16)ooy[ptB] + (int16)(ooy[ptB] << 2) + (int16)(ooy[ptC]<<1) + 7)>>3);
					}
					else if(!onCurve[ptC])
					{
						
						ooxApprox[ptB] = (int16)(((int16)(oox[ptA]<<1) + oox[ptB] + (int16)(oox[ptB] << 2) + oox[ptC] + 7)>>3);
						ooyApprox[ptB] = (int16)(((int16)(ooy[ptA]<<1) + ooy[ptB] + (int16)(ooy[ptB] << 2) + ooy[ptC] + 7)>>3);
					}
					else
					{
						
						ooxApprox[ptB] = (int16)((oox[ptA] + (oox[ptB]<<1) + oox[ptC] + 3) >> 2);
						ooyApprox[ptB] = (int16)((ooy[ptA] + (ooy[ptB]<<1) + ooy[ptC] + 3) >> 2);
					}
				}
			} 
		} 


		
		for(ctr = 0;ctr < glyphContourCount; ctr++)
		{
			start = glyph->sp[ctr];
			end = glyph->ep[ctr];

			lxmin = start; 
			lxmax = start; 
			lymin = start; 
			lymax = start; 

			for( m = start; m <= end; m++)
			{
				if((ooxApprox[lxmin] > ooxApprox[m]) || ((ooxApprox[lxmin] == ooxApprox[m]) && (ooyApprox[lxmin] > ooyApprox[m])))
					lxmin = m;

				if((ooxApprox[lxmax] < ooxApprox[m]) || ((ooxApprox[lxmax] == ooxApprox[m]) && (ooyApprox[lxmax] > ooyApprox[m])))
					lxmax = m;

				if((ooyApprox[lymin] > ooyApprox[m]) || ((ooyApprox[lymin] == ooyApprox[m]) && (ooxApprox[lymin] < ooxApprox[m])))
					lymin = m;

				if((ooyApprox[lymax] < ooyApprox[m]) || ((ooyApprox[lymax] == ooyApprox[m]) && (ooxApprox[lymax] < ooxApprox[m])))
					lymax = m;
			}
			
			for(m = (int16)(ctr-1); m >= 0; m--)
			{
				int16 m_xmin, m_xmax, m_ymin, m_ymax;

				m_xmin = xmin[m];
				m_xmax = xmax[m];
				m_ymin = ymin[m];
				m_ymax = ymax[m];

				if(	(ooxApprox[lxmin] < ooxApprox[m_xmin]) ||
					(((ooxApprox[lxmin] == ooxApprox[m_xmin]) &&
					((ooxApprox[lxmax] > ooxApprox[m_xmax]) ||
					(ooxApprox[lymin] < ooxApprox[m_ymin]) ||
					(ooxApprox[lymax] > ooxApprox[m_ymax])
					))))

				{
					xmin[m+1] = m_xmin;
					xmax[m+1] = m_xmax;
					ymin[m+1] = m_ymin;
					ymax[m+1] = m_ymax;
					ctrIndex[m+1] = ctrIndex[m];
					ctrStatus[m+1] = ctrStatus[m];

				}
				else
				{
					xmin[m+1] = lxmin;
					xmax[m+1] = lxmax;
					ymin[m+1] = lymin;
					ymax[m+1] = lymax;
					ctrIndex[m+1] = ctr;
					ctrStatus[m+1] = 0;
					break;
				}
			}
			if( m == -1)
			{
				xmin[0] = lxmin;
				xmax[0] = lxmax;
				ymin[0] = lymin;
				ymax[0] = lymax;
				ctrIndex[0] = ctr;
				ctrStatus[0] = 0;
			}

		}
		

		
		ctrStatus[0] =  PROPOSED_CLOCKWISE_DIRECTON;
		ctr = ctrIndex[0];
		area = 0;
		start = glyph->sp[ctr];
		end = glyph->ep[ctr];
		x1 = ooxApprox[end];
		y1 = ooyApprox[end];
		for(ptB = start; ptB <= end; ptB++)
		{
			area += (int32)((ooxApprox[ptB] - x1)*(ooyApprox[ptB] + y1));
			x1 = ooxApprox[ptB];
			y1 = ooyApprox[ptB];
		}
		ctrStatus[0] |= (uint16)(area >=0) ?ACTUAL_CLOCKWISE_DIRECTON:ACTUAL_ANTICLOCKWISE_DIRECTION;

		poly = (Point *) tsi_AllocMem(glyph->mem, (maxOnCurvePolySize) * sizeof(Point));
		CLIENT_MEMSET(poly, 0, (maxOnCurvePolySize) * sizeof(Point));

		
		for(ctr = 1; ctr< glyphContourCount; ctr++)
		{
			for(m = (int16)(ctr-1); m >=0; m-- )
			{
				int16 m_xmin, m_xmax, m_ymin, m_ymax;
				int16 ctr_xmin, ctr_xmax, ctr_ymin, ctr_ymax;

				ctr_xmin = xmin[ctr];
				ctr_xmax = xmax[ctr];
				ctr_ymin = ymin[ctr];
				ctr_ymax = ymax[ctr];

				m_xmin = xmin[m];
				m_xmax = xmax[m];
				m_ymin = ymin[m];
				m_ymax = ymax[m];

				if( (ooxApprox[ctr_xmin] >= ooxApprox[m_xmin]) &&
					(ooxApprox[ctr_xmax] <= ooxApprox[m_xmax]) &&
					(ooyApprox[ctr_ymin] >= ooyApprox[m_ymin]) &&
					(ooyApprox[ctr_ymax] <= ooyApprox[m_ymax]) )
				{
					

					if ( (ooxApprox[ctr_xmax] < ooxApprox[m_xmin]) ||
					     (ooxApprox[ctr_xmin] > ooxApprox[m_xmax]) ||
						 (ooyApprox[ctr_ymax] < ooyApprox[m_ymin]) ||
					     (ooyApprox[ctr_ymin] > ooyApprox[m_ymax]) )
					{
						continue;
					}

					npoints = 0;
					for( k = glyph->sp[ctrIndex[m]]; k <= glyph->ep[ctrIndex[m]]; k++) {
						poly[npoints].x = ooxApprox[k];
						poly[npoints].y = ooyApprox[k];
						npoints++;
					}

					if(
						(! IsPointInPolygon(&poly, npoints, ooxApprox[ctr_xmin], ooyApprox[ctr_xmin])) ||
						(! IsPointInPolygon(&poly, npoints, ooxApprox[ctr_xmax], ooyApprox[ctr_xmax])) ||
						(! IsPointInPolygon(&poly, npoints, ooxApprox[ctr_ymin], ooyApprox[ctr_ymin])) ||
						(! IsPointInPolygon(&poly, npoints, ooxApprox[ctr_ymax], ooyApprox[ctr_ymax])) )
					{
						continue;
					}

					start = glyph->sp[ctrIndex[m]];
					end = glyph->ep[ctrIndex[m]];
					if(end - start < 2)
						continue;
					ptA = end; ptB = start; ptC = (int16)(start + 1);

					if(onCurve[ptB])
					{
						x0 = oox[ptB];
						y0 = ooy[ptB];
					}
					else if(onCurve[ptA])
					{
						x0 = oox[ptA];
						y0 = ooy[ptA];
					}
					else
					{
						x0 = (int16)((oox[ptA] + oox[ptB] +1) >>1);
						y0 = (int16)((ooy[ptA] + ooy[ptB] +1) >>1);
					}

					for(i = 0; i < NUMBER_OF_REFERENCE_POINTS; i++)
					{
						switch(i)
						{
						case 0:
							xRef[i] = ooxApprox[ctr_xmin];
							yRef[i] = ooyApprox[ctr_xmin];
							break;
						case 1:
							xRef[i] = ooxApprox[ctr_xmax];
							yRef[i] = ooyApprox[ctr_xmax];
							break;
						case 2:
							xRef[i] = ooxApprox[ctr_ymin];
							yRef[i] = ooyApprox[ctr_ymin];
							break;
						case 3:
							xRef[i] = ooxApprox[ctr_ymax];
							yRef[i] = ooyApprox[ctr_ymax];
							break;
						} 
					} 

					
					for(i =0; i < NUMBER_OF_REFERENCE_POINTS; i++)
					{
						right[i] = (uint16)(x0 >= xRef[i]);
						dirCount[i] = 0;
					}

					if(onCurve[ptB])
					{
						ptA = ptB;
						ptB = ptC;
						ptC++;
						if(ptC>end)
							ptC = start;
					}

					firstPass = 1;

					
					while( firstPass)
					{
						x1 = oox[ptB];
						y1 = ooy[ptB];

						if(!onCurve[ptB] && !onCurve[ptC])
						{
							x2 = (int16)((oox[ptB] + oox[ptC] + 1) >>1);
							y2 = (int16)((ooy[ptB] + ooy[ptC] + 1) >>1);
						}
						else if(!onCurve[ptB])
						{
							x2 = oox[ptC];
							y2 = ooy[ptC];
						}
						
						 
						if(onCurve[ptB])
						{
							 
							for( i =0; i< NUMBER_OF_REFERENCE_POINTS; i++)
							{
								
								if(!right[i] && (x1 >= xRef[i])) 
								{
									if ((int32)(xRef[i] - x0) * (int32)(y1 - y0) >=
										(int32)(x1 - x0) * (int32)(yRef[i] - y0))
										dirCount[i]++;
									right[i] = (uint16)1;
								}
								else if(right[i] && x1 < xRef[i])
								{
									if ((int32)(xRef[i] - x1) * (int32)(y0 - y1) >=
										(int32)(x0 - x1) * (int32)(yRef[i] - y1))
										dirCount[i]++;

									right[i] = (uint16)0;
								}
							}

												
							ptA = ptB;
							ptB = ptC;
							ptC++;
							if(ptC>end)
								ptC = start;
							x0 = x1;
							y0 = y1;
						}
						else
						{
							for(i = 0; i< NUMBER_OF_REFERENCE_POINTS; i++)
							{
								if( (right[i] && (x2 < xRef[i])) ||
									(!right[i] && (x2 >= xRef[i]))
									)
								{
									

									if(right[i])
									{
										
										for(k = 0; k < 10; k++)
										{
											chordAbove = (int16)((int32)(xRef[i] - x2) * (int32)(y0 - y2) >=
												(int32)(x0 - x2) * (int32)(yRef[i] - y2));

											if(x1 < xRef[i])
												hullAbove = (int16)((int32)(xRef[i] - x1) * (int32)(y0 - y1) >=
												(int32)(x0 - x1) * (int32)(yRef[i] - y1));

											else if( x1 != xRef[i])
												hullAbove = (int16)((int32)(xRef[i] - x2) * (int32)(y1 - y2) >=
												(int32)(x1 - x2) * (int32)(yRef[i] - y2));
											else
												hullAbove = (int16)(y1 > yRef[i]);
											if(chordAbove != hullAbove)
											{
												xmid = (int16)(((x1 << 1) + x0 + x2 + 2) >> 2);
												ymid = (int16)(((y1 << 1) + y0 + y2 + 2) >> 2);
												if(xmid <xRef[i])
												{
													x1 = (int16)((x0 + x1 + 1)>>1);
													y1 = (int16)((y0 + y1 + 1)>>1);
													x2 = xmid;
													y2 = ymid;
												}
												else
												{
													x1 = (int16)((x2 + x1 + 1)>>1);
													y1 = (int16)((y2 + y1 + 1)>>1);
													x0 = xmid;
													y0 = ymid;
												}

											}
											else
											{
												
												if(k > 0)
												{
													if(!onCurve[ptB] && !onCurve[ptC])
													{
														x2 = (int16)((oox[ptB] + oox[ptC] + 1) >>1);
														y2 = (int16)((ooy[ptB] + ooy[ptC] + 1) >>1);
													}
													else if(!onCurve[ptB])
													{
														x2 = oox[ptC];
														y2 = ooy[ptC];
													}

												}
												break;
											}

										}
										right[i] = (uint16)0;


									}
									else
									{
										for(k = 0; k < 10; k++)
										{
											chordAbove = (int16)((int32)(xRef[i] - x0) * (int32)(y2 - y0) >=
												(int32)(x2 - x0) * (int32)(yRef[i] - y0));
											if(x1 < xRef[i])
												hullAbove = (int16)((int32)(xRef[i] - x1) * (int32)(y2 - y1) >=
												(int32)(x2 - x1) * (int32)(yRef[i] - y1));
											else if( x1 != xRef[i])
												hullAbove = (int16)((int32)(xRef[i] - x0) * (int32)(y1 - y0) >=
												(int32)(x1 - x0) * (int32)(yRef[i] - y0));
											else
												hullAbove = (int16)(y1 > yRef[i]);

											if(chordAbove != hullAbove)
											{
												xmid = (int16)(((x1 << 1) + x0 + x2 + 2) >> 2);
												ymid = (int16)(((y1 << 1) + y0 + y2 + 2) >> 2);
												if(xmid <xRef[i])
												{
													x1 = (int16)((x2 + x1 + 1)>>1);
													y1 = (int16)((y2 + y1 + 1)>>1);
													x0 = xmid;
													y0 = ymid;
												}
												else
												{
													x1 = (int16)((x0 + x1 + 1)>>1);
													y1 = (int16)((y0 + y1 + 1)>>1);
													x2 = xmid;
													y2 = ymid;
												}

											}
											else
											{
												
												if(k > 0)
												{
													if(!onCurve[ptB] && !onCurve[ptC])
													{
														x2 = (int16)((oox[ptB] + oox[ptC] + 1) >>1);
														y2 = (int16)((ooy[ptB] + ooy[ptC] + 1) >>1);
													}
													else if(!onCurve[ptB])
													{
														x2 = oox[ptC];
														y2 = ooy[ptC];
													}

												}
												break;
											}

										}
										right[i] = (uint16)1;

									}

									if(chordAbove && hullAbove)
										dirCount[i]++;
									 
									if(hullAbove != chordAbove)
										ctrStatus[ctr] = PROPOSED_DIRECTION_NOT_DETERMINED;
								}

							}
							


							if(onCurve[ptC])
								ptA = ptC;
							else
								ptA = ptB;
							ptB = (int16)(ptA + 1);
							if(ptB > end)
								ptB = start;
							ptC = (int16)(ptB + 1);
							if(ptC > end)
								ptC = start;

							x0 = x2;
							y0 = y2;
						}
						if((onCurve[start] && (ptB == (int16)(start +1))) ||
							(!onCurve[start] && (ptB == (int16)(start))))
							break;
					}
					
					
					if(	dirCount[0]&0x01 ||
						dirCount[1]&0x01 ||
						dirCount[2]&0x01 ||
						dirCount[3]&0x01 )
					{
						
						for(i = 1; i < NUMBER_OF_REFERENCE_POINTS; i++)
						{
							if(!(dirCount[i]& 0x01))
							 break;
						}
						if( i == NUMBER_OF_REFERENCE_POINTS)
						{
							ctrStatus[ctr] = (uint16)((ctrStatus[m]&PROPOSED_CLOCKWISE_DIRECTON)? PROPOSED_ANTICLOCKWISE_DIRECTION:PROPOSED_CLOCKWISE_DIRECTON);
							break;
						}
						else 
						{
							ctrStatus[ctr] = (uint16)(ctrStatus[m]& PROPOSED_DIRECTION);

						}
					}
					else
					{
						
						for( ; m>0; m--)
							if( (ooxApprox[ctr_xmin] >= ooxApprox[xmin[m-1]]) &&
								(ooxApprox[ctr_xmax] <= ooxApprox[xmax[m-1]]) &&
								(ooyApprox[ctr_ymin] >= ooyApprox[ymin[m-1]]) &&
								(ooyApprox[ctr_ymax] <= ooyApprox[ymax[m-1]]) )
							{
								break;
							}
							if(m == 0)
							{
								
								ctrStatus[ctr] = (uint16)(ctrStatus[m] & PROPOSED_DIRECTION);;
								break;
							}
							else 
								continue;
					}



				}
				else if(m == 0)
				{
					ctrStatus[ctr] = PROPOSED_CLOCKWISE_DIRECTON;
				}

			}
			if(!(ctrStatus[ctr] &(PROPOSED_CLOCKWISE_DIRECTON | PROPOSED_ANTICLOCKWISE_DIRECTION)))
				ctrStatus[ctr] = PROPOSED_CLOCKWISE_DIRECTON;

			

			area = 0;
			start = glyph->sp[ctrIndex[ctr]];
			end = glyph->ep[ctrIndex[ctr]];
			x1 = oox[end];
			y1 = ooy[end];
			for(ptB = start; ptB <= end; ptB++)
			{
				area += (int32)((oox[ptB] - x1)*(ooy[ptB] + y1));
				x1 = oox[ptB];
				y1 = ooy[ptB];
			}
			ctrStatus[ctr] |= (uint16)((area >0) ?ACTUAL_CLOCKWISE_DIRECTON:ACTUAL_ANTICLOCKWISE_DIRECTION);
		}
		for(m = 0; m < glyphContourCount; m++)
		{
			start = glyph->sp[ctrIndex[m]];
			end = glyph->ep[ctrIndex[m]];
			if( ((ctrStatus[m] & TRUE_CLOCKWISE_DIRECTION )== TRUE_CLOCKWISE_DIRECTION)||
				((ctrStatus[m] & TRUE_ANTICLOCKWISE_DIRECTION) == TRUE_ANTICLOCKWISE_DIRECTION))
			{
				;
			}
			else
			{
				flips = (int16)((end - start)>>1);
				flips = (int16)(flips + start);
				start++;
				i = start;
				k = end;

				for ( ; i <= flips; i++, k-- ) {
					
					tempX		= xPtr[i];
					tempY		= yPtr[i];
					pointType	= onCurve[i];

					xPtr[i]		= xPtr[k];
					yPtr[i]		= yPtr[k];
					onCurve[i]	= onCurve[k];

					xPtr[k]		= tempX;
					yPtr[k]		= tempY;
					onCurve[k]	= pointType;
				}			
			}
		}
	}

	if(poly)
		tsi_DeAllocMem(glyph->mem, (void*) poly);

	if(xmin)
		tsi_DeAllocMem(glyph->mem, (void*) xmin);
} 

#endif 

void tsi_SHAPET_BOLD_METRICS( register hmtxClass *hmtx, tsiMemObject *mem, int16 UPEM, F16Dot16 params[] )
{
register int	i, limit;
int16			moveX, delta;
F16Dot16		multiplier = params[0];

	UNUSED(mem);

	
	if (hmtx == NULL)
		return;

	moveX = (int16)(UPEM/12);
	moveX = (int16)(util_FixMul( multiplier, moveX ) - moveX);
	delta = (int16)(moveX + moveX);
	limit = (int)hmtx->numberOfHMetrics;

	for ( i = 0; i < limit; i++ )
	{
		hmtx->metrics[i].aw = (uint16)(hmtx->metrics[i].aw + delta);
	}
}



#ifndef ENABLE_POSTHINT_ALGORITHMIC_STYLES
void tsi_SHAPET_BOLD_GLYPH( GlyphClass *glyph, tsiMemObject *mem, int16 fontType, int16 UPEM, F16Dot16 params[] )
{
	register int32	ctr, A, B, C, n;
	register int16	*oox;
	register int16  *ooy;
	int16	xA, xB, xC, yA, yB, yC, orig_xB, orig_yB;
	int16	line1_pt1_x, line1_pt1_y;
	int16	line1_pt2_x, line1_pt2_y;
	int16	line2_pt1_x, line2_pt1_y;
	int16	line2_pt2_x, line2_pt2_y;
	int16	rot1Dx, rot1Dy;
	int16	rot2Dx;
	int16	*x, *y;
	int16	maxMove, moveX = 20;

	F16Dot16 multiplier = params[0];

#ifdef ENABLE_2D_EMBOLD
	int16	rot2Dy;
#endif

#ifdef SOMEDAY
	int16	rot2Dy;
	int16	clockWiseWinding = 1;
#endif

	moveX	= (int16)(UPEM/12);
	moveX	= (int16)(util_FixMul( multiplier, moveX ) - moveX);
	maxMove	= (int16)(moveX + moveX);
	
	oox = glyph->oox;
	ooy = glyph->ooy;

	if ( maxMove < 0 )
		maxMove = (int16)-maxMove;

	if ( glyph->contourCount > 0 && moveX != 0 ) {
#ifdef ENABLE_CHECK_CONTOUR_DIRECTION

	if ((fontType == FONT_TYPE_TT_OR_T2K)
#ifdef ENABLE_PCLETTO
		|| (fontType == FONT_TYPE_PCLETTO)
#endif
#ifdef ENABLE_OTF
		|| (fontType == FONT_TYPE_OTF)
#endif
	) {
		CheckContourDirection( glyph);
	}
#else
	UNUSED(fontType);
#endif 

		n = glyph->ep[glyph->contourCount-1] + 1;
		
		x = (int16*)tsi_AllocMem( mem, (n+n) * sizeof(int16) );
		y = &x[n];
		for ( A = 0; A < n; A++ ) {
			x[A] = oox[A];
			y[A] = ooy[A];
		}

		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			n = glyph->ep[ctr];
			A = n;
			xB = oox[A]; yB = ooy[A];
			B = glyph->sp[ctr];
			orig_xB = oox[B]; orig_yB = ooy[B];
			xC = orig_xB; yC = orig_yB;
			for ( ; B <= n; B++ ) {
				xA = xB; yA = yB;
				xB = xC; yB = yC;

				C = B + 1;
				if ( C > n ) {
					
					xC = orig_xB; yC = orig_yB; 
				} else {
					xC = oox[C]; yC = ooy[C];
				}

				line1_pt1_x = xA;	line1_pt1_y = yA;
				line1_pt2_x = xB;	line1_pt2_y = yB;

				line2_pt1_x = xB;	line2_pt1_y = yB;
				line2_pt2_x = xC;	line2_pt2_y = yC;

				
				rot1Dx = (int16)-(line1_pt2_y - line1_pt1_y);	
				rot1Dy = (int16)(line1_pt2_x - line1_pt1_x);	

				rot2Dx = (int16)-(line2_pt2_y - line2_pt1_y);	
#ifdef ENABLE_2D_EMBOLD
				rot2Dy = (int16)(line2_pt2_x - line2_pt1_x);	
#endif

#ifdef SOMEDAY
				rot2Dy = (int16)(line2_pt2_x - line2_pt1_x);	
				if ( !clockWiseWinding ) {
					rot1Dx = (int16)-rot1Dx;
					rot1Dy = (int16)-rot1Dy;
					rot2Dx = (int16)-rot2Dx;
					rot2Dy = (int16)-rot2Dy;
				}
#endif

				if ( rot1Dx > 0 ) {
					line1_pt1_x = (int16)(line1_pt1_x + moveX);
					line1_pt2_x = (int16)(line1_pt2_x + moveX);
				} else if ( rot1Dx < 0 ) {
					line1_pt1_x = (int16)(line1_pt1_x - moveX);
					line1_pt2_x = (int16)(line1_pt2_x - moveX);
				}

				if ( rot2Dx > 0 ) {
					line2_pt1_x = (int16)(line2_pt1_x + moveX);
					line2_pt2_x = (int16)(line2_pt2_x + moveX);
				} else if ( rot2Dx < 0 ) {
					line2_pt1_x = (int16)(line2_pt1_x - moveX);
					line2_pt2_x = (int16)(line2_pt2_x - moveX);
				}
#ifdef ENABLE_2D_EMBOLD
				if ( rot1Dy > 0 ) {
					line1_pt1_y = (int16)(line1_pt1_y + moveX);
					line1_pt2_y = (int16)(line1_pt2_y + moveX);
				} else if ( rot1Dy < 0 ) {
					line1_pt1_y = (int16)(line1_pt1_y - moveX);
					line1_pt2_y = (int16)(line1_pt2_y - moveX);
				}

				if ( rot2Dy > 0 ) {
					line2_pt1_y = (int16)(line2_pt1_y + moveX);
					line2_pt2_y = (int16)(line2_pt2_y + moveX);
				} else if ( rot2Dy < 0 ) {
					line2_pt1_y = (int16)(line2_pt1_y - moveX);
					line2_pt2_y = (int16)(line2_pt2_y - moveX);
				}

#endif

				if ( (line1_pt2_x == line2_pt1_x)
#ifdef ENABLE_2D_EMBOLD
					&& (line1_pt2_y == line2_pt1_y)
#endif
					) {
					oox[B] = line1_pt2_x;
#ifdef ENABLE_2D_EMBOLD
					ooy[B] = line1_pt2_y; 
#endif
				} else {
					
					util_ComputeIntersection(line1_pt1_x, line1_pt1_y, line1_pt2_x, line1_pt2_y,
											 line2_pt1_x, line2_pt1_y, line2_pt2_x, line2_pt2_y,
											 &oox[B], &ooy[B] );
					{
						int32 dx, dy, abx, aby, dist;

						dx = oox[B] - xB;
						dy = ooy[B] - yB;

						abx = dx > 0 ? dx : -dx;
						aby = dy > 0 ? dy : -dy;
						dist = abx > aby ? abx + (aby>>1) : aby + (abx>>1);
						if ( dist > maxMove ) {
							dx = dx * maxMove / dist;
							dy = dy * maxMove / dist;
							oox[B] = (int16)(xB + dx);
							ooy[B] = (int16)(yB + dy);
						}
					}
				}
				A = B;
			}
		}
		
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			n = glyph->ep[ctr];
			A = n;
			for ( B = glyph->sp[ctr]; B <= n; B++ ) {
				if ( (x[B] - x[A]) * (oox[B] - oox[A])  < 0 ) {
					
					oox[B] = oox[A];
				}
				if ( (y[B] - y[A]) * (ooy[B] - ooy[A])  < 0 ) {
					
					ooy[B] = ooy[A];
				}
				A = B;
			}
		}
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			int32 sum, count;
			n = glyph->ep[ctr];
			A = n;
			sum = oox[A]; count = 1;
			for ( B = glyph->sp[ctr]; B <= n; B++ ) {
				if ( x[B] == x[A] ) {
					sum += oox[B]; count++;
					continue; 
				}
				if ( count > 1 ) {
					sum /= count;
					oox[A] 	= (int16)sum;
					oox[--B] = (int16)sum;
					while( count-- > 2 ) {
						oox[--B] = (int16)sum;
					}
				}
				A = B;
				sum = oox[A]; count = 1;
			}
			if ( count > 1 ) {
				sum /= count;
				oox[A] 	= (int16)sum;
				oox[--B] = (int16)sum;
				while( count-- > 2 ) {
					oox[--B] = (int16)sum;
				}
			}
				
#ifdef ENABLE_2D_EMBOLD
			sum = ooy[A]; count = 1;
			for ( B = glyph->sp[ctr]; B <= n; B++ ) {
				if ( y[B] == y[A] ) {
					sum += ooy[B]; count++;
					continue; 
				}
				if ( count > 1 ) {
					sum /= count;
					ooy[A] 	= (int16)sum;
					ooy[--B] = (int16)sum;
					while( count-- > 2 ) {
						ooy[--B] = (int16)sum;
					}
				}
				A = B;
				sum = ooy[A]; count = 1;
			}
			if ( count > 1 ) {
				sum /= count;
				ooy[A] 	= (int16)sum;
				ooy[--B] = (int16)sum;
				while( count-- > 2 ) {
					ooy[--B] = (int16)sum;
				}
			}
#endif
		}

		tsi_DeAllocMem( mem, (void*)x );
	}

}
#else 
#ifdef ENABLE_CLIP_EMBOLDENING
#define VERTICAL_CLIP 2
#define HORIZONTAL_CLIP 4
#define MAXMOVE_MUL_FOR_CLIPPING 13/20
#endif
void tsi_SHAPET_BOLD_GLYPH(void *t2k, tsiMemObject *mem, int16 fontType, int16 UPEM, F16Dot16 params[] )
{
	T2K * t = (T2K *)(t2k);
	register int32	ctr, ctr1, A, B, C, D, n;

	register F26Dot6	*xPtr;
	register F26Dot6	*yPtr;
	register uint8		*onCurve;

	GlyphClass *glyph;

	F26Dot6		xA, xB, xC, yA, yB, yC, orig_xB, orig_yB;
	F26Dot6		line1_pt1_x = 0, line1_pt1_y = 0;
	F26Dot6		line1_pt2_x = 0, line1_pt2_y = 0;
	F26Dot6		line2_pt1_x = 0, line2_pt1_y = 0;
	F26Dot6		line2_pt2_x = 0, line2_pt2_y = 0;
	F26Dot6		rot1Dx = 0, dx1 = 0, dy1 = 0;
	F26Dot6		rot2Dx = 0, dx2 = 0, dy2 = 0;
	F26Dot6		delta0, delta1;
	F26Dot6		*x, *y;
	uint8		*oc;
	uint16      *sp, *ep;
	F26Dot6		maxMove, moveX;
	int			firstPass;
	int			nOverlappingPts = 0;
	F16Dot16    dist;

#ifdef ENABLE_BASELINE_SHIFT
	F26Dot6		baseLineX = 0, baseLineY = 0;
#endif
	F26Dot6		orgMoveX;
	F16Dot16	multiplier = params[0];
#ifdef ENABLE_CLIP_EMBOLDENING
	uint8		bClip = (uint8) params[1];
	uint8       bTruncate;
#endif

#ifdef ENABLE_2D_EMBOLD
	F16Dot16     slope2 = 0, slope1 = 0; 
	F26Dot6		rot1Dy = 0, rot2Dy = 0;
#endif
	glyph = t->glyph;

	orgMoveX	= (F26Dot6)(UPEM/12);
	orgMoveX	= (F26Dot6)(util_FixMul( multiplier, orgMoveX ) - orgMoveX);
	orgMoveX   = (F26Dot6)util_FixMul(t->xScale.fixedScale, orgMoveX); 
	orgMoveX  &= 0xffffffc0;
	if(orgMoveX == 0)
	{
		orgMoveX = 0x40;
		if(multiplier < ONE16Dot16)
			orgMoveX = -orgMoveX;
	}
	maxMove	= (F26Dot6)(orgMoveX + orgMoveX);
	
	if ( (orgMoveX < 0) && (multiplier > ONE16Dot16) )
		orgMoveX = (F26Dot6)(0x7fff);
	if ( (orgMoveX > 0) && (multiplier < ONE16Dot16) )
		orgMoveX = (F26Dot6)(0xffff);
	
	if (((maxMove < 0) && (multiplier > ONE16Dot16)) ||
		((maxMove > 0) && (multiplier < ONE16Dot16)) )
		maxMove = (F26Dot6)(0x7fff);
	if(maxMove < 0)
		maxMove = -maxMove;
#ifdef ENABLE_CLIP_EMBOLDENING
	if(bClip)
		maxMove = (F26Dot6)(maxMove * MAXMOVE_MUL_FOR_CLIPPING);
#endif
	
	xPtr = glyph->x;
	yPtr = glyph->y;
	onCurve = glyph->onCurve;

#ifdef ENABLE_BASELINE_SHIFT
	if(t->bBaselineShift)
	{
		baseLineX = util_FixMul(orgMoveX,ONE16Dot16);
		baseLineY = util_FixMul(orgMoveX,ONE16Dot16);
	}
#endif
	
	
	if(t->isFlippingTx)
	{
		orgMoveX = (F26Dot6) (-orgMoveX);
	}
	moveX = orgMoveX;
	

	if ( glyph->contourCount > 0 && moveX != 0 ) {
#ifdef ENABLE_CHECK_CONTOUR_DIRECTION

		if ((fontType == FONT_TYPE_TT_OR_T2K)
#ifdef ENABLE_PCLETTO
			|| (fontType == FONT_TYPE_PCLETTO)
#endif
#ifdef ENABLE_OTF
			|| (fontType == FONT_TYPE_OTF)
#endif
		) {
			
			CheckContourDirection(glyph);
		}
#else
		UNUSED(fontType);
#endif 

		n = glyph->ep[glyph->contourCount-1] + 1 + SbPtCount;
		
		x = (F26Dot6*)tsi_AllocMem( mem,((n+n) * sizeof(F26Dot6) ) + (2*glyph->contourCount*sizeof(uint16)) + (n * sizeof(uint8)) );
		y = &x[n];
		sp = (uint16*)&y[n];
		ep = &sp[glyph->contourCount];
		oc = (uint8*)&ep[glyph->contourCount];
		
		
		ctr1 = 0; C = 0; A = 0 ;
		
		for(ctr = 0; ctr < glyph->contourCount;ctr++ )
		{
			sp[ctr1] =(uint16) A;
			D = glyph->ep[ctr];
			B = D;
			C = glyph->sp[ctr];
			
			if(D-C < 2)
			{
				
				continue;
			}
			while(	xPtr[B] == xPtr[C] &&
					yPtr[B] == yPtr[C] )
				  B--;
			for(C = B+1 ; C <= D; C++)
			{
				x[A] = xPtr[C];
				y[A] = yPtr[C];	
				oc[A] = onCurve[C]; 
				A++;
			}
			C = glyph->sp[ctr];
			
			for ( ; C <= B  ; C++ ) 
			{
				x[A] = xPtr[C];
				y[A] = yPtr[C];	
				oc[A] = onCurve[C]; 
				A++;

			}
			ep[ctr1] = (uint16)(A - 1);
			ctr1++;
		}
		glyph->contourCount = (uint16)ctr1;
		
		C = glyph->ep[ctr-1] + 1;
		for ( ; C < n ; A++, C++ ) {
			x[A] = xPtr[C];
			y[A] = yPtr[C];	
			oc[A] = onCurve[C]; 
		}

		
		B = 0;
		D = 0;
#ifdef ENABLE_CLIP_EMBOLDENING
		bTruncate = 0;
#endif
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {

			n = ep[ctr];
			A = n;
			xB = x[A]; yB = y[A];
			B = sp[ctr];
			C = B;
			orig_xB = x[B]; orig_yB = y[B];
			xC = orig_xB; yC = orig_yB;
			
			if( A-B < 2)
			{
				if(ctr > 0)
					glyph->sp[ctr] = glyph->ep[ctr-1];
				glyph->ep[ctr] = glyph->sp[ctr];
				continue;
			}
			while(xB == xC && yB == yC) 
			{
				nOverlappingPts++;
#ifdef ENABLE_CLIP_EMBOLDENING
				if(!oc[B])
					bTruncate = 1;
#endif
				B=A;
				
				xB = x[--A]; yB = y[A];
			}
#ifdef ENABLE_CLIP_EMBOLDENING
			if(!oc[B])
				bTruncate = 1;
#endif
			
			firstPass = 1;
			for ( ; B <= n || firstPass;  ) {
				xA = xB; yA = yB;
				xB = xC; yB = yC;
				
				C = C + 1;
				if ( C > n ) {
					
					xC = orig_xB; yC = orig_yB; 
				} else {

					xC = x[C]; yC = y[C];
				}
#ifdef ENABLE_CLIP_EMBOLDENING
				if(!oc[B])
					bTruncate = 1;
#endif
				while(xB == xC && yB == yC) 
				{
					nOverlappingPts++;
#ifdef ENABLE_CLIP_EMBOLDENING
					if(!oc[C])
						bTruncate = 1;
#endif
					C = C+1;
					xC = x[C]; yC = y[C];
				}
				if(firstPass)
				{
					line1_pt1_x = xA;	line1_pt1_y = yA;
					line1_pt2_x = xB;	line1_pt2_y = yB;
				}

				line2_pt1_x = xB;	line2_pt1_y = yB;
				line2_pt2_x = xC;	line2_pt2_y = yC;

				
				if(firstPass)
				{
					dx1 = (F26Dot6)(line1_pt2_x - line1_pt1_x);
					dy1 = (F26Dot6)(line1_pt2_y - line1_pt1_y);	
					rot1Dx = -dy1;  
#ifdef ENABLE_2D_EMBOLD
					rot1Dy =  dx1; 	
					if(dx1 != 0)
						slope2 = util_FixDiv(dy1,dx1);
					else if (dx1 == 0 && dy1 < 0)
					{
						slope2 = -0x7fffffff;
					}
					else
					{
						slope2 = 0x7fffffff;
					}
#endif
				}

				dx2 = (F26Dot6)(line2_pt2_x - line2_pt1_x);	
				dy2 = (F26Dot6)(line2_pt2_y - line2_pt1_y);	
				rot2Dx =  -dy2; 
#ifdef ENABLE_2D_EMBOLD
				rot2Dy = dx2; 
#endif


				if(firstPass)
				{
#ifdef ENABLE_2D_EMBOLD
					if(rot1Dx != 0 && rot1Dy != 0)
					{
						dist = util_EuclidianDistance(rot1Dx, rot1Dy);
						if(dist > 0)
						{
							rot1Dx = util_FixMul(util_FixDiv(rot1Dx,dist),moveX);
							rot1Dy = util_FixMul(util_FixDiv(rot1Dy,dist),moveX);
						}
					}
					else
#endif
					{
						 
						if(rot1Dx > 0)
							rot1Dx = moveX;
						else if(rot1Dx < 0)
							rot1Dx = -moveX;
#ifdef ENABLE_2D_EMBOLD
						else if(rot1Dy > 0)
							rot1Dy = moveX;
						else if(rot1Dy < 0)
							rot1Dy = -moveX;
#endif
					}

					line1_pt1_x = (F26Dot6)(line1_pt1_x + rot1Dx);
					line1_pt2_x = (F26Dot6)(line1_pt2_x + rot1Dx);
#ifdef ENABLE_2D_EMBOLD
					line1_pt1_y = (F26Dot6)(line1_pt1_y + rot1Dy);
					line1_pt2_y = (F26Dot6)(line1_pt2_y + rot1Dy);
#endif
					firstPass = 0;
				}
#ifdef ENABLE_2D_EMBOLD
				if(rot2Dx != 0 && rot2Dy != 0)
				{
					dist = util_EuclidianDistance(rot2Dx, rot2Dy);
					if(dist>0)
					{
						rot2Dx = util_FixMul(util_FixDiv(rot2Dx,dist),moveX);
						rot2Dy = util_FixMul(util_FixDiv(rot2Dy,dist),moveX);
					}
				}
				else
#endif
				{
					 
					if(rot2Dx > 0)
						rot2Dx = moveX;
					else if(rot2Dx < 0)
						rot2Dx = -moveX;
#ifdef ENABLE_2D_EMBOLD
					else if(rot2Dy > 0)
						rot2Dy = moveX;
					else if(rot2Dy < 0)
						rot2Dy = -moveX;
#endif

				}
				line2_pt1_x = (F26Dot6)(line2_pt1_x + rot2Dx);
				line2_pt2_x = (F26Dot6)(line2_pt2_x + rot2Dx);
#ifdef ENABLE_2D_EMBOLD
				line2_pt1_y = (F26Dot6)(line2_pt1_y + rot2Dy);
				line2_pt2_y = (F26Dot6)(line2_pt2_y + rot2Dy);
#endif
				if ( (line1_pt2_x == line2_pt1_x)
#ifdef ENABLE_2D_EMBOLD
					&& (line1_pt2_y == line2_pt1_y)
#endif
					) {
						xPtr[D] = line1_pt2_x ;
						
						yPtr[D] = line1_pt2_y ;
						onCurve[D] = oc[B];
						D++;					 
				}
				else 
				{
#ifdef ENABLE_2D_EMBOLD
					
					slope1 = slope2;
					if(dx2 != 0)
						slope2 = util_FixDiv(dy2,dx2);
					else if (dx2 == 0 && dy2 < 0)
					{
						slope2 = -0x7fffffff;
					}
					else
					{
						slope2 = 0x7fffffff;
					}
					
					if(slope2 - slope1 > -(ONE16Dot16>>1)  && slope2 - slope1 < (ONE16Dot16 >>1))
					{
						xPtr[D] = (line1_pt2_x + line2_pt1_x)>>1 ; 
						yPtr[D] = (line1_pt2_y + line2_pt1_y)>>1 ; 
						onCurve[D] = oc[B];
						D++;
						
					}
					else
#endif
					{
						
						util_ComputeIntersection26Dot6(line1_pt1_x, line1_pt1_y, line1_pt2_x, line1_pt2_y,
												 line2_pt1_x, line2_pt1_y, line2_pt2_x, line2_pt2_y,
												 &xPtr[D], &yPtr[D] );
						{
							F26Dot6 dx, dy, abx, aby;

							dx = xPtr[D] - xB;
							dy = yPtr[D] - yB;

							abx = dx > 0 ? dx : -dx;
							aby = dy > 0 ? dy : -dy;
							
							dist = util_EuclidianDistance( abx , aby  );
							if(dist > maxMove) {
#ifdef ENABLE_CLIP_EMBOLDENING
								if( !bClip  || bTruncate )
#endif
								{
									
									dx = util_FixDiv(util_FixMul26Dot6(dx , maxMove), dist)>>10;
									
									
									dy = util_FixDiv(util_FixMul26Dot6(dy , maxMove), dist)>>10;
									
									xPtr[D] = (F26Dot6)(xB + dx);
									yPtr[D] = (F26Dot6)(yB + dy);
									onCurve[D] = oc[B];
									D++;
#ifdef ENABLE_CLIP_EMBOLDENING
									bTruncate = 0;
#endif
								}
#ifdef ENABLE_CLIP_EMBOLDENING
								else if(abx >= aby)
								{
									dx = util_FixDiv(util_FixMul26Dot6(dx , maxMove), dist)>>10;
									xPtr[D] = xB + dx;

									
									yPtr[D] = 0;
									
									if( rot1Dy && 
										((slope1 > (ONE16Dot16>>3))&& (slope1 < (ONE16Dot16<<3))|| 
										 (slope1 < -(ONE16Dot16>>3))&& (slope1 > -(ONE16Dot16<<3))))
										yPtr[D] = (util_FixDiv(util_FixMul26Dot6(-rot1Dx , xPtr[D] - line1_pt2_x), rot1Dy)>>10);
									yPtr[D] += line1_pt2_y;

									onCurve[D] = (uint8)(oc[B] | VERTICAL_CLIP);
									D++;

									xPtr[D] = xB + dx;
									yPtr[D] = 0;
									if(rot2Dy &&
										((slope2 > (ONE16Dot16>>3))&& (slope2 < (ONE16Dot16<<3))|| 
										 (slope2 < -(ONE16Dot16>>3))&& (slope2 > -(ONE16Dot16<<3))))
										yPtr[D] = (util_FixDiv(util_FixMul26Dot6(rot2Dx , xPtr[D] - line2_pt1_x), -rot2Dy)>>10);
									yPtr[D] += line2_pt1_y ;

									onCurve[D] = (uint8)(oc[B] | VERTICAL_CLIP);
									D++;
								}
								else
								{
									dy = util_FixDiv(util_FixMul26Dot6(dy , maxMove), dist)>>10;
									yPtr[D] = yB + dy;
									xPtr[D] = 0;
									if(rot1Dx &&
										((slope1 > (ONE16Dot16>>3))&& (slope1 < (ONE16Dot16<<3))|| 
										 (slope1 < -(ONE16Dot16>>3))&& (slope1 > -(ONE16Dot16<<3))))
										xPtr[D] = (util_FixDiv(util_FixMul26Dot6(rot1Dy , yPtr[D] - line1_pt2_y), -rot1Dx)>>10);
									xPtr[D] += line1_pt2_x;

									onCurve[D] = (uint8)(oc[B] | HORIZONTAL_CLIP);
									D++;

									yPtr[D] = yB + dy;
									xPtr[D] = 0;
									if(rot2Dx &&
										((slope2 > (ONE16Dot16>>3))&& (slope2 < (ONE16Dot16<<3))|| 
										 (slope2 < -(ONE16Dot16>>3))&& (slope2 > -(ONE16Dot16<<3))))
										xPtr[D] = (util_FixDiv(util_FixMul26Dot6(-rot2Dy , yPtr[D] - line2_pt1_y), rot2Dx)>>10);
									xPtr[D] += line2_pt1_x ;

									onCurve[D] = (uint8)(oc[B] | HORIZONTAL_CLIP);
									D++;

								}
#endif


							}
							else
							{
								
								onCurve[D] = oc[B];
								D++;
							}
						}
					}
				}
				while(nOverlappingPts)
				{
					B++;
					if(B > ep[ctr])
						B = sp[ctr];
					xPtr[D] = xPtr[D-1];
					yPtr[D] = yPtr[D-1];
					onCurve[D] = oc[B];
					D++;
					nOverlappingPts--;					
				}

				A = B;
				B = C;
				 
				line1_pt1_x = line2_pt1_x;
				line1_pt2_x = line2_pt2_x;
				line1_pt1_y = line2_pt1_y;
				line1_pt2_y = line2_pt2_y;
				rot1Dx = rot2Dx;
#ifdef ENABLE_2D_EMBOLD
				rot1Dy = rot2Dy;
#endif
#ifdef DEBUG_EMBOLD_POINTS
				printf("xPtr[%4d] = %4d, yPtr[%4d] = %4d org_xPtr[%4d] = %4d org_yPtr[%4d] = %d",B, xPtr[B], B, yPtr[B], B, x[B], B, y[B]);
#endif
#ifdef ENABLE_CLIP_EMBOLDENING
				
				
				if(bClip && (D >= glyph->pointCountMax - 2))
				{
					glyph_IncreasePointMemory(glyph);
					xPtr = glyph->x;
					yPtr = glyph->y;
					onCurve = glyph->onCurve;
				}
#endif
			}
			
			if(ctr > 0)
				glyph->sp[ctr] = (int16)(glyph->ep[ctr-1]+1);

			glyph->ep[ctr] = (int16)(D-1);
		}
		glyph->pointCount = (int16)D;

		
		B = ep[ctr-1] +1;
		for(A = 0; A < SbPtCount; A++)
		{
			xPtr[D] = x[B];
			yPtr[D] = y[B];
			onCurve[D] = oc[B];
			B++; D++;
		}

		CLIENT_ASSERT(glyph->pointCount <= glyph->pointCountMax);
		
		
		
		
		D = 0;
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			n = glyph->ep[ctr];
			A = n;
			D = sp[ctr];
			C = ep[ctr];
			for ( B = glyph->sp[ctr]; B <= n; B++,D++ ) {
				delta0 = x[D] - x[C];
				delta1 = xPtr[B] - xPtr[A];
				if((delta0 < 0 && delta1 > 0)|| (delta0 > 0 && delta1 < 0))
				{
					xPtr[B] = xPtr[A];
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && (onCurve[B]&VERTICAL_CLIP))
						xPtr[B+1] = xPtr[B];
#endif
				}
				delta0 = y[D] - y[C];
				delta1 = yPtr[B] - yPtr[A];
				if((delta0 < 0 && delta1 >0)|| (delta0 > 0 && delta1 < 0))
				{
					yPtr[B] = yPtr[A];
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && (onCurve[B]&HORIZONTAL_CLIP))
						yPtr[B+1] = yPtr[B];
#endif
				}
#ifdef ENABLE_CLIP_EMBOLDENING
				if(bClip && (onCurve[B]& (HORIZONTAL_CLIP | VERTICAL_CLIP)))
				{
					B++;
				}
#endif
						
				A = B;
				C = D;
			}
		}
		
		
		D = 0;
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			F26Dot6 sum;
			int32 count;
			int32 saveB;
			n = glyph->ep[ctr];
			A = n;
			D = sp[ctr];
			C = ep[ctr];
			sum = 0; count = 0;
			
			while( x[C] == x[D])
			{
#ifdef ENABLE_CLIP_EMBOLDENING
				if(bClip && (onCurve[A] & VERTICAL_CLIP))
				{
					sum += xPtr[A]; count++;
					A--;
					n--;
				}
#endif
				sum += xPtr[A]; count++;
				A--;
				n--;
				
				C--;
			}
			C = ep[ctr];
			B = glyph->sp[ctr];
			
			if(count > 0)
			{
				while(x[C] == x[D])
				{
#ifdef ENABLE_CLIP_EMBOLDENING
					
					if(bClip && (onCurve[B]& VERTICAL_CLIP))
					{
						sum += xPtr[B]; count++;
						B++;
					}
#endif
					sum += xPtr[B]; count++;
					B++;
					
					C = D;
					D++;
				}

				sum /= count;
				A++;
				
				while(A <= glyph->ep[ctr])
				{
					xPtr[A] 	= (F26Dot6)sum;
					A++;
				}
				
				A = glyph->sp[ctr];
				
				while( A < B)
				{
					xPtr[A] 	= (F26Dot6)sum;
					A++;
				}
#ifdef ENABLE_CLIP_EMBOLDENING
				if(	bClip && ((onCurve[B]& HORIZONTAL_CLIP) &&
					(onCurve[B-1] & HORIZONTAL_CLIP)))
					B++;
#endif
				A = B-1;
				
				
			}
			sum = yPtr[A]; count = 1;
			
			for ( ; B <= n; B++, D++ ) {
				if ( x[C] == x[D]) {
					sum += xPtr[B]; count++;
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && (onCurve[B]& VERTICAL_CLIP))
					{
						B++;
						sum += xPtr[B]; count++;
					}				
#endif
				}
				else
				{
					if ( count > 1 ) {
						saveB = B;
						sum /= count;
						xPtr[A] 	= (F26Dot6)sum;
						xPtr[--B] = (F26Dot6)sum;
#ifdef ENABLE_CLIP_EMBOLDENING
						if(bClip && (onCurve[B]& HORIZONTAL_CLIP))
						{
							saveB++;
						}
#endif
						while( count-- > 2 ) {
							xPtr[--B] = (F26Dot6)sum;
						}

						B = saveB;

					}

					C = D;
#ifdef ENABLE_CLIP_EMBOLDENING

					if( bClip && ((onCurve[B] & (HORIZONTAL_CLIP)) && 
						(onCurve[B+1] & (HORIZONTAL_CLIP))))
					{
						B++;
						A = B;
						sum = xPtr[A]; count = 1;
					}
					else if(bClip && ( (onCurve[B] & (VERTICAL_CLIP)) && 
						(onCurve[B+1] & (VERTICAL_CLIP))))
					{
						A = B;
						sum = xPtr[A]<<1; count = 2;
						B++;
					}
					else
#endif
					{
						A = B;
						sum = xPtr[A]; count = 1;
					}

				}
			}
			if ( count > 1 ) {
				sum /= count;
				xPtr[A] 	= (F26Dot6)sum;
				xPtr[--B] = (F26Dot6)sum;
				while( count-- > 2 ) {
					xPtr[--B] = (F26Dot6)sum;
				}
			}

#ifdef ENABLE_2D_EMBOLD
			n = glyph->ep[ctr];
			A = n;
			D = sp[ctr];
			C = ep[ctr];
			sum = 0; count = 0;

			while( y[C] == y[D])
			{
#ifdef ENABLE_CLIP_EMBOLDENING
				if(bClip && (onCurve[A] & HORIZONTAL_CLIP))
				{
					sum += yPtr[A]; count++;
					A--;
					n--;
				}
#endif
				sum += yPtr[A]; count++;
				A--;
				n--;

				C--;
			}
			C = ep[ctr];
			B = glyph->sp[ctr];
			if(count > 0)
			{
				while(y[C] == y[D])
				{
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && (onCurve[B]& HORIZONTAL_CLIP))
					{
						sum += yPtr[B]; count++;
						B++;
					}
#endif
					sum += yPtr[B]; count++;
					B++;

					C = D;
					D++;
				}

				sum /= count;
				A++;
				while(A <= glyph->ep[ctr])
				{
					yPtr[A] 	= (F26Dot6)sum;
					A++;
				}

				A = glyph->sp[ctr];

				while( A < B)
				{
					yPtr[A] 	= (F26Dot6)sum;
					A++;
				}
#ifdef ENABLE_CLIP_EMBOLDENING
				if(bClip && ((onCurve[B]& VERTICAL_CLIP) &&
					(onCurve[B-1] & VERTICAL_CLIP)))
					B++;
#endif
				A = B-1;
				
				
			}
			sum = yPtr[A]; count = 1;
		
			for ( ; B <= n; B++, D++ ) {
				if ( y[C] == y[D]) {
					sum += yPtr[B]; count++;
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && (onCurve[B]& HORIZONTAL_CLIP))
					{
						B++;
						sum += yPtr[B]; count++;
					}					
#endif
				}
				else
				{
					if ( count > 1 ) {
						saveB = B;
						sum /= count;
						yPtr[A] 	= (F26Dot6)sum;
						yPtr[--B] = (F26Dot6)sum;
#ifdef ENABLE_CLIP_EMBOLDENING
						if(bClip && (onCurve[B]& VERTICAL_CLIP))
						{
							saveB++;
						}
#endif
						while( count-- > 2 ) {
							yPtr[--B] = (F26Dot6)sum;
						}
						B = saveB;
					}

					C = D;
#ifdef ENABLE_CLIP_EMBOLDENING
					if(bClip && ( (onCurve[B] & (VERTICAL_CLIP)) && 
						(onCurve[B+1] & (VERTICAL_CLIP))))
					{
						B++;
						A = B;
						sum = yPtr[A]; count = 1;
					}
					else if(bClip && ( (onCurve[B] & (HORIZONTAL_CLIP)) && 
						(onCurve[B+1] & (HORIZONTAL_CLIP))))
					{
						A = B;
						sum = yPtr[A]<<1; count = 2;
						B++;
					}
					else
#endif
					{
						A = B;
						sum = yPtr[A]; count = 1;
					}

				}
			}
			if ( count > 1 ) {
				sum /= count;
				yPtr[A] 	= (F26Dot6)sum;
				yPtr[--B] = (F26Dot6)sum;
				while( count-- > 2 ) {
					yPtr[--B] = (F26Dot6)sum;
				}
			}
#endif

		}

#ifdef ENABLE_2D_EMBOLD
#ifdef ENABLE_BASELINE_SHIFT

		if(t->bBaselineShift)
		{
			F16Dot16 dx0, dy0;
			
			dx0 = t->t10;
			dy0 = -t->t00;

			
			if(dx0 > 0 && dy0 > 0)
			{
				baseLineX = -baseLineX;
				baseLineY = -baseLineY;
			}
			else if(dx0 < 0 && dy0 > 0)
			{
				baseLineY = -baseLineY;
			}
			else if(dx0 > 0 && dy0 < 0)
			{
				baseLineX = -baseLineX;
			}
			else if(dy0 == 0 )
			{
				baseLineY = 0;
				if(dx0 > 0)
					baseLineX = -baseLineX;
				
			}
			else if(dx0 == 0)
			{
				baseLineX = 0;
				if(dy0 > 0)
					baseLineY = -baseLineY;
			}

			if(t->isFlippingTx)
			{
				baseLineX = - baseLineX;
				baseLineY = - baseLineY;
			}

			
			if(baseLineX)
			{
				for( B= 0; B < glyph->pointCount; B++)
				{
					xPtr[B] += baseLineX;
				}
			}
			if(baseLineY)
			{
				for( B= 0; B < glyph->pointCount; B++)
				{
					yPtr[B] += baseLineY;
				}
			}

		}
#endif
#endif

		tsi_DeAllocMem( mem, (void*)x );
	}
}
#endif 


#endif 


#ifdef SOMEDAY

SHAPETClass *tsi_NewSHAPETClass( tsiMemObject *mem )
{

register SHAPETClass *t = (SHAPETClass *)tsi_AllocMem( mem, sizeof( SHAPETClass ) );

	t->mem = mem;
	return t; 
}


void tsi_DeleteSHAPETClass( SHAPETClass *t )
{
	if ( t != NULL ) {
		
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#endif



