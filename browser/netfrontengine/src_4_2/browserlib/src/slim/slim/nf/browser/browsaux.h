/*
	browsaux.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_AUX_H
#define SLIM_NF_BROWSER_AUX_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

/*
 * BrowserMain
 */

#define SLIM_BRMAIN_FLAG_STOP	0x00000001
#define SLIM_BRMAIN_FLAG_SAFE_PROGRESS	0x00000002

#define SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC	0x00000004
#define SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE		0x00000008
#define SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS		0x00000010

#define SLIM_BRMAIN_FLAG_PROGRESS_RUNNING	0x00000020
#define SLIM_BRMAIN_FLAG_SAFE_PROGRESS_RUNNING	0x00000040

#define SLIM_BRMAIN_FLAG_WAKING_UP	0x00000080

#define SLIM_BRMAIN_MASK_MEMORYCRISIS (SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC|SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE|SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS)
#define SLIM_BRMAIN_MASK_RUNNING (SLIM_BRMAIN_FLAG_PROGRESS_RUNNING|SLIM_BRMAIN_FLAG_SAFE_PROGRESS_RUNNING)

typedef struct TBrowserMain_ TBrowserMain;
typedef void (*BrowserMain_RecoverMemoryProc)(TBrowserMain *self, slim_int in_flag);

/* returns sleep time; if sleep time is not 0, following progress is omitted. */
typedef slim_int (*BrowserMain_PreProgressProc)(TBrowserMain *self);
/* returns sleep time */
typedef slim_int (*BrowserMain_PostProgressProc)(TBrowserMain *self);

struct TBrowserMain_ {
	TBrowser *fBrowser;
	TDataArena *fArena;
	TBrowserTimerImpl *fTimerImpl;
	slim_int fFlag;
	TBrowserTimer fTimer;
	slim_pix fDefaultHandler;
	slim_opaque fUserData;
	BrowserMain_RecoverMemoryProc fRecoverMemory;
	BrowserMain_PreProgressProc fPreProgress;
	BrowserMain_PostProgressProc fPostProgress;
};

struct TBRCommandHandlerHolder_ {
	TBRCmdMatchParam fMatchParam;
	TBrowserCommandHandler *fCommandHandler;
};
typedef struct TBRCommandHandlerHolder_ TBRCommandHandlerHolder;

SLIM_END_C_LINKAGE
#endif
