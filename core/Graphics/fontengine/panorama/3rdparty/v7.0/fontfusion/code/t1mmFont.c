/*
	$Header: /home/archive/FontFusion/FontFusion/core/t1mmFont.c,v 1.10 2012/01/31 06:42:34 mgupta Exp $

 * t1mmFont.c
 * Font Fusion Copyright (c) 2010-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu Joshi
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
#include FF_TRUETYPE_HEADER
#include FF_T1_HEADER
#include FF_T1ORDER_HEADER
#include FF_UTIL_HEADER

#include FF_MM_HEADER

#ifdef ENABLE_MULTIMASTER_FONTS

static void T2K_MMFont( T2K *t, uint32 aCode, int depth, uint8 isUnicode)
{
	F26Dot6 *xPtr, *yPtr;
	int pointCount;
	int n;
	register GlyphClass *glyph;
	uint16 aw = 0, ah = 0;
	register uint16 UPEM = 0;
	int doNativeHints = 1;
	int xMin = 0xFFFF;
	int xMax = -0xFFFF;
	int yMin = 0xFFFF;
	int yMax = -0xFFFF;
	int index = 0;
	int glyphWidth = 0;
	int glyphHeight = 0;

	if(t->font->T1 == NULL)
	{
		return;
	}

	UPEM = t->upem;

	
	
	if(isUnicode)
	{
		glyph = GetGlyphByCharCode( t->font, aCode, (int8)doNativeHints, &aw, &ah );
	}
	else
	{
		glyph = GetGlyphByIndex( t->font, aCode, (int8)doNativeHints, &aw, &ah );
	}
	tsi_Assert( t->mem, glyph != NULL, T2K_ERR_GOT_NULL_GLYPH );
	if ( depth == 0 )
	{
		t->glyphIndex = glyph->myGlyphIndex;
	}

	t->glyph = glyph;
	pointCount	= glyph->pointCount;
	n			= pointCount + SbPtCount;
	xPtr		= glyph->x;
	yPtr		= glyph->y;

	
	for ( index = 0; index < glyph->pointCount; index++ )
	{
		if(xMin > glyph->oox[index])
			xMin = glyph->oox[index];

		if(xMax < glyph->oox[index])
			xMax = glyph->oox[index];

		if(yMin > glyph->ooy[index])
			yMin = glyph->ooy[index];

		if(yMax < glyph->ooy[index])
			yMax = glyph->ooy[index];
	}

	glyphWidth  = (uint16)(xMax - xMin + 1);
	glyphHeight = (uint16)(yMax - yMin + 1);
	
	t->xLinearAdvanceWidth16Dot16 = ((aw + 32) & ~63) << 10;
	t->yLinearAdvanceWidth16Dot16 = 0;

	t->vert_yLinearAdvanceWidth16Dot16 = ((ah + 32) & ~63) << 10;
	t->vert_xLinearAdvanceWidth16Dot16 = 0;

	t->xAdvanceWidth16Dot16	= ((aw + 32) & ~63) << 10;
	t->vert_yLinearAdvanceWidth16Dot16 = 0;
	t->width = ((glyphWidth + 32) & ~63) >> 6;
	t->height = ((glyphHeight + 32) & ~63) >> 6;
	t->fTop26Dot6 = yMax;
	t->fLeft26Dot6 = xMin;
}

#if 0
void T2K_ApplyUserWeight(T1Class *t1, int numWeights, int * userWeightArr, uint8 valTypeFlag)
{
	int id1 = 0;
	int id2 = 0;
	int initial = -1;
	int final = -1;
	int userWeight = 0;
	int numCoordinate = 0;
	F16Dot16 blendValue = 0;
	F16Dot16 blendResult = ONE16Dot16;
	F16Dot16 newBlendedValues[T1_MAX_MASTERS];
	int minValue = 0;
	int maxValue = 0;
	int masterDesignVal = 0;
	_t1BlendMap * tmpBlendMap = NULL;
	_t1AxisStruct * tmpAxisStruct = NULL;
	int16 blendPosNum1 = 0;
	int16 blendPosNum2 = 0;
	int16 blendPosNum3 = 0;
	uint8 statusFlag = 0x00;

	if(t1 == NULL)
	{
		return;
	}

	if(valTypeFlag == 0x00)
	{
		
		for(id1 = 0; id1 < t1->numAxes; id1++)
		{
			statusFlag = 0x00;
			userWeight = userWeightArr[id2];
			tmpBlendMap = &t1->blendDesignMap[id1];
			numCoordinate = tmpBlendMap->numCount;

			minValue = tmpBlendMap->designMap[0];
			maxValue = tmpBlendMap->designMap[numCoordinate - 1];
			for(id2 = 0; id2 < numCoordinate; id2++)
			{
				masterDesignVal = tmpBlendMap->designMap[id2];
				if(userWeight < minValue)
				{
					userWeight = minValue;
				}
				else if(userWeight > maxValue)
				{
					userWeight = maxValue;
				}

				
				
				if(userWeight == masterDesignVal)
				{
					statusFlag = 0xFF;
					blendValue = tmpBlendMap->blendMap[id2];
					break;
				}
				else if(userWeight < masterDesignVal)
				{
					statusFlag |= 0x02;
					final = id2;
					break;
				}

				initial = id2;
				statusFlag |= 0x04;
			}

			
			if((statusFlag & 0x04) != 0x04)
			{
				blendValue =  tmpBlendMap->designMap[0];
			}		
			else if((statusFlag & 0x02) != 0x02)
			{
				blendValue = tmpBlendMap->designMap[id2 - 1];
			}
			else if(statusFlag == 0x06)
			{
				blendValue = util_FixDiv( util_FixMul((( userWeight - tmpBlendMap->designMap[initial]) << 16),
					(tmpBlendMap->blendMap[final] - tmpBlendMap->blendMap[initial])),
					((tmpBlendMap->designMap[final] -tmpBlendMap->designMap[initial]) << 16));
			}
			newBlendedValues[id1] = blendValue;
		}
	}
	else
	{
		for(id1 = 0; id1 < t1->numAxes; id1++)
		{
			newBlendedValues[id1] = userWeightArr[id1];
		}
	}

	
	for(id1 = 0; id1 < t1->numMasters; id1++)
	{
		blendResult = ONE16Dot16;
		tmpAxisStruct = &t1->blendDesignPositions[id1];
		blendPosNum1 = tmpAxisStruct->num1;
		blendPosNum2 = tmpAxisStruct->num2;
		blendPosNum3 = tmpAxisStruct->num3;
		for(id2 = 0; id2 < numWeights; id2++)
		{
			blendValue = newBlendedValues[id2];
			
			CLIENT_ASSERT(blendValue <= ONE16Dot16);
			switch(id2)
			{
			case 0:
				if(blendPosNum1 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;

			case 1:
				if(blendPosNum2 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;

			case 2:
				if(blendPosNum3 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;
			}

			blendResult = util_FixMul(blendResult, blendValue);
		}
		t1->WeightVector[id1] = blendResult;
	}
}
#endif

static void T2K_ApplyUserWeight(T1Class *t1, int numWeights, F16Dot16 * userWeightArr)
{
	int id1 = 0;
	int id2 = 0;
	F16Dot16 blendValue = 0;
	F16Dot16 blendResult = ONE16Dot16;
	F16Dot16 newBlendedValues[T1_MAX_MASTERS];
	_t1AxisStruct * tmpAxisStruct = NULL;
	int16 blendPosNum1 = 0;
	int16 blendPosNum2 = 0;
	int16 blendPosNum3 = 0;

	if(t1 == NULL)
	{
		return;
	}
	
	for(id1 = 0; id1 < t1->numAxes; id1++)
	{
		newBlendedValues[id1] = userWeightArr[id1];
	}

	
	for(id1 = 0; id1 < t1->numMasters; id1++)
	{
		blendResult = ONE16Dot16;
		tmpAxisStruct = &t1->blendDesignPositions[id1];
		blendPosNum1 = tmpAxisStruct->num1;
		blendPosNum2 = tmpAxisStruct->num2;
		blendPosNum3 = tmpAxisStruct->num3;
		for(id2 = 0; id2 < numWeights; id2++)
		{
			blendValue = newBlendedValues[id2];
			
			CLIENT_ASSERT(blendValue <= ONE16Dot16);
			switch(id2)
			{
			case 0:
				if(blendPosNum1 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;

			case 1:
				if(blendPosNum2 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;

			case 2:
				if(blendPosNum3 == 0)
				{
					blendValue = ONE16Dot16 - blendValue;
				}
				break;
			}

			blendResult = util_FixMul(blendResult, blendValue);
		}
		t1->WeightVector[id1] = blendResult;
	}
}

int T2K_GetGlyphWithUserAdvWidth(T2K * scaler, uint16 unicode, F16Dot16 advWidth, F16Dot16 weightAxis, uint8 isUnicode)
{
	T1Class * t1Class = scaler->font->T1;
	F16Dot16 advWidth_0 = 0;
	F16Dot16 advWidth_1 = 0;
	F16Dot16 blendCoor = 0;
	F16Dot16 weightArray[2];
	F16Dot16 extraUserWidth = 0;
	int numWeights = 2;
	int index = 0;
	int initial = 0;
	int final = 0;
	F16Dot16 tempWidth = 0;
	int designWidth = 0;
	uint8 widthIndex = 0;
	_t1BlendMap tmpBlendMapObj;
	int errCode = 0;

	if( t1Class == NULL )
	{
		return -1;
	}

	widthIndex = t1Class->widthIndex;
	weightArray[0] = weightAxis;
	tmpBlendMapObj = t1Class->blendDesignMap[widthIndex];

	
	weightArray[1] = 0;
	T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);

	T2K_MMFont(scaler, unicode, 0, isUnicode);
	advWidth_0 = scaler->xAdvanceWidth16Dot16;

	
	if(advWidth_0 > advWidth)
	{
		extraUserWidth = (advWidth_0 - advWidth);
		scaler->fLeft26Dot6 = (F16Dot16)(scaler->fLeft26Dot6 - ((extraUserWidth >> 1) >> 10));
		scaler->xAdvanceWidth16Dot16 = advWidth;
		designWidth = tmpBlendMapObj.designMap[0];
		return designWidth;
	}
	T2K_PurgeMemory( scaler, 1, &errCode );

	
	weightArray[1] = ONE16Dot16;
	T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);
	
	T2K_MMFont(scaler, unicode, 0, isUnicode);
	advWidth_1 = scaler->xAdvanceWidth16Dot16;

	
	if(advWidth > advWidth_1)
	{
		extraUserWidth = (advWidth_1 - advWidth);
		scaler->fLeft26Dot6 = (F16Dot16)(scaler->fLeft26Dot6 - ((extraUserWidth >> 1) >> 10));
		scaler->xAdvanceWidth16Dot16 = advWidth;
		designWidth = tmpBlendMapObj.designMap[tmpBlendMapObj.numCount - 1];
		return designWidth;
	}
	T2K_PurgeMemory( scaler, 1, &errCode );

	
	if(advWidth == advWidth_0)
	{
		weightArray[1] = 0;
	}
	else if(advWidth == advWidth_1)
	{
		weightArray[1] = ONE16Dot16;
	}
	else
	{
#ifdef FF_DEBUG
		printf("blendCoor: %f\n", (blendCoor/65536.0));
#endif 

		
		for(index = 0; index < tmpBlendMapObj.numCount ;index++)
		{
			weightArray[1] = tmpBlendMapObj.blendMap[index];
			T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);

			T2K_MMFont(scaler, unicode, 0, isUnicode);
			tempWidth = scaler->xAdvanceWidth16Dot16;
			T2K_PurgeMemory( scaler, 1, &errCode );
			if(tempWidth >= advWidth)
			{
				final = index;
				advWidth_1 = tempWidth;
				break;
			}

			if(tempWidth <= advWidth)
			{
				initial = index;
				advWidth_0 = tempWidth;
			}
		}
		blendCoor = util_FixDiv( (util_FixMul(tmpBlendMapObj.blendMap[final] , (advWidth - advWidth_0)) +  
					   util_FixMul(tmpBlendMapObj.blendMap[initial] , (advWidth_1 - advWidth)) ) , (advWidth_1 - advWidth_0));

		designWidth = util_FixDiv( (util_FixMul(tmpBlendMapObj.designMap[final] , (blendCoor - tmpBlendMapObj.blendMap[initial])) 
								   + 
								   util_FixMul(tmpBlendMapObj.designMap[initial] , (tmpBlendMapObj.blendMap[final] - blendCoor)) )
									, 
								   (tmpBlendMapObj.blendMap[final] - tmpBlendMapObj.blendMap[initial]));

		weightArray[1] = blendCoor;
#ifdef FF_DEBUG
		printf("blendCoor: %f\n", (blendCoor/65536.0));
#endif 
	}

#ifdef FF_DEBUG
	printf("Max Width: %d\n", (advWidth_0 >> 16));
	printf("Min Width: %d\n", (advWidth_1 >> 16));
	printf("New Weight Found: %d\n", (weightArray[1] >> 16));
#endif 

	T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);
	T2K_MMFont(scaler, unicode, 0, isUnicode);
	return designWidth;
}

int T2K_GetDeviceGlyphAdvWidth(T2K * scaler, uint16 charCode, uint8 greyScaleLevel, uint16 cmd, F16Dot16 advWidthX, F16Dot16 advWidthY, F16Dot16 weightAxis, F16Dot16 opticalAxis)
{
	T1Class * t1Class = scaler->font->T1;
	F16Dot16 advWidth_0 = 0;
	F16Dot16 advWidth_1 = 0;
	F16Dot16 blendCoor = 0;
	F16Dot16 weightArray[MAX_MULTI_MASTER_AXIS];
	int numWeights;
	int index = 0;
	int initial = 0;
	int final = 0;
	F16Dot16 tempWidth = 0;
	int designWidth = 0;
	int8 widthIndex = -1;
	_t1BlendMap tmpBlendMapObj = {{0}, {0}, 0};
	int errCode = 0;
	F16Dot16 advWidth = 0;
	int32 i;

	if( t1Class == NULL )
	{
		return -1;
	}

	numWeights = t1Class->numAxes;
	t1Class->isUserWidthBeyondLimits = 0;

	for(i = 0; i < numWeights; i++)
	{
		if(t1Class->blendAxisTypes[i] == FF_WeightAxis)
		{
			weightArray[i] = weightAxis;
		}
		else if(t1Class->blendAxisTypes[i] == FF_WidthAxis)
		{
			advWidth = util_EuclidianDistance(advWidthX, advWidthY);
			widthIndex = t1Class->widthIndex;
			tmpBlendMapObj = t1Class->blendDesignMap[widthIndex];
		}
		else if(t1Class->blendAxisTypes[i] == FF_OpticalAxis)
		{
			weightArray[i] = opticalAxis;
		}
	}

	if(widthIndex != -1)
	{
		
		weightArray[widthIndex] = 0;
		T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);

		T2K_RenderGlyph(scaler, charCode, 0, 0, greyScaleLevel, cmd, &errCode);
		advWidth_0 = util_EuclidianDistance(scaler->xAdvanceWidth16Dot16, scaler->yAdvanceWidth16Dot16);

		
		if(advWidth_0 > advWidth)
		{
			T2K_PurgeMemory( scaler, 1, &errCode );
			t1Class->isUserWidthBeyondLimits = 0x01;
			return errCode;
		}
		T2K_PurgeMemory( scaler, 1, &errCode );

		
		weightArray[widthIndex] = ONE16Dot16;
		T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);
		
		T2K_RenderGlyph(scaler, charCode, 0, 0, greyScaleLevel, cmd, &errCode);
		advWidth_1 = util_EuclidianDistance(scaler->xAdvanceWidth16Dot16, scaler->yAdvanceWidth16Dot16);

		
		if(advWidth > advWidth_1)
		{
			T2K_PurgeMemory( scaler, 1, &errCode );
			t1Class->isUserWidthBeyondLimits = 0x02;
			return errCode;
		}
		T2K_PurgeMemory( scaler, 1, &errCode );

		
		if(advWidth == advWidth_0)
		{
			weightArray[widthIndex] = 0;
		}
		else if(advWidth == advWidth_1)
		{
			weightArray[widthIndex] = ONE16Dot16;
		}
		else
		{
			
			for(index = 0; index < tmpBlendMapObj.numCount ;index++)
			{
				weightArray[widthIndex] = tmpBlendMapObj.blendMap[index];
				T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);

				T2K_RenderGlyph(scaler, charCode, 0, 0, greyScaleLevel, cmd, &errCode);
				tempWidth = util_EuclidianDistance(scaler->xAdvanceWidth16Dot16, scaler->yAdvanceWidth16Dot16);
				
				T2K_PurgeMemory( scaler, 1, &errCode );
				if(tempWidth >= advWidth)
				{
					final = index;
					advWidth_1 = tempWidth;
					break;
				}

				if(tempWidth <= advWidth)
				{
					initial = index;
					advWidth_0 = tempWidth;
				}
			}
			blendCoor = util_FixDiv( (util_FixMul(tmpBlendMapObj.blendMap[final] , (advWidth - advWidth_0)) +  
						   util_FixMul(tmpBlendMapObj.blendMap[initial] , (advWidth_1 - advWidth)) ) , (advWidth_1 - advWidth_0));

			designWidth = util_FixDiv( (util_FixMul(tmpBlendMapObj.designMap[final] , (blendCoor - tmpBlendMapObj.blendMap[initial])) 
									   + 
									   util_FixMul(tmpBlendMapObj.designMap[initial] , (tmpBlendMapObj.blendMap[final] - blendCoor)) )
										, 
									   (tmpBlendMapObj.blendMap[final] - tmpBlendMapObj.blendMap[initial]));

			weightArray[widthIndex] = blendCoor;
		}
	}

	T2K_ApplyUserWeight(t1Class, numWeights, &weightArray[0]);
	return errCode;
}

static int16 ATOI_New( register const uint8 *aData )
{
	register int16 num = 0;
	register uint8 c;

	for (;;) {
		c = *aData;
		if ( !( (c >= '0' && c <= '9') || c == '-' ) ) {
			aData++;
			continue; 
		}
		if ( c == '-' ) aData++;
		break;
	}
	while ((*aData >= '0') && (*aData <= '9')) {
		num *= 10;
		num = (int16)(num + *aData - '0');
		aData++;
	}
	return (int16)(c == '-' ? -num: num); 
}

int tsi_T1GetNumMasters(T1Class * t1)
{
	if(t1 == NULL)
	{
		return -1;
	}
	return t1->numMasters;
}

int tsi_T1GetNumAxis(T1Class * t1)
{
	if(t1 == NULL)
	{
		return -1;
	}

	return t1->numAxes;
}



void tsi_T1GetMMDoubleObjects(T1Class *t, const uint8 * param, int startOffset, int shiftFlag)
{
	register uint8 stackID = 0;
	int firstIndex = 0xFF;
	int secondIndex = 0xFF;
	register uint8 *start, *p;
	int multiMasterID = 0;
	int arrValueID = 0;
	int32 * arrPtr = NULL;

	start = tsi_T1Find( t, param, startOffset, t->charstringsGO );
	if(shiftFlag == 0x01)
	{
		arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapH[0];
	}
	else if(shiftFlag == 0x00)
	{
		arrPtr = &t->mmExtraVar[multiMasterID].MM_BlueValues[0];
	}
	else if(shiftFlag == 0x02)
	{
		arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapV[0];
	}

	if ( (p = start) != NULL )
	{
		p = start;
		
		
		
		for ( ; *p == ' '; p++ );

		for(; (*p != 0); p++)
		{
			if(*p == '[')
			{
				stackID++;
			}
			else if(*p == ']')
			{
				stackID--;
				firstIndex++;
				secondIndex = firstIndex;
				
				arrValueID++;
				multiMasterID = 0;
				if(shiftFlag == 0x01)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapH[0];
				}
				else if(shiftFlag == 0x00)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_BlueValues[0];
				}
				else if(shiftFlag == 0x02)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapV[0];
				}
				if(stackID == 0)
				{
					return;
				}
			}
			else
			{
				if(firstIndex == 0xFF)
				{
					firstIndex = 0;
					secondIndex = 0;
				}

				for ( ; *p == ' '; p++ );

				if ( *p == '}' || *p == ']' )
					break; 

				arrPtr[arrValueID] = ATOI_New(p);
				multiMasterID++;
				if(shiftFlag == 0x01)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapH[0];
				}
				else if(shiftFlag == 0x00)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_BlueValues[0];
				}
				else if(shiftFlag == 0x02)
				{
					arrPtr = &t->mmExtraVar[multiMasterID].MM_StemSnapV[0];
				}
				
				for ( ; *p != ' '; p++ ) 
					if ( *p == ']' || *p == '}')
						break;
			}
		}
	}
}


int tsi_T1PutStringAfterParam( T1Class *t, const uint8 *param )
{
	int strPos = 0;
	register size_t j, length;
	register int i;
	register uint8 c0, *result, *p = t->decryptedData;
	CLIENT_ASSERT( t->decryptedData != NULL );

	result = NULL;
	CLIENT_ASSERT( p != NULL );
	CLIENT_ASSERT( param != NULL );
	length = (size_t)CLIENT_STRLEN( (const char *)param );
	c0 = param[0];
	for ( i = 0; i < t->charstringsGO; i++ ) {
		if ( c0 == p[i] ) {
			int match = true;
			for ( j = 1; j < length; j++ ) {
				if ( p[i+j] != param[j] ) {
					match = false;
					break; 
				}
			}
			if ( match ) {
				result = &p[i+j];
				break;
			}
		}
	}

	strPos = i;
	return strPos; 
}

#if 0

int calculateMMDesignWidth(
                           int cno,                 
                           int weight,              
                           int setWidth,             
                           int blendDesignMap[4][2]     
                           )
{
	int designWidth = 0;
	F16Dot16 minWidth = 0;
	F16Dot16 maxWidth = 0;
	F16Dot16 reqPoint = 0;

	
	
	if(minWidth >= setWidth)
	{
		
		return minWidthDesign;
	}
	

	
	if(maxWidth <= setWidth)
	{
		
		return maxWidthDesign;
	}

	
	reqPoint = ( (blend[final] * (setWidth - minWidth)) +  (blend[initial] * (maxWidth - setWidth)) ) / (maxWidth - minWidth));
	
	
	designWidth = ((design[final] * (reqPoint - blend[initial]) + design[initial] * (blend[final] - reqPoint))) / (blend[final] - blend[initial]);

	return designWidth;
}
#endif 

uint8 tsi_T1IsContainsAxis( T1Class *t, FF_MultipleMaster_Axis axis)
{
	int32 i;
	for(i = 0; i < t->numAxes; i++)
	{
		if(t->blendAxisTypes[i] == axis)
		{
			return 1;
		}
	}
	return 0;
}
#endif 



