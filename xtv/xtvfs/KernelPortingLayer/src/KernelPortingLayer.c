#include "xporting.h"
#include "xtvtypes.h"
#include "xtvfs_xdebug.h"

#include <linux/version.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,25)
#include <linux/semaphore.h>
#else
#include <asm/semaphore.h>
#endif
#include <asm/current.h>
#include <linux/param.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/kthread.h>
#include <linux/kernel.h>

XDEBUG_DEFINE_FILE("KernelPortingLayer.c",XFS)

/* a structure to store all information we need
   for our thread */
typedef struct kernelThread
{
	/* The linux task structure of thread */
	struct task_struct *p_thread;

    /* NDS_OS_MAIN_FUNCTION */ 
    void (*nds_main_func)(void*);
} KernelThread;

#define MAX_SEMAPHORES 16
static int		s_current_sem = 0;
static struct semaphore s_sem[MAX_SEMAPHORES];

/* the variable that contains the thread data */
/* only one thread !!! */
static KernelThread s_thread;
static char* s_stack;
static int   s_stack_current;
static int   s_stack_size;
static int   s_queue_item_size;
static void* s_queue_sem;

/* prototype for the thread function */
static int thread_func(void *kthread);

#ifdef XPORT_DEBUG
#define DebugOut printk
#else
static inline void DebugOut(char* f, ...){};
#endif

/**************************************************
 *   X_NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************

 *  Return values:
 *  NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	int stat = X_NDS_OS_STATUS_FAIL;
	int ind; 
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i)\n", sem_handle, init_val);
	X_NDS_OS_Enter_Critical();
	if(s_current_sem < MAX_SEMAPHORES){
	  ind = s_current_sem++;
		*sem_handle = (void *)ind;
		X_NDS_OS_Exit_Critical();
		sema_init(&s_sem[ind], init_val);
		stat = X_NDS_OS_STATUS_OK;
	} else {
		X_NDS_OS_Exit_Critical();
		printk("X_NDS_OS_CreateSemaphore: MAX_SEMAPHORES = %d semaphores was created before, no more could be created !!!!! \n", MAX_SEMAPHORES);
	}
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i) -> %lu, stat = %d\n", 
				sem_handle, init_val, *((unsigned long*)sem_handle), stat);
	return stat;
}

/**************************************************
 *   X_NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	unsigned long i = (unsigned long)sem_handle;
	DebugOut("NDS_OS_ReleaseSemaphore(%lu)\n", i);
	if(i >= MAX_SEMAPHORES)
	  return X_NDS_OS_STATUS_FAIL;
	up(&s_sem[i]);
	DebugOut("NDS_OS_ReleaseSemaphore(%lu): released it\n", i);
	return X_NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_RequestSemaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 */
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	unsigned long i = (unsigned long)sem_handle;
	int ret = X_NDS_OS_STATUS_FAIL;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_RequestSemaphore);
	DebugOut("X_NDS_OS_RequestSemaphore(%lu)\n", i);
	XERR_GO(i < MAX_SEMAPHORES);
/*	we don't check result of down, so inerruptible + signal lead 
	to errors. So we don't use interruptible */
	down(&s_sem[i]);
	DebugOut("X_NDS_OS_RequestSemaphore(%lu): got it\n", i);
	ret = NDS_OS_STATUS_OK;
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(ret == NDS_OS_STATUS_OK);
	return ret;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,27))	/* previous versions have no down_timeout */

/**************************************************
 * Stops task execution until semaphore is released or timeout expire. 
 On exit semaphore is locked.
 **************************************************
 * Parameters: 
 	sem_handle - in - handle of semaphore
 	timeout	    - in - max count of ticks to wait for semaphore 
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 *  X_NDS_OS_STATUS_TIMEOUT - timeout expaired before the semaphore release
 */
int X_NDS_OS_RequestSemaphoreWithTimeout (void *sem_handle, unsigned long timeout)
{
	unsigned long i = (unsigned long)sem_handle;
	int res, ret = X_NDS_OS_STATUS_FAIL;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_RequestSemaphoreWithTimeout);
	XERR_GO(i < MAX_SEMAPHORES);
	res = down_timeout(&s_sem[i], timeout);
	ret = res ? X_NDS_OS_STATUS_TIMEOUT : NDS_OS_STATUS_OK;
XDEBUG_EXIT_POINT
	return ret;
}
#endif
/**************************************************
 *   X_NDS_OS_Enter_Critical, X_NDS_OS_Exit_Critical

 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */
static struct semaphore s_sem_crit;
void X_NDS_OS_Enter_Critical(void)
{
static int	is_initialzed = 0;

	DebugOut("X_NDS_OS_Enter_Critical()\n");
	if (!is_initialzed) {
		sema_init(&s_sem_crit, 1);
		is_initialzed = 1;
#ifdef DEBUG
		printk("\n X_NDS_OS_Enter_Critical initialized");
#endif
	}
	if(down_interruptible(&s_sem_crit)){
#ifdef DEBUG
		printk("\n" KERN_ERR " X_NDS_OS_Enter_Critical down failed !!!!!");
#endif
	}
}

void X_NDS_OS_Exit_Critical(void)
{
	DebugOut("X_NDS_OS_Exit_Critical()\n");
	up(&s_sem_crit);
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Time_Tick_Per_Sec(void)
{
    return HZ;
}


/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
void X_NDS_OS_Time_Delay (unsigned long delay)
{
	long ret;
	set_current_state(TASK_INTERRUPTIBLE);
	ret = schedule_timeout (delay);
	if(ret > 0){
		printk("\n X_NDS_OS_Time_Delay: delay = %lu, ret = %ld !!!!!", delay, ret);
	}
}


/**************************************************
 *   X_NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */
unsigned long X_NDS_OS_Get_Time_In_Ticks (void)
{
	return jiffies;
}

/**************************************************
 *    X_NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbrivation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in bytes
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if task was successfully created
 *  NDS_OS_STATUS_FAIL  - if task was not created for any reason.
 **** ATTENTION 2 limitations :
 * 1. Only 1 task createad
 * 2. Inplace of queue make stack
 */

int X_NDS_OS_CreateProcess (
		char                  *process_abbrivation,
		X_NDS_OS_MAIN_FUNCTION  *task_main_function,
		int                   priority_index,
		unsigned long         stack_size,
		unsigned long         queue_size,
		int                   queue_item_size,
		unsigned long         *process_handle)
{
  DebugOut("X_NDS_OS_CreateProcess:started \n");
  s_thread.nds_main_func = task_main_function;
  /* First create the semaphore for the thread messages */
  X_NDS_OS_CreateSemaphore(&s_queue_sem, 0);  
  /* create new kernel threads */
  s_thread.p_thread = kthread_run(thread_func, &s_thread, process_abbrivation);
  /* create stack, in place of queue */
  s_stack_size = queue_item_size * queue_size;
  s_stack = (char*)kmalloc(s_stack_size, 0);
  s_stack_current = s_stack_size;
  s_queue_item_size = queue_item_size;
  /* The new thread waits (in a loop+delay) for the process_handle initialization
        and now we initialize it and let the thread keep running */
  *process_handle = (unsigned long)s_stack;		
  DebugOut("X_NDS_OS_CreateProcess:s_stack = 0x%p \n", s_stack );
  return NDS_OS_STATUS_OK;
}

/* this is the thread function that we are executing */
static int thread_func(void *vthread)
{
	KernelThread* kthread = (KernelThread*)vthread;

	/* lock_kernel(); is not implemented in newest kernels. really is not needed because we create only the deletion task and in this plase we have only one thread. */
		
	/* fill in thread structure */
	kthread->p_thread = current;
		
	/* set signal mask to what we want to respond */
	siginitsetinv(&current->blocked, sigmask(SIGTERM)|sigmask(SIGKILL)|sigmask(SIGINT));
			
	/* unlock_kernel(); is not implemented in newest kernels */	

	/* run the specific code */
	kthread->nds_main_func(0);

	/* If we arrived here - the thread stopped */
	kthread->p_thread = NULL;
	complete_and_exit(0, 0);

	return 0;
}

/**************************************************
 *   X_NDS_OS_Send_MessageEx
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 **** ATTENTION 2 limitations :
 * 1. Only 1 task createad
 * 2. Inplace of queue use stack
 */
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void* message, int item_size)
{
	DebugOut("X_NDS_OS_Send_Message(%lu, %p)\n", process_handle, message);
	X_NDS_OS_Enter_Critical();
	if(!s_stack_current)
	{
	    X_NDS_OS_Exit_Critical();
		printk("X_NDS_OS_Send_Message(%lu, %p) FAILED\n", process_handle, message);
		return NDS_OS_STATUS_FAIL;
	}
	s_stack_current -= s_queue_item_size;
	memcpy(&s_stack[s_stack_current], message, s_queue_item_size);
	X_NDS_OS_Exit_Critical();
	X_NDS_OS_ReleaseSemaphore(s_queue_sem);
	DebugOut("X_NDS_OS_Send_Message(%lu, %p) done\n", process_handle, message);
	return NDS_OS_STATUS_OK;
}

/**************************************************
 *   X_NDS_OS_Get_MessageEx
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */
int X_NDS_OS_Get_MessageEx (unsigned long process_handle, void *message, int max_len)
{
    int ret;
	DebugOut("X_NDS_OS_Get_Message(%lu, %p)\n", process_handle, message);

	if(max_len > s_queue_item_size)
	  max_len = s_queue_item_size;
	DebugOut("X_NDS_OS_Get_Message wait semaphore \n");
	ret = X_NDS_OS_RequestSemaphore(s_queue_sem);
	if(ret){
	  DebugOut("X_NDS_OS_Get_Message semaphore error \n");
	  return ret;
	}
	DebugOut("X_NDS_OS_Get_Message got semaphore \n");
	X_NDS_OS_Enter_Critical();
	if((s_stack_current + s_queue_item_size) > s_stack_size)
	{
	    X_NDS_OS_Exit_Critical();
		DebugOut("X_NDS_OS_Get_Message(%lu, %p) FAILED\n", process_handle, message);
		DebugOut("X_NDS_OS_Get_Message(s_stack_current=%d + s_queue_item_size=%d) > s_stack_size=%d\n",
		s_stack_current, s_queue_item_size, s_stack_size);
		return NDS_OS_STATUS_FAIL;
	}
	memcpy( message, &s_stack[s_stack_current], max_len);
	s_stack_current += s_queue_item_size;
	X_NDS_OS_Exit_Critical();
	DebugOut("X_NDS_OS_Get_Message(%lu, %p) done \n", process_handle, message);
	return NDS_OS_STATUS_OK;
}

unsigned long X_NDS_OS_Get_Task_Handle (void)
{
	return (unsigned long) current;
}


/**************************************************
*    X_NDS_OS_DeleteProcess
**************************************************
* Is called to delete process and free all the resources that where alloacted during the creation
   of the process.
**************************************************
* Parameters  process_handle - process handle (as returned by X_NDS_OS_CreateProcess
*
**************************************************
*  Return values:
*  STATUS_OK    - if task was successfully created
*  STATUS_FAIL  - if task was not created for any reason.
*/


int XtvfsDeleteProcess (unsigned long			process_handle)
{
	int res = 0;
  	s_stack_size = 0;
	
    if (s_thread.p_thread == NULL){
                DebugOut("X_NDS_OS_DeleteProcess: killing non existing thread!!!\n");
    } else {
		res = kthread_stop(s_thread.p_thread);
	}

  	kfree(s_stack);
  	s_stack = 0;
  	X_NDS_OS_ReleaseSemaphore(s_queue_sem);
  	DebugOut("X_NDS_OS_DeleteProcess:s_stack = 0x%p, process_handle = 0x%lx \n", s_stack, process_handle );
	return 0;
}

int X_NDS_OS_DeleteAllSemaphores (void)
{
	DebugOut("X_NDS_OS_DeleteAllSemaphores\n");
	s_current_sem = 0;
	return NDS_OS_STATUS_OK;
}



/**************************************************
 *   X_NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */
/*
void X_NDS_OS_Time_Delay (unsigned long delay)
{
  interruptible_sleep_on_timeout(&kthread->queue, delay);
}
*/

