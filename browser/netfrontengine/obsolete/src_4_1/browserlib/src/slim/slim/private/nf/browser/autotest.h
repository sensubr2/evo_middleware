/*
	nf3_browser_test.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_BROWSER_TEST_H_PRIVATE
#define SLIM_BROWSER_TEST_H_PRIVATE

#include "slim/slim.h"
#include "slim/libnf.h"


enum {
	NF_AUTOTEST_US_YAHOO_RANDOM_LINK,
	NF_AUTOTEST_JP_YAHOO_RANDOM_LINK,
	NF_AUTOTEST_URL_LIST_FILE
};

typedef struct TBrowserTest_ TBrowserTest;
typedef slim_bool (*TBrowserTest_SetTimerProc)(TBrowserTest *self, slim_int in_timeout);
typedef void (*TBrowserTest_RemoveTimerProc)(TBrowserTest *self);


struct TBrowserTest_{
	slim_int fCounter;

	slim_int fFlag;
	slim_int fURLOfs;
	slim_int fTimeout;
	slim_int fAutoConnectWaitTime;
	slim_int fAutoConnectTimeout;
	slim_int fURLSrcType;

	TBrowserTest_SetTimerProc fSetTimer;
	TBrowserTest_RemoveTimerProc fRemoveTimer;
	
	TBrowserMain *fBrowserMain;
	TBrowserCommandHandler *fOriginalCommandHandler;
	TBrowserCommandHandler fTestCommandHandler;
	TBrowserCommandHandlerClass fTestCommandHandlerClass;
	TBrowserWindow *fBrowserWindow;
	slim_opaque fUserData;
};


#define TBrowserTest_SetTimeout(self, val)  ((self)->fAutoConnectTimeout = (val))
#define TBrowserTest_SetConnectWaitTime(self, val)  ((self)->fAutoConnectWaitTime = (val))

void TBrowserTest_Initialize(TBrowserTest *self, TBrowserTest_SetTimerProc in_set_timer_proc, TBrowserTest_RemoveTimerProc in_remove_timer_proc, TBrowserMain *in_main, slim_opaque in_user_data,  slim_int in_waittime, slim_int in_timeout, TBrowserWindow *in_window);
void TBrowserTest_Start(TBrowserTest *self);
void TBrowserTest_Stop(TBrowserTest *self);


slim_int TBrowserTest_CounterNum(TBrowserTest *self);
void TBrowserTest_OnTimer(TBrowserTest *self);


#endif

