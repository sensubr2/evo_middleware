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
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : iris-impl/test
*  File Name           : iris-impl-test-xcon-mock.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file provides mock implementation of CORE DAI
*                        XCON API api_dai_sdk.h
*
******************************************************************************/

#include <stdbool.h>

#include "iris-impl-test-xcon-mock.h"

#include "iris-impl-test-suite.h"


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */
static XCONN_DAI_SESSION_CLBK f_pfn_xcon_dai_sess_cb = NULL;
static XCONN_DAI_SESSION_CLBK f_pfn_null_xcon_dai_sess_cb = NULL;
static XCONNECTION f_xcon_counter = 2;

static BOOLEAN f_is_subst_enabled = FALSE;
static bool f_is_subst_enabled_set = false;
static bool f_is_live_subt_available = false;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                     MOCKED API FUNCTION DEFINITIONS                       */
/* ========================================================================= */

/*============================================================================*/
STATUS XCONN_RegisterDAISessionCallback(XCONN_DAI_SESSION_CLBK callback)
{
    f_pfn_xcon_dai_sess_cb = callback;
    return OK;
}

STATUS XCONN_RegisterNullConnectionCallback(XCONN_DAI_SESSION_CLBK callback)
{
    f_pfn_null_xcon_dai_sess_cb = callback;
    return OK;
}

void IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(bool same_xcon,XCONNECTION* p_xconnection,uint16_t onid,uint16_t tsid,uint16_t serviceid)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    if(same_xcon == FALSE)
    {
        *p_xconnection = ++f_xcon_counter;
    }
    else
    {
        *p_xconnection = f_xcon_counter;
    }

    data.xconn = *p_xconnection;
    data.xconn_type = XCONNTYPE_NULL_CONSUMER;
    data.is_sat_frontend = TRUE;
    data.service_ref.original_network_id = onid;
    data.service_ref.transport_stream_id = tsid;
    data.service_ref.service_id = serviceid;
    f_pfn_null_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
}

void IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_NULL_CONSUMER;
    f_pfn_null_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);
}

/*============================================================================*/
STATUS XCSetLiveSubstitutionAvailableStatus(XCONNECTION xconnection,
                                            BOOLEAN isLiveSubstAvailable)
{
    f_is_subst_enabled = isLiveSubstAvailable;
    f_is_subst_enabled_set = true;
    return OK;
}

/*============================================================================*/
STATUS XCONN_NotifySubstitutionStatus(XCONN_DAI_SESSION_AD_SUBST_EVENT *subst_payload)
{
    return OK;
}

/*===========================================================================*/
BOOLEAN XCIsLiveSubstitutionAvailable(XCONNECTION xconnection)
{
    return f_is_live_subt_available;
}

/*===========================================================================*/
XCONNECTION XCGetSCDSharedLiveXcon (XCONNECTION xconn)
{
    return xconn;
}

/* ========================================================================= */
/*                    MOCK CONTROL FUNCTION DEFINITIONS                      */
/* ========================================================================= */

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_TEST_MOCK_CheckIsSubstEnabled(XCONNECTION xconnection,
                                                    BOOLEAN expected_value)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    if (false == f_is_subst_enabled_set)
    {
        TEST_LOG_ERROR("XCSetLiveSubstitutionAvailableStatus() NOT called !!!");
    }
    else if (expected_value != f_is_subst_enabled)
    {
        TEST_LOG_ERROR("IS_SUBST_ENABLED Expected: %d , Actual: %d !!!",
                        expected_value, f_is_subst_enabled);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    f_is_subst_enabled_set = false;

    return ret_stat;
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(bool is_satellite,
                                           XCONNECTION* p_xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    *p_xconnection = ++f_xcon_counter;
    data.xconn = *p_xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.is_sat_frontend = (is_satellite) ? TRUE : FALSE;
    data.service_ref.original_network_id = TEST_ONID;
    data.service_ref.transport_stream_id = TEST_TSID;
    data.service_ref.service_id = TEST_SERVICEID;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(XCONNECTION* p_xconnection)
{
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(/* is_satellite =*/ true,
                                          p_xconnection);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.pcr_pid = TEST_PCR_PID;
    data.splice_pid = TEST_SPLICE_PID;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.es_pid = TEST_VIDEO_PID;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(XCONNECTION xconnection,
                                               COMPONENT_TYPE mw_comp_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.comp_type = mw_comp_type;
    switch (mw_comp_type)
    {
        case CT_VIDEO:
            data.es_pid = TEST_VIDEO_PID;
            data.stream_type = TEST_VIDEO_STREAM_TYPE;
            data.encoding_type = TEST_VIDEO_ENCODING_TYPE;
            break;

        case CT_AUDIO:
            data.es_pid = TEST_AUDIO_PID;
            data.stream_type = TEST_AUDIO_STREAM_TYPE;
            data.encoding_type = TEST_AUDIO_ENCODING_TYPE;
            break;

        default:
            break;
    }

    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(
                                XCONNECTION xconnection,
                                COMPONENT_TYPE mw_comp_type,
                                E_XCONN_DAI_SESSION_COMP_CONTROL mw_comp_ctrl)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.comp_type = mw_comp_type;
    data.comp_control = mw_comp_ctrl;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconPmtUpdate(XCONNECTION xconnection,
                                              uint16_t pcr_pid,
                                              XUSHORT splice_pid)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.pcr_pid = pcr_pid;
    data.splice_pid = splice_pid;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.fr = FR_25HZ;
    data.vert_size = 576;
    data.aspect_ratio = AR4_3;
    data.horiz_size = 720;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFail(XCONNECTION xconnection,
                                E_XCONN_DAI_SESSION_FAILURE_TYPE fail_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.failure_type = fail_type;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_FAILURE, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCaInfo(XCONNECTION xconnection,
                                E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    data.ca_info_type = ca_info_type;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO, data);
}

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(XCONNECTION xconnection)
{
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    data.xconn = xconnection;
    data.xconn_type = XCONNTYPE_LIVE_VIEWING;
    f_pfn_xcon_dai_sess_cb(E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED, data);
}

void IRIS_IMPL_TEST_MOCK_SetLiveSubstitutionAvailable (int is_set)
{
    f_is_live_subt_available = is_set;
}
