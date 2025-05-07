/*
 * otfscript.c
 * $Header: /home/archive/Panorama/layout/otf/src/otfscript.c,v 1.21 2011/12/30 12:42:27 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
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
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTF_HEADER
#include LLM_OTFCOMMON_HEADER

#if defined(ENABLE_LLE) && defined(ENABLE_OTF)

#ifdef ENABLE_OTFTAGS_STRINGS
#define LLM_OTF_SCRIPT_TAG_STRING(__string__)	__string__ ,
#else
#define LLM_OTF_SCRIPT_TAG_STRING(__string__)
#endif 




static const OTFScriptTag ScriptTagArray[] = 
{
	{ LLMMakeTag('a','r','a','b'), LLM_OTF_SCRIPT_TAG_STRING("Arabic")				LLM_SCR_ARABIC			},
	{ LLMMakeTag('a','r','m','n'), LLM_OTF_SCRIPT_TAG_STRING("Armenian")			LLM_SCR_ARMENIAN		},
	{ LLMMakeTag('b','a','l','i'), LLM_OTF_SCRIPT_TAG_STRING("Balinese")			LLM_SCR_BALINESE		},
	{ LLMMakeTag('b','e','n','g'), LLM_OTF_SCRIPT_TAG_STRING("Bengali")				LLM_SCR_BENGALI			},
	{ LLMMakeTag('b','o','p','o'), LLM_OTF_SCRIPT_TAG_STRING("Bopomofo")			LLM_SCR_BOPOMOFO		},
	{ LLMMakeTag('b','r','a','i'), LLM_OTF_SCRIPT_TAG_STRING("Braille")				LLM_SCR_BRAILLE			},
	{ LLMMakeTag('b','u','g','i') ,LLM_OTF_SCRIPT_TAG_STRING("Buginese")			LLM_SCR_BUGINESE		},
	{ LLMMakeTag('b','u','h','d'), LLM_OTF_SCRIPT_TAG_STRING("Buhid")				LLM_SCR_BUHID			},	
	{ LLMMakeTag('b','y','z','m'), LLM_OTF_SCRIPT_TAG_STRING("Byzantine Music")		LLM_SCR_BYZANTINE_MUSIC	},
	{ LLMMakeTag('c','a','n','s'), LLM_OTF_SCRIPT_TAG_STRING("Canadian Syllabic")   LLM_SCR_CANADIAN		},
	{ LLMMakeTag('c','h','e','r'), LLM_OTF_SCRIPT_TAG_STRING("Cherokee")			LLM_SCR_CHEROKEE		},
	{ LLMMakeTag('h','a','n','i'), LLM_OTF_SCRIPT_TAG_STRING("CJK Ideographic")		LLM_SCR_CJK				},
	{ LLMMakeTag('c','o','p','t'), LLM_OTF_SCRIPT_TAG_STRING("Coptic")				LLM_SCR_COPTIC			},	
	{ LLMMakeTag('c','y','r','l'), LLM_OTF_SCRIPT_TAG_STRING("Cyrillic")			LLM_SCR_CYRILLIC		},
	{ LLMMakeTag('d','f','l','t'), LLM_OTF_SCRIPT_TAG_STRING("Default")				LLM_SCR_DEFAULT			},
	{ LLMMakeTag('d','e','v','a'), LLM_OTF_SCRIPT_TAG_STRING("Devanagari")			LLM_SCR_DEVANAGARI		},
	{ LLMMakeTag('e','t','h','i'), LLM_OTF_SCRIPT_TAG_STRING("Ethiopic")			LLM_SCR_ETHIOPIC		},
	{ LLMMakeTag('g','e','o','r'), LLM_OTF_SCRIPT_TAG_STRING("Georgian")			LLM_SCR_GEORGIAN		},
	{ LLMMakeTag('g','l','a','g') ,LLM_OTF_SCRIPT_TAG_STRING("Glagolitic")			LLM_SCR_GLAGOLITIC		},	
	{ LLMMakeTag('g','r','e','k'), LLM_OTF_SCRIPT_TAG_STRING("Greek")				LLM_SCR_GREEK			},
	{ LLMMakeTag('g','u','j','r'), LLM_OTF_SCRIPT_TAG_STRING("Gujarati")			LLM_SCR_GUJARATI		},
	{ LLMMakeTag('g','u','r','u'), LLM_OTF_SCRIPT_TAG_STRING("Gurmukhi")			LLM_SCR_GURMUKHI		},
	{ LLMMakeTag('j','a','m','o'), LLM_OTF_SCRIPT_TAG_STRING("Hangul Jamo")			LLM_SCR_JAMO			},
	{ LLMMakeTag('h','a','n','g'), LLM_OTF_SCRIPT_TAG_STRING("Hangul")				LLM_SCR_HANGUL			},
	{ LLMMakeTag('h','a','n','o'), LLM_OTF_SCRIPT_TAG_STRING("Hanunoo")				LLM_SCR_HANUNOO			},	
	{ LLMMakeTag('h','e','b','r'), LLM_OTF_SCRIPT_TAG_STRING("Hebrew")				LLM_SCR_HEBREW			},
	{ LLMMakeTag('h','i','r','a'), LLM_OTF_SCRIPT_TAG_STRING("Hiragana")			LLM_SCR_HIRAGANA		},
	{ LLMMakeTag('k','n','d','a'), LLM_OTF_SCRIPT_TAG_STRING("Kannada")				LLM_SCR_KANNADA			},
	{ LLMMakeTag('k','a','n','a'), LLM_OTF_SCRIPT_TAG_STRING("Katakana")			LLM_SCR_KATAKANA		},
	{ LLMMakeTag('k','h','m','r'), LLM_OTF_SCRIPT_TAG_STRING("Khmer")				LLM_SCR_KHMER			},
	{ LLMMakeTag('l','a','o',' '), LLM_OTF_SCRIPT_TAG_STRING("Lao")					LLM_SCR_LAO				},
	{ LLMMakeTag('l','a','t','n'), LLM_OTF_SCRIPT_TAG_STRING("Latin")				LLM_SCR_LATIN			},
	{ LLMMakeTag('l','i','m','b'), LLM_OTF_SCRIPT_TAG_STRING("Limbu")				LLM_SCR_LIMBU			},	
	{ LLMMakeTag('m','l','y','m'), LLM_OTF_SCRIPT_TAG_STRING("Malayalam")			LLM_SCR_MALAYALAM		},
	{ LLMMakeTag('m','o','n','g'), LLM_OTF_SCRIPT_TAG_STRING("Mongolian")			LLM_SCR_MONGOLIAN		},
	{ LLMMakeTag('m','y','m','r'), LLM_OTF_SCRIPT_TAG_STRING("Myanmar")				LLM_SCR_MYANMAR			},
	{ LLMMakeTag('n','k','o',' '), LLM_OTF_SCRIPT_TAG_STRING("NKO")					LLM_SCR_NKO				},	
	{ LLMMakeTag('o','g','a','m'), LLM_OTF_SCRIPT_TAG_STRING("Ogham")				LLM_SCR_OGHAM			},
	{ LLMMakeTag('o','r','y','a'), LLM_OTF_SCRIPT_TAG_STRING("Oriya")				LLM_SCR_ORIYA			},
	{ LLMMakeTag('p','h','a','g'), LLM_OTF_SCRIPT_TAG_STRING("Phags-pa")			LLM_SCR_PHAG			},
	{ LLMMakeTag('p','h','n','x'), LLM_OTF_SCRIPT_TAG_STRING("Phoenician")			LLM_SCR_PHOENICIAN		},	
	{ LLMMakeTag('p','r','v','t'), LLM_OTF_SCRIPT_TAG_STRING("Private")				LLM_SCR_PRIVATE			},		
	{ LLMMakeTag('r','u','n','r'), LLM_OTF_SCRIPT_TAG_STRING("Runic")				LLM_SCR_RUNIC			},
	{ LLMMakeTag('s','i','n','h'), LLM_OTF_SCRIPT_TAG_STRING("Sinhala")				LLM_SCR_SINHALA			},
	{ LLMMakeTag('s','y','l','o'), LLM_OTF_SCRIPT_TAG_STRING("Syloti Nagri")		LLM_SCR_SYLOTI			},	
	{ LLMMakeTag('s','y','r','c'), LLM_OTF_SCRIPT_TAG_STRING("Syriac")				LLM_SCR_SYRIAC			},
	{ LLMMakeTag('t','g','l','g') ,LLM_OTF_SCRIPT_TAG_STRING("Tagalog")				LLM_SCR_TAGALOG			},
	{ LLMMakeTag('t','a','g','b'), LLM_OTF_SCRIPT_TAG_STRING("Tagbanwa")			LLM_SCR_TAGBANWA		},
	{ LLMMakeTag('t','a','l','e'), LLM_OTF_SCRIPT_TAG_STRING("Tai Le")				LLM_SCR_TAILE			},
	{ LLMMakeTag('t','a','l','u'), LLM_OTF_SCRIPT_TAG_STRING("Tai Lu")				LLM_SCR_TAILU			},	
	{ LLMMakeTag('t','a','m','l'), LLM_OTF_SCRIPT_TAG_STRING("Tamil")				LLM_SCR_TAMIL			},
	{ LLMMakeTag('t','e','l','u'), LLM_OTF_SCRIPT_TAG_STRING("Telugu")				LLM_SCR_TELUGU			},
	{ LLMMakeTag('t','h','a','a'), LLM_OTF_SCRIPT_TAG_STRING("Thaana")				LLM_SCR_THAANA			},
	{ LLMMakeTag('t','h','a','i'), LLM_OTF_SCRIPT_TAG_STRING("Thai")				LLM_SCR_THAI			},
	{ LLMMakeTag('t','i','b','t'), LLM_OTF_SCRIPT_TAG_STRING("Tibetan")				LLM_SCR_TIBETAN			},
	{ LLMMakeTag('t','f','n','g'), LLM_OTF_SCRIPT_TAG_STRING("Tifinagh")			LLM_SCR_TIFINAGH		},
	{ LLMMakeTag('y','i',' ',' '), LLM_OTF_SCRIPT_TAG_STRING("Yi")					LLM_SCR_YI				}
};

#define LLMMakeScriptPropTag( __irtl , __icplx , __lkpsf  )  \
							(uint8)( (__irtl & 0x1) | ((__icplx & 0x1) << 1) | ((__lkpsf & 0x1) << 2))

static const uint8 ScriptPropLMap[LLM_MAX_OTF_SCRIPT_ID] =
{
	
	
	 LLMMakeScriptPropTag(1, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 1) ,
	 LLMMakeScriptPropTag(1, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 1) , 
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 1) ,
	 LLMMakeScriptPropTag(0, 1, 1) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(1, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,	
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(1, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 1, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) ,
	 LLMMakeScriptPropTag(0, 0, 0) 
};


static const uint32 NumScriptTables = sizeof(ScriptTagArray)/sizeof(OTFScriptTag);

int 
LLMisScriptRtoL(LLMScriptName scriptName INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	if(scriptName != LLM_SCR_NONE)
	{
		LLM_CLIENT_ASSERT((scriptName < LLM_MAX_OTF_SCRIPT_ID), LLM_ERR_INTERNAL_OTF_SCRIPT, llmEnv);
		return (int)(0x01 & ScriptPropLMap[scriptName]);
	}
	return 0;

}

int 
LLMisScriptComplex(LLMScriptName scriptName INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	if(scriptName != LLM_SCR_NONE)
	{
		LLM_CLIENT_ASSERT((scriptName < LLM_MAX_OTF_SCRIPT_ID), LLM_ERR_INTERNAL_OTF_SCRIPT, llmEnv);
		return (int)(0x02 & ScriptPropLMap[scriptName]);
	}
	return 0;

}

#ifdef LLM_USE_SEAT_BELTS
uint8
LLMgetScriptSyllableLookupMask(LLMScriptName scriptName INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	if(scriptName != LLM_SCR_NONE)
	{
		LLM_CLIENT_ASSERT((scriptName < LLM_MAX_OTF_SCRIPT_ID), LLM_ERR_INTERNAL_OTF_SCRIPT, llmEnv);
		return (uint8)(0x04 & ScriptPropLMap[scriptName]);
	}
	return 0;
	
}
#endif 


const OTFScriptTag * 
getScriptFromTag(uint32 tag)
{
	uint32 index;
	
	LLM_NORMALIZE_TAG(tag);

	for(index = 0; index < NumScriptTables; index ++)
	{
		
		if(ScriptTagArray[index].tag == tag)
		{
			return &ScriptTagArray[index];
		}
	}

	return NULL;

}


const OTFScriptTag * 
getScriptFromID(LLMScriptName id)
{
	
	if(id >= LLM_MAX_OTF_SCRIPT_ID)
	{
		return NULL;
	}
	else
	{
		return &ScriptTagArray[id];
	}

}





#endif 


