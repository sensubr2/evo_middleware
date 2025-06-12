#ifdef __cplusplus
extern "C" {
#endif
#include <pthread.h>
#include "systemutil_sync.h"
#ifdef __cplusplus
}
#endif
#include <semaphore.h>

typedef struct s_FAKESEM
{
    SYSTEMUTIL_SYNC_Sem_t   *sysSem;
    sem_t                   posixSem;
} FAKESEM;

#define MAX_SEM (20)

static FAKESEM semArray[MAX_SEM];
static int semCount;

sem_t * getPosixSem(SYSTEMUTIL_SYNC_Sem_t* sysSem)
{
    sem_t * theSem = NULL;
    int i;
    for (i = 0; i < MAX_SEM; i++)
    {
        if (semArray[i].sysSem == sysSem)
        {
            theSem = &(semArray[i].posixSem);
            break;
        }
    }

   return theSem; 
}

SYSTEM_STATUS SYSTEMUTIL_SYNC_SemInit(SYSTEMUTIL_SYNC_Sem_t* sem, bool shared, uint32_t initial_value)
{
    sem_init(&(semArray[semCount].posixSem), shared, initial_value);
    semArray[semCount].sysSem = sem;
    semCount++;
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_SYNC_SemDestroy(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    sem_destroy(getPosixSem(sem));
    semCount--;
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_SYNC_SemPost(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    sem_post(getPosixSem(sem));
    return SYSTEMUTIL_STATUS_OK;
}
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemWait(SYSTEMUTIL_SYNC_Sem_t* sem)
{
    sem_wait(getPosixSem(sem));
    return SYSTEMUTIL_STATUS_OK;
}
SYSTEM_STATUS SYSTEMUTIL_SYNC_SemGetValue(SYSTEMUTIL_SYNC_Sem_t* sem, uint32_t* value)
{
    sem_getvalue(getPosixSem(sem), (int*)value);
    return SYSTEMUTIL_STATUS_OK;
}


