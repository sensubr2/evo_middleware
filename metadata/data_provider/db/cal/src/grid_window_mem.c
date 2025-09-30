/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        : Grid_window_mem.c
*  Author           : Rohit B
*  Originated       : 
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#ifdef IP_CMDC_SI_CLIENT
#include "cmdc_api.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coreid.h"
#include "enqutils.h"
#include "dp_common.h"

/* Intramodule includes */
#include "cmdc_api_pb.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"

#define MAX_CAL_GRID_WINDOW_HANDLER_TYPES (3)


static void InitCalGridWindowMemoryHandlers(void);
static void* CreateGridWindowStaticMemory(ULONG num_of_services, ULONG num_of_events);
static void *ResetStaticBufferGridWindow(void);
static void MemSetAllStaticBuffers(void);
static ULONG GetStaticMaxNumOfServices(void);
static ULONG GetStaticMaxNumOfEvents(void);
static void SetAllStaticBuffers(void);
static void PutStaticMemory(void *tag);
static void FreeStaticMemory(void *tag);
static void PutStaticDynamicMemory(void *tag);
static void FreeStaticDynamicMemory(void *tag);
static void* CreateGridWindowDynamicMemory(ULONG num_of_services, ULONG num_of_events);
static void* ResetAllDynamicBuffers(ULONG max_services,
                                    ULONG max_events,
                                    ULONG max_lsynopsis_len);
static void MemSetAllDynamicBuffers(void);
static STATUS CreateAllDynamicMemories(ULONG max_services,
                                        ULONG max_events,
                                        ULONG max_lsynopsis_len);

static void MemSetDynamicMemory(void);
static void PutDynamicMemory(void *tag);
static void FreeAllDynamicMemories(void *tag);
static void* GetGridWindowMemory(void);
static void* Dummy_CreateGridWindowMemory(ULONG num_of_services, ULONG num_of_events);
static void ChangeGridWindowCreateHandleFunction(void);
static void SetBufferServList(CAL_GRID_WINDOW_RESP *resp, 
                              CAL_GRID_WINDOW_SERV *serv_list,
                              ULONG max_services,
                              ULONG max_events);

static void SetBufferServEvList(CAL_GRID_WINDOW_RESP *resp,
                                UBYTE *ev_list,
                                ULONG max_events);

/* ULive01726654:[OTT - SI GRID WINDOW Qry/resp] memory reduction(~1.7MB) by removing 'Long synopis' memory allocation for GRID window req/res */
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
static ULONG GetStaticMaxSynopsisLength(void);
static void SetBufferLongSynopsis(CAL_GRID_WINDOW_RESP *resp,
                                  UBYTE *l_synopsis,
                                  ULONG l_synopsis_len);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */

static void* CreateGridWindowStaticDynamicMemory(ULONG num_of_services, ULONG num_of_events);



typedef enum 
{
    GRID_WINDOW_MEM_STATIC,
    GRID_WINDOW_MEM_STATIC_DYNAMIC,
    GRID_WINDOW_MEM_DYNAMIC
}GRID_WINDOW_MEM_ALLOCATION_METHOD;

#ifndef CONFIG_GRID_WINDOW_MEM_TYPE
#define CONFIG_GRID_WINDOW_MEM_TYPE (GRID_WINDOW_MEM_STATIC_DYNAMIC) 
#endif /* !CONFIG_GRID_WINDOW_MEM_TYPE */




/* Memory allocated is static */
#if (CONFIG_GRID_WINDOW_MEM_TYPE == GRID_WINDOW_MEM_STATIC)
CAL_GRID_WINDOW_RESP f_static_grid_window_resp = {0};
CAL_GRID_WINDOW_SERV f_static_grid_serv_list[CAL_MAX_GRID_WINDOW_SERVICES] = {{0}};
CAL_GRID_WINDOW_EV f_static_grid_ev_list[CAL_MAX_GRID_WINDOW_SERVICES][CAL_MAX_GRID_WINDOW_SERVICE_EVENTS] = {{{0}}};
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
UBYTE f_static_long_synopsis[CAL_MAX_GRID_WINDOW_SERVICES][CAL_MAX_GRID_WINDOW_SERVICE_EVENTS][MAX_LONG_SYNOPSIS_LEN];
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
#endif

MEMORY_OBJECT f_cal_grid_window_resp = {0};
MEMORY_OBJECT f_cal_grid_window_serv_list = {0};
MEMORY_OBJECT f_cal_grid_window_ev_list = {0};
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
MEMORY_OBJECT f_cal_grid_window_long_synopsis = {0};
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */

typedef struct class_grid_window
{
    void* (*create_memory)(ULONG num_of_services, ULONG num_of_events);
    void* (*get_memory)(void);
    void  (*put_memory)(void *tag);
    void  (*free_memory)(void *tag);
}GRID_WINDOW_HANDLER;

/* Static memory handlers */
static GRID_WINDOW_HANDLER static_mem_handler = {CreateGridWindowStaticMemory,
                                                 GetGridWindowMemory,
                                                 PutStaticMemory,
                                                 FreeStaticMemory};

/* Static dynamic memory handlers */
static GRID_WINDOW_HANDLER static_dynamic_mem_handler = {CreateGridWindowStaticDynamicMemory,
                                                         GetGridWindowMemory,
                                                         PutStaticDynamicMemory,
                                                         FreeStaticDynamicMemory};

/* Dynamic memory handlers */
static GRID_WINDOW_HANDLER dynamic_mem_handler = {CreateGridWindowDynamicMemory,
                                                  GetGridWindowMemory,
                                                  PutDynamicMemory,
                                                  FreeAllDynamicMemories};

static GRID_WINDOW_HANDLER grid_window_handlers[MAX_CAL_GRID_WINDOW_HANDLER_TYPES] = {{0}};


/******************************************************************************
 *
 *  Function Name : InitCalGridWindowMemoryHandlers
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void InitCalGridWindowMemoryHandlers(void)
{
    grid_window_handlers[GRID_WINDOW_MEM_STATIC] = static_mem_handler;
    grid_window_handlers[GRID_WINDOW_MEM_STATIC_DYNAMIC] = static_dynamic_mem_handler;
    grid_window_handlers[GRID_WINDOW_MEM_DYNAMIC] = dynamic_mem_handler;
}


/******************************************************************************
 *
 *  Function Name : Cal_GridWindowInit
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
void Cal_GridWindowInit(void)
{
    InitCalGridWindowMemoryHandlers();

    if((CONFIG_GRID_WINDOW_MEM_TYPE == GRID_WINDOW_MEM_STATIC)||
      ((CONFIG_GRID_WINDOW_MEM_TYPE == GRID_WINDOW_MEM_STATIC_DYNAMIC)))
    {
        Cal_CreateGridWindowMemory(CAL_MAX_GRID_WINDOW_SERVICES,
                                   CAL_MAX_GRID_WINDOW_SERVICE_EVENTS);
    }
    
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateGridWindowMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
void* Cal_CreateGridWindowMemory(ULONG num_services, ULONG num_events)
{
    void *ret_ptr = NULL;
        
    /* Create memory */
    ret_ptr = grid_window_handlers[CONFIG_GRID_WINDOW_MEM_TYPE].create_memory(num_services,
                                                                              num_events);

    if(NULL == ret_ptr)
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "CreateGridWindowMemory",
                 "ERROR: Memory request failed"));
    }

    return ret_ptr;
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateGridWindowStaticMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
void* Cal_GetGridWindowMemory(void)
{
    void *ret_ptr = NULL;

    /* Get memory */
    ret_ptr = grid_window_handlers[CONFIG_GRID_WINDOW_MEM_TYPE].get_memory();

    if(NULL == ret_ptr)
    {    
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "GetGridWindowMemory",
                 "ERROR: No memory is allocated for Grid Window CONFIG_GRID_WINDOW_MEM_TYPE %u",
                 CONFIG_GRID_WINDOW_MEM_TYPE));
    }

    return ret_ptr;
}


/******************************************************************************
 *
 *  Function Name : Cal_PutGridWindowMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
void Cal_PutGridWindowMemory(void *tag)
{
    grid_window_handlers[CONFIG_GRID_WINDOW_MEM_TYPE].put_memory(tag);
}


/******************************************************************************
 *
 *  Function Name : Cal_FreeGridWindowMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
void Cal_FreeGridWindowMemory(void *tag)
{
    Cal_PutGridWindowMemory(tag);
    
    grid_window_handlers[CONFIG_GRID_WINDOW_MEM_TYPE].free_memory(tag);
}


/******************************************************************************
 *
 *  Function Name : CreateGridWindowStaticMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* CreateGridWindowStaticMemory(ULONG num_of_services, ULONG num_of_events)
{
    void *ret_ptr = NULL;

    /* The buffer would be created during compile time,
       just reset the buffer, keep it ready for use */
    ret_ptr = ResetStaticBufferGridWindow();

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "CreateGridWindowStaticMemory",
             "ret_ptr 0x%x",
             ret_ptr));

    /* This function should be called only once, so change the function pointer, to
       redirect the call to some dummy function */
    ChangeGridWindowCreateHandleFunction();
    
    return ret_ptr;
}


/******************************************************************************
 *
 *  Function Name : ResetStaticBufferGridWindow
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void *ResetStaticBufferGridWindow(void)
{
#if (CONFIG_GRID_WINDOW_MEM_TYPE == GRID_WINDOW_MEM_STATIC)
    SetAllStaticBuffers();
    
    f_cal_grid_window_resp.tag = NULL;
    f_cal_grid_window_resp.ptr = &f_static_grid_window_resp;
    f_cal_grid_window_resp.lock_status = TRUE;
    f_cal_grid_window_resp.size = sizeof(f_static_grid_window_resp);
#endif

    return (void*)&f_cal_grid_window_resp;
}


/******************************************************************************
 *
 *  Function Name : MemSetAllStaticBuffers
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void MemSetAllStaticBuffers(void)
{
#if (CONFIG_GRID_WINDOW_MEM_TYPE == GRID_WINDOW_MEM_STATIC)
    (void)memset((void*)&f_static_grid_window_resp, 
                 (0), 
                 (sizeof(f_static_grid_window_resp)));

    (void)memset((void*)&f_static_grid_serv_list[0],
                 (0),
                 sizeof(f_static_grid_serv_list));

    (void)memset((void*)&f_static_grid_ev_list[0][0],
                 (0),
                 sizeof(f_static_grid_ev_list));

#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    (void)memset((void*)&f_static_long_synopsis[0][0][0],
                 (0),
                 sizeof(f_static_long_synopsis));
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
#endif
}

/******************************************************************************
 *
 *  Function Name : GetStaticMaxNumOfServices
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static ULONG GetStaticMaxNumOfServices(void)
{
    return (sizeof(f_static_grid_serv_list)/sizeof(CAL_GRID_WINDOW_SERV));
}


/******************************************************************************
 *
 *  Function Name : GetStaticMaxNumOfEvents
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static ULONG GetStaticMaxNumOfEvents(void)
{
    return (sizeof(f_static_grid_ev_list)/(sizeof(CAL_GRID_WINDOW_EV)* GetStaticMaxNumOfServices()));
}

#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
/******************************************************************************
 *
 *  Function Name : GetStaticMaxSynopsisLength
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static ULONG GetStaticMaxSynopsisLength(void)
{
    return (sizeof(f_static_long_synopsis)/(GetStaticMaxNumOfServices() * GetStaticMaxNumOfEvents()));
}
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */

/******************************************************************************
 *
 *  Function Name : SetAllStaticBuffers
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void SetAllStaticBuffers(void)
{
    ULONG max_num_of_services = GetStaticMaxNumOfServices();
    ULONG max_events = GetStaticMaxNumOfEvents();
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    ULONG max_long_synopsis_len = GetStaticMaxSynopsisLength();
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
    /* Initialise all buffers with zero */
    MemSetAllStaticBuffers();

    /* Set service list pointer */
    SetBufferServList(&f_static_grid_window_resp, 
                      &f_static_grid_serv_list[0],
                      max_num_of_services,
                      max_events);

    /* Set event list pointers */
    SetBufferServEvList(&f_static_grid_window_resp, 
                        (UBYTE *)&f_static_grid_ev_list[0][0], 
                        max_events);
    /* Set long synopsis pointers */
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    SetBufferLongSynopsis(&f_static_grid_window_resp, 
                          &f_static_long_synopsis[0][0][0],
                          max_long_synopsis_len);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
}


/******************************************************************************
 *
 *  Function Name : PutStaticMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void PutStaticMemory(void *tag)
{
    tag = tag;/* Dummy */
    
    /* Reset grid window buffer */
    (void)ResetStaticBufferGridWindow();
}


/******************************************************************************
 *
 *  Function Name : FreeStaticMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void FreeStaticMemory(void *tag)
{
    tag = tag; /* Dummy */
    
    /* Do nothing */
}


/******************************************************************************
 *
 *  Function Name : CreateGridWindowStaticDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* CreateGridWindowStaticDynamicMemory(ULONG num_of_services, ULONG num_of_events)
{
    void *ret_ptr = NULL;
        
    ret_ptr = CreateGridWindowDynamicMemory(num_of_services, 
                                            num_of_events);
    
    /* This function should be called only once, so change the function pointer,
       to redirect the call to some dummy function */
    ChangeGridWindowCreateHandleFunction();

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "CreateGridWindowStaticDynamicMemory",
             "ret_ptr 0x%x",
             ret_ptr));
    
    return ret_ptr;
}


/******************************************************************************
 *
 *  Function Name : PutStaticDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void PutStaticDynamicMemory(void *tag)
{
    ULONG max_services = 0;
    ULONG max_events = 0;
    ULONG max_lsynopsis_len = 0;
    CAL_GRID_WINDOW_RESP *resp = f_cal_grid_window_resp.ptr;
    
    if(NULL != resp)
    {
        max_services = CAL_MAX_GRID_WINDOW_SERVICES;
        max_events = CAL_MAX_GRID_WINDOW_SERVICE_EVENTS;
        max_lsynopsis_len = MAX_LONG_SYNOPSIS_LEN;

        /* Reset the grid window buffer i,e f_cal_grid_window_resp. Make it ready for 
        another use */
        ResetAllDynamicBuffers(max_services,
            max_events,
            max_lsynopsis_len);
    }
}


/******************************************************************************
 *
 *  Function Name : FreeStaticDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void FreeStaticDynamicMemory(void *tag)
{
    tag = tag;
    /* Do nothing */
}


/******************************************************************************
 *
 *  Function Name : CreateGridWindowDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* CreateGridWindowDynamicMemory(ULONG num_of_services, ULONG num_of_events)
{
    void *ret_ptr = NULL;
        
    if(OK == CreateAllDynamicMemories(num_of_services, num_of_events, MAX_LONG_SYNOPSIS_LEN))
    {
        ret_ptr = ResetAllDynamicBuffers(num_of_services, num_of_events, MAX_LONG_SYNOPSIS_LEN);
    }
    else
    {   /* This should never happen */
        FreeAllDynamicMemories(NULL);
    }
    
    return ret_ptr;
} 


/******************************************************************************
 *
 *  Function Name : SetAllDynamicBuffers
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* ResetAllDynamicBuffers(ULONG max_services,
                                    ULONG max_events,
                                    ULONG max_lsynopsis_len)
{
    
    /* Initialise all buffers with zero */
    MemSetAllDynamicBuffers();

    /* Set service list pointer */
    SetBufferServList(f_cal_grid_window_resp.ptr,
                      f_cal_grid_window_serv_list.ptr,
                      max_services,
                      max_events);
    
    /* Set event list pointer */
    SetBufferServEvList(f_cal_grid_window_resp.ptr,
                        f_cal_grid_window_ev_list.ptr,
                        max_events);

    /* Set long synopsis pointers */
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    SetBufferLongSynopsis(f_cal_grid_window_resp.ptr,
                          f_cal_grid_window_long_synopsis.ptr,
                          max_lsynopsis_len);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */

    return (void *)&f_cal_grid_window_resp;
}


/******************************************************************************
 *
 *  Function Name : MemSetAllDynamicBuffers
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void MemSetAllDynamicBuffers(void)
{
    (void)memset((void*)f_cal_grid_window_resp.ptr, 0, f_cal_grid_window_resp.size);
    (void)memset((void*)f_cal_grid_window_serv_list.ptr, 0, f_cal_grid_window_serv_list.size);
    (void)memset((void*)f_cal_grid_window_ev_list.ptr, 0, f_cal_grid_window_ev_list.size);
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    (void)memset((void*)f_cal_grid_window_long_synopsis.ptr, 0, f_cal_grid_window_long_synopsis.size);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
}


/******************************************************************************
 *
 *  Function Name : CreateAllDynamicMemories
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static STATUS CreateAllDynamicMemories(ULONG max_services,
                                        ULONG max_events,
                                        ULONG max_lsynopsis_len)
{
    STATUS ret_status = NOT_OK;

    MemSetDynamicMemory();

    f_cal_grid_window_resp.size = sizeof(CAL_GRID_WINDOW_RESP);
    ret_status = RequestMemory(&f_cal_grid_window_resp);

    f_cal_grid_window_serv_list.size = (sizeof(CAL_GRID_WINDOW_SERV) * max_services);
    ret_status |= RequestMemory(&f_cal_grid_window_serv_list);

    f_cal_grid_window_ev_list.size = (sizeof(CAL_GRID_WINDOW_EV) * max_events * max_services);        
    ret_status |= RequestMemory(&f_cal_grid_window_ev_list);

#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    f_cal_grid_window_long_synopsis.size = (max_lsynopsis_len * max_events * max_services);
    ret_status |= RequestMemory(&f_cal_grid_window_long_synopsis);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : MemSetDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void MemSetDynamicMemory(void)
{
    (void)memset((void*)&f_cal_grid_window_resp, 0, sizeof(f_cal_grid_window_resp));
    (void)memset((void*)&f_cal_grid_window_serv_list, 0, sizeof(f_cal_grid_window_serv_list));
    (void)memset((void*)&f_cal_grid_window_ev_list, 0, sizeof(f_cal_grid_window_ev_list));
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    (void)memset((void*)&f_cal_grid_window_long_synopsis, 0, sizeof(f_cal_grid_window_long_synopsis));
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
}


/******************************************************************************
 *
 *  Function Name : PutDynamicMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void PutDynamicMemory(void *tag)
{
    tag = tag;
    /* Do nothing */
}


/******************************************************************************
 *
 *  Function Name : FreeAllDynamicMemories
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void FreeAllDynamicMemories(void *tag)
{
    tag = tag; /* Dummy */
        
    CORE_DBG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "FreeAllDynamicMemories",
             "Freeing Grid Memory"));
               	
    ReleaseMemory((MEMORY_OBJECT*)&f_cal_grid_window_resp);
    ReleaseMemory((MEMORY_OBJECT*)&f_cal_grid_window_serv_list);
    ReleaseMemory((MEMORY_OBJECT*)&f_cal_grid_window_ev_list);
#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
    ReleaseMemory((MEMORY_OBJECT*)&f_cal_grid_window_long_synopsis);
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */
}


/******************************************************************************
 *
 *  Function Name : GetStaticMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* GetGridWindowMemory(void)
{
    void *ret_val = NULL;
    
    if(TRUE == f_cal_grid_window_resp.lock_status)
    {
        ret_val = (void*)&f_cal_grid_window_resp;
    }

    return ret_val;
}


/******************************************************************************
 *
 *  Function Name : Dummy_CreateGridWindowMemory
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void* Dummy_CreateGridWindowMemory(ULONG num_of_services, ULONG num_of_events)
{
    /*01475369*/
    PutStaticDynamicMemory(NULL);

    ((CAL_GRID_WINDOW_RESP *)f_cal_grid_window_resp.ptr)->num_services = num_of_services;
    ((CAL_GRID_WINDOW_RESP *)f_cal_grid_window_resp.ptr)->max_events = num_of_events;
    
    /* Return the pointer for the memory which is already created */
    return (void*)&f_cal_grid_window_resp;
}


/******************************************************************************
 *
 *  Function Name : ChangeGridWindowCreateHandleFunction
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void ChangeGridWindowCreateHandleFunction(void)
{
    grid_window_handlers[CONFIG_GRID_WINDOW_MEM_TYPE].create_memory = Dummy_CreateGridWindowMemory;
}


/******************************************************************************
 *
 *  Function Name : SetBufferServList
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void SetBufferServList(CAL_GRID_WINDOW_RESP *resp, 
                              CAL_GRID_WINDOW_SERV *serv_list,
                              ULONG max_services,
                              ULONG max_events)
{
    resp->num_services = max_services;
    resp->max_events = max_events;
    resp->serv_list = &serv_list[0];
}


/******************************************************************************
 *
 *  Function Name : SetBufferServEvList
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void SetBufferServEvList(CAL_GRID_WINDOW_RESP *resp,
                                UBYTE *ev_list,
                                ULONG max_events)
{
    ULONG serv_indx = 0;
        
    for(serv_indx = 0; serv_indx < resp->num_services; serv_indx++)
    {
        resp->serv_list[serv_indx].num_of_events = max_events;
        resp->serv_list[serv_indx].ev_list = 
            (CAL_GRID_WINDOW_EV *)(ev_list + (serv_indx * max_events * sizeof(CAL_GRID_WINDOW_EV)));
    }
}

#ifdef ENABLE_GRID_WINDOW_LONGSYNOPSIS
/******************************************************************************
 *
 *  Function Name : SetBufferLongSynopsis
 *  Description   : 
 *
 *  Params        : 
 *                  
 *  Changes       : 
 *  Returns       : 
 *
 ******************************************************************************/
static void SetBufferLongSynopsis(CAL_GRID_WINDOW_RESP *resp, 
                                  UBYTE *l_synopsis,
                                  ULONG l_synopsis_len)
{
    ULONG serv_indx = 0;
    ULONG ev_indx = 0;
    ULONG max_events = 0;

    for(serv_indx = 0; serv_indx < resp->num_services; serv_indx++)
    {
        max_events = resp->serv_list[serv_indx].num_of_events;
        
        for(ev_indx = 0; ev_indx < max_events; ev_indx++)
        {            
            resp->serv_list[serv_indx].ev_list[ev_indx].long_synopsis_len = l_synopsis_len;
            resp->serv_list[serv_indx].ev_list[ev_indx].long_synopsis =   \
               (l_synopsis + (serv_indx * max_events * l_synopsis_len) + (ev_indx * l_synopsis_len));
        }
    }
}
#endif /* ENABLE_GRID_WINDOW_LONGSYNOPSIS */


