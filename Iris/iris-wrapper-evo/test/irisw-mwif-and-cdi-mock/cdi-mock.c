/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : safec-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides MOCK/FAKE implementation for SafeC functions
*                     used inside IRIS-IMPL
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include <stddef.h>     // For 'NULL'
#include <sys/mman.h>   // For mmap, MAP_FAILED
#include <stdlib.h>     // For malloc, free

/* CDI includes */
#include "common.h"
#include "demuxelementaryfilter.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "demuxchunkinput.h"
#include "demuxoutput.h"

/* EVOLUTION includes */
#include "fusionsafec.h"

#include "iris-mpl-cdi-wrapper.h"

#include "cdi-fd-mock.h"
#include "cdi-mock.h"
#include "test-dvb-pid.h"

#include "iris-impl-types.h"

#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static uint8_t* f_p_test_dmx_out_buf = NULL;
static uint8_t* f_p_test_dmx_in_buf = NULL;

static CDI_MOCK_STATS f_cdi_stats;

int f_scd_via_live_sharing_remux = 0;
int f_ts_pkt_counter = 0;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void CdiMock_CreateTsPacket(uint8_t* p_buf);
static void CdiMock_LiveSaringRemuxCreateTsPacket(uint8_t* p_buf);
/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
ssize_t MPL_TEST_CDI_MOCK_Write(int fd, const void *buf, size_t count)
{
    return 0;
}

/*============================================================================*/
int MPL_TEST_CDI_MOCK_Ioctl_ptr(int fd, int request, void* param)
{
    switch (request)
    {
        case DEMUX_GET_EVENTS:
        {
            uint32_t* events = (uint32_t*) param;
            *events = 0;
            break;
        }

        case DEMUX_OUTPUT_NEXT_CHUNK:
        {
            DemuxBufferChunk* chunk_info = (DemuxBufferChunk*) param;
            chunk_info->length = 188u;
            chunk_info->lengthAux = 0;
            chunk_info->offset = 0;

            if (0 == f_scd_via_live_sharing_remux)
            {
                CdiMock_CreateTsPacket(f_p_test_dmx_out_buf);
            }
            else
            {
                CdiMock_LiveSaringRemuxCreateTsPacket(f_p_test_dmx_out_buf);
            }
            break;
        }

        case DEMUX_OUTPUT_RELEASE_CHUNK:
        {
            size_t* p_bytes_to_release = (size_t*) param;
            f_cdi_stats.demuxoutput_bytes_read += *p_bytes_to_release;
            break;
        }

        case DEMUX_CHUNKINPUT_CHUNK_LIST_READY_EX:
        {
            DemuxChunkListReadyEx* p_chunk_ready = (DemuxChunkListReadyEx*) param;
            int loop_idx = 0;
            for (loop_idx = 0; loop_idx < p_chunk_ready->numChunks; loop_idx++)
            {
                f_cdi_stats.chunkinput_bytes_written +=
                                    p_chunk_ready->chunks[loop_idx].length;
                f_cdi_stats.last_ready_chunkid =
                                    p_chunk_ready->chunks[loop_idx].chunkID;
            }
            break;
        }

        case DEMUX_CHUNKINPUT_GET_STATUS:
        {
            uint32_t* p_chunk_id = (uint32_t*) param;
            *p_chunk_id = f_cdi_stats.last_ready_chunkid;
            break;
        }

        case DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE:
        {
            uint32_t* p_available_bytes = (uint32_t*) param;
            *p_available_bytes = 512u;
            break;
        }

        default:
            break;
    }

    return 0;
}

/*============================================================================*/
ssize_t MPL_TEST_CDI_MOCK_Read(int fd, void *buf, size_t count)
{
    return count;
}

/*============================================================================*/
int MPL_TEST_CDI_MOCK_Ioctl_Int(int fd, int request, int data)
{
    return 0;
}

/*============================================================================*/
void * MPL_TEST_CDI_MOCK_Mmap(int no, int size, int mask, int map, int fd, int value)
{
    if (size <= 0)
    {
        return MAP_FAILED;
    }

    if (DEMUX_OUTPUT_CDI_FD == fd)
    {
        f_ts_pkt_counter = 0;
        f_p_test_dmx_out_buf = (uint8_t*) malloc(size);
        f_cdi_stats.demuxoutput_bytes_read = 0;
        return f_p_test_dmx_out_buf;
    }
    else if (CHUNK_INPUT_CDI_FD == fd)
    {
        f_p_test_dmx_in_buf = (uint8_t*) malloc(size);
        f_cdi_stats.chunkinput_bytes_written = 0;
        f_cdi_stats.last_ready_chunkid = 0;
        return f_p_test_dmx_in_buf;
    }
    else
    {
        return NULL;
    }
}

/*============================================================================*/
int MPL_TEST_CDI_MOCK_Munmap(void *ptr, int size)
{
    if (ptr == f_p_test_dmx_out_buf)
    {
        f_ts_pkt_counter = 0;
        f_p_test_dmx_out_buf = NULL;
    }
    else if (ptr == f_p_test_dmx_in_buf)
    {
        f_p_test_dmx_in_buf = NULL;
    }
    else
    {
        TEST_LOG_FATAL("ptr %p, size %d, dmx_out_buf %p, dmx_in_buf %p",
                        ptr, size, f_p_test_dmx_out_buf, f_p_test_dmx_in_buf);
        return -1;
    }

    free(ptr);

    return 0;
}


/* ========================================================================= */
/*                 MOCK CONTROL/QUERY INTERFACE FUNCTIONS                    */
/* ========================================================================= */

/*===========================================================================*/
void CDI_MOCK_ResetStats(void)
{
    errno_t safec_ret = memset_s(&f_cdi_stats, sizeof(f_cdi_stats),
                                 0, sizeof(f_cdi_stats));
    if (!ERR_IS_OK(safec_ret))
    {
        TEST_LOG_FATAL("memset_s() FAILED !!");
    }
}

/*===========================================================================*/
void CDI_MOCK_GetStats(CDI_MOCK_STATS *p_stats)
{
    *p_stats = f_cdi_stats;

    TEST_LOG_MIL("DemxOutput: BytesRead %u",
                p_stats->demuxoutput_bytes_read);
    TEST_LOG_MIL("ChunkInput: BytesWritten %d",
                p_stats->chunkinput_bytes_written);
}

void CDI_MOCK_SetScdViaLiveSharingRemux(int is_set)
{
    f_scd_via_live_sharing_remux = is_set;
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void CdiMock_CreateTsPacket(uint8_t* p_buf)
{
    p_buf[0] = 0x47;
    p_buf[1] = SCD_STREAM_PID & 0x1F;
    p_buf[2] = SCD_STREAM_PID & 0xFF;
    p_buf[3] = 0x10;  /* Adaptation field control - payload only,
                            Continuity counter set to 0 */
}

static void CdiMock_LiveSaringRemuxCreateTsPacket(uint8_t* p_buf)
{
    p_buf[0] = 0x47;
    p_buf[3] = 0x10;  /* Adaptation field control - payload only,
                            Continuity counter set to 0 */

    printf ("\nf_ts_pkt_counter %u\n", f_ts_pkt_counter);

    if (0 == f_ts_pkt_counter)
    {
        p_buf[1] = SCD_STREAM_PID & 0x1F;
        p_buf[2] = SCD_STREAM_PID & 0xFF;
        f_ts_pkt_counter ++;
    }
    else if (1 == f_ts_pkt_counter)
    {
        p_buf[1] = LIVE_STREAM_AUDIO_PID & 0x1F;
        p_buf[2] = LIVE_STREAM_AUDIO_PID & 0xFF;
        f_ts_pkt_counter ++;
    }
    else if (2 == f_ts_pkt_counter)
    {
        p_buf[1] = LIVE_STREAM_VIDEO_PID & 0x1F;
        p_buf[2] = LIVE_STREAM_VIDEO_PID & 0xFF;
        f_ts_pkt_counter = 0;
    }
}

/* EOF */
