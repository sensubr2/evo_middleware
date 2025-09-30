/*
	nf_browser_aux.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

/*
 * BrowserMain
 */

struct TBRMainHandleCmdArg {
	TBrowserCommand *fCommand;
	slim_int fError;
};

enum {
	SLIM_BRMAIN_FOREACH_HANDLE_CMD,
	SLIM_BRMAIN_FOREACH_FIND_HNDL,
	SLIM_BRMAIN_FOREACH_FIND_PRM,
	SLIM_BRMAIN_FOREACH_TIDY,
	SLIM_BRMAIN_FOREACHs
};

static slim_pix
TBrowserMain_ForeachRemoveCommandHandler(TBrowserMain *self, slim_int in_type, slim_opaque in_arg, TBrowserCommandHandler **out_handler)
{
	slim_pix cur, next, root;

	root = slim_pix_nil;
	cur = TDataArena_FirstChild(self->fArena, self->fDefaultHandler);
	while(!root){
		if(!cur){
			/* default handler should be removed at the last */
			root = self->fDefaultHandler;
			cur = root;
		}
		next = TDataArena_NextItem(self->fArena, cur);
		TDataArena_RemoveItem(self->fArena, cur);
		cur = next;
	}
	return slim_pix_nil;
}

static slim_pix
TBrowserMain_ForeachCommandHandler(TBrowserMain *self, slim_int in_type, slim_opaque in_arg, TBrowserCommandHandler **out_handler)
{
	TBRCommandHandlerHolder *holder, *default_holder;
	slim_pix found;
	TBrowserCommandHandler *handler = slim_nil;
	TDataArenaVisit visit;

	if(in_type == SLIM_BRMAIN_FOREACH_TIDY){
		return TBrowserMain_ForeachRemoveCommandHandler(self, in_type, in_arg, out_handler);
	}

	found = slim_pix_nil;
	default_holder = slim_nil;
	TDataArena_BeginVisit(self->fArena, self->fDefaultHandler, &visit);
	holder = TDataArena_VisitFirstChild(self->fArena, &visit);
	while(!default_holder){
		if(!holder){
			/* default handler should be visited at the last */
			default_holder = TDataArena_VisitAt(self->fArena, self->fDefaultHandler, &visit);
			holder = default_holder;
		}
		handler = holder->fCommandHandler;

		switch(in_type){
		case SLIM_BRMAIN_FOREACH_FIND_HNDL:
			if(handler == (TBrowserCommandHandler *)in_arg)
				found = visit.fIndex;
			break;
		case SLIM_BRMAIN_FOREACH_FIND_PRM:
		{
			TBRCmdMatchParam *arg = (TBRCmdMatchParam *)in_arg;
			if(TBRCmdMatchParam_Equal(&holder->fMatchParam, arg))
				found = visit.fIndex;
			break;
		}
		case SLIM_BRMAIN_FOREACH_HANDLE_CMD:
		{
			struct TBRMainHandleCmdArg *arg = (struct TBRMainHandleCmdArg *)in_arg;
			if(!TBrowserCommand_IsMatched(arg->fCommand, &holder->fMatchParam))
				break;
			if(!handler)
				break;
			arg->fError = TBrowserCommandHandler_HandleCommand(handler, arg->fCommand);
			if(TBrowserCommand_IsTidied(arg->fCommand)){
				found = visit.fIndex;
			}
			break;
		}
		default:
			break;
		}

		if(found)
			break;
		holder = TDataArena_VisitNext(self->fArena, &visit);
	}
	TDataArena_EndVisit(self->fArena, &visit);

	if(out_handler)
		*out_handler = handler;
	return found;
}

static slim_int
TBrowserMain_HandleCommand(TBrowserMain *self)
{
	struct TBRMainHandleCmdArg arg;

	while(TBrowser_CommandNum(self->fBrowser) > 0){
		arg.fCommand = TBrowser_CommandFetch(self->fBrowser, 0);
		SLIM_ASSERT(arg.fCommand != slim_nil);
		if(!arg.fCommand){
			return 0;
		}

		if(arg.fCommand->fCommandID == SLIM_BRCOMMAND_NOTIFY_ERROR){
			switch(arg.fCommand->u.Error.fErrorCode){
			case SLIM_BROWSER_ERROR_NOMEMORY:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_GENERIC);
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_IMAGE:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_IMAGE);
				break;
			case SLIM_BROWSER_ERROR_NOMEMORY_AWS:
				TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_MEMORYCRISIS_AWS);
				break;
			}
		}

		arg.fError = SLIM_E_OK;
		TBrowserMain_ForeachCommandHandler(
			self, SLIM_BRMAIN_FOREACH_HANDLE_CMD, (slim_opaque)&arg, slim_nil);
	
		SLIM_ASSERT(TBrowserCommand_IsTidied(arg.fCommand));
		if(!TBrowserCommand_IsTidied(arg.fCommand)){
			TBrowserCommand_Abort(arg.fCommand);
			TBrowserCommand_Finalize(arg.fCommand);
		}
		
		if(arg.fError == SLIM_E_WOULDBLOCK)
			return 0;
		if(arg.fError == SLIM_E_IOSLEEP)
			return SLIM_INT_MAX;
	}
	return 0;
}

#define TBrowserMain_RecoverMemory(self,flag) ((self)->fRecoverMemory ? (*(self)->fRecoverMemory)((self),(flag)) : (void)0)
#define TBrowserMain_PreProgress(self) ((self)->fPreProgress ? (*(self)->fPreProgress)((self)) : 0)
#define TBrowserMain_PostProgress(self) ((self)->fPostProgress ? (*(self)->fPostProgress)((self)) : SLIM_INT_MAX)

static slim_int
TBrowserMain_Progress(TBrowserMain *self)
{
	slim_int min_sleep, sleep;

	if(TBrowserMain_IsRunning(self)){
		 /* reentry */
		SLIM_DP(("Reenter to Progress"));
		return SLIM_INT_MAX;
	}

	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);

	SLIM_LOG_FUNCENTER(TBrowserMain, Progress, self, (""));
	/* memory crisis */
	if (TBrowserMain_IsMemoryCrisis(self) && 
	    TBrowser_NumOfProgressingWindows(self->fBrowser) == 0) {
		TBrowserMain_RecoverMemory(self, self->fFlag & SLIM_BRMAIN_MASK_MEMORYCRISIS);
		TBrowserMain_ClearFlag(self, SLIM_BRMAIN_MASK_MEMORYCRISIS);
	}

	min_sleep = SLIM_INT_MAX;
	if(TBrowser_CommandNum(self->fBrowser) > 0){
		/* dispatch commands */
		SLIM_LOG_FUNCENTER(TBrowserMain, HandleCommand, self, (""));
		min_sleep = TBrowserMain_HandleCommand(self);
		SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	} else {
		/* progress */
		SLIM_LOG_FUNCENTER(TBrowserMain, PreProgress, self, (""));
		sleep = TBrowserMain_PreProgress(self);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
		if(sleep == 0){
			min_sleep = TBrowser_AllProgress(self->fBrowser);
			SLIM_LOG_FUNCENTER(TBrowserMain, PostProgress, self, (""));
			sleep = TBrowserMain_PostProgress(self);
			SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
		}
		min_sleep = SLIM_MIN(min_sleep, sleep);
	}

	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_PROGRESS_RUNNING);
	return min_sleep;
}

static slim_int
TBrowserMain_SafeProgress(TBrowserMain *self)
{
	slim_int min_sleep;

	if(TBrowserMain_IsSafeRunning(self)){
		 /* reentry */
		SLIM_DP(("Reenter to SafeProgress"));
		return SLIM_INT_MAX;
	}

	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_SAFE_PROGRESS_RUNNING);
	
	min_sleep = TBrowser_AllSafeProgress(self->fBrowser);

	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_SAFE_PROGRESS_RUNNING);
	return min_sleep;
}

static void TBrowserMain_OnTimer(slim_opaque in_arg);

static slim_bool
TBrowserMain_KillTimer(TBrowserMain *self)
{
	slim_bool ok;
	SLIM_ASSERT(self->fTimerImpl != slim_nil);
	SLIM_ASSERT(self->fTimerImpl->fKillTimer != slim_nil);
	if(!self->fTimer)
		return slim_false;
	ok = (*self->fTimerImpl->fKillTimer)(self->fTimerImpl, self->fTimer);
	self->fTimer = slim_nil;
	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_WAKING_UP);
	return ok;
}

static slim_bool
TBrowserMain_SetTimer(TBrowserMain *self, slim_int in_time)
{
	SLIM_ASSERT(self->fTimerImpl != slim_nil);
	SLIM_ASSERT(self->fTimerImpl->fSetTimer != slim_nil);
	
	if(self->fTimer)
		TBrowserMain_KillTimer(self);
	self->fTimer = (*self->fTimerImpl->fSetTimer)(self->fTimerImpl, in_time, TBrowserMain_OnTimer, (slim_opaque)self);
	return (self->fTimer != slim_nil);
}

static void
TBrowserMain_OnTimer(slim_opaque in_arg)
{
	TBrowserMain *self = (TBrowserMain *)in_arg;
	slim_int min_sleep;

	TBrowserMain_KillTimer(self);

	if(TBrowserMain_IsStopped(self))
		return;

	if(TBrowserMain_IsSafeProgress(self))
		min_sleep = TBrowserMain_SafeProgress(self);
	else
		min_sleep = TBrowserMain_Progress(self);
		
	if(min_sleep == SLIM_INT_MAX)
		return;

	if(self->fTimer){
		/* must be waked up */
		SLIM_ASSERT(TBrowserMain_IsWakingUp(self));
		return;
	}

	TBrowserMain_SetTimer(self, min_sleep); /* Ugh!: handle error */
}

static void
BrowserMain_WakeUp(slim_opaque in_arg)
{
	TBrowserMain *self = (TBrowserMain *)in_arg;
	TBrowserMain_WakeUp(self);
}

/* API */

SLIM_API slim_bool
TBrowserMain_IsMemoryCrisis(TBrowserMain *self)
{
	return TBrowserMain_CheckFlag(self, SLIM_BRMAIN_MASK_MEMORYCRISIS);
}

SLIM_API slim_bool
TBrowserMain_IsStopped(TBrowserMain *self)
{
	return TBrowserMain_CheckFlag(self, SLIM_BRMAIN_FLAG_STOP);
}

SLIM_API slim_bool
TBrowserMain_IsRunning(TBrowserMain *self)
{
	return TBrowserMain_CheckFlag(self, SLIM_BRMAIN_MASK_RUNNING);
}

SLIM_API void
TBrowserMain_SwitchToLimitedProcess(TBrowserMain *self)
{
	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_SAFE_PROGRESS);
}

SLIM_API void
TBrowserMain_SwitchToNormalProcess(TBrowserMain *self)
{
	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_SAFE_PROGRESS);
}

SLIM_API slim_bool
TBrowserMain_WakeUp(TBrowserMain *self)
{
	if(TBrowserMain_IsStopped(self)){
		SLIM_ASSERT(self->fTimer == slim_nil);
		return slim_true;
	}

	if(TBrowserMain_IsWakingUp(self)){
		SLIM_ASSERT(self->fTimer != slim_nil);
		return slim_true;
	}

	if(!TBrowserMain_SetTimer(self, 0))
		return slim_false;

	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_WAKING_UP);
	return slim_true;
}

SLIM_API slim_bool
TBrowserMain_Run(TBrowserMain *self)
{
	TBrowserMain_ClearFlag(self, SLIM_BRMAIN_FLAG_STOP);
	return TBrowserMain_WakeUp(self);
}

SLIM_API void
TBrowserMain_Stop(TBrowserMain *self)
{
	TBrowserMain_KillTimer(self);
	TBrowserMain_SetFlag(self, SLIM_BRMAIN_FLAG_STOP);
}

SLIM_API BrowserMain_RecoverMemoryProc
TBrowserMain_SetRecoverMemoryProc(TBrowserMain *self, BrowserMain_RecoverMemoryProc in_proc)
{
	BrowserMain_RecoverMemoryProc prev_proc;
	prev_proc = self->fRecoverMemory;
	self->fRecoverMemory = in_proc;
	return prev_proc;
}

SLIM_API BrowserMain_PreProgressProc
TBrowserMain_SetPreProgressProc(TBrowserMain *self, BrowserMain_PreProgressProc in_proc)
{
	BrowserMain_PreProgressProc prev_proc;
	prev_proc = self->fPreProgress;
	self->fPreProgress = in_proc;
	return prev_proc;
}

SLIM_API BrowserMain_PostProgressProc
TBrowserMain_SetPostProgressProc(TBrowserMain *self, BrowserMain_PostProgressProc in_proc)
{
	BrowserMain_PostProgressProc prev_proc;
	prev_proc = self->fPostProgress;
	self->fPostProgress = in_proc;
	return prev_proc;
}

SLIM_API slim_bool
TBrowserMain_AddCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_handler, TBRCmdMatchParam *in_param, TBrowserCommandHandler **out_handler)
{
	slim_pix pix;
	TBrowserCommandHandler *handler;
	TBRCommandHandlerHolder *holder;

	if(!in_param || TBRCmdMatchParam_Type(in_param) == SLIM_BRCMD_MATCH_ANY || !in_handler){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	pix = TBrowserMain_ForeachCommandHandler(self, SLIM_BRMAIN_FOREACH_FIND_PRM, (slim_opaque)in_param, &handler);
	if(pix){
		/* replace */
	}else{
		handler = slim_nil;
		pix = TDataArena_NewItem(self->fArena, sizeof(*holder));
		if(!pix)
			return slim_false;
	}
	holder = TDataArena_LocateItem(self->fArena, pix);
	holder->fMatchParam = *in_param;
	holder->fCommandHandler = in_handler;
	TDataArena_UnlocateItem(self->fArena, pix);

	TDataArena_ChainChildFirst(self->fArena, self->fDefaultHandler, pix);
	if(out_handler)
		*out_handler = handler;
	return slim_true;
}

SLIM_API TBrowserCommandHandler*
TBrowserMain_SetDefaultCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_new_handler)
{
	TBrowserCommandHandler *prev;
	TBRCommandHandlerHolder *holder;

	holder = TDataArena_LocateItem(self->fArena, self->fDefaultHandler);
	prev = holder->fCommandHandler;
	holder->fCommandHandler = in_new_handler;
	TDataArena_UnlocateItem(self->fArena, self->fDefaultHandler);

	return prev;
}

SLIM_API slim_bool
TBrowserMain_RemoveCommandHandler(TBrowserMain *self, TBrowserCommandHandler *in_handler)
{
	slim_pix pix;
	slim_bool found;

	if(!in_handler){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	found = slim_false;
	for(;;){
		pix = TBrowserMain_ForeachCommandHandler(self, SLIM_BRMAIN_FOREACH_FIND_HNDL, (slim_opaque)in_handler, slim_nil);

		if(!pix)
			break;
		found = slim_true;
		if(pix == self->fDefaultHandler){
			TBrowserMain_SetDefaultCommandHandler(self, slim_nil);
		}else{
			TDataArena_RemoveItem(self->fArena, pix);
		}
	}
	return found;
}

SLIM_API slim_bool
TBrowserMain_RemoveCommandHandlerByParam(TBrowserMain *self, TBRCmdMatchParam *in_param, TBrowserCommandHandler **out_handler)
{
	slim_pix pix;
	TBrowserCommandHandler *handler;

	if(!in_param || TBRCmdMatchParam_Type(in_param) == SLIM_BRCMD_MATCH_ANY){
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	
	pix = TBrowserMain_ForeachCommandHandler(self, SLIM_BRMAIN_FOREACH_FIND_PRM, (slim_opaque)in_param, &handler);
	if(!pix){
		handler = slim_nil;
	}

	if(out_handler)
		*out_handler = handler;
	return (pix != slim_pix_nil);
}

SLIM_API slim_bool
TBrowserMain_Initialize(TBrowserMain *self, TBrowser *in_browser, TBrowserTimerImpl *in_timerimpl, slim_opaque in_user_data)
{
	TBRCommandHandlerHolder *holder;
	self->fFlag = SLIM_BRMAIN_FLAG_STOP;
	self->fUserData = in_user_data;
	self->fBrowser = in_browser;
	self->fArena = &in_browser->fDataArena;
	self->fTimerImpl = in_timerimpl;
	self->fTimer = slim_nil;

	self->fRecoverMemory = slim_nil;
	self->fPreProgress = slim_nil;
	self->fPostProgress = slim_nil;

	self->fDefaultHandler = TDataArena_NewItem(self->fArena, sizeof(*holder));
	if(!self->fDefaultHandler)
		return slim_false;
	holder = TDataArena_LocateItem(self->fArena, self->fDefaultHandler);
	TBRCmdMatchParam_InitAny(&holder->fMatchParam);
	holder->fCommandHandler = slim_nil;
	TDataArena_UnlocateItem(self->fArena, self->fDefaultHandler);

	TBrowser_SetWakeUpCallback(in_browser, BrowserMain_WakeUp, (slim_opaque)self);
	return slim_true;
}

SLIM_API void
TBrowserMain_Finalize(TBrowserMain *self)
{
	TBrowserMain_KillTimer(self);
	TBrowserMain_ForeachCommandHandler(self, SLIM_BRMAIN_FOREACH_TIDY, slim_nil, slim_nil);
}
