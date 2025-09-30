#include <stdio.h>
#include <stdlib.h>
#include "unistd.h"
#include "stddef.h"
#include <pthread.h>
#include "errno.h"

#include "ucos.h"
#include <nds/xstd.h>
#include "apitype.h"

#include "init_ctrl.h"
#include "mhc_ipc.h"
#include "mhc_ipc_client.h"

/***************************************************************************/
extern void APPMGR_Init (void);
extern void APPSTUB_Init(void);
extern void ENGINEINIT_Initalise(void);

static void InitComponents(void);
static void InitCtrlReqHandler(uint32_t msgId, uint8_t *message, uint16_t messageLen);

/***************************************************************************/

OS_EVENT *sql_mem_semaphore;

int main(int argc, char *argv[])
{
    OSSysInit();
    OSInit();
    sql_mem_semaphore = OSSemCreate(1);

    INITCTRL_RegisterServReqHandler(InitCtrlReqHandler);
    INITCTRL_ClientInit();

    OSStart();
    return 0;
}

static void InitCtrlReqHandler(uint32_t msgId, uint8_t *message, uint16_t messageLen)
{
    switch (msgId)
    {
        case msgInitAllComponents:
            InitComponents();
        break;
        default:
        break;
    }
}

static void InitComponents(void)
{
    MHC_IPC_CLIENT_Init();

    APPSTUB_Init();

    APPMGR_Init ();

    //ToDo: move after Engine init completion
    INITCTRL_NotifyInitComplete();

    ENGINEINIT_Initalise();
}


/*STUBS */
void *PseudoMalloc (size_t size)
{
    return(malloc(size));
}

void PseudoFree(void *ptr)
{
    free(ptr);
}

