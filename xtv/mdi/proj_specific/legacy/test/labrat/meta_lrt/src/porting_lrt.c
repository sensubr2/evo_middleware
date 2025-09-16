#include <pthread.h>
#include <sys/select.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "xtvtypes.h"
#include <semaphore.h>
#include <stdio.h>
#include "porting.h"


#define X_NDS_MAX_PROC_NAME 10
#define X_NDS_MAX_TASK      32

#define USE_MUTEX 0

/*void xosglue_perror(const char *str);*/

typedef struct Msg
{
    unsigned long size;
    struct Msg *next;
    char data[1];
}
Msg;


typedef struct
{
    Msg *first;
    pthread_mutex_t fMutex;
    pthread_cond_t fCond;
}
MsgQueue;


static MsgQueue *
MsgQueueCreate ()
{
    MsgQueue *q = (MsgQueue *)malloc(sizeof(MsgQueue));
    q->first = NULL;
    pthread_mutex_init(&(q->fMutex), NULL);
    pthread_cond_init(&(q->fCond), NULL);
    return q;
}


static void
MsgQueueSend (MsgQueue *q, void *data, unsigned long len)
{
    Msg *f;

    f = (Msg *)malloc(sizeof(unsigned long) + sizeof(Msg *) + len);
    f->size = len;
    f->next = NULL;

    memcpy(&(f->data[0]), data, len);

    pthread_mutex_lock(&(q->fMutex));

    if(q->first == NULL)
    {
        q->first = f;
    }
    else
    {
        Msg *g = q->first;
        while(g->next)
            g = g->next;
        g->next = f;
    }

    pthread_cond_signal(&(q->fCond));

    pthread_mutex_unlock(&(q->fMutex));
}


static void
MsgQueueReceive (MsgQueue *q, void *data, unsigned long len)
{
    Msg *f;

    pthread_mutex_lock(&(q->fMutex));

    while(q->first == NULL)
    {
        pthread_cond_wait(&(q->fCond), &(q->fMutex));
    }

    f = q->first;
    q->first = f->next;
    memcpy(data, &(f->data[0]), len);
    free(f);

    pthread_mutex_unlock(&(q->fMutex));
}


static void
MsgQueueDestroy (MsgQueue *q)
{
    Msg *f;

    f = q->first;
    while(f)
    {
        Msg *g = f;
        f = f->next;
        free(g);
    }

    pthread_mutex_destroy(&(q->fMutex));
    pthread_cond_destroy(&(q->fCond));
    free(q);
}


typedef struct
{
    enum { NDS_FREE = 0, NDS_IN_USE = 1 } status;
    pthread_t threadID;
    pthread_attr_t threadAttrs;
    MsgQueue *queue;
}
NDS_TASK;


const static unsigned int priorities [] =
    {
        0, 1, 2, 3, 4, 5, 6, 7
    };

static NDS_TASK NDS_task[X_NDS_MAX_TASK];
static pthread_mutex_t NDS_task_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t critical_section_mutex = PTHREAD_MUTEX_INITIALIZER;


/**************************************************
 *    NDS_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required by used OS.
 * Stores data in format allows access to process queue using process_handle
 * ???discuss??? priority_index is an index in priority list so ECM task will have highest
 * priority.
 **************************************************
 * Parameters  process_abbrivation  - Identifier of process
 *             task_main_function   - Pointer to verifier task main function
 *                                     If in used OS task entry point has another
 *                                     format porting implementation has to create glue
 *                                     that calls this function.
 *             priority_index       - index of priority allows to avoid dependents of verifier
 *                                     from the priorities scale used by OS.
 *             stack_size           - stack_size in chars
 *             queue_size           - queue size in number of items.
 *             queue_item_size      - length of each queue item.
 *             process_handle       - pointer memory to store process handle.
 *
 **************************************************
 *  Return values:
 *  STATUS_OK    - if task was successfully created
 *  STATUS_FAIL  - if task was not created for any reason.
 */


int NDS_OS_CreateProcess (char                  *process_abbrivation,
                          NDS_OS_MAIN_FUNCTION  *task_main_function,
                          int                   priority_index,
                          unsigned long         stack_size,
                          unsigned long         queue_size,
                          int                   queue_item_size,
                          unsigned long         *process_handle)
{
    unsigned int j;
    int free_slot;

    //gmoshitc@nds priority should not be restricted to seven since metadata tasks
    // are also executed using this function.

    /*if (priority_index > 7) {
    return NDS_OS_STATUS_OK;
    }  */

    free_slot = -1;

    pthread_mutex_lock(&NDS_task_mutex);

    for (j = 0; j < sizeof (NDS_task) / sizeof (NDS_task[0]); j++)
    {
        if (NDS_task[j].status == NDS_FREE)
        {
            NDS_task[j].status = NDS_IN_USE;
            free_slot = j;
            break;
        }
    }

    pthread_mutex_unlock(&NDS_task_mutex);

    if (free_slot != -1)
    {
        struct sched_param param;

        NDS_task[free_slot].queue = MsgQueueCreate();

        if (NDS_task[free_slot].queue == NULL)
        {
            NDS_task[free_slot].status = NDS_FREE;
            return NDS_OS_STATUS_OK;
        }

 /*       pthread_attr_init(&(NDS_task[free_slot].threadAttrs));

        param.sched_priority = priorities[priority_index];
*/
        /*BUGBUG: the man page for pthread_attr_setschedparam says that it returns 0 on success!
          but it always returns non-zero value -- TOFIX! */
 /*       if ( 1 == pthread_attr_setschedparam(&(NDS_task[free_slot].threadAttrs), &param))
        {

            MsgQueueDes troy(NDS_task[free_slot].queue);
            NDS_task[free_slot].status = NDS_FREE;
            return NDS_OS_STATUS_FAIL;
        }

        pthread_attr_setstacksize(&(NDS_task[free_slot].threadAttrs),
                                  stack_size);
*/
/*
        if(pthread_create(&(NDS_task[free_slot].threadID),
                          &(NDS_task[free_slot].threadAttrs),
                          task_main_function, (void *)free_slot) != 0)
        {*/
        if(pthread_create(&(NDS_task[free_slot].threadID),
                          0, task_main_function, (void *)free_slot) != 0)
        {
            MsgQueueDestroy(NDS_task[free_slot].queue);
            NDS_task[free_slot].status = NDS_FREE;
            return NDS_OS_STATUS_FAIL;
        }

        *process_handle = free_slot;
        return NDS_OS_STATUS_OK;
    }

    return NDS_OS_STATUS_FAIL;
}


/**************************************************
 *   NDS_OS_Send_Message
 **************************************************
 * Sends message to the process defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  STATUS_OK    - if message was successfully sent
 *  STATUS_FAIL  - if message was not send for any reason.
 */


int NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
    return NDS_OS_Send_MessageEx(process_handle, &message, sizeof(unsigned long));
}


/**************************************************
 *   NDS_OS_Get_Message
 **************************************************
 * Receives message sent to the process defined by process_handle.
 * It is a blocking call, returns only when message is received.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  STATUS_OK    - if message was received
 *  STATUS_FAIL  - if process_handle is invalid.
 */

int NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{
    return NDS_OS_Get_MessageEx(process_handle, message, sizeof(unsigned long));
}



/**************************************************
 *   NDS_OS_Send_MessageEx
 **************************************************
 * Sends variable length message to the process 
 * defined by process_handle
 **************************************************
 * Parameters  process_handle - handle of the process
 *             message        - pointer to data to send
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was successfully sent
 *  NDS_OS_STATUS_FAIL  - if message was not send for any reason.
 */


int NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
    if ((process_handle < (sizeof (NDS_task) / sizeof (NDS_task[0]))) &&
            (NDS_task[process_handle].status == NDS_IN_USE))
    {
        MsgQueueSend(NDS_task[process_handle].queue, item, item_size);
        return NDS_OS_STATUS_OK;
    }
    else
        return NDS_OS_STATUS_FAIL;
}

/**************************************************
 *   NDS_OS_Get_MessageEx
 **************************************************
 * Receives variable length message sent to the 
 * process defined by process_handle.
 * It is a blocking call.
 **************************************************
 * Parameters: process_handle - handle of the process
 *             message        - pointer to memory to receive data
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - if message was received
 *  NDS_OS_STATUS_FAIL  - if process_handle is invalid.
 */


int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{
    if ((process_handle < (sizeof (NDS_task) / sizeof (NDS_task[0]))) &&
            (NDS_task[process_handle].status == NDS_IN_USE))
    {
        MsgQueueReceive(NDS_task[process_handle].queue, item, max_len);
        return NDS_OS_STATUS_OK;
    }
    else
        return NDS_OS_STATUS_FAIL;

    //  item = 0xffffffff;
}




/**************************************************
 *   NDS_OS_CreateSemaphore
 *********  *****************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************
 *  Return values:
 *  STATUS_OK    - if semaphore was successfully created
 *  STATUS_FAIL  - if semaphore was not created for any reason.
 */
int NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
#if USE_MUTEX == 1
    pthread_mutex_t *f = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
    *sem_handle = f;
    pthread_mutex_init(f, NULL);
    if (init_val == 0)
    {
        if (pthread_mutex_lock(f) != 0)
            return NDS_OS_STATUS_FAIL;
    }
    return NDS_OS_STATUS_OK;
#else

    sem_t *sem = (sem_t*)malloc(sizeof(sem_t));
    *sem_handle = sem;
    if (sem_init(sem, 0, init_val) != 0)
        return NDS_OS_STATUS_FAIL;
    else
        return NDS_OS_STATUS_OK;
#endif
}

/**************************************************
 *   NDS_OS_DestroySemaphore
 **************************************************
 * Is called to destroy semaphore required by used OS.
 **************************************************
 * Parameters: sem_handle - pointer to semaphore.
 **************************************************
 */
int NDS_OS_DestroySemaphore (void *sem_handle)
{
    int res;
	
#if USE_MUTEX == 1
    pthread_mutex_t *f = (pthread_mutex_t *)sem_handle;

    res = pthread_mutex_destroy(f);
    free(f);	
#else
    sem_t *sem = (sem_t*)sem_handle;

    res = sem_destroy(sem);
    free(sem);
#endif

    if (res != 0)
    {
	return NDS_OS_STATUS_FAIL;
    }
    return NDS_OS_STATUS_OK;
}

/**************************************************
 *   NDS_OS_ReleaseSemaphore
 **************************************************
 * Releases semaphore, allows another task continue execution.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  STATUS_OK    - on success.
 *  STATUS_FAIL  - if semaphore handle is invalid.
 */

int NDS_OS_ReleaseSemaphore (void *sem_handle)
{
#if USE_MUTEX == 1
    if (pthread_mutex_unlock((pthread_mutex_t *)sem_handle) != 0)
        return NDS_OS_STATUS_FAIL;
    return NDS_OS_STATUS_OK;
#else

    int val;
    sem_getvalue((sem_t*)sem_handle, &val);
    if (sem_post((sem_t*)sem_handle) != 0)
        return NDS_OS_STATUS_FAIL;
    else
        return NDS_OS_STATUS_OK;
#endif
}


/**************************************************
 *   NDS_OS_Request_Semaphore
 **************************************************
 * Stops task execution until semaphore is released. On exit semaphore is locked.
 **************************************************
 * Parameters: sem_handle - handle of semaphore
 **************************************************
 *  Return values:
 *  STATUS_OK    - on success.
 *  STATUS_FAIL  - if semaphore handle is invalid.
 */


int NDS_OS_RequestSemaphore (void *sem_handle)
{
#if USE_MUTEX == 1
    if (pthread_mutex_lock((pthread_mutex_t *)sem_handle) != 0)
        return NDS_OS_STATUS_FAIL;
    return NDS_OS_STATUS_OK;
#else

    int val;
    int res;

    res = sem_getvalue((sem_t*)sem_handle, &val);
    res = sem_wait((sem_t*)sem_handle); // alwasy return 0.
    if (res != 0)
       /* xosglue_perror("ERROR: ");*/
    res = sem_getvalue((sem_t*)sem_handle, &val);

    return NDS_OS_STATUS_OK;
#endif
}

/**************************************************
 *   NDS_OS_Enter_Critical, NDS_OS_Exit_Critical
 **************************************************
 * Control entering to and exiting from critical section of program.
 **************************************************
 * Parameters: none
 **************************************************
 */

void NDS_OS_Enter_Critical (void)
{
    pthread_mutex_lock(&critical_section_mutex);
}



void NDS_OS_Exit_Critical (void)
{
    pthread_mutex_unlock(&critical_section_mutex);
}


/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns resolution of system clock in ticks per second.
 **************************************************
 * Parameters: none
 **************************************************
 */



unsigned long NDS_OS_Time_Tick_Per_Sec (void)
{
    static unsigned long tcks = 1000;

    return tcks;
}


/**************************************************
 *   NDS_OS_Time_Delay
 **************************************************
 * Suspends task execution for required number of ticks.
 **************************************************
 * Parameters: delay - suspend time in ticks of system clock.
 **************************************************
 */



void NDS_OS_Time_Delay (unsigned long delay)
{
    struct timeval to;
    unsigned long r;


    to.tv_sec = delay / NDS_OS_Time_Tick_Per_Sec();
    r = delay - (to.tv_sec * NDS_OS_Time_Tick_Per_Sec());
    to.tv_usec = r * (1000000 / NDS_OS_Time_Tick_Per_Sec());

    select(0, NULL, NULL, NULL, &to);
}


/**************************************************
 *   NDS_OS_Time_Tick_Per_Sec
 **************************************************
 * Returns current system time in ticks of system timer.
 **************************************************
 * Parameters: none
 **************************************************
 */

unsigned long NDS_OS_Get_Time_In_Ticks (void)
{
	return NDS_OS_Get_Time_In_Mseconds()/(NDS_OS_Time_Tick_Per_Sec()*1000);
}


unsigned long NDS_OS_Get_Time_In_Mseconds()
{
    unsigned long result;
    // get start time stamp
    struct timeval time;
    gettimeofday(&time, NULL);
    result = time.tv_sec*1000 + time.tv_usec/1000;
    return result;
}

unsigned long NDS_OS_Get_Task_Handle()
{  
    unsigned long thread_handle = 0xFFFFFFFF;
    pthread_t threadID = pthread_self();
    int j;
    
    pthread_mutex_lock(&NDS_task_mutex);    
    
    for (j = 0; j < sizeof (NDS_task) / sizeof (NDS_task[0]); j++)
    {
        if (NDS_task[j].threadID == threadID)
        {
            thread_handle = j;
            break;
        }
    }
    
    pthread_mutex_unlock(&NDS_task_mutex);
    
    return thread_handle;
}

typedef void* X10[10];

int NDS_OS_Print10(char* format, X10 parm)
{
	printf(format,
		parm[0], parm[1], parm[2], parm[3], parm[4],
		parm[5], parm[6], parm[7], parm[8], parm[9] );

	return NDS_OS_STATUS_OK;
}

char * ctime ( const time_t * timer )
{
	return "ctime() - Not supported";
}

/*void XMW_Printf(char* str)
{
    printf("%s\n", str);
    
}*/


/* 
   perror is not alsway available (it is not in the posix subset and therefore not
   in available in STBS
*/

/*void xosglue_perror(const char *str)
{
    printf("%s %s\n", str, strerror(errno));
}*/
