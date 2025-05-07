#ifdef FAT_SUPPORT

#ifndef __RTPX__
#define __RTPX__ 1

#define RTPX_DEBUG_LOG      0

#define RTPX_BENCHMARK      0
#ifndef RTPX_PREEMPTIVE
#define RTPX_PREEMPTIVE    1   /* set to 1 to turn on preemption */
#endif
#define RTPX_INTERRUPT      0   /* Don't turn this on */
#define RTPX_TRIAL          0

#if (RTPX_TRIAL)
/* Allowed running time in seconds for trial version */
#define TRIAL_TIMEOUT       600
#endif

#define RTPX_INF 0xffff
#if (defined(ERTFS_SA))
#include <mwpcdisk.h>
#else
#include "ostype.h"
#include "osenv.h"
#endif

/* Add a special "load data segment" modifier for real mode rtpx */
#if (defined(__BORLANDC__) || defined(__WATCOMC__) || defined(_MSC_VER))
#if (IS_MS_PM || IS_BCC_PM || IS_WC_PM) 
#define KS_LOADS
#else
#define KS_LOADS _loadds
#endif
#else
#define KS_LOADS
#endif

typedef struct TASK_STRUCT KS_FAR * TASK;
#define MUTEX SEMAPHORE
typedef void (* TASK_FUNC) (void);
typedef  unsigned short TASK_MSG;
typedef void (KS_FAR *PX_ISR_POINTER)(void);

/* *********************************************************************    */
/* POS_LIST                                                                 */
/* *********************************************************************    */

typedef struct rtpx_list 
{
    struct rtpx_list KS_FAR *pnext;
    struct rtpx_list KS_FAR *pprev;
    struct rtpx_list KS_FAR *pnext2;
    struct rtpx_list KS_FAR *pprev2;
} RTPX_LIST;
typedef struct rtpx_list KS_FAR * LIST;   /* pointer to a list (list head) */

// NOTE: The following can hurt performance.
#define RTPX_DEBUG 0
#define RTPX_DEBUG_STACK    0

#define RTPX_TASK_NAME_LEN   10

struct TASK_STRUCT
    {
    /* stack preceeds this structure    */
    /* the position of the next 4 entries cannot be changed; the assembly
        routine GetSp and SetSp as well as RTPX_LISTS requires them not
        to be moved */
    RTPX_LIST links;
#if (SH1)
    dword rtpx_r15;
    dword rtpx_r14;
#elif (RTPXMSP0 || defined(RTPXWCP0) || defined(RTPXBCP0) || RTPXMSE1 || defined(RTPXBCE1))   // if (SEGMENTED_MEMORY) or if (DOS)
    word  rtpx_ss;      /* Stack segment */
    word  rtpx_sp;      /* Stack pointer */
    word  rtpx_bp;      /* Base pointer  */
#elif (defined(MC68K))
    long  stackp;
#elif (RTPXMSRT || defined(RTPXBCRT) || RTPXMSLL || defined(RTPXBCLL) || LL386 || DJGPP)
    dword rtpx_sp;      /* Stack pointer */
    dword rtpx_bp;          /* Base pointer */
#else
#error Declare variables to hold stack register(s)
#endif
  
/* Which list is it on    */
#define NOLIST          0
#define RUNLIST         1
#define TIMERLIST       2
#define SEMAPHORELIST   3
    int list_id;                      /* List id for Timer and run list */
    int list2_id;                     /* List id for semaphore list */
    dword owner;
    dword  time;
    int priority;
    word time_slice;
    word time_to_run;
    byte group_mask;
    byte subgroup_mask;
    byte *subgroup_bm;
    TASK_FUNC func;                  /* Task function, called once at startup, zeroed after that */
    TASK_FUNC init_func;             /* Starting point. Saved after executed */
#if (RTPX_DEBUG)
    char name[RTPX_TASK_NAME_LEN];
    char current_call[20];
    char last_call[20];
    int stack_size;
    int stack_depth;
    char task_name[16];
#endif
#if (RTPX_DEBUG_LOG)
    int task_id;                            /* unique task id for debug purposes */
#endif
    struct _semaphore * sem;         /* Ptr to semaphore task is waiting on; 0 of none */
    void * user;                     /* for the user to use... */
    };

typedef struct _semaphore
{
    int value;
    LIST task_list;
} _SEMAPHORE;
typedef struct _semaphore * SEMAPHORE; 




extern dword taskTime;
extern TASK currentTask;
#define SETUP_USER(ptr)         currentTask->user = (void *) (ptr)
#define GET_USER                ((volatile TASK) currentTask)->user

void TaskInit(void);
TASK TaskCreate(dword owner, TASK_FUNC func, int priority, BOOLEAN start, int stack, unsigned char *stack_base);
void KS_FAR TaskSleep(void); /* Sleep until something is runnable */
dword TaskGetCurrent (void);
TASK TaskGetCurrentHandle(void);
void TaskDelete(void);
SEMAPHORE TaskSemaphoreCreate(int initial);
void TaskSemaphoreDestroy(SEMAPHORE sem);
void TaskSemaphoreNotify(SEMAPHORE sem);
void TaskSemaphoreClear(SEMAPHORE sem);
BOOLEAN TaskSemaphoreWait(SEMAPHORE sem, word timeout, BOOLEAN ismutex);
void Task_Yield(void);
void Task_Sleep(dword timeout);

void KS_LOADS TaskYield(void);

void TaskSuspend(TASK task);

void TaskResume(TASK task);


void px_init(void);
void px_run(void);
void px_exit(void);
dword px_get_ticks(void);
TASK px_task_create(char *name, TASK_FUNC func, int priority, BOOLEAN start, int stack, PFBYTE stack_base);
void px_task_suspend(TASK task);
void px_sleep(word ticks);
int px_msec_per_tick(void);
int px_ticks_per_second(void);
void px_delete_task(void);
void px_task_resume(TASK task, BOOLEAN yield);
SEMAPHORE px_semaphore_alloc(int initial_value);
void px_semaphore_free(SEMAPHORE sem);
void px_semaphore_set(SEMAPHORE sem);
void px_semaphore_clear(SEMAPHORE sem);
BOOLEAN px_semaphore_wait(SEMAPHORE sem, word timeout);
MUTEX px_mutex_alloc(void);
void px_mutex_free(MUTEX sem);
void px_mutex_set(MUTEX sem);
void px_mutex_clear(MUTEX sem);
BOOLEAN px_mutex_wait(MUTEX sem, word timeout);
TASK px_current_task(void);

TASK_MSG px_message_test(TASK_MSG mask, word timeout);
void px_message_set(TASK task, TASK_MSG message);
void px_message_clear(TASK task, TASK_MSG mask);
void px_reprioritize(TASK task, int new_priority);
void px_yield(void);

void px_preempt_resume(void); 
void px_preempt_suspend(void); 
void px_isr_enter(void);
void px_isr_exit(void);
void px_set_timeslice(TASK task, word new_timeslice);
#if (RTPX_PREEMPTIVE)
void px_set_vect(int irq, PX_ISR_POINTER isr_func);
void px_restore_vect(int irq);
#endif /* RTPX_PREEMPTIVE */
#if (RTPX_BENCHMARK)
void rtpx_benchmark(void);
#endif

#if (!RTPXMSP3 && !defined(RTPXBCP3))
#define RTPX_HIWORD(n) ((word)((dword)(n)>>16) & 0xFFFF)
#define RTPX_LOWORD(n) ((word)(n))
#endif

#define ELEMENTS_OF(array)  (sizeof array / sizeof array [0])


#endif

/* ********************************************************************                      */
/* Task priorities. Two or more tasks may be at the same priority. The lower the number, the */
/* higher the priority                                                                       */

#define TASK_PRIORITY_TTY 3
#define TASK_PRIORITY_ETH 3
#define TASK_PRIORITY_SYNCRX 4
#define TASK_PRIORITY_SYNCTX 3
#define TASK_PRIORITY_LED 2
#define TASK_PRIORITY_QUEUE 1
#define TASK_PRIORITY_MAILBOXRX 3
#define TASK_PRIORITY_MAILBOXTX 3
#define TASK_PRIORITY_TCPIP 3

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/	

