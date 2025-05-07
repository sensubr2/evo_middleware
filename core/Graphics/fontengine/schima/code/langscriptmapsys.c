/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       langscriptmapsys.c
 * Author          :       Sindhura
 * Creation Date   :       10/04/2014
 * Description     :       language to script mapping file
 *                          
 *
 ************************************************************************** */

#include "type.h"
#include "apitype.h"
#include "hb-ft.h"
#include "langscriptmapsys.h"

static hb_script_t getScriptValue(int32_t unicode);

#define DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptNode) { scriptNode, sizeof(scriptNode)/sizeof(UnicodeRangeScript) }



static const UnicodeRangeScript scriptUniMapArray0[] = 
{
	{HB_SCRIPT_LATIN,0x0000,0x036f}
};
static const UnicodeRangeScript scriptUniMapArray1[] = 
{
	{HB_SCRIPT_HEBREW,0x0590,0x05ff},
	{HB_SCRIPT_ARABIC,0x0600,0x06ff},
	{HB_SCRIPT_ARABIC,0x0750,0x077f}
};
static const UnicodeRangeScript scriptUniMapArray2[] = 
{
	{HB_SCRIPT_DEVANAGARI,0x0900,0x097f},
	{HB_SCRIPT_BENGALI,0x0980,0x09ff},
	{HB_SCRIPT_GURMUKHI,0x0a00,0x0a7f},
	{HB_SCRIPT_GUJARATI,0x0a80,0x0aff},
	{HB_SCRIPT_TAMIL,0x0b80,0x0bff}
};
static const UnicodeRangeScript scriptUniMapArray3[] = 
{
	{HB_SCRIPT_TELUGU,0x0c00,0x0c7f},
	{HB_SCRIPT_KANNADA,0x0c80,0x0cff},
	{HB_SCRIPT_MALAYALAM,0x0d00,0x0d7f}
};
static const UnicodeRangeScript scriptUniMapArray4[] = 
{
	{HB_SCRIPT_MYANMAR, 0x1000,0x109f},
};
static const UnicodeRangeScript scriptUniMapArray5[] = 
{
	{HB_SCRIPT_CANADIAN_ABORIGINAL,0x1400,0x167f},
};
static const UnicodeRangeScript scriptUniMapArray6[] = 
{
	{HB_SCRIPT_MONGOLIAN, 0x1800,0x18af},
};
static const UnicodeRangeScript scriptUniMapArray7[] = 
{
	{HB_SCRIPT_LATIN,0x1dc0,0x1fff	}
};
static const UnicodeRangeScript scriptUniMapArray8[] = 
{
	{HB_SCRIPT_LATIN,0x2000,0x23ff}
};
static const UnicodeRangeScript scriptUniMapArray9[] = 
{
	{HB_SCRIPT_LATIN,0x2400,0x27ff}
};
static const UnicodeRangeScript scriptUniMapArray10[] = 
{
	{HB_SCRIPT_LATIN,0x2900,0x2bff}
};
static const UnicodeRangeScript scriptUniMapArray11[] = 
{
	{HB_SCRIPT_LATIN,0x2c60,0x2c7f},
	{HB_SCRIPT_LATIN,0x2e00,0x2e7f},
	{HB_SCRIPT_HAN,0x2e80,0x2fff},
};

static const UnicodeRangeScript scriptUniMapArray12[] = 
{
	{HB_SCRIPT_HAN,0x3000,0x303f},
	{HB_SCRIPT_HAN,0x3190,0x319f},
	{HB_SCRIPT_HAN,0x31c0,0x31ef},
	{HB_SCRIPT_HAN,0x3200,0x33ff}
};

static const UnicodeRangeScript scriptUniMapArray13[] = 
{
	{HB_SCRIPT_HAN,0x3400,0x37ff}
};

static const UnicodeRangeScript scriptUniMapArray14[] = 
{
	{HB_SCRIPT_HAN,0x3800,0x3bff}
};

static const UnicodeRangeScript scriptUniMapArray15[] = 
{
	{HB_SCRIPT_HAN,0x3c00,0x3fff}
};

static const UnicodeRangeScript scriptUniMapArray16[] = 
{
	{HB_SCRIPT_HAN,0x4000,0x43ff}
};

static const UnicodeRangeScript scriptUniMapArray17[] = 
{
	{HB_SCRIPT_HAN,0x4400,0x47ff}
};

static const UnicodeRangeScript scriptUniMapArray18[] = 
{
	{HB_SCRIPT_HAN,0x4800,0x4bff}
};

static const UnicodeRangeScript scriptUniMapArray19[] = 
{
	{HB_SCRIPT_HAN,0x4c00,0x4dbf},
	{HB_SCRIPT_HAN,0x4e00,0x4fff}
};

static const UnicodeRangeScript scriptUniMapArray20[] = 
{
	{HB_SCRIPT_HAN,0x5000,0x53ff}
};

static const UnicodeRangeScript scriptUniMapArray21[] = 
{
	{HB_SCRIPT_HAN,0x5400,0x56ff}
};

static const UnicodeRangeScript scriptUniMapArray22[] = 
{
	{HB_SCRIPT_HAN,0x5800,0x5bff}
};

static const UnicodeRangeScript scriptUniMapArray23[] = 
{
	{HB_SCRIPT_HAN,0x5c00,0x5fff}
};

static const UnicodeRangeScript scriptUniMapArray24[] = 
{
	{HB_SCRIPT_HAN,0x6000,0x63ff}
};

static const UnicodeRangeScript scriptUniMapArray25[] = 
{
	{HB_SCRIPT_HAN,0x6400,0x67ff}
};

static const UnicodeRangeScript scriptUniMapArray26[] = 
{
	{HB_SCRIPT_HAN,0x6800,0x6bff}
};

static const UnicodeRangeScript scriptUniMapArray27[] = 
{
	{HB_SCRIPT_HAN,0x6c00,0x6fff}
};

static const UnicodeRangeScript scriptUniMapArray28[] = 
{
	{HB_SCRIPT_HAN,0x7000,0x73ff}
};

static const UnicodeRangeScript scriptUniMapArray29[] = 
{
	{HB_SCRIPT_HAN,0x7400,0x77ff}
};

static const UnicodeRangeScript scriptUniMapArray30[] = 
{
	{HB_SCRIPT_HAN,0x7800,0x7bff}
};

static const UnicodeRangeScript scriptUniMapArray31[] = 
{
	{HB_SCRIPT_HAN,0x7c00,0x7fff}
};

static const UnicodeRangeScript scriptUniMapArray32[] = 
{
	{HB_SCRIPT_HAN,0x8000,0x83ff}
};

static const UnicodeRangeScript scriptUniMapArray33[] = 
{
	{HB_SCRIPT_HAN,0x8400,0x87ff}
};

static const UnicodeRangeScript scriptUniMapArray34[] = 
{
	{HB_SCRIPT_HAN,0x8800,0x8bff}
};

static const UnicodeRangeScript scriptUniMapArray35[] = 
{
	{HB_SCRIPT_HAN,0x8c00,0x8fff}
};

static const UnicodeRangeScript scriptUniMapArray36[] = 
{
	{HB_SCRIPT_HAN,0x9000,0x93ff}
};

static const UnicodeRangeScript scriptUniMapArray37[] = 
{
	{HB_SCRIPT_HAN,0x9400,0x97ff}
};

static const UnicodeRangeScript scriptUniMapArray38[] = 
{
	{HB_SCRIPT_HAN,0x9800,0x9bff}
};

static const UnicodeRangeScript scriptUniMapArray39[] = 
{
	{HB_SCRIPT_HAN,0x9c00,0x9fff}
};

static const UnicodeRangeScript defaultscriptUniMapArray[] = 
{
	{HB_SCRIPT_COMMON,0,0},
};

static const UnicodeRangeScript scriptUniMapArray41[] = 
{
	{HB_SCRIPT_HAN,0xa700,0xa71f},
	{HB_SCRIPT_LATIN,0xa720,0xa7ff}
};

static const UnicodeRangeScript scriptUniMapArray54[] = 
{
	{HB_SCRIPT_HAN,0xd800,0xdbff}
};

static const UnicodeRangeScript scriptUniMapArray55[] = 
{
	{HB_SCRIPT_HAN,0xdc00,0xdfff}
};

static const UnicodeRangeScript scriptUniMapArray62[] = 
{
	{HB_SCRIPT_HAN,0xf900,0xfaff},
	{HB_SCRIPT_LATIN,0xfb00,0xfb12},
	{HB_SCRIPT_HEBREW,0xfb1D,0xfb4f},
	{HB_SCRIPT_ARABIC,0xfb50,0xfbff}
};

static const UnicodeRangeScript scriptUniMapArray63[] = 
{
	{HB_SCRIPT_ARABIC,0xfc00,0xfdff	},
	{HB_SCRIPT_HAN,0xfe30,0xfe4f},
	{HB_SCRIPT_ARABIC,0xfe70,0xfeff	}
};


static const UniRangeScriptNode hashMappingList[] = 
{
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray0) ,
    DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray1) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray2) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray3) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray4) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray5) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray6) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray7) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray8) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray9) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray10) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray11) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray12) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray13) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray14) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray15) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray16) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray17) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray18) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray19) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray20) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray21) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray22) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray23) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray24) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray25) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray26) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray27) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray28) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray29) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray30) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray31) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray32) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray33) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray34) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray35) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray36) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray37) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray38) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray39) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray41) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray54) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray55) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(defaultscriptUniMapArray) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray62) ,
	DEFINE_HARFBUZZ_SCRIPT_MAPPING_NODE(scriptUniMapArray63) 
};

//need to check for wrong unicode
static hb_script_t getScriptValue(int32_t unicode)
{
    const UnicodeRangeScript  *scriptRangePtr = hashMappingList[unicode >> 10].rangeArray;
    register const UnicodeRangeScript * range;
	register int32_t iniVal = 0;
    register int32_t midVal = 0;
	register int32_t finVal = 0;
	
	finVal = hashMappingList[unicode >> 10].arrayLength;

	while(iniVal < finVal)
	{
		midVal = ((iniVal + finVal)/2);
		range = scriptRangePtr + midVal;

		if(unicode > range->endUni)
		{
			iniVal = midVal + 1;
		}
		else if(unicode < range->startUni)
		{
			finVal = midVal;
		}
		else
		{
			return range->tag;
		}
	}

	
	if(finVal == 1)
	{
		return scriptRangePtr->tag;
	}
	
	return HB_SCRIPT_COMMON;

}
int32_t getComplexScriptValue(int32_t unicode,int32_t previousScript)
{
    if(SPECIAL_UNICODE_VALUE(unicode))
    {
        return previousScript;
    }
    return getScriptValue(unicode);
}


