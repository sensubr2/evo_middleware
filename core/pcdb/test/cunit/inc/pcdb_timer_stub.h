#ifndef _PCDB_TIMER_STUB_H_
#define _PCDB_TIMER_STUB_H_

#include "xporting.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "Xtvser_common.h"
#include "pcdb.h"
#include "stdio.h"

#define PCDB_TIMER_TASK_NAME	"PCDB_TIMER_TASK"
#define PCDB_TIMER_TASK_PRIORITY 	           (99)

#define PCDB_TIMER_TASK_STACK_SIZE   	     (4048)

#define PCDB_TIMER_MESSAGE_QUEUE_SIZE          (30)
#define PCDB_TIMER_TASK_MSG_SIZE       sizeof(XMSG)     



struct _PCDB_TimerStubST;

typedef XSTATUS (*PCDB_TIMER_STUB_CLBK) (struct _PCDB_TimerStubST *pTimer);

struct _PCDB_TimerStubST	{
    XULONG                  StartTime;
    XULONG                  milli;
    void*                   userdata;        
    PCDB_TIMER_STUB_CLBK    timer_proc_clbk;
	XBOOL                   bIsSsnUsed;
	XBOOL                   bTimerRunning;
};

typedef struct _PCDB_TimerStubST PCDB_TimerStubST;

XSTATUS PCDB_Timer_Stub_INIT(void);

PUBFUNC XSTATUS PCDB_Timer_Stub_SetTimer(PCDB_TimerStubST);



#endif /*_PCDB_TIMER_STUB_H_*/
