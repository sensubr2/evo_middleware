/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-data-impl-itc-event.h
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef _IRIS_IMPL_DATA_ITC_EVENT_H_
#define _IRIS_IMPL_DATA_ITC_EVENT_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */
#include <sys/time.h>       /* For 'struct timezone' used in ucos.h */

/* General includes for Evo middleware*/
#include "ucos.h"           /* For 'OS_EVENT' */

#include "iris-data-impl-itc-event-scd-xcon.h"  /* For SCD_XCON_MGR_EVENT_PAYLOAD */
#include "iris-impl-util-thread.h"              /* For TIMER_HANDLE */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_DATA_ITC_EVENT
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

typedef enum _E_IRIS_MPL_DATA_EVENT_TYPE
{
    E_IRIS_MPL_DATA_EVENT_TYPE_UNDEF = 0,
    E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_INITIALIZE,
    E_IRIS_MPL_DATA_EVENT_TYPE_SCD_START,
    E_IRIS_MPL_DATA_EVENT_TYPE_SCD_STOP,
    E_IRIS_MPL_DATA_EVENT_TYPE_START_DATA_FEED,
    E_IRIS_MPL_DATA_EVENT_TYPE_STOP_DATA_FEED,
    E_IRIS_MPL_DATA_EVENT_TYPE_RUN_LEVEL_TERMINATE,
    E_IRIS_MPL_DATA_EVENT_TYPE_PMT_CB_RECIEVED,
    E_IRIS_MPL_DATA_EVENT_TYPE_NIT_CB_RECIEVED,
    E_IRIS_MPL_DATA_EVENT_TYPE_SCD_RESTART,
    E_IRIS_MPL_DATA_EVENT_TYPE_DATA_PROCESSING_STATUS_HANDLING,
    E_IRIS_MPL_DATA_EVENT_TYPE_RETRY_TIMEOUT,
    E_IRIS_MPL_DATA_EVENT_TYPE_SCD_XCON,
    E_IRIS_MPL_DATA_EVENT_TYPE_LAST
} E_IRIS_MPL_DATA_EVENT_TYPE;

typedef enum _E_IRIS_MPL_DATA_EVENT_CLASS
{
    E_IRIS_MPL_DATA_EVENT_CLASS_UNDEF = 0,
    E_IRIS_MPL_DATA_EVENT_CLASS_RUN_LEVEL,
    E_IRIS_MPL_DATA_EVENT_CLASS_SCD,
    E_IRIS_MPL_DATA_EVENT_CLASS_DATA_FEED,
    E_IRIS_MPL_DATA_EVENT_CLASS_LAST
} E_IRIS_MPL_DATA_EVENT_CLASS;

typedef struct _IRIS_MPL_SCD_PAYLOAD
{
    XCONNECTION                xconnection;
    XCONNTYPE                  xconn_type;
    uint16_t                   onid;
    uint16_t                   tsid;
    uint16_t                   sid;
    HANDLE                     pmt_handle;
    UBYTE                     *p_program_map_section;
} IRIS_MPL_SCD_PAYLOAD;

typedef struct _IRIS_MPL_FAILURE_DATA_PAYLOAD
{
    XCONNECTION                xconnection;
    TIMER_HANDLE               timer_handle;
    void                       *p_user_data;
} IRIS_MPL_FAILURE_DATA_PAYLOAD;


 typedef struct _IRIS_PES_THREAD_EVENT_PAYLOAD
{
    E_IRIS_MPL_DATA_EVENT_TYPE event_type;
    OS_EVENT                  *p_completion_sem_t;
    bool                       post_on_completion;
    IRIS_IMPL_STATUS          *p_return_status;

    union
    {
        IRIS_MPL_SCD_PAYLOAD scd_payload;
        IRIS_MPL_FAILURE_DATA_PAYLOAD failure_data_payload;
        SCD_XCON_MGR_EVENT_PAYLOAD scd_xcon_mgr;
    } u;
} IRIS_PES_THREAD_EVENT_PAYLOAD;


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


/** @} IRIS_IMPL_DATA_ITC_EVENT */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_DATA_ITC_EVENT_H_ */

