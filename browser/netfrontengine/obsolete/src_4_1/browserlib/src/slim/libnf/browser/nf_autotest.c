/*
	nf_autotest.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/nf/browser/autotest.h>

enum {
  NF_AUTOTEST_NOTHING = 0,
  NF_AUTOTEST_START = 1,
  NF_AUTOTEST_WAIT = 2
};


#define TBrowserTest_TestCommandHandler(self) (&((self)->fTestCommandHandler))
#define TBrowserTest_TestCommandHandlerClass(self) (&((self)->fTestCommandHandlerClass))
#define TBrowserTest_Browser(self) ((self)->fBrowserMain->fBrowser)
#define TBrowserTestCommandHandler_GetBrowserTest(self) ((TBrowserTest*)((self)->fUserData))


static void TBrowserTest_DoWait(TBrowserTest *self);
static void TBrowserTest_Restart(TBrowserTest *self);

static void TBrowserTest_DoTest(TBrowserTest *self);
static void TBrowserTest_PostDocDone(TBrowserTest *self);
static slim_bool TBrowserTest_IsStart(TBrowserTest *self);
static void TBrowserTest_SetLocation(TBrowserTest *self, slim_char *in_url);


static slim_int
TBrowserTest_IgnoreCommandProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	/* ignore  */
	TBrowserReply reply;
	TBrowserReply_Initialize(&reply, in_cmd);
	TBrowser_ReplyToCommand(in_cmdhdler->fBrowserMain->fBrowser, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);
	return SLIM_E_OK;
}

static slim_int
TBrowserTest_NotifyPaneStateProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	TString url;
	slim_char *s;
	slim_int err;
	TBrowserTest *self = (TBrowserTest*)in_cmdhdler->fUserData;
	TBrowserReply reply;
	TBrowserReply_Initialize(&reply, in_cmd);
	TBrowser *brw = in_cmdhdler->fBrowserMain->fBrowser;

	err = TBrowser_PaneMakeURLReadableString(brw, TBrowserWindow_RootPane(self->fBrowserWindow), LangSetInfo_GetArchCharSet(brw->fPref.fArchLangset), brw->fPref.fUseID, &url);
	if (url){
		s = TString_Lock(url);
		SLIM_DP(("[%d:%s]", self->fCounter, s));
		TString_Unlock(url);
		TString_Delete(url);
	}
	TBrowser_ReplyToCommand(brw, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);
	return SLIM_E_OK;
}

static slim_int
TBrowserTest_IgnoreOpenWindowProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	TBrowserReply reply;
	TBrowserReply_Initialize(&reply, in_cmd);
	out_reply->uOpenWindow.fTargetPane = slim_nil;
	out_reply->uOpenWindow.fDoRequestContent = slim_false;
	TBrowser_ReplyToCommand(in_cmdhdler->fBrowserMain->fBrowser, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);
	return SLIM_E_OK;
}

static slim_int
TBrowserTest_IgnoreCloseWindowProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	TBrowserReply reply;
	TBrowserReply_Initialize(&reply, in_cmd);
	out_reply->uCloseWindow.fClosed = slim_false;
	TBrowser_ReplyToCommand(in_cmdhdler->fBrowserMain->fBrowser, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);
	return SLIM_E_OK;
}

static slim_int
TBrowserTest_DecorateQuerySetlocationProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	slim_int result;
	TBrowserTest *self = TBrowserTestCommandHandler_GetBrowserTest(in_cmdhdler);
	TBrowserCommandHandler *org_command_handler = self->fOriginalCommandHandler;
	TBrowserReply reply;
	TBrowserReply_Initialize(&reply, in_cmd);
	
	if(org_command_handler->fClass->fQuerySetLocation){
		result = org_command_handler->fClass->fQuerySetLocation(org_command_handler, in_cmd, out_reply);
		return result;
	}
	TBrowser_ReplyToCommand(in_cmdhdler->fBrowserMain->fBrowser, in_cmd, &reply);
	TBrowserReply_Finalize(&reply);
	return SLIM_E_OK;
}

static slim_int
TBrowserTest_DecorateNotifyWindowStateProc(TBrowserCommandHandler *in_cmdhdler, TBrowserCommand* in_cmd, TBrowserReply* out_reply)
{
	slim_int result;
	TBrowserTest *self = TBrowserTestCommandHandler_GetBrowserTest(in_cmdhdler);
	TBrowserCommandHandler *org_command_handler = self->fOriginalCommandHandler;

	result = SLIM_E_OK;
	if(org_command_handler->fClass->fNotifyWindowState){
		result = org_command_handler->fClass->fNotifyWindowState(org_command_handler, in_cmd);
	}
	switch(in_cmd->u.WindowState.fState){
	case SLIM_BROWSER_WINSTATE_DOCSTART:
		if(TBrowserTest_IsStart(self))
			TBrowserTest_Restart(self);
		break;
	case SLIM_BROWSER_WINSTATE_DOCDONE:
		self->fRemoveTimer(self);
		if(TBrowserTest_IsStart(self))
			TBrowserTest_DoWait(self);
		break;
	}
	return result;
}



static void
TBrowsetTest_TestCommandHandlerClassInitialize(TBrowserCommandHandlerClass *in_class)
{
	BrowserCommandHandler_Initialize(in_class);
	in_class->fQuerySetLocation = TBrowserTest_DecorateQuerySetlocationProc;
	in_class->fQueryViewerWindowSetLocation = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryViewerWindowRequestInclusion = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryHistoryBackForw = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryCookieDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryRedirectDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryPostDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryAuthDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryServerCertConfirmDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryClientCertSelectDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryJSAlertDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryJSConfirmDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryJSPromptDialog = TBrowserTest_IgnoreCommandProc;
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	in_class->fQueryWMLSAlertDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryWMLSConfirmDialog = TBrowserTest_IgnoreCommandProc;
	in_class->fQueryWMLSPromptDialog = TBrowserTest_IgnoreCommandProc;
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	in_class->fQueryOpenWindow = TBrowserTest_IgnoreOpenWindowProc;
	in_class->fQueryCloseWindow = TBrowserTest_IgnoreCloseWindowProc;
	in_class->fQueryStartPlugin = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyHelperTypeAvail = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyHelperDone = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyStreamState = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyContentState = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyPaneState = TBrowserTest_NotifyPaneStateProc;
	in_class->fNotifyWindowState = TBrowserTest_DecorateNotifyWindowStateProc;
	in_class->fNotifyContentError = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyXMLSAXError = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyWMLError = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyError = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyInputFormatError = TBrowserTest_IgnoreCommandProc;
	in_class->fNotifyBrowserFocus = TBrowserTest_IgnoreCommandProc;
	in_class->fHandleOEM = TBrowserTest_IgnoreCommandProc;
}


void
TBrowserTest_Initialize(TBrowserTest *self, TBrowserTest_SetTimerProc in_set_timer_proc, TBrowserTest_RemoveTimerProc in_remove_timer_proc, TBrowserMain *in_main, slim_opaque in_user_data,  slim_int in_waittime, slim_int in_timeout, TBrowserWindow *in_window)
{
	self->fFlag = NF_AUTOTEST_NOTHING;
	self->fURLOfs = 0;
	self->fCounter = 0;
	self->fBrowserMain = in_main;
	self->fUserData = in_user_data;
	self->fAutoConnectTimeout = in_timeout;
	self->fAutoConnectWaitTime = in_waittime;
	self->fURLSrcType = NF_AUTOTEST_US_YAHOO_RANDOM_LINK;
	self->fBrowserWindow = in_window;
	self->fSetTimer = in_set_timer_proc;
	self->fRemoveTimer = in_remove_timer_proc;
	TBrowsetTest_TestCommandHandlerClassInitialize(TBrowserTest_TestCommandHandlerClass(self));
	TBrowserCommandHandler_Init(TBrowserTest_TestCommandHandler(self), TBrowserTest_TestCommandHandlerClass(self), (slim_opaque)self);

}

void
TBrowserTest_Start(TBrowserTest *self)
{
	self->fOriginalCommandHandler = TBrowserMain_SetCommandHandler(self->fBrowserMain, TBrowserTest_TestCommandHandler(self));
	
	self->fFlag = NF_AUTOTEST_START | NF_AUTOTEST_WAIT;
	TBrowserTest_DoTest(self);
	TBrowserMain_WakeUp(self->fBrowserMain);
}

void
TBrowserTest_Stop(TBrowserTest *self)
{
	self->fRemoveTimer(self);
	self->fRemoveTimer(self);
	self->fFlag = NF_AUTOTEST_NOTHING;
	TBrowserMain_SetCommandHandler(self->fBrowserMain, self->fOriginalCommandHandler);
}

static void
TBrowserTest_DoWait(TBrowserTest *self)
{
	self->fFlag |= NF_AUTOTEST_WAIT;
	self->fSetTimer(self, self->fAutoConnectWaitTime);
	SLIM_DP(("do wait, timeout=%d, %d", self->fAutoConnectWaitTime, slimGetTickCount()));
}


static void
TBrowserTest_Restart(TBrowserTest *self){
	if (self->fFlag & NF_AUTOTEST_WAIT) {
		self->fFlag |= NF_AUTOTEST_START;
		self->fFlag &= ~NF_AUTOTEST_WAIT;
	}
}
static void
TBrowserTest_DoTest(TBrowserTest *self)
{
	self->fFlag &= ~NF_AUTOTEST_WAIT;

	/* ugh! if use multiwindow, delete here! */

	switch(self->fURLSrcType){
	      case NF_AUTOTEST_US_YAHOO_RANDOM_LINK:
			TBrowserTest_SetLocation(self, SLIM_T("http://random.yahoo.com/bin/ryl"));
			break;
	      case NF_AUTOTEST_JP_YAHOO_RANDOM_LINK:
			TBrowserTest_SetLocation(self, SLIM_T("http://www.yahoo.co.jp/bin/ryl"));		
			break;
	      case NF_AUTOTEST_URL_LIST_FILE:
			SLIM_ASSERT_MSG(slim_false, "Unsupport url list file");
			break;
	}
}

static void
TBrowserTest_PostDocDone(TBrowserTest *self)
{
	TBrowser_WindowAbort(TBrowserTest_Browser(self), self->fBrowserWindow);
	if(self->fBrowserWindow)
		TBrowser_PostWindowState(TBrowserTest_Browser(self), self->fBrowserWindow->fAWSWindow, SLIM_BROWSER_WINSTATE_DOCDONE);
	TBrowserMain_WakeUp(self->fBrowserMain);
}
static slim_bool
TBrowserTest_IsStart(TBrowserTest *self)
{
	return (self->fFlag & NF_AUTOTEST_START);
}
slim_int
TBrowserTest_CounterNum(TBrowserTest *self)
{
	return self->fCounter;
}
static void
TBrowserTest_SetLocation(TBrowserTest *self,  slim_char *in_url)
{
	TBrowser_WindowSetLocation(TBrowserTest_Browser(self), self->fBrowserWindow, (slim_char *)in_url, SLIM_CONTENT_BY_USER);
	self->fSetTimer(self, self->fTimeout);
	self->fCounter++;
}



static void
TBrowserTest_OnTimerTimeout(TBrowserTest *self)
{
	SLIM_DP(("on timer timeout"));
	self->fRemoveTimer(self);
	if(TBrowserTest_IsStart(self)){
		TBrowserTest_PostDocDone(self);
	}
}

static void
TBrowserTest_OnTimerWait(TBrowserTest *self)
{
	SLIM_DP(("on timer wait, %d", slimGetTickCount()));
	self->fRemoveTimer(self);
	TBrowserMain_WakeUp(self->fBrowserMain);
	TBrowserTest_DoTest(self);
}


void
TBrowserTest_OnTimer(TBrowserTest *self)
{
	if(self->fFlag & NF_AUTOTEST_WAIT)
		TBrowserTest_OnTimerWait(self);
	else
		TBrowserTest_OnTimerTimeout(self);
}
