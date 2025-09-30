/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_UNICODE_H
#define SII_UNICODE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#include <sii/uc_isctype.h>

SII_BEGIN_C_LINKAGE

/* substring */

#define SII_UC_SS_FORWARD(s,chars,n)    ((s)+=(n),(chars)-=(n))
#define SII_UC_SS_INC(s,chars)          ((s)++,(chars)--)
#define SII_UC_SS_DEC(s,chars)          ((s)--,(chars)++)

/* string split */

sii_enum(SII_UC_ESPLITTYPE) {
    SII_UC_SPLIT_TOKEN,
    SII_UC_SPLIT_BOTH,
    SII_UC_SPLIT_AFTER,
    SII_UC_SPLIT_BEFORE,
    SII_UC_SPLITTYPES
};

struct sii_uc_split_ss_ {
    sii_wchar *s;
    sii_int chars;
};
typedef struct sii_uc_split_ss_ sii_uc_split_ss;

#define SII_UC_SPLIT_SS_SET(ss,s_,chars_) { (ss).s = (s_); (ss).chars = (chars_); }

/* ctype proc */

typedef sii_bool (*sii_uc_ctype_proc)(sii_int in_c);

/* strxxx */

sii_int sii_uc_strlen(sii_wchar *in_s);
sii_wchar *sii_uc_strcpy(sii_wchar *in_s1, sii_wchar *in_s2);
sii_wchar *sii_uc_strncpy(sii_wchar *in_s1, sii_wchar *in_s2, sii_int in_chars);
sii_wchar *sii_uc_strcat(sii_wchar *in_s1, sii_wchar *in_s2);
sii_wchar *sii_uc_strncat(sii_wchar *in_s1, sii_wchar *in_s2, sii_int in_chars);
sii_int sii_uc_strcmp(sii_wchar *in_s, sii_wchar *in_t);
sii_int sii_uc_strcmp_nocase(sii_wchar *in_s, sii_wchar *in_t);
sii_int sii_uc_strncmp(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars);
sii_int sii_uc_strncmp_nocase(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars);

/* ss_xxx */

void sii_uc_ss_skipctype(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_ctype);
#define sii_uc_ss_skipwhite(s, chars) sii_uc_ss_skipctype((s), (chars), SII_UC_ISWHITE)
void sii_uc_ss_zapctype(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_ctype);
#define sii_uc_ss_zapwhite(s, chars) sii_uc_ss_zapctype((s), (chars), SII_UC_ISWHITE)
void sii_uc_ss_skipchar(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_char);
#define sii_uc_ss_skipsquote(s, chars) sii_uc_ss_skipchar((s), (chars), '\'')
#define sii_uc_ss_skipdquote(s, chars) sii_uc_ss_skipchar((s), (chars), '"')
void sii_uc_ss_zapchar(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_char);
#define sii_uc_ss_zapsquote(s, chars) sii_uc_ss_zapchar((s), (chars), '\'')
#define sii_uc_ss_zapdquote(s, chars) sii_uc_ss_zapchar((s), (chars), '"')
sii_bool sii_uc_ss_streq_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars);
sii_bool sii_uc_ss_streq_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t);
sii_bool sii_uc_ss_istreq_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars);
sii_bool sii_uc_ss_istreq_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t);
sii_bool sii_uc_ss_prefix_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars);
sii_bool sii_uc_ss_prefix_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t);
sii_bool sii_uc_ss_iprefix_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars);
sii_bool sii_uc_ss_iprefix_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t);

/* string hash computation */

sii_int sii_uc_ss_hash(sii_wchar *in_s, sii_int in_chars);
sii_int sii_uc_cs_hash(sii_wchar *in_s);
sii_int sii_uc_ss_ihash(sii_wchar *in_s, sii_int in_chars);
sii_int sii_uc_cs_ihash(sii_wchar *in_s);

/* toctype */

extern SII_ROM sii_wchar cSiiUcToUpperLatin1Table[256];
extern SII_ROM sii_wchar cSiiUcToLowerLatin1Table[256];
extern SII_ROM sii_wchar cSiiUcToTitleLatin1Table[256];
extern SII_ROM sii_wchar cSiiUcToFoldcaseLatin1Table[256];
#define sii_uc_toupper_latin1(c) sii_reint_cast(sii_int, cSiiUcToUpperLatin1Table[(c)])
#define sii_uc_tolower_latin1(c) sii_reint_cast(sii_int, cSiiUcToLowerLatin1Table[(c)])
#define sii_uc_totitle_latin1(c) sii_reint_cast(sii_int, cSiiUcToTitleLatin1Table[(c)])
#define sii_uc_tofoldcase_latin1(c) sii_reint_cast(sii_int, cSiiUcToFoldcaseLatin1Table[(c)])
typedef sii_int (*sii_uc_toxxx_simple_proc)(sii_int in_c);
sii_int sii_uc_toupper_simple(sii_int in_c);
sii_int sii_uc_tolower_simple(sii_int in_c);
sii_int sii_uc_totitle_simple(sii_int in_c);
sii_int sii_uc_tofoldcase_simple(sii_int in_c);
void sii_uc_toupper_surrogates(sii_wchar *in_src, sii_wchar *out_dst);
void sii_uc_tolower_surrogates(sii_wchar *in_src, sii_wchar *out_dst);
#define sii_uc_totitle_surrogates(s,d) sii_uc_toupper_surrogates((s),(d))
    /* totitle is the same as toupper in Surrogates */
#define sii_uc_tofoldcase_surrogates(s,d) sii_uc_tolower_surrogates((s),(d))
    /* tofoldcase is the same as tolower in Surrogates */
typedef sii_int (*sii_uc_toxxx_full_proc)(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst);
sii_int sii_uc_toupper_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst);
sii_int sii_uc_tolower_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst);
sii_int sii_uc_totitle_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst);
sii_int sii_uc_tofoldcase_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst);

/* spltoken, splxxx and rsplxxx */

sii_bool sii_uc_spltoken_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype);
sii_bool sii_uc_spltoken_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc);
sii_bool sii_uc_spltoken_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype);
sii_bool sii_uc_spltoken_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc);
sii_bool sii_uc_spltoken_delim(sii_uc_split_ss *inout_ss, sii_wchar *in_delims);
sii_bool sii_uc_spltoken_span(sii_uc_split_ss *inout_ss, sii_wchar *in_delims);

sii_bool sii_uc_splxxx_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_delim_ctype_or_delims(sii_uc_split_ss *inout_ss, sii_int in_ctype, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_span_ctype_or_delims(sii_uc_split_ss *inout_ss, sii_int in_ctype, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_delim(sii_uc_split_ss *inout_ss, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_span(sii_uc_split_ss *inout_ss, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_ss(sii_uc_split_ss *inout_ss, sii_wchar *in_str, sii_int in_chars, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_iss(sii_uc_split_ss *inout_ss, sii_wchar *in_str, sii_int in_chars, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_cs(sii_uc_split_ss *inout_ss, sii_wchar *in_str, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_ics(sii_uc_split_ss *inout_ss, sii_wchar *in_str, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_char(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_ichar(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_splxxx_eol(sii_uc_split_ss *inout_ss, SII_UC_ESPLITTYPE in_xxx);

#define sii_uc_splboth_delim_ctype(ss,ctype) (sii_uc_splxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_span_ctype(ss,ctype) (sii_uc_splxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_delim_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_span_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_delim_ctype_proc(ss,proc) (sii_uc_splxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_span_ctype_proc(ss,proc) (sii_uc_splxxx_span_ctype_proc((ss),(proc),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_delim(ss,delims) (sii_uc_splxxx_delim((ss),(delims),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_span(ss,delims) (sii_uc_splxxx_span((ss),(delims),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_ss(ss,str,chars) (sii_uc_splxxx_ss((ss),(str),(chars),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_iss(ss,str,chars) (sii_uc_splxxx_iss((ss),(str),(chars),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_cs(ss,str) (sii_uc_splxxx_cs((ss),(str),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_ics(ss,str) (sii_uc_splxxx_ics((ss),(str),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_char(ss,c) (sii_uc_splxxx_char((ss),(c),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_ichar(ss,c) (sii_uc_splxxx_ichar((ss),(c),SII_UC_SPLIT_BOTH))
#define sii_uc_splboth_eol(ss) (sii_uc_splxxx_eol((ss),SII_UC_SPLIT_BOTH))

#define sii_uc_splafter_delim_ctype(ss,ctype) (sii_uc_splxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_span_ctype(ss,ctype) (sii_uc_splxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_delim_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_span_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_delim_ctype_proc(ss,proc) (sii_uc_splxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_span_ctype_proc(ss,proc) (sii_uc_splxxx_span_ctype_proc((ss),(proc),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_delim(ss,delims) (sii_uc_splxxx_delim((ss),(delims),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_span(ss,delims) (sii_uc_splxxx_span((ss),(delims),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_ss(ss,str,chars) (sii_uc_splxxx_ss((ss),(str),(chars),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_iss(ss,str,chars) (sii_uc_splxxx_iss((ss),(str),(chars),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_cs(ss,str) (sii_uc_splxxx_cs((ss),(str),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_ics(ss,str) (sii_uc_splxxx_ics((ss),(str),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_char(ss,c) (sii_uc_splxxx_char((ss),(c),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_ichar(ss,c) (sii_uc_splxxx_ichar((ss),(c),SII_UC_SPLIT_AFTER))
#define sii_uc_splafter_eol(ss) (sii_uc_splxxx_eol((ss),SII_UC_SPLIT_AFTER))

#define sii_uc_splbefore_delim_ctype(ss,ctype) (sii_uc_splxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_span_ctype(ss,ctype) (sii_uc_splxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_delim_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_span_ctype_or_delims(ss,ctype,delims) (sii_uc_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_delim_ctype_proc(ss,proc) (sii_uc_splxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_span_ctype_proc(ss,proc) (sii_uc_splxxx_span_ctype_proc((ss),(proc),SII_CLIB_SPLIT_BEFORE))
#define sii_uc_splbefore_delim(ss,delims) (sii_uc_splxxx_delim((ss),(delims),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_span(ss,delims) (sii_uc_splxxx_span((ss),(delims),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_ss(ss,str,chars) (sii_uc_splxxx_ss((ss),(str),(chars),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_iss(ss,str,chars) (sii_uc_splxxx_iss((ss),(str),(chars),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_cs(ss,str) (sii_uc_splxxx_cs((ss),(str),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_ics(ss,str) (sii_uc_splxxx_ics((ss),(str),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_char(ss,c) (sii_uc_splxxx_char((ss),(c),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_ichar(ss,c) (sii_uc_splxxx_ichar((ss),(c),SII_UC_SPLIT_BEFORE))
#define sii_uc_splbefore_eol(ss) (sii_uc_splxxx_eol((ss),SII_UC_SPLIT_BEFORE))

sii_bool sii_uc_rsplxxx_char(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_rsplxxx_ichar(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_rsplxxx_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_rsplxxx_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_rsplxxx_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx);
sii_bool sii_uc_rsplxxx_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx);

#define sii_uc_rsplboth_char(ss,c) (sii_uc_rsplxxx_char((ss),(c),SII_UC_SPLIT_BOTH))
#define sii_uc_rsplboth_ichar(ss,c) (sii_uc_rsplxxx_ichar((ss),(c),SII_UC_SPLIT_BOTH))
#define sii_uc_rsplboth_delim_ctype(ss,ctype) (sii_uc_rsplxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_BOTH))
#define sii_uc_rsplboth_delim_ctype_proc(ss,proc) (sii_uc_rsplxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_BOTH))
#define sii_uc_rsplboth_span_ctype(ss,ctype) (sii_uc_rsplxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_BOTH))
#define sii_uc_rsplboth_span_ctype_proc(ss,proc) (sii_uc_rsplxxx_span_ctype_proc((ss),(proc),SII_UC_SPLIT_BOTH))

#define sii_uc_rsplafter_char(ss,c) (sii_uc_rsplxxx_char((ss),(c),SII_UC_SPLIT_AFTER))
#define sii_uc_rsplafter_ichar(ss,c) (sii_uc_rsplxxx_ichar((ss),(c),SII_UC_SPLIT_AFTER))
#define sii_uc_rsplafter_delim_ctype(ss,ctype) (sii_uc_rsplxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_AFTER))
#define sii_uc_rsplafter_delim_ctype_proc(ss,proc) (sii_uc_rsplxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_AFTER))
#define sii_uc_rsplafter_span_ctype(ss,ctype) (sii_uc_rsplxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_AFTER))
#define sii_uc_rsplafter_span_ctype_proc(ss,proc) (sii_uc_rsplxxx_span_ctype_proc((ss),(proc),SII_UC_SPLIT_AFTER))

#define sii_uc_rsplbefore_char(ss,c) (sii_uc_rsplxxx_char((ss),(c),SII_UC_SPLIT_BEFORE))
#define sii_uc_rsplbefore_ichar(ss,c) (sii_uc_rsplxxx_ichar((ss),(c),SII_UC_SPLIT_BEFORE))
#define sii_uc_rsplbefore_delim_ctype(ss,ctype) (sii_uc_rsplxxx_delim_ctype((ss),(ctype),SII_UC_SPLIT_BEFORE))
#define sii_uc_rsplbefore_delim_ctype_proc(ss,proc) (sii_uc_rsplxxx_delim_ctype_proc((ss),(proc),SII_UC_SPLIT_BEFORE))
#define sii_uc_rsplbefore_span_ctype(ss,ctype) (sii_uc_rsplxxx_span_ctype((ss),(ctype),SII_UC_SPLIT_BEFORE))
#define sii_uc_rsplbefore_span_ctype_proc(ss,proc) (sii_uc_rsplxxx_span_ctype_proc((ss),(proc),SII_UC_SPLIT_BEFORE))


/* ctoi and itoc */

extern SII_ROM sii_byte cSiiUcCtoITable[128];
extern SII_ROM sii_char cSiiUcItoCLowerTable[36];
extern SII_ROM sii_char cSiiUcItoCUpperTable[36];
#ifdef SII_CONFIG_DEBUG
sii_int sii_uc_ctoi(sii_int in_c);
sii_int sii_uc_itoc_lower(sii_int in_n);
sii_int sii_uc_itoc_upper(sii_int in_n);
#else
#define sii_uc_ctoi(c) sii_numeric_cast(sii_int, cSiiUcCtoITable[(c)])
#define sii_uc_itoc_lower(n) sii_numeric_cast(sii_int, cSiiUcItoCLowerTable[(n)])
#define sii_uc_itoc_upper(n) sii_numeric_cast(sii_int, cSiiUcItoCUpperTable[(n)])
#endif

/* format_xxx */

sii_int sii_uc_format_int(sii_wchar *out_s, sii_int in_n, sii_int in_radix, sii_bool in_upper);
sii_int sii_uc_format_word(sii_wchar *out_s, sii_word in_n, sii_int in_radix, sii_bool in_upper);
#define sii_uc_format_int_radix10(s,n) sii_uc_format_int((s),(n),10,sii_false)
#define sii_uc_format_int_radix16_lower(s,n) sii_uc_format_int((s),(n),16,sii_false)
#define sii_uc_format_int_radix16_upper(s,n) sii_uc_format_int((s),(n),16,sii_true)
#define sii_uc_format_word_radix10(s,n) sii_uc_format_word((s),(n),10,sii_false)
#define sii_uc_format_word_radix16_lower(s,n) sii_uc_format_word((s),(n),16,sii_false)
#define sii_uc_format_word_radix16_upper(s,n) sii_uc_format_word((s),(n),16,sii_true)

/* bidimirroring */

extern SII_ROM sii_char cSiiUcBidiMirroringLatin1Table[256];
#define sii_uc_bidimirroring_latin1(c) sii_reint_cast(sii_int, cSiiUcBidiMirroringLatin1Table[(c)])
sii_int sii_uc_bidimirroring_simple(sii_int in_c);

SII_END_C_LINKAGE

#endif
