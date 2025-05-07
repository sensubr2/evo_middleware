/* ***************************************************************************
*  Copyright (c) 2013  : Cisco Video Technology India Private Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology India Private Limited
* without whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Graphics
*  Task/Module Name    : Worker Thread Library API Header
*  File Name           : worker_thread_api.h
*  Author              : Janakiram Raghumandala
*  Originated          : Janakiram Raghumandala
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vvatsyay  $$Date:   Oct 09 2013 16:35:24  $
*
******************************************************************************/
typedef enum
{
    JOB_TYPE_DECODE_IMAGE = 1, 
}JOB_TYPE;

typedef struct 
{
    JOB_TYPE job_type; /* Currently not used */
    int32_t priority;
    void (*function)(void *args, int32_t sizeof_params, int32_t id);
    void *params;
    int32_t paramsSize;
}JOB_DESCRIPTION;

extern uint32_t WorkerThread_JobEnqueue(JOB_DESCRIPTION *jd);

extern int32_t WorkerThread_JobCancel(uint32_t job_id);

/** 
* Initialize the worker thread module
**/
extern int32_t WorkerThread_Init(void);


