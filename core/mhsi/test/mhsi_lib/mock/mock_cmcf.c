/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include <semaphore.h>
#if MOCK_PTHREAT_SUPPORT
#include <pthread.h>
#endif
/* system includes */
#include <ucos.h>



OS_STATUS OSAddTask(void (* task)(void * pd), UBYTE priority, ULONG * stack_start, USHORT stack_size)
{
#if MOCK_PTHREAT_SUPPORT
    pthread_attr_t attr;
    pthread_t thread1;
    int pthread_status = 0;
    pthread_status = pthread_attr_init(&attr);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_attr_init() ==> %d\n", pthread_status);
    pthread_status = pthread_create(&thread1, &attr, (void * (*)(void *))task, 0);
    if (pthread_status != 0) printf("ERROR: OSAddTask(): pthread_create() ==> %d\n", pthread_status);
#endif
    return (0);
}

UBYTE OSGetTaskID (void)
{
#if MOCK_PTHREAT_SUPPORT
    int i = (int)pthread_self();
    return ((UBYTE)(i & 0xFF));
#else
	return (0xFF);
#endif
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
#if MOCK_PTHREAT_SUPPORT
    sem_t * new_sema = (sem_t *)malloc(sizeof(sem_t));
    int sem_status = sem_init(new_sema, 0, cnt);
    if (sem_status != 0) printf("ERROR: OSSemCreate(): sem_init() ==> %d\n", sem_status);
    return (OS_EVENT *)new_sema;
#else
	return 0;
#endif
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
#if MOCK_PTHREAT_SUPPORT
    int sem_status = sem_post((sem_t *)pevent);
    if (sem_status != 0) printf("ERROR: OSSemPost(): sem_post() ==> %d\n", sem_status);
    return((OS_STATUS)sem_status);
#else
	return 0;
#endif
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
#if MOCK_PTHREAT_SUPPORT
    int sem_status;
    int loop_timeout = timeout;
    if (timeout == 0)
    {
        sem_status = sem_wait((sem_t *)pevent);
    }
    else
    {
        while (loop_timeout >= 0)
        {
            OSTimeDly(5);
            sem_status = sem_trywait((sem_t *)pevent);
            if (0 == sem_status) break;
            loop_timeout -= 5;
        }
    }
    if (sem_status != 0) printf("ERROR: OSSemPend(): sem_wait() ==> %d\n", sem_status);
    *err = (UBYTE)sem_status;
#else
	return 0;
#endif
}

void OSEnterCritical(void)
{
	return;

}
void OSExitCritical(void)
{
	 return;
}

void      OSTimeSet(ULONG  ticks)
{
	return;
}
ULONG     OSTimeGet(void)
{
	return 0;
}

void OSTimeDly(USHORT ticks)
{
#if MOCK_PTHREAT_SUPPORT
    usleep(ticks * 10000);
#else
	return 0;
#endif
}

void main()
{

}
