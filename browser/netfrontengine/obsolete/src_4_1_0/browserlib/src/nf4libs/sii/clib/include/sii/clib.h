/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_CLIB_H
#define SII_CLIB_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#include <sii/ctype.h>

SII_BEGIN_C_LINKAGE

/* memxxx */

void *sii_memchr(void *in_buf, sii_int in_c, sii_int in_count);
sii_int sii_memcmp(void *in_buf1, void *in_buf2, sii_int in_count);
void *sii_memcpy(void *in_dest, void *in_src, sii_int in_count);
void *sii_memmove(void *in_dest, void *in_src, sii_int in_count);
void *sii_memset(void *in_dest, sii_int in_c, sii_int in_count);

/* strxxx */

sii_int sii_ac_strlen(sii_char *in_s);
sii_char *sii_ac_strcpy(sii_char *in_s1, sii_char *in_s2);
sii_char *sii_ac_strncpy(sii_char *in_s1, sii_char *in_s2, sii_int in_chars);
sii_char *sii_ac_strcat(sii_char *in_s1, sii_char *in_s2);
sii_char *sii_ac_strncat(sii_char *in_s1, sii_char *in_s2, sii_int in_chars);
sii_int sii_ac_strcmp(sii_char *in_s, sii_char *in_t);
sii_int sii_ac_strcmp_nocase(sii_char *in_s, sii_char *in_t);
sii_int sii_ac_strncmp(sii_char *in_s, sii_char *in_t, sii_int in_chars);
sii_int sii_ac_strncmp_nocase(sii_char *in_s, sii_char *in_t, sii_int in_chars);

/* substring */

#define SII_AC_SS_FORWARD(s,chars,n)    ((s)+=(n),(chars)-=(n))
#define SII_AC_SS_INC(s,chars)          ((s)++,(chars)--)
#define SII_AC_SS_DEC(s,chars)          ((s)--,(chars)++)

/* ss_xxx */

void sii_ac_ss_skipctype(sii_char **inout_s, sii_int *inout_chars, sii_int in_ctype);
#define sii_ac_ss_skipwhite(s, chars) sii_ac_ss_skipctype((s), (chars), SII_AC_ISCTYPE_WHITE)
void sii_ac_ss_zapctype(sii_char **inout_s, sii_int *inout_chars, sii_int in_ctype);
#define sii_ac_ss_zapwhite(s, chars) sii_ac_ss_zapctype((s), (chars), SII_AC_ISCTYPE_WHITE)
void sii_ac_ss_skipchar(sii_char **inout_s, sii_int *inout_chars, sii_int in_char);
#define sii_ac_ss_skipsquote(s, chars) sii_ac_ss_skipchar((s), (chars), '\'')
#define sii_ac_ss_skipdquote(s, chars) sii_ac_ss_skipchar((s), (chars), '"')
void sii_ac_ss_zapchar(sii_char **inout_s, sii_int *inout_chars, sii_int in_char);
#define sii_ac_ss_zapsquote(s, chars) sii_ac_ss_zapchar((s), (chars), '\'')
#define sii_ac_ss_zapdquote(s, chars) sii_ac_ss_zapchar((s), (chars), '"')
sii_bool sii_ac_ss_streq_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars);
sii_bool sii_ac_ss_streq_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t);
sii_bool sii_ac_ss_istreq_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars);
sii_bool sii_ac_ss_istreq_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t);
sii_bool sii_ac_ss_prefix_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars);
sii_bool sii_ac_ss_prefix_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t);
sii_bool sii_ac_ss_iprefix_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars);
sii_bool sii_ac_ss_iprefix_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t);

/* string hash computation */

sii_int sii_ac_ss_hash(sii_char *in_s, sii_int in_chars);
sii_int sii_ac_cs_hash(sii_char *in_s);
sii_int sii_ac_ss_ihash(sii_char *in_s, sii_int in_chars);
sii_int sii_ac_cs_ihash(sii_char *in_s);

/* string split */

sii_enum(SII_AC_ESPLITTYPE) {
    SII_AC_SPLIT_TOKEN,
    SII_AC_SPLIT_BOTH,
    SII_AC_SPLIT_AFTER,
    SII_AC_SPLIT_BEFORE,
    SII_AC_SPLITTYPES
};

struct sii_ac_split_ss_ {
    sii_char *s;
    sii_int chars;
};
typedef struct sii_ac_split_ss_ sii_ac_split_ss;

#define SII_AC_SPLIT_SS_SET(ss,s_,chars_) { (ss).s = (s_); (ss).chars = (chars_); }

/* spltoken, splxxx and rsplxxx */

sii_bool sii_ac_spltoken_delim_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype);
sii_bool sii_ac_spltoken_delim_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc);
sii_bool sii_ac_spltoken_span_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype);
sii_bool sii_ac_spltoken_span_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc);
sii_bool sii_ac_spltoken_delim(sii_ac_split_ss *inout_ss, sii_char *in_delims);
sii_bool sii_ac_spltoken_span(sii_ac_split_ss *inout_ss, sii_char *in_delims);

sii_bool sii_ac_splxxx_delim_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_delim_ctype_or_delims(sii_ac_split_ss *inout_ss, sii_int in_ctype, sii_char *in_delims, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_delim_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_span_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_span_ctype_or_delims(sii_ac_split_ss *inout_ss, sii_int in_ctype, sii_char *in_delims, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_span_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_delim(sii_ac_split_ss *inout_ss, sii_char *in_delims, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_span(sii_ac_split_ss *inout_ss, sii_char *in_delims, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_ss(sii_ac_split_ss *inout_ss, sii_char *in_str, sii_int in_chars, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_iss(sii_ac_split_ss *inout_ss, sii_char *in_str, sii_int in_chars, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_cs(sii_ac_split_ss *inout_ss, sii_char *in_str, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_ics(sii_ac_split_ss *inout_ss, sii_char *in_str, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_char(sii_ac_split_ss *inout_ss, sii_int in_c, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_ichar(sii_ac_split_ss *inout_ss, sii_int in_c, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_splxxx_eol(sii_ac_split_ss *inout_ss, SII_AC_ESPLITTYPE in_xxx);

#define sii_ac_splboth_delim_ctype(ss,ctype) (sii_ac_splxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_span_ctype(ss,ctype) (sii_ac_splxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_delim_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_span_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_delim_ctype_proc(ss,proc) (sii_ac_splxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_span_ctype_proc(ss,proc) (sii_ac_splxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_delim(ss,delims) (sii_ac_splxxx_delim((ss),(delims),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_span(ss,delims) (sii_ac_splxxx_span((ss),(delims),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_ss(ss,str,chars) (sii_ac_splxxx_ss((ss),(str),(chars),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_iss(ss,str,chars) (sii_ac_splxxx_iss((ss),(str),(chars),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_cs(ss,str) (sii_ac_splxxx_cs((ss),(str),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_ics(ss,str) (sii_ac_splxxx_ics((ss),(str),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_char(ss,c) (sii_ac_splxxx_char((ss),(c),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_ichar(ss,c) (sii_ac_splxxx_ichar((ss),(c),SII_AC_SPLIT_BOTH))
#define sii_ac_splboth_eol(ss) (sii_ac_splxxx_eol((ss),SII_AC_SPLIT_BOTH))

#define sii_ac_splafter_delim_ctype(ss,ctype) (sii_ac_splxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_span_ctype(ss,ctype) (sii_ac_splxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_delim_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_span_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_delim_ctype_proc(ss,proc) (sii_ac_splxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_span_ctype_proc(ss,proc) (sii_ac_splxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_delim(ss,delims) (sii_ac_splxxx_delim((ss),(delims),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_span(ss,delims) (sii_ac_splxxx_span((ss),(delims),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_ss(ss,str,chars) (sii_ac_splxxx_ss((ss),(str),(chars),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_iss(ss,str,chars) (sii_ac_splxxx_iss((ss),(str),(chars),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_cs(ss,str) (sii_ac_splxxx_cs((ss),(str),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_ics(ss,str) (sii_ac_splxxx_ics((ss),(str),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_char(ss,c) (sii_ac_splxxx_char((ss),(c),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_ichar(ss,c) (sii_ac_splxxx_ichar((ss),(c),SII_AC_SPLIT_AFTER))
#define sii_ac_splafter_eol(ss) (sii_ac_splxxx_eol((ss),SII_AC_SPLIT_AFTER))

#define sii_ac_splbefore_delim_ctype(ss,ctype) (sii_ac_splxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_span_ctype(ss,ctype) (sii_ac_splxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_delim_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_delim_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_span_ctype_or_delims(ss,ctype,delims) (sii_ac_splxxx_span_ctype_or_delims((ss),(ctype),(delims),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_delim_ctype_proc(ss,proc) (sii_ac_splxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_span_ctype_proc(ss,proc) (sii_ac_splxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_delim(ss,delims) (sii_ac_splxxx_delim((ss),(delims),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_span(ss,delims) (sii_ac_splxxx_span((ss),(delims),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_ss(ss,str,chars) (sii_ac_splxxx_ss((ss),(str),(chars),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_iss(ss,str,chars) (sii_ac_splxxx_iss((ss),(str),(chars),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_cs(ss,str) (sii_ac_splxxx_cs((ss),(str),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_ics(ss,str) (sii_ac_splxxx_ics((ss),(str),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_char(ss,c) (sii_ac_splxxx_char((ss),(c),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_ichar(ss,c) (sii_ac_splxxx_ichar((ss),(c),SII_AC_SPLIT_BEFORE))
#define sii_ac_splbefore_eol(ss) (sii_ac_splxxx_eol((ss),SII_AC_SPLIT_BEFORE))

sii_bool sii_ac_rsplxxx_char(sii_ac_split_ss *inout_ss, sii_int in_c, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_rsplxxx_ichar(sii_ac_split_ss *inout_ss, sii_int in_c, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_rsplxxx_delim_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_rsplxxx_delim_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_rsplxxx_span_ctype(sii_ac_split_ss *inout_ss, sii_int in_ctype, SII_AC_ESPLITTYPE in_xxx);
sii_bool sii_ac_rsplxxx_span_ctype_proc(sii_ac_split_ss *inout_ss, sii_ac_ctype_proc in_ctype_proc, SII_AC_ESPLITTYPE in_xxx);

#define sii_ac_rsplboth_char(ss,c) (sii_ac_rsplxxx_char((ss),(c),SII_AC_SPLIT_BOTH))
#define sii_ac_rsplboth_ichar(ss,c) (sii_ac_rsplxxx_ichar((ss),(c),SII_AC_SPLIT_BOTH))
#define sii_ac_rsplboth_delim_ctype(ss,ctype) (sii_ac_rsplxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_BOTH))
#define sii_ac_rsplboth_delim_ctype_proc(ss,proc) (sii_ac_rsplxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_BOTH))
#define sii_ac_rsplboth_span_ctype(ss,ctype) (sii_ac_rsplxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_BOTH))
#define sii_ac_rsplboth_span_ctype_proc(ss,proc) (sii_ac_rsplxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_BOTH))

#define sii_ac_rsplafter_char(ss,c) (sii_ac_rsplxxx_char((ss),(c),SII_AC_SPLIT_AFTER))
#define sii_ac_rsplafter_ichar(ss,c) (sii_ac_rsplxxx_ichar((ss),(c),SII_AC_SPLIT_AFTER))
#define sii_ac_rsplafter_delim_ctype(ss,ctype) (sii_ac_rsplxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_AFTER))
#define sii_ac_rsplafter_delim_ctype_proc(ss,proc) (sii_ac_rsplxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_AFTER))
#define sii_ac_rsplafter_span_ctype(ss,ctype) (sii_ac_rsplxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_AFTER))
#define sii_ac_rsplafter_span_ctype_proc(ss,proc) (sii_ac_rsplxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_AFTER))

#define sii_ac_rsplbefore_char(ss,c) (sii_ac_rsplxxx_char((ss),(c),SII_AC_SPLIT_BEFORE))
#define sii_ac_rsplbefore_ichar(ss,c) (sii_ac_rsplxxx_ichar((ss),(c),SII_AC_SPLIT_BEFORE))
#define sii_ac_rsplbefore_delim_ctype(ss,ctype) (sii_ac_rsplxxx_delim_ctype((ss),(ctype),SII_AC_SPLIT_BEFORE))
#define sii_ac_rsplbefore_delim_ctype_proc(ss,proc) (sii_ac_rsplxxx_delim_ctype_proc((ss),(proc),SII_AC_SPLIT_BEFORE))
#define sii_ac_rsplbefore_span_ctype(ss,ctype) (sii_ac_rsplxxx_span_ctype((ss),(ctype),SII_AC_SPLIT_BEFORE))
#define sii_ac_rsplbefore_span_ctype_proc(ss,proc) (sii_ac_rsplxxx_span_ctype_proc((ss),(proc),SII_AC_SPLIT_BEFORE))

/* ctoi and itoc */

extern SII_ROM sii_byte cSiiAcCtoITable[128];
extern SII_ROM sii_char cSiiAcItoCLowerTable[36];
extern SII_ROM sii_char cSiiAcItoCUpperTable[36];
#ifdef SII_CONFIG_DEBUG
sii_int sii_ac_ctoi(sii_int in_c);
sii_int sii_ac_itoc_lower(sii_int in_n);
sii_int sii_ac_itoc_upper(sii_int in_n);
#else
#define sii_ac_ctoi(c) sii_reint_cast(sii_int, cSiiAcCtoITable[(c)])
#define sii_ac_itoc_lower(n) sii_reint_cast(sii_int, cSiiAcItoCLowerTable[(n)])
#define sii_ac_itoc_upper(n) sii_reint_cast(sii_int, cSiiAcItoCUpperTable[(n)])
#endif

/* format_xxx */

sii_int sii_ac_format_int(sii_char *out_s, sii_int in_n, sii_int in_radix, sii_bool in_upper);
sii_int sii_ac_format_word(sii_char *out_s, sii_word in_n, sii_int in_radix, sii_bool in_upper);
#define sii_ac_format_int_radix10(s,n) sii_ac_format_int((s),(n),10,sii_false)
#define sii_ac_format_int_radix16_lower(s,n) sii_ac_format_int((s),(n),16,sii_false)
#define sii_ac_format_int_radix16_upper(s,n) sii_ac_format_int((s),(n),16,sii_true)
#define sii_ac_format_word_radix10(s,n) sii_ac_format_word((s),(n),10,sii_false)
#define sii_ac_format_word_radix16_lower(s,n) sii_ac_format_word((s),(n),16,sii_false)
#define sii_ac_format_word_radix16_upper(s,n) sii_ac_format_word((s),(n),16,sii_true)

SII_END_C_LINKAGE

#endif
