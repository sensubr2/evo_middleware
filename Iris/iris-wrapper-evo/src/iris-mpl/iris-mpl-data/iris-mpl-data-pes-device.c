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
*  File Name           : iris-mpl-data-pes-device.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of data device collection MPL layer
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* External dependencies */
#include <string.h>         /* For strcmp() */
#include <malloc.h>

/* External dependencies */
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "device.h"         /* For SCART_PIN8_LEVELS used by apisvm.h */
#include "xt_t048.h"        /* For XCONNECTION */
#include "hdidemux.h"       /* For ESD_VIDEO_* and ESD_AUDIO_* */
#include "demuxelementaryfilter.h"
#include "cdi_proxy.h" /* for iCDIP interface which this module calls */

#include "iris-mpl-data-internal.h"

#include "iris-mpl-live-device.h"

#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
#include "shim_iris_data_remux.h"
#include <sys/mman.h>
#include "common.h"
#include "demuxoutput.h"
#else
#include "shim_iris_data_pes.h"
#endif /* defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) */

#include "iris-mpl-cdi-wrapper.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
#define IRIS_ADAPTATION_FIELD_FLAG_BIT                (0x30U)
#define IRIS_ADAPTATION_FIELD_PLUS_PAYLOAD            (0x30U)
#define IRIS_ADAPTATION_FIELD_NO_PAYLOAD              (0x20U)
#define IRIS_MAX_ADAPTATION_FIELD_LENGTH              (183U)
#define IRIS_TS_HEADER_LEN                            4       /* Length of TS packet header */
#define IRIS_ADAPT_LEN_FIELD_OFFSET                   4       /* Offset of adaptation length field from start of TS packet */
#define IRIS_ADAPT_LEN_FIELD_LENGTH                   1       /* Length of field specifying adaptation field length */
#define IRIS_MPEG_PACKET_SIZE                         188

typedef IRIS_IMPL_STATUS (* PES_DEVICE_Configure) (IRIS_MPL_TAG service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle);
typedef IRIS_IMPL_STATUS (* PES_DEVICE_Close) (IRIS_MPL_TAG service_tag,
                                               int filter_device_handle);
typedef IRIS_IMPL_STATUS (* PES_DEVICE_Read) (int filter_device_handle,
                                              uint32_t bufsize,
                                              uint32_t *p_actual_bytes_read,
                                              uint8_t  *p_buffer);

typedef struct _PES_DEVICE_IF
{
    PES_DEVICE_Configure Configure;
    PES_DEVICE_Close     Close;
    PES_DEVICE_Read      Read;
}PES_DEVICE_IF;
#endif /* defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
static uint8_t      f_ts_left_pkt [IRIS_MPEG_PACKET_SIZE];
static uint8_t      f_ts_left_byte;

static uint8_t   *f_p_dmx_output_mmaped_buffer;
static uint32_t   f_dmx_output_buffer_size;
static uint32_t   f_current_scd_pid;
static int        f_dmx_remux_handle;
static XCONNECTION f_xcon;

PES_DEVICE_IF pes_device = { 0 };
#endif /* defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPes(int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer);
static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseFilter(IRIS_MPL_TAG   service_tag,
                                                 int filter_device_handle );
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle );
#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
static int Iris_Mpl_Data_ConvertTsToPES( uint8_t *p_ts_buffer,
                                      uint32_t ts_available_bytes,
                                      uint8_t *p_pes_dest_buffer,
                                      uint32_t pes_dest_buffer_size,
                                      uint32_t *p_pes_parsed_bytes);
#endif /* defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) */

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureLiveSharingTsFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle);

static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseLiveSharingTsFilter(
                                    IRIS_MPL_TAG   service_tag,
                                    int filter_device_handle);

static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPESFromLiveSharingTsFilter(
                                          int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer);
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureTsFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle);

static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseTsFilter (IRIS_MPL_TAG   service_tag,
                                                 int filter_device_handle);

static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPESFromTsFilter(
                                          int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer);
#endif

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */


/*============================================================================*/

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PES_ConfigureDevice
 *****************************************************************************/
 /*!
 *  \brief         Configure filter device with platform for collecting PES
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_ConfigureDevice(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle )
{
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    *p_filter_device_handle = -1;

    IRIS_LOG_MIL(("IRIS_MPL_DATA_PES_ConfigureDevice %u %u %u",service_tag, p_filter_params->tspid, pes_device_buffer_size ));

    retval = Iris_Mpl_Data_ConfigureFilter( service_tag, p_filter_params, pes_device_buffer_size, p_filter_device_handle);

    return retval;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_PES_CloseDevice
 *****************************************************************************/
 /*!
 *  \brief         Close filter device with platform for collecting PES
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_PES_CloseDevice(
                                            IRIS_MPL_TAG   service_tag,
                                            int            filter_device_handle )
{
    IRIS_IMPL_STATUS    retval = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("Iris_Mpl_Data_CloseFilter %u %u ",service_tag, filter_device_handle ));

    retval = Iris_Mpl_Data_CloseFilter(service_tag, filter_device_handle);

    return retval;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_DATA_ReadPESChunk
 *****************************************************************************/
 /*!
 *  \brief         Read PES chunks from driver
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_ReadPESChunk(int filter_device_handle,
                                            uint32_t bufsize,
                                            uint32_t *p_actual_bytes_read,
                                            uint8_t  *p_buffer)
{
    IRIS_IMPL_STATUS    retval = IRIS_IMPL_STATUS_OK;

    retval = Iris_Mpl_Data_ReadPes(filter_device_handle,
                              bufsize,
                              p_actual_bytes_read,
                              p_buffer);

    return retval;

}

#if defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX)
/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ConfigureFilter
 *****************************************************************************/
 /*!
 *  \brief         Configure ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureFilter(
                                IRIS_MPL_TAG                service_tag,
                                IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                uint32_t                    pes_device_buffer_size,
                                int                         *p_filter_device_handle )
{
    IRIS_IMPL_STATUS retval = IRIS_IMPL_STATUS_OK;
    XCONNECTION      live_xcon = INVALID_XCONNECTION;

    live_xcon = XCGetSCDSharedLiveXcon ((XCONNECTION)service_tag);
    if (INVALID_XCONNECTION != live_xcon)
    {
#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
        if (XCIsLiveSubstitutionAvailable (live_xcon))
        {
            IRIS_LOG_MIL(("DAI-Serv. SCD frm Live Sharing TsFilter"));
            pes_device.Configure = Iris_Mpl_Data_ConfigureLiveSharingTsFilter;
            pes_device.Close = Iris_Mpl_Data_CloseLiveSharingTsFilter;
            pes_device.Read = Iris_Mpl_Data_ReadPESFromLiveSharingTsFilter;
        }
        else
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */
        {
            IRIS_LOG_MIL(("SCD frm dedicated TsFilter"));
            pes_device.Configure = Iris_Mpl_Data_ConfigureTsFilter;
            pes_device.Close = Iris_Mpl_Data_CloseTsFilter;
            pes_device.Read = Iris_Mpl_Data_ReadPESFromTsFilter;
        }

        retval = pes_device.Configure (service_tag,
                                       p_filter_params,
                                       pes_device_buffer_size,
                                       p_filter_device_handle);
    }
    else
    {
        retval = IRIS_IMPL_STATUS_FAILED;
        IRIS_LOG_MIL(("XCGetSCDSharedLiveXcon failed"));
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_CloseFilter
 *****************************************************************************/
 /*!
 *  \brief         close ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseFilter(IRIS_MPL_TAG   service_tag,
                                                 int filter_device_handle )
{
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_FAILED;

    if (NULL != pes_device.Close)
    {
        retval = pes_device.Close (service_tag,
                                                filter_device_handle);

        pes_device.Configure = NULL;
        pes_device.Close = NULL;
        pes_device.Read = NULL;
    }
    else
    {
        IRIS_LOG_ERROR(("pes_device not configured"));
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Data_ReadPes
 *****************************************************************************/
 /*!
 *  \brief         read pes packets from ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any error
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPes(int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer)
{
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_FAILED;

    if (NULL != pes_device.Read)
    {
        retval = pes_device.Read (filter_device_handle,
                                          bufsize,
                                          p_actual_bytes_read,
                                          p_buffer);
    }
    else
    {
        IRIS_LOG_ERROR(("pes_device not configured"));
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ConfigureTsFilter
 *****************************************************************************/
 /*!
 *  \brief         Dedicated TS filter configuration for SCD collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureTsFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle)
{
    HDISHIM_DEMUX_TSFILTER_PARAMS   tsfilter_params = { 0 };
    int dmx_remux_posix_fd = -1, dmx_output_posix_fd = -1;
    HDI_STATUS hdi_status = OK;
    int                res = -1;
    uint32_t           dmxout_buffer_size = 0;
    uint32_t           dmxout_write_threshold_percentage = 0;
    int                requested_events = 0;
    size_t             push_threshold = 0;
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    tsfilter_params.tpid        = p_filter_params->tspid;
    tsfilter_params.buffer_size = pes_device_buffer_size;

    *p_filter_device_handle = -1;

    hdi_status = HDISHIM_DEMUX_OpenConfigTsFilter((XCONNECTION)service_tag,
                                                &tsfilter_params,
                                                &dmx_output_posix_fd,
                                                &dmx_remux_posix_fd);
    if(OK == hdi_status)
    {
        dmxout_buffer_size = tsfilter_params.buffer_size;
        dmxout_write_threshold_percentage = 90;

        f_dmx_remux_handle = dmx_remux_posix_fd;
        f_xcon = (XCONNECTION)service_tag;

        /* memory map the demux output buffer */
        f_p_dmx_output_mmaped_buffer = (uint8_t*) CDI_MMAP (0,
                                                         dmxout_buffer_size,
                                                         (unsigned)PROT_READ|(unsigned)PROT_WRITE,
                                                         MAP_SHARED,
                                                         dmx_output_posix_fd,
                                                         0);

        if (f_p_dmx_output_mmaped_buffer == MAP_FAILED)
        {
            retval = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("TUNER_DMXOUT: MMAP Failed"));
        }
        else
        {
            f_dmx_output_buffer_size = dmxout_buffer_size;

            /* set high threshold */
            push_threshold = (dmxout_buffer_size * dmxout_write_threshold_percentage) / 100;

            res = CDI_IOCTL_PTR (dmx_output_posix_fd, DEMUX_SET_HIGH_THRESHOLD, &push_threshold);
            if (res != 0)
            {
                retval = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_ERROR(("TUNER_DMXOUT: DEMUX_SET_HIGH_THRESHOLD failed"));
            }

            /* subscribe for demux output events */
            requested_events = DEMUX_EVENT_HIGH_THRESHOLD_CROSSED | DEMUX_EVENT_DATA_DISCARDED;

            res = CDI_IOCTL_INT (dmx_output_posix_fd, DEMUX_SUBSCRIBE_EVENTS, requested_events);
            if (res != 0)
            {
                retval = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_ERROR(("TUNER_DMXOUT: DEMUX_SUBSCRIBE_EVENTS failed"));

            }
            f_ts_left_byte = 0;
            f_current_scd_pid = tsfilter_params.tpid;

            if((OK == hdi_status) && ( retval == IRIS_IMPL_STATUS_OK))
            {
                hdi_status = HDISHIM_DEMUX_StartTsFilter((XCONNECTION)service_tag, dmx_remux_posix_fd);

                if(OK != hdi_status)
                {
                    IRIS_LOG_ERROR(("HDISHIM_DEMUX_StartTsFilter failed for xcon:%lu", service_tag ));

                    /* unmap remux output buffer */
                    res = CDI_MUNMAP (f_p_dmx_output_mmaped_buffer, f_dmx_output_buffer_size);
                    if (res != 0)
                    {
                        IRIS_LOG_ERROR(("CDI_MUNMAP failed"));
                        retval = IRIS_IMPL_STATUS_FAILED;
                    }
                    f_p_dmx_output_mmaped_buffer = NULL;
                    f_dmx_output_buffer_size = 0;

                    /* Close TSFilter if start TsFilter fails*/
                    hdi_status = HDISHIM_DEMUX_CloseTsFilter((XCONNECTION)service_tag,
                                                            dmx_output_posix_fd,
                                                            dmx_remux_posix_fd,
                                                            f_current_scd_pid );
                    if(OK != hdi_status)
                    {
                        IRIS_LOG_ERROR(("HDISHIM_DEMUX_CloseTsFilter failed"));
                    }
                    retval = IRIS_IMPL_STATUS_FAILED;
                }
                else
                {
                    *p_filter_device_handle = dmx_output_posix_fd;
                }
            }
            else
            {
                IRIS_LOG_ERROR(("HDISHIM_DEMUX_CloseTsFilter failed"));
                retval = IRIS_IMPL_STATUS_FAILED;
            }
        }
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_CloseTsFilter
 *****************************************************************************/
 /*!
 *  \brief         close the dedicated ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseTsFilter (IRIS_MPL_TAG   service_tag,
                                                 int filter_device_handle)
{
    HDI_STATUS          status = OK;
    IRIS_IMPL_STATUS    retval = IRIS_IMPL_STATUS_OK;
    int                 res = -1;
    int                 dmx_output_posix_fd = -1;
    DemuxBufferChunk    chunk_info = { 0};
    size_t              bytes_to_release = 0;

    dmx_output_posix_fd = filter_device_handle;

    res = CDI_IOCTL_PTR (dmx_output_posix_fd, DEMUX_OUTPUT_NEXT_CHUNK, &chunk_info);
    if (res != 0)
    {
        IRIS_LOG_ERROR(("DEMUX_OUTPUT_NEXT_CHUNK failed. res %u", res));
    }
    else
    {
        bytes_to_release = chunk_info.length + chunk_info.lengthAux;

        res = CDI_IOCTL_PTR (dmx_output_posix_fd, DEMUX_OUTPUT_RELEASE_CHUNK, &bytes_to_release);
        if (res != 0)
        {
            IRIS_LOG_ERROR(("DEMUX_OUTPUT_RELEASE_CHUNK %u bytes failed. res %u", bytes_to_release, res));
        }
    }

    res = CDI_MUNMAP (f_p_dmx_output_mmaped_buffer, f_dmx_output_buffer_size);
    if (res != 0)
    {
        IRIS_LOG_ERROR(("CDI_MUNMAP failed %d", res));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    f_p_dmx_output_mmaped_buffer = NULL;
    f_dmx_output_buffer_size = 0;

    status = HDISHIM_DEMUX_StopTsFilter((XCONNECTION)service_tag, f_dmx_remux_handle );
    if (status != OK)
    {
        IRIS_LOG_ERROR(("HDISHIM_DEMUX_StopTsFilter"));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = HDISHIM_DEMUX_CloseTsFilter((XCONNECTION)service_tag, filter_device_handle,f_dmx_remux_handle,f_current_scd_pid);
        if (status != OK)
        {
            IRIS_LOG_ERROR(("HDISHIM_DEMUX_CloseTsFilter"));
            retval = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            f_dmx_remux_handle = -1;
        }

        f_xcon = INVALID_XCONNECTION;
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ReadPESFromTsFilter
 *****************************************************************************/
 /*!
 *  \brief         This function is to read the SCD TS data from dedicated TS
 *                  filter and convert to PES data Convertes PES data copied
 *                  into given input buffer.
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any error
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPESFromTsFilter(
                                          int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer)
{
    int              events;
    DemuxBufferChunk chunk_info = { 0};
    size_t           bytes_to_release = 0;
    uint32_t         pes_bytes =0;
    uint32_t         pes_bytes_aux = 0;
    uint32_t         ts_parsed_byte =0;
    uint32_t         ts_aux_parsed_byte = 0;
    int              dmx_output_posix_fd;
    uint32_t         ret_stat = 0;
    IRIS_IMPL_STATUS retval = IRIS_IMPL_STATUS_OK;

    dmx_output_posix_fd = filter_device_handle;

    ret_stat = CDI_IOCTL_PTR(dmx_output_posix_fd, DEMUX_GET_EVENTS, &events);
    if (ret_stat != 0)
    {
        IRIS_LOG_ERROR(("DEMUX_GET_EVENTS failed"));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        if (events & DEMUX_EVENT_HIGH_THRESHOLD_CROSSED)
        {
            IRIS_LOG_WARN(("DEMUX_EVENT_HIGH_THRESHOLD_CROSSED"));
        }

        if (events & DEMUX_EVENT_DATA_DISCARDED)
        {
            IRIS_LOG_WARN(("DEMUX_EVENT_DATA_DISCARDED"));
        
            /* flush the demux output buffer and collect it freshly */
            if (OK != HDISHIM_DEMUX_StopTsFilter(f_xcon,
                                                 f_dmx_remux_handle))
            {
                IRIS_LOG_ERROR(("HDISHIM_DEMUX_StopTsFilter failed"));
            }
            if (OK != HDISHIM_DEMUX_StartTsFilter(f_xcon,
                                                  f_dmx_remux_handle))
            {
                IRIS_LOG_ERROR(("HDISHIM_DEMUX_StartTsFilter failed"));
            }
        }
    }

    ret_stat = CDI_IOCTL_PTR(dmx_output_posix_fd,
                             DEMUX_OUTPUT_NEXT_CHUNK,
                             &chunk_info);
    if (ret_stat != 0)
    {
        IRIS_LOG_WARN(("DEMUX_OUTPUT_NEXT_CHUNK failed"));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        if (chunk_info.length > 0)
        {
            ts_parsed_byte = Iris_Mpl_Data_ConvertTsToPES(
                                        (f_p_dmx_output_mmaped_buffer
                                                + chunk_info.offset),
                                        chunk_info.length,
                                        p_buffer,
                                        bufsize,
                                        &pes_bytes);

            /* If we have some more space in p_buffer, copy the maximum possible lengthAux data */
            if ((bufsize > pes_bytes) && (chunk_info.lengthAux != 0))
            {
                ts_aux_parsed_byte = Iris_Mpl_Data_ConvertTsToPES(
                                            f_p_dmx_output_mmaped_buffer,
                                            chunk_info.lengthAux,
                                            (p_buffer + pes_bytes),
                                            (bufsize - pes_bytes),
                                            &pes_bytes_aux);
            }
        }

        bytes_to_release = ts_parsed_byte + ts_aux_parsed_byte;
        *p_actual_bytes_read = pes_bytes + pes_bytes_aux;

        IRIS_LOG_INFO(("AvailableDataSize %u + %u, ParsedPesSize %u + %u, "
                            "ReleaseSize %u (%u + %u)",
                            chunk_info.length, chunk_info.lengthAux,
                            pes_bytes, pes_bytes_aux, bytes_to_release,
                            ts_parsed_byte, ts_aux_parsed_byte));

        ret_stat = CDI_IOCTL_PTR(dmx_output_posix_fd,
                                 DEMUX_OUTPUT_RELEASE_CHUNK,
                                 &bytes_to_release);
        if (ret_stat != 0)
        {
            IRIS_LOG_WARN(("DEMUX_OUTPUT_RELEASE_CHUNK %u bytes FAILED",
                                bytes_to_release));
        }
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ConvertTsToPES
 *****************************************************************************/
 /*!
 *  \brief         Convert ts packets to PES packets
 *
 *
 *  \return        bytes converted
 *
 *****************************************************************************/
 static int Iris_Mpl_Data_ConvertTsToPES( uint8_t *p_ts_buffer,
                                      uint32_t ts_available_bytes,
                                      uint8_t *p_pes_dest_buffer,
                                      uint32_t pes_dest_buffer_size,
                                      uint32_t *p_pes_parsed_bytes)
{
    uint8_t         *p_packet_data;
    unsigned long   bytes_parsed;
    uint8_t         adaptation_length;
    uint8_t         payload_offset;
    bool            adaptation_field;
    unsigned char   *p_payload_buf;
    unsigned long   payload_bytes;
    uint32_t        dest_free_space;
    uint8_t         *p_dest_addr;
    uint32_t        pes_bytes_parsed = 0;

    bytes_parsed  = 0U;
    p_packet_data = p_ts_buffer;
    dest_free_space = pes_dest_buffer_size;
    p_dest_addr = p_pes_dest_buffer;

    if( f_ts_left_byte > 0 )
    {
        if ( dest_free_space >= f_ts_left_byte )
        {
            /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
            memcpy(p_dest_addr, f_ts_left_pkt, f_ts_left_byte);
            dest_free_space -= f_ts_left_byte;
            p_dest_addr += f_ts_left_byte;
            pes_bytes_parsed = f_ts_left_byte;
            f_ts_left_byte = 0;
        }
        else
        {
            /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
            memcpy(p_dest_addr, f_ts_left_pkt, dest_free_space);
            f_ts_left_byte -= dest_free_space;
            memmove(f_ts_left_pkt, (f_ts_left_pkt + dest_free_space), f_ts_left_byte);
            pes_bytes_parsed = dest_free_space;
            dest_free_space = 0;
        }
    }

    while ((dest_free_space > 0) && (bytes_parsed < ts_available_bytes))
    {
        adaptation_length = 0u;
        adaptation_field = FALSE;

        /* TS packet has adaptation field and start of payload in same packet */
        if (((p_packet_data[3] & IRIS_ADAPTATION_FIELD_FLAG_BIT) == IRIS_ADAPTATION_FIELD_PLUS_PAYLOAD) ||
            ((p_packet_data[3] & IRIS_ADAPTATION_FIELD_FLAG_BIT) == IRIS_ADAPTATION_FIELD_NO_PAYLOAD))
        {
            adaptation_length = p_packet_data[IRIS_ADAPT_LEN_FIELD_OFFSET];

            if (adaptation_length <= IRIS_MAX_ADAPTATION_FIELD_LENGTH)
            {
                adaptation_field = TRUE;
                payload_offset = IRIS_TS_HEADER_LEN + IRIS_ADAPT_LEN_FIELD_LENGTH + adaptation_length;
            }
            else
            {
                IRIS_LOG_WARN(("Invalid adaptation length[%d]", adaptation_length));
                payload_offset = IRIS_MPEG_PACKET_SIZE;
            }
        }
        else
        {
            payload_offset = IRIS_TS_HEADER_LEN;
        }

        if (payload_offset < IRIS_MPEG_PACKET_SIZE)
        {
            p_payload_buf = p_packet_data + payload_offset;
            payload_bytes = (IRIS_MPEG_PACKET_SIZE - payload_offset);

            if (dest_free_space >= payload_bytes)
            {
                /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
                memcpy(p_dest_addr, p_payload_buf, payload_bytes);
                dest_free_space -= payload_bytes;
                p_dest_addr += payload_bytes;
                pes_bytes_parsed += payload_bytes;
            }
            else if( dest_free_space > 0)
            {
                /* #@Skip SafeC@#: performance critical code, bounds-check done before call */
                memcpy(p_dest_addr, p_payload_buf, dest_free_space);
                pes_bytes_parsed += dest_free_space;

                f_ts_left_byte = (payload_bytes - dest_free_space);
                memcpy(f_ts_left_pkt, (p_payload_buf+dest_free_space), f_ts_left_byte);
                dest_free_space = 0;

                bytes_parsed += IRIS_MPEG_PACKET_SIZE;
                break;
            }
            else
            {
                break;
            }
        }
        bytes_parsed += IRIS_MPEG_PACKET_SIZE;
        p_packet_data += IRIS_MPEG_PACKET_SIZE;
    }

    *p_pes_parsed_bytes = pes_bytes_parsed;
    return bytes_parsed;
}

#else /* SCD from ES filter */
/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ConfigureFilter
 *****************************************************************************/
 /*!
 *  \brief         Configure ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle )
{
    HDISHIM_DEMUX_ESFILTER_PARAMS esfilter_params = { 0 };
    HDI_STATUS                  hdi_status = OK;
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    esfilter_params.tpid        = p_filter_params->tspid;
    esfilter_params.buffer_size = pes_device_buffer_size;

    *p_filter_device_handle = -1;

    IRIS_LOG_MIL(("SCD frm ES Filter. Xcon %u, Pid %u", service_tag, esfilter_params.tpid));

    hdi_status = HDISHIM_DEMUX_OpenConfigEsFilter((XCONNECTION)service_tag, &esfilter_params, p_filter_device_handle);
    if (hdi_status != OK)
    {
        IRIS_LOG_ERROR(("HDISHIM_DEMUX_OpenConfigEsFilter"));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        hdi_status = HDISHIM_DEMUX_StartEsFilter((XCONNECTION)service_tag, *p_filter_device_handle);
        if (hdi_status != OK)
        {
            IRIS_LOG_ERROR(("HDISHIM_DEMUX_StartEsFilter"));
            retval = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            IRIS_LOG_MIL(("Configured filter device fd %d xcon %u tpid %u buffer size %u",*p_filter_device_handle,service_tag, esfilter_params.tpid,esfilter_params.buffer_size));
        }
    }
    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_CloseFilter
 *****************************************************************************/
 /*!
 *  \brief         close ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseFilter(IRIS_MPL_TAG   service_tag,
                                                 int filter_device_handle )
{
    HDI_STATUS                  status = OK;
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    status = HDISHIM_DEMUX_StopEsFilter((XCONNECTION)service_tag, filter_device_handle );
    if (status != OK)
    {
        IRIS_LOG_ERROR(("HDISHIM_DEMUX_StopEsFilter"));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = HDISHIM_DEMUX_CloseEsFilter((XCONNECTION)service_tag, filter_device_handle);
        if (status != OK)
        {
            IRIS_LOG_ERROR(("HDISHIM_DEMUX_CloseEsFilter"));
            retval = IRIS_IMPL_STATUS_FAILED;
        }
    }
    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ReadPes
 *****************************************************************************/
 /*!
 *  \brief         read pes packets from ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any error
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPes(int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer)
{
    uint32_t ret_stat = 0;
    uint32_t available_bytes;
    uint32_t bytes_to_read;
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    ret_stat = CDI_IOCTL_PTR(filter_device_handle, DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, &available_bytes);
    if (0 != ret_stat)
    {
        IRIS_LOG_ERROR(("ioctl(DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE) failed for fd %d", filter_device_handle));
        retval = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        if (available_bytes > bufsize)
        {
            bytes_to_read = bufsize;
        }
        else
        {
            bytes_to_read = available_bytes;
        }

        *p_actual_bytes_read = (uint32_t) CDI_READ(filter_device_handle, p_buffer, bytes_to_read);

        IRIS_LOG_INFO(("pes_filter_handle:%u bufsize:%u available_bytes:%u actual_bytes_read:%u",
                           filter_device_handle, bufsize, available_bytes, *p_actual_bytes_read));
    }
    return retval;
}
#endif /* defined (IRIS_DATA_VIA_REMUX) || defined (IRIS_DATA_VIA_LIVE_SHARING_REMUX) */

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ConfigureLiveSharingTsFilter
 *****************************************************************************/
 /*!
 *  \brief         Live sharing TS filter configuration for SCD collection
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if configure succeed
 *                      IRIS_IMPL_STATUS_FAILED - if configure fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ConfigureLiveSharingTsFilter(
                                    IRIS_MPL_TAG                service_tag,
                                    IRIS_MPL_PES_FILTER_PARAMS* p_filter_params,
                                    uint32_t                    pes_device_buffer_size,
                                    int                         *p_filter_device_handle)
 {
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    if (IRIS_IMPL_STATUS_OK != (retval = IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES(
                               service_tag,
                               p_filter_params->tspid,
                               p_filter_device_handle)))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES failed. retval %u", retval));
    }

    return retval;
 }

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_CloseLiveSharingTsFilter
 *****************************************************************************/
 /*!
 *  \brief         close the live sharing ts filter
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if close succeed
 *                      IRIS_IMPL_STATUS_FAILED - if close fails
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_CloseLiveSharingTsFilter(
                                    IRIS_MPL_TAG   service_tag,
                                    int filter_device_handle)
{
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    if (IRIS_IMPL_STATUS_OK != (retval = IRIS_MPL_LIVE_DEVICE_CloseSCDPES(
                               service_tag)))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_CloseSCDPES failed. retval %u", retval));
    }

    return retval;
}

/******************************************************************************
 *  Function Name : Iris_Mpl_Data_ReadPESFromLiveSharingTsFilter
 *****************************************************************************/
 /*!
 *  \brief         This function is to read the SCD TS data from live sharing
 *                  TS filter and convert to PES data Convertes PES data
 *                  copied into given input buffer.
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if succeed
 *                      IRIS_IMPL_STATUS_FAILED - if any error
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS Iris_Mpl_Data_ReadPESFromLiveSharingTsFilter(
                                          int filter_device_handle,
                                          uint32_t bufsize,
                                          uint32_t *p_actual_bytes_read,
                                          uint8_t  *p_buffer)
{
    IRIS_IMPL_STATUS            retval = IRIS_IMPL_STATUS_OK;

    if (IRIS_IMPL_STATUS_OK != (retval = IRIS_MPL_LIVE_DEVICE_ReadSCDPES(
                                         bufsize,
                                         p_buffer,
                                         p_actual_bytes_read)))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReadSCDPES failed. retval %u", retval));
    }

    return retval;
}
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

/* EOF */
