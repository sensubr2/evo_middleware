/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV
*  File Name         : prv_task.h
*  Author            : Amit Katyal
*  Originated        : 12/02/2015
*
*  Description       : Prototypes of PRV task interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PRV_TASK_H_
#define _PRV_TASK_H_

#ifdef ENABLE_LP64_SUPPORT
typedef struct
{
    uintptr_t event;
    void    *payload;
    size_t  payload_size;
}PL_PRV_TASK_MSG;
#else
typedef struct
{
    uint32_t event;
    void    *payload;
    uint32_t payload_size;
}PL_PRV_TASK_MSG;
#endif

void PRV_Task(void);
void PRV_PerformRequest(void *payload);
void PRV_DestroyRequest(void *payload);
#endif /* _PRV_TASK_H_ */