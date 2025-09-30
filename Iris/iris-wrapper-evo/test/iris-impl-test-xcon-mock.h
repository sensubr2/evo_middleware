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
*  Description         : This file declares the interface provided by the mock
*                        implementation of CORE DAI XCON API api_dai_sdk.h
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_XCON_MOCK_H_
#define IRIS_IMPL_TEST_XCON_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */
#include <sys/time.h>   /* For 'struct timeval' used in 'ucos.h' */

/* External dependencies */
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "device.h"         /* For SCART_PIN8_LEVELS used by apisvm.h */
#include "xt_t048.h"        /* For XCONNECTION */
#include "apisvm.h"         /* For COMPONENT_TYPE, CT_VIDEO, CT_AUDIO ... */
#include "database.h"       /* For DB_ACCESS_CONTROL used by xconn.h */
#include "xconn.h"          /* For XCSetLiveSubstitutionAvailableStatus() */
#include "hdidemux.h"       /* For ESD_VIDEO_* and ESD_AUDIO_* */
#include "api_dai_sdk.h"    /* For XCONN_RegisterDAISessionCallback() */
#include "xcon_iris_null.h"
#include "iris-impl-types.h" /* for IRIS_IMPL_STATUS */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_XCON_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* Below are values used in XCON DAI SESSION event notifcations. These are
 * used by test to verify that actual values provided by IRIS-IMPL to
 * IRIS-MPL-LIVE EVENTS API matches based on these values. */
#define TEST_ONID                   (0x880)
#define TEST_TSID                   (0x65)
#define TEST_SERVICEID              (405)

#define TEST_PCR_PID                (99)
#define TEST_UPDATED_PCR_PID        (100)

#define TEST_VIDEO_PID              (100)
#define TEST_VIDEO_STREAM_TYPE      (0x1B)              /* H264 */
#define TEST_VIDEO_ENCODING_TYPE    (ESD_VIDEO_MPEG4)

#define TEST_AUDIO_PID              (101)
#define TEST_AUDIO_STREAM_TYPE      (0x06)              /* private PES */
#define TEST_AUDIO_ENCODING_TYPE    (ESD_AUDIO_AC3)

#define TEST_SPLICE_PID             (102)
#define TEST_UPDATED_SPLICE_PID     (103)

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CREATE event for a new
 *              XCON to listener registered by XCONN_RegisterDAISessionCallback.
 *
 *  \param[in]  is_satellite  - should XCON use satellite frontend nor not
 *  \param[out] p_xconnection - XCON identifier assigned by MOCK
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(bool is_satellite,
                                           XCONNECTION* p_xconnection);

/******************************************************************************
 *!
 *  \brief      Same as IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate but assumed as
 *              satellite frontend.
 *
 *  \param[out] p_xconnection - XCON identifier assigned by MOCK
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCreateSatellite(XCONNECTION* p_xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_CONFIGURED
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconConfig(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_RUN
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_FRAME_PRESENTED
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFramePresented(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_STOP
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_FREE
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFree(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_XCONN_DESTROYED
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_COMP_SELECT
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  mw_comp_type - component type (CT_VIDEO/CT_AUDIO) to notify
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCompSelect(XCONNECTION xconnection,
                                               COMPONENT_TYPE mw_comp_type);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_COMP_CONTROL
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  mw_comp_type - component type (CT_VIDEO/CT_AUDIO) to notify
 *  \param[in]  mw_comp_ctrl - whether to notify COMP_CONTROL START/STOP
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCompControl(
                                XCONNECTION xconnection,
                                COMPONENT_TYPE mw_comp_type,
                                E_XCONN_DAI_SESSION_COMP_CONTROL mw_comp_ctrl);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_PMT_UPDATE
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  pcr_pid     - PCR PID to signal in the event
 *  \param[in]  splice_pid  - SPLICE PID to signal in the event
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconPmtUpdate(XCONNECTION xconnection,
                                              uint16_t pcr_pid,
                                              XUSHORT splice_pid);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_VIDEO_PARAMS_UPDATE
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconVideoParamUpdate(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_FAILURE
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  fail_type   - failure type to signal in the event
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconFail(XCONNECTION xconnection,
                                E_XCONN_DAI_SESSION_FAILURE_TYPE fail_type);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO
 *
 *  \param[in]  xconnection  - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  ca_info_type - CA Info Type to signal in the event
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconCaInfo(XCONNECTION xconnection,
                                E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type);

/******************************************************************************
 *!
 *  \brief      Notify E_XCONN_DAI_SESSION_EVENT_ON_CLOCK_PRIMED
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_TriggerOnXconClockPrimed(XCONNECTION xconnection);

/******************************************************************************
 *!
 *  \brief      Checks if XCSetLiveSubstitutionAvailableStatus() called with
 *              given 'expected_value'.
 *
 *  \param[in]  xconnection - XCON from IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate
 *  \param[in]  expected_value - expected value of 'isLiveSubstAvailable' in
 *                               XCSetLiveSubstitutionAvailableStatus() call
 *
 *  \return     IRIS_IMPL_STATUS if XCSetLiveSubstitutionAvailableStatus
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_TEST_MOCK_CheckIsSubstEnabled(XCONNECTION xconnection,
                                                    BOOLEAN expected_value);

/******************************************************************************
 *!
 *  \brief      Set live substitution available flag to test the SCD via live sharing feature
 *              satellite frontend.
 *
 *  \param[in]  is_set - if true, dai enabled service. else dai-disabled service
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_SetLiveSubstitutionAvailable (int is_set);

/** @} IRIS_IMPL_TEST_XCON_MOCK */

void IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(bool same_xcon,XCONNECTION* p_xconnection,uint16_t onid,uint16_t tsid,uint16_t serviceid);
void IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(XCONNECTION xconnection);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_XCON_MOCK_H_ */
