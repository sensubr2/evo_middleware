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
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_booking.h
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPS NPVR Agent booking internal interfaces.
 *
 ******************************************************************************/

#ifndef _PPM_NPVR_AGENT_BOOKING_
#define _PPM_NPVR_AGENT_BOOKING_

PPM_INT_STATUS PPM_nPVRAgent_AddBooking(PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_req_sess,
                                         uint32_t request_count,
                                         PPM_INT_PARAMS_ARR *int_params_arr);

#endif /* _PPM_NPVR_AGENT_BOOKING_ */
