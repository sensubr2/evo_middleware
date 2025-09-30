/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JSEXEC_H
#define SII_JSEXEC_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_SOURCE_STRING_H
#include <sii/source_string.h>
#endif
#ifndef SII_JOB_H
#include <sii/job.h>
#endif
#ifndef SII_JS_H
#include <sii/js.h>
#endif
#ifndef SII_JSPARSER_H
#include <sii/jsparser.h>
#endif

SII_BEGIN_C_LINKAGE

typedef struct jsFProcess_ jsFProcess;
typedef struct jsFCodeFragment_ jsFCodeFragment;

struct jsFUniverse_ {
    jsFUniversalState fUniversalState;
};
typedef struct jsFUniverse_ jsFUniverse;

#define jsFUniverse_Universe() ((jsFUniverse *)sii_global_variable_get(SII_PACKAGE_GLOBAL_JSEXEC))

struct jsFGlobal_ {
    jsFUniverse *fUniverse;
};
typedef struct jsFGlobal_ jsFGlobal;

sii_bool jsFGlobal_Initialize(jsFGlobal *self, jsFUniverse *in_universe);
void jsFGlobal_Finalize(jsFGlobal *self);

struct jsFHost_ {
    jsFGlobal *fGlobal;
    jsFState *fState;
};
typedef struct jsFHost_ jsFHost;

sii_bool jsFHost_Initialize(jsFHost *self, jsFGlobal *in_global);
void jsFHost_Finalize(jsFHost *self);

enum {
    jsFCodeFragment_STATE_DORMANT = 0,
    jsFCodeFragment_STATE_PARSESTART,
    jsFCodeFragment_STATE_PARSEDONE,
    jsFCodeFragment_STATE_enums
};

struct jsFCodeFragment_ {
    FJob *fJob;
    jsFHost *fHost;
    jsFProgram *fProgram;
    sii_int fState;
    FSourceString fSourceString;
    jsFScanner fScanner;
    jsFParser fParser;
    jsFSyntaxTree fSyntaxTree;
};

jsFCodeFragment *jsFCodeFragment_New(jsFHost *in_host);
void jsFCodeFratment_Delete(jsFCodeFragment *self);
sii_bool jsFCodeFragment_AppendText(jsFCodeFragment *self, FString *in_s);
sii_bool jsFCodeFragment_ParseDone(jsFCodeFragment *self);
sii_int jsFCodeFragment_Progress(FJob *in_job);

typedef sii_int (*jsFProcess_DebuggerInterruptProc)(jsFProcess *in_proc, sii_opaque in_userdata);

struct jsFProcess_ {
    FJob *fJob;
    jsFHost *fHost;
    jsFCodeFragment *fCodeFragment;
    jsFProcess_DebuggerInterruptProc fDebuggerInterruptProc;
    sii_opaque fDebuggerUserData;
};

jsFProcess *jsFProcess_New(jsFHost *in_host, jsFCodeFragment *in_code_fragment);
void jsFProcess_Delete(jsFProcess *self);
void jsFProcess_SetDebuggerInterruptProc(jsFProcess *self, jsFProcess_DebuggerInterruptProc in_proc, sii_opaque in_userdata);
sii_int jsFProcess_Progress(FJob *in_job);


SII_END_C_LINKAGE

#endif
