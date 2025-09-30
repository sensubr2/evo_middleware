/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemalarm.c
* Author           : Karuppaiya.K
* Originated       :
*
* Description      : Interface related to alarm .
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include "ucos.h"
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */
#include "stdint.h"
#include "stdbool.h"

/* Intramodule includes */
#include "apitype.h"
#include "apixdbg.h"
#include "rtc.h"
#include "ca_core.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemtime.h"
#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"
#include "systemalarm.h"
#include "systemalarm_private.h"

OS_EVENT *system_alarm_sem;

static void SYSTEMALARM_CreateSyncSem(void);
static void SYSTEMALARM_SemLock(void);
static void SYSTEMALARM_SemUnLock(void);

/*
 * alarm_list_head points to first node in list, alarm_list_end points to last node in list
 * initialise both to NULL, meaning no nodes in list yet
 *
 */
static ALARM_NODE*                  alarm_list_head = (ALARM_NODE *) NULL;
static ALARM_NODE*                  alarm_list_end = (ALARM_NODE *) NULL;
/* Component id for debug logs */
static uint8_t                      f_alarm_logging_id;
/* alarm initialization should happen only once */
static bool                         f_alarm_init_flag = false;
/* alarm count */
static uint16_t                     f_alarm_count = 0U;
/* Alarm memory pool related */
static MEMMAN_API_MemoryPoolHandle* f_SYSTEMALARM_pool = NULL;

/*******************************STATIC FUNCTIONS******************************************/

static SYSTEM_STATUS SYSTEMALARM_InitDiag(void);

static SYSTEM_STATUS ALARM_PRIV_NodeAdd(
                        const SYSTEMALARM_ALARM_INFO alarm_info ,
                        SYSTEMALARM_ALARM_HANDLE *handle_id,
                        uint32_t timer_id );

static ALARM_NODE* ALARM_PRIV_SearchHandle(
                        uint32_t handle_id );

static ALARM_NODE* ALARM_PRIV_SearchTimer(
                        uint32_t timer_id );

static void ALARM_PRIV_NodeDelete(
                        ALARM_NODE *ptr );

static void ALARM_PRIV_Callback(
                        void *timer_id );

/*****************************************************************************************/

/*===========================================================================*/
/** \brief SYSTEMALARM_InitDiag
 *
 *  \param[in] void.
 *  \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 *  \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS SYSTEMALARM_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    /* flag to check diag initialization status */
    static bool   alarm_diag_Initialised = false ;
    uint32_t      alarm_logging_id = SYSTEMALARM_COMP_ID;

    if( !alarm_diag_Initialised )
    {
        status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"CMCF_Systemalarm",
                                        0U,
                                        NULL,
                                        &alarm_logging_id );
        if( status == DIAG_LOG_STATUS_SUCCESS )
        {
            f_alarm_logging_id = (uint8_t)alarm_logging_id;
            alarm_diag_Initialised = true;
        }
        else
        {
            status = DIAG_LOG_STATUS_FAILURE;
        }
    }
    return (status);
    }


/*===========================================================================*/
/** \brief ALARM_PRIV_GetUniqueHandle
 *         This method generates unique handle whenever new alarm is requested.
 *         alarm_handle = ((alarm_type << 30) | (alarm_count << 14)
 *                                            | unique_identifier)
 *
 *  \param[in] alarm_type - absolute or relative type alarm.
 *  \param[in] alarm_count - total number of active alarm.
 *
 *  \return                 Unique handle for the requested alarm.
 *
 */
/*===========================================================================*/
static SYSTEMALARM_ALARM_HANDLE ALARM_PRIV_GetUniqueHandle (
                            bool alarm_type,
                            uint16_t alarm_count)
{
    static uint16_t unique_identifier = 0;
    SYSTEMALARM_ALARM_HANDLE alarm_handle;
    /* wrap unique_identifier value at (0-13) = ((2 pow 14)-1) = 0x3FFF */
    if(unique_identifier >= 0x3FFF)
    {
        unique_identifier = 0;
    }
    unique_identifier += 1;
    /* Generate module handle from array index and unique number */
    alarm_handle = ALARM_CREATE_HANDLE(alarm_type,
                                        alarm_count,
                                        unique_identifier);

    return (alarm_handle);
}

/*===========================================================================*/
/** \brief ALARM_PRIV_NodeAdd
 *         This initialises a node, allocates memory for the node, and
 *         adds a node to the end of the list. Must pass it the node details.
 *
 *  \param[in] SYSTEMALARM_ALARM_INFO - Alarm info structure.
 *  \param[in] handle_id - alarm handle returned to client.
 *  \param[in] timer_id - timer id returned by core.
 *  \return #SYSTEMALARM_STATUS_OK - Node added successfully.
 *  \return #SYSTEMALARM_STATUS_FAILED- Invalid parameter passed.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS ALARM_PRIV_NodeAdd(
                        const SYSTEMALARM_ALARM_INFO alarm_info ,
                        SYSTEMALARM_ALARM_HANDLE *handle_id,
                        uint32_t timer_id )
{
    SYSTEM_STATUS      status = SYSTEMALARM_STATUS_FAILED;
    ALARM_NODE*        alarm_node = NULL;
    bool               loop_ctrl_flag = false;/* Do not alter */

    DIAG_DECLARE_FUNCTION("ALARM_PRIV_NodeAdd");

    SYSTEMALARM_SemLock();

    do
    {
        DIAG_LOG_FN_ENTRY (f_alarm_logging_id);
        /* Allocate memory to save request details */
        alarm_node = (ALARM_NODE*) MEMMAN_API_AllocStaticP(
                        f_SYSTEMALARM_pool, sizeof(ALARM_NODE));
        if(NULL == alarm_node)
        {
            DIAG_LOG_ERROR(f_alarm_logging_id, ("Memory allocation failed"));
            break;
        }

        /*
         * save alarm details
         */
        alarm_node->alarm_info = alarm_info;
        alarm_node->timer_id = timer_id;
        alarm_node->next = NULL;
        alarm_node->timer_elapsed = false;
        if((alarm_list_head == NULL) && (alarm_list_end == NULL))
        {
            /* adding first item */
            alarm_list_head = alarm_node;
            alarm_list_end = alarm_node;
        }
        else
        {
            /* add at the end */
            alarm_list_end->next = alarm_node;
            alarm_list_end = alarm_node;
        }

        f_alarm_count++;

        if(NULL != handle_id)
        {
            alarm_node->handle_id = ALARM_PRIV_GetUniqueHandle(
                    alarm_node->alarm_info.is_absolute, f_alarm_count);
            (*handle_id) = alarm_node->handle_id;
            DIAG_LOG_INFO(f_alarm_logging_id, ("Handle Generated[0x%x]", (*handle_id)));
        }
        status = SYSTEMALARM_STATUS_OK;

    }while(loop_ctrl_flag);

    SYSTEMALARM_SemUnLock();

    return(status);
}

/*===========================================================================*/
/** \brief ALARM_PRIV_SearchHandle
 *         search the list for a handle_id, and return a pointer to the found node.
 *         accepts a handle_id to search for ,it searches from the start of the list.
 *
 *  \param[in] handle_id - handle_id to search for.
 *  \return ALARM_NODE* - pointer to the found node
 *
 */
/*===========================================================================*/
static ALARM_NODE* ALARM_PRIV_SearchHandle(
                        uint32_t handle_id )
{
    ALARM_NODE *ptr = alarm_list_head;

    /*
     * search until handle_id found or end of the list reached
     */
    while((ptr != NULL) && (ptr->handle_id != handle_id))
    {
        ptr = ptr->next;
    }
    /*
     * returns pointer to the found node or NULL if not exists in the list
     */
    return(ptr);
}

/*===========================================================================*/
/** \brief ALARM_PRIV_SearchTimer
 *         search the list for a timer_id, and return a pointer to the found node.
 *         accepts a timer_id to search for,it searches from the start of the list.
 *
 *  \param[in] timer_id - timer_id to search for.
 *  \return ALARM_NODE* - pointer to the found node
 *
 */
/*===========================================================================*/
static ALARM_NODE* ALARM_PRIV_SearchTimer(
                        uint32_t timer_id )
{
    ALARM_NODE *ptr = alarm_list_head;

    /*
     * search until timer_id found or end of the list reached
     */
    while((ptr != NULL) && (ptr->timer_id != timer_id))
    {
        ptr = ptr->next;
    }
    /*
     * returns pointer to the found node or NULL if not exists in the list
     */
    return(ptr);
}

/*===========================================================================*/
/** \brief ALARM_PRIV_NodeDelete
 *         deletes the specified node pointed to by 'ptr' from the list
 *
 *  \param[in] ptr - pointer to the Node to be deleted.
 *  \return Nothing
 *
 */
/*===========================================================================*/
static void ALARM_PRIV_NodeDelete(
                        ALARM_NODE *ptr )
{
    ALARM_NODE* temp = NULL;
    ALARM_NODE* prev = NULL;

    DIAG_DECLARE_FUNCTION("ALARM_PRIV_NodeDelete");

    SYSTEMALARM_SemLock();

    DIAG_LOG_FN_ENTRY(f_alarm_logging_id);

    if(ptr != NULL)
    {
        temp = ptr;
        prev = alarm_list_head;
        if( temp == prev ) /* Delete head node */
        {
            alarm_list_head = alarm_list_head->next;
            if( alarm_list_end == temp )    /* List size = 1 */
            {
                alarm_list_end = alarm_list_end->next;
            }
        }
        else
        {
            while( prev->next != temp )
            {
                prev = prev->next;
            }
            prev->next = temp->next;
            if( alarm_list_end == temp )
            {
                alarm_list_end = prev;
            }
        }
        (void)MEMMAN_API_FreeStaticP(f_SYSTEMALARM_pool,
                         (void*)temp);
            f_alarm_count--;

    }
    DIAG_LOG_FN_EXIT(f_alarm_logging_id, 0);

    SYSTEMALARM_SemUnLock();
}

/*===========================================================================*/
/** \brief ALARM_PRIV_Callback
 *         Will check for repeated alarms and calls client callback.
 *
 *  \param[in] timer_id - Handle returned by CoreSetAlarm.
 *  \return Nothing
 *
 */
/*===========================================================================*/
static void ALARM_PRIV_Callback(
                        void *timer_id )
{
    uint32_t    timeout = 0U;
    ALARM_NODE* node = NULL;

    DIAG_DECLARE_FUNCTION("ALARM_PRIV_Callback");

    SYSTEMALARM_SemLock();

    DIAG_LOG_FN_ENTRY(f_alarm_logging_id);

    node = ALARM_PRIV_SearchTimer((uint32_t)timer_id);
    if(node != NULL)
    {
        if ( node->alarm_info.is_absolute == false )
        {
            /*
             * Call client callback function
             */
            node->alarm_info.alarm_data.rel_info.callback(
                                                        (SYSTEMALARM_ALARM_HANDLE)node->handle_id,
                                                        node->alarm_info.alarm_data.rel_info.user_data );

            /*
             * Check for repeated alarms
             */
            if( node->alarm_info.alarm_data.rel_info.is_repeating == true )
            {
                timeout = (node->alarm_info.alarm_data.rel_info.timeout)/RTC_TIMER_UNITS_MS;       /* convert msec to ticks */
                node->timer_id = (uint32_t)CORE_SetAlarm(timeout, ALARM_PRIV_Callback );
            }
            else
            {
                /*
                 * Do not delete the node now, delete it only when SYSTEMALARM_Cancel is called.
                 * Here, only mark the node saying timer has elapsed, so that when SYSTEMALARM_Cancel
                 * is called, we do not call Core Alarm cancel again.
                 */
                 node->timer_elapsed = true;
#ifdef ENABLE_CD_SUPPORT
			    SYSTEMALARM_SemUnLock();
                 ALARM_PRIV_NodeDelete(node);
			    SYSTEMALARM_SemLock();
#endif
            }

        }
        else
        {
            /*
             * Call client callback function
             */
            node->alarm_info.alarm_data.abs_info.callback(
                                                        (SYSTEMALARM_ALARM_HANDLE)node->handle_id,
                                                        node->alarm_info.alarm_data.abs_info.user_data );
             /*
              * Do not delete the node now, delete it only when SYSTEMALARM_Cancel is called.
              * Here, only mark the node saying timer has elapsed, so that when SYSTEMALARM_Cancel
              * is called, we do not call Core Alarm cancel again.
              */
            node->timer_elapsed = true;
#ifdef ENABLE_CD_SUPPORT
		    SYSTEMALARM_SemUnLock();
            ALARM_PRIV_NodeDelete(node);
		    SYSTEMALARM_SemLock();
#endif
        }

    }

    DIAG_LOG_FN_EXIT(f_alarm_logging_id, 0);

    SYSTEMALARM_SemUnLock();
}
/*===========================================================================*/
/**  \brief Set an alarm
 *
 *  \param[in] info - The requested alarm information.
 *  \param[out] handle - Handle to the set alarm.
 *
 *  \return SYSTEMALARM_STATUS_OK - The alarm was set successfully.
 *  \return SYSTEMALARM_LIMIT_REACHED - There are no free alarms available in the system.
 *  \return SYSTEMALARM_TIME_NOT_AVAILABLE - System time is not available (for absolute alarms).
 *  \return SYSTEMALARM_STATUS_FAILED - The function has failed for a different reason.
 *
 *  This method sets the alarm. The alarm can be absolute or relative.
 *  When setting an absolute alarm, the SYSTEMTIME should be available.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Set (
                        const SYSTEMALARM_ALARM_INFO *info,
                        SYSTEMALARM_ALARM_HANDLE *handle )
{
    SYSTEM_STATUS       status = SYSTEMALARM_STATUS_OK;
    SYSTEMTIME_TIMEDATE currTime = 0U;
    uint32_t            timer_id = 0U;
    uint32_t            timeout = 0U;
    bool                loop_ctrl_flag = false;/* Do not alter */

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Set");
    do
    {
        DIAG_LOG_FN_ENTRY(f_alarm_logging_id);

        /* Check if alarm module is initialized */
        if(!f_alarm_init_flag)
        {
            status = SYSTEMALARM_STATUS_FAILED;
            DIAG_LOG_ERROR(f_alarm_logging_id, ("Alarm Not Initialized"));
            break;
        }

        /* Check if input is valid */
        if((info == NULL) || (handle == NULL))
        {
            status = SYSTEMALARM_STATUS_INVALID_PARAMS;
            DIAG_LOG_ERROR(f_alarm_logging_id, ("Invalid input"));
            break;
        }

        if(f_alarm_count == (MAX_SYSTEM_ALARMS - 1U))
        {
            status = SYSTEMALARM_LIMIT_REACHED;
            /* Increase alarm array size (NUM_OF_TIMERS) in rtc.h */
            DIAG_LOG_INFO(f_alarm_logging_id, ("MAX_SYSTEM_ALARMS reached"));
            break;
        }

        if( info->is_absolute == true )
        {
            status = SYSTEMTIME_GetTime(&currTime);    /* Get current time */

            if(status != SYSTEMTIME_STATUS_OK)
            {
                status = SYSTEMALARM_TIME_NOT_AVAILABLE;
                DIAG_LOG_ERROR(f_alarm_logging_id, ("Time is not available"));
                break;
            }

            if(info->alarm_data.abs_info.timeout < currTime)
            {
                status = SYSTEMALARM_STATUS_FAILED;
                DIAG_LOG_ERROR(f_alarm_logging_id, ("Alarm set to past time"));
                break;
            }

            /* convert abs time to ticks */
            timeout = ((info->alarm_data.abs_info.timeout - currTime) * TICKS_PER_SECOND);
            /* Actual alarm set call */
            timer_id = (uint32_t)CORE_SetAlarm(timeout,ALARM_PRIV_Callback );

            if((void *)timer_id == NULL)
            {
                status = SYSTEMALARM_LIMIT_REACHED;
                /* Increase alarm array size (NUM_OF_TIMERS) in rtc.h */
                DIAG_LOG_ERROR(f_alarm_logging_id, ("CORE_SetAlarm failed"));
                break;
            }
            status = ALARM_PRIV_NodeAdd(*info, handle, timer_id);    /* Maintain List of Alarms */
            if(status != SYSTEMALARM_STATUS_OK)
            {
                *handle = (SYSTEMALARM_ALARM_HANDLE)SYSTEMALARM_HANDLE_ILLEGAL;
                CORE_CancelAlarm((TAG)timer_id);
                status = SYSTEMALARM_STATUS_FAILED;
                DIAG_LOG_ERROR(f_alarm_logging_id, ("Memory allocation failed"));
                break;
            }
        }
        else    /* Relative alarm */
        {
            timeout = (info->alarm_data.rel_info.timeout)/RTC_TIMER_UNITS_MS;       /* convert msec to ticks */
            timer_id = (uint32_t)CORE_SetAlarm(timeout, ALARM_PRIV_Callback );
            if((void *)timer_id == NULL)
            {
                status = SYSTEMALARM_LIMIT_REACHED;
                /* Increase alarm array size (NUM_OF_TIMERS) in rtc.h */
                DIAG_LOG_ERROR(f_alarm_logging_id, ("CORE_SetAlarm failed"));
                break;
            }

            status = ALARM_PRIV_NodeAdd(*info, handle, timer_id);    /* Maintain List of Alarms */
            if(status != SYSTEMALARM_STATUS_OK)
            {
                *handle = (SYSTEMALARM_ALARM_HANDLE)SYSTEMALARM_HANDLE_ILLEGAL;
                CORE_CancelAlarm((TAG)timer_id);
                status = SYSTEMALARM_STATUS_FAILED;
                DIAG_LOG_ERROR(f_alarm_logging_id, ("Memory allocation failed"));
                break;
            }
        }

    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(f_alarm_logging_id, status);

    return(status);
}

/*===========================================================================*/
/** \brief Cancel an Alarm
 *  \param[in] handle - The handle for the alarm to cancel.
 *
 *  \return SYSTEMALARM_STATUS_OK - The alarm was cancelled successfully
 *  \return SYSTEMALARM_INVALID_HANDLE - The alarm handle passed is invalid.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Cancel(SYSTEMALARM_ALARM_HANDLE handle)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;
    ALARM_NODE*   node = NULL;
    bool          loop_ctrl_flag = false;/* Do not alter */

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");

    do
    {
        DIAG_LOG_FN_ENTRY(f_alarm_logging_id);

        /* Check if alarm module is initialized */
        if(!f_alarm_init_flag)
        {
            status = SYSTEMALARM_STATUS_FAILED;
            DIAG_LOG_ERROR(f_alarm_logging_id, ("Alarm Not Initialized"));
            break;
        }

        /* Check if input is valid */
        DIAG_LOG_INFO(f_alarm_logging_id, ("Handle Req For Delete[0x%x]", handle));
        node = ALARM_PRIV_SearchHandle(handle);
        if( node != NULL )  /* Cancel before timeout */
        {
            if ( node->timer_elapsed == false )
            {
                CORE_CancelAlarm((TAG)node->timer_id);
            }
            else
            {
                DIAG_LOG_INFO(f_alarm_logging_id, ("Timer Already Elapsed; just delete the node[0x%x]", node ));
            }
            
            ALARM_PRIV_NodeDelete(node);
            node = NULL;
        }
        else    /* Passed either an invalid handle or request came after timeout */
        {
            DIAG_LOG_INFO(f_alarm_logging_id, ("Node Not Found in List" ));
            status = SYSTEMALARM_INVALID_HANDLE;
        }

    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(f_alarm_logging_id, status);

    return (status);
}

/*===========================================================================*/
/**  \brief Initialize the interface.
  *
  *  \return SYSTEMALARM_STATUS_OK if completed successfully.
  *  \return SYSTEMALARM_STATUS_FAILED The function has failed.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Init(void)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Init");
    SYSTEMALARM_InitDiag();
    DIAG_LOG_FN_ENTRY (f_alarm_logging_id);

    if( !f_alarm_init_flag )
    {
        status =  MEMMAN_API_Init();

        if (status == MEMMAN_API_STATUS_OK)
        {
            status =  MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_SYSTEMALARM_pool,
                                               "SYSTEMALARM_POOL",
                                               NULL,
                                               ALARM_PARTITION_SIZE);
            if (status == MEMMAN_API_STATUS_OK)
            {
                SYSTEMALARM_CreateSyncSem();
                f_alarm_init_flag = true;
                status = SYSTEMALARM_STATUS_OK;
            }
        }
        else
        {
            status = SYSTEMALARM_STATUS_FAILED;
        }

    }

    DIAG_LOG_FN_EXIT(f_alarm_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**  \brief Terminate the interface.
  *
  *
  *  \return SYSTEMALARM_STATUS_OK if completed successfully.
  *  \return SYSTEMALARM_STATUS_FAILED The function has failed.
  *
  *  The function terminates the alarm interface. For each call of SYSTEMALARM_Init a call to SYSTEMALAM_Term should be made.
  *  All the active alarms should be cancelled by calling SYSTEMALARM_Cancel, before the call to SYSTEMALARM_Term.
  */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_Term(void)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Term");
    DIAG_LOG_FN_ENTRY (f_alarm_logging_id);

#if 0 /*TODO: This should be updated*/
    if (f_alarm_init_flag)
    {
        f_alarm_init_flag = false;

        status = MEMMAN_API_MemoryPoolDestroyP(f_SYSTEMALARM_pool);
        if(status != MEMMAN_API_STATUS_OK)
        {
            status = SYSTEMALARM_STATUS_FAILED;
        }
        else
        {
            status = MEMMAN_API_Term();
            if(status == MEMMAN_API_STATUS_OK)
            {
                status = SYSTEMALARM_STATUS_OK;
            }
            else
            {
                status = SYSTEMALARM_STATUS_FAILED;
            }
        }
    }
#endif


    DIAG_LOG_FN_EXIT(f_alarm_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**
 * \brief Return component version string.
 *
 * \param[out] pStaticVersionString null terminated version string.{SIZENULL SIZECONST(256)}.
 *
 * \return #SYSTEMALARM_STATUS_OK if completed successfully.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMALARM_GetVersionString(char *pStaticVersionString)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;
    if (pStaticVersionString != NULL )
    {
        CREATE_VERSION_STRING(SYSTEMALARM_NAME, __DATE__, SYSTEMALARM_VERSION_STR, pStaticVersionString);
    }
    else
    {
        status = SYSTEMALARM_STATUS_INVALID_PARAMS;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SYSTEMALARM_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void SYSTEMALARM_CreateSyncSem(void)
{
    static bool alarm_init_flag = false;/* Do not alter */
    if(false == alarm_init_flag)
    {
        system_alarm_sem = OSSemCreate(1);
        alarm_init_flag = true;
    }
}

/*******************************************************************************
 *
 *  Function Name : SYSTEMALARM_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void SYSTEMALARM_SemLock(void)
{
    uint16_t error_flag;
    OSSemPend(system_alarm_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : SYSTEMALARM_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void SYSTEMALARM_SemUnLock(void)
{
    (void)OSSemPost(system_alarm_sem);
}
