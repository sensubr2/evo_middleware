/*
 * otffeature.c
 * $Header: /home/archive/Panorama/layout/otf/src/otffeature.c,v 1.19 2012/02/09 14:21:47 manish Exp $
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
#include LLM_OTFFEATURE_HEADER
#include LLM_OTF_HEADER
#include LLM_OTFCOMMON_HEADER

#ifdef ENABLE_GRACEFUL_HANDLING
#include LLM_PLACER_HEADER
#endif 

#if defined(ENABLE_LLE) && defined(ENABLE_OTF)

#ifdef ENABLE_OTFTAGS_STRINGS
#define LLM_OTF_FEATURE_TAG_STRING(__string__)	, __string__
#else
#define LLM_OTF_FEATURE_TAG_STRING(__string__)
#endif 


static const OTFFeatureTag FeatureTags[] = 
{
	{ LLMMakeTag('a', 'a', 'l', 't'), GSUBPOS_AALT	LLM_OTF_FEATURE_TAG_STRING("Access All Alternates")						},
	{ LLMMakeTag('a', 'b', 'v', 'f'), GSUBPOS_ABVF	LLM_OTF_FEATURE_TAG_STRING( "Above Base Forms")							},
	{ LLMMakeTag('a', 'b', 'v', 'm'), GSUBPOS_ABVM	LLM_OTF_FEATURE_TAG_STRING("Above-base Mark Positioning")				},
	{ LLMMakeTag('a', 'b', 'v', 's'), GSUBPOS_ABVS	LLM_OTF_FEATURE_TAG_STRING("Above Base Substitutions")					},
#ifdef ENABLE_NATIVE_OTF
	{ LLMMakeTag('a', 'b', 'v', 't'), GSUBPOS_ABVT	LLM_OTF_FEATURE_TAG_STRING("Abbreviate")								},
#endif 
	{ LLMMakeTag('a', 'f', 'r', 'c'), GSUBPOS_AFRC	LLM_OTF_FEATURE_TAG_STRING("Alternative Fractions")						},
	{ LLMMakeTag('a', 'k', 'h', 'n'), GSUBPOS_AKHN	LLM_OTF_FEATURE_TAG_STRING("Akhand")									},
#ifdef ENABLE_NATIVE_OTF
	{ LLMMakeTag('a', 'l', 'c', 'p'), GSUBPOS_ALCP	LLM_OTF_FEATURE_TAG_STRING("All Capitals")								},
#endif 
	{ LLMMakeTag('b', 'l', 'w', 'f'), GSUBPOS_BLWF	LLM_OTF_FEATURE_TAG_STRING("Below-base Forms")							},
	{ LLMMakeTag('b', 'l', 'w', 'm'), GSUBPOS_BLWM	LLM_OTF_FEATURE_TAG_STRING("Below-base Mark Positioning")				},
	{ LLMMakeTag('b', 'l', 'w', 's'), GSUBPOS_BLWS	LLM_OTF_FEATURE_TAG_STRING("Below-base Substitutions")					},
	{ LLMMakeTag('c', '2', 'p', 'c'), GSUBPOS_C2PC	LLM_OTF_FEATURE_TAG_STRING("Petite Capitals From Capitals")				},
	{ LLMMakeTag('c', '2', 's', 'c'), GSUBPOS_C2SC	LLM_OTF_FEATURE_TAG_STRING("Small Capitals From Capitals")				},
	{ LLMMakeTag('c', 'a', 'l', 't'), GSUBPOS_CALT	LLM_OTF_FEATURE_TAG_STRING("Contextual Alternates")						},
	{ LLMMakeTag('c', 'a', 's', 'e'), GSUBPOS_CASE	LLM_OTF_FEATURE_TAG_STRING("Case-Sensitive Forms")						},
	{ LLMMakeTag('c', 'c', 'm', 'p'), GSUBPOS_CCMP	LLM_OTF_FEATURE_TAG_STRING("Glyph Composition/Decomposition")			},
	{ LLMMakeTag('c', 'l', 'i', 'g'), GSUBPOS_CLIG	LLM_OTF_FEATURE_TAG_STRING("Contextual Ligatures")						},
	{ LLMMakeTag('c', 'p', 's', 'p'), GSUBPOS_CPSP	LLM_OTF_FEATURE_TAG_STRING("Capital Spacing")							},
	{ LLMMakeTag('c', 'r', 'c', 'y'), GSUBPOS_CRCY	LLM_OTF_FEATURE_TAG_STRING("Currency")									},
	{ LLMMakeTag('c', 's', 'w', 'h'), GSUBPOS_CSWH	LLM_OTF_FEATURE_TAG_STRING("Contextual Swash")							},
	{ LLMMakeTag('c', 'u', 'r', 's'), GSUBPOS_CURS	LLM_OTF_FEATURE_TAG_STRING("Cursive Positioning")						},
	{ LLMMakeTag('d', 'i', 's', 't'), GSUBPOS_DIST	LLM_OTF_FEATURE_TAG_STRING("Distances")									},
	{ LLMMakeTag('d', 'l', 'i', 'g'), GSUBPOS_DLIG	LLM_OTF_FEATURE_TAG_STRING("Discretionary Ligatures")					},
	{ LLMMakeTag('d', 'n', 'o', 'm'), GSUBPOS_DNOM	LLM_OTF_FEATURE_TAG_STRING("Denominators")								},
	{ LLMMakeTag('e', 'x', 'p', 't'), GSUBPOS_EXPT	LLM_OTF_FEATURE_TAG_STRING("Expert Fomrms")								},
	{ LLMMakeTag('f', 'a', 'l', 't'), GSUBPOS_FALT	LLM_OTF_FEATURE_TAG_STRING("Final Glyph on Line Alternates")			},
	{ LLMMakeTag('f', 'i', 'n', '2'), GSUBPOS_FIN2	LLM_OTF_FEATURE_TAG_STRING("Terminal Form #2")							},
	{ LLMMakeTag('f', 'i', 'n', '3'), GSUBPOS_FIN3	LLM_OTF_FEATURE_TAG_STRING("Terminal Form #3")							},
	{ LLMMakeTag('f', 'i', 'n', 'a'), GSUBPOS_FINA	LLM_OTF_FEATURE_TAG_STRING("Terminal Forms")							},
	{ LLMMakeTag('f', 'r', 'a', 'c'), GSUBPOS_FRAC	LLM_OTF_FEATURE_TAG_STRING("Fractions")									},
#ifdef ENABLE_NATIVE_OTF
	{ LLMMakeTag('f', 'r', 'm', 'l'), GSUBPOS_FRML	LLM_OTF_FEATURE_TAG_STRING("Formalize")									},
#endif 
	{ LLMMakeTag('f', 'w', 'i', 'd'), GSUBPOS_FWID	LLM_OTF_FEATURE_TAG_STRING("Full Widths")								},
	{ LLMMakeTag('h', 'a', 'l', 'f'), GSUBPOS_HALF	LLM_OTF_FEATURE_TAG_STRING("Half Widths")								},
	{ LLMMakeTag('h', 'a', 'l', 'n'), GSUBPOS_HALN	LLM_OTF_FEATURE_TAG_STRING("Halant Forms")								},
	{ LLMMakeTag('h', 'a', 'l', 't'), GSUBPOS_HALT	LLM_OTF_FEATURE_TAG_STRING("Alternate Half Widths")						},
	{ LLMMakeTag('h', 'i', 's', 't'), GSUBPOS_HIST	LLM_OTF_FEATURE_TAG_STRING("Historical Forms")							},
	{ LLMMakeTag('h', 'k', 'n', 'a'), GSUBPOS_HKNA	LLM_OTF_FEATURE_TAG_STRING("Horizontal Kana Alternates")				},
	{ LLMMakeTag('h', 'l', 'i', 'g'), GSUBPOS_HLIG	LLM_OTF_FEATURE_TAG_STRING("Horizontal Ligatures")						},
	{ LLMMakeTag('h', 'n', 'l', 'g'), GSUBPOS_HNLG	LLM_OTF_FEATURE_TAG_STRING("Hangul")									},
	{ LLMMakeTag('h', 'o', 'j', 'o'), GSUBPOS_HOJO	LLM_OTF_FEATURE_TAG_STRING("Hojo Kanji Forms")							},
	{ LLMMakeTag('h', 'w', 'i', 'd'), GSUBPOS_HWID	LLM_OTF_FEATURE_TAG_STRING("Half Widths")								},
	{ LLMMakeTag('i', 'n', 'i', 't'), GSUBPOS_INIT	LLM_OTF_FEATURE_TAG_STRING("Init Forms")								},
	{ LLMMakeTag('i', 's', 'o', 'l'), GSUBPOS_ISOL	LLM_OTF_FEATURE_TAG_STRING("Isolated Forms")							},
	{ LLMMakeTag('i', 't', 'a', 'l'), GSUBPOS_ITAL	LLM_OTF_FEATURE_TAG_STRING("Italics")									},
	{ LLMMakeTag('j', 'a', 'l', 't'), GSUBPOS_JALT	LLM_OTF_FEATURE_TAG_STRING("Justification Alternatives")				},
	{ LLMMakeTag('j', 'p', '0', '3'), GSUBPOS_JP03	LLM_OTF_FEATURE_TAG_STRING("JIS03 Forms")								},
	{ LLMMakeTag('j', 'p', '7', '8'), GSUBPOS_JP78	LLM_OTF_FEATURE_TAG_STRING("JIS79 Forms")								},
	{ LLMMakeTag('j', 'p', '8', '3'), GSUBPOS_JP83	LLM_OTF_FEATURE_TAG_STRING("JIS83 Forms")								},
	{ LLMMakeTag('j', 'p', '9', '0'), GSUBPOS_JP90	LLM_OTF_FEATURE_TAG_STRING("JIS90 Forms")								},
	{ LLMMakeTag('k', 'e', 'r', 'n'), GSUBPOS_KERN	LLM_OTF_FEATURE_TAG_STRING("Kerning")									},
	{ LLMMakeTag('l', 'f', 'b', 'd'), GSUBPOS_LFBD	LLM_OTF_FEATURE_TAG_STRING("Left Bounds")								},
	{ LLMMakeTag('l', 'i', 'g', 'a'), GSUBPOS_LIGA	LLM_OTF_FEATURE_TAG_STRING("Standard Ligatures")						},
	{ LLMMakeTag('l', 'j', 'm', 'o'), GSUBPOS_LJMO	LLM_OTF_FEATURE_TAG_STRING("Leading Jamo Forms")						},
	{ LLMMakeTag('l', 'n', 'u', 'm'), GSUBPOS_LNUM	LLM_OTF_FEATURE_TAG_STRING("Lining Features")							},
	{ LLMMakeTag('l', 'o', 'c', 'l'), GSUBPOS_LOCL	LLM_OTF_FEATURE_TAG_STRING("Localized Forms")							},
	{ LLMMakeTag('m', 'a', 'r', 'k'), GSUBPOS_MARK	LLM_OTF_FEATURE_TAG_STRING("Marking Positioning")						},
	{ LLMMakeTag('m', 'e', 'd', '2'), GSUBPOS_MED2	LLM_OTF_FEATURE_TAG_STRING("Medial Form #3")							},
	{ LLMMakeTag('m', 'e', 'd', 'i'), GSUBPOS_MEDI	LLM_OTF_FEATURE_TAG_STRING("Medial Forms")								},
	{ LLMMakeTag('m', 'g', 'r', 'k'), GSUBPOS_MGRK	LLM_OTF_FEATURE_TAG_STRING("Mathematical Greek")						},
	{ LLMMakeTag('m', 'k', 'm', 'k'), GSUBPOS_MKMK	LLM_OTF_FEATURE_TAG_STRING("Mark to Mark Positioning")					},
	{ LLMMakeTag('m', 's', 'e', 't'), GSUBPOS_MSET	LLM_OTF_FEATURE_TAG_STRING("Mark Positioning via Substitution")			},
	{ LLMMakeTag('n', 'a', 'l', 't'), GSUBPOS_NALT	LLM_OTF_FEATURE_TAG_STRING("Alternate Annotation Forms")				},
	{ LLMMakeTag('n', 'l', 'c', 'k'), GSUBPOS_NLCK	LLM_OTF_FEATURE_TAG_STRING("NLC Kanji Forms")							},
	{ LLMMakeTag('n', 'u', 'k', 't'), GSUBPOS_NUKT	LLM_OTF_FEATURE_TAG_STRING("Nukta Forms")								},
	{ LLMMakeTag('n', 'u', 'm', 'r'), GSUBPOS_NUMR	LLM_OTF_FEATURE_TAG_STRING("Numerators")								},
	{ LLMMakeTag('o', 'n', 'u', 'm'), GSUBPOS_ONUM	LLM_OTF_FEATURE_TAG_STRING("Oldstyle Figures")							},
	{ LLMMakeTag('o', 'p', 'b', 'd'), GSUBPOS_OPBD	LLM_OTF_FEATURE_TAG_STRING("Optical Bounds")							},
	{ LLMMakeTag('o', 'r', 'd', 'n'), GSUBPOS_ORDN	LLM_OTF_FEATURE_TAG_STRING("Ordinals")									},
	{ LLMMakeTag('o', 'r', 'n', 'm'), GSUBPOS_ORNM	LLM_OTF_FEATURE_TAG_STRING("Ornaments")									},
	{ LLMMakeTag('p', 'a', 'l', 't'), GSUBPOS_PALT	LLM_OTF_FEATURE_TAG_STRING("Proportional Alternate Widths")				},
	{ LLMMakeTag('p', 'c', 'a', 'p'), GSUBPOS_PCAP	LLM_OTF_FEATURE_TAG_STRING("Petite Capitals")							},
	{ LLMMakeTag('p', 'n', 'u', 'm'), GSUBPOS_PNUM	LLM_OTF_FEATURE_TAG_STRING("Proportional Figures")						},
	{ LLMMakeTag('p', 'r', 'e', 'f'), GSUBPOS_PREF	LLM_OTF_FEATURE_TAG_STRING("Pre-base Forms")							},
	{ LLMMakeTag('p', 'r', 'e', 's'), GSUBPOS_PRES	LLM_OTF_FEATURE_TAG_STRING("Pre-base Substitutions")					},
	{ LLMMakeTag('p', 's', 't', 'f'), GSUBPOS_PSTF	LLM_OTF_FEATURE_TAG_STRING("Post-base Forms")							},
	{ LLMMakeTag('p', 's', 't', 's'), GSUBPOS_PSTS	LLM_OTF_FEATURE_TAG_STRING("Post-base Substitutions")					},
	{ LLMMakeTag('p', 'w', 'i', 'd'), GSUBPOS_PWID	LLM_OTF_FEATURE_TAG_STRING("Proportional Widths")						},
	{ LLMMakeTag('q', 'w', 'i', 'd'), GSUBPOS_QWID	LLM_OTF_FEATURE_TAG_STRING("Quarter Widths")							},
	{ LLMMakeTag('r', 'a', 'n', 'd'), GSUBPOS_RAND	LLM_OTF_FEATURE_TAG_STRING("Randomize")									},
	{ LLMMakeTag('r', 'l', 'i', 'g'), GSUBPOS_RLIG	LLM_OTF_FEATURE_TAG_STRING("Required Ligatures")						},
	{ LLMMakeTag('r', 'p', 'h', 'f'), GSUBPOS_RPHF	LLM_OTF_FEATURE_TAG_STRING("Reph Form")									},
	{ LLMMakeTag('r', 't', 'b', 'd'), GSUBPOS_RTBD	LLM_OTF_FEATURE_TAG_STRING("Right Bound")								},
	{ LLMMakeTag('r', 't', 'l', 'a'), GSUBPOS_RTLA	LLM_OTF_FEATURE_TAG_STRING("Right-to-left alternates")					},
	{ LLMMakeTag('r', 'u', 'b', 'y'), GSUBPOS_RUBY	LLM_OTF_FEATURE_TAG_STRING("Ruby Notation Forms")						},
	{ LLMMakeTag('s', 'a', 'l', 't'), GSUBPOS_SALT	LLM_OTF_FEATURE_TAG_STRING("Stylistic Alternates")						},
	{ LLMMakeTag('s', 'i', 'n', 'f'), GSUBPOS_SINF	LLM_OTF_FEATURE_TAG_STRING("Scientific Inferiors")						},
	{ LLMMakeTag('s', 'i', 'z', 'e'), GSUBPOS_SIZE	LLM_OTF_FEATURE_TAG_STRING("Optical Size")								},
	{ LLMMakeTag('s', 'm', 'c', 'p'), GSUBPOS_SMCP	LLM_OTF_FEATURE_TAG_STRING("Small Capitals")							},
	{ LLMMakeTag('s', 'm', 'p', 'l'), GSUBPOS_SMPL	LLM_OTF_FEATURE_TAG_STRING("Simplified Forms")							},
	{ LLMMakeTag('s', 's', '0', '1'), GSUBPOS_SS01	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 01")							},
	{ LLMMakeTag('s', 's', '0', '2'), GSUBPOS_SS02	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 02")							},
	{ LLMMakeTag('s', 's', '0', '3'), GSUBPOS_SS03	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 03")							},
	{ LLMMakeTag('s', 's', '0', '4'), GSUBPOS_SS04	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 04")							},
	{ LLMMakeTag('s', 's', '0', '5'), GSUBPOS_SS05	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 05")							},
	{ LLMMakeTag('s', 's', '0', '6'), GSUBPOS_SS06	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 06")							},
	{ LLMMakeTag('s', 's', '0', '7'), GSUBPOS_SS07	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 07")							},
	{ LLMMakeTag('s', 's', '0', '8'), GSUBPOS_SS08	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 08")							},
	{ LLMMakeTag('s', 's', '0', '9'), GSUBPOS_SS09	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 09")							},
	{ LLMMakeTag('s', 's', '1', '0'), GSUBPOS_SS10	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 10")							},
	{ LLMMakeTag('s', 's', '1', '1'), GSUBPOS_SS11	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 11")							},
	{ LLMMakeTag('s', 's', '1', '2'), GSUBPOS_SS12	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 12")							},
	{ LLMMakeTag('s', 's', '1', '3'), GSUBPOS_SS13	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 13")							},
	{ LLMMakeTag('s', 's', '1', '4'), GSUBPOS_SS14	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 14")							},
	{ LLMMakeTag('s', 's', '1', '5'), GSUBPOS_SS15	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 15")							},
	{ LLMMakeTag('s', 's', '1', '6'), GSUBPOS_SS16	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 16")							},
	{ LLMMakeTag('s', 's', '1', '7'), GSUBPOS_SS17	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 17")							},
	{ LLMMakeTag('s', 's', '1', '8'), GSUBPOS_SS18	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 18")							},
	{ LLMMakeTag('s', 's', '1', '9'), GSUBPOS_SS19	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 19")							},
	{ LLMMakeTag('s', 's', '2', '0'), GSUBPOS_SS20	LLM_OTF_FEATURE_TAG_STRING("Stylistic Set 20")							},
	{ LLMMakeTag('s', 'u', 'b', 's'), GSUBPOS_SUBS	LLM_OTF_FEATURE_TAG_STRING("Subscript")									},
	{ LLMMakeTag('s', 'u', 'p', 's'), GSUBPOS_SUPS	LLM_OTF_FEATURE_TAG_STRING("Superscript")								},
	{ LLMMakeTag('s', 'w', 's', 'h'), GSUBPOS_SWSH	LLM_OTF_FEATURE_TAG_STRING("Swash")										},
	{ LLMMakeTag('t', 'i', 't', 'l'), GSUBPOS_TITL	LLM_OTF_FEATURE_TAG_STRING("Titling")									},
	{ LLMMakeTag('t', 'j', 'm', 'o'), GSUBPOS_TJMO	LLM_OTF_FEATURE_TAG_STRING("Trailing Jamo Forms")						},
	{ LLMMakeTag('t', 'n', 'a', 'm'), GSUBPOS_TNAM	LLM_OTF_FEATURE_TAG_STRING("Traditional Name Forms")					},
	{ LLMMakeTag('t', 'n', 'u', 'm'), GSUBPOS_TNUM	LLM_OTF_FEATURE_TAG_STRING("Tabular Figures")							},
	{ LLMMakeTag('t', 'r', 'a', 'd'), GSUBPOS_TRAD	LLM_OTF_FEATURE_TAG_STRING("Traditional Forms")							},
	{ LLMMakeTag('t', 'w', 'i', 'd'), GSUBPOS_TWID	LLM_OTF_FEATURE_TAG_STRING("Third Widths")								},
	{ LLMMakeTag('u', 'n', 'i', 'c'), GSUBPOS_UNIC	LLM_OTF_FEATURE_TAG_STRING("Unicase")									},
	{ LLMMakeTag('v', 'a', 'l', 't'), GSUBPOS_VALT	LLM_OTF_FEATURE_TAG_STRING("Alternate Vertical Metrics")				},
	{ LLMMakeTag('v', 'a', 't', 'u'), GSUBPOS_VATU	LLM_OTF_FEATURE_TAG_STRING("Vattu Variants")							},
	{ LLMMakeTag('v', 'e', 'r', 't'), GSUBPOS_VERT	LLM_OTF_FEATURE_TAG_STRING("Vertical Alternates")						},
	{ LLMMakeTag('v', 'h', 'a', 'l'), GSUBPOS_VHAL	LLM_OTF_FEATURE_TAG_STRING("Alternate Vertical Half Metrics")			},
	{ LLMMakeTag('v', 'j', 'm', 'o'), GSUBPOS_VJMO	LLM_OTF_FEATURE_TAG_STRING("Vowel Jamo Forms")							},
	{ LLMMakeTag('v', 'k', 'n', 'a'), GSUBPOS_VKNA	LLM_OTF_FEATURE_TAG_STRING("Vertical Kana Alternatives")				},
	{ LLMMakeTag('v', 'k', 'r', 'n'), GSUBPOS_VKRN	LLM_OTF_FEATURE_TAG_STRING("Vertical Kerning")							},
	{ LLMMakeTag('v', 'p', 'a', 'l'), GSUBPOS_VPAL	LLM_OTF_FEATURE_TAG_STRING("Proportional Alternate Vertical Metrics")	},
	{ LLMMakeTag('v', 'r', 't', '2'), GSUBPOS_VRT2	LLM_OTF_FEATURE_TAG_STRING("Vertical Alternates and Rotation")			},
	{ LLMMakeTag('z', 'e', 'r', 'o'), GSUBPOS_ZERO	LLM_OTF_FEATURE_TAG_STRING("Slashed Zero")								},
	{ LLMMakeTag('z', 'z', 'z', 'z'), GSUBPOS_UNWN	LLM_OTF_FEATURE_TAG_STRING("UNWN - Basically the unknown one")			}

};



static const int NumFeatureTags = (sizeof(FeatureTags)/sizeof(OTFFeatureTag));



int isFeatureSupported (uint32 tag)
{
	register uint16 start = 0;
	register uint16 end = (uint16)NumFeatureTags;
	register uint16 mid;

	LLM_NORMALIZE_TAG(tag);
	
	while(start < end)
	{
		mid = (uint16)((start + end) >> 1);

		if(tag == FeatureTags[mid].tag)
		{
			return 1;
		}
		else if(tag < FeatureTags[mid].tag)
		{
			end = mid;
		}
		else
		{
			start = (uint16)(mid + 1);
		}
	}

	
	return 0;

}


const OTFFeatureTag * 
getFeatureFromID (LLMFeatureName id INCLUDE_ARG_GRACEFULLY(void * ph))
{
	LLM_CLIENT_ASSERT((((int)id >= 0) && (id < MAX_FEATURE_NAME)), LLM_ERR_INTERNAL_OTF_FTR, ((PlaceHolder *)ph)->llmEnv);

	return &FeatureTags[id];

}


const OTFFeatureTag * 
getFeatureFromTag (uint32 tag)
{
	register uint16 start = 0;
	register uint16 end = (uint16)NumFeatureTags;
	register uint16 mid;

	while(start < end)
	{
		mid = (uint16)((start + end) >> 1);

		if(tag == FeatureTags[mid].tag)
		{
			return &FeatureTags[mid];
		}
		else if(tag < FeatureTags[mid].tag)
		{
			end = mid;
		}
		else
		{
			start = (uint16)(mid + 1);
		}
	}

	
	return &FeatureTags[GSUBPOS_UNWN];

}

#endif 



