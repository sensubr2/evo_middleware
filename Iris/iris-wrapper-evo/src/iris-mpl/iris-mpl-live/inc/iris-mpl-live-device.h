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
*  Project Name     : IRIS-IMPL
*  Task/Module Name : IRIS-MPL-LIVE
*  File Name        : iris-mpl-live-device.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This module provides declaration for helper functions
*                     abstracting CDI device access from main IRIS-IMPL
*                     modules which implement IRIS-MPL-LIVE functionality.
*                     Currently this is an exact copy of DAI-SDK 1.0 MPL
*                     dai-mpl-device.h but expected to be adapted as required
*                     over the course of development.
*
******************************************************************************/

#ifndef _IRIS_MPL_LIVE_DEVICE_H_
#define _IRIS_MPL_LIVE_DEVICE_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"
#include "iris-impl-common.h"

#include "iris-mpl-live-session-handle.h"
#include "iris-mpl-common-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/*
 * \brief DAI Session handle
 */
typedef DAI_SESSION_HANDLE DAI_MPL_SESSION_HANDLE;

/*
 * \brief Device handle. Using intptr_t allows implementations to put address
 *        of a structure entry if needed.
 */
/*
 * \brief INVALID value for Device handle
 */
#define DAI_DEVICE_HANDLE_INVALID   (DAI_DEVICE_HANDLE)(NULL)
typedef intptr_t DAI_DEVICE_HANDLE;


/* These values are of type DAI_SDK_MPL_STATUS
 *
 * CAUTION: Note that these are not type of DAI_SYSTEM_STATUS
 */
/*
 * \brief DAI SDK MPL status
 */
typedef uint32_t DAI_SDK_MPL_STATUS;

#define DAI_SDK_MPL_STATUS_OK               (0)     /*!< @brief Status OK (No error). */
#define DAI_SDK_MPL_STATUS_FAILURE          (1)     /*!< @brief General Error code */
#define DAI_SDK_MPL_STATUS_NOT_READY        (2)     /*!< @brief Unexpected state to process request */
#define DAI_SDK_MPL_STATUS_INVALID_PARAM    (3)     /*!< @brief Invalid parameter error. */
#define DAI_SDK_MPL_STATUS_INTERNAL_ERROR   (4)     /*!< @brief Operation failed as there was an internal Error. */
#define DAI_SDK_MPL_STATUS_NOT_IMPLEMENTED  (5)     /*!< @brief The method is not implemented. */
#define DAI_SDK_MPL_STATUS_NOT_AVAILABLE    (6)     /*!< @brief Requested information is not available. Used for \
                                                                time in dai-mpl-time and PTS in dai-mpl-device. */

typedef enum _E_DAI_MPL_DEVICE_TYPE {
    E_DAI_MPL_DEVICE_TYPE_UNDEF = 0,
    E_DAI_MPL_DEVICE_TYPE_VIDEO_ESFILTER,        /* Used for SWESP Injection */
    E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,        /* Used for SWESP Injection */
    E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,         /* Used for SWESP Injection */
    E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,         /* Used for SWESP Injection */
    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,    /* Used for SWTSP Injection */
    E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,   /* Used for SWTSP Injection */
    E_DAI_MPL_DEVICE_TYPE_LAST
} E_DAI_MPL_DEVICE_TYPE;

typedef enum _E_DAI_MPL_INJECTION_MODE {
    E_DAI_MPL_INJECTION_MODE_NONE = 0,     /* Injection mode not selected */
    E_DAI_MPL_INJECTION_MODE_SWESP,        /* Used for SWESP Injection */
    E_DAI_MPL_INJECTION_MODE_SWTSP,        /* Used for SWTSP Injection */
    E_DAI_MPL_INJECTION_MODE_HWESP,        /* Used for HWESP Injection */
    E_DAI_MPL_INJECTION_MODE_LAST
} E_DAI_MPL_INJECTION_MODE;

typedef enum _E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE {
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_UNDEF = 0,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM,
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_LAST
} E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE;

typedef struct _DAI_MPL_PTS_t
{
    uint32_t  high;     /* higher 33rd bit of PTS */
    uint32_t  low;      /* lower 32bits of PTS which is 33 bits */
    bool      is_ignore_high_bit; /* ignore pts high bit if platform doesn't supports */
} DAI_MPL_PTS_t;

typedef struct _DAI_MPL_DEVICE_PARAMS
{
    uint8_t  *p_device_buff; /* Valid only for optimized device buffer */
    int32_t  device_buff_size;
    uint32_t device_buff_required_alignment;

    /* Decoder demux input device specific params */
    int      max_chunk_size;
    uint32_t max_chunks;
} DAI_MPL_DEVICE_PARAMS;

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Init(void);
DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Term(void);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                  _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                  _out_ DAI_DEVICE_HANDLE *p_device_handle,
                                                  _out_ DAI_MPL_DEVICE_PARAMS *p_device_params);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_StartDevice(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                              _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                              _in_ DAI_DEVICE_HANDLE device_handle,
                                              _in_ bool is_restarting_live_after_ad);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_StopDevice(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                             _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                             _in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ bool flush_buffer);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                          _in_ uint8_t *p_buffer,
                                          _in_ uint32_t bufsize,
                                          _out_ uint32_t *p_actual_bytes_read);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadTSChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                            _in_ uint8_t *p_buffer,
                                            _in_ uint32_t bufsize,
                                            _out_ uint32_t *p_actual_bytes_read);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                      _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                      _in_ DAI_DEVICE_HANDLE device_handle);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetDisplayPTS(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                _in_ DAI_DEVICE_HANDLE device_handle,
                                                _out_ DAI_MPL_PTS_t *p_pts);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Video_WriteChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ uint8_t *p_buffer,
                                             _in_ uint32_t bufsize,
                                             _out_ uint32_t *p_actual_bytes_written);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_Audio_WriteChunk(_in_ DAI_DEVICE_HANDLE device_handle,
                                             _in_ uint8_t *p_buffer,
                                             _in_ uint32_t bufsize,
                                             _out_ uint32_t *p_actual_bytes_written);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_InjectChunk (_in_ DAI_DEVICE_HANDLE device_handle,
                                               _in_ uint8_t *p_buffer,
                                               _in_ uint32_t bufsize,
                                               _in_ uint32_t chunk_id);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetLastConsumedChunk (_in_ DAI_DEVICE_HANDLE device_handle,
                                                        _out_ uint32_t *p_chunk_id);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetDeviceConfigParams (_out_ E_DAI_MPL_INJECTION_MODE *p_inj_mode,
                                                         _out_ bool *p_is_pcr_baseline,
                                                         _out_ bool *p_is_audio_decoder_base_line,
                                                         _out_ bool *p_dynamic_baseline_enabled);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetSTCClock (_in_ DAI_MPL_SESSION_HANDLE session_handle, _out_ DAI_MPL_PTS_t *p_mpl_stc);

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus(_in_ DAI_DEVICE_HANDLE device_handle,
                                                         _out_ uint32_t *p_buffer_size,
                                                         _out_ uint32_t *p_available_bytes );

DAI_SDK_MPL_STATUS IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (_in_ DAI_DEVICE_HANDLE device_handle,
                                                      _in_ E_DAI_MPL_DEVICE_TYPE device_type,
                                                      _in_ bool is_add,
                                                      _in_ E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE comp_type,
                                                      _in_ uint32_t pid);

IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle(_in_ DAI_MPL_SESSION_HANDLE session_handle,
                                                    _out_ DAI_DEVICE_HANDLE* p_video_decoder_fd);

IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts(
                                    _in_ DAI_MPL_SESSION_HANDLE session_handle,
                                    _in_ DAI_DEVICE_HANDLE video_decoder_fd,
                                    _out_ IRIS_MPL_PTS_t *p_pts);

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES(
                                    _in_ IRIS_MPL_TAG service_tag,
                                    _in_ IRIS_TSPID_t tspid,
                                    _out_ int *p_filter_device_handle);

IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_CloseSCDPES(
                                    _in_ IRIS_MPL_TAG service_tag);

IRIS_IMPL_STATUS IRIS_MPL_LIVE_DEVICE_ReadSCDPES(
                                    _in_ uint32_t bufsize,
                                    _in_ uint8_t *p_buffer,
                                    _out_ uint32_t *p_actual_bytes_read);
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_MPL_LIVE_DEVICE_H_ */
