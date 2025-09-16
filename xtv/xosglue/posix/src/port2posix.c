#include <pthread.h>
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <semaphore.h>
#include <stdio.h>
#include <errno.h>
#include "xosglue_defs.h"
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "xporting.h"
//#include "xdebug_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XOSGLUE_COMP)
XDEBUG_DEFINE_FILE("port2posix.c", XOSGLUE_COMP)

#ifndef STBS
#include <sys/times.h>
#endif

#define PTHREAD_VALIDATE_STAT(func,stat) if(func != 0){XDEBUG_ERROR_0(0u, #func " was failed"); XDEBUG_ASSERT_ZERO(#func "was failed"); stat = X_NDS_OS_STATUS_FAIL; goto __XDEBUG_EXIT_LABEL; }
#define PTHREAD_VALIDATE(func) if(func != 0){XDEBUG_ERROR_0(0u, #func " was failed"); XDEBUG_ASSERT_ZERO(#func "was failed"); }

/* max queue item size for MediaStreame, this is the largest size of XTV message*/
#define MAX_QUEUE_ITEM_SIZE     272

#define MAX_NUM_OF_MESSAGES     255                       /* Messages */
#define Q_SIZE                  MAX_NUM_OF_MESSAGES*MAX_QUEUE_ITEM_SIZE   /* Bytes */

#define X_NDS_MAX_TASK			160

/* Queue of messages */
typedef struct _MsgQueue
{
	unsigned char	qBuffer[Q_SIZE];
    pthread_mutex_t fMutex;
    pthread_cond_t	fCond;
	/* index of the head of the queue. */
	int				head;
	/* index of the tail of the queue. */
	int				tail;
}
MsgQueue;
int IsEqualTask(unsigned long taskID1, unsigned long taskID2);
#define X_NDS_MAX_PROC_NAME	8
#define OS_CONSUME_STACK_SIZE 1024
/* Represents a task */
typedef struct _NDS_TASK
{
	enum { NDS_FREE = 0, NDS_IN_USE = 1 } status;
	pthread_t				task;
	X_NDS_OS_MAIN_FUNCTION	*task_main_function;
	pthread_attr_t			threadAttrs;
	MsgQueue				*queue;
	char					process_abbreviation[X_NDS_MAX_PROC_NAME];
	unsigned long			stack_base_addrs;
	unsigned long			stack_size;
}
NDS_TASK;

/* Represents a semphore and if it is in use */
typedef struct _NDS_SEM
{
    enum { SEM_FREE = 0, SEM_IN_USE = 1 } status;
    sem_t	sem;
}
NDS_SEM;

/* Not relevant for STBS implementation */
//const static unsigned int priorities [] =
//    {
//        0, 1, 2, 3, 4, 5, 6, 7
//    };

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Array of all tasks */
static NDS_TASK X_NDS_task[X_NDS_MAX_TASK];
/* Array of all message queues */
static MsgQueue NDS_Msg_Queue[X_NDS_MAX_TASK];
/* Array of all semaphores*/
static NDS_SEM	NDS_sem[X_NDS_MAX_SEM];

/* mutex, used in Enter/Rellease critical section functions */
static pthread_mutex_t critical_section_mutex = PTHREAD_MUTEX_INITIALIZER;

/* mutex, used in create/Destroy semaphoers functions */
static pthread_mutex_t semaphores_mutex = PTHREAD_MUTEX_INITIALIZER;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static MsgQueue *MsgQueueCreate (_in_	int	 process_handle);

static int MsgQueueSend (_in_out_		MsgQueue		*q,
						  _in_			void			*data,
						  _in_			unsigned long	len);

static void MsgQueueReceive (_in_out_	MsgQueue		*q,
							 _in_		void			*data,
							 _in_		unsigned long	len);

static void InitSemaphores (void);

/*===========================================================================*\
							A P I    F U N C T I O N S
\*===========================================================================*/
static void X_Default_main_function(void *data)
{
	int slot = (int)data;

	X_NDS_task[ slot ].stack_base_addrs = (unsigned long)&slot;

	X_NDS_OS_ReleaseSemaphore( g_sem_handle );

	X_NDS_task[ slot ].task_main_function( data );
}

/*===========================================================================*/
int X_NDS_OS_CreateProcess (char                  *process_abbreviation,
                          X_NDS_OS_MAIN_FUNCTION  *task_main_function,
                          int                   priority_index,
                          unsigned long         stack_size,
                          unsigned long         queue_size,
                          int                   queue_item_size,
                          unsigned long         *process_handle)
{
    static	int	free_slot = 0;
	int			stat = X_NDS_OS_STATUS_OK;
	/* for compilers that may optimize away variables that are not used */
	char * version_str = (char *)XOSGLUE_VersionString;
	XDEBUG_DEFINE_FUNC("X_NDS_OS_CreateProcess")

	if( E_XOSGLUE_FULL_INIT != g_init ) X_NDS_OS_Init();

	X_NDS_OS_RequestSemaphore( g_sem_handle );

    /* If the array of processes is full. */
	if (free_slot == X_NDS_MAX_TASK)
    {
		stat = X_NDS_OS_STATUS_FAIL;
	}
	else
	{
		/* for compilers that may optimize away variables that are not used */
		if( 0 == version_str )
		{
			X_NDS_OS_ReleaseSemaphore( g_sem_handle );
			return -1;
		}

		//struct sched_param param;

        X_NDS_task[free_slot].queue = MsgQueueCreate(free_slot);

		  strncpy( X_NDS_task[free_slot].process_abbreviation,
					 process_abbreviation,
					 sizeof (X_NDS_task[free_slot].process_abbreviation) - 1);

  	    PTHREAD_VALIDATE_STAT( pthread_attr_init(&(X_NDS_task[free_slot].threadAttrs)), stat )
		/* TBD For non stbs platform the max/min priority should be check and all functions in comment
		bellow should be aacivate.*/

		 /* param.sched_priority = priorities[priority_index]; */

        /*BUGBUG: the man page for pthread_attr_setschedparam says that it returns 0 on success!
          but it always returns non-zero value -- TOFIX! */
/*		if ( 1 == pthread_attr_setschedparam(&(X_NDS_task[free_slot].threadAttrs), &param)){
		{
			X_NDS_task[free_slot].status = NDS_FREE;
			X_NDS_OS_ReleaseSemaphore( g_sem_handle );
			return X_NDS_OS_STATUS_FAIL;
		}
*/
		/* STBS does not implement this function, got linkage error */
		/* stat = pthread_attr_setstacksize(&(X_NDS_task[free_slot].threadAttrs),
                                 stack_size);
		*/

        /*stat = pthread_create(&(X_NDS_task[free_slot].task),
                          &(X_NDS_task[free_slot].threadAttrs),
                          task_main_function, (void *)free_slot);
		*/
		X_NDS_task[free_slot].task_main_function = task_main_function;
		X_NDS_task[free_slot].stack_size = stack_size;
#ifdef STBS
#warn default stack size !!!
#endif

		XDEBUG_EXTBEFORE_2( 0u, "pthread_create call, free_slot = %d, process_abbreviation -> %s",
							free_slot , process_abbreviation);
        PTHREAD_VALIDATE_STAT( (pthread_create(&(X_NDS_task[free_slot].task),
                          0, (void *)X_Default_main_function, (void *)free_slot) != 0),stat )
		XDEBUG_EXTAFTER_2( 0u, "pthread_create return stat = %d, task = 0x%08X", 
							stat,X_NDS_task[free_slot].task );
        *process_handle = free_slot;
		X_NDS_task[free_slot].status = NDS_IN_USE;
		/*Advanced the processes undex */
		++free_slot;
    }
	
	/* If we reached this point then stat should have this value */
	stat = X_NDS_OS_STATUS_OK;
	/* NO 	X_NDS_OS_ReleaseSemaphore( g_sem_handle ); see X_Default_main_function(...) !!! */

	XDEBUG_EXIT_POINT;

	if(stat != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Create process in slot %d was failed", free_slot);
		X_NDS_task[free_slot].status = NDS_FREE;
		X_NDS_OS_ReleaseSemaphore( g_sem_handle );
	}
	
    return stat;
}

/*===========================================================================*/
int X_NDS_OS_Send_Message (unsigned long process_handle, unsigned long message)
{
	void *msgptr = (void *)message;	

	return X_NDS_OS_Send_MessageEx(process_handle, msgptr, sizeof(unsigned long));
}

/*===========================================================================*/
int X_NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{ 
    return X_NDS_OS_Get_MessageEx(process_handle, message, sizeof(unsigned long));
}

/*===========================================================================*/
int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{	
	int		stat = X_NDS_OS_STATUS_OK;	
	
	    if ((process_handle < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
            (X_NDS_task[process_handle].status == NDS_IN_USE))
    {
        stat = MsgQueueSend(X_NDS_task[process_handle].queue, item, item_size);
    }
    else 
        stat = X_NDS_OS_STATUS_FAIL;
    	
	return stat;
}

/*===========================================================================*/
int X_NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{
	int		stat = X_NDS_OS_STATUS_OK;	

    if ((process_handle < (sizeof (X_NDS_task) / sizeof (X_NDS_task[0]))) &&
            (X_NDS_task[process_handle].status == NDS_IN_USE))
    {
        MsgQueueReceive(X_NDS_task[process_handle].queue, item, max_len);
		stat =  X_NDS_OS_STATUS_OK;
    }
    else 
        stat = X_NDS_OS_STATUS_FAIL;    

	return stat;
}

/*===========================================================================*/
int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_CreateSemaphore)

	int				stat = X_NDS_OS_STATUS_OK;
	int				i	 = 0;
	sem_t			*p_sem = NULL;
	static	int		FirstSemaphore = 1;	
	
	PTHREAD_VALIDATE(pthread_mutex_lock(&semaphores_mutex))	
	/* If it is the first time initizalize the semaphore's array */
	if ( FirstSemaphore == 1)
	{
		InitSemaphores();
		FirstSemaphore = 0;
	}

	for ( i = 0; i < X_NDS_MAX_SEM; ++i)
	{
		if (NDS_sem[i].status == SEM_FREE)
		{
			p_sem = &NDS_sem[i].sem;
		        *sem_handle = p_sem;
			stat = sem_init(p_sem, 0, init_val);	
			NDS_sem[i].status = SEM_IN_USE;
			break;
		}
	}
	
	/* If all semaphores are in use */
	if (p_sem == NULL)        
        {
			XDEBUG_ERROR_1(0u, "There are no more semaphores in the system  max_sem = %d",  X_NDS_MAX_SEM);
			stat = X_NDS_OS_STATUS_FAIL;
	}	
	
	XDEBUG_EXIT_POINT;

	PTHREAD_VALIDATE(pthread_mutex_unlock(&semaphores_mutex))

	if(stat != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Create semaphore was failed. Max sem = %d", X_NDS_MAX_SEM );
	}

	return stat;
}

/*===========================================================================*/
int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_ReleaseSemaphore)

	int stat = X_NDS_OS_STATUS_OK;
    	stat = sem_post((sem_t*)sem_handle);
		(sem_t *)sem_handle = NULL;	
        return stat;
}

/*===========================================================================*/
int X_NDS_OS_RequestSemaphoreWithTimeout(void *sem_handle, unsigned long timeout)
{
	struct timespec abstime;
	unsigned long tick_per_sec;
	unsigned long r;

	if( 0 != clock_gettime( CLOCK_REALTIME, &abstime ) )
	{
		return X_NDS_OS_STATUS_FAIL;
	}

	tick_per_sec = X_NDS_OS_Time_Tick_Per_Sec();
	r = timeout / tick_per_sec;
	timeout =- r * tick_per_sec;
	abstime.tv_sec =+ r;

	abstime.tv_nsec = + timeout * 1000000000;

    if( abstime.tv_nsec < 0 )
	{
		abstime.tv_nsec = abstime.tv_nsec - 1000000000;
		abstime.tv_sec++;
	}

	if( 0 == sem_timedwait( (sem_t*)sem_handle, &abstime ) )
	{
		return X_NDS_OS_STATUS_OK;
	}
	else
	{
		switch( errno )
		{
		case ETIMEDOUT:
			return X_NDS_OS_STATUS_TIMEOUT;
		default:
			return X_NDS_OS_STATUS_FAIL;
		}
	}
}

/*===========================================================================*/
int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	//return X_NDS_OS_RequestSemaphoreWithTimeout(sem_handle, 4294967295);
	if( 0 == sem_wait( (sem_t*)sem_handle ) )
	{
	return X_NDS_OS_STATUS_OK;
	}
	else
	{		 
       	return X_NDS_OS_STATUS_FAIL;
	}
}

/*===========================================================================*/
int X_NDS_OS_DestroySemaphore (void *sem_handle)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_DestroySemaphore)
	
	int	stat = X_NDS_OS_STATUS_OK;
	int	i = 0;
    	
    sem_t *p_sem= NULL;

    PTHREAD_VALIDATE(pthread_mutex_lock(&semaphores_mutex))

	for ( i = 0; i < X_NDS_MAX_SEM; ++i)
	{
		if (&NDS_sem[i].sem == sem_handle)
		{
			NDS_sem[i].status = SEM_FREE;
			p_sem = (sem_t*)sem_handle;
			
			XDEBUG_EXTBEFORE_1( 0u, "sem_destroy call, sem_handle = 0x%08X", *p_sem );
			PTHREAD_VALIDATE_STAT(sem_destroy(p_sem),stat)
			XDEBUG_EXTAFTER_1( 0u, "sem_destroy return stat = %d", stat );
		}
	}

	PTHREAD_VALIDATE(pthread_mutex_unlock(&semaphores_mutex))

	if ( p_sem == NULL )
	{
		XDEBUG_ERROR_1(0u, "Ilegall sem_handle *d", sem_handle);
		stat = X_NDS_OS_STATUS_FAIL;
	}

	XDEBUG_EXIT_POINT;
	if(stat != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_0(0u, "Destroy semaphore was failed");
	}

	return stat;
}

/*===========================================================================*/
void X_NDS_OS_Enter_Critical (void)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Enter_Critical)

    PTHREAD_VALIDATE(pthread_mutex_lock(&critical_section_mutex))
}

/*===========================================================================*/
void X_NDS_OS_Exit_Critical (void)
{
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Exit_Critical)

    PTHREAD_VALIDATE(pthread_mutex_unlock(&critical_section_mutex))
}

/*===========================================================================*/
unsigned long X_NDS_OS_Time_Tick_Per_Sec (void)
{
    unsigned long tcks = 1;

#ifndef STBS 
		tcks = (unsigned long)sysconf(_SC_CLK_TCK);
#else
		tcks = 1;
#endif
    
    return tcks;
}

/*===========================================================================*/
void X_NDS_OS_Time_Delay (unsigned long delay)
{
       unsigned long r;
       struct timespec delay1, delay2;
	delay1.tv_sec = 0;
	delay1.tv_nsec = 0;
	delay2.tv_sec = 0;
	delay2.tv_nsec = 0;
	delay1.tv_sec = delay / X_NDS_OS_Time_Tick_Per_Sec();
	r = delay - (delay1.tv_sec * X_NDS_OS_Time_Tick_Per_Sec());
        delay1.tv_nsec = r * (1000000000 / X_NDS_OS_Time_Tick_Per_Sec());
	printf("\ndelay1.tvsec -> %lu, delay1.tvnsec -> %lu\n", delay1.tv_sec, delay1.tv_nsec);
	while(1) {
		if(nanosleep(&delay1, &delay2) != 0) {
			printf("\nInterupted\n");
			delay1 = delay2;
			delay2.tv_sec = 0;
			delay2.tv_nsec = 0;
		} else {
			break;
		}
	}
}

/*===========================================================================*/
unsigned long X_NDS_OS_Get_Time_In_Ticks (void)
{
	return ( (X_NDS_OS_Get_Time_In_Mseconds()*1000) * X_NDS_OS_Time_Tick_Per_Sec() );
}

/*===========================================================================*/
unsigned long X_NDS_OS_Get_Time_In_Mseconds()
{
    unsigned long result;
    // get start time stamp
    struct timeval cur_time;

    gettimeofday(&cur_time, NULL);
    result = (cur_time.tv_sec*1000) + (cur_time.tv_usec/1000);
    return result;
}

/*===========================================================================*/
unsigned long X_NDS_OS_Get_Task_Handle()
{  
	return (unsigned long)pthread_self();
}

/*===========================================================================*\
					P R I V | T E     F U N C T I O N S
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
static MsgQueue *MsgQueueCreate (_in_	int	process_handle)
/*!<
  \Description: Create a message queue.
  \Parameters: 
      \- process_handle : 
  \Returns: Pointer to the message queue.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MsgQueueCreate)

	MsgQueue *q = &(NDS_Msg_Queue[process_handle]);
	q->head = -1;
	q->tail = 0;
PTHREAD_VALIDATE(pthread_mutex_init(&(q->fMutex), NULL))
PTHREAD_VALIDATE(pthread_cond_init(&(q->fCond), NULL))
	
    return q;
}

/*---------------------------------------------------------------------------*/
static int MsgQueueSend (_in_out_		MsgQueue		*q,
						  _in_			void			*data,
						  _in_			unsigned long	len)
/*!<
  \Description: Sends a message to queue 'q'. The function copies the data into
  the given queue. *q is in_out_ since it is updated.
  \Parameters: 
      \- q : The target queue.
      \- data : The data of the message.
      \- len : The length of the data.
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MsgQueueSend)

	int		stat = X_NDS_OS_STATUS_OK;
	
	PTHREAD_VALIDATE_STAT(pthread_mutex_lock(&(q->fMutex)),stat)
	
	/* If this is the first message */
	if ( q->head == -1)
	{
		q->head = 0;
	}

	/* If the queue is full */
	if(q->tail == -1)
	{
		XDEBUG_ASSERT_ZERO("Queue buffer is full");
		stat = X_NDS_OS_STATUS_FAIL;
	}
	else
	{
		memcpy(&(q->qBuffer[q->tail]), data, len);

		PTHREAD_VALIDATE_STAT(pthread_cond_signal(&(q->fCond)),stat)

		q->tail += MAX_QUEUE_ITEM_SIZE;

		if(q->tail == Q_SIZE)
			q->tail = 0;

		if(q->tail == q->head)
			q->tail = -1;
	}
	
	XDEBUG_EXIT_POINT;

	PTHREAD_VALIDATE(pthread_mutex_unlock(&(q->fMutex)))

	return stat;	
}

/*---------------------------------------------------------------------------*/
static void MsgQueueReceive (_in_	MsgQueue		*q,
							 _in_	void			*data,
							 _in_   unsigned long	len)
/*!<
  \Description: 
  \Parameters: 
      \- q : The queue that the message queued in. 
	  *q is in_out_ since its first pointer is updated.
      \- data : The data of the messgage,
      \- len : The length of the data.
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MsgQueueReceive)
	

    PTHREAD_VALIDATE(pthread_mutex_lock(&(q->fMutex)))
   
    while( (q->head == -1) || ( q->head == q->tail) )
    {
        PTHREAD_VALIDATE(pthread_cond_wait(&(q->fCond), &(q->fMutex)))
    }

    memcpy(data, &(q->qBuffer[q->head]), len);
	
	/* If the queue was full */
	if( q->tail == -1)
	{
		q->tail = q->head;
	}

	/* The head is now the next message */
	q->head += MAX_QUEUE_ITEM_SIZE;

	if (q->head == Q_SIZE)
	{
		q->head = 0;
	}

    PTHREAD_VALIDATE(pthread_mutex_unlock(&(q->fMutex)))
}

/*---------------------------------------------------------------------------*/
static void InitSemaphores (void)
/*!<
  \Description: Initalize the array of semaphores
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	int i = 0;

	for ( i = 0; i < X_NDS_MAX_SEM; ++i )
	{
		NDS_sem[i].status = SEM_FREE;
	}
}
/******************************************************************************/
int IsEqualTask(unsigned long taskID1, unsigned long taskID2)
{
	return ( taskID1 == taskID2 );
}
/******************************************************************************/
int XOSGLUE_GetTaskInfo(_out_ unsigned long *p_task_id, _out_ char **pp_task_name)
{
	int	slot;

	if( ( XNULL == p_task_id ) || ( XNULL == pp_task_name ) )
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	*p_task_id = X_NDS_OS_Get_Task_Handle();

	*pp_task_name = XNULL;
	for( slot = 0; slot < X_NDS_MAX_TASK; slot++ )
	{
		if( X_NDS_task[ slot ].status == NDS_FREE )
		{
			return X_NDS_OS_STATUS_OK;
		}
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].task, *p_task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*pp_task_name = X_NDS_task[ slot ].process_abbreviation;
	}
	return X_NDS_OS_STATUS_OK;
}
/******************************************************************************/
int X_NDS_OS_GetStackInfo(unsigned long *p_stack_usage_bytes, unsigned long *p_total_stack_size_bytes)
{
    int				stack_usage = 0;
	unsigned long	task_id = X_NDS_OS_Get_Task_Handle();
	int	slot;

	if( ( XNULL == p_stack_usage_bytes ) || ( XNULL == p_total_stack_size_bytes ) )
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	for( slot = 0; slot < X_NDS_MAX_TASK; slot++ )
	{
		if( X_NDS_task[ slot ].status == NDS_FREE )
		{
			continue;
		}
		if( IsEqualTask( (unsigned long)X_NDS_task[ slot ].task, task_id ) )
		{
			break;
		}
	}
	if( slot < X_NDS_MAX_TASK )
	{
		*p_total_stack_size_bytes = X_NDS_task[ slot ].stack_size;
		stack_usage = (long)X_NDS_task[ slot ].stack_base_addrs - (long)&stack_usage;
		if( stack_usage < 0 )
		{
			stack_usage = -stack_usage;
		}
		*p_stack_usage_bytes = stack_usage + OS_CONSUME_STACK_SIZE;
	}
	else
	{
		return X_NDS_OS_STATUS_FAIL;
	}
	return X_NDS_OS_STATUS_OK;
}
/******************************************************************************/
int X_NDS_OS_Init(void)
{
	int stat = X_NDS_OS_STATUS_OK;
	XDEBUG_DEFINE_FUNC("X_NDS_OS_Init")
	
	switch( g_init )
	{
	case E_XOSGLUE_NOT_INIT:
		memset( (void*)X_NDS_task, 0, sizeof(X_NDS_task) );
		g_init = E_XOSGLUE_INIT_STEP_1;
		/* without break !!! */
	case E_XOSGLUE_INIT_STEP_1:
		stat = X_NDS_OS_CreateSemaphore( &g_sem_handle, 1 );
		if( 0 == stat )
		{
			g_init = E_XOSGLUE_INIT_STEP_2;
		}
		else
		{
			break;
		}
		/* without break !!! */
	case E_XOSGLUE_INIT_STEP_2:
		XOSGLUE_XDEBUG_REGISTER(stat,XOSGLUE_VersionString);
		if( 0 == stat )
		{
			g_init = E_XOSGLUE_FULL_INIT;
		}
		break; /* break !!! */
	case E_XOSGLUE_FULL_INIT:
		//XDEBUG_WARN_0(0u,"OS already fully initiated");
		break;
	default:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return stat;
}

/******************************************************************************/
int X_NDS_OS_Term(void)
{
	int stat = X_NDS_OS_STATUS_OK;
	XDEBUG_DEFINE_FUNC(X_NDS_OS_Term)

	switch( g_init )
	{
	case E_XOSGLUE_INIT_STEP_2:
	case E_XOSGLUE_FULL_INIT:
		X_NDS_OS_DestroySemaphore( g_sem_handle );
		g_sem_handle = NULL;
		break;
	case E_XOSGLUE_INIT_STEP_1:
		break;
	case E_XOSGLUE_NOT_INIT:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}
	return stat;
}