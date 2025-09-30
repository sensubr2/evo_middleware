/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-MPL implementation
*  File Name          : iris-mpl-infra-probe-impl.h
*  Author             :
*  Originated         :
*
*  Description        : IRIS-IMPL Internal (package scope) APIs provided by
*                       iris-mpl-probe-impl module.
*
******************************************************************************/

#ifndef _IRIS_MPL_INFRA_PROBE_IMPL_H_
#define _IRIS_MPL_INFRA_PROBE_IMPL_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-mpl-probe.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/*@brief Macro to notify probe data to registered client*/
#define IRIS_MPL_PROBE_NOTIFY_DATA(p_event, p_probe_data)           IRIS_MPL_PROBE_NotifyProbeData(p_event, p_probe_data);

/*@brief Send Live Tune Probe Data*/
#define IRIS_MPL_PROBE_LIVE_TUNE_DATA(p_onid, p_tsid, p_serid, p_srv_check_enabled, p_ser_type, p_sat_fe, p_mode, p_isirisenabled)\
{\
    IRIS_MPL_PROBE_DATA probe_data = {{0}};\
    probe_data.live_tune_info.onid = p_onid;\
    probe_data.live_tune_info.tsid = p_tsid;\
    probe_data.live_tune_info.serid = p_serid;\
    probe_data.live_tune_info.issrvcheckenabled = p_srv_check_enabled;\
    probe_data.live_tune_info.is_service_in_cwt = p_ser_type;\
    probe_data.live_tune_info.issatfrontend = p_sat_fe;\
    probe_data.live_tune_info.opermode = (E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE)p_mode;\
    probe_data.live_tune_info.isirisenabled = p_isirisenabled;\
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_LIVE_TUNE, &probe_data);\
}

/*@brief Send D1 Probe Data*/
#define IRIS_MPL_PROBE_D1_DATA(p_updates_rcvd, p_scd_srv_cnt, p_ser_ref_list)\
{\
    IRIS_MPL_PROBE_DATA probe_data = {{0}};\
    probe_data.d1_info.updates_rcvd = p_updates_rcvd;\
    probe_data.d1_info.scd_srv_cnt = p_scd_srv_cnt;\
    probe_data.d1_info.is_mem_allocated = false;\
    probe_data.d1_info.ser_ref_list = p_ser_ref_list;\
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_D1, &probe_data);\
}

/*@brief Send SCD Probe State */
#define IRIS_PROBE_IMPL_SCD_STATE(scd_probe_state)\
{\
    IRIS_MPL_PROBE_DATA probe_data = {{0}};\
    probe_data.scd_info.probe_state = scd_probe_state;\
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_SCD_PROBE_STATE, &probe_data);\
}

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/******************************************************************************
 *!
 *  \brief      Notify Probe Data to registered listener
 *
 *  \param[in]  probe event type from IRIS_MPL_PROBE_EVENT enum
 *  \param[in]  probe data from IRIS_MPL_PROBE_DATA data structure
 *
 *  \return     none
 *
 *****************************************************************************/
void IRIS_MPL_PROBE_NotifyProbeData(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data);


#ifdef __cplusplus
}
#endif

#endif /* _IRIS_MPL_INFRA_PROBE_IMPL_H_ */
