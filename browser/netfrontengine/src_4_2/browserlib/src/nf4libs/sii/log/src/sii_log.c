/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/log.h>
#include <sii/clib.h>
#include <sii/global.h>
#include <sii/peer_system.h>

#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG

/* FLogPattern */

#define FLog_MAXMODULENAMECHARS 56

#define FLog_TYPE_NONE 0x00
#define FLog_TYPE_ALL (FLog_TYPE_DUMP | FLog_TYPE_PROF | FLog_TYPE_INFO | FLog_TYPE_ERROR | FLog_TYPE_FATAL)

struct FLogPattern_ {
    sii_char fModuleName[FLog_MAXMODULENAMECHARS];
    sii_int fModuleNameChars;
    sii_int fType;
};
typedef struct FLogPattern_ FLogPattern;

static sii_bool
FLogPattern_Match(FLogPattern *self, sii_char *in_module_name, sii_int in_module_name_len, sii_int in_type)
{
    SII_ASSERT(self->fModuleNameChars > 0);

    if (!(self->fType & in_type)) {
        return sii_false;
    }

    if (sii_ac_ss_streq_ss(self->fModuleName, self->fModuleNameChars, SII_T("all"), 3)) {
        return sii_true;
    }

    if (self->fModuleName[self->fModuleNameChars - 1] == SII_C('*')) {
        /* prefix match */
        return sii_ac_ss_prefix_ss(in_module_name, in_module_name_len, self->fModuleName, self->fModuleNameChars - 1);
    }

    return sii_ac_ss_streq_ss(in_module_name, in_module_name_len, self->fModuleName, self->fModuleNameChars);
}

/* FLog */

#define FLog_MAXPATTERNS 63

struct FLog_ {
    sii_int fPatterns;
    FLogPattern fPatternTable[FLog_MAXPATTERNS];
};
typedef struct FLog_ FLog;

#define FLog_GetInstance() ((FLog *)sii_global_variable_get(SII_PACKAGE_GLOBAL_LOG))

/*
 * <filter> ::= <pattern> (' '+ <pattern>)* | <empty>
 * <pattern> ::= <module_name> (':' <types>)?
 * <module_name> ::= "all" | ([a-z] | [0-9] | '-' | '_' | '*'){1,FLog_MAXMODULENAMECHARS}
 * <types> ::= <type> ('|' <type>)* | <empty>
 * <type> ::= "dump" | "prof" | "info" | "error" | "fatal"
 */
static sii_bool
FLog_NextPattern(sii_ac_split_ss *in_ss, FLogPattern *out_pattern)
{
    sii_ac_split_ss ss[2];
    sii_bool found;

    sii_ac_spltoken_delim_ctype(in_ss, SII_AC_ISCTYPE_SPACE);
    if (in_ss[1].chars <= 0) {
        SII_DP(("FLog_NextPattern: empty string"));
        return sii_false;
    }

    SII_AC_SPLIT_SS_SET(ss[0], in_ss[1].s, in_ss[1].chars);
    found = sii_ac_splboth_char(ss, SII_C(':'));
    if (ss[1].chars <= 0) {
        SII_DP(("FLog_NextPattern: module name is required"));
        return sii_false;
    }
    if (ss[1].chars > FLog_MAXMODULENAMECHARS) {
        SII_DP(("FLog_NextPattern: too long module name: %.*s(%d)", ss[1].chars, ss[1].s, ss[1].chars));
        return sii_false;
    }
    sii_memcpy(out_pattern->fModuleName, ss[1].s, ss[1].chars);
    out_pattern->fModuleNameChars = ss[1].chars;

    if (!found) {
        out_pattern->fType = FLog_TYPE_ALL;
        return sii_true;
    }

    out_pattern->fType = FLog_TYPE_NONE;

    for (;;) {
        sii_ac_splboth_char(ss, SII_C('|'));
        if (ss[1].chars <= 0) {
            break;
        }
        if (sii_ac_ss_streq_cs(ss[1].s, ss[1].chars, SII_T("dump"))) {
            out_pattern->fType |= FLog_TYPE_DUMP;
        } else if (sii_ac_ss_streq_cs(ss[1].s, ss[1].chars, SII_T("prof"))) {
            out_pattern->fType |= FLog_TYPE_PROF;
        } else if (sii_ac_ss_streq_cs(ss[1].s, ss[1].chars, SII_T("info"))) {
            out_pattern->fType |= FLog_TYPE_INFO;
        } else if (sii_ac_ss_streq_cs(ss[1].s, ss[1].chars, SII_T("error"))) {
            out_pattern->fType |= FLog_TYPE_ERROR;
        } else if (sii_ac_ss_streq_cs(ss[1].s, ss[1].chars, SII_T("fatal"))) {
            out_pattern->fType |= FLog_TYPE_FATAL;
        }
    }

    return sii_true;
}

void
FLog_SetFilter(sii_char *in_filter)
{
    FLog *log;
    sii_int i, chars;
    sii_ac_split_ss ss[2];

    log = FLog_GetInstance();

    if (in_filter == sii_nil) {
        log->fPatterns = 0;
        return;
    }

    chars = sii_ac_strlen(in_filter);
    if (chars <= 0) {
        log->fPatterns = 0;
        return;
    }

    SII_AC_SPLIT_SS_SET(ss[0], in_filter, chars);
    for (i = 0; i < FLog_MAXPATTERNS; i++) {
        if  (!FLog_NextPattern(ss, &log->fPatternTable[i])) {
            break;
        }
    }

    log->fPatterns = i;
}

sii_bool
FLog_CheckFilter(sii_char *in_module_name, sii_int in_module_name_len, sii_int in_type)
{
    FLog *log;
    sii_int i;

    log = FLog_GetInstance();
    if (log == sii_nil) { /* for safety */
        SII_DP(("FLog_CheckFilter: no FLog object"));
        return sii_false;
    }

    for (i = 0; i < log->fPatterns; i++) {
        if (FLogPattern_Match(&log->fPatternTable[i], in_module_name, in_module_name_len, in_type)) {
            return sii_true;
        }
    }

    return sii_false;
}

sii_char *
FLog_GetTypeStr(sii_int in_type)
{
    switch (in_type) {
    case FLog_TYPE_DUMP:
        return SII_T("DUMP");
    case FLog_TYPE_PROF:
        return SII_T("PROF");
    case FLog_TYPE_INFO:
        return SII_T("INFO");
    case FLog_TYPE_ERROR:
        return SII_T("ERROR");
    case FLog_TYPE_FATAL:
        return SII_T("FATAL");
    default:
        return SII_T("UNKNOWN");
    }
}

static FLog *
FLog_New(void)
{
    FLog *obj;

    /*
     * Use memory peer directly
     *
     * - to avoid intentional allocation failure
     * - to remove dependency to Memory module
     */
    obj = sii_peer_memory_alloc(0, sii_sizeof(FLog));
    if (obj == sii_nil) {
        SII_DP(("FLog_New: NOMEM"));
        return sii_nil;
    }

    obj->fPatterns = 0;

    return obj;
}

static void
FLog_Delete(FLog *self)
{
    sii_peer_memory_free(0, self);
}

#endif /* SII_CONFIG_DEBUG */
#endif /* !SII_CONFIG_LOOM */

sii_bool
sii_package_log_initialize(void)
{
#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG /** @todo [TBD] GlobalVars.py doesn't check #ifdef... */
    FLog *log;

    log = FLog_New();
    if (log == sii_nil) {
        return sii_false;
    }

    sii_global_variable_set(SII_PACKAGE_GLOBAL_LOG, log);
#endif
#endif
    return sii_true;
}

void
sii_package_log_finalize(void)
{
#ifndef SII_CONFIG_LOOM
#ifdef SII_CONFIG_DEBUG /** @todo [TBD] GlobalVars.py doesn't check #ifdef... */
    FLog *log;

    log = FLog_GetInstance();
    FLog_Delete(log);
    sii_global_variable_set(SII_PACKAGE_GLOBAL_LOG, sii_nil); /* for safety */
#endif
#endif
}

