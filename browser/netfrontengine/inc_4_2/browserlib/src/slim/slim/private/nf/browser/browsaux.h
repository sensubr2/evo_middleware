/*
	browsaux.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_AUX_H_PRIVATE
#define SLIM_NF_BROWSER_AUX_H_PRIVATE

SLIM_BEGIN_C_LINKAGE
	
#ifdef SLIM_CONFIG_DEBUG_PROGRESS_STATUS
#define TBrowserMain_SetFlag(self, flag) (self)->fFlag |= (flag);SLIM_FLAG_DP(("FLAG set : %#x now it is :%#x",flag,(self)->fFlag));
#define TBrowserMain_CheckFlag(self, flag) ((self)->fFlag & (flag))
#define TBrowserMain_ClearFlag(self, flag) (self)->fFlag &= ~(flag);SLIM_FLAG_DP(("FLAG cleared : %#x now it is :%#x: ",flag,(self)->fFlag));
#else
#define TBrowserMain_SetFlag(self, flag) ((self)->fFlag |= (flag))
#define TBrowserMain_CheckFlag(self, flag) ((self)->fFlag & (flag))
#define TBrowserMain_ClearFlag(self, flag) ((self)->fFlag &= ~(flag))

#endif /* SLIM_CONFIG_DEBUG_PROGRESS_STATUS*/

#define TBrowserMain_IsSafeProgress(self) TBrowserMain_CheckFlag((self), SLIM_BRMAIN_FLAG_SAFE_PROGRESS)
#define TBrowserMain_IsSafeRunning(self) TBrowserMain_CheckFlag((self), SLIM_BRMAIN_FLAG_SAFE_PROGRESS_RUNNING)
#define TBrowserMain_IsWakingUp(self) TBrowserMain_CheckFlag((self), SLIM_BRMAIN_FLAG_WAKING_UP)

SLIM_END_C_LINKAGE

#endif

