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
 *  File Name           : ppm_local_agent_update.h
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPS Local Agent param mapping (LPS to PPM and vice versa)
 *                        implementation.
 *
 ******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_UPDATE_
#define _PPM_LOCAL_AGENT_UPDATE_

/* @brief : Update booking properties or booking type of already booked */
/*          events or group events.                                     */
PPM_INT_STATUS PPM_LocalAgent_UpdateBookingProp(
                                PPM_API_REQUEST_HANDLE       request_handle,
                                uint32_t                     request_count,
                                PPM_INT_PARAMS_ARR          *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

#endif /* _PPM_LOCAL_AGENT_UPDATE_ */
