/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_common.h
*  Author              :  Babu Shanmugam
*  Originated          :  01/09/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
/*
CQ =>ULive00680153 - Teletext Stop Start Handling not proper v1.31
CQ=>ULive00692978 - Demux code error handling v1.37
CQ=>ULive00652912-Sometimes Review buffer doesnot split at all , when we pause the Live channel.v1.38
CQ=>ULive00758846 - Audio/ video Loss during continuous fast channel zaps  - v1.44
CQ=>ULive00785566 - [SHIM 2.0] Increase the maximum size for PES buffer and validate CRC required in section filter v1.60
CQ=>ULive00785566 - ULive00789594-black screen display on atsc channels -v1.62
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66
CQ=>ULive00795607-PVR/DVRLite changes on shim 2.0 for ST 1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian. v1.75
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00882638=>Box crashes on continuous channel zap. v1.87
CQ=>ULive01115741 - SHIM Configuration for selecting the audio/video decoders as source for clock sync in case of invalid/no PCR pid v2.32
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38
CQ=>ULive01253403 - SHIM2.0 initial changes to support nSR - v2.60
CQ=>ULive01286313 - SHIM configuration to provide the number of demux groups v2.97_CI_225
CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_288
CQ=>ULive01717474 - Used this CQ for the increasing Maximum number of filters that can be opened at any point of time CI_328
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
CQ=>ULive02249913 - HEVC decoding support and Issue 21 Ammendment 1 for videodecoder changes from SHIM CI_518
*/

#ifndef __SHIM_DMX_COMMON_H
#define __SHIM_DMX_COMMON_H

#include "shim_debug.h"
#include "swconfig.h"

/* The number of demux groups available in the system.
This parameter shall be overridden in shim_config.mk or swconfig_***.cfg  */
#ifdef SHIM_CONFIG_NUM_DEMUX_GROUPS

#undef MAX_NUM_DEMUX_GROUPS  /* Undefine any previous definition of MAX_NUM_DEMUX_GROUPS */
#define MAX_NUM_DEMUX_GROUPS SHIM_CONFIG_NUM_DEMUX_GROUPS  /* Get the value from shim_config.mk */

#elif !defined MAX_NUM_DEMUX_GROUPS

#define MAX_NUM_DEMUX_GROUPS 1 /* If its not defined in shim_config.mk or swconfig_***.cfg, then we take the default values */

#endif


#define MIN_RECORD_ITEMS     4
/* the minumum length of section data that is assumed to be available when section data is read from drivers */
#define SHIM_MINIMUM_SECTION_LENGTH                  (6)

/* The absolute minimum header that is possible for a section is 3 bytes, i.e table id (byte 0) and section length (byte 1,2) */
#define SHIM_MIN_SECTION_HEADER_LENGTH               (3)

/* the maximum section length possible inclusive of the header */
#define MAX_SECTION_LENGTH                                          (4096)
typedef enum {
    SHIM_DMX_OK,
    SHIM_DMX_NOT_OK
}SHIM_DMX_STATUS;

#define VALIDATE_DMX_GROUP(dmx_group_no)                                                \
{                                                                                       \
    if ( dmx_group_no < 0){                                                             \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "demux_group number less than 0");            \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");                          \
        return SHIM_DMX_NOT_OK;                                                         \
    }                                                                                   \
    if ( dmx_group_no >= MAX_NUM_DEMUX_GROUPS ){                                         \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR,"demux grp no greater than max possible");       \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");                          \
        return SHIM_DMX_NOT_OK;                                                         \
    }                                                                                   \
}

#define VALIDATE_DMX_TSCHANNEL_NO(tschannel_no)                                         \
{                                                                                       \
    int tot_ts_channels = 0, loop = 0;                                                  \
    while(loop < MAX_NUM_DEMUX_GROUPS){                                                 \
        tot_ts_channels += shim_vdmx[loop].caps.numTransportStreamsMax;                 \
        loop++;                                                                         \
    }                                                                                   \
    if(tschannel_no >= tot_ts_channels){                                                 \
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR, "tschannel no greater than max possible");       \
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_XIT, "returning NOT_OK");                          \
        return NOT_OK;                                                                  \
    }                                                                                   \
}

#define VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no)                                                 \
{                                                                                       \
    if (remux_no >= shim_vdmx[dmx_group_no].nb_remux_dev){                                                 \
        REMUX_DBG(ALL_FEATURES,LOG_ERROR, "remux no greater than max possible");          \
        REMUX_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT, "returning NOT_OK");                          \
        return NOT_OK;                                                                  \
    }                                                                                   \
}

#define VALIDATE_PARAM(param)                                                           \
{                                                                                       \
    if ( param == NULL){                                                                \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_ERR, "Param " #param " is passed as NULL");          \
        DEMUX_DBG(FEATURE_DMX_REST_ALL,DMX_XIT, "returning NOT_OK");                          \
        return PARAMETER_ERROR;                                                         \
    }                                                                                   \
}

#define DMX_MAIN_FORMULATE_TSCHANNEL_NO( device_no, tschannel_no, dmx_grp_no )  \
{                                                                               \
    int total_tschannels = 0;                                                   \
    int demux_id = 0;                                                           \
    while(demux_id < MAX_NUM_DEMUX_GROUPS){                                     \
        if((device_no >= total_tschannels) &&                                    \
        (device_no <                                                            \
        (shim_vdmx[demux_id].caps.numTransportStreamsMax + total_tschannels))){ \
            dmx_grp_no = demux_id;                                              \
            tschannel_no = device_no - total_tschannels;                        \
            break;                                                              \
        }                                                                       \
        total_tschannels += shim_vdmx[demux_id].caps.numTransportStreamsMax;    \
        demux_id++;                                                             \
    }                                                                           \
}

#define DMX_MAIN_FORMULATE_DEVICE_NO( dmx_grp_no, tschannel_no,device_no  )  \
{                                                                                          \
    int total_tschannels = 0;                                                   \
    int demux_id = 0;                                                             \
    device_no = 0;                                                                \
    while(demux_id < dmx_grp_no)                                     \
    {                                                                                      \
        device_no += shim_vdmx[demux_id].caps.numTransportStreamsMax; \
        demux_id++;                                                               \
    }                                                                                      \
    device_no += tschannel_no;                                         \
}

#define DMX_MAIN_FORMULATE_DEMUX_GROUP_NO( device_no, dmx_grp_no )              \
{                                                                                \
   int  dev_no;                                                            \
                                                                                 \
    for(dmx_grp_no=0, dev_no=device_no; dmx_grp_no < MAX_NUM_DEMUX_GROUPS; dmx_grp_no++)  \
    {                                                                               \
        if(dev_no < shim_vdmx[dmx_grp_no].caps.numExternalTransportStreamsMax)          \
        {                                                                             \
           break;                                                                     \
        }                                                                             \
        else                                                                          \
        {                                                                             \
           dev_no -= shim_vdmx[dmx_grp_no].caps.numExternalTransportStreamsMax;     \
        }                                                                             \
    }                                                                               \
}                                                                                   \

/*
Number of section filters are allocated statically in DemuxInit, whenever section filter requested from CORE
using the HDIRequestSectionAcquisitionXt() API this macro is used to find the free section filter.
*/
#define DMX_SECTION_FIND_FREE_SECTION_FILTER(dmx_grp_no, result)   \
{                                                                                   \
    int section_filter_id = 0;                          \
    int temp_section_filters = 0;                       \
    if(shim_vdmx[dmx_grp_no].is_section_bank_supported == FALSE)                    \
    {                                                                               \
        temp_section_filters = shim_vdmx[dmx_grp_no].total_section_filters - MAX_FILTERS_FOR_VERIFIER;   \
    }                                                                                 \
    else                                                                              \
    {                                                                                 \
        temp_section_filters = shim_vdmx[dmx_grp_no].total_section_filters;           \
    }                                                                                 \
    while(section_filter_id < (temp_section_filters)){                     \
        if(shim_vdmx[dmx_grp_no].sect_filter_data[section_filter_id].state == SHIM_DMX_FILTER_CLOSED){  \
            shim_vdmx[dmx_grp_no].sect_filter_data[section_filter_id].section_filter_id= section_filter_id;    \
            shim_vdmx[dmx_grp_no].sect_filter_data[section_filter_id].fd =-1;       \
            result = ( shim_vdmx[dmx_grp_no].sect_filter_data + section_filter_id );                    \
            break;                                                                  \
        }                                                                           \
    section_filter_id++;                                                                     \
    }                                                                               \
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "find section filter, index = %d", section_filter_id);        \
}

#define SHIM_DMX_SECT_FILTER_SEMPEND(sect_filter,error)  \
do{   \
    OSSemPend(sect_filter->sem,0,&error);\
}while (0)

#define SHIM_DMX_SECT_FILTER_SEMPOST(sect_filter)      \
    do \
    { \
        if (OSSemPost (sect_filter->sem) != OS_NO_ERR)\
        {\
            DEMUX_DBG(FEATURE_DMX_SECT_FILTER,SHIM_LOG_FATAL, "Failed to release section filter semaphore"); \
        }\
    }while(0)


/*
Since section filters are allocated by statically we just reset the section filter instead of de-allocate.
*/
#define DMX_SECTION_CLOSE_SECTION_FILTER(section_filter)                          \
do{                                                                                   \
    section_filter->fd = -1; \
     section_filter->state = SHIM_DMX_FILTER_CLOSED; \
     section_filter->section_filter_id = -1;  \
     section_filter->section_offset = 0; \
     section_filter->request_tag = 0x00; \
}while (0)

/*
To find the section filter by its index value.
*/
#define DMX_SECTION_FIND_SECTION_FILTER(section_filter_list, section_filter_id, result)                           \
{                                                                                   \
    SHIM_DMX_SECTION_FILTER *_section_filter_list = section_filter_list;                              \
    while(_section_filter_list){                                                              \
        if(_section_filter_list->_##section_filter_id   == section_filter_id){             \
            result = ( _section_filter_list );                                                \
            break;                                                                  \
        }                                                                           \
        _section_filter_list = _section_filter_list->next;                                              \
    }                                                                               \
}

#define DMX_TPID_FIND_TPID_FILTER(tpid_list, mem, result)                           \
{                                                                                   \
    SHIM_DMX_TPID_FILTER_LIST *_tpid_list = tpid_list;                              \
    while(_tpid_list){                                                              \
        if(_tpid_list->_##mem   == mem){                                            \
            result = ( _tpid_list );                                                \
            break;                                                                  \
        }                                                                           \
        _tpid_list = _tpid_list->next;                                              \
    }                                                                               \
}

/* Initializing the fd with invalid value */
#define DMX_TPID_FIND_FREE_TPID_FILTER(dmx_grp_no, result)                          \
{                                                                                   \
    uint8_t loop = 0;                                                                   \
    while(loop < MAX_NUM_TPID_FILTERS){                                             \
        if(shim_vdmx[dmx_grp_no].tpid_data[loop].b_is_used != TRUE){        \
            shim_vdmx[dmx_grp_no].tpid_data[loop].b_is_used = TRUE;             \
            shim_vdmx[dmx_grp_no].tpid_data[loop]._tpid_id = loop;                  \
            shim_vdmx[dmx_grp_no].tpid_data[loop].fd=-1;                                \
            result = ( shim_vdmx[dmx_grp_no].tpid_data + loop );                       \
            break;                                                                  \
        }                                                                           \
        loop++;                                                                     \
    }                                                                               \
    DEMUX_DBG(FEATURE_DMX_TPID,DMX_MSG, "find tpid filter, index = %d", loop);        \
}
#define DMX_TPID_FORMULATE_ACQ_TAG(tpid_id, sect_id, result_acq_tag)                \
{                                                                                   \
    result_acq_tag = (((0xFF00 | (tpid_id & 0x00FF)) << 16) |                       \
                      (0xFF00 | (sect_id & 0x00FF)));                               \
}
#define DMX_TPID_CLOSE_TPID_STRUCTURE(dmx_grp_no, tpid_id)                          \
{                                                                                   \
    memset((void *)(shim_vdmx[dmx_grp_no].tpid_data + tpid_id),                     \
            0, sizeof(SHIM_DMX_TPID_FILTER));                                       \
}

#define DRIVER_BASE             "/dev/nds/"
#define DEMUX_DEVICE_NAME       DRIVER_BASE"demux"
#define TS_CHANNEL              "/tschannel"
#define TPID_FILTER             "/tpidfilter"
#define CLOCK_FILTER            "/clockfilter"
#define ES_FILTER               "/elementaryfilter"
#define SECT_FILTER             "/sectionfilter"
#define DSS_FRAME_FILTER        "/framefilter"
#define CONTROL                 "/control"
#define CWP_FILTER              "/cwpfilter"
#define CAP_FILTER              "/icamemm"
#define PIP_FILTER              "/pipfilter"
#define A3ECM_FILTER            "/a3ecmfilter"
#define DESCRAMBLER             "/descrambler"
#define REMUX                   "/remux"
#define RASP                    "/rasp"
#define ECM_CORRUPTOR           "/ecmcorruptor"
#define CHUNK_INPUT             "/chunkinput"
#define OUTPUT_DEVICE           "/output"
#define AUDIO_DECODER_DEVICE_X  DRIVER_BASE"audiodecoder"
#define VIDEO_DECODER_DEVICE_X  DRIVER_BASE"videodecoder"
#define DMX_TUNER_PATH          DRIVER_BASE"tuner" /*Should be modified later*/
#define DMX_IPFRONT_PATH        DRIVER_BASE"ipfrontend" /*Should be modified*/

/*
Max number of section filters per Demux. this value can be overriden when
the target box supports more than one demux group.
*/
#ifndef SHIM_CONFIG_NUM_SECTION_FILTERS
#define SHIM_CONFIG_NUM_SECTION_FILTERS 24
#endif

#define MAX_OPEN_FILTERS_POSSIBLE   (SHIM_CONFIG_NUM_SECTION_FILTERS + (SHIM_CONFIG_MAX_RECORDINGS_SUPPORTED * 5)) /* Maximum number of filters that can
                                        be opened at any point of time*/
#define MAX_NUM_ICAM_GROUPS         3   /*This should be in a config file*/
#define MAX_NUM_TPID_FILTERS        64
#define MAX_NUM_CLOCK_FILTERS       2

#ifdef DEMUX_PES_INJECTION_SUPPORT
#define MAX_NUM_ES_FILTERS       4 		/* considered 1 for video, 1 for audio, remaining are reserved */
#endif /* DEMUX_PES_INJECTION_SUPPORT */

#ifdef SHIM_CONFIG_NON_ICAM_EMM
#define MAX_FILTERS_FOR_VERIFIER    4   /* Maximum number of filters for the verifier for Non-ICAM EMM */
#else
#define MAX_FILTERS_FOR_VERIFIER    0   /* Maximum number of filters for the verifier for ICAM EMM */
#endif

#define MINIMUM_MPEG_PID            0x0010 /*The ts packets with PID values 0x0000, 0x0001, and 0x0010-0x1FFE are allowed to carry a PCR.*/
#define MAXIMUM_MPEG_PID            0x1FFE /* PID value 0x1FFF is a Null Packet */
#define MPEG1_11172_1               (0x01) /*ISO/IEC 11172-2 Video*/
#define MPEG2_13181_1               (0x02)
#define MPEG4_13181_1               (0x1B)
#define MPEG4_14496_2               (0x10) /*ISO/IEC 14496-2 Visual or MPEG4 part2*/
#define MPEG4_14496_3    (0x11)   /*MPEG4 AAC audio*/
#define AC3_AUDIO_STREAM_TYPE       (0x06)
#define MPEG_PRIVATE_STREAM_TYPE    (0x06)
#define MPEG2_13181_3_AUDIO         (0x4)
#define MPEG4_AUDIO_STREAM_TYPE     (0x1c)
#define MPEG2_13818_7   (0x0F)  /*MPEG2 AAC 13818-7*/
#define MPEGH_23008_2               (0x24)  /* H265 Video stream */
#define PAT_PID                     (0x00)

/*Private stream types*/
#define VC_1_VIDEO                 0x82
#define SO_SPARK_VIDEO      0x83
#define ON2_VP6_VIDEO       0x84
#define YUV422_VIDEO        0x85
#define YUV420_VIDEO        0x87

#define DOLBY_TRUE_HD_AUDIO 0x88
#define WMA9_AUDIO          0x89
#define WMA_PRO_AUDIO       0x8A
#define FLAC_AUDIO          0x8B
#define VORBIS_AUDIO        0x8C
#define DTS_AUDIO           0x8D


#define DMX_TELETEXT_BUFFER_SIZE    (4096)
#define DMX_SUBTITLE_BUFFER_SIZE    (4096)
#define DMX_SECTION_BUFFER_SIZE     (4096)
#define DMX_TTXT_SUBT_BUFFER_SIZE    (4096)
#define MAX_PES_PACKET_SIZE         0xffff

#define MAX_SECTION_BUFFER_SIZE     (DMX_SECTION_BUFFER_SIZE * 16) /* 64 KB - Maximum section buffer size */
#define MAX_PES_BUFFER_SIZE             (DMX_SUBTITLE_BUFFER_SIZE * 16 * 2) /* 128 KB - Maximum PES buffer size */

#define DMX_DBG         DEMUX_DBG
#define DMX_SCTN_DBG    DEMUX_SECTION_DBG
#define DMX_PES_DBG     DEMUX_PES_DBG
#define DMX_NTRY        SHIM_LOG_INTERNAL_ENTRY
#define DMX_XIT         SHIM_LOG_INTERNAL_EXIT
#define DMX_MSG         SHIM_LOG_DEBUG_MED
#define DMX_IMP_MSG     SHIM_LOG_DEBUG_HIGH
#define DMX_LOW_MSG     SHIM_LOG_DEBUG_LOW
#define DMX_ERR         LOG_ERROR
#define DMX_WARN         LOG_WARNING
#define DMX_MIL         LOG_MILESTONE

#define DMX_HDI_ENTRY   SHIM_LOG_INTERFACE_ENTRY
#define DMX_HDI_EXIT    SHIM_LOG_INTERFACE_EXIT


#define DMX_OPEN    DEMUX_OPEN
#define DMX_POLL    poll
#define DMX_CLOSE   DEMUX_CLOSE
#define DMX_MALLOC  malloc
#define DMX_CALLOC  calloc
#define DMX_FREE    free
#endif /* __SHIM_DMX_COMMON_H */
