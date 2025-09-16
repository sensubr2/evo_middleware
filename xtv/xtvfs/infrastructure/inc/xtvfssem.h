/* XtvfsSem.h */
#include "xtvporting.h"

#define XtvfsSemDefine(name,index) static void *s_Semaphore##name[index]
#define XtvfsSemReset(name,index) s_Semaphore##name[index] = 0


/* XtvfsSemInit usage note: protect the creation call by static flag, so in case of XTVFS re-init
    (not reset) the semaphore will not be created over and over again */
#define XtvfsSemInit(name,index) 	if(X_NDS_OS_STATUS_OK != X_NDS_OS_CreateSemaphore(&s_Semaphore##name[index], 1)) {  \
		XDBG_Printf("\n !!! XtvfsSemInit:X_NDS_OS_CreateSemaphore(s_Semaphore" #name"[%d]) failed !!!\n",index); }

#define XtvfsSemLock(name,index) 	{/* XDBG_Printf(s_Semaphore" #name"[%d] Try Lock\n",index); */  X_NDS_OS_RequestSemaphore(s_Semaphore##name[index]); /*XDBG_Printf(s_Semaphore" #name"[%d] Locked\n",index);*/}
#define XtvfsSemUnlock(name,index) 	{    X_NDS_OS_ReleaseSemaphore(s_Semaphore##name[index]);/* XDBG_Printf(s_Semaphore" #name"[%d] Unlocked\n",index);*/}


