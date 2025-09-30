/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifdef SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64

#include <stdio.h>
#include <windows.h>
#include <crtdbg.h>
#include <dbghelp.h>

#define WIN32_STACKTRACE_CPUTYPE IMAGE_FILE_MACHINE_I386
#define WIN32_STACKTRACE_SYMINFOBUFSIZE (sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR))

/* disable global optimization */
#pragma optimize ( "g", off )
#pragma warning ( push )
#pragma warning ( disable : 4748 )

static int
win32_memdbg_get_stacktrace(int in_n, PDWORD64 out_trace)
{
    int i;
    HANDLE process;
    HANDLE thread;
    CONTEXT context;
    STACKFRAME64 frame;

    process = GetCurrentProcess();
    thread = GetCurrentThread();

    /* http://msdn.microsoft.com/en-us/library/ms679284(VS.85).aspx */
    ZeroMemory(&context, sizeof(CONTEXT));

    /* http://msdn.microsoft.com/en-us/library/ms680591(VS.85).aspx */
    RtlCaptureContext(&context);

    /* http://msdn.microsoft.com/en-us/library/ms680646(VS.85).aspx */
    ZeroMemory(&frame, sizeof(STACKFRAME64));
    /* x86 */
    frame.AddrPC.Offset = context.Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context.Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = context.Esp;
    frame.AddrStack.Mode = AddrModeFlat;

    /* Skip the current frame */
    StackWalk64(WIN32_STACKTRACE_CPUTYPE, process, thread, &frame, &context, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL);

    for (i = 0; i < in_n; i++) {
        /* http://msdn.microsoft.com/en-us/library/ms680650(VS.85).aspx */
        if (!StackWalk64(WIN32_STACKTRACE_CPUTYPE, process, thread, &frame, &context, NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL)) {
            break;
        }
        out_trace[i] = frame.AddrPC.Offset;
    }
    
    return i;
}

#pragma warning ( pop )
#pragma optimize ( "g", on )

#if 1 /* Following function will be removed before finishing to implement JSGC */
BOOL
win32_memdbg_check_ignorenames(int in_n, PDWORD64 in_trace)
{
    static LPSTR gIgnoreNames[] = {
        "sii_idl_alloc",
        "nivFCSSDictionary_CollectStyle",
        "nivFCSSDictionary_LookupStyle",
        "nivFAttrMap_AddLast",
        "nivFTagNameNodeListMap_Insert",
        "nivFTagNameNodeListMap_Initialize",
        "nivFNodeList_TraverseNextNode",
        "nivFHTMLDocument_New",
        "nivFHTMLImageElement_New",
        "nivFHTMLUseMapManagerMap_GetManagerBS",
        "nivFCSSSimpleSelector_New",
        "nivFCSSConditionString_New",
        "nivFCSSStyleSheet__setText",
        "nivFHTMLParser_DocumentWrite",
        "nivFHTMLDocumentOpenContext_Progress",
    };
#define NUM_IGNORES (sizeof(gIgnoreNames)/sizeof(char *))
    static DWORD64 gCachedAddr[100];
    static int gCaches;

    int i, j;
    HANDLE process;
    BYTE symbol_buf[WIN32_STACKTRACE_SYMINFOBUFSIZE];
    PSYMBOL_INFO symbol;
    DWORD symopt;
    DWORD64 displacement64;
    BOOL result = FALSE;

    for (i = 0; i < in_n; i++) {
        for (j = 0; j < gCaches; j++) {
            if (in_trace[i] == gCachedAddr[j]) {
                return TRUE;
            }
        }
    }

    process = GetCurrentProcess();

    /* http://msdn.microsoft.com/en-us/library/ms680686(VS.85).aspx */
    symbol = (PSYMBOL_INFO)symbol_buf;
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    symbol->MaxNameLen = MAX_SYM_NAME;

    /*
     * http://msdn.microsoft.com/en-us/library/ms681337(VS.85).aspx
     * http://msdn.microsoft.com/en-us/library/ms681366(VS.85).aspx
     */
    symopt = SymGetOptions();
    SymSetOptions(symopt | SYMOPT_LOAD_LINES);

    /* http://msdn.microsoft.com/en-us/library/ms681351(VS.85).aspx */
    SymInitialize(process, NULL, TRUE);

    for (i = 0; i < in_n; i++) {
        if (!SymFromAddr(process, in_trace[i], &displacement64, symbol)) {
            continue;
        }
        for (j = 0; j < NUM_IGNORES; j++) {
            if (strcmp(symbol->Name, gIgnoreNames[j]) == 0) {
                if (gCaches < 100) {
                    gCachedAddr[gCaches++] = in_trace[i];
                }
                result = TRUE;
                goto end;
            }
        }
    }

end:
    /* http://msdn.microsoft.com/en-us/library/ms680696(VS.85).aspx */
    SymCleanup(process);
    return result;
}
#endif

static void
win32_memdbg_dump_stacktrace(int in_n, PDWORD64 in_trace)
{
    int i;
    HANDLE process;
    BYTE symbol_buf[WIN32_STACKTRACE_SYMINFOBUFSIZE];
    PSYMBOL_INFO symbol;
    IMAGEHLP_LINE64 line;
    DWORD symopt;
    DWORD64 displacement64;
    DWORD displacement;

    process = GetCurrentProcess();

    /* http://msdn.microsoft.com/en-us/library/ms680686(VS.85).aspx */
    symbol = (PSYMBOL_INFO)symbol_buf;
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    symbol->MaxNameLen = MAX_SYM_NAME;

    /* http://msdn.microsoft.com/en-us/library/ms680190(VS.85).aspx */
    line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

    /*
     * http://msdn.microsoft.com/en-us/library/ms681337(VS.85).aspx
     * http://msdn.microsoft.com/en-us/library/ms681366(VS.85).aspx
     */
    symopt = SymGetOptions();
    SymSetOptions(symopt | SYMOPT_LOAD_LINES);

    /* http://msdn.microsoft.com/en-us/library/ms681351(VS.85).aspx */
    SymInitialize(process, NULL, TRUE);

    for (i = 0; i < in_n; i++) {
        /*
         * http://msdn.microsoft.com/en-us/library/ms681323(VS.85).aspx
         * http://msdn.microsoft.com/en-us/library/ms681330(VS.85).aspx
         */
        if (!SymFromAddr(process, in_trace[i], &displacement64, symbol)) {
            /*_RTP1(_CRT_ERROR, "\t0x%08x\n", in_trace[i]);*/
            break;
        } else if (SymGetLineFromAddr64(process, in_trace[i], &displacement, &line)) {
            printf("\t%s(%lu) : %s\n", line.FileName, line.LineNumber, symbol->Name);
        } else {
            /*_RPT1(_CRT_ERROR, "\t?(?) : %s\n", symbol->Name);*/
            break;
        }
    }

    /* http://msdn.microsoft.com/en-us/library/ms680696(VS.85).aspx */
    SymCleanup(process);
}

#define WIN32_MEMDBG_STACKTRACEBUFSIZE (100)

typedef struct FWin32MemoryInfo FWin32MemoryInfo;
struct FWin32MemoryInfo {
    FWin32MemoryInfo *fPrev;
    FWin32MemoryInfo *fNext;
    void *fAddr;
    int fStackTraceLen;
    DWORD64 fStackTrace[1]; /* variable length */
};

static FWin32MemoryInfo *gMemoryInfoHead = NULL;

static void
win32_memdbg_chain_info(FWin32MemoryInfo *in_info)
{
    if (gMemoryInfoHead == NULL) {
        in_info->fPrev = in_info;
        in_info->fNext = in_info;
        gMemoryInfoHead = in_info;
    } else {
        in_info->fPrev = gMemoryInfoHead->fPrev;
        in_info->fNext = gMemoryInfoHead;
        gMemoryInfoHead->fPrev->fNext = in_info;
        gMemoryInfoHead->fPrev = in_info;
        gMemoryInfoHead = in_info;
    }
}

static void
win32_memdbg_unchain_info(FWin32MemoryInfo *in_info)
{
    in_info->fPrev->fNext = in_info->fNext;
    in_info->fNext->fPrev = in_info->fPrev;

    if (gMemoryInfoHead == in_info) {
        gMemoryInfoHead = in_info->fNext;
        if (gMemoryInfoHead == in_info) {
            gMemoryInfoHead = NULL;
        }
    }
}

static FWin32MemoryInfo *
win32_memdbg_find_info(void *in_addr)
{
    FWin32MemoryInfo *info;
    
    if (gMemoryInfoHead == NULL) {
        return NULL;
    }
    
    info = gMemoryInfoHead;
    do {
        if (info->fAddr == in_addr) {
            return info;
        }
        info = info->fNext;
    } while (info != gMemoryInfoHead);
    
    return NULL;
}

void
win32_memdbg_save_stacktrace(void *in_addr)
{
    DWORD64 trace[WIN32_MEMDBG_STACKTRACEBUFSIZE];
    int n;
    FWin32MemoryInfo *info;

    n = win32_memdbg_get_stacktrace(WIN32_MEMDBG_STACKTRACEBUFSIZE, trace);
    _ASSERT(n > 0);

    info = (FWin32MemoryInfo *)malloc(sizeof(FWin32MemoryInfo) + sizeof(DWORD64) * (n - 1));
    _ASSERT(info != NULL);

    info->fAddr = in_addr;
    info->fStackTraceLen = n;
    memcpy(&info->fStackTrace, trace, sizeof(DWORD64) * n);
    win32_memdbg_chain_info(info);
}

void
win32_memdbg_notify_free(void *in_addr)
{
    FWin32MemoryInfo *info;
    DWORD64 trace[WIN32_MEMDBG_STACKTRACEBUFSIZE];
    int n;

    info = win32_memdbg_find_info(in_addr);
    if (info != NULL) {
        win32_memdbg_unchain_info(info);
        free(info);
        return;
    }

    n = win32_memdbg_get_stacktrace(WIN32_MEMDBG_STACKTRACEBUFSIZE, trace);
    _ASSERT(n > 0);
    printf("---- Freed invalid memory block ----\n");
    printf("Address: %p\n", in_addr);
    win32_memdbg_dump_stacktrace(n, trace);
}

void
win32_memdbg_dump_leaks(int in_level)
{
    FWin32MemoryInfo *info;
    int n, m;

    if (gMemoryInfoHead == NULL) {
        return;
    }

    if (in_level <= 0) {
        goto end;
    }

    printf("---- Memory Leaks ----\n");

    n = m = 0;
    info = gMemoryInfoHead;
    do {
        m++;
        if (!win32_memdbg_check_ignorenames(info->fStackTraceLen, info->fStackTrace)) {
            if (in_level >= 2) {
                printf("Address: %p\n", info->fAddr);
                win32_memdbg_dump_stacktrace(info->fStackTraceLen, info->fStackTrace);
            }
            n++;
        }
        info = info->fNext;
    } while (info != gMemoryInfoHead);

    printf("%d(%d) memory leaks have been detected\n", n, m);

end:
    for (;;) {
        info = gMemoryInfoHead;
        if (info == NULL) {
            break;
        }
        win32_memdbg_unchain_info(info);
        free(info);
    }
}

#endif /* SII_WIN32_CONFIG_DEBUG_USE_STACKWALK64 */
