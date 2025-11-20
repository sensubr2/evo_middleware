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
*  File Name          : iris-mpl-live-impl.h
*  Author             :
*  Originated         :
*
*  Description        : IRIS-IMPL Internal (package scope) APIs provided by
*                       iris-mpl-live-impl module.
*
******************************************************************************/

#ifndef _IRIS_MPL_LIVE_IMPL_H_
#define _IRIS_MPL_LIVE_IMPL_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"
#include "iris-mpl-live.h"
#include "iris-impl-util-pts-utils.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/*
 * @brief List of possible values for Player Operating Modes for Live.
 */
typedef enum _E_IRIS_MPL_LIVE_OPERATION_MODE
{
    E_IRIS_MPL_LIVE_OPERATION_MODE_UNDEF = 0,
    E_IRIS_MPL_LIVE_OPERATION_MODE_HYBRID,   /* Only IRIS services routed via SDK (SOFTWARE) */
    E_IRIS_MPL_LIVE_OPERATION_MODE_SOFTWARE, /* All services routed via SDK */
    E_IRIS_MPL_LIVE_OPERATION_MODE_HARDWARE, /* No services routed via SDK */
    E_IRIS_MPL_LIVE_OPERATION_MODE_LAST
} E_IRIS_MPL_LIVE_OPERATION_MODE;

/*
 * @brief  data structure to store current live stream information
 * NOTE: IRIS_MPL_PROBE_LIVE_STREAM_INFO is replica of IRIS_MPL_LIVE_STREAM_INFO structure.
 * Anything added or removed in IRIS_MPL_LIVE_STREAM_INFO should reflect same in
 * IRIS_MPL_PROBE_LIVE_STREAM_INFO structure
 */
typedef struct _IRIS_MPL_LIVE_STREAM_INFO
{
    E_IRIS_MPL_COMP_ENCODING_TYPE   video_encoding_type;
    E_IRIS_MPL_COMP_ENCODING_TYPE   audio_encoding_type;
    uint16_t                        onid;
    uint16_t                        tsid;
    uint16_t                        sid;
    IRIS_TSPID_t                    audio_pid;
    IRIS_TSPID_t                    video_pid;
    IRIS_TSPID_t                    pcr_pid;
    E_IRIS_MPL_LIVE_OPERATION_MODE  player_operation_mode;
    E_IRIS_MPL_COMP_STATUS          audio_comp_state;
    E_IRIS_MPL_COMP_STATUS          video_comp_state;
    IRIS_PMT_STREAM_TYPE            audio_stream_type;
    IRIS_PMT_STREAM_TYPE            video_stream_type;
    E_IRIS_MPL_VIDEO_ASPECT_RATIO   aspect_ratio;
    E_IRIS_MPL_VIDEO_RESOLUTION     resolution;
    uint32_t                        iris_dynamic_val; /* PAM default attribute value which is used to enable/disable IRIS */
    bool                            is_service_in_cwt; /* service available status in CWT module */
    bool                            isirisenabled; /* Iris enablement status in PAM */
} IRIS_MPL_LIVE_STREAM_INFO;

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

/******************************************************************************
 *!
 *  \brief      Initialise resources needed by IRIS_MPL_LIVE_IMPL.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Init(void);

/******************************************************************************
 *!
 *  \brief      Releases all resources allocated by IRIS_MPL_LIVE_IMPL.
 *
 *  \return     IRIS_IMPL_STATUS_OK if successful
 *              IRIS_IMPL_STATUS_FAILED if there were any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_Term(void);

/******************************************************************************
 *!
 *  \brief      Get the current live stream info
 *
 *  \param[out] p_mpl_stream_info - Current live stream information.
 *
 *  \return     IRIS_MPL_STATUS_OK if successful
 *              IRIS_MPL_STATUS_INVALID_PARAM if p_mpl_stream_info is NULL
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_IMPL_GetCurrentLiveStreamInfo(IRIS_MPL_LIVE_STREAM_INFO* p_mpl_stream_info);

/******************************************************************************
 *!
 *  \brief      Get the currently displayed video PTS
 *              This API is specifically added for probe purpose.
 *              shouldn't use for logical code.
 *
 *  \return     PTS in 64bit types
 *
 *****************************************************************************/
dai_uint64_t IRIS_MPL_LIVE_IMPL_GetCurrentVideoDisplayPTS (void);

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_MPL_LIVE_IMPL_H_ */
