/*
 * LLWidget.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMWidget.cpp,v 1.8 2012/02/29 07:23:30 mgupta Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu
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

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 

#ifdef ENABLE_LLM_WIDGET_SUPPORT

#include LLM_LLMANAGER_HEADER
#include LLM_WIDGET_HEADER

#define COMMAND (T2K_SCAN_CONVERT | T2K_CODE_IS_GINDEX | T2K_GRID_FIT | T2K_USE_FRAC_PEN)


static void setTextCurveData(LLMTextOnPath * textData,LLMWidget * widget);
static void attachTextOnCurve();
static void deleteTextOnCurve();
static void paintTextOnCurve(LLMWidget *);

#ifdef ENABLE_LOWLEVEL_ACCESS
static void drawCurve(LLMCurvePoint * pointArr,uint16 arrLen,char * str,LLMWidget * widget);

static LLMCurvePoint findMidPoint2ndDegree(LLMCurvePoint P0,LLMCurvePoint P1,LLMCurvePoint P2,LLMCurvePoint oldPoint,
									int reqDist,LLMCurvePoint * offCurve,F16Dot16 * slope,uint8 * endFlag);

static void layoutCharOnCurve (LLMUnicode unicode, LLMGlyphMetrics *metrics, TextCurveData fData, T2K * scaler
						, int8 fracX, int8 fracY INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv));

static void renderCharOnCurve(uint16 x, uint16 y, LLMUnicode unicode, TextCurveData fData, T2K * scaler,LLManager * llManager
					   , int8 fracX, int8 fracY);

static uint8 getControlPoints(LLMCurvePoint * pointArr,int numPoints,LLMCurvePoint *p0,LLMCurvePoint *p1,
					 LLMCurvePoint *p2,uint8 * prevIndex);
#endif 



static const WidgetMethodArray methodArray[] = 
{
	{NULL, NULL, &paintTextOnCurve}
};


void * LLManager::createLLMWidget(LLMWidgetType widgetType,LLMRect rect)
{
	LLMWidgetStruct * widgetNode = NULL;
	if(this->widgetHead == NULL)
	{
		widgetNode = (LLMWidgetStruct *)LLMADDNODEL(&this->widgetHead,&this->widgetTail,this->widgetMemMan);
	}
	else
	{
		widgetNode = (LLMWidgetStruct *)LLMADDAFTERNODEL(this->widgetTail,&this->widgetHead,&this->widgetTail,
			                                             NULL,NULL,this->widgetMemMan);
	}

	widgetNode->widgetData.rect = rect;
	widgetNode->widgetData.type = widgetType;
	widgetNode->widgetData.llManager = this;

	if(widgetType == LLMTextWidget)
	{
		widgetNode->widgetData.paint = methodArray[widgetNode->widgetData.type].paintWidget;
	}

	return (void *)widgetNode;
}

void LLManager::deleteLLMWidget(void * widget)
{
	LLMWidgetStruct * wNode = (LLMWidgetStruct *)widget;

	
	if(methodArray[wNode->widgetData.type].deleteWidget != NULL)
	{
		(*wNode->widgetData.deleteWidget)();
	}

	LLMDELETENODEL(wNode, &this->widgetHead, &this->widgetTail, NULL, NULL, this->widgetMemMan);
}

void LLManager::setLLMWidget(void * widget,LLMWidgetType widgetType,void * widgetData)
{
	if(widgetType == LLMTextWidget)
	{
		setTextCurveData( ((LLMTextOnPath *)widgetData) , (LLMWidget *)(&((LLMWidgetStruct *)widget)->widgetData) );
	}
}



static void setTextCurveData(LLMTextOnPath * fontData,LLMWidget * widget)
{
	widget->tCurve = fontData;

	if(widget->tCurve->fontData.fontSize == 0)
	{
		widget->tCurve->fontData.fontSize = (LLM_FONTSIZE_TYPE)(LLM_SET_FROM_INT_FONTSIZE(20));
	}

	if(widget->tCurve->fontData.fontIndex == 0)
	{
#ifdef ENABLE_SCRIPT_TO_FONT_MAP
		widget->tCurve->fontData.fontIndex = (uint16)widget->llManager->getDefaultScriptFont();
#else
		widget->tCurve->fontData.fontIndex = (uint16)widget->llManager->getCurFont();
#endif 
	}
}

static void paintTextOnCurve(LLMWidget * widget)
{
	if((widget->type == LLMTextWidget) && ( widget->tCurve != NULL))
	{
		LLMTextOnPath * tCurve = widget->tCurve;
		drawCurve(tCurve->pointArr,tCurve->arrLen,tCurve->text, widget);
	}
}

static void drawCurve(LLMCurvePoint * pointArr,uint16 arrLen,char * str,LLMWidget * widget)
{
#ifndef ENABLE_LOWLEVEL_ACCESS
	UNUSED(pointArr);
	UNUSED(arrLen);
	UNUSED(str);
	UNUSED(widget);

	
	return;	
#else 
	int i = 0;
	LLMGlyphMetrics glyphMetrics = {0};
	int strLen = (int)CLIENT_STRLEN(str);

	int8 fracX = 0;
	int8 fracY = 0;
	uint8 endFlag = 0;

	TextCurveData fData = widget->tCurve->fontData;
	int fontIndex = fData.fontIndex;
	LLM_FONTSIZE_TYPE fontSize = fData.fontSize;

	T2K * scaler = NULL;
	sfntClass * font = NULL;
	T2K_TRANS_MATRIX transMat;

	F16Dot16 curX = 0;
	F16Dot16 curY = 0;
	F16Dot16 nextX = 0;
	F16Dot16 nextY = 0;

	F16Dot16 slope = 0;
	F16Dot16 sinVal = 0;
	F16Dot16 cosVal = 0;

	uint16 x = 0;
	uint16 y = 0;
	LLMGid gID = 0;
	uint8 newCurve = 0;

	F16Dot16 t = 0;
	F16Dot16 vectorDist = 0;
	F16Dot16 aX = 0;
	F16Dot16 bX = 0;
	F16Dot16 cX = 0;
	F16Dot16 aY = 0;
	F16Dot16 bY = 0;
	F16Dot16 cY = 0;
	F16Dot16 currentDist = 0;

	
	F16Dot16 tempCal_1 = 0;
	F16Dot16 tempCal_2 = 0;

	LLMCurvePoint P0 = {0};
	LLMCurvePoint P1 = {0};
	LLMCurvePoint P2 = {0};
	LLMCurvePoint currPt = {0};
	LLMCurvePoint nextPt = {0};

	
	LLMCurvePoint offCurve = {0};
#ifdef TANGENT_WAY
	int aw = 0;
#endif

	uint8 isEnd = 0;
	uint8 prevIndex = 0;

	scaler = widget->llManager->getFontInstScaler(fontIndex);
	font   = widget->llManager->getFontInstSfntClass(fontIndex);	

	curX = pointArr[0].xCo;
	curY = pointArr[0].yCo;
	currPt = pointArr[0];
	nextPt = currPt;

	
	if(arrLen == 1)
	{
		return;
	}

	while( (isEnd & 0x01) != 0x01)
	{
		if(i >= strLen)
		{
			i = 0;
		}

		isEnd = getControlPoints(pointArr,arrLen,&P0,&P1,&P2,&prevIndex);
		slope = 0;
		if( (P0.xCo - P1.xCo) != 0)
		{
			slope = util_FixDiv( (P0.yCo - P1.yCo), (P0.xCo - P1.xCo));
		}
		curX = P0.xCo;
		curY = P0.yCo;
		newCurve = 0;

		if((isEnd & 0x02) != 0x02)
		{
			aX = P0.xCo + P2.xCo - (P1.xCo << 1);
			bX = ((P1.xCo - P0.xCo) << 1);
			cX = P0.xCo;

			aY = P0.yCo + P2.yCo - (P1.yCo << 1);
			bY = ((P1.yCo - P0.yCo) << 1);
			cY = P0.yCo;

			t = 0;
		}

#ifdef TANGENT_WAY
		offCurve = P1;
#endif
		currPt = P0;
		nextPt = currPt;

		for(;;)
		{
NEW_CURVE:
			if(i >= strLen)
			{
				i = 0;
			}
#ifndef TANGENT_WAY
			transMat.t00 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(fontSize);
			transMat.t01 = 0;
			transMat.t10 = 0;
			transMat.t11 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(fontSize);
			T2K_NewTransformation( scaler, TRUE, fData.xRes , fData.yRes, &transMat, 0, &fData.errCode );
			ZERO_ERROR_ASSERT(fData.errCode, (widget->llManager->getEnvStatus()));

			gID = (LLMGid)GetSfntClassGlyphIndex(font,str[i]);
			T2K_RenderGlyph(scaler,gID,0,0,this->greyScaleLevel,this->command,&this->errCode);

			nextPt = this->findMidPoint2ndDegree(P0,P1,P2,currPt,(scaler->xAdvanceWidth16Dot16 >> 16),&offCurve,&slope);

			if((nextPt.xCo != currPt.xCo) || (nextPt.yCo != currPt.yCo))
			{
				nextX = nextPt.xCo;
				nextY = nextPt.yCo;
				currPt = nextPt;
			}
			else
			{
				break;
			}

			slope = (nextY - curY)/(nextX - curX);
			angle = atan(slope);

			sinVal = sin(angle);
			cosVal = cos(angle);

			transMat.t00 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)),(F16Dot16)(ONE16Dot16 *  cosVal));
			transMat.t01 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)),(F16Dot16)(ONE16Dot16 *  sinVal));
			transMat.t10 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)),(F16Dot16)(ONE16Dot16 * -sinVal));
			transMat.t11 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)),(F16Dot16)(ONE16Dot16 *  cosVal));
			
			T2K_NewTransformation( scaler, TRUE, fData.xRes , fData.yRes, &transMat, 0, &fData.errCode );
			ZERO_ERROR_ASSERT(fData.errCode, (widget->llManager->getEnvStatus()));

			layoutCharOnCurve(gID, &glyphMetrics,fData,scaler INCLUDE_ARG_GRACEFULLY(widget->llManager->getEnvStatus()));
			x = (uint16)(curX + 0.5 + glyphMetrics.leftSideBearing);
			y = (uint16)(curY + 0.5 - glyphMetrics.ascent);
			renderCharOnCurve( x, y, gID,fData,scaler,widget->llManager);
			i++;

			curX = nextX;
			curY = nextY;
#else

			gID = (LLMGid)GetSfntClassGlyphIndex(font,str[i]);

			if((isEnd & 0x02) != 0x02)
			{
				transMat.t00 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(fontSize);
				transMat.t01 = 0;
				transMat.t10 = 0;
				transMat.t11 = (F16Dot16)LLM_GET_FIXED_FONTSIZE(fontSize);
				T2K_NewTransformation( scaler, TRUE, fData.xRes , fData.yRes, &transMat, 0, &fData.errCode );
				ZERO_ERROR_ASSERT(fData.errCode, (widget->llManager->getEnvStatus()));

				fracX = GET_FRAC_PART(curX);
				fracY = GET_FRAC_PART(curY);

				T2K_PurgeMemory( scaler, 1, &fData.errCode );
				T2K_RenderGlyph(scaler,gID, fracX, fracY, fData.greyScaleLevel,COMMAND,&fData.errCode);
				aw = (int)(scaler->xAdvanceWidth16Dot16 >> 16);

				nextPt = findMidPoint2ndDegree(P0,P1,P2,currPt,aw,&offCurve,&slope,&endFlag);
				if((nextPt.xCo != currPt.xCo) || (nextPt.yCo != currPt.yCo))
				{
					nextX = nextPt.xCo;
					nextY = nextPt.yCo;
					currPt = nextPt;
				}
				
				

				
				if( (endFlag) && (prevIndex == arrLen))
				{
					return;
				}

				
				

				tempCal_1 = ((aY - util_FixMul(slope,aX)) << 1);
				if( (newCurve == 0) || ( (offCurve.xCo == curX) && (offCurve.yCo == curY) ) )
				{
					t = 0;
					(newCurve == 0) ? (newCurve = 1):(newCurve = 0);
				}
				else if(tempCal_1 != 0) 
				{
					t = util_FixDiv( (util_FixMul(bX,slope) - bY), tempCal_1);
					
				}

				
				if( (endFlag) || (t < 0) || (t > ONE16Dot16) )
				{
					t = ONE16Dot16;
				}
				LLM_CLIENT_ASSERT(( (t >= 0) && (t <= ONE16Dot16)), LLM_ERR_INTERNAL_WIDGET, (widget->llManager->getEnvStatus()));

				tempCal_1 = util_FixMul( (aX << 1), t) + bX;
				tempCal_2 = util_FixMul( (aY << 1), t) + bY;
				
				vectorDist = util_EuclidianDistance( tempCal_1, tempCal_2 );
				
				if(vectorDist != 0)
				{
					
					
					sinVal = util_FixDiv( tempCal_2, vectorDist);
					cosVal = util_FixDiv( tempCal_1, vectorDist);
				}

				transMat.t00 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), cosVal);
				transMat.t01 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), sinVal);
				transMat.t10 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), -sinVal);
				transMat.t11 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), cosVal);

				T2K_NewTransformation( scaler, TRUE, fData.xRes , fData.yRes, &transMat, 0, &fData.errCode );
				ZERO_ERROR_ASSERT(fData.errCode, (widget->llManager->getEnvStatus()));

				layoutCharOnCurve(gID, &glyphMetrics,fData,scaler,fracX,fracY INCLUDE_ARG_GRACEFULLY(widget->llManager->getEnvStatus()));
				x = (uint16)( ((curX + 0x8000) >> 16) + glyphMetrics.leftSideBearing);
				y = (uint16)( ((curY + 0x8000) >> 16) - glyphMetrics.ascent);
				renderCharOnCurve( x, y, gID,fData,scaler,widget->llManager,fracX,fracY);

				
				if(endFlag)
				{
					
					if(isEnd & 0x01)
					{
						return;
					}
		
					aw = aw - (util_EuclidianDistance((currPt.xCo - P2.xCo), (currPt.yCo - P2.yCo)) >> 16);
					isEnd = getControlPoints(pointArr,arrLen,&P0,&P1,&P2,&prevIndex);
					slope = 0;
					if( (P0.xCo - P1.xCo) != 0)
					{
						slope = util_FixDiv( (P0.yCo - P1.yCo), (P0.xCo - P1.xCo));
					}
					nextPt = currPt = P0;
					offCurve = P1;

					curX = P0.xCo;
					curY = P0.yCo;
					newCurve = 0;

					if((isEnd & 0x02) != 0x02)
					{
						aX = P0.xCo + P2.xCo - (P1.xCo << 1);
						bX = ((P1.xCo - P0.xCo) << 1);
						cX = P0.xCo;

						aY = P0.yCo + P2.yCo - (P1.yCo << 1);
						bY = ((P1.yCo - P0.yCo) << 1);
						cY = P0.yCo;
						t = 0;
					}

					endFlag = 0;
					if((isEnd & 0x02) != 0x02)
					{
						nextPt = findMidPoint2ndDegree(P0,P1,P2,currPt,aw,&offCurve,&slope,&endFlag);
						curX = nextX = nextPt.xCo;
						curY = nextY = nextPt.yCo;
						currPt = nextPt;
					}
					else
					{
						
						

						
						curX = P0.xCo;
						curY = P0.yCo;
					}
					i++;
					goto NEW_CURVE;
				}
			}
			else
			{
				
				if(newCurve == 0)
				{
					vectorDist = util_EuclidianDistance( (P1.xCo - P0.xCo), (P1.yCo - P0.yCo) );
					newCurve = 1;
				}

				
				if(vectorDist != 0)
				{
					sinVal = util_FixDiv( (P1.yCo - P0.yCo), vectorDist);
					cosVal = util_FixDiv( (P1.xCo - P0.xCo), vectorDist);
				}

				transMat.t00 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), cosVal);
				transMat.t01 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), sinVal);
				transMat.t10 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), -sinVal);
				transMat.t11 = util_FixMul( (LLM_GET_FIXED_FONTSIZE(fontSize)), cosVal);
				
				T2K_NewTransformation( scaler, TRUE, fData.xRes , fData.yRes, &transMat, 0, &fData.errCode );
				ZERO_ERROR_ASSERT(fData.errCode, (widget->llManager->getEnvStatus()));

				fracX = GET_FRAC_PART(curX);
				fracY = GET_FRAC_PART(curY);

				layoutCharOnCurve(gID, &glyphMetrics,fData,scaler,fracX,fracY INCLUDE_ARG_GRACEFULLY(widget->llManager->getEnvStatus()));

				x = (uint16)( ((curX + 0x8000) >> 16) + glyphMetrics.leftSideBearing);
				y = (uint16)( ((curY + 0x8000) >> 16) - glyphMetrics.ascent);

				
				
				nextX = curX + (scaler->xLinearAdvanceWidth16Dot16);
				nextY = curY - (scaler->yLinearAdvanceWidth16Dot16);
				currentDist = util_EuclidianDistance( (nextX - P0.xCo), (nextY - P0.yCo) );
				
				renderCharOnCurve( x, y, gID,fData,scaler,widget->llManager,fracX,fracY);
				if(currentDist >= vectorDist)
				{
					break;
				}

			}

			t = 0;
			fracX = 0;
			fracY = 0;
			curX = nextX;
			curY = nextY;
			i++;
#endif 

		}
	}
#endif 
}

#ifdef ENABLE_LOWLEVEL_ACCESS
static LLMCurvePoint findMidPoint2ndDegree(LLMCurvePoint P0,LLMCurvePoint P1,LLMCurvePoint P2,
										   LLMCurvePoint oldPoint,int reqDist,LLMCurvePoint * offCurve,
										   F16Dot16 * slope,uint8 * endFlag)
{
	LLMCurvePoint halfWay  = {0};
	LLMCurvePoint curPoint = oldPoint;

	LLMCurvePoint midPt = {0};
	LLMCurvePoint midPt01 = {0};
	LLMCurvePoint midPt12 = {0};

	LLMCurvePoint localp0 = P0;
	LLMCurvePoint localp1 = P1;
	LLMCurvePoint localp2 = P2;

	int distance = reqDist;
	F16Dot16 distOfMidFromP0 = 0;

	F16Dot16 distDouble = 0;
	F16Dot16 halfDist = 0;
	F16Dot16 currDist = 0;
	F16Dot16 distFromMid = 0;
	F16Dot16 distFromEnd = 0;

	uint8 flipHalf = 0;
	uint8 afterCurPt = 0xFF;
	int stopLoop = 0;
	(* endFlag) = 0;

	midPt01.xCo = ((localp0.xCo + localp1.xCo) >> 1);
	midPt01.yCo = ((localp0.yCo + localp1.yCo) >> 1);
	midPt01.onCurveFlag = 0;

	midPt12.xCo = ((localp1.xCo + localp2.xCo) >> 1);
	midPt12.yCo = ((localp1.yCo + localp2.yCo) >> 1);
	midPt12.onCurveFlag = 0;

	midPt.xCo = ((midPt01.xCo + midPt12.xCo) >> 1);
	midPt.yCo = ((midPt01.yCo + midPt12.yCo) >> 1);
	midPt.onCurveFlag = 1;

	halfDist = util_EuclidianDistance((P0.xCo - midPt.xCo), (P0.yCo - midPt.yCo));
	distDouble = halfDist;
	halfWay = midPt;

	
	currDist        = util_EuclidianDistance((oldPoint.xCo - P0.xCo), (oldPoint.yCo - P0.yCo));
	distOfMidFromP0 = util_EuclidianDistance((P0.xCo - midPt.xCo), (P0.yCo - midPt.yCo));
	distFromMid     = util_EuclidianDistance((oldPoint.xCo - midPt.xCo), (oldPoint.yCo - midPt.yCo));

	if(halfDist <= (currDist + ((F16Dot16)(distance << 16))) )
	{
		flipHalf = 1;
	}

	if(currDist == 0)
	{
		currDist = (F16Dot16)(distance << 16);
	}

	if(flipHalf)
	{
		
		distFromEnd = util_EuclidianDistance((oldPoint.xCo - P2.xCo), (oldPoint.yCo - P2.yCo));
		if(((int)((distFromEnd + 0x8000) >> 16)) < distance)
		{
			(* endFlag) = 1;
			
			
			return oldPoint;
		}

		localp0 = midPt;
		localp1 = midPt12;
	}

	if(flipHalf)
	{
		localp0 = midPt;
		localp1 = midPt12;
	}
	else
	{
		localp1 = midPt01;
		localp2 = midPt;
	}

		
	for(stopLoop = 0;stopLoop < MAX_LOOP_ITERATION;stopLoop++)
	{
		midPt01.xCo = ((localp0.xCo + localp1.xCo) >> 1);
		midPt01.yCo = ((localp0.yCo + localp1.yCo) >> 1);
		midPt01.onCurveFlag = 0;

		midPt12.xCo = ((localp1.xCo + localp2.xCo) >> 1);
		midPt12.yCo = ((localp1.yCo + localp2.yCo) >> 1);
		midPt12.onCurveFlag = 0;

		midPt.xCo = ((midPt01.xCo + midPt12.xCo) >> 1);
		midPt.yCo = ((midPt01.yCo + midPt12.yCo) >> 1);
		midPt.onCurveFlag = 1;

		distDouble      = util_EuclidianDistance((curPoint.xCo - midPt.xCo), (curPoint.yCo - midPt.yCo));
		distOfMidFromP0 = util_EuclidianDistance((P0.xCo - midPt.xCo), (P0.yCo - midPt.yCo));

		if(distOfMidFromP0 > currDist)
		
		{
			afterCurPt = 1;
		}
		else
		{
			afterCurPt = 0;
			localp0 = midPt;
			localp1 = midPt12;
		}

		if(afterCurPt)
		{
			if( (distance >= ((distDouble + 0x8000 - ERRORPOS) >> 16)) && 
				(distance <= ((distDouble + 0x8000 + ERRORPOS) >> 16))
			   )
			{
				break;
			}
		}

		if(afterCurPt)
		{
			if( ((int)((distDouble + 0x8000) >> 16)) < distance)
			{
				distance = (int)(distance - (distDouble >> 16));
				localp0 = midPt;
				localp1 = midPt12;
				curPoint = midPt;
			}
			else if( ((int)((distDouble + 0x8000) >> 16)) > distance)
			{
				localp2 = midPt;
				localp1 = midPt01;
			}
		}

	}

	(*offCurve).xCo = midPt01.xCo;
	(*offCurve).yCo = midPt01.yCo;
	(*offCurve).onCurveFlag = midPt01.onCurveFlag;

	if((midPt01.xCo - midPt12.xCo) != 0)
	{
		(*slope) = util_FixDiv( (midPt01.yCo - midPt12.yCo), (midPt01.xCo - midPt12.xCo));
	}
	return midPt;
}


static uint8 getControlPoints(LLMCurvePoint * pointArr,int numPoints,LLMCurvePoint *p0,LLMCurvePoint *p1,
									 LLMCurvePoint *p2,uint8 * prevIndex)
{
	
	uint8 retVal = 0;
	uint8 index = (*prevIndex);
	uint8 numCurve = 1;

	LLMCurvePoint localP0 = {0};
	LLMCurvePoint localP1 = {0};
	LLMCurvePoint localP2 = {0};

	for(;;)
	{
		if(pointArr[index].onCurveFlag)
		{
			localP0.xCo = pointArr[index].xCo;
			localP0.yCo = pointArr[index].yCo;
			localP0.onCurveFlag = pointArr[index].onCurveFlag;
		}
		else
		{
			localP0.xCo = (pointArr[index].xCo + pointArr[index + 1].xCo) >> 1;
			localP0.yCo = (pointArr[index].yCo + pointArr[index + 1].yCo) >> 1;
			localP0.onCurveFlag = 1;
		}

		index++;
		if(index == numPoints)
		{
			localP1.xCo = pointArr[0].xCo;
			localP1.yCo = pointArr[0].yCo;
			localP1.onCurveFlag = pointArr[0].onCurveFlag;
			retVal = 0x03;
			break;
		}
		localP1.xCo = pointArr[index].xCo;
		localP1.yCo = pointArr[index].yCo;
		localP1.onCurveFlag = pointArr[index].onCurveFlag;

		if(localP1.onCurveFlag)
		{
			
			if(index >= (numPoints - 0))
			{
				retVal = 0x03;
			}
			else if(index > (*prevIndex))
			{
				retVal = 0x02;
			}
			else
			{
				localP2 = localP1;
				continue;
			}

			break;
		}

		index++;
		if((pointArr[index].onCurveFlag) || (index >= numPoints))
		{
			if(index >= numPoints)
			{
				localP2.xCo = pointArr[0].xCo;
				localP2.yCo = pointArr[0].yCo;
				localP2.onCurveFlag = pointArr[0].onCurveFlag;
			}
			else
			{
				localP2.xCo = pointArr[index].xCo;
				localP2.yCo = pointArr[index].yCo;
				localP2.onCurveFlag = pointArr[index].onCurveFlag;
				
			}
		}
		else
		{
			localP2.xCo = (pointArr[index].xCo + localP1.xCo) >> 1;
			localP2.yCo = (pointArr[index].yCo + localP1.yCo) >> 1;
			localP2.onCurveFlag = 1;
		}

		
		if((index >= numPoints))
		{
			retVal = 0x01;
			break;
		}

		if(index > (*prevIndex))
		{
			if(pointArr[index].onCurveFlag == 0x00)
			{
				index = index - 1;
			}
			retVal = 0x00;
			break;
		}

		numCurve++;
	}

	(*p0) = localP0;
	(*p1) = localP1;
	(*p2) = localP2;
	(*prevIndex) = index;

	
	
	return retVal;
}

static void layoutCharOnCurve (LLMUnicode unicode, LLMGlyphMetrics *metrics, TextCurveData fData, T2K * scaler
						, int8 fracX, int8 fracY INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	register LLMGid gIndex = 0;
	LLM_CLIENT_ASSERT((metrics != NULL), LLM_ERR_INTERNAL_WIDGET, llmEnv);
	gIndex = unicode;

	if(gIndex != 0)
	{
		
		T2K_PurgeMemory( scaler, 1, &fData.errCode );

		
		T2K_RenderGlyph(scaler, unicode,fracX, fracY,fData.greyScaleLevel, COMMAND, &fData.errCode);

		metrics->height = (uint16)scaler->height;
		metrics->width = (uint16)scaler->width;
		metrics->advanceWidth = (uint16)((scaler->xAdvanceWidth16Dot16 + 0x8000) >> 16);
		metrics->leftSideBearing = (int16)(scaler->fLeft26Dot6 >> 6);
		metrics->ascent = (uint16)(scaler->fTop26Dot6 >> 6);
	}
	else
	{
		metrics->height = 0;
		metrics->width = 0;
	}

}

static void renderCharOnCurve(uint16 x, uint16 y, LLMUnicode unicode, TextCurveData fData, T2K * scaler,LLManager * llManager
						, int8 fracX, int8 fracY)
{
	register LLMGid gIndex = 0;
	register F16Dot16 penX;
	register F16Dot16 penY;

	gIndex = unicode;

	penX = ((F16Dot16)x) << 16;
	penY = ((F16Dot16)y) << 16;

	
	T2K_PurgeMemory( scaler, 1, &fData.errCode );

	
	T2K_RenderGlyph(scaler, unicode,fracX, fracY, fData.greyScaleLevel,COMMAND, &fData.errCode);
	llManager->drawFromWidget(  (uint16)(RealPoint(penX + 0x8000)), (uint16)(RealPoint(penY + 0x8000)) );
}

#endif 
#endif 


