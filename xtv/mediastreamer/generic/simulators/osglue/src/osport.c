#include "porting.h"
#include "xporting.h"
#include <stdio.h>

int NDS_OS_CreateProcess (char                  *process_abbrivation,
                            NDS_OS_MAIN_FUNCTION  *task_main_function,
                            int                   priority_index,
                            unsigned long         stack_size,
                            unsigned long         queue_size,
                            int                   queue_item_size,
                            unsigned long         *process_handle)
{
    if (X_NDS_OS_CreateProcess(process_abbrivation, task_main_function, priority_index,
                             stack_size,  queue_size, queue_item_size, process_handle)  == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

int NDS_OS_Get_Message (unsigned long process_handle, unsigned long *message)
{
    if (X_NDS_OS_Get_Message (process_handle, message)  == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

int NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
    if (X_NDS_OS_Send_MessageEx (process_handle, item, item_size)  == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

int NDS_OS_Get_MessageEx  (unsigned long process_handle, void *item, int max_len)
{
    if (X_NDS_OS_Get_MessageEx  (process_handle, item, max_len) == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

int NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
    if (X_NDS_OS_CreateSemaphore (sem_handle, init_val) == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}
int NDS_OS_ReleaseSemaphore (void *sem_handle)
{
    if (X_NDS_OS_ReleaseSemaphore (sem_handle)  == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

int NDS_OS_RequestSemaphore (void *sem_handle)
{
    if (X_NDS_OS_RequestSemaphore (sem_handle) == X_NDS_OS_STATUS_OK)
        return NDS_OS_STATUS_OK;
    else
        return NDS_OS_STATUS_FAIL;
}

void NDS_OS_Enter_Critical (void)
{
    X_NDS_OS_Enter_Critical ();
}

void NDS_OS_Exit_Critical (void)
{
    X_NDS_OS_Exit_Critical ();
}

unsigned long NDS_OS_Time_Tick_Per_Sec (void)
{
    return X_NDS_OS_Time_Tick_Per_Sec ();
}

void NDS_OS_Time_Delay (unsigned long delay)
{
    X_NDS_OS_Time_Delay (delay);
}

unsigned long NDS_OS_Get_Time_In_Ticks (void)
{
    return X_NDS_OS_Get_Time_In_Ticks ();
}

void NDS_OS_Sys_Log10(int level, char *str, const char *format[])
{
    printf(str,format[0]);
}
