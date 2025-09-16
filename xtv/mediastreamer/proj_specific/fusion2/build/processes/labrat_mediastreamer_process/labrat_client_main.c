/*****************************************************************************\
\Include files
\*****************************************************************************/
#include <stdio.h>
#include <pthread.h>
#include <sys/select.h>

#include "lrt_common.h"
#include "sysinit_api.h"
#include "memman_api.h"

#include "meta_def.h"  /* for MetaInit */
#include "xtvfsapi.h"

/*****************************************************************************\
\ Definitions
\*****************************************************************************/
#define SLEEP_DURATION_IN_SECONDS	30

/*****************************************************************************\
\ Main
\*****************************************************************************/
int main(int argc, char *argv[])
{   
    printf("MEMMAN_API_Init call.\n\n");
    
    MEMMAN_API_Init();
    
    printf("MEMMAN_API_MemoryInit call.\n\n");
    
    /* init cdi_proxy devices */
    printf("initing devices:\n");

    MEMMAN_API_MemoryInit(NULL,
			  10240 /*init size=10kb */, 
			  2048 /*chunk size=2kb */, 
			  MEMMAN_API_MEMORY_POOL_NO_LIMIT);
       
    LRT_TARGET_Init(argv[0]);

    while(1)  
    {
	sleep(SLEEP_DURATION_IN_SECONDS);
    }
}

SYSINIT_STATUS CMOCK_SYSINIT_API_NotifyRunLevelChanged( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_RunLevelNotification newRunLevel)
{
	return SYSINIT_STATUS_OK;
}
SYSINIT_STATUS CMOCK_SYSINIT_API_SetActivityState( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_ActivityStateRequest newstate)
{
	return SYSINIT_STATUS_OK;
}
SYSINIT_STATUS CMOCK_SYSINIT_API_GetActivityState( SYSINIT_ComponentHandle componentHandle, SYSINIT_API_ActivityState *state)
{
	return SYSINIT_STATUS_OK;
}

