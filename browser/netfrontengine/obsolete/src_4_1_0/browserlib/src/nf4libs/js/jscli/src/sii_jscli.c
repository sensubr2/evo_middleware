/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/jscli.h>
#include <sii/jsexec.h>
#include <sii/js.h>
#include <sii/global.h>
#include <sii/job.h>
#include <sii/datetime.h>
#include <sii/peer_debug.h>
#include <sii/memory.h>
#include <sii/encode.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>

#include <glib.h>

static void
JSCLI_PrintVersion(void)
{
#ifdef SII_SVNVER
    JSCLI_DP(("! NetFront (jsshell) : $Revision: %s $", SII_T(SII_SVNVER)));
#else
    JSCLI_DP(("! NetFront (jsshell) : $Revision: %s $", SII_T(SII_SUBVERSION_REVISION)));
#endif
}

jsFCLI *
jsFCLI_New(void)
{
    jsFCLI *self;

    self = (jsFCLI *)sii_memory_alloc(sizeof(jsFCLI));
    if (!self){
        return sii_nil;
    }
    sii_memset(self, 0, sizeof(jsFCLI));
    return self;
}

void
jsFCLI_Delete(jsFCLI *self)
{
    sii_memory_free(self);
}

static void
jsFCLI_PrintUsage(void)
{
    printf("%% jsshell [options] [URL]\n");
    printf("    -h or --help : this message\n");
    printf("    -v or --verbose : verbose mode\n");
    printf("    -f filename: script filename\n");
    printf("    -p : run profiler\n");
    printf("    --js-dump-tree : dump syntax tree\n");
    printf("    --js-dump-bytecode : dump bytecode\n");
    printf("    --js-dump-stack : dump stack\n");
    printf("    --js-dump-hashdict : dump hashdict\n");
    printf("    --js-dump-kayoutinfo : dump layout info\n");
    printf("    --js-dump-all : dump all\n");
    printf("    --js-parse-only : parse only(no bytecode execution)\n");
}

void
jsFCLIPref_SetDefaults(jsFCLIPref *pref)
{
    pref->fVerbose = JSCLI_DEFAULT_VERBOSE;
    pref->fRunProfiler = sii_false;
    /* debug  */
    pref->fJsDumpAll = sii_false;
    pref->fJsDumpTree = sii_false;
    pref->fJsDumpByteCode = sii_false;
    pref->fJsDumpStack = sii_false;
    pref->fJsDumpHashDict = sii_false;
    pref->fJsDumpLayoutInfo = sii_false;
    pref->fJsDumpStatistics = sii_false;
    pref->fJsParseOnly = sii_false;
    /* input file */
    pref->fInput = sii_nil;
}

static int jscli_optind = 1;
static char *jscli_optarg = NULL;

enum {
    no_argument = 0,
    required_argument
};

struct jscli_option {
    char *fOptionString;
    int fArgumentType;
    int fUnused;
    char fOptionChar;
};

static sii_int
jsFCLI_GetOptionLong(int argc, char *argv[], char *in_dummy, struct jscli_option in_options[], int *out_index)
{
    static int cur = 1;
    sii_bool long_option;
    sii_int index, ret;

    if (cur + 1 > argc) {
        jscli_optind = argc;
        jscli_optarg = argv[jscli_optind];
        return -1;
    }

    if (argv[cur][0] == '-') {
        if (argv[cur][1] == '-') {
            long_option = sii_true;
        } else {
            long_option = sii_false;
        }
        index = 0;
        while (in_options[index].fOptionString != 0) {
            ret = 0;
            if (long_option) {
                char *option_str = in_options[index].fOptionString;
                if (strlen(option_str) != 0
                    && strncmp(option_str, &argv[cur][2], strlen(option_str)) == 0) {
                    /* matched */
                } else {
                    index++;
                    continue;
                }
            } else {
                if (in_options[index].fOptionChar == argv[cur][1]) {
                    if (argv[cur][2] != '\0') {
                        goto error_option;
                    }
                    /* matched */
                    ret = in_options[index].fOptionChar;
                } else {
                    index++;
                    continue;
                }
            }
            jscli_optind = cur;
            cur++;
            if (in_options[index].fArgumentType == required_argument) {
                if (cur + 1 > argc || argv[cur][0] == '-') {
                    jscli_optarg = 0;
                    return ':';
                }
                jscli_optarg = argv[cur];
                cur++;
            } else {
                jscli_optarg = 0;
            }
            if (in_options[index].fOptionChar != 0) {
                return in_options[index].fOptionChar;
            } else {
                *out_index = index;
            }
            return ret;
        }
        /* not found */
    error_option:
        jscli_optind = cur;
        jscli_optarg = argv[cur];
        return '?';
    } else {
        jscli_optind = cur;
        jscli_optarg = argv[cur];
        return -1;
    }
}

void
jsFCLI_SetConfigFromCommandLine(jsFCLI *self, int argc, char *argv[])
{
    jsFCLIPref *pref = &self->fPref;
    int result;
    int option_index = 0;
    sii_int filelist_index;

    static struct jscli_option long_options[] = {
        {"help", no_argument, 0, 'h'},              /* 0 */
        {"verbose", no_argument, 0, 'v'},           /* 1 */
        {"", required_argument, 0, 'f'},            /* 2 */
        /* debug options */
        {"js-dump-all", no_argument, 0, 0},         /* 3 */
        {"js-dump-tree", no_argument, 0, 0},        /* 4 */
        {"js-dump-bytecode", no_argument, 0, 0},    /* 5 */
        {"js-dump-stack", no_argument, 0, 0},       /* 6 */
        {"js-dump-hashdict", no_argument, 0, 0},    /* 7 */
        {"js-dump-layoutinfo", no_argument, 0, 0},  /* 8 */
        {"js-parse-only", no_argument, 0, 0},       /* 9 */
        {"js-dump-statistics", no_argument, 0, 0},  /* 10 */
        {"", no_argument, 0, 'p'},                  /* 11 */
        /* smjs compatibility */
        {0, 0, 0, 0}
    };

    filelist_index = 0;
    while ((result = jsFCLI_GetOptionLong(argc, argv, "hvf", long_options, &option_index)) != -1){
        switch (result){
        case 0:
            switch (option_index){
            case 3:                           /* dump-all */
                pref->fJsDumpAll = sii_true;
                break;
            case 4:                           /* dump-tree */
                pref->fJsDumpTree = sii_true;
                break;
            case 5:                           /* dump-bytecode */
                pref->fJsDumpByteCode = sii_true;
                break;
            case 6:                           /* dump-stack */
                pref->fJsDumpStack = sii_true;
                break;
            case 7:                           /* dump-hashdict */
                pref->fJsDumpHashDict = sii_true;
                break;
            case 8:                           /* dump-layoutinfo */
                pref->fJsDumpLayoutInfo = sii_true;
                break;
            case 9:                           /* parse-only */
                pref->fJsParseOnly = sii_true;
                break;
            case 10:                           /* dump-statistics */
                pref->fJsDumpStatistics = sii_true;
                break;
            default:
                break;
            }
            break;
        case 'v':                             /* verbose */
            pref->fVerbose = sii_true;
            break;
        case 'f':
            pref->fFileList[filelist_index++] = (char *)jscli_optarg;
            break;
        case 'p':
            pref->fRunProfiler = sii_true;
            break;
        case ':':
        case '?':
        case 'h':
        default:
            jsFCLI_PrintUsage();
            exit(-1);
            break;
        }
    }
    pref->fFileList[filelist_index] = sii_nil;
    for (;jscli_optind < argc; jscli_optind++){
        pref->fInput = (sii_char *)argv[jscli_optind];
    }
    if (filelist_index == 0 && !pref->fInput) {
        jsFCLI_PrintUsage();
        exit(-1);
    }
}

/*
   loop mode:
   - interactive mode = quit on user request
   - batch mode = if script-mode, quit on script end, otherwise end on done
*/

sii_bool
jsFCLI_IsDone(jsFCLI *self)
{
    return self->fDone;
}

sii_int
jsFCLI_Initialize(jsFCLI *self)
{
    JSCLI_PrintVersion();
    self->fQuitRequested = sii_false;
    return SII_E_OK;
}

void
jsFCLI_Finalize(jsFCLI *self)
{
    if (self->fHeap) {
        sii_memory_free(self->fHeap);
    }
}

static GMainLoop *gMainLoop;

sii_int
jsFCLI_Progress(jsFProcess *in_process, sii_opaque in_userdata)
{
    jsFCLI *self;

    self = (jsFCLI *)in_userdata;

    if (jsFCLI_IsDone(self)){
        goto quit_loop;
    }
    return FJob_POLL_CONTINUE;

quit_loop:
    g_main_loop_quit(gMainLoop);
    return FJob_POLL_DONE;
}

sii_int
jsFCLI_DumpDiffTime(jsFCLI *self)
{
    static sii_bool first_time = sii_true;
    static FDateTime prev_dt;
    FDateTime cur_dt;
    sii_int diff_msec;

    if (first_time){
        FDateTime_CurrentDateTime(&prev_dt);
        first_time = sii_false;
    }else{
        FDateTime_CurrentDateTime(&cur_dt);
        /*diff_msec = (cur_dt.fDay - prev_dt.fDay) * FDateTime_SECS_PER_DAY * FDateTime_MSECS_PER_SEC + (cur_dt.fMsec - prev_dt.fMsec);*/
        diff_msec = (cur_dt.fDay - prev_dt.fDay) * 86400 * 1000 + (cur_dt.fMsec - prev_dt.fMsec);
        JSCLI_Print(("diff = %d msec.", diff_msec));
        prev_dt = cur_dt;
    }
    return SII_E_OK;
}

static void
jsFCLI_JSPrint(sii_wchar *in_s, sii_int in_len, sii_bool in_newline)
{
    if (in_newline) {
        JSCLI_Print(("%.*w", in_len, in_s));
    } else {
        JSCLI_PrintNB(("%.*w", in_len, in_s));
    }
}

static sii_bool
jsFCLI_MakeProgramStringX(char *in_fname, FStringBuilder *in_sb)
{
    FILE *fp;
    sii_bool ok;
    sii_int src_buffer_size, dst_buffer_size, dst_chars, read_size, fp_ret;
    sii_char *src_buffer;
    sii_wchar *dst_buffer;
    FCodec codec;

    /* read file */
    fp = fopen(in_fname, "r");
    if (!fp) {
        JSCLI_DP(("jsshell: %s: cannot open file", in_fname));
        return sii_false;
    }
    fp_ret = fseek(fp, 0, SEEK_END); SII_ASSERT(fp_ret == 0);
    src_buffer_size = ftell(fp); SII_ASSERT(src_buffer_size >= 0);
    fp_ret = fseek(fp, 0, SEEK_SET); SII_ASSERT(fp_ret == 0);
    src_buffer = sii_memory_alloc(src_buffer_size); SII_ASSERT(src_buffer);
    read_size = fread(src_buffer, 1, src_buffer_size, fp); SII_ASSERT(read_size == src_buffer_size);
    fclose(fp);

    /* decode UTF-8 */
    ok = FCodec_Initialize(&codec, FCodec_CHARSET_UTF8); SII_ASSERT(ok);
    dst_buffer_size = (src_buffer_size / FCodec_MinBytesPerChar(&codec)) * sii_sizeof(sii_wchar);
    dst_buffer = sii_memory_alloc(dst_buffer_size); SII_ASSERT(dst_buffer);
    dst_chars = FCodec_Decode(&codec, src_buffer, src_buffer_size, dst_buffer, dst_buffer_size / sii_sizeof(sii_wchar), sii_nil, sii_nil);
    sii_memory_free(src_buffer);
    FCodec_Finalize(&codec);
    if (dst_chars < 0) {
        JSCLI_DP(("jsshell: %s: maybe corrupt file", in_fname));
        sii_memory_free(dst_buffer);
        return sii_false;
    }

    /* append source */
    ok = FStringBuilder_AppendSS(in_sb, dst_buffer, dst_chars); SII_ASSERT(ok);
    sii_memory_free(dst_buffer);
    return sii_true;
}

FString *
jsFCLI_MakeProgramString(jsFCLI *self)
{
    FStringBuilder sb;
    char **fn;

    if (!FStringBuilder_Initialize(&sb))
        return sii_nil;
    fn = &self->fPref.fFileList[0];
    while (*fn) {
        if (!jsFCLI_MakeProgramStringX(*fn, &sb))
            break;
        fn++;
    }
    if (self->fPref.fInput)
        jsFCLI_MakeProgramStringX(sii_reint_cast(char *, self->fPref.fInput), &sb);
    return FStringBuilder_ToString(&sb);
}

sii_int
jsFCLI_MainLoop(jsFCLI *self)
{
    sii_int exit_code;
    jsFParser_POLL ret;
    FString *src;
    jsFUniversalState us;
    jsFState *s;
    jsFCellLambda *lambda;
    jsFCellObject *function;
    jsFValue v_err, v_msg, v_name;
    sii_wchar *name, *msg;
    sii_int len_name, len_msg;

    /* No progress yet.
    gMainLoop = g_main_loop_new(NULL, TRUE);
    */
    jsFUniversalState_Initialize(&us);

    exit_code = 0;
    s = jsFState_New(&us);
    if (self->fPref.fRunProfiler) {
        jsFState_ProfilerStart(s);
    }
    jsFState_Prepare(s);
    jsFState_PreparePrintGlobalFunction(s, jsFCLI_JSPrint);
    jsFState_PrepareGCGlobalFunction(s);

    s->fProgram = jsFProgram_New(s, jsFExecContext_TYPE_PROGRAM);

    /* No progress yet.
    jsFProcess_SetDebuggerInterruptProc(jsproc, jsFCLI_Progress, (sii_opaque)self);
    */

    src = jsFCLI_MakeProgramString(self);
    jsFProgram_AppendText(s->fProgram, src);

    do {
        ret = jsFParser_Progress(s->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);
    switch (ret) {
    case jsFParser_POLL_DONE:
        break;
    case jsFParser_POLL_PARSER_ERROR:
        JSCLI_Print(("Parser rejected at line:%d, pos:%d.\n", jsFParser_GetLineNumber(s->fProgram->fParser) + 1, jsFParser_GetLinePos(s->fProgram->fParser) + 1));
        exit_code = 3;
        goto escape;
    case jsFParser_POLL_SCANNER_ERROR:
        JSCLI_Print(("Scanner rejected at line %d, pos:%d.\n", jsFParser_GetLineNumber(s->fProgram->fParser) + 1, jsFParser_GetLinePos(s->fProgram->fParser) + 1));
        exit_code = 3;
        goto escape;
    }

#ifdef SII_CONFIG_DEBUG
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpTree) {
        jsFSyntaxTree_DebugDump(jsFProgram_SyntaxTree(s->fProgram));
    }
#endif
    if (!jsFCodeGen_GenerateCode(&s->fProgram->fCodeGen)) {
        JSCLI_Print(("Codegen failed.\n"));
        goto escape;
    }
    lambda = s->fProgram->fCodeGen.fGeneratedLambda;

#ifdef SII_CONFIG_DEBUG
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpByteCode) {
        jsFCellLambda_DebugDumpCodeAll(lambda);
    }
#endif

    if (!self->fPref.fJsParseOnly) {
        if (self->fPref.fVerbose) {
            jsFCLI_DumpDiffTime(self);
        }
        function = jsFState_NewCellFunctionLambda(s, lambda, sii_nil);
        jsFState_PushObject(s, function);
        jsFState_PushNull(s);   /* this */
        jsFState_DoCall(s, 0, jsFExecContext_TYPE_PROGRAM);
        if (jsFState_VMExec(s) != jsFState_E_OK) {
            v_err = jsFState_StackGetAt(s, -1);
            if (jsFValue_IsObject(v_err)) {
                v_name = jsFCellObject_Get(jsFValue_GetObject(v_err), s, jsFState_StockIdentValue(s, SII_VCID_JSID_name));
                if (jsFValue_IsString(v_name)) {
                    name = jsFCellString_GetBuffer(jsFValue_GetString(v_name));
                    len_name = jsFCellString_Length(jsFValue_GetString(v_name));
                } else {
                    name = sii_const_cast(sii_wchar *, jsFCellObject_ObjectClass(jsFValue_GetObject(v_err))->fClassName);
                    len_name = sii_uc_strlen(name);
                }
                v_msg = jsFCellObject_Get(jsFValue_GetObject(v_err), s, jsFState_StockIdentValue(s, SII_VCID_JSID_message));
                if (jsFValue_IsString(v_msg)) {
                    msg = jsFCellString_GetBuffer(jsFValue_GetString(v_msg));
                    len_msg = jsFCellString_Length(jsFValue_GetString(v_msg));
                } else {
                    msg = sii_nil;
                    len_msg = 0;
                }
                JSCLI_Print(("jsshell: Unhandled exception (%.*w) %.*w", len_name, name, len_msg, msg));
            } else {
                JSCLI_Print(("jsshell: Unexpected error"));
            }
            exit_code = 3;
        }
        if (self->fPref.fVerbose) {
            jsFCLI_DumpDiffTime(self);
        }
        if (self->fPref.fRunProfiler) {
            jsFState_ProfilerPrintResult(s);
        }
        /* No progress yet.
           g_main_loop_run(gMainLoop);
        */
    }

#ifdef SII_CONFIG_DEBUG
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpLayoutInfo) {
        jsFLayoutInfoBag_DebugDumpTree(&jsFState_GlobalState(s)->fLayoutInfoTable);
    }
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpStack) {
        SII_DP(("--- Stack dump -------------------------"));
        jsFState_DebugDumpStack(s);
        SII_DP(("----------------------------------------"));
    }
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpHashDict) {
        jsFFixedStringHashDict_Info(&jsFState_GlobalState(s)->fFixedStringHashDict);
    }
#endif

#ifdef SII_JS_USE_STATISTICS
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpStatistics) {
        SII_DP(("--- Number of cells ---------------------"));
        SII_DP(("  Cell:                %9d", jsFState_GlobalState(s)->fDebugNCell));
        SII_DP(("  CellNumberDouble:    %9d", jsFState_GlobalState(s)->fDebugNCellNumberDouble));
        SII_DP(("  CellString:          %9d", jsFState_GlobalState(s)->fDebugNCellString));
        SII_DP(("  CellStringObject:    %9d", jsFState_GlobalState(s)->fDebugNCellStringObject));
        SII_DP(("  CellArrayObject:     %9d", jsFState_GlobalState(s)->fDebugNCellArrayObject));
        SII_DP(("  CellLocal:           %9d", jsFState_GlobalState(s)->fDebugNCellLocal));
        SII_DP(("--- Number of executed steps ------------"));
        SII_DP(("  lambda:              %9d", s->fDebugNLambdaExecSteps));
        SII_DP(("  progressive:         %9d", s->fDebugNProgressiveExecSteps));
        SII_DP(("--- Number of function calls ------------"));
        SII_DP(("  lambda:              %9d", s->fDebugNLambdaCall));
        SII_DP(("  native:              %9d", s->fDebugNNativeCall));
        SII_DP(("  progressive:         %9d", s->fDebugNProgressiveCall));
        SII_DP(("-----------------------------------------"));
    }
    if (self->fPref.fJsDumpAll || self->fPref.fJsDumpStatistics) {
        jsFStatistics *stat = &s->fStatistics;
        jsFStatisticsPropertyAccessFrom *paf = &stat->fPropertyAccessFrom;
        sii_int total;
        printf("--- Statistics --------------------------\n");
        total = stat->fPropertyCacheNHits + stat->fPropertyCacheNNotExistingMisses + stat->fPropertyCacheNObsoleteMisses;
        printf("Property Cache: %d / %d", stat->fPropertyCacheNHits, total);
        if (total != 0)
            printf("  ( %d %% )", stat->fPropertyCacheNHits * 100 / total);
        printf("\n");
        printf("Property Access From: PP %d, GP %d, PPK %d, PPKN %d, GPK %d, GPKT %d, ++* %d, ++*K %d, --* %d, --*K %d, *++ %d, *++K %d, *-- %d, *--K %d\n", paf->fPutProp - paf->fPutPropN, paf->fGetProp - paf->fGetPropN, paf->fPutPropK, paf->fPutPropKNoPop, paf->fGetPropK, paf->fGetPropKAsThis, paf->fPreIncProp, paf->fPreIncPropK, paf->fPreDecProp, paf->fPreDecPropK, paf->fPostIncProp, paf->fPostIncPropK, paf->fPostDecProp, paf->fPostDecPropK);
        printf("-----------------------------------------\n");
    }
#endif

escape:
    /* No progress yet.
    g_main_loop_unref(gMainLoop);
    */
    jsFProgram_Delete(s->fProgram);

    jsFState_Delete(s);

    jsFUniversalState_Finalize(&us);
    return exit_code;
}

static void
jsFCLI_SignalHandler(int signal)
{
    switch (signal) {
    case SIGSEGV:
        JSCLI_DP(("\n!!! Got SIGSEGV !!!\n"));
        break;
    case SIGABRT:
        JSCLI_DP(("\n!!! Got SIGABRT !!!\n"));
        break;
    case SIGTERM:
        JSCLI_DP(("\n!!! Got SIGTERM !!!\n"));
        break;
    default:
        JSCLI_DP(("\n!!! Got Signal (no.%d) !!!\n", signal));
        break;
    }

    exit(-1);
}

int
main(int argc, char *argv[])
{
    sii_int ret;
    jsFCLI *self;

    signal(SIGSEGV, jsFCLI_SignalHandler);
    signal(SIGABRT, jsFCLI_SignalHandler);
    signal(SIGTERM, jsFCLI_SignalHandler);

    sii_package_all_initialize();
    self = jsFCLI_New();
    if (!self) {
        JSCLI_DP(("!!! no enough heap memory"));
        return -1;
    }
    ret = jsFCLI_Initialize(self);
    if (ret != SII_E_OK)
        return -1;
    jsFCLI_SetConfigFromCommandLine(self, argc, argv);
    ret = jsFCLI_MainLoop(self);
    jsFCLI_Finalize(self);
    jsFCLI_Delete(self);
    sii_package_all_finalize();
    return ret;
}
