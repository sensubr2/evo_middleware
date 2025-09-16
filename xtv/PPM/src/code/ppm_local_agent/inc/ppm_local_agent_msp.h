/*****************************************************************************
*  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO VIDEO Technologies Limited
*  without whose prior written permission its contents must not be published,
*  adaptedc or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM Local Agent interfaces prototypes
*  File Name           : ppm_local_agent_msp.h
*  Author              : ShrinivasK
*  Originated          :
*
*  Description         : PPM Local agent MSP interfaces
*
******************************************************************************/
#ifndef __PPM_LOCAL_AGENT_MSP_H__
#define __PPM_LOCAL_AGENT_MSP_H__

/* @brief : Initialize / Register with  MSP */
PPM_INT_STATUS PPM_LocalAgent_MSPInit( void );

/* @brief : Deregister with MSP */
PPM_INT_STATUS PPM_LocalAgent_MSPTerminate(void);

/* @brief : Create MSP session, given session params, and booked program id */
PPM_INT_STATUS PPM_LocalAgent_MSPCreateSession(
                                PPM_INT_PARAMS                 *int_params,
                                XPROGRAM_ID                     xprogram_id);

/* @brief : MSP session control (PAUSE / RESUME / DESTROY).                       */
/*          Request type should be PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL */
/*          Also PPM_API_SESSION_CONTROL_DATA param should be set.                */
PPM_INT_STATUS PPM_LocalAgent_MSPSessionControl(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr);

/* @brief : Changes the queue position in MSP*/
PPM_INT_STATUS PPM_LocalAgent_MSPChangeQueuePos(
                                          PPM_API_REQUEST_HANDLE request_handle,
                                          ULONG xtv_program_id,
                                          uint32_t queue_pos);


#endif
