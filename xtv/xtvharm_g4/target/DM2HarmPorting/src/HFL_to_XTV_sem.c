/*
This file implemets these HFL functions
using the xporting of XTV-Harmonizer.

`HFL_OS_Semaphore_Wait_Impl' V
`HFL_OS_Semaphore_Post_Impl'
`HFL_OS_Semaphore_Create_Shim' V
`HFL_OS_Semaphore_Destroy_Shim'  V - Empty implementation since there is no support in XTV 
*/
#include "xporting.h" 


#include <HFL_Common.h>
#include <HFL_Configure.h>

//#define uint32_t XULONG

//typedef XULONG uint32_t;


/* XTV-Harmonizer, implementation definitions*/

/* HFL, interface definition*/
//typedef void* HFL_OS_SemaphoreT; //Alex
#include <HFL_Semaphore_OSPorting.h>
/*
eHFLRT_Success == X_NDS_OS_STATUS_OK != X_NDS_OS_STATUS_FAIL

*/
HFL_ResultT HFL_OS_Semaphore_Wait_Impl(HFL_OS_SemaphoreT* psem)
{
    int resCall;
	
	resCall = X_NDS_OS_RequestSemaphore (*psem);

    return (resCall == X_NDS_OS_STATUS_OK) ? eHFLR_Success : eHFLR_Error;
}

HFL_ResultT HFL_OS_Semaphore_Post_Impl(HFL_OS_SemaphoreT* psem)
{
    int resCall;

	resCall = X_NDS_OS_ReleaseSemaphore (*psem);
	
    return (resCall == X_NDS_OS_STATUS_OK) ? eHFLR_Success : eHFLR_Error;
} 

HFL_ResultT HFL_OS_Semaphore_Create_Shim(HFL_OS_SemaphoreT* psem, int InitialValue)
{
    HFL_ResultT resReturned;

    resReturned = (InitialValue >= 0) ? eHFLR_Success : eHFLR_Error_Invalid;

    if (HFL_IS_SUCCESS(resReturned))
    {
        int resSemInit;
		
		resSemInit = X_NDS_OS_CreateSemaphore (psem, InitialValue);

        resReturned = (resSemInit == X_NDS_OS_STATUS_OK) ? eHFLR_Success : eHFLR_Error;
    }

    return resReturned;
}
/*currently empty impelemtation*/
HFL_ResultT HFL_OS_Semaphore_Destroy_Shim(HFL_OS_SemaphoreT* psem)
{
    int resCall;

    resCall = X_NDS_OS_STATUS_OK;

    return (resCall == X_NDS_OS_STATUS_OK) ? eHFLR_Success : eHFLR_Error;
}
