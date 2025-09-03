/***************************************************************************
 *     Copyright (c) 2004-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bkni_ucos.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/M3_NDS_HDI4/1 $
 * $brcm_Date: 5/8/09 9:17a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/ucos/bkni_ucos.c $
 * 
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/1   5/8/09 9:17a agadre
 * CSP228725: Use the task manager to get the task priority. Include the
 * correct header file.
 * 
 * cnovak_NDS_HDI4_M3/3   2/3/09 5:47p cnovak
 * CSP205862: Comment out BDBG messages in bkni_ucos_p_TaskShim as this
 * function may get called before BDBG init.
 * 
 * cnovak_NDS_HDI4_M3/2   7/29/08 10:17a cnovak
 * CSP174702: In AddTask, register the callback pointer before call the OS
 * to add the task, not after. This allows the OS to task switch
 * immediately.
 * 
 * cnovak_NDS_HDI4_M3/1   7/14/08 3:15p cnovak
 * CSP174702: Porting to 7325.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/8   10/16/07 12:55p agadre
 * PR12841: CSP116641
 * 
 * The  BKNI_CreateQ function takes a 32 bit unsigned integer argument for
 * the Queue depth where as the uCOS specific OSQCreate only takes a
 * byte. So return an error if the requested Q depth exceeds 0xff.
 * 
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/7   10/12/07 3:05p agadre
 * PR12841: CSP116641
 * Reverts the change to suppress the check in version 6 until we get
 * updated front end drivers that restrict Q depth to 255.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/6   10/12/07 1:43p agadre
 * PR12841: CSP116641
 * 
 * The  BKNI_CreateQ function takes a 32 bit unsigned integer argument for
 * the Queue depth where as the uCOS specific OSQCreate only takes a
 * byte. So return an error if the requested Q depth exceeds 0xff.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/5   10/12/06 2:11p cnovak
 * PR12841: In _p_TaskShim, use OSGetTaskID() instead of
 * OSCurrentTaskPrio().
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/4   10/5/06 5:17p cnovak
 * PR12841: BKNI_AddTask now calls OSAddTask instead of OSTaskCreate. Also
 * calls baltask_GetTaskPriority to map an enumerated number into a real
 * task priority.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/3   8/17/06 4:36p cnovak
 * PR12841: Remove unused BKNI_SendQFixedSize. Optimize BKNI_Send/ReceiveQ
 * to do 32-bit copies if possible.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/2   7/31/06 5:59p cnovak
 * PR12841: Remove unnecessary additional ucos code. Removed excess BDBG
 * messages. Remove BDBG message from AddTask - it's called before OS
 * starts and we can't do that with Task Mode drivers.
 * 
 * Hydra_Software_Devel/Platform_Software_Devel/1   7/26/06 9:35a cnovak
 * PR12841: Merge all non-compliant KNI functions into this module.
 * 
 * Hydra_Software_Devel/17   10/31/05 1:54p fassl
 * PR17749: Removing customer-specific changes.
 * 
 * Hydra_Software_Devel/16   10/21/05 12:59p fassl
 * PR17749: Added BKNI_GetCsCounter to access critical section counter.
 * 
 * Hydra_Software_Devel/15   10/5/05 11:22a songw
 * PR 12841: Added counter for malloc and free for debugging purpose
 * Moved STATISTICS out to bkni_ucos.h
 * 
 * Hydra_Software_Devel/14   9/16/05 3:11p cnovak
 * PR 15265: Remove customer-specific code.
 * 
 * Hydra_Software_Devel/13   6/15/05 6:54p cnovak
 * PR 12841: In SetEvent, don't let event count exceed 1. Add ERR print to
 * SendQ.
 * 
 * Hydra_Software_Devel/12   5/10/05 4:37p fassl
 * PR 15265: Map BKNI_Printf to Customer printf routine.
 * 
 * Hydra_Software_Devel/11   3/30/05 10:30a cnovak
 * PR 12841: Made task stack allocation a bit more clear.
 * 
 * Hydra_Software_Devel/10   3/18/05 4:14p cnovak
 * PR 12841: In AddTask, printf priority number of a task that fails to
 * get added.
 * 
 * Hydra_Software_Devel/9   2/10/05 2:31p cnovak
 * PR 12841: Fix Mutex implementation.
 * 
 * Hydra_Software_Devel/8   2/4/05 6:24p cnovak
 * PR 12841: WaitForEvent was not honoring an infinite timeout -- tasks
 * were waking up every 10ms. WaitForEvent now expects BKNI_INFINITE for
 * infinite timeout, and return immediately with status if timeout is 0.
 * 
 * Hydra_Software_Devel/7   2/1/05 2:54p cnovak
 * PR 12841: Fix the CriticalSection code to operate within the confines
 * of our version of the uC/OS kernel.
 * 
 * Hydra_Software_Devel/6   12/29/04 2:53p cnovak
 * PR 12841: Many changes to adhere more closely with PI conventions.
 * Moved context structures from header file to here. Fixed timeout error
 * return on WaitForEvent and AcquireMutex.
 * 
 * Hydra_Software_Devel/5   12/6/04 1:36p cnovak
 * PR 12841: Events now use OS semaphores instead of mboxes. Added minor
 * statistics counting.
 * 
 * Hydra_Software_Devel/4   10/19/04 2:54p cnovak
 * PR12841: Fix compiler warnings. Changes for consistency.
 * 
 * Hydra_Software_Devel/3   10/13/04 1:08p cnovak
 * PR12841: Turned off excessive debug statement in WaitForEvent.
 * 
 * Hydra_Software_Devel/2   10/12/04 7:31p cnovak
 * PR12841: Modified AddTask to call the uCos function that allows us to
 * supply a task parameter. Replaced debug print macros with magnum
 * macros. Corrected tab inconsistencies.
 * 
 * Hydra_Software_Devel/1   10/4/04 2:15p cnovak
 * PR12841: Initial Revision.
 * 
 ***************************************************************************/

/****************************************************************************
****************************************************************************/
/*
    NOTE: 
    The compliant implementation of the Magnum KNI interface is in bkni.c. 

    All functions in this file are non-compliant with the API standard.
    They still carry the BKNI_ name until they can be renamed and the
    associated code can be updated.
    
    DO NOT IMPLEMENT ANY MORE NON-COMPLIANT KNI FUNCTIONS. Additional O/S
    support should be considered OS or platform specific.
*/
/****************************************************************************
****************************************************************************/

#include "type.h"
#include "ucos.h"
#include "ucosdrv.h"
#include "ucospriv.h"
#include "mips.h"

#include "bstd.h"
#include "berr.h"
#include "bkni_ucos.h"
#include "bkni.h"

#include "ucos_cfg.h"

#include "bcmtaskpriority.h"

BDBG_MODULE(kni);

/* I hate doing this, but it fixes the build warning until we get the
   header files straightened out
*/
#ifdef __MON_STACK_USAGE__
extern unsigned char *task_stack_tbl[];
#endif

////extern STATISTICS gStatistics;

/***************************************************************************
Summary:
    Semaphore Information Structure
****************************************************************************/
typedef struct BKNI_SemObject
{
    uint32_t   ulSemaphoreId;    /* Task Id/Handle */
    void      *pvPrivateInfo;    /* Extra Info associated with Task function */
    uint32_t   ulInitCount;      /* Initial Count for the Semaphore */
    uint32_t   ulLastCount;      /* Last Count for the Semaphore */
    uint32_t   ulFlags;          /* Flags associated with Semaphore */
} BKNI_SemObject;

/***************************************************************************
Summary:
    Message Queue Information Structure
****************************************************************************/
typedef struct BKNI_QObject
{
    uint32_t   ulQId;            /* Q Id/Handle */
    void       *pvQMem;           /* Info regarding to the memory that passing message */
    void       *pvPrivateInfo;   /* Extra Info associated with Q */
    uint32_t   ulLastCount;      /* Number of message entries in the Q */
    uint32_t   ulFlags;          /* Flags associated with Q */
} BKNI_QObject;

/***************************************************************************
Summary:
    Task Information Structure
****************************************************************************/
typedef struct BKNI_TaskObj
{
    uint32_t          task_id;
    BKNI_TaskFunction task_fn;
    void              *task_param;
    ULONG             *stack;
    uint32_t          stack_size;
    uint32_t          priority;
    uint32_t          flags;
} BKNI_TaskObj;

/****************************************************************************
    Defines
****************************************************************************/
#define    UCOS_TASK_STACKSIZE_C (2048 * sizeof(ULONG))

#define MSEC2TICKS(msec)        ((msec+9)/10)

typedef void (* UCOS_TaskFunction )(void *pv_param);

/****************************************************************************
    Static variables
****************************************************************************/
static bool bModuleInit = false;
static BKNI_TaskObj * aTaskObjectList[BCMTaskMgr_MAX_TASKS];

/****************************************************************************
    NDS requires that we use OSAddTask instead of OSTaskCreate. OSAddTask
    doesn't allow us to pass in any user-defined parameters, so we must use
    a shim in order to store user-defined params and pass them back to the
    originator. 
****************************************************************************/
static void 
bkni_ucos_p_TaskShim(BKNI_TaskHandle task_handle)
{
    unsigned uTaskPrio;
    BKNI_TaskObj * bkni_task_handle;

    /* Get the current task ID (priority) and use it to find our task object */
    uTaskPrio = OSGetTaskID();
    if (uTaskPrio >= BCMTaskMgr_MAX_TASKS) {
        BKNI_Printf("Invalid task [%d]!!\n", uTaskPrio);
        BKNI_Fail();
        return;
    }

    bkni_task_handle = aTaskObjectList[uTaskPrio];

    if (!bkni_task_handle) {
        BKNI_Printf("Invalid task called [%d]!!\n", uTaskPrio);
        BKNI_Fail();
        return;
    }

    //BDBG_MSG(("bkni_ucos_p_TaskShim: task handle %x", (int)bkni_task_handle));

    if (((unsigned long)bkni_task_handle->task_fn & 0xe0000000) != 0x80000000) {
        BKNI_Printf("trying to execute task at 0x%.8lx\n", (unsigned long)bkni_task_handle->task_fn);
        BKNI_Fail();
    }

    /* Call the original task */
    (*bkni_task_handle->task_fn )(bkni_task_handle, bkni_task_handle->task_param);

    BKNI_Printf("Task terminated!!\n");
    BKNI_Fail();

    return;
}

/****************************************************************************
    BKNI_AddTask() - Create an OS Task and assigne the ucos_priority

    AddTask will get called before the OS is started, which means we haven't 
    called BDBG_Init. We haven't called BDBG_Init because it tries to create 
    a mutex, which you can't do until the OS is started. 

    The point is, don't use BDBG statements in AddTask!!
****************************************************************************/
BERR_Code 
BKNI_AddTask(BKNI_TaskHandle *bkni_task_handle,
             BKNI_TaskFunction task_fn,
             uint32_t ucos_task_priority,
             void *task_param)
{
    int    ucos_status ;
    ULONG *p_task_stack ;
    BKNI_TaskObj *bkni_task_obj ;

    /* Initialize our local task list to 0 */
    if (bModuleInit == false) {
        BKNI_Memset(aTaskObjectList, 0x00, sizeof(aTaskObjectList));
        bModuleInit = true;
    }

    if(!bkni_task_handle) {
        BKNI_Printf("BKNI_AddTask: NULL task handle pointer\n");
        return BERR_INVALID_PARAMETER;
    }

    if (NULL == task_fn) {
        BKNI_Printf("BKNI_AddTask: NULL task function\n");
        return BERR_INVALID_PARAMETER ;
    }

    /* We will really get a task priority band number which we will convert to a real
       task priority */
    if (BCMTaskMgr_GetTaskPriority(ucos_task_priority, &ucos_task_priority) != BERR_SUCCESS) {
        BDBG_ERR(("Unable to map task %d", ucos_task_priority));
        return BERR_INVALID_PARAMETER;
    }

    if (ucos_task_priority >= BCMTaskMgr_MAX_TASKS) {
        BKNI_Printf("BKNI_AddTask: priority 0x%.8lx invalid\n", ucos_task_priority) ;
        return BERR_INVALID_PARAMETER ;
    }
    /* allocate the task object and stack */
    bkni_task_obj = (BKNI_TaskObj *)BKNI_Malloc(sizeof(*bkni_task_obj) + UCOS_TASK_STACKSIZE_C) ;
    if (NULL == bkni_task_obj) {
        BKNI_Printf("BKNI_AddTask: failed to allocate task memory\n");
        bkni_task_handle = NULL;
        return BERR_OUT_OF_SYSTEM_MEMORY;
    }

    p_task_stack = (ULONG *)((char *)bkni_task_obj + sizeof(*bkni_task_obj));

    #if 0
        BKNI_Printf("BKNI_AddTask: task=0x%x, stack=0x%x\n",
            (int)bkni_task_obj, (int)p_task_stack);
    #endif

    /* define task handle */
    bkni_task_obj->task_id = ucos_task_priority ;    /* in uC/OS, task ID = task priority */
    bkni_task_obj->task_fn = task_fn ;
    bkni_task_obj->task_param = task_param ;
    bkni_task_obj->stack = p_task_stack ;
    bkni_task_obj->priority = ucos_task_priority ;
    bkni_task_obj->stack_size = UCOS_TASK_STACKSIZE_C ;
    bkni_task_obj->flags = 0 ;

#ifdef __MON_STACK_USAGE__
    BKNI_Memset( ( char * )p_task_stack, 0x55, UCOS_TASK_STACKSIZE_C ) ;
    task_stack_tbl[ ucos_task_priority ] = ( char * )p_task_stack ;
#endif

    /* NDS wants us to call OSAddTask, not OSTaskCreate. OSAddTask doesn't
       let us pass in a user-defined parameter, so we'll need to store the
       parameter and pass it in from our shim
    */

    /* If we're adding a higher priority task, it's going to run immediately.
       Setup our task pointer before calling uCOS to add the task. If we
       fail, we'll clear this out.
    */    
    aTaskObjectList[ucos_task_priority] = bkni_task_obj;
    
    ucos_status = OSAddTask((UCOS_TaskFunction)&bkni_ucos_p_TaskShim,
                            ucos_task_priority,
                            (ULONG *)p_task_stack,
                            UCOS_TASK_STACKSIZE_C);

    if (OS_PRIO_EXIST == ucos_status) {
        aTaskObjectList[ucos_task_priority] = NULL;
        BKNI_Free( bkni_task_obj ) ;
        BKNI_Printf("Error creating uC/OS task [%d]\n", ucos_task_priority);
        return BERR_OS_ERROR ;
    }

    *bkni_task_handle = bkni_task_obj;

////    gStatistics.iTask += 1;

    return BERR_SUCCESS;
}

/****************************************************************************
Summary:

Description:
    Wait for the task to exit, then return the BKNI_TaskFunction return code through the
    returnCode out parameter. If the task function has already returned, it returns the
    saved return code. BKNI_DestroyTask releases all resources associated with BKNI_Task,
    and that object can't be used any more.

    BKNI_DestroyTask doesn't force the task to exit - this is the user's
    responsibility. However BKNI_DestroyTask might interrupt any blocked
    kernel interface functions.

Returns:
    BERR_SUCCESS - The task was destroyed and the returnCode is correct.
    BERR_OS_ERROR - The task may or may not have been destroyed. The value
        pointed to by returnCode is invalid.
****************************************************************************/
BERR_Code BKNI_DestroyTask(
    BKNI_TaskHandle bkni_task_handle,
    int *return_code
    )
{
    int ucos_status ;

    BDBG_MSG( ( "BKNI_DestroyTask\n" ) ) ;

    if( NULL == bkni_task_handle )
    {
        BDBG_MSG( ( "BKNI_DestroyTask: NULL task handle\n" ) ) ;

        return BERR_INVALID_PARAMETER ;
    }

    ucos_status = OSTaskDel( bkni_task_handle->task_id ) ;

    if( return_code )
    {
        *return_code = ucos_status ;
    }

    if( OS_NO_ERR != ucos_status )
    {
        BDBG_MSG( ( "BKNI_DestroyTask: failed in OSTaskDel\n" ) ) ;

        return BERR_OS_ERROR ;
    }

    BKNI_Free( bkni_task_handle ) ;

    bkni_task_handle = NULL ;

////    gStatistics.iTaskD += 1 ;

    return BERR_SUCCESS ;
}

/****************************************************************************
****************************************************************************/
void BKNI_PrintTaskStack(
    BKNI_TaskHandle bkni_task_handle,
    unsigned int ui_stack_top_offset
    )
{
    ULONG *task_stack ;
    unsigned int ui ;

    BDBG_MSG( ( "BKNI_PrintTaskStack\n" ) ) ;

    if( !bkni_task_handle )
    {
        return ;
    }

    task_stack = bkni_task_handle->stack ;

    BKNI_Printf(
        "Stack %d: %x\n",
        bkni_task_handle->task_id,
        ( unsigned int )task_stack
        ) ;

    for( ui = UCOS_TASK_STACKSIZE_C - ui_stack_top_offset ;
         ui < UCOS_TASK_STACKSIZE_C ;
         ui += 1 )
    {
        if( 0 == ( ui & 0x3 ) )
        {
            BKNI_Printf( "\n" ) ;
        }

        BKNI_Printf( "%08x: %08x, ", &task_stack[ ui ], task_stack[ ui ] ) ;
    }

    BKNI_Printf( "\n" ) ;

    return ;
}

/****************************************************************************
****************************************************************************/
void
BKNI_PrintEvent(OS_EVENT *e)
{
    unsigned int x;
    BKNI_Printf("\nEvent %p: count: %ld waiting?", (void *)e, e->OSEventCnt);
    for (x = 0; x < 16; x++) {
        unsigned int b;
        if ((e->OSEventGrp & (1 << x)) == 0) continue;
        for (b = 0; b < 16; b++) {
            if (e->OSEventTbl[x] & (1 << b)) {
                BKNI_Printf(" %d", x * 16 + b);
            }
        }
    }
    BKNI_Printf("\n");
}

/****************************************************************************
****************************************************************************/
void 
BKNI_PrintStatistics(void)
{
#if 0
    BKNI_Printf("\n");

    BKNI_Printf("KNI Objects Created:\n");
    BKNI_Printf("  Sema: %3d\n", gStatistics.iSemaphore);
    BKNI_Printf("  Evnt: %3d\n", gStatistics.iEvent);
    BKNI_Printf("  Mutx: %3d\n", gStatistics.iMutex);
    BKNI_Printf("  Mbox: %3d\n", gStatistics.iMbox);
    BKNI_Printf("     Q: %3d\n", gStatistics.iQ);
    BKNI_Printf("  Task: %3d\n", gStatistics.iTask);

#if defined(DEBUG)
    BKNI_Printf("  Malloc: %3d\n", gStatistics.iMalloc);
#endif

    BKNI_Printf("Kernel Objects Created:\n");
    BKNI_Printf("  Sema: %3d\n", gStatistics.iMutex + gStatistics.iEvent + gStatistics.iSemaphore);
    BKNI_Printf("  Mbox: %3d\n", gStatistics.iMbox);
    BKNI_Printf("     Q: %3d\n", gStatistics.iQ);
    BKNI_Printf("  Task: %3d\n", gStatistics.iTask);

    BKNI_Printf("Attempted to Destroy:\n");
    BKNI_Printf("  Sema: %3d\n", gStatistics.iSemaphoreD);
    BKNI_Printf("  Evnt: %3d\n", gStatistics.iEventD);
    BKNI_Printf("  Mutx: %3d\n", gStatistics.iMutexD);
    BKNI_Printf("  Mbox: %3d\n", gStatistics.iMboxD);
    BKNI_Printf("     Q: %3d\n", gStatistics.iQD);
    BKNI_Printf("  Task: %3d\n", gStatistics.iTaskD);

#if defined(DEBUG)
    BKNI_Printf("  Malloc: %3d\n", gStatistics.iMallocD);
#endif
#endif
}

/****************************************************************************
****************************************************************************/
#define OS_STAT_RDY          0         /* Ready to run                                                 */
#define OS_STAT_SEM          1         /* Pending on semaphore                                         */
#define OS_STAT_MBOX         2         /* Pending on mailbox                                           */
#define OS_STAT_Q            3         /* Pending on queue                                             */
#define OS_STAT_FLAG_ANY     4           /* Pending on OR of flags                                       */
#define OS_STAT_FLAG_ALL     5           /* Pending on AND of flags                                      */

void
BKNI_PrintTasksState(void)
{
    static const char *osstatname[ ] = {
        "RDY", "SEM", "MBOX", "Q", "FLAG_ANY", "FLAG_ALL"
    };

    unsigned int x ;

    BKNI_Printf("\n");
    for (x = 0; x < BCMTaskMgr_MAX_TASKS; x++) {
        int g = x >> 4;
        int b = x & 15;
        if (OSTCBPrioTbl[x] == 0) continue;
        BKNI_Printf("OS%3d: rdy %d ", x, (OSRdyTbl[g] & (1 << b)) != 0);
        switch (OSTCBPrioTbl[x]->OSTCBStat) {
        case OS_STAT_RDY:
            BKNI_Printf("%s %d\n", osstatname[OSTCBPrioTbl[x]->OSTCBStat], OSTCBPrioTbl[x]->OSTCBDly);
            break;
        case OS_STAT_Q:
            BKNI_Printf("%s 0x%.8lx\n", osstatname[OSTCBPrioTbl[x]->OSTCBStat],
                   OSTCBPrioTbl[x]->OSTCBEventPtr);
            break;
        case OS_STAT_SEM:
            BKNI_Printf("%s 0x%.8lx (%d)\n", osstatname[OSTCBPrioTbl[x]->OSTCBStat],
                   OSTCBPrioTbl[x]->OSTCBEventPtr,
                   OSTCBPrioTbl[x]->OSTCBEventPtr->OSEventCnt);
            break;
        default:
            BKNI_Printf("%s\n", osstatname[OSTCBPrioTbl[x]->OSTCBStat]);
            break;
        }
    }
}

/******************************************************************************
 *
 * @Function:
 *   BKNI_CreateQ - Creating an Queue object.
 *
 * @Argument:
 *   ppbcmQ          - Location to store the queue.
 *   ulLastCount     - The size of message queue storage area.
 *   pcQName         - The queue name.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_CreateQ(BKNI_QHandle *q, 
                       uint32_t     ulLastCount,
                       char         *qName)
{
    BERR_Code      bcmReturnValue;
    BKNI_QObject   *pbcmQ;
    void           **ucosQStorage;
    OS_EVENT       *ucosQ;
    int            i;

    /* 
    Check range of ulLastCount since for uCOS OSQCreate can really only create 
    a Queue that is 0xff deep.
    */
    if (ulLastCount > 0xff)
    {
        bcmReturnValue = BERR_INVALID_PARAMETER;
        goto Fail1;
    } 
    

    /*-----------------------------------------------------------------------
     * Allocate the queue object 
     *-----------------------------------------------------------------------*/
    pbcmQ = (BKNI_QObject *) BKNI_Malloc( sizeof( BKNI_QObject ) );
    if( !q ) {        
        bcmReturnValue = BERR_OUT_OF_SYSTEM_MEMORY;
        goto Fail1;
    }

    /*-----------------------------------------------------------------------
     * Allocate the queue storage area
     *-----------------------------------------------------------------------*/
    ucosQStorage = (void **) BKNI_Malloc( sizeof(void *)*ulLastCount );
    if( !ucosQStorage ) {        
        bcmReturnValue = BERR_OUT_OF_SYSTEM_MEMORY;
        goto Fail2;
    }

    for(i=0; i<ulLastCount; i++) {
        ucosQStorage[i] = (void *) BKNI_Malloc( sizeof(void*) );
        if( !ucosQStorage[i] ) {        
            bcmReturnValue  = BERR_OUT_OF_SYSTEM_MEMORY;
            goto Fail3;
        }
    }

    /*-----------------------------------------------------------------------
     * Initialize the Queue Descriptor 
     *-----------------------------------------------------------------------*/
    pbcmQ->ulQId         = 0;
    pbcmQ->ulLastCount     = ulLastCount;
    pbcmQ->ulFlags         = 0;
    pbcmQ->pvQMem         = (void *) ucosQStorage;
    pbcmQ->pvPrivateInfo = 0;

    /*-----------------------------------------------------------------------
     * Create a message Queue
     *-----------------------------------------------------------------------*/
    ucosQ = OSQCreate(ucosQStorage, ulLastCount);
    if( !ucosQ ) {
        bcmReturnValue = BERR_OS_ERROR;
        goto Fail4;
    }
    pbcmQ->ulQId = (uint32_t) ucosQ;

    /*-----------------------------------------------------------------------
     * Return the Queue Object 
     *-----------------------------------------------------------------------*/
    *q = pbcmQ;

    bcmReturnValue = BERR_SUCCESS;

////    gStatistics.iQ++;

    return bcmReturnValue;

    /*-----------------------------------------------------------------------
     * Only one failure EXIT location.  Easier for clean up and debug.
     *-----------------------------------------------------------------------*/

Fail4:
    for(i=0; i<ulLastCount; i++) {
        BKNI_Free( (char *)ucosQStorage[i] );
    }
Fail3:
    BKNI_Free( (char *)ucosQStorage );
Fail2:
    BKNI_Free( (char*) pbcmQ );

Fail1:
    *q = NULL;
    return( bcmReturnValue );

} /* BKNI_CreateQ */


/******************************************************************************
 *
 * @Function:
 *   BKNI_DestroyQ - Destroy an Queue
 *
 * @Argument:
 *   pbcmQ  - The queue.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_DestroyQ(BKNI_QHandle pbcmQ)
{
    BERR_Code     bcmReturnValue = BERR_SUCCESS;
    OS_EVENT  *ucosQ;

    if( !pbcmQ ) {
        bcmReturnValue = BERR_NOT_INITIALIZED;
    } else {
        ucosQ = (OS_EVENT *) pbcmQ->ulQId;
        /* Not support DestroyQ in uC/OS */
        BKNI_Free( (char*) pbcmQ );
    }

////    gStatistics.iQD++;

    return( bcmReturnValue );
}

/******************************************************************************
 *
 * @Function:
 *   BKNI_SendQ - Send a message to message queue.
 *
 * @Argument:
 *   q  - The queue.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_SendQ(BKNI_QHandle q,
                     void         *msg,
                     uint32_t     size)
{
    BERR_Code  bcmReturnValue = BERR_SUCCESS;
    OS_EVENT   *ucosQ;
    USHORT       ucosErr;
    OSMsg      *pOSMsg;
    UBYTE      ucErr;
    UBYTE      *pucMsgData;
    UBYTE      *pucInputData;
    ULONG      *pucMsgData32;
    ULONG      *pucInputData32;
    int        i;

    if( !q ) {
        bcmReturnValue = BERR_NOT_INITIALIZED;
    } else {    
        pOSMsg = OSGetMsgBuffer(size, &ucErr);
        if (ucErr != OS_NO_ERR) {
            bcmReturnValue = BERR_OUT_OF_SYSTEM_MEMORY;
            return bcmReturnValue;
        }
        if ((size & 0x3) == 0) {
            /* If mod 4, do 32-bit copy */
            pucMsgData32 = (ULONG *) pOSMsg->msg_pl;
            pucInputData32 = (ULONG *) msg;
            for (i = 0; i < (size >> 2); i++) {
                pucMsgData32[i] = pucInputData32[i];
            }
        } else {
            pucMsgData = (UBYTE *) pOSMsg->msg_pl;
            pucInputData = (UBYTE *) msg;
            for(i = 0; i < size; i++) {
                pucMsgData[i] = pucInputData[i];
            }
        }

        ucosQ = (OS_EVENT *) q->ulQId;
        //BDBG_MSG(("SendQ ucosQ= %x",ucosQ));
        ucosErr = OSQPost( ucosQ, (void *)pOSMsg, 0, 0, 0);
        
        if (ucosErr!=OS_NO_ERR) {
            //BDBG_ERR(("BKNI_SendQ Error [%d]", ucosErr));
            bcmReturnValue = BERR_OS_ERROR;
        }
    }
        
    return bcmReturnValue;
} /* BKNI_SendQ */

/******************************************************************************
 *
 * @Function:
 *   BKNI_ReceiveQ - This function returns when a message is sent into the message
 *                    queue when the time-out interval elapses.
 *
 * @Argument:
 *   pbcmQ  - The queue.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates queue receive message, otherwise timeout interval elapsed
 *
 *****************************************************************************/
BERR_Code BKNI_ReceiveQ(BKNI_QHandle  pbcmQ,
                        void          *msg,
                        uint32_t      Timeout)
{
    BERR_Code bcmReturnValue = BERR_SUCCESS;
    OS_EVENT  *ucosQ;
    uint8_t   ucosErr;
    uint32_t  ticks;
    OSMsg      *pOSMsg;
    UBYTE      *pucMsgData, *pucOutputData;
    ULONG      *pucMsgData32, *pucOutputData32;
    int       i;

    if( !pbcmQ ) {
        bcmReturnValue = BERR_NOT_INITIALIZED;
    } else {
        ucosQ = (OS_EVENT *) pbcmQ->ulQId;
        ticks = MSEC2TICKS(Timeout);
        pOSMsg = (OSMsg *)OSQPend(ucosQ, ticks, &ucosErr);

        if(ucosErr != OS_NO_ERR) {
            bcmReturnValue = BERR_OS_ERROR;
        } else {
            if ((pOSMsg->msg_len & 0x3) == 0) {
                /* If mod 4, do 32-bit copy */
                pucMsgData32 = (ULONG *) pOSMsg->msg_pl;
                pucOutputData32 = (ULONG *) msg;
                for (i = 0; i < (pOSMsg->msg_len >> 2); i++) {
                    pucOutputData32[i] =  pucMsgData32[i];
                }
            } else {
                pucMsgData = (UBYTE *) pOSMsg->msg_pl;
                pucOutputData = (UBYTE *) msg;
                for(i = 0; i < pOSMsg->msg_len; i++) {
                    pucOutputData[i] =  pucMsgData[i];
                }
            }
            OSFreeMsgBuffer(pOSMsg);
        }
    }

    return bcmReturnValue;

} /* BKNI_ReceiveQ */

/******************************************************************************
 *
 * @Function:
 *   BKNI_CreateSemaphore - Creating a semaphore.  WinCE does not support 
 *     semaphore; therefore, semaphore is implemented by using mutex.
 *
 * @Argument:
 *   ppbcmSemaphore  - Location to store the semaphore.
 *   ulInitCount     - The initial count of the semaphore.
 *   ulLastCount     - The last count of the semaphore.
 *   pcSemaphoreName - The semaphore name.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_CreateSemaphore(BKNI_SemHandle *semaphore, 
                               uint32_t    ulInitCount,
                               uint32_t    ulLastCount,
                               char        *pcSemaphoreName)
{
    BKNI_SemObject * pSemObject;
    OS_EVENT       * ucosSema;

    *semaphore = NULL;

    /*-----------------------------------------------------------------------
     * Make sure that the counts are in valid range.
     *-----------------------------------------------------------------------*/
    if ((ulLastCount == 0) || (ulInitCount > ulLastCount)) {
        return BERR_INVALID_PARAMETER;
    }

    /*-----------------------------------------------------------------------
     * Allocate the semaphore object 
     *-----------------------------------------------------------------------*/
    pSemObject = (BKNI_SemHandle)BKNI_Malloc(sizeof(*pSemObject));
    if (!pSemObject) {
        return BERR_OUT_OF_SYSTEM_MEMORY;
    }

    /*-----------------------------------------------------------------------
     * Initialize the Semaphore Descriptor 
     *-----------------------------------------------------------------------*/
    pSemObject->ulSemaphoreId  = 0;
    pSemObject->ulInitCount   = ulInitCount;
    pSemObject->ulLastCount   = ulLastCount;
    pSemObject->ulFlags       = 0;
    pSemObject->pvPrivateInfo = 0;

    /*-----------------------------------------------------------------------
     * Create a uC/OS semaphore.
     *-----------------------------------------------------------------------*/
    ucosSema = OSSemCreate(ulInitCount);
    if (!ucosSema) {
        BKNI_Free(pSemObject);
        return BERR_OS_ERROR;
    }
    pSemObject->ulSemaphoreId = (uint32_t) ucosSema;

    /*-----------------------------------------------------------------------
     * Return the Semaphore Object 
     *-----------------------------------------------------------------------*/
    *semaphore = pSemObject;

////    gStatistics.iSemaphore++;

    return BERR_SUCCESS;

} /* BKNI_CreateSemaphore */

/******************************************************************************
 *
 * @Function:
 *   BKNI_AcquireSemaphore - Acquire a semaphore.  WinCE does not support 
 *     semaphore; therefore, semaphore is implemented by using mutex.
 *
 * @Argument:
 *   pbcmSemaphore  - The semaphore.
 *   ulNumTicks     - Specifies the time-out interval, in milliseconds.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_AcquireSemaphore(BKNI_SemHandle semaphore, uint32_t ulNumTicks)
{
    BERR_Code errCode = BERR_SUCCESS;
    OS_EVENT  *ucosSema;
    uint32_t  ticks;
    uint8_t   ucosErr;

    ticks = MSEC2TICKS(ulNumTicks);

    if (!semaphore || semaphore->ulFlags) {
        errCode = BERR_NOT_INITIALIZED;
    } else { 
        ucosSema = (OS_EVENT *)semaphore->ulSemaphoreId;
        OSSemPend(ucosSema, ticks, &ucosErr);
        switch( ucosErr ) {
            case OS_NO_ERR: 
                break;
            case OS_TIMEOUT:
                errCode = BERR_TIMEOUT;
                break;
            default:
                errCode = BERR_OS_ERROR;
                break;
        }
    }

    return errCode;

} /* BKNI_AcquireSemaphore */

/******************************************************************************
 *
 * @Function:
 *   BKNI_ReleaseSemaphore - Release a semaphore.  WinCE does not support 
 *     semaphore; therefore, semaphore is implemented by using mutex.
 *
 * @Argument:
 *   pbcmSemaphore  - The semaphore.
 *
 * @Return:
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_ReleaseSemaphore(BKNI_SemHandle semaphore)
{
    BERR_Code bcmReturnValue = BERR_SUCCESS;
    OS_EVENT  *ucosSema;

    if (!semaphore || semaphore->ulFlags ) {
        bcmReturnValue = BERR_NOT_INITIALIZED;
    } else {
        ucosSema = (OS_EVENT *)semaphore->ulSemaphoreId;
        OSSemPost(ucosSema);
    }

    return bcmReturnValue;
}

/******************************************************************************
 *
 * @Function:
 *   BKNI_DestroySemaphore - Destroy an Semaphore
 *
 * @Argument:
 *   pbcmSemaphore  - The semaphore.
 *
 * @Return: 
 *   Returns BERR_SUCCESS indicates success, otherwise indicates failure.
 *
 *****************************************************************************/
BERR_Code BKNI_DestroySemaphore(BKNI_SemHandle semaphore)
{
    BERR_Code bcmReturnValue = BERR_SUCCESS;

    if (!semaphore) {
        bcmReturnValue = BERR_NOT_INITIALIZED;
    } else {
        /* Not support DestroyQ in uC/OS */
        BKNI_Free( (char*) semaphore );
    }

////    gStatistics.iSemaphoreD++;

    return bcmReturnValue;
}

/****************************************************************************
****************************************************************************/
BERR_Code BKNI_GetTime(unsigned long *pulMsec)
{
    unsigned long  ticks;
    ticks = (unsigned long)OSTimeGet();
    *pulMsec  = (unsigned long)(ticks*10);
    return BERR_SUCCESS;
}

