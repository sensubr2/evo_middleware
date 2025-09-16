/*****************************************************************************
 *  Copyright (c) 2013  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_cancel.h
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent Delete Booking (CANCEL) prototypes.
 *
 ******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_CANCEL_
#define _PPM_LOCAL_AGENT_CANCEL_

#if 0
/* Below structures are not required for now                            */
/* They are intended to be used for supressing multiple event deletions */
typedef struct _XPID
{
    ULONG xtv_pid;
    bool is_used;
} XPID;

typedef struct _PPM_LOCAL_RESPONSE_SUPRESS_LIST
{
    XPID *xpid;
    PPM_API_REQUEST_HANDLE request_handle;
    uint32_t active_count;
    uint32_t total_count;
    struct _PPM_LOCAL_RESPONSE_SUPRESS_LIST *next;
} XPID_SUPRESS_LIST;
#endif

/* @brief : Cancel / Delete a planner item. */
PPM_INT_STATUS PPM_LocalAgent_CancelBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr);

#endif /* _PPM_LOCAL_AGENT_CANCEL_ */
