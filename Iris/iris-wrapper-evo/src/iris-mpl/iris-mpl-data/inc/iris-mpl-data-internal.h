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
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-mpl-data-internal.h
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-DATA MPL layer
*
******************************************************************************/
#ifndef IRIS_MPL_DATA_INTERNAL_H_
#define IRIS_MPL_DATA_INTERNAL_H_
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

#include <sys/time.h>       /* For 'struct timezone' and 'struct timeval' in ucos.h */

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
#include "ucos.h"
#include "ca_core.h"        /* For HANDLE*/
#include "api_dai_sdk.h"    /* For XCONN_RegisterDAISessionCallback() */

#include "iris-impl-util-circular-buffer.h"
#include "iris-impl-util-mem.h"

#include "iris-impl-util-log.h"
#include "iris-mpl-data-service.h"
#include "iris-mpl-data-pes.h"
#include "iris-impl-util-thread.h"

/* Internal interfaces being implemented by this file */

/* Internal dependencies */
#include "iris-impl-common.h"

#ifdef __cplusplus
extern "C" {
#endif
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_DATA_logging_id;
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_DATA_logging_id

#define IRIS_SECT_FILTER_CONFIG_LENGTH        12

#define IRIS_MAX_SCD_SERVICES_PER_TS          30
#define IRIS_DATA_MAX_SCD_STREAMS             10

/* Section 'SCD service Signaling' of 'Smart Content Delivery Format Specification'
 * document says that 'PMT of the SCD service shall indicate the PID value carrying
 *the SCD data with stream type set to 0x91'. */
#define SCD_PRIVATE_DATA_STREAM_TYPE          0x91u

#define TMS_PRIVATE_DATA_STREAM_TYPE          0x92u

#define IRIS_INVALID_TAG                      0xFFFF

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

typedef struct _SCD_DATA_STREAM_ES_INFO
{
    uint16_t es_type;
    uint16_t es_pid;
}SCD_DATA_STREAM_ES_INFO;

typedef struct _SCD_DATA_STREAM_INFO {
    XCONNECTION         m_xconnection;

    bool                is_pmt_update;
    uint16_t            num_of_ele_streams;
    SCD_DATA_STREAM_ES_INFO es_info[IRIS_DATA_MAX_SCD_STREAMS];
    /* DVB Triplet */
    uint16_t            onid; /* DVB Original Network ID of tuned service */
    uint16_t            tsid; /* DVB Transport Stream ID of tuned service */
    uint16_t            sid;  /* DVB Service ID of tuned service */

    /* Defined to identifying scd service by triplet if required. Not used now */
    uint16_t            default_onid;
    uint16_t            default_tsid;
    uint16_t            default_sid;
    uint16_t            default_scd_pid;
    uint16_t            default_tms_pid;
    bool                use_default_service;

} SCD_DATA_STREAM_INFO;


typedef struct _SCD_DATA_DEVICE_CONFIG_PARAMS {
    XCONNECTION         xconnection;

    /* DVB Triplet */
    uint16_t            tpid;
    uint16_t            scd_buffer_size;
} SCD_DATA_DEVICE_CONFIG_PARAMS;


typedef struct _IRIS_MPL_DATA_PES_PARAMS {
    IRIS_MPL_DATA_PES_HANDLER    fp_pes_handler;
    IRIS_MPL_TAG                 user_tag;
    uint8_t                      *p_pes_user_buffer;
    IRIS_IMPL_CIRCULAR_BUFFER    pes_push_buffer;
    uint32_t                     pes_device_buffer_size;
    IRIS_MPL_TAG                 service_tag;
    int                          filter_device_handle;
    IRIS_IMPL_MEM_POOLHANDLE     poolHandle;
} IRIS_MPL_DATA_PES_PARAMS;


/*
 * \brief possible probe states for SCD filtering
 */
typedef enum _E_SCD_PROBE_STATE
{
    E_SCD_PROBE_STATE_UNDEF                         = 0,
    E_SCD_PROBE_STATE_NO_OPPORTUNITY                = 1,
    E_SCD_PROBE_STATE_SERVICE_NOT_FOUND             = 2,    /* common state when tuned to TS without IRIS Data Service */
    E_SCD_PROBE_STATE_SERVICE_ERROR_RETRY_TIMEOUT   = 3,
    E_SCD_PROBE_STATE_CONFIGURING_XCON              = 4,
    E_SCD_PROBE_STATE_XCON_CONFIG_FAILED            = 5,
    E_SCD_PROBE_STATE_NO_SIGNAL                     = 6,
    E_SCD_PROBE_STATE_WAITING_FOR_SCD_PMT           = 7,
    E_SCD_PROBE_STATE_STARTING_XCON                 = 8,
    E_SCD_PROBE_STATE_XCON_RUN_FAILED               = 9,
    E_SCD_PROBE_STATE_PES_FILTER_CONFIGURING        = 10,
    E_SCD_PROBE_STATE_PES_FILTER_CONFIG_FAIL        = 11,
    E_SCD_PROBE_STATE_FILTERING_IDLE                = 12,   /* common state when tuned to TS with IRIS Data Service */
    E_SCD_PROBE_STATE_PES_FILTER_READING            = 13,
    E_SCD_PROBE_STATE_PUSHING_TO_IRIS_CLIENT        = 14,
    E_SCD_PROBE_STATE_PES_FILTER_CLOSING            = 15,
    E_SCD_PROBE_STATE_STOPPING_XCON                 = 16,
    E_SCD_PROBE_STATE_FREEING_XCON                  = 17,
    E_SCD_PROBE_STATE_LAST                          = 18
} E_SCD_PROBE_STATE;


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

IRIS_MPL_STATUS IRIS_MPL_DATA_NotifySCDService(SCD_DATA_STREAM_INFO *p_scd_service_info);
IRIS_MPL_STATUS IRIS_MPL_DATA_NotifySCDServiceStop(IRIS_MPL_TAG service_tag,
                                                const char* p_stop_reason_str);

IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_ConfigureDevice(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle );
IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_CloseDevice(
                                            IRIS_MPL_TAG   service_tag,
                                            int            filter_device_handle );
IRIS_IMPL_STATUS IRIS_MPL_DATA_ReadPESChunk(int filter_device_handle,
                                            uint32_t bufsize,
                                            uint32_t *p_actual_bytes_read,
                                            uint8_t  *p_buffer);
IRIS_IMPL_STATUS IRIS_MPL_DATA_PostEventAndWait (_in_ uintptr_t event,
                                        _in_ const void *p_payload,
                                        _in_ size_t payload_size);

IRIS_IMPL_STATUS IRIS_MPL_DATA_PostEvent (_in_ uintptr_t event,
                                        _in_ const void *p_payload,
                                        _in_ size_t payload_size);


void Iris_Mpl_Data_CloseActiveSCDFilter(void);

#ifdef __cplusplus
-}
#endif
#endif

