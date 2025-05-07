//
// RTPX.C  - RTPX API file
//
//   EBS - RTIP
//
//   Copyright Peter Van Oudenaren , 1993
//   All rights reserved.
//   This code may not be redistributed in source or linkable object form
//   without the consent of its author.
//
//
//  Module description:
//      This module consists of the RTPX API functions.
//

#ifdef FAT_SUPPORT

#if (defined(ERTFS_SA))
#include "mwpcdisk.h"
#include "rtpxport.h"

#define KS_INTERRUPT_CONTEXT word
// ********************************************************************
/* push and pop flag values */
KS_INTERRUPT_CONTEXT ks_splx(void)
{
KS_INTERRUPT_CONTEXT oldlevel;
#if (defined(__BORLANDC__) || defined(_MSC_VER) )
__asm {
    pushf
    cli
    pop ax
    mov oldlevel, ax
    }
#else
    #error Must implement splx
#endif
    return(oldlevel);
}

// ********************************************************************
/* Reenable interrupts to the previous stats */
void ks_spl(KS_INTERRUPT_CONTEXT oldlevel)
{
#if (defined(__BORLANDC__) || defined(_MSC_VER) )
__asm {
    mov ax, oldlevel
    push ax
    popf
    }
#else
    #error Must implement spl
#endif
}

#else

#include "ebs.h"
#include "rtpx.h"
#include "osport.h"
#include "rtpxport.h"
#if (RTPX_DEBUG || RTPX_DEBUG_STACK || RTPX_BENCHMARK || TRUE)
#include "debug.h"
#endif

#endif

#if (!MRI)
#include <stdio.h>
#endif

#define STACK_PATTERN 0xa1

#define MAX_SEMAPHORES      256     /* Should be plenty! */
#define N_PRIORITIES        16      /* Should be plenty! */
#define SEMAPHORE_Q_SIZE    MAX_SEMAPHORES+1
#define DISABLE_TIMESLICE   0
#define DEFAULT_TIMESLICE   0

#define SEM_UNASSIGNED -1
static _SEMAPHORE semarray[MAX_SEMAPHORES];

LIST run_list[N_PRIORITIES];
LIST timer_list;

#if ( IS_BCC_PM || IS_MS_PM || defined(__BORLANDC__) || defined(_MSC_VER) )
#define irq_enable()  __asm sti
#define irq_disable() __asm cli
#elif (IS_HC_PM)
#define irq_enable() _inline(0xfb)
#define irq_disable() _inline(0xfa)
#elif (defined(MC68K))
#if (SDS)
#define irq_enable()   asm( "   AndI   #~0700h,SR" )
#define irq_disable()  asm( "   OrI    #0700h,SR" )
#elif (MRI)
#define irq_enable()   asm( "   AndI   #$f8ff,SR" )
#define irq_disable()  asm( "   OrI    #0700h,SR" )
#else
#error: Implement irq_enable/irq_disable for your compiler
#endif
#else
#error: Implement irq_enable/irq_disable for your compiler
#endif

// This is incremented by px_isr_enter and decremented by px_isr_exit
// If it goes to zero in exit we can call TaskYield
static int px_isr_depth = 0;

#if (RTPX_PREEMPTIVE)
// If this is > 0 no task preemption is done. The px_preempt_suspend
// px_preempt_resume calls use this. The kernel also uses it to
// disallow preemption when inside kernel operations
static int px_preempt_off = 1;
#endif

// this array maps every every byte to the least significant
// bit in the byte
static byte lowest_bit[] =
  {255,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      6,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      7,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      6,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,
      5,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0,4,0,1,0,2,0,1,0,3,0,1,0,2,0,1,0};
// This is a bit map. Each bit represent a group of 8 priorities. If
// a bit is set that means that a task of priority between
// bit number * 8 and (bitnumber +1 * 8) -1 is runnable.
static byte group_bm;

// This is a group of 8 bit maps (64 bits) each bit represents a priority
// that is runnable
static byte subgroup_bm[8];

static int call_yield = 0;
static int top_priority = N_PRIORITIES;
static int in_kernel = 0;
static int process_timer_interrupt = 0;
static int semaphore_q_readptr;
static int semaphore_q_writeptr;
SEMAPHORE semaphore_q_array[SEMAPHORE_Q_SIZE];
dword taskTime;
static BOOLEAN px_running=FALSE;

TASK currentTask;

static int ticks_per_second;
static int milliseconds_per_tick;

void    semlist_add(SEMAPHORE sem, TASK task);
void    semlist_remove(SEMAPHORE sem, TASK task);
void    runlist_add(TASK task);
void    runlist_remove(TASK task);
void    timerlist_add(TASK task);
void    timerlist_remove(TASK task);
int     os_timer_init(void);
void    os_exit(void);
BOOLEAN _px_semaphore_wait(SEMAPHORE sem, word timeout, BOOLEAN mutex);
void    _px_semaphore_set(SEMAPHORE sem);
void    enqueue_semaphore(SEMAPHORE s);
void    kernel_enter(void);
void    kernel_exit(void);
void    tic_handler(void);
#if (RTPX_INTERRUPT)
void KS_FAR null_isr(void);
#endif /* RTPX_INTERRUPT */
void    px_task_stub(void);
typedef void (*stubfn)(void);

extern dword taskTime;

#define IDLE_STACK_SIZE 2048
TASK idle_task;
byte KS_FAR idle_stack[IDLE_STACK_SIZE];

/* ********************************************************************    */
void idle_func(void)
{
    for(;;)
    {
#if (!RTPX_PREEMPTIVE)
        px_yield();
#endif
    }
}


/***************************************************************************/
/*                                                                         */
/* LIST MANIPULATION MACROS                                                */
/*                                                                         */
/***************************************************************************/

/***************************************************************************/
/* list_add_front() - add an entry to the front of list                    */
/*                                                                         */
/*   This function adds the entry (entry) to the front of the doubly list  */
/*   list (head).                                                          */
/*                                                                         */
/*   Returns the new head of the list.                                     */
/*                                                                         */

#define list_add_front(head,entry)\
(\
    (head)?\
    (\
        (entry)->pnext = (head),\
        (entry)->pprev = (head)->pprev,\
        (head)->pprev->pnext = (entry),\
        (head)->pprev = (entry)\
    )\
    :\
    (\
        (entry)->pnext = (entry),\
        (entry)->pprev = (entry)\
    ),\
    (entry)\
)

#define list2_add_front(head,entry)\
(\
    (head)?\
    (\
        (entry)->pnext2 = (head),\
        (entry)->pprev2 = (head)->pprev2,\
        (head)->pprev2->pnext2 = (entry),\
        (head)->pprev2 = (entry)\
    )\
    :\
    (\
        (entry)->pnext2 = (entry),\
        (entry)->pprev2 = (entry)\
    ),\
    (entry)\
)

/***************************************************************************/
/* list_add_rear() - add an entry to the end of list                       */
/*                                                                         */
/*   This function adds the entry (entry) to the end of the doubly list    */
/*   list (head).                                                          */
/*                                                                         */
/*   Returns the head of the list.                                         */
/*                                                                         */

#define list_add_rear(head,entry)\
(\
    (!(head))?\
        list_add_front(head,entry)\
    :\
    (\
        (entry)->pprev = (head)->pprev,\
        (entry)->pnext = (head),\
        (head)->pprev->pnext = (entry),\
        (head)->pprev = (entry),\
        (head)\
    )\
)

#define list2_add_rear(head,entry)\
(\
    (!(head))?\
        list2_add_front(head,entry)\
    :\
    (\
        (entry)->pprev2 = (head)->pprev2,\
        (entry)->pnext2 = (head),\
        (head)->pprev2->pnext2 = (entry),\
        (head)->pprev2 = (entry),\
        (head)\
    )\
)

/***************************************************************************/
/* list_remove() - remove an entry from a list                             */
/*                                                                         */
/*   This function removes the entry (entry) from the doubly list          */
/*   list (head).                                                          */
/*                                                                         */
/*   Returns the new head of the list.                                     */
/*                                                                         */

#define list_remove(head,entry)\
(\
    (!(entry))?\
        (head)\
    :\
    ((entry)->pprev == (entry))?\
        ((entry)->pnext = (entry)->pprev = 0)\
    :\
    (\
        (entry)->pprev->pnext = (entry)->pnext,\
        (entry)->pnext->pprev = (entry)->pprev,\
        (entry == head)?\
            (head = (entry)->pnext)\
        :\
            (0),\
        (entry)->pnext = (entry)->pprev = 0,\
        (head)\
    )\
)

#define list2_remove(head,entry)\
(\
    (!(entry))?\
        (head)\
    :\
    ((entry)->pprev2 == (entry))?\
        ((entry)->pnext2 = (entry)->pprev2 = 0)\
    :\
    (\
        (entry)->pprev2->pnext2 = (entry)->pnext2,\
        (entry)->pnext2->pprev2 = (entry)->pprev2,\
        (entry == head)?\
            (head = (entry)->pnext2)\
        :\
            (0),\
        (entry)->pnext2 = (entry)->pprev2 = 0,\
        (head)\
    )\
)

/* ********************************************************************    */
/* px_init - Initialize the RTPX runtime environment                       */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtpx.h"                                                     */
/*                                                                         */
/*   void px_init()                                                        */
/*                                                                         */
/* Description:                                                            */
/*   This function initializes the RTPX run time environment.              */
/*   It must be called before any other RTPX calls are made.               */
/*                                                                         */
/*   This routine calls os_timer_init() which must be included in          */
/*   the run time support package. os_timer_init() must establish          */
/*   a condition such that the routine TaskInterrupt() is called           */
/*   periodically (typically 20 to 100 times per second).                  */
/*   os_timer_init() must return the time period to its caller.            */
/*   IE: If TaskInterrupt() will be called 20 times per second             */
/*   then os_timer_init() should return 20.                                */
/*                                                                         */
/* Returns:                                                                */
/*   Nothing                                                               */
/*                                                                         */
/* Example:                                                                */
/*  This is a simple instance of rtpx that runs one task.                  */
/*                                                                         */
/*                                                                         */
/* main()                                                                  */
/* {                                                                       */
/*  px_init();                                                             */
/*  task_1 = px_task_create("MAIN", (TASK_FUNC) taskfn_1, 1,                    */
/*  TRUE, 2000, &big_stack_array[0] );                                     */
/*  px_run();                                                              */
/* }                                                                       */
/*                                                                         */
/*                                                                         */


void px_init(void)
{
    int i;

    call_yield = 0;
    top_priority = N_PRIORITIES;

    /* Initialize running task priority bitmaps */
    group_bm = 0;
    for (i = 0; i < 8; i++)
        subgroup_bm[i] = 0;

    px_isr_depth = 0;

#if (RTPX_PREEMPTIVE)
    /* We start as though one call to px_preempt_suspend has been made */
    px_preempt_off = 0;
#endif

    currentTask = 0;
    process_timer_interrupt = 0;
    in_kernel = 0;
    px_running = FALSE;

    /* Initialize semaphore queue pointers */
    semaphore_q_readptr = 0;
    semaphore_q_writeptr = 0;

    timer_list = 0;
    for (i = 0; i < N_PRIORITIES; i++)
        run_list[i] = 0;
    for (i=0; i < MAX_SEMAPHORES; i++)      /* mark all semaphores unused */
    {
        semarray[i].value = SEM_UNASSIGNED;
        semarray[i].task_list = 0;
    }
    idle_task = px_task_create("IDLE", (TASK_FUNC)idle_func, N_PRIORITIES-1, TRUE, IDLE_STACK_SIZE, idle_stack);
    ticks_per_second = os_timer_init();
    milliseconds_per_tick = 1000/ticks_per_second;
}

/* px_exit - Clean up and exit RTPX                                        */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtpx.h"                                                     */
/*                                                                         */
/*   void px_exit()                                                        */
/*                                                                         */
/* Description:                                                            */
/*   This function must be called to exit. It restores the timer interrupt */
/*   and exits to the operating system.                                    */
/*                                                                         */
/*                                                                         */
/*                                                                         */
/* Returns:                                                                */
/*   Never returns                                                         */
/*                                                                         */
/*                                                                         */

void px_exit(void)
{
    px_running = 0;
    os_exit();
}

/* px_run - Run the RTPX scheduler to get things moving                 */
/*                                                                      */
/* Summary:                                                             */
/*   #include "rtpx.h"                                                  */
/*                                                                      */
/*   void px_run()                                                      */
/*                                                                      */
/* Description:                                                         */
/*   This function must be called from the initial execution thread of  */
/*   the run time environment (typically main()).                       */
/*                                                                      */
/*   At least one task must be created before this routine is called.   */
/*                                                                      */
/*                                                                      */
/* Returns:                                                             */
/*   Never returns                                                      */
/*                                                                      */
/* Example:                                                             */
/*  This is a simple instance of rtpx that runs one task.               */
/* main()                                                               */
/* {                                                                    */
/*  px_init();                                                          */
/*  task_1 = px_task_create(1, (TASK_FUNC) taskfn_1, 1,                 */
/*                          TRUE, 2000, &big_stack_array[0] );          */
/*  px_run();                                                           */
/* }                                                                    */
/*                                                                      */
/*                                                                      */

void px_run(void)
{
    irq_disable();
    if (px_running)
    {
        irq_enable();
        return;
    }
    px_running=TRUE;
    irq_enable();

    // Call TaskSleep to schedule the highest priority task to run
    TaskSleep();
}



/* ********************************************************************       */
/* px_task_create - Create and optionally start a task                        */
/*                                                                            */
/* Summary:                                                                   */
/*   #include "rtpx.h"                                                        */
/*                                                                            */
/* TASK px_task_create(char *task_name, func, priority, start, stack, stack_base)       */
/*                                                                            */
/*   char *task_name      - The name of the task. Null terminated 16 bytes or */
/*                          less                                              */
/*                          identify the task ID.                             */
/*   TASK_FUNC func       - Pointer to a void function that takes no          */
/*                          arguments.                                        */
/*   int priority         - Task priority. Any priority greater then or       */
/*                          equal to zero may be assigned. Tasks with lower   */
/*                          priority values are scheduled to run before those */
/*                          with higher priority values.                      */
/*   BOOLEAN start            - If TRUE start the task immediately otherwise  */
/*                          wait for px_task_resume() to be called.           */
/*   int stack            - Stack size in bytes to be assigned to the task    */
/*   PFBYTE               - stack_base                                        */
/*                                                                            */
/*                                                                            */
/* Notes:                                                                     */
/*                                                                            */
/* 1. rtpx does implement round robin scheduling of tasks with the            */
/*    same priority.                                                          */
/* 2. If start is TRUE the task is started the next time the scheduler is     */
/*    called. px_task_create does not call the scheduler so it will always    */
/*    return. To manually start a task call px_task_resume.                   */
/* 3. The task control block is placed at the base of the stack so the        */
/*    actual amount of stack space available is less then the size you        */
/*    specify by approximately 60 bytes.                                      */
/*                                                                            */
/*                                                                            */
/* Returns:                                                                   */
/*   A pointer to the TASK or 0 if an argument is incorrect.                  */
/*                                                                            */
/* Example                                                                    */
/*                                                                            */
/* void taskfn_1(void)                                                        */
/* {                                                                          */
/*  printf("Inside task fn 1\n");                                             */
/*  while (1)                                                                 */
/*      px_sleep(2);                                                          */
/* }                                                                          */
/*                                                                            */
/* TASK    task_1;                                                            */
/* #define PRIO 10                                                            */
/* #define RUNIT TRUE                                                         */
/* #define TASKID 99                                                          */
/* #define STACKSIZE 2000                                                     */
/*                                                                            */
/* Use a long array for the stack to guarantee that the stack is properly     */
/* allign                                                                     */
/* unsigned long KS_FAR stack_array[STACKSIZE/4];                           */
/*                                                                            */
/* main()                                                                     */
/* {                                                                          */
/* PFBYTE  pstack;                                                            */
/*  px_init();                                                                */
/*  pstack = (PFBYTE) &stack_array[0]                                         */
/*  task_1 = px_task_create("MAIN", (TASK_FUNC) taskfn_1, PRIO,               */
/*                          RUNIT, STACKSIZE, pstack);                        */
/*  px_run();                                                                 */
/* }                                                                          */



TASK px_task_create(char *task_name, TASK_FUNC func, int priority, BOOLEAN start, int stack_size, PFBYTE stack_base)
{
PFBYTE stk;
TASK task;

    if (priority < 0 ||  priority >= N_PRIORITIES || !func || !stack_base || stack_size < sizeof(struct TASK_STRUCT)+30)
        return(0);

    /* Shrink the stack size and put the task control block at the top of
       the stack. We should change this to the bottom of the stack.
    */
    stack_size -= sizeof(struct TASK_STRUCT);
    task = (TASK) ((PFBYTE)(stack_base + stack_size));

/*  task->owner = owner; */
    task->list_id = NOLIST;
    task->list2_id = NOLIST;
    task->time = 0;
    task->priority = priority;
    task->func = func;

    // Bit map.. which eigth of 64 is our priority
    task->group_mask = (byte)(1 << (priority >> 3));
    // which bit in our subgroup are we
    task->subgroup_mask = (byte)(1 << (priority & 0x7));
    // Save the address of the subgroup
    task->subgroup_bm = &subgroup_bm[priority >> 3];
    task->time_slice = DEFAULT_TIMESLICE;
    task->time_to_run = task->time_slice;

    /* sp is pre-decrement, so points to the last thing pushed */
    stk = (PFBYTE) task;

#if (RTPXMSP0 || defined(RTPXBCP0) || defined(RTPXWCP0) || RTPXMSE1 || defined(RTPXBCE1))
    task->rtpx_ss = (word)FP_SEG(stk);
    task->rtpx_sp = (word)FP_OFF(stk);
    task->rtpx_bp = 0;
#elif (SH1)
    task->rtpx_r15 = stk;
#elif (RTPXMSRT || defined(RTPXBCRT) || RTPXMSLL || defined(RTPXBCLL) || LL386 || DJGPP)
    task->rtpx_sp = (dword)stk;
    task->rtpx_bp = 0;
#elif (defined(MC68K))
    task->stackp = (long)stk;
#if (RTPX_DEBUG)
    task->stacktop = (long)stk;
    task->stackbot = (long)stack_base;
#endif
#else
#error must assign stack register(s)
#endif
    task->sem = 0;       /* semaphore currently waiting on... */

    /* Insert task on the runlist    */
    if (start)
    {
        kernel_enter();
        runlist_add(task);
        kernel_exit();
    }
    return task;
}


/*  px_current_task - Return the task handle of the currently executing task    */
/* Summary:                                                                     */
/*   #include "rtpx.h"                                                          */
/*                                                                              */
/*   TASK px_current_task()                                                     */
/*                                                                              */
/* Description:                                                                 */
/*   This function returns the task handle of the currently executing task.     */
/*   This handle may be used in other calls that require a task handle.         */
/*                                                                              */
/* Returns:                                                                     */
/*   A task handle                                                              */
/*                                                                              */
/* Example:                                                                     */
/*                                                                              */
/*  TASK t;                                                                     */
/*  t = px_current_task(void);                                                  */
/*                                                                              */
/*                                                                              */
/*                                                                              */


TASK px_current_task(void)
{
    return(currentTask);
}


/*  px_msec_per_tick - Return the clock tick period in milliseconds    */
/*                                                                     */
/* Summary:                                                            */
/*   #include "rtpx.h"                                                 */
/*                                                                     */
/*   int px_msec_per_tick()                                            */
/*                                                                     */
/* Description:                                                        */
/*   This function returns the clock tick period in milliseconds.      */
/*                                                                     */
/* Returns:                                                            */
/*   An integer that reports the number of milliseconds that elapse    */
/*   per clock tick.                                                   */
/*                                                                     */
/* Example:                                                            */
/*                                                                     */
/*  int msecptick;                                                     */
/*  msecptick = px_msec_per_tick();                                    */
/*                                                                     */
/*                                                                     */

int px_msec_per_tick(void)
{
    return(milliseconds_per_tick);
}

/*  px_ticks_per_second - Return the clock tick frequency                  */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtpx.h"                                                     */
/*                                                                         */
/*   int px_ticks_per_second()                                             */
/*                                                                         */
/* Description:                                                            */
/*   This function returns the clock tick frequency in ticks per second.   */
/*                                                                         */
/* Returns:                                                                */
/*   An integer that reports the number of ticks that occur in one second. */
/*                                                                         */
/* Example:                                                                */
/*                                                                         */
/*  int tickspsec;                                                         */
/*  tickspsec = px_ticks_per_second();                                     */
/*                                                                         */
/*                                                                         */

int px_ticks_per_second()
{
    return(ticks_per_second);
}


/* px_get_ticks - Return the current tick count                         */
/*                                                                      */
/* Summary:                                                             */
/*   #include "rtpx.h"                                                  */
/*                                                                      */
/*   dword px_get_ticks(void)                                           */
/*                                                                      */
/* Description:                                                         */
/*   This function returns the current tick count that is maintained by */
/*   the clock interrupt handler.                                       */
/*                                                                      */
/* Returns:                                                             */
/*   The TICK count                                                     */
/*                                                                      */
/* Example:                                                             */
/*                                                                      */
/*  dword t1;                                                           */
/*  dword t2;                                                           */
/*                                                                      */
/*  t1 = px_get_ticks();                                                */
/*  px_sleep(10);                                                       */
/*  t2 = px_get_ticks();                                                */
/*  printf("%d will be 10 if no other tasks are running \n", t2 - t1 ); */
/*                                                                      */
/*                                                                      */

dword px_get_ticks(void)
{
    return(taskTime);
}


/* px_task_suspend - Schedule a task for suspension                      */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   void px_task_suspend(TASK t);                                       */
/*      TASK t - The task to suspend. If t == 0 then the current task is */
/*               suspended.                                              */
/*                                                                       */
/*                                                                       */
/* Description:                                                          */
/*   This function puts the task referenced by t into the suspend state. */
/*   If t is the current task it is suspended immediately. It will       */
/*   run again when px_task_resume() is called.                          */
/*   If t is a task other than the current task and since rtpx is        */
/*   non-preemptive the other task is by definition either               */
/*   blocked waiting for a message or semaphore or it has called         */
/*   px_sleep or px_yield. The task will not resume until both the       */
/*   sleep/yield or block is satisfied and px_task_resume has            */
/*   been called for this task.                                          */
/*                                                                       */
/* Returns:                                                              */
/*   Nothing                                                             */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/*  Suspend the current task:                                            */
/*  px_task_suspend(0);                                                  */
/*                                                                       */
/*  Suspend another task.                                                */
/*  TASK other_task;                                                     */
/*  px_task_suspend(other_task);                                         */


void px_task_suspend(TASK task)
{
    kernel_enter();
    if (!task)
        task = currentTask;

    runlist_remove(task);
    timerlist_remove(task);

    kernel_exit();
}

/* px_delete_task - Delete the current task                         */
/*                                                                  */
/* Summary:                                                         */
/*   #include "rtpx.h"                                              */
/*                                                                  */
/*   void px_delete_task();                                         */
/*                                                                  */
/* Description:                                                     */
/*   This function removes the current task from the list of tasks. */
/*   It will never be rescheduled and the stack spaced used by it   */
/*   may be reused.                                                 */
/*                                                                  */
/* Returns:                                                         */
/*   Nothing (never returns)                                        */
/*                                                                  */
/* Example:                                                         */
/*                                                                  */
/*  Delete the current task:                                        */
/*  px_delete_task();                                               */
/*                                                                  */

void px_delete_task(void)
{
    /* We will be maipulating lists. Set a flag that say to queue
       semaphore events and timer events until we exit the kernel
       context */
    kernel_enter();

    if (currentTask)
    {
        timerlist_remove(currentTask);  /* remove from the timer list if on it */
        runlist_remove(currentTask);    /* remove from the run list if on it */
    }
    currentTask = 0;

    /* Exit the kernel context. process any queud semaphores or timer
       events and reschedule if needed */
    kernel_exit();
}

/* px_task_resume - Resume a suspended task                                  */
/*                                                                           */
/* Summary:                                                                  */
/*   #include "rtpx.h"                                                       */
/*                                                                           */
/*   void px_task_resume(TASK t, BOOLEAN yield);                             */
/*      TASK t      - The task to resume                                     */
/*      BOOLEAN yield   - Call the scheduler and yield to the next runnable  */
/*                    task.                                                  */
/*                                                                           */
/*                                                                           */
/* Description:                                                              */
/*   This function changes the task referenced by t from the suspended state */
/*   to the resumed state. The task is moved to the front of the list of     */
/*   all tasks that share its priority. A consequence of this is if two      */
/*   tasks are of equal priority and are in loops that yield the thread      */
/*   then one task may suspend the other, when it yields the other task      */
/*   will not execute. When it wants the other task to execute it will then  */
/*   call px_task_resume with yield set to TRUE. This will cause the other   */
/*   task to then return from it px_yield() call.                            */
/*                                                                           */
/*                                                                           */
/* Returns:                                                                  */
/*   Nothing                                                                 */
/*                                                                           */
/* Example:                                                                  */
/*                                                                           */
/*                                                                           */
/*  Resume a task and yield the processor.                                   */
/*                                                                           */
/*  TASK other_task;                                                         */
/*  px_task_resume(other_task, TRUE);                                        */
/*                                                                           */


void px_task_resume(TASK task, BOOLEAN yield)
{
    kernel_enter();
    runlist_add(task);
    kernel_exit();
    if (yield)
    {
        px_yield();
    }
}

/* px_sleep - Suspend the current task for some ticks                    */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   void px_sleep(word ticks)                                          */
/*      word tick;      Number of ticks to sleep for                    */
/*                                                                       */
/*                                                                       */
/* Description:                                                          */
/*   This function puts the current task to sleep for ticks clock ticks. */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*   Nothing                                                             */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/*  Sleep for one second                                                 */
/*                                                                       */
/*  TASK other_task;                                                     */
/*  px_sleep((dword) px_ticks_per_second());                             */
/*                                                                       */

void px_sleep(word ticks)
{
    if (ticks == 0)
        return;
    else
    {
        kernel_enter();
        runlist_remove(currentTask);
        currentTask->time = (dword) ticks;
        timerlist_add(currentTask);
        kernel_exit();
    }
}

/* px_yield - Let another task run if one is ready                          */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtpx.h"                                                      */
/*                                                                          */
/*   void px_yield()                                                        */
/*                                                                          */
/*                                                                          */
/* Description:                                                             */
/*   This function calls the scheduler and allows tasks of equal or higher  */
/*   priority to run. If no other task may run it returns immediately       */
/*   otherwise it returns when all tasks of higher priority have suspended. */
/*                                                                          */
/*                                                                          */
/* Returns:                                                                 */
/*   Nothing                                                                */
/*                                                                          */
/* Example:                                                                 */
/*                                                                          */
/*  Yield the processor if another task is ready.                           */
/*                                                                          */
/*  px_yield();                                                             */
/*                                                                          */

void px_yield()
{
    TaskSleep();
}


/* px_reprioritize - Change a task's priority                       */
/*                                                                  */
/* Summary:                                                         */
/*   #include "rtpx.h"                                              */
/*                                                                  */
/*   void px_reprioritize(TASK task, int new_priority)              */
/*   TASK task - Task to reprioritize or zero for the current task  */
/*   int       - new_priority                                       */
/*                                                                  */
/* Description:                                                     */
/*   This function modifies the task list and the task's priority.  */
/*                                                                  */
/*   If the current task is being reprioritized then px_yield() is  */
/*   called to run the scheduler.                                   */
/*                                                                  */
/*                                                                  */
/* Returns:                                                         */
/*   Nothing                                                        */
/*                                                                  */
/* Example:                                                         */
/*  put yourself at the end of the round robin list                 */
/*  px_reprioritize(0, TASK_PRIO_BOTTOM);                           */
/*                                                                  */
/*  Implement voluntary task rescheduling with priority changes     */
/*                                                                  */
/*  TASK task;                                                      */
/*                                                                  */
/*  int my_priority;                                                */
/*  while (1)                                                       */
/*  {                                                               */
/*      do_something();                                             */
/*      if (++my_priority > MY_LOWEST_PRIORITY)                     */
/*          my_priority = MY_HIGHEST_PRIORITY;                      */
/*      px_reprioritize(0, my_priority);                            */
/*  }                                                               */
/*                                                                  */

void px_reprioritize(TASK task, int new_priority)
{
    kernel_enter();

    if (!task)
        task = currentTask;

    if (task->list_id == RUNLIST)
    {
        runlist_remove(task);
        task->priority = new_priority;
        task->group_mask = (byte)(1 << (new_priority >> 3));
        task->subgroup_mask = (byte)(1 << (new_priority & 0x7));
        task->subgroup_bm = &(subgroup_bm[new_priority >> 3]);
        runlist_add(task);
    }
    else
    {
        task->priority = new_priority;
        task->group_mask = (byte)(1 << (new_priority >> 3));
        task->subgroup_mask = (byte)(1 << (new_priority & 0x7));
        task->subgroup_bm = &(subgroup_bm[new_priority >> 3]);
    }

    kernel_exit();
}


/* px_semaphore_alloc - Allocate a counting semaphore handle               */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtpx.h"                                                     */
/*                                                                         */
/*   SEMAPHORE px_semaphore_alloc(int initial_value)                       */
/*                                                                         */
/*                                                                         */
/* Description:                                                            */
/*   This function allocates a semaphore from the pool of available        */
/*   semaphores and mutexes (default 255). And sets it's initial value.    */
/*   A semaphore used for signalling should typically be assigned an       */
/*   initial value of 0 so the first test blocks. A resource semaphore     */
/*   should have it's initial value set to the number (N) of avalalable    */
/*   instances of the resource.                                            */
/*                                                                         */
/*   Note: A special class of resource semaphores is provide for a singal  */
/*   resource. See px_mutex_xxx().                                         */
/*                                                                         */
/*                                                                         */
/* Returns:                                                                */
/*   A semaphore handle or zero if none are available                      */
/*                                                                         */
/* Example:                                                                */
/*                                                                         */
/* Create a signalling (counting) semaphore.                               */
/*                                                                         */
/* SEMAPHORE sig = px_semaphore_alloc(0);                                  */
/*                                                                         */
/* Create a semaphore that allows 5 simultaneous acceses to a resource.    */
/*                                                                         */
/* SEMAPHORE resourec_5 = px_semaphore_alloc(5);                           */
/*                                                                         */
/*                                                                         */

SEMAPHORE px_semaphore_alloc(int initial_value)
{
    int i;

    for (i=1; i<MAX_SEMAPHORES; i++)
        if (semarray[i].value == SEM_UNASSIGNED)
        {
            semarray[i].value = initial_value;
            semarray[i].task_list = 0;
            return(&semarray[i]);
        }
    return(0);
}

/* px_semaphore_free - Free up a semaphore for re-use                    */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   void px_semaphore_free(SEMAPHORE sem)                               */
/*                                                                       */
/*                                                                       */
/* Description:                                                          */
/*   This function release a semaphore back to the pool of available     */
/*   semaphores and mutexes so it can be reused by px_semaphore_alloc(). */
/*   px_mutex_alloc().                                                   */
/*                                                                       */
/* Returns:                                                              */
/*   Nothing                                                             */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/* Free a semaphore.                                                     */
/*                                                                       */
/* SEMAPHORE sig = px_semaphore_alloc(0);                                */
/*                                                                       */
/*  px_semaphore_free(sig);                                              */
/*                                                                       */
/*                                                                       */


void px_semaphore_free(SEMAPHORE sem)
{
    TASK t;

    kernel_enter();
    sem->value = SEM_UNASSIGNED;

    while (sem->task_list)
    {
        t = (TASK) sem->task_list;
        if (t)
        {
            semlist_remove(sem, t); /* remove from the semaphore list if on it */
            timerlist_remove(t);    /* remove from the timer list if on it */
            runlist_add(t);         /* run it if runnable */
            t->sem = 0;
        }
    }
    kernel_exit();
}

/* px_semaphore_set - Increment semaphore's counter (signal it)          */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   void px_semaphore_set(SEMAPHORE sem)                                */
/*                                                                       */
/*                                                                       */
/* Description:                                                          */
/*   This function signals a semaphore by incrementing its count. It may */
/*   be called from interrupt service routines.                          */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*   Nothing                                                             */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/* Signal a semaphore.                                                   */
/*                                                                       */
/* SEMAPHORE sig = px_semaphore_alloc(0);                                */
/*                                                                       */
/*  px_semaphore_set(sig);                                               */
/*                                                                       */
/*                                                                       */
void _px_semaphore_set(SEMAPHORE sem)
{
    TASK t;

    if (!sem)
        return;

    t = (TASK) sem->task_list;
    if (t)  /* if there are tasks blocked on this signal, wake the first */
    {
        timerlist_remove(t);
        semlist_remove(sem, t);
        runlist_add(t);
    }
    else
    {
        sem->value++;
    }
}


void px_semaphore_set(SEMAPHORE sem)
{
    KS_INTERRUPT_CONTEXT sp;  /* We'll be push/popping interrupts */

    if (!sem)
        return;

    sp = ks_splx();     /* Disable and  push interrupts - this protects both */
                        /*  the semaphore queue and sem from race conditions */
    if (in_kernel)      /* in_kernel is set whenever a function is modifying the */
    {                   /*  task lists (run_list, timer_list, etc.) */
        enqueue_semaphore(sem); /* all enqueued semaphores will be signaled */
    }                           /*  when kernel_exit is called */
    else
    {
        _px_semaphore_set(sem);
        if (!px_isr_depth && call_yield)
        {
            TaskSleep();    /* if the signal causes currentTask to be preempted, */
        }                   /*  we want to yield right away */
    }
    ks_spl(sp);
}


/* px_semaphore_clear - Clear a semaphore's counter              */
/*                                                               */
/* Summary:                                                      */
/*   #include "rtpx.h"                                           */
/*                                                               */
/*   void px_semaphore_clear(SEMAPHORE sem)                      */
/*                                                               */
/*                                                               */
/* Description:                                                  */
/*   This function clears a semaphore by zeroeing its count.     */
/*   You would typically call this routine to clear any residual */
/*   signals before you execute a command to a device that will  */
/*   ultimately cause the semaphore to be signalled.             */
/*                                                               */
/* Returns:                                                      */
/*   Nothing                                                     */
/*                                                               */
/* Example:                                                      */
/*                                                               */
/* Clear a semaphore.                                            */
/*                                                               */
/* SEMAPHORE sig = px_semaphore_alloc(0);                        */
/*                                                               */
/*  px_semaphore_clear(sig);                                     */
/*                                                               */
/*                                                               */


void px_semaphore_clear(SEMAPHORE sem)
{
    if (!sem)
        return;
    while (_px_semaphore_wait(sem, 0, FALSE));
}


/* px_semaphore_wait - Wait for a semaphore to be signalled.             */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   BOOLEAN px_semaphore_wait(SEMAPHORE sem, word timeout)              */
/*      sem     - The semaphore handle for px_semaphore_alloc()          */
/*      timeout - How long to wait in clock ticks. 0 means just          */
/*      test/decrement and return immediately. RTPX_INF means            */
/*      block forever or until the semaphore has been signalled.         */
/*                                                                       */
/* Description:                                                          */
/*   This function tests a semaphore to see if it has been signalled and */
/*   decrements its counter.                                             */
/*                                                                       */
/* Returns:                                                              */
/*   TRUE if the semaphore is signalled otherwise FALSE.                 */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/*  Use a semaphore as a device operation complete signal.               */
/*                                                                       */
/* SEMAPHORE sig = px_semaphore_alloc(0);                                */
/*                                                                       */
/*  px_semaphore_clear(sig);                                             */
/*                                                                       */
/*                                                                       */
/*  start_device();                                                      */
/*                                                                       */
/*  if (!px_semaphore_wait(sig, px_ticks_per_second()))                  */
/*      printf("Device timed out after one second\n");                   */
/*                                                                       */
/*                                                                       */

// This disables interrupts for too long. Using kernel enter/exit
// pairs would be better
//
BOOLEAN _px_semaphore_wait(SEMAPHORE sem, word timeout, BOOLEAN mutex)
{
    /* Check if already notified    */
    irq_disable();      /* so sem won't change while we're looking at it */

    if (sem->value > 0)         /* if already notified, return immediately */
    {
        if (mutex)
            sem->value = 0;
        else
            sem->value--;       /* claim sem ==> return TRUE */
        irq_enable();

        return (TRUE);
    }
#if (defined(RTPX_NEW))
    irq_enable();
#endif

    /* If non-blocking, return failure */
    if (timeout)
    {
#if (defined(RTPX_NEW))
        kernel_enter();
#endif

        /* Set up to block */
        currentTask->sem = sem;
        semlist_add(sem, currentTask);

        runlist_remove(currentTask);
        currentTask->time = (dword) timeout;

        /* Block with a timeout */
        if (timeout != RTPX_INF)
        {
            timerlist_add(currentTask);
        }

#if (defined(RTPX_NEW))
        kernel_exit();
#else
        TaskSleep();
#endif

        if (currentTask->time != 0) /* if the block times out, */
        {                                       /*  currentTask->time == 0 */
#if (!defined(RTPX_NEW))
            irq_enable();       // Bug fix 3/17/1999 - tpa
#endif
            return (TRUE);
        }

#if (defined(RTPX_NEW))
        kernel_enter();
#endif
        semlist_remove(sem, currentTask); /* remove from the semaphore */
#if (defined(RTPX_NEW))
        kernel_exit();
#endif
    }
#if (!defined(RTPX_NEW))
    irq_enable();
#endif
    return (FALSE);
}

BOOLEAN px_semaphore_wait(SEMAPHORE sem, word timeout)
{
    if (!sem)
        return TRUE;
    return(_px_semaphore_wait( sem, timeout, FALSE));
}


/* px_mutex_alloc - Allocate a mutex (binary) semaphore handle            */
/*                                                                        */
/* Summary:                                                               */
/*   #include "rtpx.h"                                                    */
/*                                                                        */
/*   SEMAPHORE px_mutex_alloc()                                           */
/*                                                                        */
/*                                                                        */
/* Description:                                                           */
/*   This function allocates a mutex semaphore from the pool of available */
/*   semaphores and mutexes (default 255). And sets it's initial value to */
/*   available.                                                           */
/*                                                                        */
/*                                                                        */
/*                                                                        */
/* Returns:                                                               */
/*   A mutex semaphore handle or zero if none are available               */
/*                                                                        */
/* Example:                                                               */
/*                                                                        */
/* Create a mutex semaphore.                                              */
/*                                                                        */
/* MUTEX resource = px_mutex_alloc();                                     */
/*                                                                        */


MUTEX px_mutex_alloc(void)
{
    return (px_semaphore_alloc(1));
}


/* px_mutex_free - Free up a mutex semaphore for re-use                    */
/*                                                                         */
/* Summary:                                                                */
/*   #include "rtpx.h"                                                     */
/*                                                                         */
/*   void px_mutex_free(MUTEX resource)                                    */
/*                                                                         */
/*                                                                         */
/* Description:                                                            */
/*   This function release a mutex semaphore back to the pool of available */
/*   semaphores and mutexes so it can be reused by px_semaphore_alloc() or */
/*   px_mutex_alloc().                                                     */
/*                                                                         */
/*                                                                         */
/* Returns:                                                                */
/*   Nothing                                                               */
/*                                                                         */
/* Example:                                                                */
/*                                                                         */
/* Free a mutex semaphore.                                                 */
/*                                                                         */
/* MUTEX resource = px_mutex_alloc();                                      */
/*                                                                         */
/*  px_mutex_free(resource);                                               */
/*                                                                         */
/*                                                                         */

void px_mutex_free(MUTEX sem)
{
    px_semaphore_free(sem);
}


/* px_mutex_set - Signal that a resource is available                    */
/*                                                                       */
/* Summary:                                                              */
/*   #include "rtpx.h"                                                   */
/*                                                                       */
/*   void px_mutex_set(SEMAPHORE sem)                                    */
/*                                                                       */
/*                                                                       */
/* Description:                                                          */
/*   This function signals a semaphore by incrementing its count. It may */
/*   be called from interrupt service routines.                          */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*   Nothing                                                             */
/*                                                                       */
/* Example:                                                              */
/*                                                                       */
/* Release a resource.                                                   */
/*                                                                       */
/* MUTEX resource = px_mutex_alloc();                                    */
/*                                                                       */
/*  px_mutex_set(resource);                                              */
/*                                                                       */
/*                                                                       */


void px_mutex_set(MUTEX sem)
{
    px_semaphore_set(sem);
}

/* px_mutex_wait - Wait for a resource to be available                      */
/*                                                                          */
/* Summary:                                                                 */
/*   #include "rtpx.h"                                                      */
/*                                                                          */
/*   BOOLEAN px_mutex_wait(MUTEX resource, word timeout)                    */
/*      resource    - The semaphore handle for px_semaphore_alloc()         */
/*      timeout     - How long to wait in clock ticks. 0 means just         */
/*      test/decrement and return immediately. RTPX_INF means               */
/*      block forever or until the MUTEX has been released.                 */
/*                                                                          */
/* Description:                                                             */
/*   This function tests a mutex to see if it has become available.         */
/*                                                                          */
/*                                                                          */
/* Returns:                                                                 */
/*   TRUE if the mutex is free, FALSE if it does not become free within the */
/*   time period.                                                           */
/*                                                                          */
/* Example:                                                                 */
/*                                                                          */
/*                                                                          */
/* MUTEX resource = px_mutex_alloc();                                       */
/*                                                                          */
/*                                                                          */
/* while (1)                                                                */
/* {                                                                        */
/*  if (!px_mutex_wait(resource, px_ticks_per_second()))                    */
/*      printf("Resource not available after one second\n");                */
/*  else                                                                    */
/*  {                                                                       */
/*      do_something_exclusive();                                           */
/*                                                                          */
/*      px_mutex_set(resource);                                             */
/*  }                                                                       */

BOOLEAN px_mutex_wait(MUTEX sem, word timeout)
{
    if (!sem)
        return TRUE;
    return(_px_semaphore_wait( sem, timeout, TRUE));
}

void runlist_add(TASK task)
{
    int priority;

    if (task->list_id == NOLIST)
    {
        priority = task->priority;
        task->list_id = RUNLIST;

        /* Insert task into the run list     */
        run_list[priority] = list_add_rear(run_list[priority], ((LIST)task));

        /* Set the bit for this task's priority level */
        group_bm |= task->group_mask;
        *task->subgroup_bm |= task->subgroup_mask;

        /* A new higher priority task is ready to run; schedule a preemption */
        if (priority < top_priority)
        {
            call_yield = 1;
            top_priority = priority;
        }
    }
}

void runlist_remove(TASK task)
{
    int priority;

    if (task->list_id == RUNLIST)
    {
        priority = task->priority;
        task->list_id = NOLIST;
        run_list[priority] = list_remove(run_list[priority], ((LIST)task));

        if (!run_list[priority])
        {
            *task->subgroup_bm &= ~task->subgroup_mask;
            if (*task->subgroup_bm == 0)
                group_bm &= ~task->group_mask;
        }

        if (task == currentTask)
        {
            /* Find the next highest active priority level using our bitmap */
            /* Find the lowest bit in the group_bm flag. IE find the lowest
               group of eight priorities that is runnable */
            top_priority = lowest_bit[group_bm];
            /* Find the lowest bit in this subgroup that is runnable and or
               that with the subgroup number * 8 */
            top_priority = lowest_bit[subgroup_bm[top_priority]] | (top_priority << 3);

            call_yield = 1;
        }
    }
}

void timerlist_add(TASK task)
{
TASK t;

  if (task->list_id == NOLIST)
  {
      task->list_id = TIMERLIST;
      /* Insert task into the run list     */
        /* Clip the sleep time so we won't run into overflow problems */
        if ((task->time != 0) || (taskTime == 0))
        {
            /* We err on the safe side here; it may be okay to just limit
                this value to 2^31 (it is 2^30 here) */
            if (task->time & 0xc0000000ul)
                 task->time = 0x3ffffffful;

            /* Now the time is set to the wakeup time instead of sleep ticks */
            task->time += taskTime;

            /* This is because a time of 0 is interpretted in some places in the
                code (px_semaphore_wait) as the task has woken up */
            if (task->time == 0)
                task->time = 1;
        }
        else
            task->time = taskTime;

        /* Now insert the task into the timer list in order of wakeup time */
        t = (TASK) timer_list;
        if (t)
        {
            do
            {
                /* See if task->time is sooner than t->time */
                /* Since max delta is 0x7ffffff then if the delta between
                   task->time and t->time is > MAX then task time is
                   closer than t->time */
                if ((task->time - t->time) & 0x80000000ul)
                {
                    if (t == (TASK) timer_list)
                        timer_list = ((LIST)&task->links);
                    break;
                }

                t = (TASK) t->links.pnext;
            }
            while (t != (TASK) timer_list);

            t = (TASK) list_add_front(((LIST)&t->links), ((LIST)&task->links));
        }
        else
          timer_list = list_add_rear(timer_list, ((LIST)&task->links));
   }
}

void timerlist_remove(TASK task)
{
  if (task->list_id == TIMERLIST)
  {
      task->list_id = NOLIST;
      timer_list = list_remove(timer_list, ((LIST)task));
  }
}

void semlist_add(SEMAPHORE sem, TASK task)
{
  if (task->list2_id == NOLIST)
  {
      task->list2_id = SEMAPHORELIST;
      sem->task_list = list2_add_rear(sem->task_list, ((LIST)task));
   }
}

void semlist_remove(SEMAPHORE sem, TASK task)
{
  if (task->list2_id == SEMAPHORELIST)
  {
      task->list2_id = NOLIST;
      sem->task_list = list2_remove(sem->task_list, ((LIST)task));
  }
}


#if (defined(MC68K))
#ifndef GetSp
long GetSp(void)
{
#if (SDS || MRI)
    asm( "   Move.L   A7,D0",
         "   AddQ.L   #4,D0" ); // drop immediate return
#else
#error: implement the above code for your compiler
#endif
}
#endif // ifndef GetSp

void TaskSleep(void)
{
#if (SDS || MRI)
    asm( "   MoveM.L  A0-A6/D0-D7,-(A7)" );
    asm( "   Move   SR,-(A7)" );
    asm( "   OrI    #0700h,SR");
    TaskYield();
    asm( "   Move   (A7)+,SR" );
    asm( "   MoveM.L  (A7)+,A0-A6/D0-D7" );
#else
#error: implement the above code for your compiler
#endif
}

#endif

/* TaskYield is always entered with interrupts disabled to prevent re-entry */
void KS_LOADS TaskYield (void)
{
    if (!px_running)
        return;

    if (currentTask)    /* currentTask will be NULL the first time TaskYield is */
    {                       /* called AND whenever the current task has been deleted */

    /* Save the current stack pointer (and base pointer for intel) into
       the tack control block */
#if (defined(_MSC_VER) || defined(__BORLANDC__))
#if (IS_MS_PM || IS_BCC_PM)
        __asm {
            mov eax, dword ptr currentTask
            mov dword ptr [eax+20], ebp
            mov dword ptr [eax+16], esp
        }
#else
        __asm {
            les si, dword ptr ds:currentTask
            mov word ptr es:16[si], ss
            mov word ptr es:18[si], sp
            mov word ptr es:20[si], bp
        }
#endif
#else
        GetSp();
#endif
    }

    call_yield = 0;
    /* Get the first task in the list at the highest priority */
    currentTask = (TASK) run_list[top_priority];
    /* shuffle the list to have round robin scheduking */
    run_list[top_priority] = run_list[top_priority]->pnext; /* round-robin */

    /* Modify the stack pointer with the stack value stored in current task */
#if (defined(_MSC_VER) || defined(__BORLANDC__))
#if (IS_MS_PM || IS_BCC_PM)
    __asm {
        mov eax, dword ptr currentTask
        mov ebp, dword ptr [eax+20]
        mov esp, dword ptr [eax+16]
    }
#else
    __asm {
        les si, dword ptr ds:currentTask
        mov bp, word ptr es:20[si]
        mov ax, word ptr es:16[si]
        mov ss, ax
        mov sp, word ptr es:18[si]
    }
#endif
#else
    SetSp();
#endif

    /* If its the first time in for this task call its entry point */
    if (currentTask->func)
    {
        currentTask->init_func = currentTask->func;
        currentTask->func = 0;
        irq_enable();
        (*currentTask->init_func) ();
        /* If the task returns just delete it */
        px_delete_task();
    }
}

void tic_handler(void)
{
    TASK task;
    TASK next_task;
    int  tasks_processed = 0;

    task = (TASK) timer_list;

    /* Because the timer list is sorted in wakeup time order, we need only
        wake up tasks until one is not ready yet */
    while (task)
    {
        if ((taskTime - task->time) & 0x80000000ul)
            break;

        /* This gives us an upper bound on the time spend in the timer ISR */
        if (tasks_processed > 10) // tbd - make this a configuration option
        {
            process_timer_interrupt++;
            break;
        }

        next_task = (TASK) task->links.pnext;
        if (next_task == (TASK) timer_list /*task*/)
            next_task = 0;

        task->time = 0;
        timerlist_remove(task);
        runlist_add(task);
        task = next_task;
        tasks_processed++;
    }

    /* Handle timeslice expiration here */
    if (currentTask && px_running)
    {
        if (currentTask->time_to_run && currentTask->time_slice)
        {
            currentTask->time_to_run--;
            if (currentTask->time_to_run == 0)
            {
                if (currentTask != (TASK) run_list[top_priority])
                    call_yield = 1;
                currentTask->time_to_run = currentTask->time_slice;
            }
        }
    }
}

void KS_LOADS TaskInterrupt (void)
{
    KS_INTERRUPT_CONTEXT sp;  /* We'll be push/popping interrupts */

    taskTime++;

#if (RTPX_TRIAL)
    /* Set trial version of RT-PX to quit after 10 minutes */
    if (taskTime >= px_ticks_per_second()*TRIAL_TIMEOUT)
    {
        px_exit();
    }
#endif /* RTPX_TRIAL */

    sp = ks_splx();   /* Disable and push interrupts */
    if (in_kernel)      /* someone is modifying the task lists */
        process_timer_interrupt++; /* tic_handler will be called from kernel_exit() */
    else
        tic_handler();
    ks_spl(sp);
}

/* Called when px_semaphore_set is called but we can't set the semaphore */
/* because someone is in the kernel */
void enqueue_semaphore(SEMAPHORE s)
{
    int tmp = semaphore_q_writeptr;

    tmp = (tmp == SEMAPHORE_Q_SIZE - 1)? (0): (tmp + 1);
    if (tmp != semaphore_q_readptr)
    {
        semaphore_q_array[semaphore_q_writeptr] = s;
        semaphore_q_writeptr = tmp;
    }
    else
    {
#if (defined(ERTFS_SA))
    tm_printf("RTPX Semaphore Queue full");
#else
    DEBUG_ERROR("RTPX Semaphore Queue full",NOVAR,0,0);
#endif
    }
}

void kernel_enter(void)
{
    irq_disable();
    in_kernel = 1;
#if (RTPX_PREEMPTIVE)
    px_preempt_off++;
#endif
    irq_enable();
}

void kernel_exit(void)
{
    irq_disable();

    /* Signal all semaphores that were signaled while we were in the kernel */
    while (semaphore_q_readptr != semaphore_q_writeptr)
    {
        _px_semaphore_set(semaphore_q_array[semaphore_q_readptr]);
        semaphore_q_readptr = (semaphore_q_readptr == SEMAPHORE_Q_SIZE - 1)?
            (0)
        :
            (semaphore_q_readptr+1);
    }

    /* Process any timer ticks we missed while in the kernel */
    while (process_timer_interrupt > 0)
    {
        process_timer_interrupt--;
        tic_handler();
    }

    in_kernel = 0;

#if (RTPX_PREEMPTIVE)
    px_preempt_off--;

    if (!px_preempt_off && call_yield)
#else
    if (call_yield)
#endif
    {
        TaskSleep();    /* preempt if necessary */
    }

    irq_enable();
}

/* px_preempt_resume() - Enable preemptive multitasking                    */
/*                                                                         */
/*   This function enables preemptive task switching in RTPX.                  */
/*                                                                                            */
/*   Returns nothing                                                       */
/*                                                                         */
void px_preempt_resume(void)
{
#if (RTPX_PREEMPTIVE)
    irq_disable();
    if (px_preempt_off) px_preempt_off--;
    if (!px_preempt_off && call_yield)      // If we should have yielded, but
    {                                                   //  couldn't because preemption was
        TaskSleep();                                //  off, yield now.
    }
    irq_enable();
#endif
}

/* px_preempt_suspend() - Disable preemptive multitasking                  */
/*                                                                         */
/*   This function disables preemptive task switching in RTPX.             */
/*                                                                         */
/*   Returns:                                                              */
/*     Previous preemption mode (ON/OFF)                                   */
/*                                                                         */
void px_preempt_suspend(void)
{
#if (RTPX_PREEMPTIVE)
    irq_disable();      // this operation must be atomic
    px_preempt_off++;
    irq_enable();
#endif
}

/* This must be called by all ISRs before interrupts are re-enabled */

void px_isr_enter(void)
{
    px_isr_depth++; //  Don't need to disable irqs before while we do this
                            // because we're doing it before they're re-enabled
}

/* This must be called by all ISRs before the CPU context is restored and
   the ISR returns */

void px_isr_exit(void)
{
    irq_disable();
    px_isr_depth--;
#if (RTPX_PREEMPTIVE)
    if (!px_preempt_off && call_yield && !px_isr_depth)
    {
        TaskYield();
    }
#endif
}

/* px_set_timeslice - Set a time slice value for a task                    */
/* Summary:                                                                */
/* #include "rtpx.h"                                                       */
/*                                                                         */
/*   void px_set_timeslice(TASK task, int new_timeslice)                   */
/*   TASK task - Task whose time slice to set, NULL for currentTask        */
/*   int       - new time slice                                            */
/*                                                                         */
/* Description:                                                            */
/*   This function sets the time (in clock ticks) that the given           */
/*   task will be allowed to run before yielding.  This value is           */
/*   reset each time the task is switched into.                            */
/*                                                                         */
/* Returns:                                                                */
/*   Nothing                                                               */

void px_set_timeslice(TASK task, word new_timeslice)
{
    irq_disable();
    if (task == 0) {
        task = currentTask;
    }

    task->time_slice = new_timeslice;
    irq_enable();
}

#if (RTPX_BENCHMARK)
static byte _bstack1[700],_bstack2[700];
static dword task_switches;
static dword task_switches1;
static dword task_switches2;
static SEMAPHORE signal1;
static TASK task1,task2,task3;
static byte rtpx_test_stack[700];
static int rtpx_test_go;

static void _bench_fn1(void);
static void _bench_fn2(void);
static void _bench_report(void);

void rtpx_benchmark(void)
{
    DEBUG_ERROR("Running semaphore task switch test for 64 seconds between two tasks...",NOVAR,0,0);
    signal1 = px_semaphore_alloc(0);
    task3 = px_task_create("TASK3",(TASK_FUNC)_bench_report,0,TRUE,700,&rtpx_test_stack[0]);
    px_semaphore_free(signal1);
//  DEBUG_ERROR("Average task switches per second: ",EBS_INT1,task_switches,0);
    tm_printf("Average task switches per second: %l\n",task_switches);
    tm_printf("Average task switch time: %l ns\n",1000000000L/task_switches);
}

void _bench_fn1(void)
{
    task_switches1 = 0;
    while(rtpx_test_go)
    {
        px_semaphore_wait(signal1,RTPX_INF);
//      px_yield();
        task_switches1++;
    }
}

void _bench_fn2(void)
{
    task_switches2 = 0;
    while(rtpx_test_go)
    {
        task_switches2++;
//      px_yield();
        px_semaphore_set(signal1);
    }
}

void _bench_report(void)
{
    rtpx_test_go = 1;

    /* Try to eliminate some error from the test by sleeping for 1 tick */
    px_sleep(1);

    task2 = px_task_create("TASK2",(TASK_FUNC)_bench_fn2,3,TRUE,700,&_bstack2[0]);
    task1 = px_task_create("TASK1",(TASK_FUNC)_bench_fn1,2,TRUE,700,&_bstack1[0]);

    px_sleep(px_ticks_per_second() << 6);

    px_preempt_suspend();

    task_switches = task_switches1 + task_switches2;
    task_switches >>= 6;

    rtpx_test_go = 0;
    px_preempt_resume();
}
#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
