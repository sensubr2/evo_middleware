/*
 * LLMNativeOTF.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMNativeOTF.cpp,v 1.2 2012/02/29 08:34:01 manish Exp $
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Manish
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


#include "LLMNativeOTF.h"

#ifdef ENABLE_NATIVE_OTF



#ifdef ENABLE_SMARTSCALE
#define alcpFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	allCapsLookupIndex,				\
	&FeatureTags[GSUBPOS_ALCP]		\
}																

#define pcapFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	petiteCapsLookupIndex,			\
	&FeatureTags[GSUBPOS_PCAP]		\
}																

#define smcpFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	smallCapsLookupIndex,			\
	&FeatureTags[GSUBPOS_SMCP]		\
}																
#endif 

#define abvtFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	abvtLookupIndex,				\
	&FeatureTags[GSUBPOS_ABVT]		\
}																

#define frmlFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	frmlLookupIndex,				\
	&FeatureTags[GSUBPOS_FRML]		\
}																



#define supsFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	supsLookupIndexArr,				\
	&FeatureTags[GSUBPOS_SUPS]		\
}																

#define sinfFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	sinfLookupIndexArr,				\
	&FeatureTags[GSUBPOS_SINF]		\
}																

#define fracFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	fracLookupIndexArr,				\
	&FeatureTags[GSUBPOS_FRAC]		\
}																

#define subsFeature_recData {		\
	0x0001,							\
	0x00,							\
	0x00,							\
	subsLookupIndexArr,				\
	&FeatureTags[GSUBPOS_SUBS]		\
}																





#define gsubDefaultLangSys \
	{&DefaultLangsysTag, (sizeof(gsubDefaultLangFeatures)/sizeof(gsubDefaultLangFeatures[0])), gsubDefaultLangFeatures, 0x0000}

#ifdef ENABLE_SMARTSCALE


#define gposDefaultLangSys \
	{&DefaultLangsysTag, (sizeof(gposDefaultLangFeatures)/sizeof(gposDefaultLangFeatures[0])), gposDefaultLangFeatures, 0x0000}
#endif 


static const OTFFeatureTag FeatureTags[] = 
{
	{ LLMMakeTag('a', 'a', 'l', 't'), GSUBPOS_AALT	LLM_OTF_FEATURE_TAG_STRING("Access All Alternates")						},
	{ LLMMakeTag('a', 'b', 'v', 'f'), GSUBPOS_ABVF	LLM_OTF_FEATURE_TAG_STRING( "Above Base Forms")							},
	{ LLMMakeTag('a', 'b', 'v', 'm'), GSUBPOS_ABVM	LLM_OTF_FEATURE_TAG_STRING("Above-base Mark Positioning")				},
	{ LLMMakeTag('a', 'b', 'v', 's'), GSUBPOS_ABVS	LLM_OTF_FEATURE_TAG_STRING("Above Base Substitutions")					},
	{ LLMMakeTag('a', 'b', 'v', 't'), GSUBPOS_ABVT	LLM_OTF_FEATURE_TAG_STRING("Abbreviate")								},
	{ LLMMakeTag('a', 'f', 'r', 'c'), GSUBPOS_AFRC	LLM_OTF_FEATURE_TAG_STRING("Alternative Fractions")						},
	{ LLMMakeTag('a', 'k', 'h', 'n'), GSUBPOS_AKHN	LLM_OTF_FEATURE_TAG_STRING("Akhand")									},
	{ LLMMakeTag('a', 'l', 'c', 'p'), GSUBPOS_ALCP	LLM_OTF_FEATURE_TAG_STRING("All Capitals")								},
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
	{ LLMMakeTag('f', 'r', 'm', 'l'), GSUBPOS_FRML	LLM_OTF_FEATURE_TAG_STRING("Formalize")									},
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

static const OTFLangsysTag DefaultLangsysTag = { LlmMakeTag('d','f','l','t'), LLM_OTF_LANSYS_TAG_STRING("Default") OTF_LANGSYS_DEFAULT	};

static const OTFScriptTag ScriptTagArray[] = 
{
	{ LLMMakeTag('l','a','t','n'), LLM_OTF_SCRIPT_TAG_STRING("Latin") LLM_SCR_LATIN }
};





static uint8 gsubBuff[] = {
#ifdef ENABLE_SMARTSCALE
	
	
	substFormat(01), offset(absOffset_covtab2_a2z - absOffset_alcp_l1_subtab1_1), 
	0xff, 0xe0,

	
	
	substFormat(03), offset(absOffset_covtab2_a2z - absOffset_pcap_l1_subtab3_1), 
	 0x01, 0x00,  0x00, 0x3c, 0xff, 0xe0,

	
	
	substFormat(03), offset(absOffset_covtab2_a2z - absOffset_smcp_l1_subtab3_1), 
	 0x01, 0x00,  0x00, 0x50, 0xff, 0xe0,
#endif 


	
	
	substFormat(01), offset(absOffset_covtab1_abvt_1 - absOffset_abvt_l4_subtab1_1), 
	ligSetCount(__abvt_Lig_Count__), 
	offset(absOffset_abvt_l4_ligsettab_a - absOffset_abvt_l4_subtab1_1),
	offset(absOffset_abvt_l4_ligsettab_e - absOffset_abvt_l4_subtab1_1),
	offset(absOffset_abvt_l4_ligsettab_f - absOffset_abvt_l4_subtab1_1),
	offset(absOffset_abvt_l4_ligsettab_t - absOffset_abvt_l4_subtab1_1),

	
	substFormat(01), offset(absOffset_covtab1_abvt_1 - absOffset_abvt_l6_subtab1_1), 
	chainSubRuleSetCount(__abvt_chainRule_Count__),  
	offset(absOffset_abvt_l6_CSRStab_a - absOffset_abvt_l6_subtab1_1),
	offset(absOffset_abvt_l6_CSRStab_e - absOffset_abvt_l6_subtab1_1),
	offset(absOffset_abvt_l6_CSRStab_f - absOffset_abvt_l6_subtab1_1),
	offset(absOffset_abvt_l6_CSRStab_t - absOffset_abvt_l6_subtab1_1),


	
	
	substFormat(02), offset(absOffset_covtab1_frml_3 - absOffset_frml_l1_subtab1_1), 
	glyphCount(01),  
	_glyph_(01), 

	
	substFormat(01), offset(absOffset_covtab1_frml_2 - absOffset_frml_l2_subtab1_1), 
	seqCount(__frml_seq_Count__),  
	offset(absOffset_frml_l2_SEQtab_SOH - absOffset_frml_l2_subtab1_1), 
	offset(absOffset_frml_l2_SEQtab_2   - absOffset_frml_l2_subtab1_1), 
	offset(absOffset_frml_l2_SEQtab_4   - absOffset_frml_l2_subtab1_1), 
	offset(absOffset_frml_l2_SEQtab_8   - absOffset_frml_l2_subtab1_1), 

	
	substFormat(04), offset(absOffset_covtab1_frml_1 - absOffset_frml_l6_subtab4_1), 
	chainSubRuleSetCount(__frml_chainRule_Count__),  
	offset(absOffset_frml_l6_CSRStab_2 - absOffset_frml_l6_subtab4_1),
	offset(absOffset_frml_l6_CSRStab_4 - absOffset_frml_l6_subtab4_1),
	offset(absOffset_frml_l6_CSRStab_8 - absOffset_frml_l6_subtab4_1),


	
	
	ligatureCount(__abvt_a_Lig_Count__), 
	offset(absOffset_abvt_l4_ligtab_a_1 - absOffset_abvt_l4_ligsettab_a),
	
	ligatureCount(__abvt_e_Lig_Count__), 
	offset(absOffset_abvt_l4_ligtab_e_1 - absOffset_abvt_l4_ligsettab_e),
	
	ligatureCount(__abvt_f_Lig_Count__), 
	offset(absOffset_abvt_l4_ligtab_f_1 - absOffset_abvt_l4_ligsettab_f),
	
	ligatureCount(__abvt_t_Lig_Count__), 
	offset(absOffset_abvt_l4_ligtab_t_1 - absOffset_abvt_l4_ligsettab_t),

	
	
	ligGlyph(38), lig_compCount(03),  _glyph_(74), _glyph_(65), 
	
	ligGlyph(38), lig_compCount(03),  _glyph_(61), _glyph_(74), 
	
	ligGlyph(34), lig_compCount(03),  _glyph_(6f), _glyph_(72), 
	
	ligGlyph(32), lig_compCount(02),  _glyph_(6f), 


	
	
	
	
	chainSubRuleCount(__abvt_a_chainRule_Count__), 
	offset(absOffset_abvt_l6_CSRtab_a_1 - absOffset_abvt_l6_CSRStab_a),
	
	chainSubRuleCount(__abvt_e_chainRule_Count__), 
	offset(absOffset_abvt_l6_CSRtab_e_1 - absOffset_abvt_l6_CSRStab_e),
	
	chainSubRuleCount(__abvt_f_chainRule_Count__), 
	offset(absOffset_abvt_l6_CSRtab_f_1 - absOffset_abvt_l6_CSRStab_f),
	
	chainSubRuleCount(__abvt_t_chainRule_Count__), 
	offset(absOffset_abvt_l6_CSRtab_t_1 - absOffset_abvt_l6_CSRStab_t),
	offset(absOffset_abvt_l6_CSRtab_t_2 - absOffset_abvt_l6_CSRStab_t),
	offset(absOffset_abvt_l6_CSRtab_t_3 - absOffset_abvt_l6_CSRStab_t),
	
	
	chainSubRuleCount(__frml_2_chainRule_Count__), 
	offset(absOffset_frml_l6_CSRtab_2_1 - absOffset_frml_l6_CSRStab_2),
	offset(absOffset_frml_l6_CSRtab_2_2 - absOffset_frml_l6_CSRStab_2),
	offset(absOffset_frml_l6_CSRtab_2_3 - absOffset_frml_l6_CSRStab_2),
	
	chainSubRuleCount(__frml_4_chainRule_Count__), 
	offset(absOffset_frml_l6_CSRtab_4_1 - absOffset_frml_l6_CSRStab_4),
	
	chainSubRuleCount(__frml_8_chainRule_Count__), 
	offset(absOffset_frml_l6_CSRtab_8_1 - absOffset_frml_l6_CSRStab_8),
	offset(absOffset_frml_l6_CSRtab_8_2 - absOffset_frml_l6_CSRStab_8),

	
	
	
	
	backtrackGlyphCount(01),  _glyph_(6c), 
	inputGlyphCount(03),      _glyph_(74), _glyph_(65), 
	lookaheadGlyphCount(00), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__),
	
	backtrackGlyphCount(02),  _glyph_(67), _glyph_(72), 
	inputGlyphCount(03),      _glyph_(61), _glyph_(74), 
	lookaheadGlyphCount(00), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__),
	
	backtrackGlyphCount(00),
	inputGlyphCount(03),      _glyph_(6f), _glyph_(72), 
	lookaheadGlyphCount(03),  _glyph_(67), _glyph_(65), _glyph_(74), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__),
	
	backtrackGlyphCount(00), 
	inputGlyphCount(02),      _glyph_(6f), 
	lookaheadGlyphCount(03),  _glyph_(64), _glyph_(61), _glyph_(79), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__),
	
	backtrackGlyphCount(00), 
	inputGlyphCount(02),      _glyph_(6f), 
	lookaheadGlyphCount(05),  _glyph_(6e), _glyph_(69), _glyph_(67), _glyph_(68), _glyph_(74), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__),
	
	backtrackGlyphCount(00), 
	inputGlyphCount(02),      _glyph_(6f), 
	lookaheadGlyphCount(06),  _glyph_(6d), _glyph_(6f), _glyph_(72), _glyph_(72), _glyph_(6f), _glyph_(77), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__abvt_l4_1_lookupIndex__), 
	
	
	backtrackGlyphCount(00), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(03),  _glyph_(64), _glyph_(61), _glyph_(79), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 
	
	backtrackGlyphCount(00), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(05),  _glyph_(6e), _glyph_(69), _glyph_(67), _glyph_(68), _glyph_(74), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 
	
	backtrackGlyphCount(00), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(06),  _glyph_(6d), _glyph_(6f), _glyph_(72), _glyph_(72), _glyph_(6f), _glyph_(77), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 
	
	backtrackGlyphCount(00), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(03),  _glyph_(67), _glyph_(65), _glyph_(74), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 
	
	backtrackGlyphCount(02),  _glyph_(72), _glyph_(67), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(00), 
	substCount(01), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 
	
	backtrackGlyphCount(01),  _glyph_(6c), 
	inputGlyphCount(01), 
	lookaheadGlyphCount(00), 
	substCount(02), 
	seqIndex(00), lookupListIndex(__frml_l1_1_lookupIndex__), 
	seqIndex(00), lookupListIndex(__frml_l2_1_lookupIndex__), 


	
	
	
	
	glyphCount(02), 
	_glyph_(74), _glyph_(6f), 
	
	glyphCount(03), 
	_glyph_(66), _glyph_(6f), _glyph_(72), 
	
	glyphCount(03), 
	_glyph_(65), _glyph_(61), _glyph_(74), 
	
	glyphCount(03), 
	_glyph_(61), _glyph_(74), _glyph_(65), 


#ifdef ENABLE_SMARTSCALE
	
	coverageFormat(02), cov_Range_Count(01),  
	_glyph_(61), _glyph_(7a), 0x00, 0x00,
#endif 

	
	coverageFormat(01), glyphCount(04), 
	_glyph_(61), _glyph_(65), _glyph_(66), _glyph_(74), 

	
	coverageFormat(01), glyphCount(03), 
	_glyph_(32), _glyph_(34), _glyph_(38),
	
	coverageFormat(01), glyphCount(04), 
	_glyph_(01), _glyph_(32), _glyph_(34), _glyph_(38), 
	
	coverageFormat(01), glyphCount(01), 
	_glyph_(38)
};



static InputStream gsubLookupIn = {
	gsubBuff,
#ifdef ENABLE_NON_RAM_STREAM
	0,
	NULL,
	0,
#ifdef USE_PRE_CACHING
	NULL,
	0,
#endif
	0,
	0,
#endif

#ifdef COMPRESSED_INPUT_STREAM
	NULL,
	NULL,
#endif

#ifdef ENABLE_WOFF
	NULL,
#endif 
	0,
	sizeof(gsubBuff),
	0,
	0,
	NULL,
	0,
	0,
	0
};


#ifdef ENABLE_SMARTSCALE

static uint8 gposBuff[] = {
	
	
	posFormat(01), offset(absOffset_covtab1_ndhrst - absOffset_sups_l1_subtab1_1), 
	0x01, 0x02,  0x03, 0x00, 0x00, 0x32,

	
	posFormat(01), offset(absOffset_covtab2_0to9 - absOffset_sups_l7_subtab1_1), 
	0x00, 0x0a, 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + (0x06*0x00)), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + (0x06*0x01)), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x02) + (0x04*0x01))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x03) + (0x04*0x02))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x04) + (0x04*0x03))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x05) + (0x04*0x03))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x06) + (0x04*0x03))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x07) + (0x04*0x03))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x08) + (0x04*0x03))), 
	offset((absOffset_sups_l7_posrulset_1 - absOffset_sups_l7_subtab1_1) + ((0x06*0x09) + (0x04*0x03))), 

	
	
	
	posFormat(01), offset(absOffset_covtab2_0to9 - absOffset_sinf_l1_subtab1_1), 
	0x01, 0x02,  0xfe, 0x00, 0x00, 0x33,

	
	posFormat(03), glyphCount(02), posCount(01), 
	offset(absOffset_covtab2_A2z_crb - absOffset_sinf_l7_subtab3_1), 
	offset(absOffset_covtab2_0to9 - absOffset_sinf_l7_subtab3_1), 
	
	seqIndex(01), lookupListIndex(__sinf_l1_1_lookupIndex__), 

	
	
	posFormat(01), offset(absOffset_covtab2_0to9 - absOffset_frac_l1_subtab1_1),
	0x01, 0x03,  0x00, 0x80, 0x03, 0x00, 0x00, 0x3e,

	
	posFormat(01), offset(absOffset_covtab1_slash - absOffset_frac_l1_subtab1_2),
	0x01, 0x00,  0x00, 0x55,

	
	posFormat(01), offset(absOffset_covtab2_0to9 - absOffset_frac_l1_subtab1_3),
	0x01, 0x03,  0xff, 0x80, 0xfe, 0x00, 0x00, 0x3e,

	
	posFormat(03), glyphCount(03), posCount(03), 
	offset(absOffset_covtab2_0to9  - absOffset_frac_l7_subtab3_1),
	offset(absOffset_covtab1_slash - absOffset_frac_l7_subtab3_1),
	offset(absOffset_covtab2_0to9  - absOffset_frac_l7_subtab3_1),
	
	seqIndex(00), lookupListIndex(__frac_l1_1_lookupIndex__), 
	seqIndex(01), lookupListIndex(__frac_l1_2_lookupIndex__), 
	seqIndex(02), lookupListIndex(__frac_l1_3_lookupIndex__), 

	
	
	posFormat(01), offset(absOffset_covtab2_0to9 - absOffset_subs_l1_subtab1_1), 
	0x01, 0x02,  0xfd, 0x00, 0x00, 0x32,


	
	
	posRuleCount(02),  offset((0x000a * 3) + (0x06 * 7) + (0x10 * 0)), offset((0x000a * 3) + (0x06 * 7) + (0x10 * 1)), 
	
	posRuleCount(04),  offset((0x000a * 3) + (0x06 * 6) + (0x10 * 0)), offset((0x000a * 3) + (0x06 * 6) + (0x10 * 1)), 
	                                              offset((0x000a * 3) + (0x06 * 6) + (0x10 * 2)), offset((0x000a * 3) + (0x06 * 6) + (0x10 * 3)), 
	
	posRuleCount(04),  offset((0x000a * 2) + (0x06 * 6) + (0x10 * 0)), offset((0x000a * 2) + (0x06 * 6) + (0x10 * 1)), 
	                                              offset((0x000a * 2) + (0x06 * 6) + (0x10 * 4)), offset((0x000a * 2) + (0x06 * 6) + (0x10 * 5)), 
	
	posRuleCount(04),  offset((0x000a * 1) + (0x06 * 6) + (0x10 * 0)), offset((0x000a * 1) + (0x06 * 6) + (0x10 * 1)), 
	                                              offset((0x000a * 1) + (0x06 * 6) + (0x10 * 6)), offset((0x000a * 1) + (0x06 * 6) + (0x10 * 7)), 
	
	posRuleCount(02),  0x00, 0x24, 0x00, 0x34,
	
	posRuleCount(02),  0x00, 0x1e, 0x00, 0x2e,
	
	posRuleCount(02),  0x00, 0x18, 0x00, 0x28,
	
	posRuleCount(02),  0x00, 0x12, 0x00, 0x22,
	
	posRuleCount(02),  0x00, 0x0c, 0x00, 0x1c,
	
	posRuleCount(02),  0x00, 0x06, 0x00, 0x16,

	
	
	
	glyphCount(03), posCount(02),  _glyph_(54), _glyph_(48), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),
	
	glyphCount(03), posCount(02),  _glyph_(74), _glyph_(68), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),

	
	
	glyphCount(03), posCount(02),  _glyph_(53), _glyph_(54), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),
	
	glyphCount(03), posCount(02),  _glyph_(73), _glyph_(74), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),

	
	
	glyphCount(03), posCount(02),  _glyph_(4e), _glyph_(44), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),
	
	glyphCount(03), posCount(02),  _glyph_(6e), _glyph_(64), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),

	
	
	glyphCount(03), posCount(02),  _glyph_(52), _glyph_(44), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),
	
	glyphCount(03), posCount(02),  _glyph_(72), _glyph_(64), 
	seqIndex(01), lookupListIndex(__sups_l1_1_lookupIndex__), 
	seqIndex(02), lookupListIndex(__sups_l1_1_lookupIndex__),


	
	
	 coverageFormat(01), glyphCount(01), _glyph_(2f),

	
	coverageFormat(01), glyphCount(0c), 
	_glyph_(44), _glyph_(48), _glyph_(4e), _glyph_(52), _glyph_(53), _glyph_(54), 
	_glyph_(64), _glyph_(68), _glyph_(6e), _glyph_(72), _glyph_(73), _glyph_(74), 

	
	coverageFormat(02), cov_Range_Count(03),  
	_glyph_(29), _glyph_(29), 0x00, 0x00, 
	_glyph_(41), _glyph_(5a), 0x00, 0x00, 
	_glyph_(61), _glyph_(7a), 0x00, 0x00, 

	
	coverageFormat(02), cov_Range_Count(01),  
	_glyph_(30), _glyph_(39), 0x00, 0x00
};
#endif 


#ifdef ENABLE_SMARTSCALE

static InputStream gposLookupIn = {
	gposBuff,
#ifdef ENABLE_NON_RAM_STREAM
	0,
	NULL,
	0,
#ifdef USE_PRE_CACHING
	NULL,
	0,
#endif
	0,
	0,
#endif

#ifdef COMPRESSED_INPUT_STREAM
	NULL,
	NULL,
#endif

#ifdef ENABLE_WOFF
	NULL,
#endif 
	0,
	sizeof(gposBuff),
	0,
	0,
	NULL,
	0,
	0,
	0
};
#endif 


#ifdef ENABLE_SMARTSCALE

static uint16 allCapsSubTableOffset[] =    {absOffset_alcp_l1_subtab1_1};

static uint16 petiteCapsSubTableOffset[] = {absOffset_pcap_l1_subtab3_1};

static uint16 smallCapsSubTableOffset[] =  {absOffset_smcp_l1_subtab3_1};
#endif 

static uint16 abvtSubTableOffset1[] =      {absOffset_abvt_l4_subtab1_1};
static uint16 abvtSubTableOffset2[] =      {absOffset_abvt_l6_subtab1_1};

static uint16 frmlSubTableOffset1[] =      {absOffset_frml_l1_subtab1_1};
static uint16 frmlSubTableOffset2[] =      {absOffset_frml_l2_subtab1_1};
static uint16 frmlSubTableOffset3[] =      {absOffset_frml_l6_subtab4_1};


static LookupTable gsubLookupTable[] = {
	
#ifdef ENABLE_SMARTSCALE
	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        allCapsSubTableOffset},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        petiteCapsSubTableOffset},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        smallCapsSubTableOffset},
#endif 

	
	{0x00000000, 0x0004,     0x0000,     0x00,      0x0001,        abvtSubTableOffset1},
	{0x00000000, 0x0006,     0x0000,     0x00,      0x0001,        abvtSubTableOffset2},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        frmlSubTableOffset1},
	{0x00000000, 0x0002,     0x0000,     0x00,      0x0001,        frmlSubTableOffset2},
	{0x00000000, 0x0006,     0x0000,     0x00,      0x0001,        frmlSubTableOffset3},
};


static LookupList gsubLookupList = {
								(sizeof(gsubLookupTable)/sizeof(gsubLookupTable[0])),
								gsubLookupTable
};



#ifdef ENABLE_SMARTSCALE
static uint16 supsSubTableOffset1[] = {absOffset_sups_l1_subtab1_1};
static uint16 supsSubTableOffset2[] = {absOffset_sups_l7_subtab1_1};

static uint16 sinfSubTableOffset1[] = {absOffset_sinf_l1_subtab1_1};
static uint16 sinfSubTableOffset2[] = {absOffset_sinf_l7_subtab3_1};

static uint16 fracSubTableOffset1[] = {absOffset_frac_l1_subtab1_1};
static uint16 fracSubTableOffset2[] = {absOffset_frac_l1_subtab1_2};
static uint16 fracSubTableOffset3[] = {absOffset_frac_l1_subtab1_3};
static uint16 fracSubTableOffset4[] = {absOffset_frac_l7_subtab3_1};

static uint16 subsSubTableOffset1[] = {absOffset_subs_l1_subtab1_1};
#endif 

#ifdef ENABLE_SMARTSCALE

static LookupTable gposLookupTable[] = {
	
	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        supsSubTableOffset1},	
	{0x00000000, 0x0007,     0x0000,     0x00,      0x0001,        supsSubTableOffset2},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        sinfSubTableOffset1},	
	{0x00000000, 0x0007,     0x0000,     0x00,      0x0001,        sinfSubTableOffset2},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        fracSubTableOffset1},	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        fracSubTableOffset2},	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        fracSubTableOffset3},	
	{0x00000000, 0x0007,     0x0000,     0x00,      0x0001,        fracSubTableOffset4},

	
	{0x00000000, 0x0001,     0x0000,     0x00,      0x0001,        subsSubTableOffset1}
};
#endif 

#ifdef ENABLE_SMARTSCALE

static LookupList gposLookupList = {
								(sizeof(gposLookupTable)/sizeof(gposLookupTable[0])),
								gposLookupTable
};
#endif 


#ifdef ENABLE_SMARTSCALE
static uint16 allCapsLookupIndex[]    = {__alcp_l1_1_lookupIndex__};				
static uint16 petiteCapsLookupIndex[] = {__pcap_l1_1_lookupIndex__};				
static uint16 smallCapsLookupIndex[]  = {__smcp_l1_1_lookupIndex__};				
#endif 
static uint16 abvtLookupIndex[]       = {__abvt_l6_1_lookupIndex__};				
static uint16 frmlLookupIndex[]       = {__frml_l6_1_lookupIndex__};				


#ifdef ENABLE_SMARTSCALE
static FeatureRecord alcpFeature = alcpFeature_recData;																
static FeatureRecord pcapFeature = pcapFeature_recData;																
static FeatureRecord smcpFeature = smcpFeature_recData;																
#endif 

static FeatureRecord abvtFeature = abvtFeature_recData;																
static FeatureRecord frmlFeature = frmlFeature_recData;																



#ifdef ENABLE_SMARTSCALE
static uint16 supsLookupIndexArr[] = {__sups_l7_1_lookupIndex__};					
static uint16 sinfLookupIndexArr[] = {__sinf_l7_1_lookupIndex__};					
static uint16 fracLookupIndexArr[] = {__frac_l7_1_lookupIndex__};					
static uint16 subsLookupIndexArr[] = {__subs_l1_1_lookupIndex__};					
#endif 


#ifdef ENABLE_SMARTSCALE
static FeatureRecord supsFeature = supsFeature_recData;																
static FeatureRecord sinfFeature = sinfFeature_recData;																
static FeatureRecord fracFeature = fracFeature_recData;																
static FeatureRecord subsFeature = subsFeature_recData;																
#endif 




static FeatureRecord * gsubDefaultLangFeatures[] = {
													&abvtFeature,
#ifdef ENABLE_SMARTSCALE
													&alcpFeature,
#endif 
													&frmlFeature,
#ifdef ENABLE_SMARTSCALE
													&pcapFeature,
													&smcpFeature
#endif 
};



#ifdef ENABLE_SMARTSCALE


static FeatureRecord * gposDefaultLangFeatures[] = {
													 &fracFeature,
													 &sinfFeature,
													 &subsFeature,
													 &supsFeature
};
#endif 






static ScriptTable gsubScriptTableArr[] = {
	{&ScriptTagArray[0], gsubDefaultLangSys, 0, NULL, 0} 
};
#ifdef ENABLE_SMARTSCALE

static ScriptTable gposScriptTableArr[] = {
	{&ScriptTagArray[0], gposDefaultLangSys, 0, NULL, 0} 
};
#endif 




static ScriptList gsubScriptList = {
								(sizeof(gsubScriptTableArr)/sizeof(gsubScriptTableArr[0])), gsubScriptTableArr
};
#ifdef ENABLE_SMARTSCALE

static ScriptList gposScriptList = {
								(sizeof(gposScriptTableArr)/sizeof(gposScriptTableArr[0])), gposScriptTableArr
};
#endif 



static FeatureRecord gsubFeatureRecord[] = {
										abvtFeature_recData,
#ifdef ENABLE_SMARTSCALE
										alcpFeature_recData,
#endif 
										frmlFeature_recData,
#ifdef ENABLE_SMARTSCALE
										pcapFeature_recData,
										smcpFeature_recData
#endif 
};
#ifdef ENABLE_SMARTSCALE

static FeatureRecord gposFeatureRecord[] = {
										fracFeature_recData,
										sinfFeature_recData,
										subsFeature_recData,
										supsFeature_recData
};
#endif 



static FeatureList gsubFeatureList = {
								(sizeof(gsubFeatureRecord)/sizeof(gsubFeatureRecord[0])), gsubFeatureRecord
};
#ifdef ENABLE_SMARTSCALE

static FeatureList gposFeatureList = {

								(sizeof(gposFeatureRecord)/sizeof(gposFeatureRecord[0])), gposFeatureRecord
};
#endif 





static gsubposClass panoGsubClass = {
								0x00000000,
								0x0000,
								0x0000,
								0x0000,
								0x0000,
								&gsubLookupIn,
#ifdef ENABLE_NON_RAM_STREAM
								NULL,
#endif 
								&gsubScriptList,
								&gsubFeatureList,
								&gsubLookupList,
								NULL,
								NULL
};

#ifdef ENABLE_SMARTSCALE

static gsubposClass panoGposClass = {
								0x00000000,
								0x0000,
								0x0000,
								0x0000,
								0x0000,
								&gposLookupIn,
#ifdef ENABLE_NON_RAM_STREAM
								NULL,
#endif 
								&gposScriptList,
								&gposFeatureList,
								&gposLookupList,
								NULL,
								NULL
};
#endif 



static otfClass panoOTFClass = 
{
	{
#ifdef ENABLE_SMARTSCALE
	 &panoGposClass,
#else
	NULL,
#endif 
	 &panoGsubClass},

#ifdef ENABLE_OTF_GDEF
	NULL,
#endif 

#ifdef ENABLE_OTF_JSTF
	NULL,
#endif 

#ifdef ENABLE_OTF_BASE
	NULL,
#endif 
	NULL,
	NULL,
#ifdef ENABLE_ALTGLYPH_CALLBACK
	NULL
#endif 

};


void
LLManager::applyPanoOTF(RunListNode * runNode)
{
	register LLMRun * run = &runNode->data;
	register UniListNode * uNode = run->uStart;
	register UniListNode * tillNode = run->uEnd->next;

	
	while((uNode->data.unicode != 0x00) && (uNode != tillNode))
	{
		uNode->data.gLink->data.gid = uNode->data.unicode;
		uNode = uNode->next;
	}

	run->gStart = run->uStart->data.gLink;
	run->gEnd = run->uEnd->data.gLink;

#ifdef ENABLE_BIDIR
	run->dgStart = run->gStart;
	run->dgEnd   = run->gEnd;
#endif 

	
	createPlaceHolder(&this->placeHolder, run->uStart, run->uEnd, &run->gStart, &run->gEnd);
	this->placeHolder.numGlyphCountAdjust = this->numGlyphCount;

	
	this->placeHolder.isNativeOTFCall = 0x01;

	
	applyGSUBLookup(&panoOTFClass, &this->placeHolder);

#ifdef ENABLE_SMARTSCALE
	
	
	applyGPOSLookup(&panoOTFClass, &this->placeHolder);
#endif 

	
	this->placeHolder.isNativeOTFCall = 0x00;

	
	convertCharArrToGlyphIDArr(runNode INCLUDE_ARG_GRACEFULLY(&this->llmEnv), 0x01);

}


otfClass *
LLManager::getNativeOTFClass() const
{
	return &panoOTFClass;
}


#endif 






