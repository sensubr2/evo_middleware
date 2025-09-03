
/* HDI headers */
#include "type.h"			/* HDI standard types */
#include "hditype.h"		/* HDI_STATUS */

/* PI headers */
#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

/* Nexus headers */
#include "nexus_base.h"

/* Driver headers */
#include "ntimer.h"

#ifdef NEXUS_MODULE_SELF
#error Cant be in two modules at the same time
#endif
#define NEXUS_MODULE_NAME timer
#define NEXUS_MODULE_SELF g_timerModule

#include "diagout.h"

#ifdef _DEBUG
#define DBG_MSG_TIMER(X)		NEXUS_SHIM_MSG(X)
#define DBG_ERR_TIMER(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_TIMER(X)		NEXUS_SHIM_MSG(X)
#define DBG_ERR_TIMER(X)		NEXUS_SHIM_ERR(X)
#endif //_DEBUG


BDBG_MODULE(timer);

/****************************************************************************
	Defines
****************************************************************************/
#define MAX_TIMER_OBJECTS   128

/****************************************************************************
	Structure
****************************************************************************/
typedef struct NTIMER_P_TimerObject
{
    BLST_S_ENTRY(NTIMER_P_TimerObject) link;

	bool 		bEnabled;
	unsigned	msDelay;

    NEXUS_TimerHandle	hTimer;
	NTIMER_Callback 	callback;

	void	*context;
	int 	param;

} NTIMER_P_TimerObject;

/* Module Context */
typedef struct
{
    /* List of active timers */
    BLST_S_HEAD(NTIMER_TimerList, NTIMER_P_TimerObject) timerList;
    /* Pool of timers to grab from */
    BLST_S_HEAD(NTIMER_TimerPool, NTIMER_P_TimerObject) timerPool;

    /* Keep track of the pending timer */
	NTIMER_P_TimerObject pendingTimer;

    /* Array of timer objects. On init, we add these to the pool */
	NTIMER_P_TimerObject timerArray[MAX_TIMER_OBJECTS];

	BKNI_MutexHandle hTimerMutex;

} NTIMER_P_Context;

/****************************************************************************
	Static Function Prototypes
****************************************************************************/
static void NTIMER_P_Callback(void *context);

/****************************************************************************
	Static Variables
****************************************************************************/
static NTIMER_P_Context gContext;
static NTIMER_P_Context * gpContext = NULL;

NEXUS_ModuleHandle g_timerModule;

/****************************************************************************
****************************************************************************/

HDI_STATUS NTIMER_Init(void)
{
	int i;
    NEXUS_ModuleSettings	moduleSettings;
	NTIMER_TimerHandle 		hrimer;
	NEXUS_TimerHandle 		hTimer;

    if (gpContext == NULL)
	{
		DBG_MSG_TIMER((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Timer Init Context"));
        gpContext = &gContext;
        BKNI_Memset(gpContext, 0x00, sizeof(*gpContext));
    }
    NEXUS_Module_GetDefaultSettings(&moduleSettings);
    g_timerModule = NEXUS_Module_Create("timer", &moduleSettings);

	if (g_timerModule == NULL)
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Timer Module creation Failure"));
        return BERR_NOT_SUPPORTED;
    }

    /* Initialize our lists */
    BLST_S_INIT(&gpContext->timerPool);
    BLST_S_INIT(&gpContext->timerList);

    for (i = 0; i < MAX_TIMER_OBJECTS; i++)
	{
        BLST_S_INSERT_HEAD(&gpContext->timerPool, &gpContext->timerArray[i], link);
    }
    BKNI_CreateMutex(&gpContext->hTimerMutex);

    return OK;
}

void API_TIMER_CALLBACK(ULONG timer_id, TAG user_data)
{
	int caneltimerstatus = 0;
	NTIMER_P_TimerObject *pTimer 			= (NTIMER_P_TimerObject *)user_data;

	if ( NULL == pTimer )
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Arg Timer"));
		return;
	}
	//pTimer->bEnabled = false;

	BKNI_AcquireMutex(gpContext->hTimerMutex);
	/* Pull timer object off the list */
	BLST_S_REMOVE(&gpContext->timerList, pTimer, NTIMER_P_TimerObject, link);
	BKNI_ReleaseMutex(gpContext->hTimerMutex);

	if(pTimer->callback && pTimer->bEnabled)
	{
		pTimer->callback(pTimer->context, pTimer->param);
	}

	pTimer->bEnabled = false;

	caneltimerstatus = CancelAlarmWithUserData(timer_id);

	if ( OK != caneltimerstatus )
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Cancel Timer EC[%d]", caneltimerstatus));
	}

	BKNI_AcquireMutex(gpContext->hTimerMutex);
	BLST_S_INSERT_HEAD(&gpContext->timerPool, pTimer, link);
	BKNI_ReleaseMutex(gpContext->hTimerMutex);
}

/****************************************************************************
****************************************************************************/
NTIMER_TimerHandle NTIMER_ScheduleTimer(unsigned msDelay, NTIMER_Callback callback, void *context, int param)
{
	int						timerstatus	= NOT_OK;
    NTIMER_P_TimerObject	*pTimer		= NULL;

    BKNI_AcquireMutex(gpContext->hTimerMutex);

	if (BLST_S_EMPTY(&gpContext->timerPool))
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Timer Empty"));
        /* No available timers */
        goto errComplete;
    }

    pTimer = BLST_S_FIRST(&gpContext->timerPool);
    BLST_S_REMOVE_HEAD(&gpContext->timerPool, link);

	if(msDelay < 20)
	{
		msDelay = 20;
	}
    pTimer->callback	= callback;
    pTimer->context		= context;
    pTimer->param		= param;
    pTimer->msDelay		= msDelay;
	pTimer->hTimer		= NULL;

 	timerstatus = SetTimerCallbackWithUserData( msDelay,
			                                    pTimer,
			                                    API_TIMER_CALLBACK,
			                                    (ULONG *)&pTimer->hTimer);
    pTimer->bEnabled = true;

	if((timerstatus != OK) || (pTimer == NULL) || (pTimer->hTimer == NULL))
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "timerstatus %d, pTimer 0x%X, pTimer->hTimer 0x%X\n"
															,	timerstatus
															,	pTimer
															,	pTimer->hTimer));
	}

    if(pTimer->hTimer == NULL)
    {
        /* Can't schedule timer */
        BLST_S_INSERT_HEAD(&gpContext->timerPool, pTimer, link);
        pTimer = NULL;
        goto errComplete;
    }
    BLST_S_INSERT_HEAD(&gpContext->timerList, pTimer, link);

errComplete:
    BKNI_ReleaseMutex(gpContext->hTimerMutex);

    return pTimer;
}

/****************************************************************************
****************************************************************************/
void NTIMER_CancelTimer(NTIMER_TimerHandle hTimer)
{
	int 					caneltimerstatus	= 0;
    NTIMER_P_TimerObject * pTimer = (NTIMER_P_TimerObject *)hTimer;

	if ( NULL == pTimer )
	{
		DBG_ERR_TIMER((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Arg Timer"));
		return;
	}

    pTimer->bEnabled = false;
}

/****************************************************************************
****************************************************************************/
static void NTIMER_P_Callback(void *context)
{
    NTIMER_P_TimerObject * pTimer;

    pTimer = (NTIMER_P_TimerObject *)context;

    BKNI_AcquireMutex(gpContext->hTimerMutex);
    /* Pull timer object off the list */
    BLST_S_REMOVE(&gpContext->timerList, pTimer, NTIMER_P_TimerObject, link);
    BKNI_ReleaseMutex(gpContext->hTimerMutex);

    if(pTimer->bEnabled == true)
    {
        if (pTimer->callback)
        {
            pTimer->callback(pTimer->context, pTimer->param);
        }
    }

    BKNI_AcquireMutex(gpContext->hTimerMutex);
    BLST_S_INSERT_HEAD(&gpContext->timerPool, pTimer, link);
    BKNI_ReleaseMutex(gpContext->hTimerMutex);
}

