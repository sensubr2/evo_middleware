/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JSCLI_H
#define SII_JSCLI_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_MEMORY_H
#include <sii/memory.h>
#endif

SII_BEGIN_C_LINKAGE

/* defaults */

#define JSCLI_DEFAULT_VERBOSE		sii_false

/* pref */

struct jsFCLIPref_ {
    sii_int fHeapSize;
    sii_bool fVerbose;
    sii_char *fInput;
    sii_bool fRunProfiler;
    /* debug  */
    sii_int fJsDumpAll;
    sii_int fJsDumpTree;
    sii_int fJsDumpByteCode;
    sii_int fJsDumpStack;
    sii_int fJsDumpHashDict;
    sii_int fJsDumpLayoutInfo;
    sii_int fJsDumpStatistics;
    sii_int fJsParseOnly;
    /* smjs compatibility */
    char *fFileList[256];    /* Ugh!: should avoid immediate value */
};
typedef struct jsFCLIPref_ jsFCLIPref;

/* CLI */

struct jsFCLI_ {
    void *fHeap;
    jsFCLIPref fPref;
    sii_bool fDone;
    sii_bool fQuitRequested;
};
typedef struct jsFCLI_ jsFCLI;

/* prototype */

#define JSCLI_Print(arg) sii_peer_debug_printf arg
#define JSCLI_PrintNB(arg) sii_peer_debug_printf_w arg
#define JSCLI_DP(arg) sii_peer_debug_printf arg

SII_END_C_LINKAGE

#endif
