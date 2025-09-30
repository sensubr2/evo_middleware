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
*  File Name           : iris-data-impl-itc-event-scd-xcon.h
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef _IRIS_IMPL_SCD_XCON_MGR_ITC_EVENT_H_
#define _IRIS_IMPL_SCD_XCON_MGR_ITC_EVENT_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* General includes for Evo middleware*/

/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"                        /* For 'SERVICE_REF' */

/* Intermodule includes*/
#include "xt_t048.h"                        /* For 'XCONNECTION' */
#include "ca_core.h"                        /* For 'HANDLE' */
#include "svm_xcon_resmon.h"                /* For SVM_XCON_RESMON_HANDLE */

#include "iris-mpl-common-types.h"          /* For IRIS_MPL_TAG */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_SCD_XCON_MGR_ITC_EVENT
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/*! \brief This enum contains scd-xcon-mgr ITC event */
typedef enum
{
    E_SCD_XCON_MGR_EVENT_INVALID,
    E_SCD_XCON_MGR_EVENT_RESMON_OPPORTUNITIES_UPDATED,
    E_SCD_XCON_MGR_EVENT_RESMON_RELEASE_REQUEST,
    E_SCD_XCON_MGR_EVENT_RETRY_TIMEOUT,
    E_SCD_XCON_MGR_EVENT_XCON_TIMEOUT,
    E_SCD_XCON_MGR_EVENT_ENABLE_CONTEXT,
    E_SCD_XCON_MGR_EVENT_DISABLE_CONTEXT,
    E_SCD_XCON_MGR_EVENT_XCON_CONNECTED,
    E_SCD_XCON_MGR_EVENT_XCON_RUNNING,
    E_SCD_XCON_MGR_EVENT_XCON_STOPPED,
    E_SCD_XCON_MGR_EVENT_XCON_DISCONNECTED,
    E_SCD_XCON_MGR_EVENT_SERVICE_FAILED,
    E_SCD_XCON_MGR_EVENT_PMT_UPDATED,
    E_SCD_XCON_MGR_EVENT_NIT_UPDATED,
    E_SCD_XCON_MGR_EVENT_THREAD_TERMINATE,
    E_SCD_XCON_MGR_EVENT_LAST
} E_SCD_XCON_MGR_EVENT;

typedef struct
{
    SVM_XCON_RESMON_HANDLE resmon_handle;
    SVM_XCON_RESMON_EVENT resmon_event;
}SCD_XCON_MGR_RESMON_EVENT_PAYLOAD;

typedef struct
{
    XCONNECTION xconnection;
    XCONN_CONNECT_RESULT connect_result;
}SCD_XCON_MGR_XCON_CONNECT_EVENT_PAYLOAD;

typedef struct
{
    XCONNECTION xconnection;
    XCONN_RUN_RESULT run_result;
}SCD_XCON_MGR_XCON_RUN_EVENT_PAYLOAD;

typedef struct
{
    XCONNECTION xconnection;
    XCONN_STOP_RESULT stop_result;
}SCD_XCON_MGR_XCON_STOP_EVENT_PAYLOAD;

typedef struct
{
    XCONNECTION xconnection;
    XCONN_DISCONNECT_RESULT disconnect_result;
}SCD_XCON_MGR_XCON_DISCONNECT_EVENT_PAYLOAD;

typedef struct
{
    ULONG timer_id;
    TAG user_data;
} SCD_XCON_MGR_TIMEOUT_PAYLOAD;

typedef struct
{
    IRIS_MPL_TAG mpl_service_tag;
} SCD_XCON_MGR_MPL_TAG_PAYLOAD;

typedef struct
{
    HANDLE pmt_handle;
} SCD_XCON_MGR_PMT_UPDATE_PAYLOAD;

typedef struct _SCD_XCON_MGR_EVENT_PAYLOAD
{
    E_SCD_XCON_MGR_EVENT event_type;

    union _event_data{
        SCD_XCON_MGR_RESMON_EVENT_PAYLOAD resmon_event_payload;
        SCD_XCON_MGR_TIMEOUT_PAYLOAD timeout_payload;
        SCD_XCON_MGR_XCON_CONNECT_EVENT_PAYLOAD xcon_connect_event;
        SCD_XCON_MGR_XCON_RUN_EVENT_PAYLOAD xcon_run_event;
        SCD_XCON_MGR_XCON_STOP_EVENT_PAYLOAD xcon_stop_event;
        SCD_XCON_MGR_XCON_DISCONNECT_EVENT_PAYLOAD xcon_disconnect_event;
        SCD_XCON_MGR_MPL_TAG_PAYLOAD mpl_tag_payload;
        SCD_XCON_MGR_PMT_UPDATE_PAYLOAD pmt_update_payload;
    } data;
} SCD_XCON_MGR_EVENT_PAYLOAD;

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/


/** @} IRIS_IMPL_SCD_XCON_MGR_ITC_EVENT */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_SCD_XCON_MGR_ITC_EVENT_H_ */

