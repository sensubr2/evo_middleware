#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include "systemtime.h"
#include "systemlang.h"
#include "dp_api.h"

#define DB_MOCK_WAIT_IN_SECONDS (2)

sem_t g_db_memory_sem;
sem_t g_db_debug_sem;

extern void DB_CUNIT_Init(void);
extern void DB_CUNIT_Trigger(
                USHORT start_suite_number,
                USHORT end_suite_number);
int main(int argc, char *argv[])
{
    sem_init(&g_db_memory_sem, 0, 1);
    sem_init(&g_db_debug_sem, 0, 1);

    printf("\n\nDG: %04d => [%s] Main Started\n\n", __LINE__, __FUNCTION__);

    DB_CUNIT_Init();
    DB_CUNIT_Trigger(1, 6);

    printf("DG: %04d => [%s] Main Waits for C-Unit Completion\n\n",
        __LINE__, __FUNCTION__);

    DB_CUNIT_Task(NULL);

    printf("\n\nDG: %04d => [%s] C-Unit Completed, Waiting for %d seconds.\n\n",
        __LINE__, __FUNCTION__, DB_MOCK_WAIT_IN_SECONDS);

    /* Wait for some time to complete last use-case */
    sleep(DB_MOCK_WAIT_IN_SECONDS);

    printf("\n\nDG: %04d => [%s] C-Unit Completed, Bye\n\n",
        __LINE__, __FUNCTION__);

    return (0);
}

