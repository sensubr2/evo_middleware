/*****************************************************************************
 *
 *  otfeatur.h - OpenType features.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTFEATUR_H
#define OTFEATUR_H

#include "otutil.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Constant TsOtTag declarations and initializations of known OT feature
 *  designations.
 *
 *  <GROUP opentype>
 */
#define TsTag_aalt TsMakeTag('a','a','l','t') /* Access All Alternates */
#define TsTag_abvf TsMakeTag('a','b','v','f') /* Above-base Forms */
#define TsTag_abvm TsMakeTag('a','b','v','m') /* Above-base Mark Positioning */
#define TsTag_abvs TsMakeTag('a','b','v','s') /* Above-base Substitutions */
#define TsTag_afrc TsMakeTag('a','f','r','c') /* Alternative Fractions */
#define TsTag_akhn TsMakeTag('a','k','h','n') /* Akhands */
#define TsTag_blwf TsMakeTag('b','l','w','f') /* Below-base Forms */
#define TsTag_blwm TsMakeTag('b','l','w','m') /* Below-base Mark Positioning */
#define TsTag_blws TsMakeTag('b','l','w','s') /* Below-base Substitutions */
#define TsTag_calt TsMakeTag('c','a','l','t') /* Contextual Alternates */
#define TsTag_case TsMakeTag('c','a','s','e') /* Case-Sensitive Forms */
#define TsTag_ccmp TsMakeTag('c','c','m','p') /* Glyph Composition / Decomposition */
#define TsTag_cfar TsMakeTag('c','f','a','r') /* Conjunct Form After Ro (for Khmer) */
#define TsTag_clig TsMakeTag('c','l','i','g') /* Contextual Ligatures */
#define TsTag_cpct TsMakeTag('c','p','c','t') /* Centered CJK Punctuation */
#define TsTag_cpsp TsMakeTag('c','p','s','p') /* Capital Spacing */
#define TsTag_cswh TsMakeTag('c','s','w','h') /* Contextual Swash */
#define TsTag_curs TsMakeTag('c','u','r','s') /* Cursive Positioning */
#define TsTag_cv01 TsMakeTag('c','v','0','1') /* Character Variants 01 */
#define TsTag_cv02 TsMakeTag('c','v','0','2') /* Character Variants 02 */
#define TsTag_cv03 TsMakeTag('c','v','0','3') /* Character Variants 03 */
#define TsTag_cv04 TsMakeTag('c','v','0','4') /* Character Variants 04 */
#define TsTag_cv05 TsMakeTag('c','v','0','5') /* Character Variants 05 */
#define TsTag_cv06 TsMakeTag('c','v','0','6') /* Character Variants 06 */
#define TsTag_cv07 TsMakeTag('c','v','0','7') /* Character Variants 07 */
#define TsTag_cv08 TsMakeTag('c','v','0','8') /* Character Variants 08 */
#define TsTag_cv09 TsMakeTag('c','v','0','9') /* Character Variants 09 */
#define TsTag_cv10 TsMakeTag('c','v','1','0') /* Character Variants 10 */
#define TsTag_cv11 TsMakeTag('c','v','1','1') /* Character Variants 11 */
#define TsTag_cv12 TsMakeTag('c','v','1','2') /* Character Variants 12 */
#define TsTag_cv13 TsMakeTag('c','v','1','3') /* Character Variants 13 */
#define TsTag_cv14 TsMakeTag('c','v','1','4') /* Character Variants 14 */
#define TsTag_cv15 TsMakeTag('c','v','1','5') /* Character Variants 15 */
#define TsTag_cv16 TsMakeTag('c','v','1','6') /* Character Variants 16 */
#define TsTag_cv17 TsMakeTag('c','v','1','7') /* Character Variants 17 */
#define TsTag_cv18 TsMakeTag('c','v','1','8') /* Character Variants 18 */
#define TsTag_cv19 TsMakeTag('c','v','1','9') /* Character Variants 19 */
#define TsTag_cv20 TsMakeTag('c','v','2','0') /* Character Variants 20 */
#define TsTag_cv21 TsMakeTag('c','v','2','1') /* Character Variants 21 */
#define TsTag_cv22 TsMakeTag('c','v','2','2') /* Character Variants 22 */
#define TsTag_cv23 TsMakeTag('c','v','2','3') /* Character Variants 23 */
#define TsTag_cv24 TsMakeTag('c','v','2','4') /* Character Variants 24 */
#define TsTag_cv25 TsMakeTag('c','v','2','5') /* Character Variants 25 */
#define TsTag_cv26 TsMakeTag('c','v','2','6') /* Character Variants 26 */
#define TsTag_cv27 TsMakeTag('c','v','2','7') /* Character Variants 27 */
#define TsTag_cv28 TsMakeTag('c','v','2','8') /* Character Variants 28 */
#define TsTag_cv29 TsMakeTag('c','v','2','9') /* Character Variants 29 */
#define TsTag_cv30 TsMakeTag('c','v','3','0') /* Character Variants 30 */
#define TsTag_cv31 TsMakeTag('c','v','3','1') /* Character Variants 31 */
#define TsTag_cv32 TsMakeTag('c','v','3','2') /* Character Variants 32 */
#define TsTag_cv33 TsMakeTag('c','v','3','3') /* Character Variants 33 */
#define TsTag_cv34 TsMakeTag('c','v','3','4') /* Character Variants 34 */
#define TsTag_cv35 TsMakeTag('c','v','3','5') /* Character Variants 35 */
#define TsTag_cv36 TsMakeTag('c','v','3','6') /* Character Variants 36 */
#define TsTag_cv37 TsMakeTag('c','v','3','7') /* Character Variants 37 */
#define TsTag_cv38 TsMakeTag('c','v','3','8') /* Character Variants 38 */
#define TsTag_cv39 TsMakeTag('c','v','3','9') /* Character Variants 39 */
#define TsTag_cv40 TsMakeTag('c','v','4','0') /* Character Variants 40 */
#define TsTag_cv41 TsMakeTag('c','v','4','1') /* Character Variants 41 */
#define TsTag_cv42 TsMakeTag('c','v','4','2') /* Character Variants 42 */
#define TsTag_cv43 TsMakeTag('c','v','4','3') /* Character Variants 43 */
#define TsTag_cv44 TsMakeTag('c','v','4','4') /* Character Variants 44 */
#define TsTag_cv45 TsMakeTag('c','v','4','5') /* Character Variants 45 */
#define TsTag_cv46 TsMakeTag('c','v','4','6') /* Character Variants 46 */
#define TsTag_cv47 TsMakeTag('c','v','4','7') /* Character Variants 47 */
#define TsTag_cv48 TsMakeTag('c','v','4','8') /* Character Variants 48 */
#define TsTag_cv49 TsMakeTag('c','v','4','9') /* Character Variants 49 */
#define TsTag_cv50 TsMakeTag('c','v','5','0') /* Character Variants 50 */
#define TsTag_cv51 TsMakeTag('c','v','5','1') /* Character Variants 51 */
#define TsTag_cv52 TsMakeTag('c','v','5','2') /* Character Variants 52 */
#define TsTag_cv53 TsMakeTag('c','v','5','3') /* Character Variants 53 */
#define TsTag_cv54 TsMakeTag('c','v','5','4') /* Character Variants 54 */
#define TsTag_cv55 TsMakeTag('c','v','5','5') /* Character Variants 55 */
#define TsTag_cv56 TsMakeTag('c','v','5','6') /* Character Variants 56 */
#define TsTag_cv57 TsMakeTag('c','v','5','7') /* Character Variants 57 */
#define TsTag_cv58 TsMakeTag('c','v','5','8') /* Character Variants 58 */
#define TsTag_cv59 TsMakeTag('c','v','5','9') /* Character Variants 59 */
#define TsTag_cv60 TsMakeTag('c','v','6','0') /* Character Variants 60 */
#define TsTag_cv61 TsMakeTag('c','v','6','1') /* Character Variants 61 */
#define TsTag_cv62 TsMakeTag('c','v','6','2') /* Character Variants 62 */
#define TsTag_cv63 TsMakeTag('c','v','6','3') /* Character Variants 63 */
#define TsTag_cv64 TsMakeTag('c','v','6','4') /* Character Variants 64 */
#define TsTag_cv65 TsMakeTag('c','v','6','5') /* Character Variants 65 */
#define TsTag_cv66 TsMakeTag('c','v','6','6') /* Character Variants 66 */
#define TsTag_cv67 TsMakeTag('c','v','6','7') /* Character Variants 67 */
#define TsTag_cv68 TsMakeTag('c','v','6','8') /* Character Variants 68 */
#define TsTag_cv69 TsMakeTag('c','v','6','9') /* Character Variants 69 */
#define TsTag_cv70 TsMakeTag('c','v','7','0') /* Character Variants 70 */
#define TsTag_cv71 TsMakeTag('c','v','7','1') /* Character Variants 71 */
#define TsTag_cv72 TsMakeTag('c','v','7','2') /* Character Variants 72 */
#define TsTag_cv73 TsMakeTag('c','v','7','3') /* Character Variants 73 */
#define TsTag_cv74 TsMakeTag('c','v','7','4') /* Character Variants 74 */
#define TsTag_cv75 TsMakeTag('c','v','7','5') /* Character Variants 75 */
#define TsTag_cv76 TsMakeTag('c','v','7','6') /* Character Variants 76 */
#define TsTag_cv77 TsMakeTag('c','v','7','7') /* Character Variants 77 */
#define TsTag_cv78 TsMakeTag('c','v','7','8') /* Character Variants 78 */
#define TsTag_cv79 TsMakeTag('c','v','7','9') /* Character Variants 79 */
#define TsTag_cv80 TsMakeTag('c','v','8','0') /* Character Variants 80 */
#define TsTag_cv81 TsMakeTag('c','v','8','1') /* Character Variants 81 */
#define TsTag_cv82 TsMakeTag('c','v','8','2') /* Character Variants 82 */
#define TsTag_cv83 TsMakeTag('c','v','8','3') /* Character Variants 83 */
#define TsTag_cv84 TsMakeTag('c','v','8','4') /* Character Variants 84 */
#define TsTag_cv85 TsMakeTag('c','v','8','5') /* Character Variants 85 */
#define TsTag_cv86 TsMakeTag('c','v','8','6') /* Character Variants 86 */
#define TsTag_cv87 TsMakeTag('c','v','8','7') /* Character Variants 87 */
#define TsTag_cv88 TsMakeTag('c','v','8','8') /* Character Variants 88 */
#define TsTag_cv89 TsMakeTag('c','v','8','9') /* Character Variants 89 */
#define TsTag_cv90 TsMakeTag('c','v','9','0') /* Character Variants 90 */
#define TsTag_cv91 TsMakeTag('c','v','9','1') /* Character Variants 91 */
#define TsTag_cv92 TsMakeTag('c','v','9','2') /* Character Variants 92 */
#define TsTag_cv93 TsMakeTag('c','v','9','3') /* Character Variants 93 */
#define TsTag_cv94 TsMakeTag('c','v','9','4') /* Character Variants 94 */
#define TsTag_cv95 TsMakeTag('c','v','9','5') /* Character Variants 95 */
#define TsTag_cv96 TsMakeTag('c','v','9','6') /* Character Variants 96 */
#define TsTag_cv97 TsMakeTag('c','v','9','7') /* Character Variants 97 */
#define TsTag_cv98 TsMakeTag('c','v','9','8') /* Character Variants 98 */
#define TsTag_cv99 TsMakeTag('c','v','9','9') /* Character Variants 99 */
#define TsTag_c2pc TsMakeTag('c','2','p','c') /* Petite Capitals From Capitals */
#define TsTag_c2sc TsMakeTag('c','2','s','c') /* Small Capitals From Capitals */
#define TsTag_dist TsMakeTag('d','i','s','t') /* Distances */
#define TsTag_dlig TsMakeTag('d','l','i','g') /* Discretionary Ligatures */
#define TsTag_dnom TsMakeTag('d','n','o','m') /* Denominators */
#define TsTag_expt TsMakeTag('e','x','p','t') /* Expert Forms */
#define TsTag_falt TsMakeTag('f','a','l','t') /* Final Glyph on Line Alternates */
#define TsTag_fin2 TsMakeTag('f','i','n','2') /* Terminal Forms #2 */
#define TsTag_fin3 TsMakeTag('f','i','n','3') /* Terminal Forms #3 */
#define TsTag_fina TsMakeTag('f','i','n','a') /* Terminal Forms */
#define TsTag_frac TsMakeTag('f','r','a','c') /* Fractions */
#define TsTag_fwid TsMakeTag('f','w','i','d') /* Full Widths */
#define TsTag_half TsMakeTag('h','a','l','f') /* Half Forms */
#define TsTag_haln TsMakeTag('h','a','l','n') /* Halant Forms */
#define TsTag_halt TsMakeTag('h','a','l','t') /* Alternate Half Widths */
#define TsTag_hist TsMakeTag('h','i','s','t') /* Historical Forms */
#define TsTag_hkna TsMakeTag('h','k','n','a') /* Horizontal Kana Alternates */
#define TsTag_hlig TsMakeTag('h','l','i','g') /* Historical Ligatures */
#define TsTag_hngl TsMakeTag('h','n','g','l') /* Hangul */
#define TsTag_hojo TsMakeTag('h','o','j','o') /* Hojo Kanji Forms (JIS X 0212-1990 Kanji Forms) */
#define TsTag_hwid TsMakeTag('h','w','i','d') /* Half Widths */
#define TsTag_init TsMakeTag('i','n','i','t') /* Initial Forms */
#define TsTag_isol TsMakeTag('i','s','o','l') /* Isolated Forms */
#define TsTag_jalt TsMakeTag('j','a','l','t') /* Justification Alternates */
#define TsTag_jp78 TsMakeTag('j','p','7','8') /* JIS78 Forms */
#define TsTag_jp83 TsMakeTag('j','p','8','3') /* JIS83 Forms */
#define TsTag_jp90 TsMakeTag('j','p','9','0') /* JIS90 Forms */
#define TsTag_jp04 TsMakeTag('j','p','0','4') /* JIS2004 Forms.*/
#define TsTag_kern TsMakeTag('k','e','r','n') /* Kerning */
#define TsTag_lfbd TsMakeTag('l','f','b','d') /* Left Bounds */
#define TsTag_liga TsMakeTag('l','i','g','a') /* Standard Ligatures */
#define TsTag_ljmo TsMakeTag('l','j','m','o') /* Leading Jamo Forms */
#define TsTag_lnum TsMakeTag('l','n','u','m') /* Lining Figures */
#define TsTag_locl TsMakeTag('l','o','c','l') /* Localized Forms */
#define TsTag_ltra TsMakeTag('l','t','r','a') /* Left-to-right alternates */
#define TsTag_ltrm TsMakeTag('l','t','r','m') /* Left-to-right mirrored forms */
#define TsTag_mark TsMakeTag('m','a','r','k') /* Mark Positioning */
#define TsTag_med2 TsMakeTag('m','e','d','2') /* Medial Forms #2 */
#define TsTag_medi TsMakeTag('m','e','d','i') /* Medial Forms */
#define TsTag_mgrk TsMakeTag('m','g','r','k') /* Mathematical Greek */
#define TsTag_mkmk TsMakeTag('m','k','m','k') /* Mark to Mark Positioning */
#define TsTag_mset TsMakeTag('m','s','e','t') /* Mark Positioning via Substitution */
#define TsTag_nalt TsMakeTag('n','a','l','t') /* Alternate Annotation Forms */
#define TsTag_nlck TsMakeTag('n','l','c','k') /* NLC Kanji Forms */
#define TsTag_nukt TsMakeTag('n','u','k','t') /* Nukta Forms */
#define TsTag_numr TsMakeTag('n','u','m','r') /* Numerators */
#define TsTag_onum TsMakeTag('o','n','u','m') /* Oldstyle Figures */
#define TsTag_opbd TsMakeTag('o','p','b','d') /* Optical Bounds */
#define TsTag_ordn TsMakeTag('o','r','d','n') /* Ordinals */
#define TsTag_ornm TsMakeTag('o','r','n','m') /* Ornaments */
#define TsTag_palt TsMakeTag('p','a','l','t') /* Proportional Alternate Widths */
#define TsTag_pcap TsMakeTag('p','c','a','p') /* Petite Capitals */
#define TsTag_pkna TsMakeTag('p','k','n','a') /* Proportional Kana */
#define TsTag_pnum TsMakeTag('p','n','u','m') /* Proportional Figures */
#define TsTag_pres TsMakeTag('p','r','e','s') /* Pre-Base Substitutions */
#define TsTag_pstf TsMakeTag('p','s','t','f') /* Post-base Forms */
#define TsTag_psts TsMakeTag('p','s','t','s') /* Post-base Substitutions */
#define TsTag_pwid TsMakeTag('p','w','i','d') /* Proportional Widths */
#define TsTag_qwid TsMakeTag('q','w','i','d') /* Quarter Widths */
#define TsTag_rand TsMakeTag('r','a','n','d') /* Randomize */
#define TsTag_rlig TsMakeTag('r','l','i','g') /* Required Ligatures */
#define TsTag_rphf TsMakeTag('r','p','h','f') /* Reph Forms */
#define TsTag_rtbd TsMakeTag('r','t','b','d') /* Right Bounds */
#define TsTag_rtla TsMakeTag('r','t','l','a') /* Right-to-left Alternates */
#define TsTag_rtlm TsMakeTag('r','t','l','m') /* Right-to-left mirrored forms */
#define TsTag_ruby TsMakeTag('r','u','b','y') /* Ruby Notation Forms */
#define TsTag_salt TsMakeTag('s','a','l','t') /* Stylistic Alternates */
#define TsTag_sinf TsMakeTag('s','i','n','f') /* Scientific Inferiors */
#define TsTag_size TsMakeTag('s','i','z','e') /* Optical size */
#define TsTag_smcp TsMakeTag('s','m','c','p') /* Small Capitals */
#define TsTag_smpl TsMakeTag('s','m','p','l') /* Simplified Forms */
#define TsTag_ss01 TsMakeTag('s','s','0','1') /* Stylistic Set 1 */
#define TsTag_ss02 TsMakeTag('s','s','0','2') /* Stylistic Set 2 */
#define TsTag_ss03 TsMakeTag('s','s','0','3') /* Stylistic Set 3 */
#define TsTag_ss04 TsMakeTag('s','s','0','4') /* Stylistic Set 4 */
#define TsTag_ss05 TsMakeTag('s','s','0','5') /* Stylistic Set 5 */
#define TsTag_ss06 TsMakeTag('s','s','0','6') /* Stylistic Set 6 */
#define TsTag_ss07 TsMakeTag('s','s','0','7') /* Stylistic Set 7 */
#define TsTag_ss08 TsMakeTag('s','s','0','8') /* Stylistic Set 8 */
#define TsTag_ss09 TsMakeTag('s','s','0','9') /* Stylistic Set 9 */
#define TsTag_ss10 TsMakeTag('s','s','1','0') /* Stylistic Set 10 */
#define TsTag_ss11 TsMakeTag('s','s','1','1') /* Stylistic Set 11 */
#define TsTag_ss12 TsMakeTag('s','s','1','2') /* Stylistic Set 12 */
#define TsTag_ss13 TsMakeTag('s','s','1','3') /* Stylistic Set 13 */
#define TsTag_ss14 TsMakeTag('s','s','1','4') /* Stylistic Set 14 */
#define TsTag_ss15 TsMakeTag('s','s','1','5') /* Stylistic Set 15 */
#define TsTag_ss16 TsMakeTag('s','s','1','6') /* Stylistic Set 16 */
#define TsTag_ss17 TsMakeTag('s','s','1','7') /* Stylistic Set 17 */
#define TsTag_ss18 TsMakeTag('s','s','1','8') /* Stylistic Set 18 */
#define TsTag_ss19 TsMakeTag('s','s','1','9') /* Stylistic Set 19 */
#define TsTag_ss20 TsMakeTag('s','s','2','0') /* Stylistic Set 20 */
#define TsTag_subs TsMakeTag('s','u','b','s') /* Subscript */
#define TsTag_sups TsMakeTag('s','u','p','s') /* Superscript */
#define TsTag_swsh TsMakeTag('s','w','s','h') /* Swash */
#define TsTag_titl TsMakeTag('t','i','t','l') /* Titling */
#define TsTag_tjmo TsMakeTag('t','j','m','o') /* Trailing Jamo Forms */
#define TsTag_tnam TsMakeTag('t','n','a','m') /* Traditional Name Forms */
#define TsTag_tnum TsMakeTag('t','n','u','m') /* Tabular Figures */
#define TsTag_trad TsMakeTag('t','r','a','d') /* Traditional Forms */
#define TsTag_twid TsMakeTag('t','w','i','d') /* Third Widths */
#define TsTag_unic TsMakeTag('u','n','i','c') /* Unicase */
#define TsTag_valt TsMakeTag('v','a','l','t') /* Alternate Vertical Metrics */
#define TsTag_vatu TsMakeTag('v','a','t','u') /* Vattu Variants */
#define TsTag_vert TsMakeTag('v','e','r','t') /* Vertical Writing */
#define TsTag_vhal TsMakeTag('v','h','a','l') /* Alternate Vertical Half Metrics */
#define TsTag_vjmo TsMakeTag('v','j','m','o') /* Vowel Jamo Forms */
#define TsTag_vkna TsMakeTag('v','k','n','a') /* Vertical Kana Alternates */
#define TsTag_vkrn TsMakeTag('v','k','r','n') /* Vertical Kerning */
#define TsTag_vpal TsMakeTag('v','p','a','l') /* Proportional Alternate Vertical Metrics */
#define TsTag_vrt2 TsMakeTag('v','r','t','2') /* Vertical Alternates and Rotation */
#define TsTag_zero TsMakeTag('z','e','r','o') /* Slashed Zero */

/* This feature tag is also a script (see otscript.h). Commented out here to avoid a double define */
/* #define TsTag_ital TsMakeTag('i','t','a','l') */ /* Italics */


TS_END_HEADER

#endif /* OTFEATUR_H */
