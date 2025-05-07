/*
 * LLMNativeOTF.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMNativeOTF.h,v 1.2 2012/02/29 08:34:01 manish Exp $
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


#ifndef __LLM_NATIVE_OTF_HEADER__
#define __LLM_NATIVE_OTF_HEADER__

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_LLMANAGER_HEADER


#ifdef ENABLE_NATIVE_OTF



typedef enum
{
#ifdef ENABLE_SMARTSCALE
	__alcp_l1_1_lookupIndex__ ,	
	__pcap_l1_1_lookupIndex__ ,	
	__smcp_l1_1_lookupIndex__ ,	
#endif 
	__abvt_l4_1_lookupIndex__ ,	
	__abvt_l6_1_lookupIndex__ ,	
	__frml_l1_1_lookupIndex__ ,	
	__frml_l2_1_lookupIndex__ ,	
	__frml_l6_1_lookupIndex__  	
}GsubLookupIndex;


#ifdef ENABLE_SMARTSCALE
typedef enum
{
	__sups_l1_1_lookupIndex__ ,	
	__sups_l7_1_lookupIndex__ ,	
	__sinf_l1_1_lookupIndex__ ,	
	__sinf_l7_1_lookupIndex__ ,	
	__frac_l1_1_lookupIndex__ ,	
	__frac_l1_2_lookupIndex__ ,	
	__frac_l1_3_lookupIndex__ ,	
	__frac_l7_1_lookupIndex__ ,	
	__subs_l1_1_lookupIndex__  	
}GposLookupIndex;
#endif 


#ifdef ENABLE_OTFTAGS_STRINGS
#define LLM_OTF_FEATURE_TAG_STRING(__string__)	, (char*)(__string__)
#else
#define LLM_OTF_FEATURE_TAG_STRING(__string__)
#endif 

#define LlmMakeTag(t1, t2, t3, t4) ( (((uint32)t1 & 0xff) << 24) | \
	                              (((uint32)t2 & 0xff) << 16) | \
								  (((uint32)t3 & 0xff) << 8) | \
								  (((uint32)t4 & 0xff) ))

#ifdef ENABLE_OTFTAGS_STRINGS
#define LLM_OTF_LANSYS_TAG_STRING(__string__)	(char*)(__string__) ,
#else
#define LLM_OTF_LANSYS_TAG_STRING(__string__)
#endif 

#define LLM_OTF_SCRIPT_TAG_STRING(__string__)	LLM_OTF_LANSYS_TAG_STRING(__string__)

#define SIZE(tab)    size##tab



#ifdef ENABLE_SMARTSCALE
#define size_alcp_l1_subtab1_1      0x0006
#define size_pcap_l1_subtab3_1      0x000a
#define size_smcp_l1_subtab3_1      0x000a
#else
#define size_alcp_l1_subtab1_1      0x0000
#define size_pcap_l1_subtab3_1      0x0000
#define size_smcp_l1_subtab3_1      0x0000
#endif 
#define size_abvt_l4_subtab1_1      0x000e
#define size_abvt_l6_subtab1_1      0x000e
#define size_frml_l1_subtab1_1      0x0008
#define size_frml_l2_subtab1_1      0x000e
#define size_frml_l6_subtab4_1      0x000c

#define size_abvt_l4_ligsettab_a    0x0004
#define size_abvt_l4_ligsettab_e    0x0004
#define size_abvt_l4_ligsettab_f    0x0004
#define size_abvt_l4_ligsettab_t    0x0004
#define size_abvt_l4_ligtab_a_1     0x0008
#define size_abvt_l4_ligtab_e_1     0x0008
#define size_abvt_l4_ligtab_f_1     0x0008
#define size_abvt_l4_ligtab_t_1     0x0006

#define size_abvt_l6_CSRStab_a      0x0004
#define size_abvt_l6_CSRStab_e      0x0004
#define size_abvt_l6_CSRStab_f      0x0004
#define size_abvt_l6_CSRStab_t      0x0008
#define size_frml_l6_CSRStab_2      0x0008
#define size_frml_l6_CSRStab_4      0x0004
#define size_frml_l6_CSRStab_8      0x0006
#define size_abvt_l6_CSRtab_a_1     0x0012
#define size_abvt_l6_CSRtab_e_1     0x0014
#define size_abvt_l6_CSRtab_f_1     0x0016
#define size_abvt_l6_CSRtab_t_1     0x0014
#define size_abvt_l6_CSRtab_t_2     0x0018
#define size_abvt_l6_CSRtab_t_3     0x001a
#define size_frml_l6_CSRtab_2_1     0x0012
#define size_frml_l6_CSRtab_2_2     0x0016
#define size_frml_l6_CSRtab_2_3     0x0018
#define size_frml_l6_CSRtab_4_1     0x0012
#define size_frml_l6_CSRtab_8_1     0x0010
#define size_frml_l6_CSRtab_8_2     0x0012

#define size_frml_l2_SEQtab_2       0x0006
#define size_frml_l2_SEQtab_4       0x0008
#define size_frml_l2_SEQtab_8       0x0008
#define size_frml_l2_SEQtab_SOH     0x0008

#ifdef ENABLE_SMARTSCALE
#define size_covtab2_a2z            0x000a
#else
#define size_covtab2_a2z            0x0000
#endif 
#define size_covtab1_abvt_1         0x000c
#define size_covtab1_frml_1         0x000a
#define size_covtab1_frml_2         0x000c
#define size_covtab1_frml_3         0x0006


#ifdef ENABLE_SMARTSCALE
#define size_sups_l1_subtab1_1      0x000a
#define size_sups_l7_subtab1_1      (0x0006 + 0x0a * 0x02)
#define size_sinf_l1_subtab1_1      0x000a
#define size_sinf_l7_subtab3_1      0x000e
#define size_frac_l1_subtab1_1      0x000c
#define size_frac_l1_subtab1_2      0x0008
#define size_frac_l1_subtab1_3      0x000c
#define size_frac_l7_subtab3_1      0x0018
#define size_subs_l1_subtab1_1      0x000a
#define size_sups_l7_posrulset_1    ((0x06 * 0x0a) + 0x0c)
#define size_sups_l7_posrulsub_1    (0x10 * 0x08)
#define size_covtab1_slash          0x0006
#define size_covtab1_ndhrst         0x001c
#define size_covtab2_A2z_crb        0x0016
#define size_covtab2_0to9           0x000a
#endif 




#define absOffset_alcp_l1_subtab1_1    0x0000
#define absOffset_pcap_l1_subtab3_1    (absOffset_alcp_l1_subtab1_1   +  SIZE(_alcp_l1_subtab1_1))
#define absOffset_smcp_l1_subtab3_1    (absOffset_pcap_l1_subtab3_1   +  SIZE(_pcap_l1_subtab3_1))
#define absOffset_abvt_l4_subtab1_1    (absOffset_smcp_l1_subtab3_1   +  SIZE(_smcp_l1_subtab3_1))
#define absOffset_abvt_l6_subtab1_1    (absOffset_abvt_l4_subtab1_1   +  SIZE(_abvt_l4_subtab1_1))
#define absOffset_frml_l1_subtab1_1    (absOffset_abvt_l6_subtab1_1   +  SIZE(_abvt_l6_subtab1_1))
#define absOffset_frml_l2_subtab1_1    (absOffset_frml_l1_subtab1_1   +  SIZE(_frml_l1_subtab1_1))
#define absOffset_frml_l6_subtab4_1    (absOffset_frml_l2_subtab1_1   +  SIZE(_frml_l2_subtab1_1))

#define absOffset_abvt_l4_ligsettab_a  (absOffset_frml_l6_subtab4_1   +  SIZE(_frml_l6_subtab4_1))
#define absOffset_abvt_l4_ligsettab_e  (absOffset_abvt_l4_ligsettab_a +  SIZE(_abvt_l4_ligsettab_a))
#define absOffset_abvt_l4_ligsettab_f  (absOffset_abvt_l4_ligsettab_e +  SIZE(_abvt_l4_ligsettab_e))
#define absOffset_abvt_l4_ligsettab_t  (absOffset_abvt_l4_ligsettab_f +  SIZE(_abvt_l4_ligsettab_f))
#define absOffset_abvt_l4_ligtab_a_1   (absOffset_abvt_l4_ligsettab_t +  SIZE(_abvt_l4_ligsettab_t))
#define absOffset_abvt_l4_ligtab_e_1   (absOffset_abvt_l4_ligtab_a_1  +  SIZE(_abvt_l4_ligtab_a_1))
#define absOffset_abvt_l4_ligtab_f_1   (absOffset_abvt_l4_ligtab_e_1  +  SIZE(_abvt_l4_ligtab_e_1))
#define absOffset_abvt_l4_ligtab_t_1   (absOffset_abvt_l4_ligtab_f_1  +  SIZE(_abvt_l4_ligtab_f_1))

#define absOffset_abvt_l6_CSRStab_a    (absOffset_abvt_l4_ligtab_t_1  +  SIZE(_abvt_l4_ligtab_t_1))
#define absOffset_abvt_l6_CSRStab_e    (absOffset_abvt_l6_CSRStab_a   +  SIZE(_abvt_l6_CSRStab_a))
#define absOffset_abvt_l6_CSRStab_f    (absOffset_abvt_l6_CSRStab_e   +  SIZE(_abvt_l6_CSRStab_e))
#define absOffset_abvt_l6_CSRStab_t    (absOffset_abvt_l6_CSRStab_f   +  SIZE(_abvt_l6_CSRStab_f))
#define absOffset_frml_l6_CSRStab_2    (absOffset_abvt_l6_CSRStab_t   +  SIZE(_abvt_l6_CSRStab_t))
#define absOffset_frml_l6_CSRStab_4    (absOffset_frml_l6_CSRStab_2   +  SIZE(_frml_l6_CSRStab_2))
#define absOffset_frml_l6_CSRStab_8    (absOffset_frml_l6_CSRStab_4   +  SIZE(_frml_l6_CSRStab_4))
#define absOffset_abvt_l6_CSRtab_a_1   (absOffset_frml_l6_CSRStab_8   +  SIZE(_frml_l6_CSRStab_8))
#define absOffset_abvt_l6_CSRtab_e_1   (absOffset_abvt_l6_CSRtab_a_1  +  SIZE(_abvt_l6_CSRtab_a_1))
#define absOffset_abvt_l6_CSRtab_f_1   (absOffset_abvt_l6_CSRtab_e_1  +  SIZE(_abvt_l6_CSRtab_e_1))
#define absOffset_abvt_l6_CSRtab_t_1   (absOffset_abvt_l6_CSRtab_f_1  +  SIZE(_abvt_l6_CSRtab_f_1))
#define absOffset_abvt_l6_CSRtab_t_2   (absOffset_abvt_l6_CSRtab_t_1  +  SIZE(_abvt_l6_CSRtab_t_1))
#define absOffset_abvt_l6_CSRtab_t_3   (absOffset_abvt_l6_CSRtab_t_2  +  SIZE(_abvt_l6_CSRtab_t_2))
#define absOffset_frml_l6_CSRtab_2_1   (absOffset_abvt_l6_CSRtab_t_3  +  SIZE(_abvt_l6_CSRtab_t_3))
#define absOffset_frml_l6_CSRtab_2_2   (absOffset_frml_l6_CSRtab_2_1  +  SIZE(_frml_l6_CSRtab_2_1))
#define absOffset_frml_l6_CSRtab_2_3   (absOffset_frml_l6_CSRtab_2_2  +  SIZE(_frml_l6_CSRtab_2_2))
#define absOffset_frml_l6_CSRtab_4_1   (absOffset_frml_l6_CSRtab_2_3  +  SIZE(_frml_l6_CSRtab_2_3))
#define absOffset_frml_l6_CSRtab_8_1   (absOffset_frml_l6_CSRtab_4_1  +  SIZE(_frml_l6_CSRtab_4_1))
#define absOffset_frml_l6_CSRtab_8_2   (absOffset_frml_l6_CSRtab_8_1  +  SIZE(_frml_l6_CSRtab_8_1))

#define absOffset_frml_l2_SEQtab_2     (absOffset_frml_l6_CSRtab_8_2  +  SIZE(_frml_l6_CSRtab_8_2))
#define absOffset_frml_l2_SEQtab_4     (absOffset_frml_l2_SEQtab_2    +  SIZE(_frml_l2_SEQtab_2))
#define absOffset_frml_l2_SEQtab_8     (absOffset_frml_l2_SEQtab_4    +  SIZE(_frml_l2_SEQtab_4))
#define absOffset_frml_l2_SEQtab_SOH   (absOffset_frml_l2_SEQtab_8    +  SIZE(_frml_l2_SEQtab_8))

#define absOffset_covtab2_a2z          (absOffset_frml_l2_SEQtab_SOH  +  SIZE(_frml_l2_SEQtab_SOH))
#define absOffset_covtab1_abvt_1       (absOffset_covtab2_a2z         +  SIZE(_covtab2_a2z))
#define absOffset_covtab1_frml_1       (absOffset_covtab1_abvt_1      +  SIZE(_covtab1_abvt_1))
#define absOffset_covtab1_frml_2       (absOffset_covtab1_frml_1      +  SIZE(_covtab1_frml_1))
#define absOffset_covtab1_frml_3       (absOffset_covtab1_frml_2      +  SIZE(_covtab1_frml_2))




#ifdef ENABLE_SMARTSCALE
#define absOffset_sups_l1_subtab1_1    0x0000
#define absOffset_sups_l7_subtab1_1    (absOffset_sups_l1_subtab1_1   + SIZE(_sups_l1_subtab1_1))
#define absOffset_sinf_l1_subtab1_1    (absOffset_sups_l7_subtab1_1   + SIZE(_sups_l7_subtab1_1))
#define absOffset_sinf_l7_subtab3_1    (absOffset_sinf_l1_subtab1_1   + SIZE(_sinf_l1_subtab1_1))
#define absOffset_frac_l1_subtab1_1    (absOffset_sinf_l7_subtab3_1   + SIZE(_sinf_l7_subtab3_1))
#define absOffset_frac_l1_subtab1_2    (absOffset_frac_l1_subtab1_1   + SIZE(_frac_l1_subtab1_1))
#define absOffset_frac_l1_subtab1_3    (absOffset_frac_l1_subtab1_2   + SIZE(_frac_l1_subtab1_2))
#define absOffset_frac_l7_subtab3_1    (absOffset_frac_l1_subtab1_3   + SIZE(_frac_l1_subtab1_3))
#define absOffset_subs_l1_subtab1_1    (absOffset_frac_l7_subtab3_1   + SIZE(_frac_l7_subtab3_1))
#define absOffset_sups_l7_posrulset_1  (absOffset_subs_l1_subtab1_1   + SIZE(_subs_l1_subtab1_1))
#define absOffset_sups_l7_posrulsub_1  (absOffset_sups_l7_posrulset_1 + SIZE(_sups_l7_posrulset_1))
#define absOffset_covtab1_slash        (absOffset_sups_l7_posrulsub_1 + SIZE(_sups_l7_posrulsub_1))
#define absOffset_covtab1_ndhrst       (absOffset_covtab1_slash       + SIZE(_covtab1_slash)  )
#define absOffset_covtab2_A2z_crb      (absOffset_covtab1_ndhrst      + SIZE(_covtab1_ndhrst) )
#define absOffset_covtab2_0to9         (absOffset_covtab2_A2z_crb     + SIZE(_covtab2_A2z_crb))
#endif 



#define INSERT_8_IN_16(byte)		0x00, 0x##byte
#define substFormat(format)			INSERT_8_IN_16(format)
#define coverageFormat(format)		INSERT_8_IN_16(format)
#define cov_Range_Count(count)		INSERT_8_IN_16(count)
#define posFormat(format)			INSERT_8_IN_16(format)
#define valueFormat(format)			INSERT_8_IN_16(format)
#define glyphCount(count)			INSERT_8_IN_16(count)
#define posRuleCount(count)			INSERT_8_IN_16(count)
#define posCount(count)				INSERT_8_IN_16(count)
#define seqIndex(index)				INSERT_8_IN_16(index)
#define ligSetCount(count)			INSERT_8_IN_16(count)
#define ligatureCount(count)		INSERT_8_IN_16(count)
#define substCount(count)			INSERT_8_IN_16(count)
#define chainSubRuleSetCount(count)	INSERT_8_IN_16(count)
#define chainSubRuleCount(count)	INSERT_8_IN_16(count)
#define backtrackGlyphCount(count)	INSERT_8_IN_16(count)
#define inputGlyphCount(count)		INSERT_8_IN_16(count)
#define lookaheadGlyphCount(count)	INSERT_8_IN_16(count)
#define seqCount(count)				INSERT_8_IN_16(count)
#define ligGlyph(id)				INSERT_8_IN_16(id)
#define lig_compCount(count)		INSERT_8_IN_16(count)
#define _glyph_(id)					INSERT_8_IN_16(id)

#define lookupListIndex(index)  0x00, index

#define offset(offset)  ((offset) >> 0x08), ((offset) & 0x00ff)



#define __abvt_Lig_Count__  04		
#define __abvt_t_Lig_Count__  01	
#define __abvt_e_Lig_Count__  01	
#define __abvt_f_Lig_Count__  01	
#define __abvt_a_Lig_Count__  01	

#define __abvt_chainRule_Count__  04	
#define __abvt_t_chainRule_Count__  03	
#define __abvt_e_chainRule_Count__  01	
#define __abvt_f_chainRule_Count__  01	
#define __abvt_a_chainRule_Count__  01	

#define __frml_chainRule_Count__  03	
#define __frml_8_chainRule_Count__  02	
#define __frml_4_chainRule_Count__  01	
#define __frml_2_chainRule_Count__  03	
#define __frml_seq_Count__  04	


#endif 

#endif 





