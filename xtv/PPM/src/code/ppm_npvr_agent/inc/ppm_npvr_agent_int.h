/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_int.h
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM NPVR Agent internal interfaces declaration.
 *
 ******************************************************************************/

#ifndef _PPM_NPVR_AGENT_INT_H_
#define _PPM_NPVR_AGENT_INT_H_

/* Structure defined for representing NPVR Agent session information */
typedef struct _ppm_npvr_agent_request_session_
{
    bool in_use;                                /* Flag indicating whether session is free or in use. */
    PPM_API_REQUEST_HANDLE req_handle;          /* PPM Request handle acting as identifier for npvr agent session with PPM. */
    PPSC_API_REQUEST_HANDLE *p_ppsc_req_hdl;    /* Reference to list of PPSC request handles and memory for list will be allocated dynamically. */
    uint32_t req_count;                         /* Number of Request items being operated. */
    uint32_t num_active_ppsc_requests;          /* Number of Active PPSC requests for each PPM request. */
    PPM_INT_STATUS resp_status;                 /* Cumulative response status of PPSC requests. */
} PPM_NPVR_AGENT_REQUEST_SESSION;

PPSC_API_STATUS PPM_nPVRAgentPPSRequestCb(PPSC_API_RESPONSE *response);

#endif /* _PPM_NPVR_AGENT_INT_H_ */
