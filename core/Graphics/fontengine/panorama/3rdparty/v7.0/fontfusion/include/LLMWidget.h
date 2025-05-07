/*
 * LLWidget.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMWidget.h,v 1.4 2009/07/22 12:22:03 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2008 all rights reserved by Bitstream Inc.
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

#ifndef __LLMWIDGET__HEADER__
#define __LLMWIDGET__HEADER__

#ifdef ENABLE_LLM_WIDGET_SUPPORT

/* The common FF files */
#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif /* LLM_LLCONFIG_HEADER */
#include FF_DTYPES_HEADER
#include FF_T2K_HEADER
#include FF_TT_PRVT_HEADER

#include LLM_LLMANAGERPRVT_HEADER
#include LLM_SHAPING_HEADER
#include LLM_LLMTYPES_HEADER

#define ERRORPOS				ONE16Dot16
#define MAX_LOOP_ITERATION		15
#define GET_FRAC_PART(__val) (int8)((__val >> 10) & 0x3F)
#define REALPOINT(x)	((x + 0x8000) >> 16)

#define TANGENT_WAY

class LLManager;

typedef enum
{
	LLMTextWidget
}LLMWidgetType;

typedef struct
{
	F16Dot16 xCo;
	F16Dot16 yCo;
	uint8 onCurveFlag;
}LLMCurvePoint;

typedef struct LLMTextOnPath_t LLMTextOnPath;
typedef struct LLMWidgetStruct_t LLMWidgetStruct;
typedef struct LLMWidget_t LLMWidget;

/* function pointer */
typedef void (* LLMWidgetInit)(LLMRect ,LLManager *);
typedef void (* LLMWidgetAttach)();
typedef void (* LLMDeleteWidget)();
typedef void (* LLMWidgetPaint)(LLMWidget *);

typedef struct
{
	LLMWidgetInit initWidget;
	LLMDeleteWidget deleteWidget;
	LLMWidgetPaint paintWidget;
}WidgetMethodArray;

struct LLMWidget_t
{
	LLMRect rect;
	LLMWidgetType type;
	uint16 widgetIndex;
	uint16 isVisible;
	int dataSize;
	LLManager * llManager;
	LLMWidgetInit init;
	LLMWidgetAttach attach;
	LLMDeleteWidget deleteWidget;
	LLMWidgetPaint paint;

	/* Pointer to textonpath structure, similarly we can have pointers to other widgets also, only one pointer will be active rest will be null */	
	LLMTextOnPath * tCurve;
};

struct LLMWidgetStruct_t
{
	LLMWidgetStruct * prev;
	LLMWidgetStruct * next;
	LLMWidget widgetData;
};

/***********************************************************************************************************
*************************** Text On Path related Methods and Structures ************************************
***********************************************************************************************************/

typedef struct
{
	/* Render related varaibles */
	uint16 command;
	LLM_FONTSIZE_TYPE fontSize;
	uint16 xRes;
	uint16 yRes;
	uint32 fontStyle;
	uint32 fColor;	/* in RGB format */
	uint16 fontIndex;
	/* Value ot greyScale should also be set to the runProperty values, else it should be same as the base render 
	 * value. Because if user changes this value then we need to change the aliasing mode at run time and this is 
	 * only possible if we set this values to the runProperty also.
	*/
	uint8  greyScaleLevel;
	int errCode;
}TextCurveData;

struct LLMTextOnPath_t
{
	LLMCurvePoint * pointArr;
	uint16 arrLen;
	char * text;
	TextCurveData fontData;
};

#endif /* ENABLE_LLM_WIDGET_SUPPORT */
#endif /* __LLMWIDGET__HEADER__ */

/*********************** R E V I S I O N   H I S T O R Y **********************
 * 
 *    $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMWidget.h,v 1.4 2009/07/22 12:22:03 himanshu Exp $
 *
 *    $Log: LLMWidget.h,v $
 *    Revision 1.4  2009/07/22 12:22:03  himanshu
 *    Issue fix with Fractional Positiing.
 *
 *    Revision 1.3  2009/04/29 10:49:51  ljoshi
 *    Adding extra line to avoid warning.
 *
 *    Revision 1.2  2009/04/15 15:15:25  ljoshi
 *    Fixing compile errors for he UDB macro.
 *
 *
******************************************************************************/
