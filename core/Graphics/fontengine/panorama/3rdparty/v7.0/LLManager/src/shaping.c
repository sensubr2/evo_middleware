/*
 * shaping.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/shaping.c,v 1.72 2012/02/29 11:13:03 manish Exp $
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Lokesh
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
#include LLM_SHAPING_HEADER
#include LLM_OTFCOMMON_HEADER
#include LLM_OTFFEATURE_HEADER
#include LLM_LLMANAGERPRVT_HEADER

#ifdef ENABLE_SHAPING

#ifdef ENABLE_ARABIC_SHAPING




#define    ARABIC_MASK_SHAPE_RIGHT    1


#define    ARABIC_MASK_SHAPE_LEFT     2


#define    ARABIC_MASK_TRANSPARENT    4


#define    ARABIC_MASK_NOSHAPE        8



#define arabicShapeTypeNone         0

#define arabicShapeTypeRight        ARABIC_MASK_SHAPE_RIGHT

#define arabicShapeTypeLeft         ARABIC_MASK_SHAPE_LEFT

#define arabicShapeTypeDual         ARABIC_MASK_SHAPE_RIGHT | ARABIC_MASK_SHAPE_LEFT

#define arabicShapeTypeTransparent  ARABIC_MASK_TRANSPARENT

#define arabicShapeTypeNoshapeDual  ARABIC_MASK_NOSHAPE | ARABIC_MASK_SHAPE_RIGHT | ARABIC_MASK_SHAPE_LEFT

#define arabicShapeTypeNoshapeNone  ARABIC_MASK_NOSHAPE


#define ast_0 arabicShapeTypeNone
#define ast_1 arabicShapeTypeRight
#define ast_2 arabicShapeTypeDual
#define ast_3 arabicShapeTypeTransparent
#define ast_4 arabicShapeTypeNoshapeDual
#define ast_5 arabicShapeTypeNoshapeNone


static const uint8 arabicShapeTypes[] =
{

    ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_5, ast_5, ast_5, ast_5, ast_5, ast_0, ast_5, ast_5, ast_5, ast_0,   
    ast_5, ast_0, ast_1, ast_1, ast_1, ast_1, ast_2, ast_1, ast_2, ast_1, ast_2, ast_2, ast_2, ast_2, ast_2, ast_1,   
    ast_1, ast_1, ast_1, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_5, ast_5, ast_5, ast_5, ast_5,   
    ast_4, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_1, ast_2, ast_2, ast_3, ast_3, ast_3, ast_3, ast_3,   
    ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_5, ast_5, ast_5, ast_5, ast_5, ast_5, ast_5,   
    ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_2, ast_2,   
    ast_3, ast_1, ast_1, ast_1, ast_0, ast_1, ast_1, ast_1, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2,   
    ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1,   
    ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2,   
    ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2,   
    ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2, ast_2,   
    ast_1, ast_2, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_1, ast_2, ast_1, ast_2, ast_1,   
    ast_2, ast_2, ast_1, ast_1, ast_0, ast_1, ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_3, ast_5, ast_3, ast_3,   
    ast_3, ast_3, ast_3, ast_3, ast_3, ast_0, ast_0, ast_3, ast_3, ast_0, ast_3, ast_3, ast_3, ast_3, ast_1, ast_1,   
    ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_0, ast_2, ast_2, ast_2, ast_0, ast_0, ast_2    

};



static const LLMFeatureTag ArabicGsubTagArray [] =
 {
	 
	 { GSUBPOS_CCMP,		1 },
	 { GSUBPOS_ISOL,		1 },
	 { GSUBPOS_FINA,		0 },
	 { GSUBPOS_MEDI,		0 },
	 { GSUBPOS_INIT,		0 },
	 { GSUBPOS_RLIG,		1 },
	 { GSUBPOS_CALT,		1 },
	 { GSUBPOS_LIGA,		1 },
	 { GSUBPOS_DLIG,		1 },
	 { GSUBPOS_CSWH,		1 },
	 { GSUBPOS_MSET,		1 },
	 { MAX_FEATURE_NAME,	0 },

	
	 { GSUBPOS_CCMP,		1 },
	 { GSUBPOS_ISOL,		0 },
	 { GSUBPOS_FINA,		1 },
	 { GSUBPOS_MEDI,		0 },
	 { GSUBPOS_INIT,		0 },
	 { GSUBPOS_RLIG,		1 },
	 { GSUBPOS_CALT,		1 },
	 { GSUBPOS_LIGA,		1 },
	 { GSUBPOS_DLIG,		1 },
	 { GSUBPOS_CSWH,		1 },
	 { GSUBPOS_MSET,		1 },
	 { MAX_FEATURE_NAME,	0 },

	
	 { GSUBPOS_CCMP,		1 },
	 { GSUBPOS_ISOL,		0 },
	 { GSUBPOS_FINA,		0 },
	 { GSUBPOS_MEDI,		0 },
	 { GSUBPOS_INIT,		1 },
	 { GSUBPOS_RLIG,		1 },
	 { GSUBPOS_CALT,		1 },
	 { GSUBPOS_LIGA,		1 },
	 { GSUBPOS_DLIG,		1 },
	 { GSUBPOS_CSWH,		1 },
	 { GSUBPOS_MSET,		1 },
	 { MAX_FEATURE_NAME,	0 },

	
	 { GSUBPOS_CCMP,		1 },
	 { GSUBPOS_ISOL,		0 },
	 { GSUBPOS_FINA,		0 },
	 { GSUBPOS_MEDI,		1 },
	 { GSUBPOS_INIT,		0 },
	 { GSUBPOS_RLIG,		1 },
	 { GSUBPOS_CALT,		1 },
	 { GSUBPOS_LIGA,		1 },
	 { GSUBPOS_DLIG,		1 },
	 { GSUBPOS_CSWH,		1 },
	 { GSUBPOS_MSET,		1 },
	 { MAX_FEATURE_NAME,	0 },

 };

static const LLMFeatureTag * const ArabicTagOrder = &ArabicGsubTagArray[0];

static const uint32 ArabicNumGsubTagsPerGlyph = (sizeof(ArabicGsubTagArray) / (4 * sizeof(ArabicGsubTagArray[0])));


static const LLMFeatureTag ArabicGposTagArray [] =
{
	{ GSUBPOS_CURS,		1 },
	{ GSUBPOS_KERN,		1 },
	{ GSUBPOS_MARK,		1 },
	{ GSUBPOS_MKMK,		1 },
	{ MAX_FEATURE_NAME,	0 }
};






static uint8 getArabicShapeType(LLMUnicode ch)
{

	
    if ((ch >= 0x0610) && (ch <= 0x206f))
	{

        if (ch < 0x0700)
		{
			
            return arabicShapeTypes[ch - 0x0610];
        }
		else if (ch == UNICODE_ZWNJ)
		{
			
            return arabicShapeTypeNoshapeNone;
        }
		else if (ch == UNICODE_ZWJ)
		{
			
            return arabicShapeTypeNoshapeDual;
        }
		else if ((ch >= 0x202a) && (ch <= 0x202e))
		{
			
            return arabicShapeTypeTransparent;
        }
		else if ((ch >= 0x206a) && (ch <= 0x206f))
		{
			
            return arabicShapeTypeTransparent;
        }
    }

    return arabicShapeTypeNoshapeNone;
}


void
shapeArabic( register PlaceHolder * placer )
{
	
    uint8 rightType = arabicShapeTypeNoshapeNone;
	uint8 leftType = arabicShapeTypeNoshapeNone;
    uint8 rightShapes = 0;
    uint8 rightCauses;
	uint8 curVal;
    uint8 curShapes;
    uint8 curCauses;
	GidListNode * cNode;
	GidListNode * prevNode = NULL;

	
#if 0
	if(offset != 0)
	{
		moveToIndex(placer, offset - 1);
		cNode = placer->cNode;
		
		
		for (index = (int)(offset - 1); index >= minOffset; index --)
		{
			
			rightType = getArabicShapeType(cNode->unicode);
			cNode = cNode->prev;
			
			
			if (rightType != arabicShapeTypeTransparent)
			{
				break;
			}
		}
	}

	moveToIndex(placer, offset + num);
	cNode = placer->cNode;
	
	prevNode = NULL;

	
    for (index = (offset + num); index <= maxOffset; index ++)
	{
        
		leftType = getArabicShapeType(cNode->unicode);
		cNode = cNode->next;

		
        if (leftType != arabicShapeTypeTransparent)
		{
            break;
        }
    }
#endif 

	
	rightCauses = (uint8)((rightType & ARABIC_MASK_SHAPE_LEFT) != 0);

	
	
	cNode = (*placer->gStart);

    
	while(cNode != (*placer->gEnd)->next)
	{
		curVal = getArabicShapeType(cNode->data.uLink->data.unicode);

        
		cNode->data.gsubTags = (LLMFeatureTag *)&ArabicGsubTagArray[0];

		
        if ((curVal & ARABIC_MASK_TRANSPARENT) != 0)
		{
			cNode = cNode->next;
            continue;
        }

		
        curShapes = (uint8)((curVal & ARABIC_MASK_NOSHAPE) == 0);

		
        curCauses = (uint8)((curVal & ARABIC_MASK_SHAPE_RIGHT) != 0);

		
        if (rightCauses && curCauses)
		{
            if (rightShapes)
			{
				
				
				if(cNode != (*placer->gStart))
				{
					
					prevNode->data.gsubTags += ( 2 * ArabicNumGsubTagsPerGlyph);

				}

            }

            if (curShapes)
			{
				
				cNode->data.gsubTags += ArabicNumGsubTagsPerGlyph;

            }
        }

		
        rightShapes = curShapes;
        rightCauses = (uint8)((curVal & ARABIC_MASK_SHAPE_LEFT) != 0);

		prevNode = cNode;
		cNode = cNode->next;

	}


    
	if (rightShapes && rightCauses && (leftType & ARABIC_MASK_SHAPE_RIGHT) != 0)
	{
		
		
		if(cNode != (*placer->gStart))
		{
			
			
			placer->cNode = (*placer->gEnd);
			
			
			
			placer->cNode->data.gsubTags += ( 2 * ArabicNumGsubTagsPerGlyph);
		}
    }

}

#endif 


#ifdef ENABLE_HEBREW_SHAPING

#ifdef __cplusplus
extern "C" {
#endif  

#if !defined(ENABLE_UDB_SUPPORT) || defined(ENABLE_BIDIR)
uint8 getUniDataValue (uint16 unicode);
#endif 
	
uint16 Decl_LLM_Get_Mirror_Unicode;

#ifdef __cplusplus
}
#endif  





static const uint16 heb_0_0x5D0 [] = { 1, 0x5BC , 0xFB30 };
static const uint16 * const heb_0x5D0 [] = { heb_0_0x5D0 };


static const uint16 heb_0_0x5D1 [] = { 1, 0x5BC , 0xFB31 };

static const uint16 heb_1_0x5D1 [] = { 1, 0x5BF , 0xFB4C };
static const uint16 * const heb_0x5D1 [] = { heb_0_0x5D1, heb_1_0x5D1 };


static const uint16 heb_0_0x5D2 [] = { 1, 0x5BC , 0xFB32 };
static const uint16 * const heb_0x5D2 [] = { heb_0_0x5D2 };


static const uint16 heb_0_0x5D3 [] = { 1, 0x5BC , 0xFB33 };
static const uint16 * const heb_0x5D3 [] = { heb_0_0x5D3 };


static const uint16 heb_0_0x5D4 [] = { 1, 0x5BC , 0xFB34 };
static const uint16 * const heb_0x5D4 [] = { heb_0_0x5D4 };


static const uint16 heb_0_0x5D5 [] = { 1, 0x5BC , 0xFB35 };

static const uint16 heb_1_0x5D5 [] = { 1, 0x5B9 , 0xFB4B };
static const uint16 * const heb_0x5D5 [] = { heb_0_0x5D5, heb_1_0x5D5 };


static const uint16 heb_0_0x5D6 [] = { 1, 0x5BC , 0xFB36 };
static const uint16 * const heb_0x5D6 [] = { heb_0_0x5D6 };


static const uint16 heb_0_0x5D8 [] = { 1, 0x5BC , 0xFB38 };
static const uint16 * const heb_0x5D8 [] = { heb_0_0x5D8 };


static const uint16 heb_0_0x5D9 [] = { 1, 0x5BC , 0xFB39 };
static const uint16 * const heb_0x5D9 [] = { heb_0_0x5D9 };


static const uint16 heb_0_0x5DA [] = { 1, 0x5BC , 0xFB3A };
static const uint16 * const heb_0x5DA [] = { heb_0_0x5DA };


static const uint16 heb_0_0x5DB [] = { 1, 0x5BC , 0xFB3B };

static const uint16 heb_1_0x5DB [] = { 1, 0x5BF , 0xFB4D };
static const uint16 * const heb_0x5DB [] = { heb_0_0x5DB, heb_1_0x5DB };


static const uint16 heb_0_0x5DC [] = { 1, 0x5BC , 0xFB3C };
static const uint16 * const heb_0x5DC [] = { heb_0_0x5DC };


static const uint16 heb_0_0x5DE [] = { 1, 0x5BC , 0xFB3E };
static const uint16 * const heb_0x5DE [] = { heb_0_0x5DE };


static const uint16 heb_0_0x5E0 [] = { 1, 0x5BC , 0xFB40 };
static const uint16 * const heb_0x5E0 [] = { heb_0_0x5E0 };


static const uint16 heb_0_0x5E1 [] = { 1, 0x5BC , 0xFB41 };
static const uint16 * const heb_0x5E1 [] = { heb_0_0x5E1 };


static const uint16 heb_0_0x5E3 [] = { 1, 0x5BC , 0xFB43 };
static const uint16 * const heb_0x5E3 [] = { heb_0_0x5E3 };


static const uint16 heb_0_0x5E4 [] = { 1, 0x5BC , 0xFB44 };

static const uint16 heb_1_0x5E4 [] = { 1, 0x5BF , 0xFB4E };
static const uint16 * const heb_0x5E4 [] = { heb_0_0x5E4, heb_1_0x5E4 };


static const uint16 heb_0_0x5E6 [] = { 1, 0x5BC , 0xFB46 };
static const uint16 * const heb_0x5E6 [] = { heb_0_0x5E6 };


static const uint16 heb_0_0x5E7 [] = { 1, 0x5BC , 0xFB47 };
static const uint16 * const heb_0x5E7 [] = { heb_0_0x5E7 };


static const uint16 heb_0_0x5E8 [] = { 1, 0x5BC , 0xFB48 };
static const uint16 * const heb_0x5E8 [] = { heb_0_0x5E8 };



static const uint16 heb_0_0x5E9 [] = { 2, 0x5BC , 0x5C1 , 0xFB2C };

static const uint16 heb_1_0x5E9 [] = { 2, 0x5BC , 0x5C2 , 0xFB2D };

static const uint16 heb_2_0x5E9 [] = { 1, 0x5BC , 0xFB49 };

static const uint16 heb_3_0x5E9 [] = { 1, 0x5C1 , 0xFB2A };

static const uint16 heb_4_0x5E9 [] = { 1, 0x5C2 , 0xFB2B };
static const uint16 * const heb_0x5E9 [] = { heb_0_0x5E9, heb_1_0x5E9, heb_2_0x5E9, heb_3_0x5E9, heb_4_0x5E9 };


static const uint16 heb_0_0x5EA [] = { 1, 0x5BC , 0xFB4A };
static const uint16 * const heb_0x5EA [] = { heb_0_0x5EA };



static const uint16 heb_0_0xFB49 [] = { 1, 0x5C1 , 0xFB2C };

static const uint16 heb_1_0xFB49 [] = { 1, 0x5C2 , 0xFB2D };
static const uint16 * const heb_0xFB49 [] = { heb_0_0xFB49, heb_1_0xFB49 };


typedef struct
{
	uint16 unicode;
	uint16 num;
	const uint16 * const * data;
}LPData;

static const LPData hebrewLP [] =
{
	{ 0x5D0 , sizeof(heb_0x5D0)/sizeof(heb_0x5D0[0])  , heb_0x5D0  },
	{ 0x5D1 , sizeof(heb_0x5D1)/sizeof(heb_0x5D1[0])  , heb_0x5D1  },
	{ 0x5D2 , sizeof(heb_0x5D2)/sizeof(heb_0x5D2[0])  , heb_0x5D2  },
	{ 0x5D3 , sizeof(heb_0x5D3)/sizeof(heb_0x5D3[0])  , heb_0x5D3  },
	{ 0x5D4 , sizeof(heb_0x5D4)/sizeof(heb_0x5D4[0])  , heb_0x5D4  },
	{ 0x5D5 , sizeof(heb_0x5D5)/sizeof(heb_0x5D5[0])  , heb_0x5D5  },
	{ 0x5D6 , sizeof(heb_0x5D6)/sizeof(heb_0x5D6[0])  , heb_0x5D6  },
	{ 0x5D8 , sizeof(heb_0x5D8)/sizeof(heb_0x5D8[0])  , heb_0x5D8  },
	{ 0x5D9 , sizeof(heb_0x5D9)/sizeof(heb_0x5D9[0])  , heb_0x5D9  },
	{ 0x5DA , sizeof(heb_0x5DA)/sizeof(heb_0x5DA[0])  , heb_0x5DA  },
	{ 0x5DB , sizeof(heb_0x5DB)/sizeof(heb_0x5DB[0])  , heb_0x5DB  },
	{ 0x5DC , sizeof(heb_0x5DC)/sizeof(heb_0x5DC[0])  , heb_0x5DC  },
	{ 0x5DE , sizeof(heb_0x5DE)/sizeof(heb_0x5DE[0])  , heb_0x5DE  },
	{ 0x5E0 , sizeof(heb_0x5E0)/sizeof(heb_0x5E0[0])  , heb_0x5E0  },
	{ 0x5E1 , sizeof(heb_0x5E1)/sizeof(heb_0x5E1[0])  , heb_0x5E1  },
	{ 0x5E3 , sizeof(heb_0x5E3)/sizeof(heb_0x5E3[0])  , heb_0x5E3  },
	{ 0x5E4 , sizeof(heb_0x5E4)/sizeof(heb_0x5E4[0])  , heb_0x5E4  },
	{ 0x5E6 , sizeof(heb_0x5E6)/sizeof(heb_0x5E6[0])  , heb_0x5E6  },
	{ 0x5E7 , sizeof(heb_0x5E7)/sizeof(heb_0x5E7[0])  , heb_0x5E7  },
	{ 0x5E8 , sizeof(heb_0x5E8)/sizeof(heb_0x5E8[0])  , heb_0x5E8  },
	{ 0x5E9 , sizeof(heb_0x5E9)/sizeof(heb_0x5E9[0])  , heb_0x5E9  },
	{ 0x5EA , sizeof(heb_0x5EA)/sizeof(heb_0x5EA[0])  , heb_0x5EA  },
	{ 0xFB49, sizeof(heb_0xFB49)/sizeof(heb_0xFB49[0]), heb_0xFB49 }
};

static const uint16 lengthHebrewLP = (sizeof(hebrewLP)/sizeof(hebrewLP[0]));

#ifdef ENABLE_HEBREW_POSITIONING

static const uint8 lpPosTypeRange [] =
{
	LpBase,           
	LpPlaceBelowMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	LpPlaceBelowMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveLeft, 
	LpPlaceBelowRight,
	LpPlaceBelowMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveRight,
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	
	LpPlaceAboveRight,
	LpPlaceAboveLeft, 
	LpBase,	          
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveLeft, 
	LpPlaceBelowMid,  
	LpPlaceAboveMid,  
	LpPlaceAboveMid,  
	LpPlaceBelowRight,
	LpPlaceAboveLeft, 
	LpPlaceAboveMid,  
	
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceBelowMid,  
	LpPlaceAboveLeft, 
	LpBase,           
	LpPlaceBelowMid,  
	LpBase,           
	LpPlaceBelowMid,  
	LpBase,           
	LpPlaceAboveMid,  
	
	LpBase,           
	LpPlaceAboveRight,
	LpPlaceAboveLeft, 
	LpBase,           
	LpPlaceAboveMid,  
	LpPlaceBelowMid,  
	LpBase,           
	LpPlaceBelowMid,  
};
#endif 

typedef enum
{

	__HebCharClassOth    = 0x0, 
	__HebCharClassCan    = 0x1, 
    __HebCharClassPaP    = 0x2, 
    __HebCharClassCon    = 0x3, 
	__hoth__             = __HebCharClassOth,
	__hcan__             = __HebCharClassCan,
	__hpap__             = __HebCharClassPaP,
	__hcon__             = __HebCharClassCon

}HebrewCharTypes;

static const HebrewCharTypes hebrewCharTypes[] =
{
    
	__hoth__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__,
    
	__hcan__, __hcan__, __hoth__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__, __hcan__,
    
	__hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hoth__, __hpap__, __hpap__, __hpap__, __hpap__, __hpap__,
    
	__hpap__, __hpap__, __hpap__, __hpap__, __hpap__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__,
    
	__hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__,
    
	__hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hcon__, __hoth__, __hoth__, __hoth__, __hoth__, __hoth__,
    
	__hcon__, __hcon__, __hcon__, __hcon__, __hcon__
};


static const uint8 hebrewStateTable[][4] =
{

  { 1,  1,  1,  2  },
  { 0,  0,  0,  0  },
  { 0,  2,  3,  0  },
  { 0,  2,  3,  0  }
};

static const LPData *
getLPData (LLMUnicode unicode)
{
	const LPData * data;
	uint16 max = lengthHebrewLP;
	uint16 min = 0;
	uint16 mid;
	
	while(max > min)
	{
		mid = (uint16)((max + min) >> 1);
		
		data = &hebrewLP[mid];
		
		if(data->unicode == unicode)
		{
			return data;
		}
		else if(unicode < data->unicode)
		{
			max = mid;
		}
		else
		{
			min = (uint16)(mid + 1);
		}

	}

	return NULL;

}

static UniListNode *
getNextHebrewSyllable(UniListNode * pStart, UniListNode *pEnd)
{
    uint8 state = 0;
	LLMUnicode unicode;
	UniListNode * cNode = pStart;
	
	do
	{
		unicode = cNode->data.unicode;
		
        if((unicode < 0x0590) || (unicode > 0x05F4))
		{
			
			if(unicode == 0xFB49)
			{
				state = hebrewStateTable[state][__HebCharClassCon];
			}
			else
			{
				state = hebrewStateTable[state][0];
			}
		}
		else
		{
			
			state = hebrewStateTable[state][hebrewCharTypes[unicode - 0x0590]];
		}

        if (state == 0)
		{
            break;
        }

		RESET_SYLLABLE_START_END(cNode);
		
		cNode = cNode->next;

    }while(cNode != pEnd->next);

	SET_SYLLABLE_START(pStart);
	SET_SYLLABLE_END(cNode->prev);

    return cNode;
}


void
shapeHebrew ( PlaceHolder * ph)
{
	register UniListNode * cNode = ph->uStart;
	register UniListNode * pNode;
	register UniListNode * cNext;	
	register const LPData * data;
	register uint16 hIndex;
	uint16 mIndex;
	const uint16 * hElem;
	uint16 num;
	UniListNode * pEnd = ph->uEnd;
	GidListNode * gNode;
	LLMUnicode unicode;
	uint16 gid;
#ifdef ENABLE_HEBREW_POSITIONING
	GidListNode * gNode1;
	UniListNode * uNode1;
	UniListNode * uNode2;
	uint8 lastChar = 1;
	uint8 type = 0;	
#endif 
		
	do
	{
		
		cNext = getNextHebrewSyllable(cNode, pEnd);
		
		unicode = cNode->data.unicode;
		gNode = cNode->data.gLink;
		data = getLPData(unicode);
		
		pNode = NULL;
		
		if(data != NULL)
		{
			for(hIndex = 0; hIndex < data->num; hIndex ++)
			{
				hElem = data->data[hIndex];
				num = hElem[0];
				
				pNode = cNode->next;
				
				for(mIndex = 1; (mIndex <= num) && (pNode != pEnd->next); mIndex ++)
				{
					if(pNode->data.unicode != hElem[mIndex])
					{
						break;
					}

					pNode = pNode->next;

				}

				if(mIndex > num)
				{
					gid = LLM_GetGid(ph->llManager, hElem[num + 1]);
					
					
					if(gid != 0)
					{
						
						gNode = ph->cNode = cNode->data.gLink;
						
						
						replaceNumGlyphByOne(ph, gid, (uint16)(num + 1));
#ifdef ENABLE_BIDIR
						gNode->data.unidata = getUniDataValue(hElem[num + 1]);
#endif 
					}
					
					break;
					
				}
			}
		}

#ifdef ENABLE_HEBREW_POSITIONING	
		
		pNode = cNode;

		do
		{
			getMappingInfoU(pNode, ph->uStart, ph->uEnd, (*ph->gStart), (*ph->gEnd), &uNode1, &uNode2, &gNode, &gNode1 INCLUDE_ARG_GRACEFULLY(ph->llmEnv));
			
			if(gNode == gNode1)
			{
				unicode = pNode->data.unicode;
				
				if((unicode >= 0x0590) && (unicode <= 0x05C7))
				{
					type = lpPosTypeRange[unicode - 0x0590];

					if(type == LpBase)
					{
						gNode->data.relData = type;
						lastChar = 0;
					}
					else
					{
						if(lastChar == 0)
						{
							
							if((pNode->data.unicode == 0x05b9) && (pNode != ph->uStart) && (pNode->prev->data.unicode == 0x05dc))												
							{
								type = LpBase;
							}

							gNode->data.relData = type;

							lastChar = 1;
						}
						else
						{
							gNode->data.relData = LpBase;
						}

					}
				}
				else
				{
					gNode->data.relData = LpBase;
					
					if(((unicode >= 0x0590) && (unicode <= 0x05f4)) || ((unicode >=0xFB1D) && (unicode <= 0xFB4F)))
					{
						lastChar = 0;
					}
					else
					{
						lastChar = 1;
					}

				}
			}

			pNode = uNode2->next;

		}while (pNode != cNext);
#endif 
			
		cNode = cNext;

	}while(cNode != pEnd->next);

	
	LLM_CLIENT_ASSERT((cNode->prev->data.gLink == (*ph->gEnd)), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)ph)->llmEnv);

}

#endif 

#ifdef ENABLE_INDIC_SHAPING

#define IS_CONSONANT( uniType )			(uint8)((uniType & __CharFlagC) != 0)
#define IS_HALANT( uniType )			(uint8)((uniType & __CharClassMask) == __CharClassH)
#define IS_LENGTH_MARK( uniType )		(uint8)((uniType & __CharFlagLM) != 0)

#define IS_MATRA( uniType )				(uint8)(((uniType & __CharClassMask) >= __CharClassM) && ((uniType & __CharClassMask) <= __CharClassV3))

#define IS_NUKTA( uniType )				(uint8)((uniType & __CharClassMask) == __CharClassN)
#define IS_REPH( uniType )				(uint8)((uniType & __CharFlagReph) != 0)

#ifdef ENABLE_SHAPING_MULT_MATRA
#define IS_SPLIT_MATRA( uniType )		(uint8)((uniType & ScriptMatraShiftMask) != 0)
#endif 

#define IS_STRESS_MARK( uniType )		(uint8)((uniType & __CharClassMask) == __CharClassSM)
#define IS_VATTU( uniType )				(uint8)((uniType & __CharFlagV) != 0)
#define IS_VOWEL_MODIFIER( uniType )	(uint8)((uniType & __CharClassMask) == __CharClassVM)

#define HAS_POST_BELOW_FORM( uniType )	(uint8)((uniType & (__CharFlagPB | __CharFlagBB)) != 0)
#define HAS_POST_FORM( uniType )		(uint8)((uniType & __CharFlagPB) != 0)
#define HAS_BELOW_FORM( uniType )		(uint8)((uniType & __CharFlagBB) != 0)

#ifdef ENABLE_TIBETAN_SHAPING
#define IS_SUBJOINEDCONSONANT( uniType )		(uint8)((uniType & __CharClassSubJoint) == __CharClassSubJoint)
#define IS_SPLIT_CONSONANT( uniType )			(uint8)((uniType & ScriptConsonantShiftMask) != 0)
#endif 

typedef enum
{

	__CharClassO    = 0x0, 
	__CharClassVM   = 0x1, 
    __CharClassSM   = 0x2, 
    __CharClassVO   = 0x3, 
    __CharClassVO2  = 0x4,
    __CharClassC    = 0x5, 
    __CharClassCN   = 0x6, 
    __CharClassN    = 0x7, 
    __CharClassM    = 0x8, 
    __CharClassV1   = 0x9,
    __CharClassV2   = 0xA,
    __CharClassV3   = 0xB,
    __CharClassH    = 0xC, 
	__CharClassZWM  = 0xD,
#ifdef ENABLE_TIBETAN_SHAPING
	__CharClassSubJoint = 0xE, 
	__CharClassMAX  = 0xF,
#else
	__CharClassMAX  = 0xE,
#endif 
	
	__CharClassMask = 0xF

}IndicCharClassValues;

typedef enum
{
	__CharPosAft    = 0x00,
	__CharPosAbv    = 0x10,
	__CharPosBlw    = 0x20,
	__CharPosBfr    = 0x30,
	__CharPosMask   = 0x30

}IndicCharPosValues;


#define GET_INDIC_CHAR_POSITION( iCh ) ((iCh) & 0x30 )

typedef enum
{

	__CharFlagLM   = 0x0400,  
	__CharFlagPB   = 0x0800, 
	__CharFlagBB   = 0x1000, 
	__CharFlagV    = 0x2000,	
	__CharFlagReph = 0x4000,	
	__CharFlagC    = 0x8000,
	__CharFlagMask = 0xFF00

}IndicCharFlagValues;




#ifdef ENABLE_MATRA_ADJUST
#define ScriptHasMatraAdjust			1
#endif 


#define ScriptHasEyelashRa				2


#ifdef ENABLE_REPH_AFTER_BELOW
#define ScriptHasRephAfterBelow			4
#endif 


#ifdef ENABLE_MATRA_AFTER_BASE
#define ScriptHasMatrasAfterBase		8
#endif 

#ifdef ENABLE_SHAPING_MULT_MATRA
#define ScriptMatraShiftNum             16
#define ScriptMatraShiftMask            0xF0000
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
	
#define ScriptConsonantNum				16
#define ScriptConsonantShiftMask		0xF0000
#endif 

typedef enum
{

#ifdef ENABLE_SHAPING_MULT_MATRA
#endif 

    
    __oth__ = __CharClassO,
    __vma__ = __CharClassVM | __CharPosAbv,
    __vmp__ = __CharClassVM | __CharPosAft,
    __sma__ = __CharClassSM | __CharPosAbv,
    __smb__ = __CharClassSM | __CharPosBlw,
    __iv1__ = __CharClassVO, 
    __iv2__ = __CharClassVO2, 
    __cns__ = __CharClassC | __CharFlagC, 
    __cnn__ = __CharClassCN | __CharFlagC, 
    __nuk__ = __CharClassN, 
    __mat__ = __CharClassM, 
    __mbf__ = __mat__ | __CharPosBfr, 
    __mbl__ = __mat__ | __CharPosBlw, 
    __mab__ = __mat__ | __CharPosAbv, 
    __maf__ = __mat__ | __CharPosAft, 
    __lmk__ = __mat__ | __CharFlagLM, 
    __ma1__ = __CharClassV1 | __CharPosBfr,
    __ma2__ = __CharClassV1 | __CharPosAbv,
    __ma3__ = __CharClassV2 | __CharPosAft,
    __ml1__ = __CharClassV2 | __CharFlagLM,
    __ml2__ = __CharClassV3 | __CharFlagLM,
    __hal__ = __CharClassH,

#ifdef ENABLE_SHAPING_MULT_MATRA
	
    __mm1__ = __mat__ | (1 << ScriptMatraShiftNum),
    __mm2__ = __mat__ | (2 << ScriptMatraShiftNum),
    __mm3__ = __mat__ | (3 << ScriptMatraShiftNum),
    __mm4__ = __mat__ | (4 << ScriptMatraShiftNum),
    __mm5__ = __mat__ | (5 << ScriptMatraShiftNum),
#ifdef ENABLE_TIBETAN_SHAPING
	
	__mm6__ = __mat__ | (6 << ScriptMatraShiftNum),
    __mm7__ = __mat__ | (7 << ScriptMatraShiftNum),
    __mm8__ = __mat__ | (8 << ScriptMatraShiftNum),
    __mm9__ = __mat__ | (9 << ScriptMatraShiftNum),
    __mma__ = __mat__ | (10 << ScriptMatraShiftNum),
	__mmb__ = __mat__ | (11 << ScriptMatraShiftNum),
	__mmc__ = __mat__ | (12 << ScriptMatraShiftNum),
	__mmd__ = __mat__ | (13 << ScriptMatraShiftNum),
#endif 
#endif 

    
    __cbb__ = __cns__ | __CharFlagBB,
    __cpb__ = __cns__ | __CharFlagPB,
    __cvt__ = __cbb__ | __CharFlagV,
    __cr1__ = __cvt__ | __CharFlagReph,  
    __cr2__ = __cpb__ | __CharFlagReph,  
    __cr3__ = __cbb__ | __CharFlagReph,   

#ifdef ENABLE_TIBETAN_SHAPING
	
	__sjc__ = __CharClassSubJoint,
	__cn1__ = __CharClassC | (1 << ScriptConsonantNum),
	__cn2__ = __CharClassC | (2 << ScriptConsonantNum),
	__cn3__ = __CharClassC | (3 << ScriptConsonantNum),
	__cn4__ = __CharClassC | (4 << ScriptConsonantNum),
	__cn5__ = __CharClassC | (5 << ScriptConsonantNum),
	__cn6__ = __CharClassC | (6 << ScriptConsonantNum),
#endif 

}IndicCharTypeEnum;

#ifdef ENABLE_SHAPING_MULT_MATRA
typedef uint32 IndicCharTypes;
#else
typedef uint16 IndicCharTypes;
#endif 

#ifdef ENABLE_BENGALI_SHAPING
static const IndicCharTypes bengaliCharTypes[] =
{
    
	__oth__, __vma__, __vmp__, __vmp__, __oth__, __iv2__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __oth__, __iv2__,
    
	__iv1__, __oth__, __oth__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __cns__, __cbb__, __cns__, __cns__, __cpb__,
    
	__cr1__, __oth__, __cns__, __oth__, __oth__, __oth__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __nuk__, __oth__, __ma3__, __mbf__,
    
	__maf__, __mbl__, __mbl__, __mbl__, __mbl__, __oth__, __oth__, __ma1__, __mbf__, __oth__, __oth__, __mm1__, __mm2__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __ml1__, __oth__, __oth__, __oth__, __oth__, __cnn__, __cnn__, __oth__, __cnn__,
    
	__iv1__, __iv1__, __mat__, __mat__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__cns__, __cns__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_DEVANAGIRI_SHAPING

static const IndicCharTypes devanagiriCharTypes[] =
{
    
	__oth__, __vma__, __vma__, __vmp__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__,
    
	__iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cnn__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cr1__, __cnn__, __cns__, __cns__, __cnn__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __nuk__, __oth__, __maf__, __mbf__,
    
	__maf__, __mbl__, __mbl__, __mbl__, __mbl__, __mab__, __mab__, __mab__, __mab__, __maf__, __maf__, __maf__, __maf__, __hal__, __oth__, __oth__,
    
	__oth__, __sma__, __smb__, __sma__, __sma__, __oth__, __oth__, __oth__, __cnn__, __cnn__, __cnn__, __cnn__, __cnn__, __cnn__, __cnn__, __cnn__,
    
	__iv1__, __iv1__, __mbl__, __mbl__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__oth__
};
#endif 

#ifdef ENABLE_GUJRATI_SHAPING
static const IndicCharTypes gujratiCharTypes[] =
{
    
	__oth__, __vma__, __vma__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __iv1__, __oth__, __iv1__,
    
	__iv1__, __iv1__, __oth__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cr1__, __oth__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __nuk__, __oth__, __maf__, __mbf__,
    
	__maf__, __mbl__, __mbl__, __mbl__, __mbl__, __mab__, __oth__, __mab__, __mab__, __maf__, __oth__, __maf__, __maf__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__iv1__, __oth__, __mbl__, __mbl__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_GURMUKHI_SHAPING
static const IndicCharTypes gurmukhiCharTypes[] =
{
    
	__oth__, __vma__, __vma__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __oth__, __oth__, __oth__, __iv1__,
    
	__iv1__, __oth__, __oth__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __cbb__,
    
	__cvt__, __oth__, __cns__, __cns__, __oth__, __cbb__, __cns__, __oth__, __cns__, __cbb__, __oth__, __oth__, __nuk__, __oth__, __maf__, __mbf__,
    
	__maf__, __mbl__, __mbl__, __oth__, __oth__, __oth__, __oth__, __mab__, __mab__, __oth__, __oth__, __mab__, __mab__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __cnn__, __cnn__, __cnn__, __cnn__, __oth__, __cnn__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__vma__, __vma__, __cns__, __cns__, __oth__
};
#endif 

#ifdef ENABLE_KANNADA_SHAPING
static const IndicCharTypes kannadaCharTypes[] =
{
    
	__oth__, __oth__, __vmp__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __iv1__,
    
	__iv1__, __oth__, __iv1__, __iv1__, __iv1__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__,
    
	__cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __oth__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__,
    
	__cr3__, __cns__, __cbb__, __cbb__, __oth__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __oth__, __oth__, __oth__, __oth__, __maf__, __ma2__,
    
	__mm1__, __maf__, __ma3__, __lmk__, __lmk__, __oth__, __ma2__, __mm2__, __mm3__, __oth__, __mm4__, __mm5__, __mab__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __ml2__, __ml1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __cns__, __oth__,
    
	__iv1__, __iv1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_MALAYALAM_SHAPING
static const IndicCharTypes malayalamCharTypes[] =
{
    
	__oth__, __oth__, __vmp__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __iv1__, __iv1__,
    
	__iv1__, __oth__, __iv1__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cbb__,
    
	__cns__, __cns__, __cns__, __cbb__, __cns__, __cbb__, __cbb__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __cpb__,
    
	__cpb__, __cnn__, __cbb__, __cns__, __cns__, __cpb__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __oth__, __oth__, __ma3__, __maf__,
    
	__maf__, __maf__, __maf__, __maf__, __oth__, __oth__, __ma1__, __ma1__, __mbf__, __oth__, __mm1__, __mm2__, __mm3__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __ml1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__iv1__, __iv1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_ORIYA_SHAPING
static const IndicCharTypes oriyaCharTypes[] =
{
    
	__oth__, __vma__, __vma__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __oth__, __iv1__,
    
	__iv1__, __oth__, __oth__, __iv1__, __iv1__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cbb__, __cns__, __cns__, __cns__, __cbb__, __oth__, __cns__, __cns__, __cbb__, __cbb__, __cbb__, __cpb__,
    
	__cr1__, __oth__, __cbb__, __cbb__, __oth__, __oth__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __nuk__, __oth__, __ma3__, __mab__,
    
	
	__maf__, __mbl__, __mbl__, __mbl__, __oth__, __oth__, __oth__, __mbf__, __mm1__, __oth__, __oth__, __mm2__, __mm3__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __ml1__, __ml1__, __oth__, __oth__, __oth__, __oth__, __cnn__, __cnn__, __oth__, __cnn__,
    
	__iv1__, __iv1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__oth__, __cns__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_TAMIL_SHAPING
static const IndicCharTypes tamilCharTypes[] =
{
    
	
	__oth__, __oth__, __vma__, __oth__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __oth__, __oth__, __iv1__, __iv1__,
    
	__iv1__, __oth__, __iv1__, __iv1__, __iv1__, __cns__, __oth__, __oth__, __oth__, __cns__, __cns__, __oth__, __cns__, __oth__, __cns__, __cns__,
    
	__oth__, __oth__, __oth__, __cns__, __cns__, __oth__, __oth__, __oth__, __cns__, __cns__, __cns__, __oth__, __oth__, __oth__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __oth__, __oth__, __oth__, __oth__, __ma3__, __maf__,
    
	__mab__, __maf__, __maf__, __oth__, __oth__, __oth__, __ma1__, __ma1__, __mbf__, __oth__, __mm1__, __mm2__, __mm3__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __ml1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_TELUGU_SHAPING
static const IndicCharTypes teluguCharTypes[] =
{
    
	__oth__, __vmp__, __vmp__, __vmp__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __iv1__, __iv1__,
    
	__iv1__, __oth__, __iv1__, __iv1__, __iv1__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__,
    
	__cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __oth__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__,
    
	__cbb__, __cns__, __cbb__, __cbb__, __oth__, __cbb__, __cbb__, __cbb__, __cbb__, __cbb__, __oth__, __oth__, __oth__, __oth__, __mab__, __mab__,
    
	__mab__, __maf__, __maf__, __maf__, __maf__, __oth__, __ma2__, __mab__, __mm1__, __oth__, __mab__, __mab__, __mab__, __hal__, __oth__, __oth__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __mab__, __ml1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__iv1__, __iv1__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_SINHALA_SHAPING
static const IndicCharTypes sinhalaCharTypes[] =
{
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__,
    
	__iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __iv1__, __oth__, __oth__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__,
    
	__cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __oth__, __oth__,
    
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __oth__, __oth__, __oth__, __hal__, __oth__, __oth__, __oth__, __oth__, __maf__,
    
	__mab__, __mab__, __mab__, __mab__, __mbl__, __oth__, __mbl__, __oth__, __mbl__, __mbf__, __mm1__, __mbf__, __mm2__, __mm3__, __mm4__, __mbl__,
    
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
    
	__oth__, __oth__, __iv1__, __mbl__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
static const IndicCharTypes tibetanCharTypes[] = 
{
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __mbl__, __mbl__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __mbl__, __oth__, __mbl__, __oth__, __mab__, __oth__, __oth__, __oth__, __oth__, __maf__, __mbf__,
	
	__cns__, __cns__, __cns__, __cn1__, __cns__, __cns__, __cns__, __cns__, __oth__, __cns__, __cns__, __cns__, __cns__, __cn2__, __cns__, __cns__,
	
	__cns__, __cns__, __cn3__, __cns__, __cns__, __cns__, __cns__, __cn4__, __cns__, __cns__, __cns__, __cns__, __cn5__, __cns__, __cns__, __cns__,
	
	__cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cns__, __cn6__, __cns__, __oth__, __oth__, __oth__, __oth__, __oth__,
	
	__oth__, __mbl__, __mab__, __mm1__, __mbl__, __mm2__, __mm3__, __mm4__, __mm5__, __mm6__, __mab__, __mab__, __mab__, __mab__, __vma__, __vmp__,
	
	__mab__, __mm7__, __mab__, __mab__, __mbl__, __oth__, __mab__, __mab__, __oth__, __oth__, __oth__, __oth__, __oth__, __mbl__, __mbl__, __mbl__,
	
	__sjc__, __sjc__, __sjc__, __mm8__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __mm9__, __sjc__, __sjc__,
	
	__sjc__, __sjc__, __mma__, __sjc__, __sjc__, __sjc__, __sjc__, __mmb__, __sjc__, __sjc__, __sjc__, __sjc__, __mmc__, __sjc__, __sjc__, __sjc__,
	
	__sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __sjc__, __mmd__, __sjc__, __sjc__, __sjc__, __oth__, __oth__, __oth__,
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __mbl__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__,
	
	__oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__, __oth__
};
#endif 

typedef uint16 SplitMatra[3];

typedef struct
{
	
	const IndicCharTypes * charTypes;	
	uint16 start;						
	uint16 end;							
	uint8  props;						
	uint8  postBaseMax;               
	LLMScriptName script;				
	const uint16 (* matraArray)[3];		
	uint16 maxExp;						

}IndicScriptType;

typedef struct
{

	UniListNode * uniMatraBef;
#ifdef ENABLE_MATRA_ADJUST
	GidListNode * gidMatraBef;
#endif 
	UniListNode * uniMatraBlw;
	UniListNode * uniMatraAbv;
	UniListNode * uniMatraAft;
	UniListNode * uniLengthMk;
	UniListNode * uniVowelAbv;
	UniListNode * uniVowelAft;
	UniListNode * uniStressAbv;
	UniListNode * uniStressBlw;
#ifdef ENABLE_TIBETAN_SHAPING
	UniListNode * uniSubJointCons;
	UniListNode * uniSecondMatraBlw;
#endif 

#ifdef ENABLE_SHAPING_MULT_MATRA
	uint16 unicodeMatraBef;
	uint16 unicodeMatraBlw;
	uint16 unicodeMatraAbv;
	uint16 unicodeMatraAft;
	uint16 unicodeLengthMk;
#ifdef ENABLE_SINHALA_SHAPING
	
	uint16 unicodeSecondMatraAft;
#endif 
#ifdef ENABLE_TIBETAN_SHAPING
	uint16 unicodeSubJointCons;
	uint16 unicodeSecondMatraBlw;
#endif 
#endif 
		
	const LLMFeatureTag * stressTags;
    const LLMFeatureTag * vowelTags;
	const LLMFeatureTag * matraTags;

}IndicOutputLocator;

static const IndicOutputLocator NewOutLocator  =
{
    NULL     ,
#ifdef ENABLE_MATRA_ADJUST
	NULL	 ,
#endif 
    NULL     ,
    NULL     ,
    NULL     ,
    NULL     ,
    NULL     ,
    NULL     ,
    NULL     ,
    NULL     ,
#ifdef ENABLE_TIBETAN_SHAPING
	NULL	 ,
	NULL	 ,
#endif 

#ifdef ENABLE_SHAPING_MULT_MATRA
	0,      
	0,      
	0,      
	0,      
	0,      
#ifdef ENABLE_SINHALA_SHAPING
	0,		
#endif 
#ifdef ENABLE_TIBETAN_SHAPING
	0,		
	0,		
#endif 
#endif 
	
	NULL  ,
    NULL  ,
	NULL 
};

#ifdef ENABLE_SHAPING_MULT_MATRA

#ifdef ENABLE_BENGALI_SHAPING
static const uint16 BengaliMatraTable[][3] =
{
	{0x09C7 , 0x09BE , 0      }, 
	{0x09C7 , 0x09D7 , 0      }  
};
#endif 

#ifdef ENABLE_KANNADA_SHAPING
static const uint16 KannadaMatraTable[][3] =
{
	{0x0CBF , 0x0CD5 , 0      }, 
	{0x0CC6 , 0x0CD5 , 0      }, 
	{0x0CC6 , 0x0CD6 , 0      }, 
	{0x0CC6 , 0x0CC2 , 0      }, 
    {0x0CC6 , 0x0CC2 , 0x0CD5 }  
};
#endif 

#ifdef ENABLE_MALAYALAM_SHAPING
static const uint16 MalayalamMatraTable[][3] =
{
	{0x0D46 , 0x0D3E , 0   }, 
	{0x0D47 , 0x0D3E , 0   }, 
	{0x0D46 , 0x0D57 , 0   }  
};
#endif 

#ifdef ENABLE_ORIYA_SHAPING
static const uint16 OriyaMatraTable[][3] =
{
	{0x0B47 , 0x0B56 , 0      }, 
	{0x0B47 , 0x0B3E , 0      }, 
	
	{0x0B47 , 0x0B57 , 0 }  
};
#endif 

#ifdef ENABLE_TAMIL_SHAPING
static const uint16 TamilMatraTable[][3] =
{
	{0x0BC6 , 0x0BBE , 0      }, 
	{0x0BC7 , 0x0BBE , 0      }, 
	{0x0BC6 , 0x0BD7 , 0      }  
};
#endif 

#ifdef ENABLE_TELUGU_SHAPING
static const uint16 TeluguMatraTable[][3] =
{
	{0x0C46 , 0x0C56 , 0   } 
};
#endif 

#ifdef ENABLE_SINHALA_SHAPING
static const uint16 SinhalaMatraTable[][3] =
{
	{0x0DD9 , 0x0DCA , 0      }, 
	{0x0DD9 , 0x0DCF , 0      }, 
	{0x0DD9 , 0x0DCF , 0x0DCA  }, 
	{0x0DD9 , 0x0DDF , 0      }  
};
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
static const uint16 TibetanMatraTable[][3] = 
{
	{0x0F71 , 0x0F72 , 0		     }, 
	{0x0F71 , 0x0F74 , 0		     }, 
	{0x0FB2 , 0x0F80 , 0		     }, 
	{0x0FB2 , 0x0F71 , 0x0F80 	   }, 
	{0x0FB3 , 0x0F80 , 0		     }, 
	{0x0FB3 , 0x0F71 , 0x0F80 	   }, 
	{0x0F71 , 0x0F80 , 0		     }, 
	{0x0F92 , 0x0Fb7 , 0		     }, 
	{0x0F9c , 0x0FB7 , 0		     }, 
	{0x0FA1 , 0x0FB7 , 0		     }, 
	{0x0FA6 , 0x0FB7 , 0		     }, 
	{0x0FAB , 0x0FB7 , 0		     }, 
	{0x0F90 , 0x0FB5 , 0		     }, 
};


static const uint16 TibetanConsonantTable[][3] = 
{
	{0x0F42 , 0x0FB7 , 0		     }, 
	{0x0F4C , 0x0FB7 , 0		     }, 
	{0x0F51 , 0x0FB7 , 0		     }, 
	{0x0F56 , 0x0FB7 , 0		     }, 
	{0x0F5B , 0x0FB7 , 0		     }, 
	{0x0F40 , 0x0FB5 , 0		     }, 
};
#endif 

#endif 

static const IndicScriptType IndicScriptsArray [] =
{

	
#ifdef ENABLE_BENGALI_SHAPING
	{
		&bengaliCharTypes[0],
		0x0980, 0x09FA,
		ScriptHasRephAfterBelow, 0x7F,
		LLM_SCR_BENGALI,
		BengaliMatraTable,
		3 
	},
#endif 

	
#ifdef ENABLE_DEVANAGIRI_SHAPING
	{
		&devanagiriCharTypes[0],
		0x0900, 0x0970,
		ScriptHasEyelashRa, 0x7F,
		LLM_SCR_DEVANAGARI,
		NULL, 
		2 
	},
#endif 

#ifdef ENABLE_GUJRATI_SHAPING
	{
		&gujratiCharTypes[0],
		0x0A80, 0x0AF1,
		0, 0x7F,
		LLM_SCR_GUJARATI,
		NULL, 
		2 
	},
#endif 

#ifdef ENABLE_GURMUKHI_SHAPING
	{
		&gurmukhiCharTypes[0],
		0x0A00, 0x0A74,
		0, 0x7F,
		LLM_SCR_GURMUKHI,
		NULL, 
		2 
	},
#endif 

#ifdef ENABLE_KANNADA_SHAPING
	{
		&kannadaCharTypes[0],
		0x0C80, 0x0CEF,
		ScriptHasMatrasAfterBase, 3,
		LLM_SCR_KANNADA,
		KannadaMatraTable,
		4 
	},
#endif 

#ifdef ENABLE_TAMIL_SHAPING
	{
		&tamilCharTypes[0],
		0x0B80, 0x0BFA,
		ScriptHasMatraAdjust, 0x7F,
		LLM_SCR_TAMIL,
		TamilMatraTable,
		3 
	},
#endif 

#ifdef ENABLE_TELUGU_SHAPING
	{
		&teluguCharTypes[0],
		0x0C00, 0x0C6F,
		ScriptHasMatrasAfterBase, 0x7F,
		LLM_SCR_TELUGU,
		TeluguMatraTable,
		3 
	},
#endif 

#ifdef ENABLE_MALAYALAM_SHAPING
	{
		&malayalamCharTypes[0],
		0x0D00, 0x0D6F,
		ScriptHasMatraAdjust, 0x7F,
		LLM_SCR_MALAYALAM,
		MalayalamMatraTable,
		3 
	},
#endif 

#ifdef ENABLE_ORIYA_SHAPING
	{
		&oriyaCharTypes[0],
		0x0B00, 0x0B77,
		ScriptHasRephAfterBelow, 0x7F,
		LLM_SCR_ORIYA,
		OriyaMatraTable,
		3 
	},
#endif 

#ifdef ENABLE_SINHALA_SHAPING
	{
		&sinhalaCharTypes[0],
		0x0D80, 0x0DFF,
		ScriptHasMatrasAfterBase, 0x7F,
		LLM_SCR_SINHALA,
		SinhalaMatraTable,
		4 
	},
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
	{
		&tibetanCharTypes[0],
		0x0F00, 0x0FDA,
		0, 0xDB,
		LLM_SCR_TIBETAN,
		TibetanMatraTable,
		4 
	},
#endif 

};

static const uint16 IndicScriptsArrayLength = sizeof(IndicScriptsArray)/sizeof(IndicScriptsArray[0]);

static const IndicScriptType *
getIndicScriptClassType(register int script)
{
	register uint16 index;

	for(index = 0; index < IndicScriptsArrayLength; index ++)
	{
		if((LLMScriptName)script == IndicScriptsArray[index].script)
		{
			return &IndicScriptsArray[index];
		}

    }

    return NULL;

}

static IndicCharTypes
getIndicCharType(const IndicScriptType * script,  register LLMUnicode unicode)
{
	
	if ((unicode >= script->start) && (unicode <= script->end))
	{
		
		return script->charTypes[unicode - script->start];
	}
	else
	{
		if (unicode == UNICODE_ZWJ)
		{
			return (uint32)(__CharFlagC | __CharClassZWM);
		}

		if (unicode == UNICODE_ZWNJ)
		{
			return (uint32)(__CharClassZWM);
		}

	}

	
	return __CharClassO;

}




static const uint8 stateTable[][__CharClassMAX] =
{

  { 1, 1, 1, 5, 8, 3, 2, 1, 5, 9, 5, 1, 1, 1 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 5, 9, 5, 5, 4, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 2, 5, 9, 5, 5, 4, 0 },
  { 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 7 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 10,5, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 }

};


static UniListNode *
getNextSyllable(const IndicScriptType * script, UniListNode * pStart, UniListNode *pEnd)
{
    uint8 state = 0;
	uint8 index = 0;
	IndicCharTypes uniType;
	UniListNode * cNode = pStart;

	SET_SYLLABLE_START(cNode);

	do
	{
		uniType = (IndicCharTypes)(getIndicCharType(script, cNode->data.unicode) & __CharClassMask);

        state = stateTable[state][uniType];

        if (state == 0)
		{
            break;
        }

		RESET_SYLLABLE_START_END(cNode);

		cNode = cNode->next;
		index ++;

    }while((cNode != pEnd->next) && (index < LLM_MAX_UNI_SET));

	SET_SYLLABLE_START(pStart);
	SET_SYLLABLE_END(cNode->prev);

    return cNode;

}


static const LLMFeatureTag IndicTagArray_0 [] =
{
	
	{ GSUBPOS_NUKT,		1 }, 
	{ GSUBPOS_AKHN,		1 },
	{ GSUBPOS_RPHF,		1 },
	{ GSUBPOS_BLWF,		1 },
	{ GSUBPOS_HALF,		1 },
	{ GSUBPOS_PSTF,		1 },
    { GSUBPOS_VATU,		1 },
	{ GSUBPOS_PRES,		1 },
	{ GSUBPOS_BLWS,		1 },
	{ GSUBPOS_ABVS,		1 },
	{ GSUBPOS_PSTS,		1 },
	{ GSUBPOS_HALN,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag IndicTagArray_1 [] =
{
	
	{ GSUBPOS_NUKT,		1 },
	{ GSUBPOS_AKHN,		1 },
	{ GSUBPOS_RPHF,		0 },
	{ GSUBPOS_BLWF,		1 },
	{ GSUBPOS_HALF,		1 },
	{ GSUBPOS_PSTF,		1 },
	{ GSUBPOS_VATU,		1 },
	{ GSUBPOS_PRES,		1 },
	{ GSUBPOS_BLWS,		1 },
	{ GSUBPOS_ABVS,		1 },
	{ GSUBPOS_PSTS,		1 },
	{ GSUBPOS_HALN,		1 },
	{ MAX_FEATURE_NAME, 0 }
};


static const LLMFeatureTag IndicTagArray_2 [] =
{
	
	{ GSUBPOS_NUKT,		1 },
	{ GSUBPOS_AKHN,		1 },
	{ GSUBPOS_RPHF,		0 },
	{ GSUBPOS_BLWF,		0 },
	{ GSUBPOS_HALF,		1 },
	{ GSUBPOS_PSTF,		1 },
	{ GSUBPOS_VATU,		1 },
	{ GSUBPOS_PRES,		1 },
	{ GSUBPOS_BLWS,		1 },
	{ GSUBPOS_ABVS,		1 },
	{ GSUBPOS_PSTS,		1 },
	{ GSUBPOS_HALN,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag IndicTagArray_3 [] =
{
	
	{ GSUBPOS_NUKT,		1 },
	{ GSUBPOS_AKHN,		1 },
	{ GSUBPOS_RPHF,		0 },
	{ GSUBPOS_BLWF,		0 },
	{ GSUBPOS_HALF,		0 },
	{ GSUBPOS_PSTF,		1 },
	{ GSUBPOS_VATU,		1 },
	{ GSUBPOS_PRES,		1 },
	{ GSUBPOS_BLWS,		1 },
	{ GSUBPOS_ABVS,		1 },
	{ GSUBPOS_PSTS,		1 },
	{ GSUBPOS_HALN,		1 },
	{ MAX_FEATURE_NAME, 0 }
};

static const LLMFeatureTag IndicTagArray_4 [] =
{
	
	{ GSUBPOS_NUKT,		1 },
	{ GSUBPOS_AKHN,		1 },
	{ GSUBPOS_RPHF,		0 },
	{ GSUBPOS_BLWF,		0 },
	{ GSUBPOS_HALF,		0 },
	{ GSUBPOS_PSTF,		0 },
	{ GSUBPOS_VATU,		1 },
	{ GSUBPOS_PRES,		1 },
	{ GSUBPOS_BLWS,		1 },
	{ GSUBPOS_ABVS,		1 },
	{ GSUBPOS_PSTS,		1 },
	{ GSUBPOS_HALN,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag * const IndicTagOrder = IndicTagArray_0;

static const LLMFeatureTag * const IndicTagArray [] =
{
	(const LLMFeatureTag *)&IndicTagArray_0[0],
	(const LLMFeatureTag *)&IndicTagArray_1[0],
	(const LLMFeatureTag *)&IndicTagArray_2[0],
	(const LLMFeatureTag *)&IndicTagArray_3[0],
	(const LLMFeatureTag *)&IndicTagArray_4[0]

};


static const LLMFeatureTag IndicGposTagArray [] =
{
	{ GSUBPOS_BLWM,		1 },
	{ GSUBPOS_ABVM,		1 },
	{ GSUBPOS_DIST,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

#ifdef ENABLE_TIBETAN_SHAPING
static const LLMFeatureTag TibetanGsubTagArray [] =
{
	{ GSUBPOS_CCMP,		1 }, 
	{ GSUBPOS_ABVS,		1 }, 
	{ GSUBPOS_BLWS,		1 }, 
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag TibetanGposTagArray [] =
{
	{ GSUBPOS_ABVM,		1 },
	{ GSUBPOS_BLWM,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag * const TibetanTagOrder = &TibetanGsubTagArray[0];

static const uint8 stateTableTibetan[][__CharClassMAX] =
{

  { 1, 1, 1, 5, 8, 3, 2, 1, 5, 9, 5, 1, 1, 1, 1 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 5, 9, 5, 5, 4, 0, 1 },
  { 0, 6, 1, 0, 0, 0, 0, 2, 5, 9, 5, 5, 4, 0, 1 },
  { 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 7, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 10,5, 0, 0, 0 },
  { 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0 }

};
static IndicCharTypes
getTibetanCharType(const IndicScriptType * script,  register LLMUnicode unicode)
{
	
	if ((unicode >= script->start) && (unicode <= script->end))
	{
		
		return script->charTypes[unicode - script->start];
	}
	else
	{
		if (unicode == UNICODE_ZWJ)
		{
			return (uint32)(__CharFlagC | __CharClassZWM);
		}

		if (unicode == UNICODE_ZWNJ)
		{
			return (uint32)(__CharClassZWM);
		}

	}

	
	return __CharClassO;

}

static UniListNode *
getNextTibetanSyllable(const IndicScriptType * script, UniListNode * pStart, UniListNode *pEnd)
{
    uint8 state = 0;
	uint8 index = 0;
	IndicCharTypes uniType;
	UniListNode * cNode = pStart;
	IndicCharTypes charType = 0;
	LLMUnicode prevUni = 0;

	SET_SYLLABLE_START(cNode);

	do
	{
		charType = (IndicCharTypes)(getTibetanCharType(script, cNode->data.unicode));
		uniType = (IndicCharTypes)(charType & __CharClassMask);

        state = stateTableTibetan[state][uniType];

		
		if((prevUni != 0) && (prevUni != 0x0F71) && (!IS_SPLIT_MATRA(charType)) && (uniType == (__mbl__ & __CharClassMask)))
		{
			state = 0;
		}

        if (state == 0)
		{
            break;
        }

		RESET_SYLLABLE_START_END(cNode);

		prevUni = cNode->data.unicode;
		cNode = cNode->next;
		index ++;

    }while((cNode != pEnd->next) && (index < LLM_MAX_UNI_SET));

	SET_SYLLABLE_START(pStart);
	SET_SYLLABLE_END(cNode->prev);

    return cNode;
}
#endif 

static GidListNode * 
setIndicChar( PlaceHolder * ph, GidListNode * outNode, UniListNode * uniNode, const LLMFeatureTag * indicTag, uint16 altUnicode )
{															
	
	{
		if(altUnicode == 0)
		{
			
#if (defined ENABLE_HEBREW_SHAPING) && (defined ENABLE_BIDI_MIRRORING)
			outNode->data.gid = (LLMGid)LLM_GetGid(ph->llManager, (LLMUnicode)LLM_Get_Mirror_Unicode(uniNode, ph->llmEnv));
#else
			outNode->data.gid = (LLMGid)LLM_GetGid(ph->llManager, uniNode->data.unicode);			
#endif 
		}
		else
		{
			outNode->data.gid = LLM_GetGid(ph->llManager, altUnicode);
		}

		outNode->data.gsubTags = (LLMFeatureTag *)indicTag;			
		outNode = outNode->next;							
	}

	return outNode;

}

static GidListNode *  
addIndicChar( PlaceHolder * ph, GidListNode * outNode, UniListNode * uniNode, 
					  uint16 unicode, const LLMFeatureTag * indicTag, int flagBefore )
{
	
	{
		GidListNode * cNode;
		
		if(flagBefore == 1)
		{
			cNode = addBeforeGidListNode(outNode, ph->gHead, ph->gTail, ph->gStart, ph->gEnd,ph->gListMan);
			
			uniNode->data.gLink = cNode;
#ifdef ENABLE_BIDIR
			
			cNode->data.bLevel = outNode->data.bLevel;
			cNode->data.unidata = outNode->data.unidata;

			if(outNode->data.dPrev != NULL)
			{
				outNode->data.dPrev->data.dNext = cNode;
			}
			cNode->data.dPrev = outNode->data.dPrev;
			cNode->data.dNext = outNode;
			outNode->data.dPrev = cNode;
#endif 
		}
		else
		{
			cNode = addAfterGidListNode(outNode->prev, ph->gHead, ph->gTail, ph->gStart, ph->gEnd,ph->gListMan);
			cNode->data.uLink = uniNode;
#ifdef ENABLE_BIDIR
			
			cNode->data.bLevel = outNode->prev->data.bLevel;
			cNode->data.unidata = outNode->prev->data.unidata;

			if(outNode->prev->data.dNext != NULL)
			{
				outNode->prev->data.dNext->data.dPrev = cNode;
			}
			cNode->data.dNext = outNode->prev->data.dNext;
			outNode->prev->data.dNext = cNode;
			cNode->data.dPrev = outNode->prev;
#endif 
		}

		
		ph->numGlyphCountAdjust = (uint16)(ph->numGlyphCountAdjust + 1);
		cNode->data.uLink = uniNode;
		cNode->data.gid = LLM_GetGid(ph->llManager, unicode);
		cNode->data.gsubTags = (LLMFeatureTag *)indicTag;

        outNode = cNode->next;
	}

	return outNode;
}

#ifdef ENABLE_SHAPING_MULT_MATRA
#define LLM_SET_INDIC_CHAR(__p, __o, __u, __m, __uni) setIndicChar(__p, __o, __u, __m, __uni)
#define LLM_CHECK_UNI_CONDITION(__uni)																			\
			else if(__uni != 0)																					\
			{																									\
				outIndex = addIndicChar(placer, outIndex, outIndex->data.uLink, __uni, outLoc->matraTags, 0);	\
			}
#else
#define LLM_SET_INDIC_CHAR(__p, __o, __u, __m, __uni) setIndicChar(__p, __o, __u, __m, 0)
#define LLM_CHECK_UNI_CONDITION(__uni)
#endif 

#ifdef ENABLE_MATRA_ADJUST
#define LLM_SET_MATRA_ADJ(__outloc__, __outindex__)			\
	if(adjMpre)												\
	{														\
		__outloc__->gidMatraBef = __outindex__;				\
	}
#else
#define LLM_SET_MATRA_ADJ(__outloc__, __outindex__)
#endif 

#define setMatraBef( outLoc )																									\
	{																															\
		if ( outLoc->uniMatraBef != NULL )																						\
		{																														\
			LLM_SET_MATRA_ADJ(outLoc, outIndex);																				\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniMatraBef, outLoc->matraTags, outLoc->unicodeMatraBef);	\
		}																														\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeMatraBef)																		\
	}

#define setMatraBlw( outLoc )																									\
	{																															\
		if (outLoc->uniMatraBlw != NULL)																						\
		{																														\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniMatraBlw, outLoc->matraTags, outLoc->unicodeMatraBlw);	\
		}																														\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeMatraBlw)																		\
	}

#define setMatraAbv( outLoc )																									\
	{																															\
		if (outLoc->uniMatraAbv != NULL)																						\
		{																														\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniMatraAbv, outLoc->matraTags, outLoc->unicodeMatraAbv);	\
		}																														\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeMatraAbv)																		\
	}

#define setMatraAft( outLoc )																									\
	{																															\
		if (outLoc->uniMatraAft != NULL)																						\
		{																														\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniMatraAft, outLoc->matraTags, outLoc->unicodeMatraAft);	\
		}																														\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeMatraAft)																		\
	}

#define setLengthMk( outLoc )																									\
	{																															\
		if (outLoc->uniLengthMk != NULL)																						\
		{																														\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniLengthMk, outLoc->matraTags, outLoc->unicodeLengthMk);	\
		}																														\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeLengthMk)																		\
    }


#define setVowelAbv( outLoc )																		\
    {																								\
        if (outLoc->uniVowelAbv != NULL)															\
		{																							\
            outIndex = setIndicChar(placer, outIndex, outLoc->uniVowelAbv, outLoc->vowelTags, 0);	\
		}																							\
	}


#define setVowelAft( outLoc )																		\
	{																								\
		if (outLoc->uniVowelAft != NULL)															\
		{																							\
			outIndex = setIndicChar(placer, outIndex, outLoc->uniVowelAft, outLoc->vowelTags, 0);	\
		}																							\
	}


#define setStressAbv( outLoc )																		\
	{																								\
		if (outLoc->uniStressAbv != 0)																\
		{																							\
			outIndex = setIndicChar(placer, outIndex, outLoc->uniStressAbv, outLoc->stressTags, 0);	\
		}																							\
	}


#define setStressBlw( outLoc )																		\
	{																								\
		if (outLoc->uniStressBlw != 0)																\
		{																							\
			outIndex = setIndicChar(placer, outIndex, outLoc->uniStressBlw, outLoc->stressTags, 0);	\
		}																							\
	}

#ifdef ENABLE_SINHALA_SHAPING

#define setSecondMatraAft( outLoc )																								\
	if(outLoc->unicodeSecondMatraAft != 0)																						\
	{																															\
		outIndex = addIndicChar(placer, outIndex, outIndex->data.uLink, outLoc->unicodeSecondMatraAft, outLoc->matraTags, 0);	\
	}
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
#define setSecondMatraBlw( outLoc )																									\
	{																																\
		if (outLoc->uniSecondMatraBlw != NULL)																						\
		{																															\
			outIndex = LLM_SET_INDIC_CHAR(placer, outIndex, outLoc->uniSecondMatraBlw, outLoc->matraTags, outLoc->unicodeMatraBlw);	\
		}																															\
		LLM_CHECK_UNI_CONDITION(outLoc->unicodeSecondMatraBlw)																		\
	}

#define setSubjoinedCons( outLoc )																									\
	{																																\
		if (outLoc->unicodeSubJointCons != 0)																						\
		{																															\
			outIndex->data.gid = (LLMGid)LLM_GetGid(placer->llManager, outLoc->unicodeSubJointCons);									\
			outIndex->data.gsubTags = (LLMFeatureTag *)outLoc->matraTags;															\
			outIndex = outIndex->next;																								\
		}																															\
																			\
	}
#endif 

static void noteMatra( IndicOutputLocator * outLoc, uint32 type, UniListNode * cNode, uint16 multiMatraUnicode)
{
	if (IS_LENGTH_MARK(type))
	{
		outLoc->uniLengthMk = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
		outLoc->unicodeLengthMk = multiMatraUnicode;
#else
		UNUSED(multiMatraUnicode);
#endif 
	}
	else
	{
			switch (GET_INDIC_CHAR_POSITION(type))
			{
				case __CharPosBfr:
					outLoc->uniMatraBef = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
			outLoc->unicodeMatraBef = multiMatraUnicode;
#endif 
					break;
				case __CharPosBlw:
					{
#ifdef ENABLE_TIBETAN_SHAPING
						if(outLoc->uniMatraBlw != NULL)
						{
							outLoc->uniSecondMatraBlw = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
							outLoc->unicodeSecondMatraBlw = multiMatraUnicode;
#endif 
						}
						else
#endif 
						{
							outLoc->uniMatraBlw = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
							outLoc->unicodeMatraBlw = multiMatraUnicode;
#endif 
						}
					}
					break;
				case __CharPosAbv:
					outLoc->uniMatraAbv = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
					outLoc->unicodeMatraAbv = multiMatraUnicode;
#endif 
					break;
				case __CharPosAft:
					outLoc->uniMatraAft = cNode;
#ifdef ENABLE_SHAPING_MULT_MATRA
#ifdef ENABLE_SINHALA_SHAPING
					if(outLoc->unicodeMatraAft != 0)
					{
						outLoc->unicodeSecondMatraAft = multiMatraUnicode;
					}
					else
#endif 
					{
						outLoc->unicodeMatraAft = multiMatraUnicode;
					}
#endif 
					break;
				default:
					break;
			}
		}
}



static int8 
leftDist (UniListNode * uNode, UniListNode * sNode, UniListNode * bNode)
{
    
	int8 distNode = 0;

	while( (sNode != uNode) && (sNode != bNode))
	{
		distNode ++;
		sNode = sNode->prev;
	}

	if((sNode == bNode) && (bNode != uNode))
	{
		distNode = -1;
	}

	return distNode;

}


void
shapeIndic( int scriptID, PlaceHolder * placer)
{
	const IndicScriptType * script = getIndicScriptClassType(scriptID);
	IndicOutputLocator * outLoc;

#ifdef ENABLE_SHAPING_MULT_MATRA
	
	uint8 flagNeedToMerge = 0;
	
#endif 

	UniListNode * sBoundary;
	UniListNode * uniIndex = placer->uStart;
	UniListNode * matraIndex = NULL;
	UniListNode * sIndex;
	IndicCharTypes uniType;
	GidListNode * outIndex;
	UniListNode * baseIndex;
	UniListNode * postBase;
	int32 postBaseMax ;
	UniListNode * aIndex;
	UniListNode * cNode;
	uint16 sLength;
	UniListNode * lastIndex;
	UniListNode * bIndex;
	uint8 vattuFlag ;
	uint8 bbFlag ;
	uint8 lastVattu;
	int8 nodeDist;
#ifdef ENABLE_MATRA_ADJUST
	uint8 adjMpre = 0;
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
	const uint16 * mConsArray = NULL;
#endif 

	const LLMFeatureTag * featureTag_0 = NULL;
	const LLMFeatureTag * featureTag_1 = NULL;
	const LLMFeatureTag * featureTag_2 = NULL;
	const LLMFeatureTag * featureTag_3 = NULL;
	const LLMFeatureTag * featureTag_4 = NULL;
	
	
#ifdef ENABLE_MATRA_ADJUST
	
	PH_RESET_MPRE(placer);
	
	if(script->props & ScriptHasMatraAdjust)
	{
		adjMpre = 1;
	}
#endif 

	
	if(placer->outLoc == NULL)
	{
		placer->outLoc = (uint8 *)tsi_AllocMem( placer->mem, sizeof(IndicOutputLocator));
	}

	
	outLoc = (IndicOutputLocator *)placer->outLoc;

	
	outIndex = (*placer->gStart);

	
	while(uniIndex != placer->uEnd->next)
	{
		
		outIndex = uniIndex->data.gLink;
		
 

		
		*outLoc = NewOutLocator;
		
		

		
#ifdef ENABLE_TIBETAN_SHAPING
		if(script->script == LLM_SCR_TIBETAN)
		{
			featureTag_0 = (LLMFeatureTag *)&TibetanTagOrder[0];
			featureTag_1 = featureTag_0;
			featureTag_2 = featureTag_0;
			featureTag_3 = featureTag_0;
			featureTag_4 = featureTag_0;
			sBoundary = getNextTibetanSyllable(script, uniIndex, placer->uEnd);
		}
		else
#endif 
		{
			featureTag_0 = (LLMFeatureTag *)IndicTagArray[0];
			featureTag_1 = (LLMFeatureTag *)IndicTagArray[1];
			featureTag_2 = (LLMFeatureTag *)IndicTagArray[2];
			featureTag_3 = (LLMFeatureTag *)IndicTagArray[3];
			featureTag_4 = (LLMFeatureTag *)IndicTagArray[4];
			sBoundary = getNextSyllable(script, uniIndex, placer->uEnd);
		}

		
		sIndex = sBoundary;

		
		uniType = getIndicCharType(script, sIndex->prev->data.unicode);

        if (IS_STRESS_MARK(uniType) )
		{
   			sIndex = sIndex->prev;

			
			outLoc->stressTags  = featureTag_1;

			
			switch (GET_INDIC_CHAR_POSITION(uniType))
			{

			case __CharPosAbv:
				outLoc->uniStressAbv = sIndex;
				break;

			case __CharPosBlw:
				outLoc->uniStressBlw = sIndex;
				break;

			default:
				
				break;
			}

        }


		
		if((sIndex != sBoundary) && (sIndex != placer->uStart))
		{
			uniType = getIndicCharType(script, sIndex->prev->data.unicode);
		}

        if (IS_VOWEL_MODIFIER(uniType))
		{
			
			sIndex = sIndex->prev;

			
			outLoc->vowelTags  = featureTag_1;

			
			switch (GET_INDIC_CHAR_POSITION(uniType))
			{
			case __CharPosAbv:
				outLoc->uniVowelAbv = sIndex;
				break;

			case __CharPosAft:
				outLoc->uniVowelAft = sIndex;
				break;

			default:
				
				break;
			}

        }

		
		if(sIndex != placer->uStart)
		{
			
			matraIndex = sIndex->prev;
			
			do
			{
				uniType = getIndicCharType(script, matraIndex->data.unicode);
				
				outLoc->matraTags  = featureTag_1;
				
				if (IS_MATRA(uniType))
				{
#ifdef ENABLE_SHAPING_MULT_MATRA
				    
					if (IS_SPLIT_MATRA(uniType))
					{
						const uint16 * mArray;
						int i;
						
						flagNeedToMerge = 1;

						LLM_CLIENT_ASSERT((script->matraArray != NULL), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
						
#ifndef ENABLE_TIBETAN_SHAPING
						LLM_CLIENT_ASSERT((((uniType & ScriptMatraShiftMask) >> ScriptMatraShiftNum) <= 5), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
#else
						
						LLM_CLIENT_ASSERT((
							( (script->script != LLM_SCR_TIBETAN) && (((uniType & ScriptMatraShiftMask) >> ScriptMatraShiftNum) <= 5)) ||
							( (script->script == LLM_SCR_TIBETAN) && (((uniType & ScriptMatraShiftMask) >> ScriptMatraShiftNum) <= 13))
							), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
#endif 
						
						
						mArray = script->matraArray[((uniType & ScriptMatraShiftMask) >> ScriptMatraShiftNum) - 1];
						
						LLM_CLIENT_ASSERT((mArray[0] != 0), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
						
						uniType = getIndicCharType(script, mArray[0]);
#ifdef ENABLE_TIBETAN_SHAPING
						if((script->script == LLM_SCR_TIBETAN) && (IS_SUBJOINEDCONSONANT(uniType)))
						{
							outLoc->uniSubJointCons = NULL;
							outLoc->unicodeSubJointCons =  mArray[0];
						}
						else
#endif 
						{
							noteMatra ( outLoc, uniType, matraIndex,  mArray[0]);
						}
						
						
						for(i = 1; (i < 3) && (mArray[i] != 0); i ++)
						{
							uniType = getIndicCharType(script, mArray[i]);
#ifdef ENABLE_TIBETAN_SHAPING
							if((script->script == LLM_SCR_TIBETAN) && (IS_SUBJOINEDCONSONANT(uniType)))
							{
								outLoc->uniSubJointCons = NULL;
								outLoc->unicodeSubJointCons =  mArray[0];
							}
							else
#endif 
							{
								noteMatra ( outLoc, uniType, NULL,  mArray[i]);
							}
						}
					}
					else
#endif 
					{
						
						noteMatra( outLoc, uniType, matraIndex, 0);
					}
				}
				else
				{
					
					break;
				}
				
				
				if(matraIndex != uniIndex)
				{
					matraIndex = matraIndex->prev;
				}
				else
				{
					break;
				}
				
			} while (matraIndex != uniIndex);
		}

		
		uniType = getIndicCharType(script, uniIndex->data.unicode);

		
		switch (uniType & __CharClassMask)
		{

		case __CharClassO: 
		case __CharClassVO: 
		case __CharClassZWM:
			{
				cNode = uniIndex;

				while(cNode != sBoundary)
				{
					outIndex = setIndicChar(placer, outIndex, cNode, featureTag_1 , 0);
					cNode = cNode->next;
				}

				break;
			}

		case __CharClassN: 
		case __CharClassH: 
			{
				
#ifdef ENABLE_DOTTED_CIRCLE
				outIndex = addIndicChar(placer, outIndex, uniIndex, UNICODE_DOTTED_CIRCLE, featureTag_1, 1);
#endif 
				outIndex = setIndicChar( placer, outIndex, uniIndex, featureTag_1, 0);
				break;
			}

		case __CharClassM: 
		case __CharClassV1: 
		case __CharClassV2:
		case __CharClassV3:
		case __CharClassVM:
		case __CharClassSM: 
			{
				
				
				setMatraBef(outLoc);
				

				
				
#ifdef ENABLE_DOTTED_CIRCLE
				outIndex = addIndicChar(placer, outIndex, uniIndex, UNICODE_DOTTED_CIRCLE, featureTag_1, outLoc->uniMatraBef == NULL);
#endif 

				
				setMatraBlw(outLoc);
#ifdef ENABLE_SINHALA_SHAPING
				setSecondMatraBlw(outLoc);
#endif 
				setStressBlw(outLoc);
				setMatraAbv(outLoc);

#ifdef ENABLE_MATRA_AFTER_BASE
				
				if ((script->props & ScriptHasMatrasAfterBase) != 0)
				{
					setMatraAft(outLoc);
				}
#endif 

#ifdef ENABLE_REPH_AFTER_BELOW
				
				if ((script->props & ScriptHasRephAfterBelow) != 0)
				{
					
					setVowelAbv(outLoc);
					
					setStressAbv(outLoc);
				}
#endif 

				
#ifdef ENABLE_MATRA_AFTER_BASE
				if ((script->props & ScriptHasMatrasAfterBase) == 0)
#endif 
				{
					setMatraAft(outLoc);
				}

				
				setLengthMk(outLoc);

				
#ifdef ENABLE_REPH_AFTER_BELOW
				if ((script->props & ScriptHasRephAfterBelow) == 0)
#endif 
				{
					
					setVowelAbv(outLoc);
					
					setStressAbv(outLoc);
				}

				
				setVowelAft(outLoc);
				break;
			}

		case __CharClassVO2:
		case __CharClassC:
		case __CharClassCN:
			{
				
				lastIndex = sIndex->prev;

				bIndex = uniIndex;

#ifdef ENABLE_TIBETAN_SHAPING
				if((script->script == LLM_SCR_TIBETAN) && (IS_SPLIT_CONSONANT(uniType)))
				{
					
					mConsArray = TibetanConsonantTable[((uniType & ScriptConsonantShiftMask) >> ScriptConsonantNum) - 1];
					LLM_CLIENT_ASSERT((mConsArray[0] != 0), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
				}
#endif 

				sLength = 0;
				cNode = uniIndex;

				while(cNode != sIndex)
				{
					cNode = cNode->next;
					sLength ++;
				}

				

				
				if ((sLength > 2) && IS_REPH(getIndicCharType(script, uniIndex->data.unicode ))
					&& IS_HALANT(getIndicCharType(script, uniIndex->next->data.unicode)) )
				{
					
					bIndex = bIndex->next->next;

					
					if (((script->props & ScriptHasEyelashRa) != 0) && ( bIndex->data.unicode == UNICODE_ZWJ))
					{
						
						if (sLength > 3)
						{
							bIndex = bIndex->next;
						}
						else
						{
							
							bIndex = bIndex->prev->prev;
						}
					}
				}

				
				

#ifndef ENABLE_TIBETAN_SHAPING
				while ((lastIndex != bIndex) && !(IS_CONSONANT(getIndicCharType(script, lastIndex->data.unicode))))
#else
				while ((lastIndex != bIndex) && (!(IS_CONSONANT(getIndicCharType(script, lastIndex->data.unicode))) || 
					!(IS_SUBJOINEDCONSONANT(getIndicCharType(script, lastIndex->data.unicode))) ) )
#endif 
				{
					lastIndex = lastIndex->prev;
				}

				baseIndex = lastIndex;
				
				postBase = lastIndex->next;
				
				postBaseMax = script->postBaseMax;
				vattuFlag = FALSE;
				bbFlag = FALSE;

				
				if (IS_NUKTA(getIndicCharType(script, postBase->data.unicode)))
				{
					postBase = postBase->next;
				}

				
				while (baseIndex != bIndex)
				{
					
					uniType = getIndicCharType(script, baseIndex->data.unicode);

					
					if (IS_CONSONANT(uniType))
					{
						if ((postBaseMax == 0) || (vattuFlag == TRUE) ||
							
							( (baseIndex != bIndex) && !(IS_HALANT(getIndicCharType(script,  baseIndex->prev->data.unicode)))) ||
							(!(HAS_POST_BELOW_FORM(uniType))) )
						{
							
							break;
						}

						vattuFlag = IS_VATTU(uniType);

						if (HAS_POST_FORM(uniType))
						{
							if (bbFlag == TRUE)
							{
								break;
							}

							postBase = baseIndex;
						}
						else if (HAS_BELOW_FORM(uniType))
						{
							bbFlag = TRUE;
						}

						postBaseMax -= 1;
					}

					baseIndex = baseIndex->prev;
				}

				
				setMatraBef(outLoc);

				
				
				if((uniIndex->next != placer->uEnd->next) && (uniIndex->next->next != placer->uEnd->next) && (bIndex == uniIndex->next->next->next))
				{
					outIndex = setIndicChar(placer, outIndex, uniIndex, featureTag_2, 0);
					outIndex = setIndicChar(placer, outIndex, uniIndex->next, featureTag_2, 0);
					outIndex = setIndicChar(placer, outIndex, uniIndex->next->next, featureTag_2, 0);
				}

				
				lastVattu = TRUE;

				cNode = bIndex;

				while(cNode != baseIndex)
				{
					
					const LLMFeatureTag *tag = NULL;
#ifdef ENABLE_TIBETAN_SHAPING
					if(script->script == LLM_SCR_TIBETAN)
					{
						tag = &TibetanTagOrder[0];
					}
					else
#endif 
					{
						tag = (cNode == bIndex? IndicTagArray[2] : IndicTagArray[1]);
					}

					
					uniType = getIndicCharType(script, cNode->data.unicode);

					
					if (IS_CONSONANT(uniType))
					{
						
						if ((IS_VATTU(uniType) && lastVattu)
#ifdef ENABLE_TIBETAN_SHAPING
							&& (script->script != LLM_SCR_TIBETAN)
#endif 
							)
						{
							tag = IndicTagArray[4];
						}

						lastVattu = IS_VATTU(uniType);
					}
					else if (IS_HALANT(uniType) && ( cNode->next->data.unicode == UNICODE_ZWNJ)
#ifdef ENABLE_TIBETAN_SHAPING
						&& (script->script != LLM_SCR_TIBETAN)
#endif 
						)
					{
						
						tag = IndicTagArray[4];
					}

					
					outIndex = setIndicChar(placer, outIndex, cNode, tag, 0);

					cNode = cNode->next;
				}

				
				aIndex = baseIndex->next;

				
				nodeDist = leftDist(aIndex, sIndex, bIndex);

				
				if ((nodeDist > 0) && IS_NUKTA(getIndicCharType(script, aIndex->data.unicode)))
				{
					aIndex = aIndex->next;
					nodeDist --;
				}

				if ((baseIndex == lastIndex) && (nodeDist > 0) &&
					(IS_HALANT(getIndicCharType(script, aIndex->data.unicode))))
				{
					aIndex = aIndex->next;
					nodeDist --;

					if ((nodeDist > 0) && (aIndex->data.unicode == UNICODE_ZWNJ))
					{
						aIndex = aIndex->next;
						
						
					}
				}

				
#ifdef ENABLE_MATRA_ADJUST
				if(adjMpre && (outLoc->uniMatraBef != NULL))
				{
					addMatraPre(placer, outIndex, outLoc->gidMatraBef);
				}
#endif 

				
				cNode = baseIndex;

				while(cNode != aIndex)
				{
					outIndex = setIndicChar(placer, outIndex, cNode, featureTag_4, 0);
					cNode = cNode->next;
				}

#ifdef ENABLE_MATRA_AFTER_BASE
				
				if ((script->props & ScriptHasMatrasAfterBase) != 0)
				{
					
					setMatraBlw(outLoc);
					
					
					
					setMatraAbv(outLoc);
					
					setMatraAft(outLoc);

#ifdef ENABLE_SINHALA_SHAPING
					setSecondMatraAft(outLoc);
#endif 
				}
#endif 

				
				if (baseIndex != lastIndex)
				{
					cNode = aIndex->next;

					nodeDist = leftDist(cNode, postBase, bIndex);

					while(nodeDist > 0 )
					{
						outIndex = setIndicChar(placer, outIndex, cNode, featureTag_1, 0);
						cNode = cNode->next;
						nodeDist --;
					}

					nodeDist = leftDist(lastIndex, postBase, bIndex);
					if (nodeDist > 0 )
					{
						
						outIndex = setIndicChar(placer, outIndex, aIndex, featureTag_1, 0);
					}
				}

				
#ifdef ENABLE_MATRA_AFTER_BASE
				if ((script->props & ScriptHasMatrasAfterBase) == 0)
#endif 
				{
#ifdef ENABLE_TIBETAN_SHAPING
					
					setSubjoinedCons(outLoc);
#endif 

					
					setMatraBlw(outLoc);

#ifdef ENABLE_TIBETAN_SHAPING
					setSecondMatraBlw(outLoc);
#endif 

					
					setStressBlw(outLoc);
					
					setMatraAbv(outLoc);
					
				}

#ifdef ENABLE_REPH_AFTER_BELOW
				
				if ((script->props & ScriptHasRephAfterBelow) != 0)
				{
					LLM_CLIENT_ASSERT((bIndex != NULL), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)placer)->llmEnv);
					
					
					if((bIndex->prev != NULL) && (bIndex->prev->prev == uniIndex))
					{
						outIndex = setIndicChar(placer, outIndex, uniIndex, featureTag_0, 0);
						outIndex = setIndicChar(placer, outIndex, uniIndex->next, featureTag_0, 0);
					}

					
					setVowelAbv(outLoc);
					
					setStressAbv(outLoc);
				}
#endif 

				
				if (baseIndex != lastIndex)
				{
					nodeDist = leftDist(postBase, lastIndex, bIndex);

					if (nodeDist >= 0 )
					{
						cNode = postBase;

						while(nodeDist >= 0)
						{
							outIndex = setIndicChar(placer, outIndex, cNode, featureTag_3, 0);
							nodeDist --;
						}

						
						outIndex = setIndicChar(placer, outIndex, aIndex, featureTag_1, 0);
					}

					
					if ((lastIndex < matraIndex) && IS_HALANT(getIndicCharType(script, matraIndex->data.unicode )))
					{
						outIndex = setIndicChar(placer, outIndex, matraIndex, featureTag_4, 0);
					}
				}

#ifdef ENABLE_MATRA_AFTER_BASE
				
				if ((script->props & ScriptHasMatrasAfterBase) == 0)
#endif 
				{
					
					setMatraAft(outLoc);
				}

				
				
				setLengthMk(outLoc);

				
#ifdef ENABLE_REPH_AFTER_BELOW
				if ((script->props & ScriptHasRephAfterBelow) == 0)
#endif 
				{
					
					if(bIndex == uniIndex->next->next)
					{
						outIndex = setIndicChar(placer, outIndex, uniIndex, featureTag_0, 0);
						outIndex = setIndicChar(placer, outIndex, uniIndex->next, featureTag_0, 0);
					}

					
					
					setVowelAbv(outLoc);
					
					
					setStressAbv(outLoc);
				}

				
				
				setVowelAft(outLoc);

#ifdef ENABLE_TIBETAN_SHAPING
				if((script->script == LLM_SCR_TIBETAN) && (mConsArray != NULL))
				{
					int i;
					GidListNode * gNode = NULL;
					GidListNode * iniNode = bIndex->data.gLink;

					bIndex->data.gLink = setIndicChar(placer, bIndex->data.gLink, bIndex, &TibetanTagOrder[0], mConsArray[0]);
					gNode = bIndex->data.gLink;
					for(i = 1; (i < 3) && (mConsArray[i] != 0); i++)
					{
						gNode = addIndicChar(placer, gNode, bIndex, mConsArray[i], &TibetanTagOrder[0], 0);
					}
					setMappingInfo(bIndex, bIndex, iniNode, gNode);
				}
#endif 

				break;

			}

#ifdef ENABLE_TIBETAN_SHAPING
			case __CharClassSubJoint:
				{
#ifdef ENABLE_DOTTED_CIRCLE
					outIndex = addIndicChar(placer, outIndex, uniIndex, UNICODE_DOTTED_CIRCLE, &TibetanTagOrder[0], 1);
#endif 
					outIndex = setIndicChar(placer, outIndex, uniIndex, &TibetanTagOrder[0], 0);
					break;
				}
#endif 

		}

#ifdef ENABLE_SHAPING_MULT_MATRA
		if(flagNeedToMerge == 1)
		{
			
			flagNeedToMerge = 0;
			
			setMappingInfo(uniIndex, sBoundary->prev, uniIndex->data.gLink , outIndex->prev INCLUDE_ARG_GRACEFULLY(placer));
		}
#endif 

		
		uniIndex = sBoundary;

		
#ifdef ENABLE_SHAPING_MULT_MATRA
#ifdef ENABLE_SINHALA_SHAPING
		outLoc->unicodeSecondMatraAft = 0;
#endif 
		outLoc->unicodeMatraAft = 0;
#endif 

#ifdef ENABLE_TIBETAN_SHAPING
		outLoc->uniMatraBlw = NULL;
		outLoc->uniSecondMatraBlw = NULL;
		mConsArray = NULL;
#endif 

	}

}

#endif 


#ifdef ENABLE_THAI_SHAPING




typedef enum 
{
	ThaiNon				=  0,
    ThaiCon				=  1,
    ThaiCoa				=  2,
    ThaiCod				=  3,
    ThaiLvo				=  4,
    ThaiFv1				=  5,
    ThaiFv2				=  6,
    ThaiFv3				=  7,
    ThaiBv1				=  8,
    ThaiBv2				=  9,
    ThaiBdi				= 10,
    ThaiTon				= 11,
    ThaiAd1				= 12,
    ThaiAd2				= 13,
    ThaiAd3				= 14,
    ThaiNik				= 15,
    ThaiAv1				= 16,
    ThaiAv2				= 17,
    ThaiAv3				= 18,
    ThaiNumCharClasses	= 19,
}ThaiCharClass;

#ifdef ENABLE_THAI_POSITIONING
static const uint8 ThaiPlaceArray[ThaiNumCharClasses] =
{
	LpBase			,
    LpBase			,
    LpBase          ,
    LpBase          ,
    LpBase          ,
    LpBase          ,
    LpBase          ,
    LpBase          ,
    LpPlaceBelowMid ,
    LpPlaceBelowMid ,
    LpPlaceBelowMid ,
    LpPlaceTopMid   ,
    LpPlaceTopMid   ,
    LpPlaceTopMid   ,
    LpPlaceAboveMid ,
    LpPlaceTopMid   ,
    LpPlaceAboveMid ,
    LpPlaceAboveMid ,
    LpPlaceAboveMid ,
};
#endif 

typedef enum
{
	tA  =  0,
    tC  =  1,
    tD  =  2,
    tE  =  3,
    tF  =  4,
    tG  =  5,
    tH  =  6,
    tR  =  7,
    tS  =  8,
	ThaiMaxState = 9

}ThaiShapingState;


#define LLMMTS(__state, __action) (uint16)(((uint16)(__state & 0xFF) << 8) | ((uint16)(__action & 0xFF)))

static const uint16 ThaiLeftAboveVowels [] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
        0xF710, 0x0E32, 0x0E33, 0xF701, 0xF702, 0xF703, 0xF704
#elif defined (ENABLE_THAI_MAC_NORMS)
        0xF884, 0x0E32, 0x0E33, 0xF885, 0xF886, 0xF887, 0xF788
#else
        0x0E31, 0x0E32, 0x0E33, 0x0E34, 0x0E35, 0x0E36, 0x0E37
#endif 
};

static const uint16 ThaiLowerBelowVowels[] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
        0xF718, 0xF719, 0xF71A
#elif defined (ENABLE_THAI_MAC_NORMS)
        0x0E38, 0x0E39, 0x0E3A
#else
        0x0E38, 0x0E39, 0x0E3A
#endif 
};


static const uint16 ThaiLowerRightTones[] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
        0x0E47, 0xF70A, 0xF70B, 0xF70C, 0xF70D, 0xF70E, 0x0E4D
#elif defined (ENABLE_THAI_MAC_NORMS)
        0x0E47, 0xF88B, 0xF88E, 0xF891, 0xF894, 0xF897, 0x0E4D
#else
        0x0E47, 0x0E48, 0x0E49, 0x0E4A, 0x0E4B, 0x0E4C, 0x0E4D
#endif 
};


static const uint16 ThaiLowerLeftTones[] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
	0xF712, 0xF705, 0xF706, 0xF707, 0xF708, 0xF709, 0xF711
#elif defined (ENABLE_THAI_MAC_NORMS)
    0xF889, 0xF88C, 0xF88F, 0xF892, 0xF895, 0xF898, 0xF899
#else
    0x0E47, 0x0E48, 0x0E49, 0x0E4A, 0x0E4B, 0x0E4C, 0x0E4D
#endif 
};


static const uint16 ThaiUpperLeftTones[] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
    0xF712, 0xF713, 0xF714, 0xF715, 0xF716, 0xF717, 0xF711
#elif defined (ENABLE_THAI_MAC_NORMS)
    0xF889, 0xF88A, 0xF88D, 0xF890, 0xF893, 0xF896, 0xF899
#else
    0x0E47, 0x0E48, 0x0E49, 0x0E4A, 0x0E4B, 0x0E4C, 0x0E4D
#endif 
};


static const uint16 ThaiNoDescenderCODs[] = 
{
#ifdef ENABLE_THAI_WINDOWS_NORMS
	0xF70F, 0x0E0E, 0x0E0F, 0xF700,
#elif defined (ENABLE_THAI_MAC_NORMS)
	0x0E0D, 0x0E0E, 0x0E0F, 0x0E10,
#else
	0x0E0D, 0x0E0E, 0x0E0F, 0x0E10
#endif 
};

static const uint8 ThaiClassTableArray[] = 
{
    
    
    
     ThaiNon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCod, ThaiCod, ThaiCod, 
     ThaiCod, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCoa, ThaiCon, ThaiCoa, ThaiCon, ThaiCoa, 
     ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiFv3, ThaiCon, ThaiFv3, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiCon, ThaiNon, 
     ThaiFv1, ThaiAv2, ThaiFv1, ThaiFv1, ThaiAv1, ThaiAv3, ThaiAv2, ThaiAv3, ThaiBv1, ThaiBv2, ThaiBdi, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, 
     ThaiLvo, ThaiLvo, ThaiLvo, ThaiLvo, ThaiLvo, ThaiFv2, ThaiNon, ThaiAd2, ThaiTon, ThaiTon, ThaiTon, ThaiTon, ThaiAd1, ThaiNik, ThaiAd3, ThaiNon, 
     ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon, ThaiNon
};


static const uint16 ThaiStateTable[][ThaiNumCharClasses] = {
	
      
    
	
    
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
	{LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 2,tC),LLMMTS( 6,tC),LLMMTS( 0,tC),LLMMTS( 8,tE),LLMMTS( 0,tE),LLMMTS( 0,tE),LLMMTS( 0,tC),LLMMTS( 9,tE),LLMMTS(11,tC),LLMMTS(14,tC),LLMMTS(16,tC)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 3,tE),LLMMTS( 0,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 4,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 5,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 7,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(10,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(12,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(13,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(15,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(17,tC),LLMMTS( 0,tR),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS(19,tC),LLMMTS(23,tC),LLMMTS( 0,tC),LLMMTS(25,tF),LLMMTS( 0,tF),LLMMTS( 0,tF),LLMMTS( 0,tD),LLMMTS(26,tF),LLMMTS(28,tD),LLMMTS(31,tD),LLMMTS(33,tD)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(20,tF),LLMMTS( 0,tF),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(21,tF),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(22,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(24,tF),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(27,tG),LLMMTS( 0,tG),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(29,tG),LLMMTS( 0,tG),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(30,tG),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(32,tG),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(34,tG),LLMMTS( 0,tR),LLMMTS( 0,tG),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS(36,tH),LLMMTS(40,tH),LLMMTS( 0,tH),LLMMTS(42,tE),LLMMTS( 0,tE),LLMMTS( 0,tE),LLMMTS( 0,tC),LLMMTS(43,tE),LLMMTS(45,tC),LLMMTS(48,tC),LLMMTS(50,tC)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(37,tE),LLMMTS( 0,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(38,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(39,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(41,tE),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(44,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(46,tC),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(47,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(49,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS(51,tC),LLMMTS( 0,tR),LLMMTS( 0,tC),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)},
    {LLMMTS( 0,tA),LLMMTS( 1,tA),LLMMTS(18,tA),LLMMTS(35,tA),LLMMTS( 0,tA),LLMMTS( 0,tS),LLMMTS( 0,tA),LLMMTS( 0,tA),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR),LLMMTS( 0,tR)}
};

static ThaiCharClass getThaiCharClass(LLMUnicode ch)
{
    if ((ch >= 0x0E00) && (ch <= 0x0E5B)) 
	{
        return (ThaiCharClass)ThaiClassTableArray[ch - 0x0E00];
    }
    
    return ThaiNon;

}

static GidListNode *  
addThaiChar( PlaceHolder * ph, GidListNode * outNode, LLMUnicode unicode, int addNewNode )
{
	GidListNode * cNode;

	if(addNewNode == 1)
	{
		cNode = addBeforeGidListNode(outNode, ph->gHead, ph->gTail, ph->gStart, ph->gEnd,ph->gListMan);
	}
	else
	{
		
		cNode = outNode;

		if(cNode == NULL)
		{
			cNode = addAfterGidListNode((*ph->gTail), ph->gHead, ph->gTail, ph->gStart, ph->gEnd,ph->gListMan);
		}
	}

	
	cNode->data.gid = unicode;

	cNode->data.gsubTags = NULL;
	
	if((*ph->gStart) == outNode)
	{
		(*ph->gStart) = cNode;
	}

	outNode = cNode;

	return outNode;
}


static GidListNode * 
ThaiGetNextState(LLMUnicode currChar, uint8 prevState, uint8 * nextState, PlaceHolder * ph, 
                 GidListNode * outNode, UniListNode * uniNode)
{
    uint16 transition;
	uint8 charClass = (uint8)getThaiCharClass(currChar);
#ifdef ENABLE_THAI_POSITIONING
	uint8 charPos = ThaiPlaceArray[charClass];
#endif 
	transition = ThaiStateTable[prevState][charClass];
	*nextState = (uint8)((transition >> 8) & 0xFF);
    
    switch (transition & 0xFF) 
	{

    case tA:
	case tC:
		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;
        break;
        
    case tD:
#if defined(ENABLE_THAI_WINDOWS_NORMS) || defined(ENABLE_THAI_MAC_NORMS)
		if ((currChar >= UNICODE_THAI_MAI_HAN_AKAT) && (currChar <= UNICODE_THAI_SARA_UEE)) 
		{
			currChar = ThaiLeftAboveVowels[currChar - UNICODE_THAI_MAI_HAN_AKAT];
		}
#endif 

		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
		charPos = LpPlaceAboveLeft;
#endif 
        break;
        
    case tE:
#if defined(ENABLE_THAI_WINDOWS_NORMS) || defined(ENABLE_THAI_MAC_NORMS)
		if ((currChar >= UNICODE_THAI_MAITAIKHU) && (currChar <= UNICODE_THAI_NIKHAHIT)) 
		{
			currChar = ThaiLowerRightTones[currChar - UNICODE_THAI_MAITAIKHU];
		}
#endif 
		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
		charPos = LpPlaceAboveRight;
#endif 
        break;
        
    case tF:
#if defined(ENABLE_THAI_WINDOWS_NORMS) || defined(ENABLE_THAI_MAC_NORMS)
		if ((currChar >= UNICODE_THAI_MAITAIKHU) && (currChar <= UNICODE_THAI_NIKHAHIT)) 
		{
			currChar = ThaiLowerLeftTones[currChar - UNICODE_THAI_MAITAIKHU];
		}
#endif 

		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
		charPos = LpPlaceAboveLeft;
#endif 

        break;
    
    case tG:
#if defined(ENABLE_THAI_WINDOWS_NORMS) || defined(ENABLE_THAI_MAC_NORMS)
		if ((currChar >= UNICODE_THAI_MAITAIKHU) && (currChar <= UNICODE_THAI_NIKHAHIT)) 
		{
			currChar = ThaiUpperLeftTones[currChar - UNICODE_THAI_MAITAIKHU];
			
		}
#endif 
		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
		charPos = LpPlaceTopLeft;
#endif 

        break;
        
    case tH:
		{
#if defined(ENABLE_THAI_WINDOWS_NORMS) || defined(ENABLE_THAI_MAC_NORMS)
			LLMGid cod = outNode->prev->data.gid;
			LLMGid coa = cod;
			
			if ( (cod >= UNICODE_THAI_YO_YING) && (cod <= UNICODE_THAI_THO_THAN)) 
			{
				coa = ThaiNoDescenderCODs [cod - UNICODE_THAI_YO_YING];
			}
			
			if (cod != coa) 
			{
				
				outNode->prev->data.gid = coa;
			}
			else if ((currChar >= UNICODE_THAI_SARA_U) && (currChar <= UNICODE_THAI_PHINTHU)) 
			{
				
				currChar = ThaiLowerBelowVowels [currChar - UNICODE_THAI_SARA_U];
			}
#endif  

			outNode = addThaiChar(ph, outNode, currChar, 0);
			outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
			charPos = LpPlaceBelowMid;
#endif 			
			break;
    }
        
    case tR:
		
#ifdef ENABLE_DOTTED_CIRCLE
		outNode = addThaiChar(ph, outNode, UNICODE_DOTTED_CIRCLE, 1);
		uniNode->data.gLink = outNode;
		outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
		outNode->data.relData = LpBase;
#endif 
		outNode = outNode->next;
#endif 

		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;

        break;
        
    case tS: 
#ifdef ENABLE_DOTTED_CIRCLE
        if (currChar == UNICODE_THAI_SARA_AM) 
		{
			outNode = addThaiChar(ph, outNode, UNICODE_DOTTED_CIRCLE, 1);
			outNode->data.uLink = uniNode;
#ifdef ENABLE_THAI_POSITIONING
			outNode->data.relData = LpBase;		
#endif 
			outNode = outNode->next;
        }
#endif 

		outNode = addThaiChar(ph, outNode, currChar, 0);
		outNode->data.uLink = uniNode;

        break;
        
    default:
		LLM_CLIENT_ASSERT(("Illegal Thai State" == NULL), LLM_ERR_INTERNAL_SHAPING, ((PlaceHolder*)ph)->llmEnv);
        break;
     }

#ifdef ENABLE_THAI_POSITIONING
	
	outNode->data.relData = charPos;
#endif 
	outNode = outNode->next;
     
	return outNode;
}

typedef enum
{

	__ThaiCharClassOth__    = 0x00, 
    __ThaiCharClassCon__    = 0x01, 
    __ThaiCharClassDig__    = 0x02, 
    __ThaiCharClassTon__    = 0x03, 
    __ThaiCharClassVow__    = 0x04, 
    __ThaiCharClassIvo__    = 0x05, 
    __ThaiCharClassSig__    = 0x06, 
    __ThaiCharClassIsi__    = 0x07, 
	__ThaiCharClassNik__    = 0x08, 

	__toth__				= __ThaiCharClassOth__,
	__tcon__				= __ThaiCharClassCon__,
	__tdig__				= __ThaiCharClassDig__,
	__tton__				= __ThaiCharClassTon__,
	__tvow__				= __ThaiCharClassVow__,
	__tivo__				= __ThaiCharClassIvo__,
	__tsig__				= __ThaiCharClassSig__,
	__tisi__				= __ThaiCharClassIsi__,
	__tnik__                = __ThaiCharClassNik__,

}ThaiCharClassTypes;

static const ThaiCharClassTypes thaiCharTypes[] =
{
    
	__toth__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__,
    
	__tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__,
    
	__tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tcon__, __tisi__,
    
	__tivo__, __tvow__, __tivo__, __tivo__, __tvow__, __tvow__, __tvow__, __tvow__, __tvow__, __tvow__, __tvow__, __toth__, __toth__, __toth__, __toth__, __tdig__,
    
	__tivo__, __tivo__, __tivo__, __tivo__, __tivo__, __tivo__, __tisi__, __tvow__, __tton__, __tton__, __tton__, __tton__, __tsig__, __tnik__, __tnik__, __tisi__,
    
	__tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tdig__, __tisi__, __tisi__
};


static const uint8 thaiStateTable[][9] =
{

  { 1,     2,    1,    1,     1,   1,    1,    1,    1     },
  { 0,     0,    0,    0,     0,   0,    0,    0,    0     },
  { 0,     0,    0,    1,     3,   0,    1,    0,    3     },
  { 0,     0,    0,    1,     0,   0,    1,    0,    0     }
};


static UniListNode *
getNextThaiSyllable(UniListNode * pStart, UniListNode *pEnd)
{
    uint8 state = 0;
	uint16 unicode;
	UniListNode * cNode = pStart;

	do
	{
		unicode = (uint16)cNode->data.unicode;

        if((unicode < 0x0E00) || (unicode > 0x0E5B))
		{
			state = thaiStateTable[state][0];
		}
		else
		{

			state = thaiStateTable[state][thaiCharTypes[unicode - 0x0E00]];
		}

        if (state == 0)
		{
            break;
        }

		RESET_SYLLABLE_START_END(cNode);
		
		cNode = cNode->next;

    }while(cNode != pEnd->next);

	SET_SYLLABLE_START(pStart);
	SET_SYLLABLE_END(cNode->prev);

    return cNode;
}

#ifdef ENABLE_OTF
static const LLMFeatureTag ThaiGsubTagArray [] =
{
	
	{ GSUBPOS_CCMP,		1 }
};

static const LLMFeatureTag ThaiGposTagArray [] =
{
	{ GSUBPOS_KERN,		1 },
	{ GSUBPOS_MARK,		1 },
	{ GSUBPOS_MKMK,		1 },
	{ MAX_FEATURE_NAME,	0 }
};

static const LLMFeatureTag * const ThaiTagOrder = &ThaiGsubTagArray[0];
#endif 

void
shapeThai (PlaceHolder * ph)
{
    uint8 state = 0;
    uint8 conState = 0xFF;
	GidListNode * conOutput = NULL;
	UniListNode * uniIndex;
	UniListNode * conInput = NULL;
	GidListNode * outIndex = (*ph->gStart);
	LLMUnicode ch;
	uint8 charClass;
	uint16 transition;
    
	uniIndex = ph->uStart;

	
	do
	{
		uniIndex = getNextThaiSyllable (uniIndex, ph->uEnd);

	}while(uniIndex != ph->uEnd->next);

	uniIndex = ph->uStart;

#ifdef ENABLE_OTF
	
	if(ph->otf  != NULL && 
		(getLangSysRecord(ph->otf, getScriptFromID(LLM_SCR_THAI)->tag, getLangFromID(LLM_SCR_THAI, OTF_LANGSYS_DEFAULT)->tag, 0 INCLUDE_ARG_GRACEFULLY(ph)) != NULL)
	  )
	{
		while(outIndex != (*ph->gEnd)->next)
		{
			outIndex->data.gsubTags = (LLMFeatureTag *)&ThaiGposTagArray[0];
#ifdef ENABLE_THAI_POSITIONING
			outIndex->data.relData = LpBase;
#endif 
			outIndex = outIndex->next;
		}
	}
	else 
#endif 
	{
		
		while(uniIndex != ph->uEnd->next)
		{
			ch = (uint16)uniIndex->data.unicode;
			charClass = (uint8)getThaiCharClass(ch);
			transition = (uint8)(ThaiStateTable[state][charClass] & 0xFF);
			
			
#if 1        
			
			if((ch == UNICODE_THAI_SARA_AM) && ((transition >= tA) && (transition <= tH)))
			{
				UniListNode * u1 = conOutput->data.uLink;
				UniListNode * tmpUniNode = conInput->next;
				
				outIndex = conOutput;
				
				outIndex = addBeforeGidListNode(outIndex, ph->gHead, ph->gTail, ph->gStart, ph->gEnd,ph->gListMan);
				outIndex = ThaiGetNextState(UNICODE_THAI_NIKHAHIT, conState, &state, ph, outIndex, uniIndex);
				
				while(tmpUniNode != uniIndex)
				{
					ch = tmpUniNode->data.unicode;
					outIndex = ThaiGetNextState(ch, state, &state, ph, outIndex, uniIndex);
					tmpUniNode = tmpUniNode->next;
				}
				
				
				setMappingInfo(u1, uniIndex, conOutput->prev, outIndex INCLUDE_ARG_GRACEFULLY(ph));
				
				
				ch = UNICODE_THAI_SARA_AA;
			}
#endif 
			
			outIndex = ThaiGetNextState(ch, state, &state, ph, outIndex, uniIndex);
			
			if((charClass >= ThaiCon) && (charClass <= ThaiCod))
			{
				conState = state;
				conInput = uniIndex;
				conOutput = outIndex;
			}
			
			uniIndex = uniIndex->next;
			
		}
		
		
		conOutput = (*ph->gStart);
		outIndex = (*ph->gEnd);
		
		
		while(conOutput != outIndex->next)
		{
			
			conOutput->data.gid = LLM_GetGid(ph->llManager, conOutput->data.gid);
			conOutput = conOutput->next;
		}
	}

}


#endif 

#ifdef ENABLE_OTF

void
getShapingTags (int scriptID
#if (defined ENABLE_ARABIC_SHAPING) || (defined ENABLE_INDIC_SHAPING)
				, LLMFeatureTag ** defGsubTags, LLMFeatureTag ** gposTags
#endif 		
				)         
{
	switch (scriptID)
	{
			
#ifdef ENABLE_ARABIC_SHAPING
		case LLM_SCR_ARABIC:
		{
			*gposTags = (LLMFeatureTag *)ArabicGposTagArray;
			*defGsubTags = (LLMFeatureTag *)ArabicTagOrder;
		}
			break;
#endif 
			
#ifdef ENABLE_INDIC_SHAPING
#ifdef ENABLE_BENGALI_SHAPING
		case LLM_SCR_BENGALI   :
#endif 
		case LLM_SCR_DEVANAGARI:
#ifdef ENABLE_GUJRATI_SHAPING
		case LLM_SCR_GUJARATI   :
#endif 
#ifdef ENABLE_GURMUKHI_SHAPING
		case LLM_SCR_GURMUKHI  :
#endif 
#ifdef ENABLE_KANNADA_SHAPING
		case LLM_SCR_KANNADA   :
#endif 
#ifdef ENABLE_MALAYALAM_SHAPING
		case LLM_SCR_MALAYALAM :
#endif 
#ifdef ENABLE_ORIYA_SHAPING
		case LLM_SCR_ORIYA     :
#endif 
#ifdef ENABLE_TAMIL_SHAPING
		case LLM_SCR_TAMIL     :
#endif 
#ifdef ENABLE_TELUGU_SHAPING
		case LLM_SCR_TELUGU    :
#endif 
#ifdef ENABLE_SINHALA_SHAPING
		case LLM_SCR_SINHALA   :
#endif 
		{
			*gposTags = (LLMFeatureTag *)IndicGposTagArray;
			*defGsubTags = (LLMFeatureTag *)IndicTagOrder;
		}
		break;

#ifdef ENABLE_TIBETAN_SHAPING
		case LLM_SCR_TIBETAN:
		{
			*gposTags = (LLMFeatureTag *)TibetanGposTagArray;
			*defGsubTags = (LLMFeatureTag *)TibetanTagOrder;
		}
		break;
#endif 

#endif 
			
#ifdef ENABLE_THAI_SHAPING
		case LLM_SCR_THAI:
		{
			*gposTags = (LLMFeatureTag *)ThaiGposTagArray;
			*defGsubTags = (LLMFeatureTag *)ThaiTagOrder;
		}
		break;			
#endif 
			
	}
	
	
	
	
}
#endif 

#endif 



